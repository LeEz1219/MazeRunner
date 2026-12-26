#!/usr/bin/env python3
"""Compare identical game inputs against the frozen v5.4.4 implementation."""
import argparse
import concurrent.futures
import hashlib
import itertools
import json
from pathlib import Path
import subprocess
import time

from evidence import REPLAY_SEEDS, simulation_digest

ROOT = Path(__file__).resolve().parents[1]
BASE = '913fce2024cc9df77da5c0508649aa8a723d3cbf'
REFERENCE = 'f41253d019d30d3080187b7ae6cf06829a9ffa48b4d082a3889a49b475d06a0d'
FIELDS = 'outcome elapsed_ms auto_steps terrain actors decisions director verbose_log'.split()


def cases(seeds):
    for side, count, level, seed in itertools.product(
            (33, 63, 101), (0, 1, 5, 10), ('low', 'medium', 'high'), range(1, seeds + 1)):
        yield side, side, count, seed, level, 60000
    for rows, cols, count in [(32, 62, 10), (501, 501, 10)]:
        for level in ('low', 'medium', 'high'):
            yield rows, cols, count, 26, level, 5000 if rows == 501 else 60000


def compile_probes(args, work):
    reference = args.reference.read_bytes() if args.reference else subprocess.check_output(
        ['git', 'show', BASE + ':src/mazerunnerV5.4.4.cpp'], cwd=ROOT)
    if hashlib.sha256(reference).hexdigest() != REFERENCE:
        raise ValueError('Expected the unmodified v5.4.4 source at ' + BASE)
    path = work / 'legacy/simulation/Maze.hpp'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(reference)
    flags = [args.compiler, '-std=c++17', '-O2', '-DNDEBUG', '-pthread', 'tests/replay_probe.cpp']
    subprocess.run([*flags, '-I' + str(work / 'legacy'), '-DREPLAY_V544', '-DMAZERUNNER_HEADLESS',
                    '-DMAZERUNNER_NO_MAIN', '-o', work / 'old'], cwd=ROOT, check=True)
    sources = sorted(p for group in ('core', 'maze', 'ai', 'simulation', 'solver')
                     for p in (ROOT / 'src' / group).glob('*.cpp'))
    subprocess.run([*flags, '-Isrc', *sources, '-o', work / 'new'], cwd=ROOT, check=True)


def probe(binary, case):
    started = time.monotonic()
    output = subprocess.check_output([binary, *map(str, case)], text=True, timeout=180).split()
    if len(output) != len(FIELDS):
        raise ValueError((case, output))
    return output, time.monotonic() - started


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, help='v5.4.4 source if Git history is unavailable')
    parser.add_argument('--compiler', default='g++')
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--seeds', type=int, default=REPLAY_SEEDS)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/replays/summary.json')
    args = parser.parse_args()
    if args.seeds < 1 or args.jobs < 1:
        parser.error('jobs and seeds must be positive')
    work = ROOT / 'build/replays'
    compiled = simulation_digest(replay=True)
    compile_probes(args, work)

    def compare(job):
        index, case = job
        order = ('old', 'new') if index % 2 == 0 else ('new', 'old')
        pair = {key: probe(work / key, case) for key in order}
        (a, ta), (b, tb) = pair['old'], pair['new']
        changed = [key for key, x, y in zip(FIELDS, a, b) if x != y]
        return case, a, b, changed, ta, tb

    digest = hashlib.sha256()
    failures = []
    old_time = new_time = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for total, (case, a, b, changed, ta, tb) in enumerate(pool.map(compare, enumerate(cases(args.seeds))), 1):
            old_time += ta
            new_time += tb
            if changed:
                failures.append(dict(case=case, fields=changed, baseline=a, candidate=b))
            digest.update(json.dumps([case, a, b]).encode())
    if simulation_digest(replay=True) != compiled:
        raise RuntimeError('Replay inputs changed during the run. Rebuild and retry.')
    report = dict(baseline=BASE, baseline_sha256=REFERENCE, simulation_sha256=compiled,
                  compiler=subprocess.check_output([args.compiler, '--version'], text=True).splitlines()[0],
                  seeds_per_cell=args.seeds, cases=total, fields=FIELDS, trace_sha256=digest.hexdigest(),
                  mismatches=len(failures), examples=failures[:10], jobs=args.jobs,
                  cumulative_seconds=dict(reference=round(old_time, 3), candidate=round(new_time, 3)))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(report)
    return int(bool(failures))


if __name__ == '__main__':
    raise SystemExit(main())
