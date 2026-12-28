/* What the files of bank view share. */
#ifndef VIEW_H_
#define VIEW_H_

#include <arch/zxn.h>
#include "mem/mem.h"
#include "game.h"

#define MAP(slot, page) ZXN_NEXTREGA(REG_MMU##slot, (page))
#define CLEAR PIC_TRANSPARENT

/* A picture of the level or of the people, ready for a blit. */
typedef struct {
    uint8_t page;
    uint16_t off;
    uint8_t w, h;
} image_t;

/* The images are a table in page PAGE_FONT, after the font. image_get maps it in MMU0 and
 * copies one to `image`. */
#define IMAGES 450
extern image_t image;
void image_get(uint16_t n);
extern uint16_t scene;                  /* the first image of the level */

/* --- blit.asm: the numbers of a blit, and the loops -------------------------
 *
 * The source is in MMU0 and the goal where b_dst says. b_skip and b_step go to the
 * next row. */
extern uint16_t b_src, b_dst, b_w, b_skip, b_step;
extern uint8_t b_h, b_value, b_from, b_to;
void blit_copy(void);           /* all pixels but CLEAR */
void blit_back(void);           /* the same, mirrored: b_src is the last pixel of a row */
void blit_slow(void);           /* with shadow, and b_from changed to b_to */
void blit_slow_back(void);
void blit_depth(void);          /* writes b_value for each pixel */
void blit_depth_back(void);
void blit_hide(void);           /* the depth at b_src hides pixels at b_dst: from b_value up */
void blit_fill(void);           /* b_value to w x h at b_dst */
void blit_clear(void);          /* CLEAR to w x h of the canvas. b_dst is the end of its first row */
void blit_eighth(void);         /* 24 pixels, 8 apart, from b_src to 0x2000 on */
void send_tile(void);           /* 16 x 16 pixels at b_src, 128 to a row, to the sprites */

/* --- looks.c ---------------------------------------------------------------- */
extern const uint8_t grounds[6][16];
typedef struct { uint8_t level, room, pic, from, to; } look_t;  /* room 0xFF: every room */
extern const look_t looks[];

/* view.c */
extern uint8_t hidden;            /* the first page of the Layer 2 picture that is not shown */
void image_draw(uint16_t n, uint8_t mirror, int16_t x, int16_t y, uint8_t page, uint8_t look);
#define LOOK_NONE 0xFF
#define LOOK_DEPTH 0xFE         /* into the depth map, with b_value */

/* room.c */
extern uint8_t rows_near[17];   /* for each 8 rows: something is in the depth map */

#endif
