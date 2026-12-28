/* Where the calls of bridge.c arrive in this bank. */
#include "../rules/rules.h"
#include "../bridge.h"

void creature_think_home(void);
void creature_think_far(void)
{
    creature_think_home();
}

void creature_enter_home(void);
void creature_enter_far(void)
{
    creature_enter_home();
}

void trigger_home(uint16_t which, uint16_t args);
void trigger_far(void)
{
    trigger_home(to_.p, to_.q);
}

void level_start_home(void);
void level_start_far(void)
{
    level_start_home();
}

void level_loaded_home(void);
void level_loaded_far(void)
{
    level_loaded_home();
}

void level_enter_home(void);
void level_enter_far(void)
{
    level_enter_home();
}

void level_pass_home(void);
void level_pass_far(void)
{
    level_pass_home();
}

void triggers_none_home(void);
void triggers_none_far(void)
{
    triggers_none_home();
}

uint8_t in_smoke_home(void);
void in_smoke_far(void)
{
    to_.answer = in_smoke_home();
}
