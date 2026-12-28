/* The actors: what each is made of after a pass, and how it gets to the sprites.
 *
 * A figure is put together in RAM, on its own part of the canvas. Where the depth map has
 * something nearer, its pixels go. Then its 16 x 16 tiles go to the pattern memory. It is
 * done again only when its picture changes or when it is behind something. */
#include <string.h>

#include "view.h"
#include "parts.h"

/* A part: flags, rows, then the bytes. */
#define P_NONE    0x10          /* no picture, only rows */
#define P_IS_BACK 0x80          /* the file has it mirrored */
#define P_LEFT_B  0x40          /* where it starts: at the actor, not 8 pixels on */
#define P_LEFT_F  0x20          /* the same when it is the mirrored one */

#define PARTS 6
typedef struct {
    uint16_t image;
    uint8_t mirror;
    int8_t x, y;                /* in the figure */
} bit_t;

typedef struct {
    /* fixed */
    uint8_t cx, cy;             /* its place on the canvas, 128 pixels wide */
    uint8_t w, h;
    uint8_t pattern;
    /* from the last pass */
    uint8_t on, moves;
    int16_t x, y, was_x, was_y;
    uint8_t key;                /* how near it is */
    uint8_t colours;            /* 16 times this are added */
    uint8_t parts, cut;         /* rows that show */
    bit_t part[PARTS];
    /* on the sprites */
    uint8_t fresh, behind, send;
    int16_t at_x, at_y;
    uint8_t tw, th;             /* the size that its parts need, in whole tiles */
    uint8_t dw, dh;             /* and what is drawn on the canvas */
} figure_t;

static figure_t figures[4] = {
    { 0, 0, 48, 48, 0 }, { 0, 48, 32, 32, 24 }, { 48, 0, 80, 48, 9 }, { 32, 48, 32, 32, 28 } };

uint16_t body_at;
static uint16_t blade_at;

/* The first of the tables in the block of each level. */
static const uint16_t bodies[6] = { 0xA6C2, 0xA434, 0xB5F8, 0xAAEE, 0xAA5E, 0xA74D };
static const uint16_t coats_b[6] = { 0x62BB, 0x62BB, 0x61F3, 0x639B, 0x639B, 0x639B };
static const uint16_t coat_places[6] = { 0x7BAB, 0x7B0A, 0x7ACC, 0x7C6B, 0x7C49, 0x7D4D };
static const uint16_t stars[6] = { 0x803E, 0x7F3A, 0x8059, 0x80C8, 0x80A3, 0x81D1 };

void poses_find(void)
{
    body_at = bodies[g.level - 1];
    blade_at = body_at + 0x1840;
    figures[0].fresh = figures[1].fresh = figures[2].fresh = figures[3].fresh = 1;
}

static figure_t *f;
static uint8_t looks_front;     /* the actor looks to one of the two near sides */

static void add(uint16_t image, uint8_t mirror, int8_t x, int8_t y)
{
    bit_t *b = f->part + f->parts;

    if (image == 0xFFFF || f->parts == PARTS)
        return;
    b->image = image;
    b->mirror = mirror;
    b->x = x;
    b->y = y;
    ++f->parts;
}

/* Adds the part at an address, `col` columns on. Returns its rows. */
static uint8_t part_x, part_flags;
static uint8_t part_add(uint16_t at, uint8_t col, int8_t y)
{
    uint8_t v = AT(at)[0], now = !looks_front;

    part_flags = v;
    part_x = v & (now ? P_LEFT_F : P_LEFT_B) ? 0 : 8;
    if (!(v & P_NONE))
        add(image_of(at), (v & P_IS_BACK ? 1 : 0) != now, part_x + (col << 3), y);
    return AT(at)[1];
}

static void person(const actor_t *a)
{
    static const uint8_t turned[4] = { 1, 1, 2, 2 };
    uint8_t face = a->face & 3, n = a->frame, behind, up, kind;
    uint16_t at, base;

    if (n >= 0x16 && n < 0x19 && (a->kind || g.dir == D_NONE || g.dir >= 0x0B))
        face = turned[face];                    /* there is one side only */
    behind = face == 0 || face == 3;
    if (n < 8 && AT(P.opposite)[a->face] == a->dir >> 1)
        n = 7 - n;
    at = body_at + (uint8_t)((n + (behind ? 32 : 0)) << 2);
    up = part_add(body_at + 0x100 + WORD(at), 0, 0);
    kind = part_x;
    part_add(body_at + 0x100 + WORD(at + 2), 0, up);
    if (a->kind == NINJA)
        return;
    f->colours = a->kind == 1 ? 1 : 2;
    if (behind)
        n += 25;
    base = a->kind == 1 ? 0x5EB1 : coats_b[g.level - 1];
    up = AT(coat_places[g.level - 1] + (a->kind == 1 ? 0 : 50) + n)[0];
    at = WORD(base + (uint8_t)(n * 2));
    base += 100 + at;
    at += coats_at[g.level - 1][a->kind != 1] + 2;
    part_flags = AT(base)[0];
    if (part_flags & P_NONE)
        return;
    add(image_shared(at), (part_flags & P_IS_BACK ? 1 : 0) != !looks_front,
        kind + ((looks_front ? up >> 6 : part_flags >> 5 & 3) << 3), up & 0x3F);
}

/* The weapon in a hand, or one that flies. */
static void weapon(const actor_t *a)
{
    uint8_t w = a->kind & 0x80 ? g.garmed : g.armed;

    if (w < 4) {
        part_add(blade_at + 36 + WORD(blade_at + (uint8_t)(a->frame * 2)), 0, 0);
        return;
    }
    if (g.level == 1 && (a->kind & 0x80) && guard.kind == 4)
        part_add(WORD(0x802A + (a->frame & 1) * 2), 0, 0);
    else if (w == 5 && (g.level == 2 || g.level == 3))
        part_add(WORD((g.level == 2 ? 0x7F43 : 0x8062) + a->frame * 2), 0, 0);
    else
        part_add(WORD(stars[g.level - 1] + (a->frame & 1) * 2), 0, 0);
}

/* The water where he sinks: a list of drops for each count. */
#define SPLASH_Y 14
static void splash(void)
{
    uint16_t base = g.level == 1 ? 0x8114 : 0x813A, at;
    uint8_t n;

    if (g.splash > 0x0C)
        return;
    at = WORD(base + 12 + (uint8_t)(g.splash * 2));
    n = AT(at)[0];
    for (++at; n; --n, at += 3)
        add(image_of(WORD(base + (AT(at)[0] & 7) * 2)), 0, AT(at)[1] + 8, AT(at)[2] - SPLASH_Y);
}

static void two(uint16_t a, uint16_t b, uint8_t col)
{
    part_add(a, 0, 0);
    part_add(b, col, 0);
}

static void three_of(uint16_t list, uint16_t base, uint8_t n)
{
    uint8_t i;

    for (i = 0; i != n; ++i, list += 2)
        part_add(base + WORD(list), i * 3, 0);
}

static void beast(const actor_t *a)
{
    uint8_t n = a->frame & 3, i;
    uint16_t at;

    switch (g.level) {
    case 1:
        if (a->kind == 4) {
            i = part_add(WORD(0x7FF9 + n * 2), 0, 0);
            part_add(0xA164, 0, i);
        } else if (a->kind == 5) {
            if (a->face < 2)
                two(0xA102, 0xA0A0, 3);
            else
                two(0xA0A0, 0xA102, 3);
        } else {
            part_add(g.passes & 1 ? 0xA260 : 0xA246, 0, 0);
        }
        return;
    case 2:
        two(0x9E04, 0x9D30, 2);
        return;
    case 3:
        if (a->kind == 8) {
            part_add(WORD(0x7ED4 + n * 2), 0, 0);
            return;
        }
        if (!(L3_BEAST & 0x30))
            three_of(WORD(0xA51A + (a->face & 2 ? n : 3 - n) * 2), 0xA1D4, 3);
        if (L3_BEAST & 0x10) {                  /* burnt */
            part_add(0xA5B2, 0, 10);
            part_add(0xA5B2, 3, 10);
            return;
        }
        if (L3_BEAST & 0x40) {
            at = WORD(0x801A + (L3_BEAST & 0x0F) * 2);
            n = AT(at)[0] & 0x7F;
            for (i = 0; i != n; ++i) {
                uint8_t v = AT(at + 1 + i)[0];

                if (v == 0xFF)
                    return;
                if (v)
                    add(image_of(v == 1 ? 0xA522 : 0xA560), 0, i * 12, 0);
            }
        }
        return;
    case 4:
        if (a->kind == 7) {
            two(0xA335, 0xA3C7, 3);
            return;
        }
        at = WORD(0xA325 + (uint8_t)((a->frame & 7) * 2));
        for (i = 0; i != 2; ++i, at += 2) {
            uint16_t p = 0xA02B + WORD(at);

            part_add(p, i * 3, AT(p)[0] & P_NONE ? 0x1A : 0x12);
        }
        return;
    case 5:
        if (a->kind == 0x0D) {                  /* it sits at one place of the room */
            add(image_of(WORD(0x8047 + n * 2)), 0, 0, 0);
            return;
        }
        part_add(0xA12E, 3, L5_HIGH);
        part_add(0xA03E, 0, 0);
        part_add(0xA076, 3, 0);
        part_add(0xA0F6, 6, 0);
        f->y += L5_SWAY;
        return;
    case 6:
        if (a->kind == 0x0F) {
            three_of(WORD(0xA63D + n * 2), 0xA3EB, 2);
            return;
        }
        part_add(0xA2EF, 0, 0);
        part_add(0xA327, 3, 0);
        part_add(0xA3A7, 6, 0);
        f->y += L6_SWAY;
    }
}

/* The size of the figure in whole tiles. */
static void measure(void)
{
    const bit_t *b = f->part;
    uint8_t n, x, y, w = 0, h = 0;

    for (n = f->parts; n; --n, ++b) {
        image_get(b->image);
        x = b->x + image.w;
        y = b->y + image.h;
        if (x > w)
            w = x;
        if (y > h && y < 0x80)
            h = y;
    }
    if (h > f->cut)
        h = f->cut;
    MAP(0, PAGE_BLOCK);
    w = (w + 15) & 0xF0;
    h = (h + 15) & 0xF0;
    f->tw = w > f->w ? f->w : w;
    f->th = h > f->h ? f->h : h;
}

static bit_t was_part[PARTS];

void view_pass(void)
{
    uint8_t i, on, old, dy, was_parts, was_cut, was_key;
    const actor_t *a;
    int16_t x, y;

    block_in();
    for (i = 0; i != 4; ++i) {
        f = figures + i;
        a = who + i;
        old = f->on;
        f->was_x = f->x;
        f->was_y = f->y;
        on = 0;
        for (dy = 0; dy != g.acted; ++dy)
            if (g.cast[dy] == i)
                on = 1;
        if (a->show == 0xFF)
            on = 0;
        f->on = on;
        memcpy(was_part, f->part, sizeof was_part);
        was_parts = f->parts;
        was_cut = f->cut;
        was_key = f->key;
        f->parts = 0;
        f->colours = 0;
        f->cut = f->h;
        looks_front = a->face >> 1 & 1;
        x = (int16_t)(a->sx & 0xFC) - 32;
        y = (int16_t)a->sy - 64;
        f->key = a->sy + a->up;
        f->x = x;
        f->y = y;
        if (i < 2) {
            dy = g.bob;
            if (g.dead && g.dead < 0x80) {
                dy += g.dead & 0x3F;
                if (i == 0) {
                    f->cut = 40 - (g.dead & 0x3F) * 2;
                    if (f->cut > 40 || (g.dead & 0x3F) >= 16)
                        f->cut = 0;
                } else {
                    f->on = on = g.level == 1 || g.level == 3;
                    if (on) {
                        a = who;
                        f->x = (int16_t)(a->sx & 0xFC) - 40;
                        f->y = (int16_t)a->sy - 64 + SPLASH_Y;
                        f->key = 0xFE;
                        splash();
                        measure();
                        f->fresh = 1;
                        f->moves = 0;
                        continue;
                    }
                }
            }
            if (g.level == 6 && (L6_COPTER & 0x80))
                dy += L6_SWAY;
            f->y += (int8_t)dy;
        }
        if (!on)
            continue;
        if (i & 1)
            weapon(a);
        else if (i == 0 || a->kind < 4)
            person(a);
        else
            beast(a);
        if (g.level == 5 && i == 2 && a->kind == 0x0D) {
            f->x = 0x10 * 8 - 32;
            f->y = 0x68 - 64;
        }
        measure();
        if (!old || was_parts != f->parts || was_cut != f->cut || was_key != f->key
            || memcmp(was_part, f->part, (uint8_t)(f->parts * sizeof(bit_t))))
            f->fresh = 1;
        x = f->x - f->was_x;
        y = f->y - f->was_y;
        f->moves = old && x > -40 && x < 40 && y > -40 && y < 40;
    }
}

void view_still(void)
{
    uint8_t i;

    for (i = 0; i != 4; ++i)
        figures[i].moves = 0;
}

/* --- to the canvas --------------------------------------------------------- */

#define CANVAS(x, y) (0x4000 + ((uint16_t)(y) << 7) + (x))

static void canvas_part(const bit_t *b)
{
    uint8_t w, h;
    uint16_t src;
    int8_t y = b->y;

    image_get(b->image);
    w = image.w;
    h = image.h;
    src = image.off;
    if (y < 0) {
        h += y;
        src += (uint16_t)(uint8_t)-y * w;
        y = 0;
    }
    if ((uint8_t)y >= f->cut || (uint8_t)b->x >= f->w)
        return;
    if ((uint8_t)(y + h) > f->cut)
        h = f->cut - y;
    b_dst = CANVAS(f->cx + b->x, f->cy + y);
    b_h = h;
    b_w = w;
    if ((uint8_t)(b->x + w) > f->w)
        b_w = f->w - b->x;
    b_step = 128 - b_w;
    MAP(0, image.page);
    if (b->mirror) {
        b_src = src + w - 1;
        b_skip = w + b_w;
        blit_back();
    } else {
        b_src = src;
        b_skip = w - b_w;
        blit_copy();
    }
}

/* Takes away the pixels that are behind something. */
static void canvas_hide(void)
{
    int16_t x = f->at_x, y = f->at_y, w = f->tw, h = f->th;
    uint8_t cx = f->cx, cy = f->cy, rows;

    if (x < 0) { w += x; cx -= x; x = 0; }
    if (y < 0) { h += y; cy -= y; y = 0; }
    if (x + w > VIEW_W) w = VIEW_W - x;
    if (y + h > VIEW_H) h = VIEW_H - y;
    if (w <= 0 || h <= 0)
        return;
    b_w = w;
    b_skip = 256 - w;
    b_step = 128 - w;
    b_value = f->key;
    while (h) {
        rows = 32 - ((uint8_t)y & 31);
        if (rows > h)
            rows = h;
        MAP(1, PAGE_DEPTH + ((uint8_t)y >> 5));
        b_src = 0x2000 | (uint16_t)((uint8_t)y & 31) << 8 | (uint8_t)x;
        b_dst = CANVAS(cx, cy);
        b_h = rows;
        blit_hide();
        y += rows;
        cy += rows;
        h -= rows;
    }
}

static uint8_t is_near(void)
{
    int8_t r = f->at_y >> 3, n;

    for (n = (f->th >> 3) + 1; n; --n, ++r)
        if (r >= 0 && r < 17 && rows_near[r])
            return 1;
    return 0;
}

void view_frame(void)
{
    uint8_t i, n;
    int16_t x, y;

    MAP(2, PAGE_CANVAS);
    MAP(3, PAGE_CANVAS + 1);
    for (i = 0; i != 4; ++i) {
        f = figures + i;
        if (!f->on)
            continue;
        x = f->at_x;
        y = f->at_y;
        if (f->moves) {
            f->at_x = f->was_x + (((f->x - f->was_x) * part) >> 4);
            f->at_y = f->was_y + (((f->y - f->was_y) * part) >> 4);
        } else {
            f->at_x = f->x;
            f->at_y = f->y;
        }
        n = is_near();
        if (!f->fresh && ((!n && !f->behind) || (x == f->at_x && y == f->at_y)))
            continue;
        f->fresh = 0;
        f->behind = n;
        if (f->dw < f->tw)
            f->dw = f->tw;
        if (f->dh < f->th)
            f->dh = f->th;
        b_dst = CANVAS(f->cx, f->cy) + f->dw;
        b_w = f->dw;
        b_h = f->dh;
        blit_clear();
        f->dw = f->tw;
        f->dh = f->th;
        for (n = 0; n != f->parts; ++n)
            canvas_part(f->part + n);
        if (f->behind)
            canvas_hide();
        f->send = 1;
    }
    block_in();
}

/* --- to the sprites -------------------------------------------------------- */

#define SPRITES 32
__sfr __banked __at 0x303B port_slot;
__sfr __at 0x57 port_attribute;

static uint8_t slot;

static void sprites_of(void)
{
    uint8_t cols = f->tw >> 4, rows = f->th >> 4, c, r, n;
    int16_t x, y = f->at_y + 32;

    for (r = 0; r != rows; ++r, y += 16) {
        n = f->pattern + (uint8_t)(r * (f->w >> 4));
        x = f->at_x + 32;
        for (c = 0; c != cols; ++c, x += 16, ++n, ++slot) {
            port_attribute = (uint8_t)x;
            port_attribute = (uint8_t)y;
            port_attribute = f->colours << 4 | ((uint16_t)x >> 8 & 1);
            port_attribute = x > 0 && x < 224 && y > 16 && y < 168 ? 0xC0 | n : 0x40;
            port_attribute = 0;
        }
    }
}

void view_send(void)
{
    uint8_t i, k, best, key, done = 0, c, r;
    figure_t *q;

    MAP(2, PAGE_CANVAS);
    MAP(3, PAGE_CANVAS + 1);
    for (i = 0, q = figures; i != 4; ++i, ++q) {
        if (!q->on || !q->send)
            continue;
        q->send = 0;
        for (r = 0; r != q->th; r += 16) {
            port_slot = q->pattern + (uint8_t)((r >> 4) * (q->w >> 4));
            for (c = 0; c != q->tw; c += 16) {
                b_src = CANVAS(q->cx + c, q->cy + r);
                send_tile();
            }
        }
    }
    port_slot = 0;
    slot = 0;
    for (k = 0; k != 4; ++k) {                      /* the nearest first */
        best = 0xFF;
        key = 0;
        for (i = 0; i != 4; ++i)
            if (!(done & 1 << i) && figures[i].on && figures[i].key >= key) {
                best = i;
                key = figures[i].key;
            }
        if (best == 0xFF)
            break;
        done |= 1 << best;
        f = figures + best;
        sprites_of();
    }
    for (; slot != SPRITES; ++slot) {
        port_attribute = 0;
        port_attribute = 0;
        port_attribute = 0;
        port_attribute = 0x40;
        port_attribute = 0;
    }
    block_in();
}

void view_hide(void)
{
    uint8_t i;

    for (i = 0; i != 4; ++i)
        figures[i].on = 0;
    view_send();
}

/* The lives that are left: a row of ninjas in the middle. */
void view_lives(void)
{
    uint8_t n = arg[0], i, x;
    bit_t *b;

    f = figures;
    f->on = 1;
    f->parts = 0;
    looks_front = 0;
    block_in();
    if (n > 7)
        n = 7;
    who[0].face = 0;
    person(who);
    x = (0x10 - (uint8_t)(n * 3 >> 1)) * 8 - 32;
    for (; n; --n, x += 24)
        for (i = 0, b = f->part; i != f->parts; ++i, ++b)
            image_draw(b->image, b->mirror, x + b->x, 0x70 - 64 + b->y, hidden, LOOK_NONE);
    f->on = 0;
    block_in();
}
