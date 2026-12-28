/* Where the calls of bridge.c arrive in this bank. */
#include "rules.h"
#include "../bridge.h"

void give_up_home(void);
void give_up_far(void)
{
    give_up_home();
}

void hurts_home(uint8_t c);
void hurts_far(void)
{
    hurts_home(to_.a);
}

void do_act_home(uint8_t n, uint8_t c, uint8_t b);
void do_act_far(void)
{
    do_act_home(to_.a, to_.b, to_.c);
}

void zone_starts_home(uint16_t at);
void zone_starts_far(void)
{
    zone_starts_home(to_.p);
}

void read_stick_home(void);
void read_stick_far(void)
{
    read_stick_home();
}

void rules_again_home(void);
void rules_again_far(void)
{
    rules_again_home();
}

uint8_t pick_up_home(void);
void pick_up_far(void)
{
    to_.answer = pick_up_home();
}
