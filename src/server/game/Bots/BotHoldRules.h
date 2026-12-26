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

#ifndef TRINITYCORE_BOT_HOLD_RULES_H
#define TRINITYCORE_BOT_HOLD_RULES_H

#include "Define.h"
#include <algorithm>
#include <cstddef>
#include <vector>

/// The decisions of the hold lane (`BotHoldOrders`) on plain values, so they are tested offline: which member puts a creature
/// under a long crowd control while the party does something beside it.
namespace BotHoldRules
{
    /// The share of its duration a crowd control lasts at a diminishing returns level (0: the first).
    constexpr uint32 DiminishedMs(uint32 fullMs, uint32 level)
    {
        return level == 0 ? fullMs : level == 1 ? fullMs / 2 : level == 2 ? fullMs / 4 : 0;
    }

    /// One ability of one member against the creature.
    struct Candidate
    {
        bool RealPlayer = false;
        bool Alive = true;
        bool Controlled = false;        // stunned, feared, confused, ...
        bool Puller = false;            // it draws and holds the pack
        bool Healer = false;
        bool MemberFights = false;
        bool CalmMember = false;        // the ability needs its caster out of combat (Sap, by its Stealth)
        bool CalmTarget = false;        // the ability needs its target out of combat (Sap)
        bool TypeFits = true;           // the creature type is one the ability takes
        bool Immune = false;            // a mechanic, school or spell immunity
        bool Shields = false;           // the held creature takes no damage (Banish), so none ends the control
        bool CanHide = true;            // it is in, or can enter, the Stealth the ability needs
        uint32 ReadyMs = 0;             // the cooldown left
        uint32 CastMs = 0;
        uint32 HoldMs = 0;              // how long it lasts now, diminishing returns counted
        float Yd = 0.0f;                // the way to the creature
        float RangeYd = 0.0f;
        float YardsPerSec = 7.0f;
    };

    /// The creature: it fights somebody, or a periodic damage effect on it would break the control at its next tick.
    struct Quarry
    {
        bool Fights = false;
        bool Burning = false;
    };

    /// What the control is for: it lasts \a NeedMs at least, and stands within \a BoundMs. \a AmidDamage: the party's area
    /// damage falls round the creature all the while.
    struct Purpose
    {
        uint32 NeedMs = 0;
        uint32 BoundMs = 0;
        bool AmidDamage = false;
    };

    /// When the control stands: the walk into range, or the rest of the cooldown when that is longer, and the cast.
    constexpr uint32 LandsMs(Candidate const& of)
    {
        float const yd = of.Yd > of.RangeYd ? of.Yd - of.RangeYd : 0.0f;
        uint32 const walk = uint32(yd / (of.YardsPerSec > 1.0f ? of.YardsPerSec : 1.0f) * 1000.0f);
        return (walk > of.ReadyMs ? walk : of.ReadyMs) + of.CastMs;
    }

    enum class Miss : uint8 { None, NotOrdered, Dead, Controlled, Type, Immune, Burning, Combat, Hidden, Late, Short };
    constexpr char const* MissName(Miss miss)
    {
        switch (miss)
        {
            case Miss::None:       return "none";
            case Miss::NotOrdered: return "not_ordered";
            case Miss::Dead:       return "dead";
            case Miss::Controlled: return "controlled";
            case Miss::Type:       return "creature_type";
            case Miss::Immune:     return "immune";
            case Miss::Burning:    return "periodic_damage";
            case Miss::Combat:     return "combat";
            case Miss::Hidden:     return "no_stealth";
            case Miss::Late:       return "late";
            case Miss::Short:      return "short";
        }
        return "unknown";
    }

    /// Why \a of cannot hold the creature, `None` when it can.
    constexpr Miss MissOf(Candidate const& of, Quarry const& quarry, Purpose const& purpose)
    {
        if (of.RealPlayer)
            return Miss::NotOrdered;
        if (!of.Alive)
            return Miss::Dead;
        if (of.Controlled)
            return Miss::Controlled;
        if (!of.TypeFits)
            return Miss::Type;
        if (of.Immune || !of.HoldMs)
            return Miss::Immune;
        if (!of.Shields && (quarry.Burning || purpose.AmidDamage))
            return Miss::Burning;
        if ((of.CalmMember && of.MemberFights) || (of.CalmTarget && quarry.Fights))
            return Miss::Combat;
        if (!of.CanHide)
            return Miss::Hidden;
        if (of.HoldMs < purpose.NeedMs)
            return Miss::Short;
        return LandsMs(of) > purpose.BoundMs ? Miss::Late : Miss::None;
    }

    /// The order members are asked in: the damage dealers, the healer (its heals wait), the puller last (it has the pack).
    constexpr uint8 RankOf(Candidate const& of)
    {
        return of.Puller ? 2 : of.Healer ? 1 : 0;
    }

    /// Two controls this close to each other stand at the same time: the longer one is taken.
    constexpr uint32 SAME_TIME_MS = 500;
    /// A control that needs its target out of combat starts no fight with it: it may stand this much later than one that does.
    constexpr uint32 CALM_LATER_MS = 2000;

    /// The index of the candidate that holds the creature, `candidates.size()` for none: the first rank that has one, the
    /// one that stands first, the one that starts no fight and then the longer one among equals.
    inline std::size_t Pick(std::vector<Candidate> const& candidates, Quarry const& quarry, Purpose const& purpose)
    {
        std::size_t best = candidates.size();
        for (std::size_t i = 0; i < candidates.size(); ++i)
        {
            Candidate const& of = candidates[i];
            if (MissOf(of, quarry, purpose) != Miss::None)
                continue;
            if (best == candidates.size())
            {
                best = i;
                continue;
            }
            Candidate const& than = candidates[best];
            if (RankOf(of) != RankOf(than))
            {
                if (RankOf(of) < RankOf(than))
                    best = i;
                continue;
            }
            uint32 const lands = LandsMs(of), other = LandsMs(than);
            if (of.CalmTarget != than.CalmTarget && lands < other + CALM_LATER_MS && other < lands + CALM_LATER_MS)
            {
                if (of.CalmTarget)
                    best = i;
                continue;
            }
            if (lands + SAME_TIME_MS < other || (lands < other + SAME_TIME_MS && of.HoldMs > than.HoldMs))
                best = i;
        }
        return best;
    }

    /// Whether a held creature is left alone by an area of \a radiusYd round a point \a yd away: any damage ends its control.
    constexpr bool AreaSpares(float yd, float radiusYd, float reachYd, float marginYd)
    {
        return yd > radiusYd + reachYd + marginYd;
    }

    /// An add the encounter's policy has the party strike before the boss.
    struct Add
    {
        float X = 0.0f;
        float Y = 0.0f;
        float BossYd = 0.0f;
        float HealthPct = 100.0f;
        bool Stands = true;             // it neither walks nor is moved
        bool Done = false;              // it is held, a control for it is on its way, or it has been held before
    };
    /// Two adds this far apart are not struck by one area, so the second lives as long again as the first.
    constexpr float ADDS_APART_YD = 8.0f;
    /// An add below this share of its health dies about as soon as the control stands.
    constexpr float ADD_HOLD_MIN_PCT = 60.0f;

    /// Which add the party holds while it strikes another: the one farthest from the boss, when a second one nearer the boss
    /// stands apart from it, so the first is struck beside the boss. `adds.size()` for none, and while one is held already.
    inline std::size_t AddToHold(std::vector<Add> const& adds)
    {
        std::size_t far = adds.size();
        for (std::size_t i = 0; i < adds.size(); ++i)
        {
            if (adds[i].Done)
                return adds.size();
            if (far == adds.size() || adds[i].BossYd > adds[far].BossYd)
                far = i;
        }
        if (far == adds.size() || !adds[far].Stands || adds[far].HealthPct < ADD_HOLD_MIN_PCT)
            return adds.size();
        bool const another = std::any_of(adds.begin(), adds.end(), [&far = adds[far]](Add const& add)
            { return &add != &far && (add.X - far.X) * (add.X - far.X) + (add.Y - far.Y) * (add.Y - far.Y) >= ADDS_APART_YD * ADDS_APART_YD; });
        return another ? far : adds.size();
    }

    /// What became of a control asked for: it is coming, it stands long enough for what is left to do, or it is over.
    enum class Stand : uint8 { Coming, Held, Over };
    constexpr Stand StandOf(bool open, bool auraOn, uint32 leftMs, uint32 needMs)
    {
        if (auraOn)
            return leftMs >= needMs ? Stand::Held : Stand::Over;
        return open ? Stand::Coming : Stand::Over;
    }
}

#endif // TRINITYCORE_BOT_HOLD_RULES_H
