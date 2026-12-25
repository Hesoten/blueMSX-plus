#!/usr/bin/env python3
"""Check that page/en.js has a translation of every text of the page, and no unused one.

    check_lang.py            lists the errors
    check_lang.py --words    lists the texts of the page

The texts are the Japanese strings in the scripts and the texts and labels in the HTML. Scripts pass each
string to T(). A string that is passed later has the comment "T later" on its line, or on the first line of the
table it is in. Strings that are the same in all languages have the comment "not for T".
Copyright (C) 2026 Hesoten
SPDX-License-Identifier: BSD-3-Clause"""
import re, sys
from html.parser import HTMLParser
from pathlib import Path

here = Path(__file__).resolve().parent
JAPANESE = re.compile('[\u3000-\u30ff\u4e00-\u9fff\uff00-\uffef]')
STRING = r"'((?:[^'\\\n]|\\.)*)'"
unquote = lambda s: re.sub(r'\\(.)', lambda m: '\n' if m[1] == 'n' else m[1], s)


class Words(HTMLParser):
    def __init__(self):
        super().__init__()
        self.found, self.inside = [], ''

    def handle_starttag(self, tag, attrs):
        self.inside = tag
        if tag != 'meta':
            self.found += [v for k, v in attrs if v and k in ('aria-label', 'data-title', 'label', 'alt', 'title', 'placeholder')]

    def handle_data(self, text):
        if self.inside not in ('style', 'script'):
            self.found.append(text.strip())


used = {}
for f in [here / 'page/index.html', here / 'site/help.html']:
    p = Words()
    p.feed(f.read_text(encoding='utf-8'))
    used.update({w: f.name for w in p.found if JAPANESE.search(w)})
bad = []
for f in [*sorted((here / 'page').glob('*.js')), here / 'site/install.js']:
    if f.name in ('en.js', 'lang.js', 'check.js'):
        continue
    end = ''            # start of the last line of the table, or '' outside a table
    for n, line in enumerate(f.read_text(encoding='utf-8').split('\n'), 1):
        line, _, comment = re.sub(r'(^|\s)//', '\0', line, count=1).partition('\0')
        line = line.rstrip()
        later = end or 'T later' in comment
        if end and line.startswith(end):
            end = ''
        elif 'T later' in comment and line.endswith(('[', '{')):
            end = re.match(' *', line)[0] + {'[': ']', '{': '}'}[line[-1]]
        if 'not for T' in comment:
            continue
        for w in map(unquote, re.findall(STRING, line)):
            if JAPANESE.search(w):
                used[w] = f'{f.name}:{n}'
        for m in re.finditer(STRING, line):
            if JAPANESE.search(m[1]) and not later and not re.search(r'\b(T|tell)\((\w+ \? )?$', line[:m.start()]):
                bad.append(f'{f.name}:{n}: {m[0]} is not in T()')
        if JAPANESE.search(re.sub(STRING, '', line)):
            bad.append(f'{f.name}:{n}: Japanese outside a plain string')

if '--words' in sys.argv:
    print('\n'.join(used))
    sys.exit()
text = (here / 'page/en.js').read_text(encoding='utf-8')
english = [unquote(w) for w in re.findall(r'^  ' + STRING + ':', text, re.M)]
for ja, en in re.findall(r'^  ' + STRING + r':\s+' + STRING + r',?$', text, re.M):
    if set(re.findall(r'\{\d\}', ja)) != set(re.findall(r'\{\d\}', en)):
        bad.append(f'en.js: other values in {ja!r}')
bad += [f'{at}: no English for {w!r}' for w, at in used.items() if w not in english]
bad += [f'en.js: {w!r} is not on the page' for w in english if w not in used]
bad += [f'en.js: {w!r} twice' for w in set(english) if english.count(w) > 1]
if bad:
    sys.exit('\n'.join(bad))
