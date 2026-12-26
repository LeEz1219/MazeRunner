#!/usr/bin/env python3
"""Compare deterministic simulation logs. Pass a V5.4.6 executable and the new game."""
from pathlib import Path
import argparse
import re
import subprocess


def run(binary, n, level, seed):
    result = subprocess.run([binary, '--simulate',str(n),str(n),'10',str(seed),'30000',
                             '--difficulty',level,'--verbose'],capture_output=True,
                            check=True,timeout=120,text=True)
    output = re.sub(r'compute_ms=[.0-9]+','',result.stdout)
    return re.sub(r'Maze Runner V5\.(?:4\.6|5\.0)','Maze Runner',output)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('previous',type=Path)
    parser.add_argument('candidate',type=Path)
    args=parser.parse_args()
    for size in (33,63,101):
        for difficulty in ('low','medium','high'):
            seed=101*size+33
            first=run(args.previous.resolve(),size,difficulty,seed)
            second=run(args.candidate.resolve(),size,difficulty,seed)
            if first!=second or 'simulation_ms=' not in first:
                raise SystemExit(f'FAIL {size} {difficulty}')
            print('PASS',size,difficulty,'seed',seed,len(first.splitlines()),'lines')
