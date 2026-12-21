#pragma once

#include <stdint.h>

// gear.c: ZZF's own weapons (S3.2a), built in with items.c.
typedef const char **(*GearAlloc)(void *msg, uint32_t size);  // an rGUIMessage's allocator (its vtable slot 16)

void gear_init(uint32_t text);
// items.c's text hook, for every rGUIMessage load: the weapon names (es: 1 for a Spanish file)
void gear_text(uint8_t *msg, GearAlloc alloc, uint32_t es);
// 1 once the game's weapon tables hold ZZF's weapons: only then may ZZF's gear go into or out of a save
uint32_t gear_ready(void);
