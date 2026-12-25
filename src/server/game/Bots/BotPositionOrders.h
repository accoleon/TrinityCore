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

#ifndef TRINITYCORE_BOT_POSITION_ORDERS_H
#define TRINITYCORE_BOT_POSITION_ORDERS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <vector>

class BotInstanceController;
class Creature;
class Map;
class Player;
class Unit;
class Group;
class WorldObject;

namespace BotEncounter
{
    struct Policy;
}

namespace BotPositionPlan
{
    struct GatherNeed;
}

namespace BotHazard
{
    struct SpellAreaRow;
}

/// The world side of the positions lane (`BotPositionPlan`): the controller's snapshot and plan.
namespace BotPositionOrders
{
    /// The controller's tick: the walk-out casts and the stands of the runs' engaged encounters, the members, the lane's
    /// sweep, the plans and their commit, and the `Group.controller.order` rows of the changes.
    void Plan(BotInstanceController& controller, Map* map);

    /// The gathers \a party's ranged and healing members are due for (\a alive members live): on the floor its tank walks \a boss to for
    /// a cast that marks the ground under each player, and in the circle round \a boss the whole party stands in as its cast ends.
    std::vector<BotPositionPlan::GatherNeed> GathersDue(BotInstanceController& controller, ObjectGuid party, BotEncounter::Policy const& policy,
        Creature* boss, uint32 alive);

    /// The spells whose zone on the ground covers the members inside it.
    inline constexpr std::array<uint32, 2> ZONE_SPELLS = { 51052, 196718 };    // Anti-Magic Zone, Darkness

    /// Whether a zone centred on \a centre covers the fight of \a group: its living tank is on the map within a few yards of the zone's
    /// edge. Members leave the fight for no other zone, and none is laid elsewhere.
    bool ZoneServes(Group const* group, WorldObject const& centre);

    /// Whether the controller plans the walk-out of a cast of a rule of \a ruleYd yards at a target that \a holdsCaster:
    /// every one but a short rule's cast at the caster's own tank, which steps aside only as far as the other tank's
    /// taunt allows (`BotAI::UpdateEncounterWalkOut`).
    bool PlansWalkOut(float ruleYd, bool holdsCaster);

    /// Whether the controller plans the area an aura row (\a row) lands round its bearer in \a policy's encounter (a
    /// spread, or a stack when the area's damage is shared): every row but the encounter's own carried aura and one that leaves a
    /// creature behind (`gather_entry`) which `PlacesTogether` does not name: those keep the bearer's own choice
    /// (`BotAI::UpdateCarriedAreaAvoidance`).
    bool PlansCarriedRow(BotHazard::SpellAreaRow const& row, BotEncounter::Policy const* policy);

    /// Whether the bearers of \a row's aura are placed together (`BotDropPlan`): the creature its expiry leaves has a reach row and
    /// \a policy's encounter an arena.
    bool PlacesTogether(BotHazard::SpellAreaRow const& row, BotEncounter::Policy const* policy);

    /// Whether the area of \a areaSpellId shares its damage among the members it hits (a stack).
    bool SharedArea(uint32 areaSpellId);

    /// \a caster's area spell \a spellId hit \a target: the open spread and stack orders whose aura lands it now record the
    /// hit (`BotPositionPlan::Lane::NoteLanding`): on the order's own bot, or on another member within the area's reach of it.
    void NoteAreaHit(WorldObject* caster, uint32 spellId, Unit* target);
}

#endif // TRINITYCORE_BOT_POSITION_ORDERS_H
