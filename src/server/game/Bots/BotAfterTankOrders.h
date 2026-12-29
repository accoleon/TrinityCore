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

#ifndef TRINITYCORE_BOT_AFTER_TANK_ORDERS_H
#define TRINITYCORE_BOT_AFTER_TANK_ORDERS_H

#include "BotAfterTankRules.h"
#include "ObjectGuid.h"
#include <map>
#include <set>

class BotInstanceController;
class Map;
class Player;
struct BotDungeonRun;

/// What a run's members do while its tank is dead and the creatures still fight (`BotAfterTankRules`): one member holds them with its
/// defensives, the raiser raises the tank, a member a creature attacks gives its threat to the holder or walks away, the others go on. The area
/// stops of that time are ordered by `BotRotationMgr::PlanLooseStops`. A fight with nobody left to heal or to raise is called a wipe.
///
/// Also the two readings the battle resurrection lane needs of the same fight: the seconds its creatures still live, and when each member
/// was raised.
class TC_GAME_API BotAfterTankOrders
{
public:
    using Run = BotDungeonRun;

    struct Order
    {
        BotAfterTankRules::Task Task = BotAfterTankRules::Task::None;
        uint32 SinceMs = 0;
        uint32 OnIt = 0;
        bool Out = false;
        uint32 StepMs = 0;              // its way out was last looked for then
        bool Steps = false;             // it walks out, or stands clear
    };
    struct Party
    {
        BotAfterTankRules::Pace Pace;
        std::map<ObjectGuid, uint64> Health;        // bot-state: owner Party - the fight's creatures
        uint32 HealthMs = 0;
        float LeftSec = -1.0f;
        std::set<ObjectGuid> Dead;                  // bot-state: owner Party
        std::map<ObjectGuid, uint32> RaisedMs;      // bot-state: owner Party
        uint32 SinceMs = 0;                         // no tank stands since then (0: one does)
        uint32 AloneMs = 0;                         // one member lives since then (0: more or none)
        bool LetsGo = false;                        // ... and it lets the boss kill it, until somebody stands beside it
        ObjectGuid Holder;
        std::map<ObjectGuid, Order> Orders;         // bot-state: owner Party
    };
    struct State
    {
        std::map<ObjectGuid, Party> Parties;        // bot-state: owner State
    };

    /// The abilities of `bot_peel_spell`, read once at boot: those that give the caster's threat away, and the area strikes that push
    /// creatures away.
    static void LoadSpells();
    static std::vector<uint32> const& DropSpells();
    static std::vector<uint32> const& PushSpells();

    static void Plan(BotInstanceController& controller, Map* map);
    /// \a bot's tick: the holder's, an attacked or raised member's defensive, and the threat drop. Called with no controller held.
    static void Act(Player* bot);
    /// Whether \a bot is the last of its party in a boss fight it cannot win (`BotAfterTankRules::LastLetsGo`): it casts nothing more. Called with
    /// no controller held.
    static bool LetsGo(Player const* bot);
    /// Whether \a bot's order moves it: it walks back over ground the party cleared until no creature of the fight is near.
    static bool Step(BotInstanceController& controller, Player* bot, Run& run);

    /// Whether \a bot walks to a corpse its battle resurrection does not reach yet (`BotRotationMgr::PlanRaiseWalks`). A cast under way ends
    /// first.
    static bool StepToCorpse(BotInstanceController& controller, Player* bot, Run const& run);

    /// Whether \a cast would spend the power that the battle resurrection \a bot has accepted costs. A raiser below `KEY_LOW_PCT` of its health
    /// spends it on itself. Called with no controller held.
    static bool KeepsRaise(Player* bot, SpellInfo const* cast);

    /// The seconds the creatures \a group fights still live at the party's damage now; -1: not known.
    static float FightLeftSec(BotInstanceController& controller, ObjectGuid group);
};

// The state under a name a header declares without this one.
struct BotAfterTankState : BotAfterTankOrders::State { };

#endif // TRINITYCORE_BOT_AFTER_TANK_ORDERS_H
