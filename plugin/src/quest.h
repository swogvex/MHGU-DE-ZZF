#pragma once

#include <stdint.h>

// quest.c: ZZF's own quests (S3.3), bench spike only for now.
#define ZZF_TEST_QUEST 199U     // ZZF's bench test quest, village 1-star board (allocations.toml, owner 2026-12-22)
#define ZZF_TEST_TEMPLATE 106U  // a GU village 1-star quest (a small-monster hunt) whose files ZZF's test quest reads

void quest_init(uint32_t text);
