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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef PeriodicTickMath_h__
#define PeriodicTickMath_h__

#include "Define.h"
#include <algorithm>
#include <cmath>

/// The clock of a periodic aura effect. \a timerMs is the time since its last tick, \a durationMs the time the aura has left;
/// both advance together, so the ticks left follow from the two at any moment, after a refresh as well.
namespace PeriodicTickMath
{
    /// A smaller share is the rounding of the hasted period to whole milliseconds, not a tick.
    inline constexpr float MinTickShare = 0.01f;

    /// The whole ticks left before the aura runs out.
    constexpr uint32 FullTicksLeft(int32 timerMs, int32 periodMs, int32 durationMs)
    {
        if (periodMs <= 0 || durationMs < 0)
            return 0;
        return uint32(std::max<int64>(int64(durationMs) + timerMs, 0) / periodMs);
    }

    /// The share of a period \a elapsedMs covers when the aura runs out, 0 when it is no tick of its own.
    constexpr float TickShare(int32 elapsedMs, int32 periodMs)
    {
        if (periodMs <= 0 || elapsedMs <= 0)
            return 0.0f;
        float const share = std::min(1.0f, float(elapsedMs) / float(periodMs));
        return share < MinTickShare ? 0.0f : share;
    }

    /// The share of the last tick, dealt as the aura runs out after its whole ticks.
    constexpr float LastTickShare(int32 timerMs, int32 periodMs, int32 durationMs)
    {
        if (periodMs <= 0 || durationMs < 0)
            return 0.0f;
        return TickShare(int32(std::max<int64>(int64(durationMs) + timerMs, 0) % periodMs), periodMs);
    }

    /// The part of an update of \a diffMs that a periodic effect runs: none past the end of the aura. \a durationMs is the
    /// aura's duration before the update, negative for an aura without one.
    constexpr uint32 EffectiveDiff(int32 durationMs, uint32 diffMs)
    {
        return durationMs < 0 ? diffMs : std::min(diffMs, uint32(durationMs));
    }

    /// The duration of a periodic aura whose duration follows haste (SPELL_ATTR8_HASTE_AFFECTS_DURATION): as many of the hasted
    /// periods as \a durationMs holds of the unhasted ones, so haste changes the length and not the tick count. Taken from the
    /// period in whole milliseconds, which leaves no remainder of its rounding for a partial last tick.
    inline int32 HastedDuration(int32 durationMs, int32 unhastedPeriodMs, int32 hastedPeriodMs)
    {
        if (durationMs <= 0 || unhastedPeriodMs <= 0 || hastedPeriodMs <= 0)
            return durationMs;
        return std::max<int32>(1, int32(std::lround(double(durationMs) / unhastedPeriodMs * hastedPeriodMs)));
    }

    /// The duration of a refreshed aura that keeps up to 30 % of the new duration from the time it had left.
    constexpr int32 PandemicDuration(int32 newDurationMs, int32 remainingMs)
    {
        if (newDurationMs <= 0)
            return newDurationMs;
        return newDurationMs + std::clamp<int32>(remainingMs, 0, int32(int64(newDurationMs) * 30 / 100));
    }
}

#endif // PeriodicTickMath_h__
