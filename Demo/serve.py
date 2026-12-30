"""Serve only the built demo files. FileResponse supports video seeking on iOS."""
import argparse
from pathlib import Path

from aiohttp import web

root = Path(__file__).resolve().parent / 'out'
assets = ('index.html', 'flight.js', 'display.js', 'play.js', 'start.jpg',
          'Flight.mp4', 'Grass.png', 'Materials.png', 'Sky.png', 'Trees.png',
          'world.bin.gz')


async def serve(request):
    name = request.match_info.get('name', 'index.html')
    if name not in assets:
        raise web.HTTPNotFound()
    return web.FileResponse(root / name, headers={'Cache-Control': 'no-cache'})


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, default=3000)
    parser.add_argument('--host', default='127.0.0.1')
    args = parser.parse_args()
    if not all((root / f).is_file() for f in assets):
        parser.error('Run build.py first')
    app = web.Application()
    app.router.add_get('/', serve)
    app.router.add_get('/{name}', serve)
    web.run_app(app, host=args.host, port=args.port)
