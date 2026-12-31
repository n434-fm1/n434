#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""n434.html: the pages for playing live, sounds, patterns, rhythms, the song, the set list, backup and MIDI files and the cheat sheet in one, with tabs.   python3 tools/n434/page/make.py [check]
Each page stays as it is and also works by itself. Here it gets a panel and a script of its own, and its ids get the name of the tab in front.
What several pages share is in common/: change it there. In a page it stands between COMMON <file> and COMMON END, and this puts it there again."""
import hashlib, pathlib, re, sys
HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]

def cut(t, a, b):
    i = t.index(a) + len(a)
    return t[i:t.index(b, i)]

def common(tab):
    """the shared pieces in this page, as they are in common/"""
    f = ROOT / f'n434-{tab}.html'
    t = f.read_text(encoding='utf-8')
    new = re.sub(r'(?m)(^ *(?://|/\*) COMMON (\w+\.\w+)(?: \*/)?\n).*?(^ *(?://|/\*) COMMON END)', lambda m: m[1] + (HERE / 'common' / m[2]).read_text(encoding='utf-8') + m[3], t, flags=re.S)
    if new == t: return
    if 'check' in sys.argv: sys.exit(f'{f.name}: not as in common/: python3 tools/n434/page/make.py')
    f.write_text(new, encoding='utf-8')

def part(tab):
    t = (ROOT / f'n434-{tab}.html').read_text(encoding='utf-8')
    css, body, js = cut(t, '<style>', '</style>'), cut(t, '<body>', '<script>'), cut(t, '<script>', '</script>')
    ids = re.findall(r'\bid="([^"]+)"', body)
    assert len(ids) == len(set(ids)), 'an id twice'
    body = re.sub(r'\b(id|for|aria-labelledby)="([^"]+)"', lambda m: f'{m[1]}="{tab}_{m[2]}"', body)
    body = re.sub(r'<h2>\d+\. ', '<h2>', body)
    css = re.sub(r'/\*.*?\*/', '', css, flags=re.S)
    base = re.search(r':root \{.*?\}', css, re.S)[0]
    css = re.sub(r'(?m)^  (:root|html|\*|body) \{.*?\}\n', '', css, flags=re.S)       # (those are of the whole page)
    css = re.sub('#(' + '|'.join(map(re.escape, sorted(ids, key=len, reverse=True))) + r')\b(?![^{}]*;)', lambda m: f'#{tab}_{m[1]}', css)
    find = "const $ = id => document.getElementById(id)"
    assert js.count(find) == 1
    js = js.replace(find, f"const $ = id => document.getElementById('{tab}_' + id)")
    midi = 'navigator.requestMIDIAccess({ sysex: true })'
    assert js.count(midi) == 1
    js = js.replace(midi, 'midiForTab()')                                                      # (one question for permission, not one for each tab)
    return base, f'  #t_{tab} {{\n{css.strip(chr(10))}\n    .both {{ display:block; }}\n  }}', f'<div id="t_{tab}" role="tabpanel" aria-labelledby="b_{tab}" hidden>{body}</div>', f'<script>\n{{\n{js.strip()}\n}}\n</script>'

TABS = ('cockpit', 'sounds', 'roll', 'grid', 'song', 'setlist', 'backup', 'midi')
for t in TABS: common(t)
parts = [part(t) for t in TABS]
cheat = (HERE / 'cheat-sheet.html').read_text(encoding='utf-8')
ccss, cbody = cut(cheat, '<style>', '</style>'), cut(cheat, '<body>', '</body>')
assert '<script' not in cheat and '</template' not in cheat
ccss = re.sub(r'(?m)^@page\{.*?\}\n', '', ccss).replace(':root{', ':host{').replace('html{', ':host{')       # (it stands in the page with styles of its own; @page is in shell.html)
cheat = f'<style>{ccss}@media screen{{:host(.night) .pg{{filter:invert(.91) hue-rotate(180deg)}}:host(.night) img{{filter:invert(1) hue-rotate(180deg)}}}}</style>{cbody}'
page = (HERE / 'shell.html').read_text(encoding='utf-8')
base = '  ' + parts[0][0] + '\n  html { overflow-y:scroll; scrollbar-color:var(--slot) var(--bar); }\n  * { box-sizing:border-box; }'
for key, val in {'BASE': base, 'STYLES': '\n'.join(p[1] for p in parts), 'PANELS': '\n'.join(p[2] for p in parts), 'SCRIPTS': '\n'.join(p[3] for p in parts), 'CHEAT': cheat}.items():
    assert page.count(f'@{key}@') == 1
    page = page.replace(f'@{key}@', val)
num, making = re.search(r'(?m)^## (\S+)( \(in the making\))?', (ROOT / 'CHANGELOG.md').read_text(encoding='utf-8')).groups()
assert f"const PAGE = 'N434 {num}';" in page, 'the version in n434-backup.html'
build = hashlib.sha256(page.encode()).hexdigest()[:6]                                       # (another page, another build: easy to tell apart on a screenshot)
page = page.replace('@VERSION@', num + (' test' if making else '')).replace('@BUILD@', build)
out = ROOT / 'n434.html'
if 'check' in sys.argv:
    sys.exit(0 if out.read_text(encoding='utf-8') == page else 'n434.html is not up to date: python3 tools/n434/page/make.py')
out.write_text(page, encoding='utf-8')
print(f'{out.name}: {len(page)} characters')
