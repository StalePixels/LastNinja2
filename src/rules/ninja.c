/* The ninja, what the player tells him, the rooms, and what he finds. */
#include "rules.h"

/* --- the controls ---------------------------------------------------------- */

/* The half rows of the keyboard, each from bit 0 up. */
static const uint8_t key_codes[8][5] = {
    { 0x0E, 'Z', 'X', 'C', 'V' }, { 'A', 'S', 'D', 'F', 'G' }, { 'Q', 'W', 'E', 'R', 'T' }, { '1', '2', '3', '4', '5' },
    { '0', '9', '8', '7', '6' }, { 'P', 'O', 'I', 'U', 'Y' }, { 0x0D, 'L', 'K', 'J', 'H' }, { 0x0F, 0x10, 'M', 'N', 'B' } };

/* The key that is down, alone in its row. 0xFF: none. */
uint8_t key_scan(void)
{
    uint8_t row, n, v;

    for (row = 0; row < 8; ++row) {
        v = keys_row(row);
        for (n = 0; n < 5; ++n)
            if (v == (uint8_t)(1 << n))
                return key_codes[row][n];
    }
    return D_NONE;
}

/* What a reading of the joystick means. 0xFF: it became a jump. */
static uint8_t stick_state(uint8_t v)
{
    uint8_t old = g.bits;

    g.bits = v;
    if (!(v & 0x10))
        return v;
    if (old == v)
        return 0;
    if (g.dir == D_NONE || ninja.frame >= 8 || opposite(ninja.dir, ninja.face))
        return v;
    if (g.any)
        return 1;
    g.dir_before = (g.dir & 3) == 3 ? ninja.dir : g.dir;
    g.dir = D_JUMP;
    return 0xFF;
}

/* Joystick, then 6 to 0, then 1 to 5. */
void HOME(read_stick)(void)
{
    uint8_t v, at = 0;

    v = stick_read();
    if (!v || v >= 0x20) {
        v = keys_row(4);
        if (v) {
            v = v >> 1 | (v & 1 ? 0x10 : 0);
            at = 22;
        } else {
            v = keys_row(3);
            at = 11;
        }
    }
    v = stick_state(v);
    if (v == 0xFF)
        return;
    v &= 0x0F;
    if (v >= 11) {
        v = 0;
        at = 0;
    }
    v = AT(P.joystick + at)[v];
    g.raw = v;
    if (v != D_NONE)
        v = (v + (keep.mode == 0 ? 0xFF : keep.mode == 1 ? 1 : 0)) & 7;
    g.dir = v;
}

static void things_show(void)
{
    uint8_t v = keep.have[g.thing];

    show_thing(v == 0xFF ? 0 : v);
}

void things_next(void)
{
    do
        g.thing = g.thing + 1 < 0x10 ? g.thing + 1 : 6;
    while (!keep.have[g.thing]);
    things_show();
}

static void things_before(void)
{
    do {
        --g.thing;
        if (g.thing < 7)
            g.thing = 0x10;
    } while (!keep.have[g.thing]);
    things_show();
}

static void weapon_next(void)
{
    uint8_t v;

    do {
        g.chosen = g.chosen + 1 < 6 ? g.chosen + 1 : 0;
        v = keep.have[g.chosen];
    } while (!v || (v == 4 && !keep.stars));
    tell(0x11);
}

/* The ninja bends down. The result is what he does: 0x14 and up when his hand is
 * at a thing. */
uint8_t HOME(pick_up)(void)
{
    uint8_t v = 0x17;
    const uint8_t *p;

    if (g.find && !(g.level == 6 && g.room == 14 && L6_SAFE < 2)) {
        g.zx = ninja.x;
        g.zy = ninja.y;
        if (zone_find(g.find_at + 1)) {
            p = AT(g.cell);
            if (p[4] == 0xFF || p[4] == ninja.face) {
                g.taking = 1;
                v = 0x14 + g.find_height;
            }
        }
    }
    tell(v);
    return v;
}

void look_at_keys(void)
{
    g.any = 0;
    g.picking = 0;
    switch (g.key) {
    case 'P':
        g.picking = 1;
        pick_up();
        return;
    case 0x0F:
        weapon_next();
        return;
    case 0x0D:
        things_next();
        return;
    case 0x0E:
        things_before();
        return;
    }
    if (g.halt < 3) {
        ++g.halt;
        return;
    }
    read_stick();
}

/* --- what he does ---------------------------------------------------------- */

static void leap(uint16_t at, uint8_t what, uint8_t c, uint8_t b)
{
    AT(at)[0] = c | 0x80;
    AT(at)[1] = b;
    g.dir = what;
    act(&ninja, what);
}

/* A movement up or down goes before a leap. */
static void lift(uint16_t at, uint8_t c, uint8_t b)
{
    AT(at)[0] = (AT(at)[0] & 0xBF) | (c & 0x40);
    AT(at)[1] = b;
}

void HOME(hurts)(uint8_t c)
{
    if (ninja.hits > c) {
        ninja.hits -= c;
        return;
    }
    ninja.hits = 0x80;
    ninja.dir = 0x80;
    ninja.flags &= ~F_FAST;
    g.scripted = 0;
}

void ninja_dies(void)
{
    if ((ninja.dir & 0x80) || g.dir == 0x0F)
        return;
    ninja.hits = 0;
    tell(0x0F);
    act(&ninja, 0x0F);
}

void HOME(give_up)(void)
{
    if (g.scripted)
        return;
    g.scripted = 0x14;
    ninja_dies();
}

/* The things that a zone can start. c and b are its two numbers. */
void HOME(do_act)(uint8_t n, uint8_t c, uint8_t b)
{
    uint16_t a = P.anims;

    switch (n) {
    case 0:                                     /* falls or leaps, and is dead after it */
        ninja.hits = 0;
        /* fall through */
    case 8:
    leap:
        ninja.flags |= F_FAST;
        leap(a, 0x0B, c, b);
        return;
    case 1:                                     /* sinks */
        if (g.dead || g.dir == 0x0F || (ninja.dir & 0x80))
            return;
        g.dead = 4;
        ninja.frame = 8;
        g.dir = D_NONE;
        g.splash = 0;
        ninja.step = 0;
        ninja.hits = 0;
        return;
    case 2:
        ninja_dies();
        return;
    case 3:
        lift(a + 10, c, b);
        g.bob = 0;
        leap(a + 4, 8, c, b);
        return;
    case 4:
        lift(a + 20, c, b);
        leap(a + 24, 9, c, b);
        return;
    case 5:
        lift(a + 36, c, b);
        leap(a + 30, 0x0A, c, b);
        return;
    case 6:
        if (g.level == 1) {
            g.ride = 1;
            g.scripted = 0;
            ninja.flags &= ~F_WALL;
        }
        return;
    case 7:
        if (g.level == 3) {
            L3_SMOKE = 1;                         /* poison */
            ninja.frame = 8;
            if (!(g.passes & 1))
                return;
            c = 1;
        }
        hurts(c);
        return;
    case 9:
        ninja.flags &= ~F_FAST;
        g.scripted = 0;
        return;
    case 10:
        if (g.level == 1)
            L1_DOWN = 0x40;
        g.dir = 0x18;
        act(&ninja, 0x18);
        return;
    case 11:
        g.kc = c;
        g.kb = b;
        g.dir = 0x0C;
        act(&ninja, 0x0C);
        return;
    case 12:
        c = g.kc;
        b = g.kb;
        goto leap;
    }
}

/* Leaves the room, or is in the way of its edge. Sets g.leaving. */
static void edge(actor_t *a, uint8_t v)
{
    g.leaving = v;
    if (v && exit_find()) {
        g.leaving = 0;
        a->flags |= F_WALL;
    }
}

/* A step that a jump forces: only the edge of the picture stops him. */
static void goes_through(void)
{
    ninja.flags &= ~F_WALL;
    g.block_try = 1;
    edge(&ninja, outside() ? 0xFF : 0);
    if (g.leaving || !(ninja.flags & F_WALL))
        put(&ninja);
}

/* Is there something at his place that starts? 1: it did, and his pass is over. */
uint8_t scenery_acts(void)
{
    const uint8_t *p;

    if (g.dir == 0x0F || (ninja.dir & 0x80) || g.zone_at >= 0xFF00 || g.has_after || g.scripted)
        return 0;
    if (!zone_find(g.zone_at))
        return 0;
    if ((ninja.step & 0x80) && g.dir == D_JUMP) {
        goes_through();
        return 1;
    }
    p = AT(g.cell);
    if ((p[5] & 0x3F) == 3 && p[8] != ninja.face)
        return 1;
    put_seen(&ninja);
    if (p[2] & 0x80) {
        g.scripted = (p[4] & 0x3F) + 1;
        do_act(p[4] & 0x3F, p[6], p[7]);
    } else {
        zone_starts(g.cell);
    }
    return 1;
}

/* A zone starts what it has: how, then what comes after it. */
void HOME(zone_starts)(uint16_t at)
{
    const uint8_t *p = AT(at);
    uint8_t how, last;

    how = p[5] & 0x3F;
    last = p[4] & 0x3F;
    if (last == 3) {
        do_act(3, p[6], p[7]);
        return;
    }
    if (last == 4 || last == 5) {
        uint8_t c = p[6], b = p[7];

        if (p[8] == ninja.face) {
            do_act(last, c, b);
            return;
        }
        g.has_after = 1;                        /* from this side it is a fall */
        g.after = 2;
        c = (c & 0xC0) + ((c & 0x1F) >> 1) + 5;
        if (!(c & 0x40))
            b <<= 1;
        do_act(8, c, b);
        return;
    }
    g.has_after = 1;
    g.after = last;
    g.scripted = how + 1;
    do_act(how, p[6], p[7]);
    return;
}

/* When the way is blocked: along it. 0: no way. */
static uint8_t along(void)
{
    uint8_t v = g.dir;

    if (v >= 8 && v != D_JUMP)
        return 0;
    if (v == D_JUMP)
        g.block_try = 1;
    v = g.moved;
    if (v >= 8) {
        if (v != D_JUMP)
            return 0;
        g.block_try = 1;
    }
    v = AT(P.retries)[v];
    if (v == 0xFF)
        return 0;
    if (v == 0x80) {
        if (g.zone_at < 0xFF00) {
            if (zone_find(g.zone_at))
                return 0;
        } else if ((uint8_t)(g.zy - 0x5D) < 0x43 && g.zx >= 0x5C) {
            return 0;       /* a fault: with no list, the original takes its ROM for one */
        }
        v = ninja.dir;
    }
    move(&ninja, v);
    moved(&ninja);
    return 1;
}

/* Works out where the step ends. 1: something of the scenery started. */
static uint8_t steps(void)
{
    uint8_t v = on_floor(&ninja);

    if (v == 1) {
        if ((g.level == 1 && g.ride) || g.block_try || !along())
            return scenery_acts();
        v = on_floor(&ninja);
        if (v == 1 || (v == 0 && g.block_try))
            return scenery_acts();
    }
    if (v == 0) {
        g.block_try = 0;
        g.ride = 0;
        v = outside() ? 0xFF : 0;
    }
    edge(&ninja, v);
    return 0;
}

/* Is the button down? The reading does not count for anything else. */
static uint8_t fire_pressed(void)
{
    uint8_t bits = g.bits, dir = g.dir, v;

    g.any = 1;
    read_stick();
    v = g.bits & 0x10;
    g.bits = bits;
    g.dir = dir;
    return v;
}

uint8_t ninja_think(void)
{
    uint8_t v;
    actor_t *b;

    shows(&ninja);
    if (ninja.dir & 0x80)
        return 0;
    v = g.dead;
    if (v) {
        v += 4;
        g.dead = v;
        if (v >= 0x90) {                        /* he sinks into another room */
            if (g.level == 6 && g.room == 4 && g.thing != 9) {
                g.dead = 0;
                ninja_dies();
                return STOP_ALL;
            }
            g.scripted = 1;
            g.dead = 0;
            g.leaving = 0xFF;
            g.nx = ninja.x;
            g.ny = ninja.y;
            exit_find();
            return STOP_ALL;
        }
        if ((v & 0x7F) >= 0x10) {
            if (g.level == 1 || g.level == 3) { /* the water closes over him first */
                g.dead = 0x10;
                if (g.splash < 0x0C)
                    return 0;
            }
            ninja.dir |= 0x80;
            return 0;
        }
        goto told;
    }
    if (g.level == 4) {                         /* the lift */
        v = L4_LIFT;
        if (v == 0x80)
            return 0;
        if (v >= 0xC1) {
            if (v < 0xC3) {
                ninja.flags |= F_FAST;
                move(&ninja, 8);
                next_frame(&ninja);
                moved(&ninja);
                ninja.frame = 8;
                if (g.passes & 1)
                    put(&ninja);
                return 0;
            }
            g.dir = D_NONE;
            ninja.flags &= ~F_FAST;
            goto free;
        }
    } else if (g.level == 5) {
        if (L5_COPTER >= 0x80)
            return 0;                           /* the helicopter has him */
    } else if (g.level == 6 && (L6_COPTER & 0x80)) {
        if (!fire_pressed())
            return 0;                           /* he hangs there until the button */
        L6_COPTER &= ~0x80;
        zone_starts(0x9F41);
        return 0;
    }
    if (ninja.step >= 0x80)
        goto told;
    look_at_keys();
free:
    walk(&ninja, &g.bits);
    if (ninja.frame < 8 || g.dir == D_JUMP)
        ++g.fights;
    else if (g.fights & 0x7F)
        --g.fights;
    if (g.level == 3) {
        v = in_smoke();
        if (v == 1)
            return 0;
        if (v)
            goto goes;
    }
    if (g.dir == D_JUMP) {
        v = -AT(P.bobs + ((ninja.step - 1) & 0x0F))[0];
        g.bob = v;
    }
    switch (g.dir) {
    case 8: case 9: case 0x0A:
        edge(&ninja, outside() ? 0xFF : 0);
        if (!g.leaving)
            put(&ninja);
        return 0;
    case 0x0B:
        put_seen(&ninja);
        return 0;
    case 0x0C: case 0x0D: case 0x0E:
        put(&ninja);
        return 0;
    }
goes:
    g.zx = g.nx;
    g.zy = g.ny;
    if (steps())
        return 0;
    if (g.leaving == 0xFF || (ninja.flags & F_WALL))
        return 0;
    g.scripted = 0;
    g.halt = 3;
    b = touches(&ninja);
    v = ninja.flags;
    if (!(v & (F_ACTOR | F_WALL))) {
        put(&ninja);
        return 0;
    }
    if (v & F_ACTOR) {
        /* A fault: when he touches a thing after an actor, the kind is a byte of the
         * list of things. */
        v = (b ? b->kind : AT(touched_at + 6)[0]) & 0x7F;
        if (v == WEAPON || (g.level == 1 && (v == 9 || v == 5)) || (g.level == 3 && v == 8))
            put(&ninja);
        else if (g.level == 5 && v == 0x0D)
            give_up();
        return 0;
    }
    if (touched & 0x40) {
        scenery_acts();
        return 0;
    }
    if (!along())
        return 0;
    touches(&ninja);
    if (!(ninja.flags & F_WALL)) {
        put(&ninja);
        return 0;
    }
    if (touched & 0x40)
        scenery_acts();
    return 0;

told:
    if (g.dir >= 8)
        goto free;
    g.aimed = g.raw;
    walk(&ninja, &g.bits);
    if (guard.show == 0xFF || guard.kind >= 4)
        return 0;
    if (g.armed >= 4 && !(g.armed == 4 && !keep.stars) && g.raw == 7)
        return 0;
    strike(&ninja);
    return 0;
}
