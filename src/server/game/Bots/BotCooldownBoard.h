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

#ifndef TRINITYCORE_BOT_COOLDOWN_BOARD_H
#define TRINITYCORE_BOT_COOLDOWN_BOARD_H

#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <set>
#include <utility>
#include <vector>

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

#endif
