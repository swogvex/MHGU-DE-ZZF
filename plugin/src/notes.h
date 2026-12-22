#pragma once

#include <stdint.h>

#include "items.h"

// notes.c: ZZF's own Hunter's Notes pages (S3.4, notes/notes.toml), built in with items.c.
void notes_init(uint32_t text);
// items.c's text hook, for every rGUIMessage load: the pages' names and descriptions (es: 1 for a Spanish file)
void notes_text(uint8_t *msg, GuiAlloc alloc, uint32_t es);
