/* The start of the picture, the images of a level, and one image on Layer 2. */
#include "dma/dma.h"
#include "sprite/sprite.h"
#include "view.h"
#include "parts.h"

image_t image;

/* In MMU0, page PAGE_FONT. Where the original has an image: from the start of its region. */
#define TABLE     ((image_t *)0x0300)
#define TABLE_SRC ((uint16_t *)(0x0300 + IMAGES * sizeof(image_t)))
uint16_t scene, images_end;
uint8_t hidden = PAGE_L2_B;

static const uint16_t first_of[7] = {
    PICS_LEVEL1, PICS_LEVEL2, PICS_LEVEL3, PICS_LEVEL4, PICS_LEVEL5, PICS_LEVEL6, PICS_LEVEL6 + PICS_LEVEL6_COUNT };

static uint16_t images_add(uint16_t to, uint16_t from, uint16_t end)
{
    image_t *i = TABLE + to;

    MAP(0, PAGE_FONT);
    for (; from != end; ++from, ++i, ++to) {
        pic_get(from, &pic_buffer);
        i->page = pic_buffer.page;
        i->off = pic_buffer.off;
        i->w = pic_buffer.w;
        i->h = pic_buffer.h;
        TABLE_SRC[to] = pic_buffer.src;
    }
    MAP(0, PAGE_BLOCK);
    return to;
}

void view_level(void)
{
    uint8_t l = g.level - 1;

    scene = images_add(0, PICS_PEOPLE, PICS_PEOPLE + PICS_PEOPLE_COUNT);
    images_end = images_add(scene, first_of[l], first_of[l + 1]);
    poses_find();
}

void view_start(void)
{
    uint8_t i;

    for (i = 0; i != 6; ++i) {              /* the panel is in both pictures */
        MAP(0, SPO_PAGE_L2 + i);
        MAP(1, PAGE_L2_B + i);
        sp_dma_copy((const void *)0, (void *)0x2000, 0x2000);
    }
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x41);     /* sprites over Layer 2, the first on top */
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, CLEAR);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, CLEAR);
    sp_spr_clip_set(0, (uint8_t)(VIEW_W - 1), 0, (uint8_t)(VIEW_H - 1));
    sp_spr_hide_all(0, 0);
}

void image_get(uint16_t n)
{
    MAP(0, PAGE_FONT);
    image = TABLE[n];
}

static uint16_t image_find(uint16_t i, uint16_t end, uint16_t src)
{
    const uint16_t *p = TABLE_SRC + i;

    MAP(0, PAGE_FONT);
    for (; i != end; ++i, ++p)
        if (*p == src)
            break;
    MAP(0, PAGE_BLOCK);
    return i == end ? 0xFFFF : i;
}

uint16_t image_shared(uint16_t src)
{
    return image_find(0, scene, src);
}

/* The image of the part at an address of the level's block, or 0xFFFF. */
uint16_t image_of(uint16_t at)
{
    if (at >= body_at && at < P.rooms)          /* the people are the same in every level */
        return image_find(0, scene, at - body_at + 2);
    return image_find(scene, images_end, at - 0x5E00 + 2);
}

/* Draws image n with its corner at (x, y) of the view, and cuts it at the edges. The
 * goal is Layer 2 or the depth map from `page` on: 256 bytes for a row, 32 rows a page. */
void image_draw(uint16_t n, uint8_t mirror, int16_t x, int16_t y, uint8_t page, uint8_t look)
{
    int16_t w, h;
    uint16_t src;
    uint8_t rows, line;

    image_get(n);
    w = image.w;
    h = image.h;
    src = image.off;
    if (y < 0) {
        h += y;
        if (h <= 0)
            return;
        src += (uint16_t)(-y) * image.w;
        y = 0;
    }
    if (y + h > VIEW_H)
        h = VIEW_H - y;
    if (h <= 0)
        return;
    if (x < 0) {
        w += x;
        if (w <= 0)
            return;
        src += mirror ? image.w - 1 + x : -x;
        x = 0;
    } else if (mirror) {
        src += image.w - 1;
    }
    if (x + w > VIEW_W)
        w = VIEW_W - x;
    if (w <= 0)
        return;
    b_w = w;
    b_skip = mirror ? image.w + w : image.w - w;
    b_step = 256 - w;
    MAP(0, image.page);
    line = y;
    while (h) {
        rows = 32 - (line & 31);
        if (rows > h)
            rows = h;
        b_src = src;
        b_dst = 0x2000 | (uint16_t)(line & 31) << 8 | (uint8_t)x;
        b_h = rows;
        MAP(1, page + (line >> 5));
        if (look == LOOK_NONE) {
            if (mirror) blit_back(); else blit_copy();
        } else if (look == LOOK_DEPTH) {
            if (mirror) blit_depth_back(); else blit_depth();
        } else {
            b_from = looks[look].from;
            b_to = looks[look].to;
            if (mirror) blit_slow_back(); else blit_slow();
        }
        src += (uint16_t)rows * image.w;
        line += rows;
        h -= rows;
    }
}

/* The view of the hidden picture in one colour. */
static void clear(uint8_t page, uint8_t v)
{
    uint8_t line;

    b_value = v;
    b_w = VIEW_W;
    b_step = 256 - VIEW_W;
    b_dst = 0x2000;
    for (line = 0; line < VIEW_H; line += 32) {
        b_h = VIEW_H - line < 32 ? VIEW_H - line : 32;
        MAP(1, page + (line >> 5));
        blit_fill();
    }
}

void view_ground(uint8_t page, uint8_t v)
{
    clear(page, v);
}

/* Shows the hidden picture. The other one is then hidden. */
void view_flip(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden >> 1);
    hidden ^= PAGE_L2_B ^ SPO_PAGE_L2;
}

void view_show(void)
{
    view_flip();
    block_in();
}

void view_blank(void)
{
    clear(hidden, 0);
    block_in();
}

/* The view of the hidden picture covers the one that shows, an eighth of its pixels at a
 * time. */
void view_melt(void)
{
    static const uint8_t order[8] = { 0, 5, 2, 7, 4, 1, 6, 3 };
    uint8_t line, i, shown = hidden ^ PAGE_L2_B ^ SPO_PAGE_L2;

    for (line = 0; line != VIEW_H; ++line) {
        if (!(line & 31)) {
            MAP(0, hidden + (line >> 5));
            MAP(1, shown + (line >> 5));
        }
        i = order[(arg[0] + line * 3) & 7];
        b_src = (uint16_t)(line & 31) << 8 | i;
        blit_eighth();
    }
    block_in();
}
