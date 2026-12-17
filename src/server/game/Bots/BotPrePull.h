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

#ifndef TRINITYCORE_BOT_PRE_PULL_H
#define TRINITYCORE_BOT_PRE_PULL_H

#include "Define.h"
#include <algorithm>

/// The arithmetic of a boss pull's pre-pull phase and of the cooldown reserve before it, free of the game objects so it
/// is tested alone. `BotDungeonMgr::PrePullHolds` runs the countdown, the `prepull_opener` and `boss_reserve` gates of
/// `BotRotationMgr` ask these.
namespace BotPrePull
{
    /// The moment the members' openers are timed to land: the countdown's end plus the puller's walk of \a walkYd at
    /// \a speed (yards a second) into melee reach, the walk capped at \a walkMaxMs, plus \a slackMs so the puller's first
    /// threat comes first. All in milliseconds from \a startMs.
    inline uint32 LandMs(uint32 startMs, uint32 countdownMs, float walkYd, float speed, uint32 walkMaxMs, uint32 slackMs)
    {
        float const yd = std::max(0.0f, walkYd);
        float const perSecond = std::max(1.0f, speed);
        uint32 const walkMs = std::min(walkMaxMs, uint32(yd / perSecond * 1000.0f));
        return startMs + countdownMs + walkMs + slackMs;
    }

    /// Whether a spell of \a castMs cast time and \a flightMs missile flight, started at \a nowMs, lands at the openers'
    /// moment \a landMs: from \a earlyMs before its start time (one rotation interval) to \a lateMs past the moment.
    inline bool OpenerDue(uint32 nowMs, uint32 landMs, int32 castMs, int32 flightMs, int32 earlyMs = 200, int32 lateMs = 1500)
    {
        int32 const startMs = int32(landMs) - std::max(0, castMs) - std::max(0, flightMs);
        return int32(nowMs - uint32(startMs)) >= -earlyMs && int32(nowMs - landMs) <= lateMs;
    }

    /// Why the reserve holds a spell or lets it go.
    enum class ReserveWhy : uint8
    {
        NotInInstance,       // outside an instance nothing is held
        BossFight,           // a boss fight spends it
        NoGuidedRun,         // an instance with no guided run: held out of every boss fight
        NoBossLeft,          // the guided run has no boss left
        RaidHaste,           // a raid haste spell is held while a boss is left
        BossWithinCooldown,  // the next boss's pull comes before the spell would be back
        BossBeyondCooldown,  // the spell is back before the next boss's pull
    };

    inline char const* ReserveWhyName(ReserveWhy why)
    {
        switch (why)
        {
            case ReserveWhy::NotInInstance:      return "not_in_instance";
            case ReserveWhy::BossFight:          return "boss_fight";
            case ReserveWhy::NoGuidedRun:        return "no_guided_run";
            case ReserveWhy::NoBossLeft:         return "no_boss_left";
            case ReserveWhy::RaidHaste:          return "raid_haste";
            case ReserveWhy::BossWithinCooldown: return "boss_within_cooldown";
            case ReserveWhy::BossBeyondCooldown: return "boss_beyond_cooldown";
        }
        return "";
    }

    inline bool ReserveHolds(ReserveWhy why)
    {
        return why == ReserveWhy::NoGuidedRun || why == ReserveWhy::RaidHaste || why == ReserveWhy::BossWithinCooldown;
    }

    /// The estimated time to the next boss's pull: \a distanceYd at \a ydPerSecond.
    inline uint32 BossEtaMs(float distanceYd, float ydPerSecond)
    {
        return uint32(std::max(0.0f, distanceYd) / std::max(0.1f, ydPerSecond) * 1000.0f);
    }

    /// The reserve's decision for one spell: \a guidedRun the bot holds a place in a guided run, \a bossLeft that run has
    /// a boss left, \a etaMs the estimated time to its pull, \a cooldownMs the spell's cooldown.
    inline ReserveWhy Reserve(bool inInstance, bool bossFight, bool raidHaste, bool guidedRun, bool bossLeft, uint32 etaMs,
        uint32 cooldownMs)
    {
        if (!inInstance)
            return ReserveWhy::NotInInstance;
        if (bossFight)
            return ReserveWhy::BossFight;
        if (!guidedRun)
            return ReserveWhy::NoGuidedRun;
        if (!bossLeft)
            return ReserveWhy::NoBossLeft;
        if (raidHaste)
            return ReserveWhy::RaidHaste;
        return etaMs < cooldownMs ? ReserveWhy::BossWithinCooldown : ReserveWhy::BossBeyondCooldown;
    }
}

#endif // TRINITYCORE_BOT_PRE_PULL_H
