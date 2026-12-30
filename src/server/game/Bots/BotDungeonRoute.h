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

// A dungeon's pull route (`bot_dungeon_route_pull`, the guide's `route` lines): the creature spawns a run of one
// difficulty pulls, grouped into ordered route pulls, each bound to the guide kill it precedes. The run pulls the
// route's packs in order and walks past every other spawn. Free functions of plain numbers: BotInstanceController's
// lanes call them; tests/game/BotDungeonRoute.cpp checks them offline.

#ifndef TRINITYCORE_BOT_DUNGEON_ROUTE_H
#define TRINITYCORE_BOT_DUNGEON_ROUTE_H

#include "Define.h"
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace BotDungeonRoute
{
    /// The Mythic Keystone difficulty (DifficultyID 8): a route of it applies to a map whose challenge mode runs.
    constexpr uint32 KEYSTONE_DIFFICULTY = 8;

    /// One row of `bot_dungeon_route_pull`.
    struct Row
    {
        uint32 MapId = 0;
        uint32 Difficulty = 0;
        uint32 Route = 0;
        uint32 Pull = 0;
        uint32 Ordinal = 0;
        uint64 SpawnId = 0;
        uint32 BossEntry = 0;
        uint32 IntoBoss = 0;
        uint32 KeyMin = 0;
        uint32 KeyMax = 0;
    };

    /// One route pull: its number, the guide kill it precedes (0 = none) and its spawns in their ordinal order. A pull
    /// carried into its boss's pull (`route ... into BOSS [keys MIN[-MAX]]`) names that boss in `IntoBoss`, and the
    /// keystone levels the carry holds at (`KeyMin` 0: every level, `KeyMax` 0: no upper bound).
    struct Pull
    {
        uint32 Number = 0;
        uint32 BossEntry = 0;
        uint32 IntoBoss = 0;
        uint32 KeyMin = 0;
        uint32 KeyMax = 0;
        std::vector<uint64> Spawns;
        /// A pull the enemy forces lane added to a run's route (`Compose`), and the number of the route pull before it.
        bool Added = false;
        uint32 After = 0;

        /// Its place among the route's numbers: its own, an added pull's the one it follows.
        uint32 Place() const { return Added ? After : Number; }
    };

    /// A map's route of one difficulty: its pulls in number order, every spawn on it and the pull each spawn is on.
    struct Route
    {
        std::vector<Pull> Pulls;
        std::unordered_set<uint64> Spawns;
        std::unordered_map<uint64, std::size_t> PullOf;   // spawn id -> index into Pulls

        bool Holds(uint64 spawnId) const { return Spawns.count(spawnId) != 0; }
        /// The pull \a spawnId is on; null when none.
        Pull const* PullOfSpawn(uint64 spawnId) const
        {
            auto const it = PullOf.find(spawnId);
            return it == PullOf.end() ? nullptr : &Pulls[it->second];
        }
    };

    /// The boss \a pull is carried into at keystone level \a keyLevel (0: no keystone), 0 when it is fought where it is
    /// pulled: a pull with `IntoBoss` whose key range holds the level (a pull with a key range is never carried without a
    /// keystone).
    TC_GAME_API uint32 CarriedInto(Pull const& pull, uint32 keyLevel);

    /// \a route with no pull carried into a boss: each is fought where it stands, in the order of its number (a run with its
    /// carry off, `.bots dungeon carry <character> off`).
    TC_GAME_API Route WithoutCarry(Route route);
    /// \a route with the pulls numbered \a pulls fought where they stand; the others keep the boss they are carried into.
    TC_GAME_API Route WithoutCarry(Route route, std::set<uint32> const& pulls);

    /// A waiting creature a walk has no way round: its spawn and the carry boss it waits for.
    struct Blocker
    {
        uint64 Spawn = 0;
        uint32 Boss = 0;
    };

    /// The route pulls whose carry ends because a walk of the run has no way round \a blockers: the carried pull of each, or every pull
    /// carried into its boss for one that only waits beside or behind the carry.
    TC_GAME_API std::set<uint32> PullsToFight(Route const& route, uint32 keyLevel, std::vector<Blocker> const& blockers);

    /// \a spawns with every spawn of the route pulls they are on: a chained gather holds its route pulls whole. A pull carried
    /// into a boss at \a keyLevel adds none, a spawn off the route stays, the added ones follow in route order.
    TC_GAME_API std::vector<uint64> WholePulls(Route const& route, uint32 keyLevel, std::vector<uint64> spawns);

    /// The spawns a gather of \a spawns goes on to: the route pulls after its last one, in route order, each with at least one
    /// living spawn (\a alive), whole, while the gather's living creatures stay within \a maxCreatures (0: it takes none) and
    /// \a joins(pull, the gather's spawns so far) holds. It stops at the first pull that does not fit, one carried into a boss
    /// at \a keyLevel and one another boss comes before.
    TC_GAME_API std::vector<uint64> GoesOnTo(Route const& route, uint32 keyLevel, std::vector<uint64> const& spawns, uint32 maxCreatures,
        std::function<bool(uint64)> const& alive, std::function<bool(Pull const&, std::vector<uint64> const&)> const& joins);

    /// \a spawns without those of a route pull carried into its boss at \a keyLevel, unless \a done(boss entry) says that carry
    /// is over: a pull chain that holds them is gathered without them. No route keeps every spawn.
    TC_GAME_API std::vector<uint64> WithoutCarried(Route const* route, std::vector<uint64> spawns, uint32 keyLevel,
        std::function<bool(uint32)> const& done);

    /// \a spawns without those off \a route: a gather neither draws nor counts a creature the route leaves standing. \a stays(spawn)
    /// keeps one off the route that is fought all the same (an encounter boss, a creature in combat with the party). No route
    /// keeps every spawn.
    TC_GAME_API std::vector<uint64> WithoutWalkedPast(Route const* route, std::vector<uint64> spawns, std::function<bool(uint64)> const& stays);

    /// The numbers of added pulls start here, past every guide's.
    constexpr uint32 ADDED_NUMBER = 1000;

    /// Spawns a run fights besides its guide's route: as part of the pull \a Into, or (0) as a pull \a Number of their own before the
    /// pull \a Before, or (0) as the last pull before the guide kill \a BossEntry.
    struct Addition
    {
        uint32 Number = 0;
        uint32 Into = 0;
        uint32 Before = 0;
        uint32 BossEntry = 0;
        std::vector<uint64> Spawns;
    };

    /// \a base with \a additions, without the spawns of \a leftOut. A spawn of an addition leaves the pull it was on; a pull with no
    /// spawn left is gone; an addition before a kill comes before the pulls carried into it at \a keyLevel.
    TC_GAME_API Route Compose(Route const& base, std::vector<Addition> const& additions, std::unordered_set<uint64> const& leftOut, uint32 keyLevel);

    /// Whether the pulls carried into \a boss are the next of \a route: no pull numbered before the first of them that is
    /// fought where it stands has a spawn \a alive answers for.
    TC_GAME_API bool CarryIsNext(Route const& route, uint32 boss, uint32 keyLevel, std::function<bool(uint64)> const& alive);

    /// (map, difficulty, route id) -> route. Id 0 is the guide's own route of the difficulty, the others are its named ones
    /// (`bot_dungeon_route`).
    using Routes = std::map<std::tuple<uint32, uint32, uint32>, std::shared_ptr<Route const>>;

    /// One row of `bot_dungeon_route`: a named route of a map's difficulty and the tank specialization whose parties follow it.
    struct Named
    {
        uint32 Id = 0;
        std::string Name;
        uint32 TankSpec = 0;
        uint32 Seconds = 0;                         // the key's projected time on it, 0: not projected
        std::vector<std::vector<uint32>> Needs;     // per passage past creatures the route never fights: the spells that open it, one of them is enough
    };

    /// The id of the route a party with a tank of \a tankSpec follows: of \a routes for that specialization whose every need a member
    /// serves (\a hasSpell(spell)), the one with the lowest projected time, the first among equals; one without a projection comes last.
    /// 0, the guide's own, when none is left.
    TC_GAME_API uint32 RouteFor(std::vector<Named> const& routes, uint32 tankSpec, std::function<bool(uint32)> const& hasSpell);

    /// The routes of \a rows: pulls by number, spawns by ordinal; a spawn listed twice in one route keeps its first pull,
    /// a row with no pull number or no spawn is dropped. \a dropped counts the dropped rows.
    TC_GAME_API Routes Build(std::vector<Row> rows, uint32* dropped = nullptr);

    /// The difficulty whose route a run follows: Mythic Keystone while the map's challenge mode exists, else the map's own.
    TC_GAME_API uint32 RunDifficulty(bool challengeMode, uint32 mapDifficulty);

    /// Whether a run on \a route walks past the creature of \a spawnId: a spawned creature (spawn id set) that is not on
    /// the route, not an encounter boss and not already fighting the party. No route walks past nothing.
    TC_GAME_API bool WalksPast(Route const* route, uint64 spawnId, bool encounterBoss, bool fightingParty);

    /// The indexes into \a route.Pulls the run may pull now, in route order: a pull whose guide kill the run has reached
    /// (\a reached(boss entry); a pull with boss 0 always) and that still has a spawn \a alive answers for. At most
    /// \a max of them (0 = every one).
    TC_GAME_API std::vector<std::size_t> Pending(Route const& route, std::function<bool(uint32)> const& reached,
        std::function<bool(uint64)> const& alive, std::size_t max = 0);

    /// A pending route pull, for `PullsToTry`: how far its nearest creature stands from the puller, and whether the run added it.
    struct Waiting
    {
        float Yd = 0.0f;
        bool Added = false;
    };
    /// The pending pulls the puller asks for a head, in route order (indexes into \a waits): the first \a tries within their range
    /// (\a rangeYd, an added pull \a addedYd), and every earlier route pull out of range, which is walked to before a later one is
    /// taken. None while no pull is in range (the guide's walk leads on).
    TC_GAME_API std::vector<std::size_t> PullsToTry(std::vector<Waiting> const& waits, float rangeYd, float addedYd, std::size_t tries);

    /// A creature a walk may wake: where it stands, its aggro radius and what waking it costs.
    struct Threat
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        uint32 Weight = 1;
    };

    /// The cost of the straight approach from (\a fromX, \a fromY) to (\a toX, \a toY): the weight of every threat whose
    /// aggro radius reaches the segment.
    TC_GAME_API uint32 ApproachCost(float fromX, float fromY, float toX, float toY, std::vector<Threat> const& threats);

    /// The index into \a targets (x, y) of the cheapest approach from (\a fromX, \a fromY), the nearest among equal costs;
    /// \a targets.size() when it is empty. \a cost, when given, receives the chosen approach's cost.
    TC_GAME_API std::size_t PickApproach(float fromX, float fromY, std::vector<std::pair<float, float>> const& targets,
        std::vector<Threat> const& threats, uint32* cost = nullptr);
}

#endif
