"""Regression tests for developer kit membership, CTest validation and log path scrubbing."""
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

    def test_local_files_stay_out_of_the_kit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            approved = (ROOT / 'scripts/devkit-files.txt').read_text().splitlines()
            for name in approved:
                destination = root / name
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT / name, destination)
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

    @unittest.skipUnless(shutil.which('cmake') and shutil.which('ctest'), 'requires CMake and CTest')
    def test_cached_testing_off_and_empty_test_suite(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'scripts').mkdir()
            shutil.copyfile(ROOT / 'scripts/run_cmake_validation.py', root / 'scripts/run_cmake_validation.py')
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
            (root / 'scripts').mkdir(parents=True)
            shutil.copyfile(ROOT / 'scripts/run_cmake_validation.py', root / 'scripts/run_cmake_validation.py')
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
