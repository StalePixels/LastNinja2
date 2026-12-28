/* The rules of the game. They change the state and never the screen.
 *
 * A level's block of the original is in RAM, and its tables are read where they
 * are. AT(a) is a pointer to the byte that the original has at address a. The
 * rules also change bytes there: the guards, the hidden things of a room and the
 * animations keep their state in their tables, so a level that starts again
 * finds them as the last game left them, as in the original.
 *
 * docs/map.md has the rules, the tables and the names used here.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#ifdef __SDCC
/* The view of the block: its first 32K are in MMU0 to MMU3 while the rules run. */
#define AT(a)   ((uint8_t *)(uint16_t)((uint16_t)(a) - 0x5E00))
#else
extern uint8_t block[65536];
#define AT(a)   (block + (uint16_t)(a))
#endif
#define WORD(a) ((uint16_t)(AT(a)[0] | (uint16_t)AT(a)[1] << 8))

/* Where the tables of a level are, as addresses of the original. */
typedef struct {
    uint16_t kinds_a;         /* the actions of a direction: the first is a word table by armed or not */
    uint16_t kinds_b;         /* the actions from 8 up */
    uint16_t anims;           /* the animations */
    uint16_t crouch;          /* the animation of a step back */
    uint16_t opposite;        /* the facing that is opposite */
    uint16_t moves;           /* word table: the movement of each direction and action */
    uint16_t grips;           /* word table: where a weapon is, by weapon and facing */
    uint16_t grip_x;
    uint16_t throws;          /* where a thrown weapon starts */
    uint16_t retries;         /* the direction to try when one is blocked */
    uint16_t exits_at;
    uint16_t exits;
    uint16_t zones;           /* word table by room: the zones that start a climb or a leap */
    uint16_t solids;          /* word table by room */
    uint16_t floors;          /* word table by room */
    uint16_t depths;          /* word table by room: what is drawn over the actors */
    uint16_t triggers;
    uint16_t guards;
    uint16_t creatures;
    uint16_t finds_at;
    uint16_t finds;
    uint16_t points;
    uint16_t start;           /* word table */
    uint16_t joystick;        /* three tables: joystick, keys 1 to 5, keys 6 to 0 */
    uint16_t start_state;     /* 29 bytes */
    uint16_t bobs;            /* the height in a leap */
    uint16_t rooms;
    uint16_t shown_weapon;    /* word table: the pictures of the items in the panel */
} places_t;
extern const places_t places[6];
extern places_t P;                      /* those of the level that is played */

/* --- the actors -------------------------------------------------------------
 *
 * The ninja, his weapon, the guard or creature of the room, and its weapon. */
typedef struct {
    uint8_t w, h;           /* size on the ground */
    uint8_t x, y;           /* place on the ground: the two slanted directions */
    uint8_t sx, sy;         /* place in the picture */
    uint8_t kind;           /* NINJA to 13. The weapons have WEAPON, the guard's with bit 7 */
    uint8_t hits;           /* strength from 22 down. Bit 7: beaten. 6: gets up. 5: stays down */
    uint8_t flags;
    uint16_t anim;          /* the animation, an address of the original */
    uint8_t step;           /* the place in it. Bit 7: runs. 6: is over */
    uint8_t dir;            /* the movement: 0 to 7 a direction, then the actions. Bit 7: none */
    uint8_t face;           /* 0 to 3 */
    uint8_t up;             /* height of the picture over (sx, sy) */
    uint8_t frames, frame;  /* pictures of the walk, and the picture */
    uint8_t show;           /* 0xFF: not in the picture */
} actor_t;

#define NINJA   0
#define WEAPON  0x0E

/* flags */
#define F_FAST      0x01    /* moves two steps in a pass */
#define F_SHUT      0x02    /* a guard at the edge of the picture */
#define F_STRUCK    0x04
#define F_FAST2     0x08
#define F_FAST4     0x10    /* moves four steps in a pass */
#define F_ACTOR     0x20    /* touches an actor */
#define F_WALL      0x40    /* touches the scenery */

extern actor_t who[4];
#define ninja   who[0]
#define blade   who[1]
#define guard   who[2]
#define blade2  who[3]

/* dir of the actions */
#define D_JUMP  0x10
#define D_NONE  0xFF

/* --- the state ------------------------------------------------------------- */

typedef struct {
    uint8_t lives, mode, stars;     /* mode: how a direction turns. stars: throwing stars */
    uint8_t clock[3], score[3];     /* BCD, the high byte first */
    uint8_t spare[3];
    uint8_t have[17];               /* what the ninja has: 0 to 5 weapons, 6 to 15 things.
                                       have[15] is a life. */
} keep_t;                           /* 29 bytes: what goes from level to level */
extern keep_t keep;

#define SHOWS_CODE 0x80

typedef struct {
    uint8_t level;                  /* 1 to 6 */
    uint8_t passes;                 /* counts the passes */
    uint8_t room, room_before, room_next;
    uint16_t entry;                 /* the entry record of the room */
    uint16_t entry_at;              /* its place in the picture */
    uint16_t room_at;               /* the list of the room's pictures */
    uint16_t zone_at, solid_at, floor_at, trigger_at;       /* the tables of the room */

    uint8_t key, key_before;        /* a key that was not down in the pass before, or 0xFF */
    uint8_t raw;                    /* the direction before the mode turns it */
    uint8_t bits;                   /* the joystick. Bit 4, the button: do dir as an action */
    uint8_t dir, dir_before;        /* what the ninja is told to do */
    uint8_t gbits, gdir;            /* the same two for the guard */
    uint8_t halt;                   /* passes until the joystick is read again */
    uint8_t any;                    /* the joystick only counts as a key */

    uint8_t armed, chosen;          /* the weapon in the hand, and the one in the panel */
    uint8_t thing;                  /* the thing that is chosen: 6 to 16 */
    uint8_t panel;                  /* the picture of it */
    uint8_t shown;                  /* what the panel shows. SHOWS_CODE: two numbers */
    uint8_t panel_time;             /* it is something else for 64 passes */
    uint8_t garmed, gnext, gown;    /* the guard's weapon: now, next, and his own */

    uint8_t gplan[6];               /* the way that a guard takes round a thing */
    uint8_t gplan_alt;              /* which of the two tables of turns */
    uint8_t gflags;                 /* the flags of the guard's record */
    uint16_t record;                /* the guard's record, or 0xFF00: none */
    uint8_t harm[2], gharm[2];      /* hits taken and their limit: of the guard, of the ninja */
    uint8_t reach;                  /* of the weapon that hits */
    uint8_t grasp;                  /* a guard this near fights */
    uint8_t look, look2;            /* turns of a guard that stands */
    uint8_t rest;

    uint8_t fights;                 /* how much the ninja jumps and hits */
    uint8_t picking, tries, turns;
    uint8_t aimed;                  /* the direction of the guard's last blow */
    uint8_t dead;                   /* from 4 up while the ninja sinks */
    uint8_t splash;
    uint8_t leaving;                /* 0xFF: he goes to another room */
    uint8_t scripted;               /* he does something that the player cannot stop */
    uint16_t after; uint8_t has_after;   /* what comes next */
    uint8_t found_flag;             /* the stars were found */

    uint8_t find, find_height, find_shows, taking;
    uint16_t find_at, find_pic;     /* the zone of a thing, and its picture in the room */
    uint8_t taken[2], seen[2];      /* a bit for each room */

    uint8_t points;                 /* number of the next score */
    uint8_t bob;                    /* height of the ninja in a jump */
    uint8_t block_try;
    uint8_t ride;                   /* level 1: the ninja is in the boat */

    /* The step that is worked out. */
    uint8_t nx, ny;                 /* new place on the ground */
    uint8_t nsx, nsy;               /* new place in the picture */
    uint8_t mx, my, msx, msy;       /* the movement */
    uint8_t moved;                  /* the direction of the last movement */
    uint8_t zx, zy;                 /* the place where a zone is looked for */
    uint16_t cell;                  /* the byte of the animation that is shown */
    uint8_t distance;/* the distance of the last near() */
    uint8_t blow;
    uint8_t kc, kb;                 /* the last leap: height and length */
    uint8_t acted;                  /* actors that are in the picture */
    uint8_t cast[4];                /* and which */

    uint16_t creature;              /* its record */
    uint8_t v[8];                   /* what only one level has: creature.c names them */
} state_t;
extern state_t g;

/* --- what the rules tell the program --------------------------------------- */

#define EV_NONE     0
#define EV_DEAD     1       /* the ninja is dead: rules_life() */
#define EV_EXIT     2       /* the end of the level: ask, then rules_stay() or load */
#define EV_MUSIC    3       /* the player wants the tune */
#define EV_MODE     4       /* the mode has changed: show it */
#define EV_CODE     5       /* level 6: the lock wants its number */
#define EV_WON      6
#define EV_ROOM     7       /* another room */
extern uint8_t event;
extern uint8_t room_changed;        /* the pictures of the room have changed: draw it again */

/* What the rules need from the program. */
uint8_t keys_row(uint8_t n);        /* row n, 0 to 7: a set bit is a key that is down */
uint8_t stick_read(void);           /* the Kempston joystick */
uint8_t chance(void);               /* 0 to 127, by chance */

/* --- the calls -------------------------------------------------------------- */

void rules_level(uint8_t level);    /* a level that is in RAM starts */
void rules_start(void);             /* the same again: a new game */
void rules_pass(void);
uint8_t rules_life(void);           /* after EV_DEAD. 0: the game is over */
void rules_again(void);             /* after rules_life: in the room again */
void rules_stay(void);              /* after EV_EXIT: not yet */
void rules_leave(void);             /* after EV_EXIT: go. keep is ready for the next level */
uint8_t rules_code(void);           /* after EV_CODE, once a pass: 0 when it is over */
extern uint8_t code_digits[2], code_place;      /* BCD, and the digit that changes, 0 to 3 */

/* --- between the files of the rules ----------------------------------------
 *
 * On the Next they are in two banks and in main memory. A function that another bank
 * calls has HOME round its name where it is written. Its plain name is in bridge.c, in
 * main memory, and gets there. */
#ifdef __SDCC
#define HOME(name) name##_home
#else
#define HOME(name) name
#endif

#define STOP_ALL 2                  /* ninja_think: the actors after him have no pass */

/* act.c */
uint8_t opposite(uint8_t dir, uint8_t face);
void act(actor_t *a, uint8_t what);
void animate(actor_t *a);
void walk(actor_t *a, uint8_t *bits);
void move(actor_t *a, uint8_t what);
void move_by(actor_t *a, uint16_t at);
void moved(actor_t *a);
void stand(actor_t *a);
void next_frame(actor_t *a);
void put(actor_t *a);
uint8_t put_seen(actor_t *a);
uint8_t outside(void);
uint8_t in_zone(uint16_t at, uint8_t x, uint8_t y);
uint8_t zone_find(uint16_t at);
uint8_t on_floor(actor_t *a);
uint8_t floor_or_shut(actor_t *a);
uint8_t near(actor_t *a, actor_t *b);
extern uint8_t near_dir, near_dir2, near_dx, near_in;
actor_t *touches(actor_t *a);
actor_t *touches_actor(actor_t *a);
extern uint8_t touched;
extern uint16_t touched_at;
uint8_t shows(actor_t *a);
void tell(uint8_t what);
uint8_t exit_find(void);

/* fight.c */
void hurt(actor_t *a, uint8_t what, uint8_t points);
void strike(actor_t *a);
uint8_t blade_think(actor_t *a);
uint8_t guard_think(void);

/* ninja.c */
uint8_t ninja_think(void);
uint8_t scenery_acts(void);
void do_act(uint8_t n, uint8_t c, uint8_t b);
void zone_starts(uint16_t at);
void ninja_dies(void);
void give_up(void);
void hurts(uint8_t c);
void triggers_run(void);
uint8_t key_scan(void);
void look_at_keys(void);
void read_stick(void);
void things_next(void);
void show_thing(uint8_t n);
uint8_t pick_up(void);
uint16_t room_list(uint8_t n);
uint16_t room_last(uint8_t n);
void enter_place(actor_t *a, uint16_t at);
void place_at(actor_t *a, uint16_t yx);
void room_enter(void);
void room_start(void);
void guard_enter(void);
void guard_store(void);

/* creature.c */
void creature_think(void);
void creature_enter(void);
void trigger(uint16_t handler, uint16_t args);
void level_start(void);         /* a new game in this level */
void level_loaded(void);
void level_enter(void);         /* another room */
void level_pass(void);
void triggers_none(void);
uint8_t in_smoke(void);
uint16_t room_found(uint16_t at);

/* What g.v holds in each level. */
#define L1_HALVES   g.v[1]      /* parts of the nunchaku that he has */
#define L1_BOAT     g.v[2]      /* the boat moves: a count that rises to 0x30 */
#define L1_SAILED   g.v[3]
#define L1_OPEN     AT(0x9157)[0]   /* the hatch, which is the number of a trigger */
#define L1_DOWN     AT(0x915F)[0]   /* and of another */
#define L1_THROW    g.v[5]      /* the juggler throws */
#define L1_SHORE    g.v[6]      /* where the boat stops */
#define L1_LEFT     g.v[7]      /* it sails to the left */
#define L2_OPEN     AT(0x8ED3)[0]
#define L2_FLAGS    g.v[0]
#define L2_COVER    g.v[1]      /* the row of the drain moves by one */
#define L3_OPEN     AT(0x91C5)[0]
#define L3_SMOKE    g.v[1]
#define L3_LIT      g.v[2]      /* the bottle burns */
#define L3_BEAST    g.v[3]      /* the crocodile. Bit 7: seen, 6: hit, 4: gone */
#define L3_BAT      g.v[4]
#define L4_LIFT     g.v[0]
#define L4_BITE     g.v[1]      /* what the panther does next */
#define L4_AWAKE    g.v[2]
#define L4_TRUCK    g.v[3]
#define L4_BAIT     g.v[4]      /* the food is ready */
#define L5_FLAGS    g.v[2]
#define L5_COPTER   g.v[3]
#define L5_HIGH     g.v[4]
#define L5_ROTOR    g.v[5]
#define L5_SWAY     g.v[6]
#define L6_CANDLES  g.v[0]
#define L6_DARK     g.v[2]      /* bit 0: dark, bit 7: a lamp is on */
#define L6_COPTER   g.v[3]
#define L6_SAFE     g.v[4]
#define L6_SWITCH   g.v[5]      /* 0xC0: both */
#define L6_ROTOR    g.v[6]
#define L6_SWAY     g.v[7]

#endif
