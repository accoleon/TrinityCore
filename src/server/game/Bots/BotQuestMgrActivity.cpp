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

// BotQuestMgr: the step's event spans and activity segments (Act*), and the step diagnostics.

#include "GitRevision.h"
#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "Config.h"
#include "AreaTriggerDataStore.h"
#include "BotGuideMgr.h"
#include "BotTravelMgr.h"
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
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

void BotQuestMgr::ActFlush(State::Activity& a, int64 now)
{
    // The interval since the last flush goes to the class of the last update, so every ms is counted once.
    if (a.LastMs)
        a.Ms[size_t(a.Cur)] += now - a.LastMs;
    a.LastMs = now;
}

void BotQuestMgr::ActSnap(State::Activity const& a, State::ActivitySnap& snap)
{
    snap.Open = true;
    snap.AtMs = a.LastMs;
    std::copy(std::begin(a.Ms), std::end(a.Ms), std::begin(snap.Ms));
    snap.OdometerYd = a.OdometerYd;
    snap.Repaths = a.Repaths;
    snap.MaxStepYd = 0.0;
}

BotSpanTotals BotQuestMgr::ActTotals(State::Activity const& a, State::ActivitySnap const& snap)
{
    BotSpanTotals t;
    for (size_t i = 0; i < BOT_ACTIVITY_CLASSES; ++i)
        t.Ms[i] = a.Ms[i] - snap.Ms[i];
    t.OdometerYd = a.OdometerYd - snap.OdometerYd;
    t.MaxStepYd = snap.MaxStepYd;
    t.Repaths = a.Repaths - snap.Repaths;
    return t;
}

int64 BotQuestMgr::ActEdgeBegin(State& state)
{
    int64 const now = BotEventLog::NowMs();
    ActFlush(state.Act, now);
    ActSegEnd(state, now, "span");
    return now;
}

void BotQuestMgr::ActEdgeEnd(State& state, int64 now)
{
    if (!state.Act.Ending && state.Act.Guid && sBotEventLog->Enabled())
        ActSegStart(state, now);
}

void BotQuestMgr::ActSegStart(State& state, int64 at)
{
    State::Activity& a = state.Act;
    ActSnap(a, a.Seg);
    a.Seg.AtMs = at;
    a.SegWritten = false;
    a.SegId = 0;
    BotEventLog::SegmentOpen& r = a.SegRow;
    r.Guid = a.Guid;
    r.AttemptId = state.EvAttemptId;
    r.TripId = state.Trip.EvTripId;
    r.HopId = state.Trip.EvHopId;
    r.OpenedMs = at;
    r.Goal = GetBotGoalName(BotGoal(a.Goal));
    r.Situation = BotSituationName(BotSituation(a.Situation));
    r.TargetGuid = a.Target.IsEmpty() ? 0 : a.Target.GetCounter();
    r.TargetEntry = a.Target.IsEmpty() ? 0 : a.Target.GetEntry();
    r.Activity = BotActivityClassName(a.Cur);
}

void BotQuestMgr::ActSegWrite(State& state)
{
    State::Activity& a = state.Act;
    if (a.Seg.Open && !a.SegWritten)
    {
        a.SegId = sBotEventLog->OpenSegment(a.SegRow);
        a.SegWritten = true;
    }
}

void BotQuestMgr::ActSegEnd(State& state, int64 at, char const* endedBy)
{
    State::Activity& a = state.Act;
    if (!a.Seg.Open)
        return;
    a.Seg.Open = false;
    if (!a.SegWritten && at == a.SegRow.OpenedMs)
        return;     // closed in the ms it opened: never written
    ActSegWrite(state);

    // Where the running point movement stands: its path result and the distance left along its spline.
    int32 pathResult = -1;
    double pathLeft = -1.0;
    if (a.PointActive)
    {
        pathResult = a.PathResult;
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(a.Guid)))
        {
            Movement::MoveSpline const* spline = bot->movespline.get();
            if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || spline->Finalized())
                pathLeft = 0.0;
            else
            {
                // The rest of the current spline segment, then every segment after it.
                auto const& sp = spline->_Spline();
                int32 const last = sp.last();
                int32 const next = spline->_currentSplineIdx() + 1;
                pathLeft = 0.0;
                if (next <= last)
                {
                    G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
                    pathLeft = (sp.getPoint(next) - here).length();
                    for (int32 i = next; i < last; ++i)
                        pathLeft += (sp.getPoint(i + 1) - sp.getPoint(i)).length();
                }
            }
        }
    }
    sBotEventLog->CloseSegment(at, a.SegId, endedBy, ActTotals(a, a.Seg), pathResult, pathLeft);
}

void BotQuestMgr::UpdateActivity(Player* bot)
{
    if (!sBotEventLog->Enabled())
        return;

    State* sp = nullptr;
    char const* change = nullptr;
    int64 now = 0;
    BotActivityClass c = BotActivityClass::Unclassified;
    uint8 goal = 0, situation = 0;
    ObjectGuid target;
    double step = 0.0;
    bool sameMap = false, newMove = false;
    {
        BotPerf::Scope const perfScope(BotPerf::Id::BotActivity);
        BotGoal const g = sBotMgr->GetBotGoal(bot);
        sp = FindState(bot->GetGUID());
        if (!sp)
        {
            // A bot that is not questing has no controller state and no spans: nothing to account into.
            if (g != BotGoal::Questing)
                return;
            sp = &StateFor(bot->GetGUID());
        }
        State& state = *sp;
        State::Activity& a = state.Act;
        if (a.Ending)
            return;
        a.Guid = bot->GetGUID().GetCounter();
        now = BotEventLog::NowMs();

        // The move since the last update: 2D, same map only (a map change is a teleport: counted 0).
        float const x = bot->GetPositionX(), y = bot->GetPositionY();
        sameMap = a.HasPos && a.Map == bot->GetMapId();
        if (sameMap)
            step = std::hypot(double(x) - a.X, double(y) - a.Y);
        bool const moved = step > 0.01;

        // Re-path, the one definition: an update that finds a point movement running a spline id it has not seen
        // before (a new MovePoint, a leg handed over, or the point generator relaunching its path).
        bool const point = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        if (point && !bot->movespline->Finalized() && bot->movespline->GetId() != a.SplineId)
        {
            a.SplineId = bot->movespline->GetId();
            newMove = true;
            G3D::Vector3 const& end = bot->movespline->FinalDestination();
            uint32 pathType = 0;
            a.PathResult = BotSteer::LegPathResult(bot->GetGUID(), end.x, end.y, pathType) ? int32(pathType) : -1;
        }

        // The classes, the first that matches wins.
        bool interaction = !bot->GetLootGUID().IsEmpty();
        if (!interaction)
        {
            ObjectGuid const src = bot->PlayerTalkClass->GetInteractionData().SourceGuid;
            if (!src.IsEmpty())
                if (WorldObject const* o = ObjectAccessor::GetWorldObject(*bot, src))
                    interaction = bot->IsWithinDist(o, 10.0f);
        }
        if (!bot->IsAlive() || bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
            c = BotActivityClass::Dead;
        else if (bot->IsInFlight() || bot->GetTransport() || bot->GetVehicle() || bot->IsBeingTeleported() || bot->IsFlying()
            || (a.HasPos && !sameMap))
            c = BotActivityClass::Transit;
        else if (bot->IsInCombat())
            c = BotActivityClass::Combat;
        else if (state.RetreatActive)
            c = BotActivityClass::Retreat;
        else if (state.RestActive)
            c = BotActivityClass::Rest;
        else if (bot->IsNonMeleeSpellCast(false) || interaction)
            c = BotActivityClass::Cast;
        else if (!a.HasPos)
            c = BotActivityClass::Unclassified;     // no movement reading yet (the first update)
        else if (point && moved)
            c = BotActivityClass::Walking;
        else if (moved)
            c = BotActivityClass::MovingOther;
        else
            c = BotActivityClass::Standing;

        goal = uint8(g);
        situation = uint8(state.Layer.Situation);
        target = state.Layer.Target;

        if (a.Seg.Open)
        {
            if (goal != a.Goal)
                change = "goal";
            else if (situation != a.Situation)
                change = "situation";
            else if (target != a.Target)
                change = "target";
            else if (c != a.Cur)
                change = "activity";
            else if (newMove)
                change = "move";
        }

        a.PointActive = point;
        a.HasPos = true;
        a.Map = bot->GetMapId();
        a.X = x;
        a.Y = y;
    }

    State& state = *sp;
    State::Activity& a = state.Act;
    // A segment that changes ends at the last flush and the next starts there: the interval since belongs to the
    // new one, whose class it is counted in.
    bool const first = !a.LastMs;
    if (change)
        ActSegEnd(state, a.LastMs, change);
    a.Goal = goal;
    a.Situation = situation;
    a.Target = target;
    a.Cur = c;
    if (first)
        a.LastMs = now;
    if (!a.Seg.Open)
        ActSegStart(state, a.LastMs);

    ActFlush(a, now);
    if (sameMap)
    {
        a.OdometerYd += step;
        for (State::ActivitySnap* snap : { &a.Attempt, &a.Trip, &a.Hop, &a.Seg })
            if (snap->Open && step > snap->MaxStepYd)
                snap->MaxStepYd = step;
    }
    if (newMove)
        ++a.Repaths;
    ActSegWrite(state);
}
void BotQuestMgr::DiagEnterStep(Player* bot, State& state, BotGuideStep const& step)
{
    if (!sBotConfig->Questing.Debug || state.DiagEnteredStep == state.Step)
        return;
    state.DiagEnteredStep = state.Step;

    // The cursor itself: without this a step that neither fails nor times out
    // (a `talk`, a `goto` already reached, a silent skip) is invisible.
    GuideEv("step", "diag", bot, state).Str("kind", "cursor").UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0)
        .Str("action", ActionName(step.Action)).UInt("quest", step.QuestId).UInt("npc", step.NpcId)
        .Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string("no_coordinate")).Emit();
}

void BotQuestMgr::DiagStep(Player* bot, State& state, std::string const& reason, std::string const& detail)
{
    if (!sBotConfig->Questing.Debug)
        return;

    // The controller retries the current step every ACTION_INTERVAL_MS, so log
    // each distinct reason once per step. Only `reason` is the throttle key:
    // callers must keep it stable and put anything that changes while the step
    // retries (e.g. a shrinking travel distance) into `detail`.
    if (state.DiagStepIndex == state.Step && state.DiagReason == reason)
        return;
    state.DiagStepIndex = state.Step;
    state.DiagReason = reason;

    BotGuideStep const* step = (state.Route && state.Step < state.Route->Steps.size())
        ? &state.Route->Steps[state.Step] : nullptr;

    GuideEv("step", "diag", bot, state).Str("kind", "reason").Str("action", step ? ActionName(step->Action) : "?")
        .UInt("quest", step ? step->QuestId : 0).Str("reason", reason).Str("detail", detail).Emit();
}

void BotQuestMgr::CloseAttemptEvent(State& state, char const* endedBy, std::string_view reason)
{
    if (!state.EvAttemptId)
        return;
    int64 const at = ActEdgeBegin(state);
    BotSpanTotals const totals = ActTotals(state.Act, state.Act.Attempt);
    sBotEventLog->CloseAttempt(at, state.EvAttemptId, endedBy, reason, state.StepAttempts, state.Act.Attempt.Open ? &totals : nullptr);
    state.EvAttemptId = 0;
    state.Act.Attempt.Open = false;
    ActEdgeEnd(state, at);
}

bool BotQuestMgr::FlyCreditCourse(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr float RING_CLEARANCE_YD = 15.0f;  // a trigger this far over the ground is flown through
    constexpr float APPROACH_YD = 30.0f;        // the last turn before the landing: this far out and this much above it
    constexpr float APPROACH_RISE_YD = 14.0f;
    constexpr uint8 COURSE_FLIGHTS = 3;
    constexpr uint8 COURSE_MOUNT_TRIES = 8;

    if (state.CourseInAir)
    {
        // The route waits for the landing (TickMovieOrFlight); here the flight is over.
        if (!bot->movespline->Finalized())
            return true;
        state.CourseInAir = false;
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        GuideEv("interact", "use", bot, state).Str("kind", "ring_course").Str("result", "landed").UInt("quest", state.CourseQuest)
            .UInt("credits", uint32(GetQuestObjectiveTotal(bot, state.CourseQuest))).Emit();
        return true;
    }

    // A row between the quest's accept and its rings that names no quest (the mount item's) flies the course too.
    uint32 const questId = ResolveStepQuest(state, step);
    if (!questId || bot->IsInCombat() || !bot->IsAlive() || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    std::vector<BotGuideMgr::QuestCreditTrigger> const& triggers = BotGuideMgr::GetQuestCreditTriggers(questId);
    if (triggers.empty())
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    std::vector<G3D::Vector3> rings;
    Optional<G3D::Vector3> landing;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || (objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
            || bot->IsQuestObjectiveComplete(questId, objective.ID))
            continue;
        int32 credited = bot->GetQuestObjectiveData(objective);
        for (BotGuideMgr::QuestCreditTrigger const& trigger : triggers)
        {
            AreaTriggerSpawn const* spawn = trigger.CreditEntry == uint32(objective.ObjectID)
                ? sAreaTriggerDataStore->GetAreaTriggerSpawn(trigger.SpawnId) : nullptr;
            if (!spawn || spawn->mapId != bot->GetMapId())
                continue;
            float const x = spawn->spawnPoint.GetPositionX(), y = spawn->spawnPoint.GetPositionY(), z = spawn->spawnPoint.GetPositionZ();
            float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, z, true, 1000.0f);
            if (ground > INVALID_HEIGHT && z - ground < RING_CLEARANCE_YD)
            {
                landing = G3D::Vector3(x, y, z);
                continue;
            }
            if (credited-- > 0)
                continue;
            rings.emplace_back(x, y, z);
        }
    }
    if (rings.empty())
        return false;

    if (state.CourseQuest != questId)
    {
        state.CourseQuest = questId;
        state.CourseFlights = 0;
        state.CourseMountTries = 0;
    }
    if (state.CourseFlights >= COURSE_FLIGHTS || state.CourseMountTries >= COURSE_MOUNT_TRIES)
        return false;
    RefreshStepBudget(state, getMSTime());
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    if (!sBotTravelMgr->MountFlies(bot))
    {
        ++state.CourseMountTries;
        if (bot->IsMounted())
            BotTravelMgr::Dismount(bot);
        std::string summary;
        bool indoors = false;
        bool const mounted = sBotTravelMgr->TryStartMount(bot, 1000.0f, summary, &indoors, /*walkBlocked*/ true);
        GuideEv("interact", "use", bot, state).Str("kind", "ring_course").Str("result", mounted ? "mounting" : "no_mount")
            .UInt("quest", questId).Str("summary", summary).UInt("try", state.CourseMountTries).Emit();
        return true;
    }

    std::vector<G3D::Vector3> path;
    path.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    path.insert(path.end(), rings.begin(), rings.end());
    if (landing)
    {
        G3D::Vector3 back = rings.back() - *landing;
        back.z = 0.0f;
        float const yd = back.magnitude();
        if (yd > APPROACH_YD)
            path.push_back(*landing + back * (APPROACH_YD / yd) + G3D::Vector3(0.0f, 0.0f, APPROACH_RISE_YD));
        path.push_back(*landing);
    }
    uint32 blocked = 0;
    for (std::size_t i = 1; i < path.size(); ++i)
        if (!bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), path[i - 1].x, path[i - 1].y, path[i - 1].z + 2.0f,
            path[i].x, path[i].y, path[i].z + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            ++blocked;
    ClearTravelPlan(state);
    state.HasMoveTarget = false;
    ++state.CourseFlights;
    state.CourseInAir = true;
    GuideEv("interact", "use", bot, state).Str("kind", "ring_course").Str("result", "launched").UInt("quest", questId)
        .UInt("rings", uint32(rings.size())).UInt("landing", landing ? 1 : 0).UInt("flight", state.CourseFlights)
        .UInt("blocked_legs", blocked).Emit();
    sBotTravelMgr->FlyCourse(bot, path);
    return true;
}
