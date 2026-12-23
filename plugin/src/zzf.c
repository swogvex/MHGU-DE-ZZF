// MHGU ZZF's Forge plugin. ZZF stands alone (no Definitive Edition, D74): it turns on over MHGU 1.4.0 as MHGU Recomp
// runs it, and stays off when Definitive Edition (or another mod that adds monsters) is installed, since both would
// take the same new monster slots. Content is added only when ZZF is on: today, ZZF's text for Magnet Spike + Tonfa
// (ms_text.c), ZZF's title picture (title.c), ZZF's copies of the monster registry's tables (registry.c, still
// with the game's monsters only) and, once items/items.toml lists one, ZZF's own items (items.c, items_save.c).
//
// How DE is told apart: DE's patch raises the monster registry's search bound in GU's id -> index lookup
// (`cmp rN, #137` at 0x50b94; DE notes/registry.md) to its own count, before plugins start. ZZF reads the number
// in that compare: 137 = the game's own monsters only.
#include <stdint.h>

#include "forge_api.h"
#include "ms_text.h"
#include "registry.h"
#include "title.h"
#ifdef ZZF_ITEMS
#include "gear.h"
#include "icons.h"
#include "notes.h"
#include "quest.h"
#include "items.h"
#endif
#ifdef ZZF_MONSTER_SPIKE
#include "monster_spike.h"
#endif

#ifndef ZZF_VERSION
#error "ZZF_VERSION must be set by the build (tools/build_plugin.py)"
#endif

#define ZZF_NAME "MHGU ZZF"
#define FORGE_NEEDED_MAJOR 2U
#define FORGE_NEEDED_MINOR 0U
#define REG_BOUND_SITE 0x50b94U  // GU's id -> index search bound: `cmp r3, #137` (DE notes/registry.md)
#define GU_MONSTERS 137U          // the game's own registry entries
#define CMP_IMM_MASK 0xfff0f000U  // condition, opcode and S bit of an ARM data-processing immediate, Rd field
#define CMP_IMM 0xe3500000U       // `cmp rN, #imm` with condition always
#define NOT_CMP 0xffffffffU

_Static_assert(sizeof ZZF_NAME <= sizeof ((ForgePluginInitParam *)0)->name, "ZZF_NAME must fit Forge's name");

static uint32_t read_word(uint32_t text, uint32_t offset) {
    return *(const volatile uint32_t *)(uintptr_t)(text + offset);
}

// The immediate of `cmp rN, #imm` (condition always), or NOT_CMP for any other instruction (a hook, say).
static uint32_t cmp_imm(uint32_t word) {
    if ((word & CMP_IMM_MASK) != CMP_IMM) {
        return NOT_CMP;
    }
    const uint32_t imm8 = word & 0xffU;
    const uint32_t rot = ((word >> 8U) & 0xfU) * 2U;
    return rot == 0U ? imm8 : (imm8 >> rot) | (imm8 << (32U - rot));
}

void forge_onLoad(ForgePluginInitParam *param) {
    param->major = FORGE_NEEDED_MAJOR;
    param->minor = FORGE_NEEDED_MINOR;
    param->patch = 0;
    static const char name[] = ZZF_NAME;
    for (uint32_t i = 0; i < sizeof name; i++) {
        param->name[i] = name[i];
    }
}

void forge_onInit(void) {
    const uint32_t text = forge_mem_getMainTextAddr();
    if (text == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: %s off: Forge gave no address for the game's code", ZZF_VERSION);
        return;
    }
    const uint32_t monsters = cmp_imm(read_word(text, REG_BOUND_SITE));
    if (monsters == GU_MONSTERS) {
        forge_log(FORGE_LOG_INFO, "zzf: %s on, stand-alone (no Definitive Edition)", ZZF_VERSION);
        ms_text_init(text);
        title_init(text);
#ifdef ZZF_MONSTER_SPIKE
        if (registry_init(text) != 0U) {
            monster_spike_init(text);
        }
#else
        (void)registry_init(text);
#endif
#ifdef ZZF_ITEMS
        const uint32_t items = items_init(text);
        // ZZF's gear needs its items (materials), the text hook (names) and the smithy store (marks past GU's arrays)
        // and its quests their marks out of GU's save and the text hook
        if (items_save_init(text) != 0U && items != 0U) {
            gear_init(text);
            icons_init(text);
            quest_init(text);
            notes_init(text);  // its pages open by ZZF's quests
        }
#endif
    } else if (monsters == NOT_CMP) {
        forge_log(FORGE_LOG_WARN,
                  "zzf: %s off: the game's monster lookup at main+%x is not what ZZF expects "
                  "(the game is not MHGU 1.4.0, or another mod changed it)",
                  ZZF_VERSION, (unsigned)REG_BOUND_SITE);
    } else {
        forge_log(FORGE_LOG_WARN,
                  "zzf: %s off: Definitive Edition or another monster mod is installed (%u monster slots, not %u). "
                  "ZZF does not run beside it: remove it (see INSTALL.md)",
                  ZZF_VERSION, (unsigned)monsters, (unsigned)GU_MONSTERS);
    }
}

#ifdef ZZF_ITEM_SPIKE
// Forge calls it after every game update (its plugin.cpp): the bench's '.' test key.
ZZF_EXPORT void forge_onUpdate(float delta) {
    (void)delta;
    items_save_update();
}
#endif
