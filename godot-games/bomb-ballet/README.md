# Bomb Ballet

Original vertical arcade platformer, inspired by the bomb-collecting genre: an acrobat bomb defuser with a cape.
Name, character, graphics, levels and music arrangements are our own.

![movement](preview/movement.gif)

## Status

Playable: title, 5 stage layouts, 30 backgrounds (one place of the world per stage), bombs with lit-fuse bonus, three kinds of enemy, freeze orb and coins,
3 lives with extra lives, six music tunes and sound effects. After stage 5 the layouts repeat, faster.
Character and movement approved by Marco on 26/12.

Missing: 25 more stage layouts, two players taking turns, saved high score,
cabinet rotation and coins. Tested on Windows with a scripted bot; balance not yet judged by hand,
never tried on the cabinet.

## Plan

- 240x320 upright, about 30 stages, one or two players taking turns.
- Collect the bombs; bonus for taking the lit ones in order; enemies grow in number; a power ball freezes them into coins.
- 3 lives, extra lives by score, gradual difficulty; after stage 30 it starts again, faster.
- Pixel art, a new background every 5 stages.
- Public domain classical music, resynthesized in 8 bit style (six tunes).

## Play

`play.cmd` (needs Godot, see [setup](../README.md#setup-on-each-pc)).

| Action | Keyboard | Pad |
|---|---|---|
| Run | Left / Right | D-pad or stick |
| Jump | Ctrl, Space or Z | A |
| Super jump | Up + jump | |
| Small hop | Down + jump | |
| Stop rising / slow the fall | press jump again in the air | |
| Glide | hold jump while falling | |

Jump also starts the game.

## Rules

- Take all 24 bombs. The first one you take lights another: taking lit bombs in turn gives a bonus at the end (20 or more).
- The bar at the top fills as you take bombs; when full the freeze orb appears. It turns the enemies into coins for 6 seconds.
- Tin soldiers walk the platforms and, if left on the ground, take off as drones; drones follow you; spiked wheels bounce (from stage 2).

## Music

Six tunes, one per stage in turn, our own 8 bit arrangements of public domain classics; effects are original.

1. Offenbach, Galop infernal ("can-can", 1858)
2. Mozart, Rondo alla turca (1783)
3. Rossini, William Tell overture, finale (1829)
4. Grieg, In the Hall of the Mountain King (1875)
5. Mozart, Eine kleine Nachtmusik (1787)
6. Beethoven, Ode to Joy (1824)

## Tools

- `tools/make_assets.py` (Python with Pillow) rebuilds the sprites, `tools/make_audio.py` the audio,
  `tools/make_backgrounds.py` the backgrounds.
- `tools/check_levels.py` checks the stage layouts.
- `... -- --autotest=<folder> [--god]` lets a bot play and saves screenshots.
