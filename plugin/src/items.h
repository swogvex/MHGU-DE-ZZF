#pragma once

#include <stdint.h>

// Bench spike (build_plugin.py --item-spike only): grow the item table past DE's (items.c).
void items_init(uint32_t text);
