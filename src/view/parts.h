/* Between view.c, room.c and figure.c. */
#ifndef PARTS_H
#define PARTS_H
#include "view.h"

extern uint16_t images_end, body_at;
uint16_t image_of(uint16_t at);
uint16_t image_shared(uint16_t src);     /* by its offset in the region people */
extern const uint16_t coats_at[6][2], things_at[6][17];
void glyph(uint8_t c, uint8_t x, uint8_t y, uint8_t page, const uint8_t *colours);
void view_ground(uint8_t page, uint8_t v);
void view_flip(void);
void poses_find(void);

#endif
