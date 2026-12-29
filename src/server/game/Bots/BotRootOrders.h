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

#ifndef TRINITYCORE_BOT_ROOT_ORDERS_H
#define TRINITYCORE_BOT_ROOT_ORDERS_H

#include "ObjectGuid.h"
#include <map>
#include <set>
#include <utility>

class BotInstanceController;
class Map;
class Player;

/// The party's answer to a wave of prisons (a root whose spell summons the creature that has to die for it to end): as they land the controller
/// reads who is held and who has a spell ready that ends a root, and orders the casts (`BotRootBreak::Answers`). The prisons nobody is ordered to end are
/// the damage dealers' targets. A member that slows leave less than half its run speed is answered as one held (`BotRootBreak::HeldBySlow`). A member's `held_in_strike` rotation rows stay for the roots that hold no prison and the prisons left.
class TC_GAME_API BotRootOrders
{
public:
    struct Order
    {
        ObjectGuid Target;
        uint32 Spell = 0;
        uint32 IssuedMs = 0;
        uint32 FiredMs = 0;         // 0: not cast yet
        bool Both = false;
    };
    /// A caster on its way over an area's edge to the prisoner its spell does not reach from outside (`BotRootBreak::Answer::Walks`).
    struct Walk
    {
        ObjectGuid Target;
        uint32 Spell = 0;
        uint32 BarAura = 0;         // the aura that bars it
        ObjectGuid Source;          // ... and its caster
        ObjectGuid Jailer;          // its strike lands after the walk and the cast
        uint32 SinceMs = 0;
    };
    struct Party
    {
        uint32 SinceMs = 0;                                 // the first prison of the wave landed then; 0: no prison stands
        std::map<ObjectGuid, Order> Orders;                 // bot-state: owner Party - by caster
        std::set<std::pair<ObjectGuid, uint32>> Failed;     // bot-state: owner Party - casts that were refused or freed nobody in this wave
        std::map<ObjectGuid, Walk> Walks;                   // bot-state: owner Party - by caster
        std::map<ObjectGuid, uint32> HeldSinceMs;           // bot-state: owner Party - the members a prison holds, and since when
    };
    struct State
    {
        std::map<ObjectGuid, Party> Parties;                // bot-state: owner State
        std::map<ObjectGuid, uint32> SlowSinceMs;           // bot-state: owner State - the members slows hold, and since when
    };

    static void Plan(BotInstanceController& controller, Map* map);
    /// \a bot casts what it is ordered to. Called with no controller held.
    static void Act(Player* bot);
    /// Whether a cast ordered or under way ends \a prisoner's prison: nobody strikes it meanwhile.
    static bool EndsSoon(BotInstanceController& controller, Player const* prisoner);
    /// Whether \a tank ends its prison itself at the last step before a strike, by the form it is in (`BotRootBreak::ShedsFor`): the party breaks the others' first.
    static bool FreesItself(Player* tank);
    /// Whether \a bot keeps the damage cooldown \a spell for the prison about to hold it.
    static bool Keeps(Player const* bot, uint32 spell);
    /// Whether \a bot keeps \a spell, which saves its life, for the prison a strike of a jailer in the fight follows (`Cost::Life`).
    static bool KeptForStrike(Player const* bot, uint32 spell);
};

// The state under a name a header declares without this one.
struct BotRootState : BotRootOrders::State { };

#endif // TRINITYCORE_BOT_ROOT_ORDERS_H
