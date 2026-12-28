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

#ifndef TRINITYCORE_BOT_ROUTE_PHASE_H
#define TRINITYCORE_BOT_ROUTE_PHASE_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class BotInstanceController;
class Map;
class Player;

/// The phases of a keystone route as its dungeon guide marks them (`phase` lines, `bot_dungeon_phase`), and the one each party of an instance is in.
///
/// A phase ends with its last creature or its boss; a later one begins before that when the party draws its gather or its boss is engaged. A gather
/// has three steps: `Walk` until the first blow on a creature it marks, `Draw`, and `Stand` from the moment its packs are drawn and the tank is at the
/// marked point. A gather the tank's walk ended elsewhere stands where it ended, once the larger part of it fights. Creatures of a later gather that
/// find the party begin neither that gather nor its stand.
///
/// A route without marks has no present phase, and its readers keep their own reading.
class TC_GAME_API BotRoutePhase
{
public:
    enum class Kind : uint8 { Gather = 0, Boss = 1, Way = 2 };
    enum class Step : uint8 { Walk, Draw, Stand, Fight, Over };

    struct Phase
    {
        Kind Is = Kind::Gather;
        std::string Name;
        uint32 Chain = 0;               // `bot_dungeon_pull_chain.chain`; 0: the route pulls of Pulls
        std::set<uint32> Pulls;         // the route pulls of a gather
        std::set<uint64> Spawns;        // and their creatures
        uint32 Boss = 0;
        Position Place;                 // where the tank stops and fights a gather
        float Radius = 0.0f;            // a tank this near it is there; 0: the default
    };

    struct PartyState
    {
        uint32 MapId = 0;
        uint32 RouteId = 0;
        std::vector<Phase> Phases;      // bot-state: owner PartyState - of the party's route, in its order
        std::size_t Index = 0;
        Step At = Step::Walk;
        uint32 StepMs = 0;              // when the step began
        uint32 StandMs = 0;             // when the present gather's stand began (0: it does not stand)
        uint32 FoughtMs = 0;            // a creature of the present gather last fought the party
        std::set<uint32> Drawn;         // bot-state: owner PartyState - the present gather's route pulls that fight, are dead or are walked to now
        uint32 PlanMs = 0;

        Phase const& Now() const { return Phases[Index]; }
        /// The present phase is a gather, drawn or at its stand.
        bool Gathers() const { return !Phases.empty() && Now().Is == Kind::Gather && (At == Step::Draw || At == Step::Stand); }
        bool Draws() const { return Gathers() && At == Step::Draw; }
        bool Stands() const { return Gathers() && At == Step::Stand; }
    };

    struct State
    {
        std::map<ObjectGuid, PartyState> Parties;       // bot-state: owner State - by group
    };

    /// (Re)load `characters.bot_dungeon_phase`; at world init and by `.bots navlinks reload`. Swapped whole; a party keeps the phases it began with.
    static void Load(bool reload = false);

    /// Brings the present phase of every party of \a controller up to date, before the lanes that read it.
    static void Plan(BotInstanceController& controller, Map* map);

    /// The present phase of the party \a group; null on a route without marks.
    static PartyState const* Of(BotInstanceController& controller, ObjectGuid group);
};

#endif
