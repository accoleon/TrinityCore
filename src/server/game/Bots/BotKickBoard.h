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

#ifndef TRINITYCORE_BOT_KICK_BOARD_H
#define TRINITYCORE_BOT_KICK_BOARD_H

#include "BotKickPlanner.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

/// The kick coordination of one instance: what is kept of each member and of each party, and the enemy casts and their casters.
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
    /// What the board keeps of one member.
    struct MemberState
    {
        /// Its interrupt rank in a driven run's party (0..N-1 for the interrupt-capable, 0xFF otherwise); none outside such a party.
        std::optional<uint8> InterruptRank;
        std::optional<StepInState> StepIn;
        uint32 KickEngageMs = 0;
        std::optional<StopOrder> Stop;
        /// The enemy cast instances its stop was refused on: another member's stop is asked for them.
        std::set<ObjectGuid> StopsRefused;                           // bot-state: owner MemberState
        /// The creatures that came at a member and that its stop failed on, each with until when it gets none for it.
        std::map<ObjectGuid, uint32> LooseRefused;                   // bot-state: owner MemberState
    };
    /// The casters of a party's fight; all of it ends with the fight.
    struct FightState
    {
        /// The creatures whose interruptible cast the kick plan has seen open, each with when it last did (getMSTime()); a dead one or one
        /// that has not cast for `BOT_KICK_CASTER_FORGET_MS` is dropped.
        std::map<ObjectGuid, uint32> Casters;                        // bot-state: owner FightState
        /// The enemies cast about as fast as the party's interrupts come back (`BotKickPlan::InterruptsShort`).
        bool InterruptsShort = false;
        /// The casters start more casts than all the party's interrupts and stops take (`BotGatherProjection::Overruns`).
        bool Overrun = false;
    };
    /// What the board keeps of one party.
    struct PartyState
    {
        FightState Fight;
        /// The GameTime ms and the run state (`inRun`) of the last `RefreshInterruptRanks` that wrote the party's ranks on this board; a
        /// member's refresh in the same world tick with the same run state writes the same ranks.
        std::pair<uint32, bool> RankRefreshed = { 0, false };
    };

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
    /// GameTime ms of the last expired-claim sweep of this board (`ReleaseStaleInterruptClaims`): once per world tick.
    uint32 ClaimsSweptMs = 0;

    /// The enemy cast instances under a stop that is cast and has not taken hold yet, with when it does (getMSTime()): nothing else is ordered on them.
    std::map<ObjectGuid, uint32> StopsUnderWay;                      // bot-state: owner BotKickBoard

    /// Keyed by creature: until when no other stop is ordered for one that comes at a member.
    std::map<ObjectGuid, uint32> LooseUntil;                         // bot-state: owner BotKickBoard

    std::map<ObjectGuid, MemberState> Members;                       // bot-state: owner BotKickBoard
    std::map<ObjectGuid, PartyState> Parties;                        // bot-state: owner BotKickBoard

    /// What is kept of \a member; an empty state for one nothing was noted of.
    MemberState const& OfMember(ObjectGuid member) const
    {
        static MemberState const none;
        auto const itr = Members.find(member);
        return itr == Members.end() ? none : itr->second;
    }
    /// What is kept of \a party; an empty state for one nothing was noted of.
    PartyState const& OfParty(ObjectGuid party) const
    {
        static PartyState const none;
        auto const itr = Parties.find(party);
        return itr == Parties.end() ? none : itr->second;
    }

    /// Drop what is kept of the member \a guid.
    void EraseBot(ObjectGuid guid) { Members.erase(guid); }
    std::size_t CountBot(ObjectGuid guid) const { return Members.count(guid); }
    /// Drop the interrupt rank of the member \a guid.
    void EraseRank(ObjectGuid guid)
    {
        if (auto const itr = Members.find(guid); itr != Members.end())
            itr->second.InterruptRank.reset();
    }
};

#endif
