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

#ifndef TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
#define TRINITYCORE_BOT_INSTANCE_CONTROLLER_H

#include "BotBurstOrders.h"
#include "BotRoutePhase.h"
#include "BotCooldownPlanner.h"
#include "BotDefensiveOrders.h"
#include "BotAfterTankOrders.h"
#include "BotRootOrders.h"
#include "BotDropPlan.h"
#include "BotDungeonMgr.h"
#include "BotGatherCapacity.h"
#include "BotDispelPlanner.h"
#include "BotExternalPlanner.h"
#include "BotForcesOrders.h"
#include "BotKickPlanner.h"
#include "BotOrderChat.h"
#include "BotOrderBoard.h"
#include "BotPatrolOrders.h"
#include "BotPrepOrders.h"
#include "BotCrossOrders.h"
#include "BotGateOrders.h"
#include "BotHoldOrders.h"
#include "BotPassageOrders.h"
#include "BotPullerOrders.h"
#include "BotPullChainOrders.h"
#include "BotPositionPlanner.h"
#include "BotPullPlan.h"
#include "BotResourcePlanner.h"
#include "BotPlaceOrders.h"
#include "BotShelterOrders.h"
#include "BotSoakPlanner.h"
#include "BotTankOrders.h"
#include "BotTacticPlanner.h"
#include "BotTargetPlanner.h"
#include "BotTimeline.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <atomic>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class Group;
class InstanceMap;
class Player;
class WorldObject;

/// The encounter coordination of one instance: which member answered a tactic verb on which unit, the unit each member's
/// tactic step casts at, each member's last cast per verb, the boss each member's tactic kit was logged for, and the
/// side each member last went round a ground hazard by. Written by `BotEncounter` (`ClaimTactic`, `SetTacticTarget`,
/// `TacticKitDue`, the hazard detour).
struct BotEncounterBoard
{
    struct TacticClaim
    {
        ObjectGuid Holder;
        uint32 ExpireMs = 0;
    };
    /// The side (+1 counter-clockwise, -1 clockwise) a bot last went round a ground hazard by, and the hazard's centre.
    struct HazardSide
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Sign = 0.0f;
        uint32 Ms = 0;
    };

    /// Keyed by target, verb.
    std::map<std::pair<ObjectGuid, uint8>, TacticClaim> TacticClaims;   // bot-state: owner BotEncounterBoard
    std::map<ObjectGuid, ObjectGuid> TacticTargets;                     // bot-state: owner BotEncounterBoard
    /// Keyed by bot, verb.
    std::map<std::pair<ObjectGuid, uint8>, uint32> TacticLastCast;      // bot-state: owner BotEncounterBoard
    std::map<ObjectGuid, ObjectGuid> TacticKitLogged;                   // bot-state: owner BotEncounterBoard
    std::unordered_map<ObjectGuid, HazardSide> HazardSides;             // bot-state: owner BotEncounterBoard
    /// The tactic lane's state (`BotTacticPlan`): on a controller's board the tactic orders (on the controller's order
    /// board) replace the claims, the targets each bot picks and the per-bot gap of the tactic step; the process-wide
    /// board has none.
    BotTacticPlan::State TacticPlan;
    /// When the controller last planned them (`BotRotationMgr::PlanTacticOrders`).
    uint32 TacticLastPlanMs = 0;
    /// Keyed by add: since when it walks free with no order on it, and when its last `Group.controller.tactic_gap` row
    /// was written (0: none yet).
    std::map<ObjectGuid, std::pair<uint32, uint32>> TacticGapWatch;    // bot-state: owner BotEncounterBoard
};

/// The kick coordination of one instance: each member's interrupt rank, the enemy casts a member committed a kick to
/// (by victim), the step-in walks, the kick engage clock and the list each party's kick assignment last ran for.
/// Written by `BotRotationMgr` (`RefreshInterruptRanks`, `UpdateKickAssignments`, the claim calls of the cast site).
struct BotKickBoard
{
    /// One enemy cast instance a bot has committed an interrupt to, keyed by the victim's guid. `CastId` is the enemy
    /// `Spell::m_castId`; a different cast on the same victim releases the record, and `ExpireMs` is when the cast's own
    /// remaining time runs out (plus a margin), so a claim never outlives the cast it was taken for. `SkipLogged`
    /// throttles the `interrupt-claim-skip` line to one per (claim, bot).
    struct InterruptClaim
    {
        ObjectGuid CastId;
        uint32 VictimEntry = 0;
        uint32 VictimGuidCounter = 0;   // the victim's guid counter (two same-entry creatures)
        uint32 SpellId = 0;
        ObjectGuid Holder;
        std::string HolderName;
        uint32 ExpireMs = 0;
        uint32 KickIssuedMs = 0;   // getMSTime() the accepted kick was issued (0 = not yet)
        std::set<ObjectGuid> SkipLogged;   // bot-state: owner InterruptClaim
        // The claim was taken by the party's kick assignment, not by a bot's own cast.
        bool Assigned = false;
        bool StepIn = false;
        bool OutcomeLogged = false;
        uint8 DangerRank = 0;
    };
    /// A melee bot that left its victim to kick a caster and the victim it returns to; \a Step: how near the walk has brought it.
    struct StepInState { ObjectGuid Caster; ObjectGuid Previous; uint32 StartMs = 0; uint32 LastMoveMs = 0; BotKickPlan::Approach Step; };

    /// The interrupt rank of every member of a driven run's party (0..N-1 for the interrupt-capable, 0xFF otherwise).
    std::map<ObjectGuid, uint8> InterruptRank;                       // bot-state: owner BotKickBoard
    /// Keyed by bot guid.
    std::map<ObjectGuid, StepInState> StepIn;                        // bot-state: owner BotKickBoard
    /// Keyed by bot guid.
    std::map<ObjectGuid, uint32> KickEngageMs;                       // bot-state: owner BotKickBoard
    /// Keyed by (party, map): the BuiltMs of the list the pass last ran for.
    std::map<std::pair<ObjectGuid, uint64>, uint32> KickPassBuilt;   // bot-state: owner BotKickBoard
    /// Keyed by victim guid.
    std::map<ObjectGuid, InterruptClaim> InterruptClaims;            // bot-state: owner BotKickBoard
    /// The kick lane's state (`BotKickPlan`): on a controller's board the kick orders (on the controller's order board)
    /// replace `InterruptClaims` (which then stays empty); the process-wide board keeps the claims and has no orders.
    BotKickPlan::State Plan;
    /// The open casts the last plan found no kicker for (`BotKickPlan::Unassigned`): they are counted on to land.
    std::set<ObjectGuid> UnkickedCasts;                              // bot-state: owner BotKickBoard
    /// The grave casts that are expected, by caster and spell, for which the last plan had neither an interrupt nor a stop in reach.
    std::set<std::pair<ObjectGuid, uint32>> UnheldCasts;             // bot-state: owner BotKickBoard
    /// Whose interrupt the last plan kept for each grave cast that is expected, by caster and spell; empty: nobody's.
    std::map<std::pair<ObjectGuid, uint32>, ObjectGuid> Keeps;       // bot-state: owner BotKickBoard
    /// What the dearest cast a caster is seen or expected to make costs, and when that was read; keyed by caster guid.
    /// \a GraveStartMs: when its next grave damage cast begins (`BotKickPlan::GRAVE_COST`); read only while Grave.
    struct CasterRead
    {
        float Cost = 0.0f;
        uint32 ReadMs = 0;
        bool Grave = false;
        uint32 GraveStartMs = 0;
    };
    std::map<ObjectGuid, CasterRead> CasterCosts;      // bot-state: owner BotKickBoard
    /// When the controller last planned (`BotRotationMgr::PlanKickOrders`).
    uint32 LastPlanMs = 0;
    /// Keyed by party: the GameTime ms and the run state (`inRun`) of the last `RefreshInterruptRanks` that wrote the
    /// party's ranks on this board; a member's refresh in the same world tick with the same run state writes the same ranks.
    std::map<ObjectGuid, std::pair<uint32, bool>> RankRefreshed;     // bot-state: owner BotKickBoard
    /// GameTime ms of the last expired-claim sweep of this board (`ReleaseStaleInterruptClaims`): once per world tick.
    uint32 ClaimsSweptMs = 0;

    /// A crowd-control stop the controller ordered on open enemy casts no kick covers (`BotRotationMgr::PlanStopOrders`):
    /// a stun, incapacitate or fear on one caster, or round the bot (from \a Spot, walked to first when \a Walk) on every
    /// caster in its radius. \a Casts are the cast instances it covers; the kick lane leaves them to it until \a ExpireMs.
    struct StopOrder
    {
        uint32 Spell = 0;
        ObjectGuid Party;
        ObjectGuid Target;              // the caster a single-target stop (or an area stop that needs a unit target) is cast at
        float SpotX = 0.0f, SpotY = 0.0f, SpotZ = 0.0f;
        bool Area = false;
        bool Walk = false;
        uint32 IssuedMs = 0;
        uint32 ExpireMs = 0;
        uint32 LastMoveMs = 0;
        std::vector<ObjectGuid> Casts;
        std::vector<ObjectGuid> Casters;   // the caster of each of Casts
        /// It stops creatures that come at a member (`BotRotationMgr::PlanLooseStops`): Casters are those, Casts is empty.
        bool Loose = false;
        /// It stuns the pack that swings at the tank (`BotRotationMgr::PlanTankRelief`): Casters are those creatures, Casts is empty.
        bool Relief = false;
    };
    /// Keyed by bot guid.
    std::map<ObjectGuid, StopOrder> Stops;                           // bot-state: owner BotKickBoard
    /// The enemy cast instances a bot's stop was refused on, with the bot: another member's stop is asked for them.
    std::set<std::pair<ObjectGuid, ObjectGuid>> StopsRefused;        // bot-state: owner BotKickBoard
    /// The enemy cast instances under a stop that is cast and has not taken hold yet, with when it does (getMSTime()): nothing else is ordered on them.
    std::map<ObjectGuid, uint32> StopsUnderWay;                      // bot-state: owner BotKickBoard

    /// Keyed by creature: until when no other stop is ordered for one that comes at a member; and the bot whose stop of it failed.
    std::map<ObjectGuid, uint32> LooseUntil;                         // bot-state: owner BotKickBoard
    std::map<std::pair<ObjectGuid, ObjectGuid>, uint32> LooseRefused; // bot-state: owner BotKickBoard

    /// Keyed by party: the creatures whose interruptible cast the kick plan has seen open, each with when it last did
    /// (getMSTime()); a dead one or one that has not cast for `BOT_KICK_CASTER_FORGET_MS` is dropped, all with the fight's end.
    std::map<ObjectGuid, std::map<ObjectGuid, uint32>> Casters;      // bot-state: owner BotKickBoard
    /// The parties whose enemies cast about as fast as their interrupts come back (`BotKickPlan::InterruptsShort`).
    std::set<ObjectGuid> InterruptsShort;                            // bot-state: owner BotKickBoard
    /// The parties whose casters start more casts than all their interrupts and stops take (`BotGatherProjection::Overruns`).
    std::set<ObjectGuid> Overrun;                                    // bot-state: owner BotKickBoard

    /// Drop \a guid's per-bot entries (rank, step-in, engage clock, stop).
    void EraseBot(ObjectGuid guid)
    {
        InterruptRank.erase(guid);
        StepIn.erase(guid);
        KickEngageMs.erase(guid);
        Stops.erase(guid);
        std::erase_if(StopsRefused, [guid](auto const& refused) { return refused.second == guid; });
        std::erase_if(LooseRefused, [guid](auto const& refused) { return refused.first.second == guid; });
    }
    std::size_t CountBot(ObjectGuid guid) const
    {
        return InterruptRank.count(guid) + StepIn.count(guid) + KickEngageMs.count(guid) + Stops.count(guid)
            + std::size_t(std::count_if(StopsRefused.begin(), StopsRefused.end(), [guid](auto const& refused) { return refused.second == guid; }));
    }
};

/// The group cooldown coordination of one instance: the lane's state (`BotCooldownPlan`) and, per party, when its
/// group-deadly window opened and when the deadly count was last reached. Written by `BotRotationMgr`
/// (`PlanCooldownOrders`, the executor, the cast and outcome hooks).
struct BotCooldownBoard
{
    BotCooldownPlan::State Plan;
    /// When the controller last planned (`BotRotationMgr::PlanCooldownOrders`), getMSTime().
    uint32 LastPlanMs = 0;
    /// Keyed by party: GameTime ms.
    std::map<ObjectGuid, uint32> DeadlySince;     // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, uint32> DeadlyLastMs;    // bot-state: owner BotCooldownBoard
    /// Keyed by party: the member the engaged encounter was last read from, and when the members are searched again
    /// while none is within reach of an engaged boss.
    std::map<ObjectGuid, ObjectGuid> PolicyAnchor;  // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, uint32> PolicyScanMs;      // bot-state: owner BotCooldownBoard
    /// Keyed by party: the pull's sequence plan of the upcoming raid damage windows (`BotCooldownPlan::PlanSequence`).
    std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> Sequence;    // bot-state: owner BotCooldownBoard
    uint32 NextPlanEntry = 0;
    /// Keyed by party: the upcoming boss hits on one member (a tank hit), each kept until it lands: the external lane
    /// answers them ahead, and a tank's rotation times its short mitigation to them (`tank_hit_ms`).
    using TankHit = BotDefensivePlan::TankHit;
    std::map<ObjectGuid, std::vector<TankHit>> TankHits;                        // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, std::vector<uint64>> TankHitsLogged;                   // bot-state: owner BotCooldownBoard
    /// Keyed by party: the boss events (window key, due) the last sequence plan considered.
    std::map<ObjectGuid, std::vector<std::pair<uint64, uint32>>> Considered;    // bot-state: owner BotCooldownBoard
    /// Keyed by party: the windows of the pending boss events at the last plan, and the ones whose cast is in progress (`BotCooldownPlan::KeepRunning`).
    std::map<ObjectGuid, std::vector<BotCooldownPlan::DueWindow>> LastPending;  // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, std::vector<BotCooldownPlan::DueWindow>> Running;      // bot-state: owner BotCooldownBoard
    /// One upcoming raid damage window of the last plan (game time): its expected damage on one member, and whether the
    /// party meets it at full health before any raid damage window of the pull landed (`Fresh`: no raid cooldown planned
    /// into it, the raid cooldowns and personal defensives are held through it).
    /// `DueMs`: its boss event; `LandMs`: its first hit; a window whose event ran is kept to its end.
    struct UpcomingSpan
    {
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        float Weight = 0.0f;
        bool Fresh = false;
        uint32 DueMs = 0;
        uint32 LandMs = 0;
        uint32 Spell = 0;
        ObjectGuid Caster;
        /// The window's damage before any member's passing reductions (`Weight` is it on the member it was weighed on), the
        /// spell whose hits deal it and how long they land.
        float Unreduced = 0.0f;
        uint32 HitSpell = 0;
        uint32 HitsMs = 0;
        bool First = false;             // `RaidTurns`: the pull's first raid damage window, still to land
        bool Served = false;            // `RaidTurns`: the sequence plan gives it a raid cooldown
        bool Shielded = false;          // `RaidTurns`: a trinket that shields every member is planned for it (`PartyShields`)
        bool PastEnd = false;           // `RaidTurns`: it comes only when the fight outlasts its projected end
    };
    /// Keyed by party: the upcoming raid damage windows of the last plan, for the personal defensives held for them
    /// (`defensive_held`), the defensive orders for their hits and the raid cooldowns held through a fresh window.
    std::map<ObjectGuid, std::vector<UpcomingSpan>> UpcomingSpans;                 // bot-state: owner BotCooldownBoard
    /// Keyed by party: the raid damage windows still to land and their later turns to the bosses' projected death, for the members'
    /// whole-fight defensive plan (`BotDefensivePlan::PlanFight`).
    std::map<ObjectGuid, std::vector<UpcomingSpan>> RaidTurns;                     // bot-state: owner BotCooldownBoard
    /// Keyed by party: the bursts of throws at random members the engaged bosses declare, to the bosses' projected death, for the
    /// members' whole-fight defensive plan (`BotDefensivePlan::PlanFight`).
    struct ThrowWindow
    {
        BotDefensivePlan::BurstWindow Burst;
        ObjectGuid Caster;
        uint32 Spell = 0;
        float Unreduced = 0.0f;         // every throw of it on one member, before its reductions
        uint32 HitSpell = 0;
        uint32 Targets = 0;             // the members each throw is aimed at
    };
    /// Keyed by party: the last throw of a burst under way, no burst any more.
    std::map<ObjectGuid, std::vector<ThrowWindow>> LastThrows;                     // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, std::vector<ThrowWindow>> ThrowWindows;                   // bot-state: owner BotCooldownBoard
    /// Keyed by party: the single casts still to come whose hits the script draws most of the members for (`BotDefensivePlan::DrawnChance`), and
    /// their later turns. The members' whole-fight plan keeps a defensive for them; it is ordered once the hit is known to be the member's.
    std::map<ObjectGuid, std::vector<ThrowWindow>> DrawnWindows;                   // bot-state: owner BotCooldownBoard
    /// The bursts and the drawn casts of \a party: the windows of its members' whole-fight plan beside the raid damage windows.
    std::vector<ThrowWindow> FightWindows(ObjectGuid party) const;
    /// Keyed by party: the cooldowns against magic planned on those bursts (`BotDefensivePlan::PlanGuards`), and the ones whose order is out,
    /// each kept until its burst is over.
    struct GuardOrder
    {
        uint64 Key = 0;                 // its order's window
        BotDefensivePlan::GuardUse Guard;
        uint32 DriverSpell = 0;
    };
    std::map<ObjectGuid, std::vector<BotDefensivePlan::GuardUse>> Guards;          // bot-state: owner BotCooldownBoard
    std::map<ObjectGuid, std::vector<GuardOrder>> GuardOrders;                     // bot-state: owner BotCooldownBoard
    /// Keyed by party: the raid damage windows the healers' trinkets that shield every member are planned for
    /// (`BotConsumables::PartyShieldTrinket`), one used for a window kept until that has landed.
    std::map<ObjectGuid, std::vector<BotDefensivePlan::GuardUse>> PartyShields;    // bot-state: owner BotCooldownBoard
    /// Keyed by party, then by member: the first hit of the next raid damage window of the party that kills the member and that no
    /// defensive, shield or external is planned for (game time).
    std::map<ObjectGuid, std::map<ObjectGuid, uint32>> OpenHits;                   // bot-state: owner BotCooldownBoard
    /// Keyed by party: when the last throw of the burst under way has landed (game time; 0: none under way).
    std::map<ObjectGuid, uint32> BurstUntilMs;                                     // bot-state: owner BotCooldownBoard
    /// Keyed by party: the healing one living member receives a second, its own included (the party's learned healing, `BotGatherCapacity`).
    std::map<ObjectGuid, float> HealPerMemberSec;                                  // bot-state: owner BotCooldownBoard
    /// Keyed by party: the windows met at full health (start, end; game time), kept to their end after their boss event ran.
    std::map<ObjectGuid, std::vector<std::pair<uint32, uint32>>> FreshSpans;      // bot-state: owner BotCooldownBoard
    /// Keyed by party: the first hit of the pull's first raid damage window (game time; 0: none seen yet).
    std::map<ObjectGuid, uint32> FirstWindowMs;                                    // bot-state: owner BotCooldownBoard
    /// Keyed by party: the living members' mean health percent when the sequence was last planned.
    std::map<ObjectGuid, float> PlanHealthPct;                                     // bot-state: owner BotCooldownBoard
    /// One boss event that leads to a raid damage window: when it was due and how often it comes back, its last window, and
    /// its boss's health when it was first seen (game time).
    struct WindowEvent
    {
        BotCooldownPlan::EventRepeat Repeat;
        BotCooldownPlan::UpcomingWindow Last;
        UpcomingSpan LastSpan;
        ObjectGuid Boss;
        uint64 BossHealth = 0;
        uint32 SinceMs = 0;
        uint32 DeclaredEveryMs = 0;     // how often its script says each of the pending windows comes back (0: it does not)
        std::vector<std::pair<BotCooldownPlan::UpcomingWindow, UpcomingSpan>> Pending; // the windows its script declares, when it does
    };
    /// Keyed by party, then by the event (`UpcomingWindow::Key`).
    std::map<ObjectGuid, std::map<uint64, WindowEvent>> WindowEvents;              // bot-state: owner BotCooldownBoard
    /// Keyed by party: the plan's rows of the windows the boss has not scheduled yet (`UpcomingWindow::Expected`). They hold
    /// their cooldowns; a window gets its order from the plan made once the boss schedules it.
    std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> Later;           // bot-state: owner BotCooldownBoard
    /// Keyed by party: the hits on the whole party its gather's living creatures dealt or cast (`BotCooldownPlan::PartyStrike`).
    std::map<ObjectGuid, std::vector<BotCooldownPlan::PartyStrike>> Strikes;       // bot-state: owner BotCooldownBoard
    /// Keyed by party: the boss's hits on one marked member (`Caster`) that kill it with what it has (`BotCooldownPlan::Window::Marked`).
    std::map<ObjectGuid, std::vector<BotCooldownPlan::PartyStrike>> MarkedHits;    // bot-state: owner BotCooldownBoard
    /// The parties whose group cooldowns wait for such a hit: its cast runs, or the last ready one is kept for the next (`BotCooldownPlan::KeepsLast`).
    std::set<ObjectGuid> LastKept;                                                 // bot-state: owner BotCooldownBoard
};

/// The external coordination of one instance: the lane's state (`BotExternalPlan`). Written by `BotRotationMgr`
/// (`PlanExternalOrders`, the executor, the `external_claimed` gate's asks, the cast and aura hooks).
struct BotExternalBoard
{
    BotExternalPlan::State Plan;
    /// When the controller last planned (`BotRotationMgr::PlanExternalOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The dispel coordination of one instance: the lane's state (`BotDispelPlan`). Written by `BotRotationMgr`
/// (`PlanDispelOrders`, the executor, the dispel effect and aura-end hooks).
struct BotDispelBoard
{
    BotDispelPlan::State Plan;
    /// When the controller last planned (`BotRotationMgr::PlanDispelOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The soak coordination of one instance: the lane's state (`BotSoakPlan`). Written by `BotSoakOrders` (the plan and the
/// cast's landing) and the executor (`BotAI::UpdateEncounterSoak`).
struct BotSoakBoard
{
    BotSoakPlan::State Plan;
    /// When the controller last planned (`BotSoakOrders::Plan`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The positions coordination of one instance: the lane's state (`BotPositionPlan`). Written by `BotPositionOrders` (the
/// plan) and the executors (`BotAI::UpdateEncounterWalkOut` and the encounter stands).
struct BotPositionBoard
{
    BotPositionPlan::State Plan;
    /// When the controller last planned (`BotPositionOrders::Plan`), getMSTime().
    uint32 LastPlanMs = 0;
    /// When it last planned the pair stands (`stand between`), getMSTime().
    uint32 PairPlanMs = 0;
    /// A drop_edge aura seen on a bearer, by its cast id: where the bearer stood and how much of the aura was left, so the
    /// drop its expiry leaves is found and its spell learned.
    struct DropWatch
    {
        ObjectGuid Bearer;
        ObjectGuid Caster;
        uint32 Aura = 0;
        float X = 0.0f;
        float Y = 0.0f;
        int32 RemainingMs = 0;
        uint32 SeenMs = 0;
    };
    std::map<ObjectGuid, DropWatch> DropWatches;   // bot-state: owner BotPositionBoard - keyed by the aura's cast id
    /// The outer-edge spots of each drop_edge bearer's floor, by the aura's cast id (found once per aura).
    std::map<ObjectGuid, std::vector<std::pair<float, float>>> DropEdges;   // bot-state: owner BotPositionBoard
    /// The areatrigger spell a drop_edge aura's expiry leaves, by aura spell (learned from the first drop).
    std::map<uint32, uint32> DropSpells;
    /// The floor of the encounter arena whose drops are placed together, read once, and the arena it was read for.
    BotDropPlan::Floor Floor;
    float FloorX = 0.0f;
    float FloorY = 0.0f;
};

/// The target coordination of one instance: the lane's state (`BotTargetPlan`). Written by `BotAI` (`PlanTargetOrders`,
/// the executor `RunTargetOrder`).
struct BotTargetBoard
{
    BotTargetPlan::State Plan;
    /// When the controller last planned (`BotAI::PlanTargetOrders`), getMSTime().
    uint32 LastPlanMs = 0;
    /// The strategy of the walking adds, per party: boss-through (no target or tactic order on a walking add) or the add
    /// split, when its `Group.controller.target_strategy` row was last written, and the boss's energy samples the strategy
    /// measures its gain by.
    struct Strategy
    {
        bool BossThrough = false;
        bool Known = false;
        uint32 LoggedMs = 0;            // the last `Group.controller.target_projection` row
        float EnergyFrom = 0.0f;
        uint32 EnergyFromMs = 0;
        uint32 FightFromMs = 0;         // the pull's start, the Stage Two start, the last wave of walking adds seen
        uint32 StageTwoMs = 0;
        uint32 WaveMs = 0;
        float WalkSec = 0.0f;           // the longest walk to the boss's home a walking add was first seen with
        std::set<ObjectGuid> Walkers;   // the walking adds seen; bot-state: owner Strategy
        std::deque<std::pair<uint32, double>> Healing;  // the healers' healing so far, sampled at each plan
        float PeakHealPerSec = 0.0f;    // their highest healing a second over a 5 s window on this pull
        float ManaFrom = 0.0f;          // their mean mana share at the pull
        bool Projected = false;         // the members' `Group.controller.bot_projection` rows of this pull are written
    };
    /// The strategy a GM forces on this instance (`.bots controller strategy`): auto (the projection decides), boss or split.
    enum class Forced : uint8 { Auto, Boss, Split };
    Forced Force = Forced::Auto;
    std::map<ObjectGuid, Strategy> Strategies;   // bot-state: owner BotTargetBoard
    /// Whether any party of the instance fights under boss-through (the tactic lane gives the walking adds no order then).
    bool BossThrough() const
    {
        for (auto const& [party, strategy] : Strategies)
            if (strategy.BossThrough)
                return true;
        return false;
    }
};

/// The battle res, personal defensive and lust coordination of one instance: the three lanes' states (`BotBattleResPlan`,
/// `BotDefensivePlan`, `BotLustPlan`). Written by `BotRotationMgr` (`PlanResourceOrders`, the executors, the cast and resurrect answer
/// hooks).
struct BotResourceBoard
{
    BotBattleResPlan::State BattleRes;
    BotDefensivePlan::State Defensive;
    BotDefensiveOrders::State Worth;
    BotLustPlan::State Lust;
    BotBurstOrders::State Burst;
    BotRoutePhase::State Phase;
    /// When the controller last planned them (`BotRotationMgr::PlanResourceOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The pull plans of one instance (`BotPullPlan`), one per party: the boss it was planned for, the pull's clock, the phase
/// and the members seen dead, and the refusals that keep a member out of one kind's entries. Written by
/// `BotPullPlanOrders` (the plan and its re-plans, the order link, the casts seen).
struct BotPullPlanBoard
{
    struct Party
    {
        BotPullPlan::Plan Plan;
        bool Has = false;               // a plan stands
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        bool Engaged = false;
        uint32 PullMs = 0;              // getMSTime() of the pull
        uint32 BuiltMs = 0;             // getMSTime() of the first plan of this pull
        uint8 Phase = 0;
        std::map<uint8, uint32> PhaseSeen;              // bot-state: owner BotPullPlanBoard - phase -> start from the pull
        std::set<ObjectGuid> Dead;                      // bot-state: owner BotPullPlanBoard
        std::vector<ObjectGuid> DeathsSeen;             // bot-state: owner BotPullPlanBoard - deaths reported since the last tick
        std::vector<BotPullPlan::Input::Exclusion> Excluded;
        std::vector<std::string> PendingReasons;        // re-plan reasons waiting for the throttle
        std::set<uint32> SpentNoted;                    // bot-state: owner BotPullPlanBoard - entries whose member spent its ability off the plan
        uint32 LastReplanMs = 0;
        bool LustSpent = false;
        uint32 SearchMs = 0;            // the next boss search, getMSTime()
        std::set<uint32> Killed;                        // bot-state: owner BotPullPlanBoard - the boss entries of the encounters killed
    };
    std::map<ObjectGuid, Party> Parties;   // bot-state: owner BotPullPlanBoard
    uint32 LastPlanMs = 0;
};

/// The per-instance owner of the bot dungeon runs on one `InstanceMap`: one `BotDungeonMgr::Run` per group that
/// runs the instance (a raid normally has one), and each member's place in its run.
///
/// Created on the first tick of a driven run's member on the instance (`EnsureRun`), found by instance id through
/// `BotInstanceRegistry` (owned by `BotMgr`), ticked at the end of `InstanceMap::Update` on the instance map's
/// worker, and released when its last run ends or in `InstanceMap::~InstanceMap`.
///
/// Threads: every member of the instance updates on the instance map's worker, which also ticks the controller.
/// Two other kinds of caller reach it: a bot that left the instance and gives its place up from its new map's
/// worker (`LeaveRun`), and the world thread (GM status, the finder layer, the stuck watchdog, a logout), which
/// runs while no map worker does. Both take the controller's recursive mutex, so every access to `Runs` and
/// `BotRun` holds it.
///
/// Besides the runs it owns the instance's coordination boards: the encounter board (`BotEncounterBoard`), the
/// timeline board (`BotTimeline::Board`: the party lists, external and group cooldown claims), the kick board
/// (`BotKickBoard`), the group cooldown board (`BotCooldownBoard`) and the external board (`BotExternalBoard`); the last
/// two have no process-wide copy: off a controller their rows keep the timeline's claims. The same stores serve bots outside a controller (the open world, a battleground, an instance
/// with no driven run), so each has a process-wide copy too. The rule: a bot, unit or list on an instance map that
/// has a controller uses the controller's copy; every other caller uses the process-wide copy under its own mutex
/// (`TacticMutex`, `HazardSidesLock`, `BotTimeline::_lock`, `BotRotationMgr::_interruptMutex`). `BotBoardRef`
/// picks the copy and holds its lock. A controller's boards are dropped with it; its timeline fights still open
/// are handed to the process-wide copy then, so the world thread's sweep still closes them.
///
/// Lock order: controller -> BotCombatMetrics::_mutex -> BotDungeonMgr::_guideTablesMutex. The registry's mutex is a
/// leaf: it may be taken while a controller is held, and nothing is locked while it is held. A thread that
/// holds one controller only try-locks another (`Lock`), so two map workers never wait on each other's
/// controller; a board lookup that cannot take its controller uses the process-wide copy. The process-wide
/// copies' mutexes (`TacticMutex`, `HazardSidesLock`, `BotTimeline::_lock`, `BotRotationMgr::_interruptMutex`)
/// are leaves taken after a controller, never held while a controller is taken.
class TC_GAME_API BotInstanceController : public std::enable_shared_from_this<BotInstanceController>
{
public:
    /// Whether the registry names this controller for its instance (`BotInstanceRegistry` alone sets it, under its mutex).
    bool IsRegistered() const { return _registered.load(std::memory_order_acquire); }
    void SetRegistered(bool registered) { _registered.store(registered, std::memory_order_release); }

    using Run = BotDungeonMgr::Run;

    BotInstanceController(uint32 instanceId, uint32 mapId);
    /// The bot's record in the crossing lane; \a kept: the chat view's party entries, which outlive a bot's logout until their
    /// run ends.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;
    ~BotInstanceController();

    BotInstanceController(BotInstanceController const&) = delete;
    BotInstanceController& operator=(BotInstanceController const&) = delete;

    uint32 GetInstanceId() const { return _instanceId; }
    uint32 GetMapId() const { return _mapId; }

    /// (Re)load `characters.bot_dungeon_kill_first` (the guides' `kill_first` lines); at world init and by
    /// `.bots navlinks reload`. Swapped whole.
    static void LoadKillFirst(bool reload = false);
    /// The creature entries the damage dealers of this instance's parties kill first while one fights them, in priority
    /// order (the guide's `kill_first` lines; empty: none). The target lane plans them (`BotAI::PlanTargetOrders`).
    std::vector<uint32> KillFirstEntries() const;
    /// (Re)load `characters.bot_dungeon_focus` (the guides' `focus` lines); at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadFocus(bool reload = false);
    /// The place of \a entry among the creatures of map \a mapId the damage dealers stay on until they are dead, the first one 0; -1: not one.
    static int32 FocusRank(uint32 mapId, uint32 entry);
    /// (Re)load `characters.bot_dungeon_carry_kill` (the guides' `carry_kill` lines); at world init and by
    /// `.bots navlinks reload`. Swapped whole.
    static void LoadCarryKill(bool reload = false);
    /// The order the damage dealers kill the creatures carried into boss \a bossEntry's pull in (the guide's `carry_kill`
    /// line of the boss; empty: none). The target lane plans them first, in this order (`BotAI::PlanTargetOrders`).
    std::vector<uint32> CarryKillEntries(uint32 bossEntry) const;
    /// Whether \a entry is one of map \a mapId's kill-first creatures (`LoadKillFirst`).
    static bool IsKillFirst(uint32 mapId, uint32 entry);
    /// (Re)load `characters.bot_dungeon_reflect` (the guides' `reflect` lines); at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadReflect(bool reload = false);
    /// What a Spell Reflection does to an enemy spell in a dungeon by its guide: Unlisted on a map whose guide has no `reflect` line.
    enum class Reflect : uint8 { Unlisted, No, Yes, Kicked };
    static Reflect ReflectOf(uint32 mapId, uint32 spell);
    /// (Re)load `characters.bot_dungeon_lust` (the guides' `lust` lines) with the spawns of each named Mythic Keystone
    /// route pull; at world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadKeystoneLust(bool reload = false);
    /// The pull of the Mythic Keystone route of id \a route the guide lusts on that holds the creature spawn \a spawnId of map
    /// \a mapId, 0 for none.
    static uint32 KeystoneLustPull(uint32 mapId, uint32 route, uint64 spawnId);
    /// (Re)load `characters.bot_dungeon_route` (the guides' `named_route` lines): the named routes of a map's difficulty; at
    /// world init and by `.bots navlinks reload`. Swapped whole.
    static void LoadNamedRoutes(bool reload = false);
    /// The id of the route \a group follows on \a mapId at \a difficulty: the one it was given (`GiveRoute`) where the map has it,
    /// else the named one of its tank's specialization, else 0.
    static uint32 RouteOfGroup(Group const* group, uint32 mapId, uint32 difficulty);
    /// The name of the route of id \a route ("default" for 0), and the id of the one named \a name (none: no such route).
    static std::string RouteName(uint32 mapId, uint32 difficulty, uint32 route);
    static Optional<uint32> RouteNamed(uint32 mapId, uint32 difficulty, std::string_view name);
    /// The name of the route \a group was given, empty for none.
    static std::string RouteGivenTo(ObjectGuid group);
    /// Gives \a group the Mythic Keystone route named \a name for its runs ("default": the guide's own, "auto": the one of its tank's
    /// specialization); a run it has reads its route again (world thread; before the run's first pull). False when no map has it.
    static bool GiveRoute(ObjectGuid group, std::string_view name);

    /// The controller's mutex, held by `Lock`. While one thread holds another controller, a further controller is
    /// only try-locked: a lookup that cannot take it answers "no run".
    class TC_GAME_API Lock
    {
    public:
        Lock() = default;
        explicit Lock(BotInstanceController& controller);
        ~Lock()
        {
            if (_controller)
                Release();
        }
        Lock(Lock&& other) noexcept : _controller(std::exchange(other._controller, nullptr)) { }
        Lock& operator=(Lock&& other) noexcept
        {
            if (this != &other)
            {
                if (_controller)
                    Release();
                _controller = std::exchange(other._controller, nullptr);
            }
            return *this;
        }
        Lock(Lock const&) = delete;
        Lock& operator=(Lock const&) = delete;

        bool Owns() const { return _controller != nullptr; }

    private:
        void Release();
        BotInstanceController* _controller = nullptr;
    };

    // ---- run state; every call below requires the controller's lock -------------------------------------------

    /// The run of \a group on this instance, or null.
    Run* FindRun(ObjectGuid group);
    /// Whether \a bot holds a place in a run of this instance.
    bool HasMember(ObjectGuid bot) const;
    /// The run \a bot holds a place in, or null (no place, or its run is gone).
    Run* FindMemberRun(ObjectGuid bot);
    bool Empty() const { return Runs.empty(); }
    /// The groups that hold a run here.
    std::vector<ObjectGuid> RunGroups() const
    {
        std::vector<ObjectGuid> groups;
        for (std::pair<ObjectGuid const, Run> const& run : Runs)
            groups.push_back(run.first);
        return groups;
    }

    // ---- the run lifecycle ------------------------------------------------------------------------------------

    /// The run of \a bot's group on the instance \a bot stands on, created on first sight, and \a bot's place in
    /// it. A group whose run lives on another instance (it moved) has that run moved here. Called on the instance
    /// map's worker from `BotDungeonMgr::UpdateBot`, with no controller held. The returned reference is valid
    /// while \a lock is held.
    static Run* EnsureRun(Player* bot, Group* group, std::shared_ptr<BotInstanceController>& controller, Lock& lock);

    /// Drop \a guid's place in its run, wherever that run lives (the bot may have left the instance); the run
    /// ends - and writes its summary line - when no member of its group is still in it. Takes the controller the
    /// registry indexes \a guid to; called with no controller held.
    static void LeaveRun(ObjectGuid guid, Player* bot);

    /// End \a run: its summary row, the metrics report, every member's place and nav state, and the run itself.
    /// Releases the controller from the registry once it holds no run. \a run must not be used after this call.
    void EndRun(Run& run, std::string const& why, Player* by = nullptr);

    /// The instance map's tick (its worker, end of `InstanceMap::Update`): plans the kick orders of the runs' parties
    /// (`BotRotationMgr::PlanKickOrders`), their tactic orders (`BotRotationMgr::PlanTacticOrders`) and their group cooldown
    /// orders (`BotRotationMgr::PlanCooldownOrders`) and their external orders (`BotRotationMgr::PlanExternalOrders`) and dispel orders (`BotRotationMgr::PlanDispelOrders`) and soak orders (`BotSoakOrders::Plan`) and walk-out and stand orders (`BotPositionOrders::Plan`) and tank orders (`BotTankOrders::Plan`) and the damage dealers' target orders (`BotAI::PlanTargetOrders`) and the battle res and personal defensive orders (`BotRotationMgr::PlanResourceOrders`) and the keystone start's orders (`BotKeystoneOrders::Plan`) and the guide boons' orders (`BotBoonOrders::Plan`) and the dungeon gates' orders (`BotGateOrders::Plan`) and the crowd control holds' orders (`BotHoldOrders::Plan`) and the pull orders (`BotPullerOrders::Plan`) and the enemy forces' orders (`BotForcesOrders::Plan`) and the carry decisions (`BotCarryOrders::Plan`) and the pull walk's orders (`BotPullApproachOrders::Plan`) and the pull chain's orders (`BotPullChainOrders::Plan`) and the death and wipe recovery's orders (`BotRecoveryOrders::Plan`) and the preparation's orders (`BotPrepOrders::Plan`) and the shelter orders (`BotShelterOrders::Plan`) and the nav-link crossings' orders (`BotCrossOrders::Plan`), and closes the runs whose party is gone, throttled to one check every two seconds.
    void Update(InstanceMap* map, uint32 diff);

    // ---- InstanceMap hooks --------------------------------------------------------------------------------------
    static void OnInstanceMapUpdate(InstanceMap* map, uint32 diff);
    static void OnInstanceMapUnload(InstanceMap* map);

    // ---- coordination boards; every access requires the controller's lock --------------------------------------
    BotEncounterBoard& EncounterBoard() { return _encounterBoard; }
    BotTimeline::Board& TimelineBoard() { return _timelineBoard; }
    BotKickBoard& KickBoard() { return _kickBoard; }
    BotCooldownBoard& CooldownBoard() { return _cooldownBoard; }
    BotExternalBoard& ExternalBoard() { return _externalBoard; }
    BotDispelBoard& DispelBoard() { return _dispelBoard; }
    BotSoakBoard& SoakBoard() { return _soakBoard; }
    BotPositionBoard& PositionBoard() { return _positionBoard; }
    /// The instance's one order board: every kind's records (`BotOrder::Board`).
    BotOrder::Board& OrderBoard() { return _orderBoard; }
    /// The records of one kind on the order board, with that kind's own state.
    BotKickPlan::Lane KickLane() { return BotKickPlan::Lane(_orderBoard, _kickBoard.Plan); }
    BotTacticPlan::Lane TacticLane() { return BotTacticPlan::Lane(_orderBoard, _encounterBoard.TacticPlan); }
    BotCooldownPlan::Lane CooldownLane() { return BotCooldownPlan::Lane(_orderBoard, _cooldownBoard.Plan); }
    BotExternalPlan::Lane ExternalLane() { return BotExternalPlan::Lane(_orderBoard, _externalBoard.Plan); }
    BotDispelPlan::Lane DispelLane() { return BotDispelPlan::Lane(_orderBoard, _dispelBoard.Plan); }
    BotSoakPlan::Lane SoakLane() { return BotSoakPlan::Lane(_orderBoard, _soakBoard.Plan); }
    BotPositionPlan::Lane PositionLane() { return BotPositionPlan::Lane(_orderBoard, _positionBoard.Plan); }
    BotTargetBoard& TargetBoard() { return _targetBoard; }
    BotPullPlanBoard& PullPlanBoard() { return _pullPlanBoard; }
    /// Has the target lane planned in this map update instead of at its next interval.
    void PlanTargetsNow();
    BotTargetPlan::Lane TargetLane() { return BotTargetPlan::Lane(_orderBoard, _targetBoard.Plan); }
    /// The dungeon gate lane's state (`BotGateOrders`): each run's gate; its orders are on the order board.
    BotGateOrders::State& GateState() { return _gateState; }
    /// The hold lane's state (`BotHoldOrders`); its orders are on the order board.
    BotHoldOrders::State& HoldState() { return _holdState; }
    /// The passage lane's state (`BotPassageOrders`): each run's passage; its orders are on the order board.
    BotPassageOrders::State& PassageState() { return _passageState; }
    /// The puller lane's state (`BotPullerOrders`): each run's pick; its orders are on the order board.
    BotPullerOrders::State& PullerState() { return _pullerState; }
    /// The pull chain lane's state (`BotPullChainOrders`); its orders are on the order board, the chain itself is `Run::Chain`.
    BotPullChainOrders::State& PullChainState() { return _pullChainState; }
    /// The enemy forces lane's state (`BotForcesOrders`): each run's reading and changes to its route; its orders are on the order board.
    BotForcesOrders::State& ForcesState() { return _forcesState; }
    /// The tank lane's state (`BotTankOrders`); its orders are on the order board.
    BotTankOrders::State& TankState() { return _tankState; }
    /// The state of the time after a tank's death (`BotAfterTankOrders`), per run.
    BotAfterTankOrders::State& AfterTankState() { return _afterTankState; }
    /// The answer to prisons that hold members (`BotRootOrders`), per run.
    BotRootOrders::State& RootState() { return _rootState; }
    /// The patrol lane's state (`BotPatrolOrders`): each member's stand off a patrol's path, per run.
    BotPatrolOrders::State& PatrolState() { return _patrolState; }
    /// The preparation lane's state (`BotPrepOrders`): each run's first gather; its orders are on the order board.
    BotPrepOrders::State& PrepState() { return _prepState; }
    /// The shelter lane's state (`BotShelterOrders`), per run; its orders are on the order board.
    BotShelterOrders::State& ShelterState() { return _shelterState; }
    /// The place lane's state (`BotPlaceOrders`), per run: its danger map; its orders are on the order board.
    BotPlaceOrders::State& PlaceState() { return _placeState; }
    /// The nav-link crossing lane's state (`BotCrossOrders`): each member's hop, approach and link cooldowns, and each run's use
    /// link; its orders are on the order board.
    BotCrossOrders::State& CrossState() { return _crossState; }
    BotResourceBoard& ResourceBoard() { return _resourceBoard; }
    BotBattleResPlan::Lane BattleResLane() { return BotBattleResPlan::Lane(_orderBoard, _resourceBoard.BattleRes); }
    BotDefensivePlan::Lane DefensiveLane() { return BotDefensivePlan::Lane(_orderBoard, _resourceBoard.Defensive); }
    BotLustPlan::Lane LustLane() { return BotLustPlan::Lane(_orderBoard, _resourceBoard.Lust); }
    /// The gather capacity lane's state (`BotGatherCapacity`): each party's damage and sustain model and its open decision.
    BotGatherCapacity::Board& GatherCapacity() { return _gatherCapacity; }

    // ---- the leader and the chat view ---------------------------------------------------------------------------------
    /// The leader of one run's group: a bot tank, else a bot healer (lowest guid among equals), chosen at the run's start
    /// and again when it dies or leaves; and the humans of the group on the instance.
    struct ChatParty
    {
        ObjectGuid Leader;
        std::string LeaderName;
        char const* LeaderRole = "";
        std::vector<std::string> Humans;
        BotOrderChat::View View;
        uint32 Posted = 0;          // lines posted
        uint32 Noted = 0;           // order changes described for it
    };
    /// The chat party of \a group, or null (no run here, or not checked yet).
    ChatParty const* FindChatParty(ObjectGuid group) const;
    /// Notes an announcement of \a group's run (not an order) for its leader to post: \a label heads the line and \a text
    /// follows it ("Pull", "Vorgufen pulls the next pack"). \a latest: the text states the label's current state and replaces its pending announcements ("Wipe: ready" over
    /// "Wipe: recovering"). Posted only while a human is in the group; one that waits for a human expires.
    void NoteAnnouncement(ObjectGuid group, std::string label, std::string text, uint8 priority, bool latest);
    /// Whether a human is a member of a run's group on this instance (the chat view is on).
    bool HumanPresent() const { return _chatHuman; }

private:
    friend class BotDungeonMgr;

    /// Close every run whose party no longer holds a member in it (`BotDungeonMgr::MemberStillInRun`).
    void CloseGoneRuns(char const* gone);
    /// Add \a bot to \a group's run here (the run exists), indexing it in the registry.
    void AddMember(ObjectGuid bot, ObjectGuid group);
    /// Drop \a bot's place here; returns its run's group guid, or empty when it had none.
    ObjectGuid RemoveMember(ObjectGuid bot);
    /// The leaders and humans of the runs' groups (once a second), then the chat lines of the order changes seen since the
    /// last tick, posted by each group's leader while a human is a member.
    void UpdateChat(InstanceMap* map, uint32 now);
    void RefreshLeaders(InstanceMap* map);
    /// The chat item of one order change, or none (a change no person acts on).
    std::optional<BotOrderChat::Item> Describe(BotOrder::Change const& change, uint32 now) const;

    uint32 const _instanceId;
    uint32 const _mapId;
    mutable std::recursive_mutex _mutex;
    uint32 _nextCloseMs = 0;

    // A bot's place is dropped by `LeaveRun` (`BotDungeonMgr::StopBot` at logout) and `EndRun`.
    std::map<ObjectGuid, Run> Runs;           // bot-state: lock _mutex
    std::map<ObjectGuid, ObjectGuid> BotRun;  // bot-state: lock _mutex

    // The boards, under _mutex. They are dropped with the controller (its last run ended, or the instance unloaded);
    // a bot's kick board entries (rank, step-in walk, engage clock) also by `LeaveRun` and `BotRotationMgr::StopBot`.
    BotEncounterBoard _encounterBoard;
    BotTimeline::Board _timelineBoard;
    BotKickBoard _kickBoard;
    BotCooldownBoard _cooldownBoard;
    BotExternalBoard _externalBoard;
    BotDispelBoard _dispelBoard;
    BotSoakBoard _soakBoard;
    BotPositionBoard _positionBoard;
    BotTargetBoard _targetBoard;
    BotPullPlanBoard _pullPlanBoard;
    BotGateOrders::State _gateState;
    BotHoldOrders::State _holdState;
    BotPassageOrders::State _passageState;
    BotPullerOrders::State _pullerState;
    BotPullChainOrders::State _pullChainState;
    BotForcesOrders::State _forcesState;
    BotTankOrders::State _tankState;
    BotPatrolOrders::State _patrolState;
    BotAfterTankOrders::State _afterTankState;
    BotRootOrders::State _rootState;
    uint32 _rootLastPlanMs = 0;
    BotPrepOrders::State _prepState;
    BotShelterOrders::State _shelterState;
    BotPlaceOrders::State _placeState;
    BotResourceBoard _resourceBoard;
    BotGatherCapacity::Board _gatherCapacity;
    BotOrder::Board _orderBoard;
    std::atomic<bool> _registered{ false };
    BotCrossOrders::State _crossState;
    // When the keystone lane (`BotKeystoneOrders`) and the boon lane (`BotBoonOrders`) last planned, getMSTime().
    uint32 _keystoneLastPlanMs = 0;
    uint32 _paceLastPlanMs = 0;
    uint32 _boonLastPlanMs = 0;
    uint32 _pullWalkLastPlanMs = 0;
    // When the recovery lane (`BotRecoveryOrders`) last planned, getMSTime().
    uint32 _recoveryLastPlanMs = 0;
    // The chat view, under _mutex: the parties by group guid, the order changes waiting to be described (taken only while
    // a human is present), the throttle's limits and the next leader check.
    std::map<ObjectGuid, ChatParty> _chatParties;   // bot-state: kept _mutex group-keyed chat view, dropped when its run ends
    std::vector<BotOrder::Change> _chatInbox;
    std::vector<std::pair<ObjectGuid, BotOrderChat::Item>> _chatNotices;   // announcements waiting for the next tick
    BotOrderChat::Config _chatConfig;
    bool _chatEnabled = true;
    bool _chatHuman = false;
    uint32 _chatCheckMs = 0;
};

/// The controllers by instance id, and two indexes: each bot and each group to the instance whose controller holds
/// its run. Owned by `BotMgr`. Its mutex is taken only to find, insert or remove; a caller locks the controller it
/// got only after the registry's mutex is released, and holds the `shared_ptr` while it uses the controller, so a
/// controller released meanwhile stays alive until that caller is done.
class TC_GAME_API BotInstanceRegistry
{
public:
    std::shared_ptr<BotInstanceController> Find(uint32 instanceId) const;
    std::shared_ptr<BotInstanceController> FindForBot(ObjectGuid bot) const;
    /// `FindForBot`, and the generation the answer was read at (under the same lock).
    std::shared_ptr<BotInstanceController> FindForBot(ObjectGuid bot, uint64& generation) const;
    /// Bumped by every change that can change a `FindForBot` answer (a bot indexed or unindexed, a controller created
    /// or removed), so an answer read at an unchanged generation is still the registry's answer.
    uint64 Generation() const { return _generation.load(std::memory_order_acquire); }
    std::shared_ptr<BotInstanceController> FindForGroup(ObjectGuid group) const;
    std::shared_ptr<BotInstanceController> GetOrCreate(uint32 instanceId, uint32 mapId);
    /// Remove \a controller (only if it is still the one registered for its instance) and its index entries.
    void Remove(BotInstanceController const* controller);
    std::vector<std::shared_ptr<BotInstanceController>> All() const;

    void IndexBot(ObjectGuid bot, uint32 instanceId);
    /// Forget \a bot's index entry when it still points at \a instanceId.
    void UnindexBot(ObjectGuid bot, uint32 instanceId);
    void IndexGroup(ObjectGuid group, uint32 instanceId);
    void UnindexGroup(ObjectGuid group, uint32 instanceId);
    std::size_t CountBot(ObjectGuid bot) const;

private:
    void Bump() { _generation.fetch_add(1, std::memory_order_acq_rel); }

    mutable std::mutex _mutex;
    std::atomic<uint64> _generation{ 1 };
    std::unordered_map<uint32, std::shared_ptr<BotInstanceController>> _byInstance;
    std::unordered_map<ObjectGuid, uint32> _botInstance;     // bot-state: lock _mutex
    std::unordered_map<ObjectGuid, uint32> _groupInstance;   // bot-state: lock _mutex
};

/// A run reached through the registry: the controller (kept alive), its lock and the run, for as long as this
/// object lives. Empty when there is no run, or when the controller could not be taken because this thread already
/// holds another one (see `BotInstanceController::Lock`).
class TC_GAME_API BotRunRef
{
public:
    using Run = BotInstanceController::Run;

    BotRunRef() = default;
    BotRunRef(BotRunRef&&) noexcept = default;
    BotRunRef& operator=(BotRunRef&&) noexcept = default;

    /// The run \a bot holds a place in. Inside \a bot's own `TickScope`, while the registry's index is unchanged, the
    /// controller comes from the scope's lookup instead of the registry, and it is not locked again when this thread
    /// already holds it; the run and the membership are read from the controller at every call either way.
    static BotRunRef OfBot(ObjectGuid bot);
    /// The run of \a group.
    static BotRunRef OfGroup(ObjectGuid group);

    explicit operator bool() const { return _run != nullptr; }
    Run* operator->() const { return _run; }
    Run& operator*() const { return *_run; }
    Run* Get() const { return _run; }
    /// \a bot (`OfBot`) holds a place in a run of the controller, whether or not that run is still there.
    bool Member() const { return _member; }
    BotInstanceController* Controller() const { return _controller ? _controller.get() : _borrowed; }

    /// One registry lookup of \a bot's controller for the bot's instance work of one tick: `OfBot(bot)` answers from
    /// it until the scope ends or the registry's index changes. The controller is kept alive, not locked. A scope
    /// opened while one is open on this thread is inert.
    class TC_GAME_API TickScope
    {
    public:
        explicit TickScope(ObjectGuid bot);
        ~TickScope();
        TickScope(TickScope const&) = delete;
        TickScope& operator=(TickScope const&) = delete;

    private:
        bool _owner = false;
    };

private:
    // Declared in this order so the lock is released before the controller can be freed.
    std::shared_ptr<BotInstanceController> _controller;
    BotInstanceController::Lock _lock;
    // A controller this thread already holds through an enclosing lock (the per-tick view): neither kept nor locked.
    BotInstanceController* _borrowed = nullptr;
    Run* _run = nullptr;
    bool _member = false;
};

/// The controller of one instance, kept alive and locked by this thread for as long as this object lives. Empty when
/// the instance has no controller, or when this thread holds another controller and this one is busy.
class TC_GAME_API BotControllerRef
{
public:
    BotControllerRef() = default;
    BotControllerRef(BotControllerRef&&) noexcept = default;
    BotControllerRef& operator=(BotControllerRef&&) noexcept = default;

    /// The controller of instance \a instanceId (0: none).
    static BotControllerRef OfInstance(uint32 instanceId);
    /// The controller of the instance map \a object stands on.
    static BotControllerRef OfObject(WorldObject const* object);

    explicit operator bool() const { return _lock.Owns(); }
    BotInstanceController* operator->() const { return _controller.get(); }
    BotInstanceController& operator*() const { return *_controller; }

private:
    // Declared in this order so the lock is released before the controller can be freed.
    std::shared_ptr<BotInstanceController> _controller;
    BotInstanceController::Lock _lock;
};

/// One coordination board, locked: the controller's copy when \a controller holds one, the process-wide \a global
/// under \a globalMutex otherwise (the rule in `BotInstanceController`'s comment). No reference into the board may
/// outlive this object.
template <class Board>
class BotBoardRef
{
public:
    BotBoardRef(BotControllerRef controller, Board& (BotInstanceController::*pick)(), std::mutex& globalMutex, Board& global)
        : _controller(std::move(controller))
    {
        if (_controller)
            _board = &((*_controller).*pick)();
        else
        {
            _globalLock = std::unique_lock<std::mutex>(globalMutex);
            _board = &global;
        }
    }
    BotBoardRef(BotBoardRef&&) noexcept = default;
    BotBoardRef& operator=(BotBoardRef&&) noexcept = default;

    Board* operator->() const { return _board; }
    Board& operator*() const { return *_board; }
    /// The controller whose copy this is (null: the process-wide copy).
    BotInstanceController* Controller() const { return _controller ? &*_controller : nullptr; }
    /// The controller's copy (false: the process-wide copy, whose mutex this object holds).
    bool Controlled() const { return static_cast<bool>(_controller); }

private:
    BotControllerRef _controller;
    std::unique_lock<std::mutex> _globalLock;
    Board* _board = nullptr;
};

#endif // TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
