# FM-ATARI

Original arcade games for the M-VAVE FM-1, in the spirit of the early home consoles. They are played on the knobs, with block graphics and simple sounds made in code.

![The opening](arcade/docs/img/intro.png)

**[Play it in your browser](https://saeen007.github.io/FM-ATARI/play/)** · [Big screen](https://saeen007.github.io/FM-ATARI/screen/) · [Watch the tour](https://saeen007.github.io/FM-ATARI/) · [Cheat sheet](https://saeen007.github.io/FM-ATARI/cheatsheet.html) · [Get the firmware](https://github.com/saeen007/FM-ATARI/releases/latest)

Twenty-nine games. For one or two players: COMET, MOTHS, ECHO, SUMO, TANDEM, INK, MORTAR, BEACON, TANK FIGHT, HARPOON, REEL, ORBIT, FORGE, YARN, HOOPS, PUCK, SLUGGER, TAG, TOW, GLIDER, DOORS, VROOM, BOXING and CRAG. For one: TRENCH, KILN, DRONE, BROOD and SAUCER.

At power-on the name lights up with a short tune; any button skips it.

## The big screen

![A game on a monitor, with two FM-1s as the controllers](docs/img/bigscreen.jpg)

Play on a computer, a tablet, a phone or a TV, with the FM-1 as the controller. There is nothing to install on a computer: plug the FM-1 in over USB, open **[the big screen page](https://saeen007.github.io/FM-ATARI/screen/)**, press Start and allow MIDI. The FM-1 needs FM-ATARI 2.0 or later.

| On | Use |
|---|---|
| A computer | Chrome, Edge or Firefox |
| Android | Chrome |
| iPhone, iPad | A browser app with MIDI, such as the free [MIDIWeb Browser](https://apps.apple.com/app/midiweb-browser/id6757226617). Safari has no MIDI |

- The games fill the screen, with its sound. The FM-1 shows BIG SCREEN, and lights the keys the game wants.
- With two FM-1s plugged in, each player takes one.
- Without one, most games play on a computer's keyboard.
- Closing the page gives the FM-1 its own games back. The page keeps its own settings and best scores.

How they talk is in [`arcade/screen.h`](arcade/screen.h): plain MIDI control changes on channel 16. After a change to a game, `tools/build.py arcade --web` in fm1-base and `arcade/tools/make_site.py --screen` bring the page up to date.

## COMET

![COMET's title page](arcade/docs/img/comet.png) ![A match](arcade/docs/img/comet_play.png)

Two shields bat a comet back and forth, and the sun in the middle bends its path. Play the FM-1, or two players on one FM-1.

| Control | On the title page | While playing |
|---|---|---|
| PLAY | Start | Pause and carry on |
| HOME | | Back to the title page |
| SELECT | Change game | Two players: the **left** shield. Against the FM-1: your shield. Clockwise is up |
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

## MOTHS

![MOTHS's title page](arcade/docs/img/moths.png) ![A match](arcade/docs/img/moths_play.png)

Two geckos on their posts, and a lantern full of moths between them. Climb with your knob, and hold a key to shoot your tongue: it grows until you let go. The most points when the time is up wins.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Two players: the **left** gecko climbs. Against the FM-1: yours. Clockwise is up |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** gecko climbs. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your gecko |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also your gecko |
| K4 | WASPS: NONE, ONE, TWO | Against the FM-1: also your gecko |
| Lowest two white keys | | The left tongue (either key) |
| Highest two white keys | | Two players: the right tongue. Against the FM-1: also yours |

- A moth is 1 point and a gold moth 3, once it is reeled in.
- A gecko can't climb while its tongue is out.
- A wasp (red) dazes a gecko for a second and a half.

## TRENCH

![TRENCH's title page](arcade/docs/img/trench.png) ![A dive](arcade/docs/img/trench_play.png)

One player. Sink a submarine down a trench that narrows and darkens, for as long as your hulls and your air last. The best score is kept.

| Control | On the title page | While diving |
|---|---|---|
| SELECT | Change game | Steer; clockwise is right |
| K1 | LEVEL: EASY, NORMAL, HARD | Steer |
| K2 | HULLS: 3 or 5 | Steer |
| K3 | | Steer |
| K4 | | Diving speed: three steps |
| Lowest and highest two white keys | | Fire torpedoes (hold to keep firing) |

- A row down is 1 point, a mine 10, a jellyfish 15, a stone door 50. A door takes three torpedoes.
- The bar along the bottom is your air: 24 seconds of it. A bubble fills it right up, and is 5 points. The bar flashes when it is low; with none left you lose a hull.
- Islands of rock part the trench into two narrow channels. Pick a side in time: a bubble may be in either.
- Pearls lie in trails: 2 points, then 4, 6 and so on up to 20, until you miss one.

## KILN

![KILN's title page](arcade/docs/img/kiln.png) ![A firing](arcade/docs/img/kiln_play.png)

One player. A round drum of 12 columns turns in front of you, and pieces of coloured glass fall in the middle. Four or more of a colour that touch melt, and what falls after may melt too: a chain, worth more each time. It ends when glass is left over the drum's edge. The best score is kept.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Turn the drum |
| K1 | LEVEL: EASY, NORMAL, HARD | Turn the drum |
| K2 | COLOURS: 3, 4, 5 | Turn the piece |
| K3 | | Turn the piece |
| K4 | | Clockwise: the piece down a row a click |
| Lowest two white keys | | Turn the piece left, right |
| Second highest white key | | Hold: fall fast |
| Highest white key | | Drop |

- Every cell of a piece falls as far as it can by itself. The outlines show where.
- The back of the drum is out of sight: the bars at the bottom right show every column's height, the one in front lit.
- An ember (orange) melts every cell of the colour it lands on.
- Every 30 cells melted turn the HEAT up, and the glass falls faster.

## DRONE

![DRONE's title page](arcade/docs/img/drone.png) ![In the tunnels](arcade/docs/img/drone_play.png)

One player, from an idea of Junaid Syed's. A drone flies on by itself through narrow forking tunnels. Turn it, shoot the enemy drones on patrol, and take the gold: there is some in every tunnel, and at every dead end. All of it taken ends the round, and the next tunnels are bigger. Touch a wall or an enemy and the drone is wrecked. The best score is kept.

| Control | On the title page | While flying |
|---|---|---|
| SELECT | Change game | Turn the drone; clockwise is clockwise |
| K1 | LEVEL: EASY, NORMAL, HARD | The same |
| K2 | DRONES: 1, 3, 5 | The same |
| K3, K4 | | The same |
| Second highest white key | | Fly backwards, and forwards again |
| Highest white key | | Fire; hold to keep firing |

- HARD is faster, in narrower tunnels, with one more enemy, and they hunt harder.
- Shots go the way the drone is flying: in reverse, the gun fires backwards.
- An enemy is 25 points, and another takes its place after a while. Each later round has more of them. The red dots on the map are the near ones.
- The dots show the way it is going: green forwards, red backwards.
- The map at the bottom right shows the tunnels flown, gold where some was left behind, and dimly the forks not tried yet.
- A nugget is 10 points, and a round 50 times its number. The next drone starts at the nearest fork.

## BROOD

![BROOD's title page](arcade/docs/img/brood.png) ![A stage](arcade/docs/img/brood_play.png)

One player. A hen crosses roads and railway lines to her henhouse. Getting across wins the stage, and the next one is busier. Her chicks are lost on the verges: hop to one and it follows in her steps. The best score is kept.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Clockwise: hop on. Back: hop back |
| K1 | LEVEL: EASY, NORMAL, HARD | Hop right and left |
| K2 | HENS: 3 or 5 | |
| K3, K4 | | The same as SELECT and K1, further apart |
| Lowest two white keys | | Hop left, right |
| Highest two white keys | | Hop back, on |

- Cars, vans, log trucks and buses keep their lanes. A railway's lights flash and its bell rings for a second and a half before a train.
- A new row is 5 points, a crossing 100. One chick brought home is 50, two 150, three 300, four 500, and all of a stage's chicks 100 more.
- The line of chicks can be hit too: a chick that is goes back to where it was lost.
- Hay bales are in the way.

## ECHO

![ECHO's title page](arcade/docs/img/echo.png) ![Singing back](arcade/docs/img/echo_play.png)

Two owls on facing cliffs. One calls a tune, and the other sings it back. The left owl has the lowest twelve keys, from F to E, and the right owl has the same notes an octave up.

- **Two players** call in turn. A wrong note, or silence, costs the one answering a heart. Once both have called, the tunes get a note longer. The last one with hearts wins. If a caller thinks for too long, the FM-1 finishes the tune.
- **Against the FM-1**, it calls one tune that grows by a note each time you get it right. Sing on either half. After a mistake it calls the same tune again.

| Knob on the title page | What it sets |
|---|---|
| K1 | VERSUS: FM-1 or PLAYER |
| K2 | LEVEL: on EASY the next key lights up if you hesitate; on NORMAL the keys light as the tune is called; on HARD you have only your ears |
| K3 | HEARTS: 1, 3, 5 |
| K4 | KEYS: WHITE only, or ALL |

## SUMO

![SUMO's title page](arcade/docs/img/sumo.png) ![A round](arcade/docs/img/sumo_play.png)

Two spinning tops on a round table that shrinks. Shove the other one over the edge.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Two players: the **left** top steers. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** top steers. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your top |
| K3 | WINS: 2, 3 or 5 rounds | Against the FM-1: also your top |
| K4 | TABLE: WOOD or ICE | Against the FM-1: also your top |
| Lowest two white keys | | The left shove: hold to wind it up, let go to dart |
| Highest two white keys | | Two players: the right shove. Against the FM-1: also yours |

- A top always drifts the way it points, so keep steering.
- The longer the wind-up, the harder the shove, but a top that is winding up is slow, and is thrown further when it is hit.
- The table starts to shrink after 5 seconds. On ICE the tops slide on.

## TANDEM

![TANDEM's title page](arcade/docs/img/tandem.png) ![In the cave](arcade/docs/img/tandem_play.png)

Two moles in propeller hats carry a plank of eggs through a cave, one at each end. Play it alone with a hand for each end, or with a friend at the other one. The best score is kept.

| Control | On the title page | While carrying |
|---|---|---|
| SELECT | Change game | The **left** end up and down; clockwise is up |
| K1 | LEVEL: EASY, NORMAL, HARD | The **right** end; K2, K3 and K4 do the same |
| Lowest two white keys | | The left end down, up |
| Highest two white keys | | The right end down, up |

- On a sloping plank the eggs roll, and one that rolls off is lost. So is one each time a mole or the plank touches rock. With no eggs left it is over.
- A grub is 10 points, for either mole. An egg on a leaf is 15 and one more to carry, five at most: meet it with the plank.
- Each burrow is 20 points for every egg still on the plank, and the cave goes faster after it.

## INK

![INK's title page](arcade/docs/img/ink.png) ![A match](arcade/docs/img/ink_play.png)

Two beetles dipped in ink run over a sheet of paper and leave it their colour. The most paper when the time is up wins. SELECT steers the left beetle and K1 the right; against the FM-1, any knob steers yours. A key (a low one for the left, a high one for the right) throws a blot ahead, which also covers the other's ink and dazes a beetle it lands on. Two blots are ready at most, and they come back in time. A beetle is slower in the other's ink.

Title page: K1 VERSUS, K2 LEVEL, K3 SECONDS (30, 60, 90), K4 POTS (ink pots to run round).

## MORTAR

![MORTAR's title page](arcade/docs/img/mortar.png) ![A shot in the air](arcade/docs/img/mortar_play.png)

Two snails lob slime at each other over a mountain, in turn. SELECT aims the left snail and K1 the right (clockwise is steeper); against the FM-1, any knob aims yours. Hold a key to wind up, and let go to fire. Every hit digs a hole. A turn is 25 seconds.

Title page: K1 VERSUS, K2 LEVEL, K3 WINS (1, 2, 3), K4 WIND (CALM, BREEZE, GALE; it changes every turn).

## BEACON

![BEACON's title page](arcade/docs/img/beacon.png) ![A night](arcade/docs/img/beacon_play.png)

Two players on the same side, a lighthouse each. A ship in the light sails for the harbour and round the rocks; one in the dark only drifts. SELECT turns the left lamp and K1 the right; alone, the FM-1 keeps the right one and any knob turns yours. Hold a key to open the beam wide, while the oil lasts. Cross both beams on a rock and it gets a buoy: every ship keeps clear of it from then on. Three wrecks end it, and each night survived allows one more, up to five. The best score is kept.

Title page: K1 CREW, K2 LEVEL.

## SAUCER

![SAUCER's title page](arcade/docs/img/saucer.png) ![Near a ruby](arcade/docs/img/saucer_play.png)

One player, from an idea of Junaid Syed's. Fly a saucer among the mountains, take every ruby, and land on the platform you came from before the fuel runs out. The saucer has weight: the engine takes a moment to build up, and it goes on rising for a while when you let go. The best score is kept.

| Control | On the title page | While flying |
|---|---|---|
| SELECT | Change game | Lean the saucer; clockwise is right |
| K1 | LEVEL: EASY, NORMAL, HARD | The same |
| K2 | SAUCERS: 1, 3, 5 | The same |
| K3, K4 | | The same |
| Any lit key | | Thrust while held |

- The platform's lights are green when you are slow and upright enough to land, and red when you are not. Anywhere else, touching the ground is a crash.
- Marks at the edge of the screen show where the rubies are.
- From stage 3 a green fuel tank waits near the furthest ruby, and from stage 7 there is one half way too. From stage 4 there are caves.
- After a crash the next saucer starts from the platform with full fuel, and the rubies you had stay yours.
- A ruby is 25 points. A stage is 100 and more, with a point for each percent of fuel left. The stages are the same every time.

## TANK FIGHT

![TANK FIGHT's title page](arcade/docs/img/tank.png) ![A round](arcade/docs/img/tank_play.png)

From an idea of Junaid Syed's. Two tanks among walls, for two players or one against the FM-1. Each has 100 health; the one that runs out loses the round.

| Control | On the title page | While fighting |
|---|---|---|
| SELECT | Change game | Two players: the **left** tank turns. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** tank turns. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your tank |
| K3 | WINS: 1, 2 or 3 rounds | Against the FM-1: also your tank |
| K4 | MAP: YARD, RIVER, WOODS, RUINS | Against the FM-1: also your tank |
| Three lowest white keys | | The left tank: drive, fire, special |
| Three highest white keys | | The right tank, in the same order. Against the FM-1: also yours |

- A normal round costs 5 health. After seven the gun has to cool for 5 seconds.
- The special is loaded every 10 seconds. A direct hit costs 20, and a near one less, your own tank included. It flattens brick and bushes.
- Steel stops everything. Brick breaks after three rounds. Bushes hide a tank but don't stop a shot. Water stops a tank but not a shot.

## HARPOON

![HARPOON's title page](arcade/docs/img/harpoon.png) ![A ping](arcade/docs/img/harpoon_play.png)

Two submarines hunt each other in the dark, for two players or one against the FM-1. Neither sub is seen, not even by its own captain, until something gives it away. The dial at the top shows which way each one points.

| Control | On the title page | While hunting |
|---|---|---|
| SELECT | Change game | Two players: the **left** sub turns. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** sub turns. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your sub |
| K3 | HULLS: 1, 3 or 5 hits to sink | Against the FM-1: also your sub |
| K4 | SEA: DUSK, with a glimpse of both subs every 5 seconds, or DARK, without | Against the FM-1: also your sub |
| Three lowest white keys | | The left sub: engine (hold), ping, harpoon |
| Three highest white keys | | The right sub, in the same order. Against the FM-1: also yours |

- A sub always glides on, slowly and silently. The engine is three times as fast, but leaves bubbles, and is heard when it runs into a rock.
- A ping's ring lights up the other sub if it reaches it. It always shows whoever sent it. The next is ready after 4 seconds.
- A shot gives you away for a moment too. The next harpoon is ready about 2.6 seconds after the last one has hit something. Rocks stop harpoons.
- Against the FM-1 your own sub is dimly there all the time. The FM-1 doesn't look: it knows only what the screen has shown.
- After 90 seconds both subs are glimpsed every 2.5 seconds.

## REEL

![REEL's title page](arcade/docs/img/reel.png) ![Fishing](arcade/docs/img/reel_play.png)

Two anglers on one lake, for two players or one against the FM-1. The knob is the reel. The most points when the time is up wins.

| Control | On the title page | While fishing |
|---|---|---|
| SELECT | Change game | Two players: the **left** reel. Against the FM-1: yours. Clockwise winds in |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** reel. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your reel |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also your reel |
| K4 | LAKE: CALM or WILD, where the fish fight harder | Against the FM-1: also your reel |
| Three lowest white keys | | The left angler: row left, row right, strike |
| Three highest white keys | | The right angler, in the same order. Against the FM-1: also yours |

- A fish that finds the hook nibbles for three quarters of a second. Strike in time, or it is gone.
- The bar at the top is the line's tension. Winding tightens it, and a fish on a run tightens it more: stop winding until the run is over, or hold strike to give line. Full, the line snaps. Slack for about a second, the fish gets off.
- A minnow is 1 point, a perch 2, a carp 4, a catfish 8 and a gold fish 10. A boot is nothing.
- Steal a fish off the other's line: bring your hook to it and strike. For the first second after it is hooked it can't be stolen.

## ORBIT

![ORBIT's title page](arcade/docs/img/orbit.png) ![A duel, with a moon](arcade/docs/img/orbit_play.png)

Two ships fight round a planet, for two players or one against the FM-1. Its gravity pulls on everything: with the engine off a ship falls round it, and every shot bends. The last one with ships left wins.

| Control | On the title page | While flying |
|---|---|---|
| SELECT | Change game | Two players: the **left** ship turns. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** ship turns. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your ship |
| K3 | SHIPS: 3, 5, 7 | Against the FM-1: also your ship |
| K4 | SKY: ONE planet, one with a MOON, or TWINS | Against the FM-1: also your ship |
| Three lowest white keys | | The left ship: thrust, fire, shield |
| Three highest white keys | | The right ship, in the same order. Against the FM-1: also yours |

- The dots ahead of a ship show where it is drifting. Touching a planet or the moon wrecks it.
- The shield lasts a second and throws shots back; then they are yours. It is ready again 7 seconds later. You can't fire from inside it.
- A shot lives for 7 seconds, and can come round and hit the ship that fired it.
- A new ship starts in orbit, and can't be shot for 2 seconds.

## FORGE

![FORGE's title page](arcade/docs/img/forge.png) ![Two smiths](arcade/docs/img/forge_play.png)

A badger and a fox race to hammer the same row of patterns out of hot iron, for two players or one against the FM-1. The most stars when the time is up wins.

| Control | On the title page | While forging |
|---|---|---|
| SELECT | Change game | Two players: the **left** hammer along the bar. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** hammer. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your hammer |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also your hammer |
| K4 | COAL: GOOD, or POOR, where the iron cools faster | Against the FM-1: also your hammer |
| Three lowest white keys | | The left smith: fire (hold), hammer (hold, let go), sparks |
| Three highest white keys | | The right smith, in the same order. Against the FM-1: also yours |

- Bring every piece of the bar down to the white line. A tap takes off one step, a quarter of a second two, half a second three: the lamps over the hammer show which.
- Below the mark on the heat bar a blow takes one less, and cold iron doesn't give at all. Held in the fire at full heat, iron burns, which is a flaw.
- Too much taken off is a flaw too. No flaws is three stars, one or two is two stars, more is one.
- A blow that lands exactly on the line is perfect. After eight of them, throw sparks at the other smith: smoke hides their pattern for three seconds, and their iron cools.

## YARN

![YARN's title page](arcade/docs/img/yarn.png) ![Two cats](arcade/docs/img/yarn_play.png)

Balls of wool bounce about a room, and one or two cats throw knitting needles up at them. Two players are on the same side, and share five lives.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Two players: the **left** cat runs. Alone: yours |
| K1 | PLAYERS: 1 or 2 | Two players: the **right** cat runs. Alone: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Alone: also your cat |
| K3, K4 | | Alone: also your cat |
| Two lowest white keys | | The left cat: throw, jump |
| Two highest white keys | | The right cat, in the same order. Alone: also yours |

- A ball that is hit comes apart into two smaller ones. The smallest is gone when hit, but left alone for eight seconds it winds itself up a size again.
- A ball of any size that touches a cat costs a life. Small ones can be jumped. Shelves stop needles, and balls bounce on them.
- Points: 2 for the biggest ball, 3 for a big one, 4 for a small one, 5 for the smallest, 10 for the mouse that runs past, and a bonus for each second under 50.
- After a minute in a stage the balls get faster. Every fifth stage gives a life, up to seven.

## HOOPS

![HOOPS's title page](arcade/docs/img/hoops.png) ![On the court](arcade/docs/img/hoops_play.png)

From an idea of Junaid Syed's. A kangaroo and an emu shoot at one hoop, from one spot after another, for two players or one against the FM-1. The most points when the time is up wins.

| Control | On the title page | While playing |
|---|---|---|
| SELECT | Change game | Two players: the **left** player aims. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** player aims. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD. EASY also shows where a ball will come down | Against the FM-1: also your aim |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also your aim |
| K4 | | Against the FM-1: also your aim |
| Two lowest white keys | | The left player: hold for power, let go to shoot |
| Two highest white keys | | The right player, the same. Against the FM-1: also yours |

- The longer the hold, the farther the ball: about 0.2 seconds from close in, about 0.85 from the three-point line.
- After a shot a player runs to the next spot, where a ring closes in. The aim can be turned on the way.
- There is no hurry but the game's own clock: aim for as long as you like.
- The left player's spots are all in the left half of the court, the right player's in the right.
- A spot on the three-point line (marked 3) is worth 3, any other 2. Nobody is put farther out than that.
- Both players get the same spots in the same order, mirrored, each at their own pace.
- A little too long, straight on, goes in off the board. A ball already in the air when the time is up still counts.

## PUCK

![PUCK's title page](arcade/docs/img/puck.png) ![Three a side](arcade/docs/img/puck_play.png)

Ice hockey, penguins against polar bears, for two players or one against the FM-1. The most goals wins. If it is a draw when the time is up, the next goal wins, for 45 seconds.

| Control | On the title page | On the ice |
|---|---|---|
| SELECT | Change game | Two players: the **penguins'** skater steers. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **bears'** skater steers. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also your skater |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also your skater |
| K4 | SKATERS: 2 or 3 a side, and a goalkeeper | Against the FM-1: also your skater |
| Two lowest white keys | | The penguins: shoot or pass, tackle |
| Two highest white keys | | The bears, in the same order. Against the FM-1: also yours |

- One key sends the puck where your skater points, when it is let go. If a mate is in that direction, that mate gets it; if not it is a shot, harder the longer the key was held.
- The rink is wider than the screen, which follows the puck. The map at the top shows all of it.
- You are the skater with the ring round it. Whoever of your side takes the puck, or is passed it, becomes yours; without the puck it is always the one nearest to it. The others play by themselves.
- When your goalkeeper catches the puck you are the goalkeeper, for up to 4 seconds: the knob slides it from side to side, the shoot or pass key throws to the skater with the dotted line, the tackle key sends the puck hard up the ice.
- Skaters always glide where they point, and carry their speed through a turn. Without the puck they are a little faster.
- A tackle is a burst of speed. Whoever it hits falls and loses the puck. The bar at the top shows when the next is ready.
- A shot that points near the goal goes between the posts, towards the corner you point at.

## SLUGGER

![SLUGGER's title page](arcade/docs/img/slugger.png) ![In the ring](arcade/docs/img/slugger_play.png)

From an idea of Junaid Syed's. Baseball, for two players or one against the FM-1: a wombat bats on the left half of the screen, an echidna on the right. Both get the same pitches at the same time. The most metres wins.

| Control | On the title page | At bat |
|---|---|---|
| SELECT | Change game | Two players: the **left** batter aims. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** batter aims. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD. EASY has slower pitches, and shows how far the power would send the ball | Against the FM-1: also your aim |
| K3 | PITCHES: 5, 10, 15 | Against the FM-1: also your aim |
| Two lowest white keys | | The left batter: hold for power, let go to swing |
| Two highest white keys | | The right batter, the same. Against the FM-1: also yours |

- The metres a ball flies are points: twice as many if it comes down in the ring, which lies somewhere else for every pitch.
- Let go as the ball reaches the plate. Early pulls it to the left, late to the right, and either makes it shorter. Too early, too late or no swing is a strike.
- The farther the ring, the more power it takes. The green part of the bar is the sweet spot, for the longest hits; in the red the ball goes up, short and anywhere.
- The aim starts from the middle again for every pitch.
- The pitches: PLAIN, FAST, SLOW, CURVE bends, SNAKE weaves, CHANGE slows down on its way, HEAVY speeds up.

## TAG

![TAG's title page](arcade/docs/img/tag.png) ![In the park](arcade/docs/img/tag_play.png)

From an idea of Junaid Syed's. A platypus and a quokka play tag, for two players or one against the FM-1. One of them, by chance, is it. The most points when the time is up wins.

| Control | On the title page | In the game |
|---|---|---|
| SELECT | Change game | Two players: the **left** one steers. Against the FM-1: you do |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** one steers. Against the FM-1: you do |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: also steers |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: also steers |
| K4 | PLACE: HOUSE, PARK, SCHOOL, SHOP | Against the FM-1: also steers |
| Two lowest white keys | | The left one sprints: a tap is a short burst, hold for longer |
| Two highest white keys | | The right one, the same. Against the FM-1: also yours |

- Both always run on. You steer, as in SUMO.
- Ten points for every second of not being it. The score of the one who is it is grey.
- Whoever is caught is it, and stands still for a moment while the other gets away.
- A sprint uses up breath, the bar at the bottom, in 1.5 seconds; it takes 4.5 seconds to get it all back. When it has run out, let go of the key and wait for some to return.
- Who is it runs a little faster. Sand, ponds and wet floors are slow.

## TOW

![TOW's title page](arcade/docs/img/tow.png) ![A load on the rope](arcade/docs/img/tow_play.png)

A helicopter with a rope. Fetch the load, fly it over the sea, the town, the canyon and the railway, and set it down gently where it is wanted. Alone, against the FM-1, or two players with half the screen each. The most money when the time is up wins.

| Control | On the title page | In the air |
|---|---|---|
| SELECT | Change game | Two players: the **left** one tilts. Else: you do |
| K1 | VERSUS: SOLO, FM-1 or PLAYER | Two players: the **right** one tilts. Else: you do |
| K2 | LEVEL: EASY, NORMAL, HARD. HARD has gusts of wind and a faster train | Alone, or against the FM-1: also tilts |
| K3 | MINUTES: 2, 3, 5. Your best is kept for 3 | The same |
| K4 | ROPE: SHORT, LONG | The same |
| Two lowest white keys | | The left one: go up, let go of the load |
| Two highest white keys | | The right one, the same. Else: also yours |

- Hold the first key to rise; without it the helicopter sinks slowly. Tap it to stay where you are.
- The hook takes the load by itself when it touches it. The arrow shows where to go: to the load, then to the two flags.
- A delivery is 100, and 50 more for the ship or the moving train. Set it down softly for another 50.
- Crates are strong, cakes break easily, pianos are heavy. A load that hits something hard is broken, and one in the sea is lost.
- You may land and touch walls, but not fast, and not in the sea. After a crash a new helicopter comes.
- To stop a load from swinging, follow it: tilt a little the way it swings.

## GLIDER

![GLIDER's title page](arcade/docs/img/glider.png) ![Over the roofs](arcade/docs/img/glider_play.png)

A paper plane over a city at night, without an engine. Down is speed, speed is height, and the warm air over the chimneys is the rest. Alone it is how far you get; against the FM-1, or with two players and half the screen each, the farthest wins.

| Control | On the title page | In the air |
|---|---|---|
| SELECT | Change game | Two players: the **left** one's nose, clockwise is up. Else: yours |
| K1 | VERSUS: SOLO, FM-1 or PLAYER | Two players: the **right** one's nose. Else: yours |
| K2 | LEVEL: EASY, NORMAL, HARD. The harder, the colder: fewer warm chimneys, and weaker | Alone, or against the FM-1: also the nose |
| K3 | PLANES: 1, 3, 5. Your best is kept for 3 | The same |
| Two lowest white keys | | The left one blows at the plane |
| Two highest white keys | | The right one, the same. Else: also yours |

- Let alone, the plane glides, slowly down. Dive to get fast, then pull up to turn the speed into height.
- Over a chimney with sparks the air is warm and rises. The slower you fly through it, the more it lifts.
- Too slow, and the nose drops until there is speed again.
- A blow is a push from behind. The white bar is your breath: full again after 7 seconds, or at once with a lantern.
- Where a plane comes down, the next one is thrown. The dots in the sky show your best, or where the other one ended.

## DOORS

![DOORS' title page](arcade/docs/img/doors.png) ![One draws the guard off, another runs](arcade/docs/img/doors_play.png)

A game Junaid Syed played as a child. A house has three doors, and across the yard there is a line. One player guards what lies between; the other has three children who run from the line to a door, where they are safe, and back again. For two players, or one against the FM-1. The most crossings when the time is up wins.

| Control | On the title page | In the game |
|---|---|---|
| SELECT | Change game | Two players: the **left** one. Against the FM-1: you |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** one. Against the FM-1: you |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: the same as SELECT |
| K3 | SECONDS: 60, 120, 180 | Against the FM-1: the same |
| Two lowest white keys | | The left one. Runners: go, another child. Guard: sprint, stand still while held |
| Two highest white keys | | The right one, the same. Against the FM-1: also yours |

- **Runners:** the knob walks the marked child along the line, or from door to door in the house. The first key sends it, and then the knob steers it.
- **The trick:** press the first key again, and the one who is out turns round and goes to safety by itself, while the next one makes a run for it.
- **Guard:** the knob steers. Touch a child who is out, and you change places.
- A point for every crossing, from the line to a door or from a door to the line.
- If nobody runs for 7 seconds, or after 20 seconds in any case, you change places too.

## VROOM

![VROOM's title page](arcade/docs/img/vroom.png) ![A sock for the vacuum cleaner](arcade/docs/img/vroom_play.png)

A toy car is loose in a house at night. Ten coins lie about in every room, and the robot vacuum cleaners are after the car. Alone you go from room to room with three cars; against the FM-1, or with two players, the whole house is on one screen and the most coins win.

| Control | On the title page | In the game |
|---|---|---|
| SELECT | Change game | Two players: the **left** car. Else: yours |
| K1 | VERSUS: SOLO, FM-1 or PLAYER | Two players: the **right** car. Else: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Alone, or against the FM-1: also turns |
| K3 | SECONDS: 60, 90, 120, for two cars | The same |
| Two lowest white keys | | The left car: drop a sock, turn round |
| Two highest white keys | | The right one, the same. Else: also yours |

- The car always drives. Turn the knob to the right and it takes the next way to its right, to the left the next to its left; a whole twist is one turn. Its indicator blinks until then.
- A vacuum cleaner that finds a sock is jammed for a while. A sock takes some of the battery.
- Alone the battery runs down as you drive; a coin gives a little back. Empty, the car crawls. What is left when a room is clear is points.
- The radar shows the coins (yellow), the vacuum cleaners (red) and you (blinking).
- Cats sleep on the floor. Wake one and you spin.
- Two cars: caught costs a coin and a moment, and the other one's socks stop you too.

## BOXING

![BOXING's title page](arcade/docs/img/boxing.png) ![Round the gloves](arcade/docs/img/boxing_play.png)

From an idea of Junaid Syed's. A kangaroo and a bear in a ring, seen from above, for two players, or one against the FM-1.

| Control | On the title page | In the ring |
|---|---|---|
| SELECT | Change game | Two players: the **left** one dances round the other. Against the FM-1: you do |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** one. Against the FM-1: you do |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: the same |
| K3 | ROUNDS: 1, 3, 5, of 45 seconds | Against the FM-1: the same |
| Two lowest white keys | | The left boxer's left fist and right fist |
| Two highest white keys | | The right boxer's. Against the FM-1: also yours |

- The two always face each other. Turn the knob clockwise to go round clockwise.
- Who isn't punching has the gloves up, and they stop what comes from the front. So go round quickly and hit from the side, or hit while the other one punches.
- Every punch costs breath, the thin bar, and a blocked one more. Out of breath, punches are weak. Stop punching to get it back.
- Down is a count to ten: press both keys in turn, fast, to get up. It is harder every time; three times down is a knockout.
- Without one, points decide: 1 for a clean hit, 2 for one while the other punches, 10 for a time down.

## CRAG

![CRAG's title page](arcade/docs/img/crag.png) ![Up both hills](arcade/docs/img/crag_play.png)

From an idea of Junaid Syed's. A hill on each side, a goat on one and a red panda on the other, each with a pick. For two players, or one against the FM-1. Who has been the highest when the time is up wins.

| Control | On the title page | On the hill |
|---|---|---|
| SELECT | Change game | Two players: the **left** pick. Against the FM-1: yours |
| K1 | VERSUS: FM-1 or PLAYER | Two players: the **right** pick. Against the FM-1: yours |
| K2 | LEVEL: EASY, NORMAL, HARD | Against the FM-1: the same |
| K3 | SECONDS: 60, 90, 120 | Against the FM-1: the same |
| Two lowest white keys | | The left one jumps |
| Two highest white keys | | The right one. Against the FM-1: also yours |

- Jump, and turn the knob towards your hill, quickly: the pick swings in and holds. The left hill is to the left, the right one to the right.
- Turn on the same way, and you pull yourself up past the pick. Then jump again.
- Too late, and you fall until the pick catches something.
- **Ice** (blue) throws the pick back: get over it. **Loose rock** (striped) holds for a moment only.
- For the first 60 metres the screen says what to do next. The pole in the middle shows who is higher.

## Install
Download `arcade-X.Y.fwsc` from the [latest release](https://github.com/saeen007/FM-ATARI/releases/latest) and install it with the FM-1 updater, as any firmware. **Back up your firmware first, and use it at your own risk.**

- The update loader is in the package, so another firmware can be installed afterwards.
- Settings and best scores are kept in the flash at 0xFC000, where other fm1-base firmwares may keep their settings, so those may go back to their defaults.
- FM-ATARI doesn't read other firmwares' projects or samples.
- Every sound is made in code: there are no samples.
- Firmware identity: `FM-1_272` and the version: 2.2 is `FM-1_272020200`, 2.1 was `FM-1_272020100`, 2.0.1 `FM-1_272020001`, 2.0 `FM-1_272020000` and 1.0.1 `FM-1_272010001` (1.0 was `FM-1_272233010000`).

## Build
FM-ATARI builds on a current [fm1-base](https://github.com/charlesvestal/fm1-base).

    git -C ~/fm1-base pull && git -C ~/fm1-base submodule update --init --recursive
    git clone https://github.com/saeen007/FM-ATARI ~/FM-ATARI

| Command | What it does |
|---|---|
| `~/FM-ATARI/sync.sh` | Pulls the latest code and copies `arcade/` into `~/fm1-base/arcade` (which it overwrites) |
| `~/FM-ATARI/sync.sh build` | The same, then builds `arcade.fwsc` and pushes it as `builds/arcade-dev.fwsc` |
| `~/FM-ATARI/sync.sh watch` | Checks GitHub every minute, and builds and pushes when there is new code |
| `~/FM-ATARI/sync.sh host` | Builds the simulator and runs the tests |
| `~/FM-ATARI/sync.sh release 0.1` | Builds and publishes a release |

The site in `docs/` (GitHub Pages) has the browser version: `tools/build.py arcade --web` in fm1-base (it needs emscripten), then `python3 arcade/tools/make_site.py`. The hub's card is `fmhub.json`.

## Adding a game
1. Write `arcade/games/NAME.c` with a `cart_t` (see `arcade/cart.h`): its name, its settings for K1 to K4, and functions to start, step, take a knob, and draw. Keep the rules in a `NAME_rules.h` of their own, so they can be tested alone.
2. Include it in `arcade/app.c` and add it to the **end** of `CARTS`.

The shell does the rest: the title page with the game playing itself, SELECT to change game, pause, sound, saved settings and best scores.

## Licence
GPL-3.0 (`LICENSE`). By Junaid Syed. Built on fm1-base by Charles Vestal (MPL-2.0); the browser version is its emulator page. The site and the video use the Barlow fonts (SIL OFL 1.1). Not affiliated with M-VAVE or Atari.
