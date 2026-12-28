; One note of the tune: two tones on the beeper, with the CPU at 3.5 MHz.
;
; void tune_note(void)
; note: count of the first tone, count of the second, what a slide adds, length.
; note_turns: 256 turns each. note_slides: bit 7. A 0 is 256 for the turns and the length.
; Changes AF, BC, DE, HL and the other set. Keeps IX. Interrupts must be off.
;
; There is a loop for each of the two positions of the speaker, `low` and `high`, and a
; tone that comes to its end goes over to the other loop. The two positions differ in bits
; 3 and 4 of the first count, and those bits also go to the port. So the first tone has
; two counts in turn, E and D.
;
; A turn takes 56 T-states. The end of the first tone adds 21, of the second 36, of 256
; turns 20, of the length 71 without a slide and 195 with one. All of these are heard: the
; loads that seem to do nothing are there for the time.
;
;   B, C   turns left of the two tones          H    turns left of the 256
;   E, D   the first count in `low`, in `high`  L    the second count
;   IXL    times 256 turns until the length is over
;   HL'    what comes then: over, steady or slide
;   B'     steady: the rest of the note. slide: the lengths that are left
;   C', D' slide: a whole length, and the last one
;
; In C:
;   for (part = 0; part != parts; ++part) {
;       for (n = part_turns[part] * 256; n; --n) {
;           port_fe = count[side] & 0xF8;
;           if (!--one) { one = count[side]; side ^= 1; }
;           if (!--two) { two = second; side ^= 1; }
;       }
;       if (slides) {
;           one = count[0] = count[side] + add; count[1] = one ^ 0x18; side = 0;
;           two = second += add;
;       }
;   }

SECTION code_user

PUBLIC _tune_note, _note, _note_turns, _note_slides

_note:        defb 0, 0, 0, 0
_note_turns:  defb 0
_note_slides: defb 0

; HL = A, and 256 for 0
wide:
    ld l, a
    ld h, 0
    or a
    ret nz
    inc h
    ret

_tune_note:
    push ix
    ld a, (_note + 3)               ; cut the note into lengths
    call wide
    ex de, hl
    ld a, (_note_turns)
    call wide
    ld b, 0
cut:
    or a
    sbc hl, de
    jr c, cut_last
    jr z, cut_last
    inc b
    jr cut
cut_last:
    add hl, de                      ; L = the last one, B = those before it
    ld c, e
    ld d, l
    ld a, b
    or a
    ld a, l
    ld hl, over
    jr z, cut_done
    ld hl, slide
    ld a, (_note_slides)
    rla
    ld a, c
    jr c, cut_done
    ld hl, steady
    ld a, (_note_turns)
    sub c
    ld b, a
    ld a, c
cut_done:
    ld ixl, a
    exx
    ld a, (_note + 2)
    ld (add_first + 1), a
    ld (add_second + 1), a
    ld hl, (_note)                  ; L = the first count, H = the second
    ld e, l
    ld b, l
    ld c, h
    ld a, e
    xor 0x18
    ld d, a
    and 0xF8
    ld (high + 1), a
    xor 0x18
    ld (low + 1), a
    ld l, h
    ld h, 0
    jr low

low_first:
    ld b, e
    jr high_second
low_both:
    ld c, l
    nop
    nop
    ld a, 0
    jr high_turn

; The length is over, and the note goes on as it was. Carry: the speaker is in `high`.
steady:
    ld ixl, b
    ld hl, over
    exx
    jr c, steady_high
    nop
    nop
    ld a, 0
low:
    ld a, 0                         ; the byte for the port is written here
    out (0xFE), a
    dec b
    jr z, low_first
low_second:
    dec c
    jr z, low_both
low_turn:
    dec h
    jr nz, low
    ret nz
    dec ixl
    jr nz, low
    or a
    exx
    jp (hl)

steady_high:
    jp high

high_first:
    ld b, d
    jr low_second
high_both:
    ld c, l
    nop
    nop
    ld a, 0
    jr low_turn

high:
    ld a, 0                         ; and here
    out (0xFE), a
    dec b
    jr z, high_first
high_second:
    dec c
    jr z, high_both
high_turn:
    dec h
    jr nz, high
    ret nz
    dec ixl
    jr nz, high
    scf
    exx
    jp (hl)

; The length is over, and both tones move. Carry as for steady.
slide:
    dec b
    jr z, slide_last
    ld a, c
    ld e, 0
    jr slide_on
slide_last:
    ld a, d
    ld hl, over
    nop
slide_on:
    ld ixl, a
    exx
    jr c, slide_high
    ld a, e
    jr slide_first
slide_high:
    ld a, d
    ld e, 0
slide_first:
add_first:
    add a, 0
    ld e, a
    ld b, a
    and 0xF8
    ld (low + 1), a
    xor 0x18
    ld (high + 1), a
    ld a, e
    xor 0x18
    ld d, a
    ld a, l
add_second:
    add a, 0
    ld l, a
    ld c, a
    jp low

over:
    exx
    xor a
    out (0xFE), a
    pop ix
    ret
