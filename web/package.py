"""Produce one self-contained HTML document from the web adapter and desktop art."""
from base64 import b64encode
from pathlib import Path
import json
import re

folder = Path(__file__).resolve().parent
root = folder.parent

def read(name):
    return (folder / name).read_text(encoding='utf-8')

def data(name):
    return b64encode((folder / name).read_bytes()).decode('ascii')

def inline_script(path):
    return re.sub(r'</script', r'<\\/script', read(path), flags=re.I)

atlas = read('../src/graphics/EmbeddedSprites.hpp')
art = {name: re.findall(r'"([.A-Za-z]{20})"', body)
       for name,body in re.findall(r'PixelSprite (\w+)_SPRITE\{\{(.*?)\}\};',atlas,re.S)}
monsters = re.findall(r'"[^"]+",\s*(\w+)_SPRITE,',read('../src/graphics/Sprites.hpp'))
sprites = [art[name] for name in ['KNIGHT',*monsters,'EXIT']]
if len(sprites)!=12 or any(len(sprite)!=20 for sprite in sprites):
    raise ValueError('Expected a knight, ten monsters and the exit, each 20x20')
style = read('style.css').replace('%%FONT%%',data('pixel.woff'))
# Order matches mr_set_theme in bridge.cpp. Keep file:// play completely offline.
manifest = json.loads(read('../art/Themes/tilesets.json'))
themes = []
for theme in manifest['themes']:
    slug = Path(theme['menu']).parent.name
    artwork = data('../art/Themes/' + theme['menu'])
    themes.append(dict(name=theme['name'], slug=slug, image='data:image/png;base64,' + artwork))

page = read('shell.html')
for slot,text in {
    '/*STYLE*/':style, '/*DATA*/':json.dumps(themes,separators=(',',':')),
    '/*SETUP*/':inline_script('setup.js'),
    '/*SPRITES*/':json.dumps(sprites,separators=(',',':')),
    '/*BOARD*/':inline_script('board.js'), '/*GAME*/':inline_script('game.js'),
    '/*CORE*/':inline_script('../build/web/core.js')
}.items():
    if page.count(slot)!=1:
        raise ValueError('Missing or duplicated template slot '+slot)
    page = page.replace(slot,text)

out = root/'build/web/MazeRunner.html'
out.write_bytes(page.encode('utf-8'))
print('Built', out.name, out.stat().st_size, 'bytes')
