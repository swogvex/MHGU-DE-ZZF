#pragma once

#include <stdint.h>

// ZZF's own items (S3.1): built in only when items/items.toml lists an item for this build (tools/build_plugin.py).
// ZZF's item block (allocations.toml, D76): every ID here is ZZF's, listed in items_data.h or not.
#define ZZF_ITEM_FIRST 3000U
#define ZZF_ITEM_LAST 4095U

// items.c: grow GU's item table and its text.
uint32_t items_init(uint32_t text);  // 1: the item table and text hooks are in
uint32_t items_ready(void);  // 1 once the table holds ZZF's IDs

// items_save.c: ZZF's own save files; the bench's test key.
uint32_t items_save_init(uint32_t text);  // 1: every save hook is in (the smithy store too)
void items_save_update(void);
