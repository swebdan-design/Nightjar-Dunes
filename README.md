# Nightjar Dunes

A spin-off of Nightjar set in the desert. This is the browser prototype, held to Nintendo DS limits
(two 256 × 192 screens, about 2,048 triangles a frame). There is no DS build yet.

Open `concept/index.html` in a browser. There is nothing to install or build.

| File | What it holds |
| --- | --- |
| `sand.js` | Driving: Nightjar's car handling in metres, with sand under it. `TUNE` holds the four main settings |
| `foot.js` | The pilot on foot and gliding, his parked ride and the whistle |
| `pilot.js`, `parks.js` | Copied from Nightjar's `concept/`: the pilot's sprites, and his riding figure |
| `fleet.js` | The vehicles, board and parasail, with each machine's handling numbers |
| `world.js` | Dunes, the jump circuit, ramps, tyre tracks and secrets |
| `draw.js` | Software 3D and the ink-dot look |
| `game.js` | Modes, tricks, autopilot, camera and touch screen |
| `page.js` | Buttons, tuning sliders and the page around the game |

## Checks

Both need Playwright with Chromium:

    node tests/play.js "$PWD/concept"      # every move by hand, then laps on autopilot
    node tests/handling.js "$PWD/concept"  # speed, stopping, sink and slide on each kind of sand
