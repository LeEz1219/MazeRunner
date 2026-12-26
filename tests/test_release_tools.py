"""Regression tests for developer kit membership, CTest validation and log path scrubbing."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))


def run(*args, cwd, check=True):
    return subprocess.run(args, cwd=cwd, check=check, text=True, capture_output=True)


def copy_kit(root):
    approved = (ROOT / 'scripts/devkit-files.txt').read_text().splitlines()
    for name in approved:
        destination = root / name
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, destination)
    return approved


def refresh_hashes(root):
    """Simulate a rehashed release without relying on the audit or verification code."""
    manifest = json.loads((root / 'manifest.json').read_text())
    hashes = {}
    for item in manifest['files']:
        raw = (root / item['path']).read_bytes()
        item['bytes'] = len(raw)
        item['sha256'] = hashes[item['path']] = hashlib.sha256(raw).hexdigest()
    raw = json.dumps(manifest).encode()
    (root / 'manifest.json').write_bytes(raw)
    hashes['manifest.json'] = hashlib.sha256(raw).hexdigest()
    (root / 'SHA256SUMS').write_text(''.join(f'{digest}  {name}\n' for name, digest in hashes.items()))


class ReleaseToolsTests(unittest.TestCase):
    def test_namespace_index_ignores_default_arguments(self):
        from scripts.verify_package import source_functions
        unit = '''namespace monster_art::svg {
namespace {
struct Reader {
    void skip(int flags = {});
    void read() {}
};
}
inline int count() { return 1; }
}'''
        self.assertEqual(source_functions(unit), [(5, 'monster_art::svg::Reader::read'),
                                                  (8, 'monster_art::svg::count')])

    def test_function_guide_links_and_rationales(self):
        from scripts.verify_package import function_coverage
        source = 'int main() { return 0; }\n'
        row = '| [`main`](game.cpp#L1) | Select the game mode. | Both builds share a CLI. |'
        self.assertTrue(function_coverage(source, row, 'game.cpp')['exact_match'])
        for broken in ('', row.replace('L1', 'L2'), row.replace('Both builds share a CLI.', ' '), row+'\n'+row):
            self.assertFalse(function_coverage(source, broken, 'game.cpp')['exact_match'])

    def test_modular_guide_matches_source_locations(self):
        from scripts.verify_package import DOCUMENTS, production_coverage
        guide = (ROOT / DOCUMENTS[0]).read_text(encoding='utf-8')
        row = next(line for line in guide.splitlines() if line.startswith('| [`') and '](src/' in line)
        self.assertTrue(production_coverage(guide)['exact_match'])
        for broken in (guide.replace(row, ''), guide + '\n' + row,
                       guide.replace(row, row.replace('](src/', '](src/moved/'))):
            self.assertFalse(production_coverage(broken)['exact_match'])

    def test_guide_refresh_is_all_or_nothing(self):
        from scripts.verify_package import DOCUMENTS
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'scripts').mkdir()
            (root / 'src').mkdir()
            shutil.copyfile(ROOT / 'scripts/verify_package.py', root / 'scripts/verify_package.py')
            (root / 'src/game.cpp').write_text('void move() {}\nvoid set(int) {}\nvoid set(double) {}\n')
            guide = root / DOCUMENTS[0]
            def row(name, line):
                return f'| [`{name}`](src/game.cpp#L{line}) | Describes the action. | Keeps movement predictable. |\n'
            valid = row('move', 1) + row('set', 2) + row('set', 3)
            stale = valid.replace('#L1', '#L9')
            for broken in (stale.replace('#L2', '#L8'), stale + row('deleted', 4),
                           row('move', 9), stale + row('move', 9)):
                guide.write_text(broken)
                run_result = run(sys.executable, 'scripts/verify_package.py', '--refresh-guide', cwd=root, check=False)
                self.assertNotEqual(run_result.returncode, 0)
                self.assertEqual(guide.read_text(), broken)
            guide.write_text(stale)
            self.assertNotEqual(run(sys.executable, 'scripts/verify_package.py', '--check-guide',
                                    cwd=root, check=False).returncode, 0)
            self.assertEqual(guide.read_text(), stale)
            run(sys.executable, 'scripts/verify_package.py', '--refresh-guide', cwd=root)
            self.assertEqual(guide.read_text(), valid)
            run(sys.executable, 'scripts/verify_package.py', '--check-guide', cwd=root)

    def test_failed_audit_never_approves_or_packages_evidence(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            copy_kit(root)
            run(sys.executable, 'scripts/audit_documentation.py', cwd=root)
            trusted = ['manifest.json', 'SHA256SUMS', 'artifacts/results/documentation-audit.json',
                       'artifacts/results/documentation-coverage.json']
            before = {name: (root / name).read_bytes() for name in trusted}
            missing = root / 'art/README.md'
            original = missing.read_bytes()
            missing.unlink()
            incomplete = run(sys.executable, 'scripts/audit_documentation.py', cwd=root, check=False)
            self.assertNotEqual(incomplete.returncode, 0)
            self.assertIn('Cannot read release file art/README.md', incomplete.stderr)
            self.assertEqual(before, {name: (root / name).read_bytes() for name in trusted})
            missing.write_bytes(original)
            results = root / 'artifacts/results'
            replay = results / 'replay-comparison.json'
            good = replay.read_bytes()
            replay.write_text(json.dumps(dict(json.loads(good), mismatches=1)))
            failed = run(sys.executable, 'scripts/audit_documentation.py', cwd=root, check=False)
            self.assertNotEqual(failed.returncode, 0)
            self.assertIn('FAILED CHECK: paired_replays', failed.stderr)
            self.assertEqual(before, {name: (root / name).read_bytes() for name in trusted})
            for case in ('stale-checksums', 'rehashed-mismatch', 'failed-status', 'wrong-source'):
                with self.subTest(case=case):
                    if case in ('failed-status', 'wrong-source'):
                        replay.write_bytes(good)
                        audit = json.loads(before[trusted[2]])
                        if case == 'failed-status':
                            audit['status'] = 'failed'
                        else:
                            audit['source_sha256'] = '0' * 64
                        (root / trusted[2]).write_text(json.dumps(audit))
                    if case != 'stale-checksums':
                        refresh_hashes(root)
                    verify = run(sys.executable, 'scripts/verify_package.py', cwd=root, check=False)
                    self.assertNotEqual(verify.returncode, 0)
                    package = run(sys.executable, 'scripts/package_devkit.py', '--output', 'kit.zip',
                                  cwd=root, check=False)
                    self.assertNotEqual(package.returncode, 0)
                    self.assertFalse((root / 'kit.zip').exists())

    def test_balance_evidence_matches_the_full_experiment(self):
        from scripts.evidence import cohorts
        runs = list(cohorts())
        self.assertTrue(all(min(height, width) >= 30 for _, height, width, *_ in runs))
        self.assertEqual(sum(count * len(profiles) for *_, count, profiles in runs), 6540)
        with self.assertRaises(ValueError):
            list(cohorts(holdout_seeds=301))
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            copy_kit(root)
            path = root / 'artifacts/results/calibration.json'
            original = json.loads(path.read_bytes())
            for mutation in ('omit-cohort', 'exclude-small-maps', 'wrong-rate'):
                with self.subTest(mutation=mutation):
                    report = json.loads(json.dumps(original))
                    if mutation == 'omit-cohort':
                        report['total_games'] -= report['results'].pop()['games']
                    elif mutation == 'exclude-small-maps':
                        report['results'][0]['size'] = '29x31'
                    else:
                        report['pooled_calibration']['medium']['escape_rate'] = 0
                    path.write_text(json.dumps(report))
                    audit = run(sys.executable, 'scripts/audit_documentation.py', cwd=root, check=False)
                    self.assertNotEqual(audit.returncode, 0)
                    self.assertIn('FAILED CHECK: raw_calibration_matches_all_groups_and_seeds', audit.stderr)

    def test_local_files_stay_out_of_the_kit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            approved = copy_kit(root)
            extras = ['local-review.md', 'artifacts/results/private-note.log',
                      'artifacts/screenshots/unpublished.png']
            for name in extras:
                (root / name).write_text('local only')
            audit = run(sys.executable, 'scripts/audit_documentation.py', cwd=root)
            for name in extras:
                self.assertIn('Excluded unlisted file: ' + name, audit.stderr)
            manifest = json.loads((root / 'manifest.json').read_text())
            self.assertEqual({e['path'] for e in manifest['files']}, set(approved))
            run(sys.executable, 'scripts/package_devkit.py', '--output', 'kit.zip', cwd=root)
            with zipfile.ZipFile(root / 'kit.zip') as archive:
                self.assertEqual(set(archive.namelist()), {
                    'MazeRunner-V' + manifest['release'] + '/' + name
                    for name in approved + ['manifest.json', 'SHA256SUMS']
                })

            run(sys.executable, 'scripts/package_devkit.py', '--check', '--output', 'kit.zip', cwd=root)
            with zipfile.ZipFile(root / 'kit.zip', 'a') as archive:
                archive.writestr('unexpected-file', 'obsolete')
            invalid = run(sys.executable, 'scripts/package_devkit.py', '--check', '--output',
                          'kit.zip', cwd=root, check=False)
            self.assertNotEqual(invalid.returncode, 0)

    @unittest.skipUnless(shutil.which('cmake') and shutil.which('ctest'), 'requires CMake and CTest')
    def test_cached_testing_off_and_empty_test_suite(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            shutil.copytree(ROOT / 'scripts', root / 'scripts', ignore=shutil.ignore_patterns('__pycache__'))
            (root / 'CMakeLists.txt').write_text(
                'cmake_minimum_required(VERSION 3.20)\n'
                'project(ValidationFixture NONE)\n'
                'include(CTest)\n'
                'file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/bin")\n'
                'if(BUILD_TESTING AND NOT EMPTY_SUITE)\n'
                '  add_test(NAME example COMMAND "${CMAKE_COMMAND}" -E true)\n'
                'endif()\n'
            )
            generator = ['-G', 'Ninja'] if shutil.which('ninja') else []
            run('cmake', '-S', '.', '-B', 'build', *generator, '-DBUILD_TESTING=OFF', cwd=root)
            command = [sys.executable, 'scripts/run_cmake_validation.py', '--headless', '--build-dir', 'build']
            run(*command, cwd=root)
            report = root / 'artifacts/results/cmake/validation.json'
            self.assertEqual(json.loads(report.read_text())['summary']['tests_total'], 1)

            run('cmake', '-S', '.', '-B', 'build', '-DEMPTY_SUITE=ON', cwd=root)
            self.assertNotEqual(run(*command, cwd=root, check=False).returncode, 0)
            result = json.loads(report.read_text())
            self.assertEqual(result['cmake_configure_build_ctest_status'], 'failed')
            ctest = next(item for item in result['checks'] if item['name'] == 'ctest')
            self.assertNotEqual(ctest['exit_code'], 0)

    @unittest.skipUnless(shutil.which('cmake') and shutil.which('ctest'), 'requires CMake and CTest')
    def test_recorded_logs_hide_checkout_and_home_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            home = Path(tmp).resolve() / 'home' / 'someone'
            root = home / 'projects' / 'MazeRunner'
            shutil.copytree(ROOT / 'scripts', root / 'scripts', ignore=shutil.ignore_patterns('__pycache__'))
            (root / 'CMakeLists.txt').write_text(
                'cmake_minimum_required(VERSION 3.20)\n'
                'project(PathFixture NONE)\n'
                'include(CTest)\n'
                'file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/bin")\n'
                'add_test(NAME example COMMAND "${CMAKE_COMMAND}" -E true)\n'
            )
            env = dict(os.environ, HOME=str(home), USERPROFILE=str(home))
            for build_dir, label in (('build/inside', './build/inside'),
                                     (str(home / 'builds' / 'outside'), '~/builds/outside')):
                subprocess.run([sys.executable, 'scripts/run_cmake_validation.py', '--headless',
                                '--build-dir', build_dir], cwd=root, env=env, check=True,
                               text=True, capture_output=True)
                results = root / 'artifacts/results/cmake'
                for name in ('configure.log', 'ctest.log', 'validation.json'):
                    text = (results / name).read_text()
                    self.assertNotIn(tmp, text, name)
                    self.assertNotIn(str(home), text, name)
                self.assertIn('Test project ' + label, (results / 'ctest.log').read_text())


if __name__ == '__main__':
    unittest.main()
