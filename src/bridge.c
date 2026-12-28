/* The calls between the two banks of the rules. The plain names are here, in main memory.
 * The arguments wait in to_ while the bank comes in. */
#include "mem/mem.h"
#include "game.h"
#include "bridge.h"

far_args_t to_;

void give_up(void)
{
    sp_far16((sp_far16_fn_t)give_up_far, SP_BANK16(BANK_RULES));
}

void hurts(uint8_t c)
{
    to_.a = c;
    sp_far16((sp_far16_fn_t)hurts_far, SP_BANK16(BANK_RULES));
}

void do_act(uint8_t n, uint8_t c, uint8_t b)
{
    to_.a = n;
    to_.b = c;
    to_.c = b;
    sp_far16((sp_far16_fn_t)do_act_far, SP_BANK16(BANK_RULES));
}

void zone_starts(uint16_t at)
{
    to_.p = at;
    sp_far16((sp_far16_fn_t)zone_starts_far, SP_BANK16(BANK_RULES));
}

void read_stick(void)
{
    sp_far16((sp_far16_fn_t)read_stick_far, SP_BANK16(BANK_RULES));
}

void rules_again(void)
{
    sp_far16((sp_far16_fn_t)rules_again_far, SP_BANK16(BANK_RULES));
}

uint8_t pick_up(void)
{
    sp_far16((sp_far16_fn_t)pick_up_far, SP_BANK16(BANK_RULES));
    return to_.answer;
}

void creature_think(void)
{
    sp_far16((sp_far16_fn_t)creature_think_far, SP_BANK16(BANK_BEASTS));
}

void creature_enter(void)
{
    sp_far16((sp_far16_fn_t)creature_enter_far, SP_BANK16(BANK_BEASTS));
}

void trigger(uint16_t which, uint16_t args)
{
    to_.p = which;
    to_.q = args;
    sp_far16((sp_far16_fn_t)trigger_far, SP_BANK16(BANK_BEASTS));
}

void level_start(void)
{
    sp_far16((sp_far16_fn_t)level_start_far, SP_BANK16(BANK_BEASTS));
}

void level_loaded(void)
{
    sp_far16((sp_far16_fn_t)level_loaded_far, SP_BANK16(BANK_BEASTS));
}

void level_enter(void)
{
    sp_far16((sp_far16_fn_t)level_enter_far, SP_BANK16(BANK_BEASTS));
}

void level_pass(void)
{
    sp_far16((sp_far16_fn_t)level_pass_far, SP_BANK16(BANK_BEASTS));
}

void triggers_none(void)
{
    sp_far16((sp_far16_fn_t)triggers_none_far, SP_BANK16(BANK_BEASTS));
}

uint8_t in_smoke(void)
{
    sp_far16((sp_far16_fn_t)in_smoke_far, SP_BANK16(BANK_BEASTS));
    return to_.answer;
}
