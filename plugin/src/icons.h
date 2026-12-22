#pragma once

#include <stdint.h>

// icons.c: ZZF's own monster icons (S3.4, assets/icons), built in with items.c.
// A UI icon index is a cell of the game's two atlases (0..195); from ICON_FIRST on it is a cell of ZZF's.
#define ICON_FIRST 196U
#define ICON_CELLS 49U      // 7 rows of 7, as the game's second atlas
#define BOARD_FIRST 200U    // a quest record's icon byte for ICON_FIRST: the game shows no icon for bytes past 186
#define ICON_BENCH 197U     // the bench's test icon

void icons_init(uint32_t text);
uint32_t icons_ready(void);  // 1: every hook is in
