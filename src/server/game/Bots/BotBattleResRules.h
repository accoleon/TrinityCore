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

#ifndef TRINITYCORE_BOT_BATTLE_RES_RULES_H
#define TRINITYCORE_BOT_BATTLE_RES_RULES_H

#include "Define.h"

/// Which death gets a battle resurrection charge, and when a raised member stands up (`BotRotationMgr::PlanBattleResOrders`), on plain values.
namespace BotBattleResRules
{
    enum class Role : uint8 { Tank, Healer, Damage };

    /// `Raise`: a charge now. `Wait`: the charge is looked at again. `Keep`: the charge stays for a tank or healer. `Lost`: the fight is
    /// lost, a member raised in it dies again.
    enum class Call : uint8 { Raise, Wait, Keep, Lost };
    constexpr char const* CallName(Call call)
    {
        switch (call)
        {
            case Call::Raise: return "raise";
            case Call::Wait:  return "wait";
            case Call::Keep:  return "keep";
            case Call::Lost:  return "lost";
        }
        return "?";
    }

    struct Death
    {
        Role Who = Role::Damage;
        bool Encounter = false;         // a boss encounter: nobody runs back into it
        uint32 Charges = 0;
        uint32 NextChargeMs = 0;        // until the next one (0: none comes)
        uint32 DeadMs = 0;
        uint32 Members = 0;             // the party's members on the map, and those alive
        uint32 Living = 0;
        bool TankLives = false;
        bool KeyMemberLow = false;      // a living tank or healer is below `KEY_LOW_PCT`
        bool KeyMemberDead = false;     // another dead member is a tank or healer
        float RunBackSec = -1.0f;       // the dead member's way back from the entrance (< 0: not known)
        float FightLeftSec = -1.0f;     // until the creatures of the fight are dead at the party's damage now (< 0: not known)
    };

    constexpr float KEY_LOW_PCT = 35.0f;
    /// A damage dealer waits this long: a hit that kills one often kills the tank or the healer in the next second.
    constexpr uint32 DAMAGE_WAIT_MS = 1500;
    /// The last charge goes to a damage dealer when the next one comes within this.
    constexpr uint32 NEXT_CHARGE_NEAR_MS = 120000;
    /// A damage dealer back at the fight within this costs no last charge.
    constexpr float RUN_BACK_SEC = 30.0f;
    /// A fight over within this ends before a raised damage dealer adds to it; the resurrection after the fight costs nothing.
    constexpr float FIGHT_ENDS_SEC = 12.0f;

    /// Fewer than half the party stands and none of them is a tank: what is raised there dies before the creatures do.
    constexpr bool FightLost(uint32 members, uint32 living, bool tankLives) { return !tankLives && living * 2 < members; }

    constexpr Call CallOf(Death const& d)
    {
        if (FightLost(d.Members, d.Living, d.TankLives))
            return Call::Lost;
        if (d.Who != Role::Damage)
            return Call::Raise;
        if (d.DeadMs < DAMAGE_WAIT_MS)
            return Call::Wait;
        if (d.FightLeftSec >= 0.0f && d.FightLeftSec < FIGHT_ENDS_SEC)
            return Call::Keep;
        if (d.Charges > 1)
            return Call::Raise;
        // The last charge is the dead tank's or healer's, also while its corpse cannot be raised yet.
        if (d.KeyMemberDead)
            return Call::Keep;
        if (d.KeyMemberLow)
            return Call::Wait;
        if (d.Encounter || (d.NextChargeMs && d.NextChargeMs <= NEXT_CHARGE_NEAR_MS))
            return Call::Raise;
        return d.RunBackSec >= 0.0f && d.RunBackSec <= RUN_BACK_SEC ? Call::Keep : Call::Raise;
    }

    /// The order the raisers are asked in: a spell cast at once first (the raiser loses one global cooldown), then a damage dealer, the healer
    /// and the tank, whose cast time costs heals or the creatures' hold.
    constexpr uint32 RaiserRank(Role role, uint32 castMs)
    {
        uint32 const byRole = role == Role::Damage ? 0 : role == Role::Healer ? 1 : 2;
        return (castMs ? 3 : 0) + byRole;
    }

    /// Whether the raiser stays in a form that refuses the spell (`SpellInfo::CheckShapeshift`, no aura of the form lifting it): a tank with
    /// \a attackers on it holds them with the armor and the health of its form. Another member, or a tank nothing attacks, leaves the form for the cast.
    constexpr bool KeepsForm(Role role, bool formRefuses, uint32 attackers) { return role == Role::Tank && formRefuses && attackers; }

    /// A raiser that is to walk until the corpse is in its reach, when no other one has it there.
    struct Walk
    {
        Role Raiser = Role::Damage;
        bool Attacked = false;          // a creature is on it
        bool UnderWay = false;          // it walks already
        float Yd = 0.0f;                // its way
        float TankYd = 0.0f;            // from the way's end to the living tank (0: none lives)
        float LowestPct = 100.0f;       // the lowest living member
        float FightLeftSec = -1.0f;     // as `Death::FightLeftSec`
    };
    constexpr float WALK_MAX_YD = 45.0f;
    constexpr float WALK_YD_S = 7.0f;
    /// A walk not done within this is given up; one given up or turned back is asked again after the second.
    constexpr uint32 WALK_MAX_MS = 12000;
    constexpr uint32 WALK_AGAIN_MS = 15000;
    /// The healer goes with everyone above the first and turns back below the second. It goes to a place within its reach of the tank, and turns
    /// back when the tank has moved farther than the last from it: the walk and the cast are over before the tank needs it there.
    constexpr float WALK_HEALER_PCT = 65.0f;
    constexpr float WALK_HEALER_BACK_PCT = 40.0f;
    constexpr float WALK_HEALER_TANK_YD = 38.0f;
    constexpr float WALK_HEALER_TANK_BACK_YD = 46.0f;

    /// The tank never leaves the creatures it holds; the fight must outlast the way there and back.
    constexpr bool WalksToCorpse(Walk const& w)
    {
        if (w.Raiser == Role::Tank || w.Attacked || w.Yd > WALK_MAX_YD)
            return false;
        if (w.FightLeftSec >= 0.0f && w.FightLeftSec < FIGHT_ENDS_SEC + (w.UnderWay ? 0.0f : 2.0f * w.Yd / WALK_YD_S))
            return false;
        return w.Raiser != Role::Healer
            || (w.LowestPct >= (w.UnderWay ? WALK_HEALER_BACK_PCT : WALK_HEALER_PCT) && w.TankYd <= (w.UnderWay ? WALK_HEALER_TANK_BACK_YD : WALK_HEALER_TANK_YD));
    }

    /// A cast order whose raiser casts no more and whose target has no request this long after it began was interrupted.
    constexpr uint32 INTERRUPTED_MS = 700;
    constexpr bool Interrupted(bool raiserCasts, bool requested, bool alive, uint32 sinceFiredMs)
    {
        return !raiserCasts && !requested && !alive && sinceFiredMs >= INTERRUPTED_MS;
    }

    /// A raiser whose order failed on this death is asked again after this.
    constexpr uint32 RAISER_AGAIN_MS = 5000;

    /// Whether the raised member accepts now. A tank stands up at once. Another waits, up to `ACCEPT_WAIT_MS`, while creatures nobody
    /// tanks fight within `CORPSE_CLEAR_YD` of its corpse.
    constexpr float CORPSE_CLEAR_YD = 10.0f;
    constexpr uint32 ACCEPT_WAIT_MS = 5000;
    /// A raised member's first heal lands within this; strikes that take its raised health before that kill it again.
    constexpr float FIRST_HEAL_SEC = 2.0f;
    /// It waits this long for them to end: the request lasts a minute.
    constexpr uint32 STRUCK_WAIT_MS = 25000;

    /// Whether a member that stands up with \a raisedPct of its health lives through what strikes the living members round it, \a lossPctPerSec.
    constexpr bool OutlivesStrikes(float raisedPct, float lossPctPerSec) { return raisedPct > lossPctPerSec * FIRST_HEAL_SEC; }

    /// What lies over the corpse: a strike that is announced for a moment (a cast area, a missile's point, a circle round a member), or an area
    /// that hurts for as long as it lies there.
    enum class Over : uint8 { Nothing, Strike, Ground };

    /// Whether the member stays down for it, whatever its role: a strike is over soon, so it waits as long as for the strikes on the party;
    /// ground may outlast the request, so it waits `ACCEPT_WAIT_MS` and walks out of it then.
    constexpr bool HoldsForStrike(Over over, uint32 requestedMs)
    {
        return over == Over::Strike ? requestedMs < STRUCK_WAIT_MS : over == Over::Ground && requestedMs < ACCEPT_WAIT_MS;
    }

    constexpr bool Accepts(Role role, uint32 looseNear, bool tankLives, uint32 requestedMs, bool outlives = true, Over over = Over::Nothing)
    {
        if (HoldsForStrike(over, requestedMs))
            return false;
        if (!outlives && requestedMs < STRUCK_WAIT_MS)
            return false;
        return role == Role::Tank || tankLives || !looseNear || requestedMs >= ACCEPT_WAIT_MS;
    }
}

#endif // TRINITYCORE_BOT_BATTLE_RES_RULES_H
