# -*- coding: utf-8 -*-
"""mkreadme - build install/MagicMenu.readme out of README.md.

The archive readme and the README on the repository used to be written
separately and drifted apart. There is one source now: README.md. This
prepends install/aminet-header.txt, which carries the machine-readable
Aminet fields, and renders the rest as plain text.

    make readme

Aminet wants lines no longer than 78 columns, terminated by a single LF.
Encoding is Latin-1, the Amiga's own, so names keep their accents.
"""
import io, os, re, sys, textwrap

R = os.environ.get('MAGICMENU', os.getcwd().rstrip('/') + '/')
SRC = R + 'README.md'
# One header, one body. Every header field sits on ONE line: Aminet's
# parser glues a wrapped continuation line to the wrong field - the 3.0
# package page lost two author names that way.
HEAD = R + 'install/aminet-header.txt'
OUT = R + 'install/MagicMenu.readme'
WIDTH = 76


def inline(t):
    """Strip the markdown that only makes sense on a web page."""
    t = re.sub(r'\[([^\]]+)\]\([^)]+\)', r'\1', t)     # [text](url)
    t = re.sub(r'\*\*([^*]+)\*\*', r'\1', t)           # bold
    t = re.sub(r'(?<!`)`([^`]+)`(?!`)', r'\1', t)      # code spans
    t = t.replace('&amp;', '&').replace('&lt;', '<').replace('&gt;', '>')
    return t


def render(md):
    out, para, bullet = [], [], []
    drop = [False]     # the tagline under the title belongs on the web page

    def flush_para():
        if para:
            if drop[0]:
                drop[0] = False
            else:
                out.append(textwrap.fill(' '.join(para), WIDTH))
                out.append('')
            del para[:]

    def flush_bullet():
        if bullet:
            out.append(textwrap.fill(' '.join(bullet), WIDTH,
                                     initial_indent='- ',
                                     subsequent_indent='  '))
            out.append('')      # or a heading follows with no blank line
            del bullet[:]

    for raw in md.split('\n'):
        line = raw.rstrip()

        if line.startswith('# '):
            drop[0] = True     # ...and so does the line right under it
            continue
        if line.startswith('<img'):
            continue

        if line.startswith('## ') or line.startswith('### '):
            flush_bullet(); flush_para()
            title = inline(line.lstrip('#').strip())
            if line.startswith('## '):
                # A date in brackets keeps the case it was written in;
                # only the heading itself is shouted.
                head, sep, rest = title.partition(' (')
                title = head.upper() + sep + rest
            out.append(title)
            out.append('')
            continue

        if line.startswith('- '):
            flush_para(); flush_bullet()
            bullet.append(inline(line[2:].strip()))
            continue

        if bullet and line.startswith('  '):
            bullet.append(inline(line.strip()))
            continue

        flush_bullet()

        if not line:
            flush_para()
            continue

        para.append(inline(line))

    flush_bullet(); flush_para()

    # collapse any run of blank lines to one, and separate blocks by two
    text = '\n'.join(out)
    text = re.sub(r'\n{3,}', '\n\n', text)
    return text.strip() + '\n'


md = io.open(SRC, encoding='utf-8', newline='').read()
head = io.open(HEAD, encoding='latin-1', newline='').read()
body = render(md)

# The tagline under the title becomes the first paragraph; the heading itself
# is gone, so start the body at the description proper.
text = head.rstrip('\n') + '\n\n' + body
io.open(OUT, 'w', encoding='latin-1', newline='\n').write(text)

bad = [(i + 1, len(l)) for i, l in enumerate(text.split('\n')) if len(l) > 78]
if bad:
    sys.stderr.write('mkreadme: lines over 78 columns: %r\n' % bad)
    raise SystemExit(1)
print('%s  (%d lines, longest %d)'
      % (OUT, text.count('\n'), max(len(l) for l in text.split('\n'))))
