#!/usr/bin/env python3
"""Re-record documentation coverage/audit results, manifest.json, and SHA256SUMS for the current tree.

Run after an intended change to the source, guides, tests, or regenerated artifacts.
It reads what is on disk; it does not build or run anything. Afterwards,
scripts/verify_package.py checks the tree against the records written here.
"""
import csv, datetime, hashlib, json, os, pathlib, re, sys

from verify_package import DOCUMENTS, EXPECTED_RELEASE, production_coverage, release_paths, source_digest
from compare_replays import BASE, REFERENCE, FIELDS, cases

ROOT = pathlib.Path(__file__).resolve().parents[1]
RELEASE = EXPECTED_RELEASE
SOURCE = 'src/'
RESULTS = ROOT / 'artifacts/results'
# Files that describe the package rather than belong to it, and generated build output.
EXCLUDED_DIRS = {'.git', 'build', 'dist'}
EXCLUDED_FILES = {'manifest.json', 'SHA256SUMS'}

def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def report_unlisted_files(approved):
    for directory, children, filenames in os.walk(ROOT):
        parent = pathlib.Path(directory).relative_to(ROOT)
        children[:] = [name for name in children if name != '__pycache__' and
                       not (parent == pathlib.Path('.') and
                            (name in EXCLUDED_DIRS or name.startswith('cmake-build-')))]
        for name in sorted(filenames):
            rel = (parent / name).as_posix()
            if rel not in approved and rel not in EXCLUDED_FILES and not rel.endswith(('.tmp', '.ppm')):
                print('Excluded unlisted file: ' + rel, file=sys.stderr)

def calibration_matches():
    report = json.loads((RESULTS / 'calibration.json').read_text())
    if report['source_sha256'] != source_digest():
        return False
    groups = {}
    with (RESULTS / 'calibration-runs.csv').open(newline='') as records:
        for row in csv.DictReader(records):
            group = (row['cohort'], row['height'] + 'x' + row['width'], int(row['monsters']),
                     int(row['limit_ms']), row['difficulty'])
            seed, elapsed, moves = (int(row[k]) for k in ('seed', 'simulation_ms', 'auto_steps'))
            outcome = row['outcome']
            if outcome not in ('ESCAPED', 'CAUGHT', 'RUNNING') or not 0 <= elapsed <= group[3] or moves < 0:
                return False
            if outcome == 'RUNNING' and elapsed != group[3]:
                return False
            outcomes = groups.setdefault(group, {})
            if seed in outcomes:
                return False
            outcomes[seed] = outcome
    total = 0
    for cell in report['results']:
        group = (cell['cohort'], cell['size'], cell['monsters'], cell['limit_ms'], cell['difficulty'])
        outcomes = groups.pop(group, {})
        start, end = map(int, cell['seeds'].split('-'))
        if set(outcomes) != set(range(start, end + 1)) or len(outcomes) != cell['games']:
            return False
        counts = list(outcomes.values())
        if [counts.count(s) for s in ('ESCAPED', 'CAUGHT', 'RUNNING')] != [cell[k] for k in ('escaped','caught','timed_out')]:
            return False
        total += len(counts)
    return not groups and total == report['total_games']


def main():
    files = release_paths()
    report_unlisted_files(set(files))
    now = datetime.datetime.now(datetime.timezone.utc).isoformat()
    production = sorted(p for p in (ROOT / SOURCE).rglob('*') if p.suffix in ('.cpp', '.hpp'))
    source = b''.join(p.read_bytes() for p in production)
    lines = source.decode('utf-8').splitlines()
    guide = (ROOT / DOCUMENTS[0]).read_text(encoding='utf-8')
    coverage = dict(source=SOURCE, source_sha256=source_digest(), physical_lines=len(lines),
                    files=len(production), **production_coverage(guide))
    (RESULTS / 'documentation-coverage.json').write_text(json.dumps(coverage, indent=2) + '\n')

    checks = {
        'source_matches_function_guide': coverage['exact_match'],
        'exactly_four_markdown_files': sorted(name for name in files if '/' not in name and name.endswith('.md')) == DOCUMENTS,
        'nineteen_png_screenshots': sum(pathlib.Path(name).parent.as_posix() == 'artifacts/screenshots' and name.endswith('.png') for name in files) == 19,
        'cmake_file_included': (ROOT / 'CMakeLists.txt').is_file(),
    }
    env = json.loads((RESULTS / 'environment.json').read_text())
    checks['validation_source_matches'] = env['source_sha256'] == coverage['source_sha256']
    replay = json.loads((RESULTS / 'replay-comparison.json').read_text())
    checks['paired_replays'] = (
        replay['source_sha256'] == coverage['source_sha256'] and
        replay['baseline'] == BASE and replay['baseline_sha256'] == REFERENCE and
        replay['fields'] == FIELDS and replay['seeds_per_cell'] == 100 and
        replay['cases'] == sum(1 for _ in cases(100)) and replay['mismatches'] == 0)
    validation = json.loads((RESULTS / 'validation-summary.json').read_text())
    cmake_path = RESULTS / 'cmake/validation.json'
    cmake = json.loads(cmake_path.read_text()) if cmake_path.is_file() else {}
    cmake_summary = cmake.get('summary', {})
    names = {check['name'] for check in validation['checks'] if check['status'] == 'passed'}
    checks['raw_validation_passed'] = (validation['status'] == 'passed' and
        {'gameplay-and-ui', 'app', 'render', 'sanitizers', 'director-radio', 'director-relief'} <= names)
    checks['cmake_configure_build_ctest_passed'] = cmake.get('cmake_configure_build_ctest_status') == 'passed'
    binaries = {name.removesuffix('.exe') for name in cmake_summary.get('executables', [])}
    checks['cmake_built_release_target'] = (
        'maze-headless' in binaries and
        (cmake_summary.get('graphical_target') is False or f'mazerunnerV{RELEASE}' in binaries))
    required = {'cli-help'} | {'regression-' + name for name in
                ('feedback', 'director', 'difficulty', 'visual', 'v542', 'v543a', 'stalker', 'ui', 'radio')}
    required.update(f'smoke-{size}-{level}' for size in (33, 63, 101) for level in ('low', 'medium', 'high'))
    if 'maze-render-tests' in binaries or 'maze-app-tests' in binaries:
        required.update(('render-egl', 'app-egl'))
    if 'maze-art-tests' in binaries:
        required.update(('artwork-import', 'artwork-cli', 'import_art', 'verify_art'))
    if 'maze-visibility' in binaries:
        required.add('state-visibility')
    if any(case['name'] == 'figma-cli' for case in cmake_summary.get('tests', [])):
        required.update(('figma-cli', 'figma-invalid'))
        if 'maze-render-tests' in binaries:
            required.add('artwork-egl')
    passed = {case['name'] for case in cmake_summary.get('tests', []) if case['result'] == 'Passed'}
    checks['cmake_registered_suites_passed'] = (required <= passed and cmake_summary.get('tests_failed') == 0)
    checks['artwork_tests_present'] = {'artwork-import', 'artwork-cli', 'import_art', 'verify_art'} <= passed
    checks['cmake_counts_match'] = len(passed) == cmake_summary.get('tests_total')
    checks['raw_calibration_matches_all_groups_and_seeds'] = calibration_matches()
    checks['director_evidence'] = (
        'Remote receivers: 5 | Using local evidence: 0 | Lead investigators: 1' in (RESULTS / 'director-radio.log').read_text()
        and all(marker in (RESULTS / 'director-relief.log').read_text()
                for marker in ('RELIEF started','WITHDRAWING to','BACKSTAGE ends','NORMAL precision restored')))
    try:
        smoke = json.loads((RESULTS / 'preset-smoke.json').read_text())
        checks['smoke_matrix_complete'] = len(smoke) == 9 and all(r['repeat_equal'] for r in smoke)
    except (OSError, ValueError, KeyError):
        checks['smoke_matrix_complete'] = False
    for document in DOCUMENTS:
        text = (ROOT / document).read_text(encoding='utf-8')
        checks[f'{document}_fences_balanced'] = text.count('```') % 2 == 0
        checks[f'{document}_no_internal_paths'] = not re.search(r'/(tmp|root|home)/[A-Za-z]', text)
    audit = dict(recorded_utc=now, release=RELEASE, status='passed' if all(checks.values()) else 'failed', checks=checks,
                 visual_review=['setup.png', 'hud.png', 'game.png', 'result.png'],
                 review_notes=['The release HUD fixture uses seed 8 during withdrawal. The result fixture records a zero-monster escape.',
                               'Native GLFW desktop startup and macOS/Windows builds were not executed.',
                               'Each portable suite reports its own assertion count. Paired replay cases and calibration games are counted separately.'])
    (RESULTS / 'documentation-audit.json').write_text(json.dumps(audit, indent=2) + '\n')

    render = (RESULTS / 'render.log').read_text().splitlines()[0] if (RESULTS / 'render.log').is_file() else None
    calibration = json.loads((RESULTS / 'calibration.json').read_text()) if (RESULTS / 'calibration.json').is_file() else {}
    manifest = dict(
        package=f'MazeRunner V{RELEASE} Documentation and Validation', release=RELEASE, previous_release='5.4.5',
        prepared_date=now[:10],
        source=dict(path=SOURCE, bytes=len(source), physical_lines=len(lines), sha256=coverage['source_sha256']),
        validation=dict(platform=env.get('platform'), compiler=env.get('compiler'), renderer=render,
                        direct_runner_checks=len(json.loads((RESULTS / 'validation-summary.json').read_text())['checks']),
                        paired_replays=replay['cases'], replay_mismatches=replay['mismatches'],
                        benchmark_games=calibration['total_games'], native_glfw_startup_executed=False, macos_execution=False, windows_execution=False,
                        sanitizer_leak_detection=env.get('sanitizer_leak_detection'),
                        preset_smoke_configurations=9, smoke_invocations=18,
                        cmake_configure_build_ctest=cmake.get('cmake_configure_build_ctest_status'),
                        ctest_tests=cmake.get('summary', {}).get('tests_total'),
                        calibration_benchmark_performed=bool(calibration),
                        calibration_pooled_escape_rates={k: v['escape_rate'] for k, v in calibration.get('pooled_calibration', {}).items()}),
        entry_guide=DOCUMENTS[-1],
        excluded_generated_files=['build/', 'dist/', 'artifacts/screenshots/*.ppm'],
        build_system=dict(file='CMakeLists.txt', minimum_cmake='3.20',
                          targets=['mazerunner_core', 'mazerunner_cli', 'mazerunner_presentation', 'mazerunner_graphics',
                                   'mazerunner_art', 'mazerunner', 'maze-headless', 'maze-regressions', 'maze-render-tests',
                                   'maze-app-tests', 'maze-art-tests', 'maze-visibility'],
                          full_package_ctest_cases=29, ctest_cases_without_egl=25, default_linux_ctest_cases=26,
                          configuration_executed=cmake.get('cmake_configure_build_ctest_status') == 'passed',
                          validation_record='artifacts/results/cmake/validation.json'),
        files=[dict(path=f, bytes=(ROOT / f).stat().st_size, sha256=sha256(ROOT / f)) for f in files])
    (ROOT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    sums = [f'{sha256(ROOT / f)}  {f}' for f in files + ['manifest.json']]
    (ROOT / 'SHA256SUMS').write_text('\n'.join(sums) + '\n')
    print(f"audit {audit['status']}: {len(lines)} lines, {coverage['documented_functions']} documented functions; "
          f"manifest lists {len(files)} files")
    for key, ok in checks.items():
        if not ok: print('FAILED CHECK:', key, file=sys.stderr)
    return 0 if audit['status'] == 'passed' else 1

if __name__ == '__main__':
    sys.exit(main())
