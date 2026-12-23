// MHGU ZZF's Forge plugin. It adds only what the MHGU SDK (super-wzk/mhgu-mods) has no service for: ZZF's title picture
// (title.c). Weapons, styles and, later, monsters and quests are the SDK's and its plugins' work, from the tables
// in content/. title.c checks the game's code itself and leaves it alone when it is not MHGU 1.4.0's.
#include <stdint.h>

#include "forge_api.h"
#include "title.h"

#ifndef ZZF_VERSION
#error "ZZF_VERSION must be set by the build (tools/build_plugin.py)"
#endif

#define ZZF_NAME "MHGU ZZF"
#define FORGE_NEEDED_MAJOR 2U
#define FORGE_NEEDED_MINOR 0U

_Static_assert(sizeof ZZF_NAME <= sizeof ((ForgePluginInitParam *)0)->name, "ZZF_NAME must fit Forge's name");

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
    forge_log(FORGE_LOG_INFO, "zzf: %s on", ZZF_VERSION);
    title_init(text);
}
