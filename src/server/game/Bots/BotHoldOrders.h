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

#ifndef TRINITYCORE_BOT_HOLD_ORDERS_H
#define TRINITYCORE_BOT_HOLD_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotHoldRules.h"
#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <optional>
#include <set>

class BotInstanceController;
class Creature;
class Map;
class Player;
class Unit;

/// The hold lane of the instance's order board: a creature is put under a long crowd control (Sap, Imprison, Paralysis,
/// Hibernate, Polymorph, Hex, ...) while the party does something beside it. Another lane asks for it (`Choose`, `Issue`) for
/// a creature its own data names, and goes on once the control stands (`StandOf`) or is over. The chosen member walks into
/// range, enters Stealth when its ability needs it and casts it (`Execute`). While the control stands no member's area spell
/// starts where it would reach the creature (`Spares`), in and out of the fight.
class TC_GAME_API BotHoldOrders
{
public:
    using Run = BotDungeonMgr::Run;

    struct Choice
    {
        ObjectGuid Member;
        uint32 Spell = 0;
        uint32 LandsMs = 0;
        uint32 HoldMs = 0;
    };

    /// The member and ability that hold \a target for \a needMs and stand within \a boundMs, or none. Abilities whose order
    /// for this creature already failed are left out, and so are the members of \a without. One `Group.hold.choice` row per
    /// changed answer names every candidate's reason. \a amidDamage: only a control that damage does not end is taken.
    static std::optional<Choice> Choose(BotInstanceController& controller, Run const& run, Creature* target, uint32 needMs, uint32 boundMs,
        std::set<ObjectGuid> const& without, uint32 now, bool amidDamage = false);

    /// Asks \a choice for \a target; the member walks to (\a x, \a y, \a z), where the party works, until it is in range.
    static uint64 Issue(BotInstanceController& controller, Run const& run, Choice const& choice, Creature* target, uint32 needMs, uint32 boundMs,
        float x, float y, float z, char const* asker, uint32 now);

    /// How the control of \a target stands for something that still takes \a needMs. `Over` when none was asked, too.
    static BotHoldRules::Stand StandOf(BotInstanceController& controller, Run const& run, Creature const* target, uint32 needMs);
    /// Ends the open orders for \a target.
    static void Cancel(BotInstanceController& controller, Run const& run, ObjectGuid target, BotOrder::Reason why, uint32 now);

    /// The controller's tick: judges the casts, closes the orders past their time and drops the old records.
    static void Plan(BotInstanceController& controller, Map* map);
    /// In a boss fight with priority adds: holds the add the party strikes second (`BotHoldRules::AddToHold`).
    static void PlanAdds(BotInstanceController& controller, Map* map, uint32 now);
    /// \a bot's tick (the controller held): the walk and the cast. True while the order owns the bot's movement.
    static bool Execute(BotInstanceController& controller, Player* bot, Run const& run, uint32 now, bool movementOverridden);
    /// Whether \a bot is on its way to a hold: the party layer gives the order its movement and the rotation waits.
    static bool HoldsBot(Player const* bot);
    /// Whether an open hold order names \a creature.
    static bool IsOrderedHeld(BotInstanceController& controller, Creature const* creature);
    /// Whether an area of \a radius round (\a x, \a y, \a z) leaves \a creature's ordered control alone (true: none stands).
    static bool Spares(BotInstanceController& controller, Creature const* creature, float x, float y, float z, float radius, float margin);

    struct State
    {
        uint32 LastPlanMs = 0;
        std::set<ObjectGuid> HeldAdds;               // bot-state: owner State - the boss fights' adds held once
        std::map<ObjectGuid, std::string> Choices;   // bot-state: owner State - the last answer written, by creature
    };
};

// The state under a name a header declares without this one.
struct BotHoldState : BotHoldOrders::State { };

#endif // TRINITYCORE_BOT_HOLD_ORDERS_H
