#pragma once

#include <MinHook.h>

// Return the trampoline, matching the original call sites' expected result.
inline void* AttachInlineHook(void* target, void* replacement)
{
    const auto status = MH_Initialize();
    if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED)
        return nullptr;

    void* original = nullptr;
    if (MH_CreateHook(target, replacement, &original) != MH_OK)
        return nullptr;
    if (MH_EnableHook(target) != MH_OK) {
        MH_RemoveHook(target);
        return nullptr;
    }
    return original;
}
