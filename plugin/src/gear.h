#pragma once

#include <stdint.h>

#include "items.h"

// gear.c: ZZF's own weapons (S3.2a), built in with items.c.

void gear_init(uint32_t text);
// items.c's text hook, for every rGUIMessage load: the weapon names (es: 1 for a Spanish file)
void gear_text(uint8_t *msg, GuiAlloc alloc, uint32_t es);
// Which of ZZF's kinds the game's tables hold (GEAR_WEAPONS, GEAR_ARMOUR): with any, ZZF's gear is split out of every
// save; only pieces of a kind in go back into the game (gear_kinds)
uint32_t gear_ready(void);
