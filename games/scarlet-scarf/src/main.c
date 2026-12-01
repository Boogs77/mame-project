// Scarlet Scarf - an original adventure platformer (movement prototype). Sega Mega Drive.
#include <genesis.h>

#include "resources.h"
#include "level.h"

#define FP(v) ((s32)(v) << 8) // positions are stored in 1/256 pixel
#define PX(v) ((s16)((v) >> 8))

#define CELL_W 32
#define ROW_H 64
static const s16 FLOOR_Y[3] = { 80, 144, 208 }; // must match tools/make_assets.py

#define RUN_V 640
#define STEP_V 150
#define LEAP_RUN_V 800
#define LEAP_STAND_V 520
#define LEAP_UP_V 900
#define GRAVITY 64
#define HANG_DROP 60 // feet below the ledge while hanging
#define HAND_X 8     // hands in front of the body while hanging
#define HEALTH 3

// animation rows in the hero sheet
enum { A_IDLE, A_RUN, A_STEP, A_LEAP, A_JUMPUP, A_HANG, A_CLIMB, A_LAND, A_FALL, A_DEAD };
typedef enum { S_TITLE, S_STAND, S_RUN, S_STEP, S_LEAP, S_JUMPUP, S_HANG, S_CLIMB, S_CLIMBDOWN,
               S_LAND, S_FALL, S_DEAD, S_WON } State;

State state;
u16 stateTime;
s32 heroX, heroY, heroVX, heroVY;
s16 facing; // 1 right, -1 left
u16 health;
static s16 row;              // floor the hero stands on or last left
static s16 ledgeX, ledgeRow; // edge being held
static s16 screen = -1;
static s32 checkX;
static s16 checkRow;
static u16 pad, pressed, previous;
static Sprite *hero;
static u16 sfxStep, sfxHurt, sfxWin;

static void soundUpdate(void)
{
    if (sfxStep)
    {
        sfxStep--;
        PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK2);
        PSG_setEnvelope(3, sfxStep ? 11 : 15);
    }
    if (sfxHurt)
    {
        sfxHurt--;
        PSG_setFrequency(0, 110 + sfxHurt * 6);
        PSG_setEnvelope(0, sfxHurt ? 3 : 15);
    }
    if (sfxWin)
    {
        sfxWin--;
        PSG_setFrequency(1, 520 + ((60 - sfxWin) / 12) * 130);
        PSG_setEnvelope(1, sfxWin ? 5 : 15);
    }
}

static char cellAt(s16 x, s16 r)
{
    if (x < 0 || x >= COLUMNS * CELL_W || r < 0 || r > 2) return ' ';
    return LEVEL[r][x / CELL_W];
}

static bool solid(s16 x, s16 r)
{
    return cellAt(x, r) != ' ';
}

static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void drawStatus(void)
{
    char line[40];
    sprintf(line, "HEALTH %s", health > 2 ? "***" : (health == 2 ? "** " : (health == 1 ? "*  " : "   ")));
    VDP_drawText(line, 1, 0);
    sprintf(line, "SCREEN %d OF %d", screen + 1, SCREEN_COUNT);
    VDP_drawText(line, 25, 0);
}

static void enter(State next)
{
    state = next;
    stateTime = 0;
}

static void showScreen(s16 n)
{
    screen = n;
    PAL_setPalette(PAL0, SCREEN_IMAGES[n]->palette->data, DMA);
    VDP_drawImageEx(BG_B, SCREEN_IMAGES[n], TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    drawStatus();
}

static void stand(void)
{
    heroVX = heroVY = 0;
    heroY = FP(FLOOR_Y[row]);
    enter(S_STAND);
}

static void restart(void)
{
    heroX = checkX;
    row = checkRow;
    health = HEALTH;
    for (u16 y = 10; y < 16; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    stand();
    drawStatus();
}

static void die(const char *why)
{
    health = 0;
    sfxHurt = 40;
    drawStatus();
    heroVX = heroVY = 0;
    enter(S_DEAD);
    centred(why, 11);
    centred("PRESS A", 13);
}

static void startGame(void)
{
    for (u16 y = 0; y < 28; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    facing = 1;
    checkX = FP(48);
    checkRow = 2;
    screen = -1;
    showScreen(0);
    restart();
}

static void startFall(s32 vx)
{
    heroVX = vx;
    heroVY = 0;
    enter(S_FALL);
}

// Is there an edge above and in front that the hands can reach?
static bool ledgeAbove(s16 *edge)
{
    const s16 x = PX(heroX);
    if (row == 0) return FALSE;
    const s16 column = x / CELL_W;
    // The wanted ledge starts at the next column boundary ahead.
    const s16 boundary = (facing > 0 ? column + 1 : column) * CELL_W;
    const s16 beyond = boundary + facing * 4, here = boundary - facing * 4;
    if (!solid(beyond, row - 1) || solid(here, row - 1)) return FALSE;
    *edge = boundary;
    return TRUE;
}

// ------------------------------------------------------------------ states
static void onGround(void)
{
    const bool left = (pad & BUTTON_LEFT) != 0, right = (pad & BUTTON_RIGHT) != 0;
    const s16 want = right ? 1 : (left ? -1 : 0);

    if (pressed & BUTTON_UP)
    {
        s16 edge;
        if (ledgeAbove(&edge))
        {
            // Step up to the right distance before jumping.
            ledgeX = edge;
            ledgeRow = row - 1;
            heroX = FP(edge - facing * HAND_X);
        }
        else ledgeRow = -1;
        enter(S_JUMPUP);
        return;
    }
    if (pressed & BUTTON_A)
    {
        heroVX = facing * (state == S_RUN ? LEAP_RUN_V : LEAP_STAND_V);
        heroVY = -LEAP_UP_V;
        enter(S_LEAP);
        return;
    }
    if ((pressed & BUTTON_DOWN) && row < 2)
    {
        // Lower yourself over the edge behind you.
        const s16 column = PX(heroX) / CELL_W;
        const s16 boundary = (facing > 0 ? column : column + 1) * CELL_W;
        if (!solid(boundary - facing * 4, row) && PX(heroX) - boundary < 24 && boundary - PX(heroX) < 24)
        {
            ledgeX = boundary;
            ledgeRow = row;
            enter(S_CLIMBDOWN);
            return;
        }
    }

    if (want)
    {
        facing = want;
        const bool careful = (pad & BUTTON_B) != 0;
        if (careful)
        {
            if (state != S_STEP) enter(S_STEP);
            // A careful step stops at the edge instead of going over.
            if (solid(PX(heroX) + facing * 6, row)) heroX += facing * STEP_V;
        }
        else
        {
            if (state != S_RUN) enter(S_RUN);
            // Running starts slower and builds up.
            const s32 v = stateTime < 8 ? RUN_V / 2 : RUN_V;
            heroX += facing * v;
            if (!(stateTime % 12)) sfxStep = 2;
        }
    }
    else if (state != S_STAND) enter(S_STAND);
}

static void touchGround(s32 fallenFrom)
{
    const s16 dropped = row - (s16)fallenFrom;
    if (cellAt(PX(heroX), row) == '^')
    {
        heroY = FP(FLOOR_Y[row]);
        die("THE SPIKES");
        return;
    }
    if (dropped >= 2)
    {
        heroY = FP(FLOOR_Y[row]);
        die("TOO HIGH A FALL");
        return;
    }
    heroY = FP(FLOOR_Y[row]);
    heroVX = heroVY = 0;
    sfxStep = 6;
    enter(S_LAND);
}

// Move through the air; TRUE when the feet reach a floor.
static bool airborne(void)
{
    const s16 before = PX(heroY);
    heroX += heroVX;
    heroY += heroVY;
    heroVY += GRAVITY;
    if (heroVY > 1800) heroVY = 1800;
    for (s16 r = 0; r < 3; r++)
    {
        if (before <= FLOOR_Y[r] && PX(heroY) >= FLOOR_Y[r] && heroVY > 0 && solid(PX(heroX), r))
        {
            const s16 from = row;
            row = r;
            touchGround(from);
            return TRUE;
        }
    }
    if (PX(heroY) > 236) die("INTO THE DARK");
    return FALSE;
}

static void update(void)
{
    stateTime++;
    // The torches flicker by cycling one colour of the palette.
    if (!(stateTime & 3))
    {
        static const u16 FLAME[3] = { 0x024E, 0x028E, 0x02CE };
        PAL_setColor(13, FLAME[(stateTime >> 2) % 3]);
    }
    switch (state)
    {
        case S_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 22);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 22, 40);
            if (pressed & (BUTTON_START | BUTTON_A)) startGame();
            return;

        case S_STAND:
        case S_RUN:
        case S_STEP:
            onGround();
            if ((state == S_STAND || state == S_RUN || state == S_STEP))
            {
                if (!solid(PX(heroX), row)) startFall(facing * (state == S_RUN ? RUN_V : 100));
                // Spikes only spare those who walk carefully.
                else if (state == S_RUN && cellAt(PX(heroX), row) == '^') die("THE SPIKES");
            }
            break;

        case S_LEAP:
            airborne();
            break;

        case S_FALL:
            airborne();
            break;

        case S_JUMPUP:
            if (stateTime >= 20)
            {
                if (ledgeRow >= 0)
                {
                    heroY = FP(FLOOR_Y[ledgeRow] + HANG_DROP);
                    enter(S_HANG);
                }
                else stand();
            }
            break;

        case S_HANG:
            if (stateTime > 8 && (pad & BUTTON_UP)) enter(S_CLIMB);
            else if (stateTime > 8 && (pressed & BUTTON_DOWN))
            {
                // Let go: down to the floor below, if there is one.
                row = ledgeRow;
                heroY = FP(FLOOR_Y[ledgeRow] + HANG_DROP);
                startFall(0);
            }
            break;

        case S_CLIMB:
            // Rise from the hang onto the ledge over 32 frames.
            heroY = FP(FLOOR_Y[ledgeRow] + HANG_DROP) - (FP(HANG_DROP) * min(stateTime, 32)) / 32;
            heroX = FP(ledgeX - facing * HAND_X) + (FP(facing * (HAND_X + 10)) * (s32)min(stateTime, 32)) / 32;
            if (stateTime >= 32)
            {
                row = ledgeRow;
                stand();
            }
            break;

        case S_CLIMBDOWN:
            if (stateTime == 1) heroX = FP(ledgeX + facing * 10);
            // The climb played backwards, ending in a hang facing the ledge.
            heroY = FP(FLOOR_Y[ledgeRow]) + (FP(HANG_DROP) * min(stateTime, 32)) / 32;
            heroX = FP(ledgeX + facing * 10) - (FP(facing * (10 + HAND_X)) * (s32)min(stateTime, 32)) / 32;
            if (stateTime >= 32) enter(S_HANG);
            break;

        case S_LAND:
            if (stateTime >= 10) stand();
            break;

        case S_DEAD:
            if (stateTime > 30 && (pressed & BUTTON_A)) restart();
            break;

        case S_WON:
            if (stateTime > 90 && (pressed & BUTTON_START))
            {
                for (u16 y = 0; y < 28; y++) VDP_clearTextBG(BG_A, 0, y, 40);
                enter(S_TITLE);
                SPR_setVisibility(hero, HIDDEN);
            }
            return;
    }

    if (heroX < FP(8)) heroX = FP(8);
    if (heroX > FP(COLUMNS * CELL_W - 8)) heroX = FP(COLUMNS * CELL_W - 8);

    // Flip screens; entering one sets the place to come back to.
    const s16 now = PX(heroX) / 320;
    if (now != screen && state != S_DEAD)
    {
        showScreen(now);
        if (state == S_RUN || state == S_STAND || state == S_STEP)
        {
            checkX = heroX + facing * FP(8);
            checkRow = row;
        }
    }
    // The exit door.
    if (state == S_STAND || state == S_RUN || state == S_STEP)
    {
        if (cellAt(PX(heroX), row) == 'E')
        {
            enter(S_WON);
            sfxWin = 60;
            centred("THE DOOR OPENS", 11);
            centred("END OF THE PROTOTYPE", 13);
        }
    }
}

static void draw(void)
{
    if (state == S_TITLE)
    {
        SPR_setVisibility(hero, HIDDEN);
        return;
    }
    u16 anim = A_IDLE, frame = (stateTime >> 5) & 1;
    s16 mirrored = facing < 0;
    switch (state)
    {
        case S_RUN: anim = A_RUN; frame = (stateTime >> 2) & 7; break;
        case S_STEP: anim = A_STEP; frame = (stateTime / 5) % 6; break;
        case S_LEAP: anim = A_LEAP; frame = min(stateTime / 4, 7); break;
        case S_JUMPUP: anim = A_JUMPUP; frame = min(stateTime / 4, 4); break;
        case S_HANG: anim = A_HANG; frame = (stateTime >> 4) & 3; break;
        case S_CLIMB: anim = A_CLIMB; frame = min(stateTime / 4, 7); break;
        case S_CLIMBDOWN: anim = A_CLIMB; frame = 7 - min(stateTime / 4, 7); break;
        case S_LAND: anim = A_LAND; frame = min(stateTime / 4, 2); break;
        case S_FALL: anim = A_FALL; frame = (stateTime >> 3) & 3; break;
        case S_DEAD: anim = A_DEAD; frame = 0; break;
        default: break;
    }
    SPR_setAnimAndFrame(hero, anim, frame);
    SPR_setHFlip(hero, mirrored);
    SPR_setPosition(hero, PX(heroX) - screen * 320 - 24, PX(heroY) - 62);
    SPR_setVisibility(hero, VISIBLE);
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    SPR_init();
    PSG_reset();
    VDP_setTextPriority(TRUE);
    PAL_setPalette(PAL1, spr_hero.palette->data, CPU);
    hero = SPR_addSprite(&spr_hero, -64, -64, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    SPR_setVisibility(hero, HIDDEN);

    PAL_setPalette(PAL0, screen0.palette->data, CPU);
    VDP_drawImageEx(BG_B, &screen0, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    centred("S C A R L E T   S C A R F", 8);
    centred("LEFT RIGHT RUN    B CAREFUL STEP", 14);
    centred("A LEAP    UP JUMP AND CLIMB", 16);
    centred("DOWN LOWER YOURSELF OR LET GO", 18);
    enter(S_TITLE);

    while (TRUE)
    {
        pad = JOY_readJoypad(JOY_1);
        pressed = pad & ~previous;
        previous = pad;
        update();
        draw();
        soundUpdate();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
