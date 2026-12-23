/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DEF_NALORAKK_MYTHIC_CYCLE_H
#define DEF_NALORAKK_MYTHIC_CYCLE_H

#include <cmath>
#include "Define.h"
#include "Duration.h"
#include <array>

// Nalorakk's Mythic and Mythic Keystone cast cycle (docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json,
// docs/reference/den-of-nalorakk-behavior.md): a fixed 65 s cycle of cast starts, the first Echoing Maul 5 s after the
// pull. No energy gates it; the energy bar is derived from it (full at Fury of the War God).
namespace NalorakkMythicCycle
{
enum class Cast : uint8
{
    EchoingMaul,
    OverwhelmingOnslaught,
    ForcefulSlam,
    FuryOfTheWarGod
};

struct Step
{
    Cast What;
    Milliseconds Offset; // from the cycle's Echoing Maul
};

constexpr Milliseconds FirstCycleStart = 5000ms;
constexpr Milliseconds Period = 65000ms;

// Maul -> Onslaught +8 s, Onslaught -> Forceful Slam +10 s (7 s cast and 3 s of hits), Slam -> Maul +7 s, the second
// Slam -> Fury +6 s, Fury -> the next cycle's Maul +16 s.
constexpr std::array<Step, 7> Steps = {{
    { Cast::EchoingMaul,           0ms },
    { Cast::OverwhelmingOnslaught, 8000ms },
    { Cast::ForcefulSlam,          18000ms },
    { Cast::EchoingMaul,           25000ms },
    { Cast::OverwhelmingOnslaught, 33000ms },
    { Cast::ForcefulSlam,          43000ms },
    { Cast::FuryOfTheWarGod,       49000ms }
}};

constexpr uint32 StepsPerCycle = uint32(Steps.size());

constexpr Cast CastAt(uint32 index)
{
    return Steps[index % StepsPerCycle].What;
}

// The start of the fight's index-th cast (0-based), from the pull.
constexpr Milliseconds DueAt(uint32 index)
{
    return FirstCycleStart + Period * int64(index / StepsPerCycle) + Steps[index % StepsPerCycle].Offset;
}

// Overwhelming Onslaught: a 7 s cast, then an aura on Zul'jarra whose ticks are the hits, one a second.
constexpr uint32 OnslaughtHits = 3;
constexpr Milliseconds OnslaughtHitInterval = 1000ms;

struct HitsLeft
{
    uint32 Count;
    Milliseconds Next;      // until the next one
};

// The hits still to come with \a auraLeft of the hitting aura left: the last one lands as it ends.
constexpr HitsLeft OnslaughtHitsLeft(Milliseconds auraLeft)
{
    if (auraLeft <= 0ms)
        return { 0, 0ms };
    uint32 const count = uint32((auraLeft + OnslaughtHitInterval - 1ms) / OnslaughtHitInterval);
    return { count, auraLeft - OnslaughtHitInterval * int64(count - 1) };
}

constexpr Milliseconds FuryOffset = Steps[StepsPerCycle - 1].Offset;

// The energy bar at \a sincePull: it fills at a constant rate over the cycle and is 100 at each Fury of the War God
// (0 just after). The first Fury comes 54 s after the pull, so the bar starts the pull part-filled.
constexpr int32 EnergyAt(Milliseconds sincePull, int32 maxEnergy = 100)
{
    int64 const period = Period.count();
    // Time since the last Fury (the one before the pull counts as 65 s before the first).
    int64 sinceFury = (sincePull - FirstCycleStart - FuryOffset).count() % period;
    if (sinceFury < 0)
        sinceFury += period;
    return int32(sinceFury * maxEnergy / period);
}

// Echoing Maul's hit strikes the members whose centre is within this of the area's: in the logged kills none of the 34 members
// 8.5 to 9.5 yd from the nearest area's centre was struck, so a member's own reach does not count.
constexpr float MaulRadius = 8.0f;

constexpr bool MaulStrikes(float centreYd) { return centreYd <= MaulRadius; }

// Zul'jarra's barrier against Overwhelming Onslaught: a cone that opens away from Nalorakk from BarrierFront yards in front of
// her, BarrierHalfArc each side, as far as BarrierRange from her. In the logged kills the members stand on her or up to 2.9 yd
// nearer Nalorakk, inside melee reach of him, and take the covered hit there; one 3.8 yd nearer took the full one.
constexpr float BarrierFront = 3.5f;
constexpr float BarrierHalfArc = 1.0471976f;
constexpr float BarrierRange = 20.0f;

// The height Zul'jarra lands at behind the tank, who stands on the arena's floor at \a tankZ: the ground found there, unless
// it is another surface above or below that floor.
constexpr float BarrierLandingStep = 3.0f;

constexpr float BarrierLandingZ(float tankZ, float groundZ)
{
    return groundZ - tankZ > BarrierLandingStep || tankZ - groundZ > BarrierLandingStep ? tankZ : groundZ;
}

// Her longest leap (the arena's width at 20 yd a second) ends within this of being sent.
constexpr Milliseconds BarrierLeapTime = 3000ms;

// Whether the barrier will stand at the running Onslaught's hits: it is up, or she was sent \a sinceSent ago and may still leap.
constexpr bool BarrierComes(bool raised, bool sent, Milliseconds sinceSent)
{
    return raised || (sent && sinceSent <= BarrierLeapTime);
}

inline bool IsCovered(float bossX, float bossY, float zuljarraX, float zuljarraY, float x, float y)
{
    float const lineX = zuljarraX - bossX;
    float const lineY = zuljarraY - bossY;
    float const line = std::hypot(lineX, lineY);
    if (std::hypot(x - zuljarraX, y - zuljarraY) > BarrierRange || line <= 0.0f)
        return false;
    float const fromTipX = x - zuljarraX + lineX / line * BarrierFront;
    float const fromTipY = y - zuljarraY + lineY / line * BarrierFront;
    float const along = (fromTipX * lineX + fromTipY * lineY) / line;
    float const aside = std::fabs(fromTipX * lineY - fromTipY * lineX) / line;
    return along >= 0.0f && std::atan2(aside, along) <= BarrierHalfArc;
}
}

#endif
