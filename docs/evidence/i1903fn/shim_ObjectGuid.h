// Stand-in for ObjectGuid.h: what BotKickPlanner.cpp and BotOrderBoard.cpp use of it, so the replay links nothing of the server.
#pragma once
#include "Define.h"
#include <compare>
#include <functional>
#include <string>
class ObjectGuid
{
public:
    static ObjectGuid const Empty;
    uint64 High = 0, Low = 0;
    bool IsEmpty() const { return !High && !Low; }
    void SetRawValue(uint64 high, uint64 low) { High = high; Low = low; }
    uint64 GetCounter() const { return Low; }
    std::string ToString() const { return std::to_string(Low); }
    auto operator<=>(ObjectGuid const&) const = default;
};
inline ObjectGuid const ObjectGuid::Empty{};
template<> struct std::hash<ObjectGuid> { std::size_t operator()(ObjectGuid const& g) const noexcept { return std::hash<uint64>{}(g.Low); } };
