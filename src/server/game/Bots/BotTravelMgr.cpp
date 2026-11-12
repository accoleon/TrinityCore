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

#include "BotQuestMgr.h"
#include "BotTravelMgr.h"
#include "BotEventLog.h"
#include "BotRouter.h"
#include "BotGuideCondition.h"
#include "AreaTriggerPackets.h"
#include "CollectionMgr.h"
#include "ConditionMgr.h"
#include "CreatureAI.h"
#include "Config.h"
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
#include "ObjectMgr.h"
#include "PathGenerator.h"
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
#include <cmath>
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
    /// nothing reduces (user 2026-10-13; it was mod-playerbots' `COST_MOUNTUP = 2`).
    constexpr float MOUNT_UP_SECONDS = 1.5f;

    /// Level from which a mount is reachable (Apprentice Riding).
    constexpr uint8 MOUNT_MIN_LEVEL = 10;

    /// Apprentice Riding: the riding skill value a level-10 character's client
    /// grants, and the value the core compares a mount capability's
    /// `ReqRidingSkill` against (`Unit::GetMountCapability`). Journeyman (level 20)
    /// is the second tier.
    constexpr uint16 MOUNT_RIDING_SKILL = 75;
    constexpr uint16 MOUNT_JOURNEYMAN_RIDING_SKILL = 150;

    /// How often a bot's riding/mount state is checked (the mount lookup scans the
    /// mount store for one it can actually summon, so it is not a per-tick cost).
    constexpr uint32 MOUNT_CHECK_INTERVAL_MS = 10000;
    constexpr uint32 SKYRIDING_BASICS_SPELL = 376777;
    /// Item 474 (user 2026-10-13): "grant the bot account a one-time flying mount (that awards it
    /// to the warband) and the bots always use that" / "Pick the smallest (graphically) mount ...
    /// (red flying cloud)". Mount 509, MountType 437.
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
    /// Item 748: within this of a hop's source the grid around the bot holds the hop's object if it exists at all,
    /// so its absence is the verdict (no walk to the edge's coordinate, whose z can be NULL).
    constexpr float HOP_NEAR_SOURCE_YD = 50.0f;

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

void BotTravelMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // BotRouter plans every trip; this manager runs its hops (ExecutePlanHop) and the bot's mount and flight.
    TC_LOG_INFO("bots", "BotTravelMgr: hop executor ready; mount x{} from level {} (+{} s mount-up), flight {}",
        MOUNT_SPEED_MULTIPLIER, MOUNT_MIN_LEVEL, MOUNT_UP_SECONDS,
        sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true) ? "enabled" : "disabled");
}

bool BotTravelMgr::TravelEnabled() const
{
    return sConfigMgr->GetBoolDefault("Bot.Travel.Enabled", true);
}

bool BotTravelMgr::BoardTaxi(Player* bot, uint32 sourceNode, uint32 destNode, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    // Item 837: one Travel.flight.leg how=taxi row per boarding attempt that reaches a verdict.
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
    // quest-accept packets and the granted off-hand flags (patch 0054). The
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

bool BotTravelMgr::GetLivePortalPosition(Player* bot, uint32 entry, WorldLocation& pos) const
{
    if (!bot || !bot->GetMap())
        return false;

    std::list<GameObject*> gameObjects;
    bot->GetGameObjectListWithEntryInGrid(gameObjects, entry, PORTAL_SEARCH_RANGE_YD);

    GameObject* nearest = nullptr;
    float best = 0.0f;
    for (GameObject* go : gameObjects)
    {
        if (!go || !go->isSpawned())
            continue;

        float const distance = go->GetDistance(bot);
        if (!nearest || distance < best)
        {
            nearest = go;
            best = distance;
        }
    }

    if (!nearest)
        return false;

    pos = WorldLocation(bot->GetMapId(), nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
    return true;
}

bool BotTravelMgr::UsePortal(Player* bot, uint32 entry, std::string& summary, HopFailReason& reason)
{
    summary.clear();
    reason = HopFailReason::BotState;

    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    // The live spawn of the portal entry, nearest the bot. The grid search is
    // phase-filtered by the core, so a portal the bot cannot see is not found.
    std::list<GameObject*> gameObjects;
    bot->GetGameObjectListWithEntryInGrid(gameObjects, entry, PORTAL_SEARCH_RANGE_YD);

    GameObject* portal = nullptr;
    float nearest = 0.0f;
    for (GameObject* go : gameObjects)
    {
        if (!go || !go->isSpawned())
            continue;

        float const distance = go->GetDistance(bot);
        if (!portal || distance < nearest)
        {
            portal = go;
            nearest = distance;
        }
    }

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
    // SPELL_FAILED_NOT_MOUNTED gate patch 0059 removed from the rotation).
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
    // (Data10; the Rut'theran "Portal to Stormwind" 293886 is one). Item 748: reading Data0 for a goober named
    // spell 0 and made the fallback cast below meaningless.
    GameObjectTemplate const* goInfo = portal->GetGOInfo();
    uint32 const spellId = portal->GetGoType() == GAMEOBJECT_TYPE_GOOBER ? goInfo->goober.spell
        : portal->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER ? goInfo->spellCaster.spell : 0;
    portal->Use(bot);
    BotReportGameObjectUse(bot, portal);

    bool pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING);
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
        pending = bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)
            || result == SPELL_FAILED_SPELL_IN_PROGRESS;
    }

    if (!pending)
    {
        // Name the state the core refused for: `SPELL_FAILED_PREVENTED_BY_MECHANIC`
        // is the *masked* result of a silence/pacify/fear/confuse on the caster, and
        // a number in a log line is not a reason.
        TC_LOG_DEBUG("bots", "Bot '{}' portal cast refused (result {}): silenced {}, pacified {}, fleeing {}, confused {}, stunned {}, rooted {}",
            bot->GetName(), uint32(result),
            bot->IsSilenced(SPELL_SCHOOL_MASK_ALL), bot->HasUnitFlag(UNIT_FLAG_PACIFIED),
            bot->HasUnitFlag(UNIT_FLAG_FLEEING), bot->HasUnitFlag(UNIT_FLAG_CONFUSED),
            bot->HasUnitState(UNIT_STATE_STUNNED), bot->HasUnitState(UNIT_STATE_ROOT));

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

    NoteArrival(bot);                                  // item 472: log the landing of an air leg

    // Called from the AI tick (and from the travel hook): the skill/spell work is
    // cheap but not free, and the mount lookup costs a capability scan, so once
    // per bot per interval is enough.
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        uint32& nextCheck = _nextMountCheckMs[bot->GetGUID()];
        if (nextCheck && now < nextCheck)
            return;

        nextCheck = now + MOUNT_CHECK_INTERVAL_MS;
    }

    // Riding is a *fallback*: the client's own data already gives a level-10
    // character the riding skill and the mount spells it rewards (verified live -
    // a fresh level-12 bot had SKILL_RIDING 150 and knew the ground mount spell
    // 458 without any bot-side grant), so this only fills the gap for a character
    // the data did not. The value is the tier the client teaches at this level
    // (Apprentice from 10, Journeyman from 20), because the *skill value* is what
    // `Unit::GetMountCapability` compares a capability's `ReqRidingSkill` against.
    uint16 const targetRiding = bot->GetLevel() >= 20 ? MOUNT_JOURNEYMAN_RIDING_SKILL : MOUNT_RIDING_SKILL;
    uint16 const riding = bot->GetSkillValue(SKILL_RIDING);
    if (riding < targetRiding)
    {
        bot->SetSkill(SKILL_RIDING, targetRiding > MOUNT_RIDING_SKILL ? 2 : 1, targetRiding, targetRiding);
        TC_LOG_INFO("bots", "Bot '{}' granted riding (SKILL_RIDING {} -> {})",
            bot->GetName(), riding, bot->GetSkillValue(SKILL_RIDING));
    }

    // Item 472: Skyriding Basics is taught by the 12.x client at level 10 (SpellLevels
    // BaseLevel 10). Its mount capabilities need it *known* (ReqSpellKnownID) and the
    // PlayerCondition 96927 is satisfied by the absence of the Steady-flight style aura
    // 404468 (AuraSpellLogic 65536 inverts the single result), so no aura is applied.
    if (sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true) && !bot->HasSpell(SKYRIDING_BASICS_SPELL))
    {
        bot->LearnSpell(SKYRIDING_BASICS_SPELL, false);
        TC_LOG_INFO("bots", "Bot '{}' learned skyriding (spell {}, known now {}, spellinfo {})", bot->GetName(),
            SKYRIDING_BASICS_SPELL, bot->HasSpell(SKYRIDING_BASICS_SPELL), sSpellMgr->GetSpellInfo(SKYRIDING_BASICS_SPELL, DIFFICULTY_NONE) != nullptr);
    }

    // Item 474 (user 2026-10-13): "grant the bot account a one-time flying mount (that awards it
    // to the warband) and the bots always use that" - the smallest mount, Red Flying Cloud.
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
                    TC_LOG_INFO("bots", "Bot '{}' granted warband mount {} (Red Flying Cloud)", bot->GetName(), BOT_MOUNT_SPELL);
            }
    if (!bot->HasSpell(BOT_MOUNT_SPELL))
        bot->LearnSpell(BOT_MOUNT_SPELL, false);

    // A journal-mount aura restored at login (an old ground mount) is replaced: the bots always use
    // the cloud. Only collection mounts (Mount.db2) are dismounted (user 2026-10-13: "Only collection
    // mounts"); a quest or other non-journal mount aura is not in Mount.db2 and is left alone.
    if (bot->IsMounted() && !bot->IsInFlight() && !bot->GetVehicle())
    {
        uint32 foreign = 0;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (eff->GetId() != BOT_MOUNT_SPELL && sDB2Manager.GetMount(eff->GetId()) != nullptr)
                foreign = eff->GetId();
        if (foreign)
        {
            bot->RemoveAurasDueToSpell(foreign);
            TC_LOG_INFO("bots", "Bot '{}' dismounted from spell {} (the bots use warband mount {})", bot->GetName(), foreign, BOT_MOUNT_SPELL);
        }
    }

    // The mount is always the cloud; 0 where its type has no capability here (indoors), which
    // is the MissingMount meaning, re-evaluated on every check.
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        _mountSpellByBot[bot->GetGUID()] = bot->GetMountCapability(BOT_MOUNT_TYPE) ? BOT_MOUNT_SPELL : 0;
    }
}

void BotTravelMgr::NoteArrival(Player* bot)
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    auto itr = _flightByBot.find(bot->GetGUID());
    if (itr == _flightByBot.end() || itr->second.Done || itr->second.Refused || itr->second.X == 0.0f)
        return;
    if (getMSTime() - itr->second.AtMs < 2000 || !bot->movespline->Finalized())
        return;
    itr->second.Done = true;
    EmitLanded(bot, itr->second.X, itr->second.Y, itr->second.Z);
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
}

void BotTravelMgr::EmitLanded(Player* bot, float x, float y, float z)
{
    BotEvent("Travel", "flight", "leg").Bot(bot).Str("how", "fly").Str("result", "landed")
        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("from_target_yd", bot->GetDistance(x, y, z))
        .Real("ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
        .Emit();
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanFlightLine(Player const* bot, float x, float y, float z) const
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    Map* map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const sx = bot->GetPositionX(), sy = bot->GetPositionY(), sz = bot->GetPositionZ();
    constexpr float CLEARANCE = 40.0f;
    float const dist2d = bot->GetExactDist2d(x, y);
    float const stepLen = 25.0f;
    uint32 const samples = std::max<uint32>(2, uint32(dist2d / stepLen));
    float maxGround = std::max(sz, z);
    for (uint32 i = 0; i <= samples; ++i)
    {
        float const t = float(i) / float(samples);
        float const px = sx + (x - sx) * t, py = sy + (y - sy) * t;
        float const g = map->GetHeight(ps, px, py, MAX_HEIGHT, true, 2000.0f);
        if (g > INVALID_HEIGHT)
            maxGround = std::max(maxGround, g);
        // Is the point itself inside an area that refuses flying?
        if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(ps, px, py, std::max(g, sz))))
            if (!area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts))
                return fail("an area on the line refuses flying mounts");
    }
    float const cruise = maxGround + CLEARANCE;
    if (cruise - std::min(sz, z) > 400.0f)
        return fail("terrain on the line too high");

    // Climb above the start, cruise, then descend onto the target; each sampled point
    // must be clear above ground (vmap line of sight along the cruise line).
    float const dx = x - sx, dy = y - sy, len = std::sqrt(dx * dx + dy * dy);
    float const climbDist = std::min(60.0f, len * 0.2f), descDist = std::min(80.0f, len * 0.25f);
    float const ux = dx / len, uy = dy / len;
    if (!map->isInLineOfSight(ps, sx + ux * climbDist, sy + uy * climbDist, cruise,
            x - ux * descDist, y - uy * descDist, cruise, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        return fail("vmap obstacle on the cruise line");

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

bool BotTravelMgr::CanFlyByTravel(Player const* bot)
{
    return bot && sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true)
        && (bot->HasSpell(SKYRIDING_BASICS_SPELL) || bot->GetSkillValue(SKILL_RIDING) >= 225);
}

bool BotTravelMgr::TryFlyTo(Player* bot, float x, float y, float z)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Travel.Fly.Enable", true) || !bot->IsMounted())
        return false;

    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    FlightLeg& leg = _flightByBot[bot->GetGUID()];
    bool sameTarget = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;

    // One leg per bot, and more than one caller per tick can ask for a flight (two MoveToArriving
    // callers with different targets). A launched leg that is still in the air belongs to the call
    // that launched it: a short-target or other-target call must not overwrite it - the overwrite
    // (and the short call's reset to (0,0)) used to cancel the flight every tick, so neither caller
    // ever flew. The bot is moving under the spline; the other caller waits for the landing.
    // A launched leg is the only one with a target, Done and Refused both false (a short call
    // stores (0,0), a refusal sets Refused).
    bool const legLaunched = !leg.Done && !leg.Refused && (leg.X != 0.0f || leg.Y != 0.0f);
    if (!sameTarget && legLaunched && (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000))
        return true;
    if (sameTarget && leg.Refused)
    {
        if (getMSTime() - leg.AtMs < 30000)
            return false;
        sameTarget = false;                                // retry after 30 s
    }
    if (sameTarget && !leg.Done)
    {
        if (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000)
            return true;                                   // still in the air leg (the launch is queued a tick)
        leg.Done = true;
        EmitLanded(bot, x, y, z);
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        return false;
    }
    if (sameTarget && leg.Done)
        return false;

    leg = FlightLeg{ x, y, z, false, false, getMSTime() };

    float const minDist = sConfigMgr->GetFloatDefault("Bot.Travel.Fly.MinDistance", 150.0f);
    float const dist2d = bot->GetExactDist2d(x, y);
    if (dist2d < minDist)
    {
        leg.X = leg.Y = 0.0f;                              // too short: not a remembered refusal
        return false;
    }

    float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
    // Item 837: Travel.flight.leg how=fly, from the bot's position to the leg's target.
    auto flyLeg = [&](char const* result)
    {
        BotEvent ev("Travel", "flight", "leg");
        ev.Bot(bot).Str("how", "fly").Str("result", result)
            .Real("from_x", fromX).Real("from_y", fromY).Real("from_z", fromZ)
            .Real("to_x", x).Real("to_y", y).Real("to_z", z);
        return ev;
    };
    auto refuse = [&](char const* why)
    {
        leg.Refused = true;
        flyLeg("refused").Str("why", why).Emit();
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
    // Item 474: a flight only when it pays. The line is probed first (cheap, no mmaps); the
    // flight is flown only when it beats riding the leg at the bot's current mounted ground
    // speed (2D straight line = the ground lower bound). The warband cloud (BOT_MOUNT_SPELL) is
    // always flying-capable where flight is allowed, so there is no re-summon to count; a
    // non-flying capability here was refused above, with its id.
    FlightPlan const plan = PlanFlightLine(bot, x, y, z);
    if (!plan.Ok)
        return refuse(plan.Refusal.c_str());
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        bool const noFly = here && !here->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
        return refuse(fmt::format("{}mount capability {} here is not a flying one (area {}, mountflags {})",
            noFly ? "no-fly area (mountflags lack AllowFlyingMounts): " : "", cap ? cap->ID : 0, bot->GetAreaId(),
            uint32(here ? here->GetMountFlags().AsUnderlyingType() : 0)).c_str());
    }
    {
        float const flySpeed = std::max(sConfigMgr->GetFloatDefault("Bot.Travel.Fly.Speed", 65.0f), MIN_RUN_SPEED);
        float const airSeconds = plan.Length / flySpeed;
        float const rideSeconds = dist2d / std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        if (airSeconds >= rideSeconds)
        {
            flyLeg("not_worth").Real("air_s", airSeconds).Real("ride_s", rideSeconds).Emit();
            leg.Refused = true;
            return false;
        }
    }
    std::vector<G3D::Vector3> const& path = plan.Path;
    float const cruise = plan.Cruise, len = plan.Dist2d;

    flyLeg("launched").Real("dist", len).Real("cruise_z", cruise).UInt("capability", cap->ID).Emit();
    float const flySpeed = std::max(sConfigMgr->GetFloatDefault("Bot.Travel.Fly.Speed", 65.0f), MIN_RUN_SPEED);
    // A player in the air carries MOVEMENTFLAG_FLYING (his client sets it on take-off); MoveSplineInit::SetFly sets
    // only the spline's flag, so without this the bot is IsFlying() false for the whole flight. The landing
    // (TryFlyTo / NoteArrival), Dismount and SetCanFly(false) clear it.
    bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    bot->GetMotionMaster()->LaunchMoveSpline([path, flySpeed](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(path);
        init.SetFly();
        init.SetVelocity(flySpeed);
        init.SetSmooth();
    }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
    return true;
}

void BotTravelMgr::Dismount(Player* bot)
{
    if (!bot)
        return;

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

    TC_LOG_DEBUG("bots", "Bot '{}' dismount: mount aura {} removed", bot->GetName(), removedSpell);
}

bool BotTravelMgr::TryStartMount(Player* bot, float hopYd, std::string& summary)
{
    summary.clear();

    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || bot->IsMounted())
        return false;

    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
        Dismount(bot);

    // Below the riding level, indoors (caves, buildings) or in an area without ground mounts there is no mount
    // (item 474), and a hop the walk covers faster than the mount-up plus the ride is walked.
    if (bot->GetLevel() < MOUNT_MIN_LEVEL || !bot->IsOutdoors())
        return false;
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetAreaId()))
        if (!area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts))
            return false;
    float const runSpeed = std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
    float const walkSeconds = hopYd / runSpeed;
    float const mountSeconds = hopYd / (runSpeed * MOUNT_SPEED_MULTIPLIER) + MOUNT_UP_SECONDS;
    if (mountSeconds >= walkSeconds)
        return false;

    uint32 mountSpell = 0;
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
            mountSpell = itr->second;
    }
    if (!mountSpell)
        EnsureMountAbility(bot);
    {
        std::lock_guard<std::recursive_mutex> lock(_stateMutex);
        if (auto itr = _mountSpellByBot.find(bot->GetGUID()); itr != _mountSpellByBot.end())
            mountSpell = itr->second;
    }

    if (!mountSpell)
    {
        summary = "no mount this bot can summon here";
        return false;
    }

    // A mount with a cast time fails with SPELL_FAILED_MOVING while the bot walks; stop first (item 472).
    if (bot->isMoving())
        bot->StopMoving();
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

    summary = fmt::format("mount {} s beats walk {} s over {:.0f} yd (spell {}, {})",
        uint32(mountSeconds + 0.5f), uint32(walkSeconds + 0.5f), hopYd, mountSpell, casting ? "casting" : "mounted");
    return true;
}

void BotTravelMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::recursive_mutex> lock(_stateMutex);
    _mountSpellByBot.erase(guid);
    _nextMountCheckMs.erase(guid);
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

    /// Item 748: a spawn row of \a entry near \a at, whatever its phase. The grid search a hop uses is phase-filtered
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
    // Mirrors the router executor (ExecutePlanHop's HopOutcome overload), one line per executor (item 748).
    switch (s.Kind)
    {
        case 1:  return s.HasSrc && s.RefType == 2;                        // portal gameobject
        case 2:  return s.HasSrc && s.RefType == 1;                        // spellclick on a creature
        case 3:  return s.HasSrc && s.RefType == 4;                        // walk into an AreaTrigger.db2 entry
        case 4:  return s.HasSrc && s.RefType == 1 && s.HasGossip;         // gossip option of a creature
        case 8:  return !s.HasSrc && s.SpellId;                            // instant spell cast
        case 9:  return !s.HasSrc && s.RefType == 5 && s.SpellId;          // use an item (its on-use spell)
        case 10: return s.HasSrc && (s.RefType == 4 || s.RefType == 2);    // dungeon entrance: areatrigger or gameobject
                                                                           // (ref 1 = creature: no executor)
        case 11: return s.HasSrc && s.RefType == 1 && s.HasTaxiNodes;      // flight from a flight master
        case 12:
        case 13: return s.HasSrc && s.WalkPortal;                          // walk-on teleport pad / portal
        default: return false;                                             // 5-7 transports: no executor here
    }
}

void BotTravelMgr::BackOffPlanHop(Player* bot, uint32 edgeId)
{
    // The router's bot-state failure (item 748): a per-bot skip list, read by BotRouter::Plan.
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
        case SPELL_FAILED_STUNNED:            // 129 (the Valdrakken clicks of item 617): unclassified, bot state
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
        if (bot->IsInCombat())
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
        if (!prepareAction("spell cast"))
            return HopOutcome::Failed;
        SpellCastResult const r = bot->CastSpell(bot, hop.SpellId, TRIGGERED_NONE);
        return castVerdict(r, "cast spell " + std::to_string(hop.SpellId));
    }

    if (hop.Src.GetMapId() != bot->GetMapId())
        return fail(HopFailReason::BotState, "the hop starts on map " + std::to_string(hop.Src.GetMapId()) + ", the bot is on " + std::to_string(bot->GetMapId()));

    // The live creature an NPC hop needs: walk to the source until the grid holds it.
    auto findCreature = [&](uint32 entry, bool& anyDead) -> Creature*
    {
        std::list<Creature*> found;
        bot->GetCreatureListWithEntryInGrid(found, entry, PORTAL_SEARCH_RANGE_YD);
        Creature* target = nullptr;
        float best = 0.0f;
        anyDead = false;
        for (Creature* c : found)
        {
            if (!c->IsAlive()) { anyDead = true; continue; }
            float const d = c->GetDistance(hop.Src);
            if (!target || d < best) { target = c; best = d; }
        }
        return target;
    };
    // Walk to the hop's creature (kinds 2, 4, 11). nullptr + Walk/Failed outcome when it is not usable yet.
    auto reachCreature = [&](HopOutcome& out) -> Creature*
    {
        bool anyDead = false;
        Creature* target = findCreature(hop.RefId, anyDead);
        if (!target)
        {
            if (HorizontalDistance(bot, hop.Src) > HOP_NEAR_SOURCE_YD)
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
        if (HorizontalDistance(bot, target->GetPosition()) > PORTAL_USE_RANGE_YD)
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
            if (HorizontalDistance(bot, centre) > 1.5f)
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
            if (hop.Kind == 10 && hop.RefType == 4)
            {
                AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(hop.RefId);
                if (!at || uint32(at->ContinentID) != bot->GetMapId())
                    return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry " + std::to_string(hop.RefId) + " on map " + std::to_string(bot->GetMapId()));
                return enterAreaTrigger(at);
            }
            if (hop.RefType != 2)
                break;
            auto portalVerdict = [&]() -> HopOutcome
            {
                if (UsePortal(bot, hop.RefId, summary, reason))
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
            {
                WorldLocation live;
                if (GetLivePortalPosition(bot, hop.RefId, live))
                {
                    target = live;
                    haveLive = true;
                }
            }
            // Close to the source and the grid holds no such object: UsePortal names it (no spawned object). Walking on
            // to the edge's exact coordinate would chase a NULL src_z (z = 0) under the map.
            if (!haveLive && HorizontalDistance(bot, hop.Src) <= HOP_NEAR_SOURCE_YD)
            {
                if (!prepareAction("portal"))
                    return HopOutcome::Failed;
                return portalVerdict();
            }
            if (HorizontalDistance(bot, target) > PORTAL_USE_RANGE_YD)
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
            if (target->IsAIEnabled())
                target->AI()->OnSpellClick(bot, handled);
            if (!fit)
                return fail(HopFailReason::SpellclickRefused, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "': no spellclick row fits the bot (requirements or conditions)");
            if (!handled && !bot->IsBeingTeleported())
                return fail(HopFailReason::CastResult, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "': the spellclick cast was refused");
            summary = "spellclicked creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' (spell " + std::to_string(hop.SpellId) + ")";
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
                if (HorizontalDistance(bot, hop.Src) > 2.0f)
                    return walk(hop.Src, 2.0f);
                return fail(HopFailReason::AreaTriggerNoTeleport, "no AreaTrigger.db2 entry within 10 yd of the walk-on source");
            }
            return enterAreaTrigger(pick);
        }
        case 4:     // gossip option of a creature
        {
            HopOutcome out = HopOutcome::Failed;
            Creature* target = reachCreature(out);
            if (!target)
                return out;
            if (!prepareAction("gossip"))
                return HopOutcome::Failed;
            WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
            hello.Unit = target->GetGUID();
            bot->GetSession()->HandleGossipHelloOpcode(hello);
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
                return fail(HopFailReason::NoGossipOption, "creature " + std::to_string(hop.RefId) + " '" + target->GetName() + "' offers menu "
                    + std::to_string(menuId) + " (" + std::to_string(offered) + " option(s)), not menu " + std::to_string(hop.GossipMenuId)
                    + " option " + std::to_string(hop.GossipOptionId));
            }
            std::string const text = pick->OptionText;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = target->GetGUID();
            select.GossipOptionID = pick->GossipOptionID;
            select.GossipID = int32(menuId);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            summary = "chose gossip menu " + std::to_string(menuId) + " option " + std::to_string(hop.GossipOptionId) + " '" + text + "' of creature "
                + std::to_string(hop.RefId) + " '" + target->GetName() + "'";
            return HopOutcome::Executed;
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
