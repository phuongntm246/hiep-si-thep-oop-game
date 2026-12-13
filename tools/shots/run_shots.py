#!/usr/bin/env python3
"""Runs the screenshot scripts of this folder through the game's script mode.

Usage: python tools/shots/run_shots.py <bin dir with oop_game.exe> [script name ...]
Each entry of SHOTS is (script, prepared save or None). The save (tools/shots/saves/*.json) is copied next
to the exe as save.json before the script starts; whatever save.json/settings.json were there are put back
afterwards. Screenshot paths inside the scripts are relative to the repository root.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SEED = "7"
SHOTS = [
    ("battle_start.txt", None),
    ("battle_drag.txt", None),
    ("battle_potion_tooltip.txt", None),
    ("battle_statuses.txt", "stage8.json"),
    ("battle_boss.txt", "boss.json"),
    ("battle_goblins.txt", "stage4.json"),
    ("battle_elite.txt", "stage6.json"),
    ("battle_victory.txt", None),
]


def run(bin_dir, script, save):
    exe = os.path.join(bin_dir, "oop_game.exe")
    kept = {}
    for name in ("save.json", "settings.json"):
        path = os.path.join(bin_dir, name)
        if os.path.exists(path):
            with open(path, "rb") as f:
                kept[name] = f.read()
            os.remove(path)
    try:
        if save:
            shutil.copyfile(os.path.join(HERE, "saves", save), os.path.join(bin_dir, "save.json"))
        code = subprocess.call([exe, "--script", os.path.join(HERE, script), "--seed", SEED], cwd=ROOT, timeout=180)
        print(f"{script}: exit {code}")
        return code
    finally:
        for name in ("save.json", "settings.json"):
            path = os.path.join(bin_dir, name)
            if os.path.exists(path):
                os.remove(path)
            if name in kept:
                with open(path, "wb") as f:
                    f.write(kept[name])


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    bin_dir = os.path.abspath(sys.argv[1])
    wanted = set(sys.argv[2:])
    failed = [s for s, save in SHOTS if (not wanted or s in wanted) and run(bin_dir, s, save) != 0]
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
