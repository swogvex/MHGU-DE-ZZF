// The part of Forge 2.0.0's plugin API that ZZF uses (Forge: github.com/Fexty12573/forge,
// Copyright (c) Fexty12573, MIT licence).
// Signatures from Forge's include/forge/log.h, mem.h and hook.h; forge_onLoad's parameter from source/forge/plugin.cpp
// (PluginInitParam). MHGU Recomp implements the same API (runtime/forge.c).
#pragma once

#include <stdint.h>

#define ZZF_EXPORT __attribute__((visibility("default")))

enum {
    FORGE_LOG_DEBUG = 0,
    FORGE_LOG_INFO = 1,
    FORGE_LOG_WARN = 2,
    FORGE_LOG_ERROR = 3,
};

// What forge_onLoad fills in: the Forge version the plugin needs and its display name.
typedef struct {
    uint16_t major;
    uint16_t minor;
    uint16_t patch;
    char name[64];
} ForgePluginInitParam;

void forge_log(int level, const char *format, ...) __attribute__((format(printf, 2, 3)));
uint32_t forge_mem_getMainTextAddr(void);

// Forge's hook.h Hook, returned by value. Recomp clears *original and fills it only when the hook is in place.
typedef struct {
    void *target;
    void *detour;
    void *original;
    void *context;
    void **ctx_cell;
    _Bool has_ctx;
} ForgeHook;
ForgeHook forge_hook_create(void *target, void *detour, void **original);

// Forge's input.h (keyboard; ForgeKey values as in its enum).
_Bool forge_input_isKeyPressed(int key);
_Bool forge_input_isDown(int button);     // ForgeButton: held this frame
_Bool forge_input_isPressed(int button);  // went down this frame

// What the plugin gives Forge (looked up by name when the plugin loads).
ZZF_EXPORT void forge_onLoad(ForgePluginInitParam *param);
ZZF_EXPORT void forge_onInit(void);
ZZF_EXPORT void forge_onUpdate(float delta);  // bench spike only (zzf.c)
