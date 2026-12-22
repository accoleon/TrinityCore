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

#ifndef TRINITYCORE_BOT_PULL_DENSITY_H
#define TRINITYCORE_BOT_PULL_DENSITY_H

#include "Define.h"
#include "ObjectGuid.h"
#include <set>
#include <string>

class Creature;
class Player;

/// The *density gate*: the one decision both pull paths
/// (the compiled guide's own target and the proximity finder) ask before a
/// candidate is opened on. It replaces the room skip (`MaxPackSize`) as the
/// reason a candidate is *passed over*, because that was a property of the
/// room and never became false: at cap 6 a Stockade run passed over 95 693
/// candidates in 951 s - `passes over 'Randolph Moloch' (entry 46383): its
/// pack is 7 creature(s), over Bot.Dungeon.MaxPackSize = 6` 289x - and never
/// reached Hogger.
///
/// What it paces on instead is the party's *live* engagement, which is the
/// reference mine's own pull segmentation (`Voidspark`'s `State_Idle.cpp`
/// `pack_clear_0c = fightable_attackers_count() < 3 && near_real_hostiles < 4
/// && hp_pct() > 35`):
///
///   * `Engaged` - fightable creatures already fighting the run's party -
///     is capped by `Bot.Dungeon.PullMaxEngaged` (the reference's 3): a party
///     that is already busy does not open the next pull;
///   * the *un-engaged* fightable hostiles around the candidate are capped by
///     `Bot.Dungeon.PullMaxNearby` (a bigger cap, the reference's
///     `near_real_hostiles`): the count falls as the room's trash dies, so a
///     crowded room opens *later* instead of never;
///   * the puller's own health floor is `Bot.Dungeon.PullMinHealthPct` (the
///     reference's 35 %): a hurt party does not open on a fresh room.
///
/// Both counts and the health are live per tick, so the gate is re-evaluated
/// as the fight goes on.
struct TC_GAME_API BotPullDensity
{
    /// Fightable creatures already attacking a member of the run's party on
    /// the run's map (the reference's `fightable_attackers_count()`).
    uint32 Engaged = 0;
    /// The puller's own health percent (the reference's `hp_pct()`).
    float HealthPct = 100.0f;
    uint32 MaxEngaged = 0;
    uint32 MaxNearby = 0;
    float MinHealthPct = 0.0f;
    /// The radius the density is measured in: the pull's own reach
    /// (`Bot.Dungeon.PackRadius`, the cluster the pull drags in).
    float Radius = 0.0f;
    /// The guids counted in `Engaged`, so the nearby scan can leave those out
    /// (they are already in the fight).
    std::set<ObjectGuid> EngagedGuids;   // bot-state: owner BotPullDensity
    /// How many candidates this measurement's gate has refused so far, so the
    /// caller can say *why* the run holds when the whole pick was passed over
    /// (mutable: the gate is a query, and this is its own tally).
    mutable uint32 Refused = 0;

    /// Why `candidate` may not be opened on right now - empty when it may.
    /// A candidate that is itself one of `EngagedGuids` is never refused: it
    /// is the fight the run is already in, not an addition to it.
    /// The reason names the count, the cap and the key that set it, so the
    /// run's log answers "why is the party not pulling" on its own.
    std::string Refusal(Player* bot, Creature const* candidate) const;
};

#endif // TRINITYCORE_BOT_PULL_DENSITY_H
