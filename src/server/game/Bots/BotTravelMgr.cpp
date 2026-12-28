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

#include "BotNavLinks.h"
#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotConsumables.h"
#include "BotIds.h"
#include <array>
#include "BotTravelMgr.h"
#include "BotAggroMap.h"
#include "BotSteer.h"
#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "BotVendorMgr.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotRouter.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "AreaTriggerPackets.h"
#include "CollectionMgr.h"
#include "ConditionMgr.h"
#include "CreatureAI.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Duration.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "SpellAuraEffects.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "BotAI.h"
#include "BotMgr.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "BotDungeonMgr.h"
#include "Player.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpawnData.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TaxiPathGraph.h"
#include "Timer.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "Util.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <utility>
#include <cmath>
#include <limits>
#include <list>
#include <mutex>
#include <numeric>
#include <string>

namespace
{
    /// Fallback run speed (yd/s) when the bot's own speed is unusable (rooted,
    /// deeply slowed). The core's own player base run speed is 7 yd/s.
    constexpr float MIN_RUN_SPEED = 0.5f;

    /// Ground-mount speed as a multiple of the bot's own run speed: +60 %
    /// (Apprentice Riding). This is the same figure LibRover prices: its run is
    /// 7 yd/s and its ground mount 11.2 yd/s = 7 x 1.6.
    constexpr float MOUNT_SPEED_MULTIPLIER = 1.6f;

    /// Time (in seconds) to summon the mount before it can move: the mount cast time, which
    /// nothing reduces (mod-playerbots' `COST_MOUNTUP = 2`).
    constexpr float MOUNT_UP_SECONDS = 1.5f;

    /// Level from which a mount is reachable (Apprentice Riding).
    constexpr uint8 MOUNT_MIN_LEVEL = 10;

    /// How often a bot's riding/mount state is checked (the mount lookup scans the
    /// mount store for one it can actually summon, so it is not a per-tick cost).
    constexpr uint32 MOUNT_CHECK_INTERVAL_MS = 10000;
    constexpr uint32 SKYRIDING_BASICS_SPELL = 376777;
    // A flight leg that ends farther than this (2D) from its target was cut short, not flown (TryFlyTo).
    constexpr float FLIGHT_CUT_SHORT_YD = 20.0f;
    /// Every bot uses one account-wide flying mount, the smallest (graphically) one, the red flying
    /// cloud. Mount 509, MountType 437.
    constexpr uint32 BOT_MOUNT_SPELL = 130092;
    constexpr uint32 BOT_MOUNT_TYPE = 437;

    /// How close the bot has to be to a portal to use it (yd, horizontal). The
    /// only real gate is that the bot must stand at the object, so this is the
    /// reach of a *large* gameobject: a walk that stops against the portal's own
    /// collision 4-5 yd short must still count as "there" (observed live: a bot
    /// stuck 4 yd from a mole machine's row, never arriving). `GameObject::Use`
    /// itself checks no distance at all, so this is the whole rule.
    constexpr float PORTAL_USE_RANGE_YD = 10.0f;

    /// How far the grid search for the portal's live spawn reaches (yd). The hop
    /// walks the bot to the edge's source first, so this only has to cover the
    /// spawn's own footprint.
    constexpr float PORTAL_SEARCH_RANGE_YD = 100.0f;
    /// Within this of a hop's source the grid around the bot holds the hop's object if it exists at all,
    /// so its absence is the verdict (no walk to the edge's coordinate, whose z can be NULL).
    constexpr float HOP_NEAR_SOURCE_YD = 50.0f;
    // How long a self-bot's client shows a gossip menu before the bot selects its option.
    constexpr uint32 CLIENT_GOSSIP_SHOW_MS = 1500;

    /// Horizontal distance between two points (the height of a taxi node's
    /// position is not what makes it the node next to the bot, and a node's Z can
    /// differ from the terrain the destination was sampled at).
    float Dist2D(float ax, float ay, float bx, float by)
    {
        float const dx = ax - bx;
        float const dy = ay - by;
        return std::sqrt(dx * dx + dy * dy);
    }

}

BotTravelMgr* BotTravelMgr::instance()
{
    static BotTravelMgr instance;
    return &instance;
}

namespace
{
    // The GM staging switch for the island test's grid load (written by the console on the world thread,
    // read on the map threads).
    std::atomic<bool> IslandReloadSwitch{ true };
}

bool BotTravelMgr::IslandReloadEnabled() { return IslandReloadSwitch.load(std::memory_order_relaxed); }
void BotTravelMgr::SetIslandReloadEnabled(bool enabled) { IslandReloadSwitch.store(enabled, std::memory_order_relaxed); }

void BotTravelMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // BotRouter plans every trip; this manager runs its hops (ExecutePlanHop) and the bot's mount and flight.
    BotEvent("Debug", "startup", "travel_executor").By("framework").Real("mount_speed_multiplier", MOUNT_SPEED_MULTIPLIER).UInt("mount_min_level", MOUNT_MIN_LEVEL)
        .UInt("mount_up_s", MOUNT_UP_SECONDS).Bool("flight", sBotConfig->Travel.Flight.Enabled).Emit();
}

bool BotTravelMgr::TravelEnabled() const
{
    return sBotConfig->Travel.Executor.Enabled;
}

bool BotTravelMgr::BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    // One Travel.flight.leg how=taxi row per boarding attempt that reaches a verdict.
    bool const instant = sWorld->getBoolConfig(CONFIG_INSTANT_TAXI);
    bool staleCleared = false;
    std::vector<uint32> route;
    auto leg = [&](char const* result, bool ok)
    {
        BotEvent ev("Travel", "flight", "leg");
        ev.Bot(bot).Str("how", "taxi").UInt("from", sourceNode).UInt("to", destNode)
            .UInt("hops", route.size() > 1 ? route.size() - 1 : 0).Str("result", result);
        if (!ok && std::string_view(result) == "core_refused")
            ev.Str("why", summary);
        ev.Bool("instant", instant).Bool("stale_path_cleared", staleCleared).Emit();
        return ok;
    };

    TaxiNodesEntry const* from = sTaxiNodesStore.LookupEntry(sourceNode);
    TaxiNodesEntry const* to = sTaxiNodesStore.LookupEntry(destNode);
    if (!from || !to)
    {
        summary = "unknown taxi node";
        return leg("unknown_node", false);
    }

    if (TaxiPathGraph::GetCompleteNodeRoute(from, to, bot, route) < 2)
    {
        summary = "no taxi route from node " + std::to_string(sourceNode) + " to node " + std::to_string(destNode);
        return leg("no_route", false);
    }

    // Standing at a flight master is what teaches a player the nodes it flies
    // over; a bot has no gossip window, so it learns the route here - the same
    // "the bot gets what the client would have given it" model as the synthetic
    // quest-accept packets and the granted off-hand flags. The
    // flight itself does not check the mask; the column is what a client's UI and
    // a later early-landing decision read.
    for (uint32 nodeId : route)
        bot->m_taxi.SetTaximaskNode(nodeId);

    // A bot that was logged out mid-flight resumes with the taxi path restored
    // (`Player::LoadFromDB` reloads `characters.taxi_path`), and the core's own
    // flight refuses to start while one is pending - a socket-less session never
    // clears it the way a client's landing does. A pending path with no flight
    // motion behind it is stale, so the core's own cleanup clears it first; the
    // bot-side pool logs bots out at shutdown, so this is a normal state.
    if (!bot->m_taxi.empty()
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != FLIGHT_MOTION_TYPE)
    {
        bot->CleanupAfterTaxiFlight();
        staleCleared = true;
    }

    // The core's own flight. `npc == nullptr` is its scripted/spell entry point:
    // no flight master, no known-node check, no distance check and no level
    // check - valid node ids, existing TaxiPath rows and the fare are the whole
    // set of requirements (`Player::ActivateTaxiPathTo`). With
    // `InstantFlightPaths` on, the core teleports to the last node and returns
    // false, so the return value alone is not the verdict.
    bool const started = bot->ActivateTaxiPathTo(route, nullptr, 0);
    if (!started && !instant)
    {
        // Name the state the core's own preconditions read, because a refused
        // flight replies to the client (`SendActivateTaxiReply`) and a bot has no
        // client: the packet is dropped and the refusal would be invisible.
        summary = fmt::format("the core refused the flight (node {} -> {}, {} hop(s); taxi mount display {}, money {}, in combat {}, rooted {}, stunned {}, taxi path {})",
            sourceNode, destNode, route.size() - 1,
            sObjectMgr->GetTaxiMountDisplayId(sourceNode, bot->GetTeam(), true), bot->GetMoney(),
            bot->IsInCombat(), bot->HasUnitState(UNIT_STATE_ROOT), bot->HasUnitState(UNIT_STATE_STUNNED),
            bot->m_taxi.empty() ? "idle" : "pending");
        return leg("core_refused", false);
    }

    summary = std::to_string(route.size() - 1) + " hop(s), node " + std::to_string(sourceNode) + " -> "
        + std::to_string(destNode);
    return leg("boarded", true);
}

float BotTravelMgr::HorizontalDistance(WorldObject const* obj, Position const& pos)
{
    if (!obj)
        return 0.0f;

    return Dist2D(obj->GetPositionX(), obj->GetPositionY(), pos.GetPositionX(), pos.GetPositionY());
}

bool BotTravelMgr::InAir(Unit const* bot)
{
    if (!bot || bot->GetTransport() || bot->GetVehicle())
        return false;
    return bot->IsFlying() || bot->IsInFlight() || bot->IsFalling()
        || (!bot->movespline->Finalized() && bot->movespline->isFalling());
}

bool BotTravelMgr::OnTargetFloor(Unit const* bot, float x, float y, float z)
{
    if (!bot || !bot->GetMap() || bot->IsInWater() || bot->GetTransport() || bot->GetVehicle())
        return true;
    // Never from the air (Fanley's door step was counted at z 44.5 over the 35.96 floor, mounted in flight).
    if (InAir(bot))
        return false;
    // A building's floors lie at least ~4 yd apart (FLOOR_YD).
    return PointOnTargetFloor(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionZ(), x, y, z);
}

bool BotTravelMgr::PointOnTargetFloor(Map* map, PhaseShift const& phaseShift, float pz, float x, float y, float z)
{
    if (std::fabs(pz - z) <= FLOOR_YD)
        return true;
    if (!map)
        return true;
    // The probe starts just above z: a point lying exactly on a floor (an edge's src_z on the Stormwind flight master tower
    // top, 109.607) is that floor - probed from z itself the ray misses the slab and reads the terrain under the tower
    // (98.26), and a bot there 11 yd below counted as on the tower top's floor.
    float const floor = map->GetHeight(phaseShift, x, y, z + 0.5f, true, 100.0f);
    if (floor <= INVALID_HEIGHT)
        return true;
    return std::fabs(pz - floor) <= FLOOR_YD;
}

bool BotTravelMgr::InReach(Unit const* bot, float x, float y, float z, float radiusYd, bool knownZ)
{
    if (!bot)
        return false;
    if (Dist2D(bot->GetPositionX(), bot->GetPositionY(), x, y) > radiusYd)
        return false;
    return knownZ ? OnTargetFloor(bot, x, y, z) : !InAir(bot);
}

BotTravelMgr::TargetMeasure BotTravelMgr::Measure(Unit const* bot, float x, float y, float z)
{
    TargetMeasure m;
    if (!bot)
        return m;
    m.D2 = Dist2D(bot->GetPositionX(), bot->GetPositionY(), x, y);
    m.Dz = bot->GetPositionZ() - z;
    m.D3 = Distance3D(bot, x, y, z);
    m.InAir = InAir(bot);
    m.SameFloor = OnTargetFloor(bot, x, y, z);
    return m;
}

float BotTravelMgr::Distance3D(Unit const* bot, float x, float y, float z)
{
    if (!bot)
        return 0.0f;
    float const d2 = Dist2D(bot->GetPositionX(), bot->GetPositionY(), x, y);
    float const dz = bot->GetPositionZ() - z;
    return std::sqrt(d2 * d2 + dz * dz);
}

float BotTravelMgr::PathLeft(Unit const* bot, float x, float y, float z)
{
    if (!bot || !bot->GetMap())
        return -1.0f;
    PathGenerator path(bot);
    path.CalculatePath(x, y, z, false);
    Movement::PointsArray const& pts = path.GetPath();
    if ((path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH | PATHFIND_FARFROMPOLY_START)) || pts.size() < 2)
        return -1.0f;
    float len = 0.0f;
    for (size_t i = 1; i < pts.size(); ++i)
        len += (pts[i] - pts[i - 1]).length();
    return len + (pts.back() - G3D::Vector3(x, y, z)).length();
}

bool BotTravelMgr::SameTarget(float ax, float ay, float az, float bx, float by, float bz, float sameYd)
{
    return Dist2D(ax, ay, bx, by) <= sameYd && std::fabs(az - bz) <= FLOOR_YD;
}

BotTravelMgr::WalkProgress BotTravelMgr::ReadWalkProgress(Unit const* bot, float x, float y, float z, uint32 now, BotWalkGauge& gauge)
{
    using namespace BotRoutedWalk;
    WalkProgress p;
    p.M = Measure(bot, x, y, z);
    p.Value = p.M.D3;
    p.Kind = "d3";
    // A flying bot (a fly hop, an air leg) goes straight: the 3D distance. A ground bot falling or hopping off a step is
    // on no floor (OnTargetFloor) and keeps its walk's path reading.
    if (!bot || p.M.SameFloor || bot->IsFlying())
        return p;
    // Off the target's floor: one PathGenerator per ROUTED_WALK_PATH_LEFT_MS for the same target, the reading kept between.
    bool const sameTarget = gauge.HasPath && SameTarget(gauge.X, gauge.Y, gauge.Z, x, y, z, 0.5f);
    uint32 const every = sameTarget ? ROUTED_WALK_PATH_LEFT_MS : ROUTED_WALK_PATH_RETARGET_MS;
    if (!gauge.HasPath || getMSTimeDiff(gauge.PathMs, now) >= every)
    {
        gauge.HasPath = true;
        gauge.X = x;
        gauge.Y = y;
        gauge.Z = z;
        gauge.PathLeft = PathLeft(bot, x, y, z);
        gauge.PathMs = now;
    }
    if (gauge.PathLeft >= 0.0f)
    {
        p.Value = gauge.PathLeft;
        p.PathLeft = gauge.PathLeft;
        p.Kind = "path";
    }
    else
        p.Kind = "d3_nopath";
    return p;
}

void BotTravelMgr::RestartWalkBest(BotWalkGauge& gauge, WalkProgress const& p)
{
    gauge.BestD3 = std::max(0.01f, p.M.D3);
    gauge.BestPath = p.PathLeft;
}

bool BotTravelMgr::NoteWalkProgress(BotWalkGauge& gauge, WalkProgress const& p)
{
    using namespace BotRoutedWalk;
    bool const hasPath = p.PathLeft >= 0.0f;
    if (hasPath && gauge.BestPath < 0.0f)
        gauge.BestPath = p.PathLeft;
    bool const progressed = p.M.D3 < gauge.BestD3 - ROUTED_WALK_PROGRESS_YD
        || (hasPath && p.PathLeft < gauge.BestPath - ROUTED_WALK_PROGRESS_YD);
    if (progressed)
    {
        gauge.BestD3 = std::max(0.01f, std::min(gauge.BestD3, p.M.D3));
        if (hasPath)
            gauge.BestPath = std::min(gauge.BestPath, p.PathLeft);
    }
    return progressed;
}

float BotTravelMgr::WalkBestInUse(BotWalkGauge const& gauge, WalkProgress const& p)
{
    return p.PathLeft >= 0.0f ? gauge.BestPath : gauge.BestD3;
}

std::size_t BotTravelMgr::PickHopObject(std::vector<HopObject> const& found, uint64 spawnId, float botYd, float rangeYd, bool atSource)
{
    std::size_t pick = found.size();
    for (std::size_t i = 0; i < found.size(); ++i)
    {
        if (spawnId && found[i].SpawnId == spawnId)
            return i;
        if (!spawnId && (pick == found.size() || found[i].SrcYd < found[pick].SrcYd))
            pick = i;
    }
    return pick < found.size() && (atSource || botYd + found[pick].SrcYd <= rangeYd) ? pick : found.size();
}

namespace
{
    /// The object of \a live the hop uses (`BotTravelMgr::PickHopObject`), null for none.
    template <class Object>
    Object* HopObjectOf(Player const* bot, BotTravelMgr::PlanHop const& hop, std::vector<Object*> const& live)
    {
        // A source whose height is unknown is compared in 2D.
        auto const srcYd = [&hop](WorldObject const* object) { return hop.HasSrcZ ? object->GetExactDist(hop.Src) : object->GetExactDist2d(hop.Src); };
        std::vector<BotTravelMgr::HopObject> found;
        for (Object* const object : live)
            found.push_back({ object->GetSpawnId(), srcYd(object) });
        std::size_t const pick = BotTravelMgr::PickHopObject(found, hop.SpawnId, srcYd(bot), PORTAL_SEARCH_RANGE_YD,
            BotTravelMgr::InReach(bot, hop.Src, HOP_NEAR_SOURCE_YD, hop.HasSrcZ));
        return pick < live.size() ? live[pick] : nullptr;
    }
}

GameObject* BotTravelMgr::FindHopGameObject(Player* bot, PlanHop const& hop) const
{
    std::list<GameObject*> found;
    bot->GetGameObjectListWithEntryInGrid(found, hop.RefId, PORTAL_SEARCH_RANGE_YD);
    std::vector<GameObject*> live;
    for (GameObject* const candidate : found)
        if (candidate && candidate->isSpawned() && candidate->InSamePhase(bot))
            live.push_back(candidate);
    return HopObjectOf(bot, hop, live);
}

bool BotTravelMgr::UsePortal(Player* bot, PlanHop const& hop, std::string& summary, HopFailReason& reason)
{
    uint32 const entry = hop.RefId;
    summary.clear();
    reason = HopFailReason::BotState;

    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    GameObject* const portal = FindHopGameObject(bot, hop);
    if (!portal)
    {
        summary = "no spawned portal (entry " + std::to_string(entry) + ") within "
            + std::to_string(uint32(PORTAL_SEARCH_RANGE_YD)) + " yd";
        reason = HopFailReason::NoSpawnedObject;
        return false;
    }

    // The use range is horizontal: the gameobject's row can sit above the ground
    // the bot walks on, and a 3D test would then never be satisfiable.
    float const horizontal = HorizontalDistance(bot, portal->GetPosition());

    if (horizontal > PORTAL_USE_RANGE_YD)
    {
        summary = "the portal (entry " + std::to_string(entry) + ") is " + std::to_string(uint32(horizontal))
            + " yd away; the bot has to walk there first";
        return false;
    }

    // The client's own click gate (`GetGameObjectIfCanInteractWith`) is *not* used
    // here: it ends in a display-box containment test (`IsAtInteractDistance`),
    // which a bot standing right next to a portal can fail for reasons that have
    // nothing to do with the interaction (the box versus a click ray - observed
    // live on a Portal to Valdrakken at 3 yd: "cannot be interacted with"). What
    // the interaction actually needs is the bot being in the gameobject's world
    // and phase, and close enough; whether the portal fires is `Use`'s own verdict
    // (the teleport state it leaves behind).
    if (!portal->IsInWorld() || portal->GetMapId() != bot->GetMapId() || !portal->InSamePhase(bot))
    {
        summary = "the portal (entry " + std::to_string(entry) + ") is not in the bot's world or phase";
        return false;
    }

    // A mounted player is refused the gameobject's spell (the same
    // SPELL_FAILED_NOT_MOUNTED gate the rotation does not apply).
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    bot->StopMoving();

    // Exactly what a client's right-click runs: the gameobject casts its own
    // teleport spell at the user. The cast can have a cast time, so the verdict is
    // "the teleport is pending" - either the bot is already being teleported, or a
    // cast of the portal's spell is in flight (which the plan then waits out). A
    // verdict taken immediately after the call would cancel the cast on the next
    // tick and look exactly like a portal that does nothing (observed live).
    // The spell sits in a per-type field: a spellcaster's `spellCaster.spell` (Data0) and a goober's `goober.spell`
    // (Data10; the Rut'theran "Portal to Stormwind" 293886 is one). Reading Data0 for a goober named
    // spell 0 and made the fallback cast below meaningless.
    GameObjectTemplate const* goInfo = portal->GetGOInfo();
    uint32 const spellId = portal->GetGoType() == GAMEOBJECT_TYPE_GOOBER ? goInfo->goober.spell
        : portal->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER ? goInfo->spellCaster.spell : 0;
    portal->Use(bot);
    BotReportGameObjectUse(bot, portal);

    // An effect 15 teleport (TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN) lands MiscValue ms after its spell hits;
    // the teleport state stays NotTeleporting until then, and the spell's own auras on the bot are its only trace.
    // Without this the fallback cast below re-casts on a bot the teleport spell has already stunned (the Portal to
    // Bel'ameth chain 433049 -> 444649 -> 444646, cast result 129).
    auto const delayedTeleport = [bot]
    {
        for (auto const& [id, app] : bot->GetAppliedAuras())
            if (app->GetBase()->GetSpellInfo()->HasEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN))
                return true;
        return false;
    };
    bool pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING) || delayedTeleport();
    SpellCastResult result = SPELL_CAST_OK;
    if (!pending && !spellId)
    {
        summary = "the portal (entry " + std::to_string(entry) + ", type " + std::to_string(uint32(portal->GetGoType()))
            + ") has no spell and did not start a teleport";
        reason = HopFailReason::NoSpellOnObject;
        return false;
    }
    if (!pending)
    {
        // `GameObject::Use` swallows its `SpellCastResult`, so a portal whose cast
        // the core refuses looks exactly like one that is not a portal at all. The
        // spell is therefore cast the way the gameobject would have (a normal cast,
        // the gameobject as the original caster) and its result named in the log
        // and the reason: same effect, and a refusal becomes visible.
        result = bot->CastSpell(bot, spellId,
            CastSpellExtraArgs(TRIGGERED_NONE).SetOriginalCaster(portal->GetGUID()));
        // A portal spell whose own effect is the delayed teleport (effect 15, no aura) leaves no trace on the bot until
        // it lands MiscValue ms later: an accepted cast of it is the pending teleport.
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID());
        // The same for a spell whose dummy effects name such a spell for its script to cast (1214506, Portal Effect: Voidstorm).
        auto const delayedTeleportSpell = [](SpellInfo const* info)
        {
            return info && info->HasEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN);
        };
        bool const teleportsLater = delayedTeleportSpell(spellInfo) || (spellInfo
            && std::ranges::any_of(spellInfo->GetEffects(), [&](SpellEffectInfo const& effect)
            {
                return effect.TriggerSpell && delayedTeleportSpell(sSpellMgr->GetSpellInfo(effect.TriggerSpell, bot->GetMap()->GetDifficultyID()));
            }));
        pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)
            || result == SPELL_FAILED_SPELL_IN_PROGRESS
            || (result == SPELL_CAST_OK && teleportsLater);
    }

    if (!pending)
    {
        // Name the state the core refused for: `SPELL_FAILED_PREVENTED_BY_MECHANIC`
        // is the *masked* result of a silence/pacify/fear/confuse on the caster, and
        // a number in a log line is not a reason.
        BotEvent("Travel", "executor", "portal_refused").Bot(bot).UInt("entry", entry).UInt("spell", spellId)
            .UInt("result", uint32(result)).Bool("silenced", bot->IsSilenced(SPELL_SCHOOL_MASK_ALL))
            .Bool("pacified", bot->HasUnitFlag(UNIT_FLAG_PACIFIED)).Bool("fleeing", bot->HasUnitFlag(UNIT_FLAG_FLEEING))
            .Bool("confused", bot->HasUnitFlag(UNIT_FLAG_CONFUSED)).Bool("stunned", bot->HasUnitState(UNIT_STATE_STUNNED))
            .Bool("rooted", bot->HasUnitState(UNIT_STATE_ROOT)).Emit();

        summary = "the portal (entry " + std::to_string(entry) + ", spell " + std::to_string(spellId)
            + ") did not start a teleport (cast result " + std::to_string(uint32(result)) + ")";
        reason = result == SPELL_CAST_OK ? HopFailReason::DidNotMove : ClassifyCastResult(bot, spellId, result);
        return false;
    }

    summary = "stepped into portal '" + portal->GetGOInfo()->name + "' (entry " + std::to_string(entry)
        + ", spell " + std::to_string(spellId) + "), the teleport is in flight";
    reason = HopFailReason::None;
    return true;
}

void BotTravelMgr::EnsureMountAbility(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetLevel() < MOUNT_MIN_LEVEL)
        return;

    NoteArrival(bot);                                  // Log the landing of an air leg

    // Called from the AI tick (and from the travel hook): the skill/spell work is
    // cheap but not free, and the mount lookup costs a capability scan, so once
    // per bot per interval is enough.
    uint32 const now = getMSTime();
    BotTravelState& state = StateFor(bot);
    {
        uint32& nextCheck = state.NextMountCheckMs;
        if (nextCheck && now < nextCheck)
            return;

        nextCheck = now + MOUNT_CHECK_INTERVAL_MS;
    }

    // Riding and the mount spells it rewards are TrinityCore's own grants (Player::LearnDefaultSkills
    // teaches Riding at level 10; CollectionMgr::LoadMounts teaches every warband mount at login and
    // AddMount teaches the current character), so nothing is granted per bot here.

    // Skyriding Basics is taught by the 12.x client at level 10 (SpellLevels
    // BaseLevel 10). Its mount capabilities need it *known* (ReqSpellKnownID) and the
    // PlayerCondition 96927 is satisfied by the absence of the Steady-flight style aura
    // 404468 (AuraSpellLogic 65536 inverts the single result), so no aura is applied.
    if (sBotConfig->Travel.Flight.Enabled && !bot->HasSpell(SKYRIDING_BASICS_SPELL))
    {
        bot->LearnSpell(SKYRIDING_BASICS_SPELL, false);
        BotEvent("Travel", "executor", "mount_ability").Bot(bot).Str("what", "skyriding_learned").UInt("spell", SKYRIDING_BASICS_SPELL)
            .Bool("known", bot->HasSpell(SKYRIDING_BASICS_SPELL))
            .Bool("spellinfo", sSpellMgr->GetSpellInfo(SKYRIDING_BASICS_SPELL, DIFFICULTY_NONE) != nullptr).Emit();
    }

    // The bots always use one account-wide flying mount, the smallest mount, Red Flying Cloud.
    // AddMount records it account-wide (the warband) and teaches the spell; idempotent: an
    // account that already holds it, or a bot that already knows it, is left alone.
    if (WorldSession* session = bot->GetSession())
        if (CollectionMgr* collection = session->GetCollectionMgr())
            if (!collection->GetAccountMounts().contains(BOT_MOUNT_SPELL) && [&]
                {
                    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                    return _warbandMountGranted.insert(session->GetBattlenetAccountId()).second;
                }())
            {
                // AddMount returns false when the mount's own PlayerCondition fails (it still
                // records the mount), so the verdict is the collection, not the return value.
                collection->AddMount(BOT_MOUNT_SPELL, MOUNT_STATUS_NONE);
                if (collection->GetAccountMounts().contains(BOT_MOUNT_SPELL))
                    BotEvent("Travel", "executor", "mount_ability").Bot(bot).Str("what", "warband_mount_granted").UInt("spell", BOT_MOUNT_SPELL).Emit();
            }

    // A journal-mount aura restored at login (an old ground mount) is replaced: the bots always use
    // the cloud. Only collection mounts (Mount.db2) are dismounted; a quest or other non-journal mount aura is not in Mount.db2 and is left alone.
    if (bot->IsMounted() && !bot->IsInFlight() && !bot->GetVehicle())
    {
        uint32 foreign = 0;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (eff->GetId() != BOT_MOUNT_SPELL && eff->GetId() != BotVendorMgr::YAK_MOUNT_SPELL && sDB2Manager.GetMount(eff->GetId()) != nullptr)
                foreign = eff->GetId();
        if (foreign)
        {
            bot->RemoveAurasDueToSpell(foreign);
            BotEvent("Travel", "executor", "mount_ability").Bot(bot).Str("what", "foreign_dismounted").UInt("spell", foreign)
                .UInt("warband_spell", BOT_MOUNT_SPELL).Emit();
        }
    }

    // The mount is always the cloud; 0 where its type has no capability here (indoors), which
    // is the MissingMount meaning, re-evaluated on every check.
    state.MountSpell = bot->GetMountCapability(BOT_MOUNT_TYPE) ? BOT_MOUNT_SPELL : 0;
}

void BotTravelMgr::NoteArrival(Player* bot)
{
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || flight->X == 0.0f)
        return;
    if (getMSTime() - flight->AtMs < 2000 || !bot->movespline->Finalized())
        return;
    flight->Done = true;
    flight->LandedAtEnd = Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
    EmitLanded(bot, flight->EndX, flight->EndY, flight->EndZ);
    if (FlightEndedDown(bot, flight->EndX, flight->EndY, flight->EndZ))
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
}

bool BotTravelMgr::FlightEndedDown(Player const* bot, float x, float y, float z)
{
    // The finalized spline may not be this flight's: a BotSteer air leg replaces it and can end in the air (an air
    // target, a horizon leg at cruise height). FLYING is cleared only where this flight ended, at its target, or on
    // a floor (or a water surface) within FLIGHT_DOWN_YD below the bot; a bot left in the air keeps flying.
    constexpr float FLIGHT_END_YD = 3.0f;
    constexpr float FLIGHT_DOWN_YD = 3.0f;
    if (bot->GetExactDist(x, y, z) <= FLIGHT_END_YD)
        return true;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const bz = bot->GetPositionZ();
    float const floor = map->GetHeight(ps, bot->GetPositionX(), bot->GetPositionY(), bz + FLIGHT_DOWN_YD, true, 50.0f);
    if (floor > INVALID_HEIGHT && bz - floor <= FLIGHT_DOWN_YD)
        return true;
    LiquidData liquid;
    return map->GetLiquidStatus(ps, bot->GetPositionX(), bot->GetPositionY(), bz, {}, &liquid) != LIQUID_MAP_NO_WATER
        && std::fabs(bz - liquid.level) <= FLIGHT_DOWN_YD;
}

void BotTravelMgr::EmitLanded(Player* bot, float x, float y, float z)
{
    BotEvent("Travel", "flight", "leg").Bot(bot).Str("how", "fly").Str("result", "landed")
        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("from_target_yd", bot->GetDistance(x, y, z))
        .Real("ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
        .Emit();
}

namespace
{
    // From the body (1 yd up) at the ends of a leg on the ground.
    constexpr float FLIGHT_BODY_LIFT_YD = 1.0f;
    // A point with a surface within this above it is under cover (a roof, a colonnade's ceiling): the open
    // shape's climb or descent goes through it.
    constexpr float COVER_SKY_YD = 40.0f;
    // The covered shape's level line flies the bot's feet this far above the covered floor (a player flies in
    // between the pillars at floor height).
    constexpr float COVER_LEVEL_LIFT_YD = 2.0f;
    // A direct line keeps the bot's feet this far above the terrain (the grid: vmap is the line-of-sight's).
    constexpr float DIRECT_TERRAIN_YD = 1.0f;

    bool AreaRefusesFlying(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(ps, x, y, z));
        return area && !area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
    }

    // Why the straight line a -> b (both at the bot's feet) cannot be flown, empty when it can: vmap at the feet
    // and at the head (\a headYd up), the terrain under its interior samples every 4 yd, and the no-fly areas on it.
    std::string DirectLineRefusal(Map* map, PhaseShift const& ps, G3D::Vector3 const& a, G3D::Vector3 const& b, float headYd)
    {
        if (!map->isInLineOfSight(ps, a.x, a.y, a.z, b.x, b.y, b.z, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return "vmap obstacle at the feet";
        if (!map->isInLineOfSight(ps, a.x, a.y, a.z + headYd, b.x, b.y, b.z + headYd, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return "vmap obstacle at the head";
        uint32 const n = std::max<uint32>(2, uint32((b - a).length() / 4.0f));
        for (uint32 i = 1; i < n; ++i)
        {
            G3D::Vector3 const p = a + (b - a) * (float(i) / float(n));
            float const grid = map->GetGridHeight(ps, p.x, p.y);
            if (grid > INVALID_HEIGHT && p.z - grid < DIRECT_TERRAIN_YD)
                return fmt::format("terrain z {:.1f} at ({:.1f}, {:.1f}) under the line at z {:.1f}", grid, p.x, p.y, p.z);
            if (AreaRefusesFlying(map, ps, p.x, p.y, p.z))
                return "an area on the line refuses flying mounts";
        }
        return {};
    }

    // Whether the terrain crosses the line a -> b, which the line of sight (models only) does not see.
    bool TerrainOnLine(Map* map, PhaseShift const& ps, G3D::Vector3 const& a, G3D::Vector3 const& b)
    {
        constexpr float SAMPLE_YD = 8.0f;
        uint32 const n = std::max<uint32>(2, uint32((b - a).length() / SAMPLE_YD));
        for (uint32 i = 1; i < n; ++i)
        {
            G3D::Vector3 const p = a + (b - a) * (float(i) / float(n));
            float const grid = map->GetGridHeight(ps, p.x, p.y);
            if (grid > INVALID_HEIGHT && grid > p.z + FLIGHT_BODY_LIFT_YD)
                return true;
        }
        return false;
    }

    bool Covered(Map* map, PhaseShift const& ps, G3D::Vector3 const& p)
    {
        return !map->isInLineOfSight(ps, p.x, p.y, p.z + FLIGHT_BODY_LIFT_YD, p.x, p.y, p.z + COVER_SKY_YD, LINEOFSIGHT_ALL_CHECKS,
            VMAP::ModelIgnoreFlags::Nothing);
    }

    struct CoverGate
    {
        G3D::Vector3 P;           // the gate point, in the air at the covered floor + COVER_LEVEL_LIFT_YD
        float HeadingDeg = 0.0f;  // from the covered point to the gate
        float Dist = 0.0f;
    };

    // The gate points of a covered floor point c, one per heading (the nearest distance that clears the cover),
    // in heading order from \a prefer (radians, from c) outwards: 16 headings, distances 6..42 yd. A gate is at the floor's
    // height + COVER_LEVEL_LIFT_YD, has nothing above it (the top-down surface is under it and open sky up to
    // COVER_SKY_YD), is no building's interior, and its level line to the point above c is clear at the feet and the head,
    // over the floor (no parapet within 0.5 yd under the feet) and in no no-fly area. \a tally: per heading, the count of
    // each refusal.
    std::vector<CoverGate> CoverGates(Map* map, PhaseShift const& ps, G3D::Vector3 const& c, float prefer, float headYd, std::string& tally)
    {
        constexpr uint32 HEADINGS = 16;
        constexpr float STEP = 2.0f * float(M_PI) / float(HEADINGS);
        float const lz = c.z + COVER_LEVEL_LIFT_YD;
        G3D::Vector3 const above(c.x, c.y, lz);
        std::vector<CoverGate> gates;
        // The heading order: prefer, then +-1 step, +-2, ..., the opposite heading last.
        std::vector<float> headings = { prefer };
        for (uint32 k = 1; k < HEADINGS / 2; ++k)
        {
            headings.push_back(prefer + STEP * float(k));
            headings.push_back(prefer - STEP * float(k));
        }
        headings.push_back(prefer + float(M_PI));
        for (float const h : headings)
        {
            uint32 terrain = 0, roofed = 0, indoor = 0, los = 0, parapet = 0, nofly = 0;
            float const ux = std::cos(h), uy = std::sin(h);
            bool found = false;
            for (float d = 6.0f; d <= 42.0f && !found; d += 4.0f)
            {
                G3D::Vector3 const g(c.x + ux * d, c.y + uy * d, lz);
                float const top = BotSteer::TopSurface(map, ps, g.x, g.y, g.z);
                if ((top > INVALID_HEIGHT && top > g.z - 1.0f)
                    || !map->isInLineOfSight(ps, g.x, g.y, g.z, g.x, g.y, g.z + COVER_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                {
                    // The tally tells the terrain (the gate is under the ground's own surface) from a model over the gate.
                    float const ground = map->GetGridHeight(ps, g.x, g.y);
                    ++(ground > INVALID_HEIGHT && ground > g.z - 1.0f ? terrain : roofed);
                    continue;
                }
                if (BotSteer::IndoorsAt(map, ps, g.x, g.y, g.z))
                {
                    ++indoor;
                    continue;
                }
                if (!map->isInLineOfSight(ps, g.x, g.y, g.z, above.x, above.y, above.z, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
                    || !map->isInLineOfSight(ps, g.x, g.y, g.z + headYd, above.x, above.y, above.z + headYd, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                {
                    ++los;
                    continue;
                }
                bool under = false, noFly = false;
                for (float s = 2.0f; s < d && !under && !noFly; s += 2.0f)
                {
                    float const px = c.x + ux * s, py = c.y + uy * s;
                    float const floor = map->GetHeight(ps, px, py, lz, true, 50.0f);
                    under = floor > INVALID_HEIGHT && floor > lz - 0.5f;
                    noFly = !under && AreaRefusesFlying(map, ps, px, py, lz);
                }
                if (under || noFly)
                {
                    ++(under ? parapet : nofly);
                    continue;
                }
                found = true;
                float deg = std::fmod(h * 180.0f / float(M_PI) + 720.0f, 360.0f);
                gates.push_back({ g, deg, d });
            }
            if (!found)
                tally += fmt::format("{}h{:.0f}:terrain{},roofed{},indoor{},los{},parapet{},nofly{}", tally.empty() ? "" : " ",
                    std::fmod(h * 180.0f / float(M_PI) + 720.0f, 360.0f), terrain, roofed, indoor, los, parapet, nofly);
        }
        return gates;
    }
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanFlightLine(Player const* bot, float x, float y, float z, bool covered, G3D::Vector3 const* from) const
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    Map* map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    G3D::Vector3 const s = from ? *from : G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const t(x, y, z);
    // A client cannot fly indoors, nor through a roof. No leg starts inside a building, and none ends inside
    // one or on top of one (a roof over a room, the arch over a doorway): the caller walks in from outside.
    if (BotSteer::IndoorsAt(map, ps, s.x, s.y, s.z))
    {
        plan.StartCovered = true;
        return fail("the start is inside a building");
    }
    if (BotSteer::IndoorColumn(map, ps, x, y, z))
    {
        plan.TargetIndoors = true;
        return fail("the target is inside a building or on top of one");
    }
    // A target on a ledge in a cliff's side is reached from the open air in front of the ledge: when the descent along the
    // leg's own bearing runs into the rock, an approach point FLIGHT_APPROACH_YD out from the target on one of eight
    // headings (the leg's own side first), above the target with open ground under it and a clear line down to the
    // target, is flown to and the last segment drops onto the ledge.
    auto openFlight = [&](G3D::Vector3 const& from) -> FlightPlan
    {
        FlightPlan open = PlanOpenFlight(map, ps, from, t);
        if (open.Ok || (open.Refusal != "vmap obstacle on the descent" && open.Refusal != "terrain on the descent"))
            return open;
        float const fromTarget = std::atan2(from.y - t.y, from.x - t.x);
        static constexpr float ORDER[8] = { 0.0f, 1.0f, 7.0f, 2.0f, 6.0f, 3.0f, 5.0f, 4.0f };
        // How far out and how far up, the nearest first. The widest pair stands clear of a tower's top, whose own model blocks
        // the flight to a nearer point.
        struct ApproachOffset { float Out; float Up; };
        static constexpr ApproachOffset OFFSETS[] = { { 25.0f, 15.0f }, { 25.0f, 30.0f }, { 45.0f, 15.0f }, { 45.0f, 30.0f }, { 60.0f, 40.0f } };
        for (auto const& [out, up] : OFFSETS)
            for (uint32 k = 0; k < 8; ++k)
            {
                float const a = fromTarget + ORDER[k] * float(M_PI) / 4.0f;
                G3D::Vector3 const ap(t.x + std::cos(a) * out, t.y + std::sin(a) * out, t.z + up);
                float const g = map->GetHeight(ps, ap.x, ap.y, ap.z, true, 200.0f);
                if (g > INVALID_HEIGHT && ap.z - g < 3.0f)
                    continue;                               // inside the rock or on the ground
                if (map->GetGridHeight(ps, ap.x, ap.y) > ap.z)
                    continue;                               // under the terrain, which the line of sight does not see
                if (AreaRefusesFlying(map, ps, ap.x, ap.y, ap.z))
                    continue;
                if (!map->isInLineOfSight(ps, ap.x, ap.y, ap.z, t.x, t.y, t.z + FLIGHT_BODY_LIFT_YD, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                    continue;
                FlightPlan toAp = PlanOpenFlight(map, ps, from, ap);
                if (!toAp.Ok)
                    continue;
                toAp.Path.push_back(t);
                toAp.Length += (t - ap).length();
                toAp.Shape = "approach";
                toAp.ShapeDetail = fmt::format("direct: {}; approach {:.0f} yd out at heading {:.0f} deg, {:.0f} yd up ({:.1f}, {:.1f}, {:.1f})",
                    open.Refusal, out, a * 180.0f / float(M_PI), up, ap.x, ap.y, ap.z);
                toAp.Smooth = false;
                return toAp;
            }
        open.Refusal += "; no approach point has a clear line down";
        return open;
    };
    plan = openFlight(s);
    // A mountain or a rock arch across the line is flown around, the way a player steers past it: the direct line is
    // refused for its height or for a model across the cruise, so the leg goes through a waypoint beside the block.
    if (!plan.Ok && plan.HasBlock)
    {
        FlightPlan detour = PlanDetourFlight(map, ps, s, t, plan);
        if (detour.Ok)
            return detour;
        plan.Refusal = fmt::format("{}; {}", plan.Refusal, detour.Refusal);
    }
    // A target straight over the start (a cliff top above its foot, a ledge over an overhang) has no run-out to climb along,
    // or its climb runs up the rock: the bot flies out from under it first, the way a player backs away from a cliff
    // before climbing. A run-out point FLIGHT_RUNOUT_YD away on one of eight headings, climbed to over the higher of the
    // start's ground, the run-out's ground and the target, with a clear line from the start's body to it; the open flight
    // from there.
    if (!plan.Ok && (plan.Refusal == "the leg has no horizontal length" || plan.Refusal == "vmap obstacle on the climb"
        || plan.Refusal.rfind("vmap obstacle on the climb", 0) == 0 || plan.Refusal.rfind("terrain on the climb", 0) == 0))
    {
        constexpr float FLIGHT_RUNOUT_CLEARANCE = 40.0f;
        std::string const direct = plan.Refusal;
        std::string fromRunout;                                 // why the flight from the last clear run-out point is refused
        float const toTarget = std::atan2(t.y - s.y, t.x - s.x);
        for (float const runout : { 30.0f, 60.0f })
            for (uint32 k = 0; k < 8; ++k)
            {
                // Away from the target first: the heading behind the start, then the sides, the target's side last.
                static constexpr float ORDER[8] = { 4.0f, 3.0f, 5.0f, 2.0f, 6.0f, 1.0f, 7.0f, 0.0f };
                float const a = toTarget + ORDER[k] * float(M_PI) / 4.0f;
                float const ox = s.x + std::cos(a) * runout, oy = s.y + std::sin(a) * runout;
                if (AreaRefusesFlying(map, ps, ox, oy, s.z))
                    continue;
                float const og = BotSteer::TopSurface(map, ps, ox, oy, std::max(s.z, t.z));
                float const oz = std::max({ og > INVALID_HEIGHT ? og : s.z, s.z, t.z }) + FLIGHT_RUNOUT_CLEARANCE;
                if (oz - std::max(s.z, t.z) > 400.0f)
                    continue;
                if (!map->isInLineOfSight(ps, s.x, s.y, s.z + FLIGHT_BODY_LIFT_YD, ox, oy, oz, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing)
                    || TerrainOnLine(map, ps, s, G3D::Vector3(ox, oy, oz)))
                    continue;
                FlightPlan rest = openFlight(G3D::Vector3(ox, oy, oz));
                if (!rest.Ok)
                {
                    fromRunout = rest.Refusal;
                    continue;
                }
                rest.Path.insert(rest.Path.begin(), s);
                rest.Length += (rest.Path[1] - s).length();
                rest.Dist2d += runout;
                rest.ShapeDetail = fmt::format("direct: {}; run-out {:.0f} yd at heading {:.0f} deg to ({:.1f}, {:.1f}, {:.1f}){}{}",
                    direct, runout, a * 180.0f / float(M_PI), ox, oy, oz, rest.ShapeDetail.empty() ? "" : "; then ", rest.ShapeDetail);
                rest.Shape = rest.Shape == "approach" ? "runout_approach" : "runout";
                rest.Smooth = false;
                return rest;
            }
        plan.Refusal = fromRunout.empty() ? fmt::format("{}; no run-out heading has a clear climb", direct)
            : fmt::format("{}; a run-out climbs clear, but the flight from it is refused: {}", direct, fromRunout);
    }
    if (plan.Ok || !covered)
        return plan;
    // A target under a roof (a colonnade's covered floor) or a start under one is not flown over the roof: the
    // descent onto it or the climb from it goes through the roof. A player flies in level between the pillars, and out the
    // same way.
    bool const startCovered = Covered(map, ps, s), targetCovered = Covered(map, ps, t);
    plan.StartCovered = startCovered;
    if (!startCovered && !targetCovered)
        return plan;
    FlightPlan cov = PlanCoveredFlight(map, ps, s, t, startCovered, targetCovered, std::max(bot->GetCollisionHeight(), 2.0f));
    if (cov.Ok)
        return cov;
    plan.Refusal = fmt::format("{}; {}", plan.Refusal, cov.Refusal);
    plan.TargetCovered = targetCovered;
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanDetourFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    FlightPlan const& direct)
{
    FlightPlan plan;
    float const dx = t.x - s.x, dy = t.y - s.y, len = std::hypot(dx, dy);
    if (len < 1.0f || !direct.HasBlock)
    {
        plan.Refusal = "detour: no block to fly around";
        return plan;
    }
    constexpr float CLEARANCE = 40.0f;
    // The waypoint is CLEARANCE over the highest surface under it, read from the leg's own ceiling down.
    float const high = std::max(s.z, t.z);
    float const probeTop = high + 400.0f + CLEARANCE * 3.0f;
    float const probeDepth = probeTop - std::min(s.z, t.z) + 200.0f;
    float const nx = -dy / len, ny = dx / len;
    std::string tried;
    for (float const off : { 150.0f, 300.0f, 500.0f, 800.0f })
        for (float const side : { 1.0f, -1.0f })
        {
            float const vx = direct.BlockX + nx * off * side, vy = direct.BlockY + ny * off * side;
            float const g = std::max(map->GetHeight(ps, vx, vy, probeTop, true, probeDepth), map->GetGridHeight(ps, vx, vy));
            float const vz = (g > INVALID_HEIGHT ? std::max(g, std::min(s.z, t.z)) : high) + CLEARANCE;
            G3D::Vector3 const via(vx, vy, vz);
            auto note = [&](std::string_view why)
            {
                tried += fmt::format("{}{:+.0f}: {}", tried.empty() ? "" : ", ", off * side, why);
            };
            if (vz - high > 400.0f)
            {
                note("too high");
                continue;
            }
            if (AreaRefusesFlying(map, ps, vx, vy, vz))
            {
                note("no-fly area");
                continue;
            }
            FlightPlan const a = PlanOpenFlight(map, ps, s, via);
            if (!a.Ok)
            {
                note(fmt::format("first leg: {}", a.Refusal.substr(0, a.Refusal.find(" ("))));
                continue;
            }
            FlightPlan const b = PlanOpenFlight(map, ps, via, t);
            if (!b.Ok)
            {
                note(fmt::format("second leg: {}", b.Refusal.substr(0, b.Refusal.find(" ("))));
                continue;
            }
            plan.Ok = true;
            plan.Shape = "detour";
            plan.ShapeDetail = fmt::format("direct: {}; waypoint {:.0f} yd {} of the block at ({:.1f}, {:.1f}, {:.1f})",
                direct.Refusal, off, side > 0.0f ? "left" : "right", vx, vy, vz);
            plan.Smooth = false;
            plan.Path = a.Path;
            plan.Path.insert(plan.Path.end(), b.Path.begin() + 1, b.Path.end());
            plan.Cruise = std::max(a.Cruise, b.Cruise);
            plan.Dist2d = a.Dist2d + b.Dist2d;
            plan.Length = a.Length + b.Length;
            return plan;
        }
    plan.Refusal = fmt::format("detour: no waypoint gives two clear legs ({})", tried);
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanOpenFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t)
{
    // A model that hangs over the terrain (a zone's canopy of roots) is flown under, the way a player does, when the line
    // over it is refused.
    constexpr float HANGING_YD = 40.0f;
    float ground = 0.0f, terrain = 0.0f;
    FlightPlan over = PlanOpenFlightPass(map, ps, s, t, false, ground, terrain);
    if (over.Ok || ground - terrain <= HANGING_YD)
        return over;
    FlightPlan under = PlanOpenFlightPass(map, ps, s, t, true, ground, terrain);
    if (under.Ok)
    {
        under.ShapeDetail = fmt::format("under the models on the line; over them: {}", over.Refusal);
        under.Smooth = false;
        return under;
    }
    // The refused line under the models tells where a way round them starts; one refused at its ends keeps the block of the
    // line over them.
    if (!over.HasBlock)
        return over;
    if (!under.HasBlock)
    {
        under.HasBlock = true;
        under.BlockX = over.BlockX;
        under.BlockY = over.BlockY;
    }
    return under;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanOpenFlightPass(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    bool under, float& ground, float& terrain)
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    float const sx = s.x, sy = s.y, sz = s.z, x = t.x, y = t.y, z = t.z;
    constexpr float CLEARANCE = 40.0f;
    float const dist2d = std::hypot(x - sx, y - sy);
    if (dist2d < 1.0f)
        return fail("the leg has no horizontal length");
    float const stepLen = 25.0f;
    uint32 const samples = std::max<uint32>(2, uint32(dist2d / stepLen));
    float maxGround = std::max(sz, z), maxTerrain = maxGround;
    // The ground under the line is read from the highest cruise this leg may fly (400 yd over its higher end plus the
    // raised clearances) down, so a model's top (a rock arch, a cliff or a building made of world models, not terrain)
    // counts as ground: the vmap ray searches down from the given z only, and one cast from MAX_HEIGHT reaches no model.
    // The terrain height is taken on its own too, since GetHeight drops terrain above the probe.
    float const probeTop = std::max(sz, z) + 400.0f + CLEARANCE * 3.0f;
    float const probeDepth = probeTop - std::min(sz, z) + 200.0f;
    float peakX = sx, peakY = sy;
    for (uint32 i = 0; i <= samples; ++i)
    {
        float const tt = float(i) / float(samples);
        float const px = sx + (x - sx) * tt, py = sy + (y - sy) * tt;
        float const grid = map->GetGridHeight(ps, px, py);
        float const g = under ? grid : std::max(map->GetHeight(ps, px, py, probeTop, true, probeDepth), grid);
        maxTerrain = std::max(maxTerrain, grid);
        if (g > INVALID_HEIGHT && g > maxGround)
        {
            maxGround = g;
            peakX = px;
            peakY = py;
        }
        // Is the point itself inside an area that refuses flying?
        if (AreaRefusesFlying(map, ps, px, py, std::max(g, sz)))
            return fail("an area on the line refuses flying mounts");
    }
    ground = maxGround;
    terrain = maxTerrain;
    float cruise = maxGround + CLEARANCE;
    // The ceiling is not measured from the lower end of the leg. A leg that starts high and ends low (from Duke
    // Lankral at z 652 to the ground 230 yd under The Skybreaker's path, z 403) was refused for the descent's own height.
    // Nor from the start: a leg that starts low and ends high (Ohn'ahran Plains at z 188 to Camp Antonidas in
    // The Azure Span at z 618, over a ridge at z 913) was refused for the climb to the target's own height, while the same
    // line flown the other way was accepted. The cruise is at most 400 yd over the leg's higher end, either direction.
    float const ceilingBase = std::max(sz, z);
    if (cruise - ceilingBase > 400.0f)
    {
        plan.HasBlock = true;
        plan.BlockX = peakX;
        plan.BlockY = peakY;
        return fail(fmt::format("terrain on the line too high (ground up to {:.0f} at ({:.0f}, {:.0f}), {:.0f} yd over the leg's higher end at {:.0f})",
            maxGround, peakX, peakY, maxGround - ceilingBase, ceilingBase));
    }

    // Climb above the start, cruise, then descend onto the target; each sampled point
    // must be clear above ground (vmap line of sight along the cruise line).
    float const dx = x - sx, dy = y - sy, len = std::sqrt(dx * dx + dy * dy);
    float const climbDist = std::min(60.0f, len * 0.2f);
    float descDist = std::min(80.0f, len * 0.25f);
    float const ux = dx / len, uy = dy / len;
    // The ground samples are 25 yd apart, so a spire between two of them is under the cruise line
    // only by chance (from the Stormwind flight master's tower to the harbor the line was refused from one
    // spot and clear from another 2.5 yd away). A blocked line is tried one and two clearances higher before
    // the leg is refused, within the same 400 yd ceiling. A line under the models is tried up to that ceiling, and keeps
    // HEADROOM_YD of air over it.
    constexpr float HEADROOM_YD = 10.0f;
    uint32 const raises = under ? 9 : 2;
    float lastCruise = cruise;
    auto cruiseClear = [&](float ax, float ay, float bx, float by, float height)
    {
        return map->isInLineOfSight(ps, ax, ay, height, bx, by, height, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
            && (!under || map->isInLineOfSight(ps, ax, ay, height + HEADROOM_YD, bx, by, height + HEADROOM_YD, LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::Nothing));
    };
    bool clear = false;
    for (uint32 raise = 0; raise <= raises && !clear; ++raise)
    {
        float const tryCruise = maxGround + CLEARANCE * float(1 + raise);
        if (tryCruise - ceilingBase > 400.0f)
            break;
        lastCruise = tryCruise;
        if (cruiseClear(sx + ux * climbDist, sy + uy * climbDist, x - ux * descDist, y - uy * descDist, tryCruise))
        {
            clear = true;
            cruise = tryCruise;
        }
    }
    if (!clear)
    {
        // Where the highest tried cruise line is first blocked, and the surface there, for the refusal.
        float const ax = sx + ux * climbDist, ay = sy + uy * climbDist, bx = x - ux * descDist, by = y - uy * descDist;
        float const run = std::hypot(bx - ax, by - ay);
        uint32 const segs = std::max<uint32>(1, uint32(run / stepLen));
        for (uint32 i = 0; i < segs; ++i)
        {
            float const t0 = float(i) / float(segs), t1 = float(i + 1) / float(segs);
            float const x0 = ax + (bx - ax) * t0, y0 = ay + (by - ay) * t0, x1 = ax + (bx - ax) * t1, y1 = ay + (by - ay) * t1;
            if (cruiseClear(x0, y0, x1, y1, lastCruise))
                continue;
            float const top = map->GetHeight(ps, x1, y1, probeTop, true, probeDepth);
            plan.HasBlock = true;
            plan.BlockX = x1;
            plan.BlockY = y1;
            return fail(fmt::format("vmap obstacle on the cruise line (cruise {:.0f} over ground up to {:.0f}; blocked between "
                "({:.0f}, {:.0f}) and ({:.0f}, {:.0f}), surface there {:.0f})", lastCruise, maxGround, x0, y0, x1, y1, top));
        }
        plan.HasBlock = true;
        plan.BlockX = (sx + x) * 0.5f;
        plan.BlockY = (sy + y) * 0.5f;
        return fail(fmt::format("vmap obstacle on the cruise line (cruise {:.0f} over ground up to {:.0f})", lastCruise, maxGround));
    }
    // The climb from the start and the descent onto the target are straight lines too; a roof, a wall or a
    // ceiling across either is flown through (the descent onto Mortwake's Tower's top floor went through its roof).
    // From the body (1 yd up) at the ends on the ground.
    if (!map->isInLineOfSight(ps, sx, sy, sz + FLIGHT_BODY_LIFT_YD, sx + ux * climbDist, sy + uy * climbDist, cruise,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        return fail("vmap obstacle on the climb");
    if (under && TerrainOnLine(map, ps, s, G3D::Vector3(sx + ux * climbDist, sy + uy * climbDist, cruise)))
        return fail("terrain on the climb");
    // A descent through a tree or a building beside the target is flown steeper, the way a player drops onto a spot
    // between them: half and a quarter of the run-in, each with the cruise line extended to it.
    {
        bool open = false;
        for (float const dd : { descDist, descDist * 0.5f, descDist * 0.25f })
        {
            if (map->isInLineOfSight(ps, x - ux * dd, y - uy * dd, cruise, x, y, z + FLIGHT_BODY_LIFT_YD, LINEOFSIGHT_ALL_CHECKS,
                    VMAP::ModelIgnoreFlags::Nothing)
                && (dd == descDist || map->isInLineOfSight(ps, x - ux * descDist, y - uy * descDist, cruise,
                    x - ux * dd, y - uy * dd, cruise, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)))
            {
                descDist = dd;
                open = true;
                break;
            }
        }
        if (!open)
            return fail("vmap obstacle on the descent");
        if (under && TerrainOnLine(map, ps, G3D::Vector3(x - ux * descDist, y - uy * descDist, cruise), t))
            return fail("terrain on the descent");
    }

    plan.Ok = true;
    plan.Cruise = cruise;
    plan.Dist2d = len;
    std::vector<G3D::Vector3>& path = plan.Path;
    path.emplace_back(sx, sy, sz);
    path.emplace_back(sx + ux * climbDist, sy + uy * climbDist, cruise);
    path.emplace_back(x - ux * descDist, y - uy * descDist, cruise);
    path.emplace_back(x, y, z);

    for (size_t i = 1; i < path.size(); ++i)
        plan.Length += (path[i] - path[i - 1]).length();
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanCoveredFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    bool startCovered, bool targetCovered, float headYd)
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    G3D::Vector3 const lift(0.0f, 0.0f, COVER_LEVEL_LIFT_YD);
    G3D::Vector3 const body(0.0f, 0.0f, FLIGHT_BODY_LIFT_YD);
    std::vector<G3D::Vector3> prefix = { s };
    G3D::Vector3 a = s;                 // where the middle leg starts
    bool aOnGround = true;
    std::string detail;
    if (startCovered)
    {
        std::string tally;
        std::vector<CoverGate> const exits = CoverGates(map, ps, s, std::atan2(t.y - s.y, t.x - s.x), headYd, tally);
        if (exits.empty())
            return fail(fmt::format("covered_exit: no heading has a clear level line out ({})", tally));
        CoverGate const& g = exits.front();
        prefix.push_back(s + lift);
        prefix.push_back(g.P);
        a = g.P;
        aOnGround = false;
        detail = fmt::format("exit ({:.1f}, {:.1f}, {:.1f}) heading {:.0f} at {:.0f} yd", g.P.x, g.P.y, g.P.z, g.HeadingDeg, g.Dist);
    }
    // The middle leg from a to b (b at the feet when it is a gate, the target on the ground otherwise): the direct line when
    // it is clear (the way a player flies low from one to the other), else the open climb/cruise/descend.
    auto middle = [&](G3D::Vector3 const& b, bool bOnGround, std::string& kind, std::string& why) -> std::vector<G3D::Vector3>
    {
        std::string const direct = DirectLineRefusal(map, ps, aOnGround ? a + body : a, bOnGround ? b + body : b, headYd);
        if (direct.empty())
        {
            kind = "direct";
            return { a, b };
        }
        FlightPlan const open = PlanOpenFlight(map, ps, a, b);
        if (open.Ok)
        {
            kind = "cruise";
            return open.Path;
        }
        why = fmt::format("direct: {}; cruise: {}", direct, open.Refusal);
        return {};
    };
    std::vector<G3D::Vector3> path;
    std::string kind;
    if (targetCovered)
    {
        std::string tally;
        std::vector<CoverGate> const entries = CoverGates(map, ps, t, std::atan2(a.y - t.y, a.x - t.x), headYd, tally);
        if (entries.empty())
            return fail(fmt::format("covered_entry: no heading has a clear level line in ({})", tally));
        std::string tried;
        for (CoverGate const& g : entries)
        {
            std::string why;
            std::vector<G3D::Vector3> const mid = middle(g.P, false, kind, why);
            if (mid.empty())
            {
                tried += fmt::format("{}h{:.0f}@{:.0f}: {}", tried.empty() ? "" : " | ", g.HeadingDeg, g.Dist, why);
                continue;
            }
            path = prefix;
            path.insert(path.end(), mid.begin() + 1, mid.end());
            path.push_back(t + lift);
            path.push_back(t);
            detail += fmt::format("{}entry ({:.1f}, {:.1f}, {:.1f}) heading {:.0f} at {:.0f} yd", detail.empty() ? "" : "; ",
                g.P.x, g.P.y, g.P.z, g.HeadingDeg, g.Dist);
            break;
        }
        if (path.empty())
            return fail(fmt::format("covered_entry: no entry point is reached from {} ({}; headings with no entry: {})",
                startCovered ? "the exit point" : "the start", tried, tally.empty() ? "none" : tally));
    }
    else
    {
        std::string why;
        std::vector<G3D::Vector3> const mid = middle(t, true, kind, why);
        if (mid.empty())
            return fail(fmt::format("covered_exit: the target is not reached from the exit point ({}; {})", detail, why));
        path = prefix;
        path.insert(path.end(), mid.begin() + 1, mid.end());
    }
    plan.Ok = true;
    plan.Shape = startCovered && targetCovered ? "covered_both" : (startCovered ? "covered_exit" : "covered_entry");
    plan.ShapeDetail = fmt::format("{}; middle {}", detail, kind);
    plan.Smooth = false;
    plan.Dist2d = std::hypot(t.x - s.x, t.y - s.y);
    plan.Path = std::move(path);
    for (size_t i = 0; i < plan.Path.size(); ++i)
    {
        plan.Cruise = std::max(plan.Cruise, plan.Path[i].z);
        if (i)
            plan.Length += (plan.Path[i] - plan.Path[i - 1]).length();
    }
    return plan;
}

bool BotTravelMgr::CutBackToOpenSky(Player* bot, G3D::Vector3 const& from, float x, float y, float z, float& ex, float& ey, float& ez,
    std::string& why, std::function<bool(float, float, float)> const& reject, bool walkRequired, bool wayOut) const
{
    // A candidate has open sky over it and a navmesh polygon under it: the top-down surface there is the ground (nothing
    // above it up to OPEN_SKY_YD: no roof, no arch, no overhang, no rib of a skeleton), is no building's interior
    // (IndoorColumn), and has a polygon. The leg's own approach line (target -> from, 2D) is searched first, up to
    // CUT_MAX_YD and never past the start; then the navmesh flood from the target's polygon (below); then, when the flood
    // has no target polygon or stops at its caps, the other headings around the target, ring by ring out to AROUND_MAX_YD,
    // the headings nearest the approach first in each ring, so the landing is the nearest qualifying point.
    constexpr float SAMPLE_YD = 2.0f;
    constexpr float CUT_MAX_YD = 40.0f;
    constexpr float AROUND_MAX_YD = 60.0f;
    constexpr float OPEN_SKY_YD = 40.0f;
    constexpr uint32 HEADINGS = 16;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const dx = from.x - x, dy = from.y - y;
    float const len = std::hypot(dx, dy);
    if (len < SAMPLE_YD)
    {
        why = "the bot is at the target";
        return false;
    }
    float const approach = std::atan2(dy, dx);
    float const approachYd = std::min(CUT_MAX_YD, len);
    // The terrain and the models load on the first height read, the navmesh tiles only with the map's grid: a target
    // beyond the grids the bot keeps loaded has no polygon to walk from until its grids load.
    constexpr float FLOOD_YD = 150.0f;
    map->LoadGridsInRange(x, y, FLOOD_YD);
    dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, x, y);
    // The open-sky point is where the target is walked from: a navmesh walk from it reaches the target (NORMAL),
    // or runs past PathGenerator's polygon cap toward it. A hill over a cave (the Deadmines' portal cave under the hill at
    // trigger 78) has open sky and a polygon but no walk down: its corridor ends on the hill. At most WALK_CALLS walks on the
    // approach line and AROUND_WALK_CALLS on the other headings, at most HEADING_WALK_CALLS failed ones per heading (a
    // heading that leads onto a hill or a ledge with no walk down fails again further out).
    constexpr uint32 WALK_CALLS = 8;
    constexpr uint32 AROUND_WALK_CALLS = 16;
    constexpr uint32 HEADING_WALK_CALLS = 2;
    uint32 roofed = 0, indoor = 0, nopoly = 0, raised = 0, nowalk = 0, rejected = 0, walkCalls = 0, aroundWalkCalls = 0;
    std::array<uint32, HEADINGS> headingFails = {};
    auto tally = [&]()
    {
        return fmt::format("indoor {}, roofed {}, no poly {}, raised {}, rejected {}, no walk {}, walks {}", indoor, roofed, nopoly,
            raised, rejected, nowalk, walkCalls + aroundWalkCalls);
    };
    // A target whose piece of navmesh has no open sky over it is entered by a verified open-world link (`bot_nav_link` kind
    // `drop`, from -> to, or `walk`, from either mouth when two-way) whose far mouth lies on that piece: the far mouth
    // within FLOOD_YD of the target and a walk from it to the target (NORMAL, or cut at the polygon cap). The landing is
    // this search's own answer for the link's near mouth (an open-sky point the near mouth is walked to from, since the near
    // mouth may itself lie on top of a model), and the walk takes the link from there (BotSteer PlanNavLink). One level
    // deep; only when walkRequired.
    // The links tried are appended to \a why either way.
    auto linkMouth = [&]() -> bool
    {
        static thread_local bool inLink = false;
        if (!walkRequired || wayOut || inLink || map->Instanceable())
            return false;
        std::string tried;
        float best = std::numeric_limits<float>::max();
        float bx = 0.0f, by = 0.0f, bz = 0.0f;
        auto tryLink = [&](BotNavLinks::Link const& link, G3D::Vector3 const& mouth, G3D::Vector3 const& foot)
        {
            if ((foot - G3D::Vector3(x, y, z)).length() > FLOOD_YD)
                return;
            PathGenerator walk(bot);
            walk.CalculatePath(foot.x, foot.y, foot.z, x, y, z, false);
            // NORMAL, or a corridor cut at PathGenerator's polygon cap.
            bool const capped = walk.GetPathType() == PATHFIND_INCOMPLETE && walk.GetPolyLength() >= MAX_PATH_LENGTH;
            if (walk.GetPathType() != PATHFIND_NORMAL && !capped)
            {
                tried += fmt::format("{}link{}:foot_walk:{}", tried.empty() ? "" : " ", link.Id, uint32(walk.GetPathType()));
                return;
            }
            float mx = 0.0f, my = 0.0f, mz = 0.0f;
            std::string sub;
            inLink = true;
            bool const ok = CutBackToOpenSky(bot, from, mouth.x, mouth.y, mouth.z, mx, my, mz, sub, reject, true);
            inLink = false;
            if (!ok)
            {
                tried += fmt::format("{}link{}:mouth:{}", tried.empty() ? "" : " ", link.Id, sub);
                return;
            }
            float const yd = (G3D::Vector3(mx, my, mz) - from).length();
            tried += fmt::format("{}link{}:ok:({:.1f}, {:.1f}, {:.1f}) {}", tried.empty() ? "" : " ", link.Id, mx, my, mz, sub);
            if (yd >= best)
                return;
            best = yd;
            bx = mx;
            by = my;
            bz = mz;
        };
        for (BotNavLinks::Link const& link : BotNavLinks::Copy(map->GetId()))
        {
            if (link.Kind != "drop" && link.Kind != "walk")
                continue;
            G3D::Vector3 const a(link.Ax, link.Ay, link.Az), b(link.Bx, link.By, link.Bz);
            tryLink(link, a, b);
            if (link.Bidirectional && link.Kind == "walk")
                tryLink(link, b, a);
        }
        if (best == std::numeric_limits<float>::max())
        {
            if (!tried.empty())
                why += fmt::format("; links: {}", tried);
            return false;
        }
        ex = bx;
        ey = by;
        ez = bz;
        why = fmt::format("the open-sky point of a link's near mouth onto the target's navmesh ({}); {}", tried, why);
        return true;
    };
    // Whether (px, py) qualifies; \a top receives its ground. \a k: the heading's index (0 the approach line).
    auto qualifies = [&](float px, float py, uint32 k, float& top) -> bool
    {
        top = BotSteer::TopSurface(map, ps, px, py, z);
        if (!(top > INVALID_HEIGHT))
            return false;
        if (BotSteer::IndoorColumn(map, ps, px, py, top))
        {
            ++indoor;
            return false;
        }
        if (!map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            ++roofed;
            return false;
        }
        // The top surface is a roof, not the ground, when a floor at the target's own level lies more than
        // RAISED_YD under it (the Defias Hideout's doorway: 2 yd back the top was the roof at z 54.6 over the 43.2 floor,
        // and the bot that landed there could not walk down). The ground outside the door is the landing.
        constexpr float RAISED_YD = 4.0f;
        float const under = map->GetHeight(ps, px, py, z + RAISED_YD, true, MAX_FALL_DISTANCE);
        if (under > INVALID_HEIGHT && top - under > RAISED_YD)
        {
            ++raised;
            return false;
        }
        BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, px, py, top, { 1.5f }, 2.0f);
        if (!poly.Found || std::fabs(poly.Z - top) > 2.0f)
        {
            ++nopoly;   // the top of an arch or a wall: no walk from it
            return false;
        }
        if (reject && reject(px, py, top))
        {
            ++rejected;
            return false;
        }
        if (!walkRequired)
            return true;
        uint32& calls = k ? aroundWalkCalls : walkCalls;
        if (calls >= (k ? AROUND_WALK_CALLS : WALK_CALLS) || headingFails[k] >= HEADING_WALK_CALLS)
        {
            ++nowalk;
            return false;
        }
        ++calls;
        PathGenerator walk(bot);
        if (wayOut)
            walk.CalculatePath(x, y, z, px, py, top, false);
        else
            walk.CalculatePath(px, py, top, x, y, z, false);
        uint32 const type = uint32(walk.GetPathType());
        bool const capped = type == PATHFIND_INCOMPLETE && walk.GetPolyLength() >= MAX_PATH_LENGTH;
        if (type != PATHFIND_NORMAL && !capped)
        {
            ++nowalk;
            ++headingFails[k];
            return false;
        }
        return true;
    };
    for (float d = SAMPLE_YD; d <= approachYd; d += SAMPLE_YD)
    {
        float top = 0.0f;
        float const px = x + std::cos(approach) * d, py = y + std::sin(approach) * d;
        if (!qualifies(px, py, 0, top))
            continue;
        ex = px;
        ey = py;
        ez = top;
        why = fmt::format("{:.0f} yd back from ({:.1f}, {:.1f}, {:.1f}) on the approach line ({})", d, x, y, z, tally());
        return true;
    }
    // The walk out from under the cover: the navmesh is flooded from the target's own polygon by walk cost (Detour's
    // Dijkstra search, up to FLOOD_YD around the target and FLOOD_POLYS polygons), and the landing is the cheapest polygon
    // whose centroid has open sky: the top-down surface there is that polygon's floor (within FLOOD_FLOOR_YD), a clear line
    // from it up OPEN_SKY_YD, no building's interior and no no-fly area. The flood itself is the walk, so no path is built;
    // but the navmesh has one-way steps (a drop into a pool), so a landing also needs the target on the navmesh reached from
    // it: a second flood, up to FLOOD_POLYS polygons, that ends without the target's polygon has walked a closed piece, and
    // none of its polygons is a landing. Under an overhang or inside a throne room the top-down surface over the radial lines is the rock
    // above, while the floor leads out to open sky past them. A flood that ends below its caps without one has walked the
    // whole piece of navmesh the target stands on: the target is cut off and no landing walks to it.
    // A flood that stops at its caps without one (a cavern under a mountain, whose mouth lies farther than FLOOD_YD of walk
    // from the target), or at the circle's edge with the navmesh going on past it, is run again over WIDE_FLOOD_YD and WIDE_FLOOD_POLYS on a query of its own, whose node pool holds
    // that many polygons (the map's shared query holds 1024).
    // A piece with no open sky and no link onto it is flooded once more for a mouth under a high overhang (a cave's ledge
    // behind a waterfall, a rock arch far over it): there a model more than OPEN_SKY_YD over the floor is no roof, and the
    // polygon is a landing only with a clear level line from it out to open sky (CoverGates), so a high-ceilinged cavern
    // stays cut off. The line's headings are fixed: the answer does not depend on where the bot is. At most
    // OVERHANG_GATE_CHECKS polygons are asked for that line.
    constexpr uint32 OVERHANG_GATE_CHECKS = 64;
    constexpr int FLOOD_POLYS = 512;
    constexpr float WIDE_FLOOD_YD = 600.0f;
    constexpr int WIDE_FLOOD_POLYS = 8192;
    constexpr float FLOOD_FLOOR_YD = 3.0f;
    std::string floodTally = walkRequired ? "no navmesh" : "no flood (no walk required)";
    if (query && walkRequired)
    {
        dtQueryFilter filter;
        float const point[3] = { y, z, x };
        dtPolyRef startRef = 0;
        float startAt[3] = { 0.0f, 0.0f, 0.0f };
        for (float const box : { 3.0f, 10.0f })
        {
            float const extents[3] = { box, 4.0f, box };
            if (dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &startRef, startAt)) && startRef)
                break;
            startRef = 0;
        }
        std::unordered_set<dtPolyRef> closed;
        // The polygon the landing stands on (beside a shelf's edge that is the one under the shelf's) and the point on it; 0
        // on a piece already found closed.
        auto const landingPoly = [&](dtNavMeshQuery const* q, float px, float py, float pz, float (&at)[3]) -> dtPolyRef
        {
            float const landing[3] = { py, pz, px }, box[3] = { 1.5f, 2.0f, 1.5f };
            dtPolyRef ref = 0;
            if (dtStatusFailed(q->findNearestPoly(landing, box, &filter, &ref, at)) || !ref || closed.contains(ref))
                return 0;
            return ref;
        };
        auto const leadsBack = [&](dtNavMeshQuery const* q, dtPolyRef ref, float const (&at)[3]) -> bool
        {
            constexpr float ANY_YD = 100000.0f;
            std::array<dtPolyRef, FLOOD_POLYS> reached;
            int count = 0;
            dtStatus const status = q->findPolysAroundCircle(ref, at, ANY_YD, &filter, reached.data(), nullptr, nullptr, &count, FLOOD_POLYS);
            if (dtStatusFailed(status) || count >= FLOOD_POLYS || dtStatusDetail(status, DT_BUFFER_TOO_SMALL)
                || dtStatusDetail(status, DT_OUT_OF_NODES) || std::find(reached.begin(), reached.begin() + count, startRef) != reached.begin() + count)
                return true;
            closed.insert(reached.begin(), reached.begin() + count);
            return false;
        };
        // Whether a polygon of the flood is linked to one the flood did not take: the circle ended it, not the piece's edge.
        auto const leavesCircle = [&](dtNavMeshQuery const* q, std::vector<dtPolyRef> const& polys, int count) -> bool
        {
            dtNavMesh const* const mesh = q->getAttachedNavMesh();
            std::unordered_set<dtPolyRef> const taken(polys.begin(), polys.begin() + count);
            for (int i = 0; i < count; ++i)
            {
                dtMeshTile const* tile = nullptr;
                dtPoly const* poly = nullptr;
                if (dtStatusFailed(mesh->getTileAndPolyByRef(polys[i], &tile, &poly)))
                    continue;
                for (unsigned int link = poly->firstLink; link != DT_NULL_LINK; link = tile->links[link].next)
                {
                    dtPolyRef const next = tile->links[link].ref;
                    dtMeshTile const* nextTile = nullptr;
                    dtPoly const* nextPoly = nullptr;
                    if (next && !taken.contains(next) && dtStatusSucceed(mesh->getTileAndPolyByRef(next, &nextTile, &nextPoly))
                        && filter.passFilter(next, nextTile, nextPoly))
                        return true;
                }
            }
            return false;
        };
        // One flood over \a radius and \a maxPolys on \a q: true with the landing in ex/ey/ez and \a why; \a capped tells
        // whether it stopped at its caps; its tally goes to floodTally. \a overhang: the landings under a high overhang.
        auto flood = [&](dtNavMeshQuery const* q, float radius, int maxPolys, bool& capped, bool overhang) -> bool
        {
            auto const started = std::chrono::steady_clock::now();
            std::vector<dtPolyRef> polys(maxPolys);
            std::vector<float> cost(maxPolys);
            int count = 0;
            dtStatus const status = q->findPolysAroundCircle(startRef, startAt, radius, &filter, polys.data(), nullptr, cost.data(),
                &count, maxPolys);
            capped = count >= maxPolys || dtStatusDetail(status, DT_BUFFER_TOO_SMALL) || dtStatusDetail(status, DT_OUT_OF_NODES)
                || leavesCircle(q, polys, count);
            std::vector<int> byCost(count);
            std::iota(byCost.begin(), byCost.end(), 0);
            std::sort(byCost.begin(), byCost.end(), [&](int a, int b) { return cost[a] < cost[b]; });
            float reach = 0.0f;
            for (int i = 0; i < count; ++i)
                reach = std::max(reach, cost[i]);
            uint32 fCovered = 0, fRoofed = 0, fIndoor = 0, fNoFly = 0, fRejected = 0, fClosed = 0, fNoGate = 0, gateChecks = 0;
            dtNavMesh const* const mesh = q->getAttachedNavMesh();
            int found = -1;
            float fx = 0.0f, fy = 0.0f, fz = 0.0f;
            for (int i : byCost)
            {
                dtMeshTile const* tile = nullptr;
                dtPoly const* poly = nullptr;
                if (dtStatusFailed(mesh->getTileAndPolyByRef(polys[i], &tile, &poly)) || !poly->vertCount
                    || poly->getType() != DT_POLYTYPE_GROUND)
                    continue;
                float centroid[3] = { 0.0f, 0.0f, 0.0f };
                for (uint8 v = 0; v < poly->vertCount; ++v)
                    dtVadd(centroid, centroid, &tile->verts[poly->verts[v] * 3]);
                dtVscale(centroid, centroid, 1.0f / float(poly->vertCount));
                float on[3] = { centroid[0], centroid[1], centroid[2] };
                if (dtStatusFailed(q->closestPointOnPoly(polys[i], centroid, on, nullptr)))
                    continue;
                float const px = on[2], py = on[0], floor = on[1];
                float const top = overhang
                    ? std::max(map->GetHeight(ps, px, py, floor + FLOOD_FLOOR_YD, true, 2.0f * FLOOD_FLOOR_YD), map->GetGridHeight(ps, px, py))
                    : BotSteer::TopSurface(map, ps, px, py, floor);
                if (!(top > INVALID_HEIGHT) || std::fabs(top - floor) > FLOOD_FLOOR_YD)
                {
                    ++fCovered;
                    continue;
                }
                if (BotSteer::IndoorColumn(map, ps, px, py, top))
                {
                    ++fIndoor;
                    continue;
                }
                if (!map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                {
                    ++fRoofed;
                    continue;
                }
                if (AreaRefusesFlying(map, ps, px, py, top))
                {
                    ++fNoFly;
                    continue;
                }
                if (overhang)
                {
                    std::string gateTally;
                    if (gateChecks >= OVERHANG_GATE_CHECKS || (++gateChecks, CoverGates(map, ps, G3D::Vector3(px, py, top), 0.0f,
                        std::max(bot->GetCollisionHeight(), 2.0f), gateTally).empty()))
                    {
                        ++fNoGate;
                        continue;
                    }
                }
                float at[3] = { 0.0f, 0.0f, 0.0f };
                dtPolyRef const landingRef = wayOut ? 0 : landingPoly(q, px, py, top, at);
                if (!wayOut && !landingRef)
                {
                    ++fClosed;
                    continue;
                }
                if (reject && reject(px, py, wayOut ? floor : top))
                {
                    ++fRejected;
                    continue;
                }
                // The second flood comes last: it runs once per closed piece and once for the landing taken.
                if (!wayOut && !leadsBack(q, landingRef, at))
                {
                    ++fClosed;
                    continue;
                }
                found = i;
                fx = px;
                fy = py;
                fz = wayOut ? floor : top;
                break;
            }
            long long const us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started).count();
            floodTally = fmt::format("{}flood {} polygons{} within {:.0f} yd, walk reach {:.0f} yd, covered {}, roofed {}, indoor {}, "
                "no-fly {}, no line out {}, no way back {}, rejected {}, {} us", overhang ? "high overhang " : floodTally.empty() ? "" : floodTally + "; wide ", count,
                capped ? " (capped)" : "", radius, reach, fCovered, fRoofed, fIndoor, fNoFly, fNoGate, fClosed, fRejected, us);
            if (found < 0)
                return false;
            ex = fx;
            ey = fy;
            ez = fz;
            why = fmt::format("{:.0f} yd of walk from ({:.1f}, {:.1f}, {:.1f}) by the navmesh flood ({}; approach line: {})",
                cost[found], x, y, z, floodTally, tally());
            return true;
        };
        if (!startRef)
            floodTally = "no target polygon";
        else
        {
            floodTally.clear();
            bool capped = false;
            if (flood(query, FLOOD_YD, FLOOD_POLYS, capped, false))
                return true;
            if (capped)
            {
                struct QueryFree { void operator()(dtNavMeshQuery* q) const { dtFreeNavMeshQuery(q); } };
                static thread_local std::unique_ptr<dtNavMeshQuery, QueryFree> wide(dtAllocNavMeshQuery());
                map->LoadGridsInRange(x, y, WIDE_FLOOD_YD);
                // The map's own query again: the grids just loaded may have added tiles to the mesh it is attached to.
                query = BotSteer::NavQuery(map, ps, x, y);
                if (wide && query && dtStatusSucceed(wide->init(query->getAttachedNavMesh(), WIDE_FLOOD_POLYS)))
                {
                    if (flood(wide.get(), WIDE_FLOOD_YD, WIDE_FLOOD_POLYS, capped, false))
                        return true;
                }
                else
                    floodTally += "; wide flood: no query";
            }
            if (!capped)
            {
                why = fmt::format("the target's navmesh is cut off from open sky: {} (approach line: {})", floodTally, tally());
                if (linkMouth())
                    return true;
                bool overhangCapped = false;
                if (flood(query, FLOOD_YD, FLOOD_POLYS, overhangCapped, true))
                    return true;
                why += fmt::format("; {}", floodTally);
                return false;
            }
        }
    }
    // The heading order: the approach line's neighbours first (+-1 step, +-2, ...), the opposite heading last; the
    // approach line itself (index 0) only past the part searched above.
    constexpr float STEP = 2.0f * float(M_PI) / float(HEADINGS);
    std::array<std::pair<uint32, float>, HEADINGS> order;
    order[0] = { 0, 0.0f };
    for (uint32 k = 1, n = 1; k < HEADINGS / 2; ++k)
    {
        order[n++] = { 2 * k - 1, STEP * float(k) };
        order[n++] = { 2 * k, -STEP * float(k) };
    }
    order[HEADINGS - 1] = { HEADINGS - 1, float(M_PI) };
    for (float d = SAMPLE_YD; d <= AROUND_MAX_YD; d += SAMPLE_YD)
        for (auto const& [k, off] : order)
        {
            if (k == 0 && d <= approachYd)
                continue;
            float const h = approach + off;
            float top = 0.0f;
            float const px = x + std::cos(h) * d, py = y + std::sin(h) * d;
            if (!qualifies(px, py, k, top))
                continue;
            ex = px;
            ey = py;
            ez = top;
            why = fmt::format("{:.0f} yd out from ({:.1f}, {:.1f}, {:.1f}) at {:+.0f} deg off the approach line ({})", d, x, y, z,
                off * 180.0f / float(M_PI), tally());
            return true;
        }
    why = fmt::format("no open-sky navmesh point within {:.0f} yd on the approach line nor {:.0f} yd around the target ({}; {})",
        approachYd, AROUND_MAX_YD, tally(), floodTally);
    return linkMouth();
}

bool BotTravelMgr::AtInteractLanding(Player* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && flight->InteractLanding && flight->Done && flight->LandedAtEnd && !flight->Refused
        && std::fabs(flight->X - x) < 1.0f && std::fabs(flight->Y - y) < 1.0f && !InAir(bot)
        && Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
}

bool BotTravelMgr::LandNearNpc(Player* bot, Creature const* npc, Creature const* threat, float rangeYd, float& ex, float& ey, float& ez,
    std::string& why) const
{
    // A candidate has open sky over it and a navmesh polygon under it, as CutBackToOpenSky's candidates do.
    constexpr float OPEN_SKY_YD = 40.0f;
    constexpr uint32 HEADINGS = 16;
    constexpr float STEP_YD = 1.5f;
    constexpr float MAX_RING_YD = 24.0f;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const nx = npc->GetPositionX(), ny = npc->GetPositionY(), nz = npc->GetPositionZ();
    map->LoadGridsInRange(nx, ny, 60.0f);
    dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, nx, ny);
    float const reaches = npc->GetCombatReach() + bot->GetCombatReach();
    float bestThreatYd = -1.0f;
    uint32 tried = 0, inRange = 0;
    for (float r = STEP_YD; r <= MAX_RING_YD; r += STEP_YD)
        for (uint32 k = 0; k < HEADINGS; ++k)
        {
            float const a = float(k) * (2.0f * float(M_PI) / float(HEADINGS));
            float const px = nx + std::cos(a) * r, py = ny + std::sin(a) * r;
            float const top = map->GetHeight(ps, px, py, nz + 1.0f, true, 200.0f);
            if (!(top > INVALID_HEIGHT))
                continue;
            ++tried;
            // Unit::GetDistance: the 3D distance less both combat reaches, from the bot standing on the ground.
            float const d3 = std::sqrt(r * r + (top - nz) * (top - nz)) - reaches;
            if (d3 > rangeYd)
                continue;
            ++inRange;
            if (BotSteer::IndoorColumn(map, ps, px, py, top)
                || !map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                continue;
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, px, py, top, { 1.5f }, 2.0f);
            if (!poly.Found || std::fabs(poly.Z - top) > 2.0f)
                continue;
            float const threatYd = std::hypot(px - threat->GetPositionX(), py - threat->GetPositionY());
            if (threatYd > bestThreatYd)
            {
                bestThreatYd = threatYd;
                ex = px;
                ey = py;
                ez = top;
            }
        }
    if (bestThreatYd < 0.0f)
    {
        why = fmt::format("no open-sky navmesh point within {:.1f} yd of entry {} ({} sampled, {} in range)", rangeYd, npc->GetEntry(), tried, inRange);
        return false;
    }
    why = fmt::format("{:.1f} yd from entry {} at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the threat ({} sampled, {} in range)",
        std::sqrt((ex - nx) * (ex - nx) + (ey - ny) * (ey - ny) + (ez - nz) * (ez - nz)), npc->GetEntry(), nx, ny, nz, bestThreatYd, tried, inRange);
    return true;
}

std::vector<Creature*> BotTravelMgr::AboveLevelThreats(Player* bot, float x, float y, float radius) const
{
    std::vector<Creature*> threats;
    int32 const maxAbove = sBotConfig->Questing.MaxTargetLevelDelta;
    if (maxAbove < 0)
        return threats;
    Map* const map = bot->GetMap();
    // A point beyond the grids the bot keeps loaded has no creatures until its grids load: unloaded reads as clear.
    map->LoadGridsInRange(x, y, radius);
    struct AboveLevel
    {
        Player const* Bot;
        int32 MaxAbove;
        bool operator()(Creature* c) const
        {
            return BotAggroMap::IsThreat(c, Bot, /*evading*/ true) && BotAggroMap::IsAboveLevel(c, Bot, MaxAbove);
        }
    } check{ bot, maxAbove };
    Trinity::CreatureListSearcher searcher(bot, threats, check);
    Cell::VisitGridObjects(x, y, map, searcher, radius);
    return threats;
}

std::vector<Creature*> BotTravelMgr::AllThreats(Player* bot, float x, float y, float radius) const
{
    std::vector<Creature*> threats;
    Map* const map = bot->GetMap();
    map->LoadGridsInRange(x, y, radius);
    struct AnyThreat
    {
        Player const* Bot;
        bool operator()(Creature* c) const { return BotAggroMap::IsThreat(c, Bot, /*evading*/ true); }
    } check{ bot };
    Trinity::CreatureListSearcher searcher(bot, threats, check);
    Cell::VisitGridObjects(x, y, map, searcher, radius);
    return threats;
}

Creature* BotTravelMgr::ThreatCovering(std::vector<Creature*> const& threats, Player const* bot, float x, float y, float z, float* reach,
    float* yd)
{
    Creature* nearest = nullptr;
    float nearestYd = 0.0f;
    G3D::Vector3 const p(x, y, z);
    for (Creature* c : threats)
    {
        // A creature evading home is judged where it will stand again.
        Position const at = c->IsInEvadeMode() ? c->GetHomePosition() : c->GetPosition();
        float lineYd = 0.0f;
        if (!BotAggroMap::CoversPoint(c, at, bot, p, lineYd) || (nearest && lineYd >= nearestYd))
            continue;
        nearest = c;
        nearestYd = lineYd;
    }
    if (nearest)
    {
        if (reach)
            *reach = BotAggroMap::Reach(nearest, bot);
        if (yd)
            *yd = nearestYd;
    }
    return nearest;
}

std::string BotTravelMgr::DescribeThreat(Creature const* c, Player const* bot, float reach, float yd)
{
    return fmt::format("entry {} spawn {} level {}, reach {:.1f} yd, at {:.1f} yd", c->GetEntry(), c->GetSpawnId(),
        c->GetLevelForTarget(bot), reach, yd);
}

bool BotTravelMgr::PointHeldAloft(Player const* bot, float x, float y, float z)
{
    constexpr float ALOFT_BOX_YD = 1.0f;
    constexpr float ALOFT_SEARCH_YD = 30.0f;
    constexpr float ALOFT_HOLD_YD = 1.0f;
    float const floor = BotSteer::NavFloorZ(bot->GetMap(), bot->GetPhaseShift(), x, y, z, ALOFT_BOX_YD, ALOFT_SEARCH_YD);
    if (std::isnan(floor) || z - floor <= FLOOR_YD)
        return false;
    float const held = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, z + 0.5f, true, 100.0f);
    return held > INVALID_HEIGHT && std::fabs(held - z) <= ALOFT_HOLD_YD;
}

bool BotTravelMgr::WaitsOutCast(Player const* bot)
{
    if (!bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    if (Spell const* generic = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL); generic && generic->getState() != SPELL_STATE_FINISHED)
        return true;
    Spell const* channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return !channel || !channel->GetSpellInfo()->IsMoveAllowedChannel() || channel->GetSpellInfo()->GetMaxDuration() >= 0;
}

bool BotTravelMgr::CanFlyByTravel(Player const* bot)
{
    return bot && sBotConfig->Travel.Flight.Enabled
        && (bot->HasSpell(SKYRIDING_BASICS_SPELL) || bot->GetSkillValue(SKILL_RIDING) >= 225);
}

uint32 BotTravelMgr::HostilesOnWalkLine(Player* bot, float x, float y, float z, std::string& who) const
{
    who.clear();
    Map* const map = bot->GetMap();
    float const sx = bot->GetPositionX(), sy = bot->GetPositionY(), sz = bot->GetPositionZ();
    float const dx = x - sx, dy = y - sy, dz = z - sz;
    float const len2 = dx * dx + dy * dy + dz * dz;
    // Every creature whose aggro radius (at most 45 yd, Creature::GetAttackDistance) can reach the line: around its
    // midpoint, half its length plus that.
    constexpr float MAX_AGGRO_YD = 45.0f;
    float const radius = std::sqrt(len2) * 0.5f + MAX_AGGRO_YD + 10.0f;
    struct AnyCreature
    {
        bool operator()(Creature* c) const { return c != nullptr; }
    } check;
    std::vector<Creature*> creatures;
    Trinity::CreatureListSearcher searcher(bot, creatures, check);
    Cell::VisitGridObjects(sx + dx * 0.5f, sy + dy * 0.5f, map, searcher, radius);

    struct Hit { float Line; uint32 Entry; uint64 Spawn; };
    std::vector<Hit> hits;
    uint32 notHostile = 0, notAggressive = 0, offLine = 0, atTarget = 0, offFloor = 0;
    for (Creature* c : creatures)
    {
        if (!c->IsAlive() || !c->IsInWorld() || c->IsInEvadeMode() || c->IsCivilian() || !c->IsVisible() || c->IsImmuneToPC()
            || c->HasUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE)) || !c->IsHostileTo(bot) || c->IsNeutralToAll())
        {
            ++notHostile;
            continue;
        }
        if (!c->HasReactState(REACT_AGGRESSIVE))
        {
            ++notAggressive;
            continue;
        }
        float const cx = c->GetPositionX(), cy = c->GetPositionY(), cz = c->GetPositionZ();
        // The reach CanStartAttack tests (IsWithinDistInMap: the aggro radius, the creature's combat distance and both
        // combat reaches), and its height rule for a creature that cannot fly.
        float const reach = BotAggroMap::Reach(c, bot);
        if (reach <= 0.0f)
            continue;
        // The target lies among them: the flight lands there too, so it avoids nothing.
        if (c->GetExactDist(x, y, z) <= reach)
        {
            ++atTarget;
            continue;
        }
        // The walk's nearest point to the creature (2D), on the floor under the straight line there: the bot walks the
        // ground, not the chord between its two ends.
        float const len2d2 = dx * dx + dy * dy;
        float t = len2d2 > 0.0f ? ((cx - sx) * dx + (cy - sy) * dy) / len2d2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const px = sx + dx * t, py = sy + dy * t;
        float const flat = std::hypot(cx - px, cy - py);
        if (flat > reach)
        {
            ++offLine;
            continue;
        }
        float pz = sz + dz * t;
        float const floor = map->GetHeight(bot->GetPhaseShift(), px, py, pz + 5.0f, true, 50.0f);
        if (floor > INVALID_HEIGHT)
            pz = floor;
        float const line = std::sqrt(flat * flat + (cz - pz) * (cz - pz));
        if ((!c->CanFly() && std::fabs(cz - pz) - (c->GetCombatReach() + bot->GetCombatReach()) > CREATURE_Z_ATTACK_RANGE) || line > reach)
        {
            ++offFloor;
            continue;
        }
        hits.push_back({ line, c->GetEntry(), c->GetSpawnId() });
    }
    std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) { return a.Line < b.Line; });
    for (size_t i = 0; i < hits.size() && i < 5; ++i)
        who += fmt::format("{}{} spawn {} at {:.1f} yd", i ? ", " : "", hits[i].Entry, hits[i].Spawn, hits[i].Line);
    // The verdict, with what each rule left out: the creatures searched, not hostile/attackable, not aggressive, whose
    // aggro reach covers the target, off the line (2D), off the line's floor (height).
    BotEvent("Travel", "flight", "walk_line").Bot(bot).Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("yd", std::sqrt(len2))
        .UInt("creatures", uint32(creatures.size())).UInt("not_hostile", notHostile).UInt("not_aggressive", notAggressive)
        .UInt("at_target", atTarget).UInt("off_line", offLine).UInt("off_floor", offFloor).UInt("hostiles", uint32(hits.size()))
        .Str("who", who).Emit();
    return uint32(hits.size());
}

namespace
{
    /// The bot stands at a leg's launch point within this of it, and the walk there takes at most this long.
    constexpr float LAUNCH_ARRIVE_YD = 3.0f;
    constexpr uint32 LAUNCH_WALK_MS = 120000;

    /// A FindFlightGate search that finds nothing plans many flights: it is not run again for the leg's target for a while.
    bool GateSearchHeld(BotTravelFlightLeg const& leg)
    {
        constexpr uint32 GATE_NONE_RETRY_MS = 120000;
        return leg.GateNoneMs && getMSTimeDiff(leg.GateNoneMs, getMSTime()) < GATE_NONE_RETRY_MS;
    }

    bool LegIsTo(BotTravelFlightLeg const& leg, float x, float y)
    {
        return std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;
    }

    void SetLaunch(BotTravelFlightLeg& leg, G3D::Vector3 const& launch)
    {
        leg.Refused = true;
        leg.Launch = true;
        leg.LaunchX = launch.x;
        leg.LaunchY = launch.y;
        leg.LaunchZ = launch.z;
    }

    /// Travel.flight.leg how=fly, from the bot's position to the leg's target.
    BotEvent FlyLegEvent(Player* bot, float x, float y, float z, char const* result, char const* walkBlocked)
    {
        BotEvent ev("Travel", "flight", "leg");
        ev.Bot(bot).Str("how", "fly").Str("result", result)
            .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
            .Real("to_x", x).Real("to_y", y).Real("to_z", z);
        if (walkBlocked)
            ev.Str("reason", "walk_blocked").Str("walk_blocked", walkBlocked).Real("min_dist", sBotConfig->Travel.Flight.MinDistance)
                .Real("dist2d", bot->GetExactDist2d(x, y)).Real("dist3d", bot->GetExactDist(x, y, z));
        return ev;
    }

    void EmitWalkToLaunch(Player* bot, BotTravelFlightLeg const& leg, float x, float y, float z, char const* walkBlocked,
        std::string const& why, std::string const& launchWhy)
    {
        FlyLegEvent(bot, x, y, z, "walk_to_launch", walkBlocked).Str("why", why)
            .Real("launch_x", leg.LaunchX).Real("launch_y", leg.LaunchY).Real("launch_z", leg.LaunchZ)
            .Real("launch_yd", bot->GetExactDist(leg.LaunchX, leg.LaunchY, leg.LaunchZ)).Str("launch", launchWhy).Emit();
    }

    /// TryStartMount's place rules at a point: outdoors by the core's test, in an area with ground mounts.
    bool MountablePlace(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        PositionFullTerrainStatus status;
        map->GetFullTerrainStatusForPosition(ps, x, y, z, status);
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(status.areaId);
        return status.outdoors && (!area || area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts));
    }
}

bool BotTravelMgr::FindFlightGate(Player* bot, G3D::Vector3 const& covered, G3D::Vector3 const& other, bool wayOut, G3D::Vector3& point,
    std::string& why, bool mountable) const
{
    // Each candidate is a whole flight plan; a refused one speaks for the ground around it.
    constexpr uint32 PLANS = 8;
    constexpr float SPACING_YD = 25.0f;
    uint32 const started = getMSTime();
    std::vector<G3D::Vector3> refused;
    std::string last;
    auto const blocked = [&](float px, float py, float pz)
    {
        G3D::Vector3 const p(px, py, pz);
        if (mountable && !MountablePlace(bot->GetMap(), bot->GetPhaseShift(), px, py, pz))
            return true;
        if (refused.size() >= PLANS || std::ranges::any_of(refused, [&](G3D::Vector3 const& r) { return (r - p).length() < SPACING_YD; }))
            return true;
        G3D::Vector3 const& from = wayOut ? p : other;
        G3D::Vector3 const& to = wayOut ? other : p;
        FlightPlan const plan = PlanFlightLine(bot, to.x, to.y, to.z, /*covered*/ true, &from);
        if (plan.Ok)
            return false;
        refused.push_back(p);
        last = plan.Refusal;
        return true;
    };
    std::string cut;
    bool const found = CutBackToOpenSky(bot, other, covered.x, covered.y, covered.z, point.x, point.y, point.z, cut, blocked,
        /*walkRequired*/ true, wayOut);
    why = fmt::format("{} ({} places refused{}{}, {} ms)", cut, refused.size(), last.empty() ? "" : ", the last: ", last,
        getMSTimeDiff(started, getMSTime()));
    return found;
}

bool BotTravelMgr::LaunchWalk(Player const* bot, float x, float y, float& lx, float& ly, float& lz) const
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    LaunchState const launch = GetLaunchState(bot, x, y);
    if (!flight || launch == LaunchState::None || launch == LaunchState::Expired)
        return false;
    lx = flight->LaunchX;
    ly = flight->LaunchY;
    lz = flight->LaunchZ;
    return true;
}

BotTravelMgr::LaunchState BotTravelMgr::GetLaunchState(Player const* bot, float x, float y) const
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    if (!flight || !flight->Launch || !LegIsTo(*flight, x, y))
        return LaunchState::None;
    if (getMSTimeDiff(flight->AtMs, getMSTime()) >= LAUNCH_WALK_MS)
        return LaunchState::Expired;
    return Distance3D(bot, flight->LaunchX, flight->LaunchY, flight->LaunchZ) > LAUNCH_ARRIVE_YD ? LaunchState::Walking : LaunchState::There;
}

void BotTravelMgr::EndLaunchWalk(Player* bot)
{
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || !flight->Launch)
        return;
    flight->Launch = false;
    flight->GateNoneMs = std::max<uint32>(getMSTime(), 1);
}

bool BotTravelMgr::StartLaunchWalk(Player* bot, float x, float y, float z, char const* walkBlocked, float maxYd)
{
    if (!CanFlyByTravel(bot) || bot->GetLevel() < MOUNT_MIN_LEVEL || bot->IsInCombat() || bot->IsInFlight() || bot->GetTransport()
        || bot->GetVehicle() || bot->GetMap()->IsDungeon())
        return false;
    BotTravelState& state = StateFor(bot);
    if (!state.Flight)
        state.Flight.emplace();
    BotTravelState::FlightLeg& leg = *state.Flight;
    bool const sameTarget = LegIsTo(leg, x, y);
    if (sameTarget && GateSearchHeld(leg))
        return false;
    leg = BotTravelState::FlightLeg{ x, y, z, false, true, getMSTime(), x, y, z };
    std::string const why = fmt::format("the bot is indoors (area {}) and cannot mount", bot->GetAreaId());
    G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 launch;
    std::string launchWhy;
    if (!FindFlightGate(bot, here, G3D::Vector3(x, y, z), /*wayOut*/ true, launch, launchWhy, /*mountable*/ true))
    {
        leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
        FlyLegEvent(bot, x, y, z, "refused", walkBlocked).Str("why", fmt::format("{}; no launch point: {}", why, launchWhy)).Emit();
        return false;
    }
    if (maxYd > 0.0f && (launch - here).length() > maxYd)
    {
        leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
        FlyLegEvent(bot, x, y, z, "refused", walkBlocked).Str("why", fmt::format("{}; the launch point is {:.0f} yd away, over {:.0f}: {}", why,
            (launch - here).length(), maxYd, launchWhy)).Emit();
        return false;
    }
    SetLaunch(leg, launch);
    EmitWalkToLaunch(bot, leg, x, y, z, walkBlocked, why, launchWhy);
    return true;
}

bool BotTravelMgr::TryFlyTo(Player* bot, float x, float y, float z, char const* walkBlocked, BotFlightInteract const* interact)
{
    if (!sBotConfig->Travel.Flight.Enabled || !bot->IsMounted())
        return false;
    if (bot->IsInFlight())   // A taxi ride (not IsFlying): the rider is mounted but the taxi moves it
        return false;
    // A passenger of a transport is carried by it; its leaving is the transport boarding driver's (a take-off).
    if (bot->GetTransport() || bot->GetVehicle())
        return false;

    BotTravelState& state = StateFor(bot);
    if (!state.Flight)
        state.Flight.emplace();
    BotTravelState::FlightLeg& leg = *state.Flight;
    bool sameTarget = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;

    // One leg per bot, and more than one caller per tick can ask for a flight (two MoveToArriving
    // callers with different targets). A launched leg that is still in the air belongs to the call
    // that launched it: a short-target or other-target call must not overwrite it - the overwrite
    // (and the short call's reset to (0,0)) would cancel the flight every tick, so neither caller
    // would ever fly. The bot is moving under the spline; the other caller waits for the landing.
    // A launched leg is the only one with a target, Done and Refused both false (a short call
    // stores (0,0), a refusal sets Refused).
    bool const legLaunched = !leg.Done && !leg.Refused && (leg.X != 0.0f || leg.Y != 0.0f);
    if (!sameTarget && legLaunched && (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000))
        return true;
    // A leg that waits for the walk to its launch point is planned again there, or once the walk takes too long; that plan
    // looks for no other launch point.
    bool launchDone = false;
    if (sameTarget && leg.Launch)
    {
        if (Distance3D(bot, leg.LaunchX, leg.LaunchY, leg.LaunchZ) > LAUNCH_ARRIVE_YD && getMSTimeDiff(leg.AtMs, getMSTime()) < LAUNCH_WALK_MS)
            return false;
        if (bot->IsInCombat())
            return false;
        leg.Launch = false;
        launchDone = true;
        sameTarget = false;
    }
    // A blocked walk's flight is asked once per hop; a held refusal of this target (a short or not-worth leg)
    // does not answer it - it plans again with the walk's verdict.
    if (sameTarget && leg.Refused && walkBlocked)
        sameTarget = false;
    // Nor does a leg that is over answer it for a target on another floor (it landed on the mountain over a pass's floor),
    // or for a bot that has since left a target the leg ended at and finds the walk back blocked. A leg that ended at
    // another point (the open-sky point of a covered target) stays done: the walk in leads away from it.
    if (sameTarget && leg.Done && walkBlocked && (std::fabs(leg.Z - z) > FLOOR_YD
        || (std::hypot(leg.EndX - x, leg.EndY - y, leg.EndZ - z) <= FLOOR_YD && Distance3D(bot, x, y, z) > FLOOR_YD)))
        sameTarget = false;
    if (sameTarget && leg.Refused)
    {
        if (getMSTime() - leg.AtMs < leg.RetryMs)
            return false;
        sameTarget = false;                                // retry after 30 s
    }
    if (sameTarget && !leg.Done)
    {
        if (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000)
            return true;                                   // still in the air leg (the launch is queued a tick)
        leg.Done = true;
        leg.LandedAtEnd = Distance3D(bot, leg.EndX, leg.EndY, leg.EndZ) <= FLIGHT_CUT_SHORT_YD;
        EmitLanded(bot, leg.EndX, leg.EndY, leg.EndZ);
        if (FlightEndedDown(bot, leg.EndX, leg.EndY, leg.EndZ))
            bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        return false;
    }
    // A leg that "landed" far from its target was cut short (a logout mid-flight - the forced relog
    // right after 66589 is accepted lands the bot on Stormwind Keep's roof, 546 yd short of the flight master's
    // tower). Done for that target would refuse every later flight to it and leave the bot to walk a route the
    // flight was chosen for; it plans again instead.
    // The bot-vs-target distances of a flight are 3D (Distance3D), as the air-vs-ride comparison is. A leg is cut
    // short only when the bot stands neither at the leg's own planned end (EndX/EndY/EndZ: the target, or the open-sky
    // point of a covered target) nor at the target: a leg that landed where it was planned to land is done for that target,
    // even under or over it - planned again it lands at the same place (with a blocked walk, a re-fly loop). A leg that
    // landed at its planned end stays done when the walk from there leads away (LandedAtEnd: the way into Jangolode Mine
    // from its open-sky point winds out to the mouth first, 100 yd and more from both, and a flight back would restart it).
    if (sameTarget && leg.Done && (leg.LandedAtEnd || Distance3D(bot, leg.EndX, leg.EndY, leg.EndZ) <= FLIGHT_CUT_SHORT_YD
        || Distance3D(bot, x, y, z) <= FLIGHT_CUT_SHORT_YD))
        return false;

    // No leg is launched in combat. The combat layer dismounts a bot to attack or cast (BotAI's attack,
    // BotRotationMgr's cast), and a dismount does not stop the launched spline: the bot flew on unmounted and fought
    // from the air at z 61 (SPELL_FAILED_LINE_OF_SIGHT) until the spline ended 116 yd short. Not a remembered
    // refusal - the leg is planned again once the fight is over. A leg already in the air is kept (above).
    if (bot->IsInCombat())
        return false;

    uint32 const gateNoneMs = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f ? leg.GateNoneMs : 0;
    leg = BotTravelState::FlightLeg{ x, y, z, false, false, getMSTime(), x, y, z };
    leg.GateNoneMs = gateNoneMs;

    float const minDist = sBotConfig->Travel.Flight.MinDistance;
    float const dist3d = Distance3D(bot, x, y, z);
    // A leg under the minimum, or one the air does not shorten, is still flown when the walk would take the bot
    // through hostile creatures that would attack it (HostilesOnWalkLine) - the way a player mounts at a door and flies
    // over the camp in front of it. The verdict is kept SHORT_LEG_CHECK_MS for the same target.
    constexpr uint32 SHORT_LEG_CHECK_MS = 1000;
    auto walkLineHostiles = [&](float tx, float ty, float tz, std::string& who) -> uint32
    {
        BotTravelState::ShortLegCheck& c = state.ShortLeg;
        uint32 const nowMs = getMSTime();
        if (c.AtMs && std::fabs(c.X - tx) < 1.0f && std::fabs(c.Y - ty) < 1.0f && getMSTimeDiff(c.AtMs, nowMs) < SHORT_LEG_CHECK_MS)
        {
            who = c.Who;
            return c.Hostiles;
        }
        c.X = tx;
        c.Y = ty;
        c.AtMs = nowMs;
        c.Hostiles = HostilesOnWalkLine(bot, tx, ty, tz, c.Who);
        who = c.Who;
        return c.Hostiles;
    };
    uint32 hostiles = 0;
    std::string hostilesWho;
    // A walk that cannot reach the point is flown at any distance (the PlanFlightLine checks below still hold).
    if (dist3d < minDist && !walkBlocked)
    {
        hostiles = walkLineHostiles(x, y, z, hostilesWho);
        if (!hostiles)
        {
            leg.X = leg.Y = 0.0f;                          // too short: not a remembered refusal
            return false;
        }
        leg.RetryMs = SHORT_LEG_CHECK_MS;
    }

    float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
    auto flyLeg = [&](char const* result) { return FlyLegEvent(bot, x, y, z, result, walkBlocked); };
    auto refuse = [&](char const* why)
    {
        leg.Refused = true;
        flyLeg("refused").Str("why", why).Emit();
        return false;
    };

    // A refused leg whose start has a roof over it is flown from the nearest open place the bot walks to, when the walk
    // there and the flight beat the ride (a blocked walk has no ride to beat).
    auto refuseOrLaunch = [&](FlightPlan const& refusedPlan, float tx, float ty, float tz, MountCapabilityEntry const* capability,
        std::string const& why)
    {
        if (!refusedPlan.StartCovered || launchDone || !capability || !(capability->Flags & MOUNT_CAPABILITY_FLAG_FLYING)
            || GateSearchHeld(leg))
            return refuse(why.c_str());
        G3D::Vector3 launch;
        std::string launchWhy;
        if (!FindFlightGate(bot, G3D::Vector3(fromX, fromY, fromZ), G3D::Vector3(tx, ty, tz), /*wayOut*/ true, launch, launchWhy))
        {
            leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
            return refuse(fmt::format("{}; no launch point: {}", why, launchWhy).c_str());
        }
        float const walkYd = Distance3D(bot, launch.x, launch.y, launch.z);
        float const airYd = (G3D::Vector3(tx, ty, tz) - launch).length();
        float const run = std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        float const air = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
        if (walkYd <= LAUNCH_ARRIVE_YD || (!walkBlocked && (airYd < minDist || walkYd / run + airYd / air >= dist3d / run)))
            return refuse(fmt::format("{}; its launch point ({:.1f}, {:.1f}, {:.1f}) is {:.0f} yd away and the flight from it {:.0f} yd, "
                "no gain over the ride", why, launch.x, launch.y, launch.z, walkYd, airYd).c_str());
        SetLaunch(leg, launch);
        EmitWalkToLaunch(bot, leg, x, y, z, walkBlocked, why, launchWhy);
        return false;
    };

    // Does the mount's capability resolve to a flying one *here*?
    // A mount summoned before the bot knew Skyriding (or in a ground-only area) carries a
    // ground capability; recompute it for the current place and skills first.
    auto currentCap = [&]() -> MountCapabilityEntry const*
    {
        MountCapabilityEntry const* found = nullptr;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                if (!found || (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
                    found = c;
        return found;
    };
    MountCapabilityEntry const* cap = currentCap();
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        bot->UpdateMountCapability();
        cap = currentCap();
    }
    // A flight only when it pays. The line is probed first (cheap, no mmaps); the
    // flight is flown only when it beats riding the leg at the bot's current mounted ground
    // speed (the 3D straight line = the ground lower bound). The warband cloud (BOT_MOUNT_SPELL) is
    // always flying-capable where flight is allowed, so there is no re-summon to count; a
    // non-flying capability here was refused above, with its id.
    // A target or a start under a roof is flown in or out level between its pillars (the covered shape).
    FlightPlan plan = PlanFlightLine(bot, x, y, z, /*covered*/ true);
    // A target inside a building (or on top of one), or under a roof no covered shape flies in under, is walked into
    // from outside, the way a client lands at the door: the leg ends at the nearest point with open sky, a navmesh polygon
    // and a walk to the target (CutBackToOpenSky), when that is still a flight's distance away; none: refused, and the bot
    // rides.
    float endX = x, endY = y, endZ = z;
    bool entrance = false;
    std::string entranceWhy;
    if (!plan.Ok && (plan.TargetIndoors || plan.TargetCovered))
    {
        std::string why;
        G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (!CutBackToOpenSky(bot, here, x, y, z, endX, endY, endZ, why))
            return refuse(fmt::format("{}; {}", plan.Refusal, why).c_str());
        float const cutYd = Distance3D(bot, endX, endY, endZ);
        if (cutYd < minDist && !walkBlocked && !(hostiles = walkLineHostiles(endX, endY, endZ, hostilesWho)))
            return refuse(fmt::format("{}; its open-sky point ({:.1f}, {:.1f}, {:.1f}) is {:.0f} yd away, under the {:.0f} yd minimum",
                plan.Refusal, endX, endY, endZ, cutYd, minDist).c_str());
        plan = PlanFlightLine(bot, endX, endY, endZ, /*covered*/ true);
        // The nearest open-sky point may lie where no clear flight comes down: the next one that has one.
        if (!plan.Ok && !plan.StartCovered && !GateSearchHeld(leg))
        {
            G3D::Vector3 landing;
            std::string landingWhy;
            if (FindFlightGate(bot, G3D::Vector3(x, y, z), here, /*wayOut*/ false, landing, landingWhy))
            {
                if (FlightPlan other = PlanFlightLine(bot, landing.x, landing.y, landing.z, /*covered*/ true); other.Ok)
                {
                    plan = std::move(other);
                    endX = landing.x;
                    endY = landing.y;
                    endZ = landing.z;
                }
            }
            else
                leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
            why = landingWhy;
        }
        if (!plan.Ok)
            return refuseOrLaunch(plan, endX, endY, endZ, cap,
                fmt::format("to the open-sky point ({:.1f}, {:.1f}, {:.1f}): {}; {}", endX, endY, endZ, plan.Refusal, why));
        entrance = true;
        entranceWhy = why;
        leg.EndX = endX;
        leg.EndY = endY;
        leg.EndZ = endZ;
    }
    if (!plan.Ok)
        return refuseOrLaunch(plan, x, y, z, cap, plan.Refusal);
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        bool const noFly = here && !here->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
        return refuse(fmt::format("{}mount capability {} here is not a flying one (area {}, mountflags {})",
            noFly ? "no-fly area (mountflags lack AllowFlyingMounts): " : "", cap ? cap->ID : 0, bot->GetAreaId(),
            uint32(here ? here->GetMountFlags().AsUnderlyingType() : 0)).c_str());
    }
    // The landing stays outside the reach of every threat above the level delta (the reach CanStartAttack tests, with
    // its height rule): a bot set down inside one is attacked on landing by a creature it cannot fight. The leg lands
    // instead at the nearest open-sky navmesh point clear of them - one the target is walked to from first, else any -
    // or is refused naming the creature.
    std::string threatNamed, threatWhy, interactWhy;
    bool threatWalks = false;
    bool interactLanding = false;
    uint32 interactEntry = 0;
    float interactNpcYd = 0.0f, interactThreatYd = 0.0f;
    {
        // The aggro radius is at most 45 yd (Creature::GetAttackDistance), plus both combat reaches.
        constexpr float THREAT_SEARCH_YD = 80.0f;
        // CutBackToOpenSky searches up to its 150 yd navmesh flood around the target.
        constexpr float CLEAR_SEARCH_YD = 150.0f + THREAT_SEARCH_YD;
        // A landing inside the reach of BOT_FLIGHT_CAMP_COVER or more threats of any level is a landing in a camp: the
        // whole camp attacks on touchdown. The leg lands at the camp's edge instead, at the nearest open-sky point clear
        // of every threat, and the target layer pulls from there; without such a point it keeps its landing.
        constexpr uint32 BOT_FLIGHT_CAMP_COVER = 2;
        // The step's NPC counts as the target's when it stands within this of it (a guide point lies a few yards off the NPC).
        constexpr float INTERACT_NPC_AT_TARGET_YD = 40.0f;
        float reach = 0.0f, yd = 0.0f;
        std::vector<Creature*> const nearby = AboveLevelThreats(bot, endX, endY, THREAT_SEARCH_YD);
        Creature const* covering = ThreatCovering(nearby, bot, endX, endY, endZ, &reach, &yd);
        bool camp = false;
        if (!covering)
        {
            std::vector<Creature*> const pack = AllThreats(bot, endX, endY, THREAT_SEARCH_YD);
            uint32 covers = 0;
            G3D::Vector3 const end(endX, endY, endZ);
            for (Creature* c : pack)
            {
                float lineYd = 0.0f;
                if (BotAggroMap::CoversPoint(c, c->IsInEvadeMode() ? c->GetHomePosition() : c->GetPosition(), bot, end, lineYd))
                    ++covers;
            }
            if (covers >= BOT_FLIGHT_CAMP_COVER)
            {
                camp = true;
                covering = ThreatCovering(pack, bot, endX, endY, endZ, &reach, &yd);
            }
        }
        if (covering)
        {
            threatNamed = DescribeThreat(covering, bot, reach, yd);
            // A step that talks to an NPC standing inside the reach lands beside the NPC: a walk in across the reach is the
            // exposure that gets a bot killed, and the interaction needs only the range.
            if (interact && !camp)
            {
                Creature const* npc = nullptr;
                {
                    struct OfEntry
                    {
                        Player const* Bot;
                        std::vector<uint32> const* Entries;
                        bool operator()(Creature* c) const
                        {
                            return std::ranges::find(*Entries, c->GetEntry()) != Entries->end() && c->IsAlive() && c->InSamePhase(Bot);
                        }
                    } check{ bot, &interact->Entries };
                    std::vector<Creature*> found;
                    Trinity::CreatureListSearcher searcher(bot, found, check);
                    Cell::VisitGridObjects(x, y, bot->GetMap(), searcher, THREAT_SEARCH_YD);
                    float best = 0.0f;
                    for (Creature* c : found)
                    {
                        float const d = c->GetExactDist2d(x, y);
                        if (d <= INTERACT_NPC_AT_TARGET_YD && (!npc || d < best))
                        {
                            npc = c;
                            best = d;
                        }
                    }
                }
                float lx = 0.0f, ly = 0.0f, lz = 0.0f;
                if (npc && LandNearNpc(bot, npc, covering, interact->RangeYd, lx, ly, lz, interactWhy))
                {
                    FlightPlan landing = PlanFlightLine(bot, lx, ly, lz, /*covered*/ true);
                    if (landing.Ok)
                    {
                        plan = std::move(landing);
                        endX = lx;
                        endY = ly;
                        endZ = lz;
                        leg.EndX = endX;
                        leg.EndY = endY;
                        leg.EndZ = endZ;
                        leg.InteractLanding = true;
                        interactLanding = true;
                        interactEntry = npc->GetEntry();
                        interactNpcYd = bot->GetMap() ? std::max(0.0f, std::sqrt((lx - npc->GetPositionX()) * (lx - npc->GetPositionX())
                            + (ly - npc->GetPositionY()) * (ly - npc->GetPositionY()) + (lz - npc->GetPositionZ()) * (lz - npc->GetPositionZ()))) : 0.0f;
                        interactThreatYd = std::hypot(lx - covering->GetPositionX(), ly - covering->GetPositionY());
                    }
                    else
                        interactWhy = "its landing point: " + landing.Refusal;
                }
            }
            if (!interactLanding)
            {
                std::vector<Creature*> const threats = camp ? AllThreats(bot, x, y, CLEAR_SEARCH_YD) : AboveLevelThreats(bot, x, y, CLEAR_SEARCH_YD);
                auto const covered = [&](float px, float py, float pz) { return ThreatCovering(threats, bot, px, py, pz) != nullptr; };
                G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
                float cx = 0.0f, cy = 0.0f, cz = 0.0f;
                std::string walkWhy, anyWhy;
                threatWalks = CutBackToOpenSky(bot, here, x, y, z, cx, cy, cz, walkWhy, covered, true);
                if (threatWalks)
                    threatWhy = walkWhy;
                else if (CutBackToOpenSky(bot, here, x, y, z, cx, cy, cz, anyWhy, covered, false))
                    threatWhy = fmt::format("{} (no walk to the target: {})", anyWhy, walkWhy);
                else if (camp)
                    threatNamed.clear();
                else
                    return refuse(fmt::format("the landing ({:.1f}, {:.1f}, {:.1f}) is inside the reach of {}, and no open-sky navmesh "
                        "point is clear of the threats above the level delta: {}; {}", endX, endY, endZ, threatNamed, walkWhy, anyWhy).c_str());
                if (!threatNamed.empty())
                {
                    FlightPlan clear = PlanFlightLine(bot, cx, cy, cz, /*covered*/ true);
                    if (!clear.Ok)
                        return refuse(fmt::format("the landing ({:.1f}, {:.1f}, {:.1f}) is inside the reach of {}; to its clear point ({:.1f}, "
                            "{:.1f}, {:.1f}): {}", endX, endY, endZ, threatNamed, cx, cy, cz, clear.Refusal).c_str());
                    plan = std::move(clear);
                    endX = cx;
                    endY = cy;
                    endZ = cz;
                    leg.EndX = endX;
                    leg.EndY = endY;
                    leg.EndZ = endZ;
                    if (camp)
                        threatNamed = "camp: " + threatNamed;
                }
            }
        }
    }
    {
        float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
        float const airSeconds = plan.Length / flySpeed;
        float const rideSeconds = Distance3D(bot, endX, endY, endZ) / std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        if (airSeconds >= rideSeconds && !walkBlocked && !hostiles && !(hostiles = walkLineHostiles(endX, endY, endZ, hostilesWho)))
        {
            flyLeg("not_worth").Real("air_s", airSeconds).Real("ride_s", rideSeconds).Emit();
            leg.Refused = true;
            return false;
        }
    }
    std::vector<G3D::Vector3> const& path = plan.Path;
    float const cruise = plan.Cruise, len = plan.Dist2d;

    {
        BotEvent ev = flyLeg("launched");
        ev.Real("dist", len).Real("cruise_z", cruise).UInt("capability", cap->ID).Str("shape", plan.Shape);
        if (!plan.ShapeDetail.empty())
            ev.Str("shape_detail", plan.ShapeDetail).UInt("points", uint32(path.size())).Real("length", plan.Length);
        if (hostiles)
            ev.UInt("walk_hostiles", hostiles).Str("walk_hostiles_who", hostilesWho).Real("min_dist", minDist);
        if (interactLanding)
            ev.Str("end", "interact_npc").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).UInt("npc_entry", interactEntry)
                .Str("threat", threatNamed).Real("npc_yd", interactNpcYd).Real("threat_yd", interactThreatYd).Str("cut", interactWhy);
        else if (!threatNamed.empty())
            ev.Str("end", "threat_clear").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).Str("threat", threatNamed)
                .Str("cut", threatWhy).Str("walks", threatWalks ? "yes" : "no");
        else if (entrance)
            ev.Str("end", "open_sky").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).Str("cut", entranceWhy);
        ev.Emit();
    }
    float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
    // A player in the air carries MOVEMENTFLAG_FLYING (his client sets it on take-off); MoveSplineInit::SetFly sets
    // only the spline's flag, so without this the bot is IsFlying() false for the whole flight. The landing
    // (TryFlyTo / NoteArrival), Dismount and SetCanFly(false) clear it.
    bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    bool const smooth = plan.Smooth;
    // The flight ends before a closed door it would cross.
    std::vector<G3D::Vector3> flightPath = path;
    if (BotDoorRows::CutBotMove(bot, flightPath, "flight") == 2)
        return false;
    bot->GetMotionMaster()->LaunchMoveSpline([flightPath, flySpeed, smooth](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(flightPath);
        init.SetFly();
        init.SetVelocity(flySpeed);
        if (smooth)
            init.SetSmooth();
    }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
    return true;
}

bool BotTravelMgr::MountFlies(Player* bot) const
{
    if (!bot || !bot->IsMounted())
        return false;
    auto flies = [bot]() -> bool
    {
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                if (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING)
                    return true;
        return false;
    };
    if (flies())
        return true;
    bot->UpdateMountCapability();
    return flies();
}

void BotTravelMgr::Dismount(Player* bot, std::source_location const site)
{
    if (!bot)
        return;

    // A dismount during a TryFlyTo leg (MOVEMENTFLAG_FLYING with its spline still running; a taxi is
    // IsInFlight and not ours). The combat layer dismounts to attack or cast; the fly spline did not stop with the
    // mount, so the unmounted bot flew on and fought from the air (Fanley over Moonbrook, z 61,
    // SPELL_FAILED_LINE_OF_SIGHT, the leg ending 115 yd short). A player who dismounts in the air falls: the bot does too.
    bool const airLeg = bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) && !bot->movespline->Finalized() && !bot->IsInFlight()
        && !bot->GetTransport() && !bot->GetVehicle();

    uint32 removedSpell = 0;
    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
    {
        Unit::AuraEffectList const& mounted = bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED);
        if (!mounted.empty())
            removedSpell = mounted.front()->GetId();
        // HandleAuraMounted's remove branch runs Dismount(), drops the capability speed aura and the flight capability
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }
    else
        bot->Dismount();
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);

    BotEvent ev("Travel", "executor", "dismount");
    ev.Bot(bot).UInt("spell", removedSpell).Bool("in_air", airLeg)
        .Str("site", Trinity::StringFormat("{}:{}", std::string_view(site.file_name()).substr(std::string_view(site.file_name()).rfind('/') + 1), site.line()));
    if (airLeg)
    {
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + 0.5f, true, 200.0f);
        // Over water the fall ends on the surface (BotSteer's fall rule).
        LiquidData liquid;
        ZLiquidStatus const liquidStatus = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bx, by, bz, {}, &liquid,
            bot->GetCollisionHeight());
        float const land = liquidStatus != LIQUID_MAP_NO_WATER && ground > INVALID_HEIGHT && liquid.level > ground ? liquid.level : ground;
        if (land > INVALID_HEIGHT && bz - land > 0.5f)
            bot->GetMotionMaster()->LaunchMoveSpline([bx, by, land](Movement::MoveSplineInit& init)
            {
                init.MoveTo(bx, by, land, false);
                init.SetFall();
            }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        else
            bot->StopMoving();
        ev.Real("air_z", bz).Real("land_z", land);
        // The leg is over: TryFlyTo plans the target again (FLIGHT_CUT_SHORT_YD) once the bot rides again.
        sBotTravelMgr->EndFlightLeg(bot);
    }
    ev.Emit();
}

bool BotTravelMgr::OnFlightLeg(Player const* bot)
{
    return bot && (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING)
        && !bot->IsInFlight() && !bot->GetTransport() && !bot->GetVehicle() && !bot->movespline->Finalized();
}

void BotTravelMgr::EndFlightLeg(Player* bot)
{
    if (Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight)
        flight->Done = true;
}

bool BotTravelMgr::LaunchedFlightTarget(Player const* bot, float& x, float& y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || (flight->X == 0.0f && flight->Y == 0.0f))
        return false;
    x = flight->X;
    y = flight->Y;
    return true;
}

bool BotTravelMgr::LandedAtFlightEnd(Player const* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && FlewToFlightEnd(bot, x, y) && !InAir(bot)
        && Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
}

bool BotTravelMgr::FlewToFlightEnd(Player const* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && flight->Done && flight->LandedAtEnd && !flight->Refused && LegIsTo(*flight, x, y);
}

bool BotTravelMgr::CancelFlightLeg(Player* bot, char const* why)
{
    if (!bot)
        return false;
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || (flight->X == 0.0f && flight->Y == 0.0f))
        return false;
    BotTravelState::FlightLeg& leg = *flight;
    leg.Done = true;
    leg.LandedAtEnd = false;
    // The leg's own spline (TryFlyTo sets MOVEMENTFLAG_FLYING with it); a taxi, a transport or a vehicle moves the bot
    // on its own. On death the core has already disabled the spline (StopOnDeath).
    bool const ours = bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) && !bot->IsInFlight() && !bot->GetTransport() && !bot->GetVehicle();
    bool const splineRunning = !bot->movespline->Finalized();
    bool const stopped = ours && splineRunning;
    if (stopped)
        bot->StopMoving();
    // A player who gives up a flight is not left flying: with FLYING cleared, a walk from here falls to the floor under the
    // bot first (BotSteer's hover rule), and a flight to the new target sets it again on launch (TryFlyTo).
    if (ours)
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + 0.5f, true, 200.0f);
    BotEvent ev("Travel", "flight", "leg");
    ev.Bot(bot).Str("how", "fly").Str("result", "cancelled").Str("why", why ? why : "")
        .Real("to_x", leg.X).Real("to_y", leg.Y).Real("to_z", leg.Z).Real("from_target_yd", Distance3D(bot, leg.X, leg.Y, leg.Z))
        .Real("x", bx).Real("y", by).Real("z", bz).UInt("ms", getMSTimeDiff(leg.AtMs, getMSTime()))
        .Bool("spline_stopped", stopped).Bool("was_flying", ours).Bool("alive", bot->IsAlive());
    if (floor > INVALID_HEIGHT)
        ev.Real("floor_z", floor).Real("above_floor_yd", bz - floor);
    ev.Emit();
    return true;
}

bool BotTravelMgr::TryStartMount(Player* bot, float hopYd, std::string& summary, bool* indoors, bool walkBlocked)
{
    summary.clear();
    if (indoors)
        *indoors = false;

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || bot->IsMounted())
        return false;
    // An approach lane is walked (BotTargetMgr dismounts the bot where it starts). In a dungeon the lane is the one it left outside.
    if (!walkBlocked && !bot->GetMap()->IsDungeon() && sBotQuestMgr->IsApproaching(bot))
        return false;

    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
        Dismount(bot);

    // Below the riding level, indoors (caves, buildings) or in an area without ground mounts there is no mount
    //, and a hop the walk covers faster than the mount-up plus the ride is walked.
    if (bot->GetLevel() < MOUNT_MIN_LEVEL)
        return false;
    if (!bot->IsOutdoors())
    {
        // Named, so the refusal is an event and the caller retries the moment the bot steps outside.
        summary = fmt::format("indoors (area {}): no mount", bot->GetAreaId());
        if (indoors)
            *indoors = true;
        return false;
    }
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetAreaId()))
        if (!area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts))
            return false;
    float const runSpeed = std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
    float const walkSeconds = hopYd / runSpeed;
    float const mountSeconds = hopYd / (runSpeed * MOUNT_SPEED_MULTIPLIER) + MOUNT_UP_SECONDS;
    if (mountSeconds >= walkSeconds && !walkBlocked)
        return false;

    // The spell held from the last check is none when that check ran indoors: it is asked again for this place.
    uint32 mountSpell = StateFor(bot).MountSpell;
    if (!mountSpell)
    {
        StateFor(bot).NextMountCheckMs = 0;
        EnsureMountAbility(bot);
    }
    mountSpell = StateFor(bot).MountSpell;

    if (!mountSpell)
    {
        summary = "no mount this bot can summon here";
        return false;
    }

    // A mount with a cast time fails with SPELL_FAILED_MOVING while the bot walks; stop first.
    if (bot->isMoving())
        bot->StopMoving();
    // The client leaves a form that cannot ride (Moonkin, Ghost Wolf) before it sends the mount's cast.
    if ((bot->GetClass() == CLASS_DRUID || bot->GetClass() == CLASS_SHAMAN) && bot->GetShapeshiftForm() != FORM_NONE && bot->IsInDisallowedMountForm())
        bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    SpellCastResult const result = bot->CastSpell(bot, mountSpell);
    // The mounted aura can still be dropped right after a successful cast (a
    // capability that resolved to nothing in this area), so the verdict is
    // `IsMounted()`, not the cast result alone.
    // A mount with a cast time is still casting here: the bot rides when the cast completes.
    bool const casting = result == SPELL_CAST_OK && bot->HasUnitState(UNIT_STATE_CASTING);
    if (result != SPELL_CAST_OK || (!bot->IsMounted() && !casting))
    {
        summary = fmt::format("could not mount (spell {}, result {}, mounted {})", mountSpell, uint32(result), bot->IsMounted());
        return false;
    }

    summary = walkBlocked
        ? fmt::format("walk blocked: mount to fly {:.0f} yd (spell {}, {})", hopYd, mountSpell, casting ? "casting" : "mounted")
        : fmt::format("mount {} s beats walk {} s over {:.0f} yd (spell {}, {})",
            uint32(mountSeconds + 0.5f), uint32(walkSeconds + 0.5f), hopYd, mountSpell, casting ? "casting" : "mounted");
    return true;
}

void BotTravelMgr::StopBot(ObjectGuid guid)
{
    // The mount bookkeeping, flight leg and short-leg verdict live on the bot's `BotAI` and die with it on
    // logout; a bot stopped while it is still in the world is reset here, which is what erasing its entries from the
    // per-bot maps did. Called on the world thread (`BotMgr` logout), outside the map update, so touching this bot's
    // state is not a race with its tick.
    if (Player* const player = ObjectAccessor::FindConnectedPlayer(guid))
        if (BotTravelState* const state = FindState(player))
            state->Reset();
    // `_badHops` is kept: a hop that failed for this bot stays skipped for its 5 minutes across a step relog, or the
    // relogged bot plans the same failing hop again.
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _clientGossipShown.erase(guid);
}

std::size_t BotTravelMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    kept = _badHops.count(guid);
    // The rest of the per-bot state is on the `BotAI` (as BotRotationMgr's).
    return _clientGossipShown.count(guid);
}

BotTravelState* BotTravelMgr::FindState(Player const* bot)
{
    if (!bot)
        return nullptr;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    return ai ? &ai->TravelState() : nullptr;
}

BotTravelState& BotTravelMgr::StateFor(Player const* bot)
{
    if (BotTravelState* const state = FindState(bot))
        return *state;

    // Every caller is on the bot's own tick (`BotAI::UpdateAI`); a caller without a `BotAI` gets a state that
    // remembers nothing, i.e. the answers of a bot that has just logged in.
    thread_local BotTravelState scratch;
    scratch.Reset();
    return scratch;
}

#include "GameEventMgr.h"
#include "Creature.h"
#include "PhaseShift.h"
#include <chrono>
#include <functional>
#include <queue>
#include <unordered_set>

namespace
{
    /// PlayerTaxi::IsTaximaskNodeKnown indexes the mask unchecked: node 0 or an id past the mask reads out of bounds.
    bool BotKnowsTaxiNode(Player* bot, uint32 node)
    {
        if (!node || !sTaxiNodesStore.LookupEntry(node))
            return false;
        if ((node - 1) / (sizeof(TaxiMask::value_type) * 8) >= bot->m_taxi.GetTaxiMask().size())
            return false;
        return bot->m_taxi.IsTaximaskNodeKnown(node);
    }

    /// A spawn row of \a entry near \a at, whatever its phase. The grid search a hop uses is phase-filtered
    /// (and skips a despawned object), so an object it cannot see is "absent" only when no row exists at all; a
    /// phased or respawning spawn is bot state (Hyjal's Grove of Aessina flight master 41860 is phase 194).
    template <class Container>
    SpawnData const* FindSpawnRowNear(Container const& rows, uint32 entry, WorldLocation const& at, float range)
    {
        for (auto const& [spawnId, data] : rows)
            if (data.id == entry && data.mapId == at.GetMapId()
                && std::hypot(data.spawnPoint.GetPositionX() - at.GetPositionX(), data.spawnPoint.GetPositionY() - at.GetPositionY()) <= range)
                return &data;
        return nullptr;
    }
}

bool BotTravelMgr::KnowsTaxiNode(Player* bot, int32 node)
{
    // Signed: the compiler writes a negative id for a node it could not resolve (2e3856ea35's validation).
    return bot && node > 0 && BotKnowsTaxiNode(bot, uint32(node));
}

bool BotTravelMgr::RouterHopExecutable(HopShape const& s)
{
    // Mirrors the router executor (ExecutePlanHop's HopOutcome overload), one line per executor.
    switch (s.Kind)
    {
        case 1:  return s.HasSrc && s.RefType == 2;                        // portal gameobject
        case 2:  return s.HasSrc && s.RefType == 1;                        // spellclick on a creature
        case 3:  return s.HasSrc && s.RefType == 4;                        // walk into an AreaTrigger.db2 entry
        case 4:  return s.HasSrc && s.RefType == 1 && s.HasGossip;         // gossip option of a creature
        case 8:  return !s.HasSrc && s.SpellId;                            // instant spell cast
        case 9:  return !s.HasSrc && s.RefType == 5 && s.SpellId;          // use an item (its on-use spell)
        case 10: return s.HasSrc && (s.RefType == 4 || s.RefType == 2      // dungeon entrance: areatrigger or gameobject,
            || s.RefType == BotRouter::AT_SPAWN_REF_TYPE);                 // or a server-side areatrigger spawn
                                                                           // (ref 1 = creature: no executor)
        case 11: return s.HasSrc && s.RefType == 1 && s.HasTaxiNodes;      // flight from a flight master
        case 12:
        case 13: return s.HasSrc && (s.WalkPortal || s.MapCrossing);       // walk-on teleport pad / portal, or a map transfer
        default: return false;                                             // 5-7 transports: no executor here
    }
}

void BotTravelMgr::BackOffPlanHop(Player* bot, uint32 edgeId)
{
    // The router's bot-state failure: a per-bot skip list, read by BotRouter::Plan.
    if (!bot)
        return;
    constexpr uint32 BAD_HOP_MS = 5 * MINUTE * IN_MILLISECONDS;
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _badHops[bot->GetGUID()][edgeId] = getMSTime() + BAD_HOP_MS;
}

std::unordered_set<uint32> BotTravelMgr::BackedOffHops(Player* bot) const
{
    std::unordered_set<uint32> out;
    if (!bot)
        return out;
    uint32 const nowMs = getMSTime();
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    if (auto b = _badHops.find(bot->GetGUID()); b != _badHops.end())
        for (auto const& [edgeId, untilMs] : b->second)
            if (int32(untilMs - nowMs) > 0)
                out.insert(edgeId);
    return out;
}

char const* BotTravelMgr::HopFailReasonName(HopFailReason r)
{
    switch (r)
    {
        case HopFailReason::None:                  return "none";
        case HopFailReason::BotState:              return "bot_state";
        case HopFailReason::Moving:                return "moving";
        case HopFailReason::InProgress:            return "in_progress";
        case HopFailReason::Combat:                return "combat";
        case HopFailReason::Dead:                  return "dead";
        case HopFailReason::MountedOrVehicle:      return "mounted_or_vehicle";
        case HopFailReason::TaxiNodeUnknown:       return "taxi_node_unknown";
        case HopFailReason::CannotEnter:           return "cannot_enter";
        case HopFailReason::Cooldown:              return "cooldown";
        case HopFailReason::CastResult:            return "cast_result";
        case HopFailReason::DidNotMove:            return "did_not_move";
        // The deterministic names are bot_travel_edge_defect.reason's ENUM values.
        case HopFailReason::NoSpawnedObject:       return "no_spawned_object";
        case HopFailReason::NoClickSpell:          return "no_click_spell";
        case HopFailReason::SpellclickRefused:     return "spellclick_refused";
        case HopFailReason::ConditionRefused:      return "condition_refused";
        case HopFailReason::SpellUnavailable:      return "spell_unavailable";
        case HopFailReason::NoSpellOnObject:       return "no_spell_on_object";
        case HopFailReason::NoGossipOption:        return "no_gossip_option";
        case HopFailReason::AreaTriggerNoTeleport: return "areatrigger_no_teleport";
        case HopFailReason::TransportNeverArrives: return "transport_never_arrives";
    }
    return "bot_state";
}

BotTravelMgr::HopFailReason BotTravelMgr::ClassifyCastResult(Player* bot, uint32 spellId, SpellCastResult result)
{
    // docs/librover-port.md sections 8 and 10.1. The 617 numbers are this enum: 75 SPELL_FAILED_MOVING,
    // 126 SPELL_FAILED_SPELL_IN_PROGRESS, 128 SPELL_FAILED_SPELL_UNAVAILABLE, 129 SPELL_FAILED_STUNNED,
    // 172 SPELL_FAILED_PREVENTED_BY_MECHANIC.
    switch (result)
    {
        case SPELL_CAST_OK:
            return HopFailReason::None;
        case SPELL_FAILED_SPELL_UNAVAILABLE:
            return HopFailReason::SpellUnavailable;
        case SPELL_FAILED_PREVENTED_BY_MECHANIC:
            // The same code is a silence/pacify/fear/confuse on the caster (bot state) and the ErrorType of a
            // `conditions` SourceType 17 row (world DB: 65728's level >= 58 row carries ErrorType 172). It is a
            // condition refusal only when the spell's own conditions fail for this bot.
            if (!sConditionMgr->IsObjectMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_SPELL, spellId, bot))
                return HopFailReason::ConditionRefused;
            return HopFailReason::CastResult;
        case SPELL_FAILED_MOVING:
            return HopFailReason::Moving;
        case SPELL_FAILED_SPELL_IN_PROGRESS:
            return HopFailReason::InProgress;
        case SPELL_FAILED_AFFECTING_COMBAT:
            return HopFailReason::Combat;
        case SPELL_FAILED_NOT_MOUNTED:
        case SPELL_FAILED_NOT_ON_TAXI:
            return HopFailReason::MountedOrVehicle;
        case SPELL_FAILED_NOT_READY:
        case SPELL_FAILED_ITEM_NOT_READY:
            return HopFailReason::Cooldown;
        case SPELL_FAILED_STUNNED:            // 129 (the Valdrakken clicks): unclassified, bot state
        default:
            return HopFailReason::CastResult;
    }
}

BotTravelMgr::HopOutcome BotTravelMgr::ExecutePlanHop(Player* bot, PlanHop const& hop, WorldLocation& walkTo, float& walkArriveYd, std::string& summary, HopFailReason& reason)
{
    summary.clear();
    reason = HopFailReason::None;
    auto fail = [&](HopFailReason r, std::string text) { reason = r; summary = std::move(text); return HopOutcome::Failed; };
    // The walk carries the radius its caller tested (`HorizontalDistance(...) > R`): the executor walks until the bot is within R.
    auto walk = [&](WorldLocation const& to, float arriveYd) { walkTo = to; walkArriveYd = arriveYd; return HopOutcome::Walk; };
    auto here = [&](Position const& p) { return WorldLocation(bot->GetMapId(), p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), 0.0f); };

    if (!bot || !bot->IsInWorld())
        return fail(HopFailReason::BotState, "the bot is not in the world");
    if (!bot->IsAlive())
        return fail(HopFailReason::Dead, "the bot is dead");
    if (bot->GetVehicle())
        return fail(HopFailReason::MountedOrVehicle, "the bot is on a vehicle");
    if (bot->IsInFlight())
        return fail(HopFailReason::InProgress, "the bot is on a flight");

    // Get ready for the action itself (never for a walk): a mounted player is refused most of these, a moving one
    // every cast. Combat is bot state: the hop is tried again once the fight is over.
    auto prepareAction = [&](char const* what) -> bool
    {
        if (bot->IsInCombat() && !hop.InCombat)
        {
            fail(HopFailReason::Combat, std::string("the bot is in combat at the ") + what);
            return false;
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        bot->StopMoving();
        return true;
    };
    auto castVerdict = [&](SpellCastResult r, std::string text) -> HopOutcome
    {
        summary = text + " (result " + std::to_string(uint32(r)) + ")";
        if (r == SPELL_CAST_OK)
            return HopOutcome::Executed;
        reason = ClassifyCastResult(bot, hop.SpellId, r);
        return HopOutcome::Failed;
    };

    // Spell and item hops (kinds 8/9) are instant from anywhere.
    if (!hop.HasSrc)
    {
        SpellInfo const* info = hop.SpellId ? sSpellMgr->GetSpellInfo(hop.SpellId, DIFFICULTY_NONE) : nullptr;
        if (!info)
            return fail(HopFailReason::NoSpellOnObject, "kind " + std::to_string(uint32(hop.Kind)) + " hop names no valid spell (" + std::to_string(hop.SpellId) + ")");
        if (hop.Kind == 9)
        {
            Item* item = bot->GetItemByEntry(hop.RefId);
            if (!item)
                return fail(HopFailReason::BotState, "the bot does not carry item " + std::to_string(hop.RefId));
            if (!bot->GetSpellHistory()->IsReady(info, item->GetEntry()))
                return fail(HopFailReason::Cooldown, "item " + std::to_string(hop.RefId) + " (spell " + std::to_string(hop.SpellId) + ") is on cooldown");
            if (!prepareAction("item use"))
                return HopOutcome::Failed;
            SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(item));
            return castVerdict(r, "used item " + std::to_string(hop.RefId) + " '" + item->GetTemplate()->GetDefaultLocaleName() + "' (spell " + std::to_string(hop.SpellId) + ")");
        }
        if (!bot->HasSpell(hop.SpellId))
            return fail(HopFailReason::BotState, "the bot does not know spell " + std::to_string(hop.SpellId));
        if (!bot->GetSpellHistory()->IsReady(info))
            return fail(HopFailReason::Cooldown, "spell " + std::to_string(hop.SpellId) + " is on cooldown");
        // A bot resting on Recuperate ends its rest first: a long cast begun during it does not finish.
        if (BotConsumables::HasRecuperateHeal(bot))
            return HopOutcome::Wait;
        if (!prepareAction("spell cast"))
            return HopOutcome::Failed;
        SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, TRIGGERED_NONE);
        // Missing mana comes back by itself and another cast's global cooldown ends: the hop is tried again until the
        // trip's own time limit.
        if (r == SPELL_FAILED_NO_POWER || (r == SPELL_FAILED_NOT_READY && bot->GetSpellHistory()->HasGlobalCooldown(info)))
            return HopOutcome::Wait;
        return castVerdict(r, "cast spell " + std::to_string(hop.SpellId));
    }

    // An areatrigger spawn entrance the walk to its centre already crossed: the bot stands on the instance map.
    if (hop.Kind == 10 && hop.RefType == BotRouter::AT_SPAWN_REF_TYPE && bot->GetMapId() == hop.Dst.GetMapId())
    {
        summary = "areatrigger spawn " + std::to_string(hop.RefId) + " ported the bot on the walk to it";
        return HopOutcome::Executed;
    }
    if (hop.Src.GetMapId() != bot->GetMapId())
        return fail(HopFailReason::BotState, "the hop starts on map " + std::to_string(hop.Src.GetMapId()) + ", the bot is on " + std::to_string(bot->GetMapId()));

    // The live creature an NPC hop needs: walk to the source until the grid holds it.
    auto findCreature = [&](uint32 entry, bool& anyDead) -> Creature*
    {
        std::list<Creature*> found;
        bot->GetCreatureListWithEntryInGrid(found, entry, PORTAL_SEARCH_RANGE_YD);
        std::vector<Creature*> live;
        anyDead = false;
        for (Creature* c : found)
        {
            if (c->IsAlive())
                live.push_back(c);
            else if (!hop.SpawnId || c->GetSpawnId() == hop.SpawnId)
                anyDead = true;
        }
        return HopObjectOf(bot, hop, live);
    };
    // Walk to the hop's creature (kinds 2, 4, 11). nullptr + Walk/Failed outcome when it is not usable yet.
    auto reachCreature = [&](HopOutcome& out) -> Creature*
    {
        bool anyDead = false;
        Creature* target = findCreature(hop.RefId, anyDead);
        if (!target)
        {
            // In range is the walk's own arrival (InReach: 2D and the source's floor), never 2D alone - a bot
            // under or over the source is walked there.
            if (!InReach(bot, hop.Src, HOP_NEAR_SOURCE_YD, hop.HasSrcZ))
                out = walk(hop.Src, HOP_NEAR_SOURCE_YD);
            else if (anyDead)
                out = fail(HopFailReason::BotState, "creature " + std::to_string(hop.RefId) + " near the hop source is dead (respawn pending)");
            else if (SpawnData const* row = FindSpawnRowNear(sObjectMgr->GetAllCreatureData(), hop.RefId, hop.Src, PORTAL_SEARCH_RANGE_YD))
                out = fail(HopFailReason::BotState, "creature " + std::to_string(hop.RefId) + " has a spawn near the hop source (phase "
                    + std::to_string(row->phaseId) + ", group " + std::to_string(row->phaseGroup) + ") the bot cannot see");
            else
                out = fail(HopFailReason::NoSpawnedObject, "no live creature " + std::to_string(hop.RefId) + " near the hop source");
            return nullptr;
        }
        if (!InReach(bot, target->GetPosition(), PORTAL_USE_RANGE_YD))
        {
            out = walk(here(target->GetPosition()), PORTAL_USE_RANGE_YD);
            return nullptr;
        }
        return target;
    };
    // Kinds 3, 10 (ref 4) and the walk-on links: walk into the AreaTrigger.db2 entry. The client stand-in
    // (BotMgr::ReportAreaTriggers) sends the entry as a client does and the handler ports the bot; the hop only
    // walks there, and once the bot stands inside it is the action done - the executor's grace then waits for the
    // teleport (IsBeingTeleported, the map change or the jump) and fails the hop when none comes.
    auto enterAreaTrigger = [&](AreaTriggerEntry const* at) -> HopOutcome
    {
        AreaTriggerTeleport const* tp = sObjectMgr->GetAreaTrigger(at->ID);
        if (tp && tp->Loc.GetMapId() != bot->GetMapId())
            if (TransferAbortParams const deny = Map::PlayerCannotEnter(tp->Loc.GetMapId(), bot))
                return fail(HopFailReason::CannotEnter, "areatrigger " + std::to_string(at->ID) + " leads to map " + std::to_string(tp->Loc.GetMapId())
                    + ", which refuses the bot (transfer abort " + std::to_string(uint32(deny.Reason)) + ")");
        if (bot->IsBeingTeleported())
        {
            summary = "entered areatrigger " + std::to_string(at->ID) + ", the teleport is in flight";
            return HopOutcome::Executed;
        }
        if (!bot->IsInAreaTrigger(at))
        {
            WorldLocation const centre(bot->GetMapId(), at->Pos.X, at->Pos.Y, at->Pos.Z, 0.0f);
            if (!InReach(bot, centre, 1.5f))
                return walk(centre, 1.5f);
            return fail(HopFailReason::BotState, "the bot stands at areatrigger " + std::to_string(at->ID) + "'s centre but not inside it");
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        bot->StopMoving();
        summary = "stands inside areatrigger " + std::to_string(at->ID) + (tp ? ", waiting for its teleport" : ", waiting for its script");
        return HopOutcome::Executed;
    };

    switch (hop.Kind)
    {
        case 1:     // portal gameobject
        case 10:    // dungeon entrance
        {
            // A server-side areatrigger spawn (BotRouter::LoadAreaTriggerEntrances): its TELEPORT action ports the unit
            // that stands in its shape, so the hop walks to the spawn's centre and waits there for the teleport.
            if (hop.RefType == BotRouter::AT_SPAWN_REF_TYPE)
            {
                if (TransferAbortParams const deny = Map::PlayerCannotEnter(hop.Dst.GetMapId(), bot))
                    return fail(HopFailReason::CannotEnter, "areatrigger spawn " + std::to_string(hop.RefId) + " leads to map " + std::to_string(hop.Dst.GetMapId())
                        + ", which refuses the bot (transfer abort " + std::to_string(uint32(deny.Reason)) + ")");
                if (bot->IsBeingTeleported())
                {
                    summary = "entered areatrigger spawn " + std::to_string(hop.RefId) + ", the teleport is in flight";
                    return HopOutcome::Executed;
                }
                if (!InReach(bot, hop.Src, 1.5f))
                    return walk(hop.Src, 1.5f);
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    BotTravelMgr::Dismount(bot);
                bot->StopMoving();
                summary = "stands at areatrigger spawn " + std::to_string(hop.RefId) + "'s centre, waiting for its teleport";
                return HopOutcome::Executed;
            }
            if (hop.Kind == 10 && hop.RefType == 4)
            {
                AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(hop.RefId);
                // The entrance walked back out of the instance (a two-way edge's reverse hop). Its trigger is
                // on the continent (Deadmines 78); the way out is the instance's own exit trigger: the AreaTrigger.db2
                // entry on this map whose areatrigger_teleport lands nearest the edge's continent end (119, Deadmines
                // Exit Front Target).
                if (hop.Reverse && at && uint32(at->ContinentID) != bot->GetMapId())
                {
                    AreaTriggerEntry const* exit = nullptr;
                    float exitYd = 0.0f;
                    for (AreaTriggerEntry const* candidate : sAreaTriggerStore)
                    {
                        if (uint32(candidate->ContinentID) != bot->GetMapId())
                            continue;
                        AreaTriggerTeleport const* tp = sObjectMgr->GetAreaTrigger(candidate->ID);
                        if (!tp || tp->Loc.GetMapId() != hop.Dst.GetMapId())
                            continue;
                        float const yd = tp->Loc.GetExactDist2d(hop.Dst);
                        if (!exit || yd < exitYd)
                        {
                            exit = candidate;
                            exitYd = yd;
                        }
                    }
                    if (exit)
                        at = exit;
                }
                if (!at || uint32(at->ContinentID) != bot->GetMapId())
                    return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry " + std::to_string(hop.RefId) + " on map " + std::to_string(bot->GetMapId()));
                return enterAreaTrigger(at);
            }
            if (hop.RefType != 2)
                break;
            auto portalVerdict = [&]() -> HopOutcome
            {
                if (UsePortal(bot, hop, summary, reason))
                    return HopOutcome::Executed;
                if (reason == HopFailReason::NoSpawnedObject)
                    if (SpawnData const* row = FindSpawnRowNear(sObjectMgr->GetAllGameObjectData(), hop.RefId, hop.Src, PORTAL_SEARCH_RANGE_YD))
                    {
                        reason = HopFailReason::BotState;       // phased or despawned, not missing
                        summary += " (a spawn row exists: phase " + std::to_string(row->phaseId) + ", group " + std::to_string(row->phaseGroup) + ")";
                    }
                return HopOutcome::Failed;
            };
            WorldLocation target = hop.Src;
            bool haveLive = false;
            if (HorizontalDistance(bot, hop.Src) <= PORTAL_SEARCH_RANGE_YD)
                if (GameObject const* const live = FindHopGameObject(bot, hop))
                {
                    // The object's row can sit beside the edge's coordinate: the walk goes to the object the map holds.
                    target = WorldLocation(bot->GetMapId(), live->GetPosition());
                    haveLive = true;
                }
            // Close to the source and the grid holds no such object: UsePortal names it (no spawned object). Walking on
            // to the edge's exact coordinate would chase a NULL src_z (z = 0) under the map.
            if (!haveLive && InReach(bot, hop.Src, HOP_NEAR_SOURCE_YD, hop.HasSrcZ))
            {
                if (!prepareAction("portal"))
                    return HopOutcome::Failed;
                return portalVerdict();
            }
            // A portal row above the ground (on a platform) is judged by the floor under it (InReach -> OnTargetFloor).
            if (!InReach(bot, target, PORTAL_USE_RANGE_YD, haveLive || hop.HasSrcZ))
                return walk(target, PORTAL_USE_RANGE_YD);
            if (!prepareAction("portal"))
                return HopOutcome::Failed;
            return portalVerdict();
        }
        case 2:     // spellclick on a creature
        {
            HopOutcome out = HopOutcome::Failed;
            Creature* target = reachCreature(out);
            if (!target)
                return out;
            auto clicks = sObjectMgr->GetSpellClickInfoMapBounds(target->GetEntry());
            if (clicks.begin() == clicks.end())
                return fail(HopFailReason::NoClickSpell, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' has no npc_spellclick_spells row");
            if (!prepareAction("spellclick"))
                return HopOutcome::Failed;
            std::string const clicked = "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' (spawn " + std::to_string(target->GetSpawnId()) + ")";
            bool const offered = target->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            // Unit::HandleSpellClick's loop, with its verdict kept: the void overload swallows it.
            bool fit = false, handled = false;
            for (auto const& [entry, info] : clicks)
            {
                if (!info.IsFitToRequirements(bot, target)
                    || !sConditionMgr->IsObjectMeetingSpellClickConditions(target->GetEntry(), info.spellId, bot, target))
                    continue;
                fit = true;
                handled = target->HandleSpellClick(bot, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
            }
            // A handled click credits a talk-to objective naming the creature, as the core's loop does.
            if (handled)
                bot->TalkedToCreature(target->GetEntry(), target->GetGUID());
            if (target->IsAIEnabled())
                target->AI()->OnSpellClick(bot, handled);
            if (!fit)
                return fail(HopFailReason::SpellclickRefused, clicked + ": no spellclick row fits the bot (requirements or conditions)");
            // The cast is not the only effect of a click: a creature's script can take the click itself (`OnSpellClick`) while
            // the row's spell has no valid target on a creature, and withdraws the spellclick then.
            bool const taken = offered && !target->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            if (!handled && !taken && !bot->IsBeingTeleported())
                return fail(HopFailReason::CastResult, clicked + ": the spellclick cast was refused");
            summary = "spellclicked " + clicked + (handled ? "" : ", taken by its script");
            return HopOutcome::Executed;
        }
        case 3:     // walk into an areatrigger
        {
            AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(hop.RefId);
            if (!at || uint32(at->ContinentID) != bot->GetMapId())
                return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry " + std::to_string(hop.RefId) + " on map " + std::to_string(bot->GetMapId()));
            return enterAreaTrigger(at);
        }
        case 12:    // walk-on teleport pad / portal (router walk links, walk_mode 'PORTAL')
        case 13:
        {
            if (hop.MapCrossing)
            {
                // A border inside terrain both maps hold (a tunnel, a shaft): the client has no AreaTrigger.db2 entry there,
                // the server moves the player to the other map. The bot walks to the crossing and is transferred.
                if (TransferAbortParams const deny = Map::PlayerCannotEnter(hop.Dst.GetMapId(), bot))
                    return fail(HopFailReason::CannotEnter, "the crossing leads to map " + std::to_string(hop.Dst.GetMapId())
                        + ", which refuses the bot (transfer abort " + std::to_string(uint32(deny.Reason)) + ")");
                if (!InReach(bot, hop.Src, PORTAL_USE_RANGE_YD, hop.HasSrcZ))
                    return walk(hop.Src, PORTAL_USE_RANGE_YD);
                if (!prepareAction("map crossing"))
                    return HopOutcome::Failed;
                WorldLocation to = hop.Dst;
                to.SetOrientation(bot->GetOrientation());
                if (!bot->TeleportTo(to, TELE_TO_SEAMLESS))
                    return fail(HopFailReason::BotState, "the transfer to map " + std::to_string(hop.Dst.GetMapId()) + " was refused");
                summary = "crossed to map " + std::to_string(hop.Dst.GetMapId());
                return HopOutcome::Executed;
            }
            if (!hop.WalkPortal)
                break;
            // The pad is the AreaTrigger.db2 entry nearest the compiled source (a pad's radius can be under 2 yd, and the
            // source coordinate is a few yards off its centre): enterAreaTrigger walks to its centre.
            AreaTriggerEntry const* pick = nullptr;
            float best = 0.0f;
            for (AreaTriggerEntry const* at : sAreaTriggerStore)
            {
                if (uint32(at->ContinentID) != bot->GetMapId())
                    continue;
                float const d = Dist2D(at->Pos.X, at->Pos.Y, hop.Src.GetPositionX(), hop.Src.GetPositionY());
                if (d > 10.0f || (hop.Src.GetPositionZ() != 0.0f && std::fabs(at->Pos.Z - hop.Src.GetPositionZ()) > 15.0f))
                    continue;
                bool const tp = sObjectMgr->GetAreaTrigger(at->ID) != nullptr;
                bool const pickTp = pick && sObjectMgr->GetAreaTrigger(pick->ID) != nullptr;
                bool const better = !pick || (tp != pickTp ? tp : d < best);     // a teleport row first, then the nearest
                if (better)
                {
                    pick = at;
                    best = d;
                }
            }
            if (!pick)
            {
                if (!InReach(bot, hop.Src, 2.0f, hop.HasSrcZ))
                    return walk(hop.Src, 2.0f);
                return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry within 10 yd of the walk-on source");
            }
            return enterAreaTrigger(pick);
        }
        case 4:     // gossip option of a creature, or of a gameobject
        {
            // The one gossip exchange both targets share: open the menu the way a client's right-click does (the caller has
            // already sent the hello), pick the option by its OrderIndex and select it with the target's own guid.
            auto chooseGossip = [&](ObjectGuid unit, std::string const& label) -> HopOutcome
            {
                GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
                uint32 const menuId = menu.GetMenuId();
                GossipMenuItem const* pick = nullptr;
                for (GossipMenuItem const& item : menu.GetMenuItems())
                    if (menuId == hop.GossipMenuId && item.OrderIndex == hop.GossipOptionId)
                        pick = &item;
                if (!pick)
                {
                    uint32 const offered = uint32(menu.GetMenuItems().size());
                    bot->PlayerTalkClass->SendCloseGossip();
                    return fail(HopFailReason::NoGossipOption, label + " offers menu "
                        + std::to_string(menuId) + " (" + std::to_string(offered) + " option(s)), not menu " + std::to_string(hop.GossipMenuId)
                        + " option " + std::to_string(hop.GossipOptionId));
                }
                std::string const text = pick->OptionText;
                WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
                select.GossipUnit = unit;
                select.GossipOptionID = pick->GossipOptionID;
                select.GossipID = int32(menuId);
                bot->GetSession()->HandleGossipSelectOptionOpcode(select);
                // An option that neither closes the menu nor opens another one (no script, no ActionMenuID) leaves the
                // menu open: close it, as the client does once a player's click is done with it.
                if (bot->PlayerTalkClass->GetInteractionData().IsInteractingWith(unit, PlayerInteractionType::Gossip)
                    && bot->PlayerTalkClass->GetGossipMenu().GetMenuId() == menuId)
                    bot->PlayerTalkClass->SendCloseGossip();
                summary = "chose gossip menu " + std::to_string(menuId) + " option " + std::to_string(hop.GossipOptionId) + " '" + text + "' of " + label;
                return HopOutcome::Executed;
            };

            // Open the menu, then select. A self-bot's client shows the menu the open sends, and a select answered on
            // the same update leaves its gossip frame up without options after the close: the self-bot's select waits
            // until the client has had the menu for CLIENT_GOSSIP_SHOW_MS, as a player's click does.
            auto openAndChoose = [&](ObjectGuid unit, std::function<void()> const& open, std::string const& label) -> HopOutcome
            {
                if (!sBotMgr->IsSelfBot(bot->GetGUID()))
                {
                    open();
                    return chooseGossip(unit, label);
                }
                auto menuShown = [&]()
                {
                    return bot->PlayerTalkClass->GetInteractionData().IsInteractingWith(unit, PlayerInteractionType::Gossip)
                        && bot->PlayerTalkClass->GetGossipMenu().GetMenuId() == hop.GossipMenuId;
                };
                uint32 const now = getMSTime();
                Optional<uint32> sentMs;
                {
                    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                    auto shown = _clientGossipShown.find(bot->GetGUID());
                    if (shown != _clientGossipShown.end() && shown->second.first == unit)
                        sentMs = shown->second.second;
                    _clientGossipShown.erase(bot->GetGUID());
                }
                if (sentMs && menuShown())
                {
                    if (getMSTimeDiff(*sentMs, now) >= CLIENT_GOSSIP_SHOW_MS)
                        return chooseGossip(unit, label);
                    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                    _clientGossipShown[bot->GetGUID()] = { unit, *sentMs };
                    summary = "the client shows the gossip of " + label;
                    return HopOutcome::Wait;
                }
                open();
                if (!menuShown())
                    return chooseGossip(unit, label);
                std::lock_guard<std::recursive_mutex> lock(_stateMutex);
                _clientGossipShown[bot->GetGUID()] = { unit, now };
                summary = "opened the gossip of " + label + " on the client";
                return HopOutcome::Wait;
            };

            if (hop.RefType == 2)
            {
                // A gameobject's gossip (the Den of Nalorakk Ethereal Pyre). The spawned object nearest the hop's
                // source; the bot walks into use range of it, `Use` opens its gossip menu, the option is selected by the
                // gameobject's guid.
                GameObject* const go = FindHopGameObject(bot, hop);
                if (!go)
                {
                    if (!InReach(bot, hop.Src, HOP_NEAR_SOURCE_YD, hop.HasSrcZ))
                        return walk(hop.Src, HOP_NEAR_SOURCE_YD);
                    return fail(HopFailReason::NoSpawnedObject, "no spawned gameobject " + std::to_string(hop.RefId) + " near the hop source");
                }
                // The gossip select is gated by the gameobject's own interact distance (its display box plus the
                // interaction distance, the client's click gate): walk up to it, to the object's own point.
                if (!go->IsWithinDistInMap(bot))
                    return walk(here(go->GetPosition()), 1.0f);
                if (!prepareAction("gameobject gossip"))
                    return HopOutcome::Failed;
                return openAndChoose(go->GetGUID(), [&]() { go->Use(bot); },
                    "gameobject " + std::to_string(hop.RefId) + " '" + go->GetName() + "'");
            }

            HopOutcome out = HopOutcome::Failed;
            Creature* target = reachCreature(out);
            if (!target)
                return out;
            if (!prepareAction("gossip"))
                return HopOutcome::Failed;
            return openAndChoose(target->GetGUID(), [&]()
            {
                WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
                hello.Unit = target->GetGUID();
                bot->GetSession()->HandleGossipHelloOpcode(hello);
            }, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "'");
        }
        case 11:    // flight from a flight master
        {
            if (!BotKnowsTaxiNode(bot, hop.TaxiSrcNode) || !BotKnowsTaxiNode(bot, hop.TaxiDstNode))
                return fail(HopFailReason::TaxiNodeUnknown, "taxi node " + std::to_string(hop.TaxiSrcNode) + " or " + std::to_string(hop.TaxiDstNode) + " is not in the bot's taximask");
            HopOutcome out = HopOutcome::Failed;
            Creature* master = reachCreature(out);
            if (!master)
                return out;
            if (!prepareAction("flight master"))
                return HopOutcome::Failed;
            std::string board;
            if (!BoardTaxi(bot, hop.TaxiSrcNode, hop.TaxiDstNode, board))
                return fail(HopFailReason::BotState, "could not board the taxi at '" + master->GetName() + "': " + board);
            summary = "boarded the taxi at '" + master->GetName() + "' (" + board + ")";
            return HopOutcome::Executed;
        }
        default:
            break;
    }
    // HopExecutable admits no other shape, so a plan never holds one.
    return fail(HopFailReason::BotState, "edge kind " + std::to_string(uint32(hop.Kind)) + " ref " + std::to_string(uint32(hop.RefType)) + " has no executor");
}

// --- The routed trip -------------------------------------------------------
// BotRouter plans the whole trip; the bot runs it hop by hop: a walk/fly hop moves it to the hop's Dst, an edge hop
// runs the 748 executor. A failed edge is banned (deterministic) or backed off (bot state) and the trip replans once
// from where the bot stands; a second failure or a replan that finds nothing stops the bot (`bot_stopped` 'route').

namespace
{
    /// How long a routed trip may keep a step's watchdog fresh while the bot is
    /// idle (a flight, a portal or a cast in progress does not count): a trip that
    /// never lands must not hold the step forever. Generous on purpose - the
    /// alternative is the step's own watchdog ending a trip that is genuinely under way.
    constexpr uint32 TRAVEL_PLAN_MAX_HOLD_MS = 900000;

    /// Within this (2D) of a walk hop's Dst the hop is done; the step controller walks the last yards itself.
    constexpr float ROUTED_WALK_ARRIVE_YD = 5.0f;
    /// A walk hop that does not get this much closer within ROUTED_WALK_STALL_MS (out of combat) is stuck.
    using BotRoutedWalk::ROUTED_WALK_PROGRESS_YD;
    using BotRoutedWalk::ROUTED_WALK_STALL_MS;
    using BotRoutedWalk::ROUTED_NAV_LINK_WINDOW_MS;
    /// A walk tick this long after the previous one means another layer drove the bot meanwhile (a retreat, a rest,
    /// the step's objective): the watchdog restarts from where the bot is now.
    using BotRoutedWalk::ROUTED_WALK_GAP_MS;
    using BotRoutedWalk::ROUTED_SAME_REPLANS;
    using BotRoutedWalk::ROUTED_SAME_REPLAN_YD;
    /// How often a walk/fly hop retries the mount while the bot is not riding (a dismount by combat, a refused cast).
    constexpr uint32 ROUTED_MOUNT_RETRY_MS = 10000;
    /// A blocked-walk flight not launched this long after the verdict (the mount never came) walks on.
    constexpr uint32 ROUTED_FLY_BLOCKED_PENDING_MS = 15000;
    /// Blocked-walk flights one walk hop launches: a flight cut short (a pull out of the air, a landing short of the
    /// point) makes the next one pending again, up to this many.
    constexpr uint32 ROUTED_FLY_BLOCKED_FLIGHTS = 3;
    /// A navmesh path to the hop's point that ends farther than this (2D) from it is a partial walk - the signal
    /// that runs the hop's one island test.
    constexpr float ROUTED_FLY_BLOCKED_GAP_YD = 10.0f;
    /// A walk hop's path is scanned for harmful liquid over its first ROUTED_LIQUID_SCAN_YD, at the hop's open
    /// and again within ROUTED_LIQUID_NEAR_YD of its point (the liquid round a point far away lies past the first scan);
    /// at most ROUTED_LIQUID_FLIGHTS crossings are flown per hop.
    constexpr float ROUTED_LIQUID_SCAN_YD = 80.0f;
    constexpr float ROUTED_LIQUID_NEAR_YD = 60.0f;
    constexpr uint32 ROUTED_LIQUID_FLIGHTS = 3;
    /// A z-less walk hop asks the navmesh for its floor (FindMeshFloor) within this (2D) of its point - the
    /// path generator's capped path does not reach farther - and again this often while no floor is chosen, at most
    /// ROUTED_WALK_MESH_Z_TRIES times per hop (each ask is a path per floor, twice when the bot is off the mesh).
    constexpr float ROUTED_WALK_MESH_Z_YD = 400.0f;
    constexpr uint32 ROUTED_WALK_MESH_Z_RETRY_MS = 5000;
    constexpr uint32 ROUTED_WALK_MESH_Z_TRIES = 8;
    /// FindMeshFloor's wider search per floor when no floor has a production path (BotSteer's CAPPED_WAY_SEARCH_* budget).
    constexpr uint32 ROUTED_WALK_WIDE_FLOOR_NODES = 8192;
    constexpr uint32 ROUTED_WALK_WIDE_FLOOR_POLYS = 2048;

    /// The island test a stalled walk hop runs - DescribeLongPath's search (`.bots navpath`) from the bot to a
    /// point, on a private query with the bot's own filter: the node pool is large enough to search a whole island (the
    /// hilltop over Shadowthread Cave is 2785 polygons), so a search that ends without out_of_nodes and without reaching
    /// the point's polygon has searched every polygon the bot can walk to.
    constexpr uint32 ISLAND_TEST_NODES = 65535;
    constexpr uint32 ISLAND_TEST_POLYS = 8192;
    /// The blocked-walk test's node budget, each way, no grid loads: a small island (a terrace, a walled pocket)
    /// is searched whole in a few dozen nodes, a large one runs out of nodes (not decisive) for well under a millisecond
    /// instead of the full search's tens of milliseconds. The stall's own full search is reused when there is one.
    constexpr uint32 ISLAND_QUICK_NODES = 4096;
    /// After the cast is over, how long the landing may take before the cast counts as failed; and the bound on a
    /// teleport's settling (phase 2).
    constexpr uint32 ISLAND_LANDING_GRACE_MS = 3000;
    constexpr uint32 ISLAND_TELEPORT_SETTLE_MS = 10000;
    /// The bot moved this far (or changed map) since the stall: the Hearthstone landed.
    constexpr float ISLAND_MOVED_YD = 50.0f;

    /// The most grids one island test loads for the unloaded tiles its first search ran into (each is a grid of the
    /// bot's own map with its spawns: the same load a player walking into it causes).
    constexpr uint32 ISLAND_RELOAD_MAX_GRIDS = 4;

    struct IslandSearch
    {
        PathGenerator::LongPathResult R;    // the final search (the second, when a reload ran)
        uint32 Us = 0;                      // the whole test: both searches and the grid loads
        uint32 FirstUs = 0;                 // the first search alone
        int32 SearchedBefore = 0;           // the first search's node count
        uint32 EdgesBefore = 0;             // the first search's unloaded edges
        bool Reload = false;                // the grid load and second search ran
        uint32 Grids = 0;                   // grids it loaded
        uint32 MissingTileEdges = 0;        // after the reload: edges toward a loaded grid the navmesh has no tile for
        char const* ReloadSkip = "";        // why no reload ran though edges were found: disabled | not_in_world
    };

    /// The island test. Runs on the bot's map's own update (Map::Update -> Player::Update -> Unit::AIUpdateTick ->
    /// BotAI::UpdateAI -> BotQuestMgr::UpdateBot -> UpdateTrip), the thread Map::PlayerRelocation loads a grid from when
    /// a player crosses into it, so Map::LoadGrid is safe here. When \a reload and the first search ran into tiles the
    /// navmesh does not hold, their grids are loaded (at most ISLAND_RELOAD_MAX_GRIDS; the mmap tile comes with the grid,
    /// Map::EnsureGridCreated -> TerrainInfo::LoadMMap) and the search runs once more. An edge toward a grid that is then
    /// loaded and still has no navmesh tile has no tile data: a real edge, not counted.
    /// \a fromPoint searches from (x, y, z) toward the bot instead - the same question asked from the other
    /// side, decisive when the point's island is the small one (a terrace) and the bot's runs out of nodes or into
    /// unloaded tiles.
    IslandSearch SearchIsland(Player* bot, float x, float y, float z, bool reload, bool fromPoint = false, uint32 maxNodes = ISLAND_TEST_NODES)
    {
        auto const t0 = std::chrono::steady_clock::now();
        auto search = [&]()
        {
            PathGenerator path(bot);
            G3D::Vector3 const at(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), point(x, y, z);
            return path.SearchLongPath(fromPoint ? point : at, fromPoint ? at : point, maxNodes, ISLAND_TEST_POLYS);
        };
        auto usSince = [&]() { return uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count()); };
        IslandSearch out;
        out.R = search();
        out.FirstUs = usSince();
        out.SearchedBefore = out.R.Searched;
        out.EdgesBefore = out.R.UnloadedEdges;
        if (reload && out.R.UnloadedEdges && out.R.Ran && !out.R.Reached)
        {
            Map* map = bot->IsInWorld() ? bot->GetMap() : nullptr;
            if (!BotTravelMgr::IslandReloadEnabled())
                out.ReloadSkip = "disabled";
            else if (!map)
                out.ReloadSkip = "not_in_world";
            else
            {
                for (PathGenerator::LongPathResult::UnloadedTile const& t : out.R.UnloadedTiles)
                {
                    if (out.Grids >= ISLAND_RELOAD_MAX_GRIDS)
                        break;
                    if (map->IsGridLoaded(t.X, t.Y))
                        continue;
                    map->LoadGrid(t.X, t.Y);
                    ++out.Grids;
                }
                out.Reload = true;
                out.R = search();
                uint32 left = out.R.UnloadedEdges;
                for (PathGenerator::LongPathResult::UnloadedTile const& t : out.R.UnloadedTiles)
                    if (map->IsGridLoaded(t.X, t.Y))
                    {
                        out.MissingTileEdges += t.Edges;
                        left -= std::min(left, t.Edges);
                    }
                out.R.UnloadedEdges = left;
            }
        }
        out.Us = usSince();
        return out;
    }

    /// The island test's answer for the event rows: off_island (the only one that recovers), reached, or why it is unknown.
    char const* IslandVerdict(PathGenerator::LongPathResult const& r)
    {
        if (r.Fail)
            return r.Fail;
        if (r.OffIsland())
            return "off_island";
        if (r.Reached)
            return "reached";
        if (r.OutOfNodes)
            return "out_of_nodes";
        if (r.BufferTooSmall)
            return "buffer_too_small";
        if (r.UnloadedEdges)
            return "unloaded_edge";
        return "unknown";
    }

    /// Every floor at (x, y), top down (vmap probes, as the guide's ProbeFloors, and the terrain).
    std::vector<float> ProbeMeshFloors(Player* bot, float x, float y)
    {
        Map* map = bot->GetMap();
        std::vector<float> floors;
        float from = MAX_HEIGHT;
        float previous = std::numeric_limits<float>::infinity();
        for (uint32 i = 0; i < 12; ++i)
        {
            float const h = i ? BotSteer::NextSurfaceDown(map, bot->GetPhaseShift(), x, y, from)
                : map->GetHeight(bot->GetPhaseShift(), x, y, from, true, 2.0f * MAX_HEIGHT);
            if (!std::isfinite(h) || h <= INVALID_HEIGHT || h > previous - 0.5f)
                break;
            previous = h;
            from = h - 0.5f;
            floors.push_back(h);
        }
        float const ground = map->GetGridHeight(bot->GetPhaseShift(), x, y);
        if (ground > INVALID_HEIGHT && std::none_of(floors.begin(), floors.end(), [ground](float f) { return std::fabs(f - ground) < 0.5f; }))
            floors.push_back(ground);
        return floors;
    }

    /// The floors of ProbeMeshFloors a walker stands on: a navmesh polygon at the floor (the guide's OnMeshFloors test, its
    /// box grown to 3 yd for a point beside an obstacle - a counter, an anvil - on its floor).
    std::vector<float> PolygonFloors(Player* bot, float x, float y)
    {
        std::vector<float> floors;
        dtNavMeshQuery const* query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), x, y);
        if (!query)
            return floors;
        for (float const h : ProbeMeshFloors(bot, x, y))
        {
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, x, y, h, { 1.5f, 3.0f }, 2.0f);
            if (poly.Found && std::fabs(poly.Z - h) <= 2.0f)
                floors.push_back(h);
        }
        return floors;
    }

    float PathLength(Movement::PointsArray const& pts)
    {
        float len = 0.0f;
        for (size_t i = 1; i < pts.size(); ++i)
            len += (pts[i] - pts[i - 1]).length();
        return len;
    }

    bool RouteFloor(Player* bot, float x, float y, std::vector<float> const& floors, BotRouterHop const* next, float& floorZ);

    /// The floor at (x, y) a z-less walk hop targets. \a how says which rule chose it.
    /// "mesh": a PATHFIND_NORMAL path from the bot ends on it (the shortest walk of those).
    /// "mesh_wide": no floor passes that test and the bot stands on the mesh - the wider search reaches it from the bot
    /// (the shortest of those).
    /// "mesh_route": no floor passes that test - the bot stands off the mesh (a relogin or a teleport onto a ledge the
    /// navmesh does not cover; the path generator then snaps the start to the nearest polygon, which may be a
    /// disconnected island) - and the next hop is a walk on this map: the floor whose own polygon has a path that ends
    /// closest (2D) to the next hop's point, i.e. the floor the route goes on from. A floor off the mesh itself
    /// (FARFROMPOLY_START from it) or with no path is not a candidate.
    /// False when neither rule chooses a floor (the caller keeps its per-tick floor near the bot's height).
    bool FindMeshFloor(Player* bot, float x, float y, BotRouterHop const* next, float& floorZ, char const*& how)
    {
        std::vector<float> const floors = ProbeMeshFloors(bot, x, y);
        float best = std::numeric_limits<float>::infinity();
        bool offMesh = false;
        for (float const h : floors)
        {
            PathGenerator path(bot);
            path.CalculatePath(x, y, h, false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() & PATHFIND_FARFROMPOLY_START)
                offMesh = true;
            if (path.GetPathType() != PATHFIND_NORMAL || pts.empty() || (pts.back() - G3D::Vector3(x, y, h)).length() > 3.0f)
                continue;
            float const len = PathLength(pts);
            if (len < best)
            {
                best = len;
                floorZ = h;
                how = "mesh";
            }
        }
        if (std::isfinite(best))
            return true;

        // "mesh_wide": the floor whose polygon the wider search (BotSteer's WideWay budget) reaches from the bot, the
        // shortest of those. The production query's 1024 nodes run out before a long way round does: from outside the
        // Stormwind Keep's east wall (-8301, 341, 116) to Wrathion 189569 upstairs (-8309, 336, 155.4) the corridor is
        // 832 yd through the keep's gate, and the floor near the bot's height there (the terrain under the keep, z 111)
        // is a pocket off the bot's island that the walk stalls 11 yd short of. BotSteer walks the chosen floor's wide way.
        // A bot off the mesh is mesh_route's: its search would start from the polygon the start snaps to.
        if (floors.size() >= 2 && !offMesh)
        {
            PathGenerator wide(bot);
            G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            for (float const h : floors)
            {
                Movement::PointsArray pts;
                PathGenerator::LongPathResult const r = wide.SearchLongPath(from, G3D::Vector3(x, y, h),
                    ROUTED_WALK_WIDE_FLOOR_NODES, ROUTED_WALK_WIDE_FLOOR_POLYS, nullptr, 0, &pts);
                if (!r.Reached || pts.size() < 2 || (pts.back() - G3D::Vector3(x, y, h)).length() > 3.0f)
                    continue;
                float const len = PathLength(pts);
                if (len < best)
                {
                    best = len;
                    floorZ = h;
                    how = "mesh_wide";
                }
            }
            if (std::isfinite(best))
                return true;
        }

        if (!RouteFloor(bot, x, y, floors, next, floorZ))
            return false;
        how = "mesh_route";
        return true;
    }

    /// FindMeshFloor's "mesh_route" rule: of \a floors at (x, y), the one the route goes on from to \a next, a walk on this map.
    bool RouteFloor(Player* bot, float x, float y, std::vector<float> const& floors, BotRouterHop const* next, float& floorZ)
    {
        if (!next || next->Kind != "walk" || next->Dst.Map != bot->GetMapId() || floors.size() < 2)
            return false;

        float bestGap = std::numeric_limits<float>::infinity();
        float bestLen = std::numeric_limits<float>::infinity();
        for (float const h : floors)
        {
            float nz = next->Dst.Z;
            if (nz == 0.0f)
            {
                // The next hop's floor near this floor's height (the per-tick rule of the walk branch, from this floor).
                float const nf = bot->GetMap()->GetHeight(bot->GetPhaseShift(), next->Dst.X, next->Dst.Y, h + 5.0f, true, 100.0f);
                float const ng = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), next->Dst.X, next->Dst.Y);
                nz = nf > INVALID_HEIGHT ? nf : (ng > INVALID_HEIGHT ? ng : h);
            }
            PathGenerator path(bot);
            path.CalculatePath(x, y, h, next->Dst.X, next->Dst.Y, nz, false);
            Movement::PointsArray const& pts = path.GetPath();
            uint32 const type = uint32(path.GetPathType());
            if (pts.size() < 2 || (type & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START | PATHFIND_NOT_USING_PATH | PATHFIND_SHORTCUT)))
                continue;
            float const gap = std::hypot(pts.back().x - next->Dst.X, pts.back().y - next->Dst.Y);
            float const len = PathLength(pts);
            // The closest end wins; within 3 yd of each other, the shorter path.
            if (gap < bestGap - 3.0f || (gap < bestGap + 3.0f && len < bestLen))
            {
                bestGap = std::min(gap, bestGap);
                bestLen = len;
                floorZ = h;
            }
        }
        return std::isfinite(bestGap);
    }

    /// The floor at (x, y) of a z-less hop no path from the bot reaches yet, whatever the bot's height: of two or more
    /// surfaces there (a pass under a mountain, a room under its roof), the one with a navmesh polygon ("mesh_floor"), or of
    /// several such, the one the route goes on from ("mesh_route") or, where the route ends, the one the creature spawned at
    /// the point stands on ("spawn_floor"). The navmesh tile loads with the map's grid, so the
    /// point's grid is loaded; a point with a single surface loads nothing. False: neither rule chooses a floor.
    bool FindFarFloor(Player* bot, float x, float y, BotRouterHop const* next, float& floorZ, char const*& how)
    {
        if (ProbeMeshFloors(bot, x, y).size() < 2)
            return false;
        bot->GetMap()->LoadGrid(x, y);
        std::vector<float> const floors = PolygonFloors(bot, x, y);
        if (floors.size() == 1)
        {
            floorZ = floors.front();
            how = "mesh_floor";
            return true;
        }
        if (RouteFloor(bot, x, y, floors, next, floorZ))
        {
            how = "mesh_route";
            return true;
        }
        constexpr float SPAWN_FLOOR_REACH_YD = 5.0f;
        constexpr float SPAWN_FLOOR_GAP_YD = 5.0f;
        float spawnZ = 0.0f;
        if (floors.empty() || !BotGuideMgr::NearestSpawnHeight(bot->GetMapId(), x, y, SPAWN_FLOOR_REACH_YD, spawnZ))
            return false;
        float const nearest = *std::ranges::min_element(floors, {}, [spawnZ](float floor) { return std::fabs(floor - spawnZ); });
        if (std::fabs(nearest - spawnZ) > SPAWN_FLOOR_GAP_YD)
            return false;
        floorZ = nearest;
        how = "spawn_floor";
        return true;
    }
}

float BotTravelMgr::WalkFloorZ(Player* bot, float x, float y, float z)
{
    if (!bot || !bot->GetMap())
        return z;
    float best = z;
    float bestGap = std::numeric_limits<float>::infinity();
    for (float const h : PolygonFloors(bot, x, y))
    {
        if (std::fabs(h - z) < bestGap)
        {
            bestGap = std::fabs(h - z);
            best = h;
        }
    }
    return best;
}

void BotTravelMgr::OpenHopSpan(BotTravelTrip& trip, BotTravelHost& host, BotRouterHop const& h)
{
    if (!trip.EvTripId)
    {
        trip.EvHopId = 0;
        return;
    }
    host.OpenSpan(BotTravelHost::Span::Hop, trip.EvHopId, [&](int64 at)
        { return sBotEventLog->OpenHop(at, trip.EvTripId, trip.HopIndex + 1, h.Kind, h.EdgeId, h.Title); });
}

void BotTravelMgr::CloseHop(BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view how)
{
    if (!trip.EvHopId)
        return;
    uint64 const hopId = trip.EvHopId;
    host.CloseSpan(BotTravelHost::Span::Hop, trip.EvHopId, [&](int64 at, BotSpanTotals const* totals)
        { sBotEventLog->CloseHop(at, hopId, outcome, how, totals); });
}

void BotTravelMgr::CloseTrip(Player const* bot, BotTravelTrip& trip, BotTravelHost& host, char const* outcome, std::string_view detail)
{
    if (!trip.EvTripOpen)
        return;
    trip.EvTripOpen = false;
    BotEvent ev("Travel", "executor", "trip_close");
    if (bot)
        ev.Bot(bot);
    else
        ev.GuidCounter(trip.EvGuid);
    ev.Span(host.AttemptId(), trip.EvTripId)
        .UInt("trip_no", trip.TripNo).Str("outcome", outcome).Str("detail", detail)
        .UInt("ms", trip.TripStartMs ? getMSTimeDiff(trip.TripStartMs, getMSTime()) : 0)
        .UInt("hops_done", trip.HopIndex).UInt("hops", trip.Hops.size()).UInt("replans", trip.Replans)
        .Emit();
    // The trip's open hop ends with it; the trip row is updated last.
    CloseHop(trip, host, "trip_closed", outcome);
    if (trip.EvTripId)
    {
        uint64 const tripId = trip.EvTripId;
        host.CloseSpan(BotTravelHost::Span::Trip, trip.EvTripId, [&](int64 at, BotSpanTotals const* totals)
            { sBotEventLog->CloseTrip(at, tripId, outcome, detail, trip.HopIndex, uint32(trip.Hops.size()), trip.Replans, totals); });
    }
}

void BotTravelMgr::ClearTrip(BotTravelTrip& trip, BotTravelHost& host)
{
    // Any trip still open ends here (a goal change, a halt, a step that moved on): the paths that know why close it first.
    CloseTrip(nullptr, trip, host, "cleared", "");
    trip.Mode = 0;
    trip.ActionDone = false;
    trip.ForRoute = false;
    trip.ActionMap = 0;
    trip.ActionMs = 0;
    trip.PendingMs = 0;
    trip.Hops.clear();
    trip.HopIndex = 0;
    trip.TripStartMs = 0;
    trip.Replans = 0;
    trip.SameReplans = 0;
    trip.FailedEdges.clear();
    trip.FromMap = 0;
    trip.DestUiMap = 0;
    trip.TravelCfg.clear();
    trip.NoTravel = false;
    trip.EdgeResolved = false;
    trip.WalkBest = 0.0f;
    trip.WalkGauge = BotWalkGauge();
    trip.WalkBestMs = 0;
    trip.WalkTickMs = 0;
    trip.MountMs = 0;               // a new trip's ride decision is not throttled by an earlier trip's mount tries
    trip.WalkNavLink = false;
    trip.WalkNavLinkSinceMs = 0;
    trip.WalkHeld = false;
    trip.WalkZHop = UINT32_MAX;
    trip.FarZHop = UINT32_MAX;
    trip.NearZHop = UINT32_MAX;
    trip.WalkZTryMs = 0;
    trip.WalkZTries = 0;
    trip.Island = BotTravelTrip::IslandRecovery();
    trip.ClickPick.Clear();
}

bool BotTravelMgr::PointOffIsland(Player* bot, float x, float y, float z)
{
    return SearchIsland(bot, x, y, z, /*reload*/ false, /*fromPoint*/ true, ISLAND_QUICK_NODES).R.OffIsland();
}

void BotTravelMgr::StartTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, char const* site, WorldLocation const& dest,
    uint32 destUiMap, std::string const& travelCfg, bool noTravel, BotRouterResult const& r, bool forRoute)
{
    uint32 const now = getMSTime();
    CloseTrip(bot, trip, host, "superseded", site);
    ClearTrip(trip, host);
    host.TakeTeleport();           // a teleport before this trip opened is not this trip's
    trip.Mode = uint8(BotTravelMode::Routed);
    trip.StartedMs = now;
    trip.ForRoute = forRoute;
    host.ForgetApproach();
    trip.Hops = r.Hops;
    trip.HopIndex = 0;
    ++trip.TripNo;
    trip.TripStartMs = now;
    trip.Replans = 0;
    trip.SameReplans = 0;
    trip.FailedEdges.clear();
    trip.FromMap = bot->GetMapId();
    trip.Dest = dest;
    trip.DestUiMap = destUiMap;
    trip.TravelCfg = travelCfg;
    trip.NoTravel = noTravel;
    trip.EdgeResolved = false;
    trip.EvTripOpen = true;
    trip.EvGuid = bot->GetGUID().GetCounter();
    trip.EvHopOpen = UINT32_MAX;
    trip.EvHopId = 0;
    {
        BotEventLog::TripOpen t;
        t.Guid = trip.EvGuid;
        t.AttemptId = host.AttemptId();
        t.TripNo = trip.TripNo;
        t.Site = site;
        t.FromUiMap = r.FromUiMap;
        t.ToUiMap = destUiMap;
        t.ToMap = dest.GetMapId();
        t.ToX = dest.GetPositionX();
        t.ToY = dest.GetPositionY();
        t.ToZ = dest.GetPositionZ();
        t.CostS = r.TotalS;
        t.Hops = uint32(r.Hops.size());
        host.OpenSpan(BotTravelHost::Span::Trip, trip.EvTripId, [&](int64 at) { return sBotEventLog->OpenTrip(at, t); });
    }
    trip.EvWatch = 0;
    float planLen = 0.0f;
    for (BotRouterHop const& h : r.Hops)
        if (h.Src.Map == h.Dst.Map)
            planLen += std::hypot(h.Dst.X - h.Src.X, h.Dst.Y - h.Src.Y);
    BotEvent ev("Travel", "executor", "trip_open");
    ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", trip.TripNo).Str("site", site)
        .UInt("to_map", dest.GetMapId()).Real("to_x", dest.GetPositionX()).Real("to_y", dest.GetPositionY()).Real("to_z", dest.GetPositionZ())
        .UInt("to_uimap", destUiMap).UInt("from_uimap", r.FromUiMap).UInt("plan_to_uimap", r.ToUiMap)
        .Real("cost_s", r.TotalS).Real("plan_len_yd", planLen);
    if (dest.GetMapId() == bot->GetMapId())
        ev.Real("straight_yd", std::hypot(dest.GetPositionX() - bot->GetPositionX(), dest.GetPositionY() - bot->GetPositionY()));
    ev.Json("route", BotRouter::RouteJson(bot->GetName(), r)).Emit();
}

void BotTravelMgr::StartStallTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host, WorldLocation const& dest, uint32 destUiMap,
    std::string const& travelCfg, bool noTravel, BotRouterResult const& r)
{
    BotRouterResult plan = r;
    if (!plan.Found || plan.Hops.empty())
    {
        BotRouterHop hop;
        hop.Kind = "walk";
        hop.Title = "stall: walk to the step point";
        hop.Src.Map = bot->GetMapId();
        hop.Src.X = bot->GetPositionX();
        hop.Src.Y = bot->GetPositionY();
        hop.Src.Z = bot->GetPositionZ();
        hop.Dst.Map = dest.GetMapId();
        hop.Dst.X = dest.GetPositionX();
        hop.Dst.Y = dest.GetPositionY();
        hop.Dst.Z = dest.GetPositionZ();
        plan.Found = true;
        plan.Hops.assign(1, hop);
    }
    StartTrip(bot, trip, host, "stall", dest, destUiMap, travelCfg, noTravel, plan, /*forRoute*/ false);
    BotRouterHop const& first = trip.Hops[0];
    if (first.Kind == "walk" && first.Dst.Map == bot->GetMapId())
    {
        // The first hop's bests are the walk watchdog's own measures (ReadWalkProgress) read here, already expired: the
        // next tick that is no progress in either fires the routed stall handling. A z-less point is read at the bot's height.
        uint32 const now = getMSTime();
        trip.WalkGauge = BotWalkGauge();
        WalkProgress const seed = ReadWalkProgress(bot, first.Dst.X, first.Dst.Y, first.Dst.Z != 0.0f ? first.Dst.Z : bot->GetPositionZ(),
            now, trip.WalkGauge);
        RestartWalkBest(trip.WalkGauge, seed);
        trip.WalkBest = trip.WalkGauge.BestD3;
        trip.WalkBestMs = now - ROUTED_WALK_STALL_MS - 1;
        trip.WalkAnchorX = bot->GetPositionX();
        trip.WalkAnchorY = bot->GetPositionY();
        trip.WalkAnchorZ = bot->GetPositionZ();
    }
}

bool BotTravelMgr::UpdateTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host)
{
    if (!trip.Mode)
        return false;

    // A trip may refresh the step's watchdog (a flight or a portal is part of the
    // hop), but not forever: a trip that never lands must not freeze the step.
    //
    // The budget is for a trip that is *stuck*, not for one that is demonstrably
    // under way: a cross-map flight can be a quarter of an hour of air time (the
    // 582 -> 26 route alone is 965 s), and a portal or a cast is the same kind of
    // progress. Age only counts while the bot is actually idle.
    bool const underWay = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)
        || !bot->m_taxi.empty();                                // a flight in the air

    if (!underWay && getMSTime() - trip.StartedMs > TRAVEL_PLAN_MAX_HOLD_MS)
    {
        host.Diag("the travel plan has been running for too long; dropping it");
        ClearTrip(trip, host);
        return false;
    }

    if (BotTravelMode(trip.Mode) == BotTravelMode::Routed)
        return UpdateRoutedTrip(bot, trip, host);
    ClearTrip(trip, host);
    return false;
}

// BotTravelMgr::UpdateRoutedTrip: the strategies it runs in order. Each stage returns true to end the tick (Done sets the
// call's result) and false to continue with the next; the locals the stages share are the members of RoutedTripRun.
struct BotTravelMgr::RoutedTripRun
{
    RoutedTripRun(BotTravelMgr& m, Player* b, BotTravelTrip& t, BotTravelHost& hs)
        : mgr(m), bot(b), trip(t), host(hs), now(getMSTime()), tripNo(t.TripNo) { }

    BotTravelMgr& mgr;
    Player* bot;
    BotTravelTrip& trip;
    BotTravelHost& host;
    uint32 const now;
    uint32 const tripNo;
    bool result = false;
    BotRouterHop const* hp = nullptr;   // the current hop (trip.Hops[trip.HopIndex]), bound once the trip has one
    uint32 k = 0;                       // the trip's hop count
    // The walk or fly hop's state, shared by its stages.
    float x = 0.0f, y = 0.0f, z = 0.0f;
    char const* zSource = "given";
    bool hopOpening = false;
    float d2 = 0.0f;
    bool held = false;
    bool outdoors = false;
    bool outdoorsNow = false;
    bool flyPending = false;
    BotSteer::Issue steer;
    BotMoveOutcome outcome{};
    // The edge hop's copy of the router's view.
    PlanHop hop;

    bool Done(bool r)
    {
        result = r;
        return true;
    }

    std::string where()
    {
        return Trinity::StringFormat("map {} ({:.0f}, {:.0f}, {:.0f})", bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    }

    std::string target()
    {
        return Trinity::StringFormat("map {} ({:.0f}, {:.0f})", trip.Dest.GetMapId(), trip.Dest.GetPositionX(), trip.Dest.GetPositionY());
    }

    bool abandon(char const* reason, std::string const& detail)
    {
        mgr.CloseTrip(bot, trip, host, reason, detail);
        host.Stop(reason, detail);
        return true;                        // halted: nothing else runs this tick
    }

    // Next hop; the last one done is the arrival and the step controller takes over at the step target.
    bool nextHop()
    {
        ++trip.HopIndex;
        trip.EdgeResolved = false;
        trip.WalkBest = 0.0f;
        trip.WalkGauge = BotWalkGauge();
        trip.WalkTickMs = 0;
        trip.WalkNavLink = false;
        trip.WalkNavLinkSinceMs = 0;
        trip.WalkHeld = false;
        trip.ActionDone = false;
        trip.ActionMs = 0;
        trip.PendingMs = 0;
        trip.StartedMs = now;    // a finished hop is progress: the hold bounds one hop, not the trip
        host.HopFinished(now);
        if (trip.HopIndex < trip.Hops.size())
            return true;
        mgr.CloseTrip(bot, trip, host, "arrived", "");
        mgr.ClearTrip(trip, host);
        host.ForgetMoveTarget();
        return false;
    }

    // Whether \a route is the route the trip already holds: the same hops to the same points. The first hop's source is
    // the bot's own position, which the caller compares.
    bool sameRoute(std::vector<BotRouterHop> const& route) const
    {
        return std::equal(route.begin(), route.end(), trip.Hops.begin(), trip.Hops.end(), [](BotRouterHop const& a, BotRouterHop const& b)
        {
            return a.Kind == b.Kind && a.EdgeId == b.EdgeId && a.Reverse == b.Reverse
                && a.Dst.Map == b.Dst.Map && a.Dst.X == b.Dst.X && a.Dst.Y == b.Dst.Y;
        });
    }

    bool replan(std::string const& why)
    {
        ++trip.Replans;
        BotRouterResult const r = sBotRouter->Reach(bot, trip.Dest.GetMapId(), trip.Dest.GetPositionX(), trip.Dest.GetPositionY(),
            trip.Dest.GetPositionZ(), trip.DestUiMap, &trip.TravelCfg, trip.NoTravel);
        BotEvent("Travel", "executor", "replan").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).Str("why", why).Bool("found", r.Found)
            .Real("cost_s", r.TotalS).Json("route", BotRouter::RouteJson(bot->GetName(), r)).Emit();
        trip.EvHopOpen = UINT32_MAX;
        mgr.CloseHop(trip, host, "trip_closed", "replan");
        trip.EvWatch = 0;
        if (!r.Found || r.Hops.empty())
            return abandon("no_route", "from " + where() + " to " + target() + " after " + why + ": the router finds no route");
        // A route that did not move the bot last time does not move it now: ROUTED_SAME_REPLANS of them in a row end the trip.
        bool const samePlace = trip.Replans > 1 && trip.ReplanAt.GetMapId() == bot->GetMapId()
            && bot->GetExactDist(trip.ReplanAt) <= ROUTED_SAME_REPLAN_YD;
        trip.SameReplans = samePlace && sameRoute(r.Hops) ? trip.SameReplans + 1 : 0;
        trip.ReplanAt.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0.0f);
        if (trip.SameReplans >= ROUTED_SAME_REPLANS)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": " + std::to_string(trip.SameReplans)
                + " replans in a row gave the same route from the same place, last after " + why);
        trip.Hops = r.Hops;
        trip.HopIndex = 0;
        trip.EdgeResolved = false;
        trip.WalkBest = 0.0f;
        trip.WalkGauge = BotWalkGauge();
        trip.WalkTickMs = 0;
        trip.WalkNavLink = false;
        trip.WalkNavLinkSinceMs = 0;
        trip.WalkHeld = false;
        trip.ActionDone = false;
        trip.ActionMs = 0;
        trip.PendingMs = 0;
        host.ForgetMoveTarget();
        trip.StartedMs = now;
        host.RefreshStepBudget(now);
        return true;
    }

    // An edge hop failed. A deterministic reason is a compile-time defect of the edge: the bot stops and reports it
    // (edge, content key, src_line), no replan. Bot state backs this bot off the edge and replans once; a second
    // failure in the trip stops the bot.
    bool hopFailed(PlanHop const& hop, HopFailReason reason, std::string const& summary)
    {
        uint32 const k = uint32(trip.Hops.size());
        bool const deterministic = IsDeterministic(reason);
        BotEvent("Travel", "executor", "hop_failed").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
            .UInt("edge_id", hop.EdgeId).Str("title", hop.Title).Str("reason", HopFailReasonName(reason)).Str("summary", summary)
            .Str("then", deterministic ? "stop" : "backoff").Emit();
        mgr.CloseHop(trip, host, "failed", HopFailReasonName(reason));
        trip.FailedEdges.push_back(hop.EdgeId);
        std::string const why = "edge " + std::to_string(hop.EdgeId) + " '" + hop.Title + "' (kind " + std::to_string(uint32(hop.Kind))
            + ", content_key " + (hop.ContentKey.empty() ? std::string("-") : hop.ContentKey) + ", src_line " + (hop.SrcLine.empty() ? std::string("-") : hop.SrcLine)
            + ") " + HopFailReasonName(reason) + ": " + summary;
        if (deterministic)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": " + why);
        mgr.BackOffPlanHop(bot, hop.EdgeId);
        if (trip.FailedEdges.size() >= 2)
            return abandon("hop_failed", "from " + where() + " to " + target() + ": second failure in the trip, " + why);
        return replan(why);
    }

    // The island recovery's one event, then the trip ends `island_recovery` and the step controller plans
    // again from where the bot now stands (TeleportedMidTrip, as for a teleport the trip did not plan).
    bool islandDone()
    {
        BotTravelTrip::IslandRecovery const& ir = trip.Island;
        bool const moved = bot->GetMapId() != ir.From.GetMapId() || bot->GetExactDist2d(ir.From) > ISLAND_MOVED_YD;
        BotEvent("Travel", "executor", "island_recovery").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
            .UInt("hop", trip.HopIndex + 1).Int("searched", ir.Searched).Bool("reached", ir.Reached).Bool("out_of_nodes", ir.OutOfNodes)
            .UInt("us", ir.Us).UInt("home_us", ir.HomeUs).Str("method", ir.Method).Str("hearth_skip", ir.HearthSkip).UInt("cast_result", ir.CastResult)
            .UInt("from_map", ir.From.GetMapId()).Real("from_x", ir.From.GetPositionX()).Real("from_y", ir.From.GetPositionY()).Real("from_z", ir.From.GetPositionZ())
            .UInt("to_map", ir.To.GetMapId()).Real("to_x", ir.To.GetPositionX()).Real("to_y", ir.To.GetPositionY()).Real("to_z", ir.To.GetPositionZ())
            .Real("dst_x", ir.HopDst.GetPositionX()).Real("dst_y", ir.HopDst.GetPositionY()).Real("dst_z", ir.HopDst.GetPositionZ())
            .UInt("landed_map", bot->GetMapId()).Real("landed_x", bot->GetPositionX()).Real("landed_y", bot->GetPositionY())
            .Real("landed_z", bot->GetPositionZ()).Bool("moved", moved).UInt("ms", getMSTimeDiff(ir.StartMs, now))
            .Str("outcome", moved ? "island_recovery" : "hop_failed").Emit();
        host.TakeTeleport();
        if (!moved)
        {
            // The teleport landed where the bot stalled (the graveyard or homebind is on its own island): no recovery.
            std::string const stall = ir.Stall + "; the island recovery (" + ir.Method + ") landed within "
                + std::to_string(uint32(ISLAND_MOVED_YD)) + " yd of the stall";
            trip.Island = BotTravelTrip::IslandRecovery();
            return abandon("hop_failed", stall);
        }
        std::string const detail = Trinity::StringFormat("{}; off the navmesh island (searched {} nodes, {} us): {} to {}", ir.Stall, ir.Searched,
            ir.Us, ir.Method, where());
        mgr.CloseTrip(bot, trip, host, "island_recovery", detail);
        mgr.ClearTrip(trip, host);
        host.TeleportedMidTrip();
        return false;
    }

    // The graveyard, else the homebind (BotSteer::SafeSpot, the under-the-world recovery's chain); a teleport
    // that does not take leaves the stall to the stop it would have had.
    bool islandTeleport(char const* skip)
    {
        BotTravelTrip::IslandRecovery& ir = trip.Island;
        ir.HearthSkip = skip;
        char const* method = "none";
        WorldLocation const to = BotSteer::SafeSpot(bot, method);
        ir.To = to;
        if (!BotSteer::TeleportToSafeSpot(bot, to))
        {
            ir.Method = "none";
            BotEvent("Travel", "executor", "island_recovery").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                .UInt("hop", trip.HopIndex + 1).Int("searched", ir.Searched).Bool("reached", ir.Reached).Bool("out_of_nodes", ir.OutOfNodes)
                .UInt("us", ir.Us).UInt("home_us", ir.HomeUs).Str("method", "none").Str("hearth_skip", ir.HearthSkip).UInt("cast_result", ir.CastResult)
                .UInt("from_map", ir.From.GetMapId()).Real("from_x", ir.From.GetPositionX()).Real("from_y", ir.From.GetPositionY()).Real("from_z", ir.From.GetPositionZ())
                .UInt("to_map", to.GetMapId()).Real("to_x", to.GetPositionX()).Real("to_y", to.GetPositionY()).Real("to_z", to.GetPositionZ())
                .Str("tried", method).Emit();
            std::string const stall = ir.Stall;
            trip.Island = BotTravelTrip::IslandRecovery();
            return abandon("hop_failed", stall);
        }
        ir.Method = method;
        ir.Phase = 2;
        ir.StartMs = now;
        host.RefreshStepBudget(now);
        return true;
    }

    bool IslandRecovery()
    {
        if (trip.Island.Phase)
        {
            BotTravelTrip::IslandRecovery& ir = trip.Island;
            host.RefreshStepBudget(now);
            if (ir.Phase == 1)
            {
                // The Hearthstone: the trip holds the bot (no walk is issued) until the landing; a cast that ends without
                // one (interrupted, refused at its end) falls back to the teleport.
                bool const landed = bot->GetMapId() != ir.From.GetMapId() || bot->GetExactDist2d(ir.From) > ISLAND_MOVED_YD;
                if (landed && !bot->IsBeingTeleported())
                    return Done(islandDone());
                if (bot->IsBeingTeleported() || bot->FindCurrentSpellBySpellId(BotIds::HEARTHSTONE_SPELL))
                    return Done(true);
                if (!ir.CastEndMs)
                    ir.CastEndMs = now;
                if (getMSTimeDiff(ir.CastEndMs, now) < ISLAND_LANDING_GRACE_MS)
                    return Done(true);
                return Done(islandTeleport("cast_failed"));
            }
            // Phase 2: the teleport settles (the near teleport's acknowledgement), then the trip ends.
            if (bot->IsBeingTeleported() && getMSTimeDiff(ir.StartMs, now) < ISLAND_TELEPORT_SETTLE_MS)
                return Done(true);
            return Done(islandDone());
        }
        return false;
    }

    bool TripEnded()
    {
        if (trip.HopIndex >= trip.Hops.size())
        {
            host.TakeTeleport();
            mgr.ClearTrip(trip, host);
            return Done(false);
        }
        return false;
    }

    bool TeleportSince()
    {
        // A teleport completed since the last tick (BotMgr::AcknowledgeTeleport). The trip planned it only when the current
        // hop is an edge hop that acted (a portal, a hearth, a flight) or an areatrigger hop the walk crosses (portedOnTheWalk
        // below); the hop-done checks below take those. Any other teleport (a GM port, a summon, corpse recovery, a
        // fast-forward) leaves the trip's next point wherever the bot was: the trip ends here and the step controller plans
        // again from where the bot now stands on its next tick.
        if (host.TakeTeleport())
        {
            BotRouterHop const& th = trip.Hops[trip.HopIndex];
            bool planned = false;
            if (th.EdgeId != 0)
            {
                if (trip.ActionDone)
                    planned = true;
                else
                {
                    PlanHop eh;
                    bool const have = trip.EdgeResolved ? (eh = trip.EdgeHop, true) : sBotRouter->GetHop(th.EdgeId, th.Reverse, eh);
                    planned = have && (eh.Kind == 3 || (eh.Kind == 10 && (eh.RefType == 4 || eh.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((eh.Kind == 12 || eh.Kind == 13) && eh.WalkPortal));
                }
            }
            // The walk to an areatrigger hop's source ends inside the trigger (edge 46's source lies 9 yd into trigger 527's
            // 10 yd sphere), so the client stand-in can port the bot before this walk hop sees its arrival. A port that
            // lands at the next hop's destination is that hop's own teleport: the walk is done and the areatrigger hop's
            // portedOnTheWalk rule closes it on this tick.
            else if (trip.HopIndex + 1 < trip.Hops.size() && trip.Hops[trip.HopIndex + 1].EdgeId != 0)
            {
                BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
                PlanHop eh;
                if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh)
                    && (eh.Kind == 3 || (eh.Kind == 10 && (eh.RefType == 4 || eh.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((eh.Kind == 12 || eh.Kind == 13) && eh.WalkPortal))
                    && eh.Dst.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(eh.Dst) <= 25.0f)
                {
                    planned = true;
                    BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                        .UInt("hop", trip.HopIndex + 1).UInt("hops", uint32(trip.Hops.size())).Str("kind", th.Kind).UInt("edge_id", 0)
                        .UInt("ms", now - trip.EvHopOpenMs).Str("how", "ported").Emit();
                    mgr.CloseHop(trip, host, "done", "ported");
                    if (!nextHop())
                        return Done(false);
                }
            }
            if (!planned)
            {
                uint32 const hopNo = trip.HopIndex + 1, hops = uint32(trip.Hops.size());
                std::string const kind = th.Kind;
                BotEvent("Travel", "executor", "teleported").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", hopNo).UInt("hops", hops)
                    .Str("kind", kind).UInt("edge_id", th.EdgeId).UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
                mgr.CloseTrip(bot, trip, host, "teleported", Trinity::StringFormat("hop {}/{} {} to {}", hopNo, hops, kind, where()));
                mgr.ClearTrip(trip, host);
                // The step's one plan was this trip: without the reset its travel check never asks the router again, and
                // the step steers straight at its point from the landing (through the air down Teldrassil).
                host.TeleportedMidTrip();
                return Done(false);
            }
        }
        return false;
    }

    bool SettleWait()
    {
        // A flight or a teleport still settling (an edge hop's landing) is not the next hop's business: wait it out.
        if (!trip.ActionDone && (bot->IsInFlight() || bot->IsBeingTeleported() || !bot->m_taxi.empty()))
        {
            host.RefreshStepBudget(now);
            return Done(true);
        }
        return false;
    }

    bool SelectHop()
    {
        hp = &trip.Hops[trip.HopIndex];
        k = uint32(trip.Hops.size());
        return false;
    }

    bool WalkMapCheck()
    {
        BotRouterHop const& h = *hp;
        if (h.Dst.Map != bot->GetMapId())
            return Done(replan("hop " + std::to_string(trip.HopIndex + 1) + "/" + std::to_string(k) + " walks on map " + std::to_string(h.Dst.Map)
                + ", the bot is on map " + std::to_string(bot->GetMapId())));
        return false;
    }

    bool WalkTarget()
    {
        BotRouterHop const& h = *hp;
        x = h.Dst.X; y = h.Dst.Y; z = h.Dst.Z;
        zSource = "given";
        hopOpening = trip.EvHopOpen != trip.HopIndex;
        if (hopOpening)
        {
            trip.WalkZHop = UINT32_MAX;
            trip.FarZHop = UINT32_MAX;
            trip.NearZHop = UINT32_MAX;
            trip.WalkZTryMs = 0;
            trip.WalkZTries = 0;
            trip.FlyBlocked = 0;
            trip.FlyBlockedWhy.clear();
            trip.FlyBlockedMs = 0;
            trip.FlyBlockedFlights = 0;
            trip.FlyBlockedOffIsland = false;
            trip.LiquidScanned = false;
            trip.LiquidScannedNear = false;
            trip.LiquidFlights = 0;
            trip.FlyToSet = false;
        }
        // A z-less hop to the source of an AreaTrigger edge (the Deadmines entrance, edge 207: src_z NULL at trigger
        // 78's box) is aimed at the trigger's own floor, the floor its teleport fires on: the surface under the trigger's
        // centre (AreaTrigger.db2). The top-down ground there is the hill over the mine (z 66.4), where a flight landed and
        // no walk leads down to the cave (z 24.6); with the trigger's floor the leg's target is under cover, and the flight
        // planner lands only at an open-sky point the cave is walked from (CutBackToOpenSky), else the bot rides.
        if (z == 0.0f && trip.HopIndex + 1 < trip.Hops.size())
        {
            BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
            PlanHop eh;
            if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh) && !eh.Reverse
                && (eh.Kind == 3 || (eh.Kind == 10 && eh.RefType == 4)))
                if (AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(eh.RefId))
                    if (uint32(at->ContinentID) == bot->GetMapId() && Dist2D(at->Pos.X, at->Pos.Y, x, y) <= 25.0f)
                    {
                        float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), at->Pos.X, at->Pos.Y, at->Pos.Z + 1.0f, true, 20.0f);
                        z = floor > INVALID_HEIGHT ? floor : at->Pos.Z;
                        zSource = "trigger";
                    }
        }
        // A z-less hop to the source of a gameobject edge (a portal clicked in a portal room under a tower) is aimed at
        // the floor under the gameobject's spawn on the bot's map: the vmap floor near the bot's height there is a
        // surface over the room, and the top-down floor probe does not see a room under the terrain.
        if (z == 0.0f && trip.HopIndex + 1 < trip.Hops.size())
        {
            BotRouterHop const& nh = trip.Hops[trip.HopIndex + 1];
            PlanHop eh;
            if (sBotRouter->GetHop(nh.EdgeId, nh.Reverse, eh) && !eh.Reverse && eh.RefType == 2 && eh.RefId
                && (eh.Kind == 1 || eh.Kind == 10))
            {
                constexpr float GAMEOBJECT_HOP_NEAR_YD = 25.0f;
                BotWorldIndex::SpawnPos const* best = nullptr;
                float bestD = GAMEOBJECT_HOP_NEAR_YD;
                for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(eh.RefId))
                {
                    if (spawn.Map != bot->GetMapId())
                        continue;
                    float const d = Dist2D(spawn.X, spawn.Y, x, y);
                    if (d <= bestD)
                    {
                        bestD = d;
                        best = &spawn;
                    }
                }
                if (best)
                {
                    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), best->X, best->Y, best->Z + 1.0f, true, 20.0f);
                    z = floor > INVALID_HEIGHT && std::fabs(floor - best->Z) <= 5.0f ? floor : best->Z;
                    zSource = "gameobject";
                }
            }
        }
        if (z == 0.0f)
        {
            // No z (a guide step's world point, a node whose source row has none). The floor there the navmesh
            // walks the bot to, chosen once and kept for the hop - a point over two floors (the Shadowglen exit: the
            // walkway at 1361 and a disconnected ledge at 1383) must not follow the bot's height to the floor it cannot
            // reach. Asked at the hop's open and, while none is chosen, every ROUTED_WALK_MESH_Z_RETRY_MS within
            // ROUTED_WALK_MESH_Z_YD of the point.
            if (trip.WalkZHop != trip.HopIndex && h.Kind == "walk" && !bot->IsFlying() && trip.WalkZTries < ROUTED_WALK_MESH_Z_TRIES
                && (hopOpening || getMSTimeDiff(trip.WalkZTryMs, now) >= ROUTED_WALK_MESH_Z_RETRY_MS)
                && std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y) <= ROUTED_WALK_MESH_Z_YD)
            {
                trip.WalkZTryMs = now;
                ++trip.WalkZTries;
                float meshZ = 0.0f;
                char const* how = "mesh";
                BotRouterHop const* next = trip.HopIndex + 1 < trip.Hops.size() ? &trip.Hops[trip.HopIndex + 1] : nullptr;
                if (FindMeshFloor(bot, x, y, next, meshZ, how))
                {
                    trip.WalkZHop = trip.HopIndex;
                    trip.WalkZ = meshZ;
                    trip.WalkZSource = how;
                }
            }
            // Until then the hop aims at the floor FindFarFloor chooses at the hop's open: the floor near the bot's height
            // (below) misses a floor above the bot and reads the terrain over it, where a flight would land.
            if (hopOpening && trip.WalkZHop != trip.HopIndex)
            {
                BotRouterHop const* next = trip.HopIndex + 1 < trip.Hops.size() ? &trip.Hops[trip.HopIndex + 1] : nullptr;
                if (FindFarFloor(bot, x, y, next, trip.FarZ, trip.FarZSource))
                    trip.FarZHop = trip.HopIndex;
            }
            if (trip.WalkZHop == trip.HopIndex)
            {
                z = trip.WalkZ;
                zSource = trip.WalkZSource;
            }
            else if (trip.FarZHop == trip.HopIndex)
            {
                z = trip.FarZ;
                zSource = trip.FarZSource;
            }
            else
            {
                // No floor the navmesh reaches yet: the floor near the bot's own height first (vmaps: a crypt or a
                // building), else the terrain. Read at the hop's open and again each time the distance to the point halves, down
                // to NEAR_Z_EVERY_TICK_YD, from where it is read each tick.
                constexpr float NEAR_Z_EVERY_TICK_YD = 40.0f;
                float const away = std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y);
                if (trip.NearZHop != trip.HopIndex || away <= NEAR_Z_EVERY_TICK_YD || away <= trip.NearZAtYd * 0.5f)
                {
                    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 5.0f, true, 100.0f);
                    float const ground = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), x, y);
                    trip.NearZHop = trip.HopIndex;
                    trip.NearZAtYd = away;
                    trip.NearZ = floor > INVALID_HEIGHT ? floor : (ground > INVALID_HEIGHT ? ground : bot->GetPositionZ());
                    trip.NearZSource = floor > INVALID_HEIGHT ? "vmap" : (ground > INVALID_HEIGHT ? "grid" : "bot");
                }
                z = trip.NearZ;
                zSource = trip.NearZSource;
            }
        }
        return false;
    }

    bool WalkHopOpen()
    {
        BotRouterHop const& h = *hp;
        if (hopOpening)
        {
            trip.EvHopOpen = trip.HopIndex;
            trip.EvHopOpenMs = now;
            trip.EvWatch = 0;
            trip.MountMs = 0;       // a new hop tries its mount at once; the retry throttle runs within the hop
            OpenHopSpan(trip, host, h);
            BotEvent("Travel", "executor", "hop_open").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", h.EdgeId).Str("title", h.Title).Real("cost_s", h.CostS)
                .Real("dst_x", x).Real("dst_y", y).Real("z_given", h.Dst.Z).Real("z_used", z).Str("z_source", zSource)
                .Real("d2", std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y)).Real("bot_z", bot->GetPositionZ())
                .Emit();
        }
        d2 = std::hypot(bot->GetPositionX() - x, bot->GetPositionY() - y);
        held = bot->IsInCombat() || BotTravelMgr::WaitsOutCast(bot);
        return false;
    }

    bool FlyBlockedRepend()
    {
        BotRouterHop const& h = *hp;
        // A pending blocked-walk flight waits ROUTED_FLY_BLOCKED_PENDING_MS of this executor's own time: a fight, a cast or
        // a gap in which another layer drove the bot (a rest) restarts its clock and its mount try, so a pull that dismounts
        // the bot mid-summon does not end the flight before the mount is summoned again.
        if (trip.FlyBlocked == 2 && (held || (trip.WalkTickMs && now - trip.WalkTickMs > ROUTED_WALK_GAP_MS)))
        {
            trip.FlyBlockedMs = now;
            trip.MountMs = 0;
        }
        // A blocked-walk flight that came down short of the hop's point (a pull dismounted the bot in the air, a leg cut
        // short) is flown again: the walk from where it landed is still blocked. Not while it is in the air, held, or
        // within FLIGHT_CUT_SHORT_YD of the point (the walk finishes it).
        if (h.Kind == "walk" && trip.FlyBlocked == 3 && !trip.FlyToSet && !held && !bot->IsFlying() && !bot->IsInFlight()
            && bot->movespline->Finalized() && trip.FlyBlockedFlights < ROUTED_FLY_BLOCKED_FLIGHTS
            && Distance3D(bot, x, y, z) > FLIGHT_CUT_SHORT_YD)
        {
            float lx = 0.0f, ly = 0.0f;
            // A leg that came down at its planned end (the open-sky point the covered hop point is walked from) did what
            // it was planned for: flown again it lands at the same place, so the hop walks on from there, and the watchdog
            // starts over from the landing (the island verdict that made the flight pending was the launch spot's).
            if (mgr.LandedAtFlightEnd(bot, x, y))
            {
                BotEvent("Travel", "executor", "fly_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                    .UInt("hop", trip.HopIndex + 1).Str("outcome", "landed_walk").Str("walk_blocked", trip.FlyBlockedWhy)
                    .UInt("flights", trip.FlyBlockedFlights).Real("d3", Distance3D(bot, x, y, z)).Real("dst_x", x).Real("dst_y", y)
                    .Real("dst_z", z).Bool("mounted", bot->IsMounted()).Emit();
                trip.FlyBlocked = 4;
                trip.FlyBlockedOffIsland = false;
                trip.WalkBest = 0.0f;
                trip.WalkBestMs = now;
            }
            else if (!mgr.LaunchedFlightTarget(bot, lx, ly))
            {
                BotEvent("Travel", "executor", "fly_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                    .UInt("hop", trip.HopIndex + 1).Str("outcome", "repend").Str("walk_blocked", trip.FlyBlockedWhy)
                    .UInt("flights", trip.FlyBlockedFlights).Real("d3", Distance3D(bot, x, y, z)).Real("dst_x", x).Real("dst_y", y)
                    .Real("dst_z", z).Bool("mounted", bot->IsMounted()).Emit();
                trip.FlyBlocked = 2;
                trip.FlyBlockedMs = now;
                trip.MountMs = 0;
            }
        }
        return false;
    }

    bool LiquidScan()
    {
        BotRouterHop const& h = *hp;
        // The hop is ridden the way a player mounts before a run: summon the mount (TryStartMount's rule: level,
        // outdoors, the area's flags, a ride that beats the walk) - a fly hop needs it for MoveToArriving's TryFlyTo.
        // An unmounted bot seen indoors is tried again the tick it is outdoors (a player mounts on the doorstep),
        // not ROUTED_MOUNT_RETRY_MS after its last try - by then the walk has carried it through whatever stands outside
        // the door. Every indoor tick sets the latch: a try at an open spot inside (a ruined tower's floor under the sky)
        // that is refused as not worth it clears it, and the next indoor tick sets it again.
        outdoors = bot->IsOutdoors();
        if (!outdoors && !bot->IsMounted())
            trip.MountIndoors = true;
        outdoorsNow = trip.MountIndoors && outdoors && !bot->IsMounted();
        // A walk hop whose walk cannot reach its point (FlyBlocked 2, below) is flown: the mount is summoned
        // whatever the ride-vs-walk price, then TryFlyTo is asked with the walk's verdict. A bot that cannot mount here, a
        // refused leg or a flight not launched within ROUTED_FLY_BLOCKED_PENDING_MS walks on (FlyBlocked 4) and the stall
        // handling below runs as before.
        // A walk whose path crosses harmful liquid (the bot's search crosses the shallow-liquid polys only when no
        // dry way reaches the point: Spelunker Lockeye 189052 on a strip a lava ring surrounds) is a blocked walk for a bot that
        // can fly here, the way a player flies over the lava: the flight is pending to the first dry point past the liquid,
        // or to the hop's point when the path ends in the liquid. A bot that cannot fly walks across (the path pays 25x for
        // the liquid polys, BotAI::UpdateLiquidHazard does not turn a crossing back).
        if (h.Kind == "walk" && trip.FlyBlocked <= 1 && !held && bot->IsAlive() && !bot->IsFlying() && !bot->IsInFlight()
            && trip.LiquidFlights < ROUTED_LIQUID_FLIGHTS
            && (!trip.LiquidScanned || (!trip.LiquidScannedNear && d2 <= ROUTED_LIQUID_NEAR_YD)))
        {
            trip.LiquidScanned = true;
            if (d2 <= ROUTED_LIQUID_NEAR_YD)
                trip.LiquidScannedNear = true;
            BotHazard::LiquidContact here;
            if (CanFlyByTravel(bot) && !trip.NoTravel && !host.WalksOnly() && !BotHazard::InHarmfulLiquid(bot, here))
            {
                BotHazard::LiquidCrossing const c = BotHazard::FindLiquidCrossing(bot, x, y, z, ROUTED_LIQUID_SCAN_YD);
                bool const pointWet = c.Crosses && !c.Exit && BotHazard::GetLiquidContact(bot, x, y, z).Contact;
                bool const fly = c.Crosses && !pointWet;
                if (c.Crosses)
                    BotEvent("Travel", "executor", "walk_blocked").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo)
                        .UInt("hop", trip.HopIndex + 1).Str("signal", "liquid_crossing").Real("d2", d2).Real("dst_x", x).Real("dst_y", y)
                        .Real("dst_z", z).UInt("liquid", c.Entry).Real("first_wet_yd", c.FirstWetYd).Real("wet_yd", c.WetYd)
                        .Real("scanned_yd", c.Scanned).UInt("path_type", c.PathType).Bool("exit", c.Exit).Real("exit_x", c.ExitX)
                        .Real("exit_y", c.ExitY).Real("exit_z", c.ExitZ).Real("exit_yd", c.ExitYd).Bool("point_wet", pointWet)
                        .Real("path_end_x", c.PathEndX).Real("path_end_y", c.PathEndY).Real("path_end_z", c.PathEndZ).Bool("fly", fly).Emit();
                if (fly)
                {
                    trip.FlyBlocked = 2;
                    trip.FlyBlockedMs = now;
                    trip.MountMs = 0;
                    ++trip.LiquidFlights;
                    trip.FlyBlockedOffIsland = false;
                    trip.FlyToSet = c.Exit;
                    trip.FlyToX = c.ExitX;
                    trip.FlyToY = c.ExitY;
                    trip.FlyToZ = c.ExitZ;
                    trip.FlyBlockedWhy = fmt::format("liquid_crossing: the walk crosses liquid {} for {:.0f} yd from {:.0f} yd on; flown to {}",
                        c.Entry, c.WetYd, c.FirstWetYd, c.Exit ? fmt::format("its far side ({:.1f}, {:.1f}, {:.1f})", c.ExitX, c.ExitY, c.ExitZ)
                            : std::string("the point"));
                }
            }
        }
        return false;
    }

    bool CrossingFlight()
    {
        BotRouterHop const& h = *hp;
        // A crossing flown to its far side (not the hop's point): the leg is followed until it lands (TryFlyTo's
        // Travel.flight.leg landed row), then the walk goes on from there and may be scanned again.
        if (h.Kind == "walk" && trip.FlyBlocked == 3 && trip.FlyToSet)
        {
            if (mgr.TryFlyTo(bot, trip.FlyToX, trip.FlyToY, trip.FlyToZ, trip.FlyBlockedWhy.c_str()))
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            trip.FlyToSet = false;
            trip.FlyBlocked = 0;
            trip.LiquidScannedNear = false;
            trip.WalkBest = d2;
            trip.WalkBestMs = now;
        }
        return false;
    }

    BotEvent flyBlockedEvent(char const* outcome)
    {
        BotEvent ev("Travel", "executor", "fly_blocked");
        ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
            .Str("outcome", outcome).Str("walk_blocked", trip.FlyBlockedWhy).Real("d2", d2)
            .Real("dst_x", x).Real("dst_y", y).Real("dst_z", z).Bool("mounted", bot->IsMounted()).Bool("in_combat", bot->IsInCombat());
        return ev;
    }

    // Back to the walk after a blocked-walk flight that was not flown; one that was pending from the stall, or for a
    // point the island test found off the bot's navmesh island (no walk reaches it), lets the watchdog fire on the next
    // tick (the exit object / island recovery), not a whole ROUTED_WALK_STALL_MS later. An island verdict holds only
    // while no flight of this hop has moved the bot: from where a flight came down the walk is judged afresh.
    void flyBlockedGiveUp(char const* outcome, std::string const& detail)
    {
        flyBlockedEvent(outcome).Str("detail", detail).Emit();
        mgr.EndLaunchWalk(bot);
        bool const atStall = trip.FlyBlockedWhy.rfind("stall", 0) == 0 || (trip.FlyBlockedOffIsland && !trip.FlyBlockedFlights);
        trip.FlyBlocked = 4;
        if (atStall)
            trip.WalkBestMs = now - ROUTED_WALK_STALL_MS - 1;
    }

    // The hop's one blocked-walk test: may this bot fly the hop (a walk hop, flight-capable here, the step not walked only),
    // and is the point off the bot's navmesh island - searched from the bot (the stall's own search when given, else
    // ISLAND_QUICK_NODES), and, when that is not decisive (out of nodes, an unloaded tile), from the point toward the
    // bot. Off the island, a point held aloft (PointHeldAloft), or a walk that stalled for ROUTED_WALK_STALL_MS after a
    // blocked/partial walk was seen on this hop (FlyBlocked 1 at the stall, \a stalled), makes the flight pending (FlyBlocked 2); anything else marks the hop
    // checked (1). Travel.executor.walk_blocked is its row. A `|walk` row bars the early signals only: its stall is
    // flown before the island recovery takes the bot away (a point the walk never reached, as any other stall).
    bool checkWalkBlocked(char const* signal, IslandSearch const* fromBot, bool stalled)
    {
        trip.FlyBlocked = 1;
        if (!CanFlyByTravel(bot) || trip.NoTravel || (host.WalksOnly() && !stalled) || !bot->IsAlive())
            return false;
        IslandSearch const fwd = fromBot ? *fromBot : SearchIsland(bot, x, y, z, false, false, ISLAND_QUICK_NODES);
        bool off = fwd.R.OffIsland();
        IslandSearch rev;
        bool revRan = false;
        if (!off && !fwd.R.Reached)
        {
            rev = SearchIsland(bot, x, y, z, false, /*fromPoint*/ true, ISLAND_QUICK_NODES);
            revRan = true;
            off = rev.R.OffIsland();
        }
        bool const aloft = !off && PointHeldAloft(bot, x, y, z);
        bool const fly = off || aloft || stalled;
        BotEvent ev("Travel", "executor", "walk_blocked");
        ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
            .Str("signal", signal).Real("d2", d2).Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
            .Str("island_from_bot", IslandVerdict(fwd.R)).Int("searched_from_bot", fwd.R.Searched).UInt("us_from_bot", fwd.Us)
            .Bool("aloft", aloft).Bool("fly", fly);
        if (revRan)
            ev.Str("island_from_point", IslandVerdict(rev.R)).Int("searched_from_point", rev.R.Searched).UInt("us_from_point", rev.Us);
        ev.Emit();
        if (!fly)
            return false;
        trip.FlyBlocked = 2;
        trip.FlyBlockedMs = now;
        trip.MountMs = 0;
        trip.FlyBlockedOffIsland = off;
        trip.FlyBlockedWhy = aloft
            ? fmt::format("{}: the point is held above the navmesh floor under it", signal)
            : off
            ? fmt::format("{}: the point is off the bot's navmesh island (searched from the {}: {} nodes)", signal,
                fwd.R.OffIsland() ? "bot" : "point", fwd.R.OffIsland() ? fwd.R.Searched : rev.R.Searched)
            : fmt::format("{}: the walk made no progress for {} s (island from the bot {}{}{})", signal, ROUTED_WALK_STALL_MS / IN_MILLISECONDS,
                IslandVerdict(fwd.R), revRan ? ", from the point " : "", revRan ? IslandVerdict(rev.R) : "");
        return true;
    }

    // A pending flight whose mount is refused goes on over the walk to an open launch place: the walk already pending - a
    // refusal on the way there is not its answer, one at the place is, unless the bot is not out of the door yet - or, for a bot
    // refused because it is \a indoors, one searched for now. A step that is walked only, and a crossing flown to its far side,
    // have no such walk (MoveTo does not take it).
    bool walksToLaunch(bool indoors)
    {
        if (trip.FlyToSet || host.WalksOnly())
            return false;
        switch (mgr.GetLaunchState(bot, x, y))
        {
            case BotTravelMgr::LaunchState::None:
                return indoors && mgr.StartLaunchWalk(bot, x, y, z, trip.FlyBlockedWhy.c_str());
            case BotTravelMgr::LaunchState::There:
                return indoors;
            default:
                return true;
        }
    }

    // A bot under a roof whose hop is long enough to fly, and whose point no plain navmesh path reaches from here, walks out to
    // the nearest open launch place at once: the walk toward the point ends at a wall or a drop inside. A launch place farther
    // than the point is not taken, nor any once a flight to the point has landed: the bot is walking in from there. The hop has
    // no blocked walk (that one asks walksToLaunch).
    void walksOutToFly()
    {
        BotRouterHop const& h = *hp;
        if ((h.Kind != "walk" && h.Kind != "fly") || trip.FlyBlocked > 1 || trip.NoTravel || host.WalksOnly() || !CanFlyByTravel(bot)
            || d2 < sBotConfig->Travel.Flight.MinDistance || mgr.GetLaunchState(bot, x, y) != BotTravelMgr::LaunchState::None
            || mgr.FlewToFlightEnd(bot, x, y))
            return;
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        if (path.GetPathType() != PATHFIND_NORMAL)
            mgr.StartLaunchWalk(bot, x, y, z, nullptr, d2);
    }

    bool TryMount()
    {
        BotRouterHop const& h = *hp;
        flyPending = h.Kind == "walk" && trip.FlyBlocked == 2;
        // A pending blocked-walk flight cleared MountMs: its mount is tried on the first tick, once.
        if (!held && !bot->IsMounted() && (outdoorsNow || now - trip.MountMs > ROUTED_MOUNT_RETRY_MS))
        {
            trip.MountMs = now;
            std::string summary;
            bool indoors = false;
            bool const mounted = mgr.TryStartMount(bot, d2, summary, &indoors, flyPending);
            trip.MountIndoors = indoors;
            if (mounted || !summary.empty())
                BotEvent("Travel", "executor", "mount").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                    .Str("kind", h.Kind).Bool("mounted", mounted).Real("d2", d2).Str("summary", summary)
                    .Str("retry", flyPending ? "walk_blocked" : (outdoorsNow ? "outdoors" : "timer")).Bool("indoors", indoors).Emit();
            if (flyPending && !mounted && !walksToLaunch(indoors))
                flyBlockedGiveUp("no_mount", summary.empty() ? std::string("no mount applies here (level, area or indoors)") : summary);
            else if (!flyPending && !mounted && indoors)
                walksOutToFly();
        }
        return false;
    }

    bool LaunchBlockedFlight()
    {
        BotRouterHop const& h = *hp;
        if (h.Kind == "walk" && trip.FlyBlocked == 2 && !held)
        {
            if (bot->IsMounted())
            {
                if (trip.FlyToSet ? mgr.TryFlyTo(bot, trip.FlyToX, trip.FlyToY, trip.FlyToZ, trip.FlyBlockedWhy.c_str())
                    : mgr.TryFlyTo(bot, x, y, z, trip.FlyBlockedWhy.c_str()))
                {
                    trip.FlyBlocked = 3;
                    ++trip.FlyBlockedFlights;
                    flyBlockedEvent("launched").Emit();
                    // The flight is progress: the watchdog starts over from here.
                    trip.WalkBest = d2;
                    trip.WalkBestMs = now;
                    trip.WalkAnchorX = bot->GetPositionX();
                    trip.WalkAnchorY = bot->GetPositionY();
                    trip.WalkTickMs = now;
                    host.RefreshStepBudget(now);
                    return Done(true);
                }
                // The leg is flown from an open place the bot walks to first: the flight stays pending over that walk.
                float lx = 0.0f, ly = 0.0f, lz = 0.0f;
                if (mgr.LaunchWalk(bot, trip.FlyToSet ? trip.FlyToX : x, trip.FlyToSet ? trip.FlyToY : y, lx, ly, lz))
                {
                    trip.FlyBlockedMs = now;
                    return false;
                }
                // TryFlyTo's own Travel.flight.leg row (result=refused, why) names the check that refused it.
                flyBlockedGiveUp("refused", "TryFlyTo did not launch (Travel.flight.leg result=refused names the check)");
            }
            else
            {
                // The pending time runs at the launch place, not over the walk to it, which has a time limit of its own.
                BotTravelMgr::LaunchState const launch = mgr.GetLaunchState(bot, trip.FlyToSet ? trip.FlyToX : x, trip.FlyToSet ? trip.FlyToY : y);
                if (launch == BotTravelMgr::LaunchState::Walking)
                    trip.FlyBlockedMs = now;
                else if (launch == BotTravelMgr::LaunchState::Expired)
                    flyBlockedGiveUp("pending_timeout", "not mounted: the launch place was not reached");
                else if (getMSTimeDiff(trip.FlyBlockedMs, now) > ROUTED_FLY_BLOCKED_PENDING_MS)
                    flyBlockedGiveUp("pending_timeout", "not mounted");
            }
        }
        return false;
    }

    bool IssueWalk()
    {
        BotRouterHop const& h = *hp;
        host.RefreshStepBudget(now);
        outcome = host.MoveTo(x, y, z, ROUTED_WALK_ARRIVE_YD, /*allowFly*/ h.Kind == "fly" || CanFlyByTravel(bot), "router", &steer,
            BotArriveMetric::Horizontal);
        return false;
    }

    bool ArrivedCheck()
    {
        BotRouterHop const& h = *hp;
        // The mover is the only arrival test - the hop is done when it reports Arrived, so the watchdog below never
        // judges an arrived bot (d2 is the mount distance and an event field; the watchdog's measure is ReadWalkProgress).
        if (outcome == BotMoveOutcome::Arrived)
        {
            BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", h.EdgeId).UInt("ms", now - trip.EvHopOpenMs).Emit();
            mgr.CloseHop(trip, host, "done", "arrived");
            if (!nextHop())
                return Done(false);
            return Done(true);
        }
        return false;
    }

    bool LogMove()
    {
        if (outcome == BotMoveOutcome::Walking && sBotEventLog->Enabled())
        {
            // What TC's PathGenerator (the MovePoint planner) builds from here to the point the bot was
            // sent to: the hop's Dst, or the steering leg toward it.
            PathGenerator path(bot);
            bool const found = path.CalculatePath(steer.X, steer.Y, steer.Z, false);
            Movement::PointsArray const& pts = path.GetPath();
            G3D::Vector3 const end = pts.empty() ? G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()) : pts.back();
            float len = 0.0f;
            for (size_t i = 1; i < pts.size(); ++i)
                len += (pts[i] - pts[i - 1]).length();
            BotEvent("Travel", "executor", "move").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                .Real("d2", d2).Bool("path_found", found).UInt("path_type", uint32(path.GetPathType())).UInt("points", pts.size())
                .Real("path_len", len).Real("end_x", end.x).Real("end_y", end.y).Real("end_z", end.z)
                .Real("end_to_dst", std::hypot(end.x - x, end.y - y)).Bool("leg", steer.Leg).Str("dst_shortcut", steer.DstShortcut)
                .Real("dst_z", z).Str("z_source", zSource).Real("steer_z", steer.Z).Emit();
        }
        return false;
    }

    bool EarlyBlocked()
    {
        BotRouterHop const& h = *hp;
        // The earliest sign the walk cannot finish - BotSteer accepted no leg (steer.blocked), or its navmesh
        // path straight to the point ends ROUTED_FLY_BLOCKED_GAP_YD short of it - runs the hop's one island test; the
        // flight it makes pending is launched from the next tick (mount first). No pathfind of its own: the signals are
        // BotSteer's, from the calls that planned.
        // Only under Bot.Travel.Flight.MinDistance: a longer hop is TryFlyTo's own (MoveTo asks it every tick).
        if (h.Kind == "walk" && trip.FlyBlocked == 0 && !held && outcome != BotMoveOutcome::Flying && !bot->IsFlying()
            && d2 < sBotConfig->Travel.Flight.MinDistance)
        {
            bool const partial = (steer.DirectType & PATHFIND_INCOMPLETE) && !(steer.DirectType & PATHFIND_NOT_USING_PATH)
                && steer.DirectGap > ROUTED_FLY_BLOCKED_GAP_YD;
            if (steer.Blocked || partial)
                checkWalkBlocked(steer.Blocked ? "steer_blocked" : "partial_path", nullptr, false);
        }
        return false;
    }

    template <typename Event>
    bool WalkStalled(WalkProgress const& prog, Event const& watchdogEvent)
    {
        BotRouterHop const& h = *hp;
        // Whether the hop's point lies on the bot's navmesh island (one search, on the stall only).
        // The point's side first, on the quick budget: a ledge or a cliff top is a small island that search
        // finishes, where the bot's side runs the whole ISLAND_TEST_NODES pool out on the map thread.
        IslandSearch island = SearchIsland(bot, x, y, z, false, /*fromPoint*/ true, ISLAND_QUICK_NODES);
        if (!island.R.OffIsland())
            island = SearchIsland(bot, x, y, z, true);
        bool const canRecover = host.CanIslandRecover();
        watchdogEvent("fired")
            .Str("island", IslandVerdict(island.R)).Int("island_searched", island.R.Searched).UInt("island_us", island.Us)
            .Int("island_searched_before", island.SearchedBefore).UInt("island_first_us", island.FirstUs)
            .UInt("island_edges_before", island.EdgesBefore).Bool("island_reload", island.Reload).UInt("island_reload_grids", island.Grids)
            .Str("island_reload_skip", island.ReloadSkip).UInt("island_edges_after", island.R.UnloadedEdges)
            .UInt("island_missing_tile_edges", island.MissingTileEdges).Bool("island_can_recover", canRecover).Emit();
        // The stuck recovery's order: a flight to the hop's point first, the exit object and the island recovery
        // (the Hearthstone, the graveyard / homebind teleport) last. A flight-capable bot whose blocked-walk flight is
        // pending or in the air waits for it; one whose flight came down short flies again (up to
        // ROUTED_FLY_BLOCKED_FLIGHTS); one not yet flown on this hop makes the flight pending (the stall is the
        // blocked walk's signal). Only a refused or failed flight (FlyBlocked 4), or a bot that cannot fly here, goes on.
        if (h.Kind == "walk" && CanFlyByTravel(bot) && !trip.NoTravel && bot->IsAlive())
        {
            bool flying = false;
            char const* why = "";
            if (trip.FlyBlocked == 2 || OnFlightLeg(bot))
            {
                flying = true;
                why = "flight_pending";
            }
            else if (trip.FlyBlocked == 3 && trip.FlyBlockedFlights < ROUTED_FLY_BLOCKED_FLIGHTS)
            {
                trip.FlyBlocked = 2;
                trip.FlyBlockedMs = now;
                trip.MountMs = 0;
                flying = true;
                why = "flight_again";
            }
            else if (trip.FlyBlocked <= 1 && checkWalkBlocked("stall", &island, /*stalled*/ true))
            {
                flying = true;
                why = "flight_first";
            }
            if (flying)
            {
                watchdogEvent("recovery").Str("order", why).UInt("fly_blocked", trip.FlyBlocked)
                    .UInt("flights", trip.FlyBlockedFlights).Emit();
                trip.WalkBest = d2;
                trip.WalkBestMs = now;
                return Done(true);
            }
        }
        mgr.CloseHop(trip, host, "failed", "no_progress");
        std::string const stall = Trinity::StringFormat("from {} to {}: walk hop {}/{} '{}' to ({:.0f}, {:.0f}, {:.0f}) made no progress for {} s ({:.0f} yd left, {})",
            where(), target(), trip.HopIndex + 1, k, h.Title, x, y, z, ROUTED_WALK_STALL_MS / IN_MILLISECONDS, prog.Value, prog.Kind);
        // A walk out of an enclosed place the travel data does not know (the Vault of Memory under
        // Dornogal reads as Dornogal to the router): the teleport object a player takes out, once per step.
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (host.FindExitObject(trip.Dest, exit, landing))
        {
            BotEvent("Travel", "executor", "hop_action")
                .Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                    .UInt("edge_id", h.EdgeId).Str("title", h.Title).Str("summary", "exit_object").Str("stall", stall)
                    .Str("object", exit->GetName()).UInt("object_entry", exit->GetEntry())
                    .Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY()).Real("object_z", exit->GetPositionZ())
                    .UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                    .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            mgr.CloseTrip(bot, trip, host, "exit_object", stall);
            mgr.ClearTrip(trip, host);
            host.TakeExitObject(exit);
            return Done(true);
        }
        // The hop's point is off the bot's navmesh island (the hilltop over Shadowthread Cave): no walk
        // gets there, so the bot leaves the island the way a player does - the Hearthstone when it is ready, the
        // homebind is off the island and no farther from the destination than the bot, else the graveyard / homebind
        // teleport. An unknown answer stops as before.
        // Once per step (as the exit object): a second off-island stall on the same step stops hop_failed.
        if (island.R.OffIsland() && canRecover)
        {
            host.TookIslandRecovery();
            BotTravelTrip::IslandRecovery& ir = trip.Island;
            ir = BotTravelTrip::IslandRecovery();
            ir.StartMs = now;
            ir.Searched = island.R.Searched;
            ir.Reached = island.R.Reached;
            ir.OutOfNodes = island.R.OutOfNodes;
            ir.Us = island.Us;
            ir.From.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetOrientation());
            ir.HopDst.WorldRelocate(bot->GetMapId(), x, y, z, 0.0f);
            ir.Stall = stall;
            char const* skip = "";
            Item* stone = bot->GetItemByEntry(BotIds::HEARTHSTONE_ITEM);
            SpellInfo const* hearth = sSpellMgr->GetSpellInfo(BotIds::HEARTHSTONE_SPELL, DIFFICULTY_NONE);
            if (!stone || !hearth)
                skip = "no_item";
            else if (!bot->GetSpellHistory()->IsReady(hearth, stone->GetEntry()))
                skip = "cooldown";
            // The Hearthstone is not used when the homebind is farther from the trip's destination than the bot is.
            else if (trip.Dest.GetMapId() == bot->GetMapId() && (bot->m_homebind.GetMapId() != bot->GetMapId()
                || bot->m_homebind.GetExactDist2d(trip.Dest) > bot->GetExactDist2d(trip.Dest)))
                skip = "home_farther";
            else if (bot->m_homebind.GetMapId() == bot->GetMapId())
            {
                IslandSearch const home = SearchIsland(bot, bot->m_homebind.GetPositionX(), bot->m_homebind.GetPositionY(),
                    bot->m_homebind.GetPositionZ(), false);
                ir.HomeUs = home.Us;
                if (home.R.Reached)
                    skip = "home_on_island";
            }
            if (!*skip)
            {
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    Dismount(bot);
                // Stand still for the 10 s cast: the hearthstone is cancelled by movement (the trip issues no walk
                // while phase 1 holds, and the step controller waits a cast out).
                bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
                bot->StopMoving();
                SpellCastResult const r = bot->CastSpell(bot, BotIds::HEARTHSTONE_SPELL, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(stone));
                ir.CastResult = uint32(r);
                if (r == SPELL_CAST_OK)
                {
                    ir.Method = "hearth";
                    ir.To = bot->m_homebind;
                    ir.Phase = 1;
                    host.ForgetMoveTarget();
                    host.RefreshStepBudget(now);
                    return Done(true);
                }
                skip = "cast_failed";
            }
            host.ForgetMoveTarget();
            return Done(islandTeleport(skip));
        }
        return Done(abandon("hop_failed", stall));
    }

    bool Watchdog()
    {
        // Progress watchdog: a walk the movement cannot make (no path, a z under the floor) is a stuck hop, reported.
        // Its measures are ReadWalkProgress's (`progress` the one in use, `best` its best, `best_d3`/`best_path` both):
        // the 3D distance always, the navmesh path left while the bot is off the hop point's floor - a bot climbing a
        // stair or a ramp under its point makes progress in the path left only. Each keeps its own best
        // (NoteWalkProgress), so the bot stepping onto or off the point's floor neither counts as progress nor resets one.
        // It judges only the time this executor drove the bot. Combat or a cast holds it; when the hold ends,
        // or after a gap in which another layer drove the bot (a retreat, a rest, the step's objective), it restarts
        // from where the bot is then - never from a best distance the bot had before something else moved it.
        WalkProgress const prog = ReadWalkProgress(bot, x, y, z, now, trip.WalkGauge);
        auto watchdogEvent = [&](char const* change)
        {
            BotEvent ev("Travel", "executor", "watchdog");
            ev.Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                .Str("change", change).Real("d2", d2).Real("best", WalkBestInUse(trip.WalkGauge, prog)).UInt("best_age_ms", now - trip.WalkBestMs)
                .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Real("path_left", prog.PathLeft).Str("measure", prog.Kind)
                .Real("progress", prog.Value).Real("best_d3", trip.WalkGauge.BestD3).Real("best_path", trip.WalkGauge.BestPath);
            return ev;
        };
        uint32 const gap = trip.WalkTickMs ? now - trip.WalkTickMs : 0;
        bool const rebase = !held && (trip.WalkHeld || gap > ROUTED_WALK_GAP_MS);
        if (rebase)
            watchdogEvent("rebase").Str("why", trip.WalkHeld ? "hold_ended" : "gap").UInt("gap_ms", gap).Emit();
        trip.WalkTickMs = now;
        trip.WalkHeld = held;
        // A leg that leads away from the hop's point on purpose (BotSteer::Issue::AwayLeg): a nav link's legs to
        // its mouth (the Trade District street's way round to the Stormwind flight master's stair foot, then the climb:
        // 45 s and more without nearing Dungar Longdrink 352), or the polygon-capped prefix of a way that winds away first
        // (out of Jangolode Mine to Jimb "Candles" McHannigan 42498). While such a leg runs, progress is the bot moving
        // ROUTED_WALK_PROGRESS_YD from where it last progressed (a bot standing in place still stalls); an away leg issued,
        // or the first plain leg after one, restarts the watchdog from where the bot is. Both hold for
        // ROUTED_NAV_LINK_WINDOW_MS from the hop's first away leg, so a bot that keeps planning such legs or circles is
        // still stopped.
        bool navLinkRebase = false;
        if (steer.Issued && (steer.AwayLeg || trip.WalkNavLink))
        {
            if (!trip.WalkNavLinkSinceMs)
                trip.WalkNavLinkSinceMs = now;
            bool const inWindow = getMSTimeDiff(trip.WalkNavLinkSinceMs, now) <= ROUTED_NAV_LINK_WINDOW_MS;
            navLinkRebase = inWindow;
            trip.WalkNavLink = steer.AwayLeg && inWindow;
        }
        if (navLinkRebase)
            watchdogEvent("rebase").Str("why", !steer.AwayLeg ? "nav_link_done" : steer.NavLink ? "nav_link_leg" : "away_leg")
                .UInt("gap_ms", gap).Emit();
        // The away leg's progress is 3D: the climb up the link's stair counts.
        float const moved = bot->GetExactDist(trip.WalkAnchorX, trip.WalkAnchorY, trip.WalkAnchorZ);
        bool const restart = !trip.WalkBest || held || rebase || navLinkRebase || (trip.WalkNavLink && moved > ROUTED_WALK_PROGRESS_YD);
        if (restart || (!trip.WalkNavLink && NoteWalkProgress(trip.WalkGauge, prog)))
        {
            if (restart)
                RestartWalkBest(trip.WalkGauge, prog);
            trip.WalkBest = trip.WalkGauge.BestD3;
            trip.WalkBestMs = now;
            trip.WalkAnchorX = bot->GetPositionX();
            trip.WalkAnchorY = bot->GetPositionY();
            trip.WalkAnchorZ = bot->GetPositionZ();
        }
        else if (now - trip.WalkBestMs > ROUTED_WALK_STALL_MS)
        {
            return WalkStalled(prog, watchdogEvent);
        }
        // The watchdog's own state, written when it changes: held by combat/a cast, progressing, or 5 s without progress.
        uint8 const watch = held ? 2 : (now - trip.WalkBestMs > 5000 ? 3 : 1);
        if (watch != trip.EvWatch)
        {
            static char const* const WATCH[] = { "", "progress", "held", "no_progress_5s" };
            watchdogEvent(WATCH[watch]).Emit();
            trip.EvWatch = watch;
        }
        return Done(true);
    }

    bool WalkHop()
    {
        BotRouterHop const& h = *hp;
        if (!(h.Kind == "walk" || h.Kind == "fly"))
            return false;
        using Stage = bool (RoutedTripRun::*)();
        static constexpr Stage stages[] = {
            &RoutedTripRun::WalkMapCheck, &RoutedTripRun::WalkTarget, &RoutedTripRun::WalkHopOpen, &RoutedTripRun::FlyBlockedRepend,
            &RoutedTripRun::LiquidScan, &RoutedTripRun::CrossingFlight, &RoutedTripRun::TryMount, &RoutedTripRun::LaunchBlockedFlight,
            &RoutedTripRun::IssueWalk, &RoutedTripRun::ArrivedCheck, &RoutedTripRun::LogMove, &RoutedTripRun::EarlyBlocked,
            &RoutedTripRun::Watchdog,
        };
        for (Stage const stage : stages)
            if ((this->*stage)())
                return true;
        return true;
    }

    bool EdgeResolve()
    {
        BotRouterHop const& h = *hp;
        // Edge hop: the 748 executor on the router's view of the edge.
        if (!trip.EdgeResolved)
        {
            if (!sBotRouter->GetHop(h.EdgeId, h.Reverse, trip.EdgeHop))
            {
                PlanHop missing;
                missing.EdgeId = h.EdgeId;
                missing.Title = h.Title;
                missing.ContentKey = h.ContentKey;
                missing.Kind = 0;
                return Done(hopFailed(missing, HopFailReason::BotState, "edge " + std::to_string(h.EdgeId) + " is not in the travel edge list"));
            }
            trip.EdgeResolved = true;
            if (trip.EvHopOpen != trip.HopIndex)
            {
                trip.EvHopOpen = trip.HopIndex;
                trip.EvHopOpenMs = now;
                OpenHopSpan(trip, host, h);
                BotEvent("Travel", "executor", "hop_open").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1)
                    .UInt("hops", uint32(trip.Hops.size())).Str("kind", h.Kind).UInt("edge_id", h.EdgeId).Str("title", h.Title)
                    .Real("cost_s", h.CostS).UInt("edge_kind", trip.EdgeHop.Kind).Emit();
            }
            trip.ActionMap = bot->GetMapId();
            trip.ActionDone = false;
            trip.ActionMs = 0;
            trip.PendingMs = 0;
        }
        hop = trip.EdgeHop;
        return false;
    }

    bool EdgeHopDone()
    {
        BotRouterHop const& h = *hp;
        // Done: the map changed, a flight landed (the landing node need not be the edge's dst coordinate; the core clears
        // the path a tick before the flight state, so both must be gone), or the action ran and the bot stands at Dst.
        bool const taxiLanded = hop.Kind == 11 && trip.ActionDone && bot->m_taxi.empty() && !bot->IsInFlight() && !bot->IsBeingTeleported();
        // A same-map teleport lands where its spell puts the bot, which can be tens of yards off the compiled dst: the bot
        // stands still while the action settles, so a jump of more than 30 yd from where it acted is the landing.
        // Every arm measures the bot against its point one way: the 3D distance (Distance3D), or 2D where the edge's
        // dst_z is NULL. A teleport straight up or down a tower is a jump; a bot under or over the Dst is not at it.
        constexpr float HOP_JUMP_YD = 30.0f;
        constexpr float HOP_AT_DST_YD = 25.0f;
        float const dstGap = hop.HasDstZ ? Distance3D(bot, hop.Dst.GetPositionX(), hop.Dst.GetPositionY(), hop.Dst.GetPositionZ())
            : bot->GetExactDist2d(hop.Dst);
        bool const jumped = trip.ActionDone && hop.Kind != 11 && !bot->IsBeingTeleported() && !bot->HasUnitState(UNIT_STATE_CASTING)
            && trip.ActionPos.GetMapId() == bot->GetMapId()
            && Distance3D(bot, trip.ActionPos.GetPositionX(), trip.ActionPos.GetPositionY(), trip.ActionPos.GetPositionZ()) > HOP_JUMP_YD;
        // An areatrigger hop is ported by the client stand-in (BotMgr::ReportAreaTriggers) the moment the walk crosses the
        // trigger's edge, which can land before this executor ever saw the bot inside: standing at a far Dst is the landing.
        bool const areaTriggerHop = hop.Kind == 3 || (hop.Kind == 10 && (hop.RefType == 4 || hop.RefType == BotRouter::AT_SPAWN_REF_TYPE)) || ((hop.Kind == 12 || hop.Kind == 13) && hop.WalkPortal);
        bool const portedOnTheWalk = areaTriggerHop && !trip.ActionDone && !bot->IsBeingTeleported() && hop.HasSrc
            && hop.Dst.GetMapId() == bot->GetMapId() && hop.Src.GetMapId() == hop.Dst.GetMapId() && hop.Src.GetExactDist2d(hop.Dst) > 50.0f
            && dstGap <= HOP_AT_DST_YD;
        // While a taxi runs no arm fires: the final approach passes within 25 yd of Dst and a cross-map path changes the
        // map before it lands, so only taxiLanded may close a flight hop.
        bool const taxiRiding = hop.Kind == 11 && (bot->IsInFlight() || !bot->m_taxi.empty());
        if (!taxiRiding && ((bot->GetMapId() != trip.ActionMap && !bot->IsBeingTeleported()) || taxiLanded || jumped || portedOnTheWalk
            || (trip.ActionDone && !bot->IsBeingTeleported() && !bot->HasUnitState(UNIT_STATE_CASTING)
                && hop.Dst.GetMapId() == bot->GetMapId() && dstGap <= HOP_AT_DST_YD)))
        {
            BotEvent("Travel", "executor", "hop_done").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
                .Str("kind", h.Kind).UInt("edge_id", hop.EdgeId).UInt("edge_kind", hop.Kind).UInt("ms", now - trip.EvHopOpenMs)
                .Str("how", taxiLanded ? "landed" : (jumped || portedOnTheWalk ? "jumped" : (bot->GetMapId() != trip.ActionMap ? "map_changed" : "at_dst"))).Emit();
            mgr.CloseHop(trip, host, "done", taxiLanded ? "landed" : (jumped || portedOnTheWalk ? "jumped" : (bot->GetMapId() != trip.ActionMap ? "map_changed" : "at_dst")));
            if (!nextHop())
                return Done(false);
            return Done(true);
        }
        return false;
    }

    bool EdgeActionPending()
    {
        if (trip.ActionDone)
        {
            // Effect 15 portals teleport MiscValue ms after the cast ends, so the grace runs from the last pending tick.
            // No trip tick runs while the bot casts: a gap between two ticks is that cast, not idle time.
            constexpr uint32 ACTION_TICK_GAP_MS = 1000;
            bool const heldBetweenTicks = getMSTimeDiff(trip.ActionTickMs, now) > ACTION_TICK_GAP_MS;
            trip.ActionTickMs = now;
            if (heldBetweenTicks || bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING) || !bot->m_taxi.empty() || bot->IsInFlight())
                trip.PendingMs = now;
            if (now - trip.PendingMs < 8000)
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            return Done(hopFailed(hop, HopFailReason::DidNotMove, "the action ran and did not move the bot (still on " + where() + ")"));
        }
        return false;
    }

    bool ExecuteEdgeHop()
    {
        WorldLocation walkTo;
        float walkArriveYd = 0.0f;
        std::string summary;
        HopFailReason reason = HopFailReason::None;
        HopOutcome const outcome = mgr.ExecutePlanHop(bot, hop, walkTo, walkArriveYd, summary, reason);
        if (outcome == HopOutcome::Failed)
        {
            // Combat is the rotation's business, not the hop's: no failure is counted and the hop is tried again.
            if (reason == HopFailReason::Combat)
            {
                host.RefreshStepBudget(now);
                return Done(true);
            }
            return Done(hopFailed(hop, reason, summary));
        }

        if (outcome == HopOutcome::Wait)
        {
            host.RefreshStepBudget(now);
            return Done(true);
        }

        if (outcome == HopOutcome::Walk)
        {
            host.RefreshStepBudget(now);
            // The walk stops at the radius ExecutePlanHop tested (walkArriveYd, a horizontal distance): the bot is never left in a
            // band where ExecutePlanHop still says walk and the mover says arrived, or the reverse.
            host.MoveTo(walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), walkArriveYd, /*allowFly*/ false,
                "quest", nullptr, BotArriveMetric::Horizontal);
            return Done(true);
        }

        trip.ActionDone = true;
        trip.ActionMs = now;
        trip.PendingMs = now;
        trip.ActionTickMs = now;
        trip.ActionPos.WorldRelocate(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0.0f);
        host.ForgetMoveTarget();
        host.RefreshStepBudget(now);
        BotEvent("Travel", "executor", "hop_action").Bot(bot).Span(host.AttemptId(), trip.EvTripId).UInt("trip_no", tripNo).UInt("hop", trip.HopIndex + 1).UInt("hops", k)
            .UInt("edge_id", hop.EdgeId).UInt("edge_kind", hop.Kind).Str("title", hop.Title).Str("summary", summary).Emit();
        return Done(true);
    }

    bool Run()
    {
        using Stage = bool (RoutedTripRun::*)();
        static constexpr Stage stages[] = {
            &RoutedTripRun::IslandRecovery,
            &RoutedTripRun::TripEnded,
            &RoutedTripRun::TeleportSince,
            &RoutedTripRun::SettleWait,
            &RoutedTripRun::SelectHop,
            &RoutedTripRun::WalkHop,
            &RoutedTripRun::EdgeResolve,
            &RoutedTripRun::EdgeHopDone,
            &RoutedTripRun::EdgeActionPending,
            &RoutedTripRun::ExecuteEdgeHop,
        };
        for (Stage const stage : stages)
            if ((this->*stage)())
                return result;
        return result;
    }
};

bool BotTravelMgr::UpdateRoutedTrip(Player* bot, BotTravelTrip& trip, BotTravelHost& host)
{
    RoutedTripRun run(*this, bot, trip, host);
    return run.Run();
}
