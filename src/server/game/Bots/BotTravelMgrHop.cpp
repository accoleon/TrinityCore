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

// BotTravelMgr: the hops of a planned trip that are no walk (a portal, a taxi, a cast, a menu).

#include "BotTravelMgr.h"
#include "AreaTriggerPackets.h"
#include "BotConsumables.h"
#include "BotEventLog.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotRouter.h"
#include "BotTravelMgrInternal.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Map.h"
#include "NPCPackets.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpawnData.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <list>
#include <mutex>
#include <string>
#include <unordered_set>
#include <utility>

using namespace BotTravelDetail;

namespace
{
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
