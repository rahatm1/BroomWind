"""Pack a single playable file for desktops. The separate film is omitted."""
from base64 import b64encode
from json import dumps
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

here = Path(__file__).resolve().parent
out = here / 'out'


def data_url(name, mime):
    return f'data:{mime};base64,' + b64encode((out / name).read_bytes()).decode('ascii')


assets = {f.name: data_url(f.name, 'image/png') for f in sorted(out.glob('*.png'))}
assets['world.bin.gz'] = data_url('world.bin.gz', 'application/gzip')
page = (out / 'index.html').read_text()
page = page.replace('id="watch"', 'id="watch" hidden')
page = page.replace(' src="Flight.mp4" poster="start.jpg"', '')
page = page.replace('src="start.jpg"', 'src="' + data_url('start.jpg', 'image/jpeg') + '"')
for file in ('flight.js', 'display.js', 'play.js'):
    script = (out / file).read_text()
    if file == 'play.js':
        script = 'window.bundledAssets=' + dumps(assets) + ';\n' + script
    page = page.replace(f'<script src="{file}"></script>', '<script>' + script + '</script>')

dest = here.parent / 'Preview' / 'Broomwind-Offline.zip'
entry = ZipInfo('Broomwind.html')
entry.external_attr = 0o100644 << 16
with ZipFile(dest, 'w') as archive:
    archive.writestr(entry, page.encode('utf-8'), compress_type=ZIP_DEFLATED)
print(dest, dest.stat().st_size)
