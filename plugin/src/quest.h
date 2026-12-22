#pragma once

#include <stdint.h>

// quest.c: ZZF's own quests (S3.3), bench spike only for now.
#define ZZF_TEST_QUEST 199U     // ZZF's bench test quest, village 1-star board (allocations.toml, owner 2026-12-22)
#define ZZF_TEST_TEMPLATE 106U  // a GU village 1-star quest (a small-monster hunt) whose files ZZF's test quest reads

// ZZF's quests follow GU's in the quest list, from this index (S3.3b): a quest's cleared, seen and failed bits are
// its list index in GU's save maps, so ZZF keeps them in its own file (gear_save.c) by quest ID.
#define GU_QUESTS 1509U  // GU 1.4.0's quest_group entries ([V] bench log); quest.c appends only to a list of this size
#ifdef ZZF_ITEM_SPIKE
#define ZZF_QUEST_N 1U
#define ZZF_QUEST_IDS {ZZF_TEST_QUEST}  // list index GU_QUESTS + position
#else
#define ZZF_QUEST_N 0U  // the release carries no quest yet
#endif

void quest_init(uint32_t text);
