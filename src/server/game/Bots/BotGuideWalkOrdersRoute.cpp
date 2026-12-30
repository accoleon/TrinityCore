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

#include "BotGuideWalkOrders.h"
#include "BotGuideWalkOrdersInternal.h"
#include "BotCrossOrders.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounterBoss.h"
#include "BotGroupEvent.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotPullerOrders.h"
#include "BotCarryOrders.h"
#include "BotDungeonPrepRules.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPrepOrders.h"
#include "BotRecoveryOrders.h"
#include "BotSteer.h"
#include "PathGenerator.h"

using namespace BotGuideWalkDetail;

namespace
{
    /// Whether \a creature is an encounter boss whose instance script still has
    /// it unfinished (`GetBossState != DONE`) - the cheap "encounter-directed"
    /// preference of the spawn-anchor fill. A creature that is not
    /// a dungeon boss, a map with no instance script (map 34 has none), or a boss
    /// whose AI is not mapped to an encounter answers false: the anchor is
    /// then just another creature, which is correct.
    bool IsUnfinishedEncounterBoss(InstanceScript* script, Creature* creature)
    {
        if (!script || !creature)
            return false;

        DungeonEncounterEntry const* const encounter = script->GetBossDungeonEncounter(creature);
        if (!encounter)
            return false;

        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetBossDungeonEncounter(id) == encounter)
                return script->GetBossState(id) != DONE;

        return false;
    }
}

bool BotGuideWalkOrders::RouteFallbackEnabled()
{
    return sBotConfig->Dungeon.Route.Enabled;
}

char const* BotGuideWalkOrders::RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row)
{
    Map* const map = bot ? bot->GetMap() : nullptr;
    InstanceMap* const instance = map && map->IsLFR() ? map->ToInstanceMap() : nullptr;
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    if (!script)
        return nullptr;
    if (row.Source == "entrance")
        return "wing_entrance";
    if (row.Label.empty())
        return nullptr;
    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(map->GetId()))
    {
        Optional<uint32> const boss = script->GetBossIdOfCreatureEntry(spawn.Entry);
        if (!boss)
            continue;
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(spawn.Entry);
        if (!info || info->Name != row.Label)
            continue;
        if (script->GetBossState(*boss) != DONE && !script->CheckRequiredBosses(*boss))
            return "not_in_wing";
        return nullptr;
    }
    return nullptr;
}

void BotGuideWalkOrders::RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how)
{
    // One row per route row the leader is done with - `consumed` (it already stood on it when the cursor
    // reached it) or `arrived` (its walk ended there) - with the leader's gap to it: d2 within the radius, dz its height
    // over the row's floor (NULL world_z: has_z false, judged in 2D).
    BotTravelMgr::TargetMeasure const m = BotTravelMgr::Measure(bot, row.WorldX, row.WorldY, row.HasZ ? row.WorldZ : bot->GetPositionZ());
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "route_row_done").Str("how", how)
        .UInt("ordinal", row.Ordinal).Str("anchor", row.Label).Str("source", row.Source).Real("anchor_x", row.WorldX)
        .Real("anchor_y", row.WorldY).Real("anchor_z", row.WorldZ).Bool("has_z", row.HasZ).Real("radius", radius)
        .Real("d2", m.D2).Real("dz", m.Dz).Bool("same_floor", m.SameFloor).Emit();
}

bool BotGuideWalkOrders::AdvanceRoute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun)
{
    // A hop in flight owns the tick - the route must not emit a
    // point move over the hop's spline.
    if (BotCrossOrders::IsCrossing(bot))
        return true;

    // The next anchor: the authored route's next
    // unconsumed row, else the map-wide nearest live attackable spawn.
    float anchorX = 0.0f;
    float anchorY = 0.0f;
    // The floor the anchor lies on - a row's world_z, a spawn's own z; anchorHasZ false (a NULL world_z)
    // judges the anchor in 2D and walks to the terrain's top, as before.
    float anchorZ = 0.0f;
    bool anchorHasZ = false;
    float arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
    std::string label;
    std::string source;
    ObjectGuid::LowType key = 0;
    bool keyIsRow = false;

    // A guided run whose guide has ended with an encounter of this instance still to fight (a kill step given up on
    // the way to its boss) walks to that boss first: the authored route's rows lead through the whole instance, back
    // past the bosses a raid finder wing does not hold.
    if (run.Guided)
        if (Map* const map = bot->GetMap())
            if (InstanceMap* const instance = map->ToInstanceMap())
                if (InstanceScript* const script = instance->GetInstanceScript())
                {
                    Creature* boss = nullptr;
                    float bossDistSq = 0.0f;
                    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
                    {
                        if (run.Route.RouteSkippedSpawns.count(spawn.SpawnId))
                            continue;
                        Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
                        if (!IsFightableHostile(bot, creature))
                            continue;
                        Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                        if (!bossId || script->GetBossState(*bossId) == DONE || !script->CheckRequiredBosses(*bossId))
                            continue;
                        float const distSq = bot->GetExactDist2dSq(creature);
                        if (!boss || distSq < bossDistSq)
                        {
                            boss = creature;
                            bossDistSq = distSq;
                        }
                    }
                    if (boss)
                    {
                        anchorX = boss->GetPositionX();
                        anchorY = boss->GetPositionY();
                        anchorZ = boss->GetPositionZ();
                        anchorHasZ = true;
                        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
                        label = boss->GetName();
                        source = "boss_left";
                        key = boss->GetSpawnId();
                    }
                }

    if (std::vector<BotInstanceRoutePoint> const* rows = key ? nullptr : sBotGuideMgr->GetInstanceRoute(run.MapId))
    {
        for (BotInstanceRoutePoint const& row : *rows)
        {
            if (row.Ordinal < run.Route.RouteOrder)
                continue;

            // A raid finder wing instance holds one wing: the raid enters at the wing's own entrance, so the map
            // entrance row and the rows leading to bosses this instance holds out of reach are not walked.
            if (char const* why = RouteRowOutsideWing(bot, row))
            {
                RouteRowDone(bot, run, row, row.ArriveRadius, why);
                run.Route.RouteOrder = row.Ordinal + 1;
                continue;
            }

            float const rowArrive = std::max(row.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
            // Within the radius and on the row's floor (BotTravelMgr::InReach); 2D for a NULL world_z.
            if (BotTravelMgr::InReach(bot, row.WorldX, row.WorldY, row.WorldZ, rowArrive, row.HasZ))
            {
                // Consumed: the party already stands on it.
                RouteRowDone(bot, run, row, rowArrive, "consumed");
                run.Route.RouteOrder = row.Ordinal + 1;
                continue;
            }

            anchorX = row.WorldX;
            anchorY = row.WorldY;
            anchorZ = row.WorldZ;
            anchorHasZ = row.HasZ;
            arrive = rowArrive;
            label = row.Label.empty() ? std::string("route point") : row.Label;
            source = row.Source;
            key = row.Ordinal;
            keyIsRow = true;
            break;
        }
    }

    if (!keyIsRow && !key)
    {
        // No table row left (or none at all): the runtime spawn-anchor fill -
        // the map-wide nearest live, attackable spawn, an unfinished instance
        // encounter first. `GetCreatureBySpawnId` resolves a spawn only while it
        // is live on this map, so a dead, despawned or off-phase spawn is skipped
        // and the next-nearest is tried.
        Map* const map = bot->GetMap();
        if (!map)
            return false;

        InstanceMap* const instance = map->ToInstanceMap();
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;

        // The party's centre, exactly as `PickNextPack` measures from: a human in
        // the party is the point the pull must not drag the party away from.
        float sx = bot->GetPositionX();
        float sy = bot->GetPositionY();
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
                {
                    sx = member->GetPositionX();
                    sy = member->GetPositionY();
                    break;
                }
            }

        Creature* boss = nullptr;
        float bossDistSq = 0.0f;
        Creature* nearest = nullptr;
        float nearestDistSq = 0.0f;

        for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
        {
            if (run.Route.RouteSkippedSpawns.count(spawn.SpawnId))
                continue;

            Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
            if (!IsFightableHostile(bot, creature))
                continue;

            float const cdx = creature->GetPositionX() - sx;
            float const cdy = creature->GetPositionY() - sy;
            float const distSq = cdx * cdx + cdy * cdy;

            // A boss the instance holds out of reach (a raid finder wing instance's other wings, a gated encounter)
            // is not walked to.
            if (IsUnfinishedEncounterBoss(script, creature))
            {
                if (Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                    bossId && !script->CheckRequiredBosses(*bossId))
                    continue;
                if (!boss || distSq < bossDistSq)
                {
                    boss = creature;
                    bossDistSq = distSq;
                }
            }
            else if (!nearest || distSq < nearestDistSq)
            {
                nearest = creature;
                nearestDistSq = distSq;
            }
        }

        Creature* const chosen = boss ? boss : nearest;
        if (!chosen)
            return false;

        anchorX = chosen->GetPositionX();
        anchorY = chosen->GetPositionY();
        anchorZ = chosen->GetPositionZ();
        anchorHasZ = true;
        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
        label = chosen->GetName();
        source = "spawn";
        key = chosen->GetSpawnId();
        keyIsRow = false;
    }

    // A new anchor resets its own clocks.
    if (!run.Route.RouteKeySet || run.Route.RouteKey != key || run.Route.RouteKeyIsRow != keyIsRow)
    {
        run.Route.RouteKeySet = true;
        run.Route.RouteKey = key;
        run.Route.RouteKeyIsRow = keyIsRow;
        run.Route.RouteProgressMs = now ? now : 1;
        run.Route.RouteBestDistance = 0.0f;
        run.Route.RouteMoveLogMs = 0;
        run.Route.RouteFloorMs = 0;
    }

    // The walk's target height: the anchor's floor. A NULL world_z is the floor at the anchor nearest the
    // leader over the full height range (BotGuideMgr::NearestFloorAt), never the terrain's top (the ground under a
    // building), else the leader's height; re-read every BOT_DUNGEON_GUIDE_Z_MS and when the anchor changes.
    float destZ = anchorZ;
    if (!anchorHasZ)
    {
        if (!run.Route.RouteFloorMs || getMSTimeDiff(run.Route.RouteFloorMs, now) >= BOT_DUNGEON_GUIDE_Z_MS)
        {
            run.Route.RouteFloorMs = now ? now : 1;
            if (!sBotGuideMgr->NearestFloorAt(bot, anchorX, anchorY, bot->GetPositionZ(), run.Route.RouteFloorZ))
                run.Route.RouteFloorZ = bot->GetPositionZ();
        }
        destZ = run.Route.RouteFloorZ;
    }

    // Arrived (within the radius and on the anchor's floor, BotTravelMgr::InReach): consume a table row, and
    // let the next tick pick on.
    if (BotTravelMgr::InReach(bot, anchorX, anchorY, anchorZ, arrive, anchorHasZ))
    {
        if (keyIsRow)
        {
            if (std::vector<BotInstanceRoutePoint> const* rows = sBotGuideMgr->GetInstanceRoute(run.MapId))
                for (BotInstanceRoutePoint const& row : *rows)
                    if (row.Ordinal == uint32(key))
                    {
                        RouteRowDone(bot, run, row, arrive, "arrived");
                        break;
                    }
            run.Route.RouteOrder = uint32(key) + 1;
        }
        run.Route.RouteKeySet = false;
        return true;
    }

    // The same progress clock `WalkToGuideStep` keeps: a point the party cannot
    // get any closer to is given up on rather than walked at for ever. Its measures are the walk watchdog's (BotTravelMgr::ReadWalkProgress: the 3D
    // distance, the navmesh path left while the leader is off the anchor's floor),
    // never the flat 2D distance; a tick ROUTED_WALK_GAP_MS after the previous one
    // (a fight, another layer's walk) restarts them from where the leader stands.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, anchorX, anchorY, destZ, now, run.Route.RouteGauge);
    float const distance = prog.M.D2;
    bool const gap = run.Route.RouteTickMs && getMSTimeDiff(run.Route.RouteTickMs, now) > BotRoutedWalk::ROUTED_WALK_GAP_MS;
    run.Route.RouteTickMs = now ? now : 1;
    if (run.Route.RouteBestDistance <= 0.0f || gap)
    {
        BotTravelMgr::RestartWalkBest(run.Route.RouteGauge, prog);
        run.Route.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.Route.RouteGauge, prog));
        run.Route.RouteProgressMs = now ? now : 1;
    }
    else if (BotTravelMgr::NoteWalkProgress(run.Route.RouteGauge, prog))
    {
        run.Route.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.Route.RouteGauge, prog));
        run.Route.RouteProgressMs = now ? now : 1;
    }

    uint32 const walkTimeoutMs = uint32(std::max(0, sBotConfig->Dungeon.GuideWalkTimeoutSeconds)) * 1000u;
    if (walkTimeoutMs && run.Route.RouteProgressMs && now - run.Route.RouteProgressMs >= walkTimeoutMs)
    {
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "anchor_gave_up").Str("anchor", label)
            .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
            .Real("seconds", (now - run.Route.RouteProgressMs) / 1000.0).Real("d3", prog.M.D3).Real("dz", prog.M.Dz)
            .Str("measure", prog.Kind).Real("progress", prog.Value).Real("best", run.Route.RouteBestDistance).Emit();

        if (keyIsRow)
            run.Route.RouteOrder = uint32(key) + 1;
        else
            run.Route.RouteSkippedSpawns.insert(key);
        run.Route.RouteKeySet = false;
        return true;
    }

    // The party's hold, before the walk: a real player who cannot follow stops
    // the march where it stands, exactly as it does before `WalkToGuideStep`.
    switch (BotPrepOrders::PartyHolds(controller, bot, run, now, /*beforeWalk=*/true, movementOverridden))
    {
        case BotPrepOrders::Decision::Advance:
            break;
        case BotPrepOrders::Decision::Hold:
            return true;
        case BotPrepOrders::Decision::Left:
            leftRun = true;
            return true;
    }

    if (!run.Route.RouteMoveLogMs || getMSTimeDiff(run.Route.RouteMoveLogMs, now) >= BOT_DUNGEON_GUIDE_WALK_RELOG_MS)
    {
        run.Route.RouteMoveLogMs = now;
        // A row when the anchor changes, not on every relog.
        std::string const anchorKey = Trinity::StringFormat("{}|{}", label, source);
        if (run.Walk.DriveAnchorLogged != anchorKey)
        {
            run.Walk.DriveAnchorLogged = anchorKey;
            RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "advancing").Str("anchor", label)
                .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
                .Bool("anchor_has_z", anchorHasZ).Int("ordinal", keyIsRow ? int64(key) : -1).Real("distance", distance)
                .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Emit();
        }
    }

    if (movementOverridden)
        return true;

    // The same walk `WalkToGuideStep` uses: a point move to the anchor's floor (destZ above),
    // re-issued only when this anchor is not the one already being walked.
    // `WalkToGuideStep` keys this on the step's own order, and the route must
    // too: the destack sweep installs its own point motions on a parked party,
    // so testing only the motion *type* makes the walk never leave the landing
    // point (the party steps aside for ever instead of advancing).

    // Before walking the anchor, a bot standing in a link mouth
    // whose on-mesh path to it is NOPATH/INCOMPLETE commits the authored hop. The
    // far mouth is the route anchor beyond the split (the SFK stairs), so the
    // route then continues on the far side.
    if (BotCrossOrders::TryCross(bot, anchorX, anchorY, destZ, "route"))
        return true;

    // Outside every mouth, an anchor on another navmesh island (the next boss beyond a bridge) is walked over
    // the chain of links that joins the two islands.
    if (BotCrossOrders::TryApproach(bot, anchorX, anchorY, destZ, "route"))
    {
        run.Route.RouteMoveKeySet = false;
        return true;
    }

    bool const samePath = run.Route.RouteMoveKeySet && run.Route.RouteMoveKey == key
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;

    if (!samePath)
    {
        run.Route.RouteMoveKey = key;
        run.Route.RouteMoveKeySet = true;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_route"))
            BotSteer::MoveTo(bot, anchorX, anchorY, destZ, "dungeon_route");
    }

    return true;
}
