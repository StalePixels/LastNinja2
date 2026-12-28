/* The room: its picture, and the depth map of what hides the actors. */
#include "view.h"
#include "parts.h"

uint8_t rows_near[17];

/* The pictures of the room that the original draws again over the actors. It is a list of
 * runs in the room's list. The last drawing of each is kept, to see what has changed. */
#define OVER 40
typedef struct {
    uint16_t at;            /* in the room's list */
    uint8_t depth;
    uint8_t pic, col, row;  /* as it was drawn */
} over_t;
static over_t over[OVER];
static uint8_t overs;

static uint8_t look_of(uint8_t pic)
{
    const look_t *l = looks;
    uint8_t n = 0;

    for (; l->level; ++l, ++n)
        if (l->level == g.level && l->pic == pic && (l->room == g.room || l->room == 0xFF))
            return n;
    return LOOK_NONE;
}

static void piece(const uint8_t *p, uint8_t page, uint8_t look)
{
    if (p[1] & 0x40)
        return;
    if (look != LOOK_DEPTH)
        look = look_of(p[0] & 127);
    image_draw(scene + (p[0] & 127), p[0] >> 7, (int16_t)((p[1] & 0x3F) << 3) - 32, (int16_t)(p[2] << 3) - 64, page, look);
}

static void near_rows(const over_t *o)
{
    uint8_t n, r = o->row - 8;

    if (o->col & 0x40)
        return;
    image_get(scene + (o->pic & 127));
    n = image.h >> 3;
    for (; n; --n, ++r)
        if (r < 17)
            rows_near[r] = 1;
}

static void overs_add(uint8_t d, uint8_t e, uint8_t depth)
{
    uint8_t n = (d & 0x3F) >> 1;
    uint16_t at = g.room_at + ((uint16_t)(d & 1) << 8 | e);
    const uint8_t *p;

    for (; n && overs < OVER; --n, at += 3) {
        p = AT(at);
        over[overs].at = at;
        over[overs].depth = depth;
        over[overs].pic = p[0];
        over[overs].col = p[1];
        over[overs].row = p[2];
        ++overs;
    }
}

/* The lists of the room: what is always on top, and what is at a depth. */
static void overs_find(void)
{
    uint16_t at = WORD(P.depths + (uint8_t)(g.room * 2));
    uint8_t n, i, j;
    over_t t;

    overs = 0;
    n = AT(at)[0];
    if (n != 0xFF) {
        ++at;
        for (i = n; i; --i, at += 2)
            overs_add(AT(at)[0], AT(at)[1], 0xFF);
    } else {
        ++at;
    }
    n = AT(at)[0];
    ++at;
    for (; n; --n, at += 3)
        overs_add(AT(at)[2], AT(at)[1], AT(at)[0]);
    for (i = 1; i < overs; ++i) {                   /* the farthest first */
        t = over[i];
        for (j = i; j && over[j - 1].depth > t.depth; --j)
            over[j] = over[j - 1];
        over[j] = t;
    }
}

static void lay(uint8_t i, uint8_t page)
{
    static uint8_t p[3];

    p[0] = over[i].pic;
    p[1] = over[i].col;
    p[2] = over[i].row;
    piece(p, page, 0);
    b_value = over[i].depth;
    piece(p, PAGE_DEPTH, LOOK_DEPTH);
}

void view_room(void)
{
    static uint8_t list[3 * 85];
    const uint8_t *p;
    uint8_t n, i;

    block_in();
    p = AT(g.room_at);
    n = *p++;
    if (n > 85)
        n = 85;
    for (i = 0; i != (uint8_t)(n * 3); ++i)
        list[i] = p[i];
    overs_find();
    view_ground(hidden, grounds[g.level - 1][g.room]);
    view_ground(PAGE_DEPTH, 0);
    for (i = 0, p = list; i != n; ++i, p += 3)
        piece(p, hidden, 0);
    for (i = 0; i != 17; ++i)
        rows_near[i] = 0;
    for (i = 0; i != overs; ++i) {
        lay(i, hidden);
        near_rows(over + i);
    }
    block_in();
}

/* Pictures of the lists that are other ones now, or at another place: the original
 * draws them over what was there. */
void view_changes(void)
{
    uint8_t i, shown = hidden ^ PAGE_L2_B ^ SPO_PAGE_L2;
    const uint8_t *p;
    over_t *o = over;

    for (i = 0; i != overs; ++i, ++o) {
        block_in();
        p = AT(o->at);
        if (p[0] == o->pic && p[1] == o->col && p[2] == o->row)
            continue;
        o->pic = p[0];
        o->col = p[1];
        o->row = p[2];
        lay(i, shown);
        near_rows(o);
    }
    block_in();
}
