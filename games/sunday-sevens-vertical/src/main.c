// Sunday Sevens V - the vertical-screen version of Sunday Sevens.
// The game logic is unchanged and works on the upright pitch (goals top and bottom, a screen of
// 224x320). MAME shows the Mega Drive picture rotated left (-rol), so everything is drawn rotated
// 90 degrees clockwise in hardware space: art is pre-rotated by tools/make_assets.py, sprite and
// scroll positions go through hw() below, and text uses a rotated font laid out on a grid of
// 28 columns x 40 rows. The pad is NOT rotated: up is up on the screen.
#include <genesis.h>

#include "resources.h"

#define SIDE 7
#define PLAYERS (SIDE * 2)
#define SUB(v) ((s32)(v) << 8) // positions are stored in 1/256 pixel
#define PIX(v) ((s16)((v) >> 8))

// the pitch inside the 512x512 plane, as drawn by tools/make_assets.py
#define LEFT 72
#define RIGHT 440
#define TOP 48
#define BOTTOM 464
#define MID_X 256
#define MID_Y 256
#define GOAL_HALF 36

#define RUN 384       // 1.5 pixels a frame
#define RUN_BALL 340  // a little slower with the ball
#define SLIDE 640
#define HALF_SECONDS 120

typedef enum { ST_TITLE, ST_SET, ST_PLAY, ST_PAUSE, ST_GOAL, ST_HALF, ST_FULL } State;
typedef enum { P_RUN, P_KICK, P_SLIDE, P_DOWN } Pose;

typedef struct
{
    s32 x, y;
    s16 vx, vy;
    u8 team, role, dir, anim;
    u8 pose, timer, touch, think;
    Sprite *spr;
} Player;

typedef struct
{
    s32 x, y, z;
    s16 vx, vy, vz;
    u8 spin;
} Ball;

typedef struct
{
    const char *name, *colours; // name: 9 characters at most, to fit the score line
    u16 shirt, shade, stripe, shorts, socks;
    u8 family; // kits of the same family look alike on the pitch
} Team;

enum { F_BLUE, F_BLUEBLACK, F_DARK, F_GREEN, F_RED, F_REDBLACK, F_REDBLUE, F_VIOLET, F_WHITE, F_YELLOW };

// Italian cities in their traditional colours (no club names or badges), then four invented clubs.
static const Team TEAMS[] = {
    { "BERGAMO", "BLACK AND BLUE", 0x0A20, 0x0610, 0x0222, 0x0222, 0x0222, F_BLUEBLACK },
    { "BOLOGNA", "RED AND BLUE", 0x000A, 0x0006, 0x0820, 0x0EEE, 0x0820, F_REDBLUE },
    { "CAGLIARI", "RED AND BLUE", 0x000A, 0x0006, 0x0820, 0x0820, 0x0EEE, F_REDBLUE },
    { "COMO", "ROYAL BLUE", 0x0C40, 0x0820, 0x0C40, 0x0EEE, 0x0EEE, F_BLUE },
    { "FIRENZE", "VIOLET", 0x0A28, 0x0616, 0x0A28, 0x0A28, 0x0A28, F_VIOLET },
    { "FROSINONE", "YELLOW AND BLUE", 0x00CE, 0x008A, 0x00CE, 0x0C40, 0x00CE, F_YELLOW },
    { "GENOVA", "RED AND BLUE", 0x000A, 0x0006, 0x0820, 0x0820, 0x0820, F_REDBLUE },
    { "LECCE", "YELLOW AND RED", 0x00CE, 0x008A, 0x000C, 0x000C, 0x00CE, F_YELLOW },
    { "MILANO RN", "RED AND BLACK", 0x000C, 0x0008, 0x0222, 0x0EEE, 0x0222, F_REDBLACK },
    { "MILANO NA", "BLACK AND BLUE", 0x0E60, 0x0A40, 0x0222, 0x0222, 0x0222, F_BLUEBLACK },
    { "MONZA", "RED AND WHITE", 0x002E, 0x000A, 0x002E, 0x0EEE, 0x002E, F_RED },
    { "NAPOLI", "SKY BLUE", 0x0EA2, 0x0A62, 0x0EA2, 0x0EEE, 0x0EEE, F_BLUE },
    { "PARMA", "WHITE AND BLACK", 0x0EEE, 0x0AAA, 0x0EEE, 0x0222, 0x0EEE, F_WHITE },
    { "ROMA GR", "YELLOW AND DARK RED", 0x0208, 0x0204, 0x0208, 0x0EEE, 0x008E, F_RED },
    { "ROMA BC", "WHITE AND PALE BLUE", 0x0EC8, 0x0A86, 0x0EC8, 0x0EEE, 0x0EEE, F_BLUE },
    { "SASSUOLO", "GREEN AND BLACK", 0x0282, 0x0151, 0x0222, 0x0222, 0x0222, F_GREEN },
    { "TORINO BN", "WHITE AND BLACK", 0x0EEE, 0x0AAA, 0x0222, 0x0EEE, 0x0EEE, F_WHITE },
    { "TORINO GR", "MAROON", 0x0224, 0x0112, 0x0224, 0x0EEE, 0x0222, F_RED },
    { "UDINE", "WHITE AND BLACK", 0x0EEE, 0x0AAA, 0x0222, 0x0222, 0x0EEE, F_WHITE },
    { "VENEZIA", "BLACK ORANGE GREEN", 0x0222, 0x0000, 0x006E, 0x0222, 0x0282, F_DARK },
    { "REDBRICK", "INVENTED CLUB", 0x000C, 0x0008, 0x000C, 0x0EEE, 0x000C, F_RED },
    { "BLUEHERON", "INVENTED CLUB", 0x0C40, 0x0820, 0x0C40, 0x0EEE, 0x0C40, F_BLUE },
    { "GREENGAGE", "INVENTED CLUB", 0x0EEE, 0x0AAA, 0x0EEE, 0x0262, 0x0EEE, F_WHITE },
    { "NIGHTOWLS", "INVENTED CLUB", 0x0444, 0x0222, 0x0444, 0x0222, 0x0A4A, F_DARK },
};
#define TEAM_COUNT (sizeof(TEAMS) / sizeof(TEAMS[0]))

// worn by the second side when both kits look alike
static const Team CHANGE_WHITE = { "", "", 0x0EEE, 0x0AAA, 0x0EEE, 0x0EEE, 0x0EEE, F_WHITE };
static const Team CHANGE_DARK = { "", "", 0x0620, 0x0410, 0x0620, 0x0620, 0x0620, F_DARK };

// Eight directions, clockwise from north.
static const s16 DIR_X[8] = { 0, 181, 256, 181, 0, -181, -256, -181 };
static const s16 DIR_Y[8] = { -256, -181, 0, 181, 256, 181, 0, -181 };

// places for a team that attacks upwards: offsets from the centre
static const s16 HOME_X[SIDE] = { 0, -90, 90, -130, 0, 130, 0 };
static const s16 HOME_Y[SIDE] = { 200, 120, 120, 30, 50, 30, -60 };

static State gameState;
static u16 stateTime;
static Player men[PLAYERS];
static Ball ball;
static Sprite *sprBall, *sprShadow, *sprMark[2];
static u16 pad[2], pressed[2];
static u8 humans;       // 0 = demonstration, 1 or 2
static u8 pick[2] = { 8, 11 };
static u8 score[2];
static u8 half;
static u16 clockSec, clockFrames;
static s16 camX, camY;
static s32 aimX, aimY, viewX, viewY; // camera target and position, in 1/256 pixel
static s16 controlled[2];
static u8 charge[2];
static s8 lastTouch;    // team that last touched the ball
static s16 holder;       // goalkeeper holding the ball, or -1
static u16 holdTime;
static s16 dribbler = -1; // last player to nudge the ball on the run
static u8 dribbleDir;
static u16 setPiece;      // frames the other side still waits at a kick-off or restart
static u8 restartTeam;
static s16 restartX, restartY;
static s8 bendOwner;    // team that may still bend the ball
static u8 bendTime;
static u16 sfxKick, sfxWhistle, sfxGoal;

// ------------------------------------------------------------------ rotated screen
#define VIEW_W 224 // the upright screen
#define VIEW_H 320
#define TXT_COLS 28
#define TXT_ROWS 40

// Sprite of size x size at upright screen position (sx, sy), top-left corner.
static void placeSpr(Sprite *spr, s16 sx, s16 sy, s16 size)
{
    SPR_setPosition(spr, VIEW_H - sy - size, sx);
}

static void loadRotatedFont(void)
{
    const TileSet *font = &font_default;
    TileSet *unpacked = NULL;
    u16 t, x, y;
    u16 n;
    u32 *out;
    if (font->compression != COMPRESSION_NONE)
    {
        unpacked = unpackTileSet(font, NULL);
        font = unpacked;
    }
    n = font->numTile;
    out = MEM_alloc(n * 32);
    for (t = 0; t < n; t++)
    {
        const u8 *src = (const u8 *)font->tiles + t * 32;
        u8 *dst = (u8 *)out + t * 32;
        for (y = 0; y < 8; y++)
            for (x = 0; x < 8; x++)
            {
                const u8 b = src[y * 4 + (x >> 1)];
                const u8 px = (x & 1) ? (b & 15) : (b >> 4);
                const u16 nx = 7 - y, ny = x; // clockwise
                u8 *d = &dst[ny * 4 + (nx >> 1)];
                if (nx & 1) *d = (*d & 0xF0) | px;
                else *d = (*d & 0x0F) | (px << 4);
            }
    }
    VDP_loadTileData(out, TILE_FONT_INDEX, n, CPU);
    MEM_free(out);
    if (unpacked) MEM_free(unpacked);
}

// Upright character (col, row) is hardware tile (39 - row, col).
static void putText(const char *text, u16 col, u16 row)
{
    u16 i;
    for (i = 0; text[i] && col + i < TXT_COLS; i++)
    {
        const u16 c = (u8)text[i];
        if (c < 32 || c > 127) continue;
        VDP_setTileMapXY(WINDOW, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, TILE_FONT_INDEX + (c - 32)), 39 - row, col + i);
    }
}

// ------------------------------------------------------------------ sound
static void soundUpdate(void)
{
    if (sfxKick)
    {
        sfxKick--;
        PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK4);
        PSG_setEnvelope(3, sfxKick ? 12 - sfxKick : 15);
    }
    if (sfxWhistle)
    {
        sfxWhistle--;
        PSG_setFrequency(0, (sfxWhistle & 2) ? 2300 : 2000);
        PSG_setEnvelope(0, sfxWhistle ? 6 : 15);
    }
    if (sfxGoal)
    {
        sfxGoal--;
        PSG_setFrequency(1, 330 + ((96 - sfxGoal) >> 4) * 110);
        PSG_setEnvelope(1, sfxGoal ? 5 : 15);
    }
}

// ------------------------------------------------------------------ helpers
static s16 length(s16 dx, s16 dy)
{
    s16 a = abs(dx), b = abs(dy);
    return a > b ? a + (b >> 1) - (b >> 3) : b + (a >> 1) - (a >> 3);
}

static u8 facing(s16 dx, s16 dy)
{
    s16 a = abs(dx), b = abs(dy);
    if (a > b * 2) return dx > 0 ? 2 : 6;
    if (b > a * 2) return dy > 0 ? 4 : 0;
    if (dx > 0) return dy > 0 ? 3 : 1;
    return dy > 0 ? 5 : 7;
}

static s8 padDir(u16 joy)
{
    s16 dx = (joy & BUTTON_RIGHT) ? 1 : (joy & BUTTON_LEFT) ? -1 : 0;
    s16 dy = (joy & BUTTON_DOWN) ? 1 : (joy & BUTTON_UP) ? -1 : 0;
    if (!dx && !dy) return -1;
    return facing(dx, dy);
}

// +1 if the team attacks upwards (towards TOP), -1 if downwards; ends change at half time
static s16 attack(u8 team)
{
    return ((team ^ half) & 1) ? -1 : 1;
}

static s16 ballDist(const Player *p)
{
    return length(PIX(ball.x - p->x), PIX(ball.y - p->y));
}

static void say(const char *text, u16 row)
{
    putText(text, (TXT_COLS - strlen(text)) >> 1, row);
}

// ------------------------------------------------------------------ ball
static void kickBall(s16 dx, s16 dy, s16 speed, s16 lift, u8 team)
{
    s16 len = length(dx, dy);
    if (!len) { dy = -1; len = 1; }
    ball.vx = (s32)dx * speed / len;
    ball.vy = (s32)dy * speed / len;
    ball.vz = lift;
    lastTouch = team;
    holder = -1;
    sfxKick = 8;
    dribbler = -1;
    bendOwner = team;
    bendTime = 24;
    setPiece = 0;
}

// a pass goes to the team mate best placed in front of the kicker
static void pass(Player *p, s16 lift)
{
    s16 best = 32000;
    s16 tx = DIR_X[p->dir], ty = DIR_Y[p->dir];
    u16 i;
    for (i = 0; i < PLAYERS; i++)
    {
        Player *m = &men[i];
        s16 dx, dy, d;
        s32 ahead;
        if (m == p || m->team != p->team) continue;
        dx = PIX(m->x - p->x);
        dy = PIX(m->y - p->y);
        d = length(dx, dy);
        if (d < 24 || d > 220) continue;
        ahead = ((s32)dx * DIR_X[p->dir] + (s32)dy * DIR_Y[p->dir]) / d; // -256..256
        if (ahead < 180) continue;
        if (d + (256 - ahead) < best)
        {
            best = d + (256 - ahead);
            tx = dx + (m->vx >> 4);
            ty = dy + (m->vy >> 4);
        }
    }
    s16 reach = best < 32000 ? length(tx, ty) : 110;
    kickBall(tx, ty, min(1400, 420 + reach * 5), lift, p->team);
    p->pose = P_KICK;
    p->timer = 12;
    p->touch = 20;
}

static void shoot(Player *p, s16 dx, s16 dy, u8 power)
{
    kickBall(dx, dy, 900 + power * 28, 120 + power * 12, p->team);
    p->pose = P_KICK;
    p->timer = 14;
    p->touch = 20;
}

static void ballPhysics(void)
{
    if (holder >= 0)
    {
        Player *k = &men[holder];
        ball.x = k->x;
        ball.y = k->y + SUB(2);
        ball.z = SUB(6);
        ball.vx = ball.vy = ball.vz = 0;
        return;
    }
    // the kicker can bend the ball for a moment with the joystick
    if (bendTime)
    {
        bendTime--;
        if (bendOwner < humans)
        {
            s8 d = padDir(pad[bendOwner]);
            if (d >= 0)
            {
                s32 side = (s32)ball.vx * DIR_Y[d] - (s32)ball.vy * DIR_X[d];
                if (side > 0) { ball.vx -= ball.vy >> 6; ball.vy += ball.vx >> 6; }
                else if (side < 0) { ball.vx += ball.vy >> 6; ball.vy -= ball.vx >> 6; }
            }
        }
    }
    ball.x += ball.vx;
    ball.y += ball.vy;
    ball.z += ball.vz;
    ball.vz -= 22;
    if (ball.z <= 0)
    {
        ball.z = 0;
        if (ball.vz < -120) ball.vz = -(ball.vz >> 1);
        else ball.vz = 0;
        // grass slows a rolling ball
        ball.vx -= ball.vx / 40;
        ball.vy -= ball.vy / 40;
        if (abs(ball.vx) < 40) ball.vx = 0;
        if (abs(ball.vy) < 40) ball.vy = 0;
    }
    else
    {
        ball.vx -= ball.vx / 160;
        ball.vy -= ball.vy / 160;
    }
    if (ball.vx || ball.vy) ball.spin++;
}

// ------------------------------------------------------------------ players
static void run(Player *p, s8 dir, s16 speed)
{
    if (dir < 0)
    {
        p->vx = p->vy = 0;
        return;
    }
    p->dir = dir;
    p->vx = (s32)DIR_X[dir] * speed >> 8;
    p->vy = (s32)DIR_Y[dir] * speed >> 8;
}

static void runTo(Player *p, s16 x, s16 y, s16 speed)
{
    s16 dx = x - PIX(p->x), dy = y - PIX(p->y);
    run(p, length(dx, dy) < 5 ? -1 : facing(dx, dy), speed);
}

static void slide(Player *p)
{
    p->pose = P_SLIDE;
    p->timer = 20;
    p->vx = (s32)DIR_X[p->dir] * SLIDE >> 8;
    p->vy = (s32)DIR_Y[p->dir] * SLIDE >> 8;
}

static void human(Player *p, u8 side)
{
    s8 d = padDir(pad[side]);
    s16 near = ballDist(p);
    u8 close = near < 14 && ball.z < SUB(12);
    // chase the ball while a kick is being wound up
    run(p, d, close ? RUN_BALL : RUN);
    if ((pressed[side] & BUTTON_B) && close)
    {
        pass(p, 520); // high ball
        charge[side] = 0;
        return;
    }
    if (pressed[side] & BUTTON_A)
    {
        if (near < 22) charge[side] = 1;
        else slide(p);
    }
    else if (charge[side])
    {
        if ((pad[side] & BUTTON_A) && charge[side] < 24) charge[side]++;
        else
        {
            if (close)
            {
                if (charge[side] < 10) pass(p, 0);
                else shoot(p, DIR_X[p->dir], DIR_Y[p->dir], charge[side]);
            }
            charge[side] = 0;
        }
        if (near > 30) charge[side] = 0;
    }
}

static s16 nearest(u8 team)
{
    s16 best = 32000;
    s16 found = -1;
    u16 i;
    for (i = team * SIDE + 1; i < (team + 1) * SIDE; i++)
    {
        s16 d = ballDist(&men[i]);
        if (men[i].pose == P_DOWN) d += 80;
        if (d < best) { best = d; found = i; }
    }
    return found;
}

static void keeper(Player *p, u16 index)
{
    s16 line = attack(p->team) > 0 ? BOTTOM - 8 : TOP + 8;
    s16 bx = PIX(ball.x), by = PIX(ball.y);
    s16 far = abs(by - line);
    if (holder == (s16)index)
    {
        run(p, -1, 0);
        p->dir = attack(p->team) > 0 ? 0 : 4;
        if (++holdTime > 50)
        {
            pass(p, 560);
            if (abs(ball.vy) < 300) ball.vy = -attack(p->team) * 700;
            ball.z = SUB(12); // thrown over the heads of anyone crowding him
        }
        return;
    }
    // come out for a slow ball close to goal, otherwise cover the line
    if (far < 60 && abs(bx - MID_X) < 80 && abs(ball.vx) + abs(ball.vy) < 300)
        runTo(p, bx, by, RUN);
    else
    {
        s16 x = bx, speed = 320;
        // dive towards the point where a shot will cross the line
        if (far < 180 && abs(ball.vy) > 300 && (s32)ball.vy * (line - by) > 0)
        {
            x = bx + (s32)ball.vx * (line - by) / ball.vy;
            speed = 500;
        }
        x = clamp(x, MID_X - GOAL_HALF + 6, MID_X + GOAL_HALF - 6);
        runTo(p, x, line, speed);
    }
    if (holder < 0 && p->touch == 0 && ballDist(p) < 15 && ball.z < SUB(20))
    {
        u16 pace = abs(ball.vx) + abs(ball.vy);
        // the harder the shot, the more often it gets through
        if (pace < 900 || (random() & 2047) > pace - 1000)
        {
            holder = index;
            holdTime = 0;
            lastTouch = p->team;
            sfxKick = 4;
        }
        else p->touch = 30;
    }
}

static void computer(Player *p, u16 index, u8 chaser)
{
    s16 way = attack(p->team);
    s16 x = PIX(p->x), y = PIX(p->y);
    if (p->think) p->think--;
    if (chaser)
    {
        s16 near = ballDist(p);
        if (near <= 9 && ball.z < SUB(12) && holder < 0)
        {
            s16 goalY = way > 0 ? TOP : BOTTOM;
            s16 toGoal = length(MID_X - x, goalY - y);
            u16 i;
            u8 pressedBy = 0;
            run(p, facing(MID_X - x, goalY - y), RUN_BALL - 24);
            if (p->think) return;
            for (i = 0; i < PLAYERS; i++)
                if (men[i].team != p->team && length(PIX(men[i].x - p->x), PIX(men[i].y - p->y)) < 30)
                    pressedBy = 1;
            if (toGoal < 120)
            {
                shoot(p, MID_X + (s16)(random() & 63) - 32 - x, goalY - y, 8 + (random() & 15));
                p->think = 30;
            }
            else if (pressedBy && (random() & 1))
            {
                pass(p, (random() & 3) ? 0 : 450);
                p->think = 40;
            }
            else p->think = 16;
        }
        else
        {
            s16 tx = PIX(ball.x) + (ball.vx >> 5);
            s16 ty = PIX(ball.y) + (ball.vy >> 5);
            if (near < 24) { tx = PIX(ball.x); ty = PIX(ball.y); }
            run(p, facing(tx - x, ty - y), RUN - 40);
            if (near > 18 && near < 34 && lastTouch != p->team && !p->think && (random() & 31) == 0)
            {
                p->dir = facing(PIX(ball.x) - x, PIX(ball.y) - y);
                slide(p);
                p->think = 90;
            }
        }
    }
    else
    {
        u16 role = p->role;
        s16 hx = MID_X + HOME_X[role] * way + ((PIX(ball.x) - MID_X) >> 2);
        s16 hy = MID_Y + HOME_Y[role] * way + ((PIX(ball.y) - MID_Y) >> 1);
        if (lastTouch == p->team) hy -= way * 36;
        runTo(p, clamp(hx, LEFT + 8, RIGHT - 8), clamp(hy, TOP + 24, BOTTOM - 24), RUN - 80);
        if (!p->vx && !p->vy) p->dir = facing(PIX(ball.x) - x, PIX(ball.y) - y);
    }
}

// the ball is nudged ahead of a runner: it never sticks to the feet
static void touchBall(Player *p)
{
    s16 dx, dy;
    // a runner who turns just after a touch takes the ball round with him
    if (holder < 0 && dribbler == p - men && p->dir != dribbleDir && p->pose == P_RUN &&
        (p->vx || p->vy) && ball.z < SUB(10) && ballDist(p) < 22)
    {
        dribbleDir = p->dir;
        ball.vx = p->vx + ((p->x + (s32)DIR_X[p->dir] * 11 - ball.x) >> 4);
        ball.vy = p->vy + ((p->y + (s32)DIR_Y[p->dir] * 11 - ball.y) >> 4);
        p->touch = 9;
        return;
    }
    if (holder >= 0 || p->touch || ball.z > SUB(10) || ballDist(p) > 9) return;
    if (p->role == 0 && p->pose != P_SLIDE) return;
    dx = PIX(ball.x - p->x);
    dy = PIX(ball.y - p->y);
    lastTouch = p->team;
    if (p->pose == P_SLIDE)
    {
        kickBall(DIR_X[p->dir], DIR_Y[p->dir], 800, 90, p->team);
        p->touch = 30;
    }
    else if (p->vx || p->vy)
    {
        u16 pace = abs(ball.vx) + abs(ball.vy);
        if (pace > 1000) // a hard ball bounces off
        {
            ball.vx = -(ball.vx >> 2) + p->vx;
            ball.vy = -(ball.vy >> 2) + p->vy;
            p->touch = 16;
        }
        else
        {
            // pull the touch slightly towards the front foot so turns stay possible
            ball.vx = p->vx + (p->vx >> 2) - dx * 12 + (DIR_X[p->dir] >> 1);
            ball.vy = p->vy + (p->vy >> 2) - dy * 12 + (DIR_Y[p->dir] >> 1);
            p->touch = 7;
            dribbler = p - men;
            dribbleDir = p->dir;
        }
    }
    else
    {
        // standing still traps it
        ball.vx >>= 2;
        ball.vy >>= 2;
    }
}

static void movePlayer(Player *p)
{
    u16 i = p - men;
    p->x += p->vx;
    p->y += p->vy;
    p->x = clamp(p->x, SUB(48), SUB(464));
    p->y = clamp(p->y, SUB(28), SUB(484));
    if (p->touch) p->touch--;
    if (p->pose == P_SLIDE)
    {
        p->vx -= p->vx >> 4;
        p->vy -= p->vy >> 4;
        for (i = 0; i < PLAYERS; i++)
        {
            Player *m = &men[i];
            if (m->team != p->team && m->role && m->pose <= P_KICK &&
                length(PIX(m->x - p->x), PIX(m->y - p->y)) < 9)
            {
                m->pose = P_DOWN;
                m->timer = 50;
                m->vx = m->vy = 0;
            }
        }
        if (--p->timer == 0)
        {
            p->pose = P_DOWN;
            p->timer = 22;
            p->vx = p->vy = 0;
        }
    }
    else if (p->pose != P_RUN)
    {
        if (p->pose == P_KICK) { p->vx >>= 1; p->vy >>= 1; }
        if (--p->timer == 0) p->pose = P_RUN;
    }
    if (p->vx || p->vy) p->anim++;
    else p->anim = 0;
}

// ------------------------------------------------------------------ match
static void teamColours(void)
{
    u16 t, colours[16];
    u16 keeperShirt = 0x00CE, keeperShade = 0x008A; // yellow
    for (t = 0; t < 2; t++)
    {
        const Team *team = &TEAMS[pick[t]];
        if (t && team->family == TEAMS[pick[0]].family)
            team = team->family == F_WHITE ? &CHANGE_DARK : &CHANGE_WHITE;
        if (team->family == F_YELLOW) { keeperShirt = 0x04E4; keeperShade = 0x0282; } // lime
        memcpy(colours, players.palette->data, sizeof(colours));
        colours[4] = team->shirt;
        colours[5] = team->shade;
        colours[6] = team->shorts;
        colours[8] = team->socks;
        colours[10] = team->stripe;
        PAL_setColors(PAL1 * 16 + t * 16, colours, 16, CPU);
    }
    memcpy(colours, players.palette->data, sizeof(colours));
    colours[4] = keeperShirt; // goalkeepers
    colours[5] = keeperShade;
    colours[6] = 0x0222;
    colours[8] = keeperShirt;
    colours[10] = keeperShirt;
    PAL_setColors(PAL3 * 16, colours, 16, CPU);
}

static void drawHud(void)
{
    char line[41], number[8];
    u16 left = HALF_SECONDS - clockSec;
    sprintf(line, "%s %d - %d %s", TEAMS[pick[0]].name, score[0], score[1], TEAMS[pick[1]].name);
    say(line, 1);
    intToStr(left % 60, number, 2);
    sprintf(line, "%d:%s  HALF %d", left / 60, number, half + 1);
    say(line, 2);
}

static void hudOnly(void)
{
    VDP_clearPlane(WINDOW, TRUE);
    VDP_setWindowHPos(TRUE, 18); // hardware columns 36-39 = the top four rows of the upright screen
    drawHud();
}

static void fullText(void)
{
    VDP_clearPlane(WINDOW, TRUE);
    VDP_setWindowHPos(TRUE, 0); // the whole screen
}

// a short banner over the pitch
static void banner(const char *text)
{
    VDP_clearPlane(WINDOW, TRUE);
    VDP_setWindowHPos(TRUE, 16); // top eight rows
    drawHud();
    say(text, 5);
}

// put everyone in place for a kick-off by `team`
static void kickOff(u8 team)
{
    u16 i;
    for (i = 0; i < PLAYERS; i++)
    {
        Player *p = &men[i];
        s16 way = attack(p->team);
        s16 y = HOME_Y[p->role];
        if (p->role && y < 52) y = 52; // everyone in their own half, outside the circle
        p->x = SUB(MID_X + HOME_X[p->role] * way);
        p->y = SUB(MID_Y + y * way);
        if (p->team == team && p->role == SIDE - 1)
        {
            p->x = SUB(MID_X);
            p->y = SUB(MID_Y + 12 * way);
        }
        p->vx = p->vy = 0;
        p->pose = P_RUN;
        p->touch = p->think = p->timer = 0;
        p->dir = way > 0 ? 0 : 4;
    }
    memset(&ball, 0, sizeof(ball));
    ball.x = SUB(MID_X);
    ball.y = SUB(MID_Y);
    holder = -1;
    dribbler = -1;
    lastTouch = team;
    bendTime = 0;
    setPiece = 180;
    charge[0] = charge[1] = 0;
    controlled[0] = controlled[1] = -1;
}

static void setState(State next)
{
    gameState = next;
    stateTime = 0;
}

static void startMatch(u8 players_)
{
    humans = players_;
    score[0] = score[1] = 0;
    half = 0;
    clockSec = clockFrames = 0;
    teamColours();
    kickOff(0);
    banner("KICK OFF");
    sfxWhistle = 24;
    setState(ST_SET);
}

static void titleText(void)
{
    char line[41];
    fullText();
    say("S U N D A Y   S E V E N S", 6);
    say("SEVEN A SIDE", 8);
    sprintf(line, "P1  < %s >", TEAMS[pick[0]].name);
    say(line, 14);
    say(TEAMS[pick[0]].colours, 15);
    sprintf(line, "P2  < %s >", TEAMS[pick[1]].name);
    say(line, 19);
    say(TEAMS[pick[1]].colours, 20);
    say("PAD 1 START", 25);
    say("AGAINST THE COMPUTER", 26);
    say("PAD 2 START", 28);
    say("TWO PLAYERS", 29);
    say("A PASS - HOLD SHOOT", 33);
    say("B HIGH BALL", 34);
}

static void title(void)
{
    kickOff(0);
    teamColours();
    titleText();
    setState(ST_TITLE);
}

// the ball has left the pitch: hand it to the other side
static void restart(const char *what, u8 team, s16 x, s16 y)
{
    restartTeam = team;
    restartX = x;
    restartY = y;
    banner(what);
    sfxWhistle = 14;
    ball.vx = ball.vy = ball.vz = 0;
    ball.z = 0;
    ball.x = SUB(x);
    ball.y = SUB(y);
    holder = -1;
    lastTouch = team;
    bendTime = 0;
    setPiece = 180;
    {
        // the nearest player of that side goes to the ball, the others step back
        u16 i;
        s16 taker = nearest(team);
        s16 way = attack(team);
        for (i = 0; i < PLAYERS; i++)
        {
            Player *p = &men[i];
            p->vx = p->vy = 0;
            p->pose = P_RUN;
            p->touch = p->timer = 0;
            p->think = 30;
            if ((s16)i == taker)
            {
                p->dir = facing(MID_X - x, MID_Y - y - way * 80);
                p->x = SUB(x) - ((s32)DIR_X[p->dir] * 10);
                p->y = SUB(y) - ((s32)DIR_Y[p->dir] * 10);
            }
            else if (p->team != team && ballDist(p) < 48)
                p->y += SUB(PIX(p->y) < MID_Y ? 56 : -56);
        }
        if (team < humans) controlled[team] = taker;
    }
    setState(ST_SET);
}

static void rules(void)
{
    s16 x = PIX(ball.x), y = PIX(ball.y);
    if (holder >= 0) return;
    if (y < TOP || y > BOTTOM)
    {
        u8 end = y < TOP;
        // the team attacking this end
        u8 attacker = (attack(0) > 0) == end ? 0 : 1;
        if (abs(x - MID_X) < GOAL_HALF && ball.z < SUB(24))
        {
            score[attacker]++;
            restartTeam = attacker ^ 1;
            banner("G O A L !");
            sfxGoal = 96;
            setState(ST_GOAL);
        }
        else if (lastTouch == attacker)
            restart("GOAL KICK", attacker ^ 1, MID_X + (x < MID_X ? -40 : 40), end ? TOP + 26 : BOTTOM - 26);
        else
            restart("CORNER", attacker, x < MID_X ? LEFT + 3 : RIGHT - 3, end ? TOP + 3 : BOTTOM - 3);
    }
    else if (x < LEFT || x > RIGHT)
        restart("THROW IN", lastTouch ^ 1, x < LEFT ? LEFT + 3 : RIGHT - 3, clamp(y, TOP + 8, BOTTOM - 8));
}

static void play(void)
{
    u16 i;
    s16 chaser[2];
    for (i = 0; i < 2; i++)
    {
        s16 best = nearest(i);
        chaser[i] = best;
        if (i < humans)
        {
            s16 now = controlled[i];
            // change player only when another is clearly better placed
            if (now < 0 || (men[now].pose == P_RUN && !charge[i] && ballDist(&men[now]) > ballDist(&men[best]) + 24))
                controlled[i] = best;
        }
        else controlled[i] = -1;
    }
    for (i = 0; i < PLAYERS; i++)
    {
        Player *p = &men[i];
        if (p->pose == P_RUN)
        {
            if (p->role == 0) keeper(p, i);
            else if (controlled[p->team] == (s16)i) human(p, p->team);
            else computer(p, i, chaser[p->team] == (s16)i && p->team >= humans &&
                                holder < 0 && (!setPiece || p->team == lastTouch));
        }
        movePlayer(p);
        touchBall(p);
    }
    ballPhysics();
    if (setPiece) setPiece--;
    rules();
    if (gameState != ST_PLAY) return;
    if (++clockFrames >= 60)
    {
        clockFrames = 0;
        clockSec++;
        drawHud();
        if (clockSec >= HALF_SECONDS)
        {
            sfxWhistle = 48;
            if (half == 0)
            {
                banner("HALF TIME");
                setState(ST_HALF);
            }
            else
            {
                banner(score[0] == score[1] ? "FULL TIME - A DRAW" : "FULL TIME");
                setState(ST_FULL);
            }
        }
    }
}

// ------------------------------------------------------------------ drawing
static void draw(void)
{
    u16 i;
    s16 tx = clamp(PIX(ball.x) + (ball.vx >> 4) - VIEW_W / 2, 0, 512 - VIEW_W);
    s16 ty = clamp(PIX(ball.y) + (ball.vy >> 4) - VIEW_H / 2, 0, 512 - VIEW_H);
    // two soft steps: every touch changes the ball's speed, the camera must not jerk with it
    aimX += (SUB(tx) - aimX) >> 3;
    aimY += (SUB(ty) - aimY) >> 3;
    viewX += clamp((aimX - viewX) >> 3, -SUB(8), SUB(8));
    viewY += clamp((aimY - viewY) >> 3, -SUB(8), SUB(8));
    camX = PIX(viewX + 128);
    camY = PIX(viewY + 128);
    // applied at VBlank, together with the sprites
    // the pitch plane is rotated clockwise: upright (x, y) is plane (511 - y, x)
    VDP_setHorizontalScrollVSync(BG_B, camY - (512 - VIEW_H));
    VDP_setVerticalScrollVSync(BG_B, camX);

    for (i = 0; i < PLAYERS; i++)
    {
        Player *p = &men[i];
        s16 x = PIX(p->x) - camX - 8, y = PIX(p->y) - camY - 13;
        u16 anim = p->dir, frame = 4;
        if (x < -16 || x > VIEW_W || y < -16 || y > VIEW_H)
        {
            SPR_setVisibility(p->spr, HIDDEN);
            continue;
        }
        SPR_setVisibility(p->spr, VISIBLE);
        if (p->pose == P_SLIDE) { anim = 8; frame = p->dir; }
        else if (p->pose == P_DOWN) { anim = 9; frame = 0; }
        else if (p->pose == P_KICK) frame = 5;
        else if (holder == (s16)i) frame = 4;
        else if (gameState == ST_GOAL && p->team != restartTeam) { anim = 9; frame = 1 + ((stateTime >> 3) & 1); }
        else if (p->vx || p->vy) frame = (p->anim >> 2) & 3;
        SPR_setAnimAndFrame(p->spr, anim, frame);
        placeSpr(p->spr, x, y, 16);
        SPR_setDepth(p->spr, -PIX(p->y));
    }
    {
        s16 x = PIX(ball.x) - camX - 3, y = PIX(ball.y) - camY - 3;
        placeSpr(sprShadow, x, y, 8);
        placeSpr(sprBall, x, y - PIX(ball.z), 8);
        SPR_setAnimAndFrame(sprBall, 0, (ball.spin >> 2) & 1);
        SPR_setDepth(sprBall, -PIX(ball.y) - 4);
        SPR_setDepth(sprShadow, -PIX(ball.y) + 6);
    }
    for (i = 0; i < 2; i++)
    {
        s16 c = controlled[i];
        if (c < 0 || gameState == ST_TITLE) SPR_setVisibility(sprMark[i], HIDDEN);
        else
        {
            SPR_setVisibility(sprMark[i], VISIBLE);
            placeSpr(sprMark[i], PIX(men[c].x) - camX - 4, PIX(men[c].y) - camY - 22, 8);
        }
    }
}

static void readPads(void)
{
    u16 i;
    for (i = 0; i < 2; i++)
    {
        u16 now = JOY_readJoypad(i ? JOY_2 : JOY_1);
        pressed[i] = now & ~pad[i];
        pad[i] = now;
    }
}

int main(bool hard)
{
    u16 i;
    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 64, TRUE);
    SPR_init();
    VDP_setTextPlane(WINDOW);
    VDP_setTextPriority(1);
    VDP_setWindowVPos(FALSE, 0);
    loadRotatedFont();
    PAL_setColors(0, pitch.palette->data, 16, CPU);
    VDP_drawImageEx(BG_B, &pitch, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);

    for (i = 0; i < PLAYERS; i++)
    {
        Player *p = &men[i];
        p->team = i / SIDE;
        p->role = i % SIDE;
        p->spr = SPR_addSprite(&players, -32, -32,
                               TILE_ATTR(p->role ? PAL1 + p->team : PAL3, FALSE, FALSE, FALSE));
    }
    sprBall = SPR_addSprite(&ballArt, -16, -16, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    sprShadow = SPR_addSprite(&ballArt, -16, -16, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    SPR_setAnimAndFrame(sprShadow, 0, 2);
    for (i = 0; i < 2; i++)
    {
        sprMark[i] = SPR_addSprite(&marker, -16, -16, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
        SPR_setAnimAndFrame(sprMark[i], 0, i);
        SPR_setDepth(sprMark[i], -1000);
    }
    camX = MID_X - VIEW_W / 2;
    camY = MID_Y - VIEW_H / 2;
    aimX = viewX = SUB(camX);
    aimY = viewY = SUB(camY);
    setRandomSeed(1234);
    title();

    while (TRUE)
    {
        readPads();
        stateTime++;
        switch (gameState)
        {
        case ST_TITLE:
        {
            u16 side;
            for (side = 0; side < 2; side++)
                if (pressed[side] & (BUTTON_LEFT | BUTTON_RIGHT))
                {
                    u8 step = (pressed[side] & BUTTON_RIGHT) ? 1 : TEAM_COUNT - 1;
                    pick[side] = (pick[side] + step) % TEAM_COUNT;
                    if (pick[side] == pick[side ^ 1]) pick[side] = (pick[side] + step) % TEAM_COUNT;
                    teamColours();
                    titleText();
                }
            if (pressed[0] & BUTTON_START) { setRandomSeed(stateTime); startMatch(1); }
            else if (pressed[1] & BUTTON_START) { setRandomSeed(stateTime); startMatch(2); }
            else if (stateTime > 900) startMatch(0); // demonstration
            break;
        }
        case ST_SET:
            if (stateTime > 60) { hudOnly(); setState(ST_PLAY); }
            break;
        case ST_PLAY:
            if (humans && ((pressed[0] | pressed[1]) & BUTTON_START)) { banner("PAUSE"); setState(ST_PAUSE); }
            else if (!humans && ((pressed[0] | pressed[1]) & BUTTON_START)) title();
            else play();
            break;
        case ST_PAUSE:
            if ((pressed[0] | pressed[1]) & BUTTON_START) { hudOnly(); setState(ST_PLAY); }
            break;
        case ST_GOAL:
            ballPhysics();
            // the net stops the ball
            ball.y = clamp(ball.y, SUB(TOP - 16), SUB(BOTTOM + 16));
            ball.x = clamp(ball.x, SUB(MID_X - GOAL_HALF + 3), SUB(MID_X + GOAL_HALF - 3));
            if (stateTime > 150) { kickOff(restartTeam); banner("KICK OFF"); sfxWhistle = 24; setState(ST_SET); }
            break;
        case ST_HALF:
            if (stateTime > 200) { half = 1; clockSec = clockFrames = 0; kickOff(1); banner("SECOND HALF"); sfxWhistle = 24; setState(ST_SET); }
            break;
        case ST_FULL:
            if (stateTime > 400 || (stateTime > 90 && ((pressed[0] | pressed[1]) & BUTTON_START))) title();
            break;
        }
        soundUpdate();
        draw();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
