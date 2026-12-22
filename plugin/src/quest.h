#pragma once

#include <stdint.h>

#include "quests_data.h"

// quest.c: ZZF's own quests (S3.3, quests/quests.toml), built in with items.c.

// ZZF's quests follow GU's in the quest list, from this index (S3.3b): a quest's cleared, seen and failed bits are
// its list index in GU's save maps, so ZZF keeps them in its own file (gear_save.c) by quest ID.
#define GU_QUESTS 1509U  // GU 1.4.0's quest_group entries ([V] bench log); quest.c appends only to a list of this size

void quest_init(uint32_t text);
// items.c's text hook, for every rGUIMessage load: ZZF's quest texts (es: 1 for a Spanish file)
void quest_text(uint8_t *msg, uint32_t es);
// 1 when ZZF's quest is cleared in the character being played, in a quest too (the game's own lookup is not there)
uint32_t quest_done(uint32_t id);
