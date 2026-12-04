# Scarlet Scarf: setting design

Decisions taken on 4 December 2026. The sample of zone 1 was approved the same day and zone 1 is in the game; zones 2 and 3 are not.

## Choices

- **Place:** the mountain monastery by night, much richer.
- **Three zones**, each with its own colours and details.
- **To improve:** floors and walls, a background with depth, animated pieces, and gameplay pieces (gates, pressure plates, crumbling floors).

## Zones (proposed)

| Zone | Screens | Place | Colours and details |
|---|---|---|---|
| 1 | 1-4 | Outer courtyard | Night sky, moon, snowy peaks, the monastery on its crag, pines; broken walls, banners, braziers, falling snow |
| 2 | 5-9 | Inner halls | Warm stone, high arches, stained glass, hanging lamps; gates and pressure plates |
| 3 | 10-13 | Bell tower and summit | The sky turning to dawn, wooden beams, bells; crumbling floors |

## Technical frame

- Two planes of 8x8 tiles with 15 colours each: the far background and the walkable front.
- Floors show a thick lit lip and clear cut ends, so that distances can be judged.
- Animated pieces: flames and banners by changing tiles, snow with small sprites.
- A sample of zone 1 uses about 490 tiles for the background and 235 for the front with all its animation frames, which fits the video memory next to the hero. Zone 1 runs in MAME; not yet on the cabinet.

## Order of work

1. ~~A moving sample of zone 1~~ approved.
2. ~~Zone 1 in the game~~ done (`tools/zone1.py`).
3. Zone 2 with gates and pressure plates.
4. Zone 3 with crumbling floors.

## Next session

- Try zone 1 by hand, then on the cabinet (package in [cabinet](../../cabinet/LEGGIMI.md), game added on 4 December).
- Zone 2: its sample first, then gates and pressure plates.
- Still to come from the [movement design](MOVEMENT.md): the sword and a guard.
