#include "actors.h"

#define MAX_ACTORS 20
#define POOL_WORDS 2400 // pixel rows of 8 shared by all actors

#define ORIGIN_X 160 // must match main.c and tools/make_assets.py
#define ORIGIN_Y 80

static Actor actors[MAX_ACTORS];
static u8 palettes[MAX_ACTORS];
static u16 actorCount, nextTile, poolUsed;
static u32 pool[POOL_WORDS];
static u32 nibbles[256]; // 8 mask bits spread to 8 pixels of 4 bits

void ACT_init(u16 firstTile)
{
    actorCount = 0;
    poolUsed = 0;
    nextTile = firstTile;
    for (u16 i = 0; i < 256; i++)
    {
        u32 m = 0;
        for (u16 bit = 0; bit < 8; bit++)
            if (i & (0x80 >> bit)) m |= 0xF0000000UL >> (bit * 4);
        nibbles[i] = m;
    }
}

Actor *ACT_add(const ArtDef *def, u16 palette)
{
    Actor *a = &actors[actorCount];
    palettes[actorCount++] = palette;
    a->def = def;
    a->frame = 0;
    a->flip = FALSE;
    a->visible = FALSE;
    a->signature = 0xFFFFFFFF;
    // Room is reserved for the size given here, so add each actor with its
    // largest definition.
    a->vram = nextTile;
    nextTile += def->width * (def->height >> 3);
    a->pixels = &pool[poolUsed];
    poolUsed += def->width * def->height;
    return a;
}

void ACT_setDefinition(Actor *a, const ArtDef *def)
{
    a->def = def;
    a->signature = 0xFFFFFFFF;
}

void ACT_setPosition(Actor *a, s16 x, s16 y)
{
    a->x = x;
    a->y = y;
}

void ACT_setVisibility(Actor *a, bool visible)
{
    a->visible = visible;
}

void ACT_setFrame(Actor *a, u16 frame)
{
    a->frame = frame;
}

void ACT_setFlip(Actor *a, bool flip)
{
    a->flip = flip;
}

void ACT_setDepth(Actor *a, u16 cellSum, s16 z, u16 rank)
{
    a->z = z;
    a->base = cellSum * 128 + (z > 0 ? z : 0);
    a->key = a->base + rank;
}

// Which cubes can hide this actor: nearer to the viewer, rising above its feet
// and overlapping it on screen. Returns their top left corners.
static u16 coversOf(const Actor *a, const Cube *cubes, u16 count, s16 *cx, s16 *cy, u8 *shape)
{
    u16 n = 0;
    const s16 w = a->def->width * 8, h = a->def->height;
    for (u16 i = 0; i < count && n < 24; i++)
    {
        const Cube *c = &cubes[i];
        if ((c->gx + c->gy) * 128 + c->z <= a->base || c->z + 16 <= a->z) continue;
        const s16 left = ORIGIN_X + (c->gx - c->gy) * 16 - 16;
        const s16 top = ORIGIN_Y + (c->gx + c->gy) * 8 + 8 - c->z - 24;
        if (left >= a->x + w || left + 32 <= a->x || top >= a->y + h || top + 32 <= a->y) continue;
        cx[n] = left;
        cy[n] = top;
        shape[n] = c->shape;
        n++;
    }
    return n;
}

static void compose(Actor *a, const s16 *cx, const s16 *cy, const u8 *shape, u16 covers)
{
    const ArtDef *def = a->def;
    const u16 size = def->width * def->height;
    const u16 frame = a->frame + (a->flip ? def->frames : 0);
    memcpy(a->pixels, def->data + (u32)frame * size, size * 4);

    for (u16 i = 0; i < covers; i++)
    {
        for (u16 col = 0; col < def->width; col++)
        {
            const s16 offset = a->x + col * 8 - cx[i]; // first pixel of the column inside the cube
            if (offset <= -8 || offset >= 32) continue;
            u32 *rows = a->pixels + col * def->height;
            const s16 from = max(0, cy[i] - a->y), to = min((s16)def->height, cy[i] + 32 - a->y);
            for (s16 y = from; y < to; y++)
            {
                const u32 mask = shapeMask[shape[i]][a->y + y - cy[i]];
                const u8 bits = offset >= 0 ? (u8)((mask << offset) >> 24) : (u8)((mask >> 24) >> -offset);
                rows[y] &= ~nibbles[bits];
            }
        }
    }
}

void ACT_render(const Cube *cubes, u16 count)
{
    // Nearest actors first: the first sprite in the list is drawn on top.
    u8 order[MAX_ACTORS];
    u16 shown = 0;
    for (u16 i = 0; i < actorCount; i++)
    {
        if (!actors[i].visible) continue;
        u16 j = shown++;
        while (j && actors[order[j - 1]].key < actors[i].key)
        {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = i;
    }

    for (u16 n = 0; n < shown; n++)
    {
        Actor *a = &actors[order[n]];
        const ArtDef *def = a->def;
        s16 cx[24], cy[24];
        u8 shape[24];
        const u16 covers = coversOf(a, cubes, count, cx, cy, shape);
        // Recompose only when something that changes the picture has changed.
        u32 signature = ((u32)a->frame << 1) | a->flip;
        if (covers)
        {
            signature = signature * 31 + a->x;
            signature = signature * 31 + a->y;
            for (u16 i = 0; i < covers; i++) signature = signature * 31 + cx[i] * 256 + cy[i] * 4 + shape[i];
        }
        const u16 tiles = def->width * (def->height >> 3);
        if (signature != a->signature)
        {
            a->signature = signature;
            compose(a, cx, cy, shape, covers);
            VDP_loadTileData(a->pixels, a->vram, tiles, DMA_QUEUE_COPY);
        }
        VDP_setSpriteFull(n, a->x, a->y, SPRITE_SIZE(def->width, def->height >> 3),
                          TILE_ATTR_FULL(palettes[order[n]], FALSE, FALSE, FALSE, a->vram),
                          n + 1 < shown ? n + 1 : 0);
    }
    if (!shown)
    {
        // One sprite parked off screen ends the list.
        VDP_setSpriteFull(0, -32, -32, SPRITE_SIZE(1, 1), TILE_ATTR_FULL(PAL0, 0, 0, 0, 0), 0);
        shown = 1;
    }
    VDP_updateSprites(shown, DMA_QUEUE_COPY);
}
