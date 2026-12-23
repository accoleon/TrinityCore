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


#ifndef TRINITYCORE_BOT_OFFERING_ORDERS_H
#define TRINITYCORE_BOT_OFFERING_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotGateRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

class BotInstanceController;
class Creature;
class Player;

/// The offering lane of the instance controller: which spawn of a dungeon gate (`bot_dungeon_gate`: the uses that raise the
/// gate's world state) the party walks to next. What a spawn does for the gate, and whether a carried pack stands at it, comes
/// first (`BotGateRules::PickRank`). Among gathering spawns the trip of the fewest seconds wins, the cheapest approach among those that take about as long (`BotGateRules::Quickest`): the walk
/// over the spawn to the place the gathered is spent at, and the projected fights (`BotGatherCapacity::FitsBeside`) of the creatures
/// whose aggro reach the two walks (their navmesh paths, straight where there is none) or the spawn enter. Among the others the cheapest approach wins, the nearest among
/// equals: an approach costs what the creatures it wakes take from the party until they are dead
/// (`BotGatherCapacity::PullCost`, in percent of the party's health), one off the pull route or of a pull carried into a boss
/// twice. `BotGateOrders::ChooseSpawn` asks when it has no spawn chosen.
class TC_GAME_API BotOfferingOrders
{
public:
    struct Choice
    {
        std::size_t Index = 0;          // into the open spawns
        uint32 Cost = 0;
        double FightSec = 0.0;          // the projected fights of its trip (gathering spawns)
        std::size_t Nearest = 0;
        uint32 NearestCost = 0;
        std::size_t Threats = 0;
        std::string Costs;              // `spawn:cost:yards` of every open spawn
        std::string Trips;              // `spawn:yards:fight seconds` of every gathering spawn weighed by its trip
    };
    /// The creatures an approach can wake, each with its aggro reach, without those of \a without (judged apart by the caller).
    /// \a costs: its weight is what it costs to kill, else 1. \a creatures: the creature of each threat.
    static std::vector<BotDungeonRoute::Threat> Threats(Player* puller, BotDungeonMgr::Run const& run, BotDungeonRoute::Route const* route,
        bool costs, std::set<ObjectGuid> const& without = {}, std::vector<Creature*>* creatures = nullptr);
    /// The spawn of \a open (never empty; \a parts: what each does for the gate) the party of \a puller uses next. \a spendsAt: where
    /// the gathered is spent, none when the gate has no such uses.
    static Choice Pick(Player* puller, BotDungeonMgr::Run const& run, BotDungeonRoute::Route const* route,
        std::vector<BotDungeonMgr::Run::GateState::GateSpawn const*> const& open, std::vector<BotGateRules::Part> const& parts,
        std::optional<Position> const& spendsAt);
    /// What the use of each of \a spawns wakes: the living creatures, out of combat, whose aggro reach covers the spawn.
    static std::vector<BotGateRules::Wakes> WakesOf(Player* puller, BotDungeonMgr::Run const& run, BotDungeonRoute::Route const* route,
        std::vector<BotDungeonMgr::Run::GateState::GateSpawn const*> const& spawns);

private:
    /// The seconds the party fights the creatures of \a threats that \a on names, one fight after another. \a known: the fights
    /// projected so far, by their creatures.
    static double FightSec(BotInstanceController& controller, Player* puller, BotDungeonMgr::Run const& run,
        std::vector<BotDungeonRoute::Threat> const& threats, std::vector<Creature*> const& creatures, std::vector<std::size_t> const& on,
        std::map<std::vector<std::size_t>, double>& known);
};

#endif // TRINITYCORE_BOT_OFFERING_ORDERS_H
