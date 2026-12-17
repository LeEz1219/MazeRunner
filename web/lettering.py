"""Optional regeneration of the small title-screen font from Maze Runner's UI."""
from pathlib import Path
import re
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

folder = Path(__file__).resolve().parent
source = (folder.parent / 'src/ui/Font.cpp').read_text()
glyphs = {'.notdef': TTGlyphPen(None).glyph()}
cmap = {}
metrics = {'.notdef': (600,0)}
for char, text in re.findall(r"case '(.)':return \{([^}]*)\}",source):
    pen = TTGlyphPen(None)
    for y, bits in enumerate(map(int, text.split(',') if text else [])):
        for x in range(5):
            if (bits >> (4-x)) & 1:
                left, top = x*100, 700-y*100
                pen.moveTo((left,top))
                pen.lineTo((left+116,top))
                pen.lineTo((left+116,top-112))
                pen.lineTo((left,top-112))
                pen.closePath()
    name = 'uni%04X'%ord(char)
    glyphs[name]=pen.glyph()
    cmap[ord(char)] = name
    metrics[name] = (640 if char!=' ' else 390, 45)
font = FontBuilder(1000,isTTF=True)
font.setupGlyphOrder(list(glyphs))
font.setupCharacterMap(cmap)
font.setupGlyf(glyphs)
font.setupHorizontalMetrics(metrics)
font.setupHorizontalHeader(ascent=850,descent=-150)
font.setupNameTable(dict(familyName='Maze Pixel',styleName='Regular'))
font.setupOS2(sTypoAscender=850,sTypoDescender=-150,usWinAscent=850,usWinDescent=150)
font.setupPost()
font.setupMaxp()
font.font['head'].created = font.font['head'].modified = 3800000000
font.font.flavor='woff'
font.save(folder / 'pixel.woff')
