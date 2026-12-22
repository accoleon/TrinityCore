#pragma once
#include "Define.h"
#include <compare>
class ObjectGuid
{
public:
    static ObjectGuid const Empty;
    void SetRawValue(uint64 high, uint64 low) { _high = high; _low = low; }
    void Clear() { _high = _low = 0; }
    bool IsEmpty() const { return !_high && !_low; }
    uint64 GetCounter() const { return _low; }
    auto operator<=>(ObjectGuid const&) const = default;
private:
    uint64 _high = 0, _low = 0;
};
inline ObjectGuid const ObjectGuid::Empty = {};
