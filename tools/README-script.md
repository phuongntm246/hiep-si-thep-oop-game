# Script mode (headless visual checks)

`oop_game.exe --script <file> [--seed N]` replays a text script instead of reading the real mouse and
keyboard. Use it to take screenshots or to prove a flow still works without touching the user's devices.

- Real input is ignored; the pointer the script moves is drawn on screen.
- Time is a fixed 1/60 s per frame, so the same script + seed always gives the same frames.
- `--seed N` replaces the random seed of a new run (same cards, same intents every time).
- The window does not need focus. The game closes at `quit` or at the end of the script.
- `save.json` / `settings.json` next to the exe are used as in normal play: copy a prepared save there first
  to start from a given stage (see `tools/shots/run_shots.py`).

Coordinates are virtual pixels of the 1280x720 screen. `#` starts a comment.

| Command | Meaning |
| --- | --- |
| `wait <sec>` | let the game run |
| `move <x> <y>` | move the pointer (hover, tooltips) |
| `click <x> <y>` | left press + release |
| `rclick <x> <y>` | right click (cancel) |
| `drag <x1> <y1> <x2> <y2> [sec]` | press, glide (default 0.4 s), release |
| `press <x> <y>` / `release <x> <y>` | hold the left button across other commands (shot in mid-drag) |
| `key <NAME>` | `ESC`, `ENTER`, `E`, `1`..`9`, `F11` |
| `shot <path.png>` | save the current frame (relative to the working directory) |
| `quit` | close the game |

Example (`tools/shots/battle_start.txt`):

```
wait 1.6             # buttons fade in before they accept clicks
click 640 351        # Chơi mới
wait 1.8
click 130 392        # first map node
wait 3.0             # turn banner + cards dealt
move 640 640         # hover the middle card
wait 0.6
shot tools/shots/out/battle-hover.png
```

Run every screenshot script: `python tools/shots/run_shots.py build/<dir>/bin` (or name the scripts to run
after the bin dir). It regenerates `docs/screenshots/05`, `06`, `07`, `21` and writes extra frames to
`tools/shots/out/`. `battle_victory.txt` plays the whole stage-1 battle through to the reward screen.

Tips: wait about 1.5 s after a scene change before the first click; a digit key followed by a click on an
enemy plays any card (targeted or not), which keeps scripts independent of the hand order.

## Scripts in `tools/shots/`

| Script | Start state | What it shows |
| --- | --- | --- |
| `battle_start.txt` | new run | stage 1: dealt hand, card hover, intent tooltip, draw-pile tooltip |
| `battle_drag.txt` | new run | targeted card held over the enemy (`docs/screenshots/05`), untargeted drag |
| `battle_potion_tooltip.txt` | new run | potion belt tooltip (`docs/screenshots/06`) |
| `battle_statuses.txt` | `saves/stage8.json` | Block + Strength/Weak/Vulnerable badges and tooltip (`docs/screenshots/07`) |
| `battle_boss.txt` | `saves/boss.json` | boss phase 2: aura, label, 24-damage intent (`docs/screenshots/21`) |
| `battle_goblins.txt` | `saves/stage4.json` | two enemies, potion targeting arrow, enemy turn, F11 fullscreen |
| `battle_elite.txt` | `saves/stage6.json` | elite hall, large hand, exhaust, rejected card |
| `battle_victory.txt` | new run | a whole battle played to the reward screen |
