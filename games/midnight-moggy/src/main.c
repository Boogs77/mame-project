// Midnight Moggy - an original alley platformer for the Sega Mega Drive.
// Climb the clothes lines, slip into a lit window and win the room inside.
#include <genesis.h>

#include "resources.h"

#define FP(v) ((s32)(v) << 8) // positions are stored in 1/256 pixel
#define PX(v) ((s16)((v) >> 8))

#define GRAVITY 70
#define JUMP_V 1380 // about 52 pixels high
#define WALK_V 440
#define ROOM_SECONDS 30
#define MAX_PREY 5
#define MAX_SHOES 2
#define LAUNDRY 9
#define ROOMS 3

typedef enum { ST_TITLE, ST_ALLEY, ST_ROOM, ST_MESSAGE, ST_OVER, ST_PAUSE } State;
typedef enum { ROOM_PANTRY, ROOM_TANK, ROOM_PARLOUR } Room;

typedef struct
{
    s16 x, y, w;
} Ledge;

typedef struct
{
    s32 x, y, vx, vy;
    u16 timer;
    u8 live;
    Sprite *spr;
} Thing;

// The first entries must match tools/make_assets.py.
static const Ledge ALLEY_LEDGES[] = {
    { 0, 208, 320 }, { 22, 184, 36 }, { 262, 184, 36 }, { 0, 168, 320 },
    { 0, 136, 320 }, { 0, 104, 320 }, { 0, 72, 320 }
};
static const Ledge ROOM_LEDGES[] = {
    { 0, 208, 320 }, { 24, 160, 72 }, { 224, 160, 72 }, { 120, 120, 80 }, { 16, 80, 72 }, { 232, 80, 72 }
};
static const s16 WINDOWS_X[4] = { 24, 104, 184, 264 };
static const s16 LINE_DRIFT[3] = { 110, -150, 130 }; // lines at 136, 104, 72
static const char *const ROOM_NAME[ROOMS] = { "THE PANTRY", "THE FISH TANK", "THE PARLOUR" };
static const char *const ROOM_GOAL[ROOMS] = { "CATCH 4 MICE", "CATCH 5 FISH - MIND THE EEL", "CATCH THE BIRD 3 TIMES" };
static const u16 ROOM_TARGET[ROOMS] = { 4, 5, 3 };

State state;
static State pausedState, messageNext;
u16 stateTime;
Thing moggy;
static Thing prey[MAX_PREY], shoes[MAX_SHOES], dog, eel, openWindow;
static Thing washing[LAUNDRY];
u16 lives, night, caught, roomsDone;
static u32 score;
static u16 room, roomTime, air, invulnerable, windowTimer;
static s16 windowIndex;
static u8 grounded, facingLeft, standing; // standing: ledge under the cat
static u16 pad, pressed, previous[2];
u16 players, turn; // turn: whose go it is
typedef struct
{
    u16 lives, night, roomsDone, room;
    u32 score;
} Progress;
static Progress other; // the player who is waiting
static u16 sfxJump, sfxCatch, sfxHurt;

static void soundUpdate(void)
{
    if (sfxJump)
    {
        sfxJump--;
        PSG_setFrequency(0, 700 - sfxJump * 40);
        PSG_setEnvelope(0, sfxJump ? 10 : 15);
    }
    if (sfxCatch)
    {
        sfxCatch--;
        PSG_setFrequency(1, sfxCatch > 8 ? 880 : 1320);
        PSG_setEnvelope(1, sfxCatch ? 5 : 15);
    }
    if (sfxHurt)
    {
        sfxHurt--;
        PSG_setFrequency(2, 150 + sfxHurt * 6);
        PSG_setEnvelope(2, sfxHurt ? 3 : 15);
    }
}

static s16 absolute(s16 v)
{
    return v < 0 ? -v : v;
}

static void centred(const char *text, u16 y)
{
    VDP_drawText(text, (40 - strlen(text)) / 2, y);
}

static void drawStatus(void)
{
    char line[48];
    VDP_clearTextBG(BG_A, 0, 0, 40);
    if (state == ST_ROOM || (state == ST_PAUSE && pausedState == ST_ROOM))
    {
        sprintf(line, "%s  %u OF %u  TIME %02u", ROOM_NAME[room], caught, ROOM_TARGET[room], roomTime / 60);
        centred(line, 0);
        VDP_clearTextBG(BG_A, 0, 1, 40);
        if (room == ROOM_TANK)
        {
            sprintf(line, "AIR %02u", air / 60);
            centred(line, 1);
        }
        return;
    }
    VDP_clearTextBG(BG_A, 0, 1, 40);
    if (players > 1) sprintf(line, "P%u X%u", turn + 1, lives);
    else sprintf(line, "LIVES %u", lives);
    VDP_drawText(line, 1, 0);
    sprintf(line, "NIGHT %u  ROOMS %u OF %u", night, roomsDone, ROOMS);
    centred(line, 1);
    sprintf(line, "%06lu", score);
    VDP_drawText(line, 33, 0);
}

static void showScene(const Image *image)
{
    PAL_setPalette(PAL0, image->palette->data, DMA);
    VDP_drawImageEx(BG_B, image, TILE_ATTR_FULL(PAL0, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, TRUE);
}

static void hide(Thing *t)
{
    t->live = FALSE;
    SPR_setVisibility(t->spr, HIDDEN);
}

static void hideAll(void)
{
    for (u16 i = 0; i < MAX_PREY; i++) hide(&prey[i]);
    for (u16 i = 0; i < MAX_SHOES; i++) hide(&shoes[i]);
    for (u16 i = 0; i < LAUNDRY; i++) hide(&washing[i]);
    hide(&dog);
    hide(&eel);
    hide(&openWindow);
    SPR_setVisibility(moggy.spr, HIDDEN);
}

static void show(Thing *t, s16 ox, s16 oy)
{
    SPR_setPosition(t->spr, PX(t->x) - ox, PX(t->y) - oy);
    SPR_setVisibility(t->spr, VISIBLE);
}

// ------------------------------------------------------------------ the cat
static void placeCat(s16 x, s16 y)
{
    moggy.x = FP(x);
    moggy.y = FP(y);
    moggy.vx = moggy.vy = 0;
    grounded = TRUE;
    standing = 0;
}

static void moveCat(const Ledge *ledges, u16 count)
{
    moggy.vx = 0;
    if (pad & BUTTON_LEFT)
    {
        moggy.vx = -WALK_V;
        facingLeft = TRUE;
    }
    if (pad & BUTTON_RIGHT)
    {
        moggy.vx = WALK_V;
        facingLeft = FALSE;
    }

    if (grounded && (pressed & (BUTTON_A | BUTTON_B | BUTTON_UP)))
    {
        // Down plus a button drops to the ledge below.
        if ((pad & BUTTON_DOWN) && PX(moggy.y) < 208) moggy.y += FP(3);
        else
        {
            moggy.vy = -JUMP_V;
            sfxJump = 8;
        }
        grounded = FALSE;
    }

    const s16 oldY = PX(moggy.y);
    moggy.x += moggy.vx;
    moggy.vy += GRAVITY;
    if (moggy.vy > 1400) moggy.vy = 1400;
    moggy.y += moggy.vy;
    if (moggy.x < FP(12)) moggy.x = FP(12);
    if (moggy.x > FP(308)) moggy.x = FP(308);

    grounded = FALSE;
    if (moggy.vy >= 0)
    {
        for (u16 i = 0; i < count; i++)
        {
            const Ledge *l = &ledges[i];
            const s16 x = PX(moggy.x);
            if (oldY <= l->y && PX(moggy.y) >= l->y && x >= l->x - 4 && x <= l->x + l->w + 4)
            {
                moggy.y = FP(l->y);
                moggy.vy = 0;
                grounded = TRUE;
                standing = i;
                break;
            }
        }
    }
}

static void drawCat(u16 swimming)
{
    // Sheet rows: idle, walk, jump, fall, swim, hit.
    u16 anim = 0, frame = (stateTime % 64) < 8;
    if (swimming) anim = 4, frame = (stateTime >> 4) & 1;
    else if (!grounded) anim = moggy.vy < 0 ? 2 : 3, frame = 0;
    else if (moggy.vx) anim = 1, frame = (stateTime >> 2) & 3;
    SPR_setAnimAndFrame(moggy.spr, anim, frame);
    SPR_setHFlip(moggy.spr, facingLeft);
    show(&moggy, 16, 23);
    if (invulnerable & 4) SPR_setVisibility(moggy.spr, HIDDEN);
}

static bool touchesCat(const Thing *t, s16 rx, s16 ry)
{
    return t->live && absolute(PX(t->x - moggy.x)) < rx && absolute(PX(t->y - moggy.y) + 10) < ry;
}

// ------------------------------------------------------------------ flow
static void enterState(State next);

static void message(const char *first, const char *second, State next)
{
    hideAll();
    for (u16 y = 10; y < 16; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    centred(first, 11);
    centred(second, 13);
    messageNext = next;
    state = ST_MESSAGE;
    stateTime = 0;
}

// With two players the pad changes hands after every lost life.
static bool passTurn(void)
{
    if (players < 2 || !other.lives) return FALSE;
    const Progress mine = { lives, night, roomsDone, room, score };
    lives = other.lives;
    night = other.night;
    roomsDone = other.roomsDone;
    room = other.room;
    score = other.score;
    other = mine;
    turn ^= 1;
    return TRUE;
}

static void hurt(const char *why)
{
    sfxHurt = 30;
    lives--;
    if (passTurn()) message(why, turn ? "PLAYER 2, YOUR GO" : "PLAYER 1, YOUR GO", ST_ALLEY);
    else if (lives) message(why, "TRY AGAIN", ST_ALLEY);
    else message(why, "NO LIVES LEFT", ST_OVER);
}

static void startAlley(void)
{
    hideAll();
    showScene(&alley);
    placeCat(160, 208);
    invulnerable = 60;
    windowTimer = 60;
    windowIndex = -1;
    for (u16 i = 0; i < LAUNDRY; i++)
    {
        const u16 line = i / 3;
        washing[i].x = FP((i % 3) * 120 + line * 37);
        washing[i].y = FP(136 - line * 32);
        washing[i].live = TRUE;
        SPR_setAnimAndFrame(washing[i].spr, 0, (i + line) % 3);
    }
    dog.timer = 240;
}

static void startRoom(void)
{
    hideAll();
    showScene(room == ROOM_PANTRY ? &pantry : (room == ROOM_TANK ? &tank : &parlour));
    caught = 0;
    roomTime = ROOM_SECONDS * 60;
    air = 15 * 60;
    invulnerable = 90;
    if (room == ROOM_TANK) placeCat(160, 60);
    else placeCat(40, 208);

    const u16 count = room == ROOM_PANTRY ? 3 : (room == ROOM_TANK ? 5 : 1);
    for (u16 i = 0; i < count; i++)
    {
        Thing *p = &prey[i];
        p->live = TRUE;
        p->timer = 0;
        const SpriteDefinition *def = room == ROOM_PANTRY ? &spr_mouse : (room == ROOM_TANK ? &spr_fish : &spr_bird);
        SPR_setDefinition(p->spr, def);
        if (room == ROOM_PANTRY)
        {
            const Ledge *l = &ROOM_LEDGES[1 + i * 2 % 5];
            p->x = FP(l->x + l->w / 2);
            p->y = FP(l->y);
            p->vx = 200 + night * 40;
            p->vy = 0;
        }
        else if (room == ROOM_TANK)
        {
            p->x = FP(30 + i * 60);
            p->y = FP(90 + i * 22);
            p->vx = (i & 1) ? 180 + night * 30 : -(180 + night * 30);
            p->vy = 0;
        }
        else
        {
            p->x = FP(240);
            p->y = FP(70);
            p->vx = -(260 + night * 50);
            p->vy = 200;
        }
    }
    if (room == ROOM_TANK)
    {
        eel.live = TRUE;
        eel.x = FP(0);
        eel.y = FP(170);
        eel.vx = 220 + night * 60;
    }
}

static void enterState(State next)
{
    state = next;
    stateTime = 0;
    for (u16 y = 0; y < 28; y++) VDP_clearTextBG(BG_A, 0, y, 40);
    switch (next)
    {
        case ST_TITLE:
            hideAll();
            showScene(&alley);
            centred("M I D N I G H T   M O G G Y", 10);
            centred("D-PAD MOVE    A OR UP JUMP", 14);
            centred("DOWN AND A DROPS DOWN", 15);
            centred("SLIP INTO THE LIT WINDOWS", 17);
            centred("START ON PAD 2: TWO PLAYERS", 19);
            break;
        case ST_ALLEY:
            startAlley();
            drawStatus();
            break;
        case ST_ROOM:
            startRoom();
            drawStatus();
            break;
        case ST_OVER:
        {
            char line[40];
            hideAll();
            centred("GAME OVER", 11);
            if (players < 2)
            {
                sprintf(line, "SCORE %06lu", score);
                centred(line, 13);
            }
            else
            {
                const u32 one = turn ? other.score : score, two = turn ? score : other.score;
                sprintf(line, "P1 %06lu   P2 %06lu", one, two);
                centred(line, 13);
                centred(one == two ? "A DRAW" : (one > two ? "PLAYER 1 WINS" : "PLAYER 2 WINS"), 15);
            }
            break;
        }
        default:
            break;
    }
}

static void newGame(void)
{
    lives = 3;
    night = 1;
    roomsDone = 0;
    score = 0;
    room = ROOM_PANTRY;
    turn = 0;
    other.lives = 3;
    other.night = 1;
    other.roomsDone = 0;
    other.room = ROOM_PANTRY;
    other.score = 0;
    enterState(ST_ALLEY);
}

static void roomWon(void)
{
    score += 1000 + (roomTime / 60) * 20;
    room = (room + 1) % ROOMS;
    if (++roomsDone < ROOMS)
    {
        message("WELL CAUGHT!", "BACK TO THE ALLEY", ST_ALLEY);
        return;
    }
    // All three rooms: the night is won and the next one is faster.
    roomsDone = 0;
    night++;
    if (lives < 5) lives++;
    score += 2000;
    message("THE NIGHT IS YOURS!", "ONE EXTRA LIFE", ST_ALLEY);
}

// ------------------------------------------------------------------ alley
static void updateAlley(void)
{
    moveCat(ALLEY_LEDGES, 7);

    // The washing drifts along each line and carries the cat with it.
    for (u16 i = 0; i < LAUNDRY; i++)
    {
        Thing *w = &washing[i];
        w->x += LINE_DRIFT[i / 3] + (LINE_DRIFT[i / 3] > 0 ? (night - 1) * 40 : -(night - 1) * 40);
        if (w->x > FP(336)) w->x -= FP(352);
        if (w->x < FP(-16)) w->x += FP(352);
        show(w, 8, 0);
    }
    if (grounded && standing >= 4)
    {
        const s16 drift = LINE_DRIFT[standing - 4];
        moggy.x += drift;
    }

    // One window at a time is lit.
    if (windowTimer) windowTimer--;
    if (!windowTimer)
    {
        if (windowIndex < 0)
        {
            windowIndex = random() & 3;
            windowTimer = 240 - min(night, 4) * 20;
            openWindow.live = TRUE;
            openWindow.x = FP(WINDOWS_X[windowIndex]);
            openWindow.y = FP(30);
            show(&openWindow, 0, 0);
        }
        else
        {
            windowIndex = -1;
            windowTimer = 60;
            hide(&openWindow);
        }
    }
    if (windowIndex >= 0 && absolute(PX(moggy.x) - (WINDOWS_X[windowIndex] + 16)) < 16
        && PX(moggy.y) <= 66)
    {
        score += 200;
        message(ROOM_NAME[room], ROOM_GOAL[room], ST_ROOM);
        return;
    }

    // Shoes fly out of the dark windows.
    for (u16 i = 0; i < MAX_SHOES; i++)
    {
        Thing *s = &shoes[i];
        if (!s->live)
        {
            if (i < (night > 1 ? 2 : 1) && (random() % 160) == 0)
            {
                const s16 from = WINDOWS_X[random() & 3] + 16;
                s->live = TRUE;
                s->x = FP(from);
                s->y = FP(46);
                s->vx = (moggy.x - s->x) / 90;
                s->vy = -300;
            }
            continue;
        }
        s->x += s->vx;
        s->y += s->vy;
        s->vy += 22;
        if (s->y > FP(216)) hide(s);
        else
        {
            SPR_setAnimAndFrame(s->spr, 0, (stateTime >> 3) & 3);
            show(s, 8, 8);
        }
    }

    // A dog trots along the ground now and then.
    if (!dog.live)
    {
        if (dog.timer) dog.timer--;
        else
        {
            const bool fromLeft = PX(moggy.x) > 160;
            dog.live = TRUE;
            dog.x = FP(fromLeft ? -20 : 340);
            dog.y = FP(208);
            dog.vx = fromLeft ? 280 + night * 50 : -(280 + night * 50);
        }
    }
    else
    {
        dog.x += dog.vx;
        SPR_setHFlip(dog.spr, dog.vx < 0);
        SPR_setAnimAndFrame(dog.spr, 0, (stateTime >> 3) & 1);
        show(&dog, 16, 23);
        if (dog.x < FP(-30) || dog.x > FP(350))
        {
            hide(&dog);
            dog.timer = 200 + (random() % 240);
        }
    }

    drawCat(FALSE);
    if (invulnerable) return;
    if (dog.live && absolute(PX(dog.x - moggy.x)) < 22 && PX(moggy.y) > 190) hurt("THE DOG GOT YOU");
    else
        for (u16 i = 0; i < MAX_SHOES; i++)
            if (touchesCat(&shoes[i], 14, 14))
            {
                hurt("BONKED BY A SHOE");
                break;
            }
}

// ------------------------------------------------------------------ rooms
static void swimCat(void)
{
    moggy.vx = moggy.vy = 0;
    if (pad & BUTTON_LEFT) moggy.vx = -360, facingLeft = TRUE;
    if (pad & BUTTON_RIGHT) moggy.vx = 360, facingLeft = FALSE;
    if (pad & BUTTON_UP) moggy.vy = -360;
    if (pad & BUTTON_DOWN) moggy.vy = 360;
    moggy.x += moggy.vx;
    moggy.y += moggy.vy + 60; // sinks gently
    if (moggy.x < FP(12)) moggy.x = FP(12);
    if (moggy.x > FP(308)) moggy.x = FP(308);
    if (moggy.y < FP(50)) moggy.y = FP(50);
    if (moggy.y > FP(208)) moggy.y = FP(208);

    // Breathe at the surface.
    if (PX(moggy.y) <= 56) air = 15 * 60;
    else if (air) air--;
}

static void movePrey(Thing *p, u16 i)
{
    p->x += p->vx;
    p->y += p->vy;
    if (p->x < FP(10)) p->vx = absolute(p->vx);
    if (p->x > FP(310)) p->vx = -absolute(p->vx);
    if (room == ROOM_PANTRY)
    {
        // Mice pace their shelf and now and then pop up on another one.
        for (u16 k = 1; k < 6; k++)
        {
            const Ledge *l = &ROOM_LEDGES[k];
            if (PX(p->y) != l->y) continue;
            if (PX(p->x) < l->x + 6) p->vx = absolute(p->vx);
            if (PX(p->x) > l->x + l->w - 6) p->vx = -absolute(p->vx);
        }
        if (++p->timer > 150 + i * 50)
        {
            const u16 k = random() % 6;
            const Ledge *l = &ROOM_LEDGES[k];
            p->timer = 0;
            p->x = FP(l->x + 8 + (random() % (l->w - 16)));
            p->y = FP(l->y);
        }
    }
    else if (room == ROOM_TANK)
    {
        p->vy = ((stateTime + i * 40) & 64) ? 70 : -70;
    }
    else
    {
        if (p->y < FP(40)) p->vy = absolute(p->vy);
        if (p->y > FP(190)) p->vy = -absolute(p->vy);
        if (!(random() & 63)) p->vy = -p->vy;
    }
    SPR_setHFlip(p->spr, p->vx < 0);
    SPR_setAnimAndFrame(p->spr, 0, (stateTime >> 3) & 1);
    show(p, 8, 14);
}

static void updateRoom(void)
{
    if (room == ROOM_TANK) swimCat();
    else moveCat(ROOM_LEDGES, 6);

    for (u16 i = 0; i < MAX_PREY; i++)
    {
        Thing *p = &prey[i];
        if (!p->live) continue;
        movePrey(p, i);
        // A freshly moved mouse or bird cannot be caught for a moment.
        if (invulnerable < 30 && touchesCat(p, 16, 16))
        {
            sfxCatch = 16;
            score += 150;
            caught++;
            if (room == ROOM_TANK) hide(p);
            else
            {
                p->x = FP(PX(moggy.x) < 160 ? 280 : 40);
                p->y = FP(room == ROOM_PANTRY ? 160 : 60);
                p->timer = 0;
                invulnerable = 29;
            }
        }
    }

    if (eel.live)
    {
        eel.x += eel.vx;
        if (eel.x > FP(300)) eel.vx = -absolute(eel.vx);
        if (eel.x < FP(20)) eel.vx = absolute(eel.vx);
        eel.y += moggy.y > eel.y ? 60 : -60;
        SPR_setHFlip(eel.spr, eel.vx < 0);
        SPR_setAnimAndFrame(eel.spr, 0, (stateTime >> 3) & 1);
        show(&eel, 16, 8);
    }

    drawCat(room == ROOM_TANK);

    if (caught >= ROOM_TARGET[room])
    {
        roomWon();
        return;
    }
    if (room == ROOM_TANK)
    {
        if (!air)
        {
            hurt("OUT OF BREATH");
            return;
        }
        if (!invulnerable && absolute(PX(eel.x - moggy.x)) < 22 && absolute(PX(eel.y - moggy.y) + 8) < 14)
        {
            hurt("ZAPPED BY THE EEL");
            return;
        }
    }
    if (roomTime) roomTime--;
    if (!roomTime)
    {
        if (passTurn()) message("TOO SLOW!", turn ? "PLAYER 2, YOUR GO" : "PLAYER 1, YOUR GO", ST_ALLEY);
        else message("TOO SLOW!", "BACK TO THE ALLEY", ST_ALLEY);
        return;
    }
    if (!(stateTime % 15)) drawStatus();
}

static void tick(void)
{
    const bool start = (pressed & BUTTON_START) != 0;
    stateTime++;
    if (invulnerable) invulnerable--;

    if (start && (state == ST_ALLEY || state == ST_ROOM))
    {
        pausedState = state;
        state = ST_PAUSE;
        centred("PAUSE", 12);
        return;
    }
    switch (state)
    {
        case ST_TITLE:
            if ((stateTime & 31) == 1) centred("PRESS START", 21);
            else if ((stateTime & 31) == 21) VDP_clearTextBG(BG_A, 0, 21, 40);
            if (start || (JOY_readJoypad(JOY_2) & BUTTON_START))
            {
                setRandomSeed(stateTime);
                players = start ? 1 : 2;
                newGame();
            }
            break;
        case ST_ALLEY:
            updateAlley();
            if (state == ST_ALLEY && !(stateTime % 30)) drawStatus();
            break;
        case ST_ROOM:
            updateRoom();
            break;
        case ST_MESSAGE:
            if (stateTime > 120) enterState(messageNext);
            break;
        case ST_OVER:
            if (stateTime > 360 || (stateTime > 60 && start)) enterState(ST_TITLE);
            break;
        case ST_PAUSE:
            if (start)
            {
                state = pausedState;
                VDP_clearTextBG(BG_A, 0, 12, 40);
            }
            break;
    }
}

static void addSprite(Thing *t, const SpriteDefinition *def, u16 pal)
{
    t->spr = SPR_addSprite(def, -64, -64, TILE_ATTR(pal, FALSE, FALSE, FALSE));
    SPR_setVisibility(t->spr, HIDDEN);
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    SPR_init();
    PSG_reset();
    VDP_setTextPriority(TRUE);
    PAL_setPalette(PAL1, spr_cat.palette->data, CPU);
    PAL_setPalette(PAL2, spr_dog.palette->data, CPU);
    PAL_setPalette(PAL3, spr_shoe.palette->data, CPU);

    addSprite(&moggy, &spr_cat, PAL1);
    addSprite(&dog, &spr_dog, PAL2);
    addSprite(&eel, &spr_eel, PAL2);
    for (u16 i = 0; i < MAX_PREY; i++) addSprite(&prey[i], &spr_mouse, PAL2);
    for (u16 i = 0; i < MAX_SHOES; i++) addSprite(&shoes[i], &spr_shoe, PAL3);
    for (u16 i = 0; i < LAUNDRY; i++) addSprite(&washing[i], &spr_laundry, PAL3);
    addSprite(&openWindow, &spr_window, PAL3);
    SPR_setDepth(moggy.spr, SPR_MIN_DEPTH);
    for (u16 i = 0; i < LAUNDRY; i++) SPR_setDepth(washing[i].spr, 10);
    SPR_setDepth(openWindow.spr, 20);

    enterState(ST_TITLE);

    while (TRUE)
    {
        // The pad of the player whose turn it is moves the cat.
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
