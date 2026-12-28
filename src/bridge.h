/* The calls between the banks of the rules: see bridge.c. */
#ifndef BRIDGE_H
#define BRIDGE_H

#include <stdint.h>

typedef struct { uint8_t a, b, c, answer; uint16_t p, q; } far_args_t;
extern far_args_t to_;

void give_up_far(void);
void hurts_far(void);
void do_act_far(void);
void zone_starts_far(void);
void read_stick_far(void);
void rules_again_far(void);
void pick_up_far(void);
void creature_think_far(void);
void creature_enter_far(void);
void trigger_far(void);
void level_start_far(void);
void level_loaded_far(void);
void level_enter_far(void);
void level_pass_far(void);
void triggers_none_far(void);
void in_smoke_far(void);

#endif
