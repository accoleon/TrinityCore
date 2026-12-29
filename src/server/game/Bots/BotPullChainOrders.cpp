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

#include "BotPullChainOrders.h"
#include "BotAfterTankOrders.h"
#include "BotAI.h"
#include "BotAreaReach.h"
#include "BotBoonOrders.h"
#include "BotBossFloorOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotHealerReach.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPerf.h"
#include "BotPriorityEnemy.h"
#include "BotPullApproachOrders.h"
#include "BotPullJail.h"
#include "BotRoutePhase.h"
#include "BotShelterOrders.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "BotTankOrders.h"
#include "BotTravelMgr.h"
#include "BotWakeGate.h"
#include "BotWayRules.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "TemporarySummon.h"
#include "Util.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <map>

using namespace BotDungeonDetail;
namespace Rules = BotPullChainRules;

namespace
{
    using BotOrder::ChainStep;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    // The chained pulls and the chained gathers' stands: swapped whole on reload and read from map update threads under this
    // lock, which a reader of two tables holds across both reads.
    std::recursive_mutex g_chainTablesLock;
    /// The chained pulls: spawn id -> chain by (map, route id), and chain -> its spawns in file order by map (a chain id is
    /// one route's).
    std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>> g_pullChainOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> g_pullChains;
    /// The chained gathers' stands by map and chain.
    std::map<uint32, std::map<uint32, BotPullChainOrders::ChainStand>> g_chainStands;

    // A closed order's record is kept this long.
    constexpr uint32 KEEP_MS = 10000;
    /// How long the members go on to the place the puller leads the fight to off a patrol's walk (`State::PatrolSpot`).
    constexpr uint32 PATROL_SPOT_KEEP_MS = 10000;
    /// A ranged member strikes the prison of its puller, and a healer heals it, from this near.
    constexpr float PRISON_REACH_YD = 25.0f;

    /// A tagger's ranged pulls, the preferred first: Pistol Shot (the rogue draws packs alone and brings them back under
    /// Sprint, Feint and Evasion; the +24 reference party's tagger is its Outlaw), Heroic Throw, Moonfire (Lunar
    /// Inspiration, castable in Cat Form).
    constexpr uint32 CHAIN_RANGED_TAGS[] = { 185763u, 57755u, 155625u };

    bool OnDungeonMap(Player const* bot)
    {
        return bot && bot->GetMap() && bot->GetMap()->IsDungeon();
    }

    /// The run \a bot holds a place in on the map it stands on; empty otherwise.
    BotRunRef RunHere(Player const* bot)
    {
        BotRunRef entry = BotRunRef::OfBot(bot->GetGUID());
        if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
            return BotRunRef();
        return entry;
    }

    void Halt(Player* bot, char const* why)
    {
        if (!BotAI::MayMoveBot(bot, MoveOwner::Run, why))
            return;
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }

    /// The tag creature is drawn: it fights the party, or it is dead or gone.
    bool TagJoined(Creature const* creature, Group const* group)
    {
        return !creature || !creature->IsAlive() || BotWakeGate::FightsParty(creature, group);
    }

    /// Where the members of a `Party` stand's gather go: the stand, or their place on the floor of the boss the pack is carried to.
    Position const& MemberStandOf(BotPullChainOrders::Run const& run)
    {
        Position const* const floor = BotBossFloorOrders::GatherPlace(run);
        return floor ? *floor : run.Chain.StandPos;
    }

    Rules::Order RuleOf(ChainStep step)
    {
        return step == ChainStep::Tag ? Rules::Order::Tag : step == ChainStep::Wait ? Rules::Order::Wait : Rules::Order::Stack;
    }
}

Rules::Phase BotPullChainOrders::PhaseOf(Run const& run)
{
    return { run.Chain.ChainGathering, run.Chain.ChainFighting, run.Wipe, run.Ending };
}

Rules::GatherClock BotPullChainOrders::ClockOf(Run const& run, uint32 now)
{
    uint32 const heldMs = run.Pull.Jail.HeldMs;
    auto const since = [&](uint32 fromMs, uint32 waitedMs)
    {
        uint32 const ms = getMSTimeDiff(fromMs, now);
        return ms > waitedMs ? ms - waitedMs : 0;
    };
    Rules::GatherClock clock;
    clock.Carry = !run.Pull.WalkCarryBoss.IsEmpty();
    clock.Contact = run.Chain.ContactMs != 0;
    clock.StartMs = since(run.Chain.ChainStartMs, heldMs + (clock.Carry ? 0 : run.Chain.WalkWaitMs));
    if (clock.Contact)
        clock.ContactMs = since(run.Chain.ContactMs, heldMs > run.Chain.ContactHeldMs ? heldMs - run.Chain.ContactHeldMs : 0);
    return clock;
}

Position BotPullChainOrders::WaitOf(Run const& run)
{
    return Rules::WaitsAtStop(run.Chain.StandKind == BotPullChain::StandKind::Party, run.Chain.ChainTrail.empty())
        ? Position(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ) : run.Chain.ChainWait;
}

float BotPullChainOrders::OwnWayYd(Player* bot, Run const& run, Position const& stand, float trailYd, Position& step, float clearYd)
{
    Movement::PointsArray way;
    if (bot->GetExactDist2d(stand) >= trailYd || !BotSteer::WalkedPath(bot, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), way)
        || way.size() < 2)
        return -1.0f;
    float ownYd = 0.0f;
    for (std::size_t i = 1; i < way.size(); ++i)
        ownYd += (way[i] - way[i - 1]).length();
    if (!Rules::TakesOwnWay(true, ownYd, trailYd))
        return -1.0f;
    step = stand;
    float nextYd = Rules::OWN_WAY_STEP_YD, atYd = 0.0f;
    for (std::size_t i = 1; i < way.size(); ++i)
    {
        G3D::Vector3 const leg = way[i] - way[i - 1];
        float const legYd = leg.length();
        for (; nextYd <= atYd + legYd && legYd > 0.0f; nextYd += Rules::OWN_WAY_STEP_YD)
        {
            G3D::Vector3 const p = way[i - 1] + leg * ((nextYd - atYd) / legYd);
            if (stand.GetExactDist2d(p.x, p.y) > clearYd && !PointClear(bot, run, p.x, p.y, p.z))
                return -1.0f;
            if (nextYd == Rules::OWN_WAY_STEP_YD * Rules::OWN_WAY_LEG_STEPS)
                step.Relocate(p.x, p.y, p.z);
        }
        atYd += legYd;
    }
    return ownYd;
}

void BotPullChainOrders::ShortWay(Player* bot, Run& run)
{
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    uint32 const now = getMSTime();
    if (own.ShortMs && getMSTimeDiff(own.ShortMs, now) < Rules::OWN_WAY_MS)
        return;
    own.ShortMs = now ? now : 1;
    own.ShortYd = -1.0f;
    std::vector<Position> const& trail = run.Chain.ChainTrail;
    if (run.Chain.FollowIdx >= trail.size())
        return;
    uint32 const from = Rules::TrailFrom(run.Chain.FollowIdx, [&](uint32 i) { return bot->GetExactDist(trail[i]); });
    float trailYd = bot->GetExactDist2d(trail[from]);
    for (uint32 i = from; i < run.Chain.FollowIdx; ++i)
        trailYd += trail[i].GetExactDist2d(trail[i + 1]);
    if (Rules::LooksForShortWay(trailYd, bot->GetExactDist2d(run.Chain.FollowPos)))
        own.ShortYd = OwnWayYd(bot, run, run.Chain.FollowPos, trailYd - Rules::FOLLOW_SAVES_YD, own.ShortStep, 0.0f);
}

void BotPullChainOrders::WayToStand(Player* bot, Run& run, float& trailYd, bool& trailLeads)
{
    Position const& stand = MemberStandOf(run);
    std::vector<Position> const& trail = run.Chain.ChainTrail;
    float const standYd = bot->GetExactDist2d(stand);
    auto const yardsOf = [&](uint32 i) { return bot->GetExactDist(trail[i]); };
    auto const standYdOf = [&](uint32 i) { return stand.GetExactDist2d(trail[i]); };
    trailLeads = Rules::TrailLeads(uint32(trail.size()), standYd, yardsOf, standYdOf);
    trailYd = Rules::TrailWalkYd(uint32(trail.size()), standYd, yardsOf, standYdOf, [&](uint32 i) { return trail[i].GetExactDist2d(trail[i + 1]); });
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    if (uint32 const now = getMSTime(); !own.WayMs || getMSTimeDiff(own.WayMs, now) >= Rules::OWN_WAY_MS)
    {
        own.WayMs = now ? now : 1;
        own.OwnYd = OwnWayYd(bot, run, stand, Rules::OwnWayMaxYd(trailLeads, trailYd, standYd), own.Step);
    }
}

bool BotPullChainOrders::ToPuller(Player* bot, Run& run)
{
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    uint32 const now = getMSTime();
    if (own.PullerMs && getMSTimeDiff(own.PullerMs, now) < Rules::PULLER_WAY_MS)
        return own.ToPuller;
    own.PullerMs = now ? now : 1;
    bool const was = own.ToPuller;
    own.ToPuller = false;
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return false;
    Creature const* attacker = nullptr;
    for (Unit const* unit : bot->getAttackers())
        if (Creature const* const creature = unit ? unit->ToCreature() : nullptr; creature && creature->IsAlive() && !creature->IsControlledByPlayer()
            && !creature->IsSessile() && creature->GetVictim() == bot && (!attacker || bot->GetExactDist2d(creature) < bot->GetExactDist2d(attacker)))
            attacker = creature;
    float const pullerYd = bot->GetExactDist2d(tank);
    // A puller on its walk back brings the whole pack to the stand, where this member is or goes.
    bool const comes = run.Pull.WalkRegroup && !run.Pull.WalkCollapseMs && run.Chain.StandKind == BotPullChain::StandKind::Party;
    if (comes || !Rules::GoesToPuller(run.Chain.Tagger == bot->GetGUID(), attacker != nullptr, pullerYd))
        return false;
    Movement::PointsArray points;
    if (!BotSteer::WalkedPath(bot, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), points) || points.size() < 2)
        return false;
    std::vector<BotWayRules::Step> way;
    for (G3D::Vector3 const& p : points)
        way.push_back({ p.x, p.y, p.z });
    float const legYd = Rules::PullerLegYd(BotWayRules::LengthOf(way), [&](float yd)
    {
        BotWayRules::Step const at = BotWayRules::AlongWay(way, yd);
        return PointClear(bot, run, at.X, at.Y, at.Z);
    });
    if (legYd <= 0.0f)
        return false;
    BotWayRules::Step const at = BotWayRules::AlongWay(way, legYd);
    own.ToPuller = true;
    own.PullerStep.Relocate(at.X, at.Y, at.Z);
    if (!was)
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "member_to_puller").UInt("chain", run.Chain.ChainId)
            .UInt("entry", attacker->GetEntry()).UInt("spawn_id", uint32(attacker->GetSpawnId())).Real("creature_yd", bot->GetExactDist2d(attacker))
            .UInt("attackers", uint32(bot->getAttackers().size())).Bool("held", run.Chain.StandAtMs != 0).Real("puller_yd", pullerYd).Real("leg_yd", legYd)
            .Real("hp_pct", bot->GetHealthPct()).Emit();
    return true;
}

bool BotPullChainOrders::ToCaster(Player* bot, Run& run)
{
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    uint32 const now = getMSTime();
    if (own.CasterMs && getMSTimeDiff(own.CasterMs, now) < Rules::PULLER_WAY_MS)
        return !own.Caster.IsEmpty();
    own.CasterMs = now ? now : 1;
    ObjectGuid const was = own.Caster;
    own.Caster.Clear();
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!run.Pull.WalkGather || run.Pull.WalkCollapseMs || run.Chain.StandAtMs || run.Pull.Jail.Wait != BotPullJail::Wait::None
        || !tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap() || bot == tank || !bot->GetGroup())
        return false;
    // The caster left behind whose grave cast comes first.
    Creature* caster = nullptr;
    int32 dueMs = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        int32 const ms = sBotRotationMgr->GraveCastDueMs(bot, guid);
        Creature* const creature = ms < 0 ? nullptr : ObjectAccessor::GetCreature(*bot, guid);
        if (creature && creature->IsAlive() && BotWakeGate::FightsParty(creature, bot->GetGroup()) && Rules::KeptNear(ms, tank->GetExactDist2d(creature))
            && (!caster || ms < dueMs))
        {
            caster = creature;
            dueMs = ms;
        }
    }
    if (!caster)
        return false;
    Player* healer = nullptr;
    std::vector<Player*> members;
    for (GroupReference const& reference : bot->GetGroup()->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member != tank && member->GetMap() == bot->GetMap()
            && member->GetGUID() != run.Chain.Tagger)
        {
            members.push_back(member);
            if (sBotRotationMgr->IsPartyHealer(member))
                healer = member;
        }
    std::vector<Rules::Stayer> stayers;
    float ownKeepYd = 0.0f;
    std::size_t self = members.size();
    for (std::size_t i = 0; i < members.size(); ++i)
    {
        Player* const member = members[i];
        Rules::Stayer stayer;
        uint32 leftMs = 0, cooldownMs = 0;
        SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(member, leftMs, cooldownMs);
        float const casterYd = member->GetExactDist2d(caster);
        float const keepYd = kick ? Rules::KeptNearYd(kick->GetMaxRange(false, member)) : 0.0f;
        stayer.Ready = kick && int32(leftMs) <= dueMs;
        stayer.Healer = member == healer;
        for (Unit const* attacker : member->getAttackers())
            stayer.Attacked = stayer.Attacked || (attacker && attacker->GetVictim() == member && attacker != caster);
        stayer.WalkYd = std::max(0.0f, casterYd - keepYd);
        auto const way = run.Chain.MemberWait.find(member->GetGUID());
        stayer.Was = member == bot ? was == caster->GetGUID() : way != run.Chain.MemberWait.end() && way->second.Caster == caster->GetGUID();
        if (healer)
        {
            float const part = casterYd > 0.0f ? stayer.WalkYd / casterYd : 0.0f;
            stayer.HealerYd = healer->GetExactDist2d(member->GetPositionX() + (caster->GetPositionX() - member->GetPositionX()) * part,
                member->GetPositionY() + (caster->GetPositionY() - member->GetPositionY()) * part);
        }
        if (member == bot)
        {
            self = i;
            ownKeepYd = keepYd;
        }
        stayers.push_back(stayer);
    }
    if (self == members.size() || Rules::StayerOf(stayers, healer ? sBotRotationMgr->HealRange(healer) : std::numeric_limits<float>::max()) != self)
        return false;
    own.CasterStep = bot->GetPosition();
    if (stayers[self].WalkYd > Rules::MEMBER_YD)
    {
        Movement::PointsArray points;
        if (!BotSteer::WalkedPath(bot, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(), points) || points.size() < 2)
            return false;
        std::vector<BotWayRules::Step> way;
        for (G3D::Vector3 const& p : points)
            way.push_back({ p.x, p.y, p.z });
        float const legYd = std::min(BotWayRules::LengthOf(way) - ownKeepYd, Rules::PullerLegYd(BotWayRules::LengthOf(way), [&](float yd)
        {
            BotWayRules::Step const at = BotWayRules::AlongWay(way, yd);
            return PointClear(bot, run, at.X, at.Y, at.Z);
        }));
        if (legYd <= 0.0f)
            return false;
        BotWayRules::Step const at = BotWayRules::AlongWay(way, legYd);
        if (BotAI::EndsInGround(bot, at.X, at.Y))
            return false;
        own.CasterStep.Relocate(at.X, at.Y, at.Z);
    }
    // The boss of a carry gather waits for a member his door would shut out: no member walks out to a caster that comes to him by itself.
    if (Creature const* const boss = run.Pull.WalkCarryBoss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, run.Pull.WalkCarryBoss);
        boss && BotBossFloorOrders::DoorPartsFrom(boss, own.CasterStep))
        return false;
    own.Caster = caster->GetGUID();
    if (was != own.Caster)
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "member_to_caster").UInt("chain", run.Chain.ChainId)
            .UInt("entry", caster->GetEntry()).UInt("caster_guid", caster->GetGUID().GetCounter()).Int("due_ms", dueMs)
            .Real("creature_yd", bot->GetExactDist2d(caster)).Real("walk_yd", stayers[self].WalkYd).Real("puller_yd", tank->GetExactDist2d(caster))
            .Real("healer_yd", stayers[self].HealerYd).Emit();
    return true;
}

std::vector<Position> const* BotPullChainOrders::FollowedTrail(ObjectGuid bot, Run const& run)
{
    auto const own = run.Chain.MemberWait.find(bot);
    return Rules::Draws(PhaseOf(run)) && own != run.Chain.MemberWait.end() && own->second.At == BotPullChain::State::MemberAt::Follows && own->second.Caster.IsEmpty()
        && run.Chain.ChainTrail.size() > 1 ? &run.Chain.ChainTrail : nullptr;
}

bool BotPullChainOrders::HeldToPuller(Player* bot, Run& run)
{
    if (run.Wipe || run.Ending || !run.Chain.StandAtMs || run.Tank == bot->GetGUID())
        return false;
    Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!tank || !tank->IsAlive() || !tank->IsInCombat() || tank->GetMap() != bot->GetMap())
        return false;
    // A boss encounter's own orders place its members.
    if (InstanceScript const* const script = bot->GetInstanceScript(); script && script->IsEncounterInProgress())
        return false;
    uint32 attackers = 0;
    float farYd = 0.0f;
    for (Unit const* unit : bot->getAttackers())
        if (Creature const* const creature = unit ? unit->ToCreature() : nullptr; creature && creature->IsAlive() && !creature->IsControlledByPlayer()
            && !creature->IsSessile() && creature->GetVictim() == bot)
        {
            ++attackers;
            farYd = std::max(farYd, creature->GetExactDist2d(tank));
        }
    return Rules::GoesToHeldPuller(attackers, farYd, bot->GetExactDist2d(tank)) && ToPuller(bot, run);
}

bool BotPullChainOrders::WaitsToCloseUp(Player* bot, Run& run, Position const& stand)
{
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    bool const waiting = own.ClosesUp;
    own.ClosesUp = false;
    Group* const group = bot->GetGroup();
    if (!group || !BotHealerReach::MayWaitOnWayBack(bot->IsInCombat(), run.Chain.Tagger == bot->GetGUID(), run.Chain.StandAtMs != 0))
        return false;
    bool const heals = sBotRotationMgr->IsPartyHealer(bot);
    float const ownYd = bot->GetExactDist2d(stand);
    Player const* waitsFor = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const other = reference.GetSource();
        if (!other || other == bot || !other->IsAlive() || other->GetMap() != bot->GetMap() || !other->IsInCombat())
            continue;
        // A member away for a task of its own does not hold the healer.
        if (heals && other->GetGUID() != run.Tank && (BotBoonOrders::HoldsBot(other) || BotGateOrders::HoldsBot(other)))
            continue;
        Player* const healer = heals ? bot : sBotRotationMgr->IsPartyHealer(other) ? other : nullptr;
        if (healer && BotHealerReach::WaitsOnWayBack(bot->GetExactDist(other), ownYd, other->GetExactDist2d(stand), sBotRotationMgr->HealRange(healer), waiting))
            waitsFor = other;
    }
    own.ClosesUp = waitsFor != nullptr;
    if (own.ClosesUp && !waiting)
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "closes_up").UInt("chain", run.Chain.ChainId).Str("for", waitsFor->GetName())
            .Real("apart_yd", bot->GetExactDist(waitsFor)).Real("stand_yd", ownYd).Real("hp_pct", bot->GetHealthPct()).Emit();
    return own.ClosesUp;
}

bool BotPullChainOrders::AheadToStand(Player* bot, Player* tank, Run& run)
{
    // Before the first creature is drawn the party stays with the puller: a member out ahead of it stands on a patrol's walk, which holds the draw.
    if (!run.PullRoute.KeyLevel || !run.Chain.TankPlace || !run.Chain.ContactMs || run.Chain.Tagger == bot->GetGUID() || sBotRotationMgr->IsPartyHealer(bot))
        return false;
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    uint32 const now = getMSTime();
    if (own.AheadMs && getMSTimeDiff(own.AheadMs, now) < Rules::OWN_WAY_MS)
        return own.Ahead;
    own.AheadMs = now ? now : 1;
    own.AheadYd = -1.0f;
    bool const left = own.Ahead;
    own.Ahead = false;
    Position const& stand = run.Chain.StandPos;
    Movement::PointsArray points;
    if (!BotSteer::WalkedPath(bot, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), points) || points.size() < 2)
        return false;
    std::vector<BotWayRules::Step> way;
    for (G3D::Vector3 const& p : points)
        way.push_back({ p.x, p.y, p.z });
    float const wayYd = BotWayRules::LengthOf(way);
    float const stopYd = Rules::AheadStopYd(BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee);
    float const goalYd = std::max(0.0f, wayYd - stopYd);
    float const lookYd = std::min(goalYd, Rules::OWN_WAY_STEP_YD * Rules::OWN_WAY_LEG_STEPS);
    float clearYd = 0.0f;
    while (clearYd < lookYd)
    {
        float const next = std::min(clearYd + Rules::OWN_WAY_STEP_YD, lookYd);
        BotWayRules::Step const at = BotWayRules::AlongWay(way, next);
        if (!PointClear(bot, run, at.X, at.Y, at.Z, nullptr, Rules::FOLLOW_MARGIN_LESS_YD))
            break;
        clearYd = next;
    }
    // When the puller draws each creature that is left, by the way over the legs before it.
    std::vector<std::pair<ObjectGuid, float>> draws;
    float drawYd = 0.0f;
    Position from = tank->GetPosition();
    float const pullerSpeed = std::max(1.0f, BotPaceOrders::SteadySpeed(tank));
    for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*bot, run.Pull.WalkLegs[i].Target);
        if (!creature || !creature->IsAlive() || BotWakeGate::FightsParty(creature, bot->GetGroup()))
            continue;
        drawYd += from.GetExactDist2d(creature);
        from = creature->GetPosition();
        draws.emplace_back(creature->GetGUID(), drawYd / pullerSpeed);
        for (ObjectGuid const& guid : run.Pull.WalkLegs[i].Members)
            draws.emplace_back(guid, drawYd / pullerSpeed);
    }
    float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    bool open = true;
    std::vector<ObjectGuid> inTime;
    for (float yd = clearYd; open && yd < goalYd;)
    {
        yd = std::min(yd + Rules::OWN_WAY_STEP_YD, goalYd);
        inTime.clear();
        for (auto const& [guid, sec] : draws)
            if (Rules::DrawnInTime(sec, yd / speed))
                inTime.push_back(guid);
        BotWayRules::Step const at = BotWayRules::AlongWay(way, yd);
        open = PointClear(bot, run, at.X, at.Y, at.Z, &inTime, Rules::FOLLOW_MARGIN_LESS_YD);
    }
    if (!Rules::GoesAhead(left, open, BotPullApproachOrders::PullerDrawSec(tank, run), goalYd / speed, goalYd, clearYd))
        return false;
    BotWayRules::Step const at = BotWayRules::AlongWay(way, Rules::AheadLegYd(wayYd, clearYd, stopYd));
    own.Ahead = true;
    own.AheadYd = wayYd;
    own.AheadStep.Relocate(at.X, at.Y, at.Z);
    return true;
}

namespace
{
    /// Whether \a creature, or what its script does, summons creatures that are killed first.
    bool SummonsForFight(Creature const* creature)
    {
        return BotPullApproachOrders::SummonsKillFirst(creature) || InstanceBotInfo::Of(creature->GetInstanceScript()).GetNextSummonInMs(creature) >= 0;
    }

    /// Whether \a bot fights \a creature from about where it stands: a melee member walks up to it, one that casts has it in its range.
    bool FightsFromHere(Player* bot, Creature const* creature)
    {
        return bot->GetDistance(creature) <= std::max(Rules::FIGHT_YD, BotAI::PostureReach(bot, BotAI::ResolveCombatPosture(bot)));
    }

    /// Whether \a bot stays with what the puller left while that still fights the party (`Rules::StaysToFight`). The healer goes after the puller
    /// once it outlived what it was projected to (`Leftover`), the damage dealers strike it until it is dead (`Finish`).
    bool StaysWithLeftover(Player* bot, BotInstanceController::Run const& run)
    {
        std::set<ObjectGuid> const& left = sBotRotationMgr->IsPartyHealer(bot) ? run.Pull.Leftover : run.Pull.Finish;
        bool fights = false, summoner = false;
        if (bot->GetGroup() && run.Tank != bot->GetGUID())
            for (ObjectGuid const& guid : left)
                if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
                    && BotWakeGate::FightsParty(creature, bot->GetGroup()))
                {
                    fights = true;
                    summoner = summoner || (FightsFromHere(bot, creature) && SummonsForFight(creature));
                }
        return Rules::StaysToFight(run.Chain.CarryPlace, run.Tank == bot->GetGUID(), fights, summoner);
    }
}

Position BotPullChainOrders::MemberWaitOf(Player* bot, Run& run)
{
    BotPerf::Scope const perfScope(BotPerf::Id::MemberWait);
    if (StaysWithLeftover(bot, run))
        return bot->GetPosition();
    if (ToPuller(bot, run))
        return run.Chain.MemberWait[bot->GetGUID()].PullerStep;
    if (ToCaster(bot, run))
        return run.Chain.MemberWait[bot->GetGUID()].CasterStep;
    if (run.Chain.PatrolSpotMs && run.Chain.StandKind != BotPullChain::StandKind::Party && getMSTimeDiff(run.Chain.PatrolSpotMs, getMSTime()) < PATROL_SPOT_KEEP_MS)
        return run.Chain.PatrolSpot;
    // The puller waits out a hazard with what it drew: the members strike it there.
    if (run.Pull.Jail.Wait == BotPullJail::Wait::Cover)
    {
        run.Chain.MemberWait[bot->GetGUID()].At = BotPullChain::State::MemberAt::WaitPoint;
        return run.Pull.Jail.CoverPos;
    }
    Position const wait = WaitOf(run);
    Position const* const floor = BotBossFloorOrders::GatherPlace(run);
    Position const& stand = MemberStandOf(run);
    bool const party = run.Chain.StandKind == BotPullChain::StandKind::Party && run.Pull.WalkGather;
    bool const atStand = Rules::AtStandSpot(wait.GetExactDist2d(stand));
    float trailYd = 0.0f;
    bool trailLeads = false;
    if (party)
        WayToStand(bot, run, trailYd, trailLeads);
    // The puller stands with the pack and begins the boss once the members are on its floor.
    if (floor && run.Pull.WalkCollapseMs)
        return *floor;
    // The puller that waits before a jailer's leg waits for the members beside it: none leaves for the stand then.
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    bool const jail = run.Pull.Jail.Wait != BotPullJail::Wait::None;
    if (!party && tank)
    {
        // A stand at the puller: the party goes with it until it stands.
        bool const goes = run.Chain.StandKind == BotPullChain::StandKind::Tank && run.Pull.WalkGather && run.Pull.Jail.Wait != BotPullJail::Wait::Hazard
            && !run.Pull.WalkRegroup && Rules::GoesWithPuller(run.Chain.FollowSet, false, run.Pull.WalkCollapseMs || run.Chain.StandAtMs, 0.0f, 0.0f);
        BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
        // The puller runs on past the place of the stand and brings the pack back to it: the damage dealers go to the place itself.
        if (goes && !jail && AheadToStand(bot, tank, run))
        {
            bool const melee = BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee;
            if (own.At != BotPullChain::State::MemberAt::Stand)
                RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "member_wait").UInt("chain", run.Chain.ChainId).Str("at", "stand")
                    .Str("why", "ahead").Real("stand_yd", bot->GetExactDist2d(stand)).Real("walk_yd", own.AheadYd).Real("puller_sec", BotPullApproachOrders::PullerDrawSec(tank, run))
                    .Real("puller_stand_yd", tank->GetExactDist2d(stand)).Real("puller_yd", bot->GetExactDist2d(tank)).Emit();
            own.At = BotPullChain::State::MemberAt::Stand;
            if (WaitsToCloseUp(bot, run, stand))
                return bot->GetPosition();
            return own.AheadYd <= Rules::AheadStopYd(melee) + Rules::FOLLOW_AT_YD ? bot->GetPosition() : stand;
        }
        own.At = goes ? BotPullChain::State::MemberAt::Follows : BotPullChain::State::MemberAt::WaitPoint;
        if (goes)
            ShortWay(bot, run);
        return goes ? run.Chain.FollowPos : wait;
    }
    if (!party || !tank || run.Pull.Jail.Wait == BotPullJail::Wait::Hazard || (jail && !run.Chain.FollowSet))
        return wait;
    float const standYd = bot->GetExactDist2d(stand);
    bool const goesWith = !floor && Rules::GoesWithPuller(run.Chain.FollowSet, run.Pull.WalkRegroup, run.Pull.WalkCollapseMs || run.Chain.StandAtMs,
        tank->GetExactDist2d(stand), standYd);
    // The puller fetches a pack beside a patrol's walk: it goes alone, and the members wait off the whole of that walk until they leave for the stand.
    bool const fetches = !floor && !jail && run.Chain.PartyPlaceSet && !run.Pull.WalkCollapseMs && !run.Chain.StandAtMs;
    bool const escorts = fetches && run.Chain.Escort == bot->GetGUID() && run.Chain.FollowSet;
    bool const apart = fetches && !escorts;
    BotPullChain::State::MemberWay& own = run.Chain.MemberWait[bot->GetGUID()];
    if (atStand && !goesWith && !fetches)
    {
        // The puller stands: a member still on its way behind it goes to the stand. The short way to its place behind the puller is not looked
        // for any more, and it would stop at that way's last step.
        if (own.At != BotPullChain::State::MemberAt::Stand)
        {
            own.At = BotPullChain::State::MemberAt::Stand;
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "member_wait").UInt("chain", run.Chain.ChainId).Str("at", "stand")
                .Str("why", "stands").Real("stand_yd", bot->GetExactDist2d(stand)).Real("walk_yd", own.OwnYd >= 0.0f ? own.OwnYd : trailYd)
                .Bool("own_way", own.OwnYd >= 0.0f).Emit();
        }
        return wait;
    }
    float const walkYd = own.OwnYd >= 0.0f ? own.OwnYd : trailYd;
    float const pullerSec = BotPullApproachOrders::PullerStandSec(tank, run);
    using enum BotPullChain::State::MemberAt;
    BotPullChain::State::MemberAt where = WaitPoint;
    // To a place on a boss's floor it walks all the way.
    float const memberSec = floor ? walkYd / std::max(1.0f, bot->GetSpeed(MOVE_RUN)) + BotBossFloorRules::LEAD_SEC
        : BotPullApproach::SecToStand(walkYd, bot->GetSpeed(MOVE_RUN)) + (apart ? Rules::APART_LEAD_SEC : 0.0f);
    // It leaves for the stand on the puller's walk back, to be there with it, and does not stop once it left. The stand was found clear of
    // every other pack when the gather was planned, and the pack comes to it by the puller's way: the member is led round what it meets (`BotWayOrders`).
    bool const closes = run.Pull.WalkRegroup && (own.At == Stand || BotPullApproach::MemberCloses(pullerSec, memberSec));
    bool const hasWay = run.Pull.WalkRegroup || Rules::HasWay(own.OwnYd, trailLeads, standYd);
    // Members that wait apart leave as the puller turns back with the pack: they are at the stand before it.
    if (apart)
        where = closes || run.Pull.WalkRegroup ? Stand : run.Chain.PartyPlaceYd > 0.0f && run.Chain.FollowSet ? Follows : WaitPoint;
    else if (escorts)
        where = Follows;
    // The party goes with the puller, while it draws and on its way to the stand ahead of them.
    else if (goesWith || (floor && !closes && !run.Pull.WalkRegroup && run.Chain.FollowSet))
        where = Follows;
    else if (closes)
        where = Stand;
    // The puller turned back and has yet to pass it, or it is nearer the stand than the wait point: it does not walk back.
    else if (((run.Pull.WalkRegroup && (own.At == Follows || own.At == Stays)) || (hasWay && Rules::StaysAhead(standYd, wait.GetExactDist2d(stand))))
        && PointClear(bot, run, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
        where = Stays;
    if (own.At != where)
    {
        own.At = where;
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "member_wait").UInt("chain", run.Chain.ChainId)
            .Str("at", where == Stand ? "stand" : where == Stays ? "stays" : where == Follows ? "follows" : apart && run.Chain.PartyPlaceYd <= 0.0f ? "party_place" : "wait_point").Str("why", closes ? "closes" : run.Pull.WalkRegroup ? "too_soon" : "draws")
            .Real("stand_yd", standYd).Real("walk_yd", walkYd).Bool("own_way", own.OwnYd >= 0.0f).Real("member_sec", memberSec).Real("puller_sec", pullerSec)
            .Real("wait_yd", bot->GetExactDist2d(wait)).Emit();
    }
    if (where == Follows)
        ShortWay(bot, run);
    // To a place on the puller's way it goes behind the puller, not ahead of it.
    bool const place = apart && run.Chain.PartyPlaceYd <= 0.0f;
    // A damage dealer that went ahead to the stand keeps off its middle, where the puller brings the pack.
    if (where == Stand && own.Ahead && !floor && standYd <= Rules::AheadStopYd(BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee) + Rules::FOLLOW_AT_YD)
        return bot->GetPosition();
    if (where == Stand && WaitsToCloseUp(bot, run, stand))
        return bot->GetPosition();
    return where == Stand ? stand : where == Stays ? bot->GetPosition() : where == Follows ? run.Chain.FollowPos : place ? run.Chain.PartyPlace : wait;
}

// ---- the orders -------------------------------------------------------------------------------------------------------

Order* BotPullChainOrders::OpenOf(BotOrder::Board& board, ObjectGuid bot, ChainStep step)
{
    for (Order& order : board.Of(OrderKind::PullChain))
        if (order.Bot == bot && order.Chain.Step == step && BotOrder::IsOpen(order.State))
            return &order;
    return nullptr;
}

Order& BotPullChainOrders::Ask(BotInstanceController& controller, Player* bot, Run const& run, ChainStep step, uint32 now, Unit const* target,
    uint32 spell)
{
    BotOrder::Board& board = controller.OrderBoard();
    ObjectGuid const targetGuid = target ? target->GetGUID() : ObjectGuid::Empty;
    if (Order* const open = OpenOf(board, bot->GetGUID(), step))
    {
        if (open->Party == run.Group && open->Target == targetGuid && open->Chain.StartMs == run.Chain.ChainStartMs)
            return *open;
        board.SetState(*open, OrderState::Cancelled, Reason::OtherOrder, now);
    }
    Order order;
    order.Kind = OrderKind::PullChain;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = run.Group;
    order.Target = targetGuid;
    order.TargetEntry = target && target->ToCreature() ? target->GetEntry() : 0;
    order.Spell = spell;
    order.Chain.Step = step;
    order.Chain.ChainId = run.Chain.ChainId;
    order.Chain.StartMs = run.Chain.ChainStartMs;
    Position const at = target ? target->GetPosition() : WaitOf(run);
    order.Chain.X = at.GetPositionX();
    order.Chain.Y = at.GetPositionY();
    order.Chain.Z = at.GetPositionZ();
    Order& issued = board.Issue(std::move(order), now);
    board.SetState(issued, OrderState::Accepted, Reason::None, now);
    return issued;
}

void BotPullChainOrders::Close(BotInstanceController& controller, ObjectGuid bot, ChainStep step, OrderState state, Reason why, uint32 now)
{
    if (Order* const order = OpenOf(controller.OrderBoard(), bot, step))
        controller.OrderBoard().SetState(*order, state, why, now);
}

void BotPullChainOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::PullChain))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        Run const* const run = controller.FindRun(order.Party);
        Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot);
        if (!run)
        {
            board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
            continue;
        }
        if (!member || !member->IsAlive())
        {
            board.SetState(order, OrderState::Cancelled, Reason::Dead, now);
            continue;
        }
        bool const tag = order.Chain.Step == ChainStep::Tag;
        switch (Rules::EndOf(RuleOf(order.Chain.Step), PhaseOf(*run), run->Chain.ChainStartMs == order.Chain.StartMs, run->Chain.StandAtMs,
            tag && run->Chain.Tagger == order.Bot && run->Chain.TagTarget == order.Target,
            tag && TagJoined(map->GetCreature(order.Target), member->GetGroup()), order.Chain.AtPoint))
        {
            case Rules::OrderEnd::Open:
                break;
            case Rules::OrderEnd::Done:
                board.SetState(order, OrderState::Landed, Reason::None, now);
                break;
            case Rules::OrderEnd::Over:
                board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                break;
        }
    }
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::PullChain && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
    BotOrder::EmitChanges(board, map);
}

// ---- what the members ask ---------------------------------------------------------------------------------------------

bool BotPullChainOrders::FightReach(Player* bot, Unit* creature)
{
    if (!OnDungeonMap(bot) || !creature || !creature->IsAlive() || !creature->IsInCombat())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || !Rules::Draws(PhaseOf(*entry)))
        return false;
    Unit* const victim = creature->GetVictim();
    Player* const player = victim ? victim->ToPlayer() : nullptr;
    // A kill-first creature that only casts has no victim: that it fights the member is enough.
    bool const killFirst = !victim && creature->IsInCombatWith(bot) && BotInstanceController::IsKillFirst(bot->GetMapId(), creature->GetEntry());
    if (!killFirst && (!player || !bot->GetGroup() || player->GetGroup() != bot->GetGroup()))
        return false;
    // What the puller left is the fight of the members that stay with it, wherever the puller's walk has taken the wait point.
    if (entry->Pull.Finish.contains(creature->GetGUID()) && Rules::InMembersFight(bot->GetExactDist2d(creature)) && StaysWithLeftover(bot, *entry))
        return true;
    // A member that leaves for the stand fights what stands there: a creature on it at the shared wait point comes along at its heels.
    Position const wait = WaitOf(*entry);
    if (!Rules::InMembersFight(creature->GetExactDist2d(wait)) && !Rules::InMembersFight(creature->GetExactDist2d(entry->Chain.StandPos))
        && !(entry->Chain.FollowSet && Rules::InMembersFight(creature->GetExactDist2d(entry->Chain.FollowPos))))
        return false;
    if (!BotBossFloorOrders::FightsOnFloor(*entry, creature->ToCreature()))
        return false;
    // The summoner its order names is the member's fight wherever the walk to its own place has come.
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); ai && ai->OrderedSummoner() == creature
        && bot->GetExactDist2d(creature) <= BotPriorityEnemy::SUMMONER_DUE_YD)
        return true;
    Position const own = MemberWaitOf(bot, *entry);
    return Rules::InMembersFight(creature->GetExactDist2d(own)) && Rules::FightPlaces(entry->Chain.Tagger == bot->GetGUID(), bot->GetExactDist2d(own));
}

bool BotPullChainOrders::Tagging(Player* bot)
{
    if (!OnDungeonMap(bot) || !bot->IsAlive())
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && Rules::TagsAway(PhaseOf(*entry), entry->Chain.Tagger == bot->GetGUID(), bot->GetExactDist2d(WaitOf(*entry)));
}

bool BotPullChainOrders::IsTagger(Player* bot)
{
    if (!OnDungeonMap(bot))
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && entry->Chain.ChainGathering && entry->Chain.Tagger == bot->GetGUID();
}

bool BotPullChainOrders::Tags(Player* bot)
{
    if (!OnDungeonMap(bot))
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && entry->Chain.ChainGathering && entry->Chain.Tagger == bot->GetGUID() && !entry->Chain.TagTarget.IsEmpty();
}

bool BotPullChainOrders::PullFocus(Player* bot)
{
    if (!OnDungeonMap(bot) || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && Rules::Focuses(PhaseOf(*entry), entry->Tank == bot->GetGUID(), entry->Pack.empty());
}

bool BotPullChainOrders::LeftoverRuns(Player* bot)
{
    if (!OnDungeonMap(bot) || !bot->IsInWorld())
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && !entry->Pull.Leftover.empty();
}

bool BotPullChainOrders::StackAnchor(Player* bot, Position& anchor)
{
    if (!OnDungeonMap(bot) || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    BotRunRef const entry = RunHere(bot);
    if (!entry || !Rules::Stacks(PhaseOf(*entry), entry->Chain.StandAtMs))
        return false;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, entry->Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return false;
    Ask(*entry.Controller(), bot, *entry, ChainStep::Stack, getMSTime(), tank);
    anchor = tank->GetPosition();
    return true;
}

// ---- the puller's tick ------------------------------------------------------------------------------------------------

bool BotPullChainOrders::PointClear(Player* bot, Run const& run, float x, float y, float z, std::vector<ObjectGuid> const* exclude, float lessYd, uint64* by)
{
    Group* const group = bot->GetGroup();
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || BotWakeGate::FightsParty(creature, group)
            || (exclude && std::find(exclude->begin(), exclude->end(), guid) != exclude->end()))
            continue;
        if (creature->GetExactDist2d(x, y) <= AggroRadius(creature, bot) + BotWayRules::MARGIN_YD - lessYd)
        {
            if (by)
                *by = creature->GetSpawnId();
            return false;
        }
    }
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (BotWakeGate::ClearOfUnengaged(bot, run, x, y, z, nearest, margin, 0.0f, false, 0.0f, exclude)
        || (lessYd > 0.0f && nearest && margin >= -lessYd && !BotDungeonDetail::PatrolPathOf(nearest)))
        return true;
    if (by && nearest)
        *by = nearest->GetSpawnId();
    return false;
}

namespace
{
    /// The trail's points over a dash of \a tank from its last point to where it stands (`Rules::FillsTrail`).
    void FillTrail(Player* tank, std::vector<Position>& trail)
    {
        float const straightYd = tank->GetExactDist2d(trail.back());
        Movement::PointsArray points;
        if (!Rules::FillsTrail(straightYd, straightYd)
            || !BotSteer::WalkedPath(tank, trail.back().GetPositionX(), trail.back().GetPositionY(), trail.back().GetPositionZ(), points) || points.size() < 2)
            return;
        std::vector<BotWayRules::Step> way;
        for (G3D::Vector3 const& p : points)
            way.push_back({ p.x, p.y, p.z });
        float const wayYd = BotWayRules::LengthOf(way);
        if (!Rules::FillsTrail(straightYd, wayYd))
            return;
        for (float yd = wayYd - Rules::TRAIL_STEP_YD; yd >= Rules::TRAIL_STEP_YD; yd -= Rules::TRAIL_STEP_YD)
        {
            BotWayRules::Step const at = BotWayRules::AlongWay(way, yd);
            trail.emplace_back(at.X, at.Y, at.Z);
        }
    }
}

void BotPullChainOrders::TrailStep(Player* bot, Run& run, uint32 now)
{
    std::vector<Position>& trail = run.Chain.ChainTrail;
    if (trail.empty())
    {
        trail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWait = trail.front();
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (!bot->HasUnitState(UNIT_STATE_JUMPING) && Rules::AddsTrailPoint(bot->GetExactDist2d(trail.back())))
    {
        FillTrail(bot, trail);
        trail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    }

    if (!Rules::PicksWait(run.Chain.ChainWaitMs, getMSTimeDiff(run.Chain.ChainWaitMs, now)))
        return;
    run.Chain.ChainWaitMs = now ? now : 1;
    auto const clear = [&](Position const& point) { return PointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()); };
    if (Rules::KeepsWait(bot->GetExactDist2d(run.Chain.ChainWait), bot->isMoving()) && clear(run.Chain.ChainWait))
        return;
    uint32 const chosen = Rules::NewestClear(uint32(trail.size()), run.Chain.ChainWaitIdx + 1, Rules::TRAIL_BACK_YD,
        [&](uint32 i) { return bot->GetExactDist2d(trail[i]); }, [&](uint32 i) { return clear(trail[i]); });
    if (chosen < trail.size())
    {
        run.Chain.ChainWait = trail[chosen];
        run.Chain.ChainWaitIdx = chosen;
    }
}

float BotPullChainOrders::StandAt(Player* bot, Run& run)
{
    std::vector<Position>& trail = run.Chain.ChainTrail;
    if (trail.empty())
    {
        trail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
    }
    if (!bot->HasUnitState(UNIT_STATE_JUMPING) && Rules::AddsTrailPoint(bot->GetExactDist2d(trail.back())))
        trail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    uint32 const count = uint32(trail.size());
    uint32 const clear = Rules::NewestClear(count, run.Chain.ChainWaitIdx, Rules::STAND_BACK_YD, [&](uint32 i) { return bot->GetExactDist2d(trail[i]); },
        [&](uint32 i) { return PointClear(bot, run, trail[i].GetPositionX(), trail[i].GetPositionY(), trail[i].GetPositionZ()); });
    uint32 const chosen = clear < count ? clear : count - 1;
    run.Chain.ChainWait = trail[chosen];
    run.Chain.ChainWaitIdx = chosen;
    run.Chain.ChainWaitMs = getMSTime() ? getMSTime() : 1;
    return bot->GetExactDist2d(run.Chain.ChainWait);
}

void BotPullChainOrders::PartyWait(Player* bot, Run& run)
{
    Position const& stand = run.Chain.StandPos;
    if (Rules::AtStandSpot(run.Chain.ChainWait.GetExactDist2d(stand))
        || !PointClear(bot, run, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ()))
        return;
    run.Chain.ChainWait = stand;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "stand_clear").UInt("chain", run.Chain.ChainId)
        .Real("x", stand.GetPositionX()).Real("y", stand.GetPositionY())
        .Real("tank_yd", bot->GetExactDist2d(stand)).Real("tank_hp_pct", bot->GetHealthPct())
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0 : 0.0).Emit();
}

bool BotPullChainOrders::MovesTank(Run const& run)
{
    return run.Chain.ChainGathering;
}

bool BotPullChainOrders::StepsOffGround(BotInstanceController& controller, Player* tank, Run& run)
{
    // Within the stand lane's window the lane steps the tank out of ground itself (`BotPullApproachOrders::StandTakesGround`).
    return run.Chain.ChainFighting && !BotPullApproachOrders::StandTakesGround(tank) && BotTankOrders::GroundStepper::Step(controller, tank, run);
}

// ---- the tagger -------------------------------------------------------------------------------------------------------

uint32 BotPullChainOrders::RangedTagRank(Player* bot)
{
    for (uint32 i = 0; i < std::size(CHAIN_RANGED_TAGS); ++i)
        if (bot->HasSpell(CHAIN_RANGED_TAGS[i]))
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(CHAIN_RANGED_TAGS[i], DIFFICULTY_NONE); info && info->GetMaxRange(false, bot) > 10.0f)
                return i;
    return std::size(CHAIN_RANGED_TAGS);
}

SpellInfo const* BotPullChainOrders::RangedTag(Player* bot)
{
    uint32 const rank = RangedTagRank(bot);
    return rank < std::size(CHAIN_RANGED_TAGS) ? sSpellMgr->GetSpellInfo(CHAIN_RANGED_TAGS[rank], DIFFICULTY_NONE) : nullptr;
}

SpellInfo const* BotPullChainOrders::ThreatRedirect(Player* bot)
{
    for (auto const& [spellId, spell] : bot->GetSpellMap())
        if (spell.state != PLAYERSPELL_REMOVED && spell.active && !spell.disabled)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE); info && !info->IsPassive()
                && info->HasEffect(SPELL_EFFECT_REDIRECT_THREAT))
                return info;
    return nullptr;
}

void BotPullChainOrders::RedirectToTank(Player* bot, Run& run)
{
    if (run.Chain.TagRedirected)
        return;
    SpellInfo const* const known = ThreatRedirect(bot);
    if (!known)
        return;
    // A talent may replace the known spell by its own version: that one is cast.
    SpellInfo const* const redirect = static_cast<Unit const*>(bot)->GetCastSpellInfo(known).SpellInfo;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!redirect || !tank || !tank->IsAlive() || bot->IsNonMeleeSpellCast(false) || !bot->GetSpellHistory()->IsReady(redirect)
        || bot->GetSpellHistory()->HasGlobalCooldown(redirect))
        return;
    SpellCastResult const result = bot->CastSpell(tank, redirect->Id);
    run.Chain.TagRedirected = result == SPELL_CAST_OK;
    // Tried on every tick of the walk to the tag: a refusal is reported once, by the tag that goes out without it.
    if (run.Chain.TagRedirected)
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tag_redirect").UInt("chain", run.Chain.ChainId)
            .UInt("spell", redirect->Id).Str("target", tank->GetName()).Real("distance", bot->GetExactDist(tank)).Emit();
}

bool BotPullChainOrders::TagStep(BotInstanceController& controller, Player* bot, Run& run)
{
    Group* const group = bot->GetGroup();
    uint32 const now = getMSTime();
    // It uses the gate's spawn whose guard it holds first: the time to draw its tag creature runs from then on.
    if (BotGateOrders::HoldsBot(bot))
    {
        if (run.Chain.TagSinceMs)
            run.Chain.TagSinceMs = now ? now : 1;
        return true;
    }
    auto const toDraw = [&](ObjectGuid guid) -> Creature*
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        return creature && creature->IsAlive() && !BotWakeGate::FightsParty(creature, group) ? creature : nullptr;
    };
    auto const row = [&](char const* result)
    {
        BotEvent event = RunRow("pull", "chain", bot, run.Group, run.InstanceId);
        event.Str("result", result).UInt("chain", run.Chain.ChainId);
        return event;
    };
    auto const seconds = [&] { return getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0; };
    // The creature the open tag order is for: the order ends with what became of it.
    auto const closeTag = [&]
    {
        bool const joined = TagJoined(ObjectAccessor::GetCreature(*bot, run.Chain.TagTarget), group);
        Close(controller, bot->GetGUID(), ChainStep::Tag, joined ? OrderState::Landed : OrderState::Cancelled, joined ? Reason::None : Reason::NeedGone, now);
    };

    Creature* target = nullptr;
    for (ObjectGuid const& guid : run.Chain.Tags)
        if (Creature* const creature = toDraw(guid); creature && !run.Chain.ChainSkipped.count(guid))
        {
            target = creature;
            break;
        }
    if (!target)
    {
        if (!run.Chain.TagTarget.IsEmpty())
        {
            row("tag_done").Real("stand_yd", bot->GetExactDist2d(WaitOf(run))).Real("hp_pct", bot->GetHealthPct()).Real("seconds", seconds()).Emit();
            closeTag();
            run.Chain.TagTarget = ObjectGuid::Empty;
            // Its walk to the tag creature ends here: the wait-point walk takes it to the stand.
            if (bot->isMoving())
                Halt(bot, "chain_tag_done");
        }
        return false;
    }
    // The run's pull-walk lane decides when the tagger takes no further pack.
    if (BotPullApproachOrders::TaggerStops(bot, run, target))
        return false;
    // A tagger the creatures it drew already attack walks into no further pack: the rest go back to the puller's legs, and
    // it brings what it drew to the stand. A ranged tagger tags the next pack from range while its health holds.
    SpellInfo const* const rangedTag = RangedTag(bot);
    switch (Rules::TagCallOf(run.Chain.TagTarget == target->GetGUID(), !run.Chain.TagTarget.IsEmpty(), !bot->getAttackers().empty(),
        rangedTag != nullptr, bot->GetHealthPct(), getMSTimeDiff(run.Chain.TagSinceMs, now)))
    {
        case Rules::TagCall::Handback:
            for (ObjectGuid const& guid : run.Chain.Tags)
                if (toDraw(guid))
                    run.Chain.TagsHandback.push_back(guid);
            row("tag_handback").UInt("creatures", run.Chain.TagsHandback.size()).UInt("attackers", bot->getAttackers().size())
                .Real("hp_pct", bot->GetHealthPct()).Real("seconds", seconds()).Emit();
            closeTag();
            run.Chain.Tags.clear();
            run.Chain.TagTarget = ObjectGuid::Empty;
            if (bot->isMoving())
                Halt(bot, "chain_tag_done");
            return false;
        case Rules::TagCall::Start:
            if (!run.Chain.TagTarget.IsEmpty())
            {
                if (Creature const* const previous = ObjectAccessor::GetCreature(*bot, run.Chain.TagTarget))
                    row("tagged").UInt("entry", previous->GetEntry()).Str("name", previous->GetName()).UInt("spawn_id", uint32(previous->GetSpawnId()))
                        .Real("distance", bot->GetExactDist(previous)).Real("seconds", seconds()).Emit();
                closeTag();
            }
            run.Chain.TagTarget = target->GetGUID();
            run.Chain.TagSinceMs = now ? now : 1;
            row("tag").UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
                .Real("distance", bot->GetExactDist(target)).Real("seconds", seconds()).Emit();
            break;
        case Rules::TagCall::GiveUp:
            run.Chain.ChainSkipped.insert(target->GetGUID());
            row("tag_skip").UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
                .Real("distance", bot->GetExactDist(target)).Emit();
            Close(controller, bot->GetGUID(), ChainStep::Tag, OrderState::Missed, Reason::NoOutcome, now);
            return true;
        case Rules::TagCall::GoOn:
            break;
    }
    Ask(controller, bot, run, ChainStep::Tag, now, target, rangedTag ? rangedTag->Id : 0);
    GoTag(controller, bot, run, target, rangedTag, now);
    return true;
}

void BotPullChainOrders::GoTag(BotInstanceController& controller, Player* bot, Run& run, Creature* target, SpellInfo const* rangedTag, uint32 now)
{
    MotionMaster* const motion = bot->GetMotionMaster();
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // Without a ranged tag the tag is the tagger's walk into the creature's aggro radius (a body pull): the pack follows it
    // back to the stand.
    float x = target->GetPositionX();
    float y = target->GetPositionY();
    float z = target->GetPositionZ();
    // A ranged tag (the reference Outlaw's Pistol Shot): the tagger walks within the spell's range of the creature, casts it
    // there and the pack follows it to the stand.
    if (rangedTag)
    {
        // The reference tagger's threat redirect stands before its first tag: what it draws runs to the tank, not to it.
        RedirectToTank(bot, run);
        float const range = Rules::TagRange(rangedTag->GetMaxRange(false, bot));
        float const yd = bot->GetExactDist(target);
        if (yd <= range && bot->IsWithinLOSInMap(target))
        {
            if (bot->isMoving())
                Halt(bot, "chain_tag");
            // The puller is still far from the stand: the tagger stands in range until its creatures reach the stand with the puller. What it waits
            // is not counted as a tag that does not land.
            if (Player* const puller = ObjectAccessor::GetPlayer(*bot, run.Tank); puller && puller->IsAlive() && run.Pull.WalkGather
                && Rules::TagWaits(target->GetExactDist2d(run.Chain.StandPos), BotPullApproachOrders::PullerDrawSec(puller, run)))
            {
                run.Chain.TagSinceMs = now ? now : 1;
                return;
            }
            if (!bot->IsNonMeleeSpellCast(false) && !bot->GetSpellHistory()->HasGlobalCooldown(rangedTag)
                && bot->GetSpellHistory()->IsReady(rangedTag))
            {
                bot->SetFacingToObject(target);
                SpellCastResult const result = bot->CastSpell(target, rangedTag->Id);
                RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "tag_cast" : "tag_cast_failed")
                    .UInt("chain", run.Chain.ChainId).UInt("spell", rangedTag->Id).UInt("cast_result", uint32(result))
                    .UInt("entry", target->GetEntry()).UInt("spawn_id", uint32(target->GetSpawnId())).Real("distance", yd).Bool("redirected", run.Chain.TagRedirected)
                    .Real("hp_pct", bot->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
                // The cast's scripts may add orders: the record is looked up after it.
                if (result == SPELL_CAST_OK)
                    if (Order* const order = OpenOf(controller.OrderBoard(), bot->GetGUID(), ChainStep::Tag); order && BotOrder::IsUnfired(order->State))
                        controller.OrderBoard().SetState(*order, OrderState::Fired, Reason::None, now);
            }
            return;
        }
        if (yd > range)
        {
            float const angle = target->GetAbsoluteAngle(bot);
            // The range counts the height between the two: the point is nearer on the ground by it.
            float const dz = bot->GetPositionZ() - target->GetPositionZ();
            float const flat = std::sqrt(std::max(0.0f, (range - 1.0f) * (range - 1.0f) - dz * dz));
            x += std::cos(angle) * flat;
            y += std::sin(angle) * flat;
            bot->UpdateAllowedPositionZ(x, y, z);
        }
    }
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag"))
        BotAI::UseTagWalkAbility(bot, x, y, z);
    bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->isMoving();
    if (Rules::WalksToTag(pointing, run.Chain.TagSinceMs == now) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag"))
        motion->MovePoint(0, x, y, z, true);
}

// ---- the gather's end and the members' walk ---------------------------------------------------------------------------

void BotPullChainOrders::End(Player* bot, Run& run, uint32 now, char const* reason)
{
    run.Chain.ChainFighting = Rules::FightsAfter(PhaseOf(run), bot->IsAlive());
    run.Chain.ChainGathering = false;
    if (Rules::GathersAgain(run.Pack.empty(), run.Chain.ContactMs != 0))
        run.Chain.ChainsDone.erase(run.Chain.GuideChain);
    Group* const group = bot->GetGroup();

    // The pack is what the party fights now: the chain creatures that never joined leave it (a later pull takes them)
    // and every creature fighting a member joins it.
    std::vector<ObjectGuid> kept;
    uint32 dropped = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (creature && Rules::LeavesPack(creature->IsAlive(), BotWakeGate::FightsParty(creature, group)))
        {
            run.PackAlive.erase(guid);
            run.Pull.PackHealth.erase(guid);
            ++dropped;
            continue;
        }
        kept.push_back(guid);
    }
    // What a gather leaves standing is no part of a chain that is done: the next commit on it gathers the rest as one, at the chain's stand.
    bool const resumes = Rules::Resumes(dropped, run.Chain.ContactMs != 0, bot->IsAlive() && !run.Wipe && !run.Ending);
    if (resumes)
        run.Chain.ChainsDone.erase(run.Chain.GuideChain);
    uint32 joined = 0;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || !Rules::JoinsPack(creature->IsControlledByPlayer(), creature->IsAlive(),
                    std::find(kept.begin(), kept.end(), creature->GetGUID()) != kept.end()))
                    continue;
                kept.push_back(creature->GetGUID());
                run.PackAlive[creature->GetGUID()] = true;
                run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
                ++joined;
            }
        }
    run.Pack = std::move(kept);
    uint32 alive = 0;
    for (auto const& [guid, a] : run.PackAlive)
        alive += a ? 1 : 0;

    // The hold spot's give-up is judged from here, where the gathered pull first fights the whole party.
    run.Spot.HoldOpenedMs = 0;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", reason).UInt("chain", run.Chain.ChainId).UInt("pull_n", run.Pulls)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).UInt("pack", run.Pack.size())
        .UInt("alive", alive).UInt("dropped", dropped).UInt("joined", joined).UInt("skipped", run.Chain.ChainSkipped.size()).Bool("resumes", resumes)
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("stop_yd", bot->GetExactDist2d(run.Chain.ChainStopX, run.Chain.ChainStopY))
        .Real("wait_yd", run.Chain.ChainTrail.empty() ? -1.0f : bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail", uint32(run.Chain.ChainTrail.size()))
        .UInt("wait_idx", run.Chain.ChainWaitIdx).Emit();
    run.Chain.ChainTarget = ObjectGuid::Empty;
    run.Chain.ChainSkipped.clear();
    run.Chain.ChainOrder.clear();
    run.Chain.ChainTrail.clear();
    run.Chain.ChainWaitIdx = 0;
    run.Chain.ChainWaitMs = 0;
    run.Chain.MemberWait.clear();
    run.Chain.StandKind = BotPullChain::StandKind::None;
    run.Chain.StandMoved = false;
    run.Chain.CarryPlace = false;
    run.Chain.Tags.clear();
    run.Chain.Tagger = ObjectGuid::Empty;
    run.Chain.TagTarget = ObjectGuid::Empty;
    run.Chain.TagSinceMs = 0;
    run.Chain.TagRedirected = false;
    run.Chain.TagsHandback.clear();
}

bool BotPullChainOrders::WaitsForDraw(Player const* bot)
{
    if (!OnDungeonMap(bot) || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    BotRunRef const entry = RunHere(bot);
    return entry && !entry->Pull.WalkCollapseMs && entry->Pull.Jail.Wait == BotPullJail::Wait::None
        && Rules::OwnsMember(PhaseOf(*entry), entry->Tank == bot->GetGUID(), entry->Pack.empty(),
            ClockOf(*entry, getMSTime()), entry->Pull.WalkRegroup);
}

Player* BotPullChainOrders::ImprisonedPuller(Player const* bot, Run const& run)
{
    Player* const tank = run.Tank == bot->GetGUID() ? nullptr : ObjectAccessor::GetPlayer(*bot, run.Tank);
    return tank && tank->IsAlive() && BotPullApproachOrders::Imprisoned(tank) ? tank : nullptr;
}

Player* BotPullChainOrders::HeldMember(Player const* bot, Run const& run)
{
    if (run.Pull.Jail.Wait != BotPullJail::Wait::Member || run.Pull.Jail.Member == bot->GetGUID() || run.Tank == bot->GetGUID())
        return nullptr;
    Player* const member = ObjectAccessor::GetPlayer(*bot, run.Pull.Jail.Member);
    return member && member->IsAlive() && BotPullApproachOrders::Imprisoned(member) ? member : nullptr;
}

bool BotPullChainOrders::HoldsPuller(Player const* bot, Creature const* creature)
{
    BotRunRef const entry = RunHere(bot);
    TempSummon const* const summon = creature->ToTempSummon();
    Player const* const tank = entry && summon ? ImprisonedPuller(bot, *entry) : nullptr;
    return tank && summon->GetSummonerGUID() == tank->GetGUID();
}

bool BotPullChainOrders::HoldsMember(Player const* bot, Creature const* creature)
{
    TempSummon const* const summon = creature->ToTempSummon();
    Player const* const member = summon ? ObjectAccessor::GetPlayer(*bot, summon->GetSummonerGUID()) : nullptr;
    return member && member->IsAlive() && bot->GetGroup() && member->GetGroup() == bot->GetGroup() && BotPullApproachOrders::Imprisoned(member);
}

bool BotPullChainOrders::OwnsMovement(Player* bot)
{
    if (!OnDungeonMap(bot) || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    BotRunRef const entry = RunHere(bot);
    if (!entry)
        return false;
    Run& run = *entry;
    if (BotAfterTankOrders::StepToCorpse(*entry.Controller(), bot, run) || BotAfterTankOrders::Step(*entry.Controller(), bot, run))
        return true;
    uint32 const now = getMSTime();
    bool const spent = Rules::CollapseSpent(run.Pull.WalkCollapseMs ? getMSTimeDiff(run.Pull.WalkCollapseMs, now) : 0, !run.Pull.WalkCarryBoss.IsEmpty());
    if (spent || !Rules::OwnsMember(PhaseOf(run), run.Tank == bot->GetGUID(), run.Pack.empty(), ClockOf(run, now),
        run.Pull.WalkRegroup || run.Pull.WalkCollapseMs))
    {
        if (Position place; !ImprisonedPuller(bot, run) && BotBossFloorOrders::Holds(bot, run, place))
        {
            WalkToWait(bot, run, place);
            return true;
        }
        if (!HeldToPuller(bot, run))
            return false;
        WalkToWait(bot, run, run.Chain.MemberWait[bot->GetGUID()].PullerStep);
        return true;
    }

    if (StaysWithLeftover(bot, run))
        return false;
    BotInstanceController& controller = *entry.Controller();
    // A member with a spot in a shelter goes there and stays until the hazard has passed: the gather waits for it, not it for the gather.
    if (BotShelterOrders::HoldsMember(bot))
        return true;
    // The tagger of a `Party` stand tags its packs first, then walks to the stand with them at its heels.
    bool const tagger = run.Chain.Tagger == bot->GetGUID();
    if (tagger && TagStep(controller, bot, run))
        return true;
    // The party comes to the member the puller stands for, over ground it has walked: near enough to strike its prison or to heal it.
    if (Player* const member = HeldMember(bot, run))
    {
        bool const melee = BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee && !sBotRotationMgr->IsPartyHealer(bot);
        float const reachYd = sBotRotationMgr->IsPartyHealer(bot) ? BotHealerReach::KeepYd(sBotRotationMgr->HealRange(bot)) : melee ? bot->GetMeleeRange(member) : PRISON_REACH_YD;
        MotionMaster* const motion = bot->GetMotionMaster();
        bool const walks = bot->isMoving() && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        if (bot->GetExactDist2d(member) > reachYd || !bot->IsWithinLOSInMap(member))
        {
            bool const there = walks && !bot->movespline->Finalized()
                && member->GetExactDist2d(bot->movespline->FinalDestination().x, bot->movespline->FinalDestination().y) <= Rules::GROUND_ASIDE_YD;
            if (!there && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_to_held"))
                motion->MovePoint(0, member->GetPositionX(), member->GetPositionY(), member->GetPositionZ(), true);
        }
        else if (walks)
            Halt(bot, "chain_to_held");
        return true;
    }
    // A puller in a prison brings no pack to the stand: the members come to it, near enough to strike the prison or to heal.
    Position wait = MemberWaitOf(bot, run);
    Player const* const puller = ImprisonedPuller(bot, run);
    if (puller)
    {
        bool const melee = BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee;
        wait = !melee && bot->GetExactDist2d(puller) <= PRISON_REACH_YD && bot->IsWithinLOSInMap(puller) ? bot->GetPosition() : puller->GetPosition();
    }
    float const waitYd = bot->GetExactDist2d(wait);
    Order& order = Ask(controller, bot, run, ChainStep::Wait, now);
    order.Chain.X = wait.GetPositionX();
    order.Chain.Y = wait.GetPositionY();
    order.Chain.Z = wait.GetPositionZ();
    order.Chain.AtPoint = Rules::AtWait(waitYd);
    // One that strikes a prison on a member stays at it: melee beside it, a caster on the walk to where its casts at it land.
    if (Creature const* const prison = bot->GetVictim() && !puller && !sBotRotationMgr->IsPartyHealer(bot) ? bot->GetVictim()->ToCreature() : nullptr;
        prison && HoldsMember(bot, prison))
    {
        BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
        ObjectGuid source;
        if (BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee || (ai && ai->InterferenceBetween(prison, source)))
            return true;
    }
    // A melee member fighting a creature of the party's fight within the fight reach of the wait point: its combat
    // posture places it (UpdateChainGatherAssist).
    if (Unit* const victim = bot->GetVictim(); victim && !HealerKeepsUpWithDraw(bot) && BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee
        && (puller ? victim->ToCreature() && HoldsPuller(bot, victim->ToCreature()) && bot->IsWithinMeleeRange(victim) : FightReach(bot, victim)))
        return true;
    WalkToWait(bot, run, wait);
    return true;
}

void BotPullChainOrders::WalkToWait(Player* bot, Run const& run, Position const& wait)
{
    if (BotShelterOrders::HoldsMember(bot))
        return;
    MotionMaster* const motion = bot->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    // A creature is on it: straight to the puller, a leg at a time. Or it stays near a caster left behind.
    if (auto const own = run.Chain.MemberWait.find(bot->GetGUID()); own != run.Chain.MemberWait.end() && (own->second.ToPuller || (!own->second.Caster.IsEmpty() && Rules::Draws(PhaseOf(run)))))
    {
        if (!own->second.ToPuller && bot->GetExactDist2d(wait) <= Rules::FOLLOW_AT_YD)
        {
            if (bot->isMoving() && active == POINT_MOTION_TYPE)
                Halt(bot, "chain_to_caster");
            return;
        }
        if ((active != POINT_MOTION_TYPE || !bot->isMoving()) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_to_puller"))
            motion->MovePoint(0, wait.GetPositionX(), wait.GetPositionY(), wait.GetPositionZ(), true);
        return;
    }
    switch (Rules::WaitMoveOf(bot->GetExactDist2d(wait), active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE,
        FollowedTrail(bot->GetGUID(), run) != nullptr))
    {
        case Rules::WaitMove::Walk:
        {
            // A cooldown the party was promised, and the heals of a member that goes down, come before the next step.
            Player* goesTo = nullptr;
            if (BotAI* const self = dynamic_cast<BotAI*>(bot->GetAI()); self && bot->IsInCombat() && (self->StandsForGroupCooldown()
                || self->StandsToHealOnTheWay(ObjectAccessor::GetPlayer(*bot, run.Tank), &goesTo)))
            {
                if (goesTo)
                {
                    bool const going = active == POINT_MOTION_TYPE && bot->isMoving() && !bot->movespline->Finalized()
                        && goesTo->GetExactDist2d(bot->movespline->FinalDestination().x, bot->movespline->FinalDestination().y) <= Rules::GROUND_ASIDE_YD;
                    float x = goesTo->GetPositionX(), y = goesTo->GetPositionY(), z = goesTo->GetPositionZ();
                    if (!going && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_heal_go"))
                    {
                        self->EndOffGround(x, y, z, Rules::GROUND_ASIDE_YD);
                        if (self->WalkPastGround(x, y, z, "chain_heal_go", Rules::GroundHoldMs(false, false, bot->GetHealthPct())) != BotGroundWalk::GroundLeg::Hold)
                            motion->MovePoint(0, x, y, z, true);
                        else if (bot->isMoving())
                            bot->StopMoving();
                    }
                    break;
                }
                if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_heal"))
                {
                    motion->MoveIdle();
                    bot->StopMoving();
                }
                break;
            }
            bool const follows = FollowedTrail(bot->GetGUID(), run) != nullptr;
            auto const way = run.Chain.MemberWait.find(bot->GetGUID());
            bool const ahead = !follows && way != run.Chain.MemberWait.end() && way->second.Ahead && way->second.At == BotPullChain::State::MemberAt::Stand;
            BotPullChain::State::MemberWay const* const aheadWay = ahead && run.Chain.StandKind == BotPullChain::StandKind::Tank ? &way->second : nullptr;
            // One that is late at the stand of a puller that already stands spends its speed as one behind the puller does.
            bool const late = !follows && !aheadWay && run.Chain.StandAtMs && way != run.Chain.MemberWait.end() && way->second.At == BotPullChain::State::MemberAt::Stand;
            if ((follows || aheadWay || late) && bot->GetExactDist2d(wait) >= Rules::FollowSpeedYd(sBotRotationMgr->IsPartyHealer(bot)) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait"))
            {
                Position const& to = aheadWay ? aheadWay->AheadStep : wait;
                BotAI::UseFollowWalkAbility(bot, to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), aheadWay != nullptr);
            }
            // The member walks up the tank's trail, a step at a time from the trail point nearest it, so its walk stays on
            // ground the tank has cleared. A wait point off the trail (a `Party` stand's spot) is walked to from the trail's end.
            // On the way to the stand ahead of the shared wait point it leaves the trail at the trail's point nearest the stand.
            std::vector<Position> const& trail = run.Chain.ChainTrail;
            uint32 last = trail.empty() ? 0 : std::min(run.Chain.ChainWaitIdx, uint32(trail.size()) - 1);
            for (uint32 i = last + 1; i < trail.size(); ++i)
                if (wait.GetExactDist2d(trail[i]) < wait.GetExactDist2d(trail[last]))
                    last = i;
            auto const own = run.Chain.MemberWait.find(bot->GetGUID());
            if (own != run.Chain.MemberWait.end() && own->second.At == BotPullChain::State::MemberAt::Stand && !trail.empty())
                last = Rules::TrailTo(uint32(trail.size()), last, Rules::TrailFrom(uint32(trail.size()) - 1, [&](uint32 i) { return bot->GetExactDist(trail[i]); }));
            uint32 const next = Rules::NextTrailPoint(uint32(trail.size()), last, bot->GetExactDist2d(wait),
                trail.empty() ? 0.0f : wait.GetExactDist2d(trail[last]), [&](uint32 i) { return bot->GetExactDist(trail[i]); });
            // Its own way to the stand where that passes no undrawn creature.
            bool const ownWay = aheadWay || (own != run.Chain.MemberWait.end() && own->second.OwnYd >= 0.0f && Rules::AtStandSpot(wait.GetExactDist2d(MemberStandOf(run))));
            // Where neither it nor the trail leads there, the member goes on along the trail, behind the puller.
            uint32 const newest = uint32(trail.size());
            bool const noWay = !ownWay && next >= newest && newest && !run.Pull.WalkRegroup && own != run.Chain.MemberWait.end()
                && Rules::AtStandSpot(wait.GetExactDist2d(MemberStandOf(run))) && !Rules::HasWay(own->second.OwnYd, false, bot->GetExactDist2d(wait));
            uint32 const along = noWay ? std::min(newest - 1, Rules::NextTrailPoint(newest, newest - 1, 0.0f, 0.0f,
                [&](uint32 i) { return bot->GetExactDist(trail[i]); })) : next;
            BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
            uint32 const dry = !ownWay && along < last && ai && bot->IsInCombat()
                ? Rules::DryTrailPoint(along, last, [&](uint32 i) { return ai->InLastingGround(trail[i].GetPositionX(), trail[i].GetPositionY()); }) : along;
            bool const shortWay = follows && own != run.Chain.MemberWait.end() && own->second.ShortYd >= 0.0f
                && !(ai && Rules::LeavesShortWay(bot->IsInCombat(), ai->InLastingGround(own->second.ShortStep.GetPositionX(), own->second.ShortStep.GetPositionY()),
                    !ownWay && dry < newest && !ai->InLastingGround(trail[dry].GetPositionX(), trail[dry].GetPositionY())));
            Position const* to = shortWay ? &own->second.ShortStep : aheadWay ? &aheadWay->AheadStep : ownWay ? &own->second.Step : dry < newest ? &trail[dry] : &wait;
            if (own != run.Chain.MemberWait.end() && ai && !aheadWay && Rules::StraightToStand(own->second.At == BotPullChain::State::MemberAt::Stand, bot->IsInCombat(),
                ai->InLastingGround(to->GetPositionX(), to->GetPositionY()), ai->InLastingGround(wait.GetPositionX(), wait.GetPositionY())))
                to = &wait;
            Position const& step = *to;
            bool const walking = active == POINT_MOTION_TYPE && bot->isMoving();
            float const leftYd = walking && !bot->movespline->Finalized()
                ? bot->GetExactDist2d(bot->movespline->FinalDestination().x, bot->movespline->FinalDestination().y) : 0.0f;
            bool const leadsOff = walking && !bot->movespline->Finalized() && Rules::LeadsOff(
                step.GetExactDist2d(bot->movespline->FinalDestination().x, bot->movespline->FinalDestination().y),
                wait.GetExactDist2d(bot->movespline->FinalDestination().x, bot->movespline->FinalDestination().y), bot->GetExactDist2d(wait));
            if ((leadsOff || Rules::BeginsStep(walking, leftYd, bot->GetExactDist2d(step))) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait"))
            {
                // The escape from a pool on the walked way would take the member back, and the walk would lead it in again.
                float x = step.GetPositionX(), y = step.GetPositionY(), z = step.GetPositionZ();
                if (ai && bot->IsInCombat())
                    ai->EndOffGround(x, y, z, Rules::GROUND_ASIDE_YD);
                if (!ai || !bot->IsInCombat() || ai->WalkPastGround(x, y, z, "chain_wait", Rules::GroundHoldMs(HealerKeepsUpWithDraw(bot),
                    follows || ahead, bot->GetHealthPct())) != BotGroundWalk::GroundLeg::Hold)
                    motion->MovePoint(0, x, y, z, true);
                else if (bot->isMoving())
                    bot->StopMoving();
            }
            break;
        }
        case Rules::WaitMove::Settle:
            Halt(bot, "chain_wait_idle");
            break;
        case Rules::WaitMove::Stand:
            break;
    }
}

uint32 BotPullChainOrders::PullGatherPhase(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    Run const& r = *entry;
    if (r.MapId != bot->GetMapId() || !r.Pull.WalkGather || !r.Chain.ChainGathering)
        return 0;
    return r.Pull.WalkCollapseMs || r.Pull.Jail.Wait != BotPullJail::Wait::None ? 2 : 1;
}

namespace
{
    /// Whether the tank of \a bot's key draws a gather out of the company of \a bot. Not for the member that draws a part of the gather, nor
    /// with creatures of the pack before still to finish.
    bool BehindDraw(Player* bot)
    {
        /// A member this near its tank fights on the way with it.
        constexpr float WITH_TANK_YD = 15.0f;
        if (BotPullChainOrders::PullGatherPhase(bot) != 1 || sBotLfgMgr->IsPartyTank(bot))
            return false;
        BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
        if (!entry || !entry->PullRoute.KeyLevel || entry->Chain.Tagger == bot->GetGUID() || !entry->Pull.Leftover.empty())
            return false;
        Player const* const tank = ObjectAccessor::GetPlayer(*bot, entry->Tank);
        return tank && tank->IsAlive() && tank->IsInCombat() && tank->GetExactDist2d(bot) > WITH_TANK_YD;
    }
}

bool BotPullChainOrders::KeepsUpWithDraw(Player* bot)
{
    return !sBotRotationMgr->IsPartyHealer(bot) && BehindDraw(bot);
}

bool BotPullChainOrders::HealerKeepsUpWithDraw(Player* bot)
{
    return sBotRotationMgr->IsPartyHealer(bot) && BehindDraw(bot);
}

uint32 BotPullChainOrders::PullStandMs(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    Run const& r = *entry;
    // Where the guide marks the route's phases, the stand of the present gather answers.
    if (r.MapId == bot->GetMapId() && !r.Wipe && !r.Ending)
        if (BotRoutePhase::PartyState const* const phase = BotRoutePhase::Of(*entry.Controller(), r.Group); phase && phase->Gathers())
            return phase->Stands() ? std::max<uint32>(1, getMSTimeDiff(phase->StandMs, getMSTime())) : 0;
    // `StandAtMs` is set by a guide stand alone; the chain's `StandKind` ends with its gather, the fight at the stand goes on.
    if (r.MapId != bot->GetMapId() || !BotPullChainRules::Stacks({ r.Chain.ChainGathering, r.Chain.ChainFighting, r.Wipe, r.Ending }, r.Chain.StandAtMs))
        return 0;
    return std::max<uint32>(1, getMSTimeDiff(r.Chain.StandAtMs, getMSTime()));
}

void BotPullChainOrders::LoadPullChains(bool reload)
{
    std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>> freshOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PULL_CHAINS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const chain = fields[1].GetUInt32();
            uint64 const spawn = fields[2].GetUInt64();
            uint32 const route = fields[3].GetUInt32();
            if (!chain || !spawn || !freshOf[{ mapId, route }].emplace(spawn, chain).second)
                continue;
            fresh[mapId][chain].push_back(spawn);
            ++rows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(g_chainTablesLock);
        g_pullChainOf.swap(freshOf);
        g_pullChains.swap(fresh);
    }
    BotEvent("Debug", "startup", "pull_chains").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
    LoadChainStands(reload);
}

void BotPullChainOrders::LoadChainStands(bool reload)
{
    std::map<uint32, std::map<uint32, ChainStand>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_CHAIN_STANDS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const chain = fields[1].GetUInt32();
            uint8 const kind = fields[2].GetUInt8();
            if (!chain || (kind != uint8(ChainStandKind::Party) && kind != uint8(ChainStandKind::Tank)))
                continue;
            ChainStand stand;
            stand.Kind = ChainStandKind(kind);
            stand.Pos.Relocate(fields[3].GetFloat(), fields[4].GetFloat(), fields[5].GetFloat());
            for (std::string_view token : Trinity::Tokenize(fields[6].GetStringView(), ',', false))
                if (Optional<uint64> const spawn = Trinity::StringTo<uint64>(token); spawn && *spawn)
                    stand.Tags.push_back(*spawn);
            fresh[mapId][chain] = std::move(stand);
            ++rows;
        } while (result->NextRow());
    }
    {
        std::lock_guard<std::recursive_mutex> tablesLock(g_chainTablesLock);
        g_chainStands.swap(fresh);
    }
    BotEvent("Debug", "startup", "chain_stands").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
}

BotPullChainOrders::ChainStand BotPullChainOrders::ChainStandOf(uint32 mapId, uint32 chain)
{
    std::lock_guard<std::recursive_mutex> tablesLock(g_chainTablesLock);
    if (auto const of = g_chainStands.find(mapId); of != g_chainStands.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return ChainStand();
}

std::vector<uint64> BotPullChainOrders::PullChainSpawns(uint32 mapId, uint32 chain)
{
    std::lock_guard<std::recursive_mutex> tablesLock(g_chainTablesLock);
    if (auto const of = g_pullChains.find(mapId); of != g_pullChains.end())
        if (auto const it = of->second.find(chain); it != of->second.end())
            return it->second;
    return {};
}

uint32 BotPullChainOrders::PullChainOf(uint32 mapId, uint32 route, uint64 spawnId)
{
    std::lock_guard<std::recursive_mutex> tablesLock(g_chainTablesLock);
    if (auto const of = g_pullChainOf.find({ mapId, route }); of != g_pullChainOf.end())
        if (auto const it = of->second.find(spawnId); it != of->second.end())
            return it->second;
    return 0;
}

std::unique_lock<std::recursive_mutex> BotPullChainOrders::LockChainTables()
{
    return std::unique_lock<std::recursive_mutex>(g_chainTablesLock);
}

std::map<uint64, uint32> const* BotPullChainOrders::ChainsOnRoute(uint32 mapId, uint32 route)
{
    auto const of = g_pullChainOf.find({ mapId, route });
    return of == g_pullChainOf.end() ? nullptr : &of->second;
}
