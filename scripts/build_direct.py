#!/usr/bin/env python3
"""Direct C++17 builds used for Linux validation independent of CMake."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def sources(*folders):
    return [str(p.relative_to(ROOT)) for d in folders for p in sorted((ROOT / 'src' / d).glob('*.cpp'))]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target', choices=['headless', 'regressions', 'sanitizers', 'calibration', 'render', 'app', 'syntax', 'desktop', 'art', 'visibility'])
    parser.add_argument('--figma', action='store_true', help='Also build the restricted .fig reader')
    parser.add_argument('--compiler', default='g++')
    parser.add_argument('--jobs', type=int, default=3)
    args = parser.parse_args()
    target = args.target
    core = sources('core', 'maze', 'simulation', 'ai', 'solver')
    cli = ['src/cli/Simulation.cpp']
    presentation = ['src/ui/UiState.cpp', 'src/ui/Font.cpp', 'src/graphics/Geometry.cpp']
    graphics = ['src/graphics/Themes.cpp', 'src/graphics/Renderer.cpp', 'src/graphics/Shaders.cpp', 'src/ui/UiRenderer.cpp']
    app = ['src/app/GameApplication.cpp', 'src/app/InputHandler.cpp']
    flags = [args.compiler, '-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-pthread', '-Isrc']
    link = []
    use_art = args.figma or target in ('desktop','art','render','headless')
    if use_art:
        flags += ['-DMAZERUNNER_ART']
        if args.figma: flags += ['-DMAZERUNNER_FIGMA']
    if target == 'syntax':
        subprocess.run([*flags, '-Itests/support/syntax', '-fsyntax-only', 'src/main.cpp',
                        'src/app/Desktop.cpp', *app, *graphics], cwd=ROOT, check=True)
        return
    if target == 'desktop':
        flags += ['-DGLEW_NO_GLU', '-DGLFW_INCLUDE_NONE']
        files = core + cli + presentation + graphics + app + ['src/app/Desktop.cpp', 'src/main.cpp']
        output = 'mazerunnerV5.5.0'
        link = ['-lglfw', '-lGLEW', '-lGL']
    elif target == 'art':
        files = core + presentation + ['tests/art_import.cpp']
        output = 'maze-art-tests'
    elif target in ('headless', 'calibration'):
        files = core + cli + ['src/main.cpp']
        flags += ['-DMAZERUNNER_HEADLESS']
        output = 'calibration/maze-headless' if target == 'calibration' else 'maze-headless'
        if target == 'calibration':
            flags += ['-DNDEBUG']
    elif target in ('regressions', 'sanitizers'):
        files = core + cli + presentation + ['tests/regressions.cpp']
        files += [str(p.relative_to(ROOT)) for p in sorted((ROOT / 'tests').glob('*_tests.cpp'))
                  if p.name not in ('app_tests.cpp', 'render_tests.cpp')]
        output = 'regressions-asan' if target == 'sanitizers' else 'regressions'
    else:
        files = core + presentation + graphics + ['tests/visibility.cpp' if target=='visibility' else 'tests/' + target + '_tests.cpp']
        if target == 'app':
            files += app
        flags += ['-Itests/support/' + ('app' if target == 'app' else 'egl')]
        link = ['-l:libEGL.so.1', '-l:libGL.so.1']
        output = target + '-tests'
    if use_art:
        files += sources('art')
        link += ['-lpng', '-lexpat']
        if 'src/graphics/Geometry.cpp' not in files: files.append('src/graphics/Geometry.cpp')
        if args.figma:
            files += sources('fig')
            link += ['-larchive', '-lzstd', '-lz']
    if target == 'sanitizers':
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer']
    else:
        flags += ['-O2']
    if target in ('render', 'app'):
        (ROOT / 'artifacts/screenshots').mkdir(parents=True, exist_ok=True)
    directory = Path('build/direct') / target
    (ROOT / directory).mkdir(parents=True, exist_ok=True)
    (ROOT / 'build' / output).parent.mkdir(parents=True, exist_ok=True)

    def compile_one(source):
        obj = directory / (source.replace('/', '_') + '.o')
        subprocess.run([*flags, '-c', source, '-o', obj], cwd=ROOT, check=True)
        return obj

    with ThreadPoolExecutor(args.jobs) as pool:
        objects = list(pool.map(compile_one, files))
    subprocess.run([*flags, *objects, *link, '-o', 'build/' + output], cwd=ROOT, check=True)


if __name__ == '__main__':
    main()
