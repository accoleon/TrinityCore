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

#ifndef TRINITYCORE_BOT_PATROL_ORDERS_H
#define TRINITYCORE_BOT_PATROL_ORDERS_H

#include "BotDungeonMgr.h"
#include "BotPatrolRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <functional>
#include <map>
#include <vector>

class Creature;
class Player;

/// A waypoint patrol whose path comes within its aggro reach of a fight's point: `ReturnMs` the estimated walk until it is in
/// reach (0 when in reach now), `PathYd` its distance from the point. For a gather (`Joiners`) also a creature that stands beside the
/// stand; `Chance` how likely it comes, `Together` the number shared by those that come as one (a pack answers its member's call).
struct PatrolJoin
{
    Creature* Patrol = nullptr;
    uint32 ReturnMs = 0;
    float PathYd = 0.0f;
    float Chance = 1.0f;
    uint32 Together = 0;
};

/// The patrol lane of the instance controller: waypoint patrols (alive, hostile, not fighting, aggressive, on a path) whose
/// walk reaches a fight. Its readers:
///   * the stand of a keystone pull (`WatchOf`, `ReachedAt`): the hold spot and a gather's stand are chosen where no patrol that
///     is no part of the pull comes near while the fight is projected to last;
///   * the hold spot's draw test (`DrawPatrols`, `DrawCrossedBy`): a spot whose line from the pack's head crosses a patrol's
///     path within its aggro reach is refused (`BotDungeonMgr::PickHoldSpot`);
///   * the gather capacity lane (`Joiners`): a patrol that meets the party on its walk over the packs or at the stand before the
///     projected kill, and a creature that stands beside the stand, join the candidate's projection with their chance;
///   * the members' stand (`StandSpot`): a fighting non-tank member standing where a patrol's walk reaches within the
///     horizon moves beside the tank (`Group.pull.patrol_stand`), called by the melee posture (`BotAI::UpdateCombatPosture`).
class TC_GAME_API BotPatrolOrders
{
public:
    /// The lane's state: per run (its group) and member, the spot off a patrol's path and until when it holds (getMSTime), and
    /// when the member's own point was last tested.
    struct Stand
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 UntilMs = 0;
        uint32 TestedMs = 0;
        bool Far = false;       // the place farthest from the patrol, no free one: the member keeps it while the patrol comes
    };
    /// The puller's walk between two fights that holds for a patrol: since when, and the last answer.
    struct Pass
    {
        uint32 SinceMs = 0;
        uint32 AskedMs = 0;
        bool Holds = false;
        uint32 SpentMs = 0;     // the waits before the running one (`GatherHolds`, `DrawHolds`)
        uint32 Pulls = 0;       // the run's pulls when it was last asked: until the next pull the waits add up
        bool NoneLogged = false;
        /// The way to the draw the wait began on. It stands while the tank waits: another way asked in the middle of the wait can turn the
        /// answer and send the tank out as the patrol passes.
        std::vector<BotPatrolRules::TrackPoint> Out;
        /// The ways back from the draw's place to the stand (`BotPullApproachOrders::BackWays`), found once for the two places.
        std::vector<std::vector<BotPatrolRules::TrackPoint>> Backs;
        bool BacksFound = false;
        Position BacksFrom;
        Position BacksTo;
        /// The ways from where the tank waits to the draw's place, round the patrols' walk and past parts of it, looked for once the tank's own way is not free.
        std::vector<std::vector<BotPatrolRules::TrackPoint>> Outs;
        bool OutsFound = false;
        Position OutsFrom;
        Position OutsTo;
    };
    /// Chooses where the members wait while \a tank fetches the pack at the end of the way \a pass holds (`Run::ChainState::PartyPlace`), once for a draw.
    static void PlaceParty(Player* tank, BotDungeonMgr::Run& run, Pass const& pass);
    /// The place a tank that waits out of combat steps to off a patrol's walk, until it is there, and when its own place was last tested.
    struct Aside
    {
        uint32 TestedMs = 0;
        bool Walks = false;
        Position Place;
    };
    struct State
    {
        std::map<ObjectGuid, Aside> Asides;  // bot-state: owner State - group -> its tank's step while it waits (`HoldsAside`)
        std::map<ObjectGuid, Pass> Passes;   // bot-state: owner State - group -> its puller's walk
        std::map<ObjectGuid, Pass> Gathers;  // bot-state: owner State - group -> its pull's wait (`GatherHolds`, `DrawHolds`)
        std::map<ObjectGuid, Pass> Backs;    // bot-state: owner State - group -> its wait with the pack drawn (`BackHolds`)
        std::map<ObjectGuid, Pass> RunBacks; // bot-state: owner State - member -> its wait on a run back (`RunBackAnswer`)
        std::map<ObjectGuid, std::map<ObjectGuid, Stand>> Stands;   // bot-state: owner State - group -> member -> its stand
        std::map<ObjectGuid, std::vector<BotPatrolRules::TrackPoint>> Walks;    // bot-state: owner State - patrol -> its whole walk (`OverWalk`)
    };

    /// The waypoint patrols within `BOT_DUNGEON_ROAM_SEARCH_YARDS` of the point whose path reaches it with \a extraYd more
    /// reach, \a skip (may be empty) false.
    static std::vector<PatrolJoin> Reaching(Player* bot, float x, float y, float z, float extraYd,
        std::function<bool(Creature const*)> const& skip);
    /// The patrols the hold spot's draw lines are tested against: those reaching the midpoint of \a bot and \a head, not in
    /// the run's pack.
    static std::vector<PatrolJoin> DrawPatrols(Player* bot, BotDungeonMgr::Run const& run, Creature* head);
    /// The patrol of \a patrols whose aggro reach the line from \a head to \a spot comes within; null when none.
    static Creature* DrawCrossedBy(Player* bot, Creature* head, std::vector<PatrolJoin> const& patrols,
        std::array<float, 3> const& spot);
    /// The patrols that are no part of a pull, each with its walk from now on and how near it may come to the pull's stand
    /// (`BotPatrolRules::StandReach`), watched from the stand's start to its projected end (seconds from now).
    struct StandWatch
    {
        struct Walker
        {
            Creature* Patrol = nullptr;
            std::vector<BotPatrolRules::TrackPoint> Track;
            float Reach = 0.0f;
            float Notice = 0.0f;    // the nearer reach within which it notices the members (`BotPatrolRules::NoticeReach`)
        };
        std::vector<Walker> Walkers;
        float FromSec = 0.0f;
        float ToSec = 0.0f;
    };
    /// The watch of a stand of \a tank's party at \a place or near it from \a fromSec on for a fight of \a fightSec (<= 0: not
    /// known), \a pulled true for the pull's own creatures. \a lateSec: when the tank is there at the latest.
    static StandWatch WatchOf(Player* tank, Position const& place, std::function<bool(Creature const*)> const& pulled, float fromSec, double fightSec,
        float lateSec = 0.0f);
    /// The first second of \a watch at which a patrol comes too near a stand at (\a x, \a y, \a z) in sight of it, that patrol
    /// in \a by; -1 when none does. \a notices: near enough to notice the members, not the wider reach a stand is chosen with.
    static float ReachedAt(Player* tank, StandWatch const& watch, float x, float y, float z, Creature** by = nullptr, bool notices = false);
    /// \a watch with each patrol's reach the nearer one within which it notices the members.
    static StandWatch Noticing(StandWatch watch);
    /// Where a pull is fought: \a place, or the nearest clear point to it when a patrol outside the pull comes there before the projected end.
    struct FightPlace
    {
        Position Pos;
        bool Clear = true;          // no patrol comes to \a Pos
        bool Moved = false;
        float PatrolSec = -1.0f;    // when a patrol first comes to the place asked for (-1: none does)
        Creature* By = nullptr;
        float FromSec = 0.0f;       // the fight there, in seconds from now
        float UntilSec = 0.0f;
        uint32 Tested = 0;
    };
    /// The place of the fight of the creatures \a own (and the run's pack), the first of \a places that no patrol comes to or that has a clear point
    /// near it, else one from which no patrol notices a member: the gather's plan and its projection both take it from here. The first is kept when none has.
    static FightPlace PlaceOf(Player* tank, BotDungeonMgr::Run const& run, std::vector<Position> const& places, std::vector<ObjectGuid> const& own, bool walks,
        double fightSec);
    /// Where a gather of \a pack (in its order) without a stand of its own is fought: at its last pack, else back at the one before it, and so
    /// on. A creature that walks a path is no place; when all do, the last one.
    static std::vector<Position> PlacesOf(std::vector<Creature*> const& pack);
    /// Whether the gather of \a pack waits this tick: a patrol outside it would come to the party on its walk over the packs or at
    /// the stand, and a wait of at most `GATHER_WAIT_MS` in all lets it go by (`BotPatrolRules::GatherDelay`). A tank far from its first pack walks on
    /// and asks again on the way (`BotPatrolRules::WaitsHere`).
    static bool GatherHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack, Position const* stand,
        uint32 now);
    /// Whether `DrawHolds` chooses the second at which the puller sets out: nothing is drawn yet, and the gather is brought to the waiting party. Its way
    /// is then planned without the patrols, whose present places say nothing of the walk.
    static bool TimesDraw(Player* tank, BotDungeonMgr::Run const& run);
    /// The same as `GatherHolds` on the way to the first draw, from where the tank is now, until something of the pull is drawn or a member fights
    /// (`BotPatrolRules::DrawWaits`): a gather's and a single pull's. \a ahead: the waypoints left before the leg's creature. One bound for both.
    /// A pack brought back to a `Party` stand is looked at in time: the way to the draw, the draw, and the ways back (`BotPatrolRules::FetchDelay`),
    /// with a wait of at most `FETCH_WAIT_MS`. \a taken receives the way to the draw's place that is walked instead of \a ahead (empty: \a ahead is).
    static bool DrawHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, std::vector<Position> const& ahead, uint32 now,
        std::vector<Position>& taken);
    /// The ways back from \a from that `BackHolds` judged, for `BotPullApproachOrders` to take one of.
    static std::vector<std::vector<BotPatrolRules::TrackPoint>> BacksOf(BotInstanceController& controller, BotDungeonMgr::Run const& run, Position const& from);
    /// The patrol nobody fights, no part of the pack of \a run, whose whole walk leads within \a radius of (\a x, \a y) on its height: ground laid
    /// there strikes it as it comes by. Null when none does.
    static Creature* OverWalk(BotInstanceController& controller, Player* member, BotDungeonMgr::Run const& run, float x, float y, float z, float radius);
    /// Whether \a tank, which waits out of combat for its party, is on its way to the nearest place that no patrol comes to in the next seconds
    /// (`PlaceOf`), because one comes to where it stands. False: it stands where it is.
    static bool HoldsAside(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, uint32 now);
    /// The patrol nobody fights, no part of the pack of \a run, whose walk leads within \a radius of (\a x, \a y) in the next \a sec seconds, its reach
    /// counted in: a strike there that lands later, or again, hits it. Null when none does.
    static Creature* ComesBy(Player* member, BotDungeonMgr::Run const& run, float x, float y, float z, float radius, float sec);
    /// Whether the tank, with the pack drawn on it, stands where it drew it this tick: a patrol would meet it on every way back to the stand, and
    /// after at most `BACK_WAIT_MS` one is free.
    static bool BackHolds(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 now);
    /// How \a tank passes the patrols that are no part of the run's pack on \a way when it sets out now, the nearest one in \a by (null: none near).
    static BotPatrolRules::Passing PassingOn(Player* tank, BotDungeonMgr::Run const& run, std::vector<BotPatrolRules::TrackPoint> const& way, Creature*& by);
    /// Whether no patrol comes to a fight at \a place that begins now.
    static bool FightClear(Player* tank, BotDungeonMgr::Run const& run, Position const& place);
    /// What \a member does on its run back along \a way (its own place first) about every patrol nobody fights (`BotPatrolRules::RunBackOf`).
    static BotPatrolRules::RunBack RunBackAnswer(BotInstanceController& controller, Player* member, BotDungeonMgr::Run const& run,
        std::vector<BotPatrolRules::Point> const& way, uint32 now);
    /// The creatures that are no part of \a pack and may join its fight before the projected end (\a fightSec; < 0: not killed), with their
    /// chance: a waypoint patrol that meets the party on its walk or at the stand (`BotPatrolRules::Comes`), and a creature that stands
    /// beside the stand, with those it calls (`BotPatrolRules::WakeChance`). The fight is at \a stand, without one at `PlacesOf`,
    /// moved as the plan moves it (`PlaceOf`); a patrol that comes to a place with no clear one near it joins (`BotPatrolRules::StandChance`). \a walks: the tank
    /// walks from where it is over the packs now; false: the fight is a later one, only its own place counts.
    static std::vector<PatrolJoin> Joiners(Player* tank, BotDungeonMgr::Run const& run, std::vector<Creature*> const& pack, Position const* stand,
        double fightSec, bool walks = true);
    /// The spot of \a member, a fighting non-tank member of a run, while it stands where an un-engaged patrol's path comes
    /// within its aggro reach in the next horizon: a point beside the tank that the patrol's walk does not reach, without one the point
    /// round the tank it stays farthest from (`BotPatrolRules::FarthestPlace`). False leaves
    /// the member's posture in charge.
    static bool StandSpot(Player* member, float& x, float& y, float& z);
    /// Whether \a puller, on a walk out of combat to (\a x, \a y, \a z), stands still this tick: a waypoint patrol the
    /// keystone route does not pull would meet the party on the way, and a wait of at most `PASS_MAX_MS` lets it walk by
    /// (`BotPatrolRules::WalkDelay`). False without a keystone route. \a walksOn: the walk goes on while members fight, so it looks then too
    /// (`BotPatrolRules::WalkLooks`), and waits up to `FETCH_WAIT_MS`.
    static bool WalkHolds(BotInstanceController& controller, Player* puller, BotDungeonMgr::Run const& run, float x, float y, float z,
        char const* walk, bool walksOn = false);
    /// Whether a patrol the route does not pull meets \a puller on the straight way to (\a x, \a y) if it leaves now.
    static bool WalkMeets(Player* puller, BotDungeonMgr::Run const& run, float x, float y);
    /// Whether such a patrol meets \a puller on the walk \a way to a pull and back again with it.
    static bool FetchMeets(Player* puller, BotDungeonMgr::Run const& run, std::vector<BotPatrolRules::Point> const& way);
};

// The state under a name a header declares without this one.
struct BotPatrolState : BotPatrolOrders::State { };

#endif // TRINITYCORE_BOT_PATROL_ORDERS_H
