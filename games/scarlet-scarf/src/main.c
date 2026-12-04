// Scarlet Scarf - an original adventure platformer (movement prototype). Sega Mega Drive.
#include <genesis.h>

#include "resources.h"
#include "level.h"
#include "anim.h"

#define FP(v) ((s32)(v) << 8) // positions are stored in 1/256 pixel
#define PX(v) ((s16)((v) >> 8))

#define CELL_W 32
#define ROW_H 64
static const s16 FLOOR_Y[3] = { 80, 144, 208 }; // must match tools/make_assets.py

// Speeds in 1/256 pixel per frame.
#define RUN_V 448
#define STEP_V 150
#define LEAP_RUN_V 800
#define LEAP_STAND_V 520
#define LEAP_UP_V 900
#define GRAVITY 64

// Timings in frames (60 per second). The frame counts of the matching
// animations are in tools/animations.py.
#define START_COMMIT 12 // a tap shorter than this makes a single step
#define START_TIME 24   // from standing to full speed
#define ONESTEP_TIME 22 // how a single step ends
#define BRAKE 22        // speed lost per frame while skidding
#define STOP_SETTLE 4   // still frames after a skid
#define TURN_TIME 16    // turning round on the spot
#define RUNTURN_TIME 32 // skid, turn and push off
#define RUNTURN_FLIP 26
#define PREP_TIME 8     // crouch before a standing leap
#define LAND_TIME 16
#define RUNLAND_TIME 12
#define HARDLAND_TIME 54
#define JUMPUP_TIME 24
#define CLIMB_TIME 48
#define LEAP_BUFFER 8   // an early press of A still counts for this long
#define DUCK_TIME 10    // going down into a crouch, and getting up
#define CRAWL_V 110
#define CRAWL_CYCLE (20 * 256)
#define CATCH_PULL 8    // frames to settle the hands on a ledge caught in the air
#define CATCH_TIME 18   // and to stop swinging
// A ledge can be caught while the feet are this far below it, with the edge this near.
#define CATCH_TOP 8
#define CATCH_BOTTOM 40
#define CATCH_BEHIND 8
#define CATCH_AHEAD 14

#define HANG_DROP 60 // feet below the ledge while hanging
#define HAND_X 8     // hands in front of the body while hanging
#define HEALTH 3
#define FLAKES 20

// animation rows in the hero sheet, as built by tools/animations.py
enum { A_IDLE, A_RUN, A_STEP, A_LEAP, A_JUMPUP, A_HANG, A_CLIMB, A_LAND, A_FALL, A_DEAD,
       A_START, A_ONESTEP, A_STOP, A_TURN, A_RUNTURN, A_PREP, A_HARDLAND, A_RUNLEAP, A_CATCH, A_DUCK, A_CROUCH, A_CRAWL };
typedef enum { S_TITLE, S_STAND, S_RUN, S_STEP, S_LEAP, S_JUMPUP, S_HANG, S_CLIMB, S_CLIMBDOWN,
               S_LAND, S_FALL, S_DEAD, S_WON,
               S_START, S_ONESTEP, S_STOP, S_TURN, S_RUNTURN, S_PREP, S_HARDLAND, S_CATCH, S_DUCK, S_CROUCH, S_CRAWL, S_RISE } State;

// Not static, so that test scripts can find them in out/symbol.txt.
State state;
u16 stateTime;
s32 heroX, heroY, heroVX, heroVY;
s32 speed;  // along the ground, in the direction faced
s16 facing; // 1 right, -1 left
s16 row;    // floor the hero stands on or last left
u16 health;
static s16 ledgeX, ledgeRow; // edge being held
static s32 jumpFromX, jumpToX;
static s32 catchFromX, catchFromY;
static u16 leapWanted;       // frames left of a buffered press of A
static bool runningLeap;
static s32 runPhase, stepPhase; // ground covered in the current cycle, so the feet do not slide
static s16 screen = -1;
static s32 checkX;
static s16 checkRow;
static bool checkWanted;     // a new screen: remember the first safe spot
static u16 pad, pressed, previous;
static Sprite *hero;
static Sprite *decor[DECOR_PER_SCREEN];
static Sprite *flakes[FLAKES];
static s16 flakeX[FLAKES], flakeY[FLAKES];
static u16 snowTime;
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

// A floor with a slab hanging low over it: only for those who crawl.
static bool low(s16 x, s16 r)
{
    return cellAt(x, r) == '_';
}

// Would the body run into a slab just ahead?
static bool slabAhead(void)
{
    return low(PX(heroX) + facing * 8, row) && !low(PX(heroX), row);
}

static bool underSlab(void)
{
    const s16 x = PX(heroX);
    return low(x - 8, row) || low(x, row) || low(x + 8, row);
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

// The scenery behind the hero. A courtyard screen has the far night on one plane (PAL2) and
// the walkways on the other (PAL0, shared with the text); the other screens have one picture.
static void drawScenery(s16 n, bool front)
{
    const Image *far = SCREEN_IMAGES[n], *near = front ? NEAR_IMAGES[n] : NULL;
    const bool courtyard = NEAR_IMAGES[n] != NULL;
    const u16 farPal = courtyard ? PAL2 : PAL0;
    VDP_clearPlane(BG_A, TRUE);
    PAL_setPalette(farPal, far->palette->data, DMA);
    if (courtyard)
    {
        PAL_setPalette(PAL0, NEAR_IMAGES[n]->palette->data, DMA);
        PAL_setColor(0, 0);
    }
    VDP_drawImageEx(BG_B, far, TILE_ATTR_FULL(farPal, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
    if (near)
        VDP_drawImageEx(BG_A, near,
                        TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX + far->tileset->numTile),
                        0, 0, FALSE, TRUE);
}

// Flames, banners and snow of the screen shown.
static void placeDecor(s16 n)
{
    u16 used = 0;
    for (u16 i = 0; i < DECOR_COUNT && used < DECOR_PER_SCREEN; i++)
    {
        if (DECOR[i][0] != n) continue;
        const SpriteDefinition *kind = DECOR[i][1] ? &spr_banner : &spr_flame;
        SPR_setDefinition(decor[used], kind);
        SPR_setPosition(decor[used], DECOR[i][2], DECOR[i][3]);
        SPR_setVisibility(decor[used], VISIBLE);
        used++;
    }
    while (used < DECOR_PER_SCREEN) SPR_setVisibility(decor[used++], HIDDEN);
    const bool snowing = n >= 0 && NEAR_IMAGES[n] != NULL;
    for (u16 i = 0; i < FLAKES; i++) SPR_setVisibility(flakes[i], snowing ? VISIBLE : HIDDEN);
}

static void snow(void)
{
    if (screen < 0 || !NEAR_IMAGES[screen]) return;
    snowTime++;
    for (u16 i = 0; i < FLAKES; i++)
    {
        // Large flakes fall faster; all of them sway a little.
        if ((i & 1) || (snowTime & 1)) flakeY[i]++;
        if (!((snowTime + i * 5) & 15)) flakeX[i] += ((snowTime + i * 5) & 64) ? 1 : -1;
        if (flakeY[i] >= 224) flakeY[i] = -8;
        flakeX[i] = (flakeX[i] + 320) % 320;
        SPR_setPosition(flakes[i], flakeX[i], flakeY[i]);
    }
}

static void showScreen(s16 n)
{
    screen = n;
    drawScenery(n, TRUE);
    placeDecor(n);
    drawStatus();
}

static void stand(void)
{
    speed = heroVX = heroVY = 0;
    heroY = FP(FLOOR_Y[row]);
    enter(S_STAND);
}

static void restart(void)
{
    heroX = checkX;
    row = checkRow;
    health = HEALTH;
    leapWanted = 0;
    checkWanted = FALSE;
    stand();
    // Drawing the screen again also wipes the message of the fall.
    showScreen(PX(heroX) / 320);
}

static void die(const char *why)
{
    health = 0;
    sfxHurt = 40;
    drawStatus();
    speed = heroVX = heroVY = 0;
    enter(S_DEAD);
    centred(why, 11);
    centred("PRESS A", 13);
}

static void startGame(void)
{
    facing = 1;
    checkX = FP(48);
    checkRow = 2;
    screen = -1;
    restart();
}

static void startFall(s32 vx)
{
    heroVX = vx;
    heroVY = 0;
    speed = 0;
    leapWanted = 0;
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
    if (!solid(beyond, row - 1) || low(beyond, row - 1) || solid(here, row - 1)) return FALSE;
    *edge = boundary;
    return TRUE;
}

// -1 left, 1 right, 0 neither.
static s16 wanted(void)
{
    return (pad & BUTTON_RIGHT) ? 1 : ((pad & BUTTON_LEFT) ? -1 : 0);
}

static void leap(bool fromRun)
{
    leapWanted = 0;
    runningLeap = fromRun;
    heroVX = facing * (fromRun ? LEAP_RUN_V : LEAP_STAND_V);
    heroVY = -LEAP_UP_V;
    speed = 0;
    sfxStep = 3;
    enter(S_LEAP);
}

static void prepareLeap(void)
{
    leapWanted = 0;
    speed = 0;
    enter(S_PREP);
}

static void startRun(void)
{
    speed = 0;
    enter(S_START);
}

static void skid(void)
{
    enter(S_STOP);
}

// ------------------------------------------------------------------ states
// Standing still or walking carefully: free to start any move.
static void onFeet(void)
{
    const s16 want = wanted();
    const bool careful = (pad & BUTTON_B) != 0;
    speed = 0;

    if (pressed & BUTTON_UP)
    {
        s16 edge;
        jumpFromX = jumpToX = heroX;
        if (ledgeAbove(&edge))
        {
            // Move to the right distance while crouching for the jump.
            ledgeX = edge;
            ledgeRow = row - 1;
            jumpToX = FP(edge - facing * HAND_X);
        }
        else ledgeRow = -1;
        enter(S_JUMPUP);
        return;
    }
    if (leapWanted)
    {
        if (want) facing = want;
        prepareLeap();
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
    // Away from an edge behind, down means getting low.
    if (pad & BUTTON_DOWN)
    {
        enter(S_DUCK);
        return;
    }

    if (want && want != facing) enter(S_TURN);
    else if (want && careful)
    {
        if (state != S_STEP)
        {
            enter(S_STEP);
            stepPhase = 0;
        }
        // A careful step stops at the edge instead of going over.
        if (solid(PX(heroX) + facing * 6, row) && !slabAhead())
        {
            heroX += facing * STEP_V;
            stepPhase = (stepPhase + STEP_V) % STEP_CYCLE;
        }
    }
    else if (want && !slabAhead()) startRun();
    else if (state != S_STAND) enter(S_STAND);
}

// The moves along the ground that carry the hero by their own momentum.
static void onTheMove(void)
{
    const bool onward = wanted() == facing;
    const bool back = wanted() == -facing;

    switch (state)
    {
        case S_START:
            // The stick often reaches sideways a moment before up or down.
            if (stateTime <= 4 && (pressed & (BUTTON_UP | BUTTON_DOWN)))
            {
                stand();
                onFeet();
                return;
            }
            if (leapWanted)
            {
                if (stateTime > START_COMMIT) leap(TRUE);
                else prepareLeap();
                return;
            }
            // Half speed over the first part, full speed at the end.
            speed = (s32)RUN_V * min(stateTime, START_TIME) / START_TIME;
            if (stateTime == START_COMMIT && !onward) enter(S_ONESTEP);
            else if (stateTime > START_COMMIT && !onward) skid();
            else if (stateTime >= START_TIME) enter(S_RUN);
            break;

        case S_ONESTEP:
            speed = (s32)(RUN_V / 2) * (ONESTEP_TIME - min(stateTime, ONESTEP_TIME)) / ONESTEP_TIME;
            if (stateTime >= ONESTEP_TIME) stand();
            break;

        case S_RUN:
            if (leapWanted)
            {
                leap(TRUE);
                return;
            }
            if (stateTime == 1) runPhase = 0;
            else runPhase = (runPhase + RUN_V) % RUN_CYCLE;
            speed = RUN_V;
            if (back) enter(S_RUNTURN);
            else if (!onward) skid();
            // A foot comes down twice in every cycle.
            else if (runPhase % (RUN_CYCLE / 2) < RUN_V) sfxStep = 2;
            break;

        case S_STOP:
            if (speed > 0)
            {
                speed = max(speed - BRAKE, 0);
                if (!(stateTime & 3)) sfxStep = 2;
                // stateTime counts the settling frames once the skid is over.
                if (!speed) stateTime = 0;
            }
            else if (stateTime >= STOP_SETTLE) stand();
            break;

        case S_RUNTURN:
            speed = max(speed - BRAKE, 0);
            if (speed && !(stateTime & 3)) sfxStep = 2;
            if (stateTime == RUNTURN_FLIP) facing = -facing;
            if (stateTime >= RUNTURN_TIME)
            {
                if (wanted() == facing)
                {
                    // Already pushing off: skip straight to the second part of the start.
                    startRun();
                    stateTime = START_COMMIT;
                    speed = RUN_V / 2;
                }
                else stand();
            }
            break;

        default:
            break;
    }
}

static bool moving(void)
{
    return state == S_START || state == S_ONESTEP || state == S_RUN || state == S_STOP || state == S_RUNTURN;
}

static bool grounded(void)
{
    return state == S_STAND || state == S_STEP || state == S_TURN || moving()
           || (state >= S_DUCK && state <= S_RISE);
}

// Carry the hero along the floor, then see what is under the feet.
static void ground(void)
{
    heroX += facing * speed;
    if (speed && slabAhead())
    {
        // Brought up short, right against the slab, so that nothing starts again towards it.
        const s16 column = (PX(heroX) + facing * 8) / CELL_W;
        heroX = FP(facing > 0 ? column * CELL_W - 8 : (column + 1) * CELL_W + 7);
        sfxStep = 8;
        stand();
    }
    else if (!solid(PX(heroX), row)) startFall(facing * max(speed, 100));
    // Spikes only spare those who walk carefully.
    else if (moving() && speed && cellAt(PX(heroX), row) == '^') die("THE SPIKES");
}

static void touchGround(s16 from)
{
    const s16 dropped = row - from;
    const bool leaping = state == S_LEAP;
    heroY = FP(FLOOR_Y[row]);
    heroVX = heroVY = 0;
    if (cellAt(PX(heroX), row) == '^')
    {
        die("THE SPIKES");
        return;
    }
    // One floor is safe, two cost a point of health, more is the end.
    if (dropped >= 3 || (dropped == 2 && health <= 1))
    {
        die("TOO HIGH A FALL");
        return;
    }
    sfxStep = 6;
    if (dropped == 2)
    {
        health--;
        sfxHurt = 14;
        leapWanted = 0;
        drawStatus();
        enter(S_HARDLAND);
    }
    else if (leaping && runningLeap && !dropped && wanted() == facing)
    {
        // Land running and carry on.
        speed = RUN_V;
        enter(S_RUN);
    }
    else
    {
        enter(S_LAND);
        // A running leap needs less time to settle than a standing one.
        if (leaping && runningLeap) stateTime = LAND_TIME - RUNLAND_TIME;
    }
}

// Move through the air until the feet reach a floor.
static void airborne(void)
{
    const s16 before = PX(heroY);
    // A slab stops anyone flying into it.
    for (s16 r = 0; r < 3; r++)
        if (heroVX && before > FLOOR_Y[r] - 47 && before < FLOOR_Y[r] + 14 && low(PX(heroX + heroVX) + facing * 8, r))
            heroVX = 0;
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
            return;
        }
    }
    if (PX(heroY) > 236) die("INTO THE DARK");
}

// With B held, the hands take hold of an edge in front that the feet are falling short of.
static void tryCatch(void)
{
    const s16 x = PX(heroX), column = x / CELL_W;
    for (s16 r = 0; r < 3; r++)
    {
        const s16 below = PX(heroY) - FLOOR_Y[r];
        if (below < CATCH_TOP || below > CATCH_BOTTOM) continue;
        // The next column boundary ahead, and the one just passed.
        for (s16 k = 0; k < 2; k++)
        {
            const s16 boundary = (facing > 0 ? column + 1 - k : column + k) * CELL_W;
            const s16 ahead = (boundary - x) * facing;
            if (ahead < -CATCH_BEHIND || ahead > CATCH_AHEAD) continue;
            if (!solid(boundary + facing * 4, r) || low(boundary + facing * 4, r) || solid(boundary - facing * 4, r))
                continue;
            ledgeX = boundary;
            ledgeRow = r;
            catchFromX = heroX;
            catchFromY = heroY;
            heroVX = heroVY = 0;
            leapWanted = 0;
            sfxStep = 5;
            enter(S_CATCH);
            return;
        }
    }
}

static void showTitle(void)
{
    screen = -1;
    drawScenery(0, FALSE);
    placeDecor(-1);
    // Half the light on the night behind, so that the words stand out.
    for (u16 i = 0; i < 16; i++) PAL_setColor(PAL2 * 16 + i, (SCREEN_IMAGES[0]->palette->data[i] >> 1) & 0x0666);
    SPR_setVisibility(hero, HIDDEN);
    centred("S C A R L E T   S C A R F", 8);
    centred("TAP ONE STEP    HOLD RUN", 12);
    centred("B CAREFUL STEP    A LEAP", 14);
    centred("HOLD B IN THE AIR TO CATCH A LEDGE", 16);
    centred("UP JUMP AND CLIMB", 18);
    centred("DOWN CROUCH AND CRAWL, OR LOWER", 20);
    enter(S_TITLE);
}

static void update(void)
{
    stateTime++;
    // In the inner screens the torches flicker by cycling one colour of the palette.
    if (!(stateTime & 3) && screen >= 0 && !NEAR_IMAGES[screen])
    {
        static const u16 FLAME[3] = { 0x024E, 0x028E, 0x02CE };
        PAL_setColor(13, FLAME[(stateTime >> 2) % 3]);
    }
    if (pressed & BUTTON_A) leapWanted = LEAP_BUFFER;
    else if (leapWanted) leapWanted--;

    switch (state)
    {
        case S_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 22);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 22, 40);
            if (pressed & (BUTTON_START | BUTTON_A)) startGame();
            return;

        case S_STAND:
        case S_STEP:
            onFeet();
            if (state == S_STAND || state == S_STEP || state == S_TURN || state == S_START) ground();
            break;

        case S_START:
        case S_ONESTEP:
        case S_RUN:
        case S_STOP:
        case S_RUNTURN:
            onTheMove();
            if (moving() || state == S_STAND) ground();
            break;

        case S_TURN:
            if (stateTime == TURN_TIME / 2) facing = -facing;
            if (stateTime >= TURN_TIME) stand();
            break;

        case S_DUCK:
            leapWanted = 0;
            if (stateTime >= DUCK_TIME) enter(S_CROUCH);
            break;

        case S_CROUCH:
        case S_CRAWL:
        {
            leapWanted = 0;
            const s16 want = wanted();
            // Nobody stands up under a slab.
            if (!(pad & BUTTON_DOWN) && !underSlab())
            {
                enter(S_RISE);
                break;
            }
            if (want) facing = want;
            // Crawling stops at an edge.
            if (want && solid(PX(heroX) + facing * 8, row))
            {
                if (state != S_CRAWL)
                {
                    enter(S_CRAWL);
                    stepPhase = 0;
                }
                heroX += facing * CRAWL_V;
                stepPhase = (stepPhase + CRAWL_V) % CRAWL_CYCLE;
            }
            else if (state != S_CROUCH) enter(S_CROUCH);
            break;
        }

        case S_RISE:
            leapWanted = 0;
            if (stateTime >= DUCK_TIME) stand();
            break;

        case S_PREP:
            if (stateTime >= PREP_TIME) leap(FALSE);
            break;

        case S_LEAP:
        case S_FALL:
            airborne();
            if ((state == S_LEAP || state == S_FALL) && (pad & BUTTON_B)) tryCatch();
            break;

        case S_CATCH:
        {
            const s32 t = min(stateTime, CATCH_PULL);
            heroX = catchFromX + (FP(ledgeX - facing * HAND_X) - catchFromX) * t / CATCH_PULL;
            heroY = catchFromY + (FP(FLOOR_Y[ledgeRow] + HANG_DROP) - catchFromY) * t / CATCH_PULL;
            if (stateTime >= CATCH_TIME) enter(S_HANG);
            break;
        }

        case S_JUMPUP:
            heroX = jumpFromX + (jumpToX - jumpFromX) * (s32)min(stateTime, 8) / 8;
            if (stateTime >= JUMPUP_TIME)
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
        {
            // Rise from the hang onto the ledge.
            const s32 t = min(stateTime, CLIMB_TIME);
            heroY = FP(FLOOR_Y[ledgeRow] + HANG_DROP) - FP(HANG_DROP) * t / CLIMB_TIME;
            heroX = FP(ledgeX - facing * HAND_X) + FP(facing * (HAND_X + 10)) * t / CLIMB_TIME;
            if (stateTime >= CLIMB_TIME)
            {
                row = ledgeRow;
                stand();
            }
            break;
        }

        case S_CLIMBDOWN:
        {
            // The climb played backwards, ending in a hang facing the ledge.
            const s32 t = min(stateTime, CLIMB_TIME);
            heroY = FP(FLOOR_Y[ledgeRow]) + FP(HANG_DROP) * t / CLIMB_TIME;
            heroX = FP(ledgeX + facing * 10) - FP(facing * (10 + HAND_X)) * t / CLIMB_TIME;
            if (stateTime >= CLIMB_TIME) enter(S_HANG);
            break;
        }

        case S_LAND:
            if (stateTime >= LAND_TIME) stand();
            break;

        case S_HARDLAND:
            leapWanted = 0;
            if (stateTime >= HARDLAND_TIME) stand();
            break;

        case S_DEAD:
            if (stateTime > 30 && (pressed & BUTTON_A)) restart();
            break;

        case S_WON:
            if (stateTime > 90 && (pressed & BUTTON_START))
            {
                showTitle();
            }
            return;
    }

    if (heroX < FP(8)) heroX = FP(8);
    if (heroX > FP(COLUMNS * CELL_W - 8)) heroX = FP(COLUMNS * CELL_W - 8);

    // Flip screens; the first safe spot on a new one is the place to come back to.
    const s16 now = PX(heroX) / 320;
    if (now != screen && state != S_DEAD)
    {
        showScreen(now);
        checkWanted = TRUE;
    }
    if (checkWanted && grounded())
    {
        const s16 x = PX(heroX) + facing * 8;
        if (x / 320 == screen && solid(x, row) && cellAt(x, row) != '^' && !underSlab())
        {
            checkX = FP(x);
            checkRow = row;
            checkWanted = FALSE;
        }
    }
    // The exit door.
    if (grounded() && cellAt(PX(heroX), row) == 'E')
    {
        speed = 0;
        enter(S_WON);
        sfxWin = 60;
        centred("THE DOOR OPENS", 11);
        centred("END OF THE PROTOTYPE", 13);
    }
}

static void draw(void)
{
    if (state == S_TITLE)
    {
        SPR_setVisibility(hero, HIDDEN);
        return;
    }
    const u16 t = stateTime;
    u16 anim = A_IDLE, frame = (t >> 5) & 1;
    switch (state)
    {
        case S_START: anim = A_START; frame = min(t / 2, 11); break;
        case S_ONESTEP: anim = A_ONESTEP; frame = min(t * 7 / ONESTEP_TIME, 6); break;
        case S_RUN: anim = A_RUN; frame = (runPhase * 16 / RUN_CYCLE) & 15; break;
        // The skid is drawn from the speed left, so a short one starts half way.
        case S_STOP: anim = A_STOP; frame = speed ? (RUN_V - speed) * 8 / RUN_V : (t < 2 ? 8 : 9); break;
        case S_TURN: anim = A_TURN; frame = min(t * 8 / TURN_TIME, 7); break;
        case S_RUNTURN: anim = A_RUNTURN; frame = min(t / 2, 15); break;
        case S_STEP: anim = A_STEP; frame = (stepPhase * 12 / STEP_CYCLE) % 12; break;
        case S_PREP: anim = A_PREP; frame = min(t / 2, 3); break;
        case S_LEAP: anim = runningLeap ? A_RUNLEAP : A_LEAP; frame = min(t / 2, 15); break;
        case S_JUMPUP: anim = A_JUMPUP; frame = min(t / 3, 7); break;
        case S_DUCK: anim = A_DUCK; frame = min(t * 5 / DUCK_TIME, 4); break;
        case S_RISE: anim = A_DUCK; frame = 4 - min(t * 5 / DUCK_TIME, 4); break;
        case S_CROUCH: anim = A_CROUCH; frame = 0; break;
        case S_CRAWL: anim = A_CRAWL; frame = (stepPhase * 8 / CRAWL_CYCLE) & 7; break;
        case S_CATCH: anim = A_CATCH; frame = min(t / 3, 5); break;
        case S_HANG: anim = A_HANG; frame = (t >> 4) & 3; break;
        case S_CLIMB: anim = A_CLIMB; frame = min(t / 3, 15); break;
        case S_CLIMBDOWN: anim = A_CLIMB; frame = 15 - min(t / 3, 15); break;
        case S_LAND: anim = A_LAND; frame = min(t * 6 / LAND_TIME, 5); break;
        case S_HARDLAND:
            anim = A_HARDLAND;
            frame = t < 9 ? t / 3 : (t < 30 ? 3 : min(4 + (t - 30) / 3, 11));
            break;
        case S_FALL: anim = A_FALL; frame = (t >> 3) & 3; break;
        case S_DEAD: anim = A_DEAD; frame = 0; break;
        default: break;
    }
    SPR_setAnimAndFrame(hero, anim, frame);
    SPR_setHFlip(hero, facing < 0);
    SPR_setPosition(hero, PX(heroX) - screen * 320 - HERO_W / 2, PX(heroY) - (HERO_H - 2));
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

    for (u16 i = 0; i < DECOR_PER_SCREEN; i++)
        decor[i] = SPR_addSprite(&spr_flame, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    for (u16 i = 0; i < FLAKES; i++)
    {
        flakes[i] = SPR_addSprite(&spr_flake, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
        SPR_setFrame(flakes[i], i & 1 ? 0 : 1);
        flakeX[i] = (i * 97 + 13) % 320;
        flakeY[i] = (i * 53) % 224;
    }
    // The hero passes in front of the scenery and the snow.
    SPR_setDepth(hero, SPR_MIN_DEPTH);
    showTitle();

    while (TRUE)
    {
        pad = JOY_readJoypad(JOY_1);
        pressed = pad & ~previous;
        previous = pad;
        update();
        draw();
        soundUpdate();
        snow();
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
