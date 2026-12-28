/* The rooms, their guards and things, the clock, and the order of a pass. */
#include "rules.h"

static const uint8_t room_bit[8] = { 0x80, 0x40, 0x20, 0x10, 8, 4, 2, 1 };

static void faces(actor_t *a, uint8_t face)
{
    a->face = face;
    a->dir = face * 2;
}

/* --- the guard of the room ------------------------------------------------- */

/* The record of a guard: kind and room; flags; how often he stands up; strength;
 * facing and limit of hits; place; a second place, where he lies. */
void guard_store(void)
{
    uint8_t *p;

    if (g.record >= 0xFF00)
        return;
    p = AT(g.record);
    p[1] = guard.hits;
    p[2] = (p[2] & 0x0F) | guard.face << 6;
    p[5] = guard.sx;
    p[6] = guard.sy;
}

static void guard_comes(uint16_t at)
{
    const uint8_t *p = AT(at);

    if (g.room_before != g.room)
        g.garmed = 0;
    g.look2 = 0;
    if (g.level == 1)
        L1_BOAT = 0;
    guard.show = g.room;
    guard.kind = p[0] >> 4;
    if (guard.kind >= 4) {
        faces(&guard, p[1] >> 6);
        guard.frames = p[1] & 0x0F;
        guard.up = g.level == 4 && g.room == 8 ? 0x4A : 0x22;
        enter_place(&guard, at + 3);
        g.creature = at;
        creature_enter();
        return;
    }
    g.gflags = p[1];
    g.gnext = g.gown = p[1] & 0x0F;
    g.grasp = AT(0x5E6D)[g.gown];
    g.record = at + 2;
    guard.hits = p[3];
    g.gplan[5] = 0;
    guard.step = 0;
    g.look = 0;
    g.harm[0] = 0;
    g.harm[1] = p[4] & 0x0F;
    guard.frames = 8;
    guard.w = guard.h = 3;
    faces(&guard, p[4] >> 6);
    guard.up = g.level == 4 && g.room == 8 ? 0x4A : 0x22;
    enter_place(&guard, at + (p[3] & 0x80 ? 6 : 4));
}

void guard_enter(void)
{
    uint16_t at;
    uint8_t n;

    guard.flags = 0;
    guard.frame = 0;
    guard_store();
    at = P.guards;
    n = AT(at)[0];
    ++at;
    while (n--) {
        if ((AT(at)[0] & 0x0F) == g.room) {
            guard_comes(at);
            return;
        }
        at += 9;
    }
    g.record = 0xFF00 | (g.record & 0xFF);
    g.garmed = 0;
    g.gflags = 0;
    guard.hits = 0x16;
    at = P.creatures;
    n = AT(at)[0];
    ++at;
    while (n--) {
        if ((AT(at)[0] & 0x0F) == g.room) {
            guard_comes(at);
            return;
        }
        at += 6;
    }
    guard.show = 0xFF;
}

/* The beaten guards of the other rooms get up, in time. */
static void guards_rest(void)
{
    uint8_t *p, n, v;

    if ((g.passes & 0x0F) != 0x0F)
        return;
    p = AT(P.guards);
    n = *p++;
    for (; n; --n, p += 9) {
        if ((p[0] & 0x0F) == g.room)
            continue;
        v = p[3];
        if ((v & 0x80) && !(v & 0x20) && (v & 0x1F) < 0x15)
            ++p[3];
    }
}

static void guards_new(void)
{
    uint8_t *p = AT(P.guards), n = *p++;

    for (; n; --n, p += 9) {
        p[2] = (p[2] & 0xF0) | p[2] >> 4;
        p[3] = 0x16;
    }
}

/* --- the things ------------------------------------------------------------ */

static void find_none(void)
{
    g.find_height = 3;
    g.find = 0;
    g.find_shows = 0;
}

static uint8_t bit_of_room(uint8_t *p)
{
    return p[g.room >> 3] & room_bit[g.room & 7];
}

static void bit_set(uint8_t *p)
{
    p[g.room >> 3] |= room_bit[g.room & 7];
}

/* The thing of the room, unless he has it. */
static void find_enter(void)
{
    uint16_t at;
    uint8_t b, c, n;

    g.find_pic = room_last(g.room);
    if ((g.level == 1 && g.room == 1) || (g.level == 4 && g.room == 12)) {
        g.find = 0;
        g.find_shows = 1;
        return;
    }
    at = room_found(P.finds_at);
    if (!at) {
        find_none();
        return;
    }
    b = AT(at)[0];
    at = P.finds + AT(at)[1];
    c = AT(at)[0];
    n = c & 0x3F;
    if (keep.have[n]) {
        if (g.level == 1 && keep.have[n] == 2 && !bit_of_room(g.taken)) {
            b = 0;                              /* the other half */
        } else if (!(g.level == 2 && c == 0xCF) && !(g.level == 5 && n == 4)) {
            find_none();
            g.find_at = at;
            return;
        }
    }
    if (n == 4 && (g.level == 1 || g.level == 5) && g.found_flag) {
        find_none();
        g.find_at = at;
        return;
    }
    g.find = c;
    g.find_height = b >> 6;
    g.find_shows = b & 0x20 ? 0x80 : 0;
    g.find_at = at;
}

/* The thing blinks when he comes in: it is the last picture of the room. */
static void find_blinks(void)
{
    uint8_t v;

    if (!(g.level == 1 && g.room == 1) && !(g.level == 4 && g.room == 12)) {
        v = g.find & 0x7F;
        if (g.level == 6 && v == 0x0E && L6_SAFE < 2)
            return;
        if (v != 7 && !keep.have[7])
            return;
    }
    v = g.find_shows;
    if (!v)
        return;
    ++v;
    if (v & 0x10) {
        AT(g.find_pic)[0] &= ~0x40;
        g.find_shows = 0;
        return;
    }
    g.find_shows = v ^ 0x40;
    AT(g.find_pic)[0] ^= 0x40;
}

/* The hand is at the thing: he has it. */
static void find_take(void)
{
    uint8_t n;

    if (!g.taking || (ninja.step & 0x0F) < 3)
        return;
    if (g.level == 2 && g.find == 0xCF) {       /* a bottle that is not good for him */
        g.taking = 0;
        g.panel_time = 1;
        g.shown = 0x0F;
        hurts(8);
        return;
    }
    n = g.find & 0x1F;
    if (n == 2 && g.level == 1) {
        ++L1_HALVES;
    }
    if (n == 4 && (g.level == 1 || g.level == 5)) {
        g.found_flag = 1;
        keep.stars = g.level == 5 ? keep.stars + 3 : 6;
    }
    keep.have[n] = n;
    g.panel_time = 1;
    if (!(g.find & 0x80))
        AT(g.find_pic)[0] |= 0x40;
    bit_set(g.taken);
    g.find = 0;
    g.taking = 0;
    g.points = 4;
    g.shown = n;
}

/* --- another room ---------------------------------------------------------- */

static uint16_t by_room(uint16_t at)
{
    return WORD(at + (uint8_t)(g.room * 2));
}

/* The ninja comes in at g.entry: facing, x, y, and with bit 4 a height. */
void room_enter(void)
{
    const uint8_t *p = AT(g.entry);
    uint8_t v, n;
    uint16_t at;

    g.room_before = g.room;
    g.room = g.room_next;
    ninja.up = p[0] & 0x10 ? p[3] : 0x22;
    if (!g.scripted) {
        v = p[0] >> 5 & 3;
        if (g.dir == D_NONE) {
            faces(&ninja, v);
        } else if (g.dir < 8 && g.dir >> 1 != v) {
            faces(&ninja, v);
            g.dir = v * 2;
        }
    }
    enter_place(&ninja, g.entry);
    g.zone_at = by_room(P.zones);
    g.solid_at = by_room(P.solids);
    g.floor_at = by_room(P.floors);
    g.trigger_at = 0;
    at = P.triggers;
    n = AT(at)[0];
    for (++at; n; --n, at += 3)
        if (AT(at)[0] == g.room) {
            g.trigger_at = WORD(at + 1);
            break;
        }
}

void room_start(void)
{
    g.fights = 0;
    g.leaving = 0;
    g.halt = 0;
    g.scripted = 0;
    g.picking = 0;
    g.bob = 0;
    g.has_after = 0;
    guard.step = 0;
    blade.show = 0xFF;
    blade2.show = 0xFF;
    ninja.show = g.room;
    g.room_at = room_list(g.room);
    guard_enter();
    level_enter();
    find_enter();
    if (!bit_of_room(g.seen)) {
        g.points = 1;
        bit_set(g.seen);
    }
    event = EV_ROOM;
}

/* What starts by itself where he stands. */
void triggers_run(void)
{
    uint16_t at = g.trigger_at;
    const uint8_t *p;

    if (g.scripted || !at)
        return;
    for (;;) {
        ++at;
        if (in_zone(at, ninja.x, ninja.y)) {
            trigger(WORD(at + 4), at + 6);
            return;
        }
        p = AT(at);
        if (p[3] & 0x80) {
            triggers_none();
            return;
        }
        at += p[-1];
    }
}

/* --- the numbers ----------------------------------------------------------- */

static uint8_t bcd_add(uint8_t *p, uint8_t v, uint8_t carry)
{
    uint8_t lo = (*p & 15) + (v & 15) + carry, hi = (*p >> 4) + (v >> 4);

    if (lo > 9) {
        lo -= 10;
        ++hi;
    }
    carry = hi > 9;
    if (carry)
        hi -= 10;
    *p = hi << 4 | lo;
    return carry;
}

static void score_add(void)
{
    uint8_t i = 3, carry = 0;
    const uint8_t *p;

    if (!g.points)
        return;
    p = AT(P.points + (uint8_t)(g.points * 3));
    g.points = 0;
    while (i--) {
        --p;
        carry = bcd_add(&keep.score[i], *p, carry);
    }
}

static void clock_goes(void)
{
    uint8_t i = 3;

    if ((g.passes & 0x0F) != 0x0F)
        return;
    while (i--) {
        bcd_add(&keep.clock[i], 1, 0);
        if (i && keep.clock[i] >= 0x60)
            keep.clock[i] = 0;
        else
            break;
    }
}

/* --- the pass -------------------------------------------------------------- */

static void things_wait(void)
{
    if (!g.panel_time)
        return;
    if (++g.panel_time >= 0x40)
        show_thing(g.panel);
}

void rules_pass(void)
{
    uint8_t v;

    event = EV_NONE;
    level_pass();
    find_blinks();
    v = key_scan();
    g.key = v == g.key_before ? D_NONE : v;
    g.key_before = v;
    g.acted = 0;
    v = ninja_think();
    if (event == EV_EXIT)
        return;
    if (v != STOP_ALL) {
        blade_think(&blade);
        if (guard.kind >= 4) {
            creature_think();
        } else {
            guard_think();
        }
        if (event)
            return;
        blade_think(&blade2);
        if ((g.level & ~2) == 1 && g.dead && g.dead < 0x80 && (g.passes & 1))
            ++g.splash;
    }
    ++g.passes;
    find_take();
    clock_goes();
    score_add();
    guards_rest();
    things_wait();
    if (ninja.dir & 0x80) {
        event = EV_DEAD;
        return;
    }
    if (g.leaving == 0xFF) {
        room_enter();
        room_start();
        return;
    }
    triggers_run();
    if (event)
        return;
    if (g.key == 'H') {
        event = EV_MUSIC;
    } else if (g.key == 'J') {
        keep.mode = keep.mode == 2 ? 0 : keep.mode + 1;
        AT(P.start_state)[1] = keep.mode;
        event = EV_MODE;
    } else if (g.key == 'Q') {
        give_up();
    }
}

/* --- lives and levels ------------------------------------------------------ */

static void stands_still(void)
{
    g.dead = 0;
    ninja.step = 0;
    ninja.face = 0;
    guard.step = 0;
    g.picking = 0;
    g.bits = 0;
    ninja.dir = 1;
    g.dir = D_NONE;
    ninja.flags &= ~F_FAST;
}

static void comes_in(void)
{
    faces(&ninja, AT(g.entry)[0] >> 5 & 3);
    room_enter();
    room_start();
}

uint8_t rules_life(void)
{
    triggers_none();
    stands_still();
    if (keep.lives) {
        if (--keep.lives)
            ninja.frame = 8;                    /* the lives are drawn with this picture */
        return 1;
    }
    if (keep.have[15]) {
        keep.have[15] = 0;
        g.shown = 0;
        g.panel_time = 0;
        return 1;
    }
    if (g.level == 5) {
        AT(P.start_state)[9] = keep.clock[1];
        AT(P.start_state)[10] = keep.clock[2];
    }
    return 0;
}

void HOME(rules_again)(void)
{
    ninja.hits = 0x16;
    comes_in();
}

void rules_stay(void)
{
    stands_still();
    comes_in();
}

/* A key of the level that is over is no use in the next. */
void rules_leave(void)
{
    static const uint8_t used[4] = { 8, 10, 11, 12 };

    g.points = 5;
    score_add();
    if (keep.have[15])
        ++keep.lives;
    keep.have[15] = 0;
    if (g.level < 5)
        keep.have[used[g.level - 1]] = 0;
    if (g.level == 1 && L1_HALVES < 2)
        keep.have[2] = 0;
    if (g.level == 3)
        keep.have[5] = 0;
    if (g.level == 4) {
        keep.have[13] = 0;
        keep.spare[0] = keep.clock[1];
        keep.spare[1] = keep.clock[2];
    }
}

/* A new game in the level that is in RAM. */
void rules_start(void)
{
    uint8_t *p, *q, n;

    for (n = 0; n < 16; ++n)
        AT(room_last(n))[0] &= ~0x40;
    g.taken[0] = g.taken[1] = g.seen[0] = g.seen[1] = 0;
    g.garmed = g.gnext = g.gown = 0;
    g.passes = 0;
    g.dead = 0;
    g.picking = 0;
    g.fights = g.tries = g.leaving = g.turns = 0;
    g.found_flag = 0;
    g.gflags = 0;
    level_start();
    ninja.hits = 0x16;
    guard.hits = 0x16;
    g.armed = g.chosen = 0;
    g.panel_time = 0;
    g.room = 0;
    g.record = 0xFF00;
    guards_new();
    p = AT(P.start_state);
    q = (uint8_t *)&keep;
    for (n = 0; n < sizeof keep; ++n)
        q[n] = p[n];
    g.thing = 6;
    show_thing(0);
    g.gnext = g.garmed = 0;
    g.room_next = 0;
    g.entry = WORD(P.start) + 2;
    faces(&ninja, AT(g.entry)[0] >> 5 & 3);
    room_enter();
    room_start();
}

/* A level that was read: the records of the actors, and all that the original has in
 * its code. The things that he has come from the level before. */
void rules_level(uint8_t level)
{
    uint8_t *p, *q, n;

    p = (uint8_t *)&g;
    for (n = 0; n < sizeof g; ++n)
        p[n] = 0;
    g.level = level;
    P = places[level - 1];
    if (level > 1) {
        p = AT(P.start_state);
        q = (uint8_t *)&keep;
        for (n = 0; n < sizeof keep; ++n)
            p[n] = q[n];
    }
    p = (uint8_t *)who;
    for (n = 0; n < sizeof who; ++n)
        p[n] = 0;
    for (n = 0; n < 4; ++n) {
        who[n].w = who[n].h = 3;
        who[n].face = 1;
        who[n].dir = 2;
        who[n].frames = 8;
        who[n].up = 0x22;
        who[n].x = 0x6C;
        who[n].y = 0x84;
        who[n].sx = 0x20;
        who[n].sy = 0x62;
    }
    blade.kind = WEAPON;
    guard.kind = 1;
    guard.w = guard.h = 4;
    guard.face = 2;
    guard.dir = 4;
    place_at(&guard, 0x797C);
    guard.x = 0x9A;
    guard.y = 0x84;
    blade2.kind = WEAPON | 0x80;
    g.gdir = 2;
    g.harm[1] = 2;
    g.gharm[1] = 9;
    g.raw = D_NONE;
    g.grasp = 7;
    g.rest = 2;
    g.dir = D_NONE;
    level_loaded();
    rules_start();
}
