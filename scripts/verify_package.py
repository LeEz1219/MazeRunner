#!/usr/bin/env python3
"""Verify the committed package (release, payload hashes, function guide, links, screenshots) before rerunning tests or editing files."""
from pathlib import Path
from urllib.parse import unquote
import argparse, hashlib, json, re, struct, sys, zipfile
ROOT = Path(__file__).resolve().parents[1]
EXPECTED_RELEASE = '5.5.0'
# This is an archival, immutable design reference. The release contains fresh captures.
DESIGN_KIT = 'design/MazeRunner-v5.4.6-Figma-starter.zip'
DESIGN_KIT_SHA256 = '224296e7f14f51f866eb01ee58a6c8d8063c47a5c069332458e4569f494165c5'
DOCUMENTS = ['01-SourceCode-Deepdive-and- Explanation.md', '02-AI-Design-Deepdive.md', '03-Graphics-Design.md', '04-Build-Test-and-Reproduce.md']

def require(condition, message):
    if not condition: raise RuntimeError(message)

def release_paths():
    names = (ROOT / 'scripts/devkit-files.txt').read_text(encoding='utf-8').splitlines()
    require(len(names) == len(set(names)), 'Duplicate release path')
    for name in names:
        rel = Path(name)
        path = ROOT / rel
        require(name and rel.as_posix() == name and not rel.is_absolute() and '..' not in rel.parts,
                'Invalid release path: ' + name)
        require(path.resolve() == path, 'Release paths must not be symlinks: ' + name)
    return sorted(names)

def source_digest():
    """Hash all production headers and implementation files."""
    if __package__:
        from .evidence import digest_paths
    else:
        from evidence import digest_paths
    return digest_paths(p for p in (ROOT / 'src').rglob('*') if p.suffix in ('.hpp', '.cpp'))


def native_digest():
    """Bind validation to production, native tests and build configuration."""
    if __package__:
        from .evidence import digest_paths
    else:
        from evidence import digest_paths
    paths = [ROOT / 'CMakeLists.txt']
    paths.extend(p for folder in ('src', 'tests') for p in (ROOT / folder).rglob('*')
                 if p.suffix in ('.cpp', '.hpp', '.h'))
    paths.extend(ROOT / 'scripts' / name for name in (
        'run_cmake_validation.py', 'run_validation.py', 'build_direct.py', 'import_art.py', 'verify_art.py'))
    return digest_paths(paths)


def source_functions(source):
    """Index named file and class functions in a header or implementation file, including GLSL."""
    tokens = r'//[^\n]*|/\*.*?\*/|R"(?P<delim>\w*)\(.*?\)(?P=delim)"|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
    masked = re.sub(tokens, lambda m: re.sub(r'[^\n]', ' ', m.group()), source, flags=re.S)
    entries, scopes, depth = [], [], 0
    lines = masked.splitlines()
    for number, line in enumerate(lines, 1):
        code = line.strip()
        if not code or code.startswith('#'):
            continue
        if depth == len(scopes):
            owner = re.match(r'(?:class|struct)\s+(\w+)[^{;]*\{', code)
            namespace = re.match(r'namespace\s*([\w:]*)\s*\{', code)
            if namespace:
                scopes.append(namespace[1])
            elif owner:
                scopes.append(owner[1])
            elif '(' in code:
                prefix = code.split('(', 1)[0].strip()
                name = re.search(r'((?:\w+::)*(?:operator[!=]+|~?\w+))$', prefix)
                # A declaration may wrap onto a second line. Stop at its first
                # body or semicolon. Include explicitly deleted handle operations.
                declaration = '\n'.join(lines[number-1:number+8])
                # A default-constructed argument is not a function body.
                terminator = re.search(r'[;{]', re.sub(r'=\s*\{\s*\}', '', declaration))
                if not terminator or (terminator[0] == ';' and '=delete' not in code.replace(' ', '')):
                    continue
                if (name and not any(c in prefix[:name.start()] for c in '=;{}') and
                    (name.start() > 0 or '::' in name[0] or (scopes and name[0].lstrip('~') == scopes[-1])) and
                    not prefix.startswith((':', 'return '))):
                    entries.append((number, '::'.join(filter(None, [*scopes, name[0]]))))
        depth += line.count('{') - line.count('}')
        del scopes[depth:]
    for stage, shader in re.findall(r'(vertex|fragment)_source\s*=\s*R"glsl\((.*?)\)glsl"', source, re.S):
        first = source.index(shader, source.index(stage + '_source'))
        position = first + shader.index('void main(')
        entries.append((source.count('\n', 0, position) + 1, 'GLSL ' + stage + '::main'))
    return sorted(entries)


def function_coverage(source, guide, source_path):
    """Match each purpose and design rationale to a real definition at its linked line."""
    rows = re.findall(r'^\| \[`([^`]+)`\]\(' + re.escape(source_path) +
                      r'#L(\d+)\) \| ([^|\n]+) \| ([^|\n]+) \|$', guide, re.M)
    documented = [(int(line), name) for name, line, purpose, reason in rows if purpose.strip() and reason.strip()]
    expected = source_functions(source)
    return dict(defined_functions=len(expected), documented_functions=len(documented),
                missing=[name for line, name in expected if (line, name) not in documented],
                exact_match=bool(expected) and documented == expected)

def production_definitions():
    definitions = []
    for file in sorted((ROOT / 'src').rglob('*')):
        if file.suffix in ('.cpp', '.hpp'):
            for line, name in source_functions(file.read_text(encoding='utf-8')):
                definitions.append((file.relative_to(ROOT).as_posix(), line, name))
    return definitions


def production_coverage(guide):
    """The guide is ordered by topic. Every definition needs one exact cross-reference."""
    definitions = production_definitions()
    rows = re.findall(r'^\| \[`([^`]+)`\]\((src/[^#\n]+)#L(\d+)\) \| ([^|\n]+) \| ([^|\n]+) \|$', guide, re.M)
    links = [(file, int(line), name) for name, file, line, purpose, rationale in rows
             if purpose.strip() and rationale.strip()]
    return dict(defined_functions=len(definitions), documented_functions=len(links),
                missing=sorted(set(definitions) - set(links)), obsolete=sorted(set(links) - set(definitions)),
                exact_match=bool(definitions) and sorted(links) == sorted(definitions))


def refresh_guide(write):
    """Only relink uniquely named definitions. Leave overloads for human review."""
    path = ROOT / DOCUMENTS[0]
    original = path.read_text(encoding='utf-8')
    candidate = original
    if write:
        locations = {}
        for filename, line, name in production_definitions():
            locations.setdefault((filename, name), []).append(line)

        def update(match):
            lines = locations.get((match['path'], match['name']), [])
            if len(lines) != 1:
                return match[0]
            return match['head'] + str(lines[0]) + ')'

        candidate = re.sub(r'^(?P<head>\| \[`(?P<name>[^`\n]+)`\]\((?P<path>src/[^#\n]+)#L)\d+\)',
                           update, original, flags=re.M)
    report = production_coverage(candidate)
    if not report['exact_match']:
        for issue in ('missing', 'obsolete'):
            for filename, line, name in report[issue]:
                print(f'{issue}: {name} ({filename}#L{line})', file=sys.stderr)
        raise RuntimeError('Check overloads, duplicate or missing rows, and rationales. No guide written.')
    if candidate != original:
        path.write_text(candidate, encoding='utf-8')
    print(f"PASS: {report['documented_functions']} indexed functions. "
          + ('Guide links updated.' if candidate != original else 'Guide unchanged.'))


def verify_evidence(manifest):
    """Recompute pass/fail from measurements, even if someone refreshed all file hashes."""
    from audit_documentation import assess
    root = ROOT / 'artifacts/results'
    audit = json.loads((root / 'documentation-audit.json').read_text(encoding='utf-8'))
    require(audit.get('release') == EXPECTED_RELEASE and audit.get('status') == 'passed',
            'A passing release audit is required')
    coverage, checks, _, _, replay, cmake = assess(release_paths())
    require(audit.get('source_sha256') == coverage['source_sha256'], 'Audit source mismatch')
    require(audit.get('checks') == checks and all(checks.values()), 'Audit evidence failed or changed')
    require(json.loads((root / 'documentation-coverage.json').read_text()) == coverage,
            'Function coverage differs from approved evidence')
    calibration = json.loads((root / 'calibration.json').read_text())
    recorded = manifest['validation']
    require(recorded['paired_replays'] == replay['cases'] and recorded['replay_mismatches'] == 0
            and recorded['benchmark_games'] == calibration['total_games']
            and recorded['calibration_pooled_escape_rates'] == {
                level: data['escape_rate'] for level, data in calibration['pooled_calibration'].items()}
            and recorded['ctest_tests'] == cmake['summary']['tests_total']
            and recorded['cmake_configure_build_ctest'] == 'passed', 'Invalid manifest evidence summary')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    options = parser.add_mutually_exclusive_group()
    options.add_argument('--check-guide', action='store_true', help='check only function guide links')
    options.add_argument('--refresh-guide', action='store_true', help='repair only unambiguous function table links')
    args = parser.parse_args()
    if args.check_guide or args.refresh_guide:
        refresh_guide(args.refresh_guide)
        return
    manifest=json.loads((ROOT/'manifest.json').read_text(encoding='utf-8'))
    require(manifest['release']==EXPECTED_RELEASE,'Incorrect manifest release')
    expected = {entry['path']: entry['sha256'] for entry in manifest['files']}
    require(len(expected) == len(manifest['files']), 'Duplicate manifest entries')
    approved = release_paths()
    require(set(expected) == set(approved), 'Manifest membership differs from scripts/devkit-files.txt')
    for entry in manifest['files']:
        path=(ROOT/entry['path']).resolve()
        require(path.is_relative_to(ROOT), 'Unsafe manifest path: '+entry['path'])
        require(path.is_file(), 'Missing payload: '+entry['path'])
        raw=path.read_bytes()
        require(len(raw)==entry['bytes'], 'Size mismatch: '+entry['path'])
        require(hashlib.sha256(raw).hexdigest()==entry['sha256'], 'SHA-256 mismatch: '+entry['path'])
    sums=(ROOT/'SHA256SUMS').read_text(encoding='utf-8').splitlines()
    ledger = {}
    for line in sums:
        digest,name=line.split('  ',1)
        require(name not in ledger, 'Duplicate checksum: '+name)
        ledger[name] = digest
        path=(ROOT/name).resolve()
        require(path.is_relative_to(ROOT),'Unsafe checksum path')
        require(path.is_file() and hashlib.sha256(path.read_bytes()).hexdigest()==digest,'Checksum mismatch: '+name)
    expected['manifest.json'] = hashlib.sha256((ROOT/'manifest.json').read_bytes()).hexdigest()
    require(ledger == expected, 'Checksum ledger and manifest do not cover the same payload')
    require(sorted(name for name in approved if '/' not in name and name.endswith('.md'))==DOCUMENTS,'Expected exactly the four documented Markdown files')
    require(manifest['source']['path'] == 'src/', 'Manifest must identify the modular source tree')
    require(source_digest() == manifest['source']['sha256'], 'Source tree hash differs from the manifest')
    verify_evidence(manifest)
    require(all(p.relative_to(ROOT).as_posix() in approved for p in (ROOT / 'src').rglob('*')
                if p.suffix in ('.hpp', '.cpp')), 'Unlisted production module')
    guide = (ROOT / DOCUMENTS[0]).read_text(encoding='utf-8')
    inventory = f"{len(list((ROOT / 'src').rglob('*.cpp')))} C++ implementation files and " \
                f"{len(list((ROOT / 'src').rglob('*.hpp')))} headers"
    for name in (DOCUMENTS[3], '.github/README.md'):
        require(inventory in (ROOT / name).read_text(encoding='utf-8'), 'Stale source counts in ' + name)
    coverage = production_coverage(guide)
    require(coverage['exact_match'], 'Function guide definitions, source links or rationales differ from production')
    for document in [*DOCUMENTS, '.github/README.md', 'art/README.md', 'assets/sprites/README.md']:
        data=(ROOT/document).read_text(encoding='utf-8')
        data=re.sub(r'<code>.*?</code>', '', data, flags=re.S)
        data=re.sub(r'```.*?```', '', data, flags=re.S)
        data=re.sub(r'`[^`\n]*`', '', data)
        for target in re.findall(r'!?\[[^\]\n]*\]\(([^)\n]+)\)',data):
            if target.startswith(('https://','http://','mailto:')):continue
            path,_,anchor=target.partition('#')
            path=unquote(path)
            resolved=(ROOT/document).parent.joinpath(path).resolve() if path else ROOT/document
            require(resolved.is_relative_to(ROOT),'Local link escapes the package: '+target)
            require(resolved.exists(),f'Broken local link in {document}: {target}')
            if resolved.suffix in ('.cpp', '.hpp') and anchor.startswith('L'):
                require(re.fullmatch(r'L[1-9]\d*',anchor) and int(anchor[1:]) <= len(resolved.read_text(encoding='utf-8').splitlines()),
                        'Invalid source line: '+target)
    pngs=[ROOT/name for name in approved if Path(name).parent.as_posix()=='artifacts/screenshots' and name.endswith('.png')]
    require(len(pngs)==19,'Expected nineteen screenshots')
    starter = ROOT / DESIGN_KIT
    require(DESIGN_KIT in approved and hashlib.sha256(starter.read_bytes()).hexdigest() == DESIGN_KIT_SHA256,
            'Archived Figma reference differs from the approved 5.4.6 kit')
    with zipfile.ZipFile(starter) as kit:
        names = set(kit.namelist())
        require(len(names) == len(kit.infolist()) and kit.testzip() is None, 'Bad designer ZIP')
        require({'OPEN-FIRST.html', 'Screen-copy.txt', 'art/NOTICE.txt'} <= names, 'Missing handoff material')
        require(sum(n.startswith('layouts/') and n.endswith('.svg') for n in names) == 10,
                'Expected ten screen layouts')
        for path in pngs:
            require('captures/' + path.name in names, 'Missing historical capture: ' + path.name)
        for folder, prefix in [('design/masters', 'editable'), ('art/PNG', 'reference')]:
            files = [x for x in (ROOT / folder).iterdir() if x.suffix in ('.png', '.svg')]
            require(len(files) == 12, 'Expected twelve exports in ' + folder)
            for path in files:
                require(kit.read(prefix + '/' + path.name) == path.read_bytes(), 'Stale starter: ' + path.name)
        for entry in ['art/MazeRunner-Monsters.fig', 'art/Examples/Blue-Goblin.fig', 'art/NOTICE.txt']:
            require(kit.read(entry) == (ROOT / entry).read_bytes(), 'Stale starter: ' + entry)
    for path in pngs:
        raw=path.read_bytes()
        require(raw[:8]==b'\x89PNG\r\n\x1a\n','Invalid PNG signature: '+path.name)
        w,h=struct.unpack('>II',raw[16:24])
        require(w>0 and h>0,'Invalid PNG dimensions: '+path.name)
    print(f'PASS: V{EXPECTED_RELEASE}; {len(manifest["files"])} payload hashes; source matches manifest; {coverage["documented_functions"]} documented functions; four Markdown guides; local links; nineteen PNGs.')
    print('This validates package integrity, not native-platform build or gameplay behavior.')

if __name__=='__main__':
    try:main()
    except Exception as error:
        print('FAIL: '+str(error),file=sys.stderr)
        sys.exit(1)
