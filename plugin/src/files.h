// ZZF's file IDs past the game's (files.c).
#pragma once

#include <stdint.h>

#define FILE_GU_LAST 0x106d0U  // the game's file IDs: 1..0x106d0

// Sets ZZF's first file ID; then files_add may be called (at start only), then files_hook. text = main's code address.
void files_init(uint32_t text, uint32_t base);

// The game's (path hash, type) of one of its file IDs; 0 for an ID outside the game's.
uint32_t files_gu(uint32_t id, uint32_t *hash, uint32_t *type);

// A new file ID for (path hash, type), or 0 when full.
uint32_t files_add(uint32_t hash, uint32_t type);

// Installs the lookup hook (only when files were added); 1 = in.
uint32_t files_hook(void);
