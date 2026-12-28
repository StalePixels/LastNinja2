/* The tunes: one in each level's block, for the beeper. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <string.h>

#include "game.h"

extern uint8_t note[4], note_turns, note_slides;
void tune_note(void);

/* Two tempos, the sounds of 4 bytes, then the number of notes and the notes. */
static const uint16_t tunes[6] = { 0x8912, 0x8739, 0x89FA, 0x8931, 0x88DB, 0x8AA0 };
#define SOUNDS 2
#define NOTES  0x52

static uint16_t place;          /* the next note. It goes on where it stopped. */

/* The button, or a key that stands for it. */
uint8_t fire_down(void)
{
    return stick_read() & 16 || keys_row(4) & 1 || keys_row(3) & 16;
}

void tune_reset(void)
{
    place = 0;
}

/* Plays until the button goes down. Nothing else moves, as in the original. */
void tune_play(void)
{
    uint16_t at = tunes[g.level - 1];
    uint8_t v;

    while (fire_down())
        ;
    do {
        block_in();
        v = AT(at + NOTES + 2 + place)[0];
        note_turns = AT(at + (v >> 6 & 1))[0];
        note_slides = v & 0x80;
        memcpy(note, AT(at + SOUNDS + (uint8_t)((v - 1 & 0x3F) << 2)), 4);
        ++place;
        if (place == WORD(at + NOTES))
            place = 0;
        intrinsic_di();
        ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
        tune_note();
        ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
        intrinsic_ei();
        tune_beat();
    } while (!fire_down());
}
