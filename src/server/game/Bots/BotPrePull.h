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
#include <string_view>

/// The arithmetic of a boss pull's pre-pull phase and of the cooldown reserve before it, free of the game objects so it
/// is tested alone. `BotPrepOrders::PrePullHolds` runs the countdown, the `prepull_opener` and `boss_reserve` gates of
/// `BotRotationMgr` ask these.
namespace BotPrePull
{
    /// The moment the members' openers are timed to land: the countdown's end, when the puller opens on the boss and the
    /// encounter puts the raid in combat, plus \a slackMs so the puller's opening comes first. Milliseconds from \a startMs.
    inline uint32 LandMs(uint32 startMs, uint32 countdownMs, uint32 slackMs)
    {
        return startMs + countdownMs + slackMs;
    }

    /// Whether a spell of \a castMs cast time, started at \a nowMs, ends its cast at the openers' moment \a landMs: from
    /// \a earlyMs before its start time (one rotation interval) to \a lateMs past the moment. Its missile's flight comes on
    /// top, so it never lands before the pull.
    inline bool OpenerDue(uint32 nowMs, uint32 landMs, int32 castMs, int32 earlyMs = 200, int32 lateMs = 1500)
    {
        int32 const startMs = int32(landMs) - std::max(0, castMs);
        return int32(nowMs - uint32(startMs)) >= -earlyMs && int32(nowMs - landMs) <= lateMs;
    }

    /// The countdown the members see and time their openers to, how old a countdown that never reached its end may be, and
    /// the longest the puller waits, before a countdown, for the members' combat from the last pack to end.
    inline constexpr uint32 COUNTDOWN_S = 5;
    /// In a running keystone, whose clock the countdown costs: an opener of up to 2.25 s (Arcane Blast) cast at its start still lands at
    /// the openers' moment (`LandMs`); a longer one (Pyroblast, 4 s) starts with it and lands after the pull.
    inline constexpr uint32 KEY_COUNTDOWN_S = 2;
    inline constexpr uint32 CountdownS(uint32 keyLevel) { return keyLevel ? KEY_COUNTDOWN_S : COUNTDOWN_S; }
    inline constexpr uint32 STALE_MS = 30000;
    inline constexpr uint32 SETTLE_MS = 12000;

    /// What the puller does in the pre-pull phase of one boss.
    enum class Phase : uint8
    {
        Settle,   // a member's combat from the last pack still runs: it waits for its end
        Abort,    // a member is in combat: the pull goes ahead as the fight stands
        Start,    // the countdown begins
        Count,    // the countdown runs
        Pull,     // the countdown is over
    };

    /// \a memberInCombat any living member fights, \a counting this boss's countdown runs, \a settledMs how long the puller
    /// has waited for the members' combat, \a startedAgoMs / \a leftMs the countdown's age and the time left of it.
    inline Phase PhaseOf(bool memberInCombat, bool counting, bool bossInCombat, uint32 settledMs, uint32 startedAgoMs, int32 leftMs)
    {
        if (memberInCombat)
            return !counting && !bossInCombat && settledMs < SETTLE_MS ? Phase::Settle : Phase::Abort;
        if (!counting || startedAgoMs >= STALE_MS)
            return Phase::Start;
        return leftMs > 0 ? Phase::Count : Phase::Pull;
    }

    /// Whether the countdown on a boss that cannot be attacked yet waits: it starts when \a attackableInMs (the time until the
    /// instance makes the boss attackable) is no longer than the countdown of \a countdownS, so both end together.
    inline bool AwaitsBoss(bool counting, uint32 attackableInMs, uint32 countdownS)
    {
        return !counting && attackableInMs > countdownS * 1000;
    }

    /// A member further than AWAY_YD from the puller (about the walk the countdown covers) is waited for before the countdown, at most
    /// AWAY_WAIT_MS from when it last came closer (`ComesCloser`): a boss's door closes on whoever is still outside.
    inline constexpr float AWAY_YD = 45.0f;
    inline constexpr uint32 AWAY_WAIT_MS = 35000;
    inline bool AwaitsMember(bool counting, float farthestYd, uint32 waitedMs)
    {
        return !counting && farthestYd > AWAY_YD && waitedMs < AWAY_WAIT_MS;
    }

    /// Whether the farthest member, \a farthestYd away, has come closer than the nearest it was during the wait (\a nearestYd) by a stretch
    /// that shows it is on its way.
    inline constexpr float AWAY_STEP_YD = 20.0f;
    inline bool ComesCloser(float farthestYd, float nearestYd)
    {
        return farthestYd <= nearestYd - AWAY_STEP_YD;
    }

    /// Whether \a nowMs is in the time the openers are cast in: from the countdown's start to two seconds past the openers'
    /// moment (0 = no countdown).
    inline bool OpenerWindow(uint32 startMs, uint32 landMs, uint32 nowMs)
    {
        return startMs && landMs && int32(nowMs - startMs) >= 0 && int32(nowMs - landMs) <= 2000;
    }

    /// How far behind the edge of the un-engaged creatures' aggro radii a member of \a role stands: the tanks on it, so the
    /// boss's first threat is theirs, then melee, ranged and healers.
    inline float SpotBackYd(std::string_view role)
    {
        return role == "tank" ? 0.0f : role == "melee" ? 2.5f : role == "healer" ? 9.0f : 6.0f;
    }

    /// The offset along the edge of the member with place \a slot in its band: 2 yd apart, alternating either side of the
    /// puller's bearing.
    inline float SpotOffsetYd(uint32 slot)
    {
        return float((slot + 1) / 2) * 2.0f * ((slot % 2) ? -1.0f : 1.0f);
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
