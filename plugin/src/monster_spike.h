// Bench only (never in a release): the test monster of S1.4 step B (monster_spike.c).
#pragma once

#include <stdint.h>

#define SPIKE_ID 0x59U         // em089: no GU monster uses em number 89 (read in GU's registry table)
#define SPIKE_EM 89U
#define SPIKE_DONOR_ID 0x1eU   // Bulldrome (em030), registry index 26 (DE tools/gulib/monster-index.csv)
#define SPIKE_DONOR_EM 30U
#define SPIKE_DONOR_INDEX 26U
#define SPIKE_FILE_BASE 0x30000U  // bench-only test file IDs (as item 4000): clear of GU's and Magnet Spike's 0x1f000

// The donor's ID becomes the test monster's (the upper 16 bits kept).
uint32_t monster_spike_swap(uint32_t id);

// Logs a swap (from != to) where it happened; at most a few dozen lines per run.
void monster_spike_note(const char *what, uint32_t from, uint32_t to, uint32_t lr);

// Only after registry_init put the test monster in (it returned 1); text = main's code address.
void monster_spike_init(uint32_t text);
