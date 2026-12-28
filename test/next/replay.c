/* Does the passes of record.lua again with src/rules on this computer: replay LOG */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

uint8_t block[65536];
static uint8_t in[8 + 3];
static uint16_t seed;
uint8_t keys_row(uint8_t n) { return in[n]; }
uint8_t stick_read(void) { return 0; }
uint8_t chance(void) { seed ^= seed << 7; seed ^= seed >> 9; seed ^= seed << 8; return seed & 127; }

int main(int c, char **v)
{
    struct { actor_t who[4]; keep_t keep; state_t g; } r;
    FILE *f;
    long n = 0, dead = 0, rooms = 0;
    uint8_t *a, *b;
    size_t i;
    uint8_t was;

    if (c == 1) { printf("%zu\n", sizeof(state_t)); return 0; }
    f = fopen(v[1], "rb");
    if (fread(block + 0x5E00, 1, 0xA000, f) != 0xA000 || fread(in, 1, 11, f) != 11 || fread(&r, 1, sizeof r, f) != sizeof r) { printf("no record\n"); return 1; }
    memcpy(who, r.who, sizeof who); keep = r.keep; g = r.g; P = places[g.level - 1];
    seed = in[9] | in[10] << 8;
    while (fread(in, 1, 11, f) == 11 && fread(&r, 1, sizeof r, f) == sizeof r) {
        ++n;
        rules_pass();
        rooms += event == EV_ROOM;
        was = event;
        if (event != in[8]) { printf("pass %ld: event %d, on the Next %d\n", n, event, in[8]); return 1; }
        if (event == EV_DEAD) { ++dead; if (!rules_life()) break; rules_again(); }
        if (event == EV_EXIT) break;
        if (seed != (in[9] | in[10] << 8)) { printf("pass %ld: the seeds differ\n", n); return 1; }
#define SAME(x, y, name) for (a = (uint8_t *)&x, b = (uint8_t *)&y, i = 0; i < sizeof x; ++i) if (a[i] != b[i]) { printf("pass %ld: %s+%zu is %02x, on the Next %02x\n", n, name, i, a[i], b[i]); return 1; }
        if (was != EV_DEAD) { SAME(who, r.who, "who") SAME(keep, r.keep, "keep") SAME(g, r.g, "g") }
    }
    printf("%ld passes are the same, %ld lives, %ld rooms\n", n, dead, rooms);
    return 0;
}
