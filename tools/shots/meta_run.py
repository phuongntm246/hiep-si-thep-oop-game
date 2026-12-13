"""Regenerates the non-battle screenshots in docs/screenshots with the game's script mode.

Usage (from the repository root):  python tools/shots/meta_run.py build/<dir>/bin [name-filter]

Each tools/shots/meta-*.txt script starts from a prepared save.json (or none) copied next to the exe, so a
screen deep in the run is reached without playing through it. No real mouse or keyboard is used.
"""
import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SHOTS = Path(__file__).resolve().parent


def save(stage, hp=62, max_hp=80, gold=164, deck=None, relics=(), potions=("health_potion",), kills=0, elites=0):
    """A save.json document in the format SaveManager reads (see tests/fixtures/saves/valid_stage4.json)."""
    if deck is None:
        deck = [("strike", False)] * 4 + [("strike", True)] + [("defend", False)] * 3 + [("defend", True)] + [
            ("bash", False), ("twin_strike", False), ("cleave", True), ("iron_skin", False), ("inflame", False)]
    return {
        "version": 1,
        "seed": 2718281828,
        "currentStage": stage,
        "player": {"currentHp": hp, "maxHp": max_hp, "gold": gold},
        "masterDeck": [{"id": card, "upgraded": upgraded} for card, upgraded in deck],
        "relics": list(relics),
        "potions": list(potions),
        "stats": {"enemiesKilled": kills, "elitesKilled": elites, "bossDefeated": False},
    }


# Ten upgraded Cleaves hit every enemy without a target, so a scripted "key 1 + click" wins any battle.
SWEEPER = [("cleave", True)] * 10
STRONG = dict(deck=SWEEPER, relics=("lantern", "strength_charm", "iron_anchor", "bronze_shield"))

# script name -> save to start from (None = no save.json) and optional broken data file.
JOBS = {
    "meta-01-menu": None,
    "meta-02-menu-continue": save(4, relics=("demon_blood",), kills=3),
    "meta-03-map": None,
    "meta-04-map-progress": save(6, hp=57, gold=212, relics=("demon_blood", "prep_bag"),
                                 potions=("health_potion", "fire_potion"), kills=4),
    "meta-08-reward": save(1, **STRONG),
    "meta-09-reward-elite": save(6, kills=4, **STRONG),
    "meta-10-event": save(3, hp=66, gold=131, kills=2),
    "meta-11-rest": save(5, hp=41, gold=178, relics=("strength_charm",), kills=4),
    "meta-14-overlays": save(4, hp=57, relics=("demon_blood",), potions=("health_potion", "energy_potion"), kills=2),
    "meta-17-shop": save(7, hp=60, gold=38, relics=("demon_blood", "war_drum"), kills=4, elites=1),
    "meta-18-defeat": save(4, hp=1, gold=121, potions=(), kills=2),
    "meta-19-victory": save(10, hp=80, gold=260, kills=6, elites=1, potions=("health_potion",),
                            deck=[("cleave", True)] * 8 + [("iron_skin", True), ("shrug_it_off", True), ("impervious", False),
                                  ("defend", True)],
                            relics=STRONG["relics"]),
    "meta-20-error": None,
}


def run(bin_dir: Path, name: str) -> None:
    exe_dir = bin_dir
    if name == "meta-20-error":
        # A copy of the runtime folder with one broken data file shows the fatal data-load screen.
        exe_dir = bin_dir.parent / "bin-broken-data"
        shutil.rmtree(exe_dir, ignore_errors=True)
        shutil.copytree(bin_dir, exe_dir, ignore=shutil.ignore_patterns("save.json", "settings.json", "screenshots"))
        cards = exe_dir / "data" / "cards.json"
        cards.write_text(cards.read_text(encoding="utf-8").replace('"value": 8', '"value": "tám"', 1), encoding="utf-8")
    for leftover in ("save.json", "settings.json"):
        (exe_dir / leftover).unlink(missing_ok=True)
    document = JOBS[name]
    if document is not None:
        (exe_dir / "save.json").write_text(json.dumps(document, indent=2), encoding="utf-8")
    script = SHOTS / f"{name}.txt"
    subprocess.run([str(exe_dir / "oop_game.exe"), "--script", str(script), "--seed", "7"], cwd=ROOT, check=False,
                   timeout=180)
    print("ran", name)


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    bin_dir = (ROOT / sys.argv[1]).resolve()
    wanted = sys.argv[2] if len(sys.argv) > 2 else ""
    for name in JOBS:
        if wanted in name:
            run(bin_dir, name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
