#!/usr/bin/env python3
"""Exercise the real CLI and optionally compare offscreen OpenGL captures."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "art"
FIG = ART / "MazeRunner-Monsters.fig"
BLUE = ART / "Examples" / "Blue-Goblin.fig"


def validate(binary, path, expected=True):
    run = subprocess.run([binary, "--check-figma", path], text=True, capture_output=True, timeout=20)
    if expected:
        if run.returncode or "OK: all 10" not in run.stdout:
            raise RuntimeError(f"{path.name} failed to load\n{run.stdout}\n{run.stderr}")
    elif run.returncode != 1 or "Error:" not in run.stderr:
        raise RuntimeError(f"Expected a clean rejection for {path.name}\n{run.stdout}\n{run.stderr}")


def render(exe, directory, *args):
    shots = directory / "artifacts" / "screenshots"
    shots.mkdir(parents=True)
    subprocess.run([exe, *args], cwd=directory, check=True, timeout=300)
    hashes = {f.stem: hashlib.sha256(f.read_bytes()).digest() for f in shots.glob("*.ppm")}
    expected = {p.stem for p in (ROOT / "artifacts/screenshots").glob("*.png")}
    if len(hashes) != 19 or not {"setup", "monsters", "hud", "game", "states"}.issubset(hashes):
        raise RuntimeError("Incomplete OpenGL captures")
    if expected and expected != set(hashes):
        raise RuntimeError("Committed and rendered screenshot names differ")
    return hashes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="Desktop or headless binary built with MAZERUNNER_FIGMA")
    parser.add_argument("--renderer", type=Path, help="Optional import-enabled EGL render test executable")
    args = parser.parse_args()
    game = args.game.resolve()
    with TemporaryDirectory(prefix="maze-art-") as tmp:
        root = Path(tmp)
        for source in (FIG, BLUE, ART / "PNG"):
            validate(game, source)
        with ZipFile(FIG) as package:
            canvas = package.read("canvas.fig")
        for name, payload in (("empty", b""), ("bad magic", b"!" + canvas[1:]),
                              ("short", canvas[:10]), ("truncated", canvas[:-1]),
                              ("bad length", canvas[:12] + b"\xff" * 4 + canvas[16:])):
            path = root / (name + ".fig")
            with ZipFile(path, "w") as broken:
                broken.writestr("canvas.fig", payload)
            validate(game, path, False)
        folder = root / "missing frame"
        shutil.copytree(ART / "PNG", folder)
        (folder / "bat.png").unlink()
        validate(game, folder, False)
        shutil.copy(ART / "Figma-Masters.png", folder / "bat.png")
        validate(game, folder, False)
        validate(game, ART / "Cast.png", False)
        print("PASS: 3 valid sources and 8 clean rejections.", flush=True)
        if args.renderer:
            exe = args.renderer.resolve()
            default = render(exe, root / "builtin")
            if default != render(exe,root/"svg",ROOT/"design/masters"):
                raise RuntimeError("Approved SVG masters differ from defaults")
            reference = render(exe,root/"fig",FIG)
            if reference != render(exe,root/"png",ART/"PNG") or reference != render(exe,root/"ref-svg",ART/"SVG"):
                raise RuntimeError("Bundled Figma, PNG and SVG drawings disagree")
            alternate=render(exe,root/"alt-png",ART/"Alternate/PNG")
            if alternate != render(exe,root/"alt-svg",ART/"Alternate/SVG") or alternate["monsters"]==reference["monsters"]:
                raise RuntimeError("Alternate artwork must differ from default and match across formats.")
            edited = render(exe, root / "edited", BLUE)
            if any(edited[k] == reference[k] for k in ("setup", "monsters")):
                raise RuntimeError("The blue goblin must change both Setup and the in-game gallery.")
            print(f"PASS: {len(default)} matching captures per source. Blue goblin changed Setup and the gallery.")


if __name__ == "__main__":
    main()
