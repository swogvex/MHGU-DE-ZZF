// ZZF's monster registry: the game's per-monster tables read from ZZF's copies (registry.c).
#pragma once

#include <stdint.h>

#define REG_GU_N 137U  // the game's registry entries

// After ZZF's start check passed (it reads the bound this file leaves alone); text = main's code address.
// Returns 1 when every hook is in (ZZF's own monsters may then be turned on), else 0.
uint32_t registry_init(uint32_t text);

#ifdef ZZF_ITEMS
void registry_set_icon(uint32_t id, uint32_t icon);  // a monster's UI icon index (icons.h for ZZF's)
#endif

#ifdef ZZF_MONSTER_SPIKE
#define REG_MANIFEST_IDS 51U  // file IDs per monster manifest (0xCC bytes)
// bench: a monster's file manifest, and a new one for it (set before the monster is ever used)
const uint32_t *registry_manifest(uint32_t index);
void registry_set_manifest(uint32_t index, const uint32_t *manifest);
// bench: turn on the test monster's entry, only once its guards are hooked
void registry_enable_spike(void);
#endif
