// Tin Sparrows V - the vertical-screen version of Tin Sparrows.
// The game runs in hardware space (320x224) like the horizontal one; MAME shows it rotated left
// (-rol), so on a vertical screen it stands upright (224x320). Art and maps are pre-rotated by
// tools/make_assets.py. Here: pad directions are rotated, text uses a rotated font, and the
// few places where "up" or "down" matter on screen are swapped. Hardware east = screen up.
#include <genesis.h>

#include "resources.h"
#include "levels.h"

#define SQUAD_SIZE 3
#define MAX_FOES 14
#define MAX_SHOTS 14
#define MAX_FOE_SHOTS 10
#define MAX_NADES 3
#define MAX_BOOMS 3
#define MAX_CRATES 4
#define TRAIL_LEN 64
#define TRAIL_STEP 10

#define SUB(v) ((v) << 4) // positions are stored in 1/16 pixel
#define PIX(v) ((v) >> 4)

#define SCREEN_W 320
#define SCREEN_H 224
#define TILE_BASE TILE_USER_INDEX

#define TRIES 3
#define START_NADES 4
#define MAX_NADE_STOCK 12

typedef enum { ST_TITLE, ST_BRIEF, ST_PLAY, ST_PAUSE, ST_CLEAR, ST_FAILED, ST_OVER, ST_WON, ST_DUEL, ST_DUELOVER } State;

typedef struct
{
    s16 x, y;
    u8 alive, dir, anim;
    u8 timer;    // squad: fire delay, foe: wander time
    u8 cooldown; // foe: time before next shot
    u8 down;     // frames the downed body stays visible
    Sprite *spr;
} Unit;

typedef struct
{
    s16 x, y, vx, vy;
    u8 life;
    Sprite *spr;
} Shot;

typedef struct
{
    u8 x, y, alive;
    u16 timer;
} Hut;

typedef struct
{
    s16 x, y;
    u8 alive;
    Sprite *spr;
} Crate;

// Eight directions, clockwise from north.
static const s8 DIR_X[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
static const s8 DIR_Y[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };

State state;
u16 stateTime;
u16 level;
u16 tries;
u32 score;

Unit squad[SQUAD_SIZE];
Unit foes[MAX_FOES];
Shot shots[MAX_SHOTS];
Shot foeShots[MAX_FOE_SHOTS];
Shot nades[MAX_NADES];
Shot booms[MAX_BOOMS];
Hut huts[MAX_HUTS];
Crate crates[MAX_CRATES];
u16 nadeStock;
u16 shield; // frames of protection at mission start

static u8 map[MAP_W * MAP_H];
static s16 camX, camY, drawnX, drawnY;
static s16 trailX[TRAIL_LEN], trailY[TRAIL_LEN];
static u16 trailHead;
static u16 pad, pressed;
static Sprite *sprArrow;
static u16 hintTime, hintHuts;
static u16 pad2, pressed2;

#define DUEL_WINS 5
u8 duelScore[2];
static u16 duelPause, duelRestock;
static u8 duelNades[2];
static u16 hudCache[5];
static u16 sfxShot, sfxBoom, sfxPick;

// ------------------------------------------------------------------ sound
static void soundShot(void)
{
    sfxShot = 5;
}

static void soundBoom(void)
{
    sfxBoom = 28;
}

static void soundPick(void)
{
    sfxPick = 16;
}

static void soundUpdate(void)
{
    if (sfxShot)
    {
        sfxShot--;
        PSG_setFrequency(0, 180 + sfxShot * 90);
        PSG_setEnvelope(0, sfxShot ? 10 - sfxShot : 15);
    }
    if (sfxBoom)
    {
        sfxBoom--;
        PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
        PSG_setEnvelope(3, sfxBoom ? 14 - (sfxBoom >> 1) : 15);
    }
    if (sfxPick)
    {
        sfxPick--;
        PSG_setFrequency(1, sfxPick > 8 ? 660 : 990);
        PSG_setEnvelope(1, sfxPick ? 5 : 15);
    }
}

// ------------------------------------------------------------------ rotated screen
// Screen up is hardware east: UP->RIGHT, RIGHT->DOWN, DOWN->LEFT, LEFT->UP.
static u16 rotatePad(u16 p)
{
    u16 r = p & ~(BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT);
    if (p & BUTTON_UP) r |= BUTTON_RIGHT;
    if (p & BUTTON_RIGHT) r |= BUTTON_DOWN;
    if (p & BUTTON_DOWN) r |= BUTTON_LEFT;
    if (p & BUTTON_LEFT) r |= BUTTON_UP;
    return r;
}

// Text is laid out on the upright screen: 28 columns x 40 rows of 8x8 characters. Screen
// character (col, row) is hardware tile (39 - row, col), and the font tiles are rotated to match.
#define TXT_COLS 28
#define TXT_ROWS 40

static void loadRotatedFont(void)
{
    const TileSet *font = &font_default;
    TileSet *unpacked = NULL;
    if (font->compression != COMPRESSION_NONE)
    {
        unpacked = unpackTileSet(font, NULL);
        font = unpacked;
    }
    const u16 n = font->numTile;
    u32 *out = MEM_alloc(n * 32);
    for (u16 t = 0; t < n; t++)
    {
        const u8 *src = (const u8 *)font->tiles + t * 32;
        u8 *dst = (u8 *)out + t * 32;
        for (u16 y = 0; y < 8; y++)
            for (u16 x = 0; x < 8; x++)
            {
                const u8 b = src[y * 4 + (x >> 1)];
                const u8 px = (x & 1) ? (b & 15) : (b >> 4);
                // rotate clockwise: (x, y) -> (7 - y, x)
                const u16 nx = 7 - y, ny = x;
                u8 *d = &dst[ny * 4 + (nx >> 1)];
                if (nx & 1) *d = (*d & 0xF0) | px;
                else *d = (*d & 0x0F) | (px << 4);
            }
    }
    VDP_loadTileData(out, TILE_FONT_INDEX, n, CPU);
    MEM_free(out);
    if (unpacked) MEM_free(unpacked);
}

static void putText(VDPPlane plane, const char *text, u16 col, u16 row)
{
    for (u16 i = 0; text[i] && col + i < TXT_COLS; i++)
    {
        const u16 c = (u8)text[i];
        if (c < 32 || c > 127) continue;
        VDP_setTileMapXY(plane, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_FONT_INDEX + (c - 32)), 39 - row, col + i);
    }
}

static void clearTextRow(VDPPlane plane, u16 row)
{
    for (u16 y = 0; y < 28; y++) VDP_setTileMapXY(plane, 0, 39 - row, y);
}

// ------------------------------------------------------------------ map
static u16 tileAt(s16 px, s16 py)
{
    if (px < 0 || py < 0 || px >= MAP_W * 16 || py >= MAP_H * 16) return T_TREE;
    return map[(py >> 4) * MAP_W + (px >> 4)];
}

static bool solidAt(s16 px, s16 py)
{
    const u16 t = tileAt(px, py);
    return t == T_TREE || t == T_ROCK || (t >= T_HUT && t < T_RUBBLE);
}

// Units collide with a small box around their feet.
static bool canStand(s16 sx, s16 sy)
{
    const s16 x = PIX(sx), y = PIX(sy);
    return !solidAt(x, y - 4) && !solidAt(x, y + 4) && !solidAt(x - 6, y - 4) && !solidAt(x - 6, y + 4);
}

static bool moveUnit(Unit *u, s16 dx, s16 dy)
{
    bool moved = FALSE;
    if (dx && canStand(u->x + dx, u->y))
    {
        u->x += dx;
        moved = TRUE;
    }
    if (dy && canStand(u->x, u->y + dy))
    {
        u->y += dy;
        moved = TRUE;
    }
    return moved;
}

static void drawCell(s16 tx, s16 ty)
{
    const u16 meta = map[(ty >> 1) * MAP_W + (tx >> 1)];
    const u16 tile = TILE_BASE + meta * 4 + ((ty & 1) << 1) + (tx & 1);
    VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, tile), tx & 63, ty & 31);
}

static void drawColumn(s16 tx)
{
    for (s16 ty = drawnY; ty < drawnY + 29; ty++)
        if (tx < MAP_W * 2 && ty < MAP_H * 2) drawCell(tx, ty);
}

static void drawRow(s16 ty)
{
    for (s16 tx = drawnX; tx < drawnX + 41; tx++)
        if (tx < MAP_W * 2 && ty < MAP_H * 2) drawCell(tx, ty);
}

static void drawScreen(void)
{
    drawnX = camX >> 3;
    drawnY = camY >> 3;
    for (s16 ty = drawnY; ty < drawnY + 29; ty++) drawRow(ty);
}

static void scrollMap(void)
{
    const s16 tx = camX >> 3, ty = camY >> 3;
    while (drawnX < tx)
    {
        drawnX++;
        drawColumn(drawnX + 40);
    }
    while (drawnX > tx)
    {
        drawnX--;
        drawColumn(drawnX);
    }
    while (drawnY < ty)
    {
        drawnY++;
        drawRow(drawnY + 28);
    }
    while (drawnY > ty)
    {
        drawnY--;
        drawRow(drawnY);
    }
    VDP_setHorizontalScroll(BG_B, -camX);
    VDP_setVerticalScroll(BG_B, camY);
}

static void setHutTiles(const Hut *h, u16 first)
{
    for (u16 i = 0; i < 4; i++)
    {
        const u16 mx = h->x + (i & 1), my = h->y + (i >> 1);
        map[my * MAP_W + mx] = first + i;
        for (u16 c = 0; c < 4; c++)
        {
            const s16 tx = mx * 2 + (c & 1), ty = my * 2 + (c >> 1);
            if (tx >= drawnX && tx < drawnX + 41 && ty >= drawnY && ty < drawnY + 29) drawCell(tx, ty);
        }
    }
}

// ------------------------------------------------------------------ helpers
static s16 absolute(s16 v)
{
    return v < 0 ? -v : v;
}

static u16 dirTowards(s16 dx, s16 dy)
{
    if (absolute(dx) > absolute(dy) * 2) return dx > 0 ? 2 : 6;
    if (absolute(dy) > absolute(dx) * 2) return dy > 0 ? 4 : 0;
    if (dx > 0) return dy > 0 ? 3 : 1;
    return dy > 0 ? 5 : 7;
}

static Unit *leader(void)
{
    for (u16 i = 0; i < SQUAD_SIZE; i++)
        if (squad[i].alive) return &squad[i];
    return NULL;
}

static u16 menLeft(void)
{
    u16 n = 0;
    for (u16 i = 0; i < SQUAD_SIZE; i++) n += squad[i].alive;
    return n;
}

static u16 foesLeft(void)
{
    u16 n = 0;
    for (u16 i = 0; i < MAX_FOES; i++) n += foes[i].alive;
    return n;
}

static u16 hutsLeft(void)
{
    u16 n = 0;
    for (u16 i = 0; i < MAX_HUTS; i++) n += huts[i].alive;
    return n;
}

static void resetTrail(s16 x, s16 y)
{
    for (u16 i = 0; i < TRAIL_LEN; i++)
    {
        trailX[i] = x;
        trailY[i] = y;
    }
}

static void killSoldier(Unit *u)
{
    const bool wasLeader = (u == leader());
    u->alive = FALSE;
    u->down = 90;
    soundBoom();
    if (wasLeader)
    {
        Unit *next = leader();
        if (next) resetTrail(next->x, next->y);
    }
}

static void killFoe(Unit *f)
{
    f->alive = FALSE;
    f->down = 60;
    score += 100;
}

// ------------------------------------------------------------------ spawning
static void spawnFoe(s16 px, s16 py)
{
    for (u16 i = 0; i < MAX_FOES; i++)
    {
        Unit *f = &foes[i];
        if (f->alive || f->down) continue;
        f->x = SUB(px);
        f->y = SUB(py);
        f->alive = TRUE;
        f->dir = 6;
        f->timer = 0;
        f->cooldown = 45 + (random() & 31);
        return;
    }
}

static void fireShot(Shot *pool, u16 count, const Unit *u, s16 speed, u16 life)
{
    for (u16 i = 0; i < count; i++)
    {
        Shot *s = &pool[i];
        if (s->life) continue;
        const bool diagonal = DIR_X[u->dir] && DIR_Y[u->dir];
        const s16 v = diagonal ? (speed * 11) >> 4 : speed;
        s->x = u->x + SUB(DIR_X[u->dir] * 6);
        s->y = u->y + SUB(DIR_Y[u->dir] * 6);
        s->vx = DIR_X[u->dir] * v;
        s->vy = DIR_Y[u->dir] * v;
        s->life = life;
        soundShot();
        return;
    }
}

static void throwNade(const Unit *u)
{
    if (!nadeStock) return;
    for (u16 i = 0; i < MAX_NADES; i++)
    {
        Shot *g = &nades[i];
        if (g->life) continue;
        g->x = u->x;
        g->y = u->y;
        g->vx = DIR_X[u->dir] * (DIR_Y[u->dir] ? 28 : 40);
        g->vy = DIR_Y[u->dir] * (DIR_X[u->dir] ? 28 : 40);
        g->life = 36; // covers about 90 pixels
        nadeStock--;
        return;
    }
}

static void explode(s16 x, s16 y)
{
    const s16 px = PIX(x), py = PIX(y);
    for (u16 i = 0; i < MAX_BOOMS; i++)
    {
        if (booms[i].life) continue;
        booms[i].x = x;
        booms[i].y = y;
        booms[i].life = 24;
        break;
    }
    soundBoom();

    for (u16 i = 0; i < MAX_FOES; i++)
        if (foes[i].alive && absolute(PIX(foes[i].x) - px) < 28 && absolute(PIX(foes[i].y) - py) < 28)
            killFoe(&foes[i]);

    for (u16 i = 0; i < SQUAD_SIZE; i++)
        if (squad[i].alive && !shield && absolute(PIX(squad[i].x) - px) < 20 && absolute(PIX(squad[i].y) - py) < 20)
            killSoldier(&squad[i]);

    for (u16 i = 0; i < MAX_HUTS; i++)
    {
        Hut *h = &huts[i];
        if (!h->alive) continue;
        if (absolute(h->x * 16 + 16 - px) < 34 && absolute(h->y * 16 + 16 - py) < 34)
        {
            h->alive = FALSE;
            setHutTiles(h, T_RUBBLE);
            score += 500;
        }
    }
}

// ------------------------------------------------------------------ updates
static void updateSquad(void)
{
    Unit *head = leader();
    if (!head) return;

    s16 dx = 0, dy = 0;
    if (pad & BUTTON_LEFT) dx = -1;
    if (pad & BUTTON_RIGHT) dx = 1;
    if (pad & BUTTON_UP) dy = -1;
    if (pad & BUTTON_DOWN) dy = 1;

    bool moving = FALSE;
    if (dx || dy)
    {
        // C keeps the aim locked, so the squad can walk backwards while firing.
        if (!(pad & BUTTON_C)) head->dir = dirTowards(dx, dy);
        s16 speed = (dx && dy) ? 14 : 20;
        if (tileAt(PIX(head->x) - 4, PIX(head->y)) == T_WATER) speed >>= 1;
        moving = moveUnit(head, dx * speed, dy * speed);
    }
    if (moving)
    {
        trailHead = (trailHead + 1) & (TRAIL_LEN - 1);
        trailX[trailHead] = head->x;
        trailY[trailHead] = head->y;
        head->anim++;
    }

    u16 rank = 0;
    for (u16 i = 0; i < SQUAD_SIZE; i++)
    {
        Unit *u = &squad[i];
        if (!u->alive) continue;
        if (u != head)
        {
            const u16 slot = (trailHead - rank * TRAIL_STEP) & (TRAIL_LEN - 1);
            const s16 mx = clamp(trailX[slot] - u->x, -24, 24);
            const s16 my = clamp(trailY[slot] - u->y, -24, 24);
            u->x += mx;
            u->y += my;
            if (mx || my) u->anim++;
            u->dir = head->dir;
        }
        if (u->timer) u->timer--;
        if (pad & BUTTON_A)
        {
            if (!u->timer)
            {
                fireShot(shots, MAX_SHOTS, u, SUB(4), 36);
                u->timer = 12;
            }
        }
        else u->timer = rank * 4; // stagger the volley
        rank++;
    }

    if (pressed & BUTTON_B) throwNade(head);

    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        Crate *c = &crates[i];
        if (!c->alive || nadeStock >= MAX_NADE_STOCK) continue;
        if (absolute(PIX(c->x - head->x)) < 11 && absolute(PIX(c->y - head->y)) < 11)
        {
            c->alive = FALSE;
            nadeStock = min(nadeStock + 4, MAX_NADE_STOCK);
            score += 50;
            soundPick();
        }
    }
}

static void updateFoes(void)
{
    const Unit *head = leader();
    const bool allOut = !hutsLeft();

    for (u16 i = 0; i < MAX_FOES; i++)
    {
        Unit *f = &foes[i];
        if (!f->alive) continue;
        const s16 sx = PIX(f->x) - camX, sy = PIX(f->y) - camY;
        const bool visible = sx > 4 && sx < SCREEN_W - 12 && sy > 4 && sy < SCREEN_H - 4;
        s16 dx = 0, dy = 0, dist = 0x7fff;
        if (head)
        {
            dx = PIX(head->x - f->x);
            dy = PIX(head->y - f->y);
            dist = max(absolute(dx), absolute(dy));
        }

        if (f->cooldown) f->cooldown--;

        bool walking = FALSE;
        if (head && visible && dist < 130)
        {
            f->dir = dirTowards(dx, dy);
            walking = dist > 64;
            if (!f->cooldown && !shield)
            {
                fireShot(foeShots, MAX_FOE_SHOTS, f, SUB(2), 70);
                f->cooldown = 70 - level * 10 + (random() & 63);
            }
        }
        else
        {
            // Never let a foe fire the instant it comes into view.
            if (f->cooldown < 30) f->cooldown = 30;
            if (f->timer) f->timer--;
            if (!f->timer)
            {
                f->timer = 40 + (random() & 63);
                if (allOut && head && (random() & 3)) f->dir = dirTowards(dx, dy);
                else f->dir = random() & 7;
            }
            walking = TRUE;
        }

        // Half speed: foes step on alternate frames.
        if (walking && ((stateTime + i) & 1))
        {
            if (moveUnit(f, DIR_X[f->dir] * 14, DIR_Y[f->dir] * 14)) f->anim++;
            else
            {
                f->dir = random() & 7;
                f->timer = 30;
            }
        }
    }

    if (!head) return;
    const u16 cap = 5 + level * 2;
    for (u16 i = 0; i < MAX_HUTS; i++)
    {
        Hut *h = &huts[i];
        if (!h->alive) continue;
        if (h->timer) h->timer--;
        const s16 hx = h->x * 16 - 8, hy = h->y * 16 + 16; // just below the hut on screen
        if (!h->timer && absolute(hx - PIX(head->x)) < 220 && absolute(hy - PIX(head->y)) < 180)
        {
            h->timer = 360 - level * 60 + (random() & 127);
            if (foesLeft() < cap && canStand(SUB(hx), SUB(hy))) spawnFoe(hx, hy);
        }
    }
}

static bool stepShot(Shot *s)
{
    s->life--;
    s->x += s->vx;
    s->y += s->vy;
    if (solidAt(PIX(s->x), PIX(s->y))) s->life = 0;
    return s->life != 0;
}

static bool hits(const Shot *s, const Unit *u, s16 rx, s16 ry)
{
    return absolute(PIX(s->x - u->x)) < rx && absolute(PIX(s->y - u->y)) < ry;
}

static void updateShots(void)
{
    for (u16 i = 0; i < MAX_SHOTS; i++)
    {
        Shot *s = &shots[i];
        if (!s->life || !stepShot(s)) continue;
        for (u16 j = 0; j < MAX_FOES; j++)
        {
            if (foes[j].alive && hits(s, &foes[j], 9, 8))
            {
                killFoe(&foes[j]);
                s->life = 0;
                break;
            }
        }
    }

    for (u16 i = 0; i < MAX_FOE_SHOTS; i++)
    {
        Shot *s = &foeShots[i];
        if (!s->life || !stepShot(s)) continue;
        for (u16 j = 0; j < SQUAD_SIZE; j++)
        {
            if (squad[j].alive && !shield && hits(s, &squad[j], 7, 5))
            {
                killSoldier(&squad[j]);
                s->life = 0;
                break;
            }
        }
    }

    for (u16 i = 0; i < MAX_NADES; i++)
    {
        Shot *g = &nades[i];
        if (!g->life) continue;
        g->x += g->vx;
        g->y += g->vy;
        if (!--g->life) explode(g->x, g->y);
    }

    for (u16 i = 0; i < MAX_BOOMS; i++)
        if (booms[i].life) booms[i].life--;
}

// Never leave the player unable to finish: huts can only fall to grenades.
static void restockCrates(void)
{
    if (nadeStock || !hutsLeft()) return;
    for (u16 i = 0; i < MAX_NADES; i++)
        if (nades[i].life) return;
    for (u16 i = 0; i < MAX_CRATES; i++)
        if (crates[i].alive) return;
    crates[0].alive = TRUE;
}

// ------------------------------------------------------------------ drawing
static void updateCamera(void)
{
    const Unit *head = leader();
    if (!head) return;
    const s16 tx = clamp(PIX(head->x) - SCREEN_W / 2, 0, MAP_W * 16 - SCREEN_W);
    const s16 ty = clamp(PIX(head->y) - SCREEN_H / 2, 0, MAP_H * 16 - SCREEN_H);
    camX += clamp(tx - camX, -4, 4);
    camY += clamp(ty - camY, -4, 4);
}

static void place(Sprite *spr, s16 x, s16 y, s16 half)
{
    const s16 sx = PIX(x) - camX - half, sy = PIX(y) - camY - half;
    if (sx > -half * 2 && sx < SCREEN_W && sy > -half * 2 && sy < SCREEN_H)
    {
        SPR_setPosition(spr, sx, sy);
        SPR_setVisibility(spr, VISIBLE);
    }
    else SPR_setVisibility(spr, HIDDEN);
}

static void drawUnit(Unit *u, bool blink)
{
    if (!u->alive && !u->down)
    {
        SPR_setVisibility(u->spr, HIDDEN);
        return;
    }
    if (!u->alive)
    {
        u->down--;
        SPR_setAnimAndFrame(u->spr, 4, 0);
    }
    else
    {
        // Sheet rows by hardware facing: 0 west, 1 east, 2 shown facing right, 3 shown facing left.
        static const u8 ROW[8] = { 3, 3, 1, 2, 2, 2, 0, 3 };
        SPR_setAnimAndFrame(u->spr, ROW[u->dir], (u->anim >> 3) & 1);
    }
    place(u->spr, u->x, u->y, 8);
    if (blink) SPR_setVisibility(u->spr, HIDDEN);
    SPR_setDepth(u->spr, PIX(u->x)); // screen-lower = hardware-lower x
}

static void drawSprites(void)
{
    const bool blink = shield && (shield & 4);
    for (u16 i = 0; i < SQUAD_SIZE; i++) drawUnit(&squad[i], blink && squad[i].alive);
    for (u16 i = 0; i < MAX_FOES; i++) drawUnit(&foes[i], FALSE);

    for (u16 i = 0; i < MAX_SHOTS + MAX_FOE_SHOTS; i++)
    {
        Shot *s = i < MAX_SHOTS ? &shots[i] : &foeShots[i - MAX_SHOTS];
        if (s->life) place(s->spr, s->x, s->y, 4);
        else SPR_setVisibility(s->spr, HIDDEN);
    }
    for (u16 i = 0; i < MAX_NADES; i++)
    {
        Shot *g = &nades[i];
        if (!g->life)
        {
            SPR_setVisibility(g->spr, HIDDEN);
            continue;
        }
        const s16 height = (g->life * (36 - g->life)) >> 4; // fake arc
        SPR_setAnimAndFrame(g->spr, 0, height > 10);
        place(g->spr, g->x + SUB(height), g->y, 4); // screen up = hardware east
    }
    for (u16 i = 0; i < MAX_BOOMS; i++)
    {
        Shot *b = &booms[i];
        if (!b->life)
        {
            SPR_setVisibility(b->spr, HIDDEN);
            continue;
        }
        SPR_setAnimAndFrame(b->spr, 0, min(3, (24 - b->life) / 6));
        place(b->spr, b->x, b->y, 16);
    }
    for (u16 i = 0; i < MAX_CRATES; i++)
    {
        if (crates[i].alive) place(crates[i].spr, crates[i].x, crates[i].y, 8);
        else SPR_setVisibility(crates[i].spr, HIDDEN);
    }
}

#define HINT_ROW 37
#define PROMPT_ROW 32

static void centred(const char *text, u16 row)
{
    putText(BG_A, text, (TXT_COLS - strlen(text)) / 2, row);
}

static void clearHud(void)
{
    clearTextRow(WINDOW, 0);
    clearTextRow(WINDOW, 1);
    memset(hudCache, 0xff, sizeof(hudCache));
}

static void drawHud(void)
{
    const u16 now[5] = { menLeft(), nadeStock, hutsLeft(), foesLeft(), (u16)(score / 10) };
    bool changed = FALSE;
    for (u16 i = 0; i < 5; i++) changed |= (now[i] != hudCache[i]);
    if (!changed) return;
    memcpy(hudCache, now, sizeof(now));
    char line[32];
    sprintf(line, "MEN %u  BOMB %02u  HUT %u", now[0], now[1], now[2]);
    clearTextRow(WINDOW, 0);
    putText(WINDOW, line, 1, 0);
    sprintf(line, "FOE %02u  SCORE %06lu", now[3], score);
    clearTextRow(WINDOW, 1);
    putText(WINDOW, line, 1, 1);
}

static void loadLevel(u16 n);

// ------------------------------------------------------------------ guidance
static void hint(const char *text)
{
    clearTextRow(BG_A, HINT_ROW);
    centred(text, HINT_ROW);
    hintTime = 300;
}

// An arrow shows where the nearest hut is; once all huts are gone, the nearest foe.
static void guide(void)
{
    const Unit *head = leader();
    if (hintTime && !--hintTime) clearTextRow(BG_A, HINT_ROW);
    if (hintHuts && !hutsLeft()) hint("HUTS DOWN! CLEAR THE FOES");
    hintHuts = hutsLeft();

    s16 bestX = 0, bestY = 0, best = 0x7fff;
    if (head)
    {
        for (u16 i = 0; i < MAX_HUTS; i++)
        {
            if (!huts[i].alive) continue;
            const s16 x = huts[i].x * 16 + 16, y = huts[i].y * 16 + 16;
            const s16 d = absolute(x - PIX(head->x)) + absolute(y - PIX(head->y));
            if (d < best) best = d, bestX = x, bestY = y;
        }
        if (best == 0x7fff)
            for (u16 i = 0; i < MAX_FOES; i++)
            {
                if (!foes[i].alive) continue;
                const s16 x = PIX(foes[i].x), y = PIX(foes[i].y);
                const s16 d = absolute(x - PIX(head->x)) + absolute(y - PIX(head->y));
                if (d < best) best = d, bestX = x, bestY = y;
            }
    }
    if (best == 0x7fff)
    {
        SPR_setVisibility(sprArrow, HIDDEN);
        return;
    }
    const s16 sx = bestX - camX, sy = bestY - camY;
    const bool onScreen = sx > 8 && sx < SCREEN_W - 40 && sy > 8 && sy < SCREEN_H - 8;
    if (onScreen)
    {
        // Bobbing just above the target on screen (hardware east), pointing at it.
        SPR_setAnimAndFrame(sprArrow, 0, 6);
        SPR_setPosition(sprArrow, sx + 20 - ((stateTime >> 3) & 3), sy - 8);
    }
    else
    {
        SPR_setAnimAndFrame(sprArrow, 0, dirTowards(bestX - PIX(head->x), bestY - PIX(head->y)));
        SPR_setPosition(sprArrow, clamp(sx - 8, 6, SCREEN_W - 38), clamp(sy - 8, 6, SCREEN_H - 22));
    }
    SPR_setVisibility(sprArrow, VISIBLE);
}

// ------------------------------------------------------------------ duel
// One soldier each on a single screen: squad[0] is player 1, foes[0] player 2.
static void duelStatus(void)
{
    char line[32];
    sprintf(line, "BLUE %u  BOMB %u", duelScore[0], duelNades[0]);
    clearTextRow(WINDOW, 0);
    putText(WINDOW, line, 2, 0);
    sprintf(line, "RED %u  BOMB %u", duelScore[1], duelNades[1]);
    clearTextRow(WINDOW, 1);
    putText(WINDOW, line, 2, 1);
}

static void duelRound(void)
{
    Unit *a = &squad[0], *b = &foes[0];
    a->x = SUB(camX + 40);
    a->y = SUB(camY + 120);
    a->dir = 2;
    b->x = SUB(camX + 280);
    b->y = SUB(camY + 120);
    b->dir = 6;
    a->alive = b->alive = TRUE;
    a->down = b->down = 0;
    a->timer = b->timer = 0;
    for (u16 i = 0; i < MAX_SHOTS; i++) shots[i].life = 0;
    for (u16 i = 0; i < MAX_FOE_SHOTS; i++) foeShots[i].life = 0;
    for (u16 i = 0; i < MAX_NADES; i++) nades[i].life = 0;
    duelNades[0] = duelNades[1] = 3;
    duelPause = 0;
    duelRestock = 0;
    shield = 60;
    duelStatus();
}

static void duelStart(void)
{
    loadLevel(0);
    for (u16 i = 0; i < SQUAD_SIZE; i++) squad[i].alive = FALSE;
    for (u16 i = 0; i < MAX_FOES; i++) foes[i].alive = foes[i].down = 0;
    for (u16 i = 0; i < MAX_HUTS; i++) huts[i].alive = FALSE;
    for (u16 i = 0; i < MAX_CRATES; i++) crates[i].alive = FALSE;
    duelScore[0] = duelScore[1] = 0;
    // The arena is the open ground around the starting point.
    camX = 8;
    camY = (MAP_H * 16 - SCREEN_H) / 2;
    drawScreen();
    scrollMap();
    clearHud();
    state = ST_DUEL;
    stateTime = 0;
    VDP_clearPlane(BG_A, TRUE);
    duelRound();
}

static void duelist(Unit *u, u16 index, u16 held, u16 hit)
{
    if (!u->alive) return;
    s16 dx = 0, dy = 0;
    if (held & BUTTON_LEFT) dx = -1;
    if (held & BUTTON_RIGHT) dx = 1;
    if (held & BUTTON_UP) dy = -1;
    if (held & BUTTON_DOWN) dy = 1;
    if (dx || dy)
    {
        if (!(held & BUTTON_C)) u->dir = dirTowards(dx, dy);
        const s16 speed = (dx && dy) ? 14 : 20;
        const s16 oldX = u->x, oldY = u->y;
        if (moveUnit(u, dx * speed, dy * speed)) u->anim++;
        // Nobody leaves the screen.
        const s16 sx = PIX(u->x) - camX, sy = PIX(u->y) - camY;
        if (sx < 10 || sx > SCREEN_W - 18) u->x = oldX;
        if (sy < 8 || sy > SCREEN_H - 10) u->y = oldY;
    }
    if (u->timer) u->timer--;
    if ((held & BUTTON_A) && !u->timer)
    {
        if (index) fireShot(foeShots, MAX_FOE_SHOTS, u, SUB(4), 70);
        else fireShot(shots, MAX_SHOTS, u, SUB(4), 70);
        u->timer = 16;
    }
    if ((hit & BUTTON_B) && duelNades[index] && !nades[index].life)
    {
        nadeStock = 1;
        // Each player owns one grenade slot.
        Shot *g = &nades[index];
        g->x = u->x;
        g->y = u->y;
        g->vx = DIR_X[u->dir] * (DIR_Y[u->dir] ? 28 : 40);
        g->vy = DIR_Y[u->dir] * (DIR_X[u->dir] ? 28 : 40);
        g->life = 36;
        duelNades[index]--;
        duelStatus();
    }
}

static void duelUpdate(void)
{
    if (shield) shield--;
    duelist(&squad[0], 0, pad, pressed);
    duelist(&foes[0], 1, pad2, pressed2);
    if (shield) // nobody can be hurt while protected
    {
        for (u16 i = 0; i < MAX_SHOTS; i++) shots[i].life = 0;
        for (u16 i = 0; i < MAX_FOE_SHOTS; i++) foeShots[i].life = 0;
    }
    updateShots();
    if (++duelRestock > 360)
    {
        duelRestock = 0;
        for (u16 i = 0; i < 2; i++)
            if (duelNades[i] < 3) duelNades[i]++;
        duelStatus();
    }
    if (!squad[0].alive || !foes[0].alive)
    {
        if (!duelPause) duelPause = 100;
        else if (!--duelPause)
        {
            if (!foes[0].alive && squad[0].alive) duelScore[0]++;
            if (!squad[0].alive && foes[0].alive) duelScore[1]++;
            duelStatus();
            if (duelScore[0] >= DUEL_WINS || duelScore[1] >= DUEL_WINS)
            {
                state = ST_DUELOVER;
                stateTime = 0;
                centred(duelScore[0] > duelScore[1] ? "BLUE WINS THE DUEL" : "RED WINS THE DUEL", 19);
            }
            else duelRound();
        }
    }
    drawSprites();
}

// ------------------------------------------------------------------ states
static Sprite *addSprite(const SpriteDefinition *def, u16 pal)
{
    Sprite *s = SPR_addSprite(def, -32, -32, TILE_ATTR(pal, TRUE, FALSE, FALSE));
    SPR_setVisibility(s, HIDDEN);
    return s;
}

static void loadLevel(u16 n)
{
    const Level *lv = &levels[n];
    memcpy(map, lv->map, sizeof(map));
    memset(squad, 0, sizeof(squad));
    memset(foes, 0, sizeof(foes));
    memset(shots, 0, sizeof(shots));
    memset(foeShots, 0, sizeof(foeShots));
    memset(nades, 0, sizeof(nades));
    memset(booms, 0, sizeof(booms));
    memset(huts, 0, sizeof(huts));
    memset(crates, 0, sizeof(crates));

    SPR_reset();
    for (u16 i = 0; i < SQUAD_SIZE; i++)
    {
        squad[i].spr = addSprite(&spr_squad, PAL1);
        squad[i].x = SUB(lv->startX * 16 + 8 - i * 10); // followers stand behind, on screen below
        squad[i].y = SUB(lv->startY * 16 + 8);
        squad[i].dir = 2;
        squad[i].alive = TRUE;
    }
    for (u16 i = 0; i < MAX_FOES; i++) foes[i].spr = addSprite(&spr_foe, PAL2);
    for (u16 i = 0; i < MAX_SHOTS; i++) shots[i].spr = addSprite(&spr_bullet, PAL3);
    for (u16 i = 0; i < MAX_FOE_SHOTS; i++) foeShots[i].spr = addSprite(&spr_bullet, PAL3);
    for (u16 i = 0; i < MAX_NADES; i++) nades[i].spr = addSprite(&spr_grenade, PAL3);
    for (u16 i = 0; i < MAX_BOOMS; i++) booms[i].spr = addSprite(&spr_boom, PAL3);
    for (u16 i = 0; i < MAX_CRATES; i++) crates[i].spr = addSprite(&spr_crate, PAL3);
    for (u16 i = 0; i < MAX_BOOMS; i++) SPR_setDepth(booms[i].spr, SPR_MIN_DEPTH);
    for (u16 i = 0; i < MAX_NADES; i++) SPR_setDepth(nades[i].spr, SPR_MIN_DEPTH);
    for (u16 i = 0; i < MAX_CRATES; i++) SPR_setDepth(crates[i].spr, 0);
    sprArrow = addSprite(&spr_arrow, PAL3);
    SPR_setDepth(sprArrow, SPR_MIN_DEPTH);

    for (u16 i = 0; i < lv->hutCount; i++)
    {
        huts[i].x = lv->huts[i * 2];
        huts[i].y = lv->huts[i * 2 + 1];
        huts[i].alive = TRUE;
        huts[i].timer = 200 + i * 60;
    }
    for (u16 i = 0; i < lv->foeCount; i++)
        spawnFoe(lv->foes[i * 2] * 16 + 6, lv->foes[i * 2 + 1] * 16 + 8);
    for (u16 i = 0; i < lv->crateCount; i++)
    {
        crates[i].x = SUB(lv->crates[i * 2] * 16 + 8);
        crates[i].y = SUB(lv->crates[i * 2 + 1] * 16 + 8);
        crates[i].alive = TRUE;
    }

    trailHead = 0;
    resetTrail(squad[0].x, squad[0].y);
    nadeStock = START_NADES;
    shield = 90;
    camX = clamp(PIX(squad[0].x) - SCREEN_W / 2, 0, MAP_W * 16 - SCREEN_W);
    camY = clamp(PIX(squad[0].y) - SCREEN_H / 2, 0, MAP_H * 16 - SCREEN_H);
    drawScreen();
    scrollMap();
}

static void enterState(State next)
{
    char line[40];
    state = next;
    stateTime = 0;
    VDP_clearPlane(BG_A, TRUE);

    switch (next)
    {
        case ST_TITLE:
            clearHud();
            loadLevel(0);
            SPR_reset();
            centred("T I N   S P A R R O W S", 8);
            centred("A SMALL SQUAD", 10);
            centred("A LONG HEDGE", 12);
            putText(BG_A, "D-PAD   MOVE", 7, 17);
            putText(BG_A, "A       FIRE", 7, 19);
            putText(BG_A, "B       GRENADE", 7, 21);
            putText(BG_A, "C       HOLD AIM", 7, 23);
            centred("START ON PAD 2: DUEL", 27);
            break;
        case ST_BRIEF:
            clearHud();
            loadLevel(level);
            sprintf(line, "MISSION %u", level + 1);
            centred(line, 8);
            centred(levels[level].name, 10);
            centred("BLOW UP EVERY HUT WITH B", 16);
            centred("LEAVE NO FOE STANDING", 18);
            break;
        case ST_PLAY:
            memset(hudCache, 0xff, sizeof(hudCache));
            hintHuts = hutsLeft();
            hint("FOLLOW THE ARROW  B = BOMB");
            break;
        case ST_PAUSE:
            centred("PAUSE", 19);
            break;
        case ST_CLEAR:
            score += menLeft() * 300;
            centred("MISSION CLEAR", 17);
            sprintf(line, "SCORE %06lu", score);
            centred(line, 20);
            break;
        case ST_FAILED:
            centred("THE SQUAD IS DOWN", 17);
            sprintf(line, "TRIES LEFT %u", tries);
            centred(line, 20);
            break;
        case ST_OVER:
            centred("GAME OVER", 17);
            sprintf(line, "SCORE %06lu", score);
            centred(line, 20);
            break;
        case ST_DUEL:
        case ST_DUELOVER:
            break;
        case ST_WON:
            centred("EVERY HEDGE IS QUIET", 15);
            centred("YOU WIN", 17);
            sprintf(line, "SCORE %06lu", score);
            centred(line, 20);
            break;
    }
}

static void newGame(void)
{
    level = 0;
    score = 0;
    tries = TRIES;
    enterState(ST_BRIEF);
}

static void play(void)
{
    if (shield) shield--;
    updateSquad();
    updateFoes();
    updateShots();
    restockCrates();
    updateCamera();
    drawSprites();
    drawHud();
    guide();
}

static void tick(void)
{
    stateTime++;
    switch (state)
    {
        case ST_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", PROMPT_ROW);
            else if ((stateTime & 31) == 21) clearTextRow(BG_A, PROMPT_ROW);
            if (pressed & BUTTON_START)
            {
                setRandomSeed(stateTime);
                newGame();
            }
            else if (pressed2 & BUTTON_START)
            {
                setRandomSeed(stateTime);
                duelStart();
            }
            break;
        case ST_BRIEF:
            drawSprites();
            if (stateTime > 150 || (stateTime > 20 && (pressed & BUTTON_START))) enterState(ST_PLAY);
            break;
        case ST_PLAY:
            if (pressed & BUTTON_START)
            {
                enterState(ST_PAUSE);
                break;
            }
            play();
            // Leave a short pause so the last explosion can be seen.
            if (!menLeft())
            {
                if (stateTime < 0x8000) stateTime = 0x8000;
                if (stateTime > 0x8000 + 80)
                {
                    tries--;
                    enterState(tries ? ST_FAILED : ST_OVER);
                }
            }
            else if (!hutsLeft() && !foesLeft())
            {
                if (stateTime < 0x8000) stateTime = 0x8000;
                if (stateTime > 0x8000 + 80) enterState(ST_CLEAR);
            }
            break;
        case ST_PAUSE:
            if (pressed & BUTTON_START) enterState(ST_PLAY);
            break;
        case ST_CLEAR:
            if (stateTime > 200)
            {
                if (++level < LEVEL_COUNT) enterState(ST_BRIEF);
                else enterState(ST_WON);
            }
            break;
        case ST_FAILED:
            if (stateTime > 180) enterState(ST_BRIEF);
            break;
        case ST_DUEL:
            duelUpdate();
            break;
        case ST_DUELOVER:
            if (stateTime > 360 || (stateTime > 90 && ((pressed | pressed2) & BUTTON_START))) enterState(ST_TITLE);
            break;
        case ST_OVER:
        case ST_WON:
            if (stateTime > 360 || (stateTime > 90 && (pressed & BUTTON_START))) enterState(ST_TITLE);
            break;
    }
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setWindowHPos(TRUE, 19); // hardware columns 38-39 = the two top rows of the upright screen
    VDP_setTextPlane(BG_A);

    PAL_setPalette(PAL0, terrain_pal.data, CPU);
    PAL_setPalette(PAL1, spr_squad.palette->data, CPU);
    PAL_setPalette(PAL2, spr_foe.palette->data, CPU);
    PAL_setPalette(PAL3, spr_bullet.palette->data, CPU);
    VDP_loadTileData(terrain_tiles.tiles, TILE_BASE, terrain_tiles.numTile, CPU);

    loadRotatedFont();
    SPR_init();
    PSG_reset();
    enterState(ST_TITLE);

    u16 previous = 0, previous2 = 0;
    while (TRUE)
    {
        pad = rotatePad(JOY_readJoypad(JOY_1));
        pressed = pad & ~previous;
        previous = pad;
        pad2 = rotatePad(JOY_readJoypad(JOY_2));
        pressed2 = pad2 & ~previous2;
        previous2 = pad2;

        tick();
        soundUpdate();
        SPR_update();
        SYS_doVBlankProcess();
        scrollMap();
    }
    return 0;
}
