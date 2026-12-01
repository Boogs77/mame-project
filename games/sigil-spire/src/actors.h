// Moving things drawn with hardware sprites, with the pixels hidden behind
// the room's blocks cut out of them.
#ifndef ACTORS_H
#define ACTORS_H
#include <genesis.h>

#include "art.h"

typedef struct
{
    const ArtDef *def;
    s16 x, y;        // screen position of the top left corner
    u16 frame, base; // base: depth of the cell and height, used against blocks
    u16 key;         // base plus a rank, used between actors
    s16 z;
    u8 flip, visible;
    u16 vram;
    u32 signature;
    u32 *pixels;
} Actor;

typedef struct
{
    u8 gx, gy;
    s16 z;
    u8 shape; // index into shapeMask
} Cube;

void ACT_init(u16 firstTile);
Actor *ACT_add(const ArtDef *def, u16 palette);
void ACT_setDefinition(Actor *a, const ArtDef *def);
void ACT_setPosition(Actor *a, s16 x, s16 y);
void ACT_setVisibility(Actor *a, bool visible);
void ACT_setFrame(Actor *a, u16 frame);
void ACT_setFlip(Actor *a, bool flip);
void ACT_setDepth(Actor *a, u16 cellSum, s16 z, u16 rank);
// Cut, upload and show every visible actor; call once per frame.
void ACT_render(const Cube *cubes, u16 count);
#endif
