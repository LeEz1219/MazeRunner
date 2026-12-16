#!/usr/bin/env python3
"""Test importer behavior through the compiled CLI with temporary fixtures."""
import argparse
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT/'art'
DEFAULT = ROOT/'design/masters'


def png(scale=1, color='66C745', eyes='FFD43B', mixed=False):
    def integer(n):
        return struct.pack('>I', n)
    def chunk(name,data):
        return integer(len(data))+name+data+integer(zlib.crc32(name+data))
    def pixel(x,y):
        if mixed and x==10 and y==10:
            return bytes.fromhex('3066DEFF')
        x,y = x//scale,y//scale
        if y==8 and x in (7,8,11,12):
            return bytes.fromhex(eyes+'FF')
        if 5<=x<=14 and 4<=y<=18:
            return bytes.fromhex(color+'FF')
        return bytes(4)
    n = 20*scale
    raw = b''.join(b'\0'+b''.join(pixel(x,y) for x in range(n)) for y in range(n))
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',integer(n)*2+bytes([8,6,0,0,0]))+
            chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b''))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--game',type=Path,default=ROOT/'build/mazerunnerV5.4.6')
    parser.add_argument('--check',action='store_true',help='Run the checks (also the default)')
    args=parser.parse_args()
    binary=args.game.resolve()
    calls=0

    def run(path,strict=False,ok=True,match=''):
        nonlocal calls
        cmd=[binary,'--check-art',path]+(['--strict'] if strict else [])
        proc=subprocess.run(cmd,capture_output=True,text=True,timeout=15)
        output=proc.stdout+proc.stderr
        if proc.returncode!=int(not ok) or match not in output:
            raise RuntimeError(f'{path} strict={strict}, expected {ok} and {match!r}\n{output[:700]}')
        calls+=1
        return output

    def rows(output):
        return re.findall(r'^[.KSLWYABRrTGgPpCDE]{20}$',output,re.M)

    def require(test,label):
        if not test:
            raise RuntimeError(label)

    run(DEFAULT,True,match='12 drawing(s) accepted')
    run(ART/'PNG',True,match='12 drawing(s) accepted')
    first,second=[rows(run(ART/'Alternate'/ext,match='12 drawing(s) accepted')) for ext in ('SVG','PNG')]
    require(first==second and len(first)==240,'Alternate SVG and PNG disagree')
    with tempfile.TemporaryDirectory(prefix='maze-art-') as directory:
        root=Path(directory)
        drop=root/'replacements'
        drop.mkdir()
        run(drop,ok=False,match='No recognized')
        file=drop/'goblin.png'
        file.write_bytes(png())
        run(drop,match='1 drawing(s) accepted')
        run(drop,True,False,'Missing demon')
        run(file,match='1 drawing(s) accepted')
        full=root/'complete'
        shutil.copytree(ART/'PNG',full)
        target=full/'goblin.png'
        for fixture,msg in [(png(scale=2),'Converting'),(png(color='65C745'),'rounded'),
                            (png(eyes='FF1F14'),'State preview')]:
            target.write_bytes(fixture)
            run(full,match=msg)
            run(full,True,False,msg)
        for fixture,msg in [(png(eyes='FFD46E'),'Needs state eyes'),(png(scale=2,mixed=True),'mixed block'),
                            (b'broken','Error:'),(png(color='FFFFFF'),'unsupported color')]:
            target.write_bytes(fixture)
            run(full,False,False,'11 drawing(s) accepted')
            run(full,False,False,msg)
            run(full,True,False,'0 drawing(s) accepted')
        target.write_bytes(png())
        (full/'demon.png').write_bytes(png())
        run(full,True,False,'silhouette cells')
        run(full,match='silhouette cells')
        svg=drop/'goblin.svg'
        svg.write_text('broken')
        run(drop,False,False,'1 drawing(s) accepted')
        run(drop,True,False,'only one PNG or SVG')
        file.unlink()
        def draw(content):
            svg.write_text('<svg xmlns="http://www.w3.org/2000/svg" width="20" height="20">'+content+'</svg>')
        body='<rect x="5" y="5" width="10" height="10" fill="#66C745"/>'
        eyes='<rect x="7" y="9" width="2" height="1" fill="#FFD43B"/>'
        draw('<g clip-path="url(#half)">'+body+eyes+'</g><defs><clipPath id="half">'+
             '<rect width="10" height="20"/></clipPath></defs>')
        cells=rows(run(drop))
        require(len(cells)==20 and sum(20-r.count('.') for r in cells)==50 and
                all(r[10:]=='.'*10 for r in cells),'Incorrect rectangular clipping')
        run(drop,True,False,'Bottom row')
        draw('<g transform="translate(4 4)">'+body+eyes+'</g>')
        run(drop,True,False,'Center the silhouette')
        for fragment,word in [('<g clip-path="url(#none)">'+body+'</g>','Missing clip'),
                              ('<g mask="url(#hide)">'+body+'</g>','mask'),
                              (body.replace('<rect','<rect rx="1"'),'rounded'),
                              (body.replace('x="5"','x="5.5"'),'whole pixels'),
                              ('<path d="M1 2L3 4Z" fill="#66C745"/>','horizontal'),
                              ('<rect opacity="0.5" width="2" height="2"/>','opacity'),
                              ('<style>rect{fill:red}</style>','styles')]:
            draw(fragment+eyes)
            run(drop,False,False,word)
        draw('<path fill="#66C745" fill-rule="evenodd" d="M5 4H15V19H5Z M9 9H11V11H9Z"/>'+eyes)
        require(sum(20-r.count('.') for r in rows(run(drop)))==146,'Even-odd path hole')
        svg.write_text('<!DOCTYPE svg><svg width="20" height="20"/>')
        run(drop,False,False,'Malformed')
        ref=(ART/'Alternate/SVG/goblin.svg').read_text()
        svg.write_text(ref)
        orig=rows(run(drop))
        svg.write_text(ref.replace('733B1F','3066DE'))
        require(rows(run(drop,match='layer specifies T'))==orig,'Layer priority')
        run(drop,True,False,'layer specifies T')
        svg.write_text(svg.read_text().replace('material-T','material-B'))
        require(sum(a!=b for a,b in zip(''.join(orig),''.join(rows(run(drop)))))==38,'Material recolor')
        for name in ('exit','knight'):
            run(ART/'PNG'/(name+'.png'),match='1 drawing(s) accepted')
        generated=root/'test.hpp'
        cmd=[sys.executable,ROOT/'scripts/import_art.py','--game',binary,'--output',generated]
        subprocess.run(cmd,check=True,capture_output=True)
        subprocess.run(cmd+['--check'],check=True,capture_output=True)
        generated.write_text(generated.read_text()+'// stale\n')
        require(subprocess.run(cmd+['--check'],capture_output=True).returncode==1,'Outdated header passed')
    print(f'PASS: {calls} CLI checks, layer priority, clipping, partial fallback, strict validation and stale header rejection.')


if __name__=='__main__':
    main()
