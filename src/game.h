/* What main memory and the banks share: the pages, and the calls. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- pages from 18 up ------------------------------------------------------
 *
 * 18 to 23    Layer 2, one picture
 * 28, 29      the card maps (spooge.h)
 * 32, 33      code: rules
 * 34, 35      code: view
 * 36, 37      code: beasts, the part of the rules that only one level has
 * 40 to 42    code: start-up and loads, and the index of the pictures (spooge.h)
 * 48 to 52    the block of the level (gfx/pictures.json)
 * 53          the ROM's font, then the table of the images (view.h)
 * 54 to 59    Layer 2, the other picture
 * 60 to 64    the depth map: for each pixel, how near the thing is that hides actors
 * 65 to 71    pictures of the level (gfx/pictures.json)
 * 72, 73      the actors as they are put together, before they go to the sprites
 * 74 to 81    pictures that all levels share: people, weapons, things (gfx/pictures.json)
 * 82, 83      the original's bytes for these, while they load
 */
#define BANK_RULES   16
#define BANK_VIEW    17
#define BANK_BEASTS  18
#define PAGE_BLOCK   48
#define PAGE_FONT    53
#define PAGE_L2_B    54
#define PAGE_DEPTH   60
#define PAGE_CANVAS  72

#define VIEW_W 192
#define VIEW_H 136

/* The block in MMU0 to MMU3, for AT(). */
void block_in(void);

/* The arguments of a call to another bank. */
extern uint8_t arg[4];
extern uint16_t arg16;
extern pic_t pic_buffer;        /* pic_get writes below 0xE000 */
/* The part of the pass that has gone by, 0 to 16. */
extern uint8_t part;

/* tune.c, in main memory */
void tune_play(void);
void tune_reset(void);
void tune_beat(void);           /* main.c: between two notes */
uint8_t fire_down(void);

/* --- bank view ------------------------------------------------------------- */

void view_start(void);      /* once */
void view_level(void);      /* a level is in RAM: its pictures and poses */
void view_room(void);       /* draws the room on the hidden picture */
void view_show(void);       /* the hidden picture shows */
void view_melt(void);       /* step arg[0] of 8 in which the hidden view covers the other */
void view_changes(void);    /* what has changed in the room since */
void small_find(void);      /* the room shows now: its glints and flames */
void view_small(void);      /* a pass of these */
void view_pass(void);       /* the actors after a pass */
void view_still(void);      /* they do not move from their last places */
void view_frame(void);      /* puts the actors together, at `part` of their way */
void view_send(void);       /* to the sprites. Below the view, or during the blank */
void view_hide(void);       /* no actors */
void view_blank(void);      /* the hidden view in black */
void view_text(void);       /* the text list at arg16, in colours arg[0], on the picture that
                               shows when arg[1] is not 0 */
void view_lives(void);      /* a row of ninjas: arg[0] */
void panel_start(void);     /* the panel, all of it */
void panel_update(void);    /* what has changed */
void panel_code(void);      /* the number of the lock, and its digit */
void panel_beat(void);      /* only the power: for the tune */

#endif
