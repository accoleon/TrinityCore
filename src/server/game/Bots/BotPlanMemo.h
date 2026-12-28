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

#ifndef TRINITY_BOTPLANMEMO_H
#define TRINITY_BOTPLANMEMO_H

#include "Define.h"
#include <array>
#include <functional>

class Player;

/// What a player's spell is worth to the planners of an instance controller, asked once in one planning. A planner orders and casts nothing, so
/// no spell modifier, aura, item or specialization of a member changes while a `Scope` is open; nothing is kept past it.
namespace BotPlanMemo
{
    inline thread_local uint64 t_planning = 0;      // the open planning, 0 for none
    inline thread_local uint64 t_plannings = 0;

    class Scope
    {
    public:
        Scope() : _owner(!t_planning) { if (_owner) t_planning = ++t_plannings; }
        ~Scope() { if (_owner) t_planning = 0; }
        Scope(Scope const&) = delete;
        Scope& operator=(Scope const&) = delete;

    private:
        bool _owner;
    };

    /// The answer of \a ask for \a key of \a player, kept for the open planning; asked at every call without one. \a Question tells the
    /// kinds of answers apart.
    template <class Question, class Ask>
    auto Of(Player const* player, uint64 key, Ask&& ask) -> decltype(ask())
    {
        using Answer = decltype(ask());
        struct Slot
        {
            uint64 Planning = 0;
            uint64 Key = 0;
            Player const* Who = nullptr;
            Answer Kept{};
        };
        if (!t_planning)
            return ask();
        thread_local std::array<Slot, 256> slots;
        Slot& slot = slots[(std::hash<Player const*>()(player) / 64 + key * 31) % slots.size()];
        if (slot.Planning != t_planning || slot.Key != key || slot.Who != player)
        {
            Answer answer = ask();
            slot = { t_planning, key, player, std::move(answer) };
        }
        return slot.Kept;
    }
}

#endif
