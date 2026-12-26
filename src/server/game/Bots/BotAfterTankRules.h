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

#ifndef TRINITYCORE_BOT_AFTER_TANK_RULES_H
#define TRINITYCORE_BOT_AFTER_TANK_RULES_H

#include "Define.h"
#include <algorithm>
#include <cstddef>
#include <vector>

/// What each member does from the tank's death until a tank stands again, the creatures are dead or the wipe is called
/// (`BotAfterTankOrders`), on plain values.
namespace BotAfterTankRules
{
    /// `Hold`: takes the creatures with its defensives. `Raise`: casts the battle resurrection. `Drop`: gives its threat away. `Away`: walks from
    /// the creatures. `Fight`: goes on with its rotation.
    enum class Task : uint8 { None, Hold, Raise, Drop, Away, Fight };
    constexpr char const* TaskName(Task task)
    {
        switch (task)
        {
            case Task::None:  return "none";
            case Task::Hold:  return "hold";
            case Task::Raise: return "raise";
            case Task::Drop:  return "drop";
            case Task::Away:  return "away";
            case Task::Fight: return "fight";
        }
        return "?";
    }

    struct Member
    {
        bool Alive = true;
        bool Healer = false;
        bool Melee = false;
        bool Raiser = false;            // holds an open battle resurrection order
        bool Defensive = false;         // a defensive of its own is ready or stands
        bool Drops = false;             // a spell that gives its threat away is ready
        float Toughness = 0.0f;         // the physical damage it takes to kill it now: its health against its armor
        uint32 OnIt = 0;                // the creatures that walk and attack it
        float NearestYd = 100.0f;       // the nearest creature of the fight that walks
        bool Out = false;               // it walked away and has not come back into the creatures' reach since
    };

    constexpr float DEFENSIVE_WEIGHT = 2.0f;
    /// The holder stays the holder unless another is this much better.
    constexpr float HOLDER_KEEP = 1.3f;
    constexpr float AWAY_YD = 10.0f;
    constexpr float AWAY_CLEAR_YD = 18.0f;

    /// The one the creatures already turned to takes them without a taunt: each is worth this much more, up to four.
    constexpr float ON_IT_WEIGHT = 0.25f;

    constexpr float HoldValue(Member const& m)
    {
        return m.Toughness * (m.Defensive ? DEFENSIVE_WEIGHT : 1.0f) * (1.0f + ON_IT_WEIGHT * float(m.OnIt < 4 ? m.OnIt : 4));
    }

    /// The member that holds the creatures: the one hardest to kill with its defensives, neither the healer nor the raiser while another
    /// lives; the healer never, the raiser as the last. -1: nobody.
    inline int32 HolderOf(std::vector<Member> const& members, int32 current)
    {
        int32 best = -1;
        auto const before = [&](Member const& a, Member const& b)
        {
            return a.Raiser != b.Raiser ? !a.Raiser : HoldValue(a) > HoldValue(b);
        };
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i].Alive && !members[i].Healer && (best < 0 || before(members[i], members[best])))
                best = int32(i);
        if (best >= 0 && current >= 0 && std::size_t(current) < members.size())
        {
            Member const& now = members[current];
            if (now.Alive && !now.Healer && now.Raiser == members[best].Raiser && HoldValue(now) * HOLDER_KEEP >= HoldValue(members[best]))
                return current;
        }
        return best;
    }

    /// \a holds: another member holds the creatures, so a threat drop hands them to it.
    constexpr Task TaskOf(Member const& m, bool holder, bool holds)
    {
        if (!m.Alive)
            return Task::None;
        if (m.Raiser)
            return Task::Raise;
        if (holder)
            return Task::Hold;
        if (m.OnIt && m.Drops && holds)
            return Task::Drop;
        // A melee member with nothing on it, or with a defensive for what is, strikes on; another one that is attacked, and everyone who
        // fights from range, leaves the creatures' reach.
        if ((m.OnIt && !(m.Melee && m.Defensive)) || (!m.Melee && m.NearestYd < (m.Out ? AWAY_CLEAR_YD : AWAY_YD)))
            return Task::Away;
        return Task::Fight;
    }

    struct Hope
    {
        uint32 Members = 0;
        uint32 Living = 0;
        bool HealerLives = false;
        bool Raise = false;             // a charge and a raiser that can cast it now, or a cast or request under way
        float FightLeftSec = -1.0f;     // as `BotBattleResRules::Death::FightLeftSec`
    };
    constexpr float ENDS_SOON_SEC = 6.0f;

    /// Whether the wipe is called before the last members die: no tank, no healer, nobody to raise either and the creatures are not about to
    /// die. The dead then stay down until the revival point is clear, and nobody runs back into the fight alone.
    constexpr bool CallsWipe(Hope const& h)
    {
        if (h.Members < 3 || h.HealerLives || h.Raise)
            return false;
        return !(h.FightLeftSec >= 0.0f && h.FightLeftSec <= ENDS_SOON_SEC);
    }

    constexpr float LAST_FIGHT_SEC = 90.0f;
    constexpr uint32 LAST_ALONE_MS = 10000;

    /// Whether the last living member of a boss fight lets the boss kill it: nobody can be raised, the dead cannot come back before the fight
    /// ends, and alone it needs longer than the way back and a new pull take. \a aloneMs: since the others are dead, until when the kill time
    /// still counts their damage.
    constexpr bool LastLetsGo(Hope const& h, bool boss, uint32 aloneMs)
    {
        return boss && h.Members >= 3 && h.Living == 1 && !h.Raise && aloneMs >= LAST_ALONE_MS && h.FightLeftSec > LAST_FIGHT_SEC;
    }

    /// Whether it still does, once it did: until somebody can be raised or the boss is about to die after all.
    constexpr bool LastStillLetsGo(Hope const& h, bool boss) { return boss && h.Living == 1 && !h.Raise && !(h.FightLeftSec >= 0.0f && h.FightLeftSec <= ENDS_SOON_SEC); }

    /// The party's kill time of the fight from the damage its creatures took over the last seconds; -1 before it is measured.
    struct Pace
    {
        float DamagePerSec = 0.0f;
        void Note(float damage, float seconds)
        {
            if (seconds <= 0.0f)
                return;
            float const share = std::min(1.0f, seconds / 4.0f);
            DamagePerSec += (damage / seconds - DamagePerSec) * share;
        }
        float LeftSec(float health) const { return DamagePerSec > 0.0f ? health / DamagePerSec : -1.0f; }
    };

    /// A member a creature attacks casts one defensive of its own at a time, whatever its task; the raiser too, its cast goes on.
    constexpr bool Shields(uint32 onIt, bool stands) { return onIt && !stands; }

    /// A raised member's own defensive is cast in its first seconds, once a creature is on it or near: it stands up with part of its health.
    constexpr uint32 RAISED_MS = 6000;
    constexpr bool RaisedShields(uint32 raisedForMs, bool tank, uint32 onIt, float nearestYd, float healthPct)
    {
        return raisedForMs <= RAISED_MS && (onIt || (tank && nearestYd <= AWAY_YD)) && healthPct < 85.0f;
    }
}

#endif // TRINITYCORE_BOT_AFTER_TANK_RULES_H
