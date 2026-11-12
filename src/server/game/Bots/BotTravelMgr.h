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

#ifndef TRINITYCORE_BOT_TRAVEL_MGR_H
#define TRINITYCORE_BOT_TRAVEL_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Player;
enum SpellCastResult : int32;

/// What `BotQuestMgr::State::TravelPlan` runs: nothing, or a BotRouter trip run hop by hop by the bot (item 751).
enum class BotTravelMode : uint8
{
    None = 0,
    Routed,
};

/// The executor of BotRouter's trips (docs/librover-port.md): runs one hop of a routed trip (ExecutePlanHop) on the
/// core's own handlers - a portal's `GameObject::Use`, a spellclick, a gossip option, a flight master's taxi, an
/// areatrigger walk-in, a spell or an item's on-use - and owns the bot's mount and flight (the mount on a walk hop,
/// the straight-line flight of a fly hop). What a trip goes through is BotRouter's decision, never this class's.
class TC_GAME_API BotTravelMgr
{
public:
    static BotTravelMgr* instance();

    BotTravelMgr(BotTravelMgr const&) = delete;
    BotTravelMgr(BotTravelMgr&&) = delete;
    BotTravelMgr& operator=(BotTravelMgr const&) = delete;
    BotTravelMgr& operator=(BotTravelMgr&&) = delete;

    /// Log the executor's parameters (called once from BotMgr::Initialize).
    void Load();

    bool IsLoaded() const { return _loaded; }

    /// The `Bot.Travel.Enabled` gate: with it 0 no trip is started.
    bool TravelEnabled() const;


    /// Board the flight from \a sourceNode to \a destNode: resolve the core's own
    /// taxi route for the bot, record the nodes it flies (the bot's taximask,
    /// which is what the flight master's menu would have taught it) and start
    /// the flight. Returns false - with \a summary as the reason - when there is
    /// no route, the bot cannot pay, or the core refused the flight.
    bool BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary);

    /// How close the bot has to be to a portal to use it (yd): the rule the
    /// client's own `HandleGameObjectUseOpcode` applies (`IsWithinDistInMap`).
    static float PortalUseRange();

    /// World position of the *live* spawn of portal entry \a entry nearest the bot
    /// (a phase-filtered grid search), false when the grid holds none. The plan
    /// walks here rather than to the indexed world-DB row, because the row can sit
    /// beside the object the map actually holds.
    bool GetLivePortalPosition(Player* bot, uint32 entry, WorldLocation& pos) const;

    /// How far the grid search for a portal's live spawn reaches (yd): the radius
    /// within which the plan prefers the live gameobject over the indexed row.
    static float PortalSearchRange();

    /// Horizontal (2D) distance from \a obj to \a pos. The portal walk and its use
    /// range are measured this way on purpose: a gameobject's world row can sit
    /// above the ground the bot walks on (a portal on a platform - observed live as
    /// a bot stuck 4 yd "away" from a mole machine whose row is 4 yd higher than the
    /// terrain), and walking to a portal is a horizontal act.
    static float HorizontalDistance(WorldObject const* obj, Position const& pos);

    // ---- The router executor (items 748, 751) ---------------------------------------------------------
    /// One planned hop: an edge of `bot_travel_edge`, in the direction used.
    struct PlanHop
    {
        uint32 EdgeId = 0;
        bool Reverse = false;
        uint8 Kind = 0;
        bool HasSrc = false;            // false = instant travel from wherever the bot stands
        bool HasDstZ = true;            // false = dst_z was NULL (compare in 2D)
        WorldLocation Src;
        WorldLocation Dst;
        uint8 RefType = 0;
        uint32 RefId = 0;
        uint32 SpellId = 0;
        float Seconds = 0.0f;           // priced cost of this hop (incl. the walk to its source)
        std::string Title;
        std::string ContentKey;         // bot_travel_edge.content_key (empty for a synthetic edge)
        std::string SrcLine;            // item 751: bot_travel_edge.src_line, named by a hop_failed stop
        uint32 TaxiSrcNode = 0;         // kind 11, already swapped for a reverse hop
        uint32 TaxiDstNode = 0;
        uint32 GossipMenuId = 0;        // kind 4
        uint32 GossipOptionId = 0;
        bool HasGossip = false;
        bool WalkPortal = false;        // kind 12/13 with walk_mode 'PORTAL': a walk-on areatrigger
    };

    /// Item 748: the executable shape of an edge (HopExecutable's one input).
    struct HopShape
    {
        uint8 Kind = 0;
        uint8 RefType = 0;
        bool HasSrc = false;
        uint32 SpellId = 0;
        bool HasTaxiNodes = false;
        bool HasGossip = false;
        bool WalkPortal = false;
    };

    /// Item 748: what ExecutePlanHop did.
    enum class HopOutcome : uint8 { Executed, Walk, Failed };

    /// Item 748 (docs/librover-port.md section 8): why a hop failed. A deterministic reason bans the edge globally
    /// by content key (bot_travel_edge_defect); a bot-state reason only backs the bot off the edge for a while.
    enum class HopFailReason : uint8
    {
        None = 0,
        // bot state: retried later, never banned
        BotState,               // not in world / dead / wrong map / anything without its own name
        Moving,                 // SPELL_FAILED_MOVING
        InProgress,             // SPELL_FAILED_SPELL_IN_PROGRESS, a cast or a flight already running
        Combat,
        Dead,
        MountedOrVehicle,
        TaxiNodeUnknown,
        CannotEnter,            // Map::PlayerCannotEnter (level / instance requirement the bot may meet later)
        Cooldown,               // the spell or item is not ready yet
        CastResult,             // any cast result not classified (SPELL_FAILED_STUNNED = 129 included)
        DidNotMove,             // the action ran, the bot stayed
        // deterministic: banned
        NoSpawnedObject,
        NoClickSpell,
        SpellclickRefused,
        ConditionRefused,       // SPELL_FAILED_PREVENTED_BY_MECHANIC from a failed spell condition row
        SpellUnavailable,       // SPELL_FAILED_SPELL_UNAVAILABLE
        NoSpellOnObject,
        NoGossipOption,
        AreaTriggerNoTeleport,
        TransportNeverArrives,  // reserved: kinds 5-7 have no executor here
    };
    static bool IsDeterministic(HopFailReason r) { return r >= HopFailReason::NoSpawnedObject; }
    /// The defect table's ENUM value (deterministic) or a log word (bot state).
    static char const* HopFailReasonName(HopFailReason r);
    /// Classify a refused cast of \a spellId for \a bot.
    static HopFailReason ClassifyCastResult(Player* bot, uint32 spellId, SpellCastResult result);
    /// The router's own predicate (which kinds BotRouter::LoadTables loads): every kind ExecutePlanHop runs (item 748).
    static bool RouterHopExecutable(HopShape const& shape);
    /// Item 751: \a node is a valid TaxiNodes id inside the bot's taximask and known to the bot (node <= 0: no).
    static bool KnowsTaxiNode(Player* bot, int32 node);
    /// A bot-state failure for \a bot (item 748: per-bot backoff): the edge is skipped by that bot's plans for a while.
    void BackOffPlanHop(Player* bot, uint32 edgeId);
    /// Item 751: the edges \a bot is backed off from now (BotRouter::Plan skips them).
    std::unordered_set<uint32> BackedOffHops(Player* bot) const;
    /// Use the portal \a entry on the bot's map: resolve the nearest live spawn and, in range, run the same
    /// `GameObject::Use` a client's right-click runs. False with the classified \a reason and \a summary otherwise.
    bool UsePortal(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason);
    /// Execute one hop. Walk: \a walkTo is where the bot must go first and \a walkArriveYd the horizontal radius the walk test used
    /// (the bot has arrived when HorizontalDistance <= it). Failed: \a reason says why, \a summary the detail.
    HopOutcome ExecutePlanHop(Player* bot, PlanHop const& hop, WorldLocation& walkTo, float& walkArriveYd, std::string& summary, HopFailReason& reason);


    /// Give the bot the riding and the ground mount a level-10 character has in
    /// retail (the client teaches Apprentice Riding at 10, and every account owns
    /// a ground mount). Bots have no trainer and no mount journal, so the
    /// framework grants both - the same "the bot has what the client would have
    /// given it" model as the granted off-hand flags (patch 0054). Idempotent and
    /// cheap; called from the bot AI tick.
    void EnsureMountAbility(Player* bot);

    /// Dismounts the way a player's cancel does: removes the SPELL_AURA_MOUNTED aura (display, speed
    /// aura and flight capability go with it); without an aura falls back to Unit::Dismount().
    static void Dismount(Player* bot);

    /// Summon the bot's mount for a walk or fly hop of \a hopYd yards, when the bot may ride here (level, outdoors,
    /// the area's ground-mount flag) and the ride with its mount-up beats the walk. Only the mount spell is cast - the
    /// speed comes from the mount's capability aura, so nothing is faked. True (with \a summary) when the bot is
    /// riding afterwards; false with \a summary empty when mounting does not apply, or naming why the cast failed.
    bool TryStartMount(Player* bot, float hopYd, std::string& summary);


    /// Item 472: fly a mounted bot to (x,y,z) on a straight climb/cruise/descend spline when
    /// the mount has a flying capability here and the line is clear. True = the bot is in
    /// the air leg (caller must not issue a ground move); false = ground travel.
    bool TryFlyTo(Player* bot, float x, float y, float z);
    /// Item 837: the Travel.flight.leg how=fly result=landed row of a leg to (x,y,z) (TryFlyTo and NoteArrival).
    static void EmitLanded(Player* bot, float x, float y, float z);

    /// Item 846: the one "can fly" predicate - Bot.Travel.Fly.Enable on and the bot knows Skyriding Basics (or has
    /// the expert riding skill, 225). The router's CanFly and the routed walk hop's allowFly both ask it.
    static bool CanFlyByTravel(Player const* bot);

    /// Item 474: the line probe TryFlyTo flies, shared with the air price: samples the ground
    /// every 25 yd, refuses on a no-fly area, on cruise - min(z) > 400 and on a vmap block.
    struct FlightPlan
    {
        bool Ok = false;
        std::string Refusal;
        float Cruise = 0.0f;                // highest ground on the line + 40
        float Dist2d = 0.0f;                // horizontal distance
        float Length = 0.0f;                // total spline length
        std::vector<G3D::Vector3> Path;     // start, climb point, descent point, target
    };
    FlightPlan PlanFlightLine(Player const* bot, float x, float y, float z) const;
    void NoteArrival(Player* bot);

    /// Forget a bot's travel bookkeeping (logout).
    void StopBot(ObjectGuid guid);

private:
    BotTravelMgr() = default;
    ~BotTravelMgr() = default;

    struct FlightLeg { float X = 0, Y = 0, Z = 0; bool Done = false; bool Refused = false; uint32 AtMs = 0; };
    std::unordered_map<ObjectGuid, FlightLeg> _flightByBot;

    /// Per-bot mount bookkeeping: the summon spell the bot can use here (`0` = no
    /// mount resolvable in this area yet) and when the next check may run; the AI tick
    /// fills it (`EnsureMountAbility`).
    std::unordered_map<ObjectGuid, uint32> _mountSpellByBot;
    /// Battle.net accounts whose collection was granted the warband mount this run (item 474):
    /// each bot session loads its own CollectionMgr copy, so the account row alone cannot say
    /// that a sibling bot just granted it.
    std::unordered_set<uint32> _warbandMountGranted;
    std::unordered_map<ObjectGuid, uint32> _nextMountCheckMs;
    /// Item 436: guards _mountSpellByBot / _nextMountCheckMs (written from
    /// the map-update threads' bot ticks).
    mutable std::recursive_mutex _stateMutex;
    mutable std::unordered_map<ObjectGuid, std::unordered_map<uint32, uint32>> _badHops;   // bot -> edge -> until ms

    bool _loaded = false;
};

#define sBotTravelMgr BotTravelMgr::instance()

#endif // TRINITYCORE_BOT_TRAVEL_MGR_H
