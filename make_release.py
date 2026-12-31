"""Makes the release zips in build/release from build/LivingLarge.asi and the repository's files.

    python make_release.py

LivingLarge-<version>.zip      what players install: mods/ as the README's Install says, and the licence and credits
LivingLarge-<version>-source.zip  the source of that build (GPL): every file git keeps or would keep, none from build/

The version is read from living_large.cpp. Nothing outside build/release is written. It stops if a file to be packed
holds a personal path (a Windows user folder) so a release can't carry one.
"""
import io, os, re, subprocess, sys, zipfile

ROOT = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(ROOT, 'build', 'release')
ASI = os.path.join(ROOT, 'build', 'release-asi', 'LivingLarge.asi')  # the release build: build.bat release
# settings/garments.ini is left out on purpose: it holds old per-garment fit values from development, and a new player's
# garments start from the mod's own defaults.
ADDON_FILES = ['settings/faces.bin', 'settings/defaults']
# what players need beside the mod: the guides, the release notes, the licences and the credits. README.md goes in as
# player_readme() makes it; the rest of the development documents (changes, status, tests, research) stay out.
DOCS = ['LICENSE', 'LICENCES.txt', 'CREDITS.txt', 'docs/GUIDE.md', 'docs/RELEASE-NOTES.md', 'docs/INSTALL.md', 'docs/USAGE.md', 'docs/UNINSTALL.md']
DEV_SECTIONS = ('What players ask for', 'Testing', 'Build from source')
PERSONAL = re.compile(rb'[A-Za-z]:[\\/]+Users[\\/]+(?!ABCDEF~1|Andr\xc3\xa9|Andr\xe9|<)[^\\/\s"\']{2,}', re.I)


def version():
    src = open(os.path.join(ROOT, 'living_large.cpp'), encoding='utf-8').read()
    m = re.search(r'snprintf\(out->version, sizeof out->version, "([0-9.]+)"\)', src)
    if not m:
        sys.exit('no version found in living_large.cpp')
    return m.group(1)


def check(name, data):
    m = PERSONAL.search(data)
    if m:
        sys.exit(f'{name} holds a personal path ({m.group(0)[:40]!r}): take it out first')


CHANGES_URL = b'https://github.com/kazmodding/LivingLarge/blob/main/docs/CHANGES.md'


def flat_links(data):
    """The docs sit beside README.md in the zip: links into docs/ and back up to README.md lose their folder, and the full list
    of changes (a development document, not in the zip) is linked on GitHub."""
    data = data.replace(b'[docs/', b'[').replace(b'](docs/', b'](').replace(b'](../README.md', b'](README.md')
    return data.replace(b'](CHANGES.md)', b'](' + CHANGES_URL + b')')


def add(z, path, arc, flat=False):
    data = open(path, 'rb').read()
    if flat and path.endswith('.md'):  # the docs sit beside README.md in the zip: links into docs/ and back up to README.md lose their folder
        data = flat_links(data)
    check(arc, data)
    z.writestr(arc, data)


def player_readme():
    """README.md without what is only for development: the cover, the badges and the screenshots (pictures from the repository
    and the web), the screenshot note, the players' requests table, the test checklist and the build steps."""
    text = open(os.path.join(ROOT, 'README.md'), encoding='utf-8').read()
    parts = re.split(r'(?m)^(?=## )', text)
    head = re.sub(r'(?m)^!\[.*\n\n?', '', parts[0])
    head = re.sub(r'<!--.*?-->\n\n?', '', head, flags=re.S)
    keep = [x for x in parts[1:] if not x[3:].split('\n', 1)[0].strip().startswith(DEV_SECTIONS)]
    out = head + ''.join(keep)
    out = re.sub(r'<p align="center">\s*(<img [^>]*>\s*)+</p>\n\n?', '', out)  # the screenshots: not in the zip
    out = out.replace('\n\n\n', '\n\n')
    if '<img ' in out or 'screenshots/' in out:
        sys.exit('README: a picture is still in the player copy')
    for name in DEV_SECTIONS:
        if '## ' + name in out:
            sys.exit(f'README: {name} is still in the player copy')
    return out.encode('utf-8')


def main():
    if not os.path.isfile(ASI):
        sys.exit('build/release-asi/LivingLarge.asi is missing: run build.bat release first')
    ver = version()
    blob = open(ASI, 'rb').read()
    if b'release build: %d developer rows' not in blob:
        sys.exit('build/release-asi/LivingLarge.asi is not a release build: run build.bat release')
    if ver.encode() not in blob:
        sys.exit(f'build/release-asi/LivingLarge.asi is not {ver}: run build.bat release again')
    os.makedirs(OUT, exist_ok=True)
    base = f'LivingLarge-{ver}'
    play = os.path.join(OUT, base + '.zip')
    with zipfile.ZipFile(play, 'w', zipfile.ZIP_DEFLATED) as z:
        z.write(ASI, 'mods/LivingLarge.asi')
        for f in ADDON_FILES:
            p = os.path.join(ROOT, f)
            if os.path.isdir(p):
                for d, _, names in os.walk(p):
                    for n in sorted(names):
                        full = os.path.join(d, n)
                        rel = os.path.relpath(full, os.path.join(ROOT, 'settings')).replace(os.sep, '/')
                        add(z, full, 'mods/Kerosene/addons/living-large/' + rel)
            else:
                add(z, p, 'mods/Kerosene/addons/living-large/' + os.path.basename(f))
        readme = flat_links(player_readme())
        check('README.md', readme)
        z.writestr('README.md', readme)
        for f in DOCS:
            add(z, os.path.join(ROOT, f), os.path.basename(f), flat=True)
    files = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split('\n')
    src = os.path.join(OUT, base + '-source.zip')
    with zipfile.ZipFile(src, 'w', zipfile.ZIP_DEFLATED) as z:
        for f in sorted(x for x in files if x and not x.startswith('build/')):
            add(z, os.path.join(ROOT, f), base + '-source/' + f)
    for p in (play, src):
        with zipfile.ZipFile(p) as z:
            print(f'{os.path.relpath(p, ROOT)}: {len(z.namelist())} files, {os.path.getsize(p) // 1024} KB')


if __name__ == '__main__':
    main()
