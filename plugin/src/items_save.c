// ZZF's own items, part 3 (bench spike, D59/D65; built only with build_plugin.py --item-spike, never released):
// ZZF's item stacks never reach GU's save or DE's files. They live in ZZF's own pair of files per character slot,
// savedata:\zzf_<slot>a.bin / zzf_<slot>b.bin, and are taken out of the live Item Box around every save of the live
// character and put back after it and after a load (docs/ai/design-items.md section 4).
//
// Hooks (GU 1.4.0 function entries; none is a DE site, docs/ai unknowns U35):
//   0x3e0980(scene, slot), 0x3e11a8(scene, slot)  the live character's packers: GU's pack 0x3e0ea4 and DE's snapshot
//                                                 of box slots 2300.. both run inside them, so ZZF's stacks are out
//                                                 of the box before either sees it
//   0x3e0d58(scene, slot)                         the live character's load: ZZF's stacks of that slot go back in
//   0x51dbb4                                      every character load (also the title's): the box changes owner
//   0x3e798c                                      new save data: every slot's list is emptied
//   0x8778cc / 0x877c20, mount 0x878da0           save read / write: ZZF's files read / written while mounted,
//                                                 through GU's own nn::fs entries (as DE's savefile.c)
// Files: 16-byte header {"ZZF1", u16 version 1, u8 slot, u8 count, u32 sequence, u32 0}, 64 records {u16 box slot,
// u16 ID, u16 count, u16 0}, CRC-32 of the 528 bytes before it. Two files per slot, written in turn: a write cut short
// leaves the other one whole; the read takes the valid file with the higher sequence. A file that exists but is not
// valid blocks that slot for the session: ZZF never overwrites it.
#include <stdbool.h>

#include "forge_api.h"
#include "items.h"

#define SLOTS 3U
#define MAX_STACKS 64U
#define FILE_HEADER 16U
#define FILE_RECORD 8U
#define FILE_BODY (FILE_HEADER + (MAX_STACKS * FILE_RECORD))
#define FILE_SIZE (FILE_BODY + 4U)
#define FILE_VERSION 1U

#define BOX_GLOBAL 0x1858438U  // [main+0x1858438] = sItemBox (DE notes/item-box.md)
#define BOX_ENTRIES 0x1aU      // {u16 id, s16 count} per slot
#define BOX_SLOTS 0x198f04U    // the character's slot count (DE: up to 4600)
#define BOX_ADD 0x1990dcU      // (box, id, n, &slot): 0 new slot, 1 stacked
#define STACK_MAX 99U

#define FS_OPEN 0x13f04b4U  // nn::fs entries in GU's import table (DE savefile.c)
#define FS_CREATE 0x13f04a8U
#define FS_SIZE 0x13f043cU
#define FS_READ 0x13f0448U
#define FS_WRITE 0x13f0454U
#define FS_FLUSH 0x13f0460U
#define FS_CLOSE 0x13f046cU
#define FS_COMMIT 0x13f0db4U
#define FS_READ_MODE 1
#define FS_WRITE_MODE 2

#define KEY_F9 66  // Forge input.h ForgeKey_F9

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
    Stack stacks[MAX_STACKS];
    uint32_t n;
    uint32_t seq;
    uint32_t next_file;  // 0 = a, 1 = b: the file the next write takes
    uint8_t dirty;       // to be written at the next save write
    uint8_t keep;        // a file could not be read: never overwrite it this session
} SlotItems;

static uint32_t s_text;
static uint32_t s_ready;  // every hook in place
static SlotItems s_slot[SLOTS];
static Stack s_aside[MAX_STACKS];  // stacks taken out around a pack
static uint32_t s_aside_n;
static int s_owner = -1;  // the slot whose character the live box is, -1 unknown
static uint32_t s_live_load;
static volatile uint32_t s_reading;
static volatile uint32_t s_writing;
static uint8_t s_buf[FILE_SIZE];

static Fn s_pack_live;
static Fn s_pack_flag;
static Fn s_load_live;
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

// "savedata:\zzf_1a.bin": slot 0..2, file 0 (a) or 1 (b)
static void path_of(char *out, uint32_t slot, uint32_t file) {  // NOLINT(bugprone-easily-swappable-parameters)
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

// Takes ZZF's stacks out of the live box into s_aside (the box never holds more than MAX_STACKS of them: the hotkey
// refuses more).
static void take_out(void) {
    uint8_t *b = box();
    s_aside_n = 0U;
    if (b == 0) {
        return;
    }
    const uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    for (uint32_t s = 0U; s < slots && s_aside_n < MAX_STACKS; s++) {
        uint16_t *e = entry(b, s);
        if (is_zzf(e[0]) != 0U && e[1] != 0U) {
            s_aside[s_aside_n++] = (Stack){(uint16_t)s, e[0], e[1], 0U};
            e[0] = 0U;
            e[1] = 0U;
        }
    }
}

// Puts stacks into the live box: their own slot when empty, else the first empty one. Returns how many found no room
// (they stay in the list they came from, never dropped).
static uint32_t put_in(const Stack *st, uint32_t n) {
    uint8_t *b = box();
    if (b == 0 || items_ready() == 0U) {
        return n;
    }
    const uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    uint32_t lost = 0U;
    for (uint32_t i = 0U; i < n; i++) {
        uint32_t s = st[i].slot;
        if (s >= slots || entry(b, s)[0] != 0U) {
            for (s = 0U; s < slots && entry(b, s)[0] != 0U; s++) {
            }
        }
        if (s >= slots) {
            lost++;
            continue;
        }
        entry(b, s)[0] = st[i].id;
        entry(b, s)[1] = st[i].count;
    }
    return lost;
}

// ---- the files ----

static uint32_t read_file(uint32_t slot, uint32_t file, SlotItems *out) {
    char path[32];
    path_of(path, slot, file);
    FsFile f;
    if (((FsOpen)main_at(FS_OPEN))(&f, path, FS_READ_MODE) != 0U) {
        return 0U;  // no file
    }
    int64_t size = 0;
    uint32_t got = 0U;
    uint32_t r = ((FsSize)main_at(FS_SIZE))(&size, f);
    if (r == 0U && size == (int64_t)FILE_SIZE) {
        r = ((FsRead)main_at(FS_READ))(&got, f, 0, s_buf, FILE_SIZE);
    }
    ((FsClose)main_at(FS_CLOSE))(f);
    const uint32_t n = s_buf[7];
    if (r != 0U || size != (int64_t)FILE_SIZE || got != FILE_SIZE || get32(s_buf) != 0x3146465aU ||
        get16(s_buf + 4) != FILE_VERSION || s_buf[6] != slot || n > MAX_STACKS ||
        get32(s_buf + FILE_BODY) != crc32(s_buf, FILE_BODY)) {
        return 2U;  // exists, not valid
    }
    out->n = 0U;
    for (uint32_t i = 0U; i < n; i++) {
        const uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        const Stack st = {(uint16_t)get16(p), (uint16_t)get16(p + 2), (uint16_t)get16(p + 4), 0U};
        if (is_zzf(st.id) == 0U || st.count == 0U || st.count > STACK_MAX) {
            return 2U;
        }
        out->stacks[out->n++] = st;
    }
    out->seq = get32(s_buf + 8);
    return 1U;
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
    if (ra == 2U || rb == 2U) {
        si->keep = 1U;
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: a ZZF file is damaged: kept as it is, never overwritten",
                  (slot + 1U));
    }
    const SlotItems *best = 0;
    if (ra == 1U && (rb != 1U || a.seq >= b.seq)) {
        best = &a;
    } else if (rb == 1U) {
        best = &b;
    }
    if (best == 0) {
        si->n = 0U;
        si->seq = 0U;
        si->next_file = 0U;
        return;
    }
    si->n = best->n;  // field by field: no memcpy in a freestanding plugin
    for (uint32_t i = 0U; i < best->n; i++) {
        si->stacks[i] = best->stacks[i];
    }
    si->seq = best->seq;
    si->next_file = best == &a ? 1U : 0U;
    si->dirty = 0U;
    si->keep = (uint8_t)(ra == 2U || rb == 2U);
    forge_log(FORGE_LOG_INFO, "zzf: items: slot %u: %u ZZF stack(s) read (sequence %u)", (slot + 1U),
              (unsigned)si->n, (unsigned)si->seq);
}

static uint32_t write_slot(uint32_t slot) {
    SlotItems *si = &s_slot[slot];
    for (uint32_t i = 0U; i < FILE_SIZE; i++) {
        s_buf[i] = 0U;
    }
    put32(s_buf, 0x3146465aU);  // "ZZF1"
    put16(s_buf + 4, FILE_VERSION);
    s_buf[6] = (uint8_t)slot;
    s_buf[7] = (uint8_t)si->n;
    put32(s_buf + 8, si->seq + 1U);
    for (uint32_t i = 0U; i < si->n; i++) {
        uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        put16(p, si->stacks[i].slot);
        put16(p + 2, si->stacks[i].id);
        put16(p + 4, si->stacks[i].count);
    }
    put32(s_buf + FILE_BODY, crc32(s_buf, FILE_BODY));
    char path[32];
    path_of(path, slot, si->next_file);
    FsFile f;
    const int opt = 0;
    uint32_t r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_WRITE_MODE);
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
        si->dirty = 0U;
    }
    return r;
}

// ---- hooks ----

static uint64_t pack(Fn original, uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    take_out();
    if (slot < SLOTS && s_owner == (int)slot && s_slot[slot].keep == 0U) {
        SlotItems *si = &s_slot[slot];
        si->n = s_aside_n;
        for (uint32_t i = 0U; i < s_aside_n; i++) {
            si->stacks[i] = s_aside[i];
        }
        si->dirty = 1U;
    } else if (s_aside_n != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u packed while the box is slot %d's: its ZZF stacks not saved",
                  (slot + 1U), s_owner + 1);
    }
    const uint64_t r = original(scene, slot, c, d);
    const uint32_t lost = put_in(s_aside, s_aside_n);
    if (lost != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) found no room back in the box (kept in the file)",
                  (unsigned)lost);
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
    if (s_live_load == 0U) {
        s_owner = -1;  // a load ZZF does not follow (the title's): the box is nobody's ZZF knows
    }
    return r;
}

static uint64_t load_live(uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    s_live_load = 1U;
    const uint64_t r = s_load_live(scene, slot, c, d);
    s_live_load = 0U;
    if (slot >= SLOTS) {
        s_owner = -1;
        return r;
    }
    s_owner = (int)slot;
    const SlotItems *si = &s_slot[slot];
    const uint32_t lost = put_in(si->stacks, si->n);
    forge_log(FORGE_LOG_INFO, "zzf: items: slot %u loaded: %u ZZF stack(s) back in the box%s", (slot + 1U),
              (unsigned)(si->n - lost), lost != 0U ? " (some found no room: kept in the file)" : "");
    return r;
}

static uint64_t new_data(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    for (uint32_t k = 0U; k < SLOTS; k++) {
        if (s_slot[k].keep == 0U) {
            s_slot[k].n = 0U;
            s_slot[k].dirty = 1U;
        }
    }
    s_owner = -1;
    forge_log(FORGE_LOG_INFO, "zzf: items: new save data: every slot's ZZF list emptied");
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
                          (k + 1U), (unsigned)e);
                continue;
            }
            wrote++;
            forge_log(FORGE_LOG_INFO, "zzf: items: slot %u: %u ZZF stack(s) written (sequence %u)",
                      (k + 1U), (unsigned)s_slot[k].n, (unsigned)s_slot[k].seq);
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

// Bench only: Ctrl + F9 adds one test item 4000 to the live box.
void items_save_update(void) {
    if (!forge_input_isCtrlDown() || !forge_input_isKeyPressed(KEY_F9)) {
        return;
    }
    uint8_t *b = box();
    if (b == 0 || s_ready == 0U || s_owner < 0 || items_ready() == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: Ctrl+F9: load a character first (ZZF items need its slot)");
        return;
    }
    uint32_t held = 0U;
    const uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    for (uint32_t s = 0U; s < slots; s++) {
        held += is_zzf(entry(b, s)[0]) != 0U ? 1U : 0U;
    }
    uint32_t slot = 0U;
    const uint32_t r = held >= MAX_STACKS ? 5U : ((AddFn)main_at(BOX_ADD))(b, ZZF_ITEM_FIRST, 1U, &slot);
    forge_log(FORGE_LOG_INFO, "zzf: items: Ctrl+F9: test item %u %s (box slot %u)", (unsigned)ZZF_ITEM_FIRST,
              r <= 1U ? "added" : "NOT added (box full)", (unsigned)slot);
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint32_t hook(uint32_t offset, uint32_t w0, uint32_t w1, void *detour, Fn *original) {
    const volatile uint32_t *p = (const volatile uint32_t *)main_at(offset);
    if (p[0] != w0 || p[1] != w1) {
        forge_log(FORGE_LOG_WARN, "zzf: items: main+%x is not GU 1.4.0's (%08x %08x)", (unsigned)offset,
                  (unsigned)p[0], (unsigned)p[1]);
        return 0U;
    }
    void *orig = 0;
    (void)forge_hook_create(main_at(offset), detour, &orig);
    *original = (Fn)orig;
    return orig != 0 ? 1U : 0U;
}

void items_save_init(uint32_t text) {
    s_text = text;
    // in this order: the file reads and writes first, the packers last, so no stack ever leaves the box while ZZF
    // could not write it; any failure stops before the packers
    const uint32_t ok = hook(0x878da0U, 0xe92d41f0U, 0xe24dd008U, (void *)save_mount, &s_mount) != 0U &&
                        hook(0x8778ccU, 0xe92d4ff0U, 0xe24ddfe1U, (void *)save_read, &s_read) != 0U &&
                        hook(0x877c20U, 0xe92d4ff0U, 0xe24ddfa1U, (void *)save_write, &s_write) != 0U &&
                        hook(0x51dbb4U, 0xe92d4070U, 0xe1a04001U, (void *)char_load, &s_char_load) != 0U &&
                        hook(0x3e0d58U, 0xe92d4800U, 0xe24dd018U, (void *)load_live, &s_load_live) != 0U &&
                        hook(0x3e798cU, 0xe92d48f0U, 0xe24dd038U, (void *)new_data, &s_new_data) != 0U &&
                        hook(0x3e0980U, 0xe92d41f0U, 0xe24dd018U, (void *)pack_live, &s_pack_live) != 0U &&
                        hook(0x3e11a8U, 0xe92d4800U, 0xe24dd018U, (void *)pack_flag, &s_pack_flag) != 0U;
    s_ready = ok;
    forge_log(ok != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: items: own save files %s",
              ok != 0U ? "ready" : "NOT ready (no ZZF item can be added)");
}
