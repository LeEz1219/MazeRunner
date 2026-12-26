"""The release experiment matrix and the exact inputs compiled by each runner."""
import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROFILES = ('low', 'medium', 'high')
PRESETS = (33, 63, 101)
CALIBRATION_SEEDS = 400
PRESET_SEEDS = 60
HOLDOUT_SEEDS = 200
REPLAY_SEEDS = 100
TARGETS = {'low': 0.92, 'medium': 0.65, 'high': 0.35}


def cohorts(seeds=CALIBRATION_SEEDS, preset_seeds=PRESET_SEEDS, holdout_seeds=HOLDOUT_SEEDS):
    """Yield cohort, height, width, monsters, time limit, first seed, count, profiles."""
    if seeds > 1200 or preset_seeds > 1200 or holdout_seeds > 300:
        raise ValueError('Requested ranges overlap reserved holdout or confirmation seeds')
    yield 'calibration', 31, 31, 5, 60000, 1, seeds, PROFILES
    if preset_seeds:
        for side in PRESETS:
            yield 'presets', side, side, 10, 120000, 1, preset_seeds, PROFILES
    if holdout_seeds:
        yield 'holdout', 31, 31, 5, 60000, 1201, holdout_seeds, PROFILES
        for side in PRESETS:
            for count in (5, 10):
                yield 'preset_holdout', side, side, count, 120000, 1201, holdout_seeds, PROFILES
        for side, count in zip(PRESETS, (6, 8, 10)):
            yield 'medium_confirmation', side, side, count, 120000, 1501, holdout_seeds, ('medium',)


def digest_paths(paths):
    """Hash the sorted repository paths and their individual content digests."""
    digest = hashlib.sha256()
    for path in sorted(paths):
        digest.update(path.relative_to(ROOT).as_posix().encode() + b'\0')
        digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def simulation_digest(*, replay):
    """UI-only changes do not affect these headless builds. Include the actual driver."""
    groups = ['core', 'maze', 'ai', 'simulation', 'solver']
    if replay:
        inputs = [ROOT / 'tests/replay_probe.cpp', ROOT / 'scripts/compare_replays.py']
    else:
        groups.append('cli')
        inputs = [ROOT / 'src/main.cpp', ROOT / 'scripts/build_direct.py', ROOT / 'scripts/run_calibration.py']
    inputs.append(ROOT / 'scripts/evidence.py')
    inputs.extend(path for group in groups for path in (ROOT / 'src' / group).rglob('*')
                  if path.suffix in ('.cpp', '.hpp'))
    return digest_paths(inputs)
