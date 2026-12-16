@ The first bytes of the NRO. Offset 0 is a branch to itself (the image is never entered here), offset 4 holds the
@ MOD0 offset, and 0x10..0x80 stay zero for the NRO header that tools/elf2nro.py writes (switchbrew.org "NRO").
    .section .nro.start, "ax"
    .arm
    .global __nro_start
    .hidden __nro_start
__nro_start:
    b       .
    .word   __mod0 - __nro_start
    .space  0x78

@ MOD0: where the loader finds the dynamic section, bss and unwind table, as offsets from MOD0 itself.
    .section .nro.mod0, "a"
    .align  2
    .hidden __bss_start, __bss_end, __eh_frame_hdr_start, __eh_frame_hdr_end, _DYNAMIC
__mod0:
    .ascii  "MOD0"
    .word   _DYNAMIC - __mod0
    .word   __bss_start - __mod0
    .word   __bss_end - __mod0
    .word   __eh_frame_hdr_start - __mod0
    .word   __eh_frame_hdr_end - __mod0
    .word   0
