# Makes the README's status cover (docs/status.svg) and the status list between the STATUS markers in README.md.
# Edit ITEMS, then run:  python docs/status.py
import os, html

F, C, P, N = 'f', 'c', 'p', 'n'
ITEMS = [  # (what players ask for, status)
    ("Fullness meter with temporary belly growth", F),
    ("Belly and body grow with fat level", F),
    ("Jiggle", F),
    ("Where weight goes first", F),
    ("Clothes fit for each garment", F),
    ("Heavier walk and posture", F),
    ("Idles and gestures", F),
    ("Breathing that matches the state", F),
    ("Sweat", F),
    ("Food coma", F),
    ("Visible fullness", F),
    ("Car suspension sags with weight", F),
    ("Small vehicles struggling", F),
    ("Mobility scooter at top sizes", F),
    ("Squeezing through doorways", F),
    ("Seating that fits the size", F),
    ("Ties into the game's own stats", F),
    ("Size as a play style", F),
    ("Vice City heat", F),
    ("People react", F),
    ("Pushing through crowds", F),
    ("Jason support", F),
    ("Works under larp", F),
    ("Physics and collision", F),
    ("Cosmetic-only switch", F),
    ("Body lock", F),
    ("Food that matters", F),
    ("Weight journal, scale and mirror", F),
    ("Face changes by stage", F),
    ("Landing bounce", F),
    ("Soft upper arms", F),
    ("Stomach that stretches over time", F),
    ("City people with their own weights", F),
    ("More big people in the city", F),
    ("Burps", F),
    ("Higher max than the top stage", F),
    ("Clothes tightness you can see", C),
    ("Tight clothes in play: seams strain and rip, the fit holds back, heat, seats", F),
    ("Sweat that soaks the clothes, and drinks that cool", F),
    ("Clothes reacting in real time", F),
    ("No clipping (by adjusting the fit in Room in Clothes)", F),
    ("Furniture reacting", C),
    ("Muscle and exercise", C),
    ("The mod's information in the Fitness app (was: phone hub)", C),
    ("Tiring from standing", F),
    ("Restaurant food and a regulars' perk", F),
    ("Belly type: firm and round, or soft and hanging", F),
    ("Actions in the game's own prompts", P),
    ("Photo mode poses", P),
    ("Shaping the body's own mesh", P),
    ("Eating contests and food gigs", P),
    ("Jason and Lucia reacting to each other", P),
    ("Penalties paused during missions", N),
    ("Food stops, trucks and map blips", N),
    ("Shops closing after a crime nearby", N),
    ("Owning a food business", N),
    ("Stretch marks and cellulite", N),
    ("Fullness and weight for other mods to read", N),
    ("More polygons for the body", N),
]
GROUPS = [(F, 'finished', 'Finished', '#4fc4c2', '🟩'), (C, 'in construction', 'In construction', '#f2c33d', '🟨'),
          (P, 'pending', 'Pending', '#fff1ec', '⬜'), (N, 'not in the mod', 'Not in the mod', 'none', '🔲')]

here = os.path.dirname(os.path.abspath(__file__))

def svg():
    W, pad, colw, tile, gap, per = 880, 40, 400, 24, 5, 12
    count = {g: sum(1 for i in ITEMS if i[1] == g) for g, *_ in GROUPS}
    rows = lambda g: (count[g] + per - 1) // per
    out, y = [], pad
    for line in (GROUPS[:2], GROUPS[2:]):
        for col, (g, word, _, fill, _) in enumerate(line):
            x = pad + col * colw
            out.append(f'<text x="{x}" y="{y + 36}" class="n">{count[g]}</text>'
                       f'<text x="{x + (22 if count[g] < 10 else 48) + 8}" y="{y + 34}" class="w">{word}</text>')
            names = [i[0] for i in ITEMS if i[1] == g]
            for k, name in enumerate(names):
                tx, ty = x + (k % per) * (tile + gap), y + 50 + (k // per) * (tile + gap)
                out.append(f'<rect x="{tx}" y="{ty}" width="{tile}" height="{tile}" fill="{fill}" stroke="#fff1ec" '
                           f'stroke-width="2"><title>{html.escape(name)}</title></rect>')
        y += 50 + max(rows(g) for g, *_ in line) * (tile + gap) + 34
    H = y - 34 + pad
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" '
            f'aria-label="{count[F]} finished, {count[C]} in construction, {count[P]} pending, {count[N]} not in the mod">'
            '<style>.n{font:700 40px system-ui,Segoe UI,sans-serif;fill:#fff1ec}.w{font:500 16px system-ui,Segoe UI,sans-serif;fill:#fff1ec}</style>'
            f'<rect width="{W}" height="{H}" rx="10" fill="#8f2f2b"/>' + ''.join(out) + '</svg>\n')

def markdown():
    total = len(ITEMS)
    done = sum(1 for i in ITEMS if i[1] == F)
    md = [f'The mod covers **{done} of the {total}** things players most often ask for in a weight mod, gathered from the '
          'Weight Gaming community.', '',
          '<p align="center"><img src="docs/status.svg" alt="Status of what players ask for" width="100%"></p>', '']
    for g, _, title, _, mark in GROUPS:
        items = [i for i in ITEMS if i[1] == g]
        md += [f'<details{" open" if g == F else ""}>', f'<summary><b>{mark} {title}: {len(items)}</b></summary>', '',
               ]
        md += [f'- {a}' for a, _ in items]
        md += ['', '</details>', '']
    return '\n'.join(md)

open(os.path.join(here, 'status.svg'), 'w', encoding='utf-8').write(svg())
readme = os.path.join(here, '..', 'README.md')
t = open(readme, encoding='utf-8').read()
a, b = '<!-- STATUS START: made by docs/status.py -->', '<!-- STATUS END -->'
t = t[:t.index(a) + len(a)] + '\n' + markdown() + t[t.index(b):]
open(readme, 'w', encoding='utf-8').write(t)
print(len(ITEMS), 'items,', ', '.join(f'{sum(1 for i in ITEMS if i[1] == g)} {w}' for g, w, *_ in GROUPS))
