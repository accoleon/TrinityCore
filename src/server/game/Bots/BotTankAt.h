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
#include <cmath>
#include <optional>
#include <utility>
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

    /// Whether the boss is held beside an add of the encounter that fights from where it stands: one that still fights keeps it there through
    /// the casts that have a spot of their own, so it dies sooner and the party is near what it leaves. The place of a dead one is held only
    /// until such a spot is due.
    constexpr bool StaysBeside(bool spotForCast, bool addFights) { return addFights || !spotForCast; }

    /// The creatures carried to a boss that fight beside him.
    enum class Carried : uint8 { None, Away, There };

    /// How the fight with a boss opens for its tank: with creatures carried to him it keeps its place, and the boss and they come to it. A spot
    /// waits until they have, at most `OPENING_MS` after his first blow; from then on they go wherever the tank goes.
    struct Opening
    {
        static constexpr uint32 OPENING_MS = 10000;
        bool Over = false;

        /// Whether the tank keeps its place \a sinceMs after the first blow. A pack at a tank the boss has not reached (\a bossThere) is still on its
        /// way: the tank struck him from afar, or runs ahead of it.
        bool Keeps(uint32 sinceMs, Carried pack, bool bossThere)
        {
            Over = Over || pack == Carried::None || (pack == Carried::There && bossThere) || sinceMs >= OPENING_MS;
            return !Over;
        }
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

    /// An add of the encounter that fights from where it stands, and the damage dealers on it.
    struct StillAdd
    {
        float X = 0.0f;
        float Y = 0.0f;
        uint32 Fighters = 0;
    };

    /// The add the tank brings its boss to: the one most damage dealers fight, of equals the one nearest (\a x, \a y); -1 with none.
    inline int32 PickStillAdd(std::vector<StillAdd> const& adds, float x, float y)
    {
        int32 best = -1;
        for (std::size_t i = 0; i < adds.size(); ++i)
        {
            auto const yards = [x, y](StillAdd const& add) { return std::hypot(add.X - x, add.Y - y); };
            if (best < 0 || adds[i].Fighters > adds[best].Fighters
                || (adds[i].Fighters == adds[best].Fighters && yards(adds[i]) < yards(adds[best])))
                best = int32(i);
        }
        return best;
    }

    /// Where a boss that follows its tank to \a spot comes to stand: \a standYd from it on the straight way, or where it is.
    inline std::pair<float, float> BossEnd(std::pair<float, float> boss, std::pair<float, float> spot, float standYd)
    {
        float const yards = std::hypot(boss.first - spot.first, boss.second - spot.second);
        if (yards <= standYd)
            return boss;
        float const share = standYd / yards;
        return { spot.first + (boss.first - spot.first) * share, spot.second + (boss.second - spot.second) * share };
    }

    /// The boss counts as beside an add within this.
    inline constexpr float BesideYd = 5.0f;

    /// Where the tank stands to bring its \a boss beside \a add, so that one area holds both: of the spots round the add and the tank's own
    /// place, \a usable ones only, that with the boss's way short of `BesideYd` and the tank's walk smallest together. None when none is usable.
    template <typename Usable>
    std::optional<std::pair<float, float>> BesideSpot(std::pair<float, float> boss, std::pair<float, float> tank, std::pair<float, float> add,
        float standYd, Usable const& usable)
    {
        constexpr float RingStepYd = 2.0f;
        constexpr uint32 Rings = 3;
        constexpr uint32 Bearings = 16;
        // A yard the boss lacks counts for this many yards of walk.
        constexpr float ApartWeight = 4.0f;
        std::optional<std::pair<float, float>> best;
        float bestCost = 0.0f;
        auto const weigh = [&](std::pair<float, float> spot)
        {
            auto const [endX, endY] = BossEnd(boss, spot, standYd);
            float const cost = ApartWeight * std::max(std::hypot(endX - add.first, endY - add.second) - BesideYd, 0.0f)
                + std::hypot(spot.first - tank.first, spot.second - tank.second);
            if ((best && cost >= bestCost) || !usable(spot.first, spot.second))
                return;
            best = spot;
            bestCost = cost;
        };
        weigh(tank);
        weigh(add);
        for (uint32 ring = 1; ring <= Rings; ++ring)
            for (uint32 i = 0; i < Bearings; ++i)
            {
                float const angle = float(i) * 2.0f * float(M_PI) / float(Bearings);
                weigh({ add.first + float(ring) * RingStepYd * std::cos(angle), add.second + float(ring) * RingStepYd * std::sin(angle) });
            }
        return best;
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
