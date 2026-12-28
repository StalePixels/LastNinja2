; The loops of a blit. Their numbers are in b_src, b_dst, b_w, b_h, b_skip and b_step,
; and view.h says what each is for. All change AF, BC, DE, HL and AF'.
;
; In C, blit_copy is:
;   do {
;       for (n = b_w; n; --n, ++src, ++dst)
;           if (*src != CLEAR) *dst = *src;
;       src += b_skip; dst += b_step;
;   } while (--b_h);
; The others have another line in the middle, which stands before each one.

SECTION BANK_17

PUBLIC _b_src, _b_dst, _b_w, _b_h, _b_skip, _b_step, _b_value, _b_from, _b_to
PUBLIC _blit_copy, _blit_back, _blit_slow, _blit_slow_back
PUBLIC _blit_depth, _blit_depth_back, _blit_hide, _blit_fill, _blit_clear, _blit_eighth, _send_tile

defc CLEAR = 227
defc SHADOW = 95

_b_src:   defw 0
_b_dst:   defw 0
_b_w:     defw 0
_b_skip:  defw 0
_b_step:  defw 0
_b_h:     defb 0
_b_value: defb 0
_b_from:  defb 0
_b_to:    defb 0

_blit_copy:
    call start
copy_row:
    ex af, af'
    ld a, CLEAR
    ld bc, (_b_w)
    ldirx
    call next
    jr nz, copy_row
    ret

_blit_back:
    call start
back_row:
    ex af, af'
    ld a, CLEAR
    ld bc, (_b_w)
    lddrx
    call next
    jr nz, back_row
    ret

; HL, DE and the rows in A
start:
    ld hl, (_b_src)
    ld de, (_b_dst)
    ld a, (_b_h)
    ret

; to the next row. Z: that was the last
next:
    ld bc, (_b_skip)
    add hl, bc
    ex de, hl
    ld bc, (_b_step)
    add hl, bc
    ex de, hl
    ex af, af'
    dec a
    ret

; if (v == SHADOW || (v is in the ramp b_from && b_to == 0)) *dst -= min(*dst & 7, 2);
; else if (v is in the ramp b_from) *dst = v - b_from + b_to; else *dst = v;
MACRO SLOW advance
    LOCAL row, dot, skip, plain, shade, less
    call start
row:
    ex af, af'
    ld a, (_b_w)
    ld b, a
    ld a, (_b_from)
    ld c, a
dot:
    ld a, (hl)
    cp CLEAR
    jr z, skip
    cp SHADOW
    jr z, shade
    sub c
    cp 8
    jr nc, plain
    push hl
    ld hl, _b_to
    bit 0, (hl)
    jr nz, less
    add a, (hl)
    pop hl
    ld (de), a
    jr skip
less:
    pop hl
shade:
    ld a, (de)
    and 7
    cp 2
    jr c, ASMPC + 4
    ld a, 2
    push bc
    ld c, a
    ld a, (de)
    sub c
    pop bc
    ld (de), a
    jr skip
plain:
    add a, c
    ld (de), a
skip:
    advance hl
    inc de
    djnz dot
    call next
    jr nz, row
    ret
ENDM

_blit_slow:
    SLOW inc
_blit_slow_back:
    SLOW dec

; if (*src != CLEAR && *src != SHADOW) *dst = b_value;
MACRO DEPTH advance
    LOCAL row, dot, skip
    call start
row:
    ex af, af'
    ld a, (_b_w)
    ld b, a
    ld a, (_b_value)
    ld c, a
dot:
    ld a, (hl)
    cp CLEAR
    jr z, skip
    cp SHADOW
    jr z, skip
    ld a, c
    ld (de), a
skip:
    advance hl
    inc de
    djnz dot
    call next
    jr nz, row
    ret
ENDM

_blit_depth:
    DEPTH inc
_blit_depth_back:
    DEPTH dec

MACRO HIDE
    LOCAL seen
    ld a, (hl)
    inc hl
    cp c
    jr c, seen
    ld a, CLEAR
    ld (de), a
seen:
    inc de
ENDM

; if (*src >= b_value) *dst = CLEAR; 8 pixels at a time: b_w is a multiple of 8, or the
; rest is done one by one
_blit_hide:
    call start
hide_row:
    ex af, af'
    ld a, (_b_value)
    ld c, a
    ld a, (_b_w)
    and 7
    jr z, hide_eights
    ld b, a
hide_dot:
    ld a, (hl)
    inc hl
    cp c
    jr c, hide_not
    ld a, CLEAR
    ld (de), a
hide_not:
    inc de
    djnz hide_dot
hide_eights:
    ld a, (_b_w)
    rrca
    rrca
    rrca
    and 31
    jr z, hide_next
    ld b, a
hide_eight:
REPT 8
    HIDE
ENDR
    djnz hide_eight
hide_next:
    call next
    jr nz, hide_row
    ret

; for (y = b_h; y; --y, dst += 128) memset(dst - b_w, CLEAR, b_w); with the stack
; pointer, so without interrupts. b_w is a multiple of 16.
_blit_clear:
    di
    ld (clear_sp + 1), sp
    ld hl, (_b_dst)
    ld de, CLEAR * 257
    ld a, (_b_h)
    ld c, a
    ld a, (_b_w)
    rrca
    rrca
    rrca
    rrca
    ld b, a
clear_row:
    ld sp, hl
    ld a, b
clear_16:
REPT 8
    push de
ENDR
    dec a
    jr nz, clear_16
    add hl, 128
    dec c
    jr nz, clear_row
clear_sp:
    ld sp, 0
    ei
    ret

; *dst = b_value; the source is not used
_blit_fill:
    ld de, (_b_dst)
    ld a, (_b_h)
fill_row:
    ex af, af'
    ld h, d
    ld l, e
    ld a, (_b_value)
    ld (hl), a
    inc de
    ld bc, (_b_w)
    dec bc
    ldir
    ld hl, (_b_step)
    add hl, de
    ex de, hl
    ex af, af'
    dec a
    jr nz, fill_row
    ret

; for (n = 24; n; --n, src += 8) src[0x2000] = *src;
_blit_eighth:
    ld hl, (_b_src)
    ld d, h
    ld e, l
    set 5, d
    ld b, 24
eighth_dot:
    ld a, (hl)
    ld (de), a
    add hl, 8
    add de, 8
    djnz eighth_dot
    ret

; for (y = 16; y; --y, src += 128 - 16) for (x = 16; x; --x) port 0x5B = *src++;
_send_tile:
    ld hl, (_b_src)
    ld a, 16
    ld de, 128 - 16
tile_row:
    ld bc, 0x005B
REPT 16
    outinb
ENDR
    add hl, de
    dec a
    jr nz, tile_row
    ret
