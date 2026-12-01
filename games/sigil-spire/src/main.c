// Sigil Spire - an original isometric puzzle platformer for the Sega Mega Drive.
// Five worlds of ten rooms: gather the sigils, weigh down the plates, reach the door.
#include <genesis.h>

#include "resources.h"
#include "rooms.h"
#include "backdrops.h"

// cell codes, shared with tools/make_rooms.py
enum { C_FLOOR, C_BLOCK, C_DOUBLE, C_SPIKE, C_RUNE0, C_RUNE1, C_RUNE2, C_CRATE, C_PLATE,
       C_SLIME_X, C_SLIME_Y, C_GHOST, C_LIFT, C_DOOR, C_START, C_FREEZE, C_FEATHER };

#define ORIGIN_X 160 // must match tools/make_assets.py
#define ORIGIN_Y 64
#define CELL 256     // positions on the floor are in 1/256 of a cell
#define STEP_H 16    // pixels per block height

#define WALK 16
#define JUMP_V 1200  // 1/256 pixel per frame
#define FEATHER_V 1500
#define GRAVITY 100
#define HALF 70      // half width of the apprentice, in 1/256 cell

#define MAX_BLOCKS 24
#define MAX_RUNES 3
#define MAX_CRATES 2
#define MAX_FOES 3
#define MAX_SCROLLS 2
#define LIVES 5

typedef enum { ST_TITLE, ST_CARD, ST_PLAY, ST_PAUSE, ST_DIE, ST_OVER, ST_WON } State;

typedef struct
{
    u8 gx, gy, live;
    s16 z;     // height in pixels
    Sprite *spr;
} Item;

typedef struct
{
    s16 x, y;  // 1/256 cell
    s8 dx, dy;
    u8 live, ghost;
    Sprite *spr;
} Foe;

typedef struct
{
    u16 room, lives, freeze, feather;
} Progress;

State state;
u16 stateTime;
Progress me, other;
u16 players, turn;

static u8 tall[GRID][GRID]; // fixed block height of each cell
static Item blocks[MAX_BLOCKS], runes[MAX_RUNES], crates[MAX_CRATES], plates[MAX_CRATES];
static Item scrolls[MAX_SCROLLS], door, lift;
static u8 scrollKind[MAX_SCROLLS];
static Foe foes[MAX_FOES];
static Sprite *sprHero;
static u16 blockCount, runeCount, crateCount, foeCount, scrollCount;

s16 heroX, heroY;  // 1/256 cell
s32 heroZ;         // 1/256 pixel
static s32 heroVZ;
static u8 grounded, facing; // facing: 0 +x, 1 +y, 2 -x, 3 -y
static u16 frozen, feathered, liftTime, pushTime;
static u16 pad, pressed, previous[2];
static u16 sfxJump, sfxGet, sfxHurt;

// Stone colours for the five worlds: outline, top, top dark, left, right, wall left, wall right
static const u16 THEMES[WORLDS][7] = {
    { 0x0000, 0x0AAA, 0x0888, 0x0666, 0x0444, 0x0433, 0x0544 },
    { 0x0000, 0x06C8, 0x04A6, 0x0284, 0x0262, 0x0242, 0x0252 },
    { 0x0000, 0x0AAE, 0x088C, 0x066A, 0x0448, 0x0226, 0x0338 },
    { 0x0000, 0x0EC8, 0x0CA6, 0x0A84, 0x0862, 0x0642, 0x0752 },
    { 0x0000, 0x0C8E, 0x0A6C, 0x084A, 0x0628, 0x0406, 0x0518 },
};
static const char *const WORLD_NAME[WORLDS] = {
    "THE CELLARS", "THE MOSS GALLERY", "THE TIDE HALLS", "THE AMBER ATTICS", "THE VIOLET SPIRE"
};

// ------------------------------------------------------------------ sound and text
static void soundUpdate(void)
{
    if (sfxJump)
    {
        sfxJump--;
        PSG_setFrequency(0, 400 + (8 - sfxJump) * 60);
        PSG_setEnvelope(0, sfxJump ? 9 : 15);
    }
    if (sfxGet)
    {
        sfxGet--;
        PSG_setFrequency(1, sfxGet > 12 ? 880 : (sfxGet > 6 ? 1100 : 1320));
        PSG_setEnvelope(1, sfxGet ? 5 : 15);
    }
    if (sfxHurt)
    {
        sfxHurt--;
        PSG_setFrequency(2, 120 + sfxHurt * 8);
        PSG_setEnvelope(2, sfxHurt ? 3 : 15);
    }
}

static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void clearScreenText(void)
{
    for (u16 y = 0; y < 28; y++) VDP_clearTextBG(BG_A, 0, y, 40);
}

static u16 runesLeft(void)
{
    u16 n = 0;
    for (u16 i = 0; i < runeCount; i++) n += runes[i].live;
    return n;
}

static bool platesDown(void)
{
    for (u16 i = 0; i < crateCount; i++)
    {
        bool covered = FALSE;
        for (u16 k = 0; k < crateCount; k++)
            covered |= crates[k].gx == plates[i].gx && crates[k].gy == plates[i].gy;
        if (!covered) return FALSE;
    }
    return TRUE;
}

static bool doorOpen(void)
{
    return !runesLeft() && platesDown();
}

static void drawStatus(void)
{
    char line[48];
    VDP_clearTextBG(BG_A, 0, 0, 40);
    VDP_clearTextBG(BG_A, 0, 27, 40);
    sprintf(line, "WORLD %u  ROOM %u", me.room / PER_WORLD + 1, me.room % PER_WORLD + 1);
    VDP_drawText(line, 1, 0);
    if (players > 1) sprintf(line, "P%u LIVES %u", turn + 1, me.lives);
    else sprintf(line, "LIVES %u", me.lives);
    VDP_drawText(line, 39 - strlen(line), 0);
    sprintf(line, "SIGILS %u   B FREEZE %u   C FEATHER %u", runesLeft(), me.freeze, me.feather);
    centred(line, 27);
}

// ------------------------------------------------------------------ projection
static void putAt(Sprite *spr, s16 x, s16 y, s16 z, s16 ox, s16 oy)
{
    const s16 sx = ORIGIN_X + (((s32)(x - y) * 16) >> 8);
    const s16 sy = ORIGIN_Y + (((s32)(x + y) * 8) >> 8) - z;
    SPR_setPosition(spr, sx - ox, sy - oy);
    SPR_setVisibility(spr, VISIBLE);
}

// Objects nearer the viewer (larger x + y) are drawn over the others.
static void depthOf(Sprite *spr, u16 gx, u16 gy, s16 z, u16 rank)
{
    SPR_setDepth(spr, -(s16)((gx + gy) * 128 + z + rank));
}

static void putCell(Item *it, s16 ox, s16 oy, u16 rank)
{
    putAt(it->spr, it->gx * CELL + CELL / 2, it->gy * CELL + CELL / 2, it->z, ox, oy);
    depthOf(it->spr, it->gx, it->gy, it->z, rank);
}

// ------------------------------------------------------------------ room
static Item *crateAt(s16 gx, s16 gy)
{
    for (u16 i = 0; i < crateCount; i++)
        if (crates[i].gx == gx && crates[i].gy == gy) return &crates[i];
    return NULL;
}

// Height in pixels of whatever can be stood on in a cell; walls are very tall.
static s16 groundAt(s16 gx, s16 gy)
{
    if (gx < 0 || gy < 0 || gx >= GRID || gy >= GRID) return 200;
    if (crateAt(gx, gy)) return STEP_H;
    if (lift.live && lift.gx == gx && lift.gy == gy) return lift.z + STEP_H;
    return tall[gy][gx] * STEP_H;
}

static u8 codeAt(s16 gx, s16 gy)
{
    return rooms[me.room][gy * GRID + gx];
}

static void hideSprites(void)
{
    for (u16 i = 0; i < MAX_BLOCKS; i++) SPR_setVisibility(blocks[i].spr, HIDDEN);
    for (u16 i = 0; i < MAX_RUNES; i++) SPR_setVisibility(runes[i].spr, HIDDEN);
    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        SPR_setVisibility(crates[i].spr, HIDDEN);
        SPR_setVisibility(plates[i].spr, HIDDEN);
    }
    for (u16 i = 0; i < MAX_SCROLLS; i++) SPR_setVisibility(scrolls[i].spr, HIDDEN);
    for (u16 i = 0; i < MAX_FOES; i++) SPR_setVisibility(foes[i].spr, HIDDEN);
    SPR_setVisibility(door.spr, HIDDEN);
    SPR_setVisibility(lift.spr, HIDDEN);
    SPR_setVisibility(sprHero, HIDDEN);
}

static void setTheme(u16 world)
{
    for (u16 i = 1; i < 8; i++) PAL_setColor(i, THEMES[world][i - 1]);
    for (u16 i = 1; i < 8; i++) PAL_setColor(16 + i, THEMES[world][i - 1]);
}

static void addBlock(u16 gx, u16 gy, u16 layer)
{
    if (blockCount >= MAX_BLOCKS) return;
    Item *b = &blocks[blockCount++];
    b->gx = gx;
    b->gy = gy;
    b->z = layer * STEP_H;
    // The sprite is 32x32 with the top face above the cell centre. It stays
    // hidden (the background shows the block) until something goes behind it.
    putCell(b, 16, 24, 0);
    SPR_setVisibility(b->spr, HIDDEN);
}

static void loadRoom(void)
{
    hideSprites();
    setTheme(me.room / PER_WORLD);
    blockCount = runeCount = crateCount = foeCount = scrollCount = 0;
    VDP_drawImageEx(BG_B, backdrops[me.room], TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX),
                    0, 0, FALSE, TRUE);
    lift.live = FALSE;
    u16 plateCount = 0;

    for (u16 gy = 0; gy < GRID; gy++)
    {
        for (u16 gx = 0; gx < GRID; gx++)
        {
            const u8 c = codeAt(gx, gy);
            tall[gy][gx] = (c == C_BLOCK || c == C_RUNE1) ? 1 : ((c == C_DOUBLE || c == C_RUNE2) ? 2 : 0);
            for (u16 k = 0; k < tall[gy][gx]; k++) addBlock(gx, gy, k);

            if (c == C_START)
            {
                heroX = gx * CELL + CELL / 2;
                heroY = gy * CELL + CELL / 2;
            }
            else if (c >= C_RUNE0 && c <= C_RUNE2 && runeCount < MAX_RUNES)
            {
                Item *r = &runes[runeCount++];
                r->gx = gx;
                r->gy = gy;
                r->z = (c - C_RUNE0) * STEP_H;
                r->live = TRUE;
                putCell(r, 8, 18, 40);
            }
            else if (c == C_CRATE && crateCount < MAX_CRATES)
            {
                Item *k = &crates[crateCount++];
                k->gx = gx;
                k->gy = gy;
                k->z = 0;
                putCell(k, 16, 24, 2);
            }
            else if (c == C_PLATE && plateCount < MAX_CRATES)
            {
                Item *p = &plates[plateCount++];
                p->gx = gx;
                p->gy = gy;
                p->z = 0;
                putCell(p, 16, 8, 1);
            }
            else if ((c == C_SLIME_X || c == C_SLIME_Y || c == C_GHOST) && foeCount < MAX_FOES)
            {
                Foe *f = &foes[foeCount++];
                f->x = gx * CELL + CELL / 2;
                f->y = gy * CELL + CELL / 2;
                f->dx = c == C_SLIME_X;
                f->dy = c == C_SLIME_Y;
                f->ghost = c == C_GHOST;
                f->live = TRUE;
                SPR_setDefinition(f->spr, f->ghost ? &spr_ghost : &spr_slime);
            }
            else if (c == C_LIFT)
            {
                lift.gx = gx;
                lift.gy = gy;
                lift.z = -STEP_H;
                lift.live = TRUE;
            }
            else if (c == C_DOOR)
            {
                door.gx = gx;
                door.gy = gy;
                door.z = 0;
                putCell(&door, 16, 44, 3);
            }
            else if ((c == C_FREEZE || c == C_FEATHER) && scrollCount < MAX_SCROLLS)
            {
                scrollKind[scrollCount] = c == C_FEATHER;
                Item *s = &scrolls[scrollCount++];
                s->gx = gx;
                s->gy = gy;
                s->z = 0;
                s->live = TRUE;
                putCell(s, 8, 16, 40);
                SPR_setAnimAndFrame(s->spr, 0, scrollKind[scrollCount - 1]);
            }
        }
    }
    heroZ = 0;
    heroVZ = 0;
    grounded = TRUE;
    facing = 3;
    frozen = feathered = liftTime = pushTime = 0;
}

// ------------------------------------------------------------------ apprentice
// Can the apprentice's footprint be at (x, y) at this height?
static bool fits(s16 x, s16 y, s16 z)
{
    static const s16 OX[4] = { -HALF, HALF, -HALF, HALF };
    static const s16 OY[4] = { -HALF, -HALF, HALF, HALF };
    for (u16 i = 0; i < 4; i++)
    {
        const s16 px = x + OX[i], py = y + OY[i];
        if (px < 0 || py < 0) return FALSE;
        if (groundAt(px >> 8, py >> 8) > z + 2) return FALSE;
    }
    return TRUE;
}

static s16 floorUnder(void)
{
    s16 h = 0;
    for (u16 i = 0; i < 4; i++)
    {
        const s16 px = heroX + ((i & 1) ? HALF : -HALF), py = heroY + ((i & 2) ? HALF : -HALF);
        const s16 g = groundAt(px >> 8, py >> 8);
        if (g > h && g <= (heroZ >> 8) + 4) h = g;
    }
    return h;
}

// Walking into a crate for a moment slides it one cell.
static void tryPush(s16 dx, s16 dy)
{
    const s16 gx = ((heroX + dx * (HALF + 24)) >> 8), gy = ((heroY + dy * (HALF + 24)) >> 8);
    Item *k = crateAt(gx, gy);
    if (!k || (heroZ >> 8) > 2)
    {
        pushTime = 0;
        return;
    }
    // A crate already on a plate stays there.
    for (u16 i = 0; i < crateCount; i++)
        if (plates[i].gx == k->gx && plates[i].gy == k->gy) return;
    if (++pushTime < 12) return;
    pushTime = 0;

    const s16 nx = gx + dx, ny = gy + dy;
    if (nx < 0 || ny < 0 || nx >= GRID || ny >= GRID) return;
    const u8 c = codeAt(nx, ny);
    if (tall[ny][nx] || crateAt(nx, ny) || c == C_SPIKE || c == C_LIFT || c == C_DOOR) return;
    k->gx = nx;
    k->gy = ny;
    putCell(k, 16, 24, 2);
    sfxJump = 6;
}

static void loseLife(void)
{
    if (state != ST_PLAY) return;
    sfxHurt = 36;
    me.lives--;
    state = ST_DIE;
    stateTime = 0;
}

static void moveHero(void)
{
    s16 dx = 0, dy = 0;
    // The pad is turned 45 degrees: up goes towards the upper right.
    if (pad & BUTTON_UP) dy = -1, facing = 3;
    if (pad & BUTTON_DOWN) dy = 1, facing = 1;
    if (pad & BUTTON_LEFT) dx = -1, facing = 2;
    if (pad & BUTTON_RIGHT) dx = 1, facing = 0;

    const s16 z = heroZ >> 8;
    if (dx)
    {
        if (fits(heroX + dx * WALK, heroY, z)) heroX += dx * WALK;
        else if (!dy) tryPush(dx, 0);
    }
    if (dy)
    {
        if (fits(heroX, heroY + dy * WALK, z)) heroY += dy * WALK;
        else if (!dx) tryPush(0, dy);
    }

    if (grounded && (pressed & BUTTON_A))
    {
        heroVZ = feathered ? FEATHER_V : JUMP_V;
        grounded = FALSE;
        sfxJump = 8;
    }

    const s16 ground = floorUnder();
    if (grounded && heroZ > ((s32)ground << 8) + (8L << 8)) grounded = FALSE; // walked off an edge
    if (grounded)
    {
        // Follow the floor, including a moving lift.
        if (((s32)ground << 8) <= heroZ + (4L << 8)) heroZ = (s32)ground << 8;
    }
    else
    {
        heroVZ -= (feathered && heroVZ < 0) ? GRAVITY / 3 : GRAVITY;
        heroZ += heroVZ;
        if (heroVZ <= 0 && heroZ <= ((s32)ground << 8))
        {
            heroZ = (s32)ground << 8;
            heroVZ = 0;
            grounded = TRUE;
        }
    }
}

static void drawHero(void)
{
    const bool away = facing >= 2;
    const bool walking = (pad & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT)) != 0;
    if (!grounded) SPR_setAnimAndFrame(sprHero, away ? 3 : 2, 0);
    else SPR_setAnimAndFrame(sprHero, away ? 1 : 0, walking ? ((stateTime >> 2) & 3) : 0);
    // +x and -y head to the right of the screen, +y and -x to the left.
    SPR_setHFlip(sprHero, facing == 1 || facing == 2);
    const s16 z = heroZ >> 8;
    putAt(sprHero, heroX, heroY, z, 12, 30);
    // Sort by the front corner of the footprint.
    depthOf(sprHero, (heroX + HALF) >> 8, (heroY + HALF) >> 8, z, 20);
}

// ------------------------------------------------------------------ occlusion
// Is any moving or standing object behind this block, on screen?
static bool behind(const Item *b, s16 x, s16 y, s16 z, s16 halfWidth, s16 above)
{
    const u16 blockKey = (b->gx + b->gy) * 128 + b->z;
    const u16 key = ((x >> 8) + (y >> 8)) * 128 + z + 1;
    if (blockKey <= key) return FALSE;
    const s16 bx = ORIGIN_X + (b->gx - b->gy) * 16;
    const s16 by = ORIGIN_Y + (b->gx + b->gy) * 8 + 8 - b->z;
    const s16 sx = ORIGIN_X + (((s32)(x - y) * 16) >> 8);
    const s16 sy = ORIGIN_Y + (((s32)(x + y) * 8) >> 8) - z;
    const s16 dx = bx - sx;
    // The block covers by-24..by+8, the object covers sy-above..sy+4.
    return dx < 16 + halfWidth && dx > -16 - halfWidth && by - 24 < sy + 4 && by + 8 > sy - above;
}

static bool behindItem(const Item *b, const Item *it, s16 halfWidth, s16 above)
{
    return behind(b, it->gx * CELL + CELL / 2, it->gy * CELL + CELL / 2, it->z, halfWidth, above);
}

static void occlude(void)
{
    for (u16 i = 0; i < blockCount; i++)
    {
        const Item *b = &blocks[i];
        bool needed = behind(b, heroX, heroY, heroZ >> 8, 10, 30);
        for (u16 k = 0; k < foeCount && !needed; k++)
            needed = behind(b, foes[k].x, foes[k].y, foes[k].ghost ? 8 : 0, 11, 22);
        for (u16 k = 0; k < crateCount && !needed; k++)
            needed = behindItem(b, &crates[k], 15, 24) || behindItem(b, &plates[k], 14, 8);
        for (u16 k = 0; k < runeCount && !needed; k++)
            needed = runes[k].live && behindItem(b, &runes[k], 6, 18);
        for (u16 k = 0; k < scrollCount && !needed; k++)
            needed = scrolls[k].live && behindItem(b, &scrolls[k], 7, 16);
        if (!needed) needed = behindItem(b, &door, 12, 44);
        SPR_setVisibility(b->spr, needed ? VISIBLE : HIDDEN);
    }
}

// ------------------------------------------------------------------ the rest of the room
static void updateLift(void)
{
    if (!lift.live) return;
    // Waits at the bottom, rises two blocks, waits, comes down.
    if (++liftTime >= 320) liftTime = 0;
    s16 h; // height of the lift's top above the floor
    if (liftTime < 100) h = 0;
    else if (liftTime < 132) h = liftTime - 100;
    else if (liftTime < 260) h = 32;
    else if (liftTime < 292) h = 32 - (liftTime - 260);
    else h = 0;
    lift.z = h - STEP_H;
    putAt(lift.spr, lift.gx * CELL + CELL / 2, lift.gy * CELL + CELL / 2, h - STEP_H, 16, 24);
    depthOf(lift.spr, lift.gx, lift.gy, h - STEP_H, 0);
}

static void updateFoes(void)
{
    const u16 world = me.room / PER_WORLD;
    for (u16 i = 0; i < foeCount; i++)
    {
        Foe *f = &foes[i];
        const s16 speed = 5 + world;
        if (!frozen)
        {
            if (f->ghost)
            {
                // Ghosts drift after the apprentice, through everything.
                if (stateTime > 120 && (stateTime & 1))
                {
                    if (f->x < heroX) f->x += 3 + (world >> 1);
                    else if (f->x > heroX) f->x -= 3 + (world >> 1);
                    if (f->y < heroY) f->y += 3 + (world >> 1);
                    else if (f->y > heroY) f->y -= 3 + (world >> 1);
                }
            }
            else
            {
                const s16 nx = f->x + f->dx * speed, ny = f->y + f->dy * speed;
                const s16 ex = (nx + f->dx * 90) >> 8, ey = (ny + f->dy * 90) >> 8;
                const bool blocked = nx + f->dx * 90 < 0 || ny + f->dy * 90 < 0 || ex >= GRID || ey >= GRID
                    || tall[ey][ex] || crateAt(ex, ey) || codeAt(ex, ey) == C_SPIKE
                    || codeAt(ex, ey) == C_LIFT || codeAt(ex, ey) == C_DOOR;
                if (blocked)
                {
                    f->dx = -f->dx;
                    f->dy = -f->dy;
                }
                else
                {
                    f->x = nx;
                    f->y = ny;
                }
            }
        }

        const s16 z = f->ghost ? 8 + ((stateTime >> 3) & 3) : 0;
        SPR_setAnimAndFrame(f->spr, 0, frozen ? 0 : (stateTime >> 3) & 1);
        putAt(f->spr, f->x, f->y, z, 12, f->ghost ? 22 : 14);
        depthOf(f->spr, f->x >> 8, f->y >> 8, z, 30);
        if (frozen && (frozen & 8) && frozen < 60) SPR_setVisibility(f->spr, HIDDEN);

        const s16 ax = f->x - heroX, ay = f->y - heroY;
        const s16 dz = (heroZ >> 8) - (f->ghost ? 8 : 0);
        if (!frozen && ax < 120 && ax > -120 && ay < 120 && ay > -120 && dz < 12 && dz > -20) loseLife();
    }
}

static void showEmptyRoom(void);

static void updateRoom(void)
{
    const s16 gx = heroX >> 8, gy = heroY >> 8, z = heroZ >> 8;

    for (u16 i = 0; i < runeCount; i++)
    {
        Item *r = &runes[i];
        if (!r->live) continue;
        SPR_setAnimAndFrame(r->spr, 0, (stateTime >> 3) & 3);
        if (r->gx == gx && r->gy == gy && z >= r->z - 4 && z < r->z + 20)
        {
            r->live = FALSE;
            SPR_setVisibility(r->spr, HIDDEN);
            sfxGet = 18;
            drawStatus();
        }
    }
    for (u16 i = 0; i < scrollCount; i++)
    {
        Item *s = &scrolls[i];
        if (!s->live || s->gx != gx || s->gy != gy || z > 20) continue;
        s->live = FALSE;
        SPR_setVisibility(s->spr, HIDDEN);
        sfxGet = 18;
        if (scrollKind[i]) me.feather++;
        else me.freeze++;
        drawStatus();
    }
    for (u16 i = 0; i < crateCount; i++)
        SPR_setAnimAndFrame(plates[i].spr, 0, crateAt(plates[i].gx, plates[i].gy) != NULL);

    const bool open = doorOpen();
    SPR_setAnimAndFrame(door.spr, 0, open);

    // Spikes bite anyone standing on them.
    if (z < 4 && !tall[gy][gx] && codeAt(gx, gy) == C_SPIKE) loseLife();

    if (open && gx == door.gx && gy == door.gy && z < 8 && state == ST_PLAY)
    {
        sfxGet = 30;
        if (me.room + 1 >= ROOM_COUNT)
        {
            state = ST_WON;
            stateTime = 0;
            hideSprites();
            clearScreenText();
            showEmptyRoom();
            centred("THE SPIRE IS YOURS!", 10);
            centred("FIFTY SEALS BROKEN", 12);
            if (players > 1) centred(turn ? "PLAYER 2 WINS" : "PLAYER 1 WINS", 15);
            return;
        }
        me.room++;
        if (!(me.room % PER_WORLD) && me.lives < 9) me.lives += 2;
        state = ST_CARD;
        stateTime = 0;
    }
}

// ------------------------------------------------------------------ flow
static void showEmptyRoom(void)
{
    VDP_drawImageEx(BG_B, &floor_img, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
}

static void showCard(void)
{
    char line[40];
    hideSprites();
    clearScreenText();
    showEmptyRoom();
    setTheme(me.room / PER_WORLD);
    if (players > 1)
    {
        sprintf(line, "PLAYER %u", turn + 1);
        centred(line, 6);
    }
    sprintf(line, "WORLD %u - %s", me.room / PER_WORLD + 1, WORLD_NAME[me.room / PER_WORLD]);
    centred(line, 9);
    sprintf(line, "ROOM %u OF %u", me.room % PER_WORLD + 1, PER_WORLD);
    centred(line, 11);
}

static void startPlay(void)
{
    clearScreenText();
    loadRoom();
    state = ST_PLAY;
    stateTime = 0;
    drawStatus();
}

static void showTitle(void)
{
    state = ST_TITLE;
    stateTime = 0;
    hideSprites();
    showEmptyRoom();
    clearScreenText();
    setTheme(4);
    centred("S I G I L   S P I R E", 4);
    centred("GATHER THE SIGILS, REACH THE DOOR", 7);
    centred("CRATES GO ON THE RED PLATES", 9);
    centred("D-PAD MOVE     A JUMP", 18);
    centred("B FREEZE SPELL     C FEATHER SPELL", 20);
    centred("START ON PAD 2: TWO PLAYERS", 22);
}

static void reset(Progress *p)
{
    p->room = 0;
    p->lives = LIVES;
    p->freeze = 1;
    p->feather = 1;
}

static void afterDeath(void)
{
    // Two players take turns, one lost life at a time.
    if (players > 1 && other.lives)
    {
        const Progress swap = me;
        me = other;
        other = swap;
        turn ^= 1;
    }
    if (!me.lives)
    {
        state = ST_OVER;
        stateTime = 0;
        hideSprites();
        clearScreenText();
        centred("GAME OVER", 11);
        centred("A: CONTINUE FROM THIS WORLD", 14);
        return;
    }
    state = ST_CARD;
    stateTime = 0;
    showCard();
}

static void tick(void)
{
    const bool start = (pressed & BUTTON_START) != 0;
    stateTime++;
    switch (state)
    {
        case ST_TITLE:
        {
            if ((stateTime & 31) == 1) centred("PRESS START", 25);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 25, 40);
            const bool two = (JOY_readJoypad(JOY_2) & BUTTON_START) != 0;
            if (start || two)
            {
                players = start ? 1 : 2;
                turn = 0;
                reset(&me);
                reset(&other);
                state = ST_CARD;
                stateTime = 0;
                showCard();
            }
            break;
        }
        case ST_CARD:
            if (stateTime == 1) showCard();
            if (stateTime > 100 || (stateTime > 15 && start)) startPlay();
            break;
        case ST_PLAY:
            if (start)
            {
                state = ST_PAUSE;
                centred("PAUSE - A: RETRY THE ROOM", 2);
                break;
            }
            if ((pressed & BUTTON_B) && me.freeze && !frozen && foeCount)
            {
                me.freeze--;
                frozen = 240;
                sfxGet = 18;
                drawStatus();
            }
            if ((pressed & BUTTON_C) && me.feather && !feathered)
            {
                me.feather--;
                feathered = 600;
                sfxGet = 18;
                drawStatus();
            }
            if (frozen) frozen--;
            if (feathered) feathered--;
            updateLift();
            moveHero();
            drawHero();
            updateFoes();
            if (state == ST_PLAY) updateRoom();
            if (state == ST_PLAY) occlude();
            break;
        case ST_PAUSE:
            if (start)
            {
                state = ST_PLAY;
                VDP_clearTextBG(BG_A, 0, 2, 40);
            }
            else if (pressed & BUTTON_A)
            {
                // Retrying costs a life: the way out of a stuck crate.
                state = ST_PLAY;
                loseLife();
            }
            break;
        case ST_DIE:
            if (stateTime & 4) SPR_setVisibility(sprHero, HIDDEN);
            else SPR_setVisibility(sprHero, VISIBLE);
            if (stateTime > 60) afterDeath();
            break;
        case ST_OVER:
            if (stateTime > 30 && (pressed & BUTTON_A))
            {
                const u16 world = me.room / PER_WORLD;
                reset(&me);
                me.room = world * PER_WORLD;
                players = 1;
                state = ST_CARD;
                stateTime = 0;
            }
            else if (stateTime > 600 || (stateTime > 60 && start)) showTitle();
            break;
        case ST_WON:
            if (stateTime > 120 && start) showTitle();
            break;
    }
}

static Sprite *addSprite(const SpriteDefinition *def, u16 pal)
{
    Sprite *s = SPR_addSprite(def, -64, -64, TILE_ATTR(pal, FALSE, FALSE, FALSE));
    SPR_setVisibility(s, HIDDEN);
    return s;
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    SPR_initEx(720);
    PSG_reset();
    VDP_setTextPriority(TRUE);

    PAL_setPalette(PAL0, floor_img.palette->data, CPU);
    PAL_setPalette(PAL1, spr_block.palette->data, CPU);
    PAL_setPalette(PAL2, spr_hero.palette->data, CPU);
    VDP_drawImageEx(BG_B, &floor_img, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    for (u16 i = 0; i < MAX_BLOCKS; i++) blocks[i].spr = addSprite(&spr_block, PAL1);
    lift.spr = addSprite(&spr_block, PAL1);
    for (u16 i = 0; i < MAX_RUNES; i++) runes[i].spr = addSprite(&spr_rune, PAL2);
    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        crates[i].spr = addSprite(&spr_crate, PAL2);
        plates[i].spr = addSprite(&spr_plate, PAL2);
    }
    for (u16 i = 0; i < MAX_SCROLLS; i++) scrolls[i].spr = addSprite(&spr_scroll, PAL2);
    for (u16 i = 0; i < MAX_FOES; i++) foes[i].spr = addSprite(&spr_ghost, PAL2);
    door.spr = addSprite(&spr_door, PAL2);
    sprHero = addSprite(&spr_hero, PAL2);

    showTitle();

    while (TRUE)
    {
        const u16 now[2] = { JOY_readJoypad(JOY_1), JOY_readJoypad(JOY_2) };
        const u16 who = players > 1 && state != ST_TITLE ? turn : 0;
        pad = now[who];
        pressed = now[who] & ~previous[who];
        previous[0] = now[0];
        previous[1] = now[1];

        tick();
        soundUpdate();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
