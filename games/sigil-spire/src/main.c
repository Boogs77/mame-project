// Sigil Spire - an original isometric puzzle platformer for the Sega Mega Drive.
// Five worlds of ten rooms: gather the sigils, weigh down the plates, reach the door.
#include <genesis.h>

#include "resources.h"
#include "rooms.h"
#include "backdrops.h"
#include "actors.h"

// codes shared with tools/make_rooms.py
enum { G_VOID, G_FLOOR, G_SPIKE, G_PAD, G_PILLAR1, G_PILLAR2, G_PILLAR3, G_WALL1, G_WALL2 };
enum { O_NONE, O_SIGIL, O_CRATE, O_PLATE, O_SLIME_X, O_SLIME_Y, O_GHOST, O_FREEZE, O_FEATHER, O_PORTAL };
enum { SHAPE_BLOCK, SHAPE_STEM, SHAPE_CAP };

#define ORIGIN_X 160 // must match tools/make_assets.py and actors.c
#define ORIGIN_Y 80
#define CELL 256     // positions on the floor are in 1/256 of a cell
#define STEP_H 16    // pixels per block height
#define PIT_DEPTH (-48)

#define WALK 16
#define JUMP_V 1200  // 1/256 pixel per frame
#define FEATHER_V 1500
#define GRAVITY 100
#define HALF 70      // half width of the apprentice, in 1/256 cell

#define MAX_CUBES 120
#define MAX_CRATES 2
#define MAX_FOES 3
#define LIVES 5
#define BAR 24
#define BAR_FRAMES (60 * 4) // each piece of the time bar lasts four seconds
#define BAR_TILE (TILE_USER_INDEX + 600)

typedef enum { ST_TITLE, ST_CARD, ST_PLAY, ST_PAUSE, ST_DIE, ST_OVER, ST_WON } State;

typedef struct
{
    u8 gx, gy, live;
    s16 z;
    Actor *spr;
} Item;

typedef struct
{
    s16 x, y; // 1/256 cell
    s8 dx, dy;
    u8 live, ghost;
    Actor *spr;
} Foe;

typedef struct
{
    u16 world, room;    // room within the world
    u16 lives, freeze, feather;
    u16 taken;          // rooms of this world whose sigil is collected
    s16 entryX, entryY; // where this room was entered
} Progress;

State state;
u16 stateTime;
Progress me, other;
u16 players, turn;

static Cube cubes[MAX_CUBES];
static u16 cubeCount;
static Item crates[MAX_CRATES], plates[MAX_CRATES], sigil, scrollItem, door;
static u8 scrollKind;
static Foe foes[MAX_FOES];
static Actor *sprHero, *doorLow;
static u16 crateCount, foeCount;

s16 heroX, heroY;  // 1/256 cell
s32 heroZ;         // 1/256 pixel
static s32 heroVZ;
static u8 grounded, facing; // facing: 0 +x, 1 +y, 2 -x, 3 -y
static u16 frozen, feathered, pushTime;
u16 timeLeft; // frames
static u16 pad, pressed, previous[2];
static u16 sfxJump, sfxGet, sfxHurt;

// World colours: top, left face, right face, shade, highlight, spikes
static const u16 THEMES[WORLDS][6] = {
    { 0x08CC, 0x0488, 0x0266, 0x0244, 0x0AEE, 0x0688 },
    { 0x06C6, 0x0484, 0x0262, 0x0042, 0x0AEA, 0x08A8 },
    { 0x088E, 0x044A, 0x0228, 0x0226, 0x0AAE, 0x066C },
    { 0x0CA6, 0x0A64, 0x0842, 0x0622, 0x0EC8, 0x0A86 },
    { 0x0C8C, 0x0A4A, 0x0828, 0x0606, 0x0EAE, 0x0A6A },
};
static const char *const WORLD_NAME[WORLDS] = {
    "THE LOW CLOUDS", "THE BROKEN BRIDGES", "THE NEEDLE GARDENS", "THE HIGH COLUMNS", "THE LAST STAIR"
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

static const Room *here(void)
{
    return &rooms[me.world * PER_WORLD + me.room];
}

static u16 sigilsLeft(void)
{
    u16 n = 0;
    for (u16 k = 0; k < PER_WORLD; k++)
        if ((worldSigils[me.world] & ~me.taken) & (1 << k)) n++;
    return n;
}

static void drawBar(void)
{
    const u16 full = (timeLeft + BAR_FRAMES - 1) / BAR_FRAMES;
    for (u16 i = 0; i < BAR; i++)
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, TRUE, FALSE, FALSE, BAR_TILE + (i < full ? 0 : 1)), 8 + i, 1);
}

static void drawStatus(void)
{
    char line[48];
    VDP_clearTextBG(BG_A, 0, 0, 40);
    sprintf(line, "W%u ROOM %u   SIGILS %u   LIVES %u", me.world + 1, me.room + 1, sigilsLeft(), me.lives);
    centred(line, 0);
    sprintf(line, "B%u C%u", me.freeze, me.feather);
    VDP_drawText(line, 34, 1);
    if (players > 1)
    {
        sprintf(line, "P%u", turn + 1);
        VDP_drawText(line, 1, 1);
    }
    else VDP_drawText("TIME", 3, 1);
    drawBar();
}

// ------------------------------------------------------------------ projection
static void putAt(Actor *spr, s16 x, s16 y, s16 z, s16 ox, s16 oy)
{
    const s16 sx = ORIGIN_X + (((s32)(x - y) * 16) >> 8);
    const s16 sy = ORIGIN_Y + (((s32)(x + y) * 8) >> 8) - z;
    ACT_setPosition(spr, sx - ox, sy - oy);
    ACT_setVisibility(spr, TRUE);
}

// Objects nearer the viewer (larger x + y) are drawn over the others.
static void depthOf(Actor *spr, u16 gx, u16 gy, s16 z, u16 rank)
{
    ACT_setDepth(spr, gx + gy, z, rank);
}

static void putCell(Item *it, s16 ox, s16 oy, u16 rank)
{
    putAt(it->spr, it->gx * CELL + CELL / 2, it->gy * CELL + CELL / 2, it->z, ox, oy);
    depthOf(it->spr, it->gx, it->gy, it->z, rank);
}

// The door is two sprites tall.
static void putDoor(void)
{
    putCell(&door, 16, 44, 3);
    ACT_setPosition(doorLow, door.spr->x, door.spr->y + 32);
    ACT_setVisibility(doorLow, TRUE);
    ACT_setDepth(doorLow, door.gx + door.gy, door.z, 3);
}

// ------------------------------------------------------------------ room
static s16 heightOf(u8 code)
{
    switch (code)
    {
        case G_FLOOR:
        case G_PAD: return 0;
        case G_PILLAR1:
        case G_WALL1: return STEP_H;
        case G_PILLAR2:
        case G_WALL2: return STEP_H * 2;
        case G_PILLAR3: return STEP_H * 3;
        default: return PIT_DEPTH; // open sky and spikes
    }
}

static Item *crateAt(s16 gx, s16 gy)
{
    for (u16 i = 0; i < crateCount; i++)
        if (crates[i].gx == gx && crates[i].gy == gy) return &crates[i];
    return NULL;
}

// Height in pixels of whatever can be stood on at a cell.
static s16 groundAt(s16 gx, s16 gy)
{
    if (gx < 0 || gy < 0 || gx >= GRID || gy >= GRID)
    {
        // Beyond an exit the floor goes on into the next room.
        const u8 *links = here()->links;
        if (gx >= GRID && gy == 3 && links[0] != NO_ROOM) return 0;
        if (gy >= GRID && gx == 3 && links[1] != NO_ROOM) return 0;
        if (gx < 0 && gy == 3 && links[2] != NO_ROOM) return 0;
        if (gy < 0 && gx == 3 && links[3] != NO_ROOM) return 0;
        return PIT_DEPTH;
    }
    if (crateAt(gx, gy)) return heightOf(here()->ground[gy * GRID + gx]) + STEP_H;
    return heightOf(here()->ground[gy * GRID + gx]);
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

static void hideSprites(void)
{
    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        ACT_setVisibility(crates[i].spr, FALSE);
        ACT_setVisibility(plates[i].spr, FALSE);
    }
    for (u16 i = 0; i < MAX_FOES; i++) ACT_setVisibility(foes[i].spr, FALSE);
    ACT_setVisibility(sigil.spr, FALSE);
    ACT_setVisibility(scrollItem.spr, FALSE);
    ACT_setVisibility(door.spr, FALSE);
    ACT_setVisibility(doorLow, FALSE);
    ACT_setVisibility(sprHero, FALSE);
}

static void showImage(const Image *image)
{
    for (u16 i = 0; i < 6; i++) PAL_setColor(2 + i, THEMES[me.world][i]);
    VDP_drawImageEx(BG_B, image, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
}

static void addCube(u16 gx, u16 gy, u16 level, u16 shape)
{
    if (cubeCount >= MAX_CUBES) return;
    Cube *c = &cubes[cubeCount++];
    c->gx = gx;
    c->gy = gy;
    c->z = level * STEP_H;
    c->shape = shape;
}

static void loadRoom(void)
{
    hideSprites();
    showImage(backdrops[me.world * PER_WORLD + me.room]);
    cubeCount = crateCount = foeCount = 0;
    sigil.live = scrollItem.live = door.live = FALSE;
    u16 plateCount = 0;
    const Room *r = here();

    for (u16 gy = 0; gy < GRID; gy++)
    {
        for (u16 gx = 0; gx < GRID; gx++)
        {
            const u8 g = r->ground[gy * GRID + gx];
            const u16 tall = g >= G_PILLAR1 ? heightOf(g) / STEP_H : 0;
            // The things that can hide an actor: masonry, stems and tops.
            for (u16 k = 0; k < tall; k++) addCube(gx, gy, k, g >= G_WALL1 ? SHAPE_BLOCK : SHAPE_STEM);
            if (tall && g < G_WALL1) addCube(gx, gy, tall - 1, SHAPE_CAP);

            const u8 o = r->objects[gy * GRID + gx];
            const s16 z = heightOf(g);
            if (o == O_SIGIL && !(me.taken & (1 << me.room)))
            {
                sigil.gx = gx;
                sigil.gy = gy;
                sigil.z = z;
                sigil.live = TRUE;
            }
            else if (o == O_CRATE && crateCount < MAX_CRATES)
            {
                Item *k = &crates[crateCount++];
                k->gx = gx;
                k->gy = gy;
                k->z = 0;
                putCell(k, 16, 24, 2);
            }
            else if (o == O_PLATE && plateCount < MAX_CRATES)
            {
                Item *p = &plates[plateCount++];
                p->gx = gx;
                p->gy = gy;
                p->z = 0;
                putCell(p, 16, 8, 1);
            }
            else if ((o == O_SLIME_X || o == O_SLIME_Y || o == O_GHOST) && foeCount < MAX_FOES)
            {
                Foe *f = &foes[foeCount++];
                f->x = gx * CELL + CELL / 2;
                f->y = gy * CELL + CELL / 2;
                f->dx = o == O_SLIME_X;
                f->dy = o == O_SLIME_Y;
                f->ghost = o == O_GHOST;
                f->live = TRUE;
                ACT_setDefinition(f->spr, f->ghost ? &art_ghost : &art_slime);
            }
            else if (o == O_FREEZE || o == O_FEATHER)
            {
                scrollKind = o == O_FEATHER;
                scrollItem.gx = gx;
                scrollItem.gy = gy;
                scrollItem.z = z;
                scrollItem.live = TRUE;
                putCell(&scrollItem, 8, 16, 40);
                ACT_setFrame(scrollItem.spr, scrollKind);
            }
            else if (o == O_PORTAL)
            {
                door.gx = gx;
                door.gy = gy;
                door.z = z;
                door.live = TRUE;
                putDoor();
            }
        }
    }
    heroX = me.entryX;
    heroY = me.entryY;
    heroZ = 0;
    heroVZ = 0;
    grounded = TRUE;
    facing = 3;
    frozen = feathered = pushTime = 0;
    timeLeft = BAR * BAR_FRAMES;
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
        if (groundAt(px >> 8, py >> 8) > z + 2) return FALSE;
    }
    return TRUE;
}

static s16 floorUnder(void)
{
    s16 h = PIT_DEPTH;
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
    if (here()->ground[ny * GRID + nx] != G_FLOOR || crateAt(nx, ny)) return;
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
        if (heroVZ <= 0 && ground > PIT_DEPTH && heroZ <= ((s32)ground << 8))
        {
            heroZ = (s32)ground << 8;
            heroVZ = 0;
            grounded = TRUE;
        }
    }
}

// Walking past the middle of an edge leads into the neighbouring room.
static void startPlay(void);

static bool leaveRoom(void)
{
    const s16 size = GRID * CELL;
    s16 side = -1;
    if (heroX >= size - 20 && (heroY >> 8) == 3 && (pad & BUTTON_RIGHT)) side = 0;
    else if (heroY >= size - 20 && (heroX >> 8) == 3 && (pad & BUTTON_DOWN)) side = 1;
    else if (heroX < 20 && (heroY >> 8) == 3 && (pad & BUTTON_LEFT)) side = 2;
    else if (heroY < 20 && (heroX >> 8) == 3 && (pad & BUTTON_UP)) side = 3;
    if (side < 0 || here()->links[side] == NO_ROOM || (heroZ >> 8) < -4) return FALSE;

    me.room = here()->links[side];
    const s16 mid = 3 * CELL + CELL / 2;
    me.entryX = side == 0 ? CELL / 2 : (side == 2 ? size - CELL / 2 : mid);
    me.entryY = side == 1 ? CELL / 2 : (side == 3 ? size - CELL / 2 : mid);
    startPlay();
    return TRUE;
}

static void drawHero(void)
{
    const bool away = facing >= 2;
    const bool walking = (pad & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT)) != 0;
    if (!grounded) ACT_setFrame(sprHero, away ? 9 : 8);
    else ACT_setFrame(sprHero, (away ? 4 : 0) + (walking ? ((stateTime >> 2) & 3) : 0));
    // +x and -y head to the right of the screen, +y and -x to the left.
    ACT_setFlip(sprHero, facing == 1 || facing == 2);
    const s16 z = heroZ >> 8;
    putAt(sprHero, heroX, heroY, z, 12, 30);
    // Sort by the front corner of the footprint.
    depthOf(sprHero, (heroX + HALF) >> 8, (heroY + HALF) >> 8, z, 20);
}

// ------------------------------------------------------------------ the rest of the room
static void updateFoes(void)
{
    const u16 world = me.world;
    for (u16 i = 0; i < foeCount; i++)
    {
        Foe *f = &foes[i];
        const s16 speed = 8 + world;
        if (!frozen)
        {
            if (f->ghost)
            {
                // Ghosts drift after the apprentice, through everything.
                if (stateTime > 60 && (stateTime & 1))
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
                    || here()->ground[ey * GRID + ex] != G_FLOOR || crateAt(ex, ey);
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
        ACT_setFrame(f->spr, frozen ? 0 : (stateTime >> 3) & 1);
        putAt(f->spr, f->x, f->y, z, 12, f->ghost ? 22 : 14);
        depthOf(f->spr, f->x >> 8, f->y >> 8, z, 30);
        if (frozen && (frozen & 8) && frozen < 60) ACT_setVisibility(f->spr, FALSE);

        const s16 ax = f->x - heroX, ay = f->y - heroY;
        const s16 dz = (heroZ >> 8) - (f->ghost ? 8 : 0);
        if (!frozen && stateTime > 30 && ax < 120 && ax > -120 && ay < 120 && ay > -120 && dz < 12 && dz > -20) loseLife();
    }
}


static void updateRoom(void)
{
    const s16 gx = heroX >> 8, gy = heroY >> 8, z = heroZ >> 8;

    for (u16 i = 0; i < crateCount; i++)
        ACT_setFrame(plates[i].spr, crateAt(plates[i].gx, plates[i].gy) != NULL);

    // A sigil guarded by a plate appears only when the crate is in place.
    if (sigil.live && platesDown())
    {
        putCell(&sigil, 8, 18, 40);
        ACT_setFrame(sigil.spr, (stateTime >> 3) & 3);
        if (sigil.gx == gx && sigil.gy == gy && z >= sigil.z - 4 && z < sigil.z + 20)
        {
            sigil.live = FALSE;
            ACT_setVisibility(sigil.spr, FALSE);
            me.taken |= 1 << me.room;
            sfxGet = 24;
            drawStatus();
        }
    }
    if (scrollItem.live && scrollItem.gx == gx && scrollItem.gy == gy && z < scrollItem.z + 20)
    {
        scrollItem.live = FALSE;
        ACT_setVisibility(scrollItem.spr, FALSE);
        sfxGet = 18;
        if (scrollKind) me.feather++;
        else me.freeze++;
        drawStatus();
    }

    // Falling into the sky or onto the spikes.
    if (z < -12) loseLife();

    if (!door.live) return;
    const bool open = !sigilsLeft();
    ACT_setFrame(door.spr, open);
    ACT_setFrame(doorLow, open);
    if (open && gx == door.gx && gy == door.gy && z >= door.z && z < door.z + 8 && state == ST_PLAY)
    {
        sfxGet = 30;
        if (me.world + 1 >= WORLDS)
        {
            state = ST_WON;
            stateTime = 0;
            hideSprites();
            clearScreenText();
            showImage(&floor_img);
            centred("THE SPIRE IS YOURS!", 10);
            centred("FIVE WORLDS UNSEALED", 12);
            if (players > 1) centred(turn ? "PLAYER 2 WINS" : "PLAYER 1 WINS", 15);
            return;
        }
        me.world++;
        me.room = 0;
        me.taken = 0;
        if (me.lives < 9) me.lives++;
        me.entryX = rooms[me.world * PER_WORLD].startX * CELL + CELL / 2;
        me.entryY = rooms[me.world * PER_WORLD].startY * CELL + CELL / 2;
        state = ST_CARD;
        stateTime = 0;
    }
}

// ------------------------------------------------------------------ flow
static void showCard(void)
{
    char line[40];
    hideSprites();
    clearScreenText();
    showImage(&floor_img);
    if (players > 1)
    {
        sprintf(line, "PLAYER %u", turn + 1);
        centred(line, 6);
    }
    sprintf(line, "WORLD %u", me.world + 1);
    centred(line, 9);
    centred(WORLD_NAME[me.world], 11);
    sprintf(line, "SIGILS TO FIND: %u", sigilsLeft());
    centred(line, 15);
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
    clearScreenText();
    me.world = 4;
    me.room = 0;
    showImage(&floor_img);
    centred("S I G I L   S P I R E", 4);
    centred("TEN ROOMS MAKE A WORLD", 7);
    centred("FIND ITS SIGILS, THEN THE PORTAL", 9);
    centred("D-PAD MOVE     A JUMP", 15);
    centred("B FREEZE SPELL     C FEATHER SPELL", 17);
    centred("START ON PAD 2: TWO PLAYERS", 20);
}

static void reset(Progress *p, u16 world)
{
    p->world = world;
    p->room = 0;
    p->taken = 0;
    p->lives = LIVES;
    p->freeze = 1;
    p->feather = 0;
    p->entryX = rooms[world * PER_WORLD].startX * CELL + CELL / 2;
    p->entryY = rooms[world * PER_WORLD].startY * CELL + CELL / 2;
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
        showImage(&floor_img);
        centred("GAME OVER", 11);
        centred("A: CONTINUE FROM THIS WORLD", 14);
        return;
    }
    if (players > 1)
    {
        state = ST_CARD;
        stateTime = 0;
    }
    else startPlay(); // back to the way in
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
                reset(&me, 0);
                reset(&other, 0);
                state = ST_CARD;
                stateTime = 0;
                showCard();
            }
            break;
        }
        case ST_CARD:
            if (stateTime == 1) showCard();
            if (stateTime > 110 || (stateTime > 15 && start)) startPlay();
            break;
        case ST_PLAY:
            if (start)
            {
                state = ST_PAUSE;
                centred("PAUSE - A: BACK TO THE WAY IN", 3);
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
            if (timeLeft) timeLeft--;
            if (!(timeLeft % BAR_FRAMES)) drawBar();
            if (!timeLeft)
            {
                loseLife();
                break;
            }
            moveHero();
            if (leaveRoom()) break;
            drawHero();
            updateFoes();
            if (state == ST_PLAY) updateRoom();
            break;
        case ST_PAUSE:
            if (start)
            {
                state = ST_PLAY;
                VDP_clearTextBG(BG_A, 0, 3, 40);
            }
            else if (pressed & BUTTON_A)
            {
                // Retrying costs a life: the way out of a stuck crate.
                state = ST_PLAY;
                loseLife();
            }
            break;
        case ST_DIE:
            if (stateTime & 4) ACT_setVisibility(sprHero, FALSE);
            else ACT_setVisibility(sprHero, TRUE);
            if (stateTime > 60) afterDeath();
            break;
        case ST_OVER:
            if (stateTime > 30 && (pressed & BUTTON_A))
            {
                reset(&me, me.world);
                turn = 0;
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

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    PSG_reset();
    VDP_setTextPriority(TRUE);

    PAL_setPalette(PAL0, floor_img.palette->data, CPU);
    PAL_setPalette(PAL2, pal_things.data, CPU);
    VDP_loadTileData(barTiles, BAR_TILE, 2, CPU);

    // Backgrounds use at most a few hundred tiles; the actors come after.
    ACT_init(TILE_USER_INDEX + 620);
    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        crates[i].spr = ACT_add(&art_crate, PAL2);
        plates[i].spr = ACT_add(&art_plate, PAL2);
    }
    sigil.spr = ACT_add(&art_rune, PAL2);
    scrollItem.spr = ACT_add(&art_scroll, PAL2);
    for (u16 i = 0; i < MAX_FOES; i++) foes[i].spr = ACT_add(&art_ghost, PAL2);
    door.spr = ACT_add(&art_doorTop, PAL2);
    doorLow = ACT_add(&art_doorLow, PAL2);
    sprHero = ACT_add(&art_hero, PAL2);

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
        ACT_render(cubes, cubeCount);
        SYS_doVBlankProcess();
    }
    return 0;
}
