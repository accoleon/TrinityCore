#pragma once
// Standalone-check stub: lets BotPerf.cpp compile without the TrinityCore tree.
#include <string_view>
#include <cstdint>
struct StubConfig {
    bool GetBoolDefault(std::string_view, bool d, bool = false) const { return d; }
    int32_t GetIntDefault(std::string_view, int32_t d, bool = false) const { return d; }
};
inline StubConfig g_stubConfig;
#define sConfigMgr (&g_stubConfig)
