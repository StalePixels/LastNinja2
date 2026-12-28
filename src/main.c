/* The start, the time, and the way from the title through the levels. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "tilemap/tilemap.h"
#include "game.h"

#define RULES SP_BANK16(BANK_RULES)
#define VIEW  SP_BANK16(BANK_VIEW)
#define YES(call) ((uint8_t)(uint16_t)(call))

uint8_t arg[4];
uint16_t arg16;
uint8_t part;
pic_t pic_buffer;

static uint8_t vectors[32 + 31];
static volatile uint8_t frames;
static uint8_t frames_seen, sixty;
/* For the tests: the level that a new game starts with, and the one that is played. */
uint8_t first_level = 1;
uint8_t playing;
uint16_t pictures_made, passes_made;

static void frame_interrupt(void)
{
    ++frames;
}

void block_in(void)
{
    ZXN_NEXTREGA(REG_MMU0, PAGE_BLOCK);
    ZXN_NEXTREGA(REG_MMU1, PAGE_BLOCK + 1);
    ZXN_NEXTREGA(REG_MMU2, PAGE_BLOCK + 2);
    ZXN_NEXTREGA(REG_MMU3, PAGE_BLOCK + 3);
}

/* The memory as the loads need it. */
static void rom_in(void)
{
    ZXN_NEXTREG(REG_MMU0, 0xFF);
    ZXN_NEXTREG(REG_MMU1, 0xFF);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
}

/* --- what the rules need --------------------------------------------------- */

uint8_t keys_row(uint8_t n)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << n) << 8 | 0xFE) & 31;
}

uint8_t stick_read(void)
{
    return z80_inp(0x1F) & 31;
}

/* The time that the player takes at the title is the start of it. */
uint16_t seed = 1;

uint8_t chance(void)
{
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed & 127;
}

/* --- time ------------------------------------------------------------------
 *
 * The original has no clock: a pass takes as long as its drawing, and each room has its
 * own. These are thousands of T-states of its 3.5 MHz, for each level and room. A frame
 * at 50 Hz has 69888. */
static const uint16_t pass_times[6][16] = {
    { 287, 304, 284, 284, 275, 261, 281, 279, 281, 294, 278, 275, 258, 251, 272, 270 },
    { 271, 232, 253, 269, 262, 280, 254, 238, 248, 267, 235, 254, 300, 257, 276, 270 },
    { 276, 275, 281, 318, 285, 276, 306, 312, 246, 294, 269, 278, 256, 259, 304, 270 },
    { 286, 290, 257, 262, 268, 282, 271, 306, 296, 274, 273, 268, 271, 263, 299, 270 },
    { 295, 291, 299, 274, 280, 276, 327, 306, 277, 233, 258, 270, 281, 266, 311, 270 },
    { 280, 304, 289, 246, 285, 281, 247, 289, 242, 237, 297, 282, 275, 262, 254, 270 },
};
#define T_FRAME 69888UL

static int32_t debt;            /* what the pass still has to last. It keeps the rest. */
static uint8_t paid;            /* the frames that are taken from it */
static uint16_t length;         /* of the pass, in 256 T */

static void time_of_pass(void)
{
    uint32_t t = pass_times[g.level - 1][g.room] * 1000UL;

    debt += t;
    length = t >> 8;
}

/* One picture: puts it together, waits until the beam is below the view, and shows it. */
static void picture(void)
{
    uint16_t line;

    sp_far16((sp_far16_fn_t)view_frame, VIEW);
    while (frames == frames_seen)
        ;
    frames_seen = frames;
    do {
        line = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
        line |= (uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8;
    } while (line < VIEW_H || line > 230);
    sp_far16((sp_far16_fn_t)view_send, VIEW);
    ++pictures_made;
}

/* Pictures until the pass is over. */
static void pass_shown(void)
{
    uint32_t step = sixty ? T_FRAME * 5 / 6 : T_FRAME;
    uint8_t n;

    for (;;) {
        n = frames - paid;
        paid += n;
        while (n--)
            debt -= step;
        if (debt <= 0)
            break;
        n = (uint16_t)(debt >> 8) >= length ? 0 : 16 - (uint8_t)((uint32_t)(debt >> 4) / length);
        part = n;
        picture();
    }
    if (debt < -(int32_t)T_FRAME * 2)           /* it cannot catch up with more */
        debt = 0;
}

/* The time starts here. */
static void time_new(void)
{
    debt = 0;
    paid = frames;
}

static void wait_frames(uint8_t n)
{
    uint8_t was = frames;

    while ((uint8_t)(frames - was) < n)
        ;
}

/* --- the way of the game ---------------------------------------------------- */

/* The lists of texts in a level's block. They are one after the other from here. */
static const uint16_t texts[6] = { 0x87D0, 0x8614, 0x87FA, 0x8847, 0x8826, 0x8959 };
#define TEXT_LIVES 0
#define TEXT_OVER  1
#define TEXT_WON   2            /* level 6 only */
#define TEXT_ASK   2            /* and LOADING after it: in the other levels */
#define TEXT_MODE  (-0x73)      /* these two are before the others */
#define TEXT_TITLE (-0x6A)

static void say_at(uint16_t at)
{
    arg16 = at;
    sp_far16((sp_far16_fn_t)view_text, VIEW);
}

static uint16_t text_find(uint8_t n)
{
    uint16_t at = texts[g.level - 1];

    block_in();
    for (; n; --n) {
        while (AT(at)[0] != 0xFF)
            ++at;
        ++at;
    }
    return at;
}

/* Text list n, on the hidden view. */
static void say(uint8_t n)
{
    uint16_t at = text_find(n);

    arg[0] = arg[1] = 0;
    say_at(at);
}

/* The hidden view covers the other in 8 steps, as in the original: 5 frames for 2. */
static void melt(void)
{
    uint8_t i;

    for (i = 0; i != 8; ++i) {
        arg[0] = i;
        sp_far16((sp_far16_fn_t)view_melt, VIEW);
        wait_frames(2 + (i & 1));
    }
}

static void blank(void)
{
    sp_far16((sp_far16_fn_t)view_blank, VIEW);
}

/* The actors at their places, without a way to them. */
static void actors_shown(void)
{
    sp_far16((sp_far16_fn_t)view_pass, VIEW);
    sp_far16((sp_far16_fn_t)view_still, VIEW);
    time_new();
}

static void room_shown(void)
{
    sp_far16((sp_far16_fn_t)view_room, VIEW);
    actors_shown();
    sp_far16((sp_far16_fn_t)view_frame, VIEW);
    sp_far16((sp_far16_fn_t)view_show, VIEW);
    sp_far16((sp_far16_fn_t)view_send, VIEW);
    sp_far16((sp_far16_fn_t)small_find, VIEW);
}

/* The same, out of the dark. */
static void room_melts(void)
{
    sp_far16((sp_far16_fn_t)view_room, VIEW);
    melt();
    sp_far16((sp_far16_fn_t)small_find, VIEW);
    actors_shown();
}

static void dark(void)
{
    sp_far16((sp_far16_fn_t)view_hide, VIEW);
    blank();
    melt();
}

void tune_beat(void)
{
    sp_far16((sp_far16_fn_t)panel_beat, VIEW);
}

/* A new game in this level: its tune until the button. In level 1 the first time, the
 * title picture is still there. */
static void title(uint8_t with_picture)
{
    if (!with_picture) {
        dark();
        arg[0] = 1;
        arg[1] = 0;
        say_at(texts[g.level - 1] + TEXT_TITLE);
        melt();
    }
    tune_play();
    while (fire_down())
        ;
    seed ^= frames;
    if (!seed)
        seed = 1;
    room_melts();
}

static void level_load(uint8_t n)
{
    rom_in();
    load_group(GROUP_LEVEL1 + n - 1);
    load_palette(SET_LEVEL1 + n - 1, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_LEVEL1 + n - 1, RPC_SELECT_SPRITES_PALETTE_0);
    block_in();
    sp_far16_u8((sp_far16_u8_fn_t)rules_level, n, RULES);
    tune_reset();
    sp_far16((sp_far16_fn_t)view_level, VIEW);
    sp_far16((sp_far16_fn_t)panel_start, VIEW);
}

/* The end of a level: Y goes on, N goes back. */
static uint8_t asked(void)
{
    dark();
    say(TEXT_ASK);
    melt();
    for (;;) {
        if (keys_row(5) & 16)
            return 1;
        if (keys_row(7) & 8)
            return 0;
    }
}

/* A life is gone, or the game. */
static void ninja_dead(void)
{
    uint8_t i;

    dark();
    block_in();
    if (YES(sp_far16((sp_far16_fn_t)rules_life, RULES))) {
        say(TEXT_LIVES);
        arg[0] = keep.lives;
        sp_far16((sp_far16_fn_t)view_lives, VIEW);
        melt();
        for (i = 0; i != 12; ++i) {
            sp_far16((sp_far16_fn_t)panel_update, VIEW);
            wait_frames(2);
        }
        block_in();
        rules_again();
        room_melts();
        return;
    }
    say(TEXT_OVER);
    melt();
    for (i = 0; i != 24; ++i) {
        sp_far16((sp_far16_fn_t)panel_update, VIEW);
        wait_frames(2);
    }
    block_in();
    sp_far16((sp_far16_fn_t)rules_start, RULES);
    sp_far16((sp_far16_fn_t)panel_start, VIEW);
    title(0);
}

/* The lock of level 6. */
static void lock(void)
{
    uint8_t more;

    do {
        block_in();
        more = YES(sp_far16((sp_far16_fn_t)rules_code, SP_BANK16(BANK_BEASTS)));
        event = more ? EV_CODE : EV_NONE;
        sp_far16((sp_far16_fn_t)view_changes, VIEW);
        if (more)
            sp_far16((sp_far16_fn_t)panel_code, VIEW);
        wait_frames(8);
    } while (more);
}

static void won(void)
{
    uint16_t at = text_find(TEXT_WON);
    uint8_t i;

    for (i = 0; i != 0x3F; ++i) {
        arg[0] = i & 3;
        arg[1] = 1;
        say_at(at);
        sp_far16((sp_far16_fn_t)view_changes, VIEW);
        wait_frames(3);
    }
    wait_frames(48);
    block_in();
    sp_far16((sp_far16_fn_t)rules_start, RULES);
    sp_far16((sp_far16_fn_t)panel_start, VIEW);
    title(0);
}

/* The room is drawn again: something in it has changed. */
static void room_again(void)
{
    sp_far16((sp_far16_fn_t)view_room, VIEW);
    sp_far16((sp_far16_fn_t)view_show, VIEW);
    sp_far16((sp_far16_fn_t)small_find, VIEW);
}

/* The new mode shows for a moment: it is the last letter of the text. */
static void mode_shown(void)
{
    uint16_t at = texts[g.level - 1] + TEXT_MODE;

    block_in();
    AT(at + 7)[0] = ('1' | 0x80) + keep.mode;
    arg[0] = 2;
    arg[1] = 1;
    say_at(at);
    wait_frames(5);
    room_again();
}

/* Plays the level that is loaded, until the next one comes. */
static void level_play(void)
{
    for (;;) {
        block_in();
        event = EV_NONE;
        room_changed = 0;
        sp_far16((sp_far16_fn_t)rules_pass, RULES);
        ++passes_made;
        switch (event) {
        case EV_EXIT:
            if (asked()) {
                dark();
                say(TEXT_ASK + 1);
                melt();
                block_in();
                sp_far16((sp_far16_fn_t)rules_leave, RULES);
                return;
            }
            dark();
            block_in();
            sp_far16((sp_far16_fn_t)rules_stay, RULES);
            room_melts();
            continue;
        case EV_ROOM:
            sp_far16((sp_far16_fn_t)panel_update, VIEW);
            room_shown();
            time_of_pass();
            pass_shown();
            continue;
        case EV_WON:
            won();
            continue;
        }
        sp_far16((sp_far16_fn_t)view_changes, VIEW);
        if (room_changed) {
            room_again();
        }
        sp_far16((sp_far16_fn_t)view_small, VIEW);
        sp_far16((sp_far16_fn_t)view_pass, VIEW);
        sp_far16((sp_far16_fn_t)panel_update, VIEW);
        time_of_pass();
        pass_shown();
        switch (event) {
        case EV_DEAD:
            ninja_dead();
            break;
        case EV_MUSIC:
            tune_play();
            time_new();
            break;
        case EV_MODE:
            mode_shown();
            break;
        case EV_CODE:
            lock();
        }
    }
}

int main(void)
{
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    ZXN_NEXTREG(REG_MMU2, PAGE_FONT);
    memcpy((void *)0x4000, (const void *)0x3D00, 768);
    ZXN_NEXTREG(REG_MMU2, 10);
    load_group(GROUP_PEOPLE);
    load_palette(SET_COMMON, RPC_SELECT_SPRITES_PALETTE_0);
    sixty = sp_video_is_60hz();
    sp_far16((sp_far16_fn_t)view_start, VIEW);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_interrupt);
    n = first_level;
    level_load(n);
    title(1);
    for (;;) {
        passes_made = 0;
        playing = n;
        level_play();
        ++n;
        level_load(n);
        title(0);
    }
}
