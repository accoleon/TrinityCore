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

#include "BotTravelMgr.h"
#include "BotGuideMgr.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotQuestMgr.h"
#include "BotTravelMgrInternal.h"
#include "BotVendorMgr.h"
#include "CollectionMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "PhaseShift.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TaxiPathGraph.h"
#include "Timer.h"
#include "Transport.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <string>

using namespace BotTravelDetail;

namespace
{
    /// Ground-mount speed as a multiple of the bot's own run speed: +60 %
    /// (Apprentice Riding). This is the same figure LibRover prices: its run is
    /// 7 yd/s and its ground mount 11.2 yd/s = 7 x 1.6.
    constexpr float MOUNT_SPEED_MULTIPLIER = 1.6f;

    /// Time (in seconds) to summon the mount before it can move: the mount cast time, which
    /// nothing reduces (mod-playerbots' `COST_MOUNTUP = 2`).
    constexpr float MOUNT_UP_SECONDS = 1.5f;

    /// How often a bot's riding/mount state is checked (the mount lookup scans the
    /// mount store for one it can actually summon, so it is not a per-tick cost).
    constexpr uint32 MOUNT_CHECK_INTERVAL_MS = 10000;
    /// Every bot uses one account-wide flying mount, the smallest (graphically) one, the red flying
    /// cloud. Mount 509, MountType 437.
    constexpr uint32 BOT_MOUNT_SPELL = 130092;
    constexpr uint32 BOT_MOUNT_TYPE = 437;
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
