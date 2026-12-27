#!/usr/bin/env python3
"""Write the site for a web server: the built page and the files for offline use.
Run by "make site". See Make/web/README.md."""
# Copyright (C) 2026 Hesoten
# SPDX-License-Identifier: BSD-3-Clause
import datetime, hashlib, json, re, shutil, subprocess, sys, zipfile
from pathlib import Path

out, site = Path(sys.argv[1]), Path(sys.argv[2])
here = Path(__file__).resolve().parent
top = here.parents[3]
git = lambda *a: subprocess.run(['git', '-C', top, *a], check=True, capture_output=True, encoding='utf-8').stdout.strip()

try:
    in_git = Path(git('rev-parse', '--show-toplevel')).resolve() == top
except (OSError, subprocess.CalledProcessError):
    in_git = False
# Only what the site is built from. New files count, because the whole page folder is published.
if in_git and git('status', '--porcelain', '--', 'blueMSX/Src', 'blueMSX/Make/web', 'blueMSX/ReleaseFiles', 'blueMSX/license.txt', 'licenses'):
    sys.exit('Commit first: the site has to match a commit, because the GPL requires its source.')

# The version and the source, as in the About dialog of the Windows version (BuildInfo/git_label.ps1).
release = re.search(r'#define BLUE_MSX_VERSION "([^"]+)"', (top / 'blueMSX/Src/BuildInfo/version.h').read_text(encoding='utf-8'))[1]
source = 'unknown'
if in_git:
    branch = git('rev-parse', '--abbrev-ref', 'HEAD')
    source = re.sub(r'[^A-Za-z0-9._/-]', '-', f"{'detached' if branch == 'HEAD' else branch}-{git('rev-parse', '--short=7', 'HEAD')}")

shutil.rmtree(site, ignore_errors=True)
site.mkdir()
# Only the files of this build, because the folder may contain others.
for name in ['core.js', 'core.wasm', 'machines.zip', 'licenses.txt', *(f.name for f in (here.parent / 'page').iterdir())]:
    shutil.copy(out / name, site)
for f in here.iterdir():
    if f.name not in ('make_site.py', 'sw.js', 'help.html'):
        shutil.copy(f, site)

page = (site / 'index.html').read_text(encoding='utf-8')
def put(old, new):
    global page
    assert page.count(old) == 1, old
    page = page.replace(old, new)
css = '<link rel="stylesheet" href="page.css">'
put(css, '''<link rel="manifest" href="manifest.webmanifest">
<link rel="icon" href="icon-192.png">
<link rel="apple-touch-icon" href="apple-touch-icon.png">
<meta name="theme-color" content="#25272b">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="blueMSX+">
<meta name="bluemsx-version" content="@VERSION@">
<meta name="bluemsx-release" content="@RELEASE@">
<meta name="bluemsx-built" content="@BUILT@">
<meta name="bluemsx-size" content="@SIZE@">
''' + css)
now = datetime.datetime.now(datetime.timezone.utc).isoformat(timespec='seconds')
page = page.replace('@BUILT@', git('log', '-1', '--format=%cI') if in_git else now)
page = page.replace('@RELEASE@', f'{release} ({source})')
page = page.replace('@SIZE@', str(sum((site / name).stat().st_size for name in ('core.wasm', 'machines.zip'))))
_, as_app, count = re.split(r'<!--.*?-->\n', (here / 'help.html').read_text(encoding='utf-8'))
put(' <h3>ゲームの起動', as_app + ' <h3>ゲームの起動')
sent = '外部に送信されることはありません。</p>\n'
put(sent, sent + count)
# Deferred, so that it runs after the module app.js.
app = '<script type="module" src="app.js"></script>'
put(app, app + '\n<script src="install.js" defer></script>')

sum_of = lambda b: hashlib.sha256(b).hexdigest()
# index.html is added below. The others are for the host and are not cached for offline use.
not_cached = ('index.html', '404.html', '_headers', '_routes.json', '_worker.js')
files = {f.name: sum_of(f.read_bytes()) for f in sorted(site.iterdir()) if f.name not in not_cached}
version = sum_of((page + json.dumps(files)).encode())[:12]
page = page.replace('@VERSION@', version)
(site / 'index.html').write_bytes(page.encode())
files = {'./': sum_of(page.encode()), **files}
worker = (here / 'sw.js').read_text(encoding='utf-8')
(site / 'sw.js').write_bytes(worker.replace('@VERSION@', version).replace('@FILES@', json.dumps(files, indent=2)).encode())

with zipfile.ZipFile(str(site) + '.zip', 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(site.iterdir()):
        z.write(f, f.name)
big = max(site.iterdir(), key=lambda f: f.stat().st_size)
print(f'{site}.zip: version {version}, {len(list(site.iterdir()))} files, largest {big.name} {big.stat().st_size / 1048576:.1f} MB')
