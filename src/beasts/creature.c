/* What only one level has: its creatures, its traps and its machines.
 *
 * A place of the original in this file, such as a trigger, is an address in the
 * block of its level. */
#include "../rules/rules.h"

static uint8_t lamp, flicker;
static uint16_t lamp_at;

/* --- parts that they share ------------------------------------------------- */

static void step_to(actor_t *a, uint8_t dir)
{
    move(a, dir);
    next_frame(a);
    moved(a);
}

static void redraw(void)
{
    room_changed = 1;
}

/* Is the ninja in the picture that a trigger wants, and does he look that way? */
static uint8_t does(uint16_t args)
{
    uint8_t v = AT(args)[0];

    return v >> 6 == ninja.face && (v & 0x3F) == ninja.frame;
}

static void panel_empty(void)
{
    g.shown = 0;
    g.panel_time = 0;
}

/* The last picture of the room goes up by a row, down to a limit. */
static uint8_t last_up(uint8_t limit)
{
    uint8_t *p = AT(room_last(g.room));

    if ((*p & 0x3F) < limit)
        return 0;
    --*p;
    redraw();
    return 1;
}

static void sinks(uint8_t v)
{
    g.dead = v;
    g.dir = D_NONE;
    g.blow = 0xFF;
}

static void gives_way(uint16_t args)
{
    if (g.dead || !(AT(args)[0] & 0x80) || g.dir == D_JUMP)
        return;
    if (g.level == 1)
        L1_DOWN = 0x40;
    sinks(0x84);
}

/* Does an actor touch something, at the new place? */
static uint8_t bumps(actor_t *a)
{
    uint8_t wall = a->flags & F_WALL, hit;

    a->flags &= ~F_WALL;
    touches(a);
    hit = a->flags & (F_WALL | F_ACTOR);
    a->flags |= wall;
    return hit;
}

static void rides(actor_t *a, uint16_t at)
{
    move_by(a, at);
    moved(a);
    put(a);
}

/* --- level 1 --------------------------------------------------------------- */

static void gate(uint8_t mirror, uint8_t row, uint8_t exit)
{
    uint8_t *p = AT(room_list(11) + 0x70), n;

    AT(0x9A4F)[0] = exit;
    for (n = 0; n < 4; ++n, p += 3) {
        p[0] = (p[0] & 0x7F) | mirror;
        p[2] = row + n;
    }
}

/* The places that move with the boat: the first record, then three more. */
static void shore(uint16_t at, uint8_t y, uint8_t x)
{
    uint8_t *p = AT(at), n;

    for (n = 0; n < 4; ++n) {
        p[0] += y;
        p[1] += x;
        p += n ? 8 : 5;
    }
}

static uint16_t boat_places;

static void boat_enter(void)
{
    const uint8_t *q;
    uint8_t *p, n;

    boat_places = g.room == 12 ? 0x9C42 : 0x9C7B;
    if (g.room == 12) {
        p = AT(0x9C43);
        q = AT(0x8BE5);
    } else if (g.room == 15) {
        p = AT(0x9C7B);
        q = AT(0x8BEB);
        if (!L1_SAILED) {
            guard.show = 0xFF;
            return;
        }
    } else {
        if (L1_SAILED) {
            guard.show = 0xFF;
            return;
        }
        L1_SHORE = AT(0x8BF1)[0];
        L1_LEFT = 1;
        L1_BOAT = 0;
        return;
    }
    for (n = 0; n < 4; ++n) {
        *p = *q++;
        p += n ? 8 : 5;
    }
    L1_SHORE = q[0];
    L1_LEFT = q[1] == 0x38;                 /* the original's own jump: if it is less */
    L1_BOAT = 1;
}

static void boat(void)
{
    if (!shows(&guard))
        return;
    guard.up = 0xF0;
    if (!L1_BOAT)
        return;
    if (g.room != 14 && L1_BOAT < 0x30) {
        ++L1_BOAT;
        return;
    }
    if ((guard.sx < L1_SHORE) == L1_LEFT) {
        if (L1_SHORE == 6) {
            L1_SAILED = 1;
        } else {
            if (g.ride && !g.scripted)
                give_up();
            return;
        }
        guard.show = 0xFF;
        redraw();
        --g.acted;
        return;
    }
    if (!(g.passes & 1))
        return;
    guard.dir = guard.face * 2;
    step_to(&guard, guard.dir);
    put(&guard);
    if (L1_SHORE == 6)
        return;
    shore(boat_places, g.my, g.mx);
    if (!g.ride || g.dead)
        return;
    ninja.x += g.mx;
    ninja.y += g.my;
    ninja.sx += g.msx;
    ninja.sy += g.msy;
    if (g.armed < 4) {
        blade.x += g.mx;
        blade.y += g.my;
        blade.sx += g.msx;
        blade.sy += g.msy;
    }
}

static void juggler(void)
{
    static const uint8_t to[6][3] = {           /* from the left: x, what, facing */
        { 0x6C, 2, 1 }, { 0x64, 3, 1 }, { 0x5C, 9, 1 }, { 0x50, 3, 2 }, { 0x2C, 4, 2 }, { 0, 0, 2 } };
    const uint8_t *p = to[0];

    if (!shows(&guard))
        return;
    g.garmed = 4;
    near(&guard, &ninja);
    guard.face = AT(0x7EDA)[near_dir];
    next_frame(&guard);
    while (ninja.sx < p[0])
        p += 3;
    L1_THROW = p[1];
    blade2.dir = p[1];
    blade2.face = p[2];
}

static void bees(void)
{
    if (!shows(&guard))
        return;
    near(&guard, &ninja);
    if (g.distance < 4) {
        hurts(1);
        return;
    }
    if (g.distance >= 0x44 || !(g.passes & 1))
        return;
    guard.up = 0x20;
    guard.dir = near_dir * 2;
    step_to(&guard, guard.dir);
    put_seen(&guard);
}

/* --- level 2 --------------------------------------------------------------- */

static void motorbike(void)
{
    uint8_t goes = !(L2_FLAGS & 0x40) && (L2_FLAGS & 0x80) && g.dir != 0x0F && !(ninja.dir & 0x80);

    if (!goes)
        goes = guard.show != 0xFF && (uint8_t)g.entry_at != guard.sx && guard.sx < 0xC8;
    if (goes) {
        guard.show = g.room;
        shows(&guard);
        guard.w = guard.h = 0x10;
        if (guard.sx < 0xC8) {
            guard.up = 0x14;
            guard.dir = 2;
            guard.flags |= F_FAST4;
            step_to(&guard, 2);
            put(&guard);
            if (touches_actor(&guard))
                give_up();
            return;
        }
    }
    guard.show = 0xFF;
    place_at(&guard, g.entry_at);
}

/* --- level 3 --------------------------------------------------------------- */

static void bat(void)
{
    actor_t *b;

    if (!shows(&guard))
        return;
    if (!L3_BAT) {
        L3_BAT = 1;
        guard.sy += 0x1C;
    }
    guard.dir = guard.face * 2;
    step_to(&guard, guard.dir);
    if (put_seen(&guard)) {
        place_at(&guard, g.entry_at);
        guard.sy += 0x1C;
        return;
    }
    b = touches_actor(&guard);
    if (b == &ninja && g.dir != D_JUMP)
        hurts(2);
}

/* The crocodile burns: its stage has a list of flames. Bit 7 of the count says that
 * the animal is gone, and a 0xFF in the list that all is over. */
static void burns(void)
{
    const uint8_t *p;
    uint8_t n;

    if ((L3_BEAST & 0x50) != 0x40)
        return;
    p = AT(WORD(0x801A + (L3_BEAST & 0x0F) * 2));
    n = *p++;
    if (n & 0x80)
        L3_BEAST |= 0x20;
    for (n &= 0x7F; n; --n)
        if (*p++ == 0xFF) {
            L3_BEAST |= 0x10;
            return;
        }
}

static void crocodile(void)
{
    actor_t *b;

    if (!shows(&guard))
        return;
    guard.up = 4;
    guard.h = 0x18;
    if (!(L3_BEAST & 0x80)) {
        L3_BEAST |= 0x80;
        guard.sy += 0x15;
    }
    if (!(g.passes & 1)) {
        burns();
        return;
    }
    if (L3_BEAST & 0x40) {
        if (!(L3_BEAST & 0x10)) {
            ++L3_BEAST;
            next_frame(&guard);
            burns();
        }
        return;
    }
    guard.dir = guard.face * 2;
    step_to(&guard, guard.dir);
    if (g.nsx < 0x5C || g.nsx >= 0xA8) {
        guard.face ^= 2;
        return;
    }
    b = touches_actor(&guard);
    if (!b)
        put(&guard);
    else if (b == &ninja)
        give_up();
}

/* Smoke stops a ninja who does not press the button. 0: there is none. 1: his pass is
 * over. 2: he goes on. */
uint8_t HOME(in_smoke)(void)
{
    uint16_t at;

    L3_SMOKE = 0;
    at = room_found(0x9C08);
    if (at) {
        g.zx = ninja.x;
        g.zy = ninja.y;
        if (zone_find(0x9C13 + AT(at + 1)[0]))
            do_act(7, 0, 0);
    }
    if (!L3_SMOKE)
        return 0;
    if (ninja.hits & 0x80)
        return 1;
    if (!(g.bits & 0x10))
        return 2;
    ninja.frame = 8;
    return 1;
}

/* --- level 4 --------------------------------------------------------------- */

static void panther(void)
{
    if (!shows(&guard))
        return;
    guard.h = 9;
    guard.w = 0x0C;
    guard.frame = 2;
    if (guard.hits & 0x80)
        return;
    if (guard.step & 0x80) {
        animate(&guard);
        if (guard.step & 0x80) {
            if (guard.frame != 6 || (!L4_AWAKE && guard.sx >= 0xA0))
                return;
            rides(&guard, L4_AWAKE ? 0x6A3B : 0x6A1D);
            if (bumps(&guard))
                give_up();
            return;
        }
    }
    if (L4_BITE == 0x1A) {
        guard.hits = 0x80;
    } else if (L4_BITE == 0x1B || L4_BITE == 0x19) {
        guard.frame = 1;
        give_up();
    }
}

static void truck(void)
{
    if (!shows(&guard))
        return;
    guard.flags |= F_FAST | F_FAST2;
    guard.h = 8;
    guard.w = 6;
    guard.up = 0x12;
    if (!L4_TRUCK) {
        L4_TRUCK = 1;
        guard.sy += 0x10;
    }
    for (;;) {
        guard.dir = guard.face * 2;
        step_to(&guard, guard.dir);
        if (g.nsx >= 0x30)
            break;
        place_at(&guard, g.entry_at);
        guard.sy += 0x10;
    }
    if (touches_actor(&guard))
        give_up();
    else
        put(&guard);
}

static void lift(void)
{
    uint8_t *p = AT(g.room_at + 0x48);

    if (!L4_LIFT)
        return;
    if (L4_LIFT == 0x80) {
        if (*p < 0x13)
            ++*p;
        else
            L4_LIFT |= 0x40;
        return;
    }
    if (L4_LIFT < 0xC1 || !(g.passes & 1))
        return;
    if (*p >= 0x0C)
        --*p;
    else
        L4_LIFT |= 2;
}

/* --- level 5 --------------------------------------------------------------- */

static void fan(void)
{
    if (!shows(&guard))
        return;
    guard.w = 5;
    if (guard.hits & 0x80) {
        AT(0x9906)[0] = 5;
        return;
    }
    next_frame(&guard);
    AT(0x9906)[0] = 10;
    if (!(L5_FLAGS & 0x80))
        return;
    move(&ninja, 4);                            /* he has to go back */
    moved(&ninja);
    put(&ninja);
}

static void rotor(uint8_t *turn, uint8_t *sway, uint16_t at)
{
    uint8_t v;

    ++*turn;
    v = AT(at + *turn)[0];
    if (v == 0xFF)
        *turn = 0;
    else
        *sway = v;
}

static void helicopter5(void)
{
    if (!shows(&guard))
        return;
    if (L5_COPTER < 0x20) {
        if ((g.passes & 3) == 3)
            ++L5_COPTER;
    } else {
        if (L5_COPTER >= 0x80) {
            if (guard.sy < 8) {
                event = EV_EXIT;
                return;
            }
            rides(&guard, 0x6AC3);
            rides(&ninja, 0x6AC3);
            return;
        }
        if (!L5_HIGH) {
            if (guard.sy >= 8)
                rides(&guard, 0x6AC3);
            return;
        }
        if (g.passes & 1)
            --L5_HIGH;
    }
    rotor(&L5_ROTOR, &L5_SWAY, 0x7AE8);
}

/* --- level 6 --------------------------------------------------------------- */

static void gas_flame(void)
{
    if (!shows(&guard))
        return;
    guard.up = 0x10;
    if (L6_SWITCH == 0xC0) {
        guard.sx = 0x70;
        guard.sy = 0x86;
    } else {
        guard.sx = 0x98;
        guard.sy = 0x7A;
    }
    next_frame(&guard);
}

static uint8_t flies6(actor_t *a)
{
    uint16_t at = 0x6ACD;

    L6_SWAY = 0;
    if (guard.sx >= 0x38) {
        if (guard.sy < 8)
            return 0;
        at = 0x6AF0;
    }
    rides(a, at);
    return 1;
}

static void helicopter6(void)
{
    if (!shows(&guard))
        return;
    if (!(L6_COPTER & 8)) {
        if ((g.passes & 3) == 3)
            ++L6_COPTER;
        rotor(&L6_ROTOR, &L6_SWAY, 0x7BEC);
        return;
    }
    if (!(L6_COPTER & 0x80)) {
        flies6(&guard);
        return;
    }
    flies6(&guard);
    if (flies6(&ninja))
        return;
    L6_COPTER |= 0x80;                          /* he held on for too long */
    hurts(0xFF);
}

/* The flames of the five candles, and the lamps. */
static void lights(void)
{
    uint8_t *p, n, c, b;

    if (!lamp) {
        if (g.room != 14)
            return;
        flicker ^= 1;
        p = AT(g.room_at + 0x109);
        for (n = 0, c = L6_CANDLES; n < 6; ++n, c >>= 1, p += 3)
            *p = c & 1 ? 0x36 + flicker : 0x3E;
        return;
    }
    b = (L6_DARK & 0x81) == 1 ? g.passes & 1 : 0;
    p = AT(g.room_at + lamp_at);
    *p = (*p & 0x80) + 0x34 + b;
}

static void safe_moves(void)
{
    uint16_t at = room_list(g.room);

    if (!L6_SAFE) {
        AT(at + 0x122)[0] &= ~0x40;
        if (AT(at + 0x120)[0] >= 0x0C) {
            --AT(at + 0x120)[0];
            --AT(at + 0x11D)[0];
            redraw();
            return;
        }
        g.picking = 0;
        ++L6_SAFE;
        ninja.anim = 0x6A03;
        return;
    }
    if (L6_SAFE >= 2)
        return;
    g.any = g.bits & 0x10;                      /* the button as it was */
    event = EV_CODE;
}

/* One look at the joystick while the lock is open: left and right choose a digit, up
 * and down change it, and the button goes on. */
uint8_t rules_code(void)
{
    uint8_t was = g.any, fire, v, n;
    uint8_t *p;
    uint16_t at;

    g.any = 1;
    lights();
    read_stick();
    fire = g.bits & 0x10;
    if (fire && !was) {
        g.any = fire;
        if (code_place < 3) {
            ++code_place;
            return 1;
        }
        if (code_digits[0] == keep.spare[0] && code_digits[1] == keep.spare[1]) {
            at = room_list(g.room);
            AT(at + 0x125)[0] &= ~0x40;
            AT(at + 0x121)[0] = 0xBC;
            ++L6_SAFE;
            ninja.anim = 0x6A03;
        }
        g.picking = 0;
        ninja.step = 0;
        g.any = 0;
        show_thing(g.panel);
        return 0;
    }
    g.any = fire;
    if (g.raw == 1) {
        code_place = (code_place + 1) & 3;
    } else if (g.raw == 5) {
        code_place = (code_place - 1) & 3;
    } else if (g.raw == 3 || g.raw == 7) {
        p = &code_digits[code_place >> 1];
        n = code_place & 1 ? *p & 15 : *p >> 4;
        if (g.raw == 7)
            n = n == 9 ? 0 : n + 1;
        else
            n = n ? n - 1 : 9;
        v = *p;
        *p = code_place & 1 ? (v & 0xF0) | n : (v & 0x0F) | n << 4;
    }
    return 1;
}

static void switches(uint8_t bit, uint16_t off)
{
    L6_SWITCH ^= bit;
    AT(room_list(12) + off)[0] = L6_SWITCH & bit ? 0x3C : 0x33;
    redraw();
    ninja.step = 0;
}

static void jumps_off(uint8_t face, uint8_t what)
{
    if (g.dir == D_JUMP || g.scripted)
        return;
    ninja.face = face;
    g.scripted = what + 1;
    g.dir = what;
    act(&ninja, what);
}

/* --- what the rest of the rules calls -------------------------------------- */

void HOME(creature_enter)(void)
{
    if (g.level == 1 && guard.kind == 5)
        boat_enter();
    if (g.level == 5 && guard.kind == 0x0D && (L5_FLAGS & 0x40))
        guard.hits = 0x80;                      /* the fan is broken */
}

void HOME(creature_think)(void)
{
    uint8_t first = g.creature == P.creatures + 1;

    switch (g.level) {
    case 1:
        if (guard.kind == 4)
            juggler();
        else if (guard.kind == 5)
            boat();
        else
            bees();
        return;
    case 2:
        motorbike();
        return;
    case 3:
        if (first)
            bat();
        else
            crocodile();
        return;
    case 4:
        if (first)
            panther();
        else
            truck();
        return;
    case 5:
        if (first)
            fan();
        else
            helicopter5();
        return;
    case 6:
        if (first)
            gas_flame();
        else
            helicopter6();
    }
}

void HOME(level_loaded)(void)
{
    flicker = 0;
}

void HOME(level_start)(void)
{
    uint16_t at;

    switch (g.level) {
    case 1:
        gate(0, 0x0C, 0x25);
        AT(0xC108)[0] = 0x22;
        L1_HALVES = L1_OPEN = L1_SAILED = 0;
        L1_DOWN = 0;
        break;
    case 2:
        AT(room_last(14))[0] = 9;
        AT(0x9728)[0] = 0;
        L2_FLAGS = 0;
        L2_OPEN = 0;
        break;
    case 3:
        AT(room_last(5))[0] = 0x15;
        L3_LIT = 0;
        L3_OPEN = 0;
        break;
    case 4:
        AT(room_list(14) + 0x48)[0] = 0x0C;
        AT(0x9141)[0] = 0;
        L4_BAIT = 0;
        L4_LIFT = 0;
        break;
    case 5:
        AT(0x9902)[0] = 1;
        AT(0x98D6)[0] = 3;
        at = room_last(9);
        AT(at)[0] = 0x0C;
        AT(at - 3)[0] = 0x0C;
        at = room_list(5) + 0x31;
        AT(at)[0] |= 0x80;
        AT(at + 2)[0] = 0x0C;
        AT(at + 4)[0] |= 0x40;
        AT(at - 3)[0] |= 0x80;
        AT(at - 1)[0] = 0x0F;
        AT(0x90AC)[0] = 0;
        L5_FLAGS = 0;
        break;
    case 6:
        AT(0x9DCE)[0] = 0x8B;
        AT(0x9DE2)[0] = 0xCB;
        at = room_list(14);
        AT(at + 0x120)[0] = 0x0D;
        AT(at + 0x11D)[0] = 0x0C;
        AT(at + 0x125)[0] |= 0x40;
        AT(at + 0x121)[0] = 0xB3;
        AT(at + 0x122)[0] |= 0x40;
        at = room_list(12);
        AT(at + 0x166)[0] = 0x33;
        AT(at + 0x163)[0] = 0x33;
        L6_DARK = L6_SAFE = L6_CANDLES = L6_SWITCH = 0;
        break;
    }
}

void HOME(level_enter)(void)
{
    uint16_t at;

    lamp = 0;
    if (g.level == 3) {
        L3_BEAST = L3_BAT = 0;
    } else if (g.level == 4) {
        L4_TRUCK = 0;
    } else if (g.level == 2) {
        at = room_found(0x8711);
        lamp = at != 0;
        if (at)
            lamp_at = 0x86FF + AT(at + 1)[0];
    } else if (g.level == 5) {
        L5_COPTER = 0;
        L5_HIGH = 0x10;
    } else if (g.level == 6) {
        at = room_found(0x8A7A);
        lamp = at != 0;
        if (at)
            lamp_at = WORD(0x8A70 + AT(at + 1)[0]);
        if (g.room == 0 && ninja.sx < 0x40) {   /* he arrives by helicopter */
            ninja.frame = 0x19;
            g.bits = 0;
            g.dir = 1;
            L6_COPTER |= 0x80;
        } else {
            L6_COPTER &= ~0x80;
        }
    }
}

void HOME(level_pass)(void)
{
    uint8_t *p;

    switch (g.level) {
    case 2:
        if (!lamp)
            return;
        if ((g.passes & 0x7F) == 0x7F)
            L2_FLAGS ^= 0x40;
        p = AT(g.room_at + WORD(lamp_at + 1));
        p[1] = (p[1] & 0xBF) | (L2_FLAGS & 0x7F);
        L2_COVER ^= 1;
        p[2] = L2_COVER + AT(lamp_at)[0];
        return;
    case 4:
        lift();
        return;
    case 6:
        lights();
        return;
    }
}

/* He stands at no trigger. */
void HOME(triggers_none)(void)
{
    switch (g.level) {
    case 1:
        L1_DOWN = 0;
        return;
    case 2:
        L2_FLAGS &= 0x7F;
        return;
    case 4:
        L4_AWAKE = L4_BITE = 0;
        return;
    case 5:
        L5_FLAGS &= 0x7F;
        return;
    }
}

static void trigger1(uint16_t which, uint16_t args)
{
    uint8_t *p;

    switch (which) {
    case 0x904F:                                /* the hatch of the stage */
        if (!does(args))
            return;
        AT(0xC108)[0] = 0xBE;
        L1_OPEN = 0x80;
        p = AT(room_last(g.room));
        if (*p & 0x40)
            return;
        *p |= 0x40;
        redraw();
        return;
    case 0x9079:                                /* the key in the gate */
        if (g.thing != 8 || !does(args))
            return;
        ninja.step = 0;
        keep.have[8] = 0;
        panel_empty();
        gate(0x80, 0x0B, 0x38);
        redraw();
        return;
    case 0x9067:                                /* the staff in the boat */
        if (g.armed != 3 || !does(args))
            return;
        L1_BOAT = 1;
        L1_SAILED = 1;
        return;
    case 0x90D3:
        gives_way(args);
        return;
    case 0x90F5:                                /* down through the hatch */
        if ((AT(args)[0] & 0x40) || !(L1_OPEN & 0x80) || g.dir == D_JUMP)
            return;
        g.entry = 0x9AB3;
        L1_DOWN = 0;
        g.room_next = 0;
        L1_OPEN = 0;
        AT(0xC108)[0] = 0x22;
        AT(room_last(1))[0] &= ~0x40;
        rules_again();
        return;
    }
}

static void trigger2(uint16_t which, uint16_t args)
{
    uint8_t *p;

    switch (which) {
    case 0x8E03:
        if (!does(args))
            return;
        p = AT(room_last(g.room));
        if (*p & 0x40)
            return;
        *p |= 0x40;
        AT(0x9728)[0] = 2;
        redraw();
        return;
    case 0x8E19:
        if (g.thing != 10 || !does(args) || !last_up(6))
            return;
        keep.have[10] = 0;
        L2_OPEN = 0x80;
        panel_empty();
        return;
    case 0x8E3E:
        L2_FLAGS |= 0x80;
        return;
    case 0x8E82:
        gives_way(args);
        return;
    }
}

static void trigger3(uint16_t which, uint16_t args)
{
    switch (which) {
    case 0x90FF:                                /* the flame */
        if (!does(args))
            return;
        ninja.anim = 0x67B4;
        if (g.armed == 5)
            L3_LIT = 1;
        else
            hurts(8);
        return;
    case 0x9125:
        if (g.thing != 11 || !does(args) || !last_up(0x13))
            return;
        keep.have[11] = 0;
        L3_OPEN = 0x80;
        panel_empty();
        return;
    case 0x914A:
        guard.face = 2;
        return;
    case 0x9188:
        gives_way(args);
        return;
    }
}

static void falls(void)
{
    if (g.dead || g.dir == D_JUMP)
        return;
    sinks(4);
    ninja.hits = 0;
}

static void trigger4(uint16_t which, uint16_t args)
{
    switch (which) {
    case 0x900B:                                /* the card in the lift */
        if (g.thing != 12 || !does(args))
            return;
        L4_LIFT = 0x80;
        ninja.step = 0;
        keep.have[12] = 0;
        panel_empty();
        return;
    case 0x9023:
        if (L4_LIFT & 0x80)
            L4_LIFT |= 1;
        else
            falls();
        return;
    case 0x902D:
        if (!(L4_LIFT & 0x80))
            falls();
        return;
    case 0x9033:
        falls();
        return;
    case 0x9050:                                /* the pot with the drug */
        if (!does(args))
            return;
        if (g.thing != 13) {
            give_up();
            return;
        }
        L4_BAIT = 1;
        ninja.anim = 0x6962;
        g.shown = 13;
        g.panel_time = 0;
        return;
    case 0x9080:                                /* near the panther */
        L4_AWAKE = 1;
        if ((guard.step & 0x80) || (guard.hits & 0x80))
            return;
        if (g.thing != 13) {
            L4_BITE = 0x1B;
        } else {
            L4_BITE = 0x1C;
            act(&guard, 0x1C);
            if (!does(args))
                return;
            L4_BITE = L4_BAIT ? 0x1A : 0x19;
        }
        act(&guard, L4_BITE);
        return;
    case 0x90BB:                                /* the electric rail */
        if (g.dir == D_JUMP)
            return;
        give_up();
        return;
    }
}

/* A door that opens by a row. */
static uint8_t door(uint16_t at)
{
    uint8_t *p = AT(at);

    if (!(*p & 0x80))
        return 0;
    *p &= 0x7F;
    --p[2];
    return 1;
}

static void trigger5(uint16_t which, uint16_t args)
{
    uint16_t at;

    switch (which) {
    case 0x8F9F:                                /* the helicopter */
        L5_COPTER |= 0x20;
        if (does(args) && L5_HIGH >= 4)
            L5_COPTER |= 0x80;
        return;
    case 0x8FF9:
        if (!does(args))
            return;
        at = room_list(5) + 0x31;
        if (!door(at))
            return;
        AT(at + 4)[0] &= ~0x40;
        if (!door(at - 3))
            return;
        AT(0x98D6)[0] = 0x0C;
        ninja.anim = 0x69D1;
        redraw();
        return;
    case 0x9017:                                /* the computer shows the number */
        if (!does(args) || keep.spare[2])
            return;
        g.shown = SHOWS_CODE;
        ninja.anim = 0x69D1;
        g.panel_time = 1;
        g.points = 4;
        return;
    case 0x8FBE:
        L5_FLAGS |= 0x80;
        if (!does(args))
            return;
        at = room_last(9);
        if ((AT(at)[0] & 0x3F) < 8)
            return;
        --AT(at)[0];
        --AT(at - 3)[0];
        AT(0x9902)[0] = 4;
        ninja.anim = 0x69D6;
        redraw();
        return;
    case 0x9042:
        L5_FLAGS |= 0x80;
        return;
    }
}

static void trigger6(uint16_t which, uint16_t args)
{
    switch (which) {
    case 0x9140:
        if (!does(args))
            return;
        AT(0x9DCE)[0] = 0x8A;
        AT(0x9DE2)[0] = 0xCA;
        ninja.anim = 0x6A03;
        return;
    case 0x9158:
        jumps_off(3, 0x0E);
        return;
    case 0x915E:
        jumps_off(1, 0x0D);
        return;
    case 0x9179:
        L6_DARK |= 1;
        return;
    case 0x917F:
        if (does(args))
            L6_DARK |= 0x80;
        return;
    case 0x9188:
        if (g.dir != D_JUMP && ninja.up == 0x4A)
            zone_starts(0x9F49);
        return;
    case 0x91B7:
        if (does(args))
            switches(0x40, 0x163);
        return;
    case 0x91C2:
        if (does(args))
            switches(0x80, 0x166);
        return;
    case 0x91D5:
        if (L6_SWITCH == 0xC0)
            give_up();
        return;
    case 0x91DE:
        if (L6_SWITCH != 0xC0)
            give_up();
        return;
    case 0x91E7:
        if (does(args))
            safe_moves();
        return;
    case 0x936E:                                /* a candle */
        if (ninja.frame != 0x1A || (L6_CANDLES & 0x40))
            return;
        L6_CANDLES ^= AT(args)[0];
        L6_CANDLES |= 0x40;
        return;
    case 0x93B8:
        if (!g.dead && g.dir != D_JUMP)
            sinks(0x84);
        return;
    case 0x93D2:                                /* here a jump does not help */
        if (!g.dead && ninja.step < 0x80)
            sinks(0x84);
        return;
    }
}

void HOME(trigger)(uint16_t which, uint16_t args)
{
    switch (g.level) {
    case 1: trigger1(which, args); return;
    case 2: trigger2(which, args); return;
    case 3: trigger3(which, args); return;
    case 4: trigger4(which, args); return;
    case 5: trigger5(which, args); return;
    case 6: trigger6(which, args); return;
    }
}
