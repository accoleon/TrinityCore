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

#ifndef TRINITYCORE_BOT_TANK_AT_H
#define TRINITYCORE_BOT_TANK_AT_H

#include "Define.h"
#include <algorithm>
#include <vector>

/// Where the tank holds a boss: the guide's `tank_at` lines, without the game world.
namespace BotTankAt
{
    /// The tank stands at (X, Y) while the boss's health is at most `FromPct` and above `ToPct` and, when `CastSpell` is
    /// set, from `LeadMs` before the boss begins that cast until the cast ends (`CastDue::SpotsTaken`: until it begins). The boss
    /// comes to melee reach of its tank, from the side it was held on, and faces it. Rules for the same cast with the same lead are
    /// alternatives; one with a shorter lead is the way's next leg, so the boss can be turned along a wall before the cast.
    struct Rule
    {
        uint32 BossEntry = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float FromPct = 100.0f;
        float ToPct = 0.0f;
        uint32 CastSpell = 0;
        uint32 LeadMs = 0;
    };

    /// A cast the boss begins in \a InMs; 0 while it runs.
    struct CastDue
    {
        uint32 Spell = 0;
        uint32 InMs = 0;
        bool SpotsTaken = false;        // it runs and lands where each player stood as it began: the tank may leave
    };

    inline bool Holds(Rule const& rule, float healthPct, std::vector<CastDue> const& due)
    {
        if (healthPct > rule.FromPct || healthPct <= rule.ToPct)
            return false;
        return !rule.CastSpell || std::any_of(due.begin(), due.end(),
            [&rule](CastDue const& cast) { return cast.Spell == rule.CastSpell && cast.InMs <= rule.LeadMs && !cast.SpotsTaken; });
    }

    /// The first rule of \a bossEntry, in the guide's order, that holds; null when none does.
    inline Rule const* Pick(std::vector<Rule> const& rules, uint32 bossEntry, float healthPct, std::vector<CastDue> const& due)
    {
        for (Rule const& rule : rules)
            if (rule.BossEntry == bossEntry && Holds(rule, healthPct, due))
                return &rule;
        return nullptr;
    }

    /// Of the rules for the same cast as the one `Pick` finds, those with the shortest lead that holds, the first whose spot is
    /// clear: \a clearYd(x, y), the yards from there to the nearest creature nobody can stand by, is at least \a needYd. The rule at (\a heldX, \a heldY) keeps its
    /// place while its spot is clear; when no spot is, the clearest is taken. With one rule \a clearYd is not asked.
    template <typename ClearYd>
    Rule const* PickClear(std::vector<Rule> const& rules, uint32 bossEntry, float healthPct, std::vector<CastDue> const& due,
        ClearYd const& clearYd, float needYd, float heldX, float heldY)
    {
        Rule const* const first = Pick(rules, bossEntry, healthPct, due);
        if (!first)
            return nullptr;
        std::vector<Rule const*> same;
        uint32 leadMs = first->LeadMs;
        for (Rule const& rule : rules)
            if (rule.BossEntry == bossEntry && rule.CastSpell == first->CastSpell && Holds(rule, healthPct, due))
            {
                same.push_back(&rule);
                leadMs = std::min(leadMs, rule.LeadMs);
            }
        std::erase_if(same, [leadMs](Rule const* rule) { return rule->LeadMs != leadMs; });
        if (same.size() < 2)
            return same.front();
        std::stable_partition(same.begin(), same.end(), [heldX, heldY](Rule const* rule) { return rule->X == heldX && rule->Y == heldY; });
        Rule const* best = nullptr;
        float bestYd = 0.0f;
        for (Rule const* const rule : same)
        {
            float const yards = clearYd(rule->X, rule->Y);
            if (yards >= needYd)
                return rule;
            if (!best || yards > bestYd)
            {
                best = rule;
                bestYd = yards;
            }
        }
        return best;
    }

    /// Whether the rules of \a bossEntry read the boss's casts.
    inline bool ReadsCasts(std::vector<Rule> const& rules, uint32 bossEntry)
    {
        return std::any_of(rules.begin(), rules.end(), [bossEntry](Rule const& rule) { return rule.BossEntry == bossEntry && rule.CastSpell; });
    }

    /// Whether the boss comes along when its tank walks to a spot: it chases its tank and is not rooted. One in the middle of a cast stands
    /// until the cast is over, which only a spot for a cast does not wait for.
    inline bool Follows(bool rooted, bool chases, bool casting, bool spotForCast)
    {
        return !rooted && chases && (!casting || spotForCast);
    }

    /// The rule whose spot is nearest (\a x, \a y) within \a yards; null when none is.
    inline Rule const* SpotNear(std::vector<Rule> const& rules, float x, float y, float yards)
    {
        Rule const* best = nullptr;
        float bestSq = yards * yards;
        for (Rule const& rule : rules)
            if (float const sq = (rule.X - x) * (rule.X - x) + (rule.Y - y) * (rule.Y - y); sq <= bestSq)
            {
                best = &rule;
                bestSq = sq;
            }
        return best;
    }
}

#endif
