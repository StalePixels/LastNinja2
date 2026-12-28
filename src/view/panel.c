/* The panel: the power of both fighters, score, clock, and what the ninja using and holds.
 * It is in both Layer 2 pictures. */
#include "view.h"
#include "parts.h"

#define POWER 22

/* The cells of a spiral, from its middle: the column in the high 4 bits, and the row
 * from 18 on. */
static const uint16_t ninja_cells[6] = { 0x9480, 0x91ED, 0x9454, 0x943E, 0x9360, 0x9790 };
static uint8_t power[2];
static uint8_t drawn_score[3], drawn_clock[3], showing, using;
static const uint8_t digits[8] = { 71, 71, 71, 70, 70, 70, 69, 69 };

/* A cell of a spiral. Its dark pixels stay. */
static void cell(uint8_t who_, uint8_t n, uint8_t colour)
{
    uint8_t v, x, y, i, j, page, *d;

    block_in();
    v = AT(ninja_cells[g.level - 1] + (who_ ? POWER : 0) + n)[0];
    x = v >> 4 << 3;
    y = (18 + (v & 15)) << 3;
    for (page = SPO_PAGE_L2;; page = PAGE_L2_B) {
        MAP(1, page + (y >> 5));
        d = (uint8_t *)(0x2000 | (uint16_t)(y & 31) << 8 | x);
        for (j = 8; j; --j, d += 248)
            for (i = 8; i; --i, ++d)
                if (*d)
                    *d = colour;
        if (page == PAGE_L2_B)
            break;
    }
}

/* The power goes one cell at a time to what it should be. A light runs along it to its end
 * and back. */
static uint8_t light[2], darker[2];

static void power_to(uint8_t who_, uint8_t v)
{
    static const uint8_t lit[2] = { 66, 13 }, bright[2] = { 67, 14 };
    uint8_t p = power[who_], n;

    if (v > POWER)
        v = v & 0x80 ? 0 : POWER;
    if (p > v) {
        --p;
        cell(who_, p, 80);
    } else if (p < v) {
        cell(who_, p, lit[who_]);
        ++p;
    }
    power[who_] = p;
    if (!p)
        return;
    n = light[who_];
    if (n >= p)
        n = p - 1;
    if (darker[who_]) {
        cell(who_, n, lit[who_]);
        if (n)
            --n;
        else
            darker[who_] = 0;
    } else {
        cell(who_, n, bright[who_]);
        if (++n >= p) {
            n = p - 1;
            darker[who_] = 1;
        }
    }
    light[who_] = n;
}

static void number(uint8_t v, uint8_t x, uint8_t y)
{
    uint8_t page = SPO_PAGE_L2;

    do {
        glyph('0' + (v >> 4), x, y, page, digits);
        glyph('0' + (v & 15), x + 8, y, page, digits);
        page ^= SPO_PAGE_L2 ^ PAGE_L2_B;
    } while (page != SPO_PAGE_L2);
}

/* An image on the panel, opaque, in both pictures. */
static void picture(uint16_t n, uint8_t x, uint8_t y)
{
    uint8_t page;

    image_get(n);
    MAP(0, image.page);
    b_w = image.w;
    b_skip = 0;
    b_step = 256 - b_w;
    for (page = SPO_PAGE_L2;; page = PAGE_L2_B) {
        MAP(1, page + (y >> 5));
        MAP(2, page + (y >> 5) + 1);
        b_src = image.off;
        b_dst = 0x2000 | (uint16_t)(y & 31) << 8 | x;
        b_h = image.h;
        blit_copy();
        if (page == PAGE_L2_B)
            break;
    }
}

static void hole(uint8_t y, uint8_t h)
{
    uint8_t page;

    for (page = SPO_PAGE_L2;; page = PAGE_L2_B) {
        MAP(1, page + (y >> 5));
        MAP(2, page + (y >> 5) + 1);
        b_dst = 0x2000 | (uint16_t)(y & 31) << 8 | 208;
        b_w = 32;
        b_h = h;
        b_step = 224;
        b_value = 0;
        blit_fill();
        if (page == PAGE_L2_B)
            break;
    }
}

/* The picture of thing n in the panel, in a place of 32 x 24 pixels. */
static void thing(uint8_t n, uint8_t y)
{
    uint16_t at;
    uint8_t w;

    hole(y, 24);
    if (!n || n > 15)
        return;
    block_in();
    at = WORD(P.shown_weapon + (uint8_t)(n * 2));
    w = AT(at)[0];
    picture(image_shared(things_at[g.level - 1][n - 1]), 208 + ((4 - (w & 15) - (w >> 7)) << 3), y);
}

void panel_update(void)
{
    uint8_t i, n;

    power_to(0, ninja.hits);
    power_to(1, guard.hits);
    for (i = 0; i != 3; ++i) {
        if (drawn_score[i] != keep.score[i]) {
            drawn_score[i] = keep.score[i];
            number(drawn_score[i], 112 + (i << 4), 152);
        }
        if (drawn_clock[i] != keep.clock[i]) {
            drawn_clock[i] = keep.clock[i];
            number(drawn_clock[i], 104 + i * 24, 168);
        }
    }
    n = g.chosen;
    if (g.level == 1 && n == 2 && L1_HALVES < 2)
        n = 0x42;                               /* half of it: in the hand it is nothing */
    if (g.armed == 4 && !keep.stars)
        n = 0;
    if (n != using) {
        using = n;
        thing(n & 15, 24);
    }
    n = g.shown | (g.panel_time ? 0x40 : 0);
    if (n != showing) {
        showing = n;
        picture(image_shared(things_at[g.level - 1][g.panel_time ? 15 : 16]), 200, 48);
        if (g.shown == SHOWS_CODE || event == EV_CODE) {
            hole(56, 24);
            number(event == EV_CODE ? code_digits[0] : keep.spare[0], 208, 60);
            number(event == EV_CODE ? code_digits[1] : keep.spare[1], 224, 60);
            if (event == EV_CODE)
                showing = 0xFF;
        } else {
            thing(g.shown, 56);
        }
    }
    block_in();
}

/* The line under the digit that changes. */
void panel_code(void)
{
    uint8_t page;

    showing = 0xFF;
    panel_update();
    for (page = SPO_PAGE_L2;; page = PAGE_L2_B) {
        MAP(1, page + 2);
        b_dst = 0x2000 | (uint16_t)(69 & 31) << 8 | 208 + (code_place << 3);
        b_w = 8;
        b_h = 2;
        b_step = 248;
        b_value = 67;
        blit_fill();
        if (page == PAGE_L2_B)
            break;
    }
    block_in();
}

void panel_start(void)
{
    uint8_t i, k;

    for (k = 0; k != 2; ++k)
        for (i = 0; i != POWER; ++i)
            cell(k, i, k ? 13 : 66);
    power[0] = power[1] = POWER;
    light[0] = light[1] = darker[0] = darker[1] = 0;
    drawn_score[0] = drawn_score[1] = drawn_score[2] = drawn_clock[0] = drawn_clock[1] = drawn_clock[2] = 0xAA;
    showing = using = 0xFF;
    block_in();
    panel_update();
}

/* Between two notes of the tune only the power moves. */
void panel_beat(void)
{
    power_to(0, ninja.hits);
    power_to(1, guard.hits);
    block_in();
}
