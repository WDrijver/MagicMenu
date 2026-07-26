# cd2h.awk - generate a CatComp-compatible C header from a .cd catalog descriptor.
#
# Replaces `catcomp <file>.cd cfile <file>.h nocode noblock`, which cannot run on
# a modern host because the NDK CatComp is an AmigaOS binary.
#
# Emits the three sections the sources expect, gated exactly as CatComp gates them:
#   CATCOMP_NUMBERS  -> #define MSG_x <id>          (src/misc.c)
#   CATCOMP_STRINGS  -> #define MSG_x_STR "text"
#   CATCOMP_ARRAY    -> CatCompArray[]              (src/main.c, src/edit.c)
#
# Ids follow CatComp: `(//)` means "previous id + 1" starting at 0, `(136//)`
# pins an absolute id, and `(+3//)` skips forward. The last two exist precisely
# so a descriptor can grow in the middle without renumbering - which matters
# because locale.library matches a compiled .catalog by id alone, so a shifted
# id silently mistranslates every string from that point on. New strings should
# still be APPENDED whenever possible; pin an id only when a string genuinely
# has to sit elsewhere in the file.

BEGIN { n = 0; want = 0; nextid = 0 }

/^[;#]/  { next }                       # comment
/^[ \t]*$/ { if (!want) next }          # blank outside a pending string

want == 1 {
    # A trailing backslash continues the string on the next line. Strip only
    # that marker; escapes such as the \n in "...(%s)\n\" must survive.
    s = $0
    while (s ~ /\\$/) {
        s = substr(s, 1, length(s) - 1)
        if ((getline cont) <= 0) break
        s = s cont
    }
    str[n] = s
    n++
    want = 0
    next
}

/^MSG_[A-Za-z0-9_]+[ \t]*\(/ {
    line = $0
    sub(/^MSG_/, "", line)
    sym = line
    sub(/[ \t]*\(.*$/, "", sym)

    spec = line
    sub(/^[^(]*\(/, "", spec)
    sub(/\).*$/, "", spec)
    split(spec, part, "/")
    if (part[1] ~ /^\+[0-9]+$/) {
        nextid += substr(part[1], 2) + 0
    }
    else if (part[1] ~ /^[0-9]+$/) {
        if (part[1] + 0 < nextid) {
            printf("cd2h: MSG_%s pins id %s but %d is already taken - ids must not go backwards\n", sym, part[1], part[1] + 0) > "/dev/stderr"
            exit 2
        }
        nextid = part[1] + 0
    }
    else if (part[1] != "") {
        printf("cd2h: MSG_%s has an id spec \"%s\" that is neither empty, a number, nor +number\n", sym, part[1]) > "/dev/stderr"
        exit 2
    }

    name[n] = "MSG_" sym
    id[n]   = nextid
    nextid++
    want = 1
    next
}

END {
    if (want) { print "cd2h: descriptor ends with a symbol that has no string" > "/dev/stderr"; exit 2 }

    print "/* Generated from " SRC " by cd2h.awk - do not edit. */"
    print "#ifndef MAGICMENU_CATALOG_H"
    print "#define MAGICMENU_CATALOG_H 1"
    print ""
    print "#ifndef EXEC_TYPES_H"
    print "#include <exec/types.h>"
    print "#endif"
    print ""
    print "#ifdef CATCOMP_ARRAY"
    print "#ifndef CATCOMP_NUMBERS"
    print "#define CATCOMP_NUMBERS"
    print "#endif"
    print "#ifndef CATCOMP_STRINGS"
    print "#define CATCOMP_STRINGS"
    print "#endif"
    print "#endif"
    print ""
    print "#ifdef CATCOMP_NUMBERS"
    for (i = 0; i < n; i++) printf("#define %-44s %d\n", name[i], id[i])
    print "#endif /* CATCOMP_NUMBERS */"
    print ""
    print "#ifdef CATCOMP_STRINGS"
    for (i = 0; i < n; i++) {
        s = str[i]
        gsub(/"/, "\\\"", s)
        printf("#define %-44s \"%s\"\n", name[i] "_STR", s)
    }
    print "#endif /* CATCOMP_STRINGS */"
    print ""
    print "#ifdef CATCOMP_ARRAY"
    print "struct CatCompArrayType"
    print "{"
    print "\tLONG   cca_ID;"
    print "\tSTRPTR cca_Str;"
    print "};"
    print ""
    print "static const struct CatCompArrayType CatCompArray[] ="
    print "{"
    for (i = 0; i < n; i++)
        printf("\t{ %-44s (STRPTR) %s },\n", name[i] ",", name[i] "_STR")
    print "};"
    print "#endif /* CATCOMP_ARRAY */"
    print ""
    print "#endif /* MAGICMENU_CATALOG_H */"

    printf("cd2h: %d strings, ids 0..%d\n", n, nextid - 1) > "/dev/stderr"
}
