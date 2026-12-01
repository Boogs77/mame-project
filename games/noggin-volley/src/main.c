// Noggin Volley - one round critter a side, head the ball over the net. Sega Mega Drive.
#include <genesis.h>

#include "resources.h"

#define FP(v) ((s32)(v) << 8) // positions are stored in 1/256 pixel
#define PX(v) ((s16)((v) >> 8))

#define LEFT_WALL 5 // the frame must match tools/make_assets.py
#define RIGHT_WALL 314
#define CEILING 17
#define FLOOR 218
#define NET_X 160
#define NET_TOP 126

#define BALL_R 11
#define HEAD_R 14
#define BALL_G 28
#define HEAD_HIT 1250
#define FROG_SPEED 600
#define FROG_JUMP 1100
#define FROG_G 56

#define WIN_POINTS 15
#define MAX_TOUCHES 3

typedef enum { ST_TITLE, ST_SERVE, ST_RALLY, ST_POINT, ST_OVER, ST_PAUSE } State;

typedef struct
{
    s32 x, y, vx, vy; // y is the bottom of the frog
    u8 human, score, cooldown, walk;
    u16 pad, pressed, previous;
    Sprite *spr;
} Frog;

State state;
static State pausedState;
u16 stateTime;
Frog frogs[2];
static s32 bx, by, bvx, bvy;
u8 serving, touches, lastSide;
static s16 cpuError;
static u16 sfxHead, sfxPoint;

static void soundUpdate(void)
{
    if (sfxHead)
    {
        sfxHead--;
        PSG_setFrequency(0, 300 + sfxHead * 60);
        PSG_setEnvelope(0, sfxHead ? 10 - sfxHead : 15);
    }
    if (sfxPoint)
    {
        sfxPoint--;
        PSG_setFrequency(1, sfxPoint > 12 ? 520 : 780);
        PSG_setEnvelope(1, sfxPoint ? 5 : 15);
    }
}

static u32 isqrt(u32 v)
{
    u32 r = 0, bit = 1UL << 20;
    while (bit > v) bit >>= 2;
    while (bit)
    {
        if (v >= r + bit)
        {
            v -= r + bit;
            r = (r >> 1) + bit;
        }
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}

static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void drawScore(void)
{
    char line[8];
    sprintf(line, "%s%02u", serving == 0 ? "*" : " ", frogs[0].score);
    VDP_drawText(line, 2, 0);
    sprintf(line, "%02u%s", frogs[1].score, serving == 1 ? "*" : " ");
    VDP_drawText(line, 35, 0);
    centred("NOGGIN VOLLEY", 0);
}

static void clearText(void)
{
    for (u16 y = 4; y < 14; y++) VDP_clearTextBG(BG_A, 0, y, 40);
}

static void resetFrogs(void)
{
    for (u16 i = 0; i < 2; i++)
    {
        frogs[i].x = FP(i ? 250 : 70);
        frogs[i].y = FP(FLOOR);
        frogs[i].vx = frogs[i].vy = 0;
        frogs[i].cooldown = 0;
    }
}

static void enterState(State next)
{
    state = next;
    stateTime = 0;
    clearText();
    switch (next)
    {
        case ST_TITLE:
            resetFrogs();
            bx = FP(NET_X);
            by = FP(170);
            centred("HEAD THE BALL OVER THE NET", 4);
            centred("START ON PAD 1: ONE PLAYER", 6);
            centred("START ON PAD 2: TWO PLAYERS", 8);
            centred("D-PAD MOVE    UP OR B JUMP", 11);
            break;
        case ST_SERVE:
            resetFrogs();
            // The ball hangs above the server, ready to be headed.
            bx = frogs[serving].x + FP(serving ? -6 : 6);
            by = FP(142);
            bvx = bvy = 0;
            touches = 0;
            lastSide = serving;
            drawScore();
            break;
        case ST_OVER:
        {
            const u16 w = frogs[1].score > frogs[0].score;
            drawScore();
            if (frogs[1].human) centred(w ? "PLAYER 2 WINS" : "PLAYER 1 WINS", 6);
            else centred(w ? "THE CPU WINS" : "YOU WIN", 6);
            break;
        }
        case ST_PAUSE:
            centred("PAUSE", 6);
            break;
        default:
            drawScore();
            break;
    }
}

// Classic side-out scoring: only the serving side can score.
static void rallyLost(u16 loser)
{
    const u16 winner = loser ^ 1;
    if (winner == serving) frogs[winner].score++;
    else serving = winner;
    sfxPoint = 24;
    enterState(frogs[winner].score >= WIN_POINTS ? ST_OVER : ST_POINT);
}

static void moveBall(s32 *x, s32 *y, s32 *vx, s32 *vy)
{
    *x += *vx;
    *y += *vy;
    *vy += BALL_G;
    if (*x < FP(LEFT_WALL + BALL_R))
    {
        *x = FP(LEFT_WALL + BALL_R);
        *vx = -*vx;
    }
    if (*x > FP(RIGHT_WALL - BALL_R))
    {
        *x = FP(RIGHT_WALL - BALL_R);
        *vx = -*vx;
    }
    if (*y < FP(CEILING + BALL_R))
    {
        *y = FP(CEILING + BALL_R);
        *vy = -*vy / 2;
    }
    // Net: bounce off its side, or off its top.
    if (PX(*x) > NET_X - 2 - BALL_R && PX(*x) < NET_X + 2 + BALL_R && PX(*y) > NET_TOP - BALL_R)
    {
        if (PX(*y) < NET_TOP && *vy > 0)
        {
            *vy = -(*vy * 3) / 4;
            *vx += PX(*x) < NET_X ? -120 : 120;
            *y = FP(NET_TOP - BALL_R);
        }
        else
        {
            const bool leftSide = *vx > 0;
            *x = FP(leftSide ? NET_X - 2 - BALL_R : NET_X + 2 + BALL_R);
            *vx = -(*vx * 3) / 4;
        }
    }
}

static void headBall(u16 i)
{
    Frog *f = &frogs[i];
    if (f->cooldown) return;
    const s16 dx = PX(bx - f->x);
    s16 dy = PX(by - f->y) + 16; // from the middle of the body
    const s32 reach = BALL_R + HEAD_R;
    if ((s32)dx * dx + (s32)dy * dy > reach * reach) return;
    if (dy > -3) dy = -3; // always send the ball upwards
    const s32 len = isqrt((s32)dx * dx + (s32)dy * dy);

    if (lastSide != i) touches = 0;
    lastSide = i;
    if (++touches > MAX_TOUCHES)
    {
        rallyLost(i);
        return;
    }
    bvx = ((s32)dx * HEAD_HIT) / len + f->vx / 3;
    bvy = ((s32)dy * HEAD_HIT) / len + (f->vy < 0 ? f->vy / 3 : 0);
    f->cooldown = 12;
    sfxHead = 7;
    cpuError = (s16)(random() % 17) - 8;
}

// Where will the ball be when it comes down to head height?
static s16 landingX(void)
{
    s32 x = bx, y = by, vx = bvx, vy = bvy;
    for (u16 t = 0; t < 150; t++)
    {
        moveBall(&x, &y, &vx, &vy);
        if (vy > 0 && PX(y) >= FLOOR - 40) break;
    }
    return PX(x);
}

static void cpuControl(Frog *f, u16 i)
{
    const s16 s = i ? 1 : -1; // direction away from the net
    const s16 home = NET_X + s * 80;
    s16 target = home;
    const s16 land = state == ST_RALLY ? landingX() : PX(bx);
    const bool mine = i ? land > NET_X : land < NET_X;
    // Stand a little behind the ball so that it flies towards the net.
    if (mine) target = land + s * 9 + cpuError;
    f->vx = 0;
    if (PX(f->x) < target - 3) f->vx = FROG_SPEED - 150;
    if (PX(f->x) > target + 3) f->vx = -(FROG_SPEED - 150);

    const s16 dx = PX(bx - f->x);
    if (mine && dx > -24 && dx < 24 && PX(by) > 96 && PX(by) < 160 && (bvy > 0 || state == ST_SERVE) && (random() & 7) == 0
        && f->y == FP(FLOOR))
        f->vy = -FROG_JUMP;
}

static void updateFrog(u16 i)
{
    Frog *f = &frogs[i];
    if (f->cooldown) f->cooldown--;
    if (f->human)
    {
        f->vx = 0;
        if (f->pad & BUTTON_LEFT) f->vx = -FROG_SPEED;
        if (f->pad & BUTTON_RIGHT) f->vx = FROG_SPEED;
        if ((f->pad & (BUTTON_UP | BUTTON_B)) && f->y == FP(FLOOR)) f->vy = -FROG_JUMP;
    }
    else if (state == ST_RALLY || (state == ST_SERVE && serving == i && stateTime > 50)) cpuControl(f, i);
    else f->vx = 0;

    f->x += f->vx;
    f->y += f->vy;
    f->vy += FROG_G;
    if (f->y >= FP(FLOOR))
    {
        f->y = FP(FLOOR);
        f->vy = 0;
    }
    const s32 min = FP(i ? NET_X + 18 : LEFT_WALL + 14);
    const s32 max = FP(i ? RIGHT_WALL - 14 : NET_X - 18);
    if (f->x < min) f->x = min;
    if (f->x > max) f->x = max;
}

static void drawAll(void)
{
    for (u16 i = 0; i < 2; i++)
    {
        // Sheet rows: idle, walk, jump, hit, cheer.
        Frog *f = &frogs[i];
        u16 anim = 0, frame = ((stateTime + i * 37) % 96) < 6;
        if ((state == ST_POINT || state == ST_OVER) && serving == i)
        {
            anim = 4;
            frame = (stateTime >> 3) & 1;
        }
        else if (f->cooldown > 4) anim = 3, frame = 0;
        else if (f->y != FP(FLOOR))
        {
            anim = 2;
            frame = f->vy > 0;
        }
        else if (f->vx && state != ST_PAUSE)
        {
            anim = 1;
            frame = (++f->walk >> 2) & 3;
        }
        SPR_setAnimAndFrame(f->spr, anim, frame);
        SPR_setPosition(f->spr, PX(f->x) - 16, PX(f->y) - 31);
    }
}

static void drawBall(Sprite *spr)
{
    SPR_setAnimAndFrame(spr, 0, (PX(bx) >> 3) & 3);
    SPR_setPosition(spr, PX(bx) - 12, PX(by) - 12);
}

static void startGame(bool two)
{
    frogs[0].human = TRUE;
    frogs[1].human = two;
    frogs[0].score = frogs[1].score = 0;
    serving = 0;
    enterState(ST_SERVE);
}

static void tick(void)
{
    const bool start1 = (frogs[0].pressed & BUTTON_START) != 0;
    const bool start2 = (frogs[1].pressed & BUTTON_START) != 0;
    stateTime++;

    if ((state == ST_SERVE || state == ST_RALLY) && (start1 || (frogs[1].human && start2)))
    {
        pausedState = state;
        enterState(ST_PAUSE);
        return;
    }

    switch (state)
    {
        case ST_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 13);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 13, 40);
            if (start1 || start2)
            {
                setRandomSeed(stateTime);
                startGame(start2 && !start1);
            }
            break;
        case ST_SERVE:
            updateFrog(0);
            updateFrog(1);
            // The rally starts when the server touches the hanging ball.
            headBall(serving);
            if (touches) state = ST_RALLY;
            break;
        case ST_RALLY:
            updateFrog(0);
            updateFrog(1);
            moveBall(&bx, &by, &bvx, &bvy);
            headBall(0);
            if (state == ST_RALLY) headBall(1);
            if (state == ST_RALLY && PX(by) >= FLOOR - BALL_R) rallyLost(PX(bx) < NET_X ? 0 : 1);
            break;
        case ST_POINT:
            // Let the hit pose run out while the winner celebrates.
            for (u16 i = 0; i < 2; i++)
            {
                if (frogs[i].cooldown) frogs[i].cooldown--;
                frogs[i].y = FP(FLOOR);
                frogs[i].vx = frogs[i].vy = 0;
            }
            if (stateTime > 80) enterState(ST_SERVE);
            break;
        case ST_OVER:
            if (stateTime > 400 || (stateTime > 60 && (start1 || start2))) enterState(ST_TITLE);
            break;
        case ST_PAUSE:
            if (start1 || start2)
            {
                state = pausedState;
                clearText();
            }
            break;
    }
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    SPR_init();
    PSG_reset();
    PAL_setPalette(PAL0, court.palette->data, CPU);
    PAL_setPalette(PAL1, spr_left.palette->data, CPU);
    PAL_setPalette(PAL2, spr_right.palette->data, CPU);
    PAL_setPalette(PAL3, spr_ball.palette->data, CPU);
    VDP_drawImageEx(BG_B, &court, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    VDP_setTextPriority(TRUE);

    frogs[0].spr = SPR_addSprite(&spr_left, 0, 0, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    frogs[1].spr = SPR_addSprite(&spr_right, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, TRUE));
    Sprite *ballSprite = SPR_addSprite(&spr_ball, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    SPR_setDepth(ballSprite, SPR_MIN_DEPTH);

    enterState(ST_TITLE);
    centred("NOGGIN VOLLEY", 0);

    while (TRUE)
    {
        for (u16 i = 0; i < 2; i++)
        {
            Frog *f = &frogs[i];
            f->pad = JOY_readJoypad(i ? JOY_2 : JOY_1);
            f->pressed = f->pad & ~f->previous;
            f->previous = f->pad;
        }
        tick();
        soundUpdate();
        drawAll();
        drawBall(ballSprite);
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
