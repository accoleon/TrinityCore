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

#include "BotTankOrders.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotPaceOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotShelterOrders.h"
#include "BotSteer.h"
#include "BotWakeGate.h"
#include "BotWayRules.h"
#include "TemporarySummon.h"

namespace
{
    using Run = BotDungeonRun;

    /// The first ring round the head on which `PickHoldSpot` looks for a spot off the patrols' walks.
    constexpr float HOLD_BESIDE_MIN_YD = 5.0f;
    /// How close the party has to be to the puller before it opens on the next
    /// pack: the pull waits for the party rather than leaving it behind (the
    /// same shape as the quest layer's `Bot.Assist.Leash`, but this one holds the
    /// puller *before* the fight instead of dropping a target after it).
    /// 12 yd, every member in line of sight of the tank (`BotPrepOrders::PartyGathered`). At 30 yd a Shadowfang Keep
    /// pull opened with the healer 34-38 yd from the tank once it walked in, and the tank died out of its reach.
    /// How long the tank holds against one unsafe target that does not come closer.
    constexpr uint32 BOT_DUNGEON_UNSAFE_HOLD_MS = 15000;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_WAIT_MS = 8000;
    constexpr float BOT_DUNGEON_HOLD_SPOT_AT_YD = 2.5f;
    constexpr float BOT_DUNGEON_HOLD_SPOT_REACH_YD = 6.0f;
    /// The spot wait holds only while the target comes to the spot: a target that has not come this many yards
    /// closer to it within `BOT_DUNGEON_HOLD_SPOT_COME_MS` (it fights a member where it stands, casts from range or
    /// is held by something else) ends the wait, and the tank goes to it.
    /// A target whose victim is another unit (a member it fights where it stands, the second tank) is not coming:
    /// the wait ends for it once `BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS` of the wait have passed (the opener's threat lands).
    constexpr float BOT_DUNGEON_HOLD_SPOT_COME_YD = 2.0f;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_COME_MS = 2000;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS = 1000;
    /// The sight pull (`TankSightPull`): a target whose melee points are all inside an encounter
    /// boss's aggro radius is taunted, then the party stands on a point out of its line of sight so it walks out of the
    /// radius to its victim. The yards the point's clear test adds for the party standing round it; the ring the points
    /// are searched on round the tank (nearest first) and how many get a navmesh path; the distance that counts as beyond
    /// a caster's spell range when the point still sees it (Shadow Bolt 12739 reaches 40 yd); how long the tank waits for
    /// its taunt to turn the target before the party moves anyway; the pull's whole bound (the target walks 7 yd/s, the
    /// party's walk to the point is under 10 s: a target that has not left the radius by then is not coming and the
    /// melee gate's behaviour resumes); how long a member follows the point after the tank last asked for it; and how
    /// often the start test (12 melee points) runs per run.
    constexpr float BOT_DUNGEON_SIGHT_SPREAD_YD = 3.0f;
    constexpr float BOT_DUNGEON_SIGHT_RING_MIN_YD = 6.0f;
    constexpr float BOT_DUNGEON_SIGHT_RING_MAX_YD = 45.0f;
    constexpr float BOT_DUNGEON_SIGHT_RANGE_YD = 40.0f;
    constexpr float BOT_DUNGEON_SIGHT_STEP_YD = 1.5f;
    constexpr uint32 BOT_DUNGEON_SIGHT_TAUNT_WAIT_MS = 4000;
    constexpr float BOT_DUNGEON_SIGHT_TAUNT_YD = 30.0f;
    constexpr uint32 BOT_DUNGEON_SIGHT_PULL_MS = 30000;
    constexpr uint32 BOT_DUNGEON_SIGHT_SEEN_MS = 1500;
    constexpr uint32 BOT_DUNGEON_SIGHT_TEST_MS = 1000;
    /// Where \a caster, standing where it is and walking its own navmesh path toward a victim standing at
    /// (x, y, z) with eye height \a eye, first has the victim in its spell's reach: within `BOT_DUNGEON_SIGHT_RANGE_YD` and
    /// in line of sight (the core's cast test from the caster's eye, M2s ignored, or the bots' two-way eye test,
    /// `BotSteer::EyesMeetAt`). The walk is sampled every `BOT_DUNGEON_SIGHT_STEP_YD`; \a stop is its own spot
    /// when it already reaches the victim, the path's end when nothing on the way does. False: no path.
    bool CasterStop(Map* map, PhaseShift const& phase, Creature* caster, float x, float y, float z, float eye, G3D::Vector3& stop,
        float& walked)
    {
        float const casterEye = caster->GetCollisionHeight();
        auto const reaches = [&](float px, float py, float pz)
        {
            if (std::hypot(px - x, py - y) > BOT_DUNGEON_SIGHT_RANGE_YD)
                return false;
            return map->isInLineOfSight(phase, px, py, pz + casterEye, x, y, z + eye, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
                || BotSteer::EyesMeetAt(map, phase, x, y, BotSteer::EyeZ(map, phase, x, y, z, eye), px, py,
                    BotSteer::EyeZ(map, phase, px, py, pz, casterEye));
        };
        walked = 0.0f;
        stop = G3D::Vector3(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
        if (reaches(stop.x, stop.y, stop.z))
            return true;
        PathGenerator path(caster);
        if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            float const leg = (to - from).length();
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil(leg / BOT_DUNGEON_SIGHT_STEP_YD)));
            for (uint32 step = 1; step <= steps; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                walked += leg / float(steps);
                if (reaches(p.x, p.y, p.z))
                {
                    stop = p;
                    return true;
                }
            }
        }
        if (!points.empty())
            stop = points.back();
        return true;
    }

    bool SightInTeleportTrigger(Player* bot, float x, float y, float z)
    {
        std::vector<AreaTriggerEntry const*> found;
        sBotMgr->FindAreaTriggersAt(bot, bot->GetMapId(), x, y, z, found);
        for (AreaTriggerEntry const* at : found)
            if (sObjectMgr->GetAreaTrigger(at->ID))
                return true;
        return false;
    }

    bool TankHoldsSpotLocked(BotInstanceController& controller, Player* tank, Run& run, Unit* target, bool* gateChase);
    bool MeleePointsRefused(Player* tank, Run const& run, Unit* target, Creature*& outBoss, Creature*& outBlocker);
    bool PickSightPoint(Player* tank, Run const& run, Unit* target, float& outX, float& outY, float& outZ,
        uint32& tested, uint32& candidateCount, uint32& seen, float& outWalk, G3D::Vector3& outStop, float stopSpreadYd);
    bool TankSightPull(Player* tank, Run& run, Unit* target, bool inReach);
}

void BotTankOrders::PickHoldSpot(Player* bot, Run& run, Creature* head)
{
    run.Spot.HoldSpotSet = false;
    run.Spot.HoldOpenedMs = 0;
    run.Spot.HoldReturnLogged = false;
    run.Spot.HoldComeTarget = ObjectGuid::Empty;
    run.Spot.HoldComeSinceMs = 0;
    run.Spot.HoldComeBestYd = 0.0f;
    run.Spot.HoldNotComingTarget = ObjectGuid::Empty;
    run.Spot.HoldTarget = ObjectGuid::Empty;
    run.Spot.HoldTargetSinceMs = 0;
    run.Spot.HoldReleasedTarget = ObjectGuid::Empty;
    run.Spot.HoldBossKeptTarget = ObjectGuid::Empty;
    run.Spot.HoldGateTarget = ObjectGuid::Empty;
    run.Spot.SightTarget = ObjectGuid::Empty;
    run.Spot.SightPhase = 0;
    run.Spot.SightTestMs = 0;
    run.Spot.SightDone.clear();
    run.Spot.SightMemberSpot.clear();

    // The candidates: where the tank stands now (the point the party gathered on), then its own trail back,
    // newest first, up to `BOT_DUNGEON_HOLD_SPOT_BACK_YD` from here. Every one of them is a point the tank walked.
    std::vector<std::array<float, 3>> candidates;
    candidates.push_back({ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() });
    for (auto it = run.Trail.rbegin(); it != run.Trail.rend(); ++it)
    {
        if (bot->GetExactDist((*it)[0], (*it)[1], (*it)[2]) > BOT_DUNGEON_HOLD_SPOT_BACK_YD)
            break;
        candidates.push_back(*it);
    }
    std::vector<std::array<float, 3>> const walked = candidates;

    // The head's own point is the last candidate: when every point the tank walked lies across a patrol's path from the
    // pack, the fight is held where the pack stands.
    size_t headIndex = candidates.size();
    bool atPack = false;
    if (head)
    {
        std::array<float, 3> const at{ head->GetPositionX(), head->GetPositionY(), head->GetPositionZ() };
        // The guide's tank stand: the pack's own point, else a free one beside it; no place the pack would be walked back to.
        atPack = BotPullApproachOrders::StandsAtPack(bot, run, head);
        if (atPack)
        {
            candidates.clear();
            headIndex = 0;
        }
        candidates.push_back(at);
    }

    // The pack is drawn from the head to the spot: a spot whose line from the head crosses a waypoint patrol's path
    // (within its aggro reach) opens the fight on the patrol's walk, or the patrol walks into the drawn pack there.
    std::vector<PatrolJoin> const patrols = BotPatrolOrders::DrawPatrols(bot, run, head);

    // In a keystone run the spot also keeps clear of the patrols that are no part of the pull for as long as the fight is
    // projected to last (`BotPatrolOrders::WatchOf`): not only of their aggro, but of the party's area damage reaching them.
    BotPatrolOrders::StandWatch watch;
    double killSec = -1.0;
    if (head && run.PullRoute.KeyLevel)
    {
        BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
        std::vector<Creature*> pack;
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive())
                pack.push_back(creature);
        if (entry && entry.Controller() && !pack.empty())
            BotGatherCapacity::FitsBeside(*entry.Controller(), bot, run, {}, pack, killSec);
        watch = BotPatrolOrders::WatchOf(bot, head->GetPosition(), [&run](Creature const* creature)
            {
                return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
            }, bot->GetExactDist2d(head) / std::max(1.0f, BotPaceOrders::FootSpeed(bot)), killSec);
    }
    std::vector<size_t> reachedIndex;   // the candidates clear but for a watched patrol, and the second it comes near each
    std::vector<float> reachedSec;
    Creature* watchedBy = nullptr;

    uint32 tried = 0;
    uint32 crossed = 0;
    Creature* crossedBy = nullptr;
    Creature* bestNearest = nullptr;
    float bestMargin = -std::numeric_limits<float>::max();
    size_t bestIndex = 0;
    bool found = false;
    auto const tests = [&](size_t i)
    {
        ++tried;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        // A patrol's path or a wanderer's area counts with the party's spread round the spot - the members
        // stand off the tank's point, and a patrol walking past aggroes on them.
        bool clear = BotWakeGate::ClearOfUnengaged(bot, run, candidates[i][0], candidates[i][1], candidates[i][2], nearest, margin,
            0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (clear)
            if (Creature* const patrol = BotPatrolOrders::DrawCrossedBy(bot, head, patrols, candidates[i]))
            {
                clear = false;
                ++crossed;
                crossedBy = patrol;
            }
        if (clear)
            if (float const sec = BotPatrolOrders::ReachedAt(bot, watch, candidates[i][0], candidates[i][1], candidates[i][2], &watchedBy); sec >= 0.0f)
            {
                clear = false;
                reachedIndex.push_back(i);
                reachedSec.push_back(sec);
            }
        if (clear)
        {
            bestIndex = i;
            bestNearest = nearest;
            bestMargin = margin;
            found = true;
            return;
        }
        // None clear: the one with the widest margin is the spot.
        if (margin > bestMargin)
        {
            bestMargin = margin;
            bestNearest = nearest;
            bestIndex = i;
        }
    };
    for (size_t i = 0; i < candidates.size() && !found; ++i)
        tests(i);

    // Every point walked and the head's own lie near a patrol's walk: the nearest free point round the head. None: the
    // candidate the patrol comes near last.
    bool besideHead = false;
    if (!found && head && (atPack || (!watch.Walkers.empty() && !reachedIndex.empty())))
    {
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        Position spot;
        if (BotPullApproachOrders::ClearStandSpot(bot, run, { head->GetPosition() }, spot, tested, blocker, blockerMargin, HOLD_BESIDE_MIN_YD, &watch,
            BOT_DUNGEON_HOLD_SPOT_BACK_YD) && !BotPatrolOrders::DrawCrossedBy(bot, head, patrols, { spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() }))
        {
            candidates.push_back({ spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() });
            bestIndex = candidates.size() - 1;
            bestNearest = nullptr;
            besideHead = true;
            found = true;
        }
        else if (!reachedIndex.empty())
            bestIndex = reachedIndex[BotPatrolRules::PickStand(reachedSec)];
        tried += tested;
    }

    // No place at the pack is out of reach of a creature that waits and is no part of the pull: the pack comes to a place the tank walked, as any other.
    if (BotPullApproach::HoldsOnWalked(found, atPack, !reachedIndex.empty()))
        for (std::array<float, 3> const& at : walked)
        {
            candidates.push_back(at);
            tests(candidates.size() - 1);
            if (found)
                break;
        }

    // Every point walked lies in reach of such a creature: the nearest clear one round the tank.
    if (!found && reachedIndex.empty())
        if (Position spot; BotPullApproachOrders::WaitPlaceMoves(bot, run, bot->GetPosition(), spot)
            && !BotPatrolOrders::DrawCrossedBy(bot, head, patrols, { spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() }))
        {
            candidates.push_back({ spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ() });
            bestIndex = candidates.size() - 1;
            bestNearest = nullptr;
            found = true;
        }

    run.Spot.HoldSpotSet = true;
    run.Spot.HoldX = candidates[bestIndex][0];
    run.Spot.HoldY = candidates[bestIndex][1];
    run.Spot.HoldZ = candidates[bestIndex][2];

    BotEvent row = RunRow("pull", "hold_spot", bot, run.Group, run.InstanceId);
    row.Str("result", found ? "clear" : "none_clear").UInt("pull_n", run.Pulls).Real("spot_x", run.Spot.HoldX)
        .Real("spot_y", run.Spot.HoldY).Real("spot_z", run.Spot.HoldZ).Real("back_yd", bot->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ))
        .UInt("candidates", uint32(candidates.size())).UInt("tried", tried)
        .Real("head_yd", head ? head->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ) : 0.0f)
        .UInt("patrols", uint32(patrols.size())).UInt("draw_crossed", crossed).Bool("at_head", head && !besideHead && bestIndex == headIndex)
        .Bool("beside_head", besideHead).UInt("watched", uint32(watch.Walkers.size())).UInt("patrol_reached", uint32(reachedIndex.size()))
        .Real("until_sec", watch.ToSec);
    if (watchedBy)
        row.UInt("watched_spawn", uint32(watchedBy->GetSpawnId())).Real("patrol_sec", *std::max_element(reachedSec.begin(), reachedSec.end()));
    if (crossedBy)
        row.UInt("crossed_spawn", uint32(crossedBy->GetSpawnId())).UInt("crossed_entry", crossedBy->GetEntry());
    if (bestNearest)
        row.UInt("nearest_entry", bestNearest->GetEntry()).Str("nearest_name", bestNearest->GetName())
            .UInt("nearest_spawn", uint32(bestNearest->GetSpawnId()))
            .Real("nearest_yd", bestNearest->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY))
            .Real("nearest_aggro_yd", bestNearest->GetAttackDistance(bot)).Real("margin_yd", bestMargin);
    row.Emit();
}

bool BotTankOrders::TankMoveAllowed(Player* tank, float x, float y, float z, char const* what)
{
    if (!tank)
        return true;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return true;

    return BotWakeGate::MemberMoveAllowed(tank, x, y, z, what);
}

bool BotTankOrders::TankHoldsSpot(Player* tank, Unit* target, bool* gateChase)
{
    if (gateChase)
        *gateChase = false;
    if (!tank || !target)
        return false;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return false;

    return TankHoldsSpotLocked(*entry.Controller(), tank, *entry, target, gateChase);
}

namespace
{

bool TankHoldsSpotLocked(BotInstanceController& controller, Player* tank, Run& run, Unit* target, bool* gateChase)
{
    if (!tank->IsAlive() || run.Wipe || run.Ending || BotCrossOrders::IsCrossing(tank))
        return false;
    // The chained pull's gather moves the tank (the pull-walk orders, `BotPullApproachOrders`).
    if (BotPullChainOrders::MovesTank(run))
        return true;
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED) || tank->GetVehicle())
        return false;

    // While the party shelters from an instance hazard the tank fights from its shelter spot: the pack comes to it.
    // The spot is chosen clear of the ground areas, so it comes before the step out of them.
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        if (BotShelterOrders::TankSpot(tank, sx, sy, sz))
        {
            MotionMaster* const motion = tank->GetMotionMaster();
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (tank->GetExactDist2d(sx, sy) > 1.5f)
            {
                if (active != POINT_MOTION_TYPE || !tank->isMoving())
                    if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_spot"))
                        motion->MovePoint(0, sx, sy, sz, true);
                return true;
            }
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_spot_idle"))
                {
                    motion->MoveIdle();
                    tank->StopMoving();
                }
            }
            BotAI::FaceForAction(tank, target);
            return true;
        }
    }

    // A gathered pack stacked on the tank carpets its spot with ground areas (Thornclaw Gatherers' Rotten Ground): a step
    // out of one walks into the next, and the melee members round the pack stand in them. The tank steps the pack out of
    // the pile, as the reference Brewmaster moves its stack 10 yd at +13-18 s; the pack follows it and the melee follow
    // the pack.
    if (BotPullChainOrders::StepsOffGround(controller, tank, run))
        return true;

    uint32 const now = getMSTime();
    Group* const group = tank->GetGroup();

    // The fight is on once a member of the pack (or the target) has a party member as its victim: the opener has
    // landed and the pack is coming. Before that the opener walks in (`OpenOn`).
    auto const fightingParty = [group](Unit const* unit)
    {
        Unit const* const victim = unit ? unit->GetVictim() : nullptr;
        Player const* const player = victim ? victim->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && group && player->GetGroup() == group;
    };

    bool opened = fightingParty(target);
    if (!opened)
        for (ObjectGuid const& guid : run.Pack)
            if (Creature const* const member = ObjectAccessor::GetCreature(*tank, guid))
                if (member->IsAlive() && fightingParty(member))
                {
                    opened = true;
                    break;
                }

    bool const inReach = tank->IsWithinMeleeRange(target);

    // A target the tank cannot reach without walking into an un-engaged creature's aggro radius is not chased,
    // spot or no spot: the tank holds where it is (or at the spot) and the target comes to it or is killed from
    // range.
    bool safeTarget = true;
    Creature* unsafeBy = nullptr;
    float unsafeMargin = 0.0f;
    if (!inReach)
    {
        // The party fights where the tank holds the target - the melee members stand round it - so the
        // point and that spread (`BOT_DUNGEON_PARTY_SPREAD_YD` more) must be out of every un-engaged aggro radius.
        safeTarget = BotWakeGate::ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), unsafeBy,
            unsafeMargin, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (!safeTarget && opened && run.Spot.HoldGateTarget != target->GetGUID() && !(run.Spot.SightPhase && run.Spot.SightTarget == target->GetGUID()))
            BotWakeGate::MemberMoveAllowed(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase",
                BOT_DUNGEON_PARTY_SPREAD_YD);
    }

    // The fight opened with the tank away from its spot - it walked the opener in (no ranged pull) and
    // the pack first turned on the party there, with the party walked in behind it. A walk back now turns the
    // tank's back on the pack for the whole wait while the members it does not hold kill whoever they hit
    // (Shadowfang Keep's horse pack: the spot 35 yd back and a ramp away in the courtyard, 8 s walking to the ramp,
    // ~0 threat on the Shadow Chargers, a death or more a run). A spot farther than `BOT_DUNGEON_HOLD_SPOT_BACK_YD` -
    // farther than the picker itself looks back along the trail - is no spot behind this fight: when the tank's own
    // point is as clear of un-engaged aggro radii as a picked spot, the spot is given up for this pull, the tank
    // fights where the fight is, and the unsafe-target hold below still refuses a chase into an aggro radius. A
    // nearer spot keeps the return: the Shadowy Attendant pack under Baron Silverlaine opens 12-20 yd from its spot,
    // and the walk back was meant to draw the casters out of the Baron's radius to the tank (a spot dropped at 15 yd leaves the tank
    // off the Baron while the Attendants kill the casters, `kept_boss`); the melee gate below takes
    // the tank to them through the melee gate once the spot's wait is over.
    if (run.Spot.HoldSpotSet && !run.Pack.empty() && opened && !run.Spot.HoldOpenedMs)
    {
        run.Spot.HoldOpenedMs = now ? now : 1;
        float const fromSpot = tank->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ);
        if (fromSpot > BOT_DUNGEON_HOLD_SPOT_BACK_YD)
        {
            Creature* hereNearest = nullptr;
            float hereMargin = 0.0f;
            bool const hereClear = BotWakeGate::ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(),
                tank->GetPositionZ(), hereNearest, hereMargin, 0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
            BotEvent row = RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId);
            row.Str("result", hereClear ? "dropped" : "kept_far").UInt("pull_n", run.Pulls)
                .Real("spot_x", run.Spot.HoldX).Real("spot_y", run.Spot.HoldY).Real("spot_yd", fromSpot)
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Bool("in_reach", inReach);
            if (hereNearest)
                row.UInt("nearest_entry", hereNearest->GetEntry()).Str("nearest_name", hereNearest->GetName())
                    .UInt("nearest_spawn", uint32(hereNearest->GetSpawnId()))
                    .Real("nearest_yd", hereNearest->GetExactDist2d(tank)).Real("margin_yd", hereMargin);
            row.Emit();
            if (hereClear)
                run.Spot.HoldSpotSet = false;
        }
    }

    // A target held because the radius over its point is an encounter boss's is never released,
    // and a caster pack never walks to the tank (Shadowfang Keep's Shadowy Attendants under Baron Silverlaine cast from
    // their spawn: a tank held on a spot 36 yd off has no threat on the Attendants, the
    // healing threat puts the casters on the healer). The test above is one point plus the party's spread; the
    // melee stand points round the target are tested the way a melee member's are (`BotAI::MeleeGateHolds`: the wanted
    // point, else the nearest allowed angle at melee reach, every chase spline's end, else a stand) - the three rogues
    // fought that pack at its spawn for 60 s without pulling the Baron. Past the spot's wait (the time any pack gets to
    // come to the spot) the tank's chase of such a target runs through that gate instead of the hold, and keeps it
    // while the target stays its target in this pull.
    // A target whose melee points are all inside an un-engaged creature's aggro radius is pulled out of it by line
    // of sight (`TankSightPull`) before the melee gate stands the party out for it (a tank that stands off a Shadowy Attendant 10.5 yd from
    // Baron Silverlaine while it shoots the healer down).
    {
        bool const sightOn = run.Spot.SightPhase && run.Spot.SightTarget == target->GetGUID();
        bool const bossGate = opened && !safeTarget && unsafeBy && gateChase
            && !(run.Spot.HoldSpotSet && !run.Pack.empty() && run.Spot.HoldOpenedMs
                && getMSTimeDiff(run.Spot.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS
                && target->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY) > BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach());
        if ((sightOn || (opened && !inReach && (run.Spot.HoldGateTarget == target->GetGUID() || bossGate)))
            && TankSightPull(tank, run, target, inReach))
            return true;
    }

    if (run.Spot.HoldGateTarget == target->GetGUID() && opened)
    {
        if (gateChase)
            *gateChase = true;
        return false;
    }
    if (!safeTarget && opened && unsafeBy && IsEncounterBoss(unsafeBy) && gateChase)
    {
        bool const spotWaiting = run.Spot.HoldSpotSet && !run.Pack.empty() && run.Spot.HoldOpenedMs
            && getMSTimeDiff(run.Spot.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS
            && target->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY) > BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach();
        if (!spotWaiting)
        {
            run.Spot.HoldGateTarget = target->GetGUID();
            if (run.Spot.HoldBossKeptTarget != target->GetGUID())
            {
                run.Spot.HoldBossKeptTarget = target->GetGUID();
                RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "kept_boss").Str("then", "melee_gate")
                    .UInt("pull_n", run.Pulls).Str("target", target->GetName()).UInt("entry", target->GetEntry())
                    .Str("target_guid", target->GetGUID().ToString()).Real("tank_yd", tank->GetExactDist2d(target))
                    .UInt("boss_entry", unsafeBy->GetEntry()).Str("boss", unsafeBy->GetName())
                    .Real("boss_yd", unsafeBy->GetExactDist2d(target)).Real("margin_yd", unsafeMargin)
                    .UInt("held_ms", run.Spot.HoldOpenedMs ? getMSTimeDiff(run.Spot.HoldOpenedMs, now) : 0).Emit();
            }
            *gateChase = true;
            return false;
        }
    }

    bool hold = false;
    if (run.Spot.HoldSpotSet && !run.Pack.empty() && opened)
    {
        float const targetSpotYd = target->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY);
        bool const targetAtSpot = targetSpotYd <= BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach();
        bool waiting = getMSTimeDiff(run.Spot.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS;
        // The wait is for a pack that walks to the spot. A target that does not come closer is fought where it
        // stands: standing on the spot then only keeps the tank out of melee, its threat on the ranged opener alone.
        if (waiting && !targetAtSpot)
        {
            Unit const* const targetVictim = target->GetVictim();
            char const* notComing = nullptr;
            if (run.Spot.HoldNotComingTarget == target->GetGUID())
                waiting = false;
            else if (targetVictim && targetVictim != tank && getMSTimeDiff(run.Spot.HoldOpenedMs, now) >= BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS)
                notComing = "on_other";
            else if (run.Spot.HoldComeTarget != target->GetGUID())
            {
                run.Spot.HoldComeTarget = target->GetGUID();
                run.Spot.HoldComeSinceMs = now ? now : 1;
                run.Spot.HoldComeBestYd = targetSpotYd;
            }
            else if (targetSpotYd < run.Spot.HoldComeBestYd - BOT_DUNGEON_HOLD_SPOT_COME_YD)
            {
                run.Spot.HoldComeBestYd = targetSpotYd;
                run.Spot.HoldComeSinceMs = now ? now : 1;
            }
            else if (getMSTimeDiff(run.Spot.HoldComeSinceMs, now) >= BOT_DUNGEON_HOLD_SPOT_COME_MS)
                notComing = "still";
            if (notComing)
            {
                run.Spot.HoldNotComingTarget = target->GetGUID();
                waiting = false;
                RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "not_coming").Str("why", notComing).UInt("pull_n", run.Pulls)
                    .Str("target", target->GetName()).UInt("entry", target->GetEntry())
                    .Real("spot_yd", targetSpotYd).Real("tank_yd", tank->GetExactDist2d(target))
                    .UInt("held_ms", getMSTimeDiff(run.Spot.HoldOpenedMs, now)).UInt("still_ms", run.Spot.HoldComeTarget == target->GetGUID() ? getMSTimeDiff(run.Spot.HoldComeSinceMs, now) : 0)
                    .Str("target_victim", targetVictim ? targetVictim->GetName() : "").Bool("target_moving", target->isMoving())
                    .Bool("target_clear", safeTarget).Emit();
            }
        }
        hold = !targetAtSpot && (waiting || !safeTarget);
    }
    else if (!safeTarget && opened)
        hold = true;

    // The unsafe-target hold is bounded: a target that stays inside an un-engaged creature's aggro radius and
    // does not come closer for `BOT_DUNGEON_UNSAFE_HOLD_MS` is let go (the tank then chases or fights it as
    // before), once per target, with a `hold_spot result=released` row.
    if (hold && !safeTarget)
    {
        float const tankYd = tank->GetExactDist2d(target);
        if (run.Spot.HoldReleasedTarget == target->GetGUID())
            hold = false;
        else
        {
            if (run.Spot.HoldTarget != target->GetGUID())
            {
                run.Spot.HoldTarget = target->GetGUID();
                run.Spot.HoldTargetSinceMs = now ? now : 1;
                run.Spot.HoldTargetBestYd = tankYd;
            }
            else if (tankYd < run.Spot.HoldTargetBestYd - 2.0f)
            {
                run.Spot.HoldTargetBestYd = tankYd;
                run.Spot.HoldTargetSinceMs = now ? now : 1;
            }
            // The release never walks the tank into an encounter boss's aggro radius (a release after 15 s on a Shadowy
            // Attendant 17 yd from Baron Silverlaine would chase into the Baron). The hold is kept; the party fights the target where it stands.
            Creature* bossNear = nullptr;
            if (hold && getMSTimeDiff(run.Spot.HoldTargetSinceMs, now) >= BOT_DUNGEON_UNSAFE_HOLD_MS)
            {
                float bossMargin = 0.0f;
                if (!BotWakeGate::ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bossNear,
                        bossMargin, BOT_DUNGEON_PARTY_SPREAD_YD) && bossNear && !IsEncounterBoss(bossNear))
                    bossNear = nullptr;
                if (bossNear && run.Spot.HoldBossKeptTarget != target->GetGUID())
                {
                    run.Spot.HoldBossKeptTarget = target->GetGUID();
                    RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "kept_boss").UInt("pull_n", run.Pulls)
                        .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("tank_yd", tankYd)
                        .UInt("boss_entry", bossNear->GetEntry()).Str("boss", bossNear->GetName())
                        .Real("boss_yd", bossNear->GetExactDist2d(target)).Real("margin_yd", bossMargin).Emit();
                }
            }
            if (hold && !bossNear && getMSTimeDiff(run.Spot.HoldTargetSinceMs, now) >= BOT_DUNGEON_UNSAFE_HOLD_MS)
            {
                run.Spot.HoldReleasedTarget = target->GetGUID();
                hold = false;
                Creature* nearest = nullptr;
                float margin = 0.0f;
                BotWakeGate::ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), nearest, margin,
                    BOT_DUNGEON_PARTY_SPREAD_YD);
                BotEvent row = RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId);
                row.Str("result", "released").UInt("pull_n", run.Pulls).Str("target", target->GetName())
                    .UInt("entry", target->GetEntry()).Real("tank_yd", tankYd)
                    .Real("spot_yd", run.Spot.HoldSpotSet ? target->GetExactDist2d(run.Spot.HoldX, run.Spot.HoldY) : -1.0f)
                    .UInt("held_ms", getMSTimeDiff(run.Spot.HoldTargetSinceMs, now));
                if (nearest)
                    row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
                        .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(target))
                        .Real("nearest_aggro_yd", nearest->GetAttackDistance(tank)).Real("margin_yd", margin);
                row.Emit();
            }
        }
    }

    if (!hold)
        return false;

    MotionMaster* const motion = tank->GetMotionMaster();
    float const toSpot = run.Spot.HoldSpotSet ? tank->GetExactDist(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ) : 0.0f;

    if (run.Spot.HoldSpotSet && toSpot > BOT_DUNGEON_HOLD_SPOT_AT_YD)
    {
        if (!run.Spot.HoldReturnLogged)
        {
            run.Spot.HoldReturnLogged = true;
            RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "returning").UInt("pull_n", run.Pulls)
                .Real("spot_x", run.Spot.HoldX).Real("spot_y", run.Spot.HoldY).Real("spot_yd", toSpot).Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Bool("target_clear", safeTarget).Emit();
        }

        bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
            && tank->isMoving();
        if (!pointing)
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold"))
            {
                Position next(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ);
                // In a keystone the pack is led back point by point clear of the creatures nobody pulled: the straight way may pass beside them.
                if (run.PullRoute.KeyLevel && run.PullRoute.Route)
                    if (auto const ways = BotPullApproachOrders::BackWays(tank, run, tank->GetPosition(), next); !ways.empty())
                        if (auto const point = std::ranges::find_if(ways.front(), [&](BotPatrolRules::TrackPoint const& at)
                            {
                                return at.Sec > 0.0f && tank->GetExactDist2d(at.X, at.Y) > BOT_DUNGEON_HOLD_SPOT_AT_YD;
                            }); point != ways.front().end())
                            next.Relocate(point->X, point->Y, point->Z);
                motion->MovePoint(0, next.GetPositionX(), next.GetPositionY(), next.GetPositionZ(), true);
            }
        return true;
    }

    // On the spot (or no spot and nothing safe to chase): stand, facing the target.
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_idle"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
    }
    BotAI::FaceForAction(tank, target);
    return true;
}

bool MeleePointsRefused(Player* tank, Run const& run, Unit* target, Creature*& outBoss, Creature*& outBlocker)
{
    outBoss = nullptr;
    outBlocker = nullptr;
    float blockerMargin = 0.0f;
    Map* const map = tank->GetMap();
    float const reach = std::max(0.5f, target->GetCombatReach() + tank->GetCombatReach() * 0.5f);
    bool tested = false;
    for (uint32 k = 0; k < 12; ++k)
    {
        float const a = target->GetOrientation() + float(k) * float(M_PI) / 6.0f;
        float const x = target->GetPositionX() + std::cos(a) * reach;
        float const y = target->GetPositionY() + std::sin(a) * reach;
        float const z = map->GetHeight(tank->GetPhaseShift(), x, y, target->GetPositionZ() + 4.0f, true, 10.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - target->GetPositionZ()) > 3.0f)
            continue;
        tested = true;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin))
            return false;
        if (nearest && IsEncounterBoss(nearest))
            outBoss = nearest;
        if (nearest && (!outBlocker || margin < blockerMargin))
        {
            outBlocker = nearest;
            blockerMargin = margin;
        }
    }
    return tested;
}

bool PickSightPoint(Player* tank, Run const& run, Unit* target, float& outX, float& outY, float& outZ,
    uint32& tested, uint32& candidateCount, uint32& seen, float& outWalk, G3D::Vector3& outStop, float stopSpreadYd)
{
    tested = 0;
    outWalk = 0.0f;
    Creature* const caster = target->ToCreature();
    if (!caster)
        return false;
    Map* const map = tank->GetMap();
    PhaseShift const& phase = tank->GetPhaseShift();
    float const eye = tank->GetCollisionHeight();

    // The candidates: ground points on rings round the tank, clear of every un-engaged aggro radius with the party's
    // spread, nearest first.
    struct Candidate { float X, Y, Z, Straight; };
    std::vector<Candidate> candidates;
    for (float r = BOT_DUNGEON_SIGHT_RING_MIN_YD; r <= BOT_DUNGEON_SIGHT_RING_MAX_YD; r += BOT_DUNGEON_SIGHT_RING_STEP_YD)
        for (uint32 i = 0; i < BOT_DUNGEON_SIGHT_BEARINGS; ++i)
        {
            float const a = float(i) * 2.0f * float(M_PI) / float(BOT_DUNGEON_SIGHT_BEARINGS);
            float const x = tank->GetPositionX() + std::cos(a) * r;
            float const y = tank->GetPositionY() + std::sin(a) * r;
            float const z = map->GetHeight(phase, x, y, tank->GetPositionZ() + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - tank->GetPositionZ()) > 6.0f)
                continue;
            Creature* nearest = nullptr;
            float margin = 0.0f;
            if (!BotWakeGate::ClearOfUnengaged(tank, run, x, y, z, nearest, margin, BOT_DUNGEON_SIGHT_SPREAD_YD))
                continue;
            candidates.push_back({ x, y, z, r });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Straight < b.Straight; });
    candidateCount = uint32(candidates.size());

    uint32 paths = 0;
    seen = 0;
    for (Candidate const& c : candidates)
    {
        if (tested >= BOT_DUNGEON_SIGHT_MAX_STOPS || paths >= BOT_DUNGEON_SIGHT_MAX_PATHS)
            break;
        // (c) where the caster, walking to a victim on the point, first reaches it with its spell is clear of every
        // un-engaged aggro radius: it leaves the boss's radius before it stops to cast. A point it reaches from where it
        // stands costs no path and is not counted against the bound.
        G3D::Vector3 stop;
        float casterWalk = 0.0f;
        bool const walks = CasterStop(map, phase, caster, c.X, c.Y, c.Z, eye, stop, casterWalk);
        if (walks && casterWalk <= 0.0f)
        {
            ++seen;
            continue;
        }
        ++tested;
        if (!walks)
            continue;
        Creature* stopNearest = nullptr;
        float stopMargin = 0.0f;
        if (!BotWakeGate::ClearOfUnengaged(tank, run, stop.x, stop.y, stop.z, stopNearest, stopMargin,
                std::max(BOT_DUNGEON_SIGHT_SPREAD_YD, stopSpreadYd)))
            continue;
        if (SightInTeleportTrigger(tank, c.X, c.Y, c.Z))
            continue;
        // (b) the tank reaches the point on the navmesh along clear points.
        ++paths;
        PathGenerator path(tank);
        if (!path.CalculatePath(c.X, c.Y, c.Z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            continue;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty())
            continue;
        G3D::Vector3 const end = points.back();
        if (std::hypot(end.x - c.X, end.y - c.Y) > 2.0f || std::fabs(end.z - c.Z) > 3.0f)
            continue;
        float const walk = path.GetPathLength();
        if (walk > c.Straight * 1.8f + 10.0f)
            continue;
        bool blocked = false;
        for (size_t i = 1; i < points.size() && !blocked; ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to - from).length() / 2.0f)));
            for (uint32 step = 1; step <= steps && !blocked; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                Creature* nearest = nullptr;
                float margin = 0.0f;
                blocked = !BotWakeGate::ClearOfUnengaged(tank, run, p.x, p.y, p.z, nearest, margin) || SightInTeleportTrigger(tank, p.x, p.y, p.z);
            }
        }
        if (blocked)
            continue;
        outX = end.x;
        outY = end.y;
        outZ = end.z;
        outWalk = walk;
        outStop = stop;
        return true;
    }
    return false;
}

bool TankSightPull(Player* tank, Run& run, Unit* target, bool inReach)
{
    uint32 const now = getMSTime();
    Creature* const creature = target->ToCreature();
    if (!creature || !creature->IsAlive())
        return false;
    // A kill-first creature (a summon such as Starvation Effigy) is killed where it stands: it never walks out to a sight point.
    if (BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry()))
        return false;
    ObjectGuid const guid = target->GetGUID();

    auto const row = [&](char const* result)
    {
        BotEvent ev = RunRow("pull", "sight_pull", tank, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("pull_n", run.Pulls).Str("target", creature->GetName()).UInt("entry", creature->GetEntry())
            .UInt("spawn_id", uint32(creature->GetSpawnId())).Str("target_guid", guid.ToString())
            .Real("target_x", creature->GetPositionX()).Real("target_y", creature->GetPositionY())
            .Real("tank_yd", tank->GetExactDist(creature));
        Unit* const victim = BotAI::ThreatVictimOf(creature);
        ev.Str("victim", victim ? victim->GetName() : std::string("none")).Bool("victim_is_tank", victim == tank);
        return ev;
    };
    auto const bossOf = [&](BotEvent& ev, Creature* boss)
    {
        if (boss)
            ev.UInt("boss_entry", boss->GetEntry()).Str("boss", boss->GetName()).Real("boss_yd", boss->GetExactDist2d(creature))
                .Real("boss_aggro_yd", boss->GetAttackDistance(tank));
    };

    if (run.Spot.SightPhase && run.Spot.SightTarget != guid)
    {
        // The tank's target is another one now: the pull on the old target ends (it died, or the tank turned to an enemy
        // the threat pick put first).
        Creature* const old = ObjectAccessor::GetCreature(*tank, run.Spot.SightTarget);
        RunRow("pull", "sight_pull", tank, run.Group, run.InstanceId).Str("result", "released")
            .Str("why", !old || !old->IsAlive() ? "target_dead" : "target_changed").UInt("pull_n", run.Pulls)
            .Str("target_guid", run.Spot.SightTarget.ToString()).UInt("entry", old ? old->GetEntry() : 0)
            .UInt("spawn_id", old ? uint32(old->GetSpawnId()) : 0).UInt("phase", run.Spot.SightPhase)
            .UInt("elapsed_ms", getMSTimeDiff(run.Spot.SightStartMs, now)).Str("new_target", creature->GetName()).Emit();
        run.Spot.SightDone.insert(run.Spot.SightTarget);
        run.Spot.SightPhase = 0;
        run.Spot.SightTarget = ObjectGuid::Empty;
        run.Spot.SightMemberSpot.clear();
    }
    if (!run.Spot.SightPhase)
    {
        if (inReach || run.Spot.SightDone.count(guid))
            return false;
        if (run.Spot.SightTestMs && getMSTimeDiff(run.Spot.SightTestMs, now) < BOT_DUNGEON_SIGHT_TEST_MS)
            return false;
        run.Spot.SightTestMs = now ? now : 1;
        // An encounter boss among the blockers of every melee point: the pull ends once the target's own point is clear and
        // the melee gate takes the party to it. Any other blocker has no melee gate after it: the pull starts and ends on the
        // test the tank's chase makes (the target's point with the party's spread), so it runs whenever that chase is
        // refused and ends where the chase is allowed.
        Creature* boss = nullptr;
        Creature* blocker = nullptr;
        float spreadYd = 0.0f;
        if (!MeleePointsRefused(tank, run, target, boss, blocker) || !boss)
        {
            boss = nullptr;
            float chaseMargin = 0.0f;
            if (BotWakeGate::ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), blocker,
                    chaseMargin, BOT_DUNGEON_PARTY_SPREAD_YD) || !blocker || IsEncounterBoss(blocker))
                return false;
            spreadYd = BOT_DUNGEON_PARTY_SPREAD_YD;
        }

        float x = 0.0f, y = 0.0f, z = 0.0f, walk = 0.0f;
        uint32 tested = 0, candidateCount = 0, seen = 0;
        G3D::Vector3 stop;
        bool const found = PickSightPoint(tank, run, target, x, y, z, tested, candidateCount, seen, walk, stop, spreadYd);
        BotEvent ev = row(found ? "started" : "released");
        bossOf(ev, boss);
        if (blocker)
            ev.UInt("nearest_entry", blocker->GetEntry()).Str("nearest_name", blocker->GetName())
                .UInt("nearest_spawn", uint32(blocker->GetSpawnId())).Real("nearest_yd", blocker->GetExactDist2d(creature));
        ev.UInt("tested", tested).UInt("candidates", candidateCount).UInt("seen", seen).Real("spread_yd", spreadYd);
        if (found)
        {
            ev.Real("x", x).Real("y", y).Real("z", z).Real("walk_yd", walk).Real("point_target_yd", creature->GetExactDist(x, y, z))
                .Real("stop_x", stop.x).Real("stop_y", stop.y).Real("stop_target_yd", creature->GetExactDist(stop.x, stop.y, stop.z));
            if (boss)
                ev.Real("stop_boss_yd", boss->GetExactDist2d(stop.x, stop.y));
        }
        else
            ev.Str("why", "no_point");
        ev.Emit();
        if (!found)
        {
            run.Spot.SightDone.insert(guid);
            return false;
        }
        run.Spot.SightTarget = guid;
        run.Spot.SightX = x;
        run.Spot.SightY = y;
        run.Spot.SightZ = z;
        run.Spot.SightStartMs = now ? now : 1;
        run.Spot.SightSpreadYd = spreadYd;
        run.Spot.SightPhaseMs = run.Spot.SightStartMs;
        run.Spot.SightMemberSpot.clear();
        run.Spot.SightPhase = BotAI::ThreatVictimOf(creature) == tank ? 2 : 1;
    }
    run.Spot.SightSeenMs = now ? now : 1;

    // The end: the target's own point (with the pull's spread) is out of every un-engaged aggro radius (the melee gate or
    // the chase then reaches it), or the bound is spent.
    Creature* nearest = nullptr;
    float margin = 0.0f;
    bool const clearNow = BotWakeGate::ClearOfUnengaged(tank, run, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
        nearest, margin, run.Spot.SightSpreadYd);
    bool const spent = getMSTimeDiff(run.Spot.SightStartMs, now) >= BOT_DUNGEON_SIGHT_PULL_MS;
    if (clearNow || spent)
    {
        BotEvent ev = row(clearNow ? "arrived" : "released");
        if (!clearNow)
            ev.Str("why", "timeout");
        if (nearest)
            ev.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
                .Real("nearest_yd", nearest->GetExactDist2d(creature)).Real("margin_yd", margin);
        ev.UInt("phase", run.Spot.SightPhase).UInt("elapsed_ms", getMSTimeDiff(run.Spot.SightStartMs, now))
            .Real("point_tank_yd", tank->GetExactDist(run.Spot.SightX, run.Spot.SightY, run.Spot.SightZ)).Emit();
        run.Spot.SightDone.insert(guid);
        run.Spot.SightPhase = 0;
        run.Spot.SightTarget = ObjectGuid::Empty;
        run.Spot.SightMemberSpot.clear();
        return false;
    }

    MotionMaster* const motion = tank->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (run.Spot.SightPhase == 1)
    {
        // The taunt (the rotation's `target_loose` taunt rule on its victim) turns the target on the tank; it stands
        // facing it until then.
        bool const turned = BotAI::ThreatVictimOf(creature) == tank;
        bool const tauntReach = tank->IsWithinDistInMap(creature, BOT_DUNGEON_SIGHT_TAUNT_YD) && tank->IsWithinLOSInMap(creature);
        if (!turned && tauntReach && getMSTimeDiff(run.Spot.SightPhaseMs, now) < BOT_DUNGEON_SIGHT_TAUNT_WAIT_MS)
        {
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_idle"))
                {
                    motion->MoveIdle();
                    tank->StopMoving();
                }
            }
            BotAI::FaceForAction(tank, creature);
            return true;
        }
        run.Spot.SightPhase = 2;
        run.Spot.SightPhaseMs = now ? now : 1;
        row("moving").Str("why", turned ? "turned" : (tauntReach ? "taunt_wait" : "taunt_reach")).UInt("waited_ms", getMSTimeDiff(run.Spot.SightStartMs, now))
            .Real("x", run.Spot.SightX).Real("y", run.Spot.SightY).Emit();
    }

    if (tank->GetExactDist(run.Spot.SightX, run.Spot.SightY, run.Spot.SightZ) > 1.0f)
    {
        bool const pointing = active == POINT_MOTION_TYPE && tank->isMoving();
        if (!pointing)
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_pull"))
                motion->MovePoint(0, run.Spot.SightX, run.Spot.SightY, run.Spot.SightZ, true);
    }
    else
    {
        if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_idle"))
            {
                motion->MoveIdle();
                tank->StopMoving();
            }
        }
        BotAI::FaceForAction(tank, creature);
    }
    return true;
}
}

bool BotTankOrders::SightPullSpot(Player* member, float& x, float& y, float& z)
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->MapId != member->GetMapId())
        return false;
    Run& run = *entry;
    if (run.Spot.SightPhase != 2 || run.Tank == member->GetGUID())
        return false;
    uint32 const now = getMSTime();
    Creature* const target = ObjectAccessor::GetCreature(*member, run.Spot.SightTarget);
    if (!target || !target->IsAlive())
    {
        RunRow("pull", "sight_pull", member, run.Group, run.InstanceId).Str("result", "released").Str("why", "target_dead")
            .UInt("pull_n", run.Pulls).Str("target_guid", run.Spot.SightTarget.ToString()).UInt("entry", target ? target->GetEntry() : 0)
            .UInt("spawn_id", target ? uint32(target->GetSpawnId()) : 0).UInt("phase", run.Spot.SightPhase)
            .UInt("elapsed_ms", getMSTimeDiff(run.Spot.SightStartMs, now)).Emit();
        run.Spot.SightDone.insert(run.Spot.SightTarget);
        run.Spot.SightPhase = 0;
        run.Spot.SightTarget = ObjectGuid::Empty;
        run.Spot.SightMemberSpot.clear();
        return false;
    }
    if (getMSTimeDiff(run.Spot.SightSeenMs, now) > BOT_DUNGEON_SIGHT_SEEN_MS)
        return false;

    auto const cached = run.Spot.SightMemberSpot.find(member->GetGUID());
    if (cached != run.Spot.SightMemberSpot.end())
    {
        x = cached->second[0];
        y = cached->second[1];
        z = cached->second[2];
        return true;
    }

    // The member's own point 2 yd off the point on its own bearing (its slot in the party), when that point is as hidden
    // and as clear as the point; else the point itself.
    x = run.Spot.SightX;
    y = run.Spot.SightY;
    z = run.Spot.SightZ;
    uint32 slot = 0;
    if (Group* const group = member->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            if (reference.GetSource() == member)
                break;
            ++slot;
        }
    Map* const map = member->GetMap();
    float const a = float(slot) * 2.0f * float(M_PI) / 5.0f;
    float const ox = run.Spot.SightX + std::cos(a) * 2.0f;
    float const oy = run.Spot.SightY + std::sin(a) * 2.0f;
    float const oz = map->GetHeight(member->GetPhaseShift(), ox, oy, run.Spot.SightZ + 4.0f, true, 10.0f);
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (std::isfinite(oz) && oz > INVALID_HEIGHT && std::fabs(oz - run.Spot.SightZ) <= 2.0f
        && !map->isInLineOfSight(member->GetPhaseShift(), target->GetPositionX(), target->GetPositionY(),
            target->GetPositionZ() + target->GetCollisionHeight(), ox, oy, oz + member->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS,
            VMAP::ModelIgnoreFlags::M2)
        && BotWakeGate::ClearOfUnengaged(member, run, ox, oy, oz, nearest, margin))
    {
        x = ox;
        y = oy;
        z = oz;
    }
    run.Spot.SightMemberSpot[member->GetGUID()] = { x, y, z };
    return true;
}
