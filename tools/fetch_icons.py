#!/usr/bin/env python3
"""Builds assets/icons/ from the game-icons.net archive (CC BY 3.0, white on transparent).

Usage: python tools/fetch_icons.py [path/to/game-icons.net.png.zip]
Without an argument the archive is downloaded to the temp folder. Each role below lists candidate icon names
(first one present in the archive wins); the file is saved as assets/icons/<role>.png (grey+alpha, <= 256 px) and
credited in assets/icons/LICENSE.txt. The game looks icons up by role name and falls back to a drawn glyph, so
a missing role never breaks it.
"""
import io
import os
import sys
import tempfile
import urllib.request
import zipfile

from PIL import Image

URL = "https://game-icons.net/archives/png/zip/ffffff/transparent/game-icons.net.png.zip"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "icons")
BIG = 256    # combatant illustrations
SMALL = 128  # everything else

ROLES = {
    # cards (data/cards.json ids)
    "card_strike": ["broadsword", "plain-dagger"],
    "card_defend": ["checked-shield", "shield"],
    "card_bash": ["shield-bash", "mace-head"],
    "card_iron_wave": ["sword-clash", "shield-reflect", "sword-array"],
    "card_twin_strike": ["crossed-swords", "dual-swords"],
    "card_cleave": ["axe-swing", "battle-axe"],
    "card_pommel_strike": ["sword-hilt", "pointy-sword", "stiletto"],
    "card_shrug_it_off": ["shoulder-armor", "muscle-up", "armor-vest"],
    "card_quick_jab": ["punch-blast", "punch", "fist"],
    "card_clothesline": ["mighty-force", "grab", "fist"],
    "card_blood_drain": ["fangs", "bleeding-wound", "drop"],
    "card_uppercut": ["thrust", "impact-point", "punch"],
    "card_iron_skin": ["metal-scales", "breastplate", "armor-vest"],
    "card_seeing_red": ["bleeding-eye", "angry-eyes", "evil-eyes"],
    "card_battle_trance": ["card-draw", "third-eye", "meditation"],
    "card_inflame": ["burning-passion", "flame", "fire"],
    "card_intimidate": ["screaming", "terror", "shouting"],
    "card_bludgeon": ["spiked-mace", "flanged-mace", "wood-club"],
    "card_impervious": ["layered-armor", "edged-shield", "bordered-shield"],
    "card_offering": ["sacrificial-dagger", "bleeding-heart"],
    "card_reaper": ["grim-reaper", "scythe"],
    "card_default": ["card-random", "card-play", "stack"],
    # combatants (data/enemies.json ids)
    "hero": ["visored-helm", "closed-barbute", "black-knight-helm"],
    "enemy_slime_small": ["slime", "gooey-daemon", "transparent-slime"],
    "enemy_cultist": ["cultist", "hooded-figure", "cowled"],
    "enemy_goblin_scout": ["goblin-head", "goblin", "orc-head"],
    "enemy_poison_mage": ["plague-doctor-profile", "witch-face", "wizard-face"],
    "enemy_dark_knight": ["black-knight-helm", "dark-squad", "visored-helm", "closed-barbute"],
    "enemy_dark_lord": ["overlord-helm", "daemon-skull", "crowned-skull", "horned-skull"],
    "enemy_default": ["evil-minion", "imp", "monster-grasp"],
    # relics / potions (data ids)
    "relic_demon_blood": ["heart-drop", "bleeding-heart", "drop"],
    "relic_strength_charm": ["gem-pendant", "emerald-necklace", "necklace"],
    "relic_iron_anchor": ["anchor"],
    "relic_prep_bag": ["knapsack", "swap-bag", "backpack"],
    "relic_blood_vial": ["vial", "round-bottom-flask"],
    "relic_war_drum": ["drum", "war-drum", "bongo"],
    "relic_lantern": ["lantern-flame", "lantern", "old-lantern"],
    "relic_bronze_shield": ["round-shield", "roman-shield", "shield"],
    "relic_default": ["gem-pendant", "crystal-shine", "rune-stone"],
    "potion_health_potion": ["heart-bottle", "health-potion"],
    "potion_energy_potion": ["fizzing-flask", "bubbling-flask"],
    "potion_fire_potion": ["fire-bottle", "molotov"],
    "potion_block_potion": ["standing-potion", "potion-ball"],
    "potion_weak_potion": ["poison-bottle", "square-bottle"],
    "potion_strength_potion": ["potion-of-madness", "brandy-bottle", "round-bottom-flask"],
    "potion_default": ["potion-ball", "round-bottom-flask"],
    # intents and statuses
    "intent_attack": ["sword-wound", "crossed-swords", "broadsword"],
    "intent_block": ["shield", "checked-shield"],
    "intent_buff": ["strong", "upgrade", "muscle-up"],
    "intent_debuff": ["cursed-star", "poison-cloud", "death-zone"],
    "intent_unknown": ["uncertainty", "help"],
    "status_strength": ["biceps", "muscle-up", "strong"],
    "status_weak": ["broken-bone", "despair", "back-pain"],
    "status_vulnerable": ["cracked-shield", "broken-shield", "shattered-heart"],
    # map nodes
    "node_battle": ["crossed-swords", "sword-clash"],
    "node_elite": ["horned-helm", "daemon-skull", "spiked-halo"],
    "node_boss": ["crowned-skull", "skull-crossed-bones", "death-skull"],
    "node_rest": ["campfire"],
    "node_shop": ["shop", "swap-bag", "coins"],
    "node_event": ["locked-chest", "chest", "open-chest"],
    # shared UI glyphs
    "heart": ["hearts", "heart-inside", "heart-plus"],
    "coin": ["two-coins", "coins", "cash"],
    "energy": ["lightning-bolt", "power-lightning", "electric"],
    "deck": ["card-pickup", "stack", "card-draw"],
    "discard": ["card-discard", "card-play", "stack"],
    "exhaust": ["card-burn", "burning-book", "flame"],
    "shield": ["shield", "checked-shield"],
    "sword": ["broadsword", "plain-dagger"],
    "skull": ["death-skull", "skull-crossed-bones", "dead-head"],
    "campfire": ["campfire"],
    "chest": ["open-chest", "open-treasure-chest", "chest"],
    "merchant": ["hooded-figure", "trade", "shop"],
    "settings": ["cog", "gears", "settings-knobs"],
    "anvil": ["anvil", "anvil-impact"],
    "sleep": ["night-sleep", "sleepy", "bed"],
    "trophy": ["trophy", "laurels-trophy", "trophy-cup"],
    "lock": ["padlock", "locked-fortress"],
    "check": ["check-mark", "confirmed"],
    "upgrade": ["upgrade", "armor-upgrade"],
    "trash": ["trash-can", "card-burn"],
    "map": ["treasure-map", "scroll-unfurled"],
    "scroll": ["scroll-unfurled", "tied-scroll"],
    "flag": ["flying-flag", "knight-banner"],
    "speaker": ["speaker", "sound-on"],
    "speed": ["speedometer", "fast-forward-button"],
    "pause": ["pause-button"],
    "play": ["play-button"],
    "exit": ["exit-door", "entry-door"],
    "save": ["save", "floppy-disk"],
    "hourglass": ["hourglass", "sands-of-time"],
    "relic": ["gem-pendant", "crystal-shine"],
    "potion": ["potion-ball", "round-bottom-flask"],
    "cards": ["card-random", "stack"],
    "crown": ["crown", "queen-crown"],
    "star": ["round-star", "star-formation"],
}
BIG_ROLES = ("hero", "enemy_")


def archive(path):
    if path:
        return zipfile.ZipFile(path)
    cached = os.path.join(tempfile.gettempdir(), "game-icons.net.png.zip")
    if not os.path.exists(cached):
        urllib.request.urlretrieve(URL, cached)
    return zipfile.ZipFile(cached)


def main():
    zf = archive(sys.argv[1] if len(sys.argv) > 1 else None)
    by_name = {}
    for entry in zf.namelist():
        if entry.endswith(".png"):
            parts = entry.split("/")
            by_name.setdefault(parts[-1][:-4], (entry, parts[-2]))
    os.makedirs(OUT, exist_ok=True)
    credits, missing = [], []
    for role, candidates in ROLES.items():
        hit = next((c for c in candidates if c in by_name), None)
        if hit is None:
            missing.append(role)
            continue
        entry, author = by_name[hit]
        size = BIG if role.startswith(BIG_ROLES) else SMALL
        image = Image.open(io.BytesIO(zf.read(entry))).convert("RGBA").resize((size, size), Image.LANCZOS)
        alpha = image.getchannel("A")
        Image.merge("LA", (Image.new("L", image.size, 255), alpha)).save(
            os.path.join(OUT, role + ".png"), optimize=True)
        credits.append((role, hit, author))
    with open(os.path.join(OUT, "LICENSE.txt"), "w", encoding="utf-8", newline="\n") as out:
        out.write("Icons from https://game-icons.net, licensed under CC BY 3.0\n"
                  "(https://creativecommons.org/licenses/by/3.0/). Resized and renamed for this project.\n\n"
                  "file -> original icon, author\n")
        for role, name, author in sorted(credits):
            out.write(f"{role}.png -> {name}, by {author}\n")
    print(f"{len(credits)} icons written to {OUT}")
    if missing:
        print("no candidate found for:", ", ".join(missing))


if __name__ == "__main__":
    main()
