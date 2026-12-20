// Forge hook bodies shared by ZZF's hooks (title.c, registry.c, items.c, items_save.c, monster_spike.c). Each reads Forge's trampoline from a
// global cell pc-relatively, so the plugin carries no data relocations.
#pragma once

// Mid-function hook body: save what the hooked code may still use, run `setup` (e.g. "mov r0, r4\n"), call `fn`,
// restore, then Forge's trampoline (the two displaced words, then the rest of the function). Keeps every register.
// fn and cell are symbol names as strings; fn must be marked used, cell must be the trampoline cell.
#define ZZF_MID_STUB(name, setup, fn, cell)  \
    __attribute__((naked)) static void name(void) { \
        __asm__ volatile("push {r0-r3, r12, lr}\n"  \
                         "vpush {d0-d7}\n" setup     \
                         "bl " fn "\n"               \
                         "vpop {d0-d7}\n"            \
                         "pop {r0-r3, r12, lr}\n"    \
                         "sub sp, sp, #4\n"          \
                         "push {r0}\n"               \
                         "ldr r0, 2f\n"              \
                         "1: add r0, pc, r0\n"       \
                         "ldr r0, [r0]\n"            \
                         "str r0, [sp, #4]\n"        \
                         "pop {r0, pc}\n"            \
                         "2: .word " cell " - (1b + 8)\n"); \
    }

// Hook that only runs the two displaced words and the rest through Forge's trampoline. Placed INSIDE a function (not
// at its entry) it puts that function in MHGU Recomp's interpreter, so words written into it later take effect (an
// entry hook does not: the bench crashed on it 2026-12-20). Place it where r12 is not live (early in the function:
// r12 is scratch at a call, AAPCS) and on two words that are not pc-relative, nor the second one a branch target.
#define ZZF_PASS_STUB(name, cell)                   \
    __attribute__((naked)) static void name(void) { \
        __asm__ volatile("ldr r12, 1f\n"            \
                         "0: add r12, pc, r12\n"    \
                         "ldr pc, [r12]\n"          \
                         "1: .word " cell " - (0b + 8)\n"); \
    }

// Hook that lets `fn` change r0..r3: fn(uint32_t *regs) gets the saved r0..r3, r12, lr (regs[0..5]), may rewrite
// them, then the code runs on through Forge's trampoline with them. At an entry, or inside a function where r12 is not
// live (it then also puts the function in the interpreter, as ZZF_PASS_STUB). fn must be marked used.
#define ZZF_REGS_STUB(name, fn, cell)               \
    __attribute__((naked)) static void name(void) { \
        __asm__ volatile("push {r0-r3, r12, lr}\n"  \
                         "vpush {d0-d7}\n"          \
                         "add r0, sp, #64\n"        \
                         "bl " fn "\n"              \
                         "vpop {d0-d7}\n"           \
                         "pop {r0-r3, r12, lr}\n"   \
                         "ldr r12, 1f\n"            \
                         "0: add r12, pc, r12\n"    \
                         "ldr pc, [r12]\n"          \
                         "1: .word " cell " - (0b + 8)\n"); \
    }

// Hook where `fn` may answer for the function: fn(uint32_t *regs) gets r0..r3, r12, lr as ZZF_REGS_STUB; when it
// returns non-zero the function returns regs[0] to its caller at once (`bx lr`: only where lr still holds the
// return address, e.g. in a leaf before anything is pushed), else the code runs on through Forge's trampoline.
// Flags are not kept: place it before the function's first compare.
#define ZZF_ANSWER_STUB(name, fn, cell)             \
    __attribute__((naked)) static void name(void) { \
        __asm__ volatile("push {r0-r3, r12, lr}\n"  \
                         "vpush {d0-d7}\n"          \
                         "add r0, sp, #64\n"        \
                         "bl " fn "\n"              \
                         "vpop {d0-d7}\n"           \
                         "cmp r0, #0\n"             \
                         "pop {r0-r3, r12, lr}\n"   \
                         "bxne lr\n"                \
                         "ldr r12, 1f\n"            \
                         "0: add r12, pc, r12\n"    \
                         "ldr pc, [r12]\n"          \
                         "1: .word " cell " - (0b + 8)\n"); \
    }
