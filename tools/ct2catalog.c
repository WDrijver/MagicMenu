/* ct2catalog - compile a catalog translation (.ct) into an AmigaOS
 * .catalog, on the build host.
 *
 * Replaces `catcomp <file>.cd catalog <lang>/<file>.catalog <file>.ct`, which
 * cannot run here: the NDK CatComp is an AmigaOS binary, and FlexCat is not
 * installed. Companion to tools/cd2h.awk, which does the same job for the C
 * header.
 *
 * Usage:  ct2catalog <descriptor.cd> <translation.ct> <output.catalog>
 *
 * WHY THE .cd IS NEEDED: locale.library matches a compiled catalog by string
 * id alone. The .ct carries symbols, not ids, so the ids have to come from
 * the descriptor - and by the same rule cd2h.awk follows, or a catalog would
 * disagree with the header compiled into the program and mistranslate
 * everything from the first divergence on.
 *
 * FILE FORMAT, established by taking apart real CatComp output (the sixteen
 * catalogs shipped with wet 7.0) rather than from a specification:
 *
 *   FORM <size> CTLG
 *     FVER <n>  the "## version" line verbatim, NUL terminated
 *     LANG <n>  the "## language" value, NUL terminated
 *     CSET 32   big-endian codeset number, then 28 zero bytes
 *     STRS <n>  repeated: BE32 id, BE32 length, <length> bytes including the
 *               terminating NUL, then padding so that 8 + length is a
 *               multiple of FOUR
 *
 * Note the two different paddings: IFF chunks are padded to even, but the
 * entries inside STRS are padded to four. Both are inside the enclosing
 * length. Verified against catalogs in ISO-8859-1, -2 and -7.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#define MAX_STRINGS 2048
#define MAX_LINE    8192

typedef struct {
	char  *sym;
	long   id;
	char  *text;		/* from the .ct, NULL when untranslated */
	size_t len;		/* bytes in text, excluding the NUL */
} Entry;

static Entry	 entries[MAX_STRINGS];
static int	 nentries;

static char	 version[MAX_LINE] = "";
static char	 language[MAX_LINE] = "";
static long	 codeset = 0;

static const char *me = "ct2catalog";

static void
die(const char *fmt, ...)
{
	va_list ap;
	fprintf(stderr, "%s: ", me);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(2);
}

static void *
xmalloc(size_t n)
{
	void *p = malloc(n);
	if(!p)
		die("out of memory");
	return p;
}

/* Strip the trailing newline, and any CR that came with it. */
static void
chomp(char *s)
{
	size_t n = strlen(s);
	while(n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r'))
		s[--n] = '\0';
}

/* The escapes CatComp understands. Returns the decoded length; the result is
 * NUL terminated as well, but may itself contain NULs via \0. */
static size_t
unescape(const char *src, char *dst)
{
	char *out = dst;

	while(*src)
	{
		if(*src != '\\')
		{
			*out++ = *src++;
			continue;
		}

		src++;

		switch(*src)
		{
			case 'n':  *out++ = '\n'; src++; break;
			case 't':  *out++ = '\t'; src++; break;
			case 'r':  *out++ = '\r'; src++; break;
			case 'b':  *out++ = '\b'; src++; break;
			case 'f':  *out++ = '\f'; src++; break;
			case 'v':  *out++ = '\v'; src++; break;
			case 'e':  *out++ = 27;   src++; break;
			case 'a':  *out++ = 7;    src++; break;
			case '\\': *out++ = '\\'; src++; break;
			case '"':  *out++ = '"';  src++; break;
			case '\'': *out++ = '\''; src++; break;
			case '\0': *out++ = '\\'; break;	/* trailing backslash */

			/* \xNN. FlexCat writes these, and some translations use
			   \x00 to spell the terminator out explicitly. */
			case 'x':
			case 'X':
			{
				int v = 0, n = 0;
				src++;
				while(n < 2 && isxdigit((unsigned char)*src))
				{
					int c = (unsigned char)*src;
					v = v * 16 + (isdigit(c) ? c - '0'
						: (tolower(c) - 'a' + 10));
					src++;
					n++;
				}
				if(n == 0)
				{
					*out++ = '\\';
					*out++ = 'x';
				}
				else
					*out++ = (char)v;
				break;
			}

			default:
				if(*src >= '0' && *src <= '7')
				{
					int v = 0, n = 0;
					while(n < 3 && *src >= '0' && *src <= '7')
					{
						v = v * 8 + (*src - '0');
						src++;
						n++;
					}
					*out++ = (char)v;
				}
				else
				{
					/* Unknown escape: keep it as written, which is
					   what a translator most likely meant. */
					*out++ = '\\';
					*out++ = *src++;
				}
				break;
		}
	}

	*out = '\0';
	return (size_t)(out - dst);
}

/* A line introducing a string: MSG_NAME, optionally followed by (spec). */
static int
split_id_line(const char *line, char *sym, char *spec)
{
	const char *p = line;
	char *q;

	if(strncmp(p, "MSG_", 4) != 0)
		return 0;

	q = sym;
	while(*p && !isspace((unsigned char)*p) && *p != '(')
		*q++ = *p++;
	*q = '\0';

	while(*p && isspace((unsigned char)*p))
		p++;

	spec[0] = '\0';

	if(*p == '(')
	{
		p++;
		q = spec;
		while(*p && *p != ')')
			*q++ = *p++;
		*q = '\0';
	}

	return 1;
}

/* Ids follow cd2h.awk, which follows CatComp: an empty spec means "previous
 * id + 1" starting at 0, a leading number pins an absolute id, and +n skips
 * forward. Keeping the three in step is the whole point. */
static long
next_id(const char *spec, long *nextid)
{
	char first[MAX_LINE];
	const char *slash = strchr(spec, '/');
	size_t n = slash ? (size_t)(slash - spec) : strlen(spec);

	if(n >= sizeof(first))
		n = sizeof(first) - 1;
	memcpy(first, spec, n);
	first[n] = '\0';

	if(first[0] == '+')
	{
		char *end;
		long skip = strtol(first + 1, &end, 10);
		if(*end != '\0' || skip < 0)
			die("id spec \"%s\" is not +number", first);
		*nextid += skip;
	}
	else if(isdigit((unsigned char)first[0]))
	{
		char *end;
		long want = strtol(first, &end, 10);
		if(*end != '\0')
			die("id spec \"%s\" is not a number", first);
		if(want < *nextid)
			die("id %ld is already taken - ids must not go backwards", want);
		*nextid = want;
	}
	else if(first[0] != '\0')
		die("id spec \"%s\" is neither empty, a number, nor +number", first);

	return (*nextid)++;
}

static void
read_descriptor(const char *path)
{
	FILE *f = fopen(path, "rb");
	char line[MAX_LINE], sym[MAX_LINE], spec[MAX_LINE];
	long nextid = 0;

	if(!f)
		die("cannot open %s", path);

	while(fgets(line, sizeof(line), f))
	{
		chomp(line);

		if(line[0] == ';' || line[0] == '#')
			continue;

		if(!split_id_line(line, sym, spec))
			continue;

		/* cd2h.awk only counts a descriptor line that carries an (spec).
		   Counting one that does not would shift every id after it, and
		   the catalogs would disagree with the header the program was
		   linked against - which nothing would report. */
		if(!strchr(line, '('))
			continue;

		if(nentries >= MAX_STRINGS)
			die("more than %d strings", MAX_STRINGS);

		entries[nentries].sym  = strdup(sym);
		entries[nentries].id   = next_id(spec, &nextid);
		entries[nentries].text = NULL;
		nentries++;

		/* Skip the descriptor's own English text, continuations and all.
		   Only the symbol and the id matter here. */
		while(fgets(line, sizeof(line), f))
		{
			size_t n;
			chomp(line);
			n = strlen(line);
			if(n == 0 || line[n - 1] != '\\')
				break;
		}
	}

	fclose(f);
}

static Entry *
find(const char *sym)
{
	int i;
	for(i = 0 ; i < nentries ; i++)
		if(strcmp(entries[i].sym, sym) == 0)
			return &entries[i];
	return NULL;
}

static void
read_translation(const char *path)
{
	FILE *f = fopen(path, "rb");
	char line[MAX_LINE], sym[MAX_LINE], spec[MAX_LINE];

	if(!f)
		die("cannot open %s", path);

	while(fgets(line, sizeof(line), f))
	{
		chomp(line);

		if(strncmp(line, "## version", 10) == 0)
		{
			const char *p = line + 10;
			while(*p && isspace((unsigned char)*p))
				p++;
			strncpy(version, p, sizeof(version) - 1);
			continue;
		}

		if(strncmp(line, "## language", 11) == 0)
		{
			const char *p = line + 11;
			while(*p && isspace((unsigned char)*p))
				p++;
			strncpy(language, p, sizeof(language) - 1);
			continue;
		}

		if(strncmp(line, "## codeset", 10) == 0)
		{
			codeset = atol(line + 10);
			continue;
		}

		if(line[0] == ';' || line[0] == '#')
			continue;

		if(split_id_line(line, sym, spec))
		{
			Entry *e = find(sym);
			char raw[MAX_LINE];
			char *decoded;
			size_t len;

			if(!fgets(line, sizeof(line), f))
				break;
			chomp(line);

			/* A continuation backslash joins the next line, as in the
			   descriptor. */
			strncpy(raw, line, sizeof(raw) - 1);
			raw[sizeof(raw) - 1] = '\0';
			while(*raw && raw[strlen(raw) - 1] == '\\')
			{
				char more[MAX_LINE];
				raw[strlen(raw) - 1] = '\0';
				if(!fgets(more, sizeof(more), f))
					break;
				chomp(more);
				if(strlen(raw) + strlen(more) > sizeof(raw) - 1)
					die("%s: %s is longer than %d characters once its "
					    "continuations are joined - it would have been "
					    "shipped truncated", path, sym, (int)sizeof(raw) - 1);
				strncat(raw, more, sizeof(raw) - strlen(raw) - 1);
			}

			if(!e)
				die("%s: %s is not in the descriptor - a typo here "
				    "would silently drop that translation", path, sym);

			decoded = xmalloc(strlen(raw) * 2 + 2);
			len = unescape(raw, decoded);

			/* An empty translation means "not translated"; locale would
			   fall back to the built-in anyway, and CatComp leaves it out. */
			if(len == 0)
			{
				free(decoded);
				continue;
			}

			/* A translation that already ends in a NUL - some tools
			   spell the terminator out as \x00 - must not be given a
			   second one when the entry is written. */
			while(len > 0 && decoded[len - 1] == '\0')
				len--;

			if(len == 0)
			{
				free(decoded);
				continue;
			}

			e->text = decoded;
			e->len  = len;
		}
	}

	fclose(f);
}

/* ------------------------------------------------------------------ IFF */

static void
put32(FILE *f, unsigned long v)
{
	fputc((int)((v >> 24) & 0xFF), f);
	fputc((int)((v >> 16) & 0xFF), f);
	fputc((int)((v >>  8) & 0xFF), f);
	fputc((int)( v        & 0xFF), f);
}

/* IFF chunks are padded to even. */
static void
put_chunk(FILE *f, const char *id, const void *data, size_t len)
{
	fwrite(id, 1, 4, f);
	put32(f, (unsigned long)len);
	fwrite(data, 1, len, f);
	if(len & 1)
		fputc(0, f);
}

static size_t
chunk_size(size_t len)
{
	return 8 + len + (len & 1);
}

int
main(int argc, char **argv)
{
	FILE *out;
	unsigned char cset[32];
	size_t strs_len = 0, form_len;
	int i;

	if(argc != 4)
	{
		fprintf(stderr, "usage: %s <descriptor.cd> <translation.ct> <out.catalog>\n",
			argv[0]);
		return 1;
	}

	read_descriptor(argv[1]);
	read_translation(argv[2]);

	/* Every file in locale/ carries a "## language" line, so this is a
	   safety net rather than a path anything takes today. The drawer name
	   the build uses is the .ct file name in any case - see the Makefile -
	   and install/Install copies it to the language name. */
	if(!language[0])
	{
		const char *base = strrchr(argv[2], '/');
		char *dot;

		base = base ? base + 1 : argv[2];
		strncpy(language, base, sizeof(language) - 1);
		if((dot = strrchr(language, '.')) != NULL)
			*dot = '\0';

		fprintf(stderr, "%s: %s has no \"## language\" line, assuming \"%s\"\n",
			me, argv[2], language);
	}

	/* Entries inside STRS are padded to four, not to two. */
	for(i = 0 ; i < nentries ; i++)
		if(entries[i].text)
		{
			size_t n = 8 + entries[i].len + 1;
			strs_len += n + ((4 - (n & 3)) & 3);
		}

	if(strs_len == 0)
		die("%s translates nothing", argv[2]);

	memset(cset, 0, sizeof(cset));
	cset[0] = (unsigned char)((codeset >> 24) & 0xFF);
	cset[1] = (unsigned char)((codeset >> 16) & 0xFF);
	cset[2] = (unsigned char)((codeset >>  8) & 0xFF);
	cset[3] = (unsigned char)( codeset        & 0xFF);

	form_len = 4;					/* "CTLG" */
	if(version[0])
		form_len += chunk_size(strlen(version) + 1);
	form_len += chunk_size(strlen(language) + 1);
	form_len += chunk_size(sizeof(cset));
	form_len += chunk_size(strs_len);

	if(!(out = fopen(argv[3], "wb")))
		die("cannot write %s", argv[3]);

	fwrite("FORM", 1, 4, out);
	put32(out, (unsigned long)form_len);
	fwrite("CTLG", 1, 4, out);

	if(version[0])
		put_chunk(out, "FVER", version, strlen(version) + 1);
	put_chunk(out, "LANG", language, strlen(language) + 1);
	put_chunk(out, "CSET", cset, sizeof(cset));

	fwrite("STRS", 1, 4, out);
	put32(out, (unsigned long)strs_len);

	for(i = 0 ; i < nentries ; i++)
	{
		if(entries[i].text)
		{
			size_t len = entries[i].len + 1;	/* the NUL travels too */
			size_t n = 8 + len;
			size_t pad = (4 - (n & 3)) & 3;

			put32(out, (unsigned long)entries[i].id);
			put32(out, (unsigned long)len);
			fwrite(entries[i].text, 1, len, out);
			while(pad--)
				fputc(0, out);
		}
	}

	if(strs_len & 1)
		fputc(0, out);

	if(ferror(out))
		die("error writing %s", argv[3]);

	fclose(out);
	return 0;
}
