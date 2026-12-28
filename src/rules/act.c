/* How an actor moves: actions, animations, steps, and what is in the way. */
#include "rules.h"

uint8_t near_dir, near_dir2, near_dx, near_in, touched;
uint16_t touched_at;

static uint8_t hold_c, hold_b;      /* the head of the animation that runs */

/* Is the way of `dir` the one behind an actor that looks to `face`? */
uint8_t opposite(uint8_t dir, uint8_t face)
{
    return AT(P.opposite)[face] == dir >> 1;
}

void tell(uint8_t what)
{
    g.dir = what;
    g.bits |= 0x10;
}

/* An actor starts an action: a direction, or 8 and up. */
void act(actor_t *a, uint8_t what)
{
    uint8_t e, armed;
    uint16_t at;

    for (;;) {
        what &= 0x1F;
        e = what;
        a->dir = what;
        if (a->kind == NINJA) {
            g.blow = g.raw;
            if (g.level == 3 && L3_SMOKE)
                return;                         /* he cannot do a thing */
        }
        if (what >= 8) {
            at = P.kinds_b;
            break;
        }
        if (a->kind == NINJA) {
            e = g.raw;
            if (e == 4) {
                g.picking = 1;
                what = pick_up();
                continue;
            }
            if (e == 2) {
                a->anim = P.crouch;
                a->step = 0x80;
                return;
            }
            g.picking = 0;
            armed = g.armed;
        } else {
            armed = g.garmed;
        }
        at = WORD(P.kinds_a + (armed && armed < 4 ? 2 : 0));
        break;
    }
    a->anim = P.anims + AT(at + e)[0];
    a->step = 0x80;
}

/* The end of a movement that goes up or down. */
static void settle(actor_t *a)
{
    if (!(hold_c & 0x40))
        a->up -= hold_b;
}

static void act_over(actor_t *a)
{
    a->step = (a->step & 0x7F) | 0x40;
    if (a->kind == NINJA) {
        if (g.level == 6)
            L6_CANDLES &= ~0x40;
        if (g.dir == 0x0F) {
            a->dir = 0x80;
            a->flags &= ~F_FAST;
            g.dir = D_NONE;
            g.dir_before = D_NONE;
            return;
        }
        if (g.has_after) {
            g.has_after = 0;
            g.dir = D_NONE;
            do_act(g.after, hold_c, hold_b);
            return;
        }
    }
    a->dir = a->face * 2;
    a->flags &= ~F_FAST;
    if (a->kind == NINJA) {
        g.scripted = 0;
        g.halt = 3;
    }
}

/* The next picture of an action. An animation has pictures, up to one with bit 7.
 * A head before them says how often it repeats, and how the actor rises. */
void animate(actor_t *a)
{
    uint16_t at, count;
    uint8_t v, w;

    for (;;) {
        at = a->anim;
        count = 0;
        hold_c = 0;
        v = AT(at)[0];
        if (v & 0x80) {
            hold_c = v;
            hold_b = AT(at)[1];
            count = at + 2;
            at += 3;
        } else {
            hold_b = 0;
            if (v & 0x40)
                ++at;
        }
        at += a->step & 0x3F;
        g.cell = at;
        v = AT(at)[0];
        a->frame = v & 0x3F;
        ++a->step;
        if (count) {
            w = ++AT(count)[0];
            if (hold_c & 0x40)
                a->up = hold_b;
            else
                a->up += w == 1 ? hold_b * 2 : hold_b;
        }
        if (!(v & 0x80))
            return;
        if (v & 0x40) {                         /* a weapon goes into the hand */
            if (a->kind != NINJA) {
                g.garmed = g.gnext;
                return;
            }
            w = g.chosen;
            if (g.level == 1 && w == 2 && L1_HALVES < 2)
                w = 0;                          /* it is not whole yet */
            g.armed = w;
            if (w && w < 4 && (g.gflags & 0x80)) {
                g.gnext = w;
                g.gown = w;
                g.look = 0;
            }
            return;
        }
        if (count) {
            if ((hold_c & 0x1F) > AT(count)[0]) {
                a->step = 0x80;
                return;
            }
            AT(count)[0] = 0;
            settle(a);
            if (hold_c & 0x20) {                /* another one follows */
                ninja.anim = g.cell + 1;
                a->step = 0x80;
                continue;
            }
        }
        act_over(a);
        return;
    }
}

void next_frame(actor_t *a)
{
    ++a->frame;
    if (a->frame >= a->frames)
        a->frame = 0;
}

/* The step at p, as often as the actor is fast. */
static void step_add(actor_t *a, const uint8_t *p)
{
    uint8_t n = 1;

    if (a->flags & F_FAST4)
        n = 4;
    else if (a->flags & F_FAST)
        n = a->flags & F_FAST2 ? 3 : 2;
    g.mx = g.my = g.msx = g.msy = 0;
    do {
        g.msx += p[0];
        g.msy += p[1];
        g.mx += p[2];
        g.my += p[3];
    } while (--n);
}

/* The new place. */
void moved(actor_t *a)
{
    g.nx = a->x + g.mx;
    g.ny = a->y + g.my;
    g.nsx = a->sx + g.msx;
    g.nsy = a->sy + g.msy;
}

void stand(actor_t *a)
{
    g.mx = g.my = g.msx = g.msy = 0;
    moved(a);
}

/* The movement at an address: x and y in the picture, x and y on the ground. */
void move_by(actor_t *a, uint16_t at)
{
    step_add(a, AT(at));
}

/* A fault of the original: the actions from 0x10 up have no movement in the table, and
 * it takes numbers of the Spectrum's ROM. It happens when he comes into a room as he is
 * hit. For each action and side: the direction, then x and y in the picture and on the
 * ground. */
static const uint8_t stray[9][2][5] = {
    { { 0xCD, 0x4F, 0xD2, 0x41, 0x4E }, { 0xC3, 0x3C, 0xBD, 0x3E, 0xBD } },
    { { 0x40, 0x4E, 0xC4, 0x3C, 0xBD }, { 0x3D, 0xBD, 0x3C, 0xBE, 0x4C } },
    { { 0xFE, 0xC3, 0xCB, 0x11, 0x2A }, { 0x5C, 0x5C, 0x22, 0x5F, 0x5C } },
    { { 0xD1, 0x41, 0x4E, 0xC4, 0x3C }, { 0xBC, 0x3E, 0xBD, 0x3C, 0xBE } },
    { { 0x03, 0xA1, 0x0F, 0x38, 0x21 }, { 0x91, 0x5C, 0x7E, 0xA7, 0x20 } },
    { { 0x4E, 0xD2, 0x41, 0x4E, 0xC4 }, { 0x3B, 0xBD, 0x3E, 0xBD, 0x3C } },
    { { 0xAE, 0x11, 0xFF, 0xFF, 0xC3 }, { 0xCA, 0x11, 0x2A, 0x5D, 0x5C } },
    { { 0xC3, 0x3C, 0xBD, 0x3E, 0xBD }, { 0x3B, 0xBE, 0x4C, 0x49, 0x4E } },
    { { 0x10, 0xFF, 0xFF, 0xC3, 0xCB }, { 0x10, 0x2A, 0x5D, 0x5C, 0x22 } }
};

void move(actor_t *a, uint8_t what)
{
    uint16_t at = WORD(P.moves + (uint8_t)(what * 2));
    const uint8_t *p;

    if (what >= 0x10 && what < 0x19) {
        p = stray[what - 0x10][a->face & 1];
        a->dir = p[0];
        step_add(a, p + 1);
        return;
    }

    if (AT(at)[0]) {
        if (a->face & 1)
            at += 5;
        a->dir = AT(at)[0] - 1;
    }
    move_by(a, at + 1);
}

static void stop_walk(actor_t *a)
{
    if (a->kind == NINJA && !(g.blow == 2 && a->frame == 0x1F))
        a->frame = 8;
    stand(a);
}

/* One pass of an actor that is told where to go. bits[0] has bit 4 for an action,
 * and bits[1] is the direction. */
void walk(actor_t *a, uint8_t *bits)
{
    uint8_t d, same;

    if (g.dead) {
        stand(a);
        return;
    }
    if (a->step < 0x80) {
        d = bits[1];
        if (!(bits[0] & 0x10)) {
            if (d == D_NONE) {
                stop_walk(a);
                return;
            }
            same = d == a->dir;
            a->dir = d;
            if (!same && !(d & 1) && !opposite(d, a->face)) {
                a->face = d >> 1;
                if (a->kind == NINJA) {
                    a->frame = 8;
                    stand(a);
                    return;
                }
            }
            g.moved = d;
            move(a, d);
            next_frame(a);
            moved(a);
            return;
        }
        if (d == D_NONE) {
            stop_walk(a);
            return;
        }
        act(a, d);
        if (g.level == 3 && L3_SMOKE && a->kind == NINJA) {
            stand(a);
            return;
        }
    }
    animate(a);
    if (a->kind == NINJA) {
        d = g.dir;
        if (d == D_JUMP) {
            if (!(a->step & 0x80)) {
                a->frame = 8;
                stand(a);
                return;
            }
            d = g.dir_before;
        } else if (d < 8 || d >= 0x0F) {
            stand(a);
            return;
        }
        g.moved = d;
        move(a, d);
        moved(a);
        return;
    }
    stand(a);
}

/* The actor is at the new place. */
void put(actor_t *a)
{
    a->x = g.nx;
    a->y = g.ny;
    a->sx = g.nsx;
    a->sy = g.nsy;
}

/* Is the new place outside the picture? */
uint8_t outside(void)
{
    return g.nsx < 0x10 || g.nsx >= 0xE0 || g.nsy < 0x20 || g.nsy >= 0xC1;
}

uint8_t put_seen(actor_t *a)
{
    if (outside())
        return 1;
    put(a);
    return 0;
}

/* Is (x, y) in the zone at an address? It has y, x, half the height and half the width. */
uint8_t in_zone(uint16_t at, uint8_t x, uint8_t y)
{
    const uint8_t *p = AT(at);
    uint8_t d = y - p[0], n = (uint8_t)(p[2] * 2);

    if (y < p[0] || d >= n || (uint8_t)(d - n) == 0xFF)
        return 0;
    d = x - p[1];
    n = (uint8_t)(p[3] * 2);
    if (x < p[1] || d >= n || (uint8_t)(d - n) == 0xFF)
        return 0;
    return 1;
}

/* Looks for (zx, zy) in a list of zones that start something. The place of the
 * zone is in g.cell. */
uint8_t zone_find(uint16_t at)
{
    const uint8_t *p;

    for (;;) {
        if (in_zone(at, g.zx, g.zy)) {
            g.cell = at;
            return 1;
        }
        p = AT(at);
        if (p[3] & 0x80)
            return 0;
        at += p[2] & 0x80 ? 5 : p[5] & 0x80 ? 9 : 8;
    }
}

/* Is the new place on the floor of the room? 0: yes. 1: no. 0xFF: it leaves the room.
 * Sets F_WALL when it is not on the floor. */
uint8_t on_floor(actor_t *a)
{
    uint16_t at = g.floor_at;

    a->flags &= ~F_WALL;
    for (;;) {
        if (in_zone(at, g.nx, g.ny))
            return AT(at)[2] & 0x80 ? 0xFF : 0;
        if (AT(at)[3] & 0x80) {
            a->flags |= F_WALL;
            return 1;
        }
        at += 4;
    }
}

uint8_t floor_or_shut(actor_t *a)
{
    uint8_t r = on_floor(a);

    if (r != 0xFF) {
        if (!outside())
            return 0;
        a->flags |= F_SHUT;
        r = 0;
    }
    a->flags |= F_WALL;
    return r;
}

/* The distance on the ground. The result is 1 when they are in one line. */
uint8_t near(actor_t *a, actor_t *b)
{
    uint8_t p, q, dx, dy, c, m;

    p = a->x + 1;
    q = b->x + 1;
    c = 3;
    dx = p - q;
    if (p < q) {
        dx = -dx;
        c = 1;
    }
    p = a->y + 1;
    q = b->y + 1;
    m = 2;
    dy = p - q;
    if (p < q) {
        dy = -dy;
        m = 0;
    }
    near_dx = dx;
    if (dy < dx) {
        near_dir = c;
        near_dir2 = dy < 2 ? c : m;
        g.distance = dx;
        near_in = dy < 2;
    } else {
        near_dir = m;
        near_dir2 = dx < 2 ? m : c;
        g.distance = dy;
        near_in = dx < 2;
    }
    return near_in;
}

/* Does an actor at the new place touch the box at p: w, h, x, y? */
static uint8_t boxes(actor_t *a, uint8_t w, uint8_t h, uint8_t x, uint8_t y)
{
    if ((uint8_t)(g.ny + a->h) < y || (uint8_t)((h & 0x3F) + y) < g.ny)
        return 0;
    return (uint8_t)(g.nx + a->w) >= x && (uint8_t)((w & 0x3F) + x) >= g.nx;
}

actor_t *touches_actor(actor_t *a)
{
    actor_t *b;

    touched = 0;
    for (b = who; b != who + 4; ++b) {
        if ((b->hits & 0x80) || b->kind == a->kind || b->show == 0xFF)
            continue;
        if (boxes(a, b->w, b->h, b->x, b->y)) {
            a->flags |= F_ACTOR;
            return b;
        }
    }
    a->flags &= ~F_ACTOR;
    return 0;
}

/* Things of the room first, then the actors. */
actor_t *touches(actor_t *a)
{
    uint16_t at = g.solid_at;
    const uint8_t *p;

    if (at < 0xFF00) {
        for (;;) {
            p = AT(at);
            if (boxes(a, p[0], p[1], p[2], p[3])) {
                a->flags |= F_WALL;
                touched = p[1];
                touched_at = at;
                return 0;
            }
            if (p[1] & 0x80)
                break;
            at += 4;
        }
    }
    return touches_actor(a);
}

/* Puts an actor on the list of those in the picture. */
uint8_t shows(actor_t *a)
{
    if (a->show == 0xFF)
        return 0;
    g.cast[g.acted++] = a - who;
    return 1;
}

/* Is the new place at an exit of the room? 1: no. */
uint8_t exit_find(void)
{
    uint16_t at = P.exits + AT(P.exits_at)[g.room];
    uint8_t y, x, l;

    for (;;) {
        y = g.ny - AT(at)[0];
        x = g.nx - AT(at)[1];
        l = AT(at)[2];
        at += 2;
        if (g.ny >= AT(at - 2)[0] && y < 0x4A && g.nx >= AT(at - 1)[0] && x < 0x4A) {
            if (AT(at)[1] == 0xFF) {
                event = EV_EXIT;
                return 0;
            }
            g.room_next = l & 0x0F;
            g.entry = at;
            return 0;
        }
        if (l & 0x80)
            return 1;
        at += l & 0x10 ? 4 : 3;
    }
}
