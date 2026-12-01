// Rooftop Rivals - two cats lob flower pots across the skyline. Sega Mega Drive.
// Take turns: choose angle and power, mind the wind.
#include <genesis.h>

#include "resources.h"

#define COLS 40
#define ROW0 3   // first tile row of the playfield, the rows above hold the text
#define ROWS 25
#define TOP (ROW0 * 8)
#define SCREEN_H 224
#define PLAY_TILE TILE_USER_INDEX
#define MAX_BUILDINGS 10
#define WIN_ROUNDS 3
#define CRATER 15
#define GRAVITY 20 // 1/256 pixel per frame per frame

#define FP(v) ((s32)(v) << 8)
#define PX(v) ((s16)((v) >> 8))

// Terrain palette: 1 sky, 2 star, 3 5 7 wall colours, 4 6 8 their shades,
// 9 lit window, 10 dark window, 11 broken edge, 15 text
static const u16 terrainPalette[16] = {
    RGB24_TO_VDPCOLOR(0x000020), RGB24_TO_VDPCOLOR(0x000040), RGB24_TO_VDPCOLOR(0xa0a0e0),
    RGB24_TO_VDPCOLOR(0x802020), RGB24_TO_VDPCOLOR(0x501010), RGB24_TO_VDPCOLOR(0x206080),
    RGB24_TO_VDPCOLOR(0x104050), RGB24_TO_VDPCOLOR(0x606060), RGB24_TO_VDPCOLOR(0x404040),
    RGB24_TO_VDPCOLOR(0xf0e060), RGB24_TO_VDPCOLOR(0x202020), RGB24_TO_VDPCOLOR(0xc08040),
    0, 0, 0, RGB24_TO_VDPCOLOR(0xffffff)
};

// sin(0..90 degrees) * 256
static const s16 SINE[91] = {
    0, 4, 9, 13, 18, 22, 27, 31, 36, 40, 44, 49, 53,
    58, 62, 66, 71, 75, 79, 83, 88, 92, 96, 100, 104, 108,
    112, 116, 120, 124, 128, 132, 136, 139, 143, 147, 150, 154, 158,
    161, 165, 168, 171, 175, 178, 181, 184, 187, 190, 193, 196, 199,
    202, 204, 207, 210, 212, 215, 217, 219, 222, 224, 226, 228, 230,
    232, 234, 236, 237, 239, 241, 242, 243, 245, 246, 247, 248, 249,
    250, 251, 252, 253, 254, 254, 255, 255, 255, 256, 256, 256, 256,
};

typedef enum { ST_TITLE, ST_AIM, ST_WINDUP, ST_FLY, ST_BURST, ST_ROUND, ST_OVER } State;

typedef struct
{
    s16 x, y; // middle of the feet
    s16 angle, power;
    u8 wins, human;
    Sprite *spr;
} Cat;

typedef struct
{
    s16 x, w, top;
    u8 colour;
} Building;

State state;
u16 stateTime;
Cat cats[2];
u16 turn, hitCat;
s16 wind; // sideways pull, 1/256 pixel per frame per frame
static Building buildings[MAX_BUILDINGS];
static u16 buildingCount;
static u8 solid[SCREEN_H][COLS]; // one bit per pixel
static u32 tileBuffer[8];
static u8 owner[COLS * 8]; // building under each pixel column
static s32 potX, potY, potVX, potVY;
static s16 burstX, burstY;
static u16 flightTime;
static u16 pad[2], pressed[2], previous[2], held;
static Sprite *sprPot, *sprBurst, *sprMoon;
static s16 cpuAngle, cpuPower, cpuLastMiss;
static u16 sfxThrow, sfxCrash;

static void soundUpdate(void)
{
    if (sfxThrow)
    {
        sfxThrow--;
        PSG_setFrequency(0, 900 - sfxThrow * 30);
        PSG_setEnvelope(0, sfxThrow ? 8 : 15);
    }
    if (sfxCrash)
    {
        sfxCrash--;
        PSG_setNoise(PSG_NOISE_TYPE_WHITE, PSG_NOISE_FREQ_CLOCK8);
        PSG_setEnvelope(3, sfxCrash ? 14 - (sfxCrash >> 1) : 15);
    }
}

// ------------------------------------------------------------------ skyline
static bool isSolid(s16 x, s16 y)
{
    if (x < 0 || x >= COLS * 8 || y < 0 || y >= SCREEN_H) return FALSE;
    return (solid[y][x >> 3] >> (7 - (x & 7))) & 1;
}

static void clearSolid(s16 x, s16 y)
{
    if (x < 0 || x >= COLS * 8 || y < 0 || y >= SCREEN_H) return;
    solid[y][x >> 3] &= ~(0x80 >> (x & 7));
}

static const Building *buildingAt(s16 x)
{
    return &buildings[owner[x]];
}

static u16 colourAt(s16 x, s16 y)
{
    if (!isSolid(x, y)) return 1;
    const Building *b = buildingAt(x);
    const u16 base = 3 + b->colour * 2;
    // Broken edges of a crater show bare brick.
    if (y > b->top && x > b->x && x < b->x + b->w - 1
        && (!isSolid(x, y - 1) || !isSolid(x - 1, y) || !isSolid(x + 1, y)))
        return 11;
    return base;
}

// Eight pixels of an undamaged wall. A building always starts on a tile column.
static u32 wallLine(u16 col, s16 y)
{
    const Building *b = buildingAt(col * 8);
    const u16 base = 3 + b->colour * 2;
    const s16 dy = y - b->top;
    const s16 dx0 = col * 8 - b->x;
    const bool windows = dy >= 7 && ((dy - 7) % 12) < 6;
    const u16 floor = windows ? (dy - 7) / 12 : 0;
    u32 line = 0;
    for (s16 dx = dx0; dx < dx0 + 8; dx++)
    {
        u16 c = base;
        if (dx == 1 || dx == b->w - 2 || dy < 3) c = base + 1;
        else if (windows && dx >= 3 && dx < b->w - 3 && ((dx - 3) & 7) < 4)
            c = ((((dx - 3) >> 3) * 5 + floor * 3 + (b->x >> 3)) & 3) ? 9 : 10;
        line = (line << 4) | c;
    }
    return line;
}

static void drawTile(u16 col, u16 row)
{
    const s16 x0 = col * 8, y0 = (row + ROW0) * 8;
    // One star for most columns, at a fixed place in the upper sky.
    const s16 starY = ((col * 37) % 80) + 28;
    for (u16 y = 0; y < 8; y++)
    {
        const s16 sy = y0 + y;
        const u8 mask = solid[sy][col];
        u32 line = 0x11111111;
        if (!mask)
        {
            if (sy == starY && (col & 3) != 3) line = 0x11111111 + (1UL << (((col * 5) & 7) * 4));
        }
        else if ((mask == 0xFF || mask == 0x7F || mask == 0xFE) && solid[sy - 1][col] == mask
                 && sy >= buildingAt(x0)->top)
        {
            line = wallLine(col, sy);
            // The one pixel gap between buildings stays sky.
            if (mask == 0x7F) line = (line & 0x0FFFFFFF) | 0x10000000;
            if (mask == 0xFE) line = (line & 0xFFFFFFF0) | 0x00000001;
        }
        else
        {
            line = 0;
            for (u16 x = 0; x < 8; x++) line = (line << 4) | colourAt(x0 + x, sy);
        }
        tileBuffer[y] = line;
    }
    VDP_loadTileData(tileBuffer, PLAY_TILE + row * COLS + col, 1, CPU);
}

static void buildCity(void)
{
    memset(solid, 0, sizeof(solid));
    buildingCount = 0;
    s16 x = 0;
    s16 height = 60 + (random() % 60);
    while (x < COLS * 8 && buildingCount < MAX_BUILDINGS)
    {
        Building *b = &buildings[buildingCount];
        s16 w = 32 + (random() % 3) * 8;
        if (x + w > COLS * 8 - 32 || buildingCount == MAX_BUILDINGS - 1) w = COLS * 8 - x;
        height += (s16)(random() % 61) - 30;
        if (height < 32) height = 32;
        if (height > 128) height = 128;
        b->x = x;
        b->w = w;
        b->top = SCREEN_H - height;
        b->colour = random() % 3;
        for (s16 px = x; px < x + w; px++) owner[px] = buildingCount;
        // Fill whole bytes; leave one pixel of sky on each side.
        const u16 first = x >> 3, last = ((x + w) >> 3) - 1;
        for (u16 col = first; col <= last; col++)
        {
            const u8 mask = col == first ? 0x7F : (col == last ? 0xFE : 0xFF);
            for (s16 py = b->top; py < SCREEN_H; py++) solid[py][col] = mask;
        }
        x += w;
        buildingCount++;
    }
    for (u16 row = 0; row < ROWS; row++)
        for (u16 col = 0; col < COLS; col++) drawTile(col, row);
}

static void crater(s16 cx, s16 cy)
{
    for (s16 y = -CRATER; y <= CRATER; y++)
        for (s16 x = -CRATER; x <= CRATER; x++)
            if (x * x + y * y <= CRATER * CRATER) clearSolid(cx + x, cy + y);

    const s16 c0 = max(0, (cx - CRATER - 1) >> 3), c1 = min(COLS - 1, (cx + CRATER + 1) >> 3);
    const s16 r0 = max(0, ((cy - CRATER - 1) >> 3) - ROW0), r1 = min(ROWS - 1, ((cy + CRATER + 1) >> 3) - ROW0);
    for (s16 row = r0; row <= r1; row++)
        for (s16 col = c0; col <= c1; col++) drawTile(col, row);
}

// ------------------------------------------------------------------ text
static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void drawStatus(void)
{
    char line[48];
    VDP_clearTextBG(BG_A, 0, 0, 40);
    VDP_clearTextBG(BG_A, 0, 1, 40);
    VDP_drawText(cats[1].human ? "GINGER" : "YOU", 1, 0);
    VDP_drawText(cats[1].human ? "SMOKE" : "CPU", cats[1].human ? 34 : 36, 0);
    sprintf(line, "%u - %u", cats[0].wins, cats[1].wins);
    centred(line, 0);
    const s16 w = wind;
    if (!w) centred("NO WIND", 1);
    else
    {
        sprintf(line, "WIND %s %u", w > 0 ? ">>>" : "<<<", (w > 0 ? w : -w));
        centred(line, 1);
    }
}

static void drawAim(void)
{
    char line[48];
    const Cat *c = &cats[turn];
    VDP_clearTextBG(BG_A, 0, 2, 40);
    sprintf(line, "ANGLE %02d  POWER %03d", c->angle, c->power);
    VDP_drawText(line, turn ? 20 : 1, 2);
}

// ------------------------------------------------------------------ flow
static void catPose(u16 i, u16 anim, u16 frame)
{
    SPR_setAnimAndFrame(cats[i].spr, anim, frame);
}

static void enterState(State next);

static void newRound(void)
{
    buildCity();
    for (u16 i = 0; i < 2; i++)
    {
        const u16 index = i ? buildingCount - 2 : 1;
        const Building *b = &buildings[index];
        cats[i].x = b->x + b->w / 2;
        cats[i].y = b->top;
        cats[i].angle = 45;
        cats[i].power = 60;
        SPR_setPosition(cats[i].spr, cats[i].x - 12, cats[i].y - 24);
        SPR_setVisibility(cats[i].spr, VISIBLE);
        catPose(i, 0, 0);
    }
    wind = (s16)(random() % 11) - 5;
    cpuAngle = 40 + (random() % 20);
    cpuPower = 50 + (random() % 20);
    cpuLastMiss = 0;
    SPR_setPosition(sprMoon, 148, TOP + 6);
    SPR_setVisibility(sprMoon, VISIBLE);
    SPR_setAnimAndFrame(sprMoon, 0, 0);
    drawStatus();
}

static void enterState(State next)
{
    state = next;
    stateTime = 0;
    switch (next)
    {
        case ST_TITLE:
            buildCity();
            for (u16 y = 0; y < 3; y++) VDP_clearTextBG(BG_A, 0, y, 40);
            for (u16 i = 0; i < 2; i++) SPR_setVisibility(cats[i].spr, HIDDEN);
            SPR_setVisibility(sprPot, HIDDEN);
            SPR_setVisibility(sprBurst, HIDDEN);
            SPR_setVisibility(sprMoon, HIDDEN);
            centred("R O O F T O P   R I V A L S", 5);
            centred("START ON PAD 1: ONE PLAYER", 8);
            centred("START ON PAD 2: TWO PLAYERS", 10);
            centred("UP DOWN  ANGLE", 13);
            centred("LEFT RIGHT  POWER", 14);
            centred("A  THROW", 15);
            break;
        case ST_AIM:
            catPose(turn, 0, 0);
            drawAim();
            break;
        case ST_ROUND:
        {
            const u16 winner = hitCat ^ 1;
            cats[winner].wins++;
            catPose(winner, 3, 0);
            catPose(hitCat, 4, 0);
            drawStatus();
            VDP_clearTextBG(BG_A, 0, 2, 40);
            centred(winner ? "SMOKE SCORES" : "GINGER SCORES", 2);
            break;
        }
        case ST_OVER:
        {
            const u16 winner = cats[1].wins > cats[0].wins;
            VDP_clearTextBG(BG_A, 0, 2, 40);
            if (cats[1].human) centred(winner ? "SMOKE WINS THE ROOFS" : "GINGER WINS THE ROOFS", 2);
            else centred(winner ? "THE CPU WINS" : "YOU WIN THE ROOFS", 2);
            break;
        }
        default:
            break;
    }
}

static void startGame(bool two)
{
    for (u8 y = 0; y < 28; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    cats[0].human = TRUE;
    cats[1].human = two;
    cats[0].wins = cats[1].wins = 0;
    turn = 0;
    newRound();
    enterState(ST_AIM);
}

static void launchPot(void)
{
    const Cat *c = &cats[turn];
    const s16 direction = turn ? -1 : 1;
    // power 1..150 gives up to about 9 pixels per frame
    const s32 speed = (s32)c->power * 15;
    const s32 cosine = SINE[90 - c->angle];
    const s32 sine = SINE[c->angle];
    potX = FP(c->x + direction * 10);
    potY = FP(c->y - 22);
    potVX = direction * ((speed * cosine) >> 8);
    potVY = -((speed * sine) >> 8);
    flightTime = 0;
    sfxThrow = 20;
    SPR_setVisibility(sprPot, VISIBLE);
}

static bool touches(const Cat *c, s16 x, s16 y)
{
    return x > c->x - 10 && x < c->x + 10 && y > c->y - 22 && y <= c->y;
}

static void burstAt(s16 x, s16 y)
{
    burstX = x;
    burstY = y;
    sfxCrash = 28;
    crater(x, y);
    SPR_setVisibility(sprPot, HIDDEN);
    SPR_setPosition(sprBurst, x - 16, y - 16);
    SPR_setVisibility(sprBurst, VISIBLE);
    // A near miss still counts if the cat is inside the blast.
    hitCat = 2;
    for (u16 i = 0; i < 2; i++)
    {
        const s16 dx = cats[i].x - x, dy = cats[i].y - 10 - y;
        if (dx * dx + dy * dy < (CRATER + 6) * (CRATER + 6)) hitCat = i;
    }
    // The CPU remembers whether it fell short or went long.
    if (turn == 1) cpuLastMiss = x > cats[0].x ? 1 : -1; // 1 short, -1 long
    enterState(ST_BURST);
}

static void flyPot(void)
{
    // Two half steps, so that thin walls are not skipped.
    flightTime++;
    for (u16 step = 0; step < 2; step++)
    {
        potX += potVX >> 1;
        potY += potVY >> 1;
        const s16 x = PX(potX), y = PX(potY);
        for (u16 i = 0; i < 2; i++)
        {
            // The thrower is safe for the first moments of the flight.
            if ((i != turn || flightTime > 20) && touches(&cats[i], x, y))
            {
                burstAt(x, y);
                return;
            }
        }
        if (isSolid(x, y))
        {
            burstAt(x, y);
            return;
        }
        if (x < -8 || x > COLS * 8 + 8 || y >= SCREEN_H)
        {
            SPR_setVisibility(sprPot, HIDDEN);
            if (turn == 1) cpuLastMiss = x > cats[0].x ? 1 : -1;
            turn ^= 1;
            enterState(ST_AIM);
            return;
        }
        if (x > 148 && x < 172 && y > TOP + 6 && y < TOP + 30) SPR_setAnimAndFrame(sprMoon, 0, 1);
    }
    potVX += wind;
    potVY += GRAVITY;
    SPR_setAnimAndFrame(sprPot, 0, (flightTime >> 2) & 3);
    SPR_setPosition(sprPot, PX(potX) - 8, PX(potY) - 8);
    // Above the screen the pot is out of sight but still flying.
    SPR_setVisibility(sprPot, PX(potY) > -8 ? VISIBLE : HIDDEN);
}

static void cpuThink(void)
{
    Cat *c = &cats[1];
    if (stateTime == 1 && cpuLastMiss)
    {
        // More power after a short throw, less after a long one.
        const s16 correction = 3 + (random() % 6);
        cpuPower += cpuLastMiss * correction;
        // A short throw may have hit a tall building: aim a little higher.
        if (cpuLastMiss > 0 && !(random() % 3)) cpuAngle += 4 + (random() % 6);
        if (cpuLastMiss < 0 && !(random() % 4)) cpuAngle -= 3;
        cpuPower = clamp(cpuPower, 30, 140);
        cpuAngle = clamp(cpuAngle, 25, 75);
    }
    if (stateTime > 20 && (stateTime & 1))
    {
        if (c->angle != cpuAngle) c->angle += c->angle < cpuAngle ? 1 : -1;
        else if (c->power != cpuPower) c->power += c->power < cpuPower ? 1 : -1;
        else if (stateTime > 90) enterState(ST_WINDUP);
        if (state == ST_AIM) drawAim();
    }
}

static void aimUpdate(void)
{
    Cat *c = &cats[turn];
    SPR_setAnimAndFrame(c->spr, 0, (stateTime % 90) < 6);
    SPR_setAnimAndFrame(sprMoon, 0, 0);
    if (!c->human)
    {
        cpuThink();
        return;
    }
    const u16 p = pad[turn];
    const u16 directions = p & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT);
    held = directions ? held + 1 : 0;
    // One step per press, then repeat while held.
    if (directions && (held == 1 || (held > 18 && !(held & 2))))
    {
        if (p & BUTTON_UP) c->angle++;
        if (p & BUTTON_DOWN) c->angle--;
        if (p & BUTTON_RIGHT) c->power++;
        if (p & BUTTON_LEFT) c->power--;
        c->angle = clamp(c->angle, 0, 90);
        c->power = clamp(c->power, 1, 150);
        drawAim();
    }
    if (pressed[turn] & BUTTON_A) enterState(ST_WINDUP);
}

static void tick(void)
{
    const bool start1 = (pressed[0] & BUTTON_START) != 0;
    const bool start2 = (pressed[1] & BUTTON_START) != 0;
    stateTime++;

    switch (state)
    {
        case ST_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 18);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 18, 40);
            if (start1 || start2)
            {
                setRandomSeed(stateTime);
                startGame(start2 && !start1);
            }
            break;
        case ST_AIM:
            aimUpdate();
            break;
        case ST_WINDUP:
            if (stateTime == 1) catPose(turn, 1, 0);
            if (stateTime == 14)
            {
                catPose(turn, 2, 0);
                launchPot();
                enterState(ST_FLY);
            }
            break;
        case ST_FLY:
            if (stateTime == 14) catPose(turn, 0, 0);
            flyPot();
            break;
        case ST_BURST:
            SPR_setAnimAndFrame(sprBurst, 0, min(3, stateTime / 7));
            if (stateTime >= 30)
            {
                SPR_setVisibility(sprBurst, HIDDEN);
                if (hitCat < 2) enterState(ST_ROUND);
                else
                {
                    turn ^= 1;
                    enterState(ST_AIM);
                }
            }
            break;
        case ST_ROUND:
        {
            const u16 winner = hitCat ^ 1;
            catPose(winner, 3, 0);
            SPR_setPosition(cats[winner].spr, cats[winner].x - 12, cats[winner].y - 24 - ((stateTime >> 3) & 1) * 3);
            if (stateTime > 150)
            {
                if (cats[winner].wins >= WIN_ROUNDS) enterState(ST_OVER);
                else
                {
                    // The one who was hit throws first in the next round.
                    turn = hitCat;
                    VDP_clearTextBG(BG_A, 0, 2, 40);
                    newRound();
                    enterState(ST_AIM);
                }
            }
            break;
        }
        case ST_OVER:
            if (stateTime > 400 || (stateTime > 60 && (start1 || start2))) enterState(ST_TITLE);
            break;
    }
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    // The skyline needs 1000 tiles, so keep the sprite engine small.
    SPR_initEx(160);
    PSG_reset();
    PAL_setPalette(PAL0, terrainPalette, CPU);
    PAL_setPalette(PAL1, spr_cat1.palette->data, CPU);
    PAL_setPalette(PAL2, spr_cat2.palette->data, CPU);
    PAL_setPalette(PAL3, spr_pot.palette->data, CPU);
    VDP_setTextPriority(TRUE);

    for (u16 row = 0; row < ROWS; row++)
        for (u16 col = 0; col < COLS; col++)
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, PLAY_TILE + row * COLS + col),
                             col, row + ROW0);
    // The rows above the playfield are plain sky.
    memset(tileBuffer, 0x11, sizeof(tileBuffer));
    VDP_loadTileData(tileBuffer, PLAY_TILE + ROWS * COLS, 1, CPU);
    VDP_fillTileMapRect(BG_B, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, PLAY_TILE + ROWS * COLS), 0, 0, COLS, ROW0);

    cats[0].spr = SPR_addSprite(&spr_cat1, -32, -32, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
    cats[1].spr = SPR_addSprite(&spr_cat2, -32, -32, TILE_ATTR(PAL2, FALSE, FALSE, TRUE));
    sprPot = SPR_addSprite(&spr_pot, -32, -32, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    sprBurst = SPR_addSprite(&spr_burst, -32, -32, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    // The moon is drawn with the same colours as the pot.
    sprMoon = SPR_addSprite(&spr_moon, -32, -32, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    SPR_setDepth(sprBurst, SPR_MIN_DEPTH);

    enterState(ST_TITLE);

    while (TRUE)
    {
        for (u16 i = 0; i < 2; i++)
        {
            pad[i] = JOY_readJoypad(i ? JOY_2 : JOY_1);
            pressed[i] = pad[i] & ~previous[i];
            previous[i] = pad[i];
        }
        tick();
        soundUpdate();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
