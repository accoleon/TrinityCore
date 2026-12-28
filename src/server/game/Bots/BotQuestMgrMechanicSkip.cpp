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
// BotQuestMgr: objectives whose mechanic the bot does not play and the way past their rows.

#include "BotQuestMgr.h"
#include "AdventureMapPackets.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotHazardMgr.h"
#include "BotGuideCondition.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "ConditionMgr.h"
#include "ConversationDataStore.h"
#include "CriteriaHandler.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "GameObject.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "NPCPackets.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Vehicle.h"
#include "QuestDef.h"
#include "PreyHuntMgr.h"
#include "QuestPackets.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Util.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldQuestMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrActionsShared.h"

using namespace BotQuestDetail;

bool BotQuestMgr::DryStandPoint(Player* bot, State& state, float& x, float& y, float& z)
{
    if (!bot || !bot->GetMap())
        return false;
    // Points within a yard are one point (a guide point and the spawn it snaps to); a few are kept so a step that
    // alternates between two of them searches each once.
    constexpr float SAME_POINT_YD = 1.0f;
    constexpr size_t DRY_POINTS_KEPT = 4;
    State::DryPoint const* known = nullptr;
    for (State::DryPoint const& p : state.DryPoints)
        if (p.Map == bot->GetMapId() && std::fabs(p.RawZ - z) <= SAME_POINT_YD && std::hypot(p.RawX - x, p.RawY - y) <= SAME_POINT_YD)
        {
            known = &p;
            break;
        }
    if (!known)
    {
        State::DryPoint p;
        p.Map = bot->GetMapId();
        p.RawX = x;
        p.RawY = y;
        p.RawZ = z;
        BotHazard::LiquidContact const contact = BotHazard::GetLiquidContact(bot, x, y, z);
        if (contact.Contact && contact.Harmful)
        {
            BotHazard::LiquidExit const dry = BotHazard::FindDryPointNear(bot, x, y, z);
            p.Found = dry.Found;
            p.X = dry.X;
            p.Y = dry.Y;
            p.Z = dry.Z;
            GuideEv("step", "dry_point", bot, state).Bool("found", dry.Found).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
                .Real("x", x).Real("y", y).Real("z", z).Real("dry_x", dry.X).Real("dry_y", dry.Y).Real("dry_z", dry.Z)
                .Real("dry_yd", dry.Found ? std::hypot(dry.X - x, dry.Y - y) : 0.0f).Real("walk_yd", dry.Walk).UInt("tried", dry.Tried)
                .UInt("no_floor", dry.NoFloor).UInt("in_liquid", dry.InLiquid).UInt("no_walk", dry.NoWalk).Emit();
        }
        if (state.DryPoints.size() >= DRY_POINTS_KEPT)
            state.DryPoints.erase(state.DryPoints.begin());
        state.DryPoints.push_back(p);
        known = &state.DryPoints.back();
    }
    if (!known->Found)
        return false;
    // A bot already standing dry near the spot (a fight's hazard avoidance or the walk's end left it a few yards off,
    // on a rock the navmesh does not reach) waits where it stands: the wait needs a dry floor by the point, not that one.
    constexpr float DRY_STAND_SLACK_YD = 8.0f;
    if (bot->GetExactDist2d(known->X, known->Y) <= DRY_STAND_SLACK_YD && std::fabs(bot->GetPositionZ() - known->Z) <= 5.0f
        && !BotTravelMgr::InAir(bot) && !BotHazard::GetLiquidContact(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()).Contact)
    {
        x = bot->GetPositionX();
        y = bot->GetPositionY();
        z = bot->GetPositionZ();
        return true;
    }
    x = known->X;
    y = known->Y;
    z = known->Z;
    return true;
}

namespace
{
    // The island search budget of the mechanic skip's walk test: a pillar top or a ledge is searched whole.
    constexpr uint32 GLIDE_PATH_NODES = 4096;
    constexpr uint32 GLIDE_PATH_POLYS = 8192;

    /// Whether the navmesh carries the bot from where it stands to (x, y, z). A search that reached the end's polygon
    /// is a walk; one that ran out of nodes or stopped at an unloaded tile is not known, and counts as a walk (the
    /// router's own trip goes on as before).
    bool GlideWalkReaches(Player* bot, float x, float y, float z, std::string& why)
    {
        auto const search = [&]()
        {
            PathGenerator path(bot);
            return path.SearchLongPath(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()),
                G3D::Vector3(x, y, z), GLIDE_PATH_NODES, GLIDE_PATH_POLYS);
        };
        PathGenerator::LongPathResult r = search();
        // A search that ran into tiles the navmesh does not hold yet loads their grids (the mmap tile comes with the
        // grid) and runs once more, as the trip's island test does; an edge toward a loaded grid with no tile is a real edge.
        uint32 grids = 0;
        if (r.Ran && !r.Reached && r.UnloadedEdges && bot->IsInWorld())
        {
            constexpr uint32 GLIDE_RELOAD_MAX_GRIDS = 8;
            Map* map = bot->GetMap();
            for (PathGenerator::LongPathResult::UnloadedTile const& t : r.UnloadedTiles)
                if (grids < GLIDE_RELOAD_MAX_GRIDS && !map->IsGridLoaded(t.X, t.Y))
                {
                    map->LoadGrid(t.X, t.Y);
                    ++grids;
                }
            r = search();
            uint32 left = r.UnloadedEdges;
            for (PathGenerator::LongPathResult::UnloadedTile const& t : r.UnloadedTiles)
                if (map->IsGridLoaded(t.X, t.Y))
                    left -= std::min(left, t.Edges);
            r.UnloadedEdges = left;
        }
        why = Trinity::StringFormat("path search ran {} ok {} reached {} off_island {} searched {} out_of_nodes {} unloaded_edges {}"
            " grids_loaded {} fail {}", r.Ran, r.Ok, r.Reached, r.OffIsland(), r.Searched, r.OutOfNodes, r.UnloadedEdges, grids,
            r.Fail ? r.Fail : "none");
        // A near point the corridor search reaches can still be one the mover cannot: a pillar top joined to its foot by
        // polygons too steep to walk. Within the production path's reach its own path has to end at the point.
        constexpr float GLIDE_NEAR_YD = 100.0f;
        constexpr float GLIDE_PATH_END_YD = 5.0f;
        if (r.Reached && bot->GetExactDist2d(x, y) <= GLIDE_NEAR_YD)
        {
            PathGenerator near(bot);
            near.CalculatePath(x, y, z, false);
            G3D::Vector3 const& end = near.GetActualEndPosition();
            float const endYd = std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z));
            why += Trinity::StringFormat("; near path type {} end {:.1f} yd from the point", uint32(near.GetPathType()), endYd);
            if ((near.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) || endYd > GLIDE_PATH_END_YD)
                return false;
        }
        if (r.Reached)
            return true;
        // No polygon near either end (a pillar top the navmesh does not cover) is no walk either.
        if (r.Fail && std::string_view(r.Fail) == "no_poly")
            return false;
        return !r.OffIsland();
    }
}

bool BotQuestMgr::MechanicSkipObjectives(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId || !state.Route)
        return false;
    std::vector<QuestObjective const*> const open = UncreditableObjectives(bot, step.QuestId);
    if (open.empty())
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* own = step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    bool const ownOpen = own && std::ranges::find(open, own) != open.end();
    bool const turnIn = step.Action == BotGuideAction::TurnIn;
    // An objective row credits the quest's open uncreditable objectives; a talk, use, kill or click row only when its own objective is
    // one of them; a turn-in row when they are all the quest has left open (a sequenced one opens only after the rows
    // before the turn-in credited what it waits for).
    if (step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Use || step.Action == BotGuideAction::Buy
        || step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Click)
    {
        if (!ownOpen)
            return false;
        // The option the row names is the interaction; the skip is for one that was picked in vain.
        if (state.PaidGossipAttempts < BOT_PAID_GOSSIP_MAX_ATTEMPTS && StepGossipOptionGivesCredit(bot, step))
            return false;
    }
    else if (turnIn)
    {
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && objective.StorageIndex >= 0
                && !bot->IsQuestObjectiveComplete(step.QuestId, objective.ID) && std::ranges::find(open, &objective) == open.end())
                return false;
    }
    else if (step.Action != BotGuideAction::Objective)
        return false;

    // An objective a later row of the quest names (before its turn-in) is credited at that row's point.
    auto const laterRowNames = [&](QuestObjective const* objective)
    {
        if (turnIn)
            return false;
        for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
        {
            BotGuideStep const& later = state.Route->Steps[i];
            if (later.QuestId != step.QuestId)
                continue;
            if (later.Action == BotGuideAction::TurnIn)
                break;
            if (later.ObjectiveIndex >= 1 && GetGuideQuestObjective(quest, later.ObjectiveIndex) == objective)
                return true;
        }
        return false;
    };

    // The objective's own credit call, as the mechanic would make it: a kill of its creature, a talk to it, its criteria
    // tree's completion. A sequenced objective whose earlier objective is still open takes no credit; it is left to the
    // step's own path. A credit can open the next sequenced objective, so the pass repeats while one lands.
    bool credited = false;
    for (bool again = true; again;)
    {
        again = false;
        for (QuestObjective const* objective : open)
        {
            if (!(own && objective == own) && laterRowNames(objective))
                continue;
            uint32 const entry = uint32(objective->ObjectID);
            int32 const before = bot->GetQuestObjectiveData(*objective);
            bool const flag = objective->Type == QUEST_OBJECTIVE_AREA_TRIGGER_ENTER;   // stored as a flag, Amount 0
            if (flag ? bot->IsQuestObjectiveComplete(step.QuestId, objective->ID) : before >= objective->Amount)
                continue;
            switch (objective->Type)
            {
                case QUEST_OBJECTIVE_TALKTO:
                    for (int32 i = before; i < objective->Amount; ++i)
                        bot->TalkedToCreature(entry, ObjectGuid::Empty);
                    break;
                case QUEST_OBJECTIVE_CRITERIA_TREE:
                    bot->KillCreditCriteriaTreeObjective(*objective);
                    break;
                case QUEST_OBJECTIVE_AREA_TRIGGER_ENTER:
                    bot->UpdateQuestObjectiveProgress(QUEST_OBJECTIVE_AREA_TRIGGER_ENTER, objective->ObjectID, 1);
                    break;
                default:
                    for (int32 i = before; i < objective->Amount; ++i)
                        bot->KilledMonsterCredit(entry);
                    break;
            }
            int32 const after = bot->GetQuestObjectiveData(*objective);
            if (after <= before)
                continue;
            credited = true;
            again = true;
            std::string const missing = DescribeUncreditableObjective(*objective);
            GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", step.QuestId).Str("kind", "credit")
                .UInt("objective", objective->ID).UInt("objective_type", objective->Type)
                .UInt(objective->Type == QUEST_OBJECTIVE_CRITERIA_TREE ? "criteria_tree" : "creature", entry)
                .Int("from", before).Int("to", after).Int("required", objective->Amount)
                .Str("row", ActionName(step.Action)).Str("missing_credit", missing).Emit();
            RecordProblem(bot, state, step.QuestId, PROBLEM_MECHANIC_SKIP, "objective " + std::to_string(objective->ID)
                + " credited by the controller at the guide point: " + missing);
        }
    }
    if (!credited)
        return false;
    if (turnIn)
        return true;

    // The quest's ender stands where the skipped mechanic took a player (a glide onto a pillar top, a race's finish):
    // when no walk path reaches it from here, the bot is set down beside it as the mechanic's result, and is carried
    // back from there once the quest is turned in (MechanicSkipReturn).
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_COMPLETE)
        return true;
    uint32 const ender = sBotGuideMgr->GetQuestEnder(step.QuestId);
    BotCreatureSpawnPoint const* nearest = nullptr;
    if (ender)
        for (BotCreatureSpawnPoint const& point : GetCreatureSpawnPoints(ender))
            if (point.Map == bot->GetMapId() && (!nearest || bot->GetExactDist2d(point.X, point.Y) < bot->GetExactDist2d(nearest->X, nearest->Y)))
                nearest = &point;
    if (!nearest)
        return true;
    std::string why;
    if (GlideWalkReaches(bot, nearest->X, nearest->Y, nearest->Z, why))
        return true;

    if (!state.GlideQuest)
    {
        state.GlideMap = bot->GetMapId();
        state.GlideX = bot->GetPositionX();
        state.GlideY = bot->GetPositionY();
        state.GlideZ = bot->GetPositionZ();
    }
    state.GlideQuest = step.QuestId;
    GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", step.QuestId).Str("kind", "glide").UInt("ender", ender)
        .Real("from_x", state.GlideX).Real("from_y", state.GlideY).Real("from_z", state.GlideZ)
        .Real("to_x", nearest->X).Real("to_y", nearest->Y).Real("to_z", nearest->Z)
        .Real("yd", bot->GetExactDist(nearest->X, nearest->Y, nearest->Z)).Str("walk", why).Emit();
    if (bot->isMoving())
        bot->StopMoving();
    bot->NearTeleportTo(nearest->X, nearest->Y, nearest->Z, bot->GetOrientation());
    return true;
}

bool BotQuestMgr::AwaitsQuestScriptCredit(Player* bot, State& state, BotGuideStep const& step)
{
    if (std::ranges::none_of(UncreditableObjectives(bot, step.QuestId), [](QuestObjective const* objective) { return QuestScriptMayCredit(*objective); }))
        return false;
    return AwaitsNextCredit(bot, state, step.QuestId);
}

bool BotQuestMgr::AwaitsNextCredit(Player* bot, State& state, uint32 questId)
{
    // How long the bot waits for the next credit of a scripted quest: the longest talk or scene of such a quest and the
    // press of its button, or the fight between two credits of an attack.
    constexpr uint32 QUEST_SCRIPT_CREDIT_WAIT_MS = 90 * IN_MILLISECONDS;

    uint32 const now = getMSTime();
    int32 const total = GetQuestObjectiveTotal(bot, questId);
    if (!state.ScriptCreditSinceMs || state.ScriptCreditStep != state.Step || state.ScriptCreditRoute != state.Route
        || state.ScriptCreditTotal != total)
    {
        state.ScriptCreditStep = state.Step;
        state.ScriptCreditRoute = state.Route;
        state.ScriptCreditTotal = total;
        state.ScriptCreditSinceMs = now ? now : 1;
    }
    return getMSTimeDiff(state.ScriptCreditSinceMs, now) < QUEST_SCRIPT_CREDIT_WAIT_MS;
}

bool BotQuestMgr::MechanicSkipRowObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId || step.ObjectiveIndex < 1 || !step.HasCoordinate())
        return false;
    QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
    if (!own)
        return false;
    std::vector<QuestObjective const*> const open = UncreditableObjectives(bot, step.QuestId);
    if (std::ranges::find(open, own) == open.end())
        return false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;
    if (!WithinStepArriveRadius(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
    {
        MoveTo(bot, state, x, y, z);
        return true;
    }
    return MechanicSkipObjectives(bot, state, step);
}

bool BotQuestMgr::MechanicSkipGlideToRow(Player* bot, State& state, BotGuideStep const& step, float x, float y, float z)
{
    if (!step.QuestId || !state.Route || step.Action != BotGuideAction::Objective || step.ObjectiveIndex < 1
        || bot->IsBeingTeleported() || bot->IsInCombat())
        return false;
    std::vector<QuestObjective const*> const open = UncreditableObjectives(bot, step.QuestId);
    QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
    if (!own || std::ranges::find(open, own) == open.end() || QuestScriptMayCredit(*own))
        return false;
    std::string why;
    if (GlideWalkReaches(bot, x, y, z, why))
        return false;

    // The quest's ender standing at the point is where the mechanic sets a player down (a pillar top over the
    // point's ground).
    constexpr float ENDER_AT_POINT_YD = 50.0f;
    float toX = x, toY = y, toZ = z;
    uint32 const ender = sBotGuideMgr->GetQuestEnder(step.QuestId);
    if (ender)
        for (BotCreatureSpawnPoint const& point : GetCreatureSpawnPoints(ender))
            if (point.Map == bot->GetMapId() && std::hypot(point.X - x, point.Y - y) <= ENDER_AT_POINT_YD)
            {
                toX = point.X;
                toY = point.Y;
                toZ = point.Z;
                break;
            }

    if (!state.GlideQuest)
    {
        state.GlideMap = bot->GetMapId();
        state.GlideX = bot->GetPositionX();
        state.GlideY = bot->GetPositionY();
        state.GlideZ = bot->GetPositionZ();
    }
    state.GlideQuest = step.QuestId;
    state.GlideStep = state.Step;
    state.GlideRoute = state.Route;
    GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", step.QuestId).Str("kind", "glide_to_point")
        .UInt("objective", own->ID).UInt("creature", uint32(own->ObjectID)).UInt("ender", ender)
        .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
        .Real("to_x", toX).Real("to_y", toY).Real("to_z", toZ).Real("yd", bot->GetExactDist(toX, toY, toZ)).Str("walk", why)
        .Str("missing_credit", DescribeUncreditableObjective(*own)).Emit();
    if (bot->isMoving())
        bot->StopMoving();
    bot->NearTeleportTo(toX, toY, toZ, bot->GetOrientation());
    return true;
}

bool BotQuestMgr::MechanicSkipReturn(Player* bot, State& state)
{
    if (!state.GlideQuest)
        return false;
    if (!state.Route || state.Step >= state.Route->Steps.size() || bot->GetMapId() != state.GlideMap)
    {
        state.GlideQuest = 0;
        return false;
    }
    if (!bot->IsQuestRewarded(state.GlideQuest) || bot->IsBeingTeleported() || bot->IsInCombat())
        return false;

    // The cursor is still on a row of the glided quest (its turn-in): wait for the next quest's row.
    BotGuideStep const& next = state.Route->Steps[state.Step];
    if (next.QuestId == state.GlideQuest)
        return false;
    uint32 const quest = state.GlideQuest;
    state.GlideQuest = 0;
    state.GlideStep = UINT32_MAX;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, next, x, y, z))
        return false;
    // The next step lies where the bot landed (the race's finish holds the next quests): no trip back.
    if (bot->GetExactDist2d(x, y) <= std::hypot(state.GlideX - x, state.GlideY - y))
        return false;
    std::string why;
    if (GlideWalkReaches(bot, x, y, z, why))
        return false;
    GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", quest).Str("kind", "return")
        .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
        .Real("to_x", state.GlideX).Real("to_y", state.GlideY).Real("to_z", state.GlideZ).Str("walk", why).Emit();
    if (bot->isMoving())
        bot->StopMoving();
    bot->NearTeleportTo(state.GlideX, state.GlideY, state.GlideZ, bot->GetOrientation());
    return true;
}
