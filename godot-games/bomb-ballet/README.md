# Bomb Ballet

Original vertical arcade platformer, inspired by the bomb-collecting genre: an acrobat bomb defuser with a cape.
Name, character, graphics, levels and music arrangements are our own.

![movement](preview/movement.gif)

## Status

Step 2 of [the method](../../docs/making-games.md): character and movement test room, waiting for approval.
No bombs, enemies, levels, sound or cabinet rotation yet. The scripted demo was run on Windows; it has not been played by hand or tried on the cabinet.

## Plan

- 240x320 upright, about 30 stages, one or two players taking turns.
- Collect the bombs; bonus for taking the lit ones in order; enemies grow in number; a power ball freezes them into coins.
- 3 lives, extra lives by score, gradual difficulty; after stage 30 it starts again, faster.
- Pixel art, a new background every 5 stages.
- Public domain classical music, resynthesized in 8 bit style (main theme: Offenbach's can-can).

## Play the movement test

`play.cmd` (needs Godot, see [setup](../README.md#setup-on-each-pc)).

| Action | Keyboard | Pad |
|---|---|---|
| Run | Left / Right | D-pad or stick |
| Jump | Ctrl, Space or Z | A |
| Super jump | Up + jump | |
| Small hop | Down + jump | |
| Stop rising / slow the fall | press jump again in the air | |
| Glide | hold jump while falling | |

`tools/make_assets.py` (Python with Pillow) rebuilds the sprite sheet.
