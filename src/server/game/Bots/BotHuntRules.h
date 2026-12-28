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
#ifndef TRINITYCORE_BOT_HUNT_RULES_H
#define TRINITYCORE_BOT_HUNT_RULES_H

#include "Define.h"
#include "BotPatrolRules.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

/// The decisions of the open-world hunt (`BotHuntDanger`, `BotQuestMgr::AdvanceHunt`) on plain values, so they are tested
/// offline.
namespace BotHuntRules
{
    /// One creature of the fight a pull starts: the seconds the bot needs to kill it, the share of the bot's health it
    /// takes per second, and how likely it joins (1 = it does).
    struct Fighter
    {
        float KillSec = 0.0f;
        float LossPerSec = 0.0f;
        float Chance = 1.0f;
    };

    /// The share of the bot's health the fight costs: the target \a fighters[0] is killed first, then the others from the
    /// shortest kill on, and each one hits until it is dead. 1 and more is a lost fight.
    inline float LossShare(std::vector<Fighter> fighters)
    {
        if (fighters.size() > 2)
            std::sort(fighters.begin() + 1, fighters.end(), [](Fighter const& a, Fighter const& b) { return a.KillSec < b.KillSec; });
        float sec = 0.0f, loss = 0.0f;
        for (Fighter const& f : fighters)
        {
            sec += f.KillSec * f.Chance;
            loss += f.LossPerSec * f.Chance * sec;
        }
        return loss;
    }

    /// Whether a patrol on \a track comes within \a reach of (\a x, \a y) in the next \a seconds.
    inline bool TrackComesWithin(std::vector<BotPatrolRules::TrackPoint> const& track, float x, float y, float reach, float seconds)
    {
        for (std::size_t i = 0; i < track.size(); ++i)
        {
            BotPatrolRules::TrackPoint const& a = track[i];
            if (a.Sec > seconds)
                return false;
            BotPatrolRules::TrackPoint const b = i + 1 < track.size() && track[i + 1].Sec > seconds ? BotPatrolRules::PlaceAt(track, seconds)
                : track[std::min(i + 1, track.size() - 1)];
            float const dx = b.X - a.X, dy = b.Y - a.Y, len2 = dx * dx + dy * dy;
            float const t = len2 > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
            if (std::hypot(a.X + t * dx - x, a.Y + t * dy - y) <= reach)
                return true;
        }
        return false;
    }

    /// A candidate of the choice: its danger (LossShare), whether something the bot must not fight joins, the seconds
    /// to get there, and whether it was passed over lately or killed the bot.
    struct Choice
    {
        float Danger = 0.0f;
        bool Blocked = false;
        float TravelSec = 0.0f;
        bool Skipped = false;
        bool Killer = false;
    };

    constexpr std::size_t NONE = std::numeric_limits<std::size_t>::max();

    /// The candidate to hunt: among those not skipped, not blocked and at most \a limit dangerous, the soonest reached of
    /// the ones within \a step of the least dangerous. \a desperate: with none under the limit, the least dangerous one that
    /// has not killed the bot, a blocked one last. A creature that killed the bot is only taken when \a onlyOne exists.
    inline std::size_t Pick(std::vector<Choice> const& choices, float limit, float step, bool desperate, bool onlyOne = false)
    {
        auto const open = [&](Choice const& c) { return !c.Skipped && (!c.Killer || onlyOne); };
        float least = std::numeric_limits<float>::infinity();
        for (Choice const& c : choices)
            if (open(c) && !c.Blocked && c.Danger <= limit)
                least = std::min(least, c.Danger);
        std::size_t best = NONE;
        for (std::size_t i = 0; i < choices.size(); ++i)
        {
            Choice const& c = choices[i];
            if (open(c) && !c.Blocked && c.Danger <= limit && c.Danger <= least + step
                && (best == NONE || c.TravelSec < choices[best].TravelSec))
                best = i;
        }
        if (best != NONE || !desperate)
            return best;
        for (std::size_t i = 0; i < choices.size(); ++i)
            if (open(choices[i]) && (best == NONE || choices[i].Blocked < choices[best].Blocked
                || (choices[i].Blocked == choices[best].Blocked && choices[i].Danger < choices[best].Danger)))
                best = i;
        return best;
    }

    /// Whether the chosen target's spot became worse than when it was chosen: something the bot must not fight joins, or its
    /// danger rose by more than \a step and past \a limit's half.
    constexpr bool DangerRose(float chosen, bool chosenBlocked, float now, bool nowBlocked, float limit, float step)
    {
        return (nowBlocked && !chosenBlocked) || (now > chosen + step && now > limit * 0.5f);
    }
}

#endif
