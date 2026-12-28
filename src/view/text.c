/* Letters: the font of the machine's ROM, in colours by rows. */
#include "view.h"
#include "parts.h"

/* One letter at (x, y) of the screen. Its 8 rows have 8 colours. */
void glyph(uint8_t c, uint8_t x, uint8_t y, uint8_t page, const uint8_t *colours)
{
    uint8_t row, v, m, *d;
    const uint8_t *s = (const uint8_t *)((uint16_t)(c - 32) << 3);

    MAP(0, PAGE_FONT);
    for (row = 0; row != 8; ++row, ++y) {
        MAP(1, page + (y >> 5));
        d = (uint8_t *)(0x2000 | (uint16_t)(y & 31) << 8 | x);
        v = s[row];
        for (m = 0x80; m; m >>= 1, ++d)
            *d = v & m ? colours[row] : 0;
    }
}

static const uint8_t tones[4][8] = {
    { 7, 7, 75, 74, 74, 75, 7, 7 }, { 15, 15, 14, 14, 13, 13, 12, 12 },
    { 67, 67, 66, 66, 65, 65, 64, 64 }, { 71, 71, 70, 70, 69, 69, 68, 68 } };

/* A text list of the original: column, row and letters for each line, and bit 7 ends a
 * line. A column of 0xFF ends the list. */
void view_text(void)
{
    uint16_t at = arg16;
    uint8_t x, y, c, page = arg[1] ? hidden ^ PAGE_L2_B ^ SPO_PAGE_L2 : hidden;

    for (;;) {
        block_in();
        x = AT(at)[0];
        if (x == 0xFF)
            break;
        x = (x << 3) - 32;
        y = AT(at + 1)[0] - 64;
        at += 2;
        do {
            block_in();
            c = AT(at)[0];
            ++at;
            glyph(c & 0x7F, x, y, page, tones[arg[0]]);
            x += 8;
        } while (!(c & 0x80));
    }
    block_in();
}
