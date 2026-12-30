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

#ifndef TRINITYCORE_BOT_DUNGEON_RUN_H
#define TRINITYCORE_BOT_DUNGEON_RUN_H

#include "BotWayTypes.h"
#include "BotWayBody.h"
#include "BotPullWait.h"
#include "BotPullTypes.h"
#include "BotCarryShut.h"
#include "BotAreaHold.h"
#include "BotThreatPicture.h"
#include "BotCorridorRules.h"
#include "BotDungeonRoute.h"
#include "BotGateSpawn.h"
#include "BotPatrolRules.h"
#include "BotPullChain.h"
#include "BotRecoveryRules.h"
#include "BotRunTick.h"
#include "BotWalkGauge.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "Position.h"
#include <array>
#include <deque>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class Creature;
class Map;
struct BotGuideRoute;
struct BotGuideStep;

/// One `characters.bot_dungeon_boon` row - an object a member uses for a party aura while the boss's guide step is
/// current: used while a living member lacks `Aura` (or holds it under `RefreshS` seconds when that is set). A
/// member that meets the use's spellclick conditions uses it; else a member that knows `FormSpell` casts it first.
struct BotDungeonBoon
{
    uint32 MapId = 0;
    uint32 BossEntry = 0;
    uint8 UseType = 0;          // 1 gameobject, 2 creature
    uint32 Entry = 0;
    uint32 Aura = 0;
    uint32 RefreshS = 0;
    uint32 FormSpell = 0;
};

/// One dungeon run: the group, the puller, the pack being fought and the
/// run's own counters. Keyed by the group's guid in its `BotInstanceController`.
struct BotDungeonRun
{
    ObjectGuid Group;
    /// The run's own bound on a keystone gather's creatures (0: none), in place of `Bot.Dungeon.GatherMaxCreatures`.
    Optional<uint32> GatherMax;
    /// False: the run carries no route pull into a boss (`.bots dungeon carry`).
    bool CarryAllowed = true;
    uint32 MapId = 0;
    uint32 DungeonId = 0;
    /// The instance the run is in (0 until a member is seen on the run's map), the join key of its
    /// structured-log rows.
    uint32 InstanceId = 0;
    /// The party's puller (its tank, by the finder's role or the
    /// specialization's - `BotLfgMgr::IsPartyTank`).
    ObjectGuid Tank;
    /// The pack the party is on: the living creatures of the cluster the
    /// puller opened on, and which of them are still alive (a death is the
    /// transition, so the kill is logged once).
    std::vector<ObjectGuid> Pack;
    std::map<ObjectGuid, bool> PackAlive;   // bot-state: owner BotDungeonRun
    /// The tank's trail out of combat, newest last, one point every `BOT_DUNGEON_TRAIL_STEP_YD`;
    /// the hold spot's candidates behind the pull point.
    std::deque<std::array<float, 3>> Trail;   // bot-state: owner BotDungeonRun
    uint32 Pulls = 0;
    uint32 Kills = 0;
    uint32 Deaths = 0;
    /// Every member's alive flag at its last observed tick: death is a
    /// transition, and it is observed from whoever is still alive.
    std::map<ObjectGuid, bool> Alive;   // bot-state: owner BotDungeonRun
    /// The *entry settle*: the run has just landed and
    /// waits for its party to arrive and show it is there before the tank
    /// walks or pulls anything. `Entry` is the phase itself (false for good
    /// once it releases); its clocks are `GatherState`'s `Entry*`.
    bool Entry = false;
    uint32 StartedMs = 0;
    /// The wipe latch (the wipe cascade, `WipeState`).
    bool Wipe = false;
    /// The run's own entrance (R5): the position the party was first seen at
    /// on this map, captured once per run. Never the instance script's
    /// `GetEntranceLocation()` - that is a `world_safe_locs` id nothing in this
    /// tree sets (map 34 has no script at all), which is exactly the dead
    /// accessor the reference had to replace with its own `inside_entrance_*`.
    uint32 EntranceMap = 0;
    float EntranceX = 0.0f;
    float EntranceY = 0.0f;
    float EntranceZ = 0.0f;

    // --- the ending phase (the finish half of) ------------
    //
    // The finder *completes* a dungeon by flipping every member to
    // `LFG_STATE_FINISHED_DUNGEON`, and it does so in the same tick as the
    // final encounter's killing blow (`LFGMgr::OnDungeonEncounterDone` ->
    // `FinishDungeon`). Standing the run down on that state - which is what
    // `IsDrivingRun` did - lost the kill that ended the dungeon (never
    // credited, never logged, its corpse never looted) and left the party
    // standing in the instance until the finder janitor tore the claim down.
    // The ending phase is the answer: the run keeps its own book instead, long
    // enough to credit, log and loot the last pack, and then takes every
    // member out of the finder group and out of the instance.
    bool Ending = false;

    // --- the compiled *dungeon* guide of this run's map -------------------------------------------------------
    //
    // A run whose instance map has a compiled dungeon guide (`bot_dungeon_guide`
    // -> `bot_guide_step.instance_map`) is *guide-driven*: the guide's boss
    // order and its `|goto` coordinates (already resolved to world points by
    // the compiler) decide where the puller takes the party, and the current
    // step's role-tagged `|tip` lines go to the members holding that role. A
    // map with no guide keeps the proximity pack finder - that is the control.
    bool Guided = false;
    BotGuideRoute const* Guide = nullptr;

    /// The kill book and the loot pass (BotCompletionOrders.cpp).
    struct KillBookState
    {
        /// The run's *kill book*: what the party actually
        /// killed in this instance, by guid - and not only what the puller
        /// committed to. `CreditKillBook` credits the book, so a boss the *assist*
        /// picked up is counted like one the pull opened on. `BookCounted` is what `run.Kills` has already
        /// credited - a creature that respawns under the party is reaped again but
        /// is still one kill - and `Lootable` is the credited corpses the party has
        /// not looted yet (the loot half of credit → loot → leave, on
        /// the corpses the book saw die rather than on the committed pack alone).
        struct BookEntry
        {
            uint32 Entry = 0;
            std::string Name;
        };
        std::map<ObjectGuid, BookEntry> Book;   // bot-state: owner BotDungeonRun
        std::set<ObjectGuid> BookCounted;   // bot-state: owner BotDungeonRun
        /// The creatures of the book still to be counted, in its order, as found on `UncountedMap` at `UncountedChanges`
        /// (`BotEncounter::CreatureChangesOn`): not read once a creature entered or left the map.
        std::vector<Creature*> Uncounted;
        Map const* UncountedMap = nullptr;
        uint32 UncountedChanges = 0;
        std::set<ObjectGuid> Lootable;   // bot-state: owner BotDungeonRun
        /// When the book last observed the party's surroundings and when the loot
        /// pass last ran (`BOT_DUNGEON_BOOK_SCAN_MS` /
        /// `BOT_DUNGEON_LOOT_INTERVAL_MS`). Both are per *run*, so a five-member
        /// party scans and loots once a second, not five times a tick.
        uint32 BookScanMs = 0;
        uint32 BookCreditTickMs = 0;   // the game time of the world tick the kill book was last credited in
        uint32 LootScanMs = 0;
    };
    KillBookState KillBook;

    /// The world tick each piece of the run's own bookkeeping last ran in (`BotRunTick::Stamp`): the first
    /// member to reach it in a world tick does it for the run (BotInstanceControllerRun.cpp).
    struct TickStamps
    {
        BotRunTick::Stamp Sync;         // SyncRun
        BotRunTick::Stamp Completion;   // UpdateCompletion
        BotRunTick::Stamp Pack;         // UpdatePack's pack liveness and clear
    };
    TickStamps Tick;

    /// The committed pack's clocks, the pull row's counts and the puller's holds (BotPullerOrders.cpp).
    struct PullState
    {
        bool PackClearedLogged = false;
        uint32 PackClearedMs = 0;
        /// When the current pack was pulled, for the close-in watchdog.
        uint32 PackStartedMs = 0;
        /// The close-in watchdog's clock. `PackIdleMs` is the time
        /// the party has made no progress on the current pack (reset every tick a member
        /// lost health or died; combat flags are true by construction); `PackLastTickMs` is the last tick that
        /// advanced it (0 after a wipe or the puller's death, so that time is not
        /// counted); `PackEngaged` says a member was ever fought; `PackWalkClear`
        /// says the guided walk's clear-the-way pick chose the pack.
        uint32 PackIdleMs = 0;
        uint32 PackLastTickMs = 0;
        bool PackEngaged = false;
        /// Last tick's health of each pack member: the close-in clock resets only
        /// when one of these drops or a member dies (progress on the pack).
        std::map<ObjectGuid, uint64> PackHealth;   // bot-state: owner BotDungeonRun
        bool PackWalkClear = false;
        /// The pack is a ranged pull (`RangedPullHead`): the tank taunted it from where it stands and holds there; the
        /// pack's idle timeout gives it up.
        bool PackRanged = false;
        /// The controller's walk plan of the pull (`BotPullApproachOrders`): the committed pull asks for it
        /// (`Asked`, the puller holds), the controller plans its legs (`Planned`) and issues the current leg to the
        /// puller as a pull-walk order. Leg 0 opens the pull; on a chained pull each further leg draws one more
        /// creature of the gather. A leg's waypoints keep its walk out of the aggro radius of every creature the pull
        /// does not take.
        enum class WalkPlanState : uint8 { None, Asked, Planned };
        struct WalkLeg
        {
            ObjectGuid Target;
            uint32 Entry = 0;
            uint64 Spawn = 0;
            std::vector<BotPullApproach::WalkPoint> Waypoints;
            bool Replanned = false;     // the leg's way was planned again from where the puller stood
            bool Drawn = false;         // the leg's creature was drawn from range (the puller's taunt)
            std::vector<ObjectGuid> Members;    // the rest of the leg's pack: drawn with it (assistance, a formation)
            bool Deferred = false;      // the leg had no way round while the drawn creatures fought: moved to the end once
            std::vector<ObjectGuid> Struck;     // its casters the puller struck as it passed them, already in the fight
            uint32 DrawFailedMs = 0;    // the puller's last refused draw of the leg's creature
            uint32 DrawRetryMs = 0;     // the next try waits this long after it
            bool StandOwn = false;      // a `Party` stand's own pack: the gather's last legs, never drawn early from range
            bool Promoted = false;      // it stood on the way to another leg's creature and is drawn before it
            bool TakenAlong = false;    // it stood on the way and joined the gather: no pull of the chain's own
            uint32 JoinedMs = 0;        // a gather: when the leg's pack joined the fight (0: not yet)
            bool PastDrawn = false;     // the drawn creatures ahead of the puller closed every way to it: it walks past them
            bool PassesNear = false;    // it passes the creatures the logs leave alone nearer than they do, outside their aggro radius
            bool WalkAsked = false;     // its way leads through a patrol's walk: a later leg off that walk was looked for once
            bool Closed = false;        // creatures that stand close every way to it and the party does not live through them now
            float MarginYd = -1.0f;     // the margin past the aggro radius its way round keeps (negative: the walk's own)
            float ReachYd = 0.0f;       // its way round ends this near the creature, which notices the puller or is taunted from there (0: at it)
        };
        WalkPlanState Walk = WalkPlanState::None;
        uint32 WalkAskedMs = 0;
        uint32 WalkRoundMs = 0;         // the last search over the floor for a way round while the puller holds
        ObjectGuid WalkHead;
        bool WalkChainAllowed = false;  // the commit allows a chained gather (no member was fighting)
        bool WalkGather = false;        // the plan gathers a chained pull (`Chain.ChainGathering` from the plan on)
        bool WalkRegroup = false;       // every creature is drawn: the puller brings the pack to the members' wait point
        uint32 TrailPullMs = 0;         // the last pull on a caster behind the walk to the stand (0: none), failed ones included
        uint32 WalkCollapseMs = 0;      // the puller stands at the wait point for the pack to close on it since then (0: not yet)
        bool WalkCollapseAsked = false; // the projection of the boss beside the closing pack was asked
        uint32 WalkCollapseTurns = 0;   // the puller's turns to face the pack while it closes (`BotPullApproachOrders::Collapse`)
        std::string WalkStopWhy;        // the gather stopped drawing before its last creature (timeout, tank_health, joined; empty: it drew every one)
        ObjectGuid WalkCarryBoss;       // a carry gather: the boss before which its pack is fought
        std::vector<WalkLeg> WalkLegs;   // bot-state: owner BotDungeonRun
        uint32 WalkLegIdx = 0;
        uint64 WalkOrder = 0;           // the open pull-walk order of the current leg (0: none)
        bool WalkTimed = false;         // its way was chosen by where the patrols will be (`BotPatrolOrders::DrawHolds`), not by where they are
        bool WalkTaken = false;         // ... and by `BotPatrolOrders::DrawHolds`, which looks at the patrols on it again itself
        uint32 WalkTimedMs = 0;         // the last look at the patrols the way of a gather's leg meets
        uint32 WalkHoldSinceMs = 0;     // the current leg has had no way round since then (0: it has one)
        BotPullApproach::ClosedFor LeftAloneCloses;     // creatures the logs leave alone close the way to the pull; outlasts the plan
        /// The puller's wait before the leg of a creature that imprisons members (`BotPullJail`).
        struct JailState
        {
            BotPullJail::Wait Wait = BotPullJail::Wait::None;
            ObjectGuid Leg;             // the leg's creature PartyMs is counted for
            ObjectGuid Settled;         // the leg's creature the puller goes on to without a further wait
            ObjectGuid UnderWay;        // the far leg's creature the puller goes on to while a jailer fights
            uint32 TickMs = 0;          // when the wait was last counted
            uint32 PartyMs = 0;
            uint32 PrisonMs = 0;        // stood for the prison at hand
            uint32 HeldMs = 0;          // all waits of the gather: its bound does not count them
            uint32 HazardCheckMs = 0;
            bool HazardMeets = false;
            Position CoverPos;          // where the puller waits out an instance hazard (`Wait::Cover`)
            uint32 HealthSinceMs = 0;   // the wait for the puller's own health under way (`Wait::Health`)
            uint32 HealthMs = 0;        // the gather's ended ones
            uint32 HealerSinceMs = 0;   // the wait for the healer under way (`Wait::Healer`)
            uint32 HealerEndMs = 0;     // when the last one ended (0: none was)
            uint32 HealerMs = 0;        // the gather's ended ones
            ObjectGuid Trail;           // the creature behind that the puller waits for (`Wait::Trail`)
            uint32 TrailSinceMs = 0;
            uint32 TrailEndMs = 0;      // when the last such wait ended (0: none was)
            uint32 TrailMs = 0;         // the gather's ended ones
            uint32 TrailCheckMs = 0;
            ObjectGuid Member;          // the member held away from the party that the puller waits for (`Wait::Member`)
            uint32 MemberSinceMs = 0;
            uint32 MemberMs = 0;        // the gather's waits for one
            uint32 PassingSinceMs = 0;  // the wait for a patrol that passes the next creature (`Wait::Passing`)
            uint32 PassingMs = 0;       // the gather's ended ones
        };
        JailState Jail;
        /// The caster that stands off from the stand and that the puller interrupts at its feet before it goes there.
        struct FetchState
        {
            uint32 Chain = 0;           // the chain it is asked for
            ObjectGuid Caster;
            uint32 SinceMs = 0;
            uint32 MovedMs = 0;         // the last move sent
            bool Over = false;          // it was interrupted, or the puller goes without it
        };
        FetchState Fetch;
        uint32 WalkLowMs = 0;           // the puller's health is below what ends a draw since then (0: it is not)
        uint32 WalkCheckMs = 0;         // the controller's last check of the current leg's way
        uint32 WalkJoinedMs = 0;        // the last look for creatures no part of the gather that fight along
        std::size_t WalkJoined = 0;     // how many of them the fight was last projected with
        uint32 WalkSecureSinceMs = 0;   // the puller works the drawn creatures it does not hold yet since then (0: it walks)
        uint32 WalkSecureSpentMs = 0;   // the gather's time spent working drawn creatures
        uint32 WalkSecureLeg = 0;       // the leg (index + 1) `WalkSecureLegSpentMs` belongs to
        uint32 WalkSecureLegSpentMs = 0;
        /// Creatures seen fighting the party during the current pull that are not in `Pack` (one
        /// `Group.pull.add` row each).
        std::set<ObjectGuid> AddsSeen;   // bot-state: owner BotDungeonRun
        uint32 DeathsBefore = 0;        // the run's deaths as the current pull was picked
        /// The last creatures of the pack before, dying at the members' hands while the puller goes for the next pull
        /// (`BotPrepOrders::UpdateLeftover`), and since when: they count neither as the party's fight nor as a pull.
        std::set<ObjectGuid> Leftover;   // bot-state: owner BotDungeonRun
        uint32 LeftoverSinceMs = 0;
        /// The creatures left by the packs before that still live, whatever became of the pull brought to them: a few members end them first (`BotFinish`).
        std::set<ObjectGuid> Finish;     // bot-state: owner BotDungeonRun
        uint32 LeaveWalkMs = 0;         // when the puller last walked on from it (`BotPullApproachOrders::LeavesFight`)
        /// `OverlapPull` of a boss no route pull names (the guide's kill step).
        static constexpr uint32 OVERLAP_BOSS = 0xFFFFFFFF;
        /// The creatures in `Leftover` live on: the route pull (its number) the puller brings to them, 0 while they only die
        /// out; the boss it brings (empty: a pack); how long the pull may take to open; and the run's pull count when it left them.
        uint32 OverlapPull = 0;
        ObjectGuid OverlapBoss;
        uint32 OverlapPickMs = 0;
        uint32 OverlapPulls = 0;
        /// What last kept that pull from the puller, or how its walk to the boss ended (the `held_by` of its last row).
        std::string OverlapHeld;
        /// The next boss of the guide (the cooldown reserve's question, `NextBossOf`), refreshed by the puller every
        /// `BOT_DUNGEON_NEXT_BOSS_REFRESH_MS`: whether one is left, its entry and where it stands (the live creature,
        /// else its kill step's point; `NextBossHasPoint` false when neither is on the run's map).
        bool NextBossKnown = false;
        bool NextBossHasPoint = false;
        uint32 NextBossEntry = 0;
        float NextBossX = 0.0f;
        float NextBossY = 0.0f;
        uint32 NextBossRefreshMs = 0;
    };
    PullState Pull;

    /// The chained pull (`BotPullChainOrders`).
    BotPullChain::State Chain;

    /// The pull route the run follows (BotPullerOrdersRoute.cpp, `bot_dungeon_route_pull`).
    struct PullRouteState
    {
        /// The run difficulty the route was last resolved for (`BotDungeonRoute::RunDifficulty`; 0 = never) and its
        /// route (null = the map has none for it: every pack is pulled as before).
        uint32 Difficulty = 0;
        /// The id of that route among the difficulty's (`bot_dungeon_route`; 0 = the guide's own).
        uint32 RouteId = 0;
        std::shared_ptr<BotDungeonRoute::Route const> Route;
        /// The guide's own route; `Route` is it with the enemy forces lane's changes (`BotForcesOrders`).
        std::shared_ptr<BotDungeonRoute::Route const> Guide;
        /// The route pull and the head the last `route` pick chose (0 / empty = none yet).
        uint32 LastPull = 0;
        ObjectGuid LastHead;
        /// The creatures a pick walked past because they are off the route, each named once.
        std::set<ObjectGuid> WalkedPast;   // bot-state: owner BotDungeonRun
        /// Whether the puller has a way round a later route pull to the head `WayHead` (`BotPullApproachOrders::WayRound`),
        /// asked again once this old.
        ObjectGuid WayHead;
        uint32 WayMs = 0;
        bool WayFound = false;
        std::vector<BotPatrolRules::Point> Way;     // that way, from the puller to the head
        /// The keystone level of the run (0: no challenge mode), read with the route.
        uint32 KeyLevel = 0;
    };
    PullRouteState PullRoute;

    /// The one view of the route the lanes that lead the tank read (`BotRouteView`).
    struct RouteViewState
    {
        enum class Place : uint8 { ThisPull, OtherPull, Unplanned };
        /// A living creature of the instance: its place in the route and the yards the corridor's table keeps from it (0: its aggro radius).
        struct Stander
        {
            ObjectGuid Guid;
            uint64 Spawn = 0;
            Place In = Place::Unplanned;
            float KeepYd = 0.0f;
        };
        std::vector<Stander> Standers;                          // bot-state: owner BotDungeonRun
        uint32 ReadMs = 0;
        bool Resolved = false;                                  // `Way` was looked up for `RouteId`
        uint32 RouteId = 0;
        std::shared_ptr<BotCorridorRules::Corridor const> Way;
        std::vector<BotCorridorRules::Stretch> Whole;           // bot-state: owner BotDungeonRun - every stretch of it
        std::vector<BotPullApproach::Drop> Drops;               // bot-state: owner BotDungeonRun - the ledges the corridor leads over, up to the pull after the next one
        std::map<uint32, uint32> DropsReadMs;                   // bot-state: owner BotDungeonRun - route pull -> when its stretches were read; 0: read for good
        uint32 NoWayMs = 0;                                     // the last walk that found no free way inside
        uint32 PatrolMs = 0;                                    // the puller waits since then for a patrol that shuts the corridor
        uint32 MembersMs = 0;                                   // it waits since then for members a patrol holds
        uint32 LedMs = 0;                                       // the last search for a way between two pulls
        bool Entered = false;                                   // the tank has stood in it
        bool Left = false;
        uint32 LeftMs = 0;
    };
    RouteViewState RouteView;

    /// The carry lane's decisions (`BotCarryOrders`, route pulls carried into a boss's pull: `route ... into BOSS`),
    /// read by the pickers, the pull walk, the target lane and the members.
    struct CarryState
    {
        /// When the lane last decided (getMSTime(); 0 = never).
        uint32 PlanMs = 0;
        /// Per carry boss entry read so far: the boss while it can be pulled (empty: it waits).
        std::map<uint32, ObjectGuid> Ready;   // bot-state: owner BotDungeonRun
        /// The ready bosses whose gate is still short: their pack is gathered while the last uses are spent.
        std::set<uint32> Opening;   // bot-state: owner BotDungeonRun
        /// Since when such a pack is left alone for a use beside it that a blow breaks (getMSTime(); 0 = no such use is open).
        uint32 PeaceHeldMs = 0;
        /// The boss whose pack the puller, on its way to it with none of it drawn, stands for until such a use can end in time (0 = none).
        uint32 PeaceWaits = 0;
        /// The `off` row of a run with its carry off is written.
        bool OffNamed = false;
        /// The creatures that wait, walked past, until their boss can be pulled: the carried pulls' creatures, the
        /// creatures standing beside them (a pull of one would wake the carried pack), and the pulls deferred because
        /// the walk to them has no way round a waiting creature. Rebuilt on each decision.
        std::map<ObjectGuid, uint32> Waiting;   // bot-state: owner BotDungeonRun - creature -> the carry boss entry it waits for
        /// The carry bosses whose pack was projected beside them as it became the party's next pull (once a run).
        std::set<uint32> Weighed;   // bot-state: owner BotDungeonRun
        /// The carry bosses that fought the party or died: their carried and deferred pulls wait no more.
        std::set<uint32> Done;   // bot-state: owner BotDungeonRun
        /// The gathers for each carry boss that drew nothing.
        std::map<uint32, uint32> NothingDrawn;   // bot-state: owner BotDungeonRun
        /// The carry bosses the puller does not pull yet (a carried pull of it still lives, not gathered), and since when
        /// each has been ready while held (the hold is bounded).
        std::set<uint32> HeldBosses;               // bot-state: owner BotDungeonRun
        std::map<uint32, uint32> ReadyHeldMs;      // bot-state: owner BotDungeonRun
        /// Route pulls deferred behind a carry: route pull number -> the carry boss entry. They wait until that boss
        /// fights the party or is dead.
        std::map<uint32, uint32> Deferred;   // bot-state: owner BotDungeonRun
        /// The puller's walk that has no way round the waiting creatures, and those creatures (its last answer).
        BotCarryRules::Shut Shut;
        std::set<ObjectGuid> ShutBy;      // bot-state: owner BotDungeonRun
        /// The waiting creatures named as woken before their boss could be pulled (one row each), and the neighbours
        /// named as waiting.
        std::set<ObjectGuid> Woken;       // bot-state: owner BotDungeonRun
        std::set<ObjectGuid> Named;       // bot-state: owner BotDungeonRun
        /// The boss pulled with carried creatures alive and those creatures (the target lane's carried adds while the boss
        /// fight lasts).
        ObjectGuid Boss;
        /// When that boss was pulled (getMSTime(); 0: not since the run began): `pack_stacked` waits a few
        /// seconds from there for the pack.
        uint32 PulledMs = 0;
        std::set<ObjectGuid> Carried;     // bot-state: owner BotDungeonRun
        /// Since when each carried creature out of the boss's reach stands still, and when the puller's last pull of one was refused.
        std::map<ObjectGuid, uint32> StillMs;   // bot-state: owner BotDungeonRun
        uint32 PullFailedMs = 0;
        /// The members' place on the floor of a boss whose fight hurts outside it (`BotBossFloorOrders`).
        struct FloorState
        {
            ObjectGuid Boss;                // empty: no such boss
            bool Hurts = false;             // its floor hurts outside; else the party keeps to the ground round it
            bool HasPlace = false;
            Position Place;
            bool Takes = false;             // the party takes the boss beside the gathered pack: the puller waits for the members only
            uint32 SinceMs = 0;             // the party goes to the place for the boss's pull since then
            uint32 AskedMs = 0;             // the puller last asked for the boss (0: not in this wait)
            uint32 SpentMs = 0;             // the wait ran out, or no place was found, then
            uint32 BegunMs = 0;             // the puller's opener on the boss was cast then
            std::string_view Named;         // the result of the last row
        };
        FloorState Floor;
        /// The puller's walk to a boss that is not attackable yet, as last measured (`BotCarryOrders::LeavesForBoss`).
        float WakeWalkYd = 0.0f;
        uint32 WakeWalkMs = 0;              // measured then (0: never)
    };
    CarryState Carry;

    /// The tank's hold spot and the sight pull (BotTankOrdersSpot.cpp).
    struct SpotState
    {
        /// The hold spot the tank picked when the current pack was pulled: where it holds the fight
        /// (no un-engaged hostile's aggro radius reaches it), when the pack was first seen fighting the party
        /// (`HoldOpenedMs`, the wait's start), and the rows' throttles.
        bool HoldSpotSet = false;
        float HoldX = 0.0f;
        float HoldY = 0.0f;
        float HoldZ = 0.0f;
        uint32 HoldOpenedMs = 0;
        bool HoldReturnLogged = false;
        /// The spot wait's approach test: the target it watches, when that target last came
        /// `BOT_DUNGEON_HOLD_SPOT_COME_YD` closer to the spot, its closest distance to the spot so far, and the
        /// target the wait was given up for because it was not coming.
        ObjectGuid HoldComeTarget;
        uint32 HoldComeSinceMs = 0;
        float HoldComeBestYd = 0.0f;
        ObjectGuid HoldNotComingTarget;
        /// The unsafe-target hold's bound: the target held against, when the hold on it began, its
        /// closest distance to the tank so far, and the target the hold was released for.
        ObjectGuid HoldTarget;
        uint32 HoldTargetSinceMs = 0;
        float HoldTargetBestYd = 0.0f;
        ObjectGuid HoldReleasedTarget;
        /// The target whose unsafe hold was kept past `BOT_DUNGEON_UNSAFE_HOLD_MS` because the aggro radius it
        /// stands in is an encounter boss's (one `hold_spot result=kept_boss` row per target).
        ObjectGuid HoldBossKeptTarget;
        /// The target the tank chases through the melee gate because the point it stands on plus the party's
        /// spread is inside an encounter boss's aggro radius (`hold_spot result=kept_boss then=melee_gate`).
        ObjectGuid HoldGateTarget;
        /// The sight pull (`TankSightPull`): the target whose melee points are all inside an encounter boss's
        /// aggro radius, the phase (1 taunt: the tank waits for the target to turn on it; 2 moving: the party stands on
        /// the point out of the target's sight), the point, when the pull started / its phase began / the tank last
        /// asked for it, the targets a pull ended for in this pull (one each), and each member's own point near it.
        ObjectGuid SightTarget;
        uint8 SightPhase = 0;
        float SightX = 0.0f;
        float SightY = 0.0f;
        float SightZ = 0.0f;
        uint32 SightStartMs = 0;
        uint32 SightPhaseMs = 0;
        uint32 SightSeenMs = 0;
        uint32 SightTestMs = 0;
        float SightSpreadYd = 0.0f;   // the spread the pull's start, stop and end test the target's point with
        std::set<ObjectGuid> SightDone;   // bot-state: owner BotDungeonRun
        std::map<ObjectGuid, std::array<float, 3>> SightMemberSpot;   // bot-state: owner BotDungeonRun
    };
    SpotState Spot;

    /// The movement gates (BotWakeGate.cpp) and the guide boons (BotBoonOrders.cpp).
    struct GateState
    {
        std::map<ObjectGuid, std::pair<uint32, uint32>> PetRefusedBy;   // bot-state: owner BotDungeonRun - pet -> (last row ms, refusals since)
        uint32 MoveRefusedLogMs = 0;
        /// Per member, the last `Group.pull.move_refused` / `Group.pull.open_refused` row's time and the
        /// refusals counted since it (the rows are throttled per member, the count is not lost).
        std::map<ObjectGuid, std::pair<uint32, uint32>> MoveRefusedBy;   // bot-state: owner BotDungeonRun
        std::map<ObjectGuid, std::pair<uint32, uint32>> OpenRefusedBy;   // bot-state: owner BotDungeonRun
        /// Per member, the last answer of `ProcOpenAllowed` and the hold it belongs to.
        struct ProcHold { ObjectGuid Target; uint32 TestMs = 0; bool Allowed = true; BotAreaReach::Hold Hold; };
        std::map<ObjectGuid, ProcHold> ProcHolds;   // bot-state: owner BotDungeonRun
        /// Per healer, since when it keeps a heal back for the tank's first strike and when it last asked (`HealWaitsForTank`).
        std::map<ObjectGuid, std::pair<uint32, uint32>> HealHeldMs;   // bot-state: owner BotDungeonRun
        /// Creatures a member's or a member's pet's spell opened on outside the pack (one
        /// `Group.pull.area_hit` row each, for the run).
        std::set<ObjectGuid> OpenHitSeen;   // bot-state: owner BotDungeonRun
        /// The boons (`bot_dungeon_boon`), decided by the controller (`BotBoonOrders`): the spawns of each boon entry
        /// on the map (built once per entry), the ones given up, the tries per spawn, the chosen one and the puller's
        /// best distance to it; whether the party needs a boon before its next pull, for which guide order, which
        /// boon and spawn, and when the next use may be ordered. The puller writes its walk's clocks.
        std::map<uint64, std::vector<BotGateSpawn>> BoonSpawns;   // key = type << 56 | entry
        std::set<uint64> BoonGaveUp;
        std::map<uint64, uint32> BoonTries;
        std::set<uint64> BoonLogged;        // boons whose `none_can_use` row is written
        uint64 BoonCur = 0;
        float BoonBest = 0.0f;
        uint32 BoonBestMs = 0;
        bool BoonActive = false;
        uint32 BoonStepOrder = 0;
        BotDungeonBoon BoonPick;
        BotGateSpawn BoonSpawn;
        uint32 BoonLacking = 0;
        uint32 BoonRetryMs = 0;
        uint32 BoonMoveMs = 0;
        uint32 BoonActMs = 0;       // the last tick the puller walked to the boon: its stall clock runs only then
        uint32 BoonFetchMs = 0;     // when the spawns a member may fetch a boon from alone were last judged (`WalkGuard`)
        std::set<uint64> BoonFarLogged; // the spawns whose fetch was refused as too far, logged once each
        uint64 BoonFetchKey = 0;    // and the nearest one it reaches without waking a creature (0: none)
        ObjectGuid BoonGuard;       // the route creature the boon last waited for (`BotPullApproachOrders::RouteGuard`)
        /// A chained gather's party stand beside a boon spawn (`BotBoonOrders`): the chain whose stand formed there and
        /// its spot, latched by `BotDungeonPrepRules::BoonStandLatches`; while that chain's gather or fight lasts
        /// the boon is used there.
        uint32 BoonStandChain = 0;
        Position BoonStandPos;
        bool BoonAtStand = false;
        /// One member fetches the boon alone while the puller goes on with the route (`BotDungeonPrepRules::BoonFetchedAlone`):
        /// the party is not walked to it.
        bool BoonFetch = false;
        /// The fetcher passes the spawn while the puller gathers (`BotDungeonPrepRules::BoonOnTheWay`).
        bool BoonPassing = false;
        uint64 BoonPassMissed = 0;      // the spawn a member's use on the way came to nothing at
        uint32 BoonPassMs = 0;          // when the members' ways by a spawn were last looked at (`WalkGuard`)
        /// The members away from the party for a boon or a gate's spawn, with the last tick their order was open: they stay
        /// out of the party's gather until they are back (`BotPrepOrders::TrackAway`).
        std::map<ObjectGuid, uint32> Away;   // bot-state: owner BotDungeonRun
        /// The puller fights what its walk to a gate's spawn woke, with no route pull left before the boss: members it does not attack
        /// go on with the uses (`BotGateRules::WalkFight`).
        bool WalkFight = false;
        /// The route's fight ends (`BotGateRules::FightEnds`): members it does not attack go to the spawns.
        bool FightEnds = false;
    };
    GateState Gates;

    /// Who fights the party, whom it attacks and each member's threat on it (`BotThreatPictures::Build`).
    BotThreatPicture::Picture Threat;   // bot-state: owner BotDungeonRun

    /// The keystone start of a run on Mythic difficulty, decided by the controller (`BotKeystoneOrders`): `KeyPhase` is
    /// a `KeystonePhase`,
    /// `KeyHolder` the member whose Mythic Keystone is for this dungeon, `KeyFont` the instance's Font of Power,
    /// `KeyChallengeMode` / `KeyLevel` the keystone's dungeon and level, `KeyPhaseMs` when the current phase began,
    /// `KeyCountdownEndMs` when the leader's countdown ends, `KeyLogMs` the throttle on the gather line and
    /// `KeyReady` the members that answered the leader's ready check.
    struct KeystoneState
    {
        uint8 KeyPhase = 0;
        ObjectGuid KeyHolder;
        ObjectGuid KeyFont;
        uint32 KeyChallengeMode = 0;
        uint32 KeyLevel = 0;
        uint32 KeyPhaseMs = 0;
        uint32 KeyCountdownEndMs = 0;
        uint32 KeyLogMs = 0;
        /// When the gathered party began waiting for its healers to drink before the ready check (0: not waiting).
        uint32 KeyDrinkSinceMs = 0;
        std::set<ObjectGuid> KeyReady;   // bot-state: owner BotDungeonRun
        /// The members that answered the ready check, ready or not.
        std::set<ObjectGuid> KeyAnswered;   // bot-state: owner BotDungeonRun
        /// The gathered party's preparation (`BotDungeonPrepRules::KeystonePrep`, the lowest member's stage), when it
        /// began, when its current stage began, whether its bound ran out (the ready check then goes on), and how
        /// often a ready check with a member not ready sent the party back to prepare.
        uint8 KeyPrepStage = 0;
        uint32 KeyPrepSinceMs = 0;
        uint32 KeyPrepStageMs = 0;
        bool KeyPrepGaveUp = false;
        uint8 KeyRegathers = 0;
    };
    KeystoneState Keystone;

    /// The wipe latch's book (`BotRecoveryOrders`): the live roster count `SyncRun` keeps, the deaths inside the wipe
    /// window, and the run's wipes. The latch closes the tick the count crosses `Bot.Dungeon.WipeDeaths` and opens
    /// when the party has re-formed and resumes.
    struct WipeState
    {
        uint32 MembersOnMap = 0;
        uint32 DeadOnMap = 0;
        /// The run's deaths inside the wipe window (`Bot.Dungeon.WipeWindowSeconds`) of members not raised since: appended on
        /// every death, dropped when the member lives again and pruned to the window.
        std::deque<BotRecoveryRules::Death> DeathTimes;
        uint32 WipeSinceMs = 0;
        /// The fight is lost before the deaths close the latch (`BotAfterTankOrders`): the latch closes at the next look.
        bool Called = false;
        /// How many wipes this run has taken (latch closures), for
        /// `Bot.Dungeon.WipeMaxRecoveries`.
        uint32 WipeRecoveries = 0;
    };
    WipeState WipeWatch;

    /// The death and wipe recovery, decided by the controller (`BotRecoveryOrders`): the cleared route the party
    /// walked (the leader's positions, a point every few yards), the regroup point the party re-forms at, and the
    /// resume test's clocks.
    struct RecoveryState
    {
        std::vector<std::array<float, 3>> Route;   // bot-state: owner BotDungeonRun
        /// A recovery holds the party: a member is down, running back, or the party regroups and tops up.
        bool Active = false;
        bool Wipe = false;              // the recovery is a wipe's
        uint32 SinceMs = 0;
        bool HasPoint = false;          // the regroup point below is set
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 RouteGoal = 0;           // the route point of the regroup (the route's size: none)
        bool AtTank = false;            // nobody is down any more: the point is where the tank stood then
        ObjectGuid PointOf;             // the corpse the party goes to
        std::vector<BotRecoveryRules::Danger> Standing;   // bot-state: owner BotDungeonRun - the reach of the creatures nobody has pulled, for the dead's ways back
        uint32 StandingMs = 0;          // when they were read
        uint32 GatheredMs = 0;          // every member stood at the point since then (0: not yet)
        uint32 CombatEndMs = 0;         // the living party left combat then (0: in combat, or never seen)
        uint8 Resume = 0xFF;            // the last resume state written (`BotRecoveryRules::Resume`)
        /// A living member's fight: the health of the member and of the creatures it fights, summed, and when it last
        /// changed. Quiet: not for `FIGHT_QUIET_MS`, a creature nobody reaches holds the member in combat.
        struct Fight
        {
            uint64 Health = 0;
            uint32 SinceMs = 0;
            bool Quiet = false;
        };
        std::map<ObjectGuid, Fight> Fights;         // bot-state: owner BotDungeonRun
        std::map<ObjectGuid, uint32> DeadSinceMs;   // bot-state: owner BotDungeonRun
        std::set<ObjectGuid> DeadNow;               // bot-state: owner BotDungeonRun - the members dead at the last plan
        uint32 LastDeathMs = 0;                     // when the last of them died
        std::set<ObjectGuid> DiedAgain;             // bot-state: owner BotDungeonRun - the members that died once more after the wipe's release
        std::map<ObjectGuid, uint8> Call;           // bot-state: owner BotDungeonRun - each dead member's last call
        std::map<ObjectGuid, bool> Released;        // bot-state: owner BotDungeonRun - the members that released and run back
        std::map<ObjectGuid, bool> Holds;           // bot-state: owner BotDungeonRun - the members a run-back or regroup order moves
        std::map<ObjectGuid, std::array<float, 3>> DeathAt;   // bot-state: owner BotDungeonRun - where each member died
        uint32 Recoveries = 0;
        uint32 RunBackArrived = 0;
        /// The creatures of the wiped fight (the pull's pack and chain, the members' attackers at the wipe's call): the
        /// regroup point stays short of their homes, and a run-back waits while they still fight or walk home.
        std::vector<ObjectGuid> WipedPack;          // bot-state: owner BotDungeonRun
    };
    RecoveryState Recovery;

    /// The pace lane's rides (`BotPaceOrders`): the members that ride a mount, from its summon to the place they go on foot, and
    /// which points of the cleared route a mount can be ridden at.
    struct RideState
    {
        struct Rider
        {
            bool Open = false;              // the ride is planned: the member summons its mount or rides
            bool Mounted = false;
            char const* Case = "";
            uint32 SinceMs = 0;
            uint32 EndMs = 0;               // the last ride ended or was refused then: the next is asked later
            uint32 StandMs = 0;             // it stands since then (0: it moves)
            float PlanYd = 0.0f;
            float SavesSec = 0.0f;
            float X = 0.0f, Y = 0.0f;       // where it was seen last
            float RodeYd = 0.0f;
            float CutYd = 0.0f;             // it goes on foot after these yards, before its way comes near a waiting creature (0: no such place)
            char const* Refused = "";       // why the member walks a way worth a ride, as last logged
        };
        std::map<ObjectGuid, Rider> Riders;         // bot-state: owner BotDungeonRun
        std::vector<bool> Route;                    // bot-state: owner BotDungeonRun - one for each point of `Recovery.Route`
    };
    RideState Ride;

    /// The floor lane's view of a member (`BotFloorOrders`): the last point of the open floor it stood on, since when it
    /// stands off that floor, and its jump back.
    struct FloorMember
    {
        bool HasFloor = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float SampleX = 0.0f, SampleY = 0.0f, SampleZ = 0.0f;
        uint32 SampleMs = 0;
        uint32 OffMs = 0;
        uint32 JumpMs = 0;
        bool OnMesh = false;            // off the floor on a closed part of the navmesh
    };
    std::map<ObjectGuid, FloorMember> Floor;        // bot-state: owner BotDungeonRun

    /// The way lane's view (`BotWayOrders`): the creatures nobody has pulled as last read, and each member it leads round one.
    struct WayMember
    {
        uint32 SinceMs = 0;             // it owns the member's movement since then, 0 when it does not
        uint32 TestMs = 0;
        uint32 SplineId = 0;            // the walk tested last
        float GoalX = 0.0f, GoalY = 0.0f, GoalZ = 0.0f;
        ObjectGuid Target;              // the unit a led chase goes to
        char const* Walk = "";
        uint64 Errand = 0;              // the gate spawn it was sent to when the lane took the walk, 0 for none
        float WayX = 0.0f, WayY = 0.0f;
        uint32 BackMs = 0;              // when it last stepped back before a patrol
        std::vector<BotPullApproach::Point> Left;   // where it set out round something from, in this stay
        float LessYd = 0.0f;            // the walk to the waypoint keeps this much less than the margin
        bool Holds = false;
        uint32 HoldMs = 0;              // it stands with no way round since then
        std::vector<uint64> LetGo;      // the creatures it waited for in vain, and since when it may walk past them
        uint32 LetGoMs = 0;
        uint64 WalkedAt = 0;            // the number of the tank's walked point it goes to, up from there; 0: it does not follow that walk
        uint32 WalkedMs = 0;            // it looked for one last
        std::vector<BotPullApproach::WalkPoint> Floor;  // the points still ahead of the way over the floor it follows
        uint32 FloorMs = 0;             // it searched one last
        bool Pocket = false;            // that search found none
        char const* LogResult = "";
        uint64 LogBody = 0;
        bool Out = false;               // it leaves the reach of a creature that waits
        uint32 OutMs = 0;               // when it last began to
        uint32 OutTestMs = 0;
        uint32 CorridorMs = 0;      // the last search for a way along the corridor
        bool ByPatrol = false;      // it holds for a patrol
        uint32 LedgeMs = 0;         // the last look for a way over a ledge
        uint32 JumpMs = 0;          // it is in the air over one since then
        uint32 KeptMs = 0;          // the puller found no way past a creature the corridor keeps it from since then (`BotWayRules::KEPT_OFF_MS`)
        uint32 NarrowMs = 0;        // it found no way round a creature on no pull at the wider berth since then (`BotWayRules::NARROW_MS`)
        BotWayRules::ShutClock Shut;    // its waits before standing creatures at one place, over the walks back between them
    };
    struct WayState
    {
        std::vector<BotWayRules::Body> Bodies;
        uint32 ReadMs = 0;
        float ReadX = 0.0f, ReadY = 0.0f;
        std::deque<std::array<float, 3>> Walked;    // bot-state: owner BotDungeonRun - the tank's walk (`BotWayRules::WALKED_STEP_YD`), newest last
        uint64 WalkedFirst = 1;                     // the number of its first point: points are numbered through the run
        std::map<ObjectGuid, WayMember> Members;    // bot-state: owner BotDungeonRun
    };
    WayState Way;

    /// The run's start and end rows and the ending phase's clocks (BotInstanceControllerRun.cpp, BotCompletionOrders.cpp).
    struct EndState
    {
        /// How the run ended, latched where the end is decided (finished / finder_complete / wipe_policy /
        /// human_leash) and written on the run's one `Group.run.end` row when it closes; the last boss count the run
        /// read (`FullClear`).
        std::string EndedBy;
        uint32 BossDone = 0;
        uint32 BossTotal = 0;
        /// The run's `Group.run.end` row is written (at the departure, or at the close for a run whose party
        /// went without one).
        bool EndWritten = false;
        /// Since when no member of this all-bot run is the party's tank
        /// (`BotLfgMgr::IsPartyTank`, dead or alive); 0 while one is.
        uint32 TanklessSinceMs = 0;
        /// The run's start line is once-only.
        bool StartLogged = false;
        /// When the phase began (the tick the finished state was first seen).
        uint32 EndingMs = 0;
        /// The finder departure (and the return home) has been started for every
        /// member: the run has nothing left to do but close and write its summary.
        bool Departed = false;
        /// *Why* the ending phase started, in its own words - carried into the run's
        /// summary and into the finder departure's reason. A full clear (the run's
        /// own decision) and the finder's own completion (the
        /// fallback, and the bound below) are different facts and the record has to
        /// say which one happened.
        std::string EndingReason;
        /// When the *finder's* own completion signal was first seen: the final
        /// encounter's killing blow flips every member to `FINISHED_DUNGEON`. It is
        /// no longer the trigger - a run whose final encounter died first keeps
        /// clearing - but it is the clock for `Bot.Dungeon.CompletionGraceSeconds`,
        /// the bound on a full clear that never comes.
        uint32 FinderFinishedMs = 0;
        /// The "keeps advancing" line is once per run.
        bool FinderFinishedLogged = false;
    };
    EndState End;

    /// The guide walk's cursor, clocks and caches (BotGuideWalkOrders.cpp).
    struct WalkState
    {
        /// The route anchor the last `lead.drive result=advancing` row named.
        std::string DriveAnchorLogged;
        std::set<std::pair<uint32, uint32>> GuidePathKeptLogged;   // (order, waypoint) kept from a `passed` skip, logged once

        bool GuideResolved = false;
        /// The `step_order` the party is working on.
        uint32 GuideOrder = 0;
        /// How many of the instance's bosses were DONE when `SeedGuideFromBosses` last ran (UINT32_MAX = never).
        uint32 GuideSeedDone = UINT32_MAX;
        /// The order whose tactic lines have already been handed out.
        uint32 GuideTippedOrder = UINT32_MAX;
        /// The order a "walking to the guide point" line has already named, and
        /// when - so a long walk is stated on a transition and then periodically.
        uint32 GuideMoveLogOrder = UINT32_MAX;
        uint32 GuideMoveLogMs = 0;
        /// When the party first stood at the current step's point, for the steps
        /// whose outcome the run cannot observe (an event, a talk, a click): the
        /// step is given up on after `GUIDE_STEP_ARRIVE_HOLD_MS` so the run keeps
        /// moving instead of holding at a door for ever.
        uint32 GuideInPlaceMs = 0;
        /// Creature entries the run has killed, so a `kill` step the guide names
        /// is recognised as done.
        std::set<uint32> GuideKilled;
        /// The order the three give-up clocks below belong to; they reset when
        /// the run starts acting on a new one. `GuideStepMs` is when the run
        /// began acting on the order's step, `GuideProgressMs` when the walk to
        /// its point last got closer, and `GuideBestDistance` how close the party
        /// has got (0 = not measured yet). They are the bounded give-ups of
        /// A point the party cannot get any closer to, and a
        /// row with no point at all (a target-only `kill`), are both given up on
        /// after `Bot.Dungeon.GuideWalkTimeoutSeconds` - no guide row may hold
        /// the run for ever.
        uint32 GuideClockOrder = UINT32_MAX;
        uint32 GuideStepMs = 0;
        uint32 GuideProgressMs = 0;
        uint32 GuideAskedMs = 0;        // when the puller was last asked for its step (`BotPullerRules::UnaskedMs`)
        float GuideBestDistance = 0.0f;
        /// The guide walk's progress measures (BotTravelMgr::ReadWalkProgress: the 3D distance, the navmesh
        /// path left while the puller is off the point's floor); `GuideBestDistance` 0 restarts them.
        BotWalkGauge GuideGauge;
        /// The current step's point height (GuideStepZ): the floor sBotGuideMgr->ResolveCoordinate resolves
        /// at the step's point on the instance map, re-read every BOT_DUNGEON_GUIDE_Z_MS. One entry per row
        /// walked to (a step, or one of its `path` waypoints): the height, whether it is a floor to judge arrival on,
        /// the floor rule that chose it, and the height the last `Guide.step.point_z` row said (`Logged`).
        struct GuideZEntry
        {
            uint32 Ms = 0;
            float Z = 0.0f;
            bool HasZ = false;
            char const* Rule = "none";
            bool Logged = false;
            float LoggedZ = 0.0f;
        };
        mutable std::map<BotGuideStep const*, GuideZEntry> GuideZCache;
        /// A kill order whose named creature has no live spawn within `Bot.Dungeon.PullRange` of the guide's point
        /// is walked to and searched from its nearest live spawn (`SpawnAnchoredStep`): the order's row with
        /// that spawn's position, and the order and spawn it was made for (a stable address for the walk's caches).
        std::shared_ptr<BotGuideStep> KillAnchor;
        uint32 KillAnchorOrder = UINT32_MAX;
        ObjectGuid::LowType KillAnchorSpawn = 0;
        float KillAnchorZ = 0.0f;   // the anchored spawn's height: the anchor row's point is on its floor
        /// The `path` waypoint cursor of the step order `GuidePathOrder` (UINT32_MAX = none): the index of
        /// the next waypoint to walk, and when it became the one walked to. `GuideMoveTarget` is the row the walk's
        /// point move was issued for (a waypoint change re-issues it within one order).
        uint32 GuidePathOrder = UINT32_MAX;
        uint32 GuidePathIdx = 0;
        uint32 GuidePathMs = 0;
        uint32 GuidePathTickMs = 0;      // the last walk tick that moved the cursor (a gap restarts the measures)
        BotGuideStep const* GuideMoveTarget = nullptr;
        /// The guide rows (bot_guide_step.id) whose `|only if` the party fails (heroic tips on a normal run,
        /// and the reverse), evaluated once when the guide resolves: never acted on, never announced.
        std::set<uint32> GuideOnlyFalse;
        /// bot guid -> the last tactic line handed to it (inspectable state).
        std::map<ObjectGuid, std::string> MemberTips;   // bot-state: owner BotDungeonRun
    };
    WalkState Walk;

    /// The instance-route fallback (BotGuideWalkOrdersRoute.cpp).
    struct RouteState
    {
        // --- the instance-route fallback --------------------
        //
        // When the compiled guide has no actionable order left (or the map has
        // none at all) and `PickNextPack` finds nothing within
        // `Bot.Dungeon.PullRange`, the run advances along the instance route
        // instead of holding where it stands. The route is the authored
        // `bot_instance_route` rows of this map (a cursor) plus, where they run
        // out, the map-wide nearest live attackable spawn anchor.
        /// The ordinal of the first `bot_instance_route` row not yet consumed.
        uint32 RouteOrder = 0;
        /// The anchor the walk is currently on: a table row's ordinal, or a
        /// spawn's guid low word (`RouteKeyIsRow` says which). The clocks below
        /// belong to it and reset when it changes.
        ObjectGuid::LowType RouteKey = 0;
        bool RouteKeyIsRow = false;
        bool RouteKeySet = false;
        uint32 RouteProgressMs = 0;
        /// A NULL world_z anchor's floor (BotGuideMgr::NearestFloorAt) and when it was read (0 = not yet).
        float RouteFloorZ = 0.0f;
        uint32 RouteFloorMs = 0;
        /// The best of the route walk's progress measure in use (BotTravelMgr::WalkBestInUse; 0 = not measured, which
        /// restarts RouteGauge), never a flat 2D distance.
        float RouteBestDistance = 0.0f;
        BotWalkGauge RouteGauge;
        /// The last AdvanceRoute walk tick: a tick ROUTED_WALK_GAP_MS after it (a fight, a hold) restarts the measures.
        uint32 RouteTickMs = 0;
        /// When the walk to the current anchor last re-stated itself, so a long
        /// walk is neither silent nor one line per tick.
        uint32 RouteMoveLogMs = 0;
        /// The anchor key the last point move was issued for (the walk is
        /// re-issued only when this anchor changes, exactly as
        /// `WalkToGuideStep` keys its `samePath` on the step's own order - a
        /// point motion the destack sweep installed is not ours to keep).
        ObjectGuid::LowType RouteMoveKey = 0;
        bool RouteMoveKeySet = false;
        /// The spawn anchors this run has given up on (unreachable), so the
        /// nearest-live pick does not choose the same one for ever.
        std::set<ObjectGuid::LowType> RouteSkippedSpawns;   // bot-state: owner BotDungeonRun
    };
    RouteState Route;
};

/// The boon of a guide step the party uses before its next pull, and whether the puller stands by it.
struct BotDungeonBoonTarget
{
    BotDungeonBoon Boon;
    BotGateSpawn Spawn;
    bool Arrived = false;
};

#endif // TRINITYCORE_BOT_DUNGEON_RUN_H
