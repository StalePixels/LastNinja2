/* Blows, weapons that fly, and the guards. */
#include "rules.h"

/* An actor is hit, or beaten. */
void hurt(actor_t *a, uint8_t what, uint8_t points)
{
    if (points)
        g.points = points;
    if (a == &guard)
        g.gdir = what;
    else
        g.dir = what;
    act(a, what);
    a->flags |= F_STRUCK;
    g.look = 0;
}

/* Does the blow of an actor land? */
void strike(actor_t *a)
{
    actor_t *b = a == &ninja ? &guard : &ninja;
    uint8_t *harm = a == &ninja ? g.harm : g.gharm;
    uint8_t v = a == &ninja ? g.gdir : g.dir;
    uint8_t w = a == &ninja ? g.armed : g.garmed;
    uint8_t p, n;
    uint16_t at;

    if ((b->hits & 0xC0) || (v >= 8 && v != D_NONE))
        return;
    p = AT(a->anim)[0];
    if (!(p & 0x40))
        return;
    if ((p & 0x1F) != a->frame)
        return;
    if (b->flags & F_STRUCK) {
        b->flags &= ~F_STRUCK;
        return;
    }
    if (a->frame == 0x10 || w >= 4)
        w = 0;
    g.reach = AT(0x5E6D)[w];
    at = 0x5E71 + (uint8_t)(w * 16) + (uint8_t)(g.aimed * 2);
    if (!near(a, b) || g.distance >= g.reach || near_dir2 != a->face || b->frame == 0x1F)
        return;
    n = AT(at)[0];
    if (g.level == 6 && a != &ninja && L6_DARK && !(L6_DARK & 0x80))
        n += harm[0] * 2;                       /* in the dark a guard hits harder */
    n += harm[0];
    harm[0] = n;
    if (n >= harm[1]) {
        harm[0] = 0;
        v = AT(at)[1];
        n = b->hits;
        b->hits = n - v;
        if (n <= v) {
            b->hits = 0x80;
            hurt(b, 0x0F, a == &ninja ? 3 : 0);
            return;
        }
        n = 2;
    } else {
        n = 0;
    }
    if (a == &ninja)
        g.points = n;
    hurt(b, p & 0x20 ? 0x12 : 0x13, 0);
}

/* --- the weapons ----------------------------------------------------------- */

static uint8_t hide(actor_t *a)
{
    a->show = 0xFF;
    return 1;
}

/* A weapon flies on, over the zones that a leap can cross. 1: it is gone. */
static uint8_t fly_on(actor_t *a)
{
    if (g.zone_at < 0xFF00) {
        g.zx = g.nx;
        g.zy = g.ny;
        if (zone_find(g.zone_at))
            return 0;
    }
    return hide(a);
}

static uint8_t fly(actor_t *a)
{
    if (!(g.level == 1 && (a->kind & 0x80) && guard.kind == 4) && on_floor(a) == 0xFF)
        return fly_on(a);
    touches(a);
    if (!(a->flags & (F_ACTOR | F_WALL)))
        return 0;
    if (a->flags & F_WALL)
        return fly_on(a);
    if (a->kind & 0x80) {
        if (touches_actor(a) != &ninja)
            return 0;
        g.gharm[0] = 0;
        ninja.hits = 0x80;
        hurt(&ninja, 0x0F, 0);
        return hide(a);
    }
    if (g.level == 2) {
        if ((g.armed == 5) != (guard.kind == 0x0A))
            return 0;
    } else if (g.level == 3) {
        if ((g.armed == 5) != (guard.kind == 0x0A))
            return 0;
        if (g.armed == 5) {
            if (!L3_LIT)
                return hide(a);                 /* the bottle does not burn */
            L3_BEAST |= 0x40;
        }
    } else if (g.level == 5 && guard.kind == 0x0D) {
        L5_FLAGS |= 0x40;
    }
    guard.hits = 0x80;
    if (guard.kind >= 4) {
        g.points = 3;
        return hide(a);
    }
    g.harm[0] = 0;
    hurt(&guard, 0x0F, 3);
    return hide(a);
}

/* The weapon in a hand, or one that was thrown. */
uint8_t blade_think(actor_t *a)
{
    actor_t *b = a == &blade ? &ninja : &guard;
    uint8_t what = a == &blade ? g.dir : g.gdir;
    uint8_t w = a == &blade ? g.armed : g.garmed;
    uint8_t n, x, v;
    const uint8_t *p;

    if (what == 0x11 ? w < 4 : w < 4) {
        a->show = 0xFF;
        if (!w)
            return 0;
        a->dir = b->dir;
        a->face = b->face;
        p = AT(WORD(P.grips + (uint8_t)(w * 2 + (b->face != 1 && b->face != 2)) * 2));
        n = b->frame;
        if (n < 8 && opposite(a->dir, a->face))
            n = 7 - n;
        p += n * 3;
        v = p[0];
        if (v & 0x40)
            return 0;
        a->frame = v & 0x3F;
        x = p[1];
        if (b->face & 2)
            x += 0xF8;
        else
            x = AT(P.grip_x)[a->frame] - x;
        x += b->sx;
        a->sx = x >= 0xD9 ? 0xD8 : x;
        a->sy = b->sy + p[2];
        a->up = b->up - (v & 0x80 ? 0 : 1) - p[2];
        a->show = b->show;
        return shows(a);
    }
    if (what == 0x11)
        return hide(a);
    n = 2;
    if ((g.level == 2 || g.level == 3) && w == 5)
        n = 3;
    if (a->show == 0xFF) {
        if (g.level == 1 && b->kind == 4) {
            if (!L1_THROW)
                return hide(a);
        } else {
            if (b->frame != 0x0E)
                return hide(a);
            if (!(a->kind & 0x80)) {
                if (g.raw != 7)
                    return hide(a);
                if (w == 4) {
                    if (!keep.stars)
                        return hide(a);
                    if (!--keep.stars)
                        n = 0;                  /* a fault: the last one does not turn */
                }
            }
            a->face = b->face;
            a->dir = b->face * 2;
        }
        a->show = b->show;
        a->frame = 0;
        a->frames = n;
        p = AT(P.throws + (uint8_t)(a->face * 4));
        a->sx = b->sx + p[0];
        a->sy = b->sy + p[1];
        a->x = b->x + p[2];
        a->y = b->y + p[3];
        a->up = b->up - 8;
        a->flags = F_FAST | F_FAST2;
    }
    move(a, a->dir);
    next_frame(a);
    moved(a);
    if (put_seen(a))
        return hide(a);
    if (fly(a))
        return 1;
    return shows(a);
}

/* --- a guard --------------------------------------------------------------- */

static void guard_tell(uint8_t what)
{
    g.gdir = what;
    g.gbits = what | 0x10;
}

/* Tries a direction. 1: something is in the way. */
static uint8_t way(uint8_t face)
{
    guard.face = face;
    g.gdir = g.gbits = face * 2;
    walk(&guard, &g.gbits);
    guard.flags &= ~F_SHUT;
    floor_or_shut(&guard);
    touches(&guard);
    return guard.flags & (F_ACTOR | F_WALL);
}

/* A guard who was beaten stands up, when nobody is on his place. */
static uint8_t rises(void)
{
    g.nx = guard.x;
    g.ny = guard.y;
    if (touches_actor(&guard))
        return 0;
    guard.hits &= 0x7F;
    g.gdir = 0x14;
    act(&guard, 0x14);
    return 1;
}

static void stands_again(void)
{
    if (guard.hits & 0x80) {
        if (!rises())
            return;
    }
    g.look = 0;
    g.harm[0] = 0;
    g.harm[1] = AT(g.record)[2] & 0x0F;
    guard.hits &= 0x3F;
}

/* A guard who is on the ground. His record says how often he stands up. */
static void lies(void)
{
    uint8_t c, *left;

    if (guard.step & 0x80) {
        walk(&guard, &g.gbits);
        return;
    }
    guard.frame = 0x18;
    if (guard.hits & 0x20)
        return;
    left = AT(g.record);
    if (!(*left & 0x0F)) {
        if (g.level != 6 || g.room != 14) {
            guard.hits |= 0x20;
            g.points = 3;
            return;
        }
        if ((L6_CANDLES & 0x3F) == 0x3F) {          /* the five candles and the last one */
            g.zx = guard.x;
            g.zy = guard.y;
            if (zone_find(0x9F49)) {
                g.points = 6;
                event = EV_WON;
                return;
            }
        }
    }
    c = guard.kind == 2 ? 7 : 15;
    if ((g.passes & c) != c)
        return;
    ++guard.hits;
    if ((guard.hits & 0x3F) < 0x16)
        return;
    if (g.level != 6 || g.room != 14)
        --*left;
    guard.hits |= 0x40;
    if (rises())
        stands_again();
}

static uint8_t turn(uint16_t at)
{
    uint8_t v = AT(at)[0], n = g.gplan[4] + 1;

    while (n--)
        v = v << 2 | v >> 6;
    return v & 3;
}

/* The guard stands and looks. */
static void waits(void)
{
    g.gdir = D_NONE;
    g.gbits = 0;
    guard.frame = 8;
}

static uint8_t turn_over(void)
{
    g.gplan[1] = AT(P.opposite)[g.gplan[1]];
    g.gplan[0] = AT(P.opposite)[g.gplan[0]];
    g.gplan[5] = 0;
    return 1;
}

/* Round a thing: gplan has the two directions to try, and what follows each. */
static void goes_round(void)
{
    uint8_t n = g.gplan[5] - 1, frame;
    uint16_t at = 0x5E36 + (uint8_t)(n * 2);

    g.gplan[2] = AT(at)[0];
    g.gplan[3] = AT(at)[1];
    at = 0x5E00 + (g.gplan_alt ^ 0x22) + (uint8_t)(n * 2);
    g.gplan[1] = turn(at);
    g.gplan[0] = turn(at + 1);
    frame = guard.frame;
    if (way(g.gplan[0])) {
        guard.frame = frame;
        if (guard.flags & F_SHUT) {
            turn_over();
            return;
        }
        guard.face = g.gplan[1];
        guard.dir = guard.face * 2;
        if (!way(guard.face)) {
            put(&guard);
            return;
        }
        if (!(guard.flags & F_SHUT)) {
            turn_over();
            return;
        }
        g.gplan[5] = g.gplan[2];
        return;
    }
    guard.face = g.gplan[0];
    guard.dir = guard.face * 2;
    g.gdir = guard.dir;
    g.gplan[5] = g.gplan[3];
    if (!g.gplan[5] && ++g.turns >= 2) {
        g.turns = 0;
        g.gplan_alt ^= 0x4A;
    }
    put(&guard);
}

/* To the ninja: the shorter way first, then the other. */
static void comes(uint8_t dx, uint8_t main)
{
    uint8_t frame = guard.frame;

    if (near_dir2 != dx) {
        if (!way(near_dir2)) {
            put(&guard);
            return;
        }
        guard.frame = frame;
    }
    if (!way(main)) {
        put(&guard);
        return;
    }
    g.gplan[4] = main;
    g.turns = 0;
    g.gplan[5] = 1;
    g.gplan_alt ^= 0x0E;
}

static void guard_act(uint8_t what)
{
    g.gdir = what;
}

static void guesses(void)
{
    guard_tell((chance() | g.passes) & 7);
}

static void grasps(uint8_t weapon)
{
    g.grasp = AT(0x5E6D)[weapon];
}

/* Face to face with the ninja. */
static void fights(uint8_t dir2)
{
    guard.face = dir2;
    g.gplan[5] = 0;
    if (!(guard.step & 0x80)) {
        for (;;) {
            if (!(g.look & 0x80)) {
                if (g.gnext && g.gnext != g.garmed) {
                    if (g.gnext < 4)
                        grasps(g.gnext);
                    guard_act(0x11);
                    act(&guard, 0x11);
                    break;
                }
                if (g.garmed >= 4) {
                    guard_tell(2);
                    break;
                }
                g.look = 0x80;
                guesses();
            }
            if (guard.step & 0x80)
                break;
            if (guard.step & 0x40) {
                if (--g.rest) {
                    guard.frame = 8;
                    return;
                }
                guard.step &= ~0x40;
                g.rest = (g.passes & 7) | 3;
                if (g.garmed >= 4) {
                    guard_tell(2);
                    break;
                }
                g.look = 0x80;
                guesses();
                continue;
            }
            ++g.look;
            if (g.look & 8) {
                g.look &= 0x80;
                guesses();
            }
            break;
        }
    }
    if (g.gdir >= 8) {
        walk(&guard, &g.gbits);
        return;
    }
    g.aimed = g.gdir;
    walk(&guard, &g.gbits);
    strike(&guard);
}

static void fights_far(uint8_t dir2)
{
    g.look = 0;
    g.gnext = 4;
    fights(dir2);
}

uint8_t guard_think(void)
{
    uint8_t in, main, dir2, dx;
    static uint8_t last_main;

    if (g.level == 6 && g.room == 14 && !keep.have[14])
        return 0;
    if (!shows(&guard))
        return 0;
    if (guard.hits & 0x40) {
        stands_again();
        return 0;
    }
    if (guard.hits & 0x80) {
        lies();
        return 0;
    }
    in = near(&guard, &ninja);
    main = near_dir;
    dir2 = near_dir2;
    dx = near_dx;
    if (in) {
        g.tries = 0;
        if (g.distance < g.grasp) {
            if (!g.gown)
                g.garmed = 0;
            g.gnext = g.gown;
            grasps(g.gown);
            fights(dir2);
            return 0;
        }
    }
    if (g.level == 4 && (g.gflags & 0x20) && (in ? !(g.gflags & 0x40) : g.distance >= 7)) {
        guard.face = main;                      /* this one keeps his place */
        waits();
        return 0;
    }
    if (g.gflags & 0x40) {
        if (g.distance >= 0x18) {
            g.fights = 0;
            if (!(g.passes & 1))
                return 0;
            ++g.look2;
            if (!(g.look2 & 8)) {
                if (!way(guard.face)) {
                    put(&guard);
                    return 0;
                }
            } else {
                g.look2 = 0;
            }
            guard.face = AT(P.opposite)[guard.face];
            guard.dir = guard.face;
            g.look2 = 0;
            waits();
            return 0;
        }
    } else if (in && (g.gflags & 0x10) && (g.fights & 0x7F) >= 0x18) {
        g.fights &= 0x7F;
        if (ninja.face == guard.face && ninja.dir >> 1 != guard.face) {
            comes(dx, last_main);
            return 0;
        }
        g.tries = 0;
        if (g.garmed != 4 || blade2.show == 0xFF) {
            fights_far(dir2);
            return 0;
        }
    }
    g.look = 0;
    last_main = main;
    grasps(g.gown);
    g.gflags &= ~0x40;
    if (g.gplan[5]) {
        goes_round();
        return 0;
    }
    if ((g.gflags & 0x10) && g.fights >= 0x18 && ++g.tries < 6) {
        fights_far(dir2);
        return 0;
    }
    comes(main, main);
    return 0;
}
