#pragma once

#include <stdint.h>

// Bench spike only (build_plugin.py --item-spike, D59): ZZF's own items.
#define ZZF_ITEM_FIRST 4000U  // the test item (bench only, never released)
#define ZZF_ITEM_LAST 4000U

// items.c: grow the item table and its text past DE's.
void items_init(uint32_t text, const char *de_version);  // a tested DE release
uint32_t items_ready(void);  // 1 once the table holds ZZF's IDs

// items_save.c: ZZF's own save files; the '.' test key.
void items_save_init(uint32_t text);
void items_save_update(void);
