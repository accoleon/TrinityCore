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

// BotQuestMgr: the target layer and the step's fights - target hints, the loot queue, hazard avoidance, the pack
// retreat.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotHazardMgr.h"
#include "BotPerf.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotLootMgr.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include <map>
#include <mutex>
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Opcodes.h"
#include "PetPackets.h"
#include "CharmInfo.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "TemporarySummon.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <limits>
#include <mutex>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrActionsShared.h"

using namespace BotQuestDetail;

namespace
{
    /// A death to one of the step's objective creatures while that creature still had this much of its health is a
    /// fight the bot lost by a wide margin: the creature resets on its evade and the revived bot is no stronger, so
    /// the same fight is lost again.
    constexpr float OUTMATCHED_TARGET_HP_PCT = 25.0f;

    // Retreats on a step whose fight holds its own goal - its kill target among the attackers, or its point
    // inside the attackers' camp - after which the projection alone no longer starts one (the health floor still does).
    constexpr int32 BOT_RETREAT_OBJECTIVE_RETREATS = 2;

    // How near an attacker, or the home it evades back to, the step's point lies for the fight to hold the step's goal.
    constexpr float BOT_RETREAT_GOAL_CAMP_YD = 20.0f;

    // How often the regroup walk is re-aimed while the bot is still being
    // chased: a blocked spline leaves the point generator installed but
    // motionless, so the destination is extended along the same direction and
    // re-issued, and the bot keeps opening the gap.
    constexpr uint32 BOT_RETREAT_REAIM_MS = 3000;

    // How often the hold is logged while the bot is out of the fight and
    // regenerating (the interesting wait, and the A/B's evidence).
    constexpr uint32 BOT_RETREAT_HOLD_LOG_MS = 2000;

    uint32 PickRetreatPoint(Player* bot, float idealDirX, float idealDirY, float distance, bool avoidIdeal,
        float& outX, float& outY, float& outZ, float& outDirX, float& outDirY, bool* outWet = nullptr)
    {
        float const safeRadius = std::max(0.0f, sBotConfig->Retreat.SafeRadius);

        float const offsets[] = { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f };

        bool haveBest = false;
        bool bestOpen = false;
        bool bestHarmful = false;
        uint32 bestScore = 0;

        for (float const offset : offsets)
        {
            if (avoidIdeal && offset == 0.0f)
                continue;

            float const angle = offset * float(M_PI) / 180.0f;
            float const cosA = std::cos(angle);
            float const sinA = std::sin(angle);
            float const dirX = idealDirX * cosA - idealDirY * sinA;
            float const dirY = idealDirX * sinA + idealDirY * cosA;

            // A line off a terrace's edge lands on the street below (the Gilneas cathedral square,
            // 12.6 yd under the z 29.2 stalker terrace); the bot drops there, re-approaches the step from under
            // the ledge and engages creatures it has no line of sight to and no chase path up to. The
            // line is walked on the bot's own floor (TraceRetreatLine), so its end is a point the bot reaches,
            // never the heightmap under a cave. A line that stops at a wall or a ledge within half the distance
            // loses to one that opens the gap; the hostile count ranks the points within each group.
            RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
            float const x = line.X;
            float const y = line.Y;
            float const z = line.Z;
            bool const open = line.Reach >= distance * 0.5f;
            BotEvent("Combat", "retreat", "line").Bot(bot).Real("dir_x", dirX).Real("dir_y", dirY).Real("from_x", bot->GetPositionX())
                .Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ()).Real("old_z", line.OldZ).Bool("traced", line.Traced)
                .Real("z", z).Real("x", x).Real("y", y).Real("reach", line.Reach).UInt("us", line.Us).Emit();

            uint32 const score = CountNewHostiles(bot, x, y, safeRadius);

            // A line into lava or slime, or through it, loses to any line clear of it.
            bool const harmful = line.Wet || IsHarmfulLiquidAt(bot, x, y, z);

            if (!haveBest || (bestHarmful && !harmful) || (harmful == bestHarmful
                && ((open && !bestOpen) || (open == bestOpen && score < bestScore))))
            {
                haveBest = true;
                bestHarmful = harmful;
                bestOpen = open;
                bestScore = score;
                outX = x;
                outY = y;
                outZ = z;
                outDirX = dirX;
                outDirY = dirY;
            }

            if (score == 0 && open && !harmful)
                break;              // nothing new on this line, opening the gap: it is the point
        }

        if (outWet)
            *outWet = bestHarmful;
        return bestScore;
    }

    /// True when \a entry is the target of an incomplete MONSTER objective of
    /// \a questId. Used to let the bot approach a fire it has to extinguish
    /// instead of fleeing it as a ground hazard.
    bool IsIncompleteQuestObjectiveCreature(Player* bot, uint32 questId, uint32 entry)
    {
        if (!bot || !questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (uint32(objective.ObjectID) != entry)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }

    /// A grab_and_go step the bot broke off `Bot.Target.Grab.MaxBreakOffs` times (an attacker
    /// above `Bot.Target.MaxLevelAbove`, or an elite other than the step's objective while solo, came at it before the grab). The `detail`
    /// carries the break-off count and the strongest attacker's level difference.
    char const* const PROBLEM_STEP_BREAK_OFFS = "step_break_offs";

    /// The step actions that work an objective in the world (the same list the step's travel/interact
    /// budget split reads as an objective leg).
    bool IsObjectiveLegAction(BotGuideAction action)
    {
        return action == BotGuideAction::Kill || action == BotGuideAction::Mob
            || action == BotGuideAction::Collect || action == BotGuideAction::Objective
            || action == BotGuideAction::Complete || action == BotGuideAction::Use
            || action == BotGuideAction::Cast || action == BotGuideAction::Click;
    }

    // A corpse lasts `Corpse.Decay.Normal` (300 s); the queue keeps one for 120 s.
    constexpr uint32 LOOT_QUEUE_MAX_MS = 120 * IN_MILLISECONDS;  // a corpse not reached by then is left

    constexpr float LOOT_QUEUE_RANGE = 60.0f;                    // ... and one farther than this

    constexpr float LOOT_REACH = 25.0f;                          // inside the loot manager's own 30 yd

    constexpr float LOOT_COVER = 28.0f;                          // where the bot stands covers a corpse

    constexpr uint32 LOOT_LEG_MAX_MS = 20 * IN_MILLISECONDS;     // a loot leg not done by then loots where it is
}

void BotQuestMgr::StopCombat(Player* bot, State& state)
{
    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    state.AttackTarget.Clear();
}

bool BotQuestMgr::AvoidHazards(Player* bot, State& state)
{
    if (!sBotConfig->Avoid.Hazards)
        return false;

    // The scan is the shared detector; what is quest-specific
    // is only what must *not* be fled: the mob we are already fighting, and a
    // fire that is the target of an incomplete objective - the bot's quest item
    // will extinguish it, so it must be approached, not avoided. The item is
    // computed once so the per-creature test is cheap.
    std::vector<BotHazard::Hazard> hazards = BotHazard::Collect(bot, BotHazard::SEARCH_RANGE);

    Item* const objectiveItem = FindUsableQuestItem(bot);
    hazards.erase(std::remove_if(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
    {
        // A front arc is a spell being cast, never a quest object; a point hazard lands away from its caster.
        if (hazard.Frontal || hazard.HasPoint)
            return false;

        Creature* const creature = hazard.Source ? hazard.Source->ToCreature() : nullptr;
        if (!creature)
            return false;

        if (creature == bot->GetVictim())
            return true;

        return objectiveItem && IsIncompleteQuestObjectiveCreature(bot, state.CurrentQuest, creature->GetEntry());
    }), hazards.end());

    // Pick the hazard we are most deeply inside of (smallest distance - radius).
    float threatClearance = 0.0f;
    BotHazard::Hazard const* const threat = BotHazard::Worst(bot, hazards, BotHazard::MARGIN, threatClearance);

    if (!threat)
    {
        if (state.HazardAvoidActive)
        {
            state.HazardAvoidActive = false;
            state.HazardSource.Clear();
            BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "clear").Emit();
        }
        return false;
    }

    float safeX = 0.0f;
    float safeY = 0.0f;
    if (!BotHazard::GetEscapePoint(bot, *threat, BotHazard::MARGIN, BotHazard::BUFFER, safeX, safeY))
        return false;

    float const safeZ = bot->GetPositionZ();

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "cancel_cast")
            .UInt("spell", spell ? spell->GetSpellInfo()->Id : 0u).Str("source", BotHazard::GetSourceName(*threat)).Emit();
        bot->InterruptNonMeleeSpells(false);
    }

    if (!state.HazardAvoidActive)
    {
        state.HazardAvoidActive = true;
        state.HazardSource = threat->Source->GetGUID();
        // The count is for an effect on the step's way. What an enemy casts in its fight with the bot ends with that fight.
        Unit const* const caster = threat->Source->ToUnit();
        if (!caster || !caster->IsEngagedBy(bot))
            ++state.HazardAvoidCount;
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "avoiding")
            .Str("source", BotHazard::GetSourceName(*threat)).Real("radius", threat->Radius).Emit();

        // Do not run into the effect while chasing: break off for now. The
        // next DoKill tick re-engages once we are clear.
        if (bot->GetVictim())
            bot->AttackStop();
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
    }

    // MoveTo() is a no-op while already pathing to the same spot.
    MoveTo(bot, state, safeX, safeY, safeZ);
    return true;
}

bool BotQuestMgr::IsGrabAndGoStep(State& state, BotGuideStep const& step)
{
    if (step.Action == BotGuideAction::Click && step.GameObjectId)
        return true;

    // "Needs one": the step's quest objective asks for an amount of 1 - by the guide's objective index,
    // else the objective its item or creature names.
    uint32 const questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return false;
    QuestObjective const* objective = step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        for (QuestObjective const& candidate : quest->GetObjectives())
            if ((step.ItemId && candidate.Type == QUEST_OBJECTIVE_ITEM && uint32(candidate.ObjectID) == step.ItemId)
                || (step.NpcId && candidate.Type == QUEST_OBJECTIVE_MONSTER && uint32(candidate.ObjectID) == step.NpcId))
            {
                objective = &candidate;
                break;
            }
    if (!objective || objective->Amount != 1)
        return false;

    switch (step.Action)
    {
        // A Collect needing one: a gameobject's loot, or a single drop from a creature.
        case BotGuideAction::Collect:
            return (step.ItemId && HasGameObjectLootSource(step.ItemId)) || objective->Type == QUEST_OBJECTIVE_ITEM;
        // A Use or Cast needing one, and any other objective (a kill) that needs one.
        default:
            return true;
    }
}

bool BotQuestMgr::TargetLayerOwns(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    return state && state->Layer.LastRunMs && getMSTimeDiff(state->Layer.LastRunMs, getMSTime()) < 1000;
}

std::string BotQuestMgr::DescribeTargetLayer(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
        return std::string();
    return sBotTargetMgr->Describe(bot, state->Layer, state->LayerHints)
        + Trinity::StringFormat("\nloot queue: {} corpse(s)", state->PendingLoot.size());
}

bool BotQuestMgr::ForceLeave(Player* bot, std::string& error)
{
    State* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
    {
        error = "the bot has no questing state";
        return false;
    }
    return sBotTargetMgr->ForceLeave(bot, state->Layer, state->LayerHints, error);
}

bool BotQuestMgr::GrindStillNeeded(Player* bot, State& state, BotGuideStep const& step) const
{
    if (step.Action == BotGuideAction::Ding)
        return step.DingLevel && bot->GetLevel() < step.DingLevel;

    int32 const delta = sBotConfig->Questing.MaxTargetLevelDelta;
    if (delta < 0)
        return false;
    uint32 entry = 0;
    uint16 const targetLevel = GetStepTargetLevel(bot, state, step, entry);
    return targetLevel && int32(targetLevel) > int32(bot->GetLevel()) + delta;
}

uint32 BotQuestMgr::TargetHintKey(State& state, BotGuideStep const* step) const
{
    // A bound group's rows are worked as one (the cursor moves between them as each runs out of
    // targets), so they share one set of hints: keyed by the group's first row.
    if (!step)
        return UINT32_MAX;
    if (!step->Bound)
        return state.Step;
    uint32 first = 0;
    uint32 end = 0;
    BoundGroupRange(state, state.Step, first, end);
    return first;
}

void BotQuestMgr::BuildGoalHints(State& state) const
{
    GoalWork const& work = *state.Goal;
    BotTargetHints& hints = state.LayerHints;
    hints = BotTargetHints();
    hints.Step = work.Key;
    hints.Entries = work.Entries;
    if (work.Point)
    {
        hints.ObjectiveLeg = true;
        hints.GrabAndGo = true;
        hints.HasPoint = true;
        hints.X = work.Point->GetPositionX();
        hints.Y = work.Point->GetPositionY();
        hints.Z = work.Point->GetPositionZ();
    }
    else if (work.Hunt)
    {
        hints.ObjectiveLeg = true;
        hints.HasPoint = true;
        hints.X = work.Hunt->GetPositionX();
        hints.Y = work.Hunt->GetPositionY();
        hints.Z = work.Hunt->GetPositionZ();
    }
    else if (work.Grind)
    {
        hints.Grinding = true;
        hints.GrindX = work.Grind->GetPositionX();
        hints.GrindY = work.Grind->GetPositionY();
        hints.GrindRadius = std::max(10.0f, sBotConfig->Questing.GrindRadius);
        if (work.GrindRadius > 0.0f)
            hints.GrindRadius = std::min(hints.GrindRadius, work.GrindRadius);
    }
    hints.HasHeading = state.HasMoveTarget || hints.HasPoint;
    hints.HeadingX = state.HasMoveTarget ? state.MoveX : hints.X;
    hints.HeadingY = state.HasMoveTarget ? state.MoveY : hints.Y;
}

void BotQuestMgr::BuildTargetHints(Player* bot, State& state, BotGuideStep const* step)
{
    if (state.Goal)
    {
        BuildGoalHints(state);
        return;
    }

    BotTargetHints& hints = state.LayerHints;
    uint32 const cursor = TargetHintKey(state, step);
    if (hints.Step != cursor)
    {
        hints = BotTargetHints();
        hints.Step = cursor;
    }

    // A kill row hunting a hello-credit creature's guards: only the guards covering it now are objectives. With none
    // left the row's guard entries are dropped, so the layer yields and the row picks its target again.
    hints.EntryGuids.clear();
    if (!state.GuardedHello.IsEmpty())
    {
        if (step && state.GuardedHelloStep == state.Step && state.GuardedHelloRoute == state.Route)
            if (Creature* const target = ObjectAccessor::GetCreature(*bot, state.GuardedHello); target && target->IsAlive())
                for (Creature* const guard : FightableHelloGuards(bot, state, target))
                    hints.EntryGuids.push_back(guard->GetGUID());
        if (hints.EntryGuids.empty())
        {
            state.GuardedHello.Clear();
            ForgetObjectiveRow(state, state.GuardedHelloStep);
            if (!step || !step->Bound)
                hints.Entries.clear();
        }
    }

    uint32 const now = getMSTime();
    // A Zygor `|invehicle` leg's objective is the seat, not a fight: the layer answers what attacks the bot
    // and leaves the objective area alone (12680's ride step engaged every mob in the Havenshire paddock - a Havenshire
    // Stallion among them - while Stable Master Kitrik 28683's patrol closed in).
    hints.ObjectiveLeg = step && !step->InVehicle && IsObjectiveLegAction(step->Action);
    // A step that acts at its point - a click, a use, a cast, or boarding an `|invehicle` leg's vehicle -
    // plays the approach lane planner near that point (BotTargetMgr: the lane's pullable mobs cleared from the edge,
    // an elite's reach waited out) instead of the objective area's sweep or the travelling block's walk-through.
    hints.Approach = step && !hints.Grinding && !bot->GetVehicleBase()
        && (step->InVehicle || step->Action == BotGuideAction::Click || step->Action == BotGuideAction::Use
            || step->Action == BotGuideAction::Cast);
    hints.Order = step ? step->Order : 0;
    // An objective row's kill hunt ends with its quest's objective: the creatures it handed the layer are not fought on.
    if (step && step->Action == BotGuideAction::Objective && state.ObjectiveKillStep == state.Step
        && state.ObjectiveKillRoute == state.Route && step->QuestId && bot->GetQuestStatus(step->QuestId) != QUEST_STATUS_INCOMPLETE)
        hints.Entries.clear();
    if (step && !hints.QuestId)
        hints.QuestId = ResolveStepQuest(state, *step);

    // A step that takes one thing and leaves plays grab_and_go - a click on a gameobject, or an
    // objective that needs exactly one (a gameobject's loot, a single drop or kill, one use or cast).
    if (!hints.GrabChecked)
    {
        hints.GrabChecked = true;
        hints.GrabAndGo = step && hints.ObjectiveLeg && IsGrabAndGoStep(state, *step);
    }

    // An unbound kill row whose own objective is full hands the layer nothing: `DoKill` passes the row on the first tick
    // the layer yields, which a dense camp of the row's creatures never gives while they stay its objectives.
    if (step && !step->Bound && !hints.Entries.empty()
        && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob)
        && StepOwnObjectiveFull(bot, *step, step->QuestId))
        hints.Entries.clear();
    // The same for each kill row of a bound group: the group's other rows are still open, and the cursor reaches them only
    // on a tick the layer yields. Creatures that all count for another open objective of the row's quest stay: they are what
    // FightBoundOpenObjective hands the layer from the full row.
    if (step && step->Bound && !hints.Entries.empty())
    {
        auto const isFullKillRow = [bot](BotGuideStep const& row)
        {
            return (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob) && StepOwnObjectiveFull(bot, row, row.QuestId);
        };
        auto const allCreditOpenObjective = [bot](BotGuideStep const& row, std::vector<uint32> const& rowEntries)
        {
            Quest const* const quest = sObjectMgr->GetQuestTemplate(row.QuestId);
            return quest && BoundOtherObjectiveOpen(bot, row) && std::ranges::all_of(rowEntries, [&](uint32 entry)
            {
                return std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
                {
                    return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
                        && !IsGuideQuestObjectiveDone(bot, row.QuestId, objective)
                        && std::ranges::find(BotQuestDetail::GetKillCreditCreatures(uint32(objective.ObjectID)), entry)
                            != BotQuestDetail::GetKillCreditCreatures(uint32(objective.ObjectID)).end();
                });
            });
        };
        std::vector<uint32> full;
        for (auto const& [row, rowEntries] : hints.RowEntries)
            if (row < state.Route->Steps.size() && isFullKillRow(state.Route->Steps[row])
                && !allCreditOpenObjective(state.Route->Steps[row], rowEntries))
                full.push_back(row);
        for (uint32 row : full)
            ForgetObjectiveRow(state, row);
        if (hints.RowEntries.empty() && isFullKillRow(*step) && !allCreditOpenObjective(*step, hints.Entries))
            hints.Entries.clear();
    }
    // A kill step's named creature is the layer's objective from the step's first tick, not only once `DoKill` runs:
    // the routed trip to the guide point owns every tick until it arrives (`UpdateTravelPlan` returns first), and a
    // layer without the objective fights only what catches it on the way. 14222 Last Stand: the guide point is in
    // the middle of the cathedral's Frenzied Stalker pack, 73 yd from Crowley; a mage whose step opened into that trip
    // walked into the pack and died to 2-4 stalkers, one whose layer had the objective killed them at range from
    // beside Crowley, among the Northgate Rebels. An open objective only: a full row is `DoKill`'s to advance.
    // A bound kill row's are the same: the objective's own creature and the named creatures of its group's kill rows
    // for that objective, so an elite among them is the step's grab, not a non-objective elite to break off from.
    if (step && hints.Entries.empty() && step->NpcId
        && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob))
    {
        std::vector<uint32> entries;
        StepKillObjectiveEntries(bot, state, *step, entries);
        if (!entries.empty())
        {
            hints.Entries = std::move(entries);
            hints.QuestId = ResolveStepQuest(state, *step);
        }
    }
    // The creature a talk of the row's quest summons (SummonByTalk) is the row's objective before the row hunts it.
    if (step && hints.Entries.empty() && step->QuestId && step->ObjectiveIndex >= 1 && bot->GetQuestStatus(step->QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(step->QuestId))
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, step->ObjectiveIndex);
                own && !bot->IsQuestObjectiveComplete(step->QuestId, own->ID) && SummoningTalkNpc(*own, step->GossipOptionId))
            {
                hints.Entries = { uint32(own->ObjectID) };
                hints.QuestId = step->QuestId;
            }
    // A kill row whose objective is sequenced behind an open objective credited by entering a spawned areatrigger hands
    // the layer no objective: the trip and EnterSequenceAreaTrigger walk into the trigger first, and a kill before its
    // credit credits nothing. Once the walk gave the trigger up for the step, the row's creatures are the layer's again.
    if (step && step->Action == BotGuideAction::Kill && !hints.Entries.empty()
        && !(state.SequenceTriggerStep == state.Step && state.SequenceTriggerGaveUp))
        if (AreaTriggerSpawn const* ahead = sBotGuideMgr->FindCreditAreaTrigger(bot, *step))
        {
            hints.Entries.clear();
            NoteSequenceTriggerWalk(bot, state, *step, ahead);
        }

    // The bot holds what the row's friendly creatures need: `DoKill` frees them once the layer yields, and the row's named
    // creatures are fought only when they attack.
    if (step && !hints.Entries.empty() && !BotQuestDetail::RowHelloCreditorsNow(bot, *step).empty())
        hints.Entries.clear();

    // The hunt point: the guide's coordinate, else the nearest spawn of the step's first objective.
    if (step && (hints.ObjectiveLeg || hints.Approach))
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        // An objective row hunting its quest's kill objective (`objective_kill`) has no camp at its point: the hunt
        // point is the nearest spawn of the creature.
        bool const objectiveHunt = state.ObjectiveKillStep == state.Step && state.ObjectiveKillRoute == state.Route
            && step->Action == BotGuideAction::Objective;
        if (!hints.PointTried && !objectiveHunt)
        {
            hints.PointTried = true;
            if (sBotGuideMgr->ResolveCoordinate(bot, *step, x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
        if (!hints.HasPoint && !hints.SpawnTried && !hints.Entries.empty())
        {
            hints.SpawnTried = true;
            if (FindCreatureSpawn(bot, hints.Entries.front(), x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
    }

    // The approach's alternative action points, every 2 s - an `|invehicle` leg's spellclick vehicles around
    // its point (the ones the bot's quest state binds first, as DriveVehicleLeg ranks them), a click step's gameobject
    // spawns around its point - and the guide's next point (the lane's exit leg). The lane planner picks among them.
    if (step && hints.Approach && hints.HasPoint && (!hints.ApproachTargetsMs || getMSTimeDiff(hints.ApproachTargetsMs, now) >= 2000))
    {
        hints.ApproachTargetsMs = now;
        hints.ApproachTargets.clear();
        hints.ApproachVehicle = false;
        float const toPoint = bot->GetExactDist2d(hints.X, hints.Y);
        float const searchYd = std::min(150.0f, toPoint + 50.0f);
        if (step->InVehicle && toPoint <= 150.0f)
        {
            uint32 const legQuest = step->QuestId ? step->QuestId : state.CurrentQuest;
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, 0, searchYd);
            std::vector<std::pair<bool, Creature*>> found;
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(creature)
                    || state.RideSkip.count(creature->GetGUID()) || creature->GetExactDist2d(hints.X, hints.Y) > 50.0f
                    || (creature->GetVehicleKit() && creature->GetVehicleKit()->IsVehicleInUse()))
                    continue;
                uint32 clickSpell = 0;
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
                    if (info.IsFitToRequirements(bot, creature)
                        && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
                    {
                        clickSpell = info.spellId;
                        break;
                    }
                // The leg's rides only: a click that seats on a vehicle, bound by a condition naming the quest.
                if (!clickSpell || !SpellClickSeatsOnVehicle(creature, clickSpell))
                    continue;
                bool bound = sConditionMgr->SpellClickEventConditionsNameQuest(creature->GetEntry(), clickSpell, legQuest);
                if (!bound && state.Route)
                    for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 3 && !bound; ++i)
                    {
                        BotGuideStep const& row = state.Route->Steps[i];
                        if (row.SpellId && row.QuestId == legQuest
                            && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), row.SpellId) != std::end(creature->m_spells))
                            bound = true;
                    }
                found.emplace_back(bound, creature);
            }
            bool const anyBound = std::any_of(found.begin(), found.end(), [](auto const& f) { return f.first; });
            for (auto const& [bound, creature] : found)
                if (bound || !anyBound)
                    hints.ApproachTargets.push_back(BotTargetHints::ApproachTarget{ creature->GetGUID(),
                        creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() });
            hints.ApproachVehicle = !hints.ApproachTargets.empty();
        }
        else if (step->Action == BotGuideAction::Click && toPoint <= 150.0f)
        {
            // The spawns around the point that the click can still use: a chest this bot already emptied, or one
            // not ready to loot, is not where the step acts. With none close to the point (the guide's point lies
            // between scattered spawns) the spawns farther out are the action points, so the lane leads to an
            // object rather than to an empty point the click then walks away from.
            std::vector<uint32> const entries = step->GameObjectEntries();
            std::list<GameObject*> objects;
            bot->GetGameObjectListWithEntryInGrid(objects, 0, std::max(searchYd, toPoint + 60.0f));
            auto const usable = [&](GameObject* object)
            {
                if (!object->isSpawned() || std::find(entries.begin(), entries.end(), object->GetEntry()) == entries.end()
                    || !object->InSamePhase(bot) || object->IsInvisibleDueToDespawn(bot) || !BotLootMgr::ChestOpenableBy(bot, object))
                    return false;
                Loot const* loot = object->GetGoType() == GAMEOBJECT_TYPE_CHEST ? object->GetLootForPlayer(bot) : nullptr;
                return !loot || !loot->isLooted();
            };
            for (float const radius : { 25.0f, 60.0f })
            {
                for (GameObject* object : objects)
                    if (object->GetExactDist2d(hints.X, hints.Y) <= radius && usable(object))
                        hints.ApproachTargets.push_back(BotTargetHints::ApproachTarget{ object->GetGUID(),
                            object->GetPositionX(), object->GetPositionY(), object->GetPositionZ() });
                if (!hints.ApproachTargets.empty())
                    break;
            }
        }
        hints.HasExit = false;
        if (state.Route)
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && i <= state.Step + 3 && !hints.HasExit; ++i)
            {
                BotGuideStep const& next = state.Route->Steps[i];
                float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                if (next.HasCoordinate() && next.HasMapId && next.MapId == bot->GetMapId() && sBotGuideMgr->ResolveCoordinate(bot, next, nx, ny, nz)
                    && std::hypot(nx - hints.X, ny - hints.Y) > 5.0f)
                {
                    hints.HasExit = true;
                    hints.ExitX = nx;
                    hints.ExitY = ny;
                }
            }
    }

    // The walk to the quest's gossip NPC (ReenterQuestGossip) is the approach lane planner's, as a step's way in
    // to its action point is: the 198 yd from the Havenshire stable leg to Salanar dragged Citizens of Havenshire and
    // Scarlet Infantrymen (level 30) onto a level 9 bot. A ridden vehicle's passenger being killed is the step's hunt point
    // (an objective-area fight, not an approach: the approach block pulls no objectives). The guide's own point and
    // alternatives come back the tick after either ends.
    if (step && state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step && state.QuestGossipAttempt == state.EvAttemptId
        && !state.QuestGossipDone && state.QuestGossipEntry)
    {
        Creature const* const npc = bot->FindNearestCreature(state.QuestGossipEntry, 40.0f);
        hints.Approach = !bot->GetVehicleBase();
        hints.HasPoint = true;
        hints.X = npc ? npc->GetPositionX() : state.QuestGossipX;
        hints.Y = npc ? npc->GetPositionY() : state.QuestGossipY;
        hints.Z = npc ? npc->GetPositionZ() : state.QuestGossipZ;
        hints.PointTried = false;
        hints.ApproachTargets.clear();
        hints.ApproachVehicle = false;
        hints.ApproachTargetsMs = 0;
        hints.HasExit = false;
    }
    else if (step && !state.KillPassenger.IsEmpty() && state.KillPassengerRoute == state.Route && state.KillPassengerStep == state.Step)
    {
        if (Creature const* const rider = ObjectAccessor::GetCreature(*bot, state.KillPassenger); rider && rider->IsAlive())
        {
            hints.Approach = false;
            hints.ObjectiveLeg = true;
            hints.HasPoint = true;
            hints.X = rider->GetPositionX();
            hints.Y = rider->GetPositionY();
            hints.Z = rider->GetPositionZ();
            hints.PointTried = false;
            hints.ApproachTargetsMs = 0;
        }
    }

    // The heading the approach corridor looks along: where the bot is walking, else the hunt point.
    hints.HasHeading = state.HasMoveTarget || hints.HasPoint;
    hints.HeadingX = state.HasMoveTarget ? state.MoveX : hints.X;
    hints.HeadingY = state.HasMoveTarget ? state.MoveY : hints.Y;

    // Sticky kills, refreshed on a timer (an objective that fills drops off the list) - but not
    // while a scripted event of this step holds the bot at its point.
    if (step && (!hints.StickyMs || getMSTimeDiff(hints.StickyMs, now) >= 2000))
    {
        hints.StickyMs = now;
        bool const eventHolding = step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1;
        if (eventHolding)
            hints.StickyEntries.clear();
        else
            CollectStickyEntries(bot, state, *step, hints.StickyEntries);
    }

    // What the step itself works on is never "in the way" (killing the creature a quest item is
    // used on loses the credit), and a bot an event holds at its point or an escort leads answers
    // its attackers only.
    hints.Protected.clear();
    hints.ItemFight.Clear();
    // The quest NPC the bot walks to for its gossip is the step's own.
    if (step && state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step && !state.QuestGossipDone && state.QuestGossipEntry)
        hints.Protected.push_back(state.QuestGossipEntry);
    if (step && step->NpcId && (step->Action == BotGuideAction::Use || step->Action == BotGuideAction::Cast
        || step->Action == BotGuideAction::Click || step->Action == BotGuideAction::Talk
        || step->Action == BotGuideAction::Target))
        hints.Protected.push_back(step->NpcId);
    // A `use` row of an item without a creature, whose own quest objective is an open MONSTER one: that creature is
    // what the item is used on (Ruby Spear 192436 on Jadzigeth 188447, quest 66123's kill), so the approach lane does
    // not hold off it as an elite blocker and the step's item use (TryUseQuestItemOnObjective) walks to it instead.
    if (step && !step->NpcId && step->ItemId && step->Action == BotGuideAction::Use && step->QuestId
        && step->ObjectiveIndex >= 1 && bot->GetQuestStatus(step->QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step->QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step->ObjectiveIndex);
                objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
                && bot->GetQuestObjectiveData(*objective) < objective->Amount)
            {
                if (std::find(hints.Protected.begin(), hints.Protected.end(), uint32(objective->ObjectID)) == hints.Protected.end())
                    hints.Protected.push_back(uint32(objective->ObjectID));
                if (state.ItemUseLandedEntry == uint32(objective->ObjectID))
                    hints.ItemFight = state.ItemUseLandedGuid;
            }
    // A `use` row without a creature whose item spell's conditions name the creatures it works on
    // (46716 Ireroot Seeds -> 65455 -> the 2002-2005 sprites of quest 13946): those are the step's own targets too,
    // not trash for the layer to pull - the step's every tick went to fighting them and none to the seeds.
    // They are the whole bound group's, whichever of its rows the cursor is on (a `collect` row of the item the use
    // makes moves the cursor off the `use` row), and never kill objectives while that row's objective is open: an
    // objective entry handed to the layer by another row is dropped. An attacker among them is still fought, after
    // the item is used on it (UseConditionItemBeforeFight).
    if (step)
    {
        uint32 useQuest = 0;
        uint32 useSpell = 0;
        std::vector<uint32> useEntries;
        if (OpenConditionUseRow(bot, state, useQuest, useSpell, useEntries))
            for (uint32 entry : useEntries)
            {
                if (std::find(hints.Protected.begin(), hints.Protected.end(), entry) == hints.Protected.end())
                    hints.Protected.push_back(entry);
                hints.Entries.erase(std::remove(hints.Entries.begin(), hints.Entries.end(), entry), hints.Entries.end());
                hints.StickyEntries.erase(std::remove(hints.StickyEntries.begin(), hints.StickyEntries.end(), entry),
                    hints.StickyEntries.end());
            }
    }
    hints.EventActors = ScriptedEventActorEntries(bot, state, step);
    StepGroupEntries(state, hints.GroupNpcs, hints.GroupKills);
    hints.HoldPosition = (step && step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1)
        || bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;

    hints.Grinding = step && state.GrindStep == state.Step && GrindStillNeeded(bot, state, *step);
    if (hints.Grinding)
    {
        hints.GrindX = state.GrindX;
        hints.GrindY = state.GrindY;
        hints.GrindRadius = std::max(10.0f, sBotConfig->Questing.GrindRadius);
    }
}

void BotQuestMgr::ForgetObjectiveRow(State& state)
{
    ForgetObjectiveRow(state, state.Step);
}

void BotQuestMgr::ForgetObjectiveRow(State& state, uint32 row)
{
    BotTargetHints& hints = state.LayerHints;
    if (hints.RowEntries.erase(row))
    {
        std::vector<uint32> wanted;
        for (auto const& [other, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
        hints.Entries = std::move(wanted);
    }
}

bool BotQuestMgr::HandObjectivesToLayer(Player* bot, State& state, std::vector<uint32> const& entries, uint32 questId, uint32 itemId)
{
    BotGuideStep const* const step = state.Route && state.Step < state.Route->Steps.size()
        ? &state.Route->Steps[state.Step] : nullptr;
    uint32 const key = TargetHintKey(state, step);

    BotTargetHints& hints = state.LayerHints;
    if (hints.Step != key)
    {
        hints = BotTargetHints();
        hints.Step = key;
    }

    // A bound group's entries are the union of its rows' own (a row that is done drops its share,
    // `ForgetObjectiveRow`); a plain step's are its own.
    std::vector<uint32> wanted = entries;
    if (step && step->Bound)
    {
        hints.RowEntries[state.Step] = entries;
        wanted.clear();
        for (auto const& [row, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
    }
    bool const fresh = hints.Entries != wanted;
    hints.Entries = std::move(wanted);
    hints.QuestId = questId;
    hints.ItemId = itemId;
    if (!fresh)
        return false;
    hints.SpawnTried = false;

    // The layer decided this tick without them: let it decide again with them.
    return RunTargetLayer(bot, state, step);
}

bool BotQuestMgr::WalkableObjective(Player* bot, State& state, Creature* creature)
{
    if (!creature)
        return false;
    bool const layerHolds = state.Layer.Excluded.count(creature->GetGUID()) != 0;
    bool const walkRefused = !layerHolds && state.WalkBlockedStep == state.Step && state.WalkBlocked.count(creature->GetGUID()) != 0;
    bool const botHolds = !layerHolds && !walkRefused && BotAI::HoldsUnreachable(bot, creature->GetGUID());
    // A creature hovering high over the floor below it (a flying spawn over a valley) is above any ground a walk
    // reaches: the walk ends under it, out of reach, and stalls there. One that comes down is walkable again.
    float airborne = 0.0f;
    if (!layerHolds && !botHolds && !walkRefused)
    {
        float const floor = creature->GetMap()->GetHeight(creature->GetPhaseShift(), creature->GetPositionX(),
            creature->GetPositionY(), creature->GetPositionZ() + 0.5f, true, 400.0f);
        float const above = creature->GetPositionZ() - floor;
        if (floor > INVALID_HEIGHT && above > BOT_OBJECTIVE_AIRBORNE_HEIGHT)
            airborne = above;
        else if (floor <= INVALID_HEIGHT && creature->IsFlying())
            airborne = BOT_OBJECTIVE_AIRBORNE_HEIGHT;
        // No floor under it at all and far off the bot's height (a creature fallen through the world): no walk reaches it.
        else if (floor <= INVALID_HEIGHT && std::fabs(creature->GetPositionZ() - bot->GetPositionZ()) > BOT_OBJECTIVE_AIRBORNE_HEIGHT)
            airborne = std::fabs(creature->GetPositionZ() - bot->GetPositionZ());
    }
    // A creature on a perch high above the navmesh the bot stands on (a spire top, a ledge): the navmesh path toward
    // it ends far below it. The answer is kept a few seconds per creature, longer while it stays where it was.
    float perch = 0.0f;
    if (!layerHolds && !botHolds && !walkRefused && airborne <= 0.0f && !bot->IsFlying())
    {
        uint32 const now = getMSTime();
        State::ObjectiveReach& reach = state.ObjectiveReachCache[creature->GetGUID()];
        if (!reach.CheckedMs || getMSTimeDiff(reach.CheckedMs, now) >= 5000
            || creature->GetExactDist(reach.X, reach.Y, reach.Z) > 5.0f)
        {
            reach.CheckedMs = now;
            reach.X = creature->GetPositionX();
            reach.Y = creature->GetPositionY();
            reach.Z = creature->GetPositionZ();
            reach.Below = 0.0f;
            PathGenerator path(bot);
            path.CalculatePath(reach.X, reach.Y, reach.Z, false);
            Movement::PointsArray const& points = path.GetPath();
            // No navmesh polygon near the creature (a spire top far above the mesh): the generator returns a straight
            // shortcut that ends on the creature itself. The walk still ends on the mesh below, so the creature's
            // height over the bot is how far under it the walk ends.
            if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT))
            {
                float const below = reach.Z - bot->GetPositionZ();
                if (below > BOT_OBJECTIVE_PERCH_HEIGHT)
                    reach.Below = below;
            }
            else if (!points.empty())
            {
                G3D::Vector3 const& end = points.back();
                float const below = reach.Z - end.z;
                if (below > BOT_OBJECTIVE_PERCH_HEIGHT && creature->GetExactDist(end.x, end.y, end.z) > BOT_OBJECTIVE_PERCH_HEIGHT)
                    reach.Below = below;
            }
        }
        perch = reach.Below;
    }
    if (!layerHolds && !botHolds && !walkRefused && airborne <= 0.0f && perch <= 0.0f)
        return true;
    char const* const heldBy = layerHolds ? "target_layer" : walkRefused ? "walk_refused" : botHolds ? "bot" : airborne > 0.0f ? "airborne" : "perch";

    if (state.UnreachableSkipStep != state.Step)
    {
        state.UnreachableSkipStep = state.Step;
        state.UnreachableSkipped.clear();
    }
    if (state.UnreachableSkipped.insert(creature->GetGUID()).second)
    {
        GuideEv("step", "skip_unreachable", bot, state).UInt("entry", creature->GetEntry()).UInt("spawn", creature->GetSpawnId())
            .Str("guid", creature->GetGUID().ToString()).Str("held_by", heldBy).Real("above_floor", airborne).Real("above_path_end", perch)
            .Real("distance", bot->GetDistance(creature)).Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY())
            .Real("z", creature->GetPositionZ()).Emit();
        BOT_QUEST_DIAG(bot, state, "skipping objective '" + creature->GetName() + "' (entry " + std::to_string(creature->GetEntry())
            + ", spawn " + std::to_string(creature->GetSpawnId()) + "): "
            + (airborne > 0.0f ? Trinity::StringFormat("it hovers {:.0f} yd above the floor under it", airborne)
                : perch > 0.0f ? Trinity::StringFormat("the navmesh path toward it ends {:.0f} yd below it", perch)
                : walkRefused ? std::string("the walk toward it was refused")
                : std::string("the ") + (layerHolds ? "target layer" : "bot") + " holds it unreachable")
            + ", the step does not walk to it",
            Trinity::StringFormat("({:.0f}, {:.0f}, {:.0f}) {} yd away", creature->GetPositionX(), creature->GetPositionY(),
                creature->GetPositionZ(), uint32(bot->GetDistance(creature))));
    }
    return false;
}

void BotQuestMgr::ApproachUnfoughtObjective(Player* bot, State& state, Creature* target)
{
    float const distance = bot->GetDistance(target);
    std::string const what = "'" + target->GetName() + "' (entry " + std::to_string(target->GetEntry()) + ")";
    if (distance > BOT_APPROACH_RANGE * 0.5f)
    {
        BOT_QUEST_DIAG(bot, state, "walking to objective " + what + " the target layer has not engaged ("
            + BotSituationName(state.Layer.Situation) + ")", std::to_string(uint32(distance)) + " yd away");
        MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    // The target layer decides nothing for an airborne bot that nothing attacks (RunTargetLayer), so a bot that
    // stops here in the air hovers over the objective and never engages it. It lands first: a flight converging on
    // the objective runs on, a flight heading elsewhere stops, and a finished one comes straight down
    // (HoldForLanding); on the ground the layer engages.
    if (bot->IsFlying() && !bot->IsInFlight() && !bot->GetVehicle() && !bot->GetTransport() && bot->getAttackers().empty())
    {
        BOT_QUEST_DIAG(bot, state, "landing beside objective " + what + ": the target layer does not engage from the air",
            Trinity::StringFormat("{} yd away, {:.1f} yd up", uint32(distance),
                bot->GetPositionZ() - bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
                    bot->GetPositionZ() + 0.5f, true, 200.0f)));
        if (!bot->movespline->Finalized())
        {
            G3D::Vector3 const& end = bot->movespline->FinalDestination();
            if (target->GetExactDist2d(end.x, end.y) > BOT_APPROACH_RANGE * 0.5f)
                bot->StopMoving();
            return;
        }
        if (HoldForLanding(bot, state))
            return;
    }

    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    BOT_QUEST_DIAG(bot, state, "waiting beside objective " + what + ": it is not the bot's to fight yet (tapped, or in another fight)",
        std::to_string(uint32(distance)) + " yd away");
}

bool BotQuestMgr::ServeLootQueue(Player* bot, State& state)
{
    // A corpse the engaged-target bookkeeping never saw die (a damage-over-time or area kill, a creature that
    // attacked the bot and was fought by the rotation's own target) is queued once the bot is out of combat.
    uint32 const scanNow = getMSTime();
    if (!bot->IsInCombat() && getMSTimeDiff(state.LootScanMs, scanNow) >= 1000)
    {
        state.LootScanMs = scanNow;
        std::list<Creature*> nearby;
        bot->GetCreatureListWithEntryInGrid(nearby, 0, LOOT_COVER);
        for (Creature* corpse : nearby)
        {
            if (corpse->IsAlive() || !bot->isAllowedToLoot(corpse))
                continue;
            Loot const* loot = corpse->GetLootForPlayer(bot);
            if (!loot || loot->isLooted())
                continue;
            if (std::ranges::find(state.LootScanQueued, corpse->GetGUID()) != state.LootScanQueued.end())
                continue;   // queued once already: a corpse the queue dropped (nothing in it could be opened) stays dropped
            if (state.LootScanQueued.size() >= 64)
                state.LootScanQueued.erase(state.LootScanQueued.begin());
            state.LootScanQueued.push_back(corpse->GetGUID());
            if (std::none_of(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == corpse->GetGUID(); }))
                state.PendingLoot.emplace_back(corpse->GetGUID(), scanNow);
        }
    }

    if (state.PendingLoot.empty() || bot->IsInCombat())
    {
        // A fight (or an empty queue) ends a loot leg; the next lull plans afresh.
        state.LootLegActive = false;
        return false;
    }

    uint32 const now = getMSTime();
    Creature* nearest = nullptr;
    float nearestDistance = 0.0f;
    std::vector<Creature*> corpses;
    for (auto itr = state.PendingLoot.begin(); itr != state.PendingLoot.end();)
    {
        Creature* const corpse = ObjectAccessor::GetCreature(*bot, itr->first);
        float const distance = corpse ? bot->GetDistance(corpse) : 0.0f;
        if (!corpse || corpse->IsAlive() || !bot->isAllowedToLoot(corpse) || HuntLeavesCorpse(bot, state, corpse)
            || getMSTimeDiff(itr->second, now) > LOOT_QUEUE_MAX_MS || distance > LOOT_QUEUE_RANGE)
        {
            itr = state.PendingLoot.erase(itr);
            continue;
        }
        corpses.push_back(corpse);
        if (!nearest || distance < nearestDistance)
        {
            nearest = corpse;
            nearestDistance = distance;
        }
        ++itr;
    }
    if (!nearest)
    {
        state.LootLegActive = false;
        return false;
    }

    if (!sBotConfig->Loot.Area)
    {
        // One corpse per tick, nearest first, walking to each one out of reach.
        if (nearestDistance > LOOT_REACH)
        {
            BOT_QUEST_DIAG(bot, state, "walking to loot '" + nearest->GetName() + "' (entry " + std::to_string(nearest->GetEntry()) + ")",
                std::to_string(uint32(nearestDistance)) + " yd away");
            MoveTo(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
            return true;
        }

        // The same looting the step's own kill gets (`LootKilledTarget`): the item objective credit and
        // the emptied hunt spawn.
        ObjectGuid const saved = state.AttackTarget;
        state.AttackTarget = nearest->GetGUID();
        LootKilledTarget(bot, state);
        state.AttackTarget = saved == nearest->GetGUID() ? ObjectGuid::Empty : saved;
        state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
            [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == nearest->GetGUID(); }), state.PendingLoot.end());
        return true;
    }

    // Area loot. The leg under way: the yards it walked since the last tick.
    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    if (state.LootLegActive)
    {
        float const moved = std::sqrt((bx - state.LootLegLastX) * (bx - state.LootLegLastX)
            + (by - state.LootLegLastY) * (by - state.LootLegLastY));
        if (moved < 20.0f)
            state.LootLegYards += moved;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }

    // The stand spot: the candidate within LOOT_REACH of the most queued corpses, the nearest one
    // on a tie. Candidates are each corpse, the point short of each corpse by LOOT_REACH on the
    // line from the bot, and the midpoint of each pair.
    auto coverAt = [&](float x, float y, float z, float reach)
    {
        uint32 n = 0;
        for (Creature* corpse : corpses)
            if (corpse->GetExactDist(x, y, z) <= reach)
                ++n;
        return n;
    };
    struct Spot { float x, y, z; };
    std::vector<Spot> candidates;
    for (size_t i = 0; i < corpses.size(); ++i)
    {
        Creature* const a = corpses[i];
        candidates.push_back({ a->GetPositionX(), a->GetPositionY(), a->GetPositionZ() });
        float const d = bot->GetExactDist2d(a);
        if (d > LOOT_REACH)
        {
            float const f = (d - (LOOT_REACH - 2.0f)) / d;
            Spot spot{ bx + (a->GetPositionX() - bx) * f, by + (a->GetPositionY() - by) * f,
                bot->GetPositionZ() + (a->GetPositionZ() - bot->GetPositionZ()) * f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
        for (size_t j = i + 1; j < corpses.size(); ++j)
        {
            Creature* const b = corpses[j];
            Spot spot{ (a->GetPositionX() + b->GetPositionX()) / 2.0f, (a->GetPositionY() + b->GetPositionY()) / 2.0f,
                (a->GetPositionZ() + b->GetPositionZ()) / 2.0f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
    }
    Spot best{ bx, by, bot->GetPositionZ() };
    uint32 bestCount = 0;
    float bestDistance = 0.0f;
    for (Spot const& spot : candidates)
    {
        uint32 const n = coverAt(spot.x, spot.y, spot.z, LOOT_REACH);
        float const d = bot->GetExactDist(spot.x, spot.y, spot.z);
        if (n > bestCount || (n == bestCount && d < bestDistance))
        {
            best = spot;
            bestCount = n;
            bestDistance = d;
        }
    }

    // Where the bot stands already covers the chosen set (or the leg is spent): one pass, here.
    uint32 const legs = state.LootLegActive ? 1 : 0;
    bool const legSpent = state.LootLegActive && getMSTimeDiff(state.LootLegStartMs, now) > LOOT_LEG_MAX_MS;
    if (coverAt(bx, by, bot->GetPositionZ(), LOOT_COVER) >= bestCount || legSpent)
    {
        float const yards = state.LootLegActive ? state.LootLegYards : 0.0f;
        state.LootLegActive = false;
        if (bot->isMoving())
            bot->StopMoving();
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, legs, yards, "lull"))
        {
            // Nothing in reach could be opened from here: those corpses are dropped, never re-walked.
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(bx, by, bot->GetPositionZ()) <= LOOT_COVER || legSpent;
                }), state.PendingLoot.end());
        }
        return true;
    }

    // One leg to the stand spot.
    if (!state.LootLegActive)
    {
        state.LootLegActive = true;
        state.LootLegStartMs = now;
        state.LootLegYards = 0.0f;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }
    BOT_QUEST_DIAG(bot, state, "walking to a loot spot",
        Trinity::StringFormat("{} queued corpse(s) within {:.0f} yd of it, {:.0f} yd away", bestCount, LOOT_REACH, bestDistance));
    if (MoveToArriving(bot, state, best.x, best.y, best.z, 2.0f) == BotMoveOutcome::Arrived)
    {
        // Standing on the spot without covering the set (a height difference): loot what is in reach.
        float const yards = state.LootLegYards;
        state.LootLegActive = false;
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, 1, yards, "lull"))
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(best.x, best.y, best.z) <= LOOT_COVER;
                }), state.PendingLoot.end());
    }
    return true;
}

uint32 BotQuestMgr::RunLootPass(Player* bot, State& state, uint32 legs, float yards, char const* why)
{
    // Every queued corpse within the core's loot range, nearest first.
    std::vector<Creature*> inReach;
    for (auto const& [guid, diedMs] : state.PendingLoot)
        if (Creature* const corpse = ObjectAccessor::GetCreature(*bot, guid))
            if (!corpse->IsAlive() && bot->IsWithinDist(corpse, 30.0f))
                inReach.push_back(corpse);
    std::sort(inReach.begin(), inReach.end(),
        [&](Creature* a, Creature* b) { return bot->GetExactDistSq(a) < bot->GetExactDistSq(b); });

    std::vector<Creature*> opened;
    sBotLootMgr->LootCreatures(bot, inReach, opened);
    if (opened.empty())
        return 0;

    for (Creature* corpse : opened)
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "creature")
            .UInt("entry", corpse->GetEntry()).UInt("guid", corpse->GetGUID().GetCounter()).Str("name", corpse->GetName())
            .UInt("quest", 0).UInt("item", 0).Emit();
        NoteLootedCorpse(bot, state, corpse);
        if (state.AttackTarget == corpse->GetGUID())
            state.AttackTarget.Clear();
    }
    state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
        [&](std::pair<ObjectGuid, uint32> const& entry)
        {
            return std::any_of(opened.begin(), opened.end(), [&](Creature* corpse) { return corpse->GetGUID() == entry.first; });
        }), state.PendingLoot.end());

    BotEvent("Items", "loot", "pass").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .UInt("corpses", opened.size()).UInt("legs", legs).Real("yards", yards).Str("why", why).Emit();
    return uint32(opened.size());
}

namespace
{
    constexpr float HUNT_REST_HEALTH_PCT = 80.0f;   // from here on a hunting bot goes for its next creature
}

bool BotQuestMgr::RunTargetLayer(Player* bot, State& state, BotGuideStep const* step)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestTargetLayer);
    // The yards a fighting stint walks (a vehicle or a flight path is not walking).
    sBotTargetMgr->Odometer(bot, state.Layer, !bot->GetVehicle() && !bot->IsInFlight() && !bot->IsFlying());

    // The hunt's flight to its next creature runs to its landing, bothered or not.
    if (bot->IsFlying() && state.Hunt.Active && !bot->GetVehicle() && !bot->IsInFlight() && HuntInAir(bot, state, getMSTime()))
        return true;
    // A trip flight over the hunt's area ends where the hunt lands, not at the row's point.
    if (step && bot->IsFlying() && !state.Hunt.Active && bot->getAttackers().empty() && !bot->GetVehicle() && !bot->IsInFlight()
        && !bot->HasUnitState(UNIT_STATE_CASTING))
    {
        BuildTargetHints(bot, state, step);
        if (HuntOwns(bot, state, step, getMSTime()) && HuntInAir(bot, state, getMSTime()))
            return true;
    }

    // Riding a vehicle, on a flight path, airborne and unbothered, or mid-cast: nothing to decide.
    if (bot->GetVehicle() || bot->IsInFlight() || (bot->IsFlying() && bot->getAttackers().empty())
        || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    uint32 const now = getMSTime();
    state.LayerFightOrRest = false;
    BuildTargetHints(bot, state, step);
    bool const hunting = HuntOwns(bot, state, step, now);

    // Feign Death (the leaving kit's escape) holds the bot down (`UNIT_STATE_DIED`) until it is cancelled -
    // a player cancels it by moving. Once its threat drop has emptied the attacker list, the bot stands and walks on.
    if (bot->HasAuraType(SPELL_AURA_FEIGN_DEATH) && bot->getAttackers().empty())
    {
        bot->RemoveAurasByType(SPELL_AURA_FEIGN_DEATH);
        bot->SetStandState(UNIT_STAND_STATE_STAND);
        state.HasMoveTarget = false;
        BotEvent("Combat", "retreat", "feign_death_end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Emit();
    }

    // The creature the layer engaged has died: its corpse joins the loot queue, the kill is the
    // step's progress (the watchdog is refreshed), and a grind counts it.
    if (!state.Layer.Target.IsEmpty())
    {
        Creature* const previous = ObjectAccessor::GetCreature(*bot, state.Layer.Target);
        if (!previous || !previous->IsAlive())
        {
            if (previous)
            {
                sBotTargetMgr->NoteKill(state.Layer);
                if (std::none_of(state.PendingLoot.begin(), state.PendingLoot.end(),
                    [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == previous->GetGUID(); }))
                    state.PendingLoot.emplace_back(previous->GetGUID(), now);
                // A corpse holding an item a quest still needs, in reach, is looted now
                // with no walking - in the same pass as every other queued corpse in reach.
                if (sBotConfig->Loot.Area && bot->IsWithinDist(previous, LOOT_COVER)
                    && BotLootMgr::HoldsNeededQuestItem(bot, previous, state.LayerHints.ItemId))
                    RunLootPass(bot, state, 0, 0.0f, "quest_item");
                // An objective's death is the step's progress; clearing the way to it is not, so
                // trash that keeps respawning cannot hold the step's watchdog off forever.
                if (state.Layer.TargetIsObjective && !(hunting && state.Hunt.Clearing))
                    RefreshStepBudget(state, now);
                if (state.GrindStep == state.Step)
                {
                    ++state.GrindKills;
                    BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "kill")
                        .UInt("kills", state.GrindKills).Str("name", previous->GetName()).UInt("entry", previous->GetEntry())
                        .UInt("level", uint32(bot->GetLevel())).Emit();
                }
            }
            if (state.AttackTarget == state.Layer.Target)
                state.AttackTarget.Clear();
            state.Layer.Target.Clear();
        }
    }

    // Nothing on the bot: the corpses before the next pull.
    if (bot->getAttackers().empty() && ServeLootQueue(bot, state))
    {
        if (state.GrindStep == state.Step)
            state.GrindNoMobMs = 0;
        return true;
    }

    if (hunting)
        HuntHints(bot, state, now);
    state.LayerHints.EvAttemptId = state.EvAttemptId;
    state.LayerHints.EvTripId = state.Trip.EvTripId;
    BotTargetDecision const decision = sBotTargetMgr->Decide(bot, state.Layer, state.LayerHints);

    // The leaving phase replaces a retreat in flight (both walk away; only one may steer).
    if (state.Layer.Leaving && state.RetreatActive)
    {
        BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Str("ended_by", "leaving").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
            .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat()).Emit();
        state.RetreatActive = false;
    }

    // The `Bot.Target.Grab.MaxBreakOffs`-th break-off on this grab_and_go step has ended: the step goes
    // down the step-failure path (a relog and one retry, then the stop).
    if (state.Layer.BreakOffsSpent)
    {
        state.Layer.BreakOffsSpent = false;
        if (step && state.Layer.BreakOffStep == state.LayerHints.Step)
        {
            uint32 const questId = ResolveStepQuest(state, *step);
            std::string const detail = Trinity::StringFormat("broke off {} time(s) at this {} step ({}): an attacker "
                "above Bot.Target.MaxLevelAbove or a non-objective elite while solo, max level diff {}",
                state.Layer.BreakOffs, state.Layer.LeaveReason == "travel_break_off" ? "travelling" : "grab_and_go",
                ActionName(step->Action), state.Layer.LeaveMaxLevelDiff);
            state.Layer.BreakOffs = 0;
            state.Layer.BreakOffStep = UINT32_MAX;
            if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
                RecordProblem(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            // A solo bot outclassed by non-objective elites or over-level attackers leaves the quest for good: it is
            // given up, its steps and its dependents' are skipped, the log slot is freed and the set persists
            // with the route cursor. A group's break-off keeps the step-failure path.
            if (!bot->GetGroup() && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE
                && !state.Layer.BreakOffAttackers.empty())
            {
                std::string elites;
                for (auto const& [entry, label] : state.Layer.BreakOffAttackers)
                    elites += Trinity::StringFormat("{}{} ({})", elites.empty() ? "" : ", ", entry, label);
                std::string const why = Trinity::StringFormat("the solo bot is outclassed by [{}]: {}", elites, detail);
                state.Layer.BreakOffAttackers.clear();
                state.Layer.BreakOffAttackersStep = UINT32_MAX;
                GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_STEP_BREAK_OFFS)
                    .Str("then", "skip_quest").Str("elites", elites).Str("detail", why).Emit();
                state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_STEP_BREAK_OFFS });
                LeaveGivenUpQuest(bot, state, questId);
                AbandonLogQuest(bot, questId, why);
                SaveRouteCursor(bot, state);
                return true;
            }
            FailStep(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            return true;
        }
    }

    // A grind's "no mob" clock runs only on ticks the layer had nothing to do (a rest or a loot walk
    // is not an empty grind area).
    if (decision.Verb != BotTargetDecision::Kind::Yield && state.GrindStep == state.Step)
        state.GrindNoMobMs = 0;
    switch (decision.Verb)
    {
        case BotTargetDecision::Kind::Engage:
        {
            state.AttackTarget = decision.Target->GetGUID();
            state.LayerFightOrRest = true;
            if (state.RestActive)
                state.RestExit = "engage";
            // One of the open condition `use` row's creatures that attacked the bot gets the item before the fight.
            if (UseConditionItemBeforeFight(bot, state, decision.Target))
            {
                state.LayerFightOrRest = true;
                return true;
            }
            // The use row's action bar spell credits on its hit: it is cast at the creature before the fight kills it.
            if (UseOverrideBarBeforeFight(bot, state, decision.Target))
                return true;
            bool const item = decision.IsObjective && state.LayerHints.ItemId;
            EngageObjectiveCreature(bot, state, decision.Target, decision.IsObjective ? state.LayerHints.QuestId : 0,
                item ? state.LayerHints.ItemId : 0, !item);
            return true;
        }
        case BotTargetDecision::Kind::Rest:
            // The rest line's last stretch is for a pull that has nobody chosen: the hunt weighs each pull, and the bot
            // recovers on its way to the next creature.
            if (hunting && !decision.RestReady && !state.RestActive && bot->GetHealthPct() >= HUNT_REST_HEALTH_PCT)
                break;
            // The hunt rests outside every reach: it goes there first.
            if (hunting && state.Hunt.Now != BotHunt::State::Phase::Wait)
                state.Hunt.PhaseMs = state.Hunt.HasSafe ? state.Hunt.PhaseMs : now;     // a rest is not travel time
            if (hunting && !state.RestActive && HuntToSafety(bot, state, now, "rest"))
            {
                state.LayerFightOrRest = true;
                return true;
            }
            // A refused rest (a harmful spot, no safe point) falls through as a Yield.
            if (RestInPlace(bot, state, decision.RestPct, decision.RestMana, decision.RestReady))
            {
                state.LayerFightOrRest = true;
                return true;
            }
            break;
        case BotTargetDecision::Kind::Hold:
            // Held in a fight, the bot does not chase what stands in the hold creature's reach.
            if (decision.StopAttack && bot->GetVictim())
                StopCombat(bot, state);
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            // An approach hold has its own limits (Bot.Approach.PackWaitMs, Bot.Approach.HoldMaxMs): charged to the step's
            // interaction clock as well, a step whose budget is no longer than the limit fails before the hold ends.
            if (state.Layer.LaneHold)
                state.LayerFightOrRest = true;
            return true;
        case BotTargetDecision::Kind::Walk:
            // The approach lane goes round a block through a detour point; the step walks on from there.
            if (bot->GetVictim())
                StopCombat(bot, state);
            MoveToArriving(bot, state, decision.WalkX, decision.WalkY, decision.WalkZ, 2.0f, /*allowFly*/ false, "approach");
            return true;
        case BotTargetDecision::Kind::Yield:
            break;
    }

    // Yielded: a victim the layer no longer wants is let go - a pick it dropped, or an attacker a
    // travelling bot outruns instead of answering.
    if (bot->GetVictim())
        StopCombat(bot, state);

    // A break-off walks away from what is on the bot (the step would walk it into the grab); a
    // leaving after the grab yields to the next step, which walks on.
    bool const travelLeave = state.Layer.Leaving && state.Layer.LeaveReason == "travel_break_off";
    if (state.Layer.Leaving && (state.Layer.LeaveReason == "break_off" || travelLeave))
    {
        if (now >= state.Layer.LeaveMoveMs)
        {
            state.Layer.LeaveMoveMs = now + BOT_RETREAT_REAIM_MS;
            float centreX = 0.0f;
            float centreY = 0.0f;
            uint32 count = 0;
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive())
                {
                    // A travelling break-off sheds the chase at the creature's leash from its home: away from the home.
                    float ax = attacker->GetPositionX();
                    float ay = attacker->GetPositionY();
                    if (Creature* const creature = attacker->ToCreature(); creature && travelLeave)
                        creature->GetHomePosition().GetPosition(ax, ay);
                    centreX += ax;
                    centreY += ay;
                    ++count;
                }
            float dirX = count ? bot->GetPositionX() - centreX / float(count) : 0.0f;
            float dirY = count ? bot->GetPositionY() - centreY / float(count) : 0.0f;
            float const length = std::sqrt(dirX * dirX + dirY * dirY);
            if (length < 0.5f)
            {
                // On top of it: away from the grab point's step, else straight on.
                dirX = std::cos(bot->GetOrientation());
                dirY = std::sin(bot->GetOrientation());
            }
            else
            {
                dirX /= length;
                dirY /= length;
            }
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            float const distance = sBotConfig->Target.Leave.ClearYd + 10.0f;
            PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY);
            state.HasMoveTarget = false;
            MoveTo(bot, state, x, y, z);
        }
        return true;
    }
    if (hunting && step && !state.Layer.Leaving)
    {
        // In a fight whose attackers just died or turned back the bot stands: the row's own action would walk it into the area.
        if (bot->IsInCombat())
        {
            state.LayerFightOrRest = true;
            return true;
        }
        return AdvanceHunt(bot, state, *step, now);
    }
    return false;
}

void BotQuestMgr::StepKillObjectiveEntries(Player* bot, State& state, BotGuideStep const& step, std::vector<uint32>& entries) const
{
    entries.clear();
    if (step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob)
        return;
    uint32 const questId = ResolveStepQuest(state, step);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return;

    auto const add = [&entries](uint32 entry)
    {
        if (entry && std::ranges::find(entries, entry) == entries.end())
            entries.push_back(entry);
    };
    for (uint32 entry : step.NpcEntries())
        add(entry);
    if (step.QuestId != questId || step.ObjectiveIndex < 1)
        return;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    QuestObjective const* const objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        return;
    if (IsGuideQuestObjectiveDone(bot, questId, *objective))
    {
        entries.clear();
        return;
    }
    if (objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
        && sObjectMgr->GetCreatureTemplate(uint32(objective->ObjectID)))
        add(uint32(objective->ObjectID));
    if (!state.Route)
        return;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    for (BotGuideStep const& row : steps)
        if (row.Order == step.Order && &row != &step && row.QuestId == step.QuestId && row.ObjectiveIndex == step.ObjectiveIndex
            && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
            for (uint32 entry : row.NpcEntries())
                add(entry);
    // Rows naming only a credit entry the world never spawns hunt the creatures that give the credit.
    if (objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
        && std::ranges::none_of(entries, [](uint32 entry) { return BotQuestDetail::CreatureEntryIsSpawned(entry); }))
        for (uint32 entry : BotQuestDetail::GetKillCreditCreatures(uint32(objective->ObjectID)))
            add(entry);
    // A progress bar takes any mix of the creatures that fill it: those the step's rows give by name only (the guide's
    // singular may lack a last letter), or all of them when no row names one.
    std::vector<uint32> fillers;
    BotQuestDetail::AddProgressBarKillTargets(bot, questId, objective, fillers);
    if (!fillers.empty())
    {
        bool named = !entries.empty();
        for (BotGuideStep const& row : steps)
            if (row.Order == step.Order && row.QuestId == step.QuestId && row.ObjectiveIndex == step.ObjectiveIndex && !row.NpcName.empty()
                && row.NpcEntries().empty() && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
                for (uint32 entry : fillers)
                    if (CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry); info && info->Name.starts_with(row.NpcName))
                    {
                        named = true;
                        add(entry);
                    }
        if (!named)
            for (uint32 entry : fillers)
                add(entry);
    }
    DropOutmatchedTargets(state, questId, entries);
}

void BotQuestMgr::StepGroupEntries(State const& state, std::vector<uint32>& npcs, std::vector<uint32>& kills) const
{
    npcs.clear();
    kills.clear();
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[state.Step].Order;
    uint32 first = state.Step;
    uint32 end = state.Step + 1;
    while (first > 0 && steps[first - 1].Order == order)
        --first;
    while (end < steps.size() && steps[end].Order == order)
        ++end;
    for (uint32 i = first; i < end; ++i)
    {
        // The NPC whose talk summons the creatures a row fights, for a row that names only the last of them.
        if (steps[i].QuestId && steps[i].ObjectiveIndex >= 1)
            if (Quest const* const quest = sObjectMgr->GetQuestTemplate(steps[i].QuestId))
                if (QuestObjective const* const own = GetGuideQuestObjective(quest, steps[i].ObjectiveIndex))
                    if (uint32 const talker = SummoningTalkNpc(*own, steps[i].GossipOptionId); talker && !std::ranges::contains(npcs, talker))
                        npcs.push_back(talker);
        for (uint32 entry : steps[i].NpcEntries())
        {
            if (std::ranges::find(npcs, entry) == npcs.end())
                npcs.push_back(entry);
            if ((steps[i].Action == BotGuideAction::Kill || steps[i].Action == BotGuideAction::Mob)
                && std::ranges::find(kills, entry) == kills.end())
                kills.push_back(entry);
        }
    }
}

bool BotQuestMgr::RetreatFromFight(Player* bot, State& state)
{
    if (!sBotConfig->Retreat.Enabled)
    {
        // A reload can turn the retreat off mid-flight; a stale one must not
        // keep the step frozen.
        state.RetreatActive = false;
        return false;
    }

    uint32 const now = getMSTime();

    // A seated bot cannot walk away - the vehicle carries it (Crowley's Horse 35231 runs its own path for
    // 14212) - and a retreat returning true holds the step action that casts the vehicle's spells. No retreat starts
    // while seated, and one in flight ends the tick the bot is seated.
    if (bot->GetVehicle())
    {
        if (state.RetreatActive)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "seated").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
                .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat())
                .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Emit();
            state.RetreatActive = false;
            state.HasMoveTarget = false;
        }
        return false;
    }

    // What the decision is made on: the live enemies on the bot (the same list
    // the rotation defends itself from) and how hurt the bot is. The attacker
    // centre is the direction the regroup walks away from.
    uint32 attackers = 0;
    float attackerX = 0.0f;
    float attackerY = 0.0f;
    std::string attackersText;
    BotGuideStep const* const routeStep = (state.Route && state.Step < state.Route->Steps.size())
        ? &state.Route->Steps[state.Step] : nullptr;
    std::vector<uint32> const killEntries = routeStep
        && (routeStep->Action == BotGuideAction::Kill || routeStep->Action == BotGuideAction::Mob)
        ? routeStep->NpcEntries() : std::vector<uint32>{};
    bool killTargetOn = false;
    // The step's point, when the step works an objective in the world: the spot the bot has to stand on.
    float goalX = 0.0f;
    float goalY = 0.0f;
    float goalZ = 0.0f;
    bool const hasGoal = routeStep && IsObjectiveLegAction(routeStep->Action) && !state.RetreatActive
        && !bot->getAttackers().empty() && state.RetreatCount >= uint32(BOT_RETREAT_OBJECTIVE_RETREATS)
        && sBotGuideMgr->ResolveCoordinate(bot, *routeStep, goalX, goalY, goalZ);
    bool goalInCamp = false;
    std::vector<uint32> groupNpcs;
    std::vector<uint32> groupKills;
    StepGroupEntries(state, groupNpcs, groupKills);
    uint32 eventSummons = 0;

    for (Unit* attacker : bot->getAttackers())
    {
        if (!attacker || !attacker->IsAlive())
            continue;

        ++attackers;
        if (BotTargetMgr::IsStepEventSummon(attacker, groupNpcs, groupKills))
            ++eventSummons;
        if (std::ranges::find(killEntries, attacker->GetEntry()) != killEntries.end())
            killTargetOn = true;
        if (hasGoal && !goalInCamp)
        {
            float homeX = attacker->GetPositionX();
            float homeY = attacker->GetPositionY();
            if (Creature const* const creature = attacker->ToCreature())
                creature->GetHomePosition().GetPosition(homeX, homeY);
            goalInCamp = attacker->GetExactDist2d(goalX, goalY) <= BOT_RETREAT_GOAL_CAMP_YD
                || std::hypot(homeX - goalX, homeY - goalY) <= BOT_RETREAT_GOAL_CAMP_YD;
        }
        attackerX += attacker->GetPositionX();
        attackerY += attacker->GetPositionY();

        // Enough of the pack to name in the log, not the whole camp.
        if (attackers <= 4)
            attackersText += Trinity::StringFormat("{}{} (entry {}, level {}, {:.0f}% hp)",
                attackersText.empty() ? "" : ", ", attacker->GetName(), attacker->GetEntry(),
                uint32(attacker->GetLevelForTarget(bot)), attacker->GetHealthPct());
    }

    float const healthPct = bot->GetHealthPct();
    char const* const action = (state.Route && state.Step < state.Route->Steps.size())
        ? ActionName(state.Route->Steps[state.Step].Action) : "?";

    // --- A retreat already in flight ---------------------------------------
    if (state.RetreatActive)
    {
        uint32 const maxMs = uint32(std::max(0, sBotConfig->Retreat.MaxMs));
        float const recoverPct = sBotConfig->Retreat.RecoverPct;

        bool const clear = attackers == 0;
        bool const recovered = healthPct >= recoverPct;
        bool const expired = maxMs && now - state.RetreatStartMs >= maxMs;

        // Over when the bot is out of the fight *and* back on its feet:
        // the one exit the retreat is for.
        if (clear && recovered)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "recovered").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            // Drop the enemy the bot was holding and the chase the step had
            // installed, so the step re-approaches from a clean slate. This is
            // the retreat's own decision to stop swinging, not a change to
            // self-defence: the rotation re-acquires the moment anything hits
            // the bot again.
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        // The budget's own purpose is the *route's*: a bot chased forever must not
        // stand in a corner. When it is spent the step resumes and
        // the target layer fights whatever is still on the bot (attackers first); the
        // projection then decides afresh whether the fight is worth breaking off again.
        if (expired)
        {
            // A bot the fight followed out is not turned round again at once - it fights
            // for `Bot.Retreat.CooldownMs` (the floor and the projection are held off meanwhile).
            if (attackers)
                state.RetreatQuietUntilMs = now + uint32(std::max(0, sBotConfig->Retreat.CooldownMs));
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "budget").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        if (attackers)
        {
            // Still being chased: keep opening the gap. The walk is re-aimed on
            // a timer because a blocked spline leaves the point generator
            // installed but motionless - the destination is recomputed from the
            // bot's *current* position along the same direction, so the retreat
            // is monotone and never turns back into the pack.
            if (now >= state.RetreatMoveMs)
            {
                state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;

                // A re-aim that follows a walk which did *not* move the bot is not a
                // running line, it is a blocked one - and `MoveTo`'s de-duplication
                // (same point within 0.5 yd -> no new spline) would then skip every
                // retry, leaving the bot standing in the fight.
                // The line is then re-chosen without the straight-away direction.
                // While the line *is* working it is kept as it is:
                // a direction that jitters every re-aim is not monotone, and the
                // scored pick is a creature-grid search per candidate.
                float const progressYd = sBotConfig->Retreat.ProgressYd;
                bool const moved = (state.RetreatLastX != 0.0f || state.RetreatLastY != 0.0f)
                    && bot->GetExactDist2d(state.RetreatLastX, state.RetreatLastY) >= progressYd;

                float const distance = sBotConfig->Retreat.Distance;
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                float dirX = state.RetreatDirX;
                float dirY = state.RetreatDirY;
                uint32 newHostiles = 0;
                bool reachShort = false;
                bool wet = false;

                if (moved)
                {
                    // The line is walked on the bot's floor; one that stops short is re-picked. Each re-aim
                    // extends the walk by a fresh `distance` from where the bot stands, so the continued line is
                    // scored like a new one: a line that now ends beside a creature not yet in the fight is re-picked.
                    RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
                    x = line.X;
                    y = line.Y;
                    z = line.Z;
                    reachShort = line.Reach < distance * 0.5f;
                    wet = line.Wet || IsHarmfulLiquidAt(bot, x, y, z);
                    newHostiles = CountNewHostiles(bot, x, y,
                        std::max(0.0f, sBotConfig->Retreat.SafeRadius));
                }

                if (!moved || reachShort || newHostiles || wet) // a working line that now leads into lava is re-picked
                {
                    newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ true, x, y, z, dirX, dirY, &wet);
                }

                // A bot already out of the fight's first spot whose every line runs into creatures not yet
                // in the fight stops there: the walk would pull the next pack onto the chasers. The step
                // resumes and the target layer fights the chasers where the bot stands. So does a bot whose every line leads
                // through lava or slime: the chasers follow it through, and the liquid hurts the bot alone.
                if (wet || (moved && newHostiles))
                {
                    state.RetreatQuietUntilMs = now + uint32(std::max(0, sBotConfig->Retreat.CooldownMs));
                    BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                        .Str("ended_by", wet ? "no_dry_line" : "no_safe_line").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                        .Real("recover_pct", recoverPct).UInt("attackers", attackers).UInt("new_hostiles", newHostiles)
                        .Bool("in_combat", bot->IsInCombat()).Emit();
                    state.RetreatActive = false;
                    StopCombat(bot, state);
                    return false;       // the step's own action runs on this tick
                }

                // DIAG: the blocked line is the case worth a line of its
                // own - the working ones are cheap and repetitive, and the cycle's
                // own start line already names the chosen line and its score.
                if (!moved)
                    BotEvent("Combat", "retreat", "blocked").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                        .Real("at_x", bot->GetPositionX()).Real("at_y", bot->GetPositionY()).Real("at_z", bot->GetPositionZ())
                        .Real("hp", healthPct).UInt("attackers", attackers).Real("progress_yd", progressYd)
                        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("away_yd", bot->GetExactDist2d(x, y))
                        .UInt("new_hostiles", newHostiles).Real("in_s", float(now - state.RetreatStartMs) / 1000.0f).Emit();

                state.RetreatDirX = dirX;
                state.RetreatDirY = dirY;
                state.RetreatLastX = bot->GetPositionX();
                state.RetreatLastY = bot->GetPositionY();
                state.RetreatX = x;
                state.RetreatY = y;
                state.RetreatZ = z;

                // A blocked line must not be re-issued through the de-duplication.
                if (!moved)
                    state.HasMoveTarget = false;

                MoveTo(bot, state, x, y, z);
            }
        }
        else if (now >= state.RetreatLogMs)
        {
            // Out of the fight but not recovered: the regroup proper. Logged on
            // a timer because it is a wait, and the wait is the evidence.
            state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
            BotEvent("Combat", "retreat", "regroup").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                .Str("action", action).Real("hp", healthPct).Real("recover_pct", recoverPct).Emit();
        }

        // The step does not run while the bot is breaking off: that is what
        // stops `DoKill` from walking it straight back into the mobs.
        return true;
    }

    // --- Should a retreat start? -------------------------------------------
    // Something has to be hitting the bot: an attacker is the shape of "this step's fight is on".
    if (!attackers)
        return false;
    if (state.RetreatQuietUntilMs && int32(state.RetreatQuietUntilMs - now) > 0)
        return false;

    // A lone attacker follows the bot and keeps hitting it for the whole retreat, so running never
    // sheds it: the bot stays and fights it out with its own heals.
    if (attackers == 1)
        return false;

    // The fight's projection - time to die against time to kill, from the target
    // layer's samples - and a health floor whatever the numbers. How many attackers there are is
    // not itself a reason: a bot that kills them faster than they kill it stays.
    float timeToDie = 0.0f;
    float timeToKill = 0.0f;
    bool const losing = sBotTargetMgr->ProjectsLoss(bot, state.Layer, timeToDie, timeToKill);

    float const healthLine = sBotConfig->Retreat.FloorPct;
    bool const lowHealth = healthLine > 0.0f && healthPct <= healthLine;

    // Every creature of a broken-off fight walks home and returns to full health, so a retreat from a fight that
    // holds the step's own goal - its kill target is an attacker, or its point lies in the attackers' camp (within
    // BOT_RETREAT_GOAL_CAMP_YD of an attacker or its home) - keeps only the kills already made, and the next approach
    // meets the same camp. After BOT_RETREAT_OBJECTIVE_RETREATS retreats on this step the projection no longer breaks
    // such a fight off: the bot fights until the health floor, and the kills it makes on the way stay made for the
    // next pull.
    bool const committed = (killTargetOn || goalInCamp) && state.RetreatCount >= uint32(BOT_RETREAT_OBJECTIVE_RETREATS);
    if (losing && committed && !lowHealth && now >= state.RetreatLogMs)
    {
        state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
        BotEvent("Combat", "retreat", "committed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
            .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).UInt("attackers", attackers)
            .UInt("retreats", state.RetreatCount).Bool("kill_target_on", killTargetOn).Bool("goal_in_camp", goalInCamp)
            .Str("attackers_text", attackersText).Emit();
    }

    // A summon of the step's own event on the bot (a wave its quest NPC sent, or the step's kill target summoned) is a
    // fight the bot started and the event's goal: breaking it off despawns the event and the next try starts it over,
    // so the projection never breaks it off. The health floor still does.
    if (eventSummons && !lowHealth)
    {
        if (losing && now >= state.RetreatLogMs)
        {
            state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
            BotEvent("Combat", "retreat", "event_held").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
                .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).UInt("attackers", attackers)
                .UInt("event_summons", eventSummons).Str("attackers_text", attackersText).Emit();
        }
        return false;
    }

    if ((!losing || committed) && !lowHealth)
        return false;

    // The fight is nearly won: finish it. Retreating from a kill that is one
    // swing away throws away the loot and the credit for nothing - this is what
    // keeps a fight the bot *can* win fought to the end.
    if (Unit* const victim = bot->GetVictim())
    {
        float const finishPct = sBotConfig->Retreat.FinishPct;
        if (victim->IsAlive() && finishPct > 0.0f && victim->GetHealthPct() <= finishPct)
            return false;
    }

    // The escape point: still the way the reference's flee
    // geometry does it - a point away from everything that is hitting the bot -
    // but *scored*, so the line that runs into a creature the fight has not
    // picked up yet is not taken. A bot standing on the centre has no direction
    // to run in, so it keeps facing forward instead.
    float const distance = sBotConfig->Retreat.Distance;
    float dirX = bot->GetPositionX() - attackerX / float(attackers);
    float dirY = bot->GetPositionY() - attackerY / float(attackers);
    float const length = std::sqrt(dirX * dirX + dirY * dirY);

    if (length < 0.5f)
    {
        dirX = std::cos(bot->GetOrientation());
        dirY = std::sin(bot->GetOrientation());
    }
    else
    {
        dirX /= length;
        dirY /= length;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool wet = false;
    uint32 const newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY, &wet);
    if (wet)
    {
        state.RetreatQuietUntilMs = now + uint32(std::max(0, sBotConfig->Retreat.CooldownMs));
        BotEvent("Combat", "retreat", "no_dry_line").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Real("hp", healthPct)
            .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).UInt("attackers", attackers).Emit();
        return false;
    }

    state.RetreatActive = true;
    sBotFightMgr->OnRetreat(bot);
    state.RetreatStartMs = now;
    // The first walk is issued below; the first re-aim waits one interval. A re-aim on the
    // next tick would measure the bot's progress over ~0.2 s and report 'the line is blocked' for a line
    // that has not had time to move the bot 2 yd.
    state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;
    state.RetreatLogMs = 0;
    state.RetreatDirX = dirX;
    state.RetreatDirY = dirY;
    state.RetreatLastX = bot->GetPositionX();
    state.RetreatLastY = bot->GetPositionY();
    ++state.RetreatCount;
    if (eventSummons)
        ++state.EventRetreats;

    state.RetreatX = x;
    state.RetreatY = y;
    state.RetreatZ = z;

    // The same `MOTION_SLOT_ACTIVE` point walk the follow and the assist use, so
    // the ownership of the movement generator stays in one place.
    MoveTo(bot, state, x, y, z);

    BotEvent("Combat", "retreat", "start").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
        .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).Bool("losing", losing).UInt("attackers", attackers)
        .UInt("event_summons", eventSummons)
        .Real("distance", distance).UInt("new_hostiles", newHostiles).UInt("retreat_no", state.RetreatCount)
        .Bool("kill_target_on", killTargetOn).Bool("goal_in_camp", goalInCamp).Bool("committed", committed)
        .Str("attackers_text", attackersText).Emit();

    return true;
}
bool BotQuestMgr::IsApproaching(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && BotTargetMgr::IsApproaching(stp->Layer);
}

bool BotQuestMgr::IsLeaving(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && BotTargetMgr::IsLeaving(stp->Layer);
}

bool BotQuestMgr::IsRetreating(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && (*stp).RetreatActive;
}

void BotQuestMgr::CloseRetreat(Player* bot, char const* endedBy)
{
    if (!bot)
        return;
    State* const stp = FindState(bot->GetGUID());
    if (!stp || !(*stp).RetreatActive)
        return;
    State& state = *stp;
    uint32 attackers = 0;
    for (Unit* const a : bot->getAttackers())
        if (a && a->IsAlive())
            ++attackers;
    BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .Str("ended_by", endedBy).UInt("ms", getMSTime() - state.RetreatStartMs).Real("hp", bot->IsAlive() ? bot->GetHealthPct() : 0.0f)
        .Real("recover_pct", sBotConfig->Retreat.RecoverPct)
        .UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
    state.RetreatActive = false;
}

void BotQuestMgr::NoteBotKilled(Player* bot, Unit* killer)
{
    if (!bot || !killer || killer == bot || !killer->IsAlive())
        return;
    Creature const* const creature = killer->ToCreature();
    if (!creature)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || !stp->Route || stp->Step >= stp->Route->Steps.size())
        return;
    State& state = *stp;
    BotGuideStep const& step = state.Route->Steps[state.Step];

    // An objective creature of the step: one the target layer was handed, one the row names, or the creature an open
    // kill objective of the step's quest counts (itself or its kill credit).
    uint32 const entry = creature->GetEntry();
    bool objective = std::ranges::find(state.LayerHints.Entries, entry) != state.LayerHints.Entries.end();
    if (!objective)
    {
        std::vector<uint32> const named = step.NpcEntries();
        objective = std::ranges::find(named, entry) != named.end();
    }
    uint32 const questId = ResolveStepQuest(state, step);
    if (!objective && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId))
        {
            CreatureTemplate const* const cInfo = creature->GetCreatureTemplate();
            for (QuestObjective const& o : quest->GetObjectives())
            {
                if (o.Type != QUEST_OBJECTIVE_MONSTER || o.ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, questId, o))
                    continue;
                uint32 const credit = uint32(o.ObjectID);
                if (credit == entry || std::ranges::find(cInfo->KillCredit, credit) != std::end(cInfo->KillCredit))
                {
                    objective = true;
                    break;
                }
            }
        }
    if (!objective)
        return;

    float const hpPct = creature->GetHealthPct();
    if (hpPct < OUTMATCHED_TARGET_HP_PCT)
        return;

    state.OutmatchedDeaths = state.OutmatchedEntry == entry ? state.OutmatchedDeaths + 1 : 1;
    state.OutmatchedEntry = entry;
    state.OutmatchedName = creature->GetName();
    state.OutmatchedHpPct = hpPct;
}
