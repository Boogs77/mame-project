// Dune Spikers - an original two-a-side beach volleyball game for the Sega Mega Drive.
#include <genesis.h>

#include "resources.h"

// World coordinates, in pixels. x runs along the court with the net at 0,
// y is depth (0 far side), z is height. Positions are stored in 1/256 pixel.
#define FP(v) ((s32)(v) << 8)
#define PX(v) ((s16)((v) >> 8))

#define GROUND_Y 128 // these four must match tools/make_assets.py
#define HALF_W 128
#define DEPTH 80
#define NET_H 44

#define BALL_G 32
#define JUMP_G 64
#define JUMP_V 1024

#define WIN_POINTS 11
#define CAP_POINTS 15
#define TOURNEY_ROUNDS 3

#define HUMAN_SPEED 460

typedef enum { ST_TITLE, ST_INTRO, ST_SERVE, ST_RALLY, ST_POINT, ST_MATCH, ST_CHAMPION, ST_PAUSE } State;
typedef enum { HIT_PASS, HIT_ATTACK, HIT_SPIKE, HIT_SERVE } HitKind;

typedef struct
{
    s32 x, y, z, vz;
    u8 team, running;
    u8 swing;  // frames the hitting pose stays visible
    u8 setting; // the current swing is an overhead set
    u8 buffer; // frames a button press waits for the ball
    u8 over;   // the buffered press asks to send the ball over the net
    Sprite *spr;
} Player;

typedef struct
{
    s32 x, y, z, vx, vy, vz;
    u8 live;
} Ball;

typedef struct
{
    u8 human;
    u8 score;
    u8 ctrl;   // player driven by the pad
    s8 chaser; // player going for the ball, -1 if the ball is not coming here
    u8 server; // which of the two serves next
    u16 pad, pressed, previous;
} Team;

static const char *const RIVALS[TOURNEY_ROUNDS] = { "THE GULLS", "THE REEF PAIR", "THE STORM CREW" };
static const s16 CPU_SPEED[3] = { 270, 320, 380 };
static const u8 CPU_DELAY[3] = { 24, 17, 10 };
static const u8 CPU_ERROR[3] = { 34, 22, 12 };
static const u8 CPU_SPIKE[3] = { 30, 60, 85 }; // percent
static const u8 CPU_MISREAD[3] = { 32, 20, 10 }; // percent, when receiving

State state;
static State pausedState;
u16 stateTime;
Player players[4];
Team teams[2];
Ball ball;
u8 versus, rival;
u8 servingTeam;
u8 lastTeam, touches;
s8 lastPlayer;
static s16 hitX, hitY; // where the ball can be played
static u16 hitTime;    // frames until it gets there
static u16 landSide;
static u8 lands_out;
static u16 reaction;   // frames before the CPU reacts to a new ball
static s16 aimErrX, aimErrY;
static u8 wantSpike;
static Sprite *sprBall, *sprShadow, *sprMarker[2], *sprTarget;
static u16 sfxHit, sfxWhistle, sfxSand;

// ------------------------------------------------------------------ sound
static void soundUpdate(void)
{
    if (sfxHit)
    {
        sfxHit--;
        PSG_setFrequency(0, 220 + sfxHit * 40);
        PSG_setEnvelope(0, sfxHit ? 9 - sfxHit : 15);
    }
    if (sfxWhistle)
    {
        sfxWhistle--;
        PSG_setFrequency(1, (sfxWhistle & 2) ? 1900 : 2100);
        PSG_setEnvelope(1, sfxWhistle ? 6 : 15);
    }
    if (sfxSand)
    {
        sfxSand--;
        PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK4);
        PSG_setEnvelope(3, sfxSand ? 14 - sfxSand : 15);
    }
}

// ------------------------------------------------------------------ helpers
static s16 absolute(s16 v)
{
    return v < 0 ? -v : v;
}

static s16 side(u16 team)
{
    return team ? 1 : -1;
}

static s16 spread(s16 range)
{
    return range ? (s16)(random() % (range * 2 + 1)) - range : 0;
}

static u16 cpuSkill(u16 team)
{
    // The partner of a human always plays at middle strength.
    if (teams[team].human || versus) return 1;
    return rival;
}

// ------------------------------------------------------------------ ball flight
// Follow the ball forward until it falls to the given height.
static void predict(s16 height, s16 *px, s16 *py, u16 *time)
{
    s32 x = ball.x, y = ball.y, z = ball.z, vz = ball.vz;
    u16 t = 0;
    while (t < 240 && !(vz < 0 && z <= FP(height)))
    {
        x += ball.vx;
        y += ball.vy;
        z += vz;
        vz -= BALL_G;
        t++;
    }
    *px = PX(x);
    *py = PX(y);
    *time = t;
}

static s16 distanceTo(const Player *p, s16 x, s16 y)
{
    return absolute(PX(p->x) - x) + absolute(PX(p->y) - y);
}

// Decide who goes for the ball. Called after every change of flight.
static void planFlight(void)
{
    s16 lx, ly;
    u16 lt;
    predict(0, &lx, &ly, &lt);
    landSide = lx > 0;
    lands_out = absolute(lx) > HALF_W + 4 || ly < -4 || ly > DEPTH + 4;

    // Will the ball clear the net on its way there?
    if ((ball.x < 0) == (lx > 0) && ball.vx)
    {
        const u16 t = -ball.x / ball.vx;
        s32 z = ball.z, vz = ball.vz;
        for (u16 i = 0; i < t; i++)
        {
            z += vz;
            vz -= BALL_G;
        }
        if (z < FP(NET_H)) landSide = ball.x > 0;
    }

    const u16 skill = cpuSkill(landSide);
    reaction = CPU_DELAY[skill];
    aimErrX = spread(CPU_ERROR[skill] / 3);
    aimErrY = spread(CPU_ERROR[skill] / 3);
    // Sometimes the CPU misjudges a ball coming from the other side.
    if (lastTeam != landSide && (random() % 100) < CPU_MISREAD[skill])
    {
        aimErrX = (random() & 1) ? 26 : -26;
        reaction += 10;
    }
    wantSpike = touches >= 2 && lastTeam == landSide && (random() % 100) < CPU_SPIKE[skill];

    predict(wantSpike ? 58 : 22, &hitX, &hitY, &hitTime);
    if (wantSpike && absolute(hitX) > 46)
    {
        wantSpike = FALSE;
        predict(22, &hitX, &hitY, &hitTime);
    }

    for (u16 t = 0; t < 2; t++)
    {
        Team *tm = &teams[t];
        const u16 a = t * 2, b = t * 2 + 1;
        if (t != landSide)
        {
            tm->chaser = -1;
            // Hand the pad to the player at the net, ready to block.
            tm->ctrl = absolute(PX(players[a].x)) < absolute(PX(players[b].x)) ? a : b;
            continue;
        }
        if (lastTeam == t && lastPlayer == a) tm->chaser = b;
        else if (lastTeam == t && lastPlayer == b) tm->chaser = a;
        else tm->chaser = distanceTo(&players[a], hitX, hitY) <= distanceTo(&players[b], hitX, hitY) ? a : b;
        tm->ctrl = tm->chaser;
    }
}

// Send the ball so that it lands at (tx, ty) after `time` frames.
static void launch(s16 tx, s16 ty, u16 time)
{
    ball.vx = (FP(tx) - ball.x) / time;
    ball.vy = (FP(ty) - ball.y) / time;
    ball.vz = -ball.z / time + (BALL_G * (time - 1)) / 2;
    ball.live = TRUE;
    sfxHit = 6;
}

// Height the ball would have over the net on its way to tx.
static s16 heightAtNet(s16 tx, u16 time)
{
    const s32 vx = (FP(tx) - ball.x) / time;
    const u16 t = vx ? -ball.x / vx : 0;
    s32 z = ball.z, vz = -ball.z / time + (BALL_G * (time - 1)) / 2;
    for (u16 i = 0; i < t; i++)
    {
        z += vz;
        vz -= BALL_G;
    }
    return PX(z);
}

// Pick a spot on the other side from the direction held.
static void aim(u16 team, u16 pad, s16 *tx, s16 *ty)
{
    const u16 forward = team ? BUTTON_LEFT : BUTTON_RIGHT;
    const u16 back = team ? BUTTON_RIGHT : BUTTON_LEFT;
    s16 d = 74;
    if (pad & forward) d = 112;
    if (pad & back) d = 34;
    *tx = -side(team) * d;
    *ty = 40;
    if (pad & BUTTON_UP) *ty = 10;
    if (pad & BUTTON_DOWN) *ty = 70;
}

static void hitBall(u16 index, HitKind kind, s16 error)
{
    Player *p = &players[index];
    const u16 team = p->team;
    const s16 s = side(team);
    s16 tx, ty;
    u16 time;

    if (kind == HIT_PASS)
    {
        // First touch pops up to the front, second one sets close to the net.
        const Player *mate = &players[index ^ 1];
        tx = s * (touches == 0 || lastTeam != team ? 36 : 22);
        ty = PX(mate->y) < 40 ? 26 : 54;
        time = 68;
        error /= 2;
    }
    else
    {
        if (teams[team].human && index == teams[team].ctrl) aim(team, teams[team].pad, &tx, &ty);
        else
        {
            tx = -s * (34 + (random() % 78));
            ty = 8 + (random() % 65);
        }
        time = kind == HIT_SPIKE ? 22 : (kind == HIT_SERVE ? 62 : 48);
        // A normal attack or serve is lobbed high enough to clear the net.
        if (kind != HIT_SPIKE)
            while (time < 90 && heightAtNet(tx, time) < NET_H + 6) time += 4;
    }
    launch(tx + spread(error), ty + spread(error / 2), time);

    if (kind == HIT_SERVE || lastTeam != team) touches = 0;
    if (kind != HIT_SERVE) touches++;
    lastTeam = team;
    lastPlayer = index;
    p->swing = 16;
    p->setting = kind == HIT_PASS && touches == 2;
    p->buffer = 0;
    planFlight();
}

// ------------------------------------------------------------------ rally flow
static void enterState(State next);

static void awardPoint(u16 team, const char *why)
{
    teams[team].score++;
    if (servingTeam != team) teams[team].server ^= 1;
    servingTeam = team;
    sfxWhistle = 24;
    enterState(ST_POINT);
    VDP_drawText(why, (40 - strlen(why)) / 2, 6);
}

static bool inReach(const Player *p)
{
    const s16 dz = PX(ball.z - p->z);
    // The ball can only be played from the player's own side.
    if ((ball.x > 0) != (p->team != 0)) return FALSE;
    return absolute(PX(ball.x - p->x)) <= 16 && absolute(PX(ball.y - p->y)) <= 14 && dz >= -2 && dz <= 50;
}

static void tryHits(void)
{
    for (u16 i = 0; i < 4; i++)
    {
        Player *p = &players[i];
        Team *tm = &teams[p->team];
        if (!inReach(p)) continue;
        if (lastTeam == p->team && lastPlayer == i) continue; // no double touch

        const bool pad = tm->human && tm->ctrl == i;
        const u16 touch = lastTeam == p->team ? touches : 0;
        const bool high = p->z > FP(8) && PX(ball.z) >= 42;

        if (pad)
        {
            if (!p->buffer) continue;
        }
        else
        {
            if (tm->chaser != i || reaction || lands_out) continue;
            // The CPU waits for the ball to come down, unless it is spiking.
            if (wantSpike)
            {
                if (!high && (ball.vz > 0 || PX(ball.z) > 28)) continue;
            }
            else if (ball.vz > 0 || PX(ball.z) > 28) continue;
        }

        if (touch >= 3)
        {
            awardPoint(p->team ^ 1, "FOUR TOUCHES");
            return;
        }

        // A stretched contact is less accurate.
        const bool clean = absolute(PX(ball.x - p->x)) <= 10 && absolute(PX(ball.y - p->y)) <= 9;
        s16 error = pad ? (clean ? 4 : 28) : CPU_ERROR[cpuSkill(p->team)] / (clean ? 2 : 1);

        HitKind kind = HIT_PASS;
        if (high) kind = HIT_SPIKE;
        else if (touch == 2 || (pad && p->over)) kind = HIT_ATTACK;
        hitBall(i, kind, error);
        return;
    }
}

static void tryBlock(void)
{
    // Only fast balls crossing the net can be blocked.
    if (absolute(ball.vx) < 600) return;
    const u16 defender = ball.vx > 0;
    for (u16 i = defender * 2; i < defender * 2 + 2; i++)
    {
        Player *p = &players[i];
        if (p->z < FP(10) || absolute(PX(p->x)) > 24) continue;
        if (absolute(PX(ball.y - p->y)) > 14 || ball.z > p->z + FP(52)) continue;
        ball.vx = -ball.vx / 3;
        ball.vy /= 2;
        ball.vz = 400;
        ball.x = side(defender ^ 1) * FP(4);
        lastTeam = defender;
        lastPlayer = -1;
        touches = 0;
        sfxHit = 8;
        planFlight();
        return;
    }
}

static void updateBall(void)
{
    if (!ball.live) return;
    const s32 oldX = ball.x;
    ball.x += ball.vx;
    ball.y += ball.vy;
    ball.z += ball.vz;
    ball.vz -= BALL_G;

    if ((oldX < 0) != (ball.x < 0))
    {
        if (ball.z < FP(NET_H))
        {
            // Into the net: it drops back on the side it came from.
            ball.x = oldX;
            ball.vx = -ball.vx / 6;
            ball.vy /= 2;
            ball.vz = 0;
            sfxSand = 6;
            planFlight();
        }
        else
        {
            tryBlock();
            if ((oldX < 0) != (ball.x < 0))
            {
                // Crossed over: the other team starts its three touches.
                touches = 0;
                lastPlayer = -1;
            }
        }
    }

    if (ball.z <= 0)
    {
        ball.z = 0;
        ball.live = FALSE;
        sfxSand = 12;
        const s16 x = PX(ball.x), y = PX(ball.y);
        if (absolute(x) <= HALF_W && y >= 0 && y <= DEPTH)
            awardPoint(x > 0 ? 0 : 1, "IN!");
        else
            awardPoint(lastTeam ^ 1, "OUT!");
    }
}

// ------------------------------------------------------------------ players
static void clampPlayer(Player *p)
{
    const s32 inner = FP(8), outer = FP(150);
    if (p->team)
    {
        if (p->x < inner) p->x = inner;
        if (p->x > outer) p->x = outer;
    }
    else
    {
        if (p->x > -inner) p->x = -inner;
        if (p->x < -outer) p->x = -outer;
    }
    if (p->y < FP(-4)) p->y = FP(-4);
    if (p->y > FP(DEPTH + 6)) p->y = FP(DEPTH + 6);
}

static void runTo(Player *p, s16 x, s16 y, s16 speed)
{
    const s32 dx = FP(x) - p->x, dy = FP(y) - p->y;
    const s32 mx = dx > speed ? speed : (dx < -speed ? -speed : dx);
    const s32 my = dy > speed ? speed : (dy < -speed ? -speed : dy);
    p->x += mx;
    p->y += my;
    if (mx > 128 || mx < -128 || my > 128 || my < -128) p->running = TRUE;
}

static void jump(Player *p)
{
    if (!p->z) p->vz = JUMP_V;
}

static void updatePlayer(u16 index)
{
    Player *p = &players[index];
    Team *tm = &teams[p->team];
    p->running = FALSE;
    if (p->swing) p->swing--;
    if (p->buffer) p->buffer--;

    if (p->z || p->vz)
    {
        p->z += p->vz;
        p->vz -= JUMP_G;
        if (p->z <= 0) p->z = p->vz = 0;
    }

    if (tm->human && tm->ctrl == index)
    {
        s16 dx = 0, dy = 0;
        if (tm->pad & BUTTON_LEFT) dx = -HUMAN_SPEED;
        if (tm->pad & BUTTON_RIGHT) dx = HUMAN_SPEED;
        if (tm->pad & BUTTON_UP) dy = -HUMAN_SPEED;
        if (tm->pad & BUTTON_DOWN) dy = HUMAN_SPEED;
        if (p->z) dx = dy = 0;
        p->x += dx;
        p->y += dy;
        p->running = dx || dy;
        if (tm->pressed & (BUTTON_A | BUTTON_C))
        {
            p->buffer = 12;
            p->over = (tm->pressed & BUTTON_C) != 0;
            if (!p->swing)
            {
                p->swing = 10;
                p->setting = FALSE;
            }
        }
        if (tm->pressed & BUTTON_B) jump(p);
    }
    else if (!p->z)
    {
        const s16 s = side(p->team);
        const s16 speed = CPU_SPEED[cpuSkill(p->team)];
        if (tm->chaser == index)
        {
            if (!reaction && !lands_out)
            {
                runTo(p, hitX + aimErrX, hitY + aimErrY, speed);
                if (wantSpike && hitTime <= 18 && distanceTo(p, hitX, hitY) < 18) jump(p);
            }
        }
        else if (tm->chaser >= 0)
        {
            // Support: move up to the net, on the other half of the court.
            runTo(p, s * 30, hitY < 40 ? 60 : 20, speed);
        }
        else
        {
            // Defence: one player at the net, one deep.
            const Player *mate = &players[index ^ 1];
            const bool front = absolute(PX(p->x)) <= absolute(PX(mate->x));
            runTo(p, s * (front ? 24 : 88), front ? PX(ball.y) : 40, speed);
            // CPU blocks when an attacker rises at the net.
            if (front && !tm->human && absolute(PX(ball.x)) < 40 && PX(ball.z) > 44 && touches >= 2
                && (random() % 100) < CPU_SPIKE[cpuSkill(p->team)] / 12)
                jump(p);
        }
    }
    clampPlayer(p);
}

// ------------------------------------------------------------------ drawing
static void place(Sprite *spr, s32 x, s32 y, s32 z, s16 ox, s16 oy)
{
    const s16 sx = 160 + ((s32)PX(x) * (192 + PX(y))) / 256;
    const s16 sy = GROUND_Y + PX(y) - PX(z);
    SPR_setPosition(spr, sx - ox, sy - oy);
    SPR_setVisibility(spr, VISIBLE);
}

static void drawAll(void)
{
    for (u16 i = 0; i < 4; i++)
    {
        Player *p = &players[i];
        // Sheet rows: ready, run, jump, bump, set, cheer.
        u16 anim = 0, frame = ((stateTime >> 5) + i) & 1;
        if (p->z)
        {
            anim = 2;
            frame = p->swing ? 2 : (p->vz > 300 ? 0 : 1);
        }
        else if (p->swing && p->setting)
        {
            anim = 4;
            frame = p->swing < 10;
        }
        else if (p->swing)
        {
            anim = 3;
            frame = p->swing > 10 ? 0 : (p->swing > 4 ? 1 : 2);
        }
        else if (p->running)
        {
            anim = 1;
            frame = (stateTime >> 2) % 6;
        }
        else if ((state == ST_POINT || state == ST_MATCH) && p->team == servingTeam)
        {
            anim = 5;
            frame = (stateTime >> 3) & 1;
        }
        SPR_setAnimAndFrame(p->spr, anim, frame);
        place(p->spr, p->x, p->y, p->z, 16, 46);
        SPR_setDepth(p->spr, -PX(p->y));
    }

    // The ball spins while it is in flight, the other way when it travels left.
    const u16 spin = (stateTime >> 2) & 3;
    SPR_setAnimAndFrame(sprBall, 0, ball.live ? (ball.vx < 0 ? 3 - spin : spin) : 0);
    place(sprBall, ball.x, ball.y, ball.z, 8, 10);
    place(sprShadow, ball.x, ball.y, 0, 8, 4);

    for (u16 t = 0; t < 2; t++)
    {
        if (!teams[t].human)
        {
            SPR_setVisibility(sprMarker[t], HIDDEN);
            continue;
        }
        const Player *p = &players[teams[t].ctrl];
        place(sprMarker[t], p->x, p->y, p->z, 4, 55);
    }

    // Show where the ball is coming down on a human team's side.
    if (state == ST_RALLY && ball.live && teams[landSide].human)
    {
        s16 x, y;
        u16 t;
        predict(0, &x, &y, &t);
        place(sprTarget, FP(x), FP(y), 0, 8, 4);
    }
    else SPR_setVisibility(sprTarget, HIDDEN);
}

static void drawScore(void)
{
    char line[48];
    sprintf(line, "%s %02u", versus ? "PLAYER 1" : "YOU", teams[0].score);
    VDP_drawText(line, 2, 1);
    sprintf(line, "%02u %s", teams[1].score, versus ? "PLAYER 2" : "CPU");
    VDP_drawText(line, 38 - strlen(line), 1);
}

static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void clearText(void)
{
    VDP_clearTextBG(BG_A, 0, 1, 40);
    for (u16 y = 4; y < 25; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    VDP_clearTextBG(BG_A, 0, 26, 40);
}

// ------------------------------------------------------------------ states
static void placeTeams(void)
{
    static const s16 X[4] = { -90, -40, 90, 40 };
    static const s16 Y[4] = { 22, 60, 22, 60 };
    for (u16 i = 0; i < 4; i++)
    {
        Player *p = &players[i];
        p->x = FP(X[i]);
        p->y = FP(Y[i]);
        p->z = p->vz = 0;
        p->swing = p->buffer = p->running = 0;
    }
}

static u16 serverIndex(void)
{
    return servingTeam * 2 + teams[servingTeam].server;
}

static void setUpServe(void)
{
    placeTeams();
    const u16 s = serverIndex();
    players[s].x = FP(side(servingTeam) * 138);
    players[s].y = FP(40);
    teams[0].ctrl = 0;
    teams[1].ctrl = 2;
    teams[0].chaser = teams[1].chaser = -1;
    teams[servingTeam].ctrl = s;
    ball.live = FALSE;
    ball.x = players[s].x - FP(side(servingTeam) * 8);
    ball.y = players[s].y;
    ball.z = FP(20);
    lastTeam = servingTeam;
    lastPlayer = -1;
    touches = 0;
}

static void serveUpdate(void)
{
    Team *tm = &teams[servingTeam];
    const u16 s = serverIndex();
    Player *p = &players[s];
    const bool press = tm->human ? (tm->pressed & BUTTON_A) != 0 : FALSE;

    if (p->swing) p->swing--;
    if (!ball.live)
    {
        // Waiting for the toss. The server may still move in depth.
        if (tm->human)
        {
            if (tm->pad & BUTTON_UP) p->y -= 300;
            if (tm->pad & BUTTON_DOWN) p->y += 300;
            clampPlayer(p);
        }
        ball.y = p->y;
        if (press || (!tm->human && stateTime > 70))
        {
            ball.live = TRUE;
            ball.vx = ball.vy = 0;
            ball.vz = 900;
        }
        return;
    }

    ball.z += ball.vz;
    ball.vz -= BALL_G;
    const bool strike = tm->human ? press && PX(ball.z) > 24 : ball.vz < 0 && PX(ball.z) <= 42;
    if (strike)
    {
        // Best contact near the top of the toss.
        const s16 error = tm->human ? (PX(ball.z) >= 40 ? 6 : 30) : CPU_ERROR[cpuSkill(servingTeam)];
        enterState(ST_RALLY);
        hitBall(s, HIT_SERVE, error);
    }
    else if (ball.z <= FP(20) && ball.vz < 0)
    {
        ball.live = FALSE; // dropped toss: try again
        ball.z = FP(20);
        stateTime = 0;
    }
}

static bool matchOver(void)
{
    const u16 a = teams[0].score, b = teams[1].score;
    const u16 top = max(a, b);
    return top >= CAP_POINTS || (top >= WIN_POINTS && absolute((s16)a - (s16)b) >= 2);
}

static void startMatch(void)
{
    teams[0].score = teams[1].score = 0;
    teams[0].server = teams[1].server = 0;
    teams[0].human = TRUE;
    teams[1].human = versus;
    servingTeam = 0;
    enterState(ST_INTRO);
}

static void showAll(bool show)
{
    if (show) return;
    for (u16 i = 0; i < 4; i++) SPR_setVisibility(players[i].spr, HIDDEN);
    SPR_setVisibility(sprBall, HIDDEN);
    SPR_setVisibility(sprShadow, HIDDEN);
    SPR_setVisibility(sprMarker[0], HIDDEN);
    SPR_setVisibility(sprMarker[1], HIDDEN);
    SPR_setVisibility(sprTarget, HIDDEN);
}

static void enterState(State next)
{
    char line[40];
    state = next;
    stateTime = 0;
    clearText();

    switch (next)
    {
        case ST_TITLE:
            showAll(FALSE);
            centred("D U N E   S P I K E R S", 4);
            centred("TWO A SIDE ON THE SAND", 6);
            centred("START ON PAD 1: TOURNAMENT", 9);
            centred("START ON PAD 2: TWO PLAYERS", 11);
            VDP_drawText("D-PAD   MOVE AND AIM", 6, 15);
            VDP_drawText("A       PASS / SMASH / SERVE", 6, 17);
            VDP_drawText("B       JUMP / BLOCK", 6, 19);
            VDP_drawText("C       SEND IT OVER", 6, 21);
            break;
        case ST_INTRO:
            placeTeams();
            ball.live = FALSE;
            ball.x = 0;
            ball.y = FP(40);
            ball.z = FP(80);
            if (versus) centred("PLAYER 1  V  PLAYER 2", 5);
            else
            {
                sprintf(line, "ROUND %u OF %u", rival + 1, TOURNEY_ROUNDS);
                centred(line, 5);
                centred(RIVALS[rival], 7);
            }
            sprintf(line, "FIRST TO %u, WIN BY TWO", WIN_POINTS);
            centred(line, 9);
            break;
        case ST_SERVE:
            setUpServe();
            drawScore();
            if (teams[servingTeam].human) centred("A: TOSS, THEN A: HIT", 26);
            break;
        case ST_RALLY:
            drawScore();
            break;
        case ST_POINT:
            drawScore();
            break;
        case ST_MATCH:
        {
            const u16 winner = teams[1].score > teams[0].score;
            drawScore();
            if (versus) centred(winner ? "PLAYER 2 WINS" : "PLAYER 1 WINS", 8);
            else centred(winner ? "YOU LOSE" : "YOU WIN THE MATCH", 8);
            break;
        }
        case ST_CHAMPION:
            centred("CHAMPIONS OF THE DUNES!", 8);
            break;
        case ST_PAUSE:
            drawScore();
            centred("PAUSE", 8);
            break;
    }
}

static void readPads(void)
{
    for (u16 t = 0; t < 2; t++)
    {
        Team *tm = &teams[t];
        tm->pad = JOY_readJoypad(t ? JOY_2 : JOY_1);
        tm->pressed = tm->pad & ~tm->previous;
        tm->previous = tm->pad;
    }
}

static void updatePlayers(void)
{
    for (u16 i = 0; i < 4; i++) updatePlayer(i);
}

static void tick(void)
{
    const bool start1 = (teams[0].pressed & BUTTON_START) != 0;
    const bool start2 = (teams[1].pressed & BUTTON_START) != 0;
    stateTime++;

    if ((state == ST_SERVE || state == ST_RALLY) && (start1 || (versus && start2)))
    {
        pausedState = state;
        enterState(ST_PAUSE);
        return;
    }

    switch (state)
    {
        case ST_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 24);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 24, 40);
            if (start1 || start2)
            {
                setRandomSeed(stateTime);
                versus = start2 && !start1;
                rival = 0;
                startMatch();
            }
            return;
        case ST_INTRO:
            if (stateTime > 150 || (stateTime > 20 && start1)) enterState(ST_SERVE);
            break;
        case ST_SERVE:
            serveUpdate();
            break;
        case ST_RALLY:
            if (reaction) reaction--;
            if (hitTime) hitTime--;
            updatePlayers();
            tryHits();
            if (state == ST_RALLY) updateBall();
            break;
        case ST_POINT:
            for (u16 i = 0; i < 4; i++)
            {
                Player *p = &players[i];
                p->running = FALSE;
                if (p->swing) p->swing--;
                p->z = p->vz = 0;
            }
            if (stateTime > 100) enterState(matchOver() ? ST_MATCH : ST_SERVE);
            break;
        case ST_MATCH:
            if (stateTime > 360 || (stateTime > 60 && (start1 || start2)))
            {
                if (versus || teams[1].score > teams[0].score) enterState(ST_TITLE);
                else if (++rival < TOURNEY_ROUNDS) startMatch();
                else enterState(ST_CHAMPION);
            }
            break;
        case ST_CHAMPION:
            if (stateTime > 400 || (stateTime > 90 && start1)) enterState(ST_TITLE);
            return;
        case ST_PAUSE:
            if (start1 || start2)
            {
                // Return without resetting the rally.
                state = pausedState;
                clearText();
                drawScore();
            }
            return;
    }
    if (state != ST_TITLE) drawAll();
}

static Sprite *addSprite(const SpriteDefinition *def, u16 pal)
{
    Sprite *s = SPR_addSprite(def, -32, -32, TILE_ATTR(pal, TRUE, FALSE, FALSE));
    SPR_setVisibility(s, HIDDEN);
    return s;
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    SPR_init();
    PSG_reset();

    PAL_setPalette(PAL0, court.palette->data, CPU);
    PAL_setPalette(PAL1, spr_home.palette->data, CPU);
    PAL_setPalette(PAL2, spr_away.palette->data, CPU);
    PAL_setPalette(PAL3, spr_ball.palette->data, CPU);
    VDP_drawImageEx(BG_B, &court, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    VDP_setTextPriority(TRUE);

    for (u16 i = 0; i < 4; i++)
    {
        players[i].team = i >> 1;
        players[i].spr = addSprite(i < 2 ? &spr_home : &spr_away, i < 2 ? PAL1 : PAL2);
        SPR_setHFlip(players[i].spr, i >= 2);
    }
    sprBall = addSprite(&spr_ball, PAL3);
    sprShadow = addSprite(&spr_shadow, PAL3);
    sprTarget = addSprite(&spr_target, PAL3);
    sprMarker[0] = addSprite(&spr_marker, PAL3);
    sprMarker[1] = addSprite(&spr_marker, PAL3);
    SPR_setDepth(sprBall, SPR_MIN_DEPTH);
    SPR_setDepth(sprShadow, 100);
    SPR_setDepth(sprTarget, 101);

    enterState(ST_TITLE);

    while (TRUE)
    {
        readPads();
        tick();
        soundUpdate();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
