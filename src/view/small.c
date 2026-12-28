/* Small things that move in a room: glints on the water of levels 1 and 3, and the gas
 * flames of level 3. */
#include "view.h"
#include "parts.h"

/* The tables of the original: the rooms, and for each a count, then column and line of
 * each glint. A glint is three times 8 pixels: the second is 8 to the right and 4 down,
 * the third 16 back and 2 more down. */
#define GLINTS 11
static uint8_t under[GLINTS * 3][8];        /* the pixels without them */
static uint16_t glints_at, flame_at;
static uint8_t flame, flame_under[24][8];
static uint8_t spark;

static uint8_t *pixels(uint8_t x, uint8_t y)
{
    MAP(1, (hidden ^ PAGE_L2_B ^ SPO_PAGE_L2) + (y >> 5));
    return (uint8_t *)(0x2000 | (uint16_t)(y & 31) << 8 | x);
}

/* 8 pixels of the picture that shows: to `to`, or from there. */
static void eight(uint8_t x, uint8_t y, uint8_t *to, uint8_t save)
{
    uint8_t *d, i;

    if (x >= VIEW_W || y >= VIEW_H)
        return;
    d = pixels(x, y);
    for (i = 8; i; --i, ++d, ++to)
        if (save)
            *to = *d;
        else
            *d = *to;
}

/* All glints: keeps what is under them, or draws them. */
static void glints(uint8_t save)
{
    static const uint8_t shapes[8] = { 0xFF, 0xFB, 0xF1, 0xFF, 0xFB, 0xFF, 0xF1, 0xFF };
    static const uint8_t dx[3] = { 0, 8, 248 }, dy[3] = { 0, 4, 6 };
    uint16_t at = glints_at;
    uint8_t n, i, k, x, y, v, m, *u = under[0], *d;

    n = AT(at)[0];
    for (++at; n; --n, at += 2)
        for (i = 0; i != 3; ++i, u += 8) {
            block_in();
            x = (AT(at)[0] << 3) - 32 + dx[i];
            y = AT(at)[1] - 64 + dy[i];
            eight(x, y, u, save);
            if (save || x >= VIEW_W || y >= VIEW_H)
                continue;
            spark = spark * 5 + 77;             /* not chance(): that is for the rules */
            v = shapes[(spark >> 3) & 7];
            d = pixels(x, y);
            for (k = 8, m = 0x80; k; --k, m >>= 1, ++d)
                if (!(v & m))
                    *d = 83;
        }
    block_in();
}

#define FLAMES 0x88F8                    /* the addresses of the four pictures */

static void flame_draw(uint8_t save)
{
    uint16_t picture;
    uint8_t x, y, i;

    block_in();
    x = (AT(flame_at)[0] << 3) - 32;
    y = AT(flame_at)[1] - 64;
    for (i = 0; i != 24; ++i)
        eight(x, y + i, flame_under[i], save);
    block_in();
    if (save)
        return;
    flame = flame + 1 & 3;
    picture = WORD(FLAMES + (flame << 1));
    i = hidden ^ PAGE_L2_B ^ SPO_PAGE_L2;
    image_draw(image_of(0xA0D4), 0, x, y + 8, i, LOOK_NONE);
    image_draw(image_of(picture), 0, x, y, i, LOOK_NONE);
    block_in();
}

/* The room shows: looks what it has. */
void small_find(void)
{
    uint16_t at;

    block_in();
    glints_at = flame_at = 0;
    if (g.level == 1) {
        at = room_found(0x8909);
        if (at)
            glints_at = 0x88F7 + AT(at + 1)[0];
    } else if (g.level == 3) {
        at = room_found(0x89EB);
        if (at)
            flame_at = 0x89C1 + AT(at + 1)[0];
        at = room_found(0x89D6);
        if (at)
            glints_at = 0x8989 + AT(at + 1)[0];
    }
    if (flame_at)
        flame_draw(1);
    if (glints_at)
        glints(1);
}

void view_small(void)
{
    if (flame_at)
        flame_draw(0);
    if (glints_at && (g.passes & 1))
        glints(0);
}
