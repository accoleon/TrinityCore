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

#ifndef TRINITYCORE_BOT_BOSS_FLOOR_ORDERS_H
#define TRINITYCORE_BOT_BOSS_FLOOR_ORDERS_H

#include "BotBossFloorRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <vector>

class Creature;
class Player;
class Unit;
class WorldObject;
struct BotDungeonRun;

/// The boss floor lane of the instance controller: a boss whose fight hurts every player outside its floor
/// (`bot_encounter_arena_harm`) is begun beside a living pack only once every living member is on that floor or reaches it before the
/// first strike. The members get a place on it outside every waiting creature's reach: during a carry gather they go there and not to the
/// pack's stand (`BotPullChainOrders::MemberWaitOf`), and they hold it (`Holds`) while the puller brings the boss to a fight that runs
/// (`BotPrepOrders::NextBeside`). Without a place, or when a member does not come within the bound, the pack is fought where it stands.
/// A boss without such a row is begun at once, and nothing here moves a member. The state is the run's `Carry.Floor`.
class TC_GAME_API BotBossFloorOrders
{
public:
    using Run = BotDungeonRun;

    /// The members' place for a carry gather to \a boss that fights its pack at \a stand (\a own: that pack). One `floor_place` or
    /// `floor_none` row for a boss whose floor hurts outside.
    static void Plan(Player* tank, Run& run, Creature const* boss, Position const& stand, std::vector<ObjectGuid> const& own);
    /// The party does not take the boss of the gather in progress beside its pack: the members come to the pack's stand.
    static void Release(Run& run);
    /// Whether the puller begins \a boss now, asked while the party fights what it takes beside it: the members go to their place from the first
    /// answer `Waits` on. A `floor_waits`, `floor_ready` or `floor_spent` row at each change.
    static BotBossFloorRules::Answer Ask(Player* tank, Run& run, Creature const* boss, uint32 now);

    /// Whether a door that shuts as \a boss is pulled would shut between \a object and the boss.
    static bool DoorParts(Creature const* boss, WorldObject const* object);
    static bool DoorPartsFrom(Creature const* boss, Position const& place);
    /// Whether it would leave \a one, the \a tank or a creature of its fight, outside once the tank has walked on to pull the boss
    /// (`BotCarryRules::InsideByPull`). A creature is left until it is past the door, one that comes for the tank too: the shut door ends its chase.
    static bool LeavesOutside(Creature const* boss, Player const* tank, Unit const* one);
    /// Whether it would shut \a member out: where it stands, or where the walk it is on ends.
    static bool ShutsOut(Creature const* boss, Player const* member);
    /// Whether a member's step to (\a x, \a y, \a z) ends on the far side of the door that shuts as the boss \a bot's puller begins now is pulled.
    static bool StepsOut(Player* bot, float x, float y, float z);
    /// Whether that step takes \a bot out of the boss pull its puller is on: from the pull's order on the door shuts at any moment. A member that the fight
    /// has shut out already is free outside.
    static bool LeavesPull(Player* bot, float x, float y, float z);
    /// `Ask` for a boss whose door shuts: `Waits` while a living member stands outside it or walks out, the members' place being the puller's own; bounded as
    /// `Ask` is. A `door_waits`, `door_ready` or `door_spent` row at each change.
    static BotBossFloorRules::Answer AskDoor(Player* tank, Run& run, Creature const* boss, uint32 now);

    /// The members' place of the carry gather in progress, null when its boss asks for none.
    static Position const* GatherPlace(Run const& run);
    /// Whether a melee member of the gather in progress may be led to \a creature: not off the floor it is to stand on.
    static bool FightsOnFloor(Run const& run, Creature const* creature);
    /// Whether \a bot, a member other than the tank, holds its \a place on the floor outside a gather: while the puller asks for the boss,
    /// walks to it, or its opener is on the way, until the boss fights.
    static bool Holds(Player* bot, Run const& run, Position& place);

    /// The puller's opener on \a boss is cast: until the boss fights the members hold their place and the puller goes on to it (`GoesIn`).
    static void Begin(Run& run, ObjectGuid boss, uint32 now);
    /// Whether \a boss was begun and its fight has not started: it is no boss to ask for again.
    static bool Begun(Run const& run, Creature const* boss);
    /// Whether \a tank, its opener on the boss cast, goes on to the members' place on the floor: turning back to the pack it brings would
    /// have the boss's fight begin with it outside. The walk is given here.
    static bool GoesIn(Player* tank);
    /// Whether \a target, a creature of the pack fought beside the boss, stands where the melee member \a bot cannot strike it from the floor,
    /// while the party begins that boss or fights it: the creature comes in to the puller, the member does not go out to it.
    static bool OutOfFloor(Player* bot, Unit const* target);

private:
    static bool Find(Player* tank, Run const& run, Creature const* boss, BotBossFloorRules::Floor const& floor, Position const& stand,
        std::vector<ObjectGuid> const& own, Position& place);
};

#endif // TRINITYCORE_BOT_BOSS_FLOOR_ORDERS_H
