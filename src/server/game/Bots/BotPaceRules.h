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

#ifndef TRINITYCORE_BOT_PACE_RULES_H
#define TRINITYCORE_BOT_PACE_RULES_H

#include "Define.h"

/// Pure rules of the pace lane (`BotPaceOrders`): which movement ability a member spends on a walk between two pulls.
namespace BotPaceRules
{
    /// What an ability is kept for: a fight that can use it finds it ready.
    enum class Kept : uint8 { None, Fight, Boss };

    /// A row of `bot_walk_pace`.
    struct Ability
    {
        float MinYd = 0.0f;        // the least walk left it is spent on
        Kept For = Kept::None;
        uint32 NeedMs = 0;         // how long into that fight it may come back
        int32 ChargesKept = 0;     // the charges the next fight finds
        bool Jump = false;         // a dash, teleport or leap
        bool Group = false;        // it speeds up the members beside its caster
    };

    /// The cooldown the ability starts; \a Charges below 0: it has none.
    struct Clock
    {
        uint32 CooldownMs = 0;
        int32 Charges = -1;
        int32 MaxCharges = 0;
        uint32 RechargeMs = 0;
    };

    /// The member's walk. \a FarthestYd: from the tank to its farthest living member; \a Beside of \a Others: the other members
    /// near enough to the caster for its group speed.
    struct Walk
    {
        bool Tank = false;
        float LeftYd = 0.0f;
        float FarthestYd = 0.0f;
        uint32 Beside = 0;
        uint32 Others = 0;
        bool TankBeside = false;
        uint32 FightMs = 0;        // until the next fight
        uint32 BossMs = 0;         // until the next boss
        bool Gathers = false;      // the tank walks out to the first creature of its next pull, nothing drawn yet
        bool SpedUp = false;       // another speed effect carries the member already
    };

    /// The tank spends nothing while a member is this far behind it.
    constexpr float PARTY_LAG_YD = 30.0f;

    /// The least walk to a pull's first creature a speed ability is spent on: with less of it left the ability waits for the walk with
    /// the drawn creatures, on a longer one nobody fights until the tank is there.
    constexpr float GATHER_OUT_YD = 60.0f;
    /// The run speed rate from which a member counts as sped up: a form's own speed is below it.
    constexpr float SPED_UP_RATE = 1.34f;

    enum class Use : uint8 { Yes, Short, PartyLags, Alone, Kept, ChargesKept, SpedUp };

    constexpr Use Decide(Ability const& ability, Clock const& clock, Walk const& walk)
    {
        if (walk.LeftYd < ability.MinYd)
            return Use::Short;
        if (walk.SpedUp && !ability.Jump)
            return Use::SpedUp;
        // The gather's own pace spends the dashes (`BotGatherKit::DashPace`).
        if (walk.Gathers && ability.Jump)
            return Use::Kept;
        if (walk.Gathers && walk.LeftYd < GATHER_OUT_YD)
            return Use::Short;
        if (walk.Tank && !ability.Group && walk.FarthestYd > PARTY_LAG_YD)
            return Use::PartyLags;
        if (ability.Group && (!walk.TankBeside || walk.Beside * 2 < walk.Others))
            return Use::Alone;
        if (clock.Charges >= 0 && clock.MaxCharges > 0)
        {
            int32 const back = clock.Charges - 1 + (clock.RechargeMs ? int32(walk.FightMs / clock.RechargeMs) : 0);
            int32 const kept = ability.ChargesKept < clock.MaxCharges ? ability.ChargesKept : clock.MaxCharges - 1;
            return back < kept ? Use::ChargesKept : Use::Yes;
        }
        if (ability.For == Kept::Fight && clock.CooldownMs > walk.FightMs + ability.NeedMs)
            return Use::Kept;
        if (ability.For == Kept::Boss && clock.CooldownMs > walk.BossMs + ability.NeedMs)
            return Use::Kept;
        return Use::Yes;
    }
}

#endif // TRINITYCORE_BOT_PACE_RULES_H
