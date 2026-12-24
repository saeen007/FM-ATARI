# ARCADE

Original arcade games for the M-VAVE FM-1, in the spirit of the early home consoles. They are played on the knobs, with block graphics and one square wave for sound.

## COMET

![COMET's title page](arcade/docs/img/comet.png) ![A match](arcade/docs/img/comet_play.png)

Two shields bat a comet back and forth, and the sun in the middle bends its path. Play the FM-1, or two players on one FM-1.

| Control | On the title page | While playing |
|---|---|---|
| PLAY | Start | Pause and carry on |
| HOME | | Back to the title page |
| SELECT | | Two players: the **left** shield. Against the FM-1: your shield. Clockwise is up |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** shield. Against the FM-1: your shield |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your shield |
| K3 | POINTS to win: 3, 7, 11, 15 | Against the FM-1: also your shield |
| K4 | SUN: STILL, DRIFT, OFF | Against the FM-1: also your shield |
| Lowest two white keys | | The left shield: down, up |
| Highest two white keys | | Two players: the right shield: down, up. One player: also your shield |
| MASTER | Volume | Volume |

- The further from the middle of your shield you catch the comet, the steeper it leaves.
- Every third hit of a rally speeds it up.
- With SUN on DRIFT the sun moves up and down.
- Settings are saved when a match starts.

## Install
There is no release yet. A development build is `builds/arcade-dev.fwsc` once `sync.sh build` has pushed one. **Not tested on an FM-1 yet: back up your firmware first, and use it at your own risk.**
Settings are kept in the flash at 0xFC000, where other fm1-base firmwares may keep theirs, so those may go back to their defaults.

## Build
ARCADE builds on a current [fm1-base](https://github.com/charlesvestal/fm1-base).

    git -C ~/fm1-base pull && git -C ~/fm1-base submodule update --init --recursive
    git clone https://github.com/saeen007/FM-ATARI ~/FM-ATARI

| Command | What it does |
|---|---|
| `~/FM-ATARI/sync.sh` | Pulls the latest code and copies `arcade/` into `~/fm1-base/arcade` (which it overwrites) |
| `~/FM-ATARI/sync.sh build` | The same, then builds `arcade.fwsc` and pushes it as `builds/arcade-dev.fwsc` |
| `~/FM-ATARI/sync.sh watch` | Checks GitHub every minute, and builds and pushes when there is new code |
| `~/FM-ATARI/sync.sh host` | Builds the simulator and runs the tests |
| `~/FM-ATARI/sync.sh release 0.1` | Builds and publishes a release |

## Adding a game
1. Write `arcade/games/NAME.c` with a `cart_t` (see `arcade/cart.h`): its name, its settings for K1 to K4, and functions to start, step, take a knob, and draw. Keep the rules in a `NAME_rules.h` of their own, so they can be tested alone.
2. Include it in `arcade/app.c` and add it to the **end** of `CARTS`.

The shell does the rest: the title page with the game playing itself, SELECT to change game, pause, sound, saved settings and best scores.

## Licence
GPL-3.0 (`LICENSE`). By Junaid Syed. Built on fm1-base by Charles Vestal (MPL-2.0). Not affiliated with M-VAVE or Atari.
