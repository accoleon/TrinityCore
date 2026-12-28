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

#ifndef TRINITYCORE_BOT_PLACE_ORDERS_H
#define TRINITYCORE_BOT_PLACE_ORDERS_H

#include "BotHazardMgr.h"
#include "BotPlacePlan.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <vector>

class BotInstanceController;
class InstanceMap;
class Player;

/// The place lane of the instance controller: where every member of a run's party stands in a fight, planned for all of them together
/// (`BotPlacePlan`) and given out as `Place` orders with a deadline.
///
/// The danger map is read from `BotHazard::CollectShared` of the members (area triggers, ground effects, casts under way, announced
/// impacts, cones, lines, moving effects) and from the circles the members carry. A walk past creatures nobody has pulled, a wall, a drop
/// or a sight line is answered for each place by the walk check every other spot of a bot passes (`EscapeSpotUsable`).
///
/// The lane plans every PLAN_MS for the members nothing hurts yet (a circle another member carries, a prison or a throw about
/// to land, an arc about to be cast, the healer's reach), and at once when a
/// member's own update finds a danger it has to leave (`Ask`), so the order is there in the same update. A member that gets none chooses
/// for itself; its `Combat.avoid.hazard` row says which it was (`by`).
class TC_GAME_API BotPlaceOrders
{
public:
    struct Refused
    {
        ObjectGuid Bot;
        float X = 0.0f;
        float Y = 0.0f;
        uint32 Ms = 0;
    };

    struct Party
    {
        BotPlacePlan::DangerMap Dangers;            // as last read
        std::map<ObjectGuid, uint32> OutMs;         // bot-state: owner Party - since when the healer does not reach the member
        std::map<ObjectGuid, uint32> NoPlaceMs;     // bot-state: owner Party - when the member last got no place
        std::vector<Refused> RefusedPlaces;         // bot-state: owner Party - dropped after REFUSED_MS
    };

    /// The lane's state on one instance, by the run's group.
    struct State
    {
        std::map<ObjectGuid, Party> Parties;        // bot-state: owner State - dropped when the run ends
        uint32 LastPlanMs = 0;
    };

    /// The answer to a member that asks for a place.
    struct Answer
    {
        uint64 Order = 0;                           // 0: it chooses for itself
        char const* Why = "";                       // then: why it has none
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        float PathYd = 0.0f;
        bool Late = false;
        int32 SpareMs = 0;                          // `Need::Near`: a cast that ends within this is finished before the walk
        bool Stays = false;                         // it would die without a heal: it stays at the place
        float ClearYd = 0.0f;                       // the clearance the place was chosen with
        BotPlacePlan::Need Need = BotPlacePlan::Need::None;
    };

    /// The controller's tick.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

    /// \a bot has to leave a danger (`Need::Hazard`) or carries a circle (`Need::Carried`): its open order whose place is still good
    /// by its own \a query, else that of a plan made now.
    static Answer Ask(Player* bot, BotHazard::EscapeQuery const& query, BotPlacePlan::Need need);
    /// The open order of \a bot for a place nothing hurts it at yet (`Need::Apart`, `Need::Muster`, `Need::Near`, `Need::Reach`), accepted.
    static Answer Standing(Player* bot, BotHazard::EscapeQuery const& query);
    /// \a bot stands at the place of \a order.
    static void Arrived(Player* bot, uint64 order);
    /// \a bot is out of the danger its order leads out of: the rest of the walk is not needed.
    static void Left(Player* bot);
    /// Whether \a bot, thrown to (\a x, \a y) by its own leap of \a flightSec, lands too far from the caster of a wide arc that comes to leave it in time.
    static bool LandsLateForArc(Player const* bot, float x, float y, float flightSec);
    /// The steering found no walk to the place of \a bot's order.
    static void Refuse(Player* bot, float x, float y);

private:
    static void PlanParty(BotInstanceController& controller, ObjectGuid group, Party& party, Player* asker, BotPlacePlan::Need need, uint32 now);
};

// The state under a name a header declares without this one.
struct BotPlaceState : BotPlaceOrders::State { };

#endif // TRINITYCORE_BOT_PLACE_ORDERS_H
