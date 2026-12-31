# Makes the README's test count (docs/tests.svg) and the test list between the TESTS markers in README.md, from docs/tests.tsv
# (the test sheet's rows: sheet, id, status, name). Export the sheet again into tests.tsv, then run:  python docs/tests.py
import os, html, collections

here = os.path.dirname(os.path.abspath(__file__))
rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(here, 'tests.tsv'), encoding='utf-8')][1:]
rows = [r for r in rows if r[2] != 'Removed']  # features taken out of the mod: no test left to do
DONE, PENDING = ('Done',), ('To test', 'Partly', 'Fails', 'Not built yet')
total = len(rows)
done = [r for r in rows if r[2] in DONE]
pending = [r for r in rows if r[2] in PENDING]
count = collections.Counter(r[2] for r in rows)

def svg():
    W, pad, H = 880, 40, 200
    bar = W - 2 * pad
    out, x = [], pad
    for n, fill in ((len(done), '#4fc4c2'), (count['Partly'], '#f2c33d'), (count['Fails'], '#e8695f'),
                    (count['To test'] + count['Not built yet'], '#fff1ec')):
        w = bar * n / total if total else 0
        if w: out.append(f'<rect x="{x:.1f}" y="130" width="{w:.1f}" height="26" fill="{fill}"/>')
        x += w
    nums = [(total, 'tests in all'), (len(done), 'finished'), (len(pending), 'pending')]
    for k, (n, word) in enumerate(nums):
        tx = pad + k * 280
        out.append(f'<text x="{tx}" y="{pad + 50}" class="n">{n}</text><text x="{tx}" y="{pad + 78}" class="w">{word}</text>')
    sub = f'pending: {count["To test"]} to test, {count["Partly"]} partly, {count["Fails"]} failing'
    out.append(f'<text x="{pad}" y="182" class="s">{html.escape(sub)}</text>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" '
            f'aria-label="{total} tests, {len(done)} finished, {len(pending)} pending">'
            '<style>.n{font:700 44px system-ui,Segoe UI,sans-serif;fill:#fff1ec}.w{font:500 16px system-ui,Segoe UI,sans-serif;fill:#fff1ec}'
            '.s{font:400 14px system-ui,Segoe UI,sans-serif;fill:#fff1ec}</style>'
            f'<rect width="{W}" height="{H}" rx="10" fill="#8f2f2b"/>' + ''.join(out) + '</svg>\n')

def markdown():
    md = [f'**{total} tests** in all: **{len(done)} finished** and **{len(pending)} pending** ({count["To test"]} to test, '
          f'{count["Partly"]} partly working, {count["Fails"]} failing). Each new build adds tests for what it changed, and every menu '
          'row has one of its own.', '',
          '<p align="center"><img src="docs/tests.svg" alt="Test count" width="100%"></p>', '']
    for title, mark, items in (('Pending', '⬜', pending), ('Finished', '🟩', done)):
        md += ['<details>', f'<summary><b>{mark} {title}: {len(items)}</b></summary>', '']
        for sheet, label in (('Newest builds', 'Newest builds'), ('Menu features', 'Menu features')):
            part = [r for r in items if r[0] == sheet]
            if not part: continue
            md += [f'**{label}** ({len(part)})', '']
            md += [f'- {r[1]} {r[3]}' + ('' if r[2] in DONE + ('To test',) else f' *({r[2].lower()})*') for r in part]
            md += ['']
        md += ['</details>', '']
    return '\n'.join(md)

open(os.path.join(here, 'tests.svg'), 'w', encoding='utf-8').write(svg())
readme = os.path.join(here, '..', 'README.md')
t = open(readme, encoding='utf-8').read()
a, b = '<!-- TESTS START: made by docs/tests.py -->', '<!-- TESTS END -->'
t = t[:t.index(a) + len(a)] + '\n' + markdown() + t[t.index(b):]
open(readme, 'w', encoding='utf-8').write(t)
print(total, 'tests,', len(done), 'finished,', len(pending), 'pending', dict(count))
