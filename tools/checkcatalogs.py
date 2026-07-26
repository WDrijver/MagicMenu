# -*- coding: utf-8 -*-
"""Acceptance test for tools/ct2catalog.

Checks the two things that actually matter:
  1. the catalog is structurally sound IFF - sizes consistent, STRS entries
     4-aligned and each string NUL terminated
  2. every id in it is the id cd2h.awk gives the same symbol, i.e. the
     catalog agrees with the header the program was compiled against, and
     the text is the .ct text with escapes decoded
"""
import io, re, struct, glob, os, sys

REPO = os.environ.get('MAGICMENU', os.getcwd().rstrip('/') + '/')
ENC = {'polski': 'iso-8859-2', 'czech': 'iso-8859-2',
       'slovak': 'iso-8859-2', 'magyar': 'iso-8859-2',
       'turkce': 'iso-8859-9', 'greek': 'iso-8859-7'}

SIMPLE = {'n': '\n', 't': '\t', 'r': '\r', 'b': '\b', 'f': '\f',
          'v': '\v', 'e': '\x1b', 'a': '\x07',
          '\\': '\\', '"': '"', "'": "'"}


def unesc(s):
    out = []
    i = 0
    while i < len(s):
        if s[i] != '\\':
            out.append(s[i]); i += 1; continue
        i += 1
        if i >= len(s):
            out.append('\\'); break
        c = s[i]
        if c in SIMPLE:
            out.append(SIMPLE[c]); i += 1
        elif c in 'xX':
            i += 1; v = ''
            while len(v) < 2 and i < len(s) and s[i] in '0123456789abcdefABCDEF':
                v += s[i]; i += 1
            out.append(chr(int(v, 16)) if v else '\\x')
        elif c in '01234567':
            v = ''
            while len(v) < 3 and i < len(s) and s[i] in '01234567':
                v += s[i]; i += 1
            out.append(chr(int(v, 8)))
        else:
            out.append('\\' + c); i += 1
    return ''.join(out)


def parse(path):
    b = io.open(path, 'rb').read()
    assert b[:4] == b'FORM', 'not IFF'
    assert b[8:12] == b'CTLG', 'not CTLG'
    assert 8 + struct.unpack('>I', b[4:8])[0] == len(b), 'FORM size wrong'
    out, hdr, off = {}, {}, 12
    while off < len(b) - 8:
        cid = b[off:off + 4]
        clen = struct.unpack('>I', b[off + 4:off + 8])[0]
        d = b[off + 8:off + 8 + clen]
        if cid == b'STRS':
            o = 0
            while o + 8 <= len(d):
                sid, slen = struct.unpack('>II', d[o:o + 8])
                s = d[o + 8:o + 8 + slen]
                assert s.endswith(b'\x00'), 'id %d not terminated' % sid
                out[sid] = s[:-1]
                o += 8 + slen + ((-(8 + slen)) % 4)
            assert o == len(d), 'STRS has %d trailing bytes' % (len(d) - o)
        else:
            hdr[cid.decode()] = d
        off += 8 + clen + (clen & 1)
    return hdr, out


rc = os.system("cd %s && LC_ALL=C awk -v SRC=locale/MagicMenu.cd "
               "-f tools/cd2h.awk locale/MagicMenu.cd > /tmp/hdr.h" % REPO)
if rc != 0:
    sys.stderr.write('cd2h.awk failed (status %d) - the id table would be '
                     'empty and every check below would pass vacuously\n' % rc)
    raise SystemExit(2)
hdr_h = io.open('/tmp/hdr.h', encoding='latin-1').read()
ids = dict((m.group(1), int(m.group(2)))
           for m in re.finditer(r'^#define (MSG_[A-Z0-9_]+)\s+(\d+)', hdr_h, re.M))
if not ids:
    sys.stderr.write('cd2h.awk produced no ids at all\n')
    raise SystemExit(2)
print('cd2h.awk assigns %d ids' % len(ids))

lang2 = {}
for f in sorted(glob.glob(REPO + 'locale/*.ct')):
    stem = os.path.basename(f)[:-3]
    enc = ENC.get(stem, 'iso-8859-1')
    txt = io.open(f, encoding=enc, newline='').read()
    m = re.search(r'^## language[ \t]*(.*)$', txt, re.M)
    nm = m.group(1).strip() if (m and m.group(1).strip()) else stem
    lang2[nm.encode(enc)] = (f, enc, stem)

bad = tot = 0
for p in sorted(glob.glob(REPO.encode() + b'release/Catalogs/*/MagicMenu.catalog')):
    # Match on the LANG chunk inside the file, not on the directory name:
    # WSL mangles non-ASCII names (français, čeština) on the Windows drive.
    try:
        probe_hdr, _ = parse(p)
    except AssertionError as e:
        print('  %-12s STRUCTURE FAILED: %s' % (p, e)); bad += 1; continue
    lang = probe_hdr.get('LANG', b'').rstrip(b'\0')
    if lang not in lang2:
        print('  %-12s LANG %r matches no .ct' % (p.split(b'/')[-2], lang))
        bad += 1
        continue
    f, enc, stem = lang2[lang]
    lines = io.open(f, encoding=enc, newline='').read().split('\n')
    ct = {}
    for i, l in enumerate(lines):
        m = re.match(r'^(MSG_[A-Z0-9_]+)', l)
        if not (m and i + 1 < len(lines)):
            continue
        # A trailing backslash continues the string on the next line, the
        # same rule tools/ct2catalog.c and tools/cd2h.awk follow.
        raw = lines[i + 1]
        j = i + 1
        while raw.endswith('\\') and j + 1 < len(lines):
            raw = raw[:-1] + lines[j + 1]
            j += 1
        if raw.strip():
            ct[m.group(1)] = unesc(raw)

    try:
        hdr, cat = parse(p)
    except AssertionError as e:
        print('  %-12s STRUCTURE FAILED: %s' % (stem, e)); bad += 1; continue

    errs = []
    for sym, txt in ct.items():
        if sym not in ids:
            continue
        i = ids[sym]
        want = txt.rstrip('\0').encode(enc)
        if not want:
            continue
        if i not in cat:
            errs.append('%s id=%d missing' % (sym, i))
        elif cat[i] != want:
            errs.append('%s id=%d %r != %r' % (sym, i, cat[i][:24], want[:24]))

    langchunk = hdr.get('LANG', b'').rstrip(b'\0')
    if 'CSET' not in hdr:
        errs.append('no CSET chunk')
    # The drawer name is what locale.library looks a catalog up by. Ours are
    # named after the .ct file on purpose - see the Makefile - and
    # install/Install copies them to the real language name, so the check is
    # that the two agree about the file name, not about the language.
    drawer = p.split(b'/')[-2].decode('ascii', 'replace')
    if drawer != stem:
        errs.append('drawer %r is not the .ct name %r' % (drawer, stem))
    ok = (not errs) and langchunk == lang
    print('  %-12s %-11s %3d strings  %s'
          % (stem, enc, len(cat), 'OK' if ok else 'FAIL ' + str(errs[:1])))
    bad += len(errs)
    tot += len(cat)

if tot == 0:
    sys.stderr.write('no catalogs were found under %s - nothing was checked, '
                     'which is not the same as everything being right\n'
                     % (REPO + 'release/Catalogs'))
    raise SystemExit(2)
print('%d strings checked, %d mismatches' % (tot, bad))
sys.exit(1 if bad else 0)
