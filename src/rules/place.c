/* Places in the tables of a level, and in the picture. */
#include "rules.h"

uint16_t room_list(uint8_t n)
{
    return WORD(P.rooms + (uint8_t)(n * 2)) + P.rooms + 0x20;
}

/* The column byte of the last picture of a room. Bit 6 hides it. */
uint16_t room_last(uint8_t n)
{
    uint16_t at = room_list(n);

    return at + AT(at)[0] * 3 - 1;
}

/* Looks for the room in a table of rooms: a count, then a room and an offset for
 * each. 0: it is not there. */
uint16_t room_found(uint16_t at)
{
    uint8_t n = AT(at)[0];

    if (n == 0xFF)
        return 0;
    do {
        ++at;
        if ((AT(at)[0] & 0x0F) == g.room)
            return at;
        ++at;
    } while (--n);
    return 0;
}

/* A place record: a byte, then x and y in the picture. */
void enter_place(actor_t *a, uint16_t at)
{
    g.entry_at = WORD(at + 1);
    place_at(a, g.entry_at);
}

void place_at(actor_t *a, uint16_t yx)
{
    uint8_t x = yx, y = yx >> 8;

    a->sx = x;
    a->sy = y;
    x >>= 2;
    a->x = x + y + 2;
    a->y = x - y - 0x22;
}

/* The panel shows thing n from now on. */
void show_thing(uint8_t n)
{
    g.panel = n;
    g.shown = n;
    g.panel_time = 0;
}
