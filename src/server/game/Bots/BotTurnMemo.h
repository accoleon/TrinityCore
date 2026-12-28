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

#ifndef TRINITY_BOTTURNMEMO_H
#define TRINITY_BOTTURNMEMO_H

#include "Player.h"
#include <array>

/// One turn of a bot (`BotAI::UpdateAI`) or of an instance controller. The creatures of a map update between two players' turns and none does within
/// one, so an answer is kept for the open turn alone, never for the tick. What the bot's own acts change within its turn is compared at every reading.
namespace BotTurnMemo
{
    inline thread_local uint64 t_turn = 0;      // the open turn, 0 for none
    inline thread_local uint64 t_turns = 0;

    class Scope
    {
    public:
        Scope() : _outer(t_turn) { t_turn = ++t_turns; }
        ~Scope() { t_turn = _outer; }
        Scope(Scope const&) = delete;
        Scope& operator=(Scope const&) = delete;

    private:
        uint64 _outer;
    };

    /// `IsValidAttackTarget`, asked once a turn for a pair as long as nothing it reads that a cast can change differs. A target that hides is asked
    /// about every time: whether it is detected follows distance and facing.
    inline bool MayAttack(Player const* bot, Unit const* target)
    {
        struct State
        {
            Player const* Bot = nullptr;
            Unit const* Target = nullptr;
            Map const* BotMap = nullptr;
            Map const* TargetMap = nullptr;
            uint32 BotFlags = 0, BotPlayerFlags = 0, BotFaction = 0;
            uint32 Flags = 0, Flags2 = 0, Flags3 = 0, Faction = 0;
            bool BotAlive = false, Alive = false, Unattackable = false, SamePhase = false;
            bool operator==(State const&) const = default;
        };
        struct Slot { uint64 Turn = 0; State Asked; bool Answer = false; };

        if (!t_turn || target->m_stealth.GetFlags() || target->m_invisibility.GetFlags() || bot->m_invisibility.GetFlags())
            return bot->IsValidAttackTarget(target);

        State const now{ bot, target, bot->FindMap(), target->FindMap(), *bot->m_unitData->Flags, *bot->m_playerData->PlayerFlags, bot->GetFaction(),
            *target->m_unitData->Flags, *target->m_unitData->Flags2, *target->m_unitData->Flags3, target->GetFaction(),
            bot->IsAlive(), target->IsAlive(), target->HasUnitState(UNIT_STATE_UNATTACKABLE), bot->GetPhaseShift().CanSee(target->GetPhaseShift()) };
        thread_local std::array<Slot, 64> slots;
        Slot& slot = slots[(reinterpret_cast<std::uintptr_t>(target) >> 6) % slots.size()];
        if (slot.Turn != t_turn || slot.Asked != now)
        {
            bool const answer = bot->IsValidAttackTarget(target);
            slot = { t_turn, now, answer };
        }
        return slot.Answer;
    }
}

#endif
