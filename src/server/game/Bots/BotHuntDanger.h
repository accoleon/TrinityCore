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
/*
 * Player bots (local/out-of-tree), the danger of a hunt.
 *
 * What a solo questing bot in the open world would fight if it pulled a creature: the threats around the quest area
 * (BotAggroMap's reach), each with its patrol track or wander area, the creatures a target calls for help and its
 * formation, weighed by the health they cost the bot (BotHuntRules::LossShare). BotQuestMgr::AdvanceHunt ranks the quest's
 * creatures by it, and picks where to land, to rest and to wait outside every reach.
 */
#ifndef BOT_HUNT_DANGER_H
#define BOT_HUNT_DANGER_H

#include "BotHuntRules.h"
#include "ObjectGuid.h"
#include "Position.h"
#include "G3D/Vector3.h"
#include <limits>
#include <map>
#include <string>
#include <vector>

class Creature;
class Player;

namespace BotHunt
{
    /// One creature that would start a fight with the bot, read once per decision.
    struct Threat
    {
        Creature* C = nullptr;
        Position At;                    // where it stands (an evading one: its home)
        float Reach = 0.0f;             // BotAggroMap::Reach
        float Wander = 0.0f;            // it wanders this far around Home
        Position Home;
        bool Avoid = false;             // an elite, a boss, above the bot's level
        char const* Why = "";
        bool TrackRead = false;
        std::vector<BotPatrolRules::TrackPoint> Track;  // a waypoint patrol's next minute
    };

    /// The creatures around the bot, read in one grid visit.
    struct Surroundings
    {
        std::vector<Threat> Threats;
        std::vector<Creature*> All;     // every living creature: who helps a target
    };
    Surroundings Look(Player* bot, float radius);
    /// Of \a around, what a circle needs (the threats whose reach, wander area or track may touch it).
    Surroundings LookAt(Player* bot, float x, float y, float radius);

    struct Danger
    {
        float Loss = 0.0f;              // the share of the bot's health the fight costs
        bool Blocked = false;           // something the bot must not fight joins
        uint32 Joins = 0;               // creatures that join besides the target
        float KillSec = 0.0f;           // the target alone
        std::vector<Creature*> Members; // the creatures that join, for this decision only
        std::string Who;                // the first few that join, "entry:why@yards"
    };
    /// The fight started by pulling \a target and fought at \a spot. \a damagePerSec: what the bot deals (its last kills'
    /// rate), 0 = Bot.Target.Hunt.DefaultKillSec per creature. \a untilSec: when the fight starts.
    Danger Of(Player* bot, Surroundings& around, Creature* target, G3D::Vector3 const& spot, float damagePerSec, float untilSec);

    /// The threat other than \a except whose reach (with \a margin, the wander area and the track of the next
    /// \a trackSec seconds) covers \a p, or nullptr. \a nowOnly: at its position now, wander and track left out.
    Threat const* Covering(Player* bot, Surroundings& around, G3D::Vector3 const& p, float margin, float trackSec, Creature const* except,
        bool nowOnly = false);
    /// The threats other than \a except whose reach covers the walk along \a path; \a avoid: how many of them the bot must
    /// not fight.
    uint32 CoveringPath(Player* bot, Surroundings const& around, std::vector<G3D::Vector3> const& path, float margin, Creature const* except,
        uint32& avoid);

    /// What the spawn data says stands in the grids not loaded yet, read once per grid and hunt.
    struct SpawnPicture
    {
        struct Spawn { float X, Y, Z; bool Avoid; };
        std::map<uint32, std::vector<Spawn>> ByGrid;
    };
    /// The danger of the creature that spawns at \a p, from its neighbours' spawns.
    Danger OfSpawn(Player* bot, SpawnPicture& picture, G3D::Vector3 const& p);

    /// The health of \a c as the bot's damage counts against it.
    double HealthForBot(Player* bot, Creature* c);

    /// The point to land at (or to stand at) for a fight with \a target: walkable floor under open sky, outside every other
    /// creature's reach, with a navmesh path to the target that crosses none. \a standOff: a ranged bot's reach, 0 for
    /// melee, which also takes a point with sight only (no walk) under open sky. \a openSky: nothing above the point. False (with \a why) when there is none.
    bool FindLanding(Player* bot, Surroundings& around, Creature* target, float standOff, float trackSec, bool openSky, G3D::Vector3& out,
        std::string& why);
    /// The nearest point the bot can walk to from \a from that is outside every reach. \a crosses: the walk crosses one.
    bool FindSafePoint(Player* bot, Surroundings& around, G3D::Vector3 const& from, float trackSec, G3D::Vector3& out, bool& crosses);
    /// What a bot hunts and how it gets there (`BotQuestMgr::AdvanceHunt`), kept in the quest controller's state.
    struct State
    {
        enum class Phase : uint8 { Choose, Fly, Walk, Engage, Wait };
        uint32 Step = std::numeric_limits<uint32>::max();   // the target hints' key this hunt belongs to
        uint32 Map = 0;
        uint32 Row = std::numeric_limits<uint32>::max();    // the guide row its candidates come from
        bool Active = false;            // a creature of the step is in range: the hunt owns the approach, the pulls and the wait
        uint32 ActiveCheckMs = 0;
        uint32 OffUntilMs = 0;          // nothing of a sticky row is alive: the row's own action has the bot until then
        Phase Now = Phase::Choose;
        char const* Why = "start";      // why the next choice is made

        ObjectGuid Target;
        uint64 Key = 0;                 // its spawn id, or its guid's counter without one
        G3D::Vector3 TargetAt;          // where it stood when chosen
        G3D::Vector3 Stand;             // where the bot lands or walks to
        float Loss = 0.0f;              // its danger when chosen
        bool Blocked = false;
        bool ByAir = false;
        bool Outside = false;           // the landing is a place the creature is walked to from, not one beside it
        bool Clearing = false;          // not the step's own creature: one of those that would join the fight with it
        uint32 FlyTryMs = 0;
        uint32 FlyTries = 0;
        uint32 ChosenMs = 0;
        uint32 PhaseMs = 0;
        uint32 CheckedMs = 0;
        uint32 YieldSinceMs = 0;        // engaged, but the target layer picks nothing since

        double TargetHealth = 0.0;      // the target's health as the bot's damage counts against it
        uint32 FightMs = 0;             // when the fight with it began
        float DamagePerSec = 0.0f;      // the bot's rate over its last kills, 0 = none measured
        uint32 Kills = 0;

        std::map<uint64, uint32> SkipUntilMs;   // passed over until then; bot-state: owner State
        std::vector<uint64> NoLeg;              // no flight leg starts toward them from here: walked to
        /// The open place a creature under a roof is walked to from, searched once a while per creature.
        struct Entrance { bool Found = false; G3D::Vector3 Of; G3D::Vector3 At; uint32 Ms = 0; };
        std::map<uint64, Entrance> Entrances;   // bot-state: owner State
        std::vector<uint64> Killers;            // the bot died hunting it
        uint32 NoFlyUntilMs = 0;
        uint32 DangerSinceMs = 0;       // every candidate is above the danger limit since
        bool NoneAlive = false;         // the wait is for a respawn
        uint32 NextRankMs = 0;
        bool WaitLogged = false;
        bool HasSafe = false;           // the place outside every reach the bot rests or waits at
        G3D::Vector3 Safe;
        uint32 SafeCheckMs = 0;
        uint32 LootCheckMs = 0;
        std::vector<ObjectGuid> CoveredCorpses;     // corpses inside a reach: left alone; bot-state: owner State
        SpawnPicture Spawns;
    };

    /// A creature other players fight is joined: an elite, or the only one of its entry on the map. Every player on its tap
    /// list gets the credit, and the list has room.
    bool Joinable(Creature const* c);

    /// The navmesh walk \a from -> \a to; false when the mesh does not reach it.
    bool Walk(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<G3D::Vector3>& path);
    /// The way the steering takes when Walk has none: the wider navmesh search's, or the one over an authored open-world link.
    bool LongWalk(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<G3D::Vector3>& path);
}

#endif
