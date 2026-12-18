// ZZF's own items, part 3 (bench spike, D59/D65; built only with build_plugin.py --item-spike, never released):
// ZZF's item stacks never reach GU's save or DE's files. They live in ZZF's own pair of files per character slot,
// savedata:\zzf_<slot>a.bin / zzf_<slot>b.bin, and are taken out of the live Item Box around every save of the live
// character and put back after it and after a load (docs/ai/design-items.md section 4).
//
// Hooks (GU 1.4.0 function entries, all callers pass 2-3 register arguments; none is a DE site):
//   0x3e0980(scene, slot), 0x3e11a8(scene, slot)  the live character's packers: GU's pack 0x3e0ea4 and DE's snapshot
//                                                 of box slots 2300.. both run inside them (neither calls the other),
//                                                 so ZZF's stacks are out of the box before either sees it
//   0x3e0d58(scene, slot), 0x3e21b8(scene)        the live character's loads (the second, the load scene's step,
//                                                 parses slot [scene+0x40] inline): after one that loaded a
//                                                 character, ZZF's stacks of that slot go back in
//   0x51dbb4                                      every character load (also the title's): the box changes owner
//   0x3e798c                                      new save data: every file kept untouched for the session
//   0x8778cc / 0x877c20, mount 0x878da0           save read / write: ZZF's files read / written while mounted,
//                                                 through GU's own nn::fs entries (as DE's savefile.c)
// Files: 16-byte header {"ZZF1", u16 version 1, u8 slot, u8 count, u32 sequence, u32 0}, 64 records {u16 box slot,
// u16 ID, u16 count, u16 0}, CRC-32 of the 528 bytes before it. Two files per slot, written in turn: a write cut short
// leaves the other one whole; the read takes the valid file with the higher sequence and the next write goes over the
// other one. A slot with files but none valid, or a newer version, is never written this session.
#include <stdbool.h>

#include "forge_api.h"
#include "items.h"

#define SLOTS 3U
#define MAX_STACKS 64U
#define FILE_HEADER 16U
#define FILE_RECORD 8U
#define FILE_BODY (FILE_HEADER + (MAX_STACKS * FILE_RECORD))
#define FILE_SIZE (FILE_BODY + 4U)
#define FILE_MAGIC 0x3146465aU  // "ZZF1"
#define FILE_VERSION 1U

#define BOX_GLOBAL 0x1858438U  // [main+0x1858438] = sItemBox (DE notes/item-box.md)
#define BOX_ENTRIES 0x1aU      // {u16 id, s16 count} per slot
#define BOX_SLOTS 0x198f04U    // the character's slot count (DE: up to 4600)
#define BOX_ADD 0x1990dcU      // (box, id, n, &slot): 0 new slot, 1 stacked
#define STACK_MAX 999U  // read limit: the per-ID total (DE notes/item-box.md); a box stack is 99, but the file
                         // never rejects what the writer could have written

#define FS_OPEN 0x13f04b4U  // nn::fs entries in GU's import table (DE savefile.c)
#define FS_CREATE 0x13f04a8U
#define FS_SIZE 0x13f043cU
#define FS_READ 0x13f0448U
#define FS_WRITE 0x13f0454U
#define FS_FLUSH 0x13f0460U
#define FS_CLOSE 0x13f046cU
#define FS_DELETE 0x13f0424U
#define FS_COMMIT 0x13f0db4U
#define FS_READ_MODE 1
#define FS_WRITE_MODE 2
#define FS_NOT_FOUND 0x202U  // [S] nn::fs ResultPathNotFound (module 2, description 1): the bench log settles it

#define KEY_TEST 55  // Forge input.h ForgeKey_Period: the '.' key (same place on US and Spanish keyboards)
#define BUTTON_STICK_L 4  // ForgeButton_StickL / StickR: both sticks pressed in (L3 + R3) on a controller
#define BUTTON_STICK_R 5
#define SCENE_SLOT 0x40U  // the load scene's slot index (read there before its parse)

typedef struct {
    void *h;
} FsFile;
typedef uint32_t (*FsOpen)(FsFile *out, const char *path, int mode);
typedef uint32_t (*FsCreate)(const char *path, int64_t size);
typedef uint32_t (*FsSize)(int64_t *out, FsFile f);
typedef uint32_t (*FsRead)(uint32_t *out, FsFile f, int64_t offset, void *buf, uint32_t size);
typedef uint32_t (*FsWrite)(FsFile f, int64_t offset, const void *buf, uint32_t size, const int *option);
typedef uint32_t (*FsFlush)(FsFile f);
typedef void (*FsClose)(FsFile f);
typedef uint32_t (*FsCommit)(const char *mount);
typedef uint32_t (*FsDelete)(const char *path);
typedef uint64_t (*Fn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint32_t (*SlotsFn)(void);
typedef uint32_t (*AddFn)(void *box, uint32_t id, uint32_t n, uint32_t *slot);

typedef struct {
    uint16_t slot;
    uint16_t id;
    uint16_t count;
    uint16_t pad;
} Stack;

typedef struct {
    Stack stacks[MAX_STACKS];  // every ZZF stack the slot's character owns
    uint32_t n;
    Stack over[MAX_STACKS];  // the part of stacks[] with no room in the box now (still owned, still saved)
    uint32_t over_n;
    uint32_t seq;
    uint32_t next_file;  // 0 = a, 1 = b: the file the next write takes
    uint32_t gen;        // odd while a pack changes stacks[] (the save thread then waits)
    uint32_t dirty;      // to be written at the next save write
    uint8_t keep;        // files that cannot be read: never overwrite them this session
} SlotItems;

static uint32_t s_text;
static uint32_t s_ready;  // every hook in place
static SlotItems s_slot[SLOTS];
static int s_owner = -1;  // the slot whose character the live box is (with its ZZF stacks back), -1 none
static uint32_t s_live_load;
static uint32_t s_char_loaded;  // a character load ran inside the live load
static uint32_t s_update_seen;
static uint32_t s_key_was_down;  // the test key's state at the last update: one add per press
static volatile uint32_t s_reading;
static volatile uint32_t s_writing;
static uint8_t s_buf[FILE_SIZE];

static Fn s_pack_live;
static Fn s_pack_flag;
static Fn s_load_live;
static Fn s_load_step;
static Fn s_char_load;
static Fn s_new_data;
static Fn s_read;
static Fn s_write;
static Fn s_mount;

static void *main_at(uint32_t offset) {
    return (void *)(uintptr_t)(s_text + offset);
}

static uint8_t *box(void) {
    return *(uint8_t **)main_at(BOX_GLOBAL);
}

static uint16_t *entry(uint8_t *b, uint32_t slot) {
    return (uint16_t *)(b + BOX_ENTRIES + (4U * slot));
}

static uint32_t is_zzf(uint32_t id) {
    return id >= ZZF_ITEM_FIRST && id <= ZZF_ITEM_LAST ? 1U : 0U;
}

static uint32_t crc32(const uint8_t *p, uint32_t n) {
    uint32_t c = 0xffffffffU;
    for (uint32_t i = 0U; i < n; i++) {
        c ^= p[i];
        for (uint32_t k = 0U; k < 8U; k++) {
            c = (c >> 1U) ^ (0xedb88320U & (0U - (c & 1U)));
        }
    }
    return ~c;
}

static void put16(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
}

static void put32(uint8_t *p, uint32_t v) {
    put16(p, v);
    put16(p + 2, v >> 16U);
}

static uint32_t get16(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U);
}

static uint32_t get32(const uint8_t *p) {
    return get16(p) | (get16(p + 2) << 16U);
}

static void copy_stacks(Stack *to, const Stack *from, uint32_t n) {  // no memcpy in a freestanding plugin
    for (uint32_t i = 0U; i < n; i++) {
        to[i] = from[i];
    }
}

// "savedata:\zzf_1a.bin": slot 0..2, file 0 (a) or 1 (b)
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void path_of(char *out, uint32_t slot, uint32_t file) {
    static const char head[] = "savedata:\\zzf_";
    uint32_t i = 0U;
    for (; head[i] != '\0'; i++) {
        out[i] = head[i];
    }
    out[i++] = (char)('1' + slot);
    out[i++] = (char)('a' + file);
    out[i++] = '.';
    out[i++] = 'b';
    out[i++] = 'i';
    out[i++] = 'n';
    out[i] = '\0';
}

// ---- the live box ----

// Takes up to `limit` ZZF stacks out of the live box. More can only come through a container ZZF does not strip
// (shortcut: the pouch, U35 part 3; the test key refuses more): they stay in the box, with a WARN.
static uint32_t take_out(Stack *out, uint32_t limit) {
    uint8_t *b = box();
    uint32_t n = 0U;
    if (b == 0) {
        return 0U;
    }
    const uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    uint32_t left = 0U;
    for (uint32_t s = 0U; s < slots; s++) {
        uint16_t *e = entry(b, s);
        if (is_zzf(e[0]) == 0U || e[1] == 0U) {
            continue;
        }
        if (n == limit) {
            left++;
            continue;
        }
        out[n++] = (Stack){(uint16_t)s, e[0], e[1], 0U};
        e[0] = 0U;
        e[1] = 0U;
    }
    if (left != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) over the limit stay in the box (not in ZZF's file)",
                  (unsigned)left);
    }
    return n;
}

// Puts stacks into the live box: their own slot when empty, else the first empty one. The ones with no room go to
// left[] (never dropped); returns how many.
static uint32_t put_in(const Stack *st, uint32_t n, Stack *left) {
    uint8_t *b = box();
    uint32_t n_left = 0U;
    const uint32_t slots = b != 0 ? ((SlotsFn)main_at(BOX_SLOTS))() : 0U;
    for (uint32_t i = 0U; i < n; i++) {
        uint32_t s = st[i].slot;
        if (s >= slots || entry(b, s)[0] != 0U) {
            for (s = 0U; s < slots && entry(b, s)[0] != 0U; s++) {
            }
        }
        if (s >= slots) {
            left[n_left++] = st[i];
            continue;
        }
        entry(b, s)[0] = st[i].id;
        entry(b, s)[1] = st[i].count;
    }
    return n_left;
}

// ---- the files ----

enum { FILE_NONE, FILE_OK, FILE_BAD, FILE_NEWER };

static uint32_t read_file(uint32_t slot, uint32_t file, SlotItems *out) {
    char path[32];
    path_of(path, slot, file);
    FsFile f;
    uint32_t r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_READ_MODE);
    if (r == FS_NOT_FOUND) {
        return FILE_NONE;
    }
    if (r != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %s: open failed (%08x)", path, (unsigned)r);
        return FILE_BAD;
    }
    int64_t size = 0;
    uint32_t got = 0U;
    r = ((FsSize)main_at(FS_SIZE))(&size, f);
    if (r == 0U && size >= (int64_t)FILE_HEADER) {  // the header first: a newer version may have another size
        r = ((FsRead)main_at(FS_READ))(&got, f, 0, s_buf, size < (int64_t)FILE_SIZE ? (uint32_t)size : FILE_SIZE);
    }
    ((FsClose)main_at(FS_CLOSE))(f);
    if (r != 0U || size < (int64_t)FILE_HEADER || got < FILE_HEADER || get32(s_buf) != FILE_MAGIC) {
        return FILE_BAD;
    }
    if (get16(s_buf + 4) > FILE_VERSION) {
        return FILE_NEWER;
    }
    if (size != (int64_t)FILE_SIZE || got != FILE_SIZE) {
        return FILE_BAD;
    }
    const uint32_t n = s_buf[7];
    if (get16(s_buf + 4) != FILE_VERSION || s_buf[6] != slot || n > MAX_STACKS ||
        get32(s_buf + FILE_BODY) != crc32(s_buf, FILE_BODY)) {
        return FILE_BAD;
    }
    for (uint32_t i = 0U; i < n; i++) {
        const uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        const Stack st = {(uint16_t)get16(p), (uint16_t)get16(p + 2), (uint16_t)get16(p + 4), 0U};
        if (is_zzf(st.id) == 0U || st.count == 0U || st.count > STACK_MAX) {
            return FILE_BAD;
        }
        out->stacks[i] = st;
    }
    out->n = n;
    out->seq = get32(s_buf + 8);
    return FILE_OK;
}

static void read_slot(uint32_t slot) {
    SlotItems *si = &s_slot[slot];
    if (si->dirty != 0U || si->keep != 0U) {
        return;  // newer in memory, or blocked
    }
    static SlotItems a;
    static SlotItems b;
    const uint32_t ra = read_file(slot, 0U, &a);
    const uint32_t rb = read_file(slot, 1U, &b);
    const SlotItems *best = 0;
    if (ra == FILE_OK && (rb != FILE_OK || a.seq >= b.seq)) {
        best = &a;
    } else if (rb == FILE_OK) {
        best = &b;
    }
    const uint32_t newer = ra == FILE_NEWER || rb == FILE_NEWER ? 1U : 0U;
    if (newer != 0U || (best == 0 && (ra == FILE_BAD || rb == FILE_BAD))) {
        si->keep = 1U;  // a newer ZZF's file, or no valid copy left: never overwritten this session
        si->n = 0U;
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ZZF files %s: kept as they are, never overwritten", slot + 1U,
                  newer != 0U ? "from a newer ZZF" : "damaged");
        return;
    }
    if (best == 0) {
        si->n = 0U;  // no files yet
        si->seq = 0U;
        si->next_file = 0U;
        return;
    }
    copy_stacks(si->stacks, best->stacks, best->n);
    si->n = best->n;
    si->seq = best->seq;
    si->next_file = best == &a ? 1U : 0U;  // the other file: a cut-short or damaged one is written over
    forge_log(FORGE_LOG_INFO, "zzf: items: slot %u: %u ZZF stack(s) read (sequence %u%s)", slot + 1U,
              (unsigned)si->n, (unsigned)si->seq, ra == FILE_BAD || rb == FILE_BAD ? ", the other file damaged" : "");
}

// Builds the file image from the slot's list. 0 if a pack changed the list meanwhile (the caller tries again), else
// the list's generation + 2.
static uint32_t snapshot(SlotItems *si, uint32_t slot) {
    const uint32_t gen = __atomic_load_n(&si->gen, __ATOMIC_ACQUIRE);
    if ((gen & 1U) != 0U) {
        return 0U;
    }
    for (uint32_t i = 0U; i < FILE_SIZE; i++) {
        s_buf[i] = 0U;
    }
    const uint32_t n = si->n <= MAX_STACKS ? si->n : MAX_STACKS;
    put32(s_buf, FILE_MAGIC);
    put16(s_buf + 4, FILE_VERSION);
    s_buf[6] = (uint8_t)slot;
    s_buf[7] = (uint8_t)n;
    put32(s_buf + 8, si->seq + 1U);
    for (uint32_t i = 0U; i < n; i++) {
        uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        put16(p, si->stacks[i].slot);
        put16(p + 2, si->stacks[i].id);
        put16(p + 4, si->stacks[i].count);
    }
    put32(s_buf + FILE_BODY, crc32(s_buf, FILE_BODY));
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    return __atomic_load_n(&si->gen, __ATOMIC_RELAXED) == gen ? gen + 2U : 0U;
}

static uint32_t write_slot(uint32_t slot) {
    SlotItems *si = &s_slot[slot];
    uint32_t gen = 0U;
    for (uint32_t tries = 0U; gen == 0U && tries < 1000U; tries++) {
        gen = snapshot(si, slot);
    }
    if (gen == 0U) {
        return 1U;  // a pack kept the list busy: the next save writes it
    }
    gen -= 2U;
    char path[32];
    path_of(path, slot, si->next_file);
    FsFile f;
    const int opt = 0;
    uint32_t r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_WRITE_MODE);
    if (r == 0U) {
        int64_t size = 0;
        if (((FsSize)main_at(FS_SIZE))(&size, f) != 0U || size != (int64_t)FILE_SIZE) {
            ((FsClose)main_at(FS_CLOSE))(f);  // a file of another size: made again at the right size
            r = ((FsDelete)main_at(FS_DELETE))(path);
            if (r != 0U) {
                return r;
            }
            r = 1U;
        }
    }
    if (r != 0U) {
        r = ((FsCreate)main_at(FS_CREATE))(path, FILE_SIZE);
        if (r == 0U) {
            r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_WRITE_MODE);
        }
        if (r != 0U) {
            return r;
        }
    }
    r = ((FsWrite)main_at(FS_WRITE))(f, 0, s_buf, FILE_SIZE, &opt);
    if (r == 0U) {
        r = ((FsFlush)main_at(FS_FLUSH))(f);
    }
    ((FsClose)main_at(FS_CLOSE))(f);
    if (r == 0U) {
        si->seq++;
        si->next_file ^= 1U;
        if (__atomic_load_n(&si->gen, __ATOMIC_ACQUIRE) == gen) {
            si->dirty = 0U;  // no pack since the image: nothing newer to write
        }
    }
    return r;
}

// ---- hooks ----

static uint64_t pack(Fn original, uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    Stack aside[MAX_STACKS];
    const uint32_t mine = slot < SLOTS && s_owner == (int)slot ? 1U : 0U;
    const uint32_t n = take_out(aside, mine != 0U ? MAX_STACKS - s_slot[slot].over_n : MAX_STACKS);
    if (mine != 0U) {
        SlotItems *si = &s_slot[slot];
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_ACQ_REL);  // odd: the save thread waits
        copy_stacks(si->stacks, aside, n);
        copy_stacks(si->stacks + n, si->over, si->over_n);  // take_out kept n + over_n <= MAX_STACKS
        si->n = n + si->over_n;
        si->dirty = 1U;
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_RELEASE);
    } else if (n != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u packed while the box is slot %d's: its ZZF stacks not saved",
                  slot + 1U, s_owner + 1);
    }
    const uint64_t r = original(scene, slot, c, d);
    Stack left[MAX_STACKS];
    const uint32_t n_left = put_in(aside, n, left);
    if (n_left != 0U && mine != 0U) {
        SlotItems *si = &s_slot[slot];
        copy_stacks(si->over + si->over_n, left, n_left);  // already in stacks[]: saved, back in at the next load
        si->over_n += n_left;
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) found no room back in the box (still saved)",
                  (unsigned)n_left);
    } else if (n_left != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) found no room back in the box: lost", (unsigned)n_left);
    }
    return r;
}

static uint64_t pack_live(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return pack(s_pack_live, a, b, c, d);
}

static uint64_t pack_flag(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return pack(s_pack_flag, a, b, c, d);
}

static uint64_t char_load(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_char_load(a, b, c, d);
    if (s_live_load != 0U) {
        s_char_loaded = 1U;
    } else {
        s_owner = -1;  // a load ZZF does not follow (the title's): the box is nobody's ZZF knows
    }
    return r;
}

// After a live load that loaded a character: that slot's stacks go back in the box.
static void loaded(uint32_t slot) {
    // Only a box with its ZZF stacks back may be saved as the slot's list: never without every hook or the table.
    if (slot >= SLOTS || s_ready == 0U || items_ready() == 0U || s_slot[slot].keep != 0U || box() == 0) {
        s_owner = -1;
        if (slot < SLOTS) {
            forge_log(FORGE_LOG_WARN, "zzf: items: slot %u loaded without ZZF items (their files stay untouched)",
                      slot + 1U);
        }
        return;
    }
    SlotItems *si = &s_slot[slot];
    Stack found[MAX_STACKS];
    const uint32_t stale = take_out(found, MAX_STACKS);  // the list is the truth: never the same stack twice
    if (stale != 0U) {
        for (uint32_t i = 0U; i < stale; i++) {
            forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ID %u x%u already in box slot %u: the file's list wins",
                      slot + 1U, (unsigned)found[i].id, (unsigned)found[i].count, (unsigned)found[i].slot);
        }
    }
    si->over_n = put_in(si->stacks, si->n, si->over);
    s_owner = (int)slot;
    forge_log(FORGE_LOG_INFO, "zzf: items: slot %u loaded: %u ZZF stack(s) back in the box%s", slot + 1U,
              (unsigned)(si->n - si->over_n), si->over_n != 0U ? " (some found no room: still saved)" : "");
}

static uint64_t live(Fn original, uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    s_char_loaded = 0U;
    s_live_load = 1U;
    const uint64_t r = original(scene, slot, c, d);
    s_live_load = 0U;
    return r;
}

static uint64_t load_live(uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    const uint64_t r = live(s_load_live, scene, slot, c, d);
    if (s_char_loaded != 0U) {
        loaded(slot);
    }
    return r;
}

static uint64_t load_step(uint32_t scene, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = live(s_load_step, scene, b, c, d);
    if (s_char_loaded != 0U) {
        loaded(*(const uint32_t *)(uintptr_t)(scene + SCENE_SLOT));
    }
    return r;
}

static uint64_t new_data(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    // shortcut: without a link to GU's slot (U35 part 3) ZZF cannot tell a new character from a restored save, so it
    // keeps every file as it is for the session (never written over); the link value replaces this before release.
    for (uint32_t k = 0U; k < SLOTS; k++) {
        s_slot[k].keep = 1U;
        s_slot[k].n = 0U;
        s_slot[k].over_n = 0U;
    }
    s_owner = -1;
    forge_log(FORGE_LOG_WARN, "zzf: items: new save data: ZZF files kept untouched, no ZZF items this session");
    return s_new_data(a, b, c, d);
}

static uint64_t save_read(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    s_reading = 1U;
    const uint64_t r = s_read(a, b, c, d);
    s_reading = 0U;
    return r;
}

static uint64_t save_write(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    s_writing = 1U;
    const uint64_t r = s_write(a, b, c, d);
    s_writing = 0U;
    return r;
}

static uint64_t save_mount(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_mount(a, b, c, d);
    if ((uint32_t)r != 0U) {
        return r;
    }
    if (s_reading != 0U) {
        for (uint32_t k = 0U; k < SLOTS; k++) {
            read_slot(k);
        }
    } else if (s_writing != 0U) {
        uint32_t wrote = 0U;
        for (uint32_t k = 0U; k < SLOTS; k++) {
            if (s_slot[k].dirty == 0U || s_slot[k].keep != 0U) {
                continue;
            }
            const uint32_t e = write_slot(k);
            if (e != 0U) {
                forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ZZF file not written (%08x): next save tries again",
                          k + 1U, (unsigned)e);
                continue;
            }
            wrote++;
            forge_log(FORGE_LOG_INFO, "zzf: items: slot %u: %u ZZF stack(s) written (sequence %u)", k + 1U,
                      (unsigned)s_slot[k].n, (unsigned)s_slot[k].seq);
        }
        if (wrote != 0U) {
            const uint32_t e = ((FsCommit)main_at(FS_COMMIT))("savedata");
            if (e != 0U) {
                forge_log(FORGE_LOG_WARN, "zzf: items: commit failed (%08x)", (unsigned)e);
            }
        }
    }
    return r;
}

// Bench only: the '.' key, or L3 + R3 on a controller, adds one test item 4000 to the live box.
void items_save_update(void) {
    if (s_update_seen == 0U) {
        s_update_seen = 1U;
        forge_log(FORGE_LOG_INFO, "zzf: items: test key '.' and L3 + R3 watched");
    }
    // The press edge from the plugin's own state: Forge's "pressed" lasts until its next present, so several game
    // updates (load screens, 30 vs 60 FPS) could each see it.
    const uint32_t down =
        forge_input_isKeyDown(KEY_TEST) || (forge_input_isDown(BUTTON_STICK_L) && forge_input_isDown(BUTTON_STICK_R))
            ? 1U
            : 0U;
    const uint32_t was = s_key_was_down;
    s_key_was_down = down;
    if (down == 0U || was != 0U) {
        return;
    }
    uint8_t *b = box();
    const int owner = s_owner;
    if (b == 0 || owner < 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items: test key: no character with ZZF items loaded");
        return;
    }
    uint32_t held = s_slot[owner].over_n;
    const uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    for (uint32_t s = 0U; s < slots; s++) {
        held += is_zzf(entry(b, s)[0]) != 0U ? 1U : 0U;
    }
    uint32_t slot = 0U;
    const uint32_t r = held >= MAX_STACKS ? 5U : ((AddFn)main_at(BOX_ADD))(b, ZZF_ITEM_FIRST, 1U, &slot);
    forge_log(FORGE_LOG_INFO, "zzf: items: test key: test item %u %s (box slot %u)", (unsigned)ZZF_ITEM_FIRST,
              r <= 1U ? "added" : "NOT added (box full)", (unsigned)slot);
}

typedef struct {
    uint32_t offset;
    uint32_t w0;
    uint32_t w1;
} Site;

static uint32_t words_ok(Site s) {
    const volatile uint32_t *p = (const volatile uint32_t *)main_at(s.offset);
    if (p[0] == s.w0 && p[1] == s.w1) {
        return 1U;
    }
    forge_log(FORGE_LOG_WARN, "zzf: items: main+%x is not GU 1.4.0's (%08x %08x)", (unsigned)s.offset,
              (unsigned)p[0], (unsigned)p[1]);
    return 0U;
}

static uint32_t hook(Site s, void *detour, Fn *original) {
    void *orig = 0;
    (void)forge_hook_create(main_at(s.offset), detour, &orig);
    *original = (Fn)orig;
    return orig != 0 ? 1U : 0U;
}

void items_save_init(uint32_t text) {
    s_text = text;
    const Site mount = {0x878da0U, 0xe92d41f0U, 0xe24dd008U};
    const Site read = {0x8778ccU, 0xe92d4ff0U, 0xe24ddfe1U};
    const Site write = {0x877c20U, 0xe92d4ff0U, 0xe24ddfa1U};
    const Site live = {0x3e0980U, 0xe92d41f0U, 0xe24dd018U};
    const Site flag = {0x3e11a8U, 0xe92d4800U, 0xe24dd018U};
    const Site chr = {0x51dbb4U, 0xe92d4070U, 0xe1a04001U};
    const Site fresh = {0x3e798cU, 0xe92d48f0U, 0xe24dd038U};
    const Site load = {0x3e0d58U, 0xe92d4800U, 0xe24dd018U};
    const Site step = {0x3e21b8U, 0xe92d41f0U, 0xe24dd020U};
    // every word first, nothing hooked on a mismatch; the live loads last, and it puts no stack in unless s_ready
    const uint32_t words = words_ok(mount) & words_ok(read) & words_ok(write) & words_ok(live) & words_ok(flag) &
                           words_ok(chr) & words_ok(fresh) & words_ok(load) & words_ok(step);
    const uint32_t ok = words != 0U && hook(mount, (void *)save_mount, &s_mount) != 0U &&
                        hook(read, (void *)save_read, &s_read) != 0U &&
                        hook(write, (void *)save_write, &s_write) != 0U &&
                        hook(live, (void *)pack_live, &s_pack_live) != 0U &&
                        hook(flag, (void *)pack_flag, &s_pack_flag) != 0U &&
                        hook(chr, (void *)char_load, &s_char_load) != 0U &&
                        hook(fresh, (void *)new_data, &s_new_data) != 0U &&
                        hook(load, (void *)load_live, &s_load_live) != 0U &&
                        hook(step, (void *)load_step, &s_load_step) != 0U;
    s_ready = ok;
    forge_log(ok != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: items: own save files %s",
              ok != 0U ? "ready" : "NOT ready (ZZF items stay out of the box)");
}
