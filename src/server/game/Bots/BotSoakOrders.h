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

#ifndef TRINITYCORE_BOT_SOAK_ORDERS_H
#define TRINITYCORE_BOT_SOAK_ORDERS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <vector>

class BotInstanceController;
class Creature;
class Map;
class Player;
class Spell;
class SpellInfo;
class WorldObject;

/// The world side of the soak lane (`BotSoakPlan`): the controller's snapshot and plan, and the cast's landing.
namespace BotSoakOrders
{
    /// Whether the aura of \a immunity keeps the aura \a touch applies off its bearer: by its school, or by its dispel type.
    bool KeepsOff(SpellInfo const* immunity, SpellInfo const* touch);

    /// The controller's tick: the soak casts of the runs' engaged encounters (`bot_encounter_soak`), the members, the
    /// lane's sweep, the plan and its commit, and the `Group.controller.order` rows of the changes.
    void Plan(BotInstanceController& controller, Map* map);

    /// \a caster's cast in progress of \a spellId, from its generic or its channel slot; null when it casts something else.
    Spell const* SoakCastOf(Creature const* caster, uint32 spellId);

    /// Whether the area of \a spellId is a circle the whole party of \a bot stands in (a soak rule of its encounter with a
    /// soaker for every living member): no hazard to it.
    bool IsWholePartyCircle(Player const* bot, uint32 spellId);

    /// Whether \a bot stands in such a circle, one that stands, is being cast or is due before a leap out of it and the way back are over, and (\a x, \a y)
    /// is outside it.
    bool LeavesWholePartyCircle(Player const* bot, float x, float y);

    /// Whether \a spellId is the cast of a soak rule of any encounter (an areatrigger rule's spell is not: its circles land
    /// through `NoteCastLanded` from the areatrigger's script).
    bool IsSoakCast(uint32 spellId);

    /// \a caster's soak cast \a castId of \a spellId landed on \a hit (the players its area selected): the lane closes the
    /// cast's orders (`BotSoakPlan::Lane::Land`) and writes one `Group.controller.soak` row. The circle of an areatrigger
    /// rule is keyed by the areatrigger: \a caster is the areatrigger and \a castId its guid, \a hit the player it touched
    /// (empty when nobody did).
    void NoteCastLanded(WorldObject* caster, ObjectGuid castId, uint32 spellId, std::vector<ObjectGuid> const& hit);
}

#endif // TRINITYCORE_BOT_SOAK_ORDERS_H
