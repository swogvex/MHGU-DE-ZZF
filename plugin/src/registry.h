// ZZF's monster registry: the game's per-monster tables read from ZZF's copies (registry.c).
#pragma once

#include <stdint.h>

// After ZZF's start check passed (it reads the bound this file leaves alone); text = main's code address.
void registry_init(uint32_t text);
