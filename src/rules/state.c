/* The state of the rules. It is in main memory: the picture reads it too. */
#include "rules.h"

places_t P;
actor_t who[4];
keep_t keep;
state_t g;
uint8_t event, room_changed;
uint8_t code_digits[2], code_place;
