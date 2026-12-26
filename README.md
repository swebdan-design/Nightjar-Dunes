# Nightjar Dunes

A spin-off of Nightjar set in the desert, for the Nintendo DS. `concept/` is the browser prototype; `ds/` is the real thing,
built from the same desert, models, pilot and map icons.

## The DS game

`ds/nightjar-dunes.nds` runs in a DS emulator (melonDS, DeSmuME) or from a flash card. Tested in DeSmuME only so far, not on a real DS.

| | Driving | On foot | Sandboard | Parasail |
| --- | --- | --- | --- | --- |
| A | Go | Jump, again for wings | Jump | Let go |
| B | Brake, reverse | Run | Grab | |
| R | Slide (with left or right). Alone: the machine's special | Board, once found | Hold by the Whale to grind it | |
| Y | Get out. In the air: wings. At the Sphinx: hitch up | Get in, or whistle | Step off | Let go |

Start: play, or pause and read the controls. Select: autopilot. X: ink colours. Touch the map: read about a place and mark it;
Select then drives there.

Everything is on the map with its own picture: the Nubian (buggy), Nacunda (truck) and Courser (bike) wherever they were
left, the Pallid sandboard, the Sphinx parasail, the Whale, the Tower, Luna, three dust devils, five jumps and the Sendline.

### Building

With Docker and Node: `ds/build.sh`. With BlocksDS installed: `node ds/tools/bake.js && make -C ds`.

### Checks

    cd ds && make test && pip install py-desmume pillow
    python3 tests/play.py foot shots.png      # parts: laps0 laps1 laps2 drive foot fun map

Each part plays the test build in an emulator with no window, checks it, and saves pictures.

## The browser prototype

Open `concept/index.html`. There is nothing to install or build.

| File | What it holds |
| --- | --- |
| `sand.js` | Driving: Nightjar's car handling in metres, with sand under it. `TUNE` holds the four main settings |
| `foot.js` | The pilot on foot and gliding, his parked ride and the whistle |
| `pilot.js`, `parks.js` | Copied from Nightjar's `concept/`: the pilot's sprites, and his riding figure |
| `fleet.js` | The vehicles, board and parasail, with each machine's handling numbers |
| `world.js` | Dunes, the jump circuit, ramps, tyre tracks and secrets |
| `icons.js` | The map pictures |
| `draw.js` | Software 3D and the ink-dot look |
| `game.js` | Modes, tricks, autopilot, camera and touch screen |
| `page.js` | Buttons, tuning sliders and the page around the game |

Both checks need Playwright with Chromium:

    node tests/play.js "$PWD/concept"      # every move by hand, then laps on autopilot
    node tests/handling.js "$PWD/concept"  # speed, stopping, sink and slide on each kind of sand
