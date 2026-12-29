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

// BotQuestMgr: the questing tick - UpdateBot's stage table and its stages, and the route holds (instance, Dungeon
// Finder, party assist).

#include "GitRevision.h"
#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotPoolMgr.h"
#include "BotPreyMgr.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRouter.h"
#include "BotSteer.h"
#include "BotVendorMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectPackets.h"
#include "Group.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "WorldPacket.h"
#include <algorithm>
#include <map>
#include <sstream>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrActionsShared.h"
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace
{
    // How near a `click` row's object the approach chose ends the row's walk to its guide point.
    constexpr float BOT_CLICK_PICK_TRIP_END_YD = 60.0f;

    /// True when a flight-capable \a bot outside \a go's interaction box cannot walk into it: the navmesh floor at the
    /// object's x, y lies below the object and the box does not reach down to it. False when no floor is found.
    bool WalkCannotReachClick(Player const* bot, GameObject const* go)
    {
        constexpr float FLOOR_BOX_YD = 1.0f;
        constexpr float FLOOR_SEARCH_YD = 30.0f;
        if (go->IsWithinDistInMap(bot) || !BotTravelMgr::CanFlyByTravel(bot))
            return false;
        float const floor = BotSteer::NavFloorZ(go->GetMap(), bot->GetPhaseShift(), go->GetPositionX(), go->GetPositionY(),
            go->GetPositionZ(), FLOOR_BOX_YD, FLOOR_SEARCH_YD);
        if (std::isnan(floor) || floor >= go->GetPositionZ())
            return false;
        return !go->IsAtInteractDistance(Position(go->GetPositionX(), go->GetPositionY(), floor), go->GetInteractionDistance());
    }

    /// True when a flight-capable \a bot has no walk to \a go, which stands on a navmesh island of its own (a terrace). The
    /// search's answer is kept on the trip and asked again every CLICK_ISLAND_RETRY_MS.
    bool ClickOffIsland(Player* bot, GameObject const* go, BotTravelTrip& trip)
    {
        constexpr uint32 CLICK_ISLAND_RETRY_MS = 5000;
        if (go->IsWithinDistInMap(bot) || !BotTravelMgr::CanFlyByTravel(bot))
            return false;
        uint32 const now = getMSTime();
        if (trip.ClickPick != go->GetGUID() || getMSTimeDiff(trip.ClickPickMs, now) >= CLICK_ISLAND_RETRY_MS)
        {
            trip.ClickPick = go->GetGUID();
            trip.ClickPickMs = now;
            trip.ClickPickOffIsland = BotTravelMgr::PointOffIsland(bot, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        }
        return trip.ClickPickOffIsland;
    }

    // How many already-satisfied steps the cursor may seek past in one tick. A
    // route the bot has finished is skipped in a few ticks instead of a walk to
    // every step; the bound keeps one tick's work small. It covers a whole
    // skipped chapter (the War Within intro skip passes the Dalaran introduction's 83
    // rows): a seek that stops inside it executes a row on the chapter's map, whose trip
    // the router cannot plan, and the bot stops.
    constexpr uint32 MAX_STEP_SKIP = 256;

    // How often a bot hands back the quest-log slots its current route can never use.
    // Even a whole fleet works out to a few hundred quest ids per minute, so the interval is
    // chosen to be invisible next to the action tick and still short enough that a slot freed here
    // is back before the next accept needs one.
    constexpr uint32 LOG_SWEEP_INTERVAL_MS = 10000;

    // How often a hold that is still going is repeated in the log. A bot inside
    // an instance can hold for as long as the group is in there, so only the
    // hold's beginning (and its end) is an INFO line; this is the DEBUG reminder.
    constexpr uint32 INSTANCE_HOLD_LOG_INTERVAL_MS = 60000;

    /// A `|notravel` row whose quest's nearest earlier row in the route is a ride - an `|invehicle` row, or a click
    /// on a creature with npc_spellclick_spells - while the bot sits in no vehicle: the ride's drop point, which a bot
    /// that did not take the ride has no reason to reach.
    bool IsUntakenRideDropRow(Player* bot, BotGuideRoute const* route, uint32 index, BotGuideStep const& step)
    {
        if (!step.NoTravel || !step.QuestId || bot->GetVehicle() || !route || index == 0 || index > route->Steps.size())
            return false;
        for (uint32 i = index; i > 0; --i)
        {
            BotGuideStep const& row = route->Steps[i - 1];
            if (row.QuestId != step.QuestId)
                continue;
            if (row.InVehicle)
                return true;
            if (row.Action == BotGuideAction::Click && row.NpcId)
            {
                auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(row.NpcId);
                return clicks.begin() != clicks.end();
            }
            return false;
        }
        return false;
    }

    /// An `|invehicle` leg whose point has a spellclick creature spawned within BOT_VEHICLE_PICK_RANGE of it
    /// (the world's creature spawns, read once per step row): the leg is a ride a bot walks to, not a client scene.
    bool VehicleLegPointHasSpellClickSpawn(Player* bot, BotGuideStep const& step)
    {
        if (!step.HasCoordinate() || !step.HasMapId)
            return false;
        static std::mutex cacheMutex;
        static std::unordered_map<uint32, bool> cache;
        {
            std::lock_guard<std::mutex> lock(cacheMutex);
            if (auto itr = cache.find(step.StepId); itr != cache.end())
                return itr->second;
        }
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;
        bool found = false;
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            if (data.mapId != step.MapId)
                continue;
            float const dx = data.spawnPoint.GetPositionX() - x;
            float const dy = data.spawnPoint.GetPositionY() - y;
            if (dx * dx + dy * dy > BOT_VEHICLE_PICK_RANGE * BOT_VEHICLE_PICK_RANGE)
                continue;
            auto const bounds = sObjectMgr->GetSpellClickInfoMapBounds(data.id);
            if (bounds.begin() != bounds.end())
            {
                found = true;
                break;
            }
        }
        std::lock_guard<std::mutex> lock(cacheMutex);
        cache.emplace(step.StepId, found);
        return found;
    }

    /// How many such deaths, with no objective progress in between, end the step: the first can be a pull spoiled by
    /// adds, the second is the same fight lost again.
    constexpr uint32 OUTMATCHED_GIVEUP_COUNT = 2;

    /// How many losses (retreats and deaths) to the creatures the step's own event summons end the step: such a bot starts
    /// the event again after each one, and a retreat costs it nothing that any other counter sees.
    constexpr uint32 EVENT_LOST_GIVEUP_COUNT = 5;

    /// The step's objective creature out-lasts the bot: OUTMATCHED_GIVEUP_COUNT deaths to it while it kept at least
    /// OUTMATCHED_TARGET_HP_PCT of its health. The `detail` names the creature, its health left and the death count.
    char const* const PROBLEM_OBJECTIVE_OUTMATCHED = "objective_outmatched";

    /// The stop reasons of plain step skips that had no ledger reason of their own.
    char const* const STOP_NO_HANDLER = "no_handler";

    char const* const STOP_TALK_NO_NPC = "talk_no_npc";

    /// The step's `|gossip N` names a Chromie Time option of the creature's own menus (GossipOptionNpc::ChromieTimeNpc:
    /// the option opens the ChromieTime interaction a client answers with its timeline).
    bool IsChromieTimeGossipOption(uint32 npcEntry, int32 gossipOptionId, std::string_view gossipOptionText = {})
    {
        std::string const wanted = NormalizeGossipText(gossipOptionText);
        CreatureTemplate const* tmpl = (gossipOptionId || !wanted.empty()) ? sObjectMgr->GetCreatureTemplate(npcEntry) : nullptr;
        if (!tmpl)
            return false;
        for (uint32 menuId : tmpl->GossipMenuIds)
            for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                if (item.OptionNpc == GossipOptionNpc::ChromieTimeNpc && ((gossipOptionId && item.GossipOptionID == gossipOptionId)
                    || (!wanted.empty() && StringEqualI(NormalizeGossipText(item.OptionText), wanted))))
                    return true;
        return false;
    }

    /// The dead row a step row is skipped for. Its own accepted `bot_guide_step_defect` row; or, for a
    /// `talk` row, a dead row of the same Zygor step (same Order) whose quest's givers include the row's npc: a
    /// `starter_unspawned` / `ender_unspawned` row means every one of those givers has no spawn and no runtime spawn
    /// path, so the talk to it is as dead as the accept / turn-in (Night Elf Starter 104 talks to Genn Greymane
    /// 48736, then accepts 26385 from him). \a viaGiver tells the two apart.
    BotGuideStepDefect const* DeadStepDefect(BotGuideRoute const& route, uint32 index, bool& viaGiver)
    {
        viaGiver = false;
        BotGuideStep const& step = route.Steps[index];
        if (step.Bound)
            return nullptr;
        if (std::vector<BotGuideStepDefect> const* own = sBotGuideMgr->GetStepDefects(step.StepId); own && !own->empty())
            return &own->front();
        if (step.Action != BotGuideAction::Talk || !step.NpcId)
            return nullptr;

        auto const givesTo = [&](BotGuideStepDefect const& defect)
        {
            if (defect.Kind == "starter_unspawned")
                return std::ranges::find(sBotGuideMgr->GetQuestStarters(defect.QuestId), step.NpcId)
                    != sBotGuideMgr->GetQuestStarters(defect.QuestId).end();
            if (defect.Kind == "ender_unspawned")
                for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(defect.QuestId))
                    if (entry == step.NpcId)
                        return true;
            return false;
        };
        for (uint32 i = 0; i < route.Steps.size(); ++i)
        {
            if (i == index || route.Steps[i].Order != step.Order)
                continue;
            if (std::vector<BotGuideStepDefect> const* other = sBotGuideMgr->GetStepDefects(route.Steps[i].StepId))
                for (BotGuideStepDefect const& defect : *other)
                    if (givesTo(defect))
                    {
                        viaGiver = true;
                        return &defect;
                    }
        }
        return nullptr;
    }
}

void BotQuestMgr::HoldRoute(Player* bot, uint32 now)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || (*stp).AssistHoldMs)
        return;

    State& state = (*stp);
    state.AssistHoldMs = now ? now : 1;
    GuideEv("step", "hold", bot, state).Str("kind", "assist_hold").Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0)
        .UInt("budget_clock_ms", state.PhaseElapsedMs(now)).UInt("travel_charged_ms", state.TravelChargedMs)
        .UInt("interact_charged_ms", state.InteractChargedMs).Emit();
}

void BotQuestMgr::ReleaseRoute(Player* bot, uint32 now)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || !(*stp).AssistHoldMs)
        return;

    State& state = (*stp);
    uint32 const held = now - state.AssistHoldMs;
    state.AssistHoldMs = 0;

    // Not charged: every wall-clock start the step's budgets and sub-plans measure from moves
    // forward by the held interval.
    if (state.BudgetStartedMs)
        state.BudgetStartedMs += held;
    if (state.Trip.StartedMs)
        state.Trip.StartedMs += held;
    if (state.RetreatStartMs)
        state.RetreatStartMs += held;

    // The walk the assist's chase replaced is re-issued by the step's own MoveTo on the next tick.
    state.LastRunMs = 0;

    GuideEv("step", "hold", bot, state).Str("kind", "release").Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).UInt("held_ms", held)
        .UInt("budget_clock_ms", state.PhaseElapsedMs(now)).UInt("travel_charged_ms", state.TravelChargedMs)
        .UInt("interact_charged_ms", state.InteractChargedMs).Emit();
}

bool BotQuestMgr::IsRouteHeld(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && (*stp).AssistHoldMs;
}

bool BotQuestMgr::HoldsRouteInInstance(Player* bot)
{
    if (!bot)
        return false;

    State* const stp = FindState(bot->GetGUID());
    State* const holding = (stp && (*stp).InstanceHoldMs) ? &(*stp) : nullptr;

    // A map that is not instanced at all - the open world, phased or not - is
    // never a hold; if one was running, the bot has left the instance and the
    // route picks up at the step the hold kept untouched.
    if (!bot->IsInWorld() || !bot->GetMap() || !bot->GetMap()->Instanceable())
    {
        if (holding && bot->IsInWorld())
        {
            uint32 const heldMs = getMSTime() - holding->InstanceHoldMs;
            holding->InstanceHoldMs = 0;
            holding->InstanceHoldLogMs = 0;
            ShiftStepClocks(*holding, heldMs);
            GuideEv("step", "hold", bot, *holding).Str("kind", "back_on_world_map").UInt("map", bot->GetMapId()).UInt("held_ms", heldMs)
                .Str("guide", holding->Route ? holding->Route->Key : std::string())
                .UInt("steps", holding->Route ? uint32(holding->Route->Steps.size()) : 0).Emit();
        }

        return false;
    }

    uint32 const now = getMSTime();
    State& state = StateFor(bot->GetGUID());
    EnsureStarted(bot, state, now);

    // A guide whose own map *is* this instance is this bot's content here (the
    // Demon Hunter starter runs in Vault of the Wardens, the follower guides in
    // Proving Grounds): only a route that belongs to another map is held.
    // And a route that walked into this instance itself leaves it the same way: an earlier row of the guide
    // targets this map (26320: 'Enter the Deadmines' and the Incense Burner's use on map 36), so its next row's trip
    // walks out through the instance's exit trigger. Held, the bot stood at the entrance until the stranded-bot sweep
    // sent it to its homebind.
    bool enteredOnRoute = false;
    if (state.Route)
    {
        constexpr uint32 ROUTE_ENTRY_LOOKBACK_ROWS = 40;
        uint32 const last = std::min<uint32>(state.Step, uint32(state.Route->Steps.size()));
        for (uint32 i = last; i-- > 0 && last - i <= ROUTE_ENTRY_LOOKBACK_ROWS && !enteredOnRoute;)
            enteredOnRoute = StepTargetMap(state.Route, i) == bot->GetMapId();

        // The row that takes the bot in can lie outside: Baelgrim's option (80022) credits its row on map 2552 and teleports
        // into The Rookery, where the quest's next row is. The cursor still stands on that row when the bot arrives.
        if (state.Step < state.Route->Steps.size())
            if (uint32 const questId = state.Route->Steps[state.Step].QuestId; questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            {
                uint32 const ahead = std::min<uint32>(state.Step + ROUTE_ENTRY_LOOKBACK_ROWS, uint32(state.Route->Steps.size()));
                for (uint32 i = state.Step + 1; i < ahead && !enteredOnRoute; ++i)
                    enteredOnRoute = state.Route->Steps[i].QuestId == questId && StepTargetMap(state.Route, i) == bot->GetMapId();
            }
    }
    if (state.Route && (enteredOnRoute || state.Route->MapId == bot->GetMapId() || StepTargetMap(state.Route, state.Step) == bot->GetMapId()))
    {
        if (state.InstanceHoldMs)
        {
            uint32 const heldMs = now - state.InstanceHoldMs;
            state.InstanceHoldMs = 0;
            state.InstanceHoldLogMs = 0;
            ShiftStepClocks(state, heldMs);
            GuideEv("step", "hold", bot, state).Str("kind", "inside_own_instance").UInt("map", bot->GetMapId()).UInt("held_ms", heldMs).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
        }

        return false;
    }

    if (!state.InstanceHoldMs)
    {
        state.InstanceHoldMs = now ? now : 1;
        state.InstanceHoldLogMs = 0;

        // Freeze the movement the tick before the teleport left behind: the last
        // step's walk order was issued for the *world* map, and its spline
        // survives the teleport as a point generator the bot would keep walking.
        bot->StopMoving();
        bot->GetMotionMaster()->MoveIdle();
    }

    // The map's own instance flags decide; the finder's state is reported so that
    // an LFG teleport and an operator's `.bots teleport` are distinguishable in
    // the log - not so that it can hold a bot `LFGMgr` has no record of (a plain
    // teleport leaves the finder's state at 'none').
    uint8 const lfgState = uint8(sLFGMgr->GetState(bot->GetGUID()));

    if (!state.InstanceHoldLogMs)
    {
        state.InstanceHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "instance_hold").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }
    else if (now - state.InstanceHoldLogMs > INSTANCE_HOLD_LOG_INTERVAL_MS)
    {
        state.InstanceHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "instance_still_held").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }

    return true;
}

bool BotQuestMgr::RetryFromOutside(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail)
{
    if (state.LeaveInstancePending)
        return true;
    if (!state.Route || state.Step >= state.Route->Steps.size() || !bot->IsInWorld() || !bot->GetMap()->IsDungeon() || bot->GetGroup()
        || state.Route->MapId == bot->GetMapId() || (state.FailStepIndex == state.Step && state.StepAttempts)
        || sBotLfgMgr->IsFinderOwned(bot->GetGUID()))
        return false;
    WorldLocation outside;
    if (!sBotRouter->WayIn(bot, bot->GetMapId(), outside))
        return false;

    BotGuideStep const& step = state.Route->Steps[state.Step];
    StopCombat(bot, state);
    state.LeaveInstancePending = true;
    state.FailStepIndex = state.Step;
    state.StepAttempts = 1;
    SaveRouteCursor(bot, state);
    BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route->Key).UInt("step", state.Step)
        .UInt("zygor_step", step.Order).Str("action", ActionName(step.Action)).UInt("quest_id", questId ? questId : step.QuestId)
        .Str("reason", reason).Str("detail", detail).UInt("framework_attempts", state.StepAttempts).UInt("map", bot->GetMapId())
        .UInt("difficulty", uint32(bot->GetMap()->GetDifficultyID())).Str("then", "leave_instance").Emit();
    return true;
}

bool BotQuestMgr::TickLeaveInstance(Player* bot, State& state, uint32 now)
{
    // A dead bot is brought back first.
    if (!state.LeaveInstancePending || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    // Out there: "Reset all instances", or the way in leads back into the same visit.
    if (!bot->GetMap()->IsDungeon())
    {
        state.LeaveInstancePending = false;
        bot->ResetInstances(InstanceResetMethod::Manual);
        return false;
    }
    if (bot->IsBeingTeleported())
        return true;

    WorldLocation outside;
    if (!sBotRouter->WayIn(bot, bot->GetMapId(), outside))
    {
        state.LeaveInstancePending = false;
        return false;
    }
    ClearTravelPlan(state);
    ResetStepInteraction(state);
    RefreshStepBudget(state, now);
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    state.RouteTravelActive = false;
    state.RouteTravelFailures = 0;
    return bot->TeleportTo(outside);
}

void BotQuestMgr::ShiftStepClocks(State& state, uint32 held)
{
    if (!held)
        return;

    auto const shift = [held](uint32& stamp)
    {
        if (stamp)
            stamp = (stamp + held) ? stamp + held : 1;
    };
    shift(state.BudgetStartedMs);
    shift(state.Trip.StartedMs);
    shift(state.RetreatStartMs);
    shift(state.LayerHoldMs);
    shift(state.LastObjectiveCreditMs);
    shift(state.BoundIdleSinceMs);
    shift(state.BoundTalkStallMs);
    shift(state.TalkUnusableSinceMs);
    shift(state.RewardRefusedFirstMs);
    shift(state.RewardRefusedLastMs);
    shift(state.NowayWaitMs);
    shift(state.EngageStallSinceMs);
    shift(state.GrindStartMs);
    shift(state.GrindNoMobMs);
    shift(state.EventInsideWaitMs);
    shift(state.EventResetWaitMs);
    shift(state.TransportWaitMs);
    shift(state.RideWaitMs);
    shift(state.QuestGossipStartMs);
    shift(state.LootLegStartMs);
    shift(state.ExitObjectChosenMs);
    shift(state.ItemUseApproachSinceMs);
    shift(state.QuestWalkAwaySinceMs);
}

void BotQuestMgr::ReleaseFinderHold(Player* bot, State& state, uint32 now, char const* why)
{
    if (!state.FinderHoldMs)
        return;

    uint32 const held = now - state.FinderHoldMs;
    state.FinderHoldMs = 0;
    state.FinderHoldLogMs = 0;
    ShiftStepClocks(state, held);
    state.LastRunMs = 0;
    GuideEv("step", "hold", bot, state).Str("kind", "finder_released").Str("why", why).UInt("map", bot->GetMapId()).UInt("held_ms", held)
        .Str("lfg_state", BotLfgMgr::LfgStateName(uint8(sLFGMgr->GetState(bot->GetGUID()))))
        .Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
}

bool BotQuestMgr::HoldsRouteForFinder(Player* bot, State& state, uint32 now)
{
    if (!sBotLfgMgr->IsFinderOwned(bot->GetGUID()))
    {
        ReleaseFinderHold(bot, state, now, "finder_released");
        return false;
    }

    uint8 const lfgState = uint8(sLFGMgr->GetState(bot->GetGUID()));
    if (!state.FinderHoldMs)
    {
        state.FinderHoldMs = now ? now : 1;
        state.FinderHoldLogMs = now;

        // The walk the last step issued would keep running while the finder holds the bot.
        bot->StopMoving();
        bot->GetMotionMaster()->MoveIdle();
        GuideEv("step", "hold", bot, state).Str("kind", "finder_hold").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }
    else if (now - state.FinderHoldLogMs > INSTANCE_HOLD_LOG_INTERVAL_MS)
    {
        state.FinderHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "finder_still_held").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).UInt("held_ms", now - state.FinderHoldMs).Emit();
    }

    state.RestExit = "finder hold";
    return true;
}

void BotQuestMgr::UpdateBot(Player* bot, uint32 /*diff*/, uint32* nextActionMs)
{
    // `acted` (counted below) is the calls that pass the ACTION_INTERVAL_MS throttle.
    BotPerf::Scope const perfScope(BotPerf::Id::QuestUpdateBot);
    BotPerf::Scope perfHead(BotPerf::Id::QuestPreThrottle);

    if (!bot || !bot->IsInWorld())
        return;

    if (!sBotConfig->Questing.Enabled)
        return;

    uint32 const now = getMSTime();
    QuestTick tick{ bot, StateFor(bot->GetGUID()), now, nextActionMs };

    // The tick's stages, in order. A stage that returns true ends the tick. The timer is the BotPerf scope
    // the stage runs under besides QuestUpdateBot: QuestPreThrottle until the action throttle, QuestStepExec from
    // the step's entry diagnostic to the end (the step action adds its QuestAct* timer inside TickStepAction).
    struct TickStage
    {
        char const* Name;
        BotPerf::Id Timer;
        bool (BotQuestMgr::*Run)(QuestTick&);
    };
    static constexpr TickStage TICK_STAGES[] =
    {
        { "TeleportAndTrace", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTeleportAndTrace },
        { "ForcedRest", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickForcedRest },
        { "HaltedOrStopped", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickHaltedOrStopped },
        { "TripClockAndAlive", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTripClockAndAlive },
        { "MovieOrFlight", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickMovieOrFlight },
        { "AssistHold", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickAssistHold },
        { "PoolWaitHold", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickPoolWaitHold },
        { "StartOrPark", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickStartOrPark },
        { "TrackProgress", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTrackProgress },
        { "Throttle", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickThrottle },
        { "ObserveObjectives", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickObserveObjectives },
        { "InstanceHolds", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickInstanceHolds },
        { "RouteBand", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteBand },
        { "PassDoneRows", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickPassDoneRows },
        { "MechanicSkipReturn", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickMechanicSkipReturn },
        { "StepJumps", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickStepJumps },
        { "TransportTakeOff", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickTransportTakeOff },
        { "PassOffMapRows", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickPassOffMapRows },
        { "RouteTravel", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteTravel },
        { "SkipSatisfied", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickSkipSatisfied },
        { "OpenStep", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickOpenStep },
        { "RouteEnd", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteEnd },
        { "BindStep", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickBindStep },
        { "HeldAloft", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickHeldAloft },
        { "ObjectiveWatch", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickObjectiveWatch },
        { "DeathGiveUps", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickDeathGiveUps },
        { "InteractWatchdog", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickInteractWatchdog },
        { "Hazards", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickHazards },
        { "ChannelHolds", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickChannelHolds },
        { "SelfBuffKeepUp", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickSelfBuffKeepUp },
        { "FightLayer", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickFightLayer },
        { "TaxiHold", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickTaxiHold },
        { "EnterStep", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickEnterStep },
        { "VehicleLegs", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickVehicleLegs },
        { "StepConditions", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepConditions },
        { "InstanceContent", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickInstanceContent },
        { "StepTravel", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepTravel },
        { "TaskQuestArea", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickTaskQuestArea },
        { "StepGates", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepGates },
        { "InteractPhase", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickInteractPhase },
        { "NarrowTarget", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickNarrowTarget },
        { "StepAction", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepAction },
        { "TravelClock", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickTravelClock },
    };

    std::optional<BotPerf::Scope> perfStep;
    for (TickStage const& stage : TICK_STAGES)
    {
        if (stage.Timer != BotPerf::Id::QuestPreThrottle)
            perfHead.Stop();
        if (stage.Timer == BotPerf::Id::QuestStepExec && !perfStep)
            perfStep.emplace(BotPerf::Id::QuestStepExec);
        if ((this->*stage.Run)(tick))
            return;
    }
}

// A step on another map whose Zygor `|only if` excludes this bot (the other faction's capital leg after a
// faction split) is skipped here, as the step itself would skip it, before it can start a trip to that map.
void BotQuestMgr::SkipOffMapOnlyFalse(Player* bot, State& state)
{
    if (state.RouteTravelActive || bot->IsBeingTeleported() || !state.Route)
        return;
    // One faction's block can be over a hundred steps long, so the pass is bounded by the route's length.
    std::size_t const maxSkips = state.Route->Steps.size();
    for (std::size_t skips = 0; skips < maxSkips && state.Route && state.Step < state.Route->Steps.size(); ++skips)
    {
        BotGuideStep const& step = state.Route->Steps[state.Step];
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        if (stepMap == BotGuideRoute::MAP_UNKNOWN || stepMap == bot->GetMapId() || !step.HasOnly
            || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr))
            break;
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "cond_only_false").UInt("step_map", stepMap).Emit();
        Advance(bot, state);
    }
}

// A teleport off a routed trip is dropped; the set-down gate trace; the rest window's end.
bool BotQuestMgr::TickTeleportAndTrace(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A teleport only concerns an open routed trip (BotTravelMgr::UpdateTrip reads it): off a trip it is dropped, so a teleport
    // before a trip opens never ends the next one.
    if (state.Trip.Mode != uint8(BotTravelMode::Routed))
        TakeTeleport(bot->GetGUID());
    // Gate trace: once a second for 45 s after a carried ride's set-down, the gates this update runs through.
    if (state.SetDownWatchUntilMs && int32(state.SetDownWatchUntilMs - now) > 0 && now - state.SetDownWatchLastMs >= 1000)
    {
        state.SetDownWatchLastMs = now;
        GuideEv("step", "watch", bot, state).Str("kind", "set_down").Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
            .Real("z", bot->GetPositionZ()).Bool("halted", state.Halted).Bool("stopped", IsStepStopped(bot->GetGUID()))
            .Bool("forced_rest", state.ForcedRestUntilMs != 0).Bool("alive", bot->IsAlive()).Bool("movie", bot->GetMovie() != 0)
            .Bool("assist_hold", state.AssistHoldMs != 0).Bool("finished", state.Finished).UInt("travel_plan", uint32(state.Trip.Mode))
            .Bool("hist_open", state.Hist.Open).UInt("since_last_run_ms", state.LastRunMs ? now - state.LastRunMs : 0u)
            .UInt("in_vehicle", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0u).Bool("carried_seat", !state.CarriedRideSeat.IsEmpty())
            .Bool("casting", bot->HasUnitState(UNIT_STATE_CASTING)).Bool("combat", bot->IsInCombat()).Bool("spline_final", bot->movespline->Finalized())
            .UInt("mm_type", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType())).Emit();
    }
    CheckRestEnd(bot, state, now);
    return false;
}

// A GM-forced rest holds the bot in place.
bool BotQuestMgr::TickForcedRest(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A GM-forced rest (`.bots rest`) holds the bot in place until its deadline; combat or
    // death drops it, and the window then goes stale and closes through CheckRestEnd above.
    if (state.ForcedRestUntilMs)
    {
        if (state.Halted || !bot->IsAlive() || bot->IsInCombat() || int32(state.ForcedRestUntilMs - now) <= 0)
            state.ForcedRestUntilMs = 0;
        else if (RestInPlace(bot, state, uint8(std::clamp(state.ForcedRestLine, 1.0f, 100.0f)), false))
            return true;
        else
            state.ForcedRestUntilMs = 0;    // refused (a harmful spot, no safe point) - the bot carries on
    }
    return false;
}

// A queued logout or a stopped step.
bool BotQuestMgr::TickHaltedOrStopped(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A failed step queued this bot's logout (relog retry or stop) - nothing runs
    // until it lands. A stopped bot a GM logged in by name (`.bots login`) keeps its session:
    // the drain skips its logout (Pool.hold.kept), so it stays online, halted and the stop kept.
    if (state.Halted)
        return true;
    if (IsStepStopped(bot->GetGUID()))
    {
        state.RestExit = "stopped";
        return true;
    }
    return false;
}

// A routed trip owns the step's clock; a dead bot ends the tick.
bool BotQuestMgr::TickTripClockAndAlive(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A routed trip owns the step's clock (its own hold bounds a stuck hop): a fight, a meal or a vendor
    // visit on the way must not spend the step's 30 s interaction budget.
    if (state.Trip.Mode == uint8(BotTravelMode::Routed))
        RefreshStepBudget(state, now);

    if (!bot->IsAlive())
        return true;
    return false;
}

// A movie or a spell-driven flight holds the route.
bool BotQuestMgr::TickMovieOrFlight(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A movie the core started is playing on the client, which neither moves nor routes until it reports the movie
    // complete (BotMgr::CompleteBotMovie); the movie's own completion script may move the bot (38729's teleport).
    if (bot->GetMovie())
    {
        RefreshStepBudget(state, now);
        state.RestExit = "movie";
        return true;
    }

    // The delayed teleport of a used object or a clicked creature lands some time after its spell hit, with no cast, aura or
    // teleport state on the bot until then: a route planned in between starts at the old position, where it finds no way or
    // runs on at the destination.
    if (state.DelayedTeleportUntilMs)
    {
        if (int32(state.DelayedTeleportUntilMs - now) > 0 && !bot->IsInCombat() && bot->GetMapId() == state.DelayedTeleportFrom.GetMapId()
            && bot->GetExactDist(state.DelayedTeleportFrom) < 5.0f)
        {
            RefreshStepBudget(state, now);
            state.RestExit = "delayed teleport";
            return true;
        }
        state.DelayedTeleportUntilMs = 0;
    }

    // A spell- or script-driven flight (a MoveJump from a spring or a jump-charge, a knockback's arc: an
    // EFFECT_MOTION_TYPE generator at MOTION_PRIORITY_HIGHEST) is a spline a client flies to its end without input.
    // A step that moves, mounts or stops the bot now ends the flight where it stands (StopMoving finalizes the
    // spline), so the route waits for the landing. A generator added this tick has not launched its spline yet
    // (its initialization runs at the next motion update), so the generator, not the spline, is the test.
    if (MovementGenerator const* const top = bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
        top && top->Priority == MOTION_PRIORITY_HIGHEST && top->GetMovementGeneratorType() == EFFECT_MOTION_TYPE
        && !top->HasFlag(MOVEMENTGENERATOR_FLAG_FINALIZED))
    {
        RefreshStepBudget(state, now);
        state.RestExit = "jumping";
        return true;
    }
    return false;
}

// The party assist holds the route.
bool BotQuestMgr::TickAssistHold(QuestTick& tick)
{
    State& state = tick.BotState;
    // the party assist holds the route - no move, no skip, no cursor write.
    if (state.AssistHoldMs)
    {
        state.RestExit = "assist hold";
        return true;
    }
    return false;
}

// A Dungeon Finder wait's fill holds the route.
bool BotQuestMgr::TickPoolWaitHold(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A pool bot a Dungeon Finder wait's fill holds keeps its route frozen - no step, no skip, no
    // cursor write - so a failing step cannot queue the logout that would lose the wait its seat.
    if (sBotPoolMgr->IsBotHeld(bot->GetGUID()))
    {
        if (!state.WaitHoldMs)
        {
            state.WaitHoldMs = now ? now : 1;
            bot->StopMoving();
            bot->GetMotionMaster()->MoveIdle();
            GuideEv("step", "hold", bot, state).Str("kind", "serving_wait").Str("guide", state.Route ? state.Route->Key : std::string()).Emit();
        }
        RefreshStepBudget(state, now);
        state.RestExit = "serving wait";
        return true;
    }
    if (state.WaitHoldMs)
    {
        uint32 const held = now - state.WaitHoldMs;
        state.WaitHoldMs = 0;
        GuideEv("step", "hold", bot, state).Str("kind", "wait_released").Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("held_ms", held).Emit();
    }
    return false;
}

// The fast-forward start, the route start, the park exit.
bool BotQuestMgr::TickStartOrPark(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    if (TryStartFastForward(bot, state, now))
        return true;

    EnsureStarted(bot, state, now);

    if (state.Finished && TryStartParkExit(bot, state))
        return true;

    if (state.Finished || !state.Route)
    {
        ForgetProgress(bot->GetGUID());     // a parked bot is not "stuck"
        return true;
    }
    return false;
}

// Progress tracking, a scripted event's end, the route-history row.
bool BotQuestMgr::TickTrackProgress(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    TrackProgress(bot, state, now);

    // A held scripted event's end signal, before anything below can leave the step.
    NoteScriptedEventEnd(bot, state);

    // The open route-history row (re-opened after a goal change / first tick).
    if (!state.Hist.Open)
        StampRouteEntry(bot, state);
    else
        TouchRouteHist(bot, state, now);
    return false;
}

// The action throttle.
bool BotQuestMgr::TickThrottle(QuestTick& tick)
{
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    uint32* const nextActionMs = tick.NextActionMs;
    if (state.LastRunMs && now - state.LastRunMs < ACTION_INTERVAL_MS)
    {
        if (nextActionMs)
            *nextActionMs = (state.LastRunMs + ACTION_INTERVAL_MS) | 1u;
        return true;
    }
    state.LastRunMs = now;
    if (nextActionMs)
        *nextActionMs = (now + ACTION_INTERVAL_MS) | 1u;
    return false;
}

// The quest objectives observed once per action tick.
bool BotQuestMgr::TickObserveObjectives(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotPerf::CountActed(BotPerf::Id::QuestUpdateBot);
    ObserveQuestObjectives(bot, state);
    return false;
}

// The instance hold and the finder hold freeze the route.
bool BotQuestMgr::TickInstanceHolds(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    if (TickLeaveInstance(bot, state, now))
        return true;

    // Inside an instance that is not this guide's map the route is frozen (see
    // `HoldsRouteInInstance`): the steps' guide points are world coordinates
    // that cannot be reached from here, so executing them walks the bot into
    // the instance wall while the watchdogs give the quests up, skip their
    // successors and push the persisted cursor past steps that were never
    // executed. The same call logs the hold's beginning and end.
    if (HoldsRouteInInstance(bot))
    {
        // The finder hold ends where the instance hold takes over, so no span is shifted twice.
        ReleaseFinderHold(bot, state, now, "instance_hold");
        // Deaths here are the instance's (a party bot pulled into a dungeon dies
        // to the dungeon's mobs), not this step's: the route is frozen and the
        // step below will be executed somewhere else, so its death count starts
        // clean when the hold ends.
        state.DeathCount = 0;
        state.OutmatchedDeaths = 0;
        state.EventRetreats = 0;
        return true;
    }

    // The Dungeon Finder owns the bot on a map the instance hold does not cover (queued on the world map, a
    // proposal, a pending seat): the step waits, and its clocks do not run.
    if (HoldsRouteForFinder(bot, state, now))
    {
        state.DeathCount = 0;
        state.OutmatchedDeaths = 0;
        state.EventRetreats = 0;
        return true;
    }
    return false;
}

// A route left by level, the cursor save, the quest log sweep.
bool BotQuestMgr::TickRouteBand(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A level gained (or set) mid-session can leave the route's band: the bot moves to the next band's guide now,
    // not at its next login.
    if (LeaveRouteOutOfBand(bot, state, now))
        return true;

    // Persist the cursor the previous ticks left behind (throttled; the guide
    // advances far faster than this on the pre-filter's bulk skips).
    MaybeSaveRouteCursor(bot, state, now);

    // The quest log holds what the *current* route can use. Giving slots back only by `FreeQuestLogSlot`
    // (while an accept is already being refused, one slot per accept) would leave the log full of quests no
    // step of the current guide names, the leftovers of every guide the bot has left. Sweep them on the
    // bot's own clock instead, so the log keeps the slots free and an accept does not have to pay for its own.
    if (!state.LastLogSweepMs || now - state.LastLogSweepMs >= LOG_SWEEP_INTERVAL_MS)
    {
        state.LastLogSweepMs = now;
        SweepUnwantedLogQuests(bot, state);
    }
    return false;
}

// Rows a teleport credited and rows the compiler proved dead are passed.
bool BotQuestMgr::TickPassDoneRows(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A route whose content is on another map: travel there first (a portal or a
    // boat) and only then execute its steps. The trip owns the bot until it lands,
    // so nothing below runs while it is active.
    // No step ever runs on a map other than the route's: a bot moved off
    // the route's map (a teleport, a death, a finished continent) takes the same
    // trip / abandon path a freshly selected off-map route does.
    // A step-point gameobject use whose spell teleported the bot off the route's
    // map (the allied DK Death Gate): the use is done once its credit
    // landed, so the step ends before the off-map check below can abandon it.
    if (state.GoUseBefore >= 0 && state.Route && state.Step < state.Route->Steps.size())
        if (uint32 const q = state.Route->Steps[state.Step].QuestId)
            if (bot->GetQuestStatus(q) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, q) > state.GoUseBefore)
            {
                InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, q, "credited").UInt("gameobject", state.GoUseEntry).Emit();
                Advance(bot, state);
            }

    // The same for an objective step whose credit came with a teleport off its map: the
    // Mechagon teleporter (area trigger 6) casts 312593 to Stormwind and credits
    // quest 58146 on entry. The step is done, so it must not send the bot back to map 2268.
    // A kill row is done the same way once its own objective is full: the use spell that gives a kill credit can
    // teleport its user off the row's map. So is a talk row whose pick teleports the bot, and an accept row whose quest
    // the server already put in the log on another map than its giver's.
    // A run of such rows is passed in one tick: the trip to the next one's map must not be planned in between.
    for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported(); ++guard)
    {
        BotGuideStep const& step = state.Route->Steps[state.Step];
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        if (!(step.QuestId && stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap)
            && (((step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Accept) && IsStepSatisfied(bot, step, step.QuestId))
                || ((step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Talk)
                    && StepOwnObjectiveFull(bot, step, step.QuestId)))))
            break;
        state.EvDoneWhy = "left_map_with_it";
        Advance(bot, state);
    }

    // A step the offline compiler proved dead (`bot_guide_step_defect`: its quest, its starter or its
    // ender cannot exist in this world data) is passed before any travel, search or interaction. No ledger row and
    // no FailStep: the defect is the data's, not this run's. A bound row stays with its group's own loop.
    if (!bot->IsBeingTeleported())
    {
        for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size(); ++guard)
        {
            BotGuideStep const& step = state.Route->Steps[state.Step];
            bool viaGiver = false;
            BotGuideStepDefect const* defect = DeadStepDefect(*state.Route, state.Step, viaGiver);
            if (!defect)
                break;
            BotEvent ev("Guide", "step", "skipped");
            ev.Bot(bot).Str("guide", state.Route->Key).UInt("step", state.Step).UInt("zygor_step", step.Order)
                .Str("action", ActionName(step.Action)).UInt("quest", viaGiver ? defect->QuestId : step.QuestId).Str("kind", defect->Kind)
                .Str("detail", defect->Detail).Bool("via_giver", viaGiver);
            if (viaGiver)
                ev.UInt("giver", step.NpcId);
            ev.Emit();
            Advance(bot, state);
        }
    }
    return false;
}

// The mechanic skip's carry back.
bool BotQuestMgr::TickMechanicSkipReturn(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A bot the mechanic skip set down at a quest's ender is carried back once the quest is turned in.
    if (!bot->IsBeingTeleported() && MechanicSkipReturn(bot, state))
        return true;
    return false;
}

// The step's `|next` jumps and the off-map `|only if` skip.
bool BotQuestMgr::TickStepJumps(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // The step's Zygor `|next` jumps, before any trip to the step's map: a jump that fires on entry
    // (the Chromie Time era dispatch) moves the cursor before the bot travels to a step it leaves at once.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        ApplyStepJumps(bot, state);

    SkipOffMapOnlyFalse(bot, state);
    return false;
}

// A take-off from a transport before off-map travel.
bool BotQuestMgr::TickTransportTakeOff(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A bot aboard a transport the boarding driver owns whose step lies on another map takes off before the
    // route-map travel below plans from the moving deck (the same take-off the step driver runs, DriveTransportBoard's
    // pre-route call); a take-off spline in flight holds the tick until it ends.
    if (state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported() && (bot->GetTransport() || state.Board.LeftMs))
    {
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        bool const offMap = bot->GetTransport() && stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap);
        if ((offMap || state.Board.LeftMs) && DriveTransportBoard(bot, state, state.Route->Steps[state.Step], /*leaveOnly*/ true))
            return true;
    }
    return false;
}

// Off-map rows already rewarded or given up are passed; the route-map trip is armed.
bool BotQuestMgr::TickPassOffMapRows(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // An off-map row whose quest the bot has already been rewarded for (the intro skip's Dalaran rows on map
    // 2731) is passed by the satisfied-step seek before a trip to its map is armed: the router cannot reach that map, and
    // the seek below runs only after the trip's first leg has already stopped the bot.
    // The rows an `|only if` excludes can end on another such row, so the seek runs until it passes nothing.
    for (uint32 round = 0; round < 8 && !state.RouteTravelActive && state.Route && state.Step < state.Route->Steps.size()
        && !bot->IsBeingTeleported(); ++round)
    {
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        uint32 const workQuest = RowWorkQuest(state.Route, state.Step);
        if (stepMap == BotGuideRoute::MAP_UNKNOWN || OnStepMap(bot, stepMap) || !workQuest || !bot->IsQuestRewarded(workQuest))
            break;
        uint32 const skipped = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP);
        if (!skipped)
            break;
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
            .UInt("n", skipped).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("before", "route_travel").Emit();
        SkipOffMapOnlyFalse(bot, state);
    }

    // A trip is never armed for a row the route will not work: a quest given up this pass, or a dungeon or raid
    // quest whose row lies in an instance the bot is not running.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        if (uint32 const passed = SkipInstanceContentRows(bot, state))
        {
            BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
                .UInt("n", passed).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("before", "route_travel_given_up").Emit();
            SkipOffMapOnlyFalse(bot, state);
        }

    if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        !state.RouteTravelActive && state.Route && stepMap != BotGuideRoute::MAP_UNKNOWN
        && !OnStepMap(bot, stepMap) && !bot->IsBeingTeleported() && !QuestNpcBesideBot(bot, state.Route->Steps[state.Step]))
    {
        state.RouteTravelActive = true;
        state.RouteTravelLogMs = 0;
    }
    return false;
}

// The route-map trip and its target layer.
bool BotQuestMgr::TickRouteTravel(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A route-travel leg is travelling - the target layer answers what catches the bot.
    if (state.RouteTravelActive && RunTargetLayer(bot, state, nullptr))
    {
        state.RestExit = "target layer";
        return true;
    }

    if (state.RouteTravelActive && UpdateRouteTravel(bot, state, now))
    {
        state.RestExit = "travel";
        return true;
    }
    return false;
}

// Pet-action credits, the self-buff outcome, the satisfied-step seek.
bool BotQuestMgr::TickSkipSatisfied(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // Seek the cursor past the parts of the route this bot has already done. Every
    // restart re-selects the route from its first step, so without this the bot
    // walks hundreds of yards to each finished step - or to a quest it is not
    // even on - just to find out on arrival that there is nothing to do there.
    // The credits the pet actions of a possessed unit earned, one line per objective (also the last one,
    // which completes the quest and lets the skip pass below move the cursor on).
    TrackPetActionCredits(bot, state);

    // A self-buff use's outcome (its aura on the bot, or not) before the skip pass reads the aura.
    NoteSelfBuffAura(bot, state);

    if (uint32 skipped = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP))
    {
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
            .UInt("n", skipped).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Emit();
        // The seek can land on the other faction's off-map row (the Midnight intro's Orgrimmar
        // Liadrin talk after an Alliance bot's 88719 accept); the map check below would start the trip to it
        // before the step's own `|only if` is read, and the skip above is not run again while that trip is active.
        SkipOffMapOnlyFalse(bot, state);
        // The other faction's rows can end on a row this bot has already done (the Horde `accept 78713`
        // after the Alliance 81930 rows, for a bot on the Isle of Dorn): the seek runs again before the map check arms
        // a trip to it.
        for (uint32 round = 0; round < 8; ++round)
        {
            uint32 const more = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP);
            if (!more)
                break;
            BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
                .UInt("n", more).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("after", "only_false").Emit();
            SkipOffMapOnlyFalse(bot, state);
        }
    }

    // On a carry row without the aura it is carried by (lost in a fight or a death), the cursor goes back for it.
    if (state.Route)
        TakeCarryAuraAgain(bot, state, state.Step);
    return false;
}

// The step-open event once per step change.
bool BotQuestMgr::TickOpenStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // The step the bot works on now, written once each time it changes (advance, skip, rewind, stage, resume).
    if (state.Route && state.Step < state.Route->Steps.size() && (state.EvRoute != state.Route || state.EvStep != state.Step))
    {
        BotGuideStep const& cur = state.Route->Steps[state.Step];
        // A flight leg launched for the step the bot left is not flown on to a target the new step does not want
        // (TryFlyTo keeps a launched leg against every other target until it lands): it is released, and a leg to the new step
        // takes its place in the air. It is kept when the new step's point
        // lies within STEP_LEG_KEEP_YD of the leg's target, or of the previous step's point (the same destination - a
        // routed trip's fly hop goes to a point on the way, 100-3000 yd short of the step's point); a step without a point
        // ends it. A direct leg's target lies within 13 yd of its step's point (the NPC's live position, a kill spawn),
        // the next row of one step_order shares its point.
        {
            constexpr float STEP_LEG_KEEP_YD = 40.0f;
            float lx = 0.0f, ly = 0.0f;
            if (sBotTravelMgr->LaunchedFlightTarget(bot, lx, ly))
            {
                auto within = [&](BotGuideStep const& s, float x, float y)
                {
                    return s.HasWorldCoordinate && std::hypot(s.WorldX - x, s.WorldY - y) <= STEP_LEG_KEEP_YD;
                };
                BotGuideStep const* prev = state.EvRoute == state.Route && state.EvStep < state.Route->Steps.size()
                    ? &state.Route->Steps[state.EvStep] : nullptr;
                bool const keep = within(cur, lx, ly) || (prev && prev->HasWorldCoordinate && within(cur, prev->WorldX, prev->WorldY));
                if (!keep)
                    sBotTravelMgr->ReleaseFlightLeg(bot, state.EvWhy ? state.EvWhy : "step_change");
            }
        }
        // A step change no named close covered ends the previous attempt as interrupted.
        CloseAttemptEvent(state, "interrupted", state.EvWhy ? state.EvWhy : "superseded");
        state.EvWhy = nullptr;
        // The island recovery is once per visit of a step; a step entered again (a rewind, a stage) has it again.
        state.IslandRecoverStep = UINT32_MAX;
        state.KillSpawnWaitStep = UINT32_MAX;
        state.ClickChoice.Clear();
        state.GossipChoice.Clear();
        state.ClickCreditUntilMs = 0;
        state.UnreachableSkipStep = UINT32_MAX;
        state.UnreachableSkipped.clear();
        state.ObjectiveReachCache.clear();
        state.ReboardStep = UINT32_MAX;
        state.ReboardClicks = 0;
        state.ReboardClickMs = 0;
        {
            int64 const at = ActEdgeBegin(state);
            ActSnap(state.Act, state.Act.Attempt);
            state.EvAttemptId = sBotEventLog->OpenAttempt(at, { bot->GetGUID().GetCounter(), state.Route->Key, state.Step, cur.Order,
                ActionName(cur.Action), cur.QuestId }, TakeOpenHint(bot->GetGUID().GetCounter()), cur.NpcId, cur.GameObjectId, cur.ItemId);
            state.Act.Attempt.Open = state.EvAttemptId != 0;
            ActEdgeEnd(state, at);
        }
        BotEvent ev("Guide", "step", "open");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route->Key).UInt("step", state.Step).UInt("zygor_step", cur.Order)
            .Str("action", ActionName(cur.Action)).UInt("quest_id", cur.QuestId).Int("objective", cur.ObjectiveIndex)
            .UInt("npc_id", cur.NpcId).Str("npc_name", cur.NpcName).UInt("gameobject_id", cur.GameObjectId).UInt("item_id", cur.ItemId)
            .Int("from_step", state.EvRoute == state.Route && state.EvStep != UINT32_MAX ? int64(state.EvStep) : -1);
        if (cur.HasMapId)
            ev.UInt("step_map", cur.MapId);
        if (cur.HasWorldCoordinate)
            ev.Real("step_x", cur.WorldX).Real("step_y", cur.WorldY);
        state.EvDoneWhy = nullptr;
        state.GotoFloorCache = State::GotoFloor{};   // DoGoto's walk floor is the open step's
        // What a kill step can see the moment it opens - the bot's phase list and the alive objectives
        // its own (phase-scoped) grid search finds within 45 yd - so a step that walks off to its guide point
        // tells "not in the bot's phases" (an empty or short list) from "none alive in reach" (count 0).
        if (cur.Action == BotGuideAction::Kill || cur.Action == BotGuideAction::Mob)
        {
            constexpr float KILL_OPEN_REACH = 45.0f;
            std::string alivePerEntry = "[";
            for (uint32 entry : cur.NpcEntries())
            {
                std::list<Creature*> near;
                bot->GetCreatureListWithEntryInGrid(near, entry, KILL_OPEN_REACH);
                uint32 alive = 0;
                for (Creature* creature : near)
                    if (creature->IsAlive())
                        ++alive;
                if (alivePerEntry.size() > 1)
                    alivePerEntry += ',';
                alivePerEntry += Trinity::StringFormat("{{\"entry\":{},\"alive\":{}}}", entry, alive);
            }
            alivePerEntry += ']';
            ev.Json("alive_within_reach", alivePerEntry).UInt("reach_yd", uint32(KILL_OPEN_REACH))
                .Str("phases", PhasingHandler::FormatPhases(bot->GetPhaseShift()));
        }
        ev.Emit();
        state.EvRoute = state.Route;
        state.EvStep = state.Step;
        state.EvStepOpenMs = now;
    }
    return false;
}

// The route's end: rewind, the next guide, reselect or park.
bool BotQuestMgr::TickRouteEnd(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    if (state.Step >= state.Route->Steps.size())
    {
        CloseAttemptEvent(state, "interrupted", "route_end");
        // The route ended but a quest it started may still be open (its
        // turn-in timed out earlier, or an objective was unsupported). Rewind
        // to the earliest unresolved quest instead of giving up on it.
        // A step's `|next "<guide>"` jump moved the cursor here; the guide it names is the successor
        // (Zygor leaves the guide at once, so no rewind to the guide's other open quests).
        std::string const jumpGuide = std::move(state.JumpGuide);
        state.JumpGuide.clear();
        if (jumpGuide.empty() && (RetryDeadlyQuest(bot, state, 1) || RewindToUnfinishedQuest(bot, state)))
            return true;

        // The prey goal has its own order of guides; with none left its controller takes over.
        if (sBotMgr->GetBotGoal(bot) == BotGoal::Prey)
        {
            BotGuideRoute const* next = PreyUnlockRoute(bot);
            TouchRouteHist(bot, state, now);
            WriteRouteExit(bot->GetGUID(), state, "next_chain", next ? next->Key : "");
            if (next && next != state.Route)
            {
                EnterRoute(bot, state, next);
                SaveRouteCursor(bot, state);
                GuideEv("selection", "selected", bot, state).Str("guide", next->Key).UInt("steps", next->Steps.size())
                    .Str("via", "prey_unlock").Emit();
            }
            else
                state.Finished = true;
            return true;
        }

        // The guide ran to its end. Follow Zygor's `next` chain to the next
        // guide instead of idling, then keep questing.
        if (state.RouteTransitions < MAX_ROUTE_TRANSITIONS)
        {
            std::vector<std::string> const deadly = DeadlyRoutes(state, bot->GetLevel());
            BotGuideRoute const* next = sBotGuideMgr->GetNextRoute(bot, state.Route->Key, &deadly,
                jumpGuide.empty() ? nullptr : &jumpGuide);
            auto const refusedKey = [&](BotGuideRoute const* r)
            {
                return r && std::find(state.RefusedRoutes.begin(), state.RefusedRoutes.end(), r->Key) != state.RefusedRoutes.end();
            };
            if (refusedKey(next))
                next = nullptr;   // the chain must not walk back into a guide travel refused

            // Cross-map: the chain may name a guide on another continent (Swamp of
            // Sorrows -> Winterspring, Blasted Lands -> Hellfire Peninsula). A
            // portal or a boat can carry the bot there, and then the guide is
            // playable - so that guide is what the chain means, and the trip is
            // part of the transition. Only when no mode crosses is `GetNextRoute`'s
            // on-map successor used, as before. Both judge the guide by its start
            // map (its first located step), so a guide that opens on the bot's map
            // is walked from there, not travelled to.
            // The Chromie Time choice GetNextRoute made comes before the chain's successor, wherever that starts; with
            // `Bot.ChromieTime.Expansion` off the chain's Chromie Time successor is not taken either.
            bool const chromieChoice = next && next->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY;
            if (BotGuideRoute const* offMap = chromieChoice ? nullptr : jumpGuide.empty()
                    ? sBotGuideMgr->GetNextRouteRaw(state.Route->Key, sBotGuideMgr->FactionOf(bot))
                    : sBotGuideMgr->GetJumpRouteRaw(jumpGuide, sBotGuideMgr->FactionOf(bot)))
            {
                uint32 const offMapStart = BotGuideMgr::StartMapFor(bot, *offMap);
                if (!refusedKey(offMap) && !(offMap->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY && !sBotMgr->GetChromieTimePolicyExpansion())
                    && offMap->Source == sBotGuideMgr->BotGuideSource(bot)
                    && offMapStart != BotGuideRoute::MAP_UNKNOWN && offMapStart != bot->GetMapId()
                    && RouterReachesRouteMap(bot, offMap, 0, offMapStart)
                    && std::find(deadly.begin(), deadly.end(), offMap->Key) == deadly.end()
                    && !BotGuideMgr::OpeningPrerequisiteBlock(bot, *offMap)
                    && sBotGuideMgr->GuideValidOrLog(bot, offMap->Key)
                    // A mostly-dead successor GetNextRoute replaced with a non-dead guide stays replaced.
                    && !(sBotGuideMgr->IsGuideDead(offMap->Key) && next && !sBotGuideMgr->IsGuideDead(next->Key)))
                    next = offMap;
            }

            if (next)
            {
                ++state.RouteTransitions;
                std::string const nextKey = next->Key;
                uint32 const nextSteps = uint32(next->Steps.size());
                uint32 const nextMap = BotGuideMgr::StartMapFor(bot, *next);
                TouchRouteHist(bot, state, now);
                WriteRouteExit(bot->GetGUID(), state, "next_chain", nextKey);
                EnterRoute(bot, state, next);
                // A guide entered through the chain or a step jump is the guide's own successor, even a
                // side guide (Chromie Time -> the Dragonflight intro): the cursor says so, and a relog keeps it.
                state.RouteChained = true;
                SaveRouteCursor(bot, state);
                GuideEv("selection", "selected", bot, state).Str("guide", nextKey).UInt("steps", nextSteps).Str("via", "next_guide")
                    .Bool("travelling", state.RouteTravelActive).UInt("next_map", nextMap)
                    .Str("jump", jumpGuide.empty() ? "" : (jumpGuide == nextKey ? "taken" : "not_taken")).Str("jump_guide", jumpGuide).Emit();
                return true;
            }
        }

        // No successor: re-select a level-appropriate guide other than the ones
        // already finished, bounded by the same transition cap.
        if (state.RouteTransitions < MAX_ROUTE_TRANSITIONS)
        {
            if (std::find(state.FinishedRoutes.begin(), state.FinishedRoutes.end(), state.Route->Key) == state.FinishedRoutes.end())
                state.FinishedRoutes.push_back(state.Route->Key);

            std::vector<std::string> excludedNext = state.FinishedRoutes;
            excludedNext.insert(excludedNext.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
            if (BotGuideRoute const* replacement = SelectRouteFor(bot, state, excludedNext))
            {
                ++state.RouteTransitions;
                std::string const leftKey = state.Route->Key;
                std::string const newKey = replacement->Key;
                uint32 const newSteps = uint32(replacement->Steps.size());
                TouchRouteHist(bot, state, now);
                WriteRouteExit(bot->GetGUID(), state, "reselect", newKey);
                EnterRoute(bot, state, replacement);
                GuideEv("selection", "selected", bot, state).Str("guide", newKey).UInt("steps", newSteps).Str("via", "reselect_no_successor")
                    .Str("left", leftKey).Bool("travelling", state.RouteTravelActive).Emit();
                return true;
            }

            GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "parking").Str("why", "no_successor_none_fits")
                .UInt("level", bot->GetLevel()).Emit();
        }

        TouchRouteHist(bot, state, now);
        WriteRouteExit(bot->GetGUID(), state, "park", "");
        state.Finished = true;
        StopCombat(bot, state);
        GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "finished").Emit();
        return true;
    }
    return false;
}

// The step's own map; the tick's step is bound.
bool BotQuestMgr::TickBindStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // No step runs on a map other than its own, whichever path moved
    // the cursor here - a travel reselect, the satisfied-step seek, the guide
    // chain. Its coordinates would be read on the bot's map (a map-0
    // point flown to on map 870 lies off the continent, into fatigue); the trip to
    // the step's map starts on the next tick instead.
    if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap) && !QuestNpcBesideBot(bot, state.Route->Steps[state.Step]))
    {
        if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        {
            state.RouteTravelActive = true;
            state.RouteTravelLogMs = 0;
        }
        state.RestExit = "travel";
        return true;
    }

    tick.Step = &state.Route->Steps[state.Step];
    BotGuideStep const& step = *tick.Step;

    // Remember the quest the current step belongs to. `use` steps carry no
    // quest id, but they follow the `accept` of the quest they belong to, so
    // this lets DoUse resolve the objective to use the item on.
    if (step.QuestId)
        state.CurrentQuest = step.QuestId;

    // A use row with nothing left to use its item for hands the cursor to the rows of its group that are still open,
    // before it walks to its point or its own short interaction budget runs against the group's shared clock.
    if (IsBoundUseRowSpent(bot, step))
    {
        uint32 const before = state.Step;
        NextBoundRow(bot, state);
        if (state.Step != before)
            return true;
    }
    return false;
}

// Objective progress refreshes the step's budgets.
bool BotQuestMgr::TickObjectiveWatch(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Objective progress watchdog: a multi-target step (e.g. eight vineyard
    // fires) may legitimately take longer than its budget but must not be
    // abandoned while it is still advancing. When the quest's stored objective
    // total grows, refresh the step budget and the quest retry budget.
    //
    // The watched quest is the one the step *works on*, not only the one it
    // literally carries: Zygor puts the quest id on the `collect`/`objective`
    // line, never on the `kill` or `use` that feeds it, and those credit
    // `ResolveStepQuest`'s quest. Without this a `kill` with no quest id of its
    // own refreshed nothing while it credited kills - which is also what the
    // death counter below reads as "this step is still advancing, do not give
    // up on it".
    tick.ObjectiveLeg = step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
        || step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Objective
        || step.Action == BotGuideAction::Complete || step.Action == BotGuideAction::Use
        || step.Action == BotGuideAction::Cast || step.Action == BotGuideAction::Click;
    bool const objectiveLeg = tick.ObjectiveLeg;
    uint32 const watchedQuest = step.QuestId ? step.QuestId
        : (objectiveLeg ? ResolveStepQuest(state, step) : 0);
    if (watchedQuest)
    {
        // A `collect` of an item that is no objective of the quest advances by the items in the bags.
        int32 const progress = GetQuestObjectiveTotal(bot, watchedQuest)
            + (IsCollectSourceItemStep(step) ? int32(bot->GetItemCount(step.ItemId, true)) : 0);
        if (state.ProgressQuestId != watchedQuest)
        {
            state.ProgressQuestId = watchedQuest;
            state.ProgressData = progress;
        }
        else if (progress > state.ProgressData)
        {
            state.ProgressData = progress;
            state.LastObjectiveCreditMs = now;
            // The credit of a spell click made with a cast time lands here, a few ticks after the click.
            constexpr uint32 CLICK_CAST_CREDIT_MS = 3000;
            if (state.SpellClickCastQuest == watchedQuest && getMSTimeDiff(state.SpellClickCastMs, now) < CLICK_CAST_CREDIT_MS)
            {
                InteractEv("click", bot, state, state.SpellClickCastEntry, state.SpellClickCastGuid, watchedQuest, "credited")
                    .Str("kind", "spell_click").Int("total_to", GetQuestObjectiveTotal(bot, watchedQuest)).Emit();
                state.SpellClickCastQuest = 0;
            }
            // A credit ends a bound row's wait/idle state (the next wait is a new one).
            state.BoundWaitStep = UINT32_MAX;
            state.BoundWrapGroup = UINT32_MAX;
            state.BoundIdleRows = 0;
            state.BoundShortTurns = 0;
            state.BoundPauseUntilMs = 0;
            RefreshStepBudget(state, now);
            state.RetryCount = 0;
            state.HazardAvoidCount = 0;
            state.DeathCount = 0;
            state.OutmatchedDeaths = 0;
            state.EventRetreats = 0;
        }
        else
            state.ProgressData = progress;
    }
    return false;
}

// An outmatched fight or repeated deaths give the step up.
bool BotQuestMgr::TickDeathGiveUps(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    bool const objectiveLeg = tick.ObjectiveLeg;
    if (!bot->IsInCombat() && RetryDeadlyQuest(bot, state, DEADLY_RETRY_LEVELS))
        return true;
    // A step that keeps killing the bot cannot be executed by it: the corpse-recovery
    // layer revives the bot at full health a few seconds later, so without this the
    // deaths themselves keep the step's watchdog fed and the route never moves. The
    // way out is the watchdog's own - an objective quest step hands its quest to the
    // triage ledger and the route stops running that quest's steps; a step that only
    // carries the bot somewhere is skipped. The counter is cleared by objective
    // progress above and by Advance, so only deaths that bought no progress count.
    bool const eventLost = state.EventRetreats
        && (state.EventRetreats + state.DeathCount >= EVENT_LOST_GIVEUP_COUNT || state.DeathCount >= DEATH_GIVEUP_COUNT);
    // The bot dies on the way to the giver of a quest it does not have yet.
    auto const untaken = [&](uint32 questId)
    {
        return step.Action == BotGuideAction::Accept && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_NONE;
    };
    if (state.OutmatchedDeaths >= OUTMATCHED_GIVEUP_COUNT || eventLost)
    {
        uint32 const questId = ResolveStepQuest(state, step);
        std::string const detail = eventLost ? Trinity::StringFormat("lost the step's event {} time(s) ({} retreats, {} deaths) with no "
            "progress", state.EventRetreats + state.DeathCount, state.EventRetreats, state.DeathCount)
            : Trinity::StringFormat("died {} time(s) to {} (entry {}), which kept {:.0f}% of its health; "
            "a solo fight against it is lost", state.OutmatchedDeaths, state.OutmatchedName, state.OutmatchedEntry,
            state.OutmatchedHpPct);
        // Another creature credits the same objective: the bot hunts that one and keeps the quest.
        if (!eventLost && objectiveLeg && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE
            && AvoidOutmatchedCreature(bot, state, questId))
        {
            StopCombat(bot, state);
            GuideEv("quest", "target_avoided", bot, state).UInt("quest", questId).UInt("entry", state.OutmatchedEntry)
                .UInt("others", state.OutmatchedOthers.size()).Str("detail", detail).Emit();
            state.LayerHints = BotTargetHints();
            state.OutmatchedDeaths = 0;
            state.EventRetreats = 0;
            state.DeathCount = 0;
            return true;
        }
        // The row that starts a lost event can be a talk row.
        if ((objectiveLeg || eventLost) && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            // A lost fight stays lost on a retry: the quest is left for this route pass and the
            // bot stops fighting its target.
            bool const recorded = RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_OUTMATCHED, detail);
            StopCombat(bot, state);
            GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_OBJECTIVE_OUTMATCHED)
                .Str("then", "skip_quest").Bool("recorded", recorded).Str("detail", detail).Emit();
            state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_OBJECTIVE_OUTMATCHED, uint8(bot->GetLevel()) });
            LeaveGivenUpQuest(bot, state, questId);
            return true;
        }
        if (untaken(questId) && GiveUpDeadlyQuest(bot, state, questId, PROBLEM_OBJECTIVE_OUTMATCHED, detail))
            return true;
        FailStep(bot, state, questId, PROBLEM_OBJECTIVE_OUTMATCHED, detail);
        return true;
    }

    if (state.DeathCount >= DEATH_GIVEUP_COUNT)
    {
        // The relog retry first; then a quest no later one needs is left until the bot is stronger, and another stops the bot.
        uint32 const questId = ResolveStepQuest(state, step);
        std::string const detail = "died " + std::to_string(state.DeathCount) + " time(s) at this step ("
            + ActionName(step.Action) + "), no progress";

        if (objectiveLeg && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            RecordProblem(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
            if (GiveUpDeadlyQuest(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail))
                return true;
        }
        else if (untaken(questId) && GiveUpDeadlyQuest(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail))
            return true;
        FailStep(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
        return true;
    }
    return false;
}

// The interaction clock, the hazard count, an untaken ride's drop row.
bool BotQuestMgr::TickInteractWatchdog(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Watchdog: a step that cannot be executed (unsupported objective, missing
    // NPC, client scene, ...) must not stall the whole route. This is checked
    // *before* hazard avoidance: resting the step budget on every hazard would
    // otherwise let a bot that re-enters an effect reset its own watchdog and
    // never advance (the Northshire Vineyards fire is exactly such a trap).
    //
    // The step's budget is its *interaction* one:
    // `StepInteractionTimeout` (all of it tunable at runtime, `.reload config`, in seconds), read here and
    // by the phase hand-over's log. The walk to the step's target is charged to
    // the travel clock below instead.
    tick.TravelTimeout = ConfigSecondsToMs(sBotConfig->Questing.TravelTimeout);
    uint32 const timeout = StepInteractionTimeout(bot, step);

    // The interaction clock of the step's two budgets (see State::BudgetPhase):
    // the ticks the action did not ask to walk are what this bounds, so a distant
    // target no longer spends it walking (that is the travel clock's job, checked
    // at the end of the tick where the action's own answer is known).
    // Minus the target layer's open fight or rest (its time is the layer's, not the step's).
    uint32 const interactCharged = state.ChargedMs(State::BudgetPhase::Interact, now)
        - std::min(state.ChargedMs(State::BudgetPhase::Interact, now), state.OpenLayerHoldMs(now, LAYER_HOLD_UNCHARGED_MAX_MS));

    if (state.Phase == State::BudgetPhase::Interact && state.BudgetStartedMs && interactCharged > timeout)
    {
        AbandonSpentStep(bot, state, step, timeout, /*travel*/ false);
        return true;
    }

    // A step that repeatedly drives the bot into a ground hazard is not going
    // to complete; skip it rather than oscillating forever.
    if (state.HazardAvoidCount >= 5)
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "ground_hazard").Emit();
        Advance(bot, state);
        return true;
    }

    // A `|notravel` row whose quest's nearest earlier row is a ride (`|invehicle`, or a click on a spellclick
    // vehicle) is where that ride drops a player (`Fly with Wrathion |outvehicle |goto ... |notravel`). A bot that is
    // not seated did not take the ride: the row is satisfied and passed without travel, whatever the quest's status.
    if (IsUntakenRideDropRow(bot, state.Route, state.Step, step))
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "ride_drop_not_seated").UInt("quest", step.QuestId).Emit();
        BOT_QUEST_DIAG(bot, state, "`|notravel` row is the drop point of a ride the bot did not take; passing it without travel");
        state.EvDoneWhy = "ride_drop_not_seated";
        Advance(bot, state);
        return true;
    }
    return false;
}

// Ground hazard avoidance.
bool BotQuestMgr::TickHazards(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // Ground hazards (standing fires, etc.) take precedence over the current
    // step, and over a cast in flight: a channelled quest item
    // or hearthstone (up to 10 s) must not keep the bot standing in the effect, so
    // AvoidHazards cancels the cast once it has a threat and an escape point. A
    // casting bot with no hazard falls through to the wait below.
    if (AvoidHazards(bot, state))
    {
        state.RestExit = "hazard";
        return true;
    }
    return false;
}

// A cast under way: the tick waits it out, and a rest window it belongs to stays held.
bool BotQuestMgr::HoldForCast(Player* bot, State& state, uint32 now)
{
    if (!BotTravelMgr::WaitsOutCast(bot))
        return false;

    // The Recuperate cast itself is "casting" - it must keep the hold fresh,
    // or the gate (which this return precedes) goes stale 750 ms into the rest.
    // A `rest mana` window compares mana (100 without a pool), any other health.
    float const restResource = state.RestLastMana
        ? (bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f) : bot->GetHealthPct();
    // A `rest ready` window stays held while the bot is not ready, or still channels / sits
    // (the rotation's cancel_channel rule needs `resting` true to stand it up).
    bool const restHeld = state.RestReady
        ? (!sBotRotationMgr->IsReadyForCombat(bot) || RestAuraUp(bot))
        : restResource < state.RestLine;
    if (state.RestActive && state.Step == state.RestStep && !bot->IsInCombat() && restHeld)
    {
        state.RestHeldMs = now;
        return true;
    }
    state.RestExit = "casting";
    return true;
}

// The quest tick's layers for a goal without a guide route: the stages that read no guide step, then the fight layer.
bool BotQuestMgr::UpdateGoalLayers(Player* bot, GoalWork const& work, uint32* nextActionMs)
{
    uint32 const now = getMSTime();
    State& state = StateFor(bot->GetGUID());
    if (state.Route)
    {
        if (state.CursorDirty)
            SaveRouteCursor(bot, state);
        state.Route = nullptr;
        state.Step = 0;
        state.Started = false;      // a return to questing resumes the saved cursor
        state.HasMoveTarget = false;
    }

    // In a fight the bot's combat hazard layer runs before the goal.
    QuestTick tick{ bot, state, now, nextActionMs };
    if (TickTeleportAndTrace(tick) || TickForcedRest(tick) || TickTripClockAndAlive(tick) || TickMovieOrFlight(tick)
        || TickThrottle(tick) || (!bot->IsInCombat() && TickHazards(tick)) || HoldForCast(bot, state, now))
        return true;

    state.RestExit = "goal action";
    sBotTargetMgr->Sample(bot, state.Layer);
    if (work.StandsGround)
    {
        if (state.RetreatActive)
            state.HasMoveTarget = false;
        state.RetreatActive = false;
    }
    else if (!state.Layer.Leaving && RetreatFromFight(bot, state))
        return true;

    state.Goal = &work;
    bool const held = RunTargetLayer(bot, state, nullptr);
    state.Goal = nullptr;
    return held;
}

uint32 BotQuestMgr::PreyCreditWanted(Player* bot)
{
    uint32 const now = getMSTime() | 1;
    State& state = StateFor(bot->GetGUID());
    // The quest's own open objective for the credit, whatever else the quest still asks for
    auto const isOpen = [bot](uint32 questId, QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_MONSTER && !bot->IsQuestObjectiveComplete(questId, objective.ID);
    };
    if (state.PreyQuest)
    {
        Quest const* asking = bot->GetQuestStatus(state.PreyQuest) == QUEST_STATUS_INCOMPLETE ? sObjectMgr->GetQuestTemplate(state.PreyQuest) : nullptr;
        bool const wanted = asking && std::ranges::any_of(asking->GetObjectives(), [&](QuestObjective const& objective)
            { return uint32(objective.ObjectID) == state.PreyCredit && isOpen(state.PreyQuest, objective); });
        if (wanted || sPreyHuntMgr->HasActiveHunt(bot))
            return state.PreyCredit;

        GuideEv("quest", "prey_hunt_end", bot, state).UInt("quest", state.PreyQuest).Emit();
        state.PreyQuest = 0;
        state.PreyCredit = 0;
        sBotPreyMgr->StopBot(bot->GetGUID());
        return 0;
    }

    if (!state.Route || state.Step >= state.Route->Steps.size() || (state.PreyAskAgainMs && int32(state.PreyAskAgainMs - now) > 0))
        return 0;

    BotGuideStep const& step = state.Route->Steps[state.Step];
    Quest const* quest = step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
    if (!quest)
        return 0;

    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (!isOpen(step.QuestId, objective) || !sPreyHuntMgr->IsHuntKillCredit(objective.ObjectID))
            continue;

        state.PreyQuest = step.QuestId;
        state.PreyCredit = objective.ObjectID;
        GuideEv("quest", "prey_hunt", bot, state).UInt("quest", state.PreyQuest).UInt("credit", state.PreyCredit).Emit();
        return state.PreyCredit;
    }
    return 0;
}

BotGuideRoute const* BotQuestMgr::PreyUnlockRoute(Player* bot)
{
    if (sPreyHuntMgr->HasActiveHunt(bot))
        return nullptr;
    uint8 const faction = sBotGuideMgr->FactionOf(bot);
    if (!PreyHuntMgr::IsUnlocked(bot))
        return sBotGuideMgr->GetRouteByKey(PREY_UNLOCK_GUIDE, faction);
    if (PreyHuntMgr::IsCampaignComplete(bot))
        return nullptr;
    for (char const* key : MIDNIGHT_CAMPAIGN_GUIDES)
        if (BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(key, faction))
        {
            auto const last = std::find_if(route->Steps.rbegin(), route->Steps.rend(),
                [](BotGuideStep const& step) { return step.Action == BotGuideAction::TurnIn && step.QuestId; });
            if (last == route->Steps.rend() || bot->IsQuestRewarded(last->QuestId))
                continue;
            // The quest that leads into a chapter is taken from the first guide, at Lor'themar.
            if (BotGuideMgr::OpeningPrerequisiteBlock(bot, *route))
                return sBotGuideMgr->GetRouteByKey(MIDNIGHT_CAMPAIGN_GUIDES.front(), faction);
            return route;
        }
    return nullptr;
}

void BotQuestMgr::PostponePreyCredit(Player* bot)
{
    static constexpr uint32 PREY_ASK_AGAIN_MS = 10 * MINUTE * IN_MILLISECONDS;

    State& state = StateFor(bot->GetGUID());
    GuideEv("quest", "prey_hunt_none", bot, state).UInt("quest", state.PreyQuest).UInt("retry_s", PREY_ASK_AGAIN_MS / IN_MILLISECONDS).Emit();
    state.PreyQuest = 0;
    state.PreyCredit = 0;
    state.PreyAskAgainMs = (getMSTime() + PREY_ASK_AGAIN_MS) | 1;
    sBotPreyMgr->StopBot(bot->GetGUID());
}

// Whether the channel in flight is the one the first gossip hello of a pair started, and lets the bot walk.
static bool WalksThroughPairChannel(Player const* bot, bool pairHello)
{
    Spell const* channel = pairHello ? bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) : nullptr;
    return channel && channel->GetSpellInfo()->IsMoveAllowedChannel() && !bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
}

// A possessed unit, a held pull, a bobber, a cast in flight, the vendor's summon.
bool BotQuestMgr::TickChannelHolds(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // A Zygor `|petaction N` step is played with the unit the bot possesses (the Eye of Acherus for 12641):
    // the body stays, the unit flies to the step's point and fires its pet-bar slot. Ahead of the cast gate below:
    // the possession is the body's channel (51852 stays CURRENT_CHANNELED_SPELL while the Eye is possessed), which
    // that gate would wait out forever.
    if (DrivePossessedUnit(bot, state, step))
        return true;

    // A `click` whose use spell holds the bot in a channel it pulls out of by walking away: ahead of the cast gate
    // below, which would wait the channel out.
    if (WalkOutOfHeldPull(bot, state, step))
        return true;

    // A fishing cast's bobber splashes while its channel runs: ahead of the cast gate below, which would wait the
    // channel out and let the fish escape.
    if (UseSplashedBobber(bot, state, step))
        return true;

    // The channel the first hello of a pair started runs while the bot walks to the second creature.
    if (WalksThroughPairChannel(bot, state.PairHello))
        return false;

    // Otherwise a cast or channel in flight must not be disturbed by this
    // controller: a spell with the Movement interrupt flag - the hearthstone the
    // travel executor starts, and the guide's quest-item use - is cancelled the moment the caster starts moving, so the walk below
    // has to wait the cast out (at most 10 s for the hearthstone).
    if (HoldForCast(bot, state, now))
        return true;
    // The critical vendor trip's yak summon owns the bot until its vendor is seated or the trip ends: the target
    // layer's approach lane and the step's travel and action, which dismount a walking bot, wait for it.
    if (sBotVendorMgr->IsSummoning(bot) && sBotVendorMgr->Update(bot))
    {
        RefreshStepBudget(state, now);
        state.RestExit = "vendor visit";
        return true;
    }
    return false;
}

// The step action's label and the self-buff keep-up.
bool BotQuestMgr::TickSelfBuffKeepUp(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    state.RestExit = "step action";

    // The aura an earlier self-buff use row of this quest put up is kept up on the quest's later rows
    // (a death, a relog or a rewind lands past the use row), before the row - or a walk, or a fight - acts.
    if (KeepSelfBuffUp(bot, state, step))
    {
        state.RestExit = "self-buff keep-up";
        return true;
    }
    return false;
}

// The retreat and the target layer.
bool BotQuestMgr::TickFightLayer(QuestTick& tick)
{
    constexpr float BOON_ELITE_SEARCH_YD = 100.0f;
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // A fight that is going badly is broken off here, before any step action can
    // re-engage it: the bot walks out of the pack it cannot
    // beat, and comes back once it is out of the fight and back on its feet. A
    // fire underfoot is the more immediate danger, so this runs after hazard
    // avoidance - and before every step action, which is what keeps the step
    // from walking the bot back into the mobs it is running from.
    sBotTargetMgr->Sample(bot, state.Layer);
    // grab_and_go's leaving phase is its own walk away (and its own `fight_back`) - and a cursor that
    // just advanced off a grab_and_go step is the target layer's to decide this tick (it starts the leaving when
    // an attacker is on), not a retreat's.
    bool const grabAdvanced = state.Layer.Situation == BotSituation::GrabAndGo && !state.Layer.GrabHeld
        && TargetHintKey(state, &step) != state.Layer.SituationStep;
    // A bot caught short of its vehicle on the approach lane runs for the seat instead.
    if (!state.Layer.Leaving && !grabAdvanced && !state.Layer.LaneRunForVehicle && RetreatFromFight(bot, state))
        return true;

    // The target layer owns every fight - the attackers, the party's, whatever stands in
    // the way and the step's own objectives (the step names them to it). The step action runs only
    // on a tick it yields.
    // A fight, rest or approach hold it holds the tick for is not charged to the step's interaction clock.
    // The loot a lock key cast opened is taken before the layer starts the next fight, as a client autoloots it.
    TakeClickCastLoot(bot, state, step);
    // The quest's `|invehicle` leg just before a kill row boarded the vehicle its creatures are fought from. A bot that lost
    // the vehicle (a logout, a server restart, a death) boards it again before the hunt picks a creature to fight on foot;
    // one that left it itself was done with it.
    if ((step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob) && !bot->GetVehicle() && bot->IsAlive()
        && !bot->IsInCombat() && !state.SelfLeftVehicle)
        if (uint32 const questId = ResolveStepQuest(state, step); questId && VehicleLegBefore(state, questId)
            && !StepOwnObjectiveFull(bot, step, questId) && ReboardQuestVehicle(bot, state, step, questId))
        {
            DropHunt(bot, state, "reboard");
            return true;
        }
    // No kill counts while the row's sequenced objective waits for an open one ahead of it: the row of that objective, when
    // the route has passed it, is run first.
    if ((step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob) && step.QuestId && step.ObjectiveIndex >= 1
        && !bot->IsInCombat() && bot->IsAlive() && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                own && !bot->IsQuestObjectiveCompletable(step.QuestId, own->ID)
                && RewindUncreditedStep(bot, state, step.QuestId, "objective_blocked"))
            {
                DropHunt(bot, state, "objective_blocked");
                return true;
            }
    // The object that strengthens the bot is taken before the walk to an elite objective brings its fight.
    if ((step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob) && step.NpcId && !bot->IsInCombat() && bot->IsAlive())
        if (uint32 const questId = ResolveStepQuest(state, step); questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            if (Creature* const elite = bot->FindNearestCreature(step.NpcId, BOON_ELITE_SEARCH_YD, true))
                if (TakeBoonBeforeElite(bot, state, elite, questId))
                    return true;

    bool const layerHeld = RunTargetLayer(bot, state, &step);
    // Nor is a fight the layer leaves to end by itself (a pet's) while a talk row stands and waits for it.
    bool const talkWaitsFight = !layerHeld && step.Action == BotGuideAction::Talk && step.QuestId && bot->IsInCombat() && !bot->isMoving();
    NoteLayerHold(bot, state, now, (layerHeld && state.LayerFightOrRest) || talkWaitsFight);
    if (layerHeld)
        return true;
    return false;
}

// A taxi flight a talk row's spell click started.
bool BotQuestMgr::TickTaxiHold(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // The taxi flight a `talk` row's spell click started (RideTaxiClick) carries the bot: the row holds, plans
    // no trip and spends no step budget until it lands, as a player sits the flight out.
    if (bot->IsInFlight() && !state.Trip.Mode && state.TaxiClickRoute == state.Route && state.TaxiClickStep == state.Step)
    {
        if (!state.TaxiHoldLogged)
            GuideEv("step", "hold", bot, state).Str("kind", "taxi_flight").UInt("npc_id", step.NpcId)
                .UInt("taxi_path_dest", bot->m_taxi.GetTaxiDestination()).Emit();
        state.TaxiClickFlown = true;
        state.TaxiHoldLogged = true;
        RefreshStepBudget(state, now);
        state.RestExit = "taxi flight";
        return true;
    }
    return false;
}

// The step's entry diagnostic.
bool BotQuestMgr::TickEnterStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    DiagEnterStep(bot, state, step);
    return false;
}

// A controlled vehicle, a `use` row's vehicle, an `|invehicle` leg.
bool BotQuestMgr::TickVehicleLegs(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // Zygor's `|invehicle`: the guide expects a vehicle or a
    // client scene to carry the bot (`Begin the Mind Vision |invehicle`,
    // `Begin Flying to Suramar |invehicle`). The framework drives no vehicle and
    // runs no scene, so the leg is not walked - it is skipped. Walking a leg the
    // guide meant to be ridden is what spent a whole travel budget on a point the
    // bot never had to reach (the Cape vision chain's 1 868 yd walk is the worst
    // case). The step's own action cannot complete it either, so it is advanced
    // past like a satisfied one rather than entered.
    // A vehicle the bot controls (its seat charms it: Crowley's Horse 35231 for 14212) carries
    // the bot to every later step: the bot drives it to the step's point - a player steers it -
    // and leaves it there, as a player clicks "leave vehicle" on arrival.
    if (!step.InVehicle && DriveControlledVehicle(bot, state, step))
        return true;

    // A `use` row whose spell is a spellclick vehicle's own (Horseman's Call 52362 of the Acherus Deathcharger
    // 28782 - the Alliance copy of 12687 has no `|invehicle` row before it) boards that vehicle first, as a player does.
    if (!step.InVehicle && step.Action == BotGuideAction::Use && !step.ItemId && step.SpellId && !bot->GetVehicle()
        && DriveVehicleLeg(bot, state, step, step.SpellId))
        return true;
    if (!step.InVehicle && step.Action == BotGuideAction::Use && !step.ItemId && bot->GetVehicle()
        && LeaveUncontrolledRide(bot, state, step.QuestId ? step.QuestId : state.CurrentQuest))
        return true;

    if (step.InVehicle)
    {
        // A quest vehicle the bot can board the way a player does - right-clicking a
        // creature whose npc_spellclick_spells row (and its conditions) accept this bot,
        // Crowley's Horse 44427 for 14212 - is ridden: the leg holds while the bot is
        // seated and casts the vehicle's own spells at the quest's targets. Only a leg
        // with no such vehicle (a client scene) is skipped.
        if (DriveVehicleLeg(bot, state, step))
            return true;

        // A leg whose point has a spellclick vehicle spawned by it (the Havenshire horses 28605-28607 at
        // 12680's stable) is walked to when the bot is not there yet - a bot back from the graveyard found no horse in
        // reach and skipped the leg, then stopped on the next row with no vehicle. A leg with no such spawn (a client
        // scene) is still skipped, not walked.
        if (VehicleLegPointHasSpellClickSpawn(bot, step))
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            uint32 const legQuest = step.QuestId ? step.QuestId : state.CurrentQuest;
            if (legQuest && bot->GetQuestStatus(legQuest) == QUEST_STATUS_INCOMPLETE && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && bot->GetDistance(x, y, z) > BOT_VEHICLE_PICK_RANGE * 0.5f)
            {
                StartStepTravel(bot, state, step);
                if (UpdateTravelPlan(bot, state))
                    return true;
                BOT_QUEST_DIAG(bot, state, "walking to the `|invehicle` leg's point: its spellclick vehicles are spawned there",
                    std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
                MoveToArriving(bot, state, x, y, z, BOT_ARRIVE_RANGE, /*allowFly*/ false);
                return true;
            }
        }

        BOT_QUEST_DIAG(bot, state, "guide marks this leg `|invehicle`: a vehicle/scene the framework cannot drive, skipping");
        Advance(bot, state);
        return true;
    }
    return false;
}

// The step's `|only if` and `|future`.
bool BotQuestMgr::TickStepConditions(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // Zygor's `|only if` / `|future`, once per step entry. A false `only` expression skips
    // the step like the `|invehicle` leg above; an unknown atom counts as true (the step still runs).
    // `|future`: the step acts although its quest is not in the log (IsStepSatisfied reads HasFuture).
    if ((step.HasOnly || step.HasFuture) && (state.CondCheckedRoute != state.Route || state.CondCheckedStep != state.Step))
    {
        state.CondCheckedRoute = state.Route;
        state.CondCheckedStep = state.Step;
        if (step.HasOnly)
        {
            std::string failing;
            if (!EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, true, nullptr, &failing))
            {
                BOT_QUEST_DIAG(bot, state, "cond only=false skip", failing);
                BotGuideCondMaybeLogCounters();
                // A bound row that does not apply to this bot hands over to a row of its
                // group that does; only a group none of whose rows applies is left.
                if (step.Bound)
                {
                    uint32 const before = state.Step;
                    NextBoundRow(bot, state);
                    if (state.Step != before)
                        return true;
                    uint32 first = 0, end = 0;
                    BoundGroupRange(state, state.Step, first, end);
                    while (state.Route && state.Step < end && state.Step < state.Route->Steps.size())
                        Advance(bot, state);
                    return true;
                }
                Advance(bot, state);
                return true;
            }
        }
        if (step.HasFuture && step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE && !bot->IsQuestRewarded(step.QuestId))
            BOT_QUEST_DIAG(bot, state, "cond future: quest not in log, acting anyway");
        BotGuideCondMaybeLogCounters();
    }
    return false;
}

// A row whose quest starts by entering its area: the bot walks to the row's point, where the area gives the quest.
bool BotQuestMgr::TickTaskQuestArea(QuestTick& tick)
{
    constexpr uint32 TASK_AREA_WAIT_MS = 15 * IN_MILLISECONDS;
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    if (!AwaitsTaskQuestArea(bot, step))
        return false;

    if (state.TaskAreaStep != state.Step)
    {
        state.TaskAreaStep = state.Step;
        state.TaskAreaWaitMs = 0;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;
    if (bot->GetExactDist2d(x, y) > BOT_ARRIVE_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking into the area that starts quest " + std::to_string(step.QuestId));
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    if (!state.TaskAreaWaitMs)
        state.TaskAreaWaitMs = tick.Now;
    if (getMSTimeDiff(state.TaskAreaWaitMs, tick.Now) < TASK_AREA_WAIT_MS)
        return true;

    BOT_QUEST_DIAG(bot, state, "the area did not start quest " + std::to_string(step.QuestId) + "; passing the row");
    state.TaskAreaStep = UINT32_MAX;
    Advance(bot, state);
    return true;
}

// A row of a quest given up as instance content.
bool BotQuestMgr::TickInstanceContent(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // A row of a quest this pass gave up as instance content plans no trip to its point: its own rows are passed as
    // a unit, and a quest-less row of the same guide step (the `collect` line of a dungeon boss's `kill`, the `talk`
    // beside its turn-in) is that quest's work too and is passed with it.
    if (step.QuestId)
    {
        if (auto const itr = state.GivenUpQuests.find(step.QuestId);
            itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_INSTANCE_CONTENT)
        {
            AdvancePastQuest(bot, state, step.QuestId, "given_up");
            return true;
        }
        if (!state.GivenUpQuests.count(step.QuestId))
            if (uint32 const instanceMap = RowInstanceMap(bot, state.Route, state.Step))
            {
                GiveUpInstanceContent(bot, state, step.QuestId, instanceMap, "row_target");
                AdvancePastQuest(bot, state, step.QuestId, "given_up");
                return true;
            }
    }
    else if (IsInstanceContentSubRow(state))
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", PROBLEM_INSTANCE_CONTENT).Emit();
        ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "given_up");
        Advance(bot, state);
        return true;
    }
    return false;
}

// The step's travel: exits, boarding, walk-in, the trip, a vendor visit.
bool BotQuestMgr::TickStepTravel(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Start the routed trip to the step's travel target: the same place the
    // step-entry diagnostic above reports the guide point from. A cast in
    // progress (a hop's spell, a mount) must not be cancelled by the step's own
    // action (a walk, an attack) in the same tick.
    if (DriveTeleportObjectExit(bot, state))
        return true;
    // A target aboard a transport is reached by flying onto it, and left by flying off.
    if (DriveTransportBoard(bot, state, step))
        return true;
    if (RewindToWalkInChain(bot, state, step))
        return true;
    if (WaitsForStepGround(bot, state, step))
    {
        state.RestExit = "step ground";
        return true;
    }
    if (WalkInFirst(bot, state, step))
    {
        state.RestExit = "walk in";
        return true;
    }
    // The disguise the step (or an earlier row of its quest) waits for is put on before the walk, where the extra
    // action button is given: the walk to the point crosses what the disguise hides the bot from.
    if (step.QuestId && CastOverrideSpellForAura(bot, state, step))
        return true;
    if (FlyCreditCourse(bot, state, step))
    {
        state.RestExit = "ring course";
        return true;
    }
    StartStepTravel(bot, state, step);

    if (BotTravelMgr::WaitsOutCast(bot) && !WalksThroughPairChannel(bot, state.PairHello))
        return true;

    // Between guide steps (and right after a turn-in, whose next tick lands
    // here) a friendly vendor near the route is visited when the bot has repair / sell work.
    // The visit is judged against where the bot is going: the routed hop's walk
    // destination (an edge hop's start), else the step's own point on this map.
    Position heading;
    bool haveHeading = false;
    if (state.Trip.Mode && state.Trip.HopIndex < state.Trip.Hops.size())
    {
        BotRouterHop const& h = state.Trip.Hops[state.Trip.HopIndex];
        BotRouterPos const& p = (h.Kind == "walk" || h.Kind == "fly") ? h.Dst : h.Src;
        if (p.Map == bot->GetMapId())
        {
            heading.Relocate(p.X, p.Y, p.Z);
            haveHeading = true;
        }
    }
    else if (step.Action == BotGuideAction::Accept && AcceptStarterSpawnHolds(bot, state))
    {
        heading.Relocate(state.AcceptStarterSpawnX, state.AcceptStarterSpawnY, state.AcceptStarterSpawnZ);
        haveHeading = true;
    }
    else if (step.HasCoordinate() && step.HasMapId && step.MapId == bot->GetMapId())
    {
        heading.Relocate(step.WorldX, step.WorldY, bot->GetPositionZ());
        haveHeading = true;
    }
    if (sBotVendorMgr->Update(bot, haveHeading ? &heading : nullptr))
    {
        // The vendor trip (walk, walk-out, hearthstone) owns the bot: it spends no step budget.
        RefreshStepBudget(state, now);
        state.RestExit = "vendor visit";
        return true;
    }

    // A routed trip owns the bot's movement: the step's own action would walk the
    // bot away from the hop it is heading to and, once a flight has started,
    // cannot be allowed to run at all. Checked after StartStepTravel above, which
    // is what arms the trip.
    // A `use` row whose creature is already in the item spell's reach ends the step's walk there and acts, as
    // a player uses the item once the target is in range. The row's point need not be standable: Cup of Elune Bunny
    // 35381's row resolves inside the font's model, 6 yd under the platform the bunny stands on, so the walk hop never
    // arrives (OnTargetFloor) and its watchdog failed the step 1 yd from the bunny.
    if (state.Trip.Mode && !state.Trip.ForRoute && !state.CrossMapActive && state.Trip.HopIndex < state.Trip.Hops.size()
        && state.Trip.Hops[state.Trip.HopIndex].Kind == "walk")
        if (Creature const* inReach = UseStepCreatureInReach(bot, state, step))
        {
            CloseTripEvent(bot, state, "arrived", Trinity::StringFormat("use target {} (entry {}) in the item spell's reach at {:.1f} yd",
                inReach->GetName(), inReach->GetEntry(), bot->GetDistance(inReach)));
            ClearTravelPlan(state);
            state.HasMoveTarget = false;
        }
    // A `click` row whose object the approach lane planner already chose ends the step's walk to the guide point: the
    // click walks to that object by the lane the target layer clears. A guide point between scattered objects is
    // otherwise walked back to after every fight, away from the object the click would use. A pick only a flight
    // reaches keeps the trip, which flies to it. So does a stall trip: the walk that would start over is the one that stalled.
    if (step.Action == BotGuideAction::Click && state.Trip.Mode && !state.Trip.Stall && !state.Trip.ForRoute && !state.CrossMapActive
        && state.Trip.HopIndex < state.Trip.Hops.size() && state.Trip.Hops[state.Trip.HopIndex].Kind == "walk")
        if (ObjectGuid const planned = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); planned.IsGameObject())
            if (GameObject const* pick = ObjectAccessor::GetGameObject(*bot, planned); pick && pick->isSpawned()
                && !pick->IsInvisibleDueToDespawn(bot) && bot->GetDistance(pick) <= BOT_CLICK_PICK_TRIP_END_YD
                && !WalkCannotReachClick(bot, pick) && (step.NoTravel || step.ForceWalk || !ClickOffIsland(bot, pick, state.Trip)))
            {
                CloseTripEvent(bot, state, "arrived", Trinity::StringFormat("click object {} (entry {}) chosen by the approach at {:.1f} yd",
                    pick->GetName(), pick->GetEntry(), bot->GetDistance(pick)));
                ClearTravelPlan(state);
                state.HasMoveTarget = false;
            }
    if (UpdateTravelPlan(bot, state))
        return true;
    return false;
}

// Loot, a given-up quest, a done bound group, a target above the bot.
bool BotQuestMgr::TickStepGates(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    bool const objectiveLeg = tick.ObjectiveLeg;
    // Whatever landed the killing blow, its corpse is looted here: a `collect`
    // step kills the drop source of its item objective just like a `kill` step.
    LootKilledTarget(bot, state);

    // A quest this route already gave up on (see the timeout path above) is not entered again:
    // its steps are skipped as a unit, which is what keeps a data gap from costing the route.
    if (step.QuestId && state.GivenUpQuests.count(step.QuestId))
    {
        AdvancePastQuest(bot, state, step.QuestId);
        return true;
    }

    // A bound row is done by its step's complete condition (or a finished quest) and
    // by nothing else; the whole group is stepped past at once.
    if (step.Bound && IsBoundStepDone(bot, step) && !IsBoardingVehicleLeg(bot, state, step) && !IsRetakingCarryAura(bot, state))
    {
        AdvancePastBoundGroup(bot, state);
        return true;
    }

    // A step whose *targets* the core resolves above this bot is refused here,
    // before the walk-in and the first attack: the death
    // counter below stays the last resort for everything that actually reaches
    // combat. Route-content selection can only see a guide's band, and
    // the guides are zone-wide (one 10..30 band for all of Duskwood), so a
    // per-step answer is the only place the *fight* can be judged before it
    // happens.
    if (objectiveLeg && RefuseTargetAboveBot(bot, state, step))
        return true;
    return false;
}

// The interaction phase, the jump hold, the scripted event.
bool BotQuestMgr::TickInteractPhase(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // The index the travel-clock check after the action belongs to: every cursor
    // move (`Advance`, a rewind, a guide transition) restarts the step's clocks,
    // so a step the action already moved past cannot be abandoned by the check.
    tick.StepIndex = state.Step;

    // The tick's action decides the step's phase: this call
    // says "the bot is in position, so the interaction clock runs", and the walk
    // each action issues through `WalkToTarget` moves the charge back to the
    // travel clock. Every action therefore either walked this tick (travel) or
    // did not (interaction) - no action has to remember to say which, and the
    // tick that finally reaches the target is an interaction tick, which is what
    // keeps the arrival from being skipped by the travel budget.
    BeginInteractPhase(state, now);

    // While a bound row's handler runs, an `Advance` it asks for (a hint reached, a
    // target not found) stays inside the step's group - see Advance.
    state.BoundGuard = step.Bound;

    // A step whose only completion is its entry jumps (`Choose an Expansion |complete false`) holds
    // until one fires (ApplyStepJumps, each tick); the step's own watchdog still runs.
    if (IsJumpHeldStep(state))
    {
        state.BoundGuard = false;
        if (state.JumpHoldRoute != state.Route || state.JumpHoldOrder != step.Order)
        {
            state.JumpHoldRoute = state.Route;
            state.JumpHoldOrder = step.Order;
            GuideEv("step", "hold", bot, state).Str("kind", "jump_hold").Str("guide", state.Route->Key).UInt("zygor_step", step.Order)
                .Int("timeline", int32(bot->m_activePlayerData->UiChromieTimeExpansionID)).Emit();
        }
        state.RestExit = "jump hold";
        return true;
    }

    // A scripted-event step is started and held by its executor; the switch below is its act phase.
    if (step.HasScriptedEvent() && DoScriptedEvent(bot, state, step))
        return true;
    if (HoldIdleBoundGroup(bot, state, step))
    {
        state.BoundGuard = false;
        state.RestExit = "bound group idle";
        return true;
    }
    return false;
}

// A talk/target line naming several ids acts on the nearest.
bool BotQuestMgr::TickNarrowTarget(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    BotGuideStep const& step = *tick.Step;
    // A talk/target line naming several `##ids` acts on the nearest living one of them.
    tick.ActStep = &step;
    if ((step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Target) && step.TargetIds.size() > 1)
    {
        // The creature the bot is on its way to click keeps the row while it can be clicked: the nearest entry changes
        // along the way to it, and each entry has a target of its own.
        Creature* const chosen = tick.BotState.ClickChoice.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, tick.BotState.ClickChoice);
        bool const keep = chosen && chosen->IsAlive() && bot->InSamePhase(chosen) && chosen->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK)
            && std::ranges::find(step.TargetIds, chosen->GetEntry()) != step.TargetIds.end()
            && std::ranges::find(tick.BotState.UsedClicks, chosen->GetGUID()) == tick.BotState.UsedClicks.end()
            && !SpellClickIsClosed(bot, chosen);
        Creature* nearest = keep ? chosen : nullptr;
        if (!keep)
            for (Creature* c : NearestOfEachEntry(bot, step.TargetIds, BOT_CREATURE_SEARCH_RANGE, true))
                if (c)
                    if (!nearest || bot->GetDistance(c) < bot->GetDistance(nearest))
                        nearest = c;
        BotGuideStep& narrowedStep = tick.NarrowedStep.emplace(step);
        narrowedStep.TargetIds.clear();
        if (nearest)
            narrowedStep.NpcId = nearest->GetEntry();
        tick.ActStep = &narrowedStep;
    }
    // A talk row whose NPC the world never spawns is its stand-in's: the nearest gossip creature of the same name at the
    // row's point (one character has a creature entry per quest phase, and the guides record different ones).
    else if (step.Action == BotGuideAction::Talk && step.NpcId && step.QuestId && step.HasCoordinate() && !CreatureEntryIsSpawned(step.NpcId))
    {
        constexpr float STAND_IN_YD = 15.0f;
        CreatureTemplate const* named = sObjectMgr->GetCreatureTemplate(step.NpcId);
        Creature* standIn = nullptr;
        if (named && !named->Name.empty())
        {
            std::list<Creature*> near;
            bot->GetCreatureListWithOptionsInGrid(near, BOT_CREATURE_SEARCH_RANGE, { .IsAlive = FindCreatureAliveState::Alive });
            for (Creature* c : near)
                if (c->IsGossip() && c->GetCreatureTemplate()->Name == named->Name && bot->InSamePhase(c)
                    && c->GetExactDist2d(step.WorldX, step.WorldY) <= STAND_IN_YD
                    && (!standIn || bot->GetDistance(c) < bot->GetDistance(standIn)))
                    standIn = c;
        }
        if (standIn)
        {
            BotGuideStep& narrowedStep = tick.NarrowedStep.emplace(step);
            narrowedStep.NpcId = standIn->GetEntry();
            tick.ActStep = &narrowedStep;
        }
    }
    return false;
}

// The step's action, timed by its QuestAct timer.
bool BotQuestMgr::TickStepAction(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    if (IsRetakingCarryAura(bot, state))
    {
        RetakeCarryAura(bot, state, *tick.ActStep);
        state.BoundGuard = false;
        return false;
    }
    {
    BotGuideStep const& step = *tick.ActStep;
    BotPerf::Id actTimer = BotPerf::Id::QuestActOther;
    switch (step.Action)
    {
        case BotGuideAction::Goto:     actTimer = BotPerf::Id::QuestActGoto; break;
        case BotGuideAction::Accept:   actTimer = BotPerf::Id::QuestActAccept; break;
        case BotGuideAction::TurnIn:   actTimer = BotPerf::Id::QuestActTurnIn; break;
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:      actTimer = BotPerf::Id::QuestActKill; break;
        case BotGuideAction::Collect:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete: actTimer = BotPerf::Id::QuestActHint; break;
        case BotGuideAction::Use:
        case BotGuideAction::Cast:     actTimer = BotPerf::Id::QuestActUse; break;
        case BotGuideAction::Click:    actTimer = BotPerf::Id::QuestActClick; break;
        default: break;
    }
    BotPerf::Scope const perfAct(actTimer);
    switch (step.Action)
    {
        case BotGuideAction::Goto:                                 DoGoto(bot, state, step); break;
        case BotGuideAction::Accept:                               DoAccept(bot, state, step); break;
        case BotGuideAction::TurnIn:                               DoTurnIn(bot, state, step); break;
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Objective:
            // The row's creature is a captive that an object's use frees: the row is that object's click.
            if (std::vector<uint32> cages = CaptiveObjects(bot, step); !cages.empty())
            {
                BotGuideStep freed = step;
                freed.Action = BotGuideAction::Click;
                freed.GameObjectId = cages.front();
                freed.TargetIds = cages.size() > 1 ? std::move(cages) : std::vector<uint32>();
                freed.NpcId = 0;
                DoClick(bot, state, freed);
            }
            else if (step.Action == BotGuideAction::Objective)
            {
                if (!CreditEmoteObjective(bot, state, step))
                    DoHint(bot, state, step);
            }
            else
                DoKill(bot, state, step);
            break;
        case BotGuideAction::Collect:
        case BotGuideAction::Complete:                             DoHint(bot, state, step); break;
        case BotGuideAction::Use:
        case BotGuideAction::Cast:                                 DoUse(bot, state, step); break;
        // Zygor's gameobject click (`click Kurzen Cage##4154`):
        // a step of its own, the compiler carries the object it names.
        case BotGuideAction::Click:                                DoClick(bot, state, step); break;
        case BotGuideAction::Home:                                 DoHome(bot, state, step); break;
        case BotGuideAction::Buy:                                  DoBuy(bot, state, step); break;
        case BotGuideAction::Target:
        case BotGuideAction::Talk:
            // The guide names a creature the world never spawns, and the thing a player interacts with there is a
            // gameobject of the same name (Mardum's "Jailer Cage": the guide's creature 103381, the world's goobers
            // 242987/242989/242990/244916): the player clicks the object, so the step is that object's click.
            if (step.NpcId && step.QuestId && !CreatureEntryIsSpawned(step.NpcId))
            {
                if (CreatureTemplate const* named = sObjectMgr->GetCreatureTemplate(step.NpcId))
                {
                    float px = 0.0f, py = 0.0f, pz = 0.0f;
                    if (!sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz))
                    {
                        px = bot->GetPositionX();
                        py = bot->GetPositionY();
                        pz = bot->GetPositionZ();
                    }
                    std::list<GameObject*> candidates;
                    bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, FindGameObjectOptions());
                    GameObject* alias = nullptr;
                    for (GameObject* candidate : candidates)
                        if (candidate->GetGOInfo()->name == named->Name && candidate->isSpawned() && bot->InSamePhase(candidate)
                            && (!alias || candidate->GetDistance(px, py, pz) < alias->GetDistance(px, py, pz)))
                            alias = candidate;
                    if (alias)
                    {
                        if (state.GameObjectTarget != alias->GetGUID())
                            InteractEv("click", bot, state, alias->GetEntry(), alias->GetGUID(), step.QuestId, "substituted_npc_without_spawn")
                                .UInt("npc_id", step.NpcId).Str("name", named->Name).Emit();
                        BotGuideStep aliased = step;
                        aliased.Action = BotGuideAction::Click;
                        aliased.GameObjectId = alias->GetEntry();
                        aliased.NpcId = 0;
                        aliased.Bound = false;
                        DoClick(bot, state, aliased);
                        break;
                    }
                }
            }

            if (step.Bound)
            {
                DoBoundTalk(bot, state, step);
                break;
            }
            // A `talk` leg carries no action of its own; it records the NPC the
            // following objective step has to interact with. A TALKTO objective
            // is credited here as well: the leg *is* the interaction the core
            // credits it on (`Player::TalkedToCreature`), and Zygor emits the talk
            // step for exactly that objective (`talk with Wrathion |q 66577/1`).
            // Chromie's "Select a timeline" (the Chromie Time guide's dispatch step): the bot picks its timeline there.
            if (step.NpcId && !step.QuestId && IsChromieTimeGossipOption(step.NpcId, step.GossipOptionId, step.GossipOptionText)
                && ChooseChromieTimeline(bot, state, step))
                break;      // walking to the NPC, retrying, or chose and advanced

            // A creature whose spell click sends a taxi (Scourge Gryphon 29501 up to Acherus) is clicked and
            // ridden; the row ends when the flight lands, so the arrival row after it is judged where the taxi set it down.
            if (step.NpcId && RideTaxiClick(bot, state, step))
                break;

            if (step.NpcId)
            {
                state.LastInteractNpcId = step.NpcId;

                if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId, &step))
                    break;      // walking to the NPC, or credited it

                if (CreditNpcGossipObjective(bot, state, step))
                    break;      // walking to the NPC, picking its scripted gossip, or credited it

                // The row's own `|gossip` option, picked when the NPC offers it to this bot.
                if (PickTalkStepGossipOption(bot, state, step))
                    break;      // walking to the NPC, selected the option (advanced), or waiting for its credit

                BOT_QUEST_DIAG(bot, state, "recorded interaction NPC " + std::to_string(step.NpcId)
                    + " for the next objective step");
            }
            else if (step.QuestId)
            {
                // A `talk` leg naming no NPC (Zygor `talk with Highlord Darion
                // Mograine |q 58902/1`): the interaction is the
                // scripted gossip option of the NPC standing at the step point, or
                // the quest's TALKTO objective.
                if (CreditGossipSelectObjective(bot, state, step))
                    break;
                if (CreditTalkToObjective(bot, state, step.QuestId))
                    break;
                if (CreditEmoteObjective(bot, state, step))
                    break;
                // An id-less talk line (`talk_unbound`) stops the bot.
                BOT_QUEST_DIAG(bot, state, "talk/target step without an npc id");
                FailStep(bot, state, step.QuestId, STOP_TALK_NO_NPC, "`" + step.NpcName
                    + "`: the step names no npc id and no gossip/TALKTO objective of the quest credited at its point");
                break;
            }
            else
            {
                // A talk row with no npc id and no quest whose guide step also holds a turnin or accept row is the
                // greeting of that row's NPC: the sibling row does the interaction, so the talk row advances to it.
                bool greetsSibling = false;
                if (state.Route)
                    for (BotGuideStep const& row : state.Route->Steps)
                        if (&row != &step && row.Order == step.Order
                            && (row.Action == BotGuideAction::TurnIn || row.Action == BotGuideAction::Accept))
                        {
                            greetsSibling = true;
                            break;
                        }
                if (!greetsSibling)
                {
                    BOT_QUEST_DIAG(bot, state, "talk/target step without an npc id");
                    FailStep(bot, state, 0, STOP_TALK_NO_NPC, "`" + step.NpcName + "`: the step names no npc id and no quest");
                    break;
                }
                BOT_QUEST_DIAG(bot, state, "talk row without an npc id or quest greets the NPC of its step's turnin/accept row; that row acts",
                    "`" + step.NpcName + "`");
            }
            Advance(bot, state);
            break;
        case BotGuideAction::Ding:                                 DoDing(bot, state, step); break;
        // Zygor's `|tip` text (the compile carries it on leveling guides too): words for
        // the player, nothing to execute - the line is read, not skipped on a defect.
        case BotGuideAction::Tip:
            BOT_QUEST_DIAG(bot, state, "tip line (text for the player, nothing to execute)");
            Advance(bot, state);
            break;
        default:
            BOT_QUEST_DIAG(bot, state, std::string("no handler for step action ") + ActionName(step.Action));
            FailStep(bot, state, 0, STOP_NO_HANDLER, std::string("the controller has no handler for step action `")
                + ActionName(step.Action) + "`");
            break;
    }
    }
    state.BoundGuard = false;
    return false;
}

// The travel clock, checked after the action.
bool BotQuestMgr::TickTravelClock(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // The travel clock of the step's two budgets, checked
    // *after* the action: only the action knows whether the walk this tick asked
    // for is the one that arrived, and a bot that arrives on the tick its walk
    // runs out of budget must get its interaction rather than a skip. An action
    // that walked again while the travel budget was already spent is the step
    // whose target this bot cannot reach - a data/pathing defect the ledger
    // records (PROBLEM_OBJECTIVE_UNREACHABLE) instead of the walk being
    // mistaken for an uncreditable objective. `Advance` (which every action that
    // ends a step calls) zeroes both clocks, so a step that already moved on
    // cannot be abandoned here.
    // The arrival (its own log line, Bot.Questing.Debug): the
    // action ran and did *not* ask to walk, so the approach just ended and the
    // step's interaction budget is what will be spent from here. A walking tick
    // ends with the phase on Travel instead, which just re-arms the line.
    if (state.Phase == State::BudgetPhase::Travel)
        state.TravelHandoverLogged = false;
    else
        LogTravelHandover(bot, state);

    uint32 const travelCharged = state.ChargedMs(State::BudgetPhase::Travel, getMSTime());

    if (state.Phase == State::BudgetPhase::Travel && state.BudgetStartedMs
        && state.Step == tick.StepIndex && state.Route && state.Step < state.Route->Steps.size()
        && travelCharged > tick.TravelTimeout)
    {
        AbandonSpentStep(bot, state, state.Route->Steps[state.Step], tick.TravelTimeout, /*travel*/ true);
        return true;
    }
    return false;
}
