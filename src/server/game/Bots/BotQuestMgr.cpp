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

// BotQuestMgr: state and the step ledger - the state table, stop/resume, FailStep, step satisfaction, give-ups,
// instance content, Advance, bound rows, hunt points. The other parts: BotQuestMgrTick.cpp (UpdateBot's stages),
// BotQuestMgrRoute.cpp, BotQuestMgrVehicle.cpp, BotQuestMgrCombat.cpp, BotQuestMgrRest.cpp, BotQuestMgrActivity.cpp; the
// trip: BotQuestMgrTravel.cpp, BotQuestMgrWalk.cpp, BotQuestMgrTransport.cpp, BotQuestMgrLog.cpp (the quest log); the step
// actions: BotQuestMgrActions.cpp, BotQuestMgrAccept.cpp, BotQuestMgrTurnIn.cpp, BotQuestMgrKill.cpp, BotQuestMgrClick.cpp,
// BotQuestMgrGossip.cpp, BotQuestMgrSpellCredit.cpp, BotQuestMgrMechanicSkip.cpp; item use: BotQuestMgrUse.cpp,
// BotQuestMgrUseObjective.cpp, BotQuestMgrStepSpell.cpp, BotQuestMgrScriptedEvent.cpp, BotQuestMgrRewind.cpp; what the world
// data credits: BotQuestMgrCreditSources.cpp. Their shared helpers: BotQuestMgrInternal.h.

#include "GitRevision.h"
#include "BotDb.h"
#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRouter.h"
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
#include <atomic>
#include <cstring>
#include <map>
#include <sstream>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

// The client's report after it interacts with a gameobject: a right-click on a world gameobject sends
// CMSG_GAME_OBJ_REPORT_USE (after the CMSG_CAST_SPELL of the opening spell when the object has a lock),
// which runs `GameObjectAI::OnReportUse` and the UseGameobject criteria. The bot drives the same handler
// with a synthetic packet after each use it makes, so an object scripted on the report credits a bot as it
// credits a player.
void BotReportGameObjectUse(Player* bot, GameObject const* go)
{
    if (!bot || !go || !bot->GetSession() || !bot->IsInWorld())
        return;
    {
        BotEvent ev("Guide", "interact", "use");
        ev.Bot(bot);
        uint64 attempt = 0, trip = 0;
        int64 step = -1;
        sBotQuestMgr->EventSpanOf(bot->GetGUID(), attempt, trip, step);
        ev.Span(attempt, trip).Int("step", step).UInt("entry", go->GetEntry()).Str("guid", go->GetGUID().ToString())
            .UInt("gameobject", go->GetEntry()).UInt("quest", 0).Str("result", "report_use").Emit();
    }
    WorldPackets::GameObject::GameObjReportUse packet((WorldPacket(CMSG_GAME_OBJ_REPORT_USE)));
    packet.Guid = go->GetGUID();
    bot->GetSession()->HandleGameobjectReportUse(packet);
    sBotQuestMgr->HoldForDelayedTeleport(bot, go);
}

void BotQuestMgr::HoldForDelayedTeleport(Player const* bot, GameObject const* go)
{
    GameObjectTemplate const* const info = go->GetGOInfo();
    if (uint32 const spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
        : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0)
        if (State* const state = FindState(bot->GetGUID()))
            NoteDelayedTeleport(bot, *state, spellId);
}

std::vector<uint32> ParseBotIdList(std::string const& text)
{
    std::vector<uint32> v;
    for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
        if (Optional<uint32> id = Trinity::StringTo<uint32>(tok))
            v.push_back(*id);
    return v;
}

bool ParseBotFastForwardDest(std::string const& text, WorldLocation& out)
{
    std::vector<float> v;
    for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
        if (Optional<float> f = Trinity::StringTo<float>(tok))
            v.push_back(*f);
    if (v.size() < 4)
        return false;
    out.WorldRelocate(uint32(v[0]), v[1], v[2], v[3], v.size() > 4 ? v[4] : 0.0f);
    return true;
}


namespace BotQuestDetail
{
    // The quest a row works on - its own, or (a quest-less `|walk` / click row) the nearest earlier row's.
    uint32 RowWorkQuest(BotGuideRoute const* route, uint32 step)
    {
        if (!route || route->Steps.empty())
            return 0;
        for (uint32 i = std::min<uint32>(step, uint32(route->Steps.size()) - 1) + 1, n = 0; i-- > 0 && n < 8; ++n)
            if (route->Steps[i].QuestId)
                return route->Steps[i].QuestId;
        return 0;
    }
}

namespace
{

    /// The completable arrival row a quest-less coordinate row walks to - a later row of the same guide step
    /// (`Walk onto the teleport pad |goto ... |n` before `Teleport Upstairs |goto ... < 10 |noway |c |q 12657`), else null.
    BotGuideStep const* ArrivalRowAfter(BotGuideRoute const& route, uint32 index)
    {
        if (index >= route.Steps.size() || route.Steps[index].QuestId || !IsCoordinateOnlyObjective(route.Steps[index]))
            return nullptr;
        for (uint32 i = index + 1; i < route.Steps.size() && route.Steps[i].Order == route.Steps[index].Order; ++i)
            if (IsCompletableArrivalRow(route.Steps[i]))
                return &route.Steps[i];
        return nullptr;
    }

    // A bound `talk` row talks again only once this long has passed without an objective
    // credit (the last talk's scene, escort or follow may still be delivering it).
    constexpr uint32 BOUND_TALK_CREDIT_QUIET_MS = 10000;
    // Uncredited interactions of one bound talk row before the step fails (about a minute of quiet windows).
    constexpr uint32 BOUND_TALK_MAX_UNCREDITED = 6;
    // A bound group whose every row found nothing to do holds at a row's point this long
    // before it tries its other rows again.
    constexpr uint32 BOUND_IDLE_RECHECK_MS = 5000;

    /// How many resurrections may refresh the current step's watchdog budget.
    /// Past it the step's own timeout governs again, so the ordinary timeout
    /// give-up still ends a death loop whose count never crossed
    /// DEATH_GIVEUP_COUNT (progress clears the counter, so it also clears this
    /// budget).
    constexpr uint32 DEATH_WATCHDOG_REFRESH_MAX = 3;

    /// The give-up reason of a quest left because the solo bot broke off from its elites (same text as the ledger row's
    /// `step_break_offs`). `character_bot_route.giveups` carries it, and the reasons that note the bot's level.
    char const* const GIVEUP_OUTCLASSED = "step_break_offs";

    /// A level grind (a `ding` gate, or a step whose target is above the bot) - one
    /// row per grind, so how often bots have to grind is countable; and the grind that found
    /// no killable mob within `Bot.Questing.GrindRadius` or spent `Bot.Questing.GrindBudget`.
    char const* const PROBLEM_LEVEL_GRIND = "level_grind";
    char const* const PROBLEM_LEVEL_GRIND_FAILED = "level_grind_failed";
    char const* const STOP_BOUND_TALK_CREDITS_NOTHING = "bound_talk_credits_nothing";
    char const* const STOP_DING_NO_LEVEL = "ding_no_level";
    /// How long the grind may find no killable mob (all dead, respawning) before that is the
    /// `level_grind_failed` stop.
    constexpr uint32 GRIND_NO_MOB_GRACE_MS = 60 * IN_MILLISECONDS;

    /// Every data source that credits \a entry - spawns, `KillCredit1`/`KillCredit2` of a template,
    /// `smart_scripts` action 33 and a spell kill-credit effect - as one text, "" when none exists.
    std::string DescribeCreditSources(uint32 entry)
    {
        std::vector<std::string> parts;
        if (uint32 const spawns = GetPhasedSpawnInfo("creature", entry).Spawns)
            parts.push_back(std::to_string(spawns) + " spawn(s)");

        auto const& creditIndex = GetKillCreditIndex();
        if (auto const itr = creditIndex.find(entry); itr != creditIndex.end())
            parts.push_back("KillCredit1/KillCredit2 or a death cast of creature " + JoinCapped(itr->second, [](uint32 e) { return std::to_string(e); }));

        auto const& saiIndex = GetSaiCreditIndex();
        if (auto const itr = saiIndex.find(entry); itr != saiIndex.end())
            parts.push_back("smart_scripts action 33 on " + JoinCapped(itr->second, [](SaiCreditSource const& source)
            {
                int32 const id = source.second;
                switch (source.first)
                {
                    case 0:
                        return id >= 0 ? "creature " + std::to_string(id) : "creature spawn guid " + std::to_string(-id);
                    case 1:
                        return "gameobject " + std::to_string(id);
                    case 9:
                        return "actionlist " + std::to_string(id);
                    default:
                        return "source_type " + std::to_string(source.first) + " entryorguid " + std::to_string(id);
                }
            }));

        auto const& clickIndex = GetSpellClickCreditIndex();
        if (auto const itr = clickIndex.find(entry); itr != clickIndex.end())
            parts.push_back(JoinCapped(itr->second, [](std::pair<uint32, uint32> const& source)
            {
                return "spellclick spell " + std::to_string(source.second) + " of creature " + std::to_string(source.first);
            }));

        auto const& spellIndex = GetSpellCreditIndex();
        if (auto const itr = spellIndex.find(entry); itr != spellIndex.end())
            parts.push_back("kill-credit effect of spell " + JoinCapped(itr->second, [](uint32 id) { return std::to_string(id); }));

        std::string text;
        for (std::string const& part : parts)
            text += (text.empty() ? "" : "; ") + part;
        return text;
    }
}

/// For each open MONSTER objective of \a questId, the sources that credit it (DescribeCreditSources) or,
/// when none can be delivered (MonsterObjectiveIsUndeliverable), the undeliverable text. Shared by the
/// `objective_no_credit` ledger detail and `.bots quest <bot> credit`.
std::string BotQuestMgr::DescribeObjectiveCredit(Player* bot, uint32 questId)
{
    Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return "";

    std::string result;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            continue;
        if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
            continue;

        if (!result.empty())
            result += "; ";
        uint32 const entry = uint32(objective.ObjectID);
        if (MonsterObjectiveIsUndeliverable(bot, objective))
        {
            result += DescribeUndeliverableObjective(objective.ID, entry);
        }
        else
        {
            std::string const sources = DescribeCreditSources(entry);
            result += "objective " + std::to_string(objective.ID) + " (creature " + std::to_string(entry) + ") credit sources: "
                + (sources.empty() ? "none found (the objective already has credit)" : sources);
        }
    }

    return result;
}

BotQuestMgr* BotQuestMgr::instance()
{
    static BotQuestMgr instance;
    return &instance;
}



namespace
{
    // How the next attempt of a bot opens when it is not a plain `fresh` one - set where the cause is known
    // (a login that resumed the cursor, `.bots resume`, `.bots guide stage`) and taken by the step.open that follows.
    std::mutex s_openHintMutex;
    std::unordered_map<uint64, char const*> s_openHint;
    std::unordered_set<uint64> s_seenThisBoot;

}

namespace BotQuestDetail
{
    void SetOpenHint(uint64 guid, char const* openedBy, bool overwrite)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        if (overwrite)
            s_openHint[guid] = openedBy;
        else
            s_openHint.emplace(guid, openedBy);
    }

    char const* TakeOpenHint(uint64 guid)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        auto const itr = s_openHint.find(guid);
        if (itr == s_openHint.end())
            return "fresh";
        char const* const v = itr->second;
        s_openHint.erase(itr);
        return v;
    }

    /// True the first time this process sees the bot log in (a resumed cursor is then a boot resume, else a relog).
    bool FirstSightThisBoot(uint64 guid)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        return s_seenThisBoot.insert(guid).second;
    }

    /// Whether any `.bots moveto` run was given since the start: until then no bot asks for its own under the lock.
    std::atomic<bool> g_moveToGiven{ false };
}

bool BotQuestMgr::BlockedWalkFlight(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    constexpr uint32 APPROACH_FLIGHT_MS = 3000;     // the mount up to the take-off
    return stp && (stp->Trip.FlyBlocked == 2 || stp->Trip.FlyBlocked == 3
        || (stp->ApproachFlyMs && getMSTimeDiff(stp->ApproachFlyMs, getMSTime()) < APPROACH_FLIGHT_MS));
}

bool BotQuestMgr::StartMoveTo(Player* bot, float x, float y, float z, uint32 timeoutSec, std::string_view mode, std::string& error)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
    {
        error = "the bot is not online and alive";
        return false;
    }
    if (!mode.empty() && mode != "walk" && mode != "steer" && mode != "fly")
    {
        error = "mode must be walk, steer or fly";
        return false;
    }
    MoveToJob job;
    job.X = x;
    job.Y = y;
    job.Z = z;
    job.Walk = mode == "walk";
    job.Steer = mode == "steer";
    job.StartMs = getMSTime();
    // A new run plans from a fresh steer state. A state kept from an earlier run to the same target (its wider
    // search's way, WideActive) sends the leg down a plan made for where the bot stood then.
    BotSteer::Forget(bot->GetGUID());
    BotSteer::GetLegStats(bot->GetGUID(), job.Base);
    job.TimeoutMs = std::max<uint32>(timeoutSec, 1) * IN_MILLISECONDS;
    std::lock_guard<std::mutex> lock(_moveToMutex);
    // A run that replaces a running one (the control: `fly`, then `steer` while airborne) keeps the immunity it
    // saved, so the result restores the value from before the first run.
    auto itr = _moveTo.find(bot->GetGUID());
    if (itr != _moveTo.end())
    {
        job.ImmuneSet = itr->second.ImmuneSet;
        job.PrevImmune = itr->second.PrevImmune;
    }
    _moveTo[bot->GetGUID()] = job;
    g_moveToGiven.store(true, std::memory_order_release);
    return true;
}

bool BotQuestMgr::UpdateMoveTo(Player* bot)
{
    if (!g_moveToGiven.load(std::memory_order_acquire) || !bot || !bot->IsInWorld())
        return false;
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        if (_moveTo.empty() || !_moveTo.contains(bot->GetGUID()))
            return false;
    }
    // A fight is the bot's own AI's (it fights back and the mount waits); the run resumes when combat ends.
    if (bot->IsAlive() && bot->IsInCombat())
        return false;
    return RunMoveTo(bot, StateFor(bot->GetGUID()));
}

bool BotQuestMgr::RunMoveTo(Player* bot, State& state)
{
    MoveToJob job;
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        auto itr = _moveTo.find(bot->GetGUID());
        if (itr == _moveTo.end())
            return false;
        job = itr->second;
    }
    uint32 const now = getMSTime();
    auto store = [&]()
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        auto itr = _moveTo.find(bot->GetGUID());
        if (itr != _moveTo.end())
            itr->second = job;
    };

    // Staging: the run is not interrupted by mobs on the route (the combat yield in UpdateMoveTo never fires).
    if (!job.ImmuneSet)
    {
        job.ImmuneSet = true;
        job.PrevImmune = bot->IsImmuneToNPC();
        bot->SetImmuneToNPC(true);
        BotEvent("Travel", "moveto", "start").Bot(bot).Str("mode", job.Steer ? "steer" : job.Walk ? "walk" : "fly")
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("dst_x", job.X).Real("dst_y", job.Y).Real("dst_z", job.Z)
            .Real("dst_ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), job.X, job.Y, job.Z + 50.0f, true, 1000.0f))
            .Bool("prev_immune", job.PrevImmune).Bool("flying", bot->IsFlying()).Bool("in_water", bot->IsInWater()).Emit();
    }

    BotSteer::LegStats legs;
    bool const haveLegs = BotSteer::GetLegStats(bot->GetGUID(), legs);
    if (haveLegs)
    {
        legs.Legs -= std::min(legs.Legs, job.Base.Legs);
        job.LastLegs = legs.Legs;
        job.LastLegPathType = legs.LegPathType;
    }

    // The collision check, independent of the navmesh, about every 250 ms.
    if (int32(now - job.NextSampleMs) >= 0)
    {
        job.NextSampleMs = now + 250;
        Map* const map = bot->GetMap();
        float const cx = bot->GetPositionX(), cy = bot->GetPositionY(), cz = bot->GetPositionZ();
        ++job.Samples;
        float const ground = map->GetHeight(bot->GetPhaseShift(), cx, cy, cz + 50.0f, true, 100.0f);
        bool const inWater = bot->IsInWater();
        bool const swimming = bot->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
        if (ground > INVALID_HEIGHT && cz < ground - 1.0f && inWater)
        {
            // A bot in water is under the probe's first hit (the water surface's deck, a bridge over the lake) by
            // design: counted as `water`, no hit row.
            ++job.Water;
        }
        else if (ground > INVALID_HEIGHT && cz < ground - 1.0f)
        {
            // The probe from above also finds an overhang, a bridge or a ridge top over a bot that stands on a floor
            // of its own: the floor under the bot (probe from 2 yd above it) tells the two apart. A bot with a
            // floor within 1.5 yd of its z is under a ceiling (`overhang`, counted apart), one without is in the ground.
            float const floor = map->GetHeight(bot->GetPhaseShift(), cx, cy, cz + 2.0f, true, 100.0f);
            bool const onFloor = floor > INVALID_HEIGHT && std::fabs(floor - cz) <= 1.5f;
            if (onFloor)
                ++job.Overhang;
            else
            {
                ++job.BelowGround;
                if (job.LastLegPathType == 81)
                    ++job.BelowGround81;
            }
            BotEvent("Travel", "moveto", "hit").Bot(bot).Str("kind", onFloor ? "overhang" : "below_ground")
                .Real("x", cx).Real("y", cy).Real("z", cz).Real("ground_z", ground).Real("floor_z", floor > INVALID_HEIGHT ? floor : -1000.0f)
                .Real("prev_x", job.HasPrev ? job.PX : cx).Real("prev_y", job.HasPrev ? job.PY : cy).Real("prev_z", job.HasPrev ? job.PZ : cz)
                .UInt("leg", job.LastLegs).UInt("path_type", job.LastLegPathType)
                .Bool("flying", bot->IsFlying()).Bool("in_water", inWater).Bool("swimming", swimming).Emit();
        }
        if (job.HasPrev && (job.PX != cx || job.PY != cy || job.PZ != cz)
            && !map->isInLineOfSight(bot->GetPhaseShift(), job.PX, job.PY, job.PZ + 1.0f, cx, cy, cz + 1.0f,
                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            ++job.SolidHit;
            BotEvent("Travel", "moveto", "hit").Bot(bot).Str("kind", "solid_hit")
                .Real("x", cx).Real("y", cy).Real("z", cz).Real("ground_z", ground)
                .Real("prev_x", job.PX).Real("prev_y", job.PY).Real("prev_z", job.PZ)
                .UInt("leg", job.LastLegs).UInt("path_type", job.LastLegPathType)
                .Bool("flying", bot->IsFlying()).Bool("in_water", inWater).Bool("swimming", swimming).Emit();
        }
        job.HasPrev = true;
        job.PX = cx;
        job.PY = cy;
        job.PZ = cz;
    }

    char const* outcome = nullptr;
    if (!bot->IsAlive())
        outcome = "dead";
    else if (int32(now - job.StartMs) >= int32(job.TimeoutMs))
        outcome = "timeout";
    else if (job.BlockedTicks >= 20)
        outcome = "blocked";
    else
    {
        float const d2 = std::hypot(bot->GetPositionX() - job.X, bot->GetPositionY() - job.Y);
        if (job.Steer)
        {
            // The control: BotSteer::MoveTo directly, no mount and no TryFlyTo (the bot is already in the air).
            if (d2 <= 5.0f && BotTravelMgr::OnTargetFloor(bot, job.X, job.Y, job.Z))
                outcome = "arrived";
            else if (BotSteer::MoveTo(bot, job.X, job.Y, job.Z, "moveto"))
            {
                ++job.Walking;
                job.BlockedTicks = 0;
            }
            else
            {
                ++job.Holding;
                if (bot->movespline->Finalized())
                    ++job.BlockedTicks;
                else
                    job.BlockedTicks = 0;
            }
        }
        else
        {
        // The routed hop: mount first (TryStartMount), then MoveToArriving; walk = the branch with allowFly false.
        // The router's rule: one attempt per 10 s while unmounted and not casting. No move is issued while the
        // bot casts (the mount cast), so `legs` counts real legs, not re-issues the cast cancels.
        if (!bot->IsMounted() && !bot->HasUnitState(UNIT_STATE_CASTING) && (!job.Mounted || now - job.LastMountMs > 10000))
        {
            job.LastMountMs = now;
            std::string summary;
            bool const mounted = sBotTravelMgr->TryStartMount(bot, d2, summary);
            job.Mounted = true;
            BotEvent("Travel", "moveto", "mount").Bot(bot).Bool("mounted", mounted).Str("summary", summary).Emit();
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            ++job.CastTicks;
        else
        {
            bool const allowFly = !job.Walk && BotTravelMgr::CanFlyByTravel(bot);
            BotMoveOutcome const o = MoveToArriving(bot, state, job.X, job.Y, job.Z, 5.0f, allowFly, "moveto", nullptr,
                BotArriveMetric::Horizontal);
            switch (o)
            {
                case BotMoveOutcome::Arrived: outcome = "arrived"; break;
                case BotMoveOutcome::Flying: ++job.Flying; job.BlockedTicks = 0; break;
                case BotMoveOutcome::Walking: ++job.Walking; job.BlockedTicks = 0; break;
                case BotMoveOutcome::Holding:
                    ++job.Holding;
                    // Holding with the spline finished and nothing running is the blocked state.
                    if (bot->movespline->Finalized())
                        ++job.BlockedTicks;
                    else
                        job.BlockedTicks = 0;
                    break;
            }
        }
        }
    }

    if (!outcome)
    {
        store();
        return true;
    }

    if (job.ImmuneSet && !job.PrevImmune)
        bot->SetImmuneToNPC(false);
    BotEvent("Travel", "moveto", "result").Bot(bot).Str("outcome", outcome).Bool("walk", job.Walk).Bool("steer", job.Steer)
        .Real("dst_x", job.X).Real("dst_y", job.Y).Real("dst_z", job.Z)
        .Real("d2_left", std::hypot(bot->GetPositionX() - job.X, bot->GetPositionY() - job.Y))
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .UInt("legs", haveLegs ? legs.Legs : 0)
        .UInt("samples", job.Samples).UInt("below_ground", job.BelowGround).UInt("below_ground_81", job.BelowGround81)
        .UInt("water", job.Water).UInt("cast_ticks", job.CastTicks).UInt("overhang", job.Overhang).UInt("solid_hit", job.SolidHit)
        .UInt("fly_calls", job.Flying).UInt("walk_calls", job.Walking).UInt("hold_calls", job.Holding)
        .UInt("ms", now - job.StartMs).Bool("mounted", bot->IsMounted()).Bool("can_fly", bot->CanFly()).Bool("flying", bot->IsFlying()).Emit();
    std::lock_guard<std::mutex> lock(_moveToMutex);
    _moveTo.erase(bot->GetGUID());
    return true;
}

bool BotQuestMgr::HoldsRouteTarget(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return false;

    State const& state = (*stp);
    // A pack retreat is the route's own fight escape. The engage hold-off is only a walk to a
    // less crowded spawn (no target is held yet), so the assist may yield it.
    if (state.RetreatActive)
        return true;

    if (state.AttackTarget.IsEmpty())
        return false;

    Unit* const target = ObjectAccessor::GetUnit(*bot, state.AttackTarget);
    return target && target->IsAlive();
}

bool BotQuestMgr::RouteInTransit(Player* bot) const
{
    if (!bot)
        return false;
    if (bot->IsInFlight() || !bot->m_taxi.empty() || bot->GetTransport() || bot->IsBeingTeleported())
        return true;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return false;
    State const& state = (*stp);
    return state.Trip.Mode != 0 || state.RouteTravelActive;
}

BotQuestMgr::CrossMapTravel BotQuestMgr::TravelToMap(Player* bot, WorldLocation const& dest)
{
    State& state = StateFor(bot->GetGUID());

    if (bot->GetMapId() == dest.GetMapId())
    {
        if (!bot->m_taxi.empty() || bot->IsBeingTeleported())
            return CrossMapTravel::Travelling;
        // A routed trip runs to its last hop (its `arrived` line) before the map counts as reached.
        if (state.CrossMapActive && state.Trip.Mode == uint8(BotTravelMode::Routed) && UpdateTravelPlan(bot, state))
            return state.Halted ? CrossMapTravel::Failed : CrossMapTravel::Travelling;
        if (state.CrossMapActive)
        {
            if (state.Trip.Mode && state.Trip.ForRoute)
                ClearTravelPlan(state);
            state.CrossMapActive = false;
            BotEvent("Travel", "executor", "map_arrived").Bot(bot).Str("via", "cross_map").UInt("map", dest.GetMapId()).Emit();
        }
        return CrossMapTravel::Arrived;
    }

    // The step's way in is the guide's `|walk` chain before it (RewindToWalkInChain): walked from its first row.
    if (!state.Trip.Mode && state.Route && state.Step < state.Route->Steps.size()
        && RewindToWalkInChain(bot, state, state.Route->Steps[state.Step]))
    {
        state.CrossMapActive = false;
        return CrossMapTravel::Travelling;
    }

    state.CrossMapActive = true;
    if (bot->IsBeingTeleported())
        return CrossMapTravel::Travelling;

    // The router plans and the bot runs the trip (`bot_stopped` 'route' when it finds none).
    if (state.Trip.Mode)
    {
        if (UpdateTravelPlan(bot, state))
            return state.Halted ? CrossMapTravel::Failed : CrossMapTravel::Travelling;
        if (state.Halted)
        {
            state.CrossMapActive = false;
            return CrossMapTravel::Failed;
        }
    }
    BotRouterResult const r = sBotRouter->Reach(bot, dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    if (!r.Found || r.Hops.empty())
    {
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}) to map {} ({:.0f}, {:.0f}): the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY()));
        state.CrossMapActive = false;
        return CrossMapTravel::Failed;
    }
    {
        TravelHost host(*this, bot, state);
        sBotTravelMgr->StartTrip(bot, state.Trip, host, "map", dest, 0, std::string(), false, r, /*forRoute*/ true);
    }
    return CrossMapTravel::Travelling;
}

BotQuestMgr::State* BotQuestMgr::FindState(ObjectGuid guid) const
{
    // _states is a shared std::map reached from every map-update thread.
    // Nodes are stable, so the lock only has to cover the tree walk / insert / erase; a find is shared.
    std::shared_lock<std::shared_mutex> lock(_statesMutex);
    auto& states = const_cast<std::map<ObjectGuid, State>&>(_states);
    auto itr = states.find(guid);
    return itr == states.end() ? nullptr : &itr->second;
}

bool BotQuestMgr::GetRouteStep(ObjectGuid guid, std::string& key, uint32& stepOrder) const
{
    State const* const state = FindState(guid);
    if (!state || !state->Route || state->Step >= state->Route->Steps.size())
        return false;
    key = state->Route->Key;
    stepOrder = state->Route->Steps[state->Step].Order;
    return true;
}

BotQuestMgr::State& BotQuestMgr::StateFor(ObjectGuid guid)
{
    if (State* const state = FindState(guid))
        return *state;
    // Another thread may have inserted the guid since the shared find; operator[] returns that node.
    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    return _states[guid];
}

void BotQuestMgr::StopBot(ObjectGuid guid, char const* endedBy)
{
    // A `.bots moveto` run ends with the session, as its own result does: the immunity the run set goes
    // back while the player is still in the world (LogoutBot calls this before LogoutPlayer), and a relog does not
    // resume the stale run.
    {
        Optional<MoveToJob> job;
        {
            std::lock_guard<std::mutex> moveLock(_moveToMutex);
            if (auto itr = _moveTo.find(guid); itr != _moveTo.end())
            {
                job = itr->second;
                _moveTo.erase(itr);
            }
        }
        if (job)
        {
            Player* const bot = ObjectAccessor::FindConnectedPlayer(guid);
            bool const inWorld = bot && bot->IsInWorld();
            if (inWorld && job->ImmuneSet && !job->PrevImmune)
                bot->SetImmuneToNPC(false);
            BotEvent ev("Travel", "moveto", "result");
            if (inWorld)
                ev.Bot(bot);
            else
                ev.Guid(guid);
            ev.Str("outcome", endedBy).Bool("walk", job->Walk).Bool("steer", job->Steer)
                .Real("dst_x", job->X).Real("dst_y", job->Y).Real("dst_z", job->Z)
                .Bool("immune_restored", inWorld && job->ImmuneSet && !job->PrevImmune)
                .UInt("ms", getMSTime() - job->StartMs).Emit();
        }
    }
    {
        std::lock_guard<std::mutex> teleportLock(_teleportMutex);
        _teleported.erase(guid);
    }

    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    if (_pendingGoalChange.erase(guid))
        --_pendingGoalChangeCount;
    auto itr = _states.find(guid);
    if (itr != _states.end())
    {
        // The open segment ends as the logout / shutdown first; the spans close after it with no new segment.
        {
            State& st = itr->second;
            int64 const at = BotEventLog::NowMs();
            ActFlush(st.Act, at);
            ActSegEnd(st, at, endedBy);
            st.Act.Ending = true;
        }
        // A retreat still open at logout closes with it.
        if (itr->second.RetreatActive)
        {
            BotEvent("Combat", "retreat", "end").Guid(guid).Span(itr->second.EvAttemptId, itr->second.Trip.EvTripId)
                .Str("ended_by", "logout").UInt("ms", getMSTime() - itr->second.RetreatStartMs).Emit();
            itr->second.RetreatActive = false;
        }
        CloseTripEvent(nullptr, itr->second, "logout", "");
        CloseAttemptEvent(itr->second, "interrupted", "logout");
        WriteRouteExit(guid, itr->second, "logout", "");
    }
    _states.erase(guid);
    sBotGuideMgr->ClearRefusedMaps(guid);
    ForgetProgress(guid);
}

std::size_t BotQuestMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::size_t left = 0;
    {
        std::lock_guard<std::shared_mutex> lock(_statesMutex);
        left += _states.count(guid);
        left += _pendingGoalChange.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        left += _moveTo.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_teleportMutex);
        left += _teleported.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_stuckMutex);
        left += _stuckSnap.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        kept = _stopped.count(guid);
    }
    return left;
}

// --- per-update accounting ---------------------------------------------

// --- a step the bot cannot complete stops it ------------------------

void BotQuestMgr::LoadStoppedBots()
{
    std::string const build = GitRevision::GetHash();
    std::string escaped = build;
    CharacterDatabase.EscapeString(escaped);

    // Each row of another build is released here (one Pool.park.released per row, deleted by guid below),
    // except a step_kills_bot row whose guid was already released once at the same guide/step/quest
    // (`bot_stop_release`): that row is kept (Pool.park.kept), so the bot is not sent back to die there again.
    uint32 stale = 0;
    std::vector<uint64> released;
    if (QueryResult result = CharacterDatabase.Query(Trinity::StringFormat(
            "SELECT guid, guide_key, step, reason, build, quest_id FROM bot_stopped WHERE build <> '{}'", escaped).c_str()))
    {
        do
        {
            Field* f = result->Fetch();
            uint64 const guid = f[0].GetUInt64();
            std::string const guide = f[1].GetString();
            uint32 const step = f[2].GetUInt32();
            std::string const reason = f[3].GetString();
            std::string const stopBuild = f[4].GetString();
            uint32 const questId = f[5].GetUInt32();
            std::string guideEsc = guide;
            CharacterDatabase.EscapeString(guideEsc);
            if (reason == "step_kills_bot")
            {
                if (QueryResult rel = CharacterDatabase.Query(Trinity::StringFormat(
                        "SELECT release_build FROM bot_stop_release WHERE guid = {} AND guide_key = '{}' AND step = {} AND quest_id = {}",
                        guid, guideEsc, step, questId).c_str()))
                {
                    BotEvent("Pool", "park", "kept").By("framework").GuidCounter(guid).Str("reason", "step_kills_bot_repeat")
                        .Str("guide", guide).UInt("step", step).UInt("quest_id", questId).Str("stop_reason", reason)
                        .Str("stop_build", stopBuild).Str("release_build", (*rel)[0].GetString()).Emit();
                    continue;
                }
                std::string reasonEsc = reason, stopEsc = stopBuild;
                CharacterDatabase.EscapeString(reasonEsc);
                CharacterDatabase.EscapeString(stopEsc);
                BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
                    "REPLACE INTO bot_stop_release (guid, guide_key, step, quest_id, reason, stop_build, release_build) "
                    "VALUES ({}, '{}', {}, {}, '{}', '{}', '{}')", guid, guideEsc, step, questId, reasonEsc, stopEsc, escaped).c_str()); });
            }
            ++stale;
            released.push_back(guid);
            BotEvent("Pool", "park", "released").By("framework").GuidCounter(guid).Str("reason", "build_changed")
                .Str("guide", guide).UInt("step", step).Str("stop_reason", reason)
                .Str("stop_build", stopBuild).Emit();
        } while (result->NextRow());
    }
    for (uint64 guid : released)
        BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "DELETE FROM bot_stopped WHERE guid = {} AND build <> '{}'", guid, escaped).c_str()); });
    BotEvent("Debug", "startup", "stops_cleanup").By("framework").UInt("deleted", stale).Str("build", build).Emit();

    std::lock_guard<std::mutex> lock(_stopMutex);
    _stopped.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT guid, guide_key, step, reason FROM bot_stopped"))
    {
        do
        {
            Field* f = result->Fetch();
            _stopped[ObjectGuid::Create<HighGuid::Player>(f[0].GetUInt64())] = { f[1].GetString(), f[2].GetUInt32(), f[3].GetString() };
            BotEvent("Debug", "startup", "stops_row").By("framework").GuidCounter(f[0].GetUInt64()).Str("guide", f[1].GetString())
                .UInt("step", f[2].GetUInt32()).Str("reason", f[3].GetString()).Emit();
        } while (result->NextRow());
    }
    BotEvent("Debug", "startup", "stops").By("framework").UInt("stopped", _stopped.size()).Emit();
}

bool BotQuestMgr::IsStepStopped(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_stopMutex);
    return _stopped.count(guid) != 0;
}

uint32 BotQuestMgr::ResumeStopped(ObjectGuid guid, char const* why)
{
    StoppedAt stop;
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        auto const itr = _stopped.find(guid);
        if (itr == _stopped.end())
            return 0;
        stop = std::move(itr->second);
        _stopped.erase(itr);
    }
    BotEvent("Pool", "park", "released").Guid(guid).By("gm").Str("reason", why).Str("guide", stop.Guide).UInt("step", stop.Step)
        .Str("stop_reason", stop.Reason).Emit();
    BotDb::Execute(Trinity::StringFormat("DELETE FROM bot_stopped WHERE guid = {}", guid.GetCounter()).c_str());
    BotDb::Execute(Trinity::StringFormat("DELETE FROM bot_stop_release WHERE guid = {}", guid.GetCounter()).c_str());

    SetOpenHint(guid.GetCounter(), "gm_resume", true);

    // A stopped bot a GM logged in by hand idles with no route state: drop whatever it has,
    // so the resumed route starts from the persisted cursor (the same step) with a fresh budget.
    if (State* state = FindState(guid))
    {
        state->Halted = false;
        state->RewindBudgets.clear();
    }
    return 1;
}

uint32 BotQuestMgr::ResumeAllStopped(std::vector<ObjectGuid>* cleared, char const* why)
{
    std::vector<ObjectGuid> guids;
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        for (auto const& [guid, stop] : _stopped)
            guids.push_back(guid);
    }
    uint32 count = 0;
    for (ObjectGuid const& guid : guids)
        if (ResumeStopped(guid, why))
        {
            ++count;
            if (cleared)
                cleared->push_back(guid);
        }
    return count;
}

void BotQuestMgr::NoteTeleport(ObjectGuid guid, bool shortHop)
{
    std::lock_guard<std::mutex> lock(_teleportMutex);
    _teleported[guid] = shortHop;
}

bool BotQuestMgr::TakeTeleport(ObjectGuid guid, bool* shortHop /*= nullptr*/)
{
    std::lock_guard<std::mutex> lock(_teleportMutex);
    auto const itr = _teleported.find(guid);
    if (itr == _teleported.end())
        return false;
    if (shortHop)
        *shortHop = itr->second;
    _teleported.erase(itr);
    return true;
}

std::vector<std::pair<ObjectGuid, char const*>> BotQuestMgr::TakePendingLogouts()
{
    std::lock_guard<std::mutex> lock(_stopMutex);
    std::vector<std::pair<ObjectGuid, char const*>> out;
    out.swap(_pendingLogouts);
    return out;
}

void BotQuestMgr::FailStep(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail)
{
    if (!bot || state.Halted || !state.Route || state.Step >= state.Route->Steps.size())
        return;

    std::string const guide = state.Route->Key;
    uint32 const stepIndex = state.Step;
    BotGuideStep const& step = state.Route->Steps[stepIndex];
    if (!questId)
        questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);

    if (RetryFromOutside(bot, state, questId, reason, detail))
        return;
    if (GiveUpCaughtUpQuest(bot, state, questId, reason, detail))
        return;

    StopCombat(bot, state);
    state.Halted = true;
    state.GrindStep = UINT32_MAX;

    // A quest whose rewinds have had their relog retry stops at the next failing step, whichever of its steps that is:
    // rewinds move the failure from step to step, so the step index alone would never match.
    bool relogSpent = false;
    State::RewindBudget* budget = nullptr;
    if (questId && state.RewindBudgets.contains(questId))
    {
        budget = &RewindBudgetOf(bot, state, questId);
        relogSpent = budget->Relogged;
    }

    if ((state.FailStepIndex != stepIndex || state.StepAttempts < 1) && !relogSpent)
    {
        if (budget && (budget->Rewinds || budget->TurnIn))
            budget->Relogged = true;
        // Today's budget is spent once: relog (logout + the pool's login) and retry this very
        // step. The step and its count are persisted with the cursor (`fail_step`,
        // `step_attempts`), wherever the resumed cursor lands.
        state.FailStepIndex = stepIndex;
        state.StepAttempts = 1;
        SaveRouteCursor(bot, state);
        BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", guide).UInt("step", stepIndex)
            .UInt("zygor_step", step.Order).Str("action", ActionName(step.Action)).UInt("quest_id", questId)
            .Str("reason", reason).Str("detail", detail).UInt("framework_attempts", state.StepAttempts)
            .Str("then", "relog").Emit();
        CloseAttemptEvent(state, "failed", reason);
    }
    else
    {
        state.StepAttempts = 2;
        state.FailStepIndex = stepIndex;
        SaveRouteCursor(bot, state);

        std::string const build = GitRevision::GetHash();
        std::string g = guide, r = reason, d = detail, b = build;
        CharacterDatabase.EscapeString(g);
        CharacterDatabase.EscapeString(r);
        CharacterDatabase.EscapeString(d);
        CharacterDatabase.EscapeString(b);
        // The stop holds from `_stopped` on; the row is for the next boot.
        BotDb::Execute(Trinity::StringFormat(
            "REPLACE INTO bot_stopped (guid, kind, guide_key, step, quest_id, reason, detail, attempts, build, stopped_at) "
            "VALUES ({}, 'quest', '{}', {}, {}, '{}', '{}', {}, '{}', NOW())",
            bot->GetGUID().GetCounter(), g, stepIndex, questId, r, d, uint32(state.StepAttempts), b));
        {
            std::lock_guard<std::mutex> lock(_stopMutex);
            _stopped[bot->GetGUID()] = { guide, stepIndex, reason };
        }
        BotEvent("Pool", "park", "parked").Bot(bot).By("framework").Str("kind", "stop").Str("stop_kind", "quest")
            .Str("guide", guide).UInt("step", stepIndex).Str("reason", reason).Str("detail", detail)
            .UInt("quest_id", questId).UInt("attempts", state.StepAttempts).Emit();
        BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", guide).UInt("step", stepIndex)
            .UInt("zygor_step", step.Order).Str("action", ActionName(step.Action)).UInt("quest_id", questId)
            .Str("reason", reason).Str("detail", detail).UInt("framework_attempts", state.StepAttempts)
            .Str("then", "stop").Emit();
        CloseAttemptEvent(state, "failed", reason);
    }

    std::lock_guard<std::mutex> lock(_stopMutex);
    _pendingLogouts.emplace_back(bot->GetGUID(), state.StepAttempts >= 2 ? "step_stopped" : "step_relog");
}

bool BotQuestMgr::Grind(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool done,
    std::string const& gate)
{
    uint32 const now = getMSTime();
    float const radius = std::max(10.0f, sBotConfig->Questing.GrindRadius);
    uint32 const budgetMin = uint32(std::max(1, sBotConfig->Questing.GrindBudget));

    if (state.GrindStep != state.Step)
    {
        if (done)
            return false;   // nothing to grind, and no grind of this step to close

        state.GrindStep = state.Step;
        state.GrindStartMs = now;
        state.GrindStartLevel = uint8(bot->GetLevel());
        state.GrindKills = 0;
        state.GrindNoMobMs = 0;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.GrindX, state.GrindY, state.GrindZ))
        {
            state.GrindX = bot->GetPositionX();
            state.GrindY = bot->GetPositionY();
            state.GrindZ = bot->GetPositionZ();
        }
        BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "start")
            .UInt("step", state.Step).Str("action", ActionName(step.Action)).UInt("level", uint32(bot->GetLevel())).Str("gate", gate)
            .Real("radius", radius).Real("x", state.GrindX).Real("y", state.GrindY).UInt("budget_min", budgetMin).Emit();
    }

    float const minutes = float(now - state.GrindStartMs) / float(MINUTE * IN_MILLISECONDS);
    auto const describe = [&](char const* outcome)
    {
        return Trinity::StringFormat("level {} -> {}, {:.1f} min, {} kill(s), gate {}{}",
            uint32(state.GrindStartLevel), uint32(bot->GetLevel()), minutes, state.GrindKills, gate, outcome);
    };

    if (done)
    {
        std::string const detail = describe("");
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND, detail);
        BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "done")
            .UInt("step", state.Step).Str("action", ActionName(step.Action)).UInt("start_level", uint32(state.GrindStartLevel))
            .UInt("level", uint32(bot->GetLevel())).Real("minutes", minutes).UInt("kills", state.GrindKills).Str("gate", gate).Emit();
        state.GrindStep = UINT32_MAX;
        RefreshStepBudget(state, now);
        return false;
    }

    // The grind owns the step: its own budget bounds it, not the step's interaction clock.
    RefreshStepBudget(state, now);

    if (minutes >= float(budgetMin))
    {
        std::string const detail = describe(Trinity::StringFormat("; Bot.Questing.GrindBudget = {} min spent", budgetMin).c_str());
        if (step.Action == BotGuideAction::Ding && LeaveRouteForLevel(bot, state, step, detail))
            return true;
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        return true;
    }

    // The target layer fights the grind - its `grinding` situation ranks the grind
    // area's mobs, and it counts the kills - so this runs on a tick it had nothing to engage.
    if (bot->GetDistance2d(state.GrindX, state.GrindY) > radius)
    {
        BOT_QUEST_DIAG(bot, state, "walking back to the grind area", gate);
        WalkToTarget(bot, state, state.GrindX, state.GrindY, state.GrindZ);
        return true;
    }

    if (!state.GrindNoMobMs)
        state.GrindNoMobMs = now;
    if (now - state.GrindNoMobMs >= GRIND_NO_MOB_GRACE_MS)
    {
        std::string const detail = describe(Trinity::StringFormat(
            "; no killable mob (gives XP, level <= {}) within Bot.Questing.GrindRadius = {:.0f} yd for {} s",
            uint32(bot->GetLevel()), radius, GRIND_NO_MOB_GRACE_MS / IN_MILLISECONDS).c_str());
        if (step.Action == BotGuideAction::Ding && LeaveRouteForLevel(bot, state, step, detail))
            return true;
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        return true;
    }
    BOT_QUEST_DIAG(bot, state, "grind: no killable mob in range yet", gate);
    return true;
}

void BotQuestMgr::DoDing(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.DingLevel)
    {
        BOT_QUEST_DIAG(bot, state, "ding step without a level");
        FailStep(bot, state, 0, STOP_DING_NO_LEVEL, "the compiled `ding` row carries no ding_level");
        return;
    }

    std::string const gate = "ding " + std::to_string(step.DingLevel);
    if (bot->GetLevel() >= step.DingLevel)
    {
        Grind(bot, state, step, 0, true, gate);     // closes this step's grind row, if it ground
        state.EvDoneWhy = "ding_gate_met";
        Advance(bot, state);
        return;
    }

    Grind(bot, state, step, 0, false, gate);
}

bool BotQuestMgr::AwaitsTaskQuestArea(Player* bot, BotGuideStep const& step)
{
    if (!step.AreaQuest || !step.HasCoordinate() || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
        return false;
    switch (step.Action)
    {
        case BotGuideAction::Accept:
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Collect:
        case BotGuideAction::Click:
        case BotGuideAction::Use:
        case BotGuideAction::Objective:
            break;
        default:
            return false;
    }
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    return quest && bot->CanTakeQuest(quest, false) && bot->CanAddQuest(quest, false);
}

bool BotQuestMgr::IsStepSatisfied(Player* bot, BotGuideStep const& step, uint32 questId) const
{
    if (questId == step.QuestId && AwaitsTaskQuestArea(bot, step))
        return false;

    // A bound row has one done rule, whatever its action.
    if (step.Bound)
        return IsBoundStepDone(bot, step);

    QuestStatus const status = bot->GetQuestStatus(questId);
    bool const rewarded = status == QUEST_STATUS_REWARDED || bot->IsQuestRewarded(questId);
    // A `|future` step is performed before the quest is in the log, so NONE is not "done".
    bool const finished = rewarded || (status == QUEST_STATUS_NONE && !step.HasFuture) || status == QUEST_STATUS_COMPLETE;

    switch (step.Action)
    {
        // Travel and interaction legs do nothing for a quest that is done with.
        case BotGuideAction::Goto:
        case BotGuideAction::Talk:
        case BotGuideAction::Target:
        case BotGuideAction::Zone:
            return rewarded;
        // An `accept` is worth trying while the quest can still be taken; the
        // step itself decides that (class/race variants get rejected in one tick
        // without travelling anywhere) once it is on the log there is nothing
        // left to accept.
        case BotGuideAction::Accept:
        {
            // A turn-in-type quest is handed in by its accept step (DoTurnInTypeAccept), so it is
            // only done once rewarded, whatever the log holds.
            Quest const* acceptQuest = sObjectMgr->GetQuestTemplate(questId);
            if (IsPureTurnInQuest(acceptQuest))
                return rewarded;
            // One alternative of an `|or` accept group - any alternative held or done satisfies it.
            for (uint32 alt : step.OrQuests)
                if (bot->GetQuestStatus(alt) != QUEST_STATUS_NONE || bot->IsQuestRewarded(alt))
                    return true;
            return status != QUEST_STATUS_NONE;
        }
        // Nothing to turn in while the quest is not on the log (or already
        // rewarded); an INCOMPLETE quest is deliberately *not* satisfied, because
        // the turn-in is what rewinds to its unfinished objective.
        case BotGuideAction::TurnIn:
            return rewarded || status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED;
        // Objective legs are done when the quest is complete,
        // rewarded or not on the log at all. A `click` leg is the same: the object
        // is used for the step's quest, so a quest that is done with has nothing
        // left to click.
        // A `collect` of a source item (not an objective of its quest,
        // IsCollectSourceItemStep) is also done once the bot holds the item - the
        // quest only finishes after a later step turns it into the objective item.
        case BotGuideAction::Collect:
            return finished || StepOwnObjectiveFull(bot, step, questId) || (IsCollectSourceItemStep(step) && bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true));
        // An objective step whose `|complete` is a zone change made through a portal at its point is done
        // once the bot is in that zone, not when its quest is complete (FindStepZoneExitCaster).
        // A completable arrival row (IsCompletableArrivalRow) is done when its quest is turned in or by the
        // goto distance test - a quest complete in the log does not walk the bot there ("Teleport Upstairs |goto ...
        // < 10 |noway |c |q 12657" is complete the moment 12657 is accepted). An incomplete quest keeps the plain rule:
        // the step's own action waits at the point for its credit.
        case BotGuideAction::Objective:
            if (status == QUEST_STATUS_COMPLETE && !rewarded && IsCompletableArrivalRow(step))
                return AtArrivalRowPoint(bot, step) && !FindStepZoneExitCaster(bot, step);
            // The row's own objective (`|q Q/N`) full while the quest's others are open is the row done too:
            // an objective credited by a script before its row ("Complete the Earthcrawl Mines Objectives
            // |q 78464/6") must not send the bot to the row's map.
            return (finished || StepOwnObjectiveFull(bot, step, questId)) && !FindStepZoneExitCaster(bot, step);
        case BotGuideAction::Mob:
        case BotGuideAction::Complete:
        case BotGuideAction::Use:
        case BotGuideAction::Cast:
            return finished;
        // A `kill`, `click` or `buy` row is done too once its own objective (`|q Q/N`) is full.
        case BotGuideAction::Buy:
        case BotGuideAction::Kill:
        case BotGuideAction::Click:
            return finished || StepOwnObjectiveFull(bot, step, questId);
        // A repeated `home <inn>`: the bind is already within 50 yd of the step point.
        case BotGuideAction::Home:
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            return sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && bot->m_homebind.GetMapId() == bot->GetMapId()
                && bot->m_homebind.GetExactDist(x, y, z) <= 50.0f;
        }
        default:
            return false;
    }
}

uint32 BotQuestMgr::SkipSatisfiedSteps(Player* bot, State& state, uint32 maxSteps)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestSkipSteps);
    if (!state.Route)
        return 0;

    ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "skipped");
    uint32 skipped = 0;
    uint32 lastQuest = state.CurrentQuest;

    while (skipped < maxSteps && state.Step < state.Route->Steps.size())
    {
        // The step's jumps on every skip pass (a pending completion jump, then the entry jumps).
        if (uint32 const jumped = ApplyStepJumps(bot, state))
        {
            skipped += jumped;
            continue;
        }
        if (IsJumpHeldStep(state))
            break;                              // the step completes only through its jumps

        BotGuideStep const& step = state.Route->Steps[state.Step];

        // The quest the step serves: its own, else one from the same guide step
        // group (Zygor puts the quest id on the `collect`/`turnin` line and not on
        // the `kill` that feeds it), else the last quest the guide mentioned. The
        // steps that carry no quest id at all - travel hints, `talk` legs - are
        // the expensive ones to walk to, so they follow that last quest.
        uint32 sideQuest = 0;
        if (!step.QuestId)
        {
            uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
            for (uint32 i = state.Step + 1; i < limit; ++i)
            {
                BotGuideStep const& candidate = state.Route->Steps[i];
                if (candidate.Order != step.Order)
                    break;
                if (candidate.QuestId)
                {
                    sideQuest = candidate.QuestId;
                    break;
                }
            }
        }

        // Nothing behind it either: the step opens the route (a `goto` or a `talk`
        // before the first accept), so use the first quest-bearing step ahead.
        if (!step.QuestId && !sideQuest && !lastQuest)
        {
            uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
            for (uint32 i = state.Step + 1; i < limit; ++i)
                if (state.Route->Steps[i].QuestId)
                {
                    sideQuest = state.Route->Steps[i].QuestId;
                    break;
                }
        }

        if (step.QuestId)
            lastQuest = step.QuestId;
        else if (sideQuest)
            lastQuest = sideQuest;

        uint32 const questId = step.QuestId ? step.QuestId : lastQuest;
        // A quest-less coordinate row before its step's completable arrival row is the walk that gets there
        // (the teleport pad): it is done when that arrival row is, not when the quest is complete in the log.
        BotGuideStep const* const arrival = ArrivalRowAfter(*state.Route, state.Step);
        bool const satisfied = arrival ? IsStepSatisfied(bot, *arrival, arrival->QuestId)
            : questId && !IsCollectingSummonCost(bot, state) && !IsRetakingCarryAura(bot, state) && IsStepSatisfied(bot, step, questId);

        // An unbound step's Zygor `|complete` is ORed with the action's done rule, on every pass
        // (also a step with no quest id). An unknown/unparsed row counts false. The per-kind counters are fed
        // only by the advancing evaluation, so a step that stays false does not grow them each tick. A bound
        // row keeps its own rule (IsBoundStepDone).
        if (!satisfied && !step.Bound && step.HasComplete
            && EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr))
        {
            std::string trace;
            EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, true, &trace, nullptr);
            // Keep only the alts whose rows are all true (the satisfied alt).
            std::map<std::string, std::pair<bool, std::string>> alts;
            std::istringstream in(trace);
            for (std::string line; std::getline(in, line);)
            {
                size_t const colon = line.find(':');
                if (colon == std::string::npos)
                    continue;
                auto& a = alts.try_emplace(line.substr(0, colon), true, std::string()).first->second;
                a.first = a.first && line.size() >= 7 && line.compare(line.size() - 7, 7, " = true") == 0;
                a.second += (a.second.empty() ? "" : ", ") + line.substr(colon + 2, line.size() - colon - 2 - (line.size() >= 7 ? 7 : 0));
            }
            std::string satisfiedAlt;
            for (auto const& [name, a] : alts)
                if (a.first)
                {
                    satisfiedAlt = "(" + name.substr(name.find_first_not_of(' ')) + ": " + a.second + ")";
                    break;
                }
            BOT_QUEST_DIAG(bot, state, "cond complete=true advance", satisfiedAlt);
            BotGuideCondMaybeLogCounters();
            Advance(bot, state);
            ++skipped;
            continue;
        }

        if (!satisfied)
            break;                              // the live frontier: stop here
        // An `|invehicle` leg whose ride click just credited its row (Empowered Dragonhawk 237221's click is the
        // "Mount" objective's kill credit) is held until the seat its click summoned joins (VehicleJoinEvent, next update):
        // DriveVehicleLeg then records the seat and hands the controlled vehicle to the following rows.
        if (IsBoardingVehicleLeg(bot, state, step))
            break;
        // A `|walk` row is walked through, not skipped, while a row after it still needs doing.
        // Except a walk out of a building for a bot already out of it (PassWalkOutRow).
        if (step.ForceWalk && ForceWalkLeadsIn(bot, state, state.Step, questId) && !PassWalkOutRow(bot, state, state.Step))
            break;

        if (step.QuestId)
            state.CurrentQuest = step.QuestId;

        if (step.Bound)
        {
            uint32 const before = state.Step;
            AdvancePastBoundGroup(bot, state);
            skipped += std::max<uint32>(1, state.Step - before);
            continue;
        }

        Advance(bot, state);
        ++skipped;
    }
    // A completion jump the last Advance chose.
    skipped += ApplyStepJumps(bot, state);

    return skipped;
}

void BotQuestMgr::OnBotResurrected(Player* bot)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return;

    State& state = (*stp);

    state.DeathMs = 0;
    // A step that keeps killing the bot must not refresh its own watchdog: the
    // corpse-recovery layer revives the bot a few seconds later, so the refresh
    // would restart the step's budget on every death and the timeout that is
    // supposed to end the loop would never fire. The first
    // DEATH_WATCHDOG_REFRESH_MAX resurrections still hand the interrupted step a
    // fresh budget - a single death must resume the step normally - and after
    // that the step's own timeout governs again, whatever
    // DEATH_GIVEUP_COUNT says. Objective progress clears the counter (see
    // `UpdateBot`), so a bot that is still crediting its objective keeps its
    // budget however many times it dies.
    ++state.DeathCount;
    ++state.Hist.Deaths;
    // The creature the bot died hunting is not hunted again.
    if (state.Hunt.Active && state.Hunt.Key)
    {
        state.Hunt.Killers.push_back(state.Hunt.Key);
        HuntAgain(state, "died");
    }

    if (state.DeathCount <= DEATH_WATCHDOG_REFRESH_MAX)
        RefreshStepBudget(state, getMSTime());     // fresh watchdog budget

    state.HazardAvoidActive = false;
    state.HazardSource.Clear();
    state.HazardAvoidCount = 0;
    // A death ends any retreat: the bot comes back at full health somewhere
    // else, and the fight it was running from is not the fight it will resume.
    state.RetreatActive = false;
}

BotQuestMgr::CombatContext BotQuestMgr::GetCombatContext(Player const* bot) const
{
    CombatContext c;
    if (!bot)
        return c;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return c;
    State const& state = *stp;
    c.Attempt = state.EvAttemptId;
    c.Trip = state.Trip.EvTripId;
    c.DeathsAtStep = state.DeathCount;
    c.Retreating = state.RetreatActive;
    if (state.Route)
    {
        c.Step = int64(state.Step);
        c.Guide = state.Route->Key;
        if (state.Step < state.Route->Steps.size())
            c.QuestId = state.Route->Steps[state.Step].QuestId;
    }
    return c;
}

void BotQuestMgr::ForgetProgress(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_stuckMutex);
    _stuckSnap.erase(guid);
}

void BotQuestMgr::TrackProgress(Player* bot, State& state, uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestTrackProgress);
    // Cheap throttle: the clocks are minutes long.
    if (state.NextTrackMs && int32(now - state.NextTrackMs) < 0)
        return;
    state.NextTrackMs = now + 5000;

    uint8 const level = uint8(bot->GetLevel());
    uint32 const played = bot->GetTotalPlayedTime();
    if (level >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
    {
        ForgetProgress(bot->GetGUID());
        return;
    }

    if (!state.ProgressSeeded || level != state.TrackLevel)
    {
        bool const seed = !state.ProgressSeeded;
        state.ProgressSeeded = true;
        state.TrackLevel = level;
        state.LevelWarned = false;
        state.LevelPlayedS = played;
        if (seed)
        {
            // A restart keeps the stored row; only a missing one is seeded with "now".
            if (auto const stored = state.StoredLevelPlayedS.find(level); stored != state.StoredLevelPlayedS.end())
                state.LevelPlayedS = std::min(played, stored->second);
        }
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(
            seed ? CHAR_INS_BOT_LEVEL_SEED : CHAR_REP_BOT_LEVEL_HISTORY);
        stmt->setUInt64(0, bot->GetGUID().GetCounter());
        stmt->setUInt8(1, level);
        stmt->setUInt32(2, played);
        stmt->setString(3, bot->GetName());
        BotDb::Execute(stmt);
    }

    std::string const& key = state.Route->Key;
    if (state.TrackKey != key || state.TrackStep != state.Step)
    {
        bool const first = state.TrackStep == UINT32_MAX;
        state.TrackKey = key;
        state.TrackStep = state.Step;
        state.StepWarned = false;
        state.StepPlayedS = played;
        if (first)
        {
            BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID());
            if (cursor && cursor->GuideKey == key && CursorIndexIn(*state.Route, *cursor) == state.Step
                && cursor->StepPlayedS && cursor->StepPlayedS <= played)
                state.StepPlayedS = cursor->StepPlayedS;
        }
        state.CursorDirty = true;
    }

    uint32 const levelLimit = uint32(std::max<int32>(0, sBotConfig->Problems.LevelStallMinutes));
    uint32 const stepLimit = uint32(std::max<int32>(0, sBotConfig->Problems.StepDwellMinutes));
    uint32 const levelMin = (played - std::min(played, state.LevelPlayedS)) / 60;
    uint32 const dwellMin = (played - std::min(played, state.StepPlayedS)) / 60;
    bool const levelStalled = levelLimit && levelMin > levelLimit;
    bool const stepStalled = stepLimit && dwellMin > stepLimit;

    if (levelStalled && !state.LevelWarned)
    {
        state.LevelWarned = true;
        GuideEv("step", "stuck", bot, state).Str("kind", "level").UInt("level", uint32(level)).UInt("level_min", levelMin).Str("guide", key)
            .UInt("dwell_min", dwellMin).Emit();
    }
    if (stepStalled && !state.StepWarned)
    {
        state.StepWarned = true;
        GuideEv("step", "stuck", bot, state).Str("kind", "step").Str("guide", key).UInt("dwell_min", dwellMin).UInt("level", uint32(level)).Emit();
    }

    StuckInfo info;
    info.Name = bot->GetName();
    info.Level = level;
    info.LevelMinutes = levelMin;
    info.DwellMinutes = dwellMin;
    info.GuideKey = key;
    info.Step = state.Step;
    info.LevelStalled = levelStalled;
    info.StepStalled = stepStalled;
    std::lock_guard<std::mutex> lock(_stuckMutex);
    _stuckSnap[bot->GetGUID()] = { now, std::move(info) };
}

std::vector<BotQuestMgr::StuckInfo> BotQuestMgr::GetStuckInfos(uint32& levelLimitMin, uint32& stepLimitMin) const
{
    levelLimitMin = uint32(std::max<int32>(0, sBotConfig->Problems.LevelStallMinutes));
    stepLimitMin = uint32(std::max<int32>(0, sBotConfig->Problems.StepDwellMinutes));
    std::vector<StuckInfo> out;
    uint32 const now = getMSTime();
    std::lock_guard<std::mutex> lock(_stuckMutex);
    for (auto const& [guid, entry] : _stuckSnap)
        if (now - entry.first < 60000)      // a bot that stopped ticking (offline / non-Questing / parked) drops out
            out.push_back(entry.second);
    return out;
}

std::string BotQuestMgr::PersistedGiveUps(State const& state)
{
    std::string out;
    for (auto const& [questId, note] : state.GivenUpQuests)
        if (note.Reason == GIVEUP_OUTCLASSED)
            out += Trinity::StringFormat("{}={}:{};", questId, note.Head, note.Reason);
        else if (note.Level)
            out += Trinity::StringFormat("{}={}:{}:{};", questId, note.Head, note.Reason, note.Level);
    return out;
}

void BotQuestMgr::RestoreGiveUps(State& state, std::string const& stored)
{
    std::string_view rest(stored);
    while (!rest.empty())
    {
        size_t const end = rest.find(';');
        std::string_view const item = rest.substr(0, end);
        rest = end == std::string_view::npos ? std::string_view() : rest.substr(end + 1);
        size_t const eq = item.find('=');
        size_t const colon = item.find(':');
        if (eq == std::string_view::npos || colon == std::string_view::npos || colon < eq)
            continue;
        uint32 const questId = uint32(std::strtoul(std::string(item.substr(0, eq)).c_str(), nullptr, 10));
        uint32 const head = uint32(std::strtoul(std::string(item.substr(eq + 1, colon - eq - 1)).c_str(), nullptr, 10));
        std::string_view const tail = item.substr(colon + 1);
        std::string const reason(tail.substr(0, tail.find(':')));
        if (questId && reason == GIVEUP_OUTCLASSED)
            state.GivenUpQuests.emplace(questId, State::GiveUpNote{ head, reason, 0, true });
        else if (questId && tail.size() > reason.size() + 1)
            if (uint8 const level = Trinity::StringTo<uint8>(tail.substr(reason.size() + 1)).value_or(0))
                state.GivenUpQuests.emplace(questId, State::GiveUpNote{ head, reason, level, true });
    }
}


std::string BotQuestMgr::PersistedRewinds(Player const* bot, State& state)
{
    std::erase_if(state.RewindBudgets, [bot](auto const& each) { return bot->GetQuestStatus(each.first) != QUEST_STATUS_INCOMPLETE; });
    std::string out;
    for (auto const& [questId, budget] : state.RewindBudgets)
        if (budget.Rewinds || budget.TurnIn || budget.Relogged)
            out += Trinity::StringFormat("{}={}:{}:{}:{};", questId, budget.Rewinds, budget.TurnIn, budget.Total, budget.Relogged ? 1 : 0);
    return out;
}

void BotQuestMgr::RestoreRewinds(State& state, std::string const& stored)
{
    state.RewindBudgets.clear();
    for (std::string_view item : Trinity::Tokenize(stored, ';', false))
    {
        size_t const eq = item.find('=');
        if (eq == std::string_view::npos)
            continue;
        Optional<uint32> const questId = Trinity::StringTo<uint32>(item.substr(0, eq));
        std::vector<std::string_view> const parts = Trinity::Tokenize(item.substr(eq + 1), ':', true);
        if (!questId || parts.size() != 4)
            continue;
        State::RewindBudget budget;
        budget.Rewinds = Trinity::StringTo<uint32>(parts[0]).value_or(0);
        budget.TurnIn = Trinity::StringTo<uint32>(parts[1]).value_or(0);
        budget.Total = Trinity::StringTo<int32>(parts[2]).value_or(-1);
        budget.Relogged = parts[3] == "1";
        state.RewindBudgets.emplace(*questId, budget);
    }
}

uint32 BotQuestMgr::FindTakenBranchSibling(Player* bot, Quest const* quest, uint32 blocking) const
{
    uint32 const next = quest->GetNextQuestId();
    if (!next || bot->IsQuestRewarded(blocking) || bot->GetQuestStatus(blocking) != QUEST_STATUS_NONE)
        return 0;

    for (auto const& [id, sibling] : sObjectMgr->GetQuestTemplates())
    {
        if (id == quest->GetQuestId() || sibling->GetNextQuestId() != next)
            continue;
        int32 const prev = sibling->GetPrevQuestId();
        if (prev <= 0 || uint32(prev) == blocking)
            continue;
        // The sibling's own gate is one the bot passed (its prerequisite rewarded) or the bot holds the sibling.
        if (bot->IsQuestRewarded(uint32(prev)) || bot->GetQuestStatus(id) != QUEST_STATUS_NONE || bot->IsQuestRewarded(id))
            return id;
    }
    return 0;
}

void BotQuestMgr::AdvancePastQuest(Player* bot, State& state, uint32 questId, char const* endedBy)
{
    ScopedValue<char const*> const closeAs(state.EvAdvanceAs, endedBy);
    state.BoundGuard = false;   // a given-up quest is left, bound rows included

    // A quest's guide steps are contiguous (accept -> objectives -> turn-in), so moving past its
    // last step skips the quest as a unit. Bounded like SkipSatisfiedSteps: a malformed route must
    // not spin here.
    for (uint32 moved = 0; moved < 64; ++moved)
    {
        if (!state.Route || state.Step >= state.Route->Steps.size())
            return;

        if (!RowBelongsToQuest(state, state.Step, questId))
            return;

        Advance(bot, state);
    }
}

void BotQuestMgr::LeaveGivenUpQuest(Player* bot, State& state, uint32 questId)
{
    // A give-up never leaves the cursor on the row that gave up: a row the quest walk does not
    // pass (the quest was borrowed from outside the row's guide step) is stepped past on its own.
    uint32 const before = state.Step;
    AdvancePastQuest(bot, state, questId, "given_up");
    if (state.Step == before && state.Route && state.Step < state.Route->Steps.size())
    {
        ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "given_up");
        Advance(bot, state);
    }
}

bool BotQuestMgr::RowBelongsToQuest(State const& state, uint32 index, uint32 questId) const
{
    if (!state.Route || index >= state.Route->Steps.size() || !questId)
        return false;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    BotGuideStep const& row = steps[index];
    if (row.QuestId)
        return row.QuestId == questId;

    // A quest-less row is the work of the quest its guide step carries (the `goto` or `kill` line
    // beside the quest's `click`/`collect`), looked up the way ResolveStepQuest does: forward first,
    // then back, within the same Order group; a group without one falls to the row's done rule.
    for (uint32 i = index + 1; i < steps.size() && i < index + 8 && steps[i].Order == row.Order; ++i)
        if (steps[i].QuestId)
            return steps[i].QuestId == questId;
    for (uint32 i = index; i-- > 0 && steps[i].Order == row.Order;)
        if (steps[i].QuestId)
            return steps[i].QuestId == questId;
    for (BotGuideStepCondition const& cond : row.Conditions)
        if (cond.StepRole == BotGuideStepCondition::Role::Complete && !cond.Negate && cond.HasArg1 && cond.Arg1 > 0
            && (cond.KindId == BotGuideCondKind::QuestReady || cond.KindId == BotGuideCondKind::QuestCompleted
                || cond.KindId == BotGuideCondKind::ObjectiveRemaining)
            && uint32(cond.Arg1) == questId)
            return true;
    return false;
}

bool BotQuestMgr::InstanceOutOfReach(Player const* bot, uint32 mapId)
{
    MapEntry const* const entry = sMapStore.LookupEntry(mapId);
    if (!entry || !(entry->IsNonRaidDungeon() || entry->IsRaid()) || bot->GetMapId() == mapId)
        return false;

    Group const* const group = bot->GetGroup();
    if (!group)
        return true;
    if (group->isLFGGroup())
        return false;
    for (GroupReference const& ref : group->GetMembers())
        if (Player const* member = ref.GetSource(); member && member != bot && member->IsInWorld() && member->GetMapId() == mapId)
            return false;
    return true;
}

bool BotQuestMgr::IsGroupInstanceQuest(Quest const* quest)
{
    if (!quest)
        return false;
    switch (quest->GetQuestInfoID())
    {
        case 62:    // Raid
        case 81:    // Dungeon
        case 85:    // Heroic
        case 88:    // Raid (10)
        case 89:    // Raid (25)
        case 297:   // Important Quest (Raid)
            return true;
        default:
            return false;
    }
}

uint32 BotQuestMgr::QuestInstanceRowMap(Player const* bot, BotGuideRoute const* route, uint32 questId)
{
    if (!route || !questId || !IsGroupInstanceQuest(sObjectMgr->GetQuestTemplate(questId)))
        return 0;
    for (uint32 i = 0; i < route->Steps.size(); ++i)
        if (route->Steps[i].QuestId == questId)
            if (uint32 const instanceMap = RowInstanceMap(bot, route, i))
                return instanceMap;
    return 0;
}

void BotQuestMgr::GiveUpInstanceContent(Player* bot, State& state, uint32 questId, uint32 mapId, char const* at)
{
    MapEntry const* const entry = mapId != INSTANCE_MAP_UNSPAWNED ? sMapStore.LookupEntry(mapId) : nullptr;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    std::string detail;
    if (mapId == INSTANCE_MAP_UNSPAWNED)
    {
        std::string targets;
        if (state.Route && state.Step < state.Route->Steps.size())
            for (uint32 npc : state.Route->Steps[state.Step].NpcEntries())
                targets += (targets.empty() ? "" : ", ") + std::to_string(npc);
        detail = Trinity::StringFormat(
            "guide '{}' step {} ({}) works dungeon or raid quest {} '{}' (QuestInfo {}) whose target creature(s) [{}] have no spawn "
            "in the world data: its instance places them; the bot stands on map {}, is in no Dungeon Finder group",
            state.Route ? state.Route->Key : std::string(), state.Step, at, questId, quest ? quest->GetLogTitle() : std::string(),
            quest ? quest->GetQuestInfoID() : 0u, targets, bot->GetMapId());
        mapId = 0;
    }
    else
        detail = Trinity::StringFormat(
            "guide '{}' step {} ({}) works quest {} '{}' (QuestInfo {}) on map {} '{}', a {} the bot is not running: it stands on map {}, "
            "is in no Dungeon Finder group and no group member is inside",
            state.Route ? state.Route->Key : std::string(), state.Step, at, questId, quest ? quest->GetLogTitle() : std::string(),
            quest ? quest->GetQuestInfoID() : 0u, mapId, entry ? entry->MapName[DEFAULT_LOCALE] : "",
            entry && entry->IsRaid() ? "raid" : "dungeon", bot->GetMapId());
    bool const recorded = RecordProblem(bot, state, questId, PROBLEM_INSTANCE_CONTENT, detail);
    GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_INSTANCE_CONTENT)
        .Str("then", "skip_quest").Str("at", at).UInt("map", mapId).UInt("bot_map", bot->GetMapId())
        .Bool("recorded", recorded).Str("detail", detail).Emit();
    state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_INSTANCE_CONTENT });
}

bool BotQuestMgr::IsInstanceContentSubRow(State const& state) const
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return false;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[state.Step].Order;
    auto const givenUp = [&](BotGuideStep const& row)
    {
        if (!row.QuestId)
            return false;
        auto const itr = state.GivenUpQuests.find(row.QuestId);
        return itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_INSTANCE_CONTENT;
    };
    for (uint32 i = state.Step; i-- > 0 && steps[i].Order == order;)
        if (givenUp(steps[i]))
            return true;
    for (uint32 i = state.Step + 1; i < steps.size() && steps[i].Order == order; ++i)
        if (givenUp(steps[i]))
            return true;
    return false;
}

uint32 BotQuestMgr::RowTargetInstanceMap(Player const* bot, BotGuideStep const& step)
{
    std::vector<uint32> entries = step.NpcEntries();
    auto const addItemSources = [&entries](uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            entries.push_back(entry);
    };
    if (step.ItemId)
        addItemSources(step.ItemId);
    if (step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* objective = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
        {
            if (objective->Type == QUEST_OBJECTIVE_MONSTER)
                entries.push_back(uint32(objective->ObjectID));
            else if (objective->Type == QUEST_OBJECTIVE_ITEM)
                addItemSources(uint32(objective->ObjectID));
        }

    // A dungeon boss the world data spawns nowhere is placed by its instance: no target of the row standing on a
    // map the bot can reach counts as the instance's, as a target spawned only in such an instance does.
    if (entries.empty())
        return 0;
    uint32 instanceMap = 0;
    for (uint32 entry : entries)
        for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
        {
            if (!InstanceOutOfReach(bot, spawn.Map))
                return 0;
            if (!instanceMap)
                instanceMap = spawn.Map;
        }
    return instanceMap ? instanceMap : INSTANCE_MAP_UNSPAWNED;
}

uint32 BotQuestMgr::RowInstanceMap(Player const* bot, BotGuideRoute const* route, uint32 index)
{
    if (!route || index >= route->Steps.size())
        return 0;
    BotGuideStep const& step = route->Steps[index];
    uint32 const questId = step.QuestId;
    if (!questId || bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE || bot->IsQuestRewarded(questId)
        || !IsGroupInstanceQuest(sObjectMgr->GetQuestTemplate(questId)))
        return 0;
    uint32 const stepMap = StepTargetMap(route, index);
    if (stepMap != BotGuideRoute::MAP_UNKNOWN && InstanceOutOfReach(bot, stepMap))
        return stepMap;
    return RowTargetInstanceMap(bot, step);
}

uint32 BotQuestMgr::SkipInstanceContentRows(Player* bot, State& state)
{
    uint32 passed = 0;
    for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size(); ++guard)
    {
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        uint32 const questId = state.Route->Steps[state.Step].QuestId;
        if (!questId)
            break;
        bool const offMap = stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap);
        if (auto const itr = state.GivenUpQuests.find(questId); itr != state.GivenUpQuests.end())
        {
            // An on-map row of a quest given up for another reason keeps the step driver's own skip.
            if (!offMap && itr->second.Reason != PROBLEM_INSTANCE_CONTENT)
                break;
        }
        else
        {
            uint32 const instanceMap = RowInstanceMap(bot, state.Route, state.Step);
            if (!instanceMap)
                break;
            GiveUpInstanceContent(bot, state, questId, instanceMap, instanceMap == stepMap ? "route_travel" : "row_target");
        }
        uint32 const before = state.Step;
        AdvancePastQuest(bot, state, questId, "given_up");
        if (state.Step == before)
            break;
        ++passed;
    }
    return passed;
}

bool BotQuestMgr::IsBoardingVehicleLeg(Player* bot, State const& state, BotGuideStep const& step) const
{
    constexpr uint32 BOT_RIDE_SEAT_JOIN_MS = 3000;
    Unit const* const seat = bot->GetVehicleBase();
    return step.InVehicle && (!seat || state.RideSeatedVehicle != seat->GetGUID()) && state.RideClickMs && state.RideClickRoute == state.Route
        && state.Route && state.Step < state.Route->Steps.size() && &state.Route->Steps[state.Step] == &step
        && state.RideClickStep == state.Step && getMSTimeDiff(state.RideClickMs, getMSTime()) < BOT_RIDE_SEAT_JOIN_MS;
}

/// The per-step interaction state a step opens with: the stall and retry bookkeeping of the step the cursor left
/// (an object use or gossip that credited nothing) belongs to that step, whichever way the cursor moves.
void BotQuestMgr::ResetStepInteraction(State& state)
{
    state.ObjectiveCreditStalled = false;
    state.PaidGossipAttempts = 0;
    state.GossipSelectTotal = -1;
    state.GossipPointEmpty = false;
    state.SummonTalkSinceMs = 0;
    state.LastPaidGossipMs = 0;
    state.ObjectiveGossipTries = 0;
    state.ObjectiveGossipTotal = 0;
    state.StepGossipTotal = -1;
    state.StepGossipAnswerMs = 0;
    state.GossipSelectNpc.Clear();
    state.PointGossipNpc.Clear();
    state.GoUseBefore = -1;
    state.GoUseEntry = 0;
    state.CastBefore = -1;
    state.CastSpell = 0;
    state.OpenObject.Clear();
    state.OpenCastMs = 0;
    state.OpenTries = 0;
    state.OpenWalks = 0;
    state.DiagStepIndex = UINT32_MAX;
    state.DiagReason.clear();
    state.DiagEnteredStep = UINT32_MAX;
    state.AcceptNoStarterSinceMs = 0;
    state.AcceptStarterSpawnStep = UINT32_MAX;
    state.AcceptStarterSpawnRoute = nullptr;
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    state.ItemUseSelfStep = UINT32_MAX;
    state.ClickAbsentStep = UINT32_MAX;
    state.ClickLootStep = UINT32_MAX;
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
}

void BotQuestMgr::Advance(Player* bot, State& state)
{
    // A bound row's handler does not leave the step for any reason but the step's
    // completion: its "advance" is the group's loop (the next bound row, or the row again).
    if (state.BoundGuard && !state.Halted && state.Route && state.Step < state.Route->Steps.size()
        && state.Route->Steps[state.Step].Bound)
    {
        if (IsBoundStepDone(bot, state.Route->Steps[state.Step]))
            AdvancePastBoundGroup(bot, state);
        else
        {
            uint32 const row = state.Step;
            NextBoundRow(bot, state);
            if (state.Step == row)
            {
                uint32 first = 0, end = 0;
                BoundGroupRange(state, row, first, end);
                NoteBoundTurn(state, first, end - first);
            }
        }
        return;
    }

    if (state.Route && state.Step < state.Route->Steps.size())
    {
        BotGuideStep const& cur = state.Route->Steps[state.Step];
        if (cur.Action == BotGuideAction::Accept && cur.QuestId && bot && bot->GetQuestStatus(cur.QuestId) != QUEST_STATUS_NONE)
            ++state.Hist.Accepted;
        ++state.Hist.Executed;
    }
    if (state.Route && state.Step < state.Route->Steps.size() && state.EvRoute == state.Route && state.EvStep == state.Step)
    {
        BotEvent doneEv("Guide", "step", "done");
        doneEv.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route->Key).UInt("step", state.Step)
            .UInt("zygor_step", state.Route->Steps[state.Step].Order).UInt("ms", getMSTimeDiff(state.EvStepOpenMs, getMSTime()));
        if (state.EvDoneWhy)
            doneEv.Str("why", state.EvDoneWhy);
        doneEv.Emit();
        state.EvDoneWhy = nullptr;
        CloseAttemptEvent(state, state.EvAdvanceAs ? state.EvAdvanceAs : "done", "");   // before the retry count below is spent
    }
    // The failing step itself completed - its retry count is spent. Advancing any
    // other step (the objective steps a turn-in's rewind walks again) keeps it.
    if (state.Step == state.FailStepIndex)
    {
        state.FailStepIndex = UINT32_MAX;
        state.StepAttempts = 0;
    }
    ++state.Step;
    // The cursor left the last row of its Zygor step - the step completed. Its first completion jump
    // whose condition holds is taken at the next ApplyStepJumps (a caller's loop never sees the cursor jump).
    if (state.Route && !state.PendingJump && state.Step - 1 < state.Route->Steps.size())
    {
        uint32 const leftOrder = state.Route->Steps[state.Step - 1].Order;
        if (state.Step >= state.Route->Steps.size() || state.Route->Steps[state.Step].Order != leftOrder)
            if (std::vector<BotGuideStepJump> const* jumps = state.Route->JumpsAt(leftOrder))
                for (BotGuideStepJump const& jump : *jumps)
                    if (jump.OnComplete && EvaluateBotGuideJumpCondition(bot, jump.Cond))
                    {
                        state.PendingJump = &jump;
                        state.PendingJumpRoute = state.Route;
                        state.PendingJumpFrom = leftOrder;
                        break;
                    }
    }
    if (state.HuntGroup != UINT32_MAX && (state.Step < state.HuntGroup || state.Step >= state.HuntGroupEnd))
        ClearHuntPoints(state);     // the rotation belongs to the bound group it left
    state.GrindStep = UINT32_MAX;   // a grind belongs to its gate step
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    // A hunt's emptied spawns belong to the step that emptied them.
    state.HuntSpawnStep = UINT32_MAX;
    state.HuntSpawnItemId = 0;
    state.HuntEmptiedSpawns.clear();
    state.EmptiedChestStep = UINT32_MAX;
    state.EmptiedChests.clear();
    state.SkipReportedChests.clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    state.RetreatActive = false;    // a new step fights its own fight
    state.RetreatCount = 0;
    ResetStepInteraction(state);
    // A plan belongs to the step that chose it: a flight to the *next* step's
    // coordinate must not be re-issued for the step after that.
    ClearTravelPlan(state);
    state.CursorDirty = true;      // persisted by MaybeSaveRouteCursor (throttled)

    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
}

bool BotQuestMgr::IsBoundStepDone(Player* bot, BotGuideStep const& step) const
{
    if (step.KillGivesNoItem)
        return true;
    // A `click` row on a chest that sources a short item objective of its quest is done by the chest's item, not
    // by the objective count a kill's credit of the same objective can reach first.
    if (step.Action == BotGuideAction::Click && step.GameObjectId && step.QuestId
        && ChestSourcesShortItemObjective(bot, step.QuestId, step.GameObjectId))
        return false;
    // A `click` row whose quest holds the full hidden item objective a later row of its step collects or uses is done.
    if (step.Action == BotGuideAction::Click && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && BotQuestDetail::StepLaterItemObjectiveFull(bot, step, step.QuestId))
        return true;
    if (BotQuestDetail::StepKillsGaveReagents(bot, step, step.QuestId))
        return true;
    // A row without a complete condition is done with its own objective.
    if (!step.HasComplete && BotQuestDetail::StepOwnObjectiveFull(bot, step, step.QuestId))
        return true;
    // Every `|q` pair of the step is full, or its quest is not INCOMPLETE in this bot's log.
    return EvaluateBotGuideBoundDone(bot, step);
}

void BotQuestMgr::BoundGroupRange(State const& state, uint32 index, uint32& first, uint32& end) const
{
    first = index;
    end = index + 1;
    if (!state.Route || index >= state.Route->Steps.size() || !state.Route->Steps[index].Bound)
        return;

    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[index].Order;
    while (first > 0 && steps[first - 1].Bound && steps[first - 1].Order == order)
        --first;
    while (end < steps.size() && steps[end].Bound && steps[end].Order == order)
        ++end;
}

bool BotQuestMgr::BoundRowApplies(Player* bot, BotGuideStep const& step) const
{
    return !step.HasOnly
        || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr);
}

void BotQuestMgr::AdvancePastBoundGroup(Player* bot, State& state)
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    BotGuideStep const& step = state.Route->Steps[state.Step];
    // A Zygor line with both `|gossip` and `|q` compiles to a bound row and an unbound twin (same step, action, quest,
    // objective and npc) that picks the gossip; the gossip is the means to the credit, so the twin passes with the group.
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    while (end < rows.size() && !rows[end].Bound && rows[end].Order == step.Order && rows[end].Action == step.Action
        && rows[end].QuestId == step.QuestId && rows[end].ObjectiveIndex == step.ObjectiveIndex && rows[end].NpcId == step.NpcId)
        ++end;
    GuideEv("step", "bound", bot, state).Str("kind", "complete").Str("guide", state.Route->Key).UInt("quest", step.QuestId).Int("objective", step.ObjectiveIndex)
        .Str("action", ActionName(step.Action)).UInt("group_first", first).UInt("group_end", end - 1).Emit();

    state.BoundGuard = false;
    while (state.Route && state.Step < end && state.Step < state.Route->Steps.size())
        Advance(bot, state);

    state.BoundWaitStep = UINT32_MAX;
    state.BoundWrapGroup = UINT32_MAX;
    state.BoundIdleRows = 0;
    state.BoundIdleSinceMs = 0;
    state.BoundTalkWaitStep = UINT32_MAX;
    ClearHuntPoints(state);
}

void BotQuestMgr::NextBoundRow(Player* bot, State& state)
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    uint32 const size = end - first;
    uint32 const current = state.Step;

    // The next row of the group that applies to this bot and has something to do, wrapping to the first.
    uint32 next = current;
    bool wrapped = false;
    for (uint32 n = 1; n < size; ++n)
    {
        uint32 const candidate = first + (current - first + n) % size;
        if (BoundRowApplies(bot, state.Route->Steps[candidate]) && !IsBoundUseRowSpent(bot, state.Route->Steps[candidate])
            && !IsBoundCastRowSpent(bot, state.Route->Steps[candidate]))
        {
            next = candidate;
            wrapped = candidate <= current;
            break;
        }
    }

    if (next == current)
        return;     // a group of one (or of one applicable row) repeats its row
    NoteBoundTurn(state, first, size);

    if (wrapped && state.BoundWrapGroup != first)
    {
        BotGuideStep const& head = state.Route->Steps[next];
        GuideEv("step", "bound", bot, state).Str("kind", "loop").Str("guide", state.Route->Key).UInt("from_step", current).UInt("to_step", next)
            .Str("action", ActionName(head.Action)).UInt("quest", head.QuestId).Int("objective", head.ObjectiveIndex).Emit();
        state.BoundWrapGroup = first;
    }

    // The row's own action state starts over; the step's budget, death count and retry
    // bookkeeping belong to the whole group and are kept (Advance would reset them).
    state.Step = next;
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.HasMoveTarget = false;
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    state.ObjectiveCreditStalled = false;
    state.GoUseBefore = -1;
    state.GoUseEntry = 0;
    state.CastBefore = -1;
    state.CastSpell = 0;
    state.OpenObject.Clear();
    state.OpenCastMs = 0;
    state.OpenTries = 0;
    state.OpenWalks = 0;
    state.DiagStepIndex = UINT32_MAX;
    state.DiagReason.clear();
    state.DiagEnteredStep = UINT32_MAX;
    state.ItemUseSelfStep = UINT32_MAX;
    state.ClickAbsentStep = UINT32_MAX;
    state.ClickLootStep = UINT32_MAX;
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
    ClearTravelPlan(state);
    state.CursorDirty = true;
}

bool BotQuestMgr::HandOverToBoundTalkRow(Player* bot, State& state, uint32 entry)
{
    if (!entry || !state.Route || state.Step >= state.Route->Steps.size())
        return false;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const from = state.Step;
    uint32 talkRow = UINT32_MAX;
    for (uint32 i = first; i < end && talkRow == UINT32_MAX; ++i)
    {
        BotGuideStep const& row = steps[i];
        if (i == from || (row.Action != BotGuideAction::Talk && row.Action != BotGuideAction::Target) || !BoundRowApplies(bot, row))
            continue;
        std::vector<uint32> const entries = row.NpcEntries();
        if (std::ranges::find(entries, entry) != entries.end())
            talkRow = i;
    }
    if (talkRow == UINT32_MAX)
        return false;

    for (uint32 n = end - first; n > 0 && state.Step != talkRow; --n)
    {
        uint32 const before = state.Step;
        NextBoundRow(bot, state);
        if (state.Step == before)
            break;
    }
    if (state.Step != talkRow)
        return false;
    GuideEv("step", "bound", bot, state).Str("kind", "item_use_handover").Str("guide", state.Route->Key).UInt("from_step", from)
        .UInt("to_step", talkRow).UInt("entry", entry).UInt("quest", steps[talkRow].QuestId).Emit();
    return true;
}

uint32 BotQuestMgr::FindUnboundClickSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const
{
    if (!state.Route || !step.QuestId || step.Action == BotGuideAction::Click)
        return UINT32_MAX;
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = groupEnd; i < rows.size() && rows[i].Order == step.Order; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (!row.Bound && row.Action == BotGuideAction::Click && row.GameObjectId && row.QuestId == step.QuestId
            && row.ObjectiveIndex == step.ObjectiveIndex && BoundRowApplies(bot, row))
            return i;
    }
    return UINT32_MAX;
}

uint32 BotQuestMgr::FindUnboundTurnInSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const
{
    if (!state.Route || step.Action != BotGuideAction::Talk || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1)
        return UINT32_MAX;
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = groupEnd; i < rows.size() && rows[i].Order == step.Order; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (row.Bound || row.Action != BotGuideAction::TurnIn || !row.QuestId || row.QuestId == step.QuestId
            || !BoundRowApplies(bot, row) || bot->GetQuestStatus(row.QuestId) != QUEST_STATUS_COMPLETE
            || !IsQuestEnderCreature(row.QuestId, step.NpcId))
            continue;
        // The objective stays pursued once the cursor has left the bound group.
        for (uint32 n = i + 1; n < rows.size() && rows[n].Order == step.Order; ++n)
            if (rows[n].QuestId == step.QuestId && rows[n].ObjectiveIndex == step.ObjectiveIndex)
                return i;
    }
    return UINT32_MAX;
}

uint32 BotQuestMgr::FindUnboundCollectSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const
{
    if (!state.Route || step.Action != BotGuideAction::Talk || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1)
        return UINT32_MAX;
    QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
    if (!own || own->Type != QUEST_OBJECTIVE_ITEM || own->ObjectID <= 0)
        return UINT32_MAX;
    // A spawned NPC respawns and a summoned one stands in sight: the talk row waits for both.
    for (uint32 const npc : step.NpcEntries())
        if (CreatureEntryIsSpawned(npc) || bot->FindNearestCreature(npc, BOT_NPC_SEARCH_RANGE))
            return UINT32_MAX;
    uint32 const itemId = uint32(own->ObjectID);
    if (std::ranges::none_of(GetItemSourceGameObjects(itemId), [](uint32 entry) { return BotWorldIndex::GameObject(entry).Spawns != 0; }))
        return UINT32_MAX;
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = groupEnd; i < rows.size() && rows[i].Order == step.Order; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (!row.Bound && row.Action == BotGuideAction::Collect && row.ItemId == itemId && row.QuestId == step.QuestId
            && row.ObjectiveIndex == step.ObjectiveIndex && BoundRowApplies(bot, row))
            return i;
    }
    return UINT32_MAX;
}

bool BotQuestMgr::MoveBoundCursorTo(Player* bot, State& state, uint32 row)
{
    uint32 const from = state.Step;
    state.BoundGuard = false;
    for (uint32 n = row - from; n > 0 && state.Route && state.Step < row; --n)
        Advance(bot, state);
    state.BoundWaitStep = UINT32_MAX;
    state.BoundWrapGroup = UINT32_MAX;
    state.BoundIdleRows = 0;
    state.BoundIdleSinceMs = 0;
    ClearHuntPoints(state);
    return state.Step == row;
}

bool BotQuestMgr::HoldBoundRow(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 entry,
    bool walkToPoint)
{
    uint32 const now = getMSTime();
    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    uint32 const size = end - first;

    // The group's other rows act first; once every row found nothing, the cursor holds where it
    // is for BOUND_IDLE_RECHECK_MS before trying them again.
    if (size > 1)
    {
        if (state.BoundIdleRows + 1 < size)
        {
            ++state.BoundIdleRows;
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step != before)
                return true;
        }
        else if (state.BoundIdleRows + 1 == size)
        {
            ++state.BoundIdleRows;
            state.BoundIdleSinceMs = now;
        }
        else if (getMSTimeDiff(state.BoundIdleSinceMs, now) >= BOUND_IDLE_RECHECK_MS)
        {
            state.BoundIdleRows = 0;
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step != before)
                return true;
        }
    }

    // A sticky group is shown beside the steps after it and not waited on: with nothing left to act on, its objective is
    // left to the later row that names it, and the steps between collect its kills on their way (CollectStickyEntries).
    if (step.Sticky && step.QuestId && step.ObjectiveIndex >= 1 && state.Route
        && LaterRowHoldsObjective(*state.Route, state.Step, step))
    {
        state.EvDoneWhy = "sticky_left_to_later_row";
        AdvancePastBoundGroup(bot, state);
        return true;
    }

    // The group's other hunt points before the respawn wait. A target of another row in reach is
    // that row's to act on: the cursor moves to it instead of logging a wait for this row's entry.
    switch (RotateHuntPoints(bot, state, step, questId, entry, first, end))
    {
        case HuntRotation::Walking:
            return true;
        case HuntRotation::TargetInReach:
            if (size > 1)
            {
                uint32 const before = state.Step;
                NextBoundRow(bot, state);
                if (state.Step != before)
                    return true;
            }
            if (HoldByUnusableTalkTarget(bot, state, step, questId, walkToPoint))
                return true;
            break;
        default:
            break;
    }

    // With no hunt rotation (one point, or every point found empty) the row's own NPC in reach is held by the same way.
    if (HoldByUnusableTalkTarget(bot, state, step, questId, walkToPoint))
        return true;

    // A bound row with nothing to act on hands the cursor to an unbound click row of the same Zygor step that
    // carries its quest and objective: the clicked object is the source of the row's target (a summon or the
    // item the objective counts), and the unbound row stays until the objective is full.
    if (uint32 const sourceRow = FindUnboundClickSourceRow(bot, state, step, end); sourceRow != UINT32_MAX)
    {
        uint32 const from = state.Step;
        if (MoveBoundCursorTo(bot, state, sourceRow))
        {
            BotGuideStep const& to = state.Route->Steps[sourceRow];
            GuideEv("step", "bound", bot, state).Str("kind", "click_source_handover").Str("guide", state.Route->Key)
                .UInt("from_step", from).UInt("to_step", sourceRow).UInt("quest", to.QuestId).Int("objective", to.ObjectiveIndex).Emit();
            return true;
        }
    }

    if (walkToPoint)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
            && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "no living target for the bound row; walking to its point to wait for a respawn",
                DescribeTravelTarget(bot, step));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
    }

    // At the point of a talk row whose NPC the world does not have, no respawn is coming: the step's collect row loots the
    // same objective's item from gameobjects.
    if (uint32 const collectRow = FindUnboundCollectSourceRow(bot, state, step, end); collectRow != UINT32_MAX)
    {
        uint32 const from = state.Step;
        if (MoveBoundCursorTo(bot, state, collectRow))
        {
            BotGuideStep const& to = state.Route->Steps[collectRow];
            GuideEv("step", "bound", bot, state).Str("kind", "collect_source_handover").Str("guide", state.Route->Key)
                .UInt("from_step", from).UInt("to_step", collectRow).UInt("quest", to.QuestId).Int("objective", to.ObjectiveIndex).Emit();
            return true;
        }
    }

    if (state.BoundWaitStep != state.Step)
    {
        state.BoundWaitStep = state.Step;
        GuideEv("step", "bound", bot, state).Str("kind", "wait_respawn").Str("action", ActionName(step.Action)).UInt("quest", questId)
            .UInt("entry", entry).UInt("respawn_s", step.RespawnS).UInt("budget_ms", StepInteractionTimeout(bot, step)).Emit();
    }
    return walkToPoint;
}

namespace
{
    std::string DescribeTalkRowRefusal(Player* bot, BotGuideStep const& step);
}

bool BotQuestMgr::HoldByUnusableTalkTarget(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool walkToPoint)
{
    // A talk row's own NPC in reach that the row could not talk to: the bot holds by it instead of walking off to the
    // row's point (out of the NPC's reach, which reopens the hunt and walks back here). The hold ends the step once the
    // step's interaction budget has passed on the wall clock since the NPC was first seen unusable, whatever fights or
    // other objectives' credits paused or refreshed the step's own clock meanwhile.
    if (!walkToPoint || step.Action != BotGuideAction::Talk || !step.NpcId)
        return false;
    Creature const* npc = bot->FindNearestCreature(step.NpcId, BOT_CREATURE_SEARCH_RANGE);
    if (!npc)
        return false;

    // The row's own objective is an object (the cage the NPC sits in): the object is clicked.
    if (QuestObjective const* const own = step.QuestId == questId && step.ObjectiveIndex >= 1
            ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(questId), step.ObjectiveIndex) : nullptr;
        own && own->Type == QUEST_OBJECTIVE_GAMEOBJECT && own->ObjectID > 0 && !IsGuideQuestObjectiveDone(bot, questId, *own)
        && bot->FindNearestGameObject(uint32(own->ObjectID), BOT_CREATURE_SEARCH_RANGE))
    {
        BotGuideStep click = step;
        click.GameObjectId = uint32(own->ObjectID);
        click.TargetIds = { click.GameObjectId };
        DoClick(bot, state, click);
        return true;
    }

    // A turn-in of the same Zygor step that this NPC ends grants the talk row's objective: the cursor moves to it.
    // Combat and evading pass, so the NPC is then only held by.
    if (!npc->IsInCombat() && !npc->IsInEvadeMode())
    {
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        if (uint32 const turnInRow = FindUnboundTurnInSourceRow(bot, state, step, end); turnInRow != UINT32_MAX)
        {
            uint32 const from = state.Step;
            uint32 const objectiveQuest = step.QuestId;
            int32 const objective = step.ObjectiveIndex;
            uint32 const turnInQuest = state.Route->Steps[turnInRow].QuestId;
            if (MoveBoundCursorTo(bot, state, turnInRow))
            {
                GuideEv("step", "bound", bot, state).Str("kind", "turnin_source_handover").Str("guide", state.Route->Key)
                    .UInt("from_step", from).UInt("to_step", turnInRow).UInt("quest", turnInQuest)
                    .UInt("objective_quest", objectiveQuest).Int("objective", objective).Emit();
            }
            return true;
        }
    }

    uint32 const now = getMSTime();
    uint32 const budget = StepInteractionTimeout(bot, step);
    std::string const why = std::string(!npc->IsGossip() ? "no_gossip_flag"
        : !bot->InSamePhase(npc) ? "other_phase"
        : (npc->IsInCombat() || npc->IsInEvadeMode()) ? "in_combat"
        : "no_option_credits_row");
    if (state.TalkUnusableStep != state.Step || state.TalkUnusableKey != state.EvStepOpenMs)
    {
        state.TalkUnusableStep = state.Step;
        state.TalkUnusableKey = state.EvStepOpenMs;
        state.TalkUnusableSinceMs = now;
    }
    if (state.BoundWaitStep != state.Step)
    {
        state.BoundWaitStep = state.Step;
        GuideEv("step", "bound", bot, state).Str("kind", "talk_target_unusable").UInt("quest", questId)
            .UInt("entry", npc->GetEntry()).UInt("spawn", uint32(npc->GetSpawnId())).Str("why", why)
            .Real("yd", bot->GetDistance(npc)).UInt("budget_ms", budget)
            .UInt("held_ms", getMSTimeDiff(state.TalkUnusableSinceMs, now)).Emit();
    }

    uint32 const heldMs = getMSTimeDiff(state.TalkUnusableSinceMs, now);
    if (heldMs >= budget)
    {
        if (RewindUncreditedStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING))
            return true;
        std::string const detail = "talk row's NPC '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ", spawn " + std::to_string(uint32(npc->GetSpawnId())) + ") in reach for " + std::to_string(heldMs)
            + " ms but the row cannot talk to it (" + why + "); " + DescribeTalkRowRefusal(bot, step);
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", STOP_BOUND_TALK_CREDITS_NOTHING)
            .Str("then", "fail_step").UInt("entry", npc->GetEntry()).Str("why", why).UInt("held_ms", heldMs)
            .UInt("budget_ms", budget).Str("detail", detail).Emit();
        state.TalkUnusableStep = UINT32_MAX;
        FailStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING, detail);
        return true;
    }

    BOT_QUEST_DIAG(bot, state, "talk row's NPC '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
        + ") in reach but the row cannot talk to it (" + why + "); holding until " + std::to_string(budget)
        + " ms have passed since it was first seen");
    return true;
}

void BotQuestMgr::ClearHuntPoints(State& state)
{
    state.HuntRoute = nullptr;
    state.HuntGroup = UINT32_MAX;
    state.HuntGroupEnd = UINT32_MAX;
    state.HuntSpots.clear();
    state.HuntEmpty.clear();
    state.HuntCurrent = 0;
    state.HuntAllEmptyLogged = false;
}

namespace
{
    /// The spawns, in the bot's phases and within reach of (\a x, \a y), of the creatures the kill rows [\a first, \a end) name
    /// or their progress bar counts, nearest first.
    void AddSpawnHuntSpots(Player* bot, std::vector<BotGuideStep> const& steps, uint32 first, uint32 end, float x, float y,
        std::function<void(float, float, float)> const& add)
    {
        constexpr float SPAWN_HUNT_RADIUS_YD = 400.0f;
        std::vector<std::pair<float, BotCreatureSpawnPoint const*>> spawns;
        for (uint32 row = first; row < end && row < steps.size(); ++row)
        {
            if (steps[row].Action != BotGuideAction::Kill && steps[row].Action != BotGuideAction::Mob)
                continue;
            // A row that names no creature id hunts what fills the progress bar its objective is or belongs to.
            std::vector<uint32> entries = steps[row].NpcEntries();
            if (entries.empty() && steps[row].QuestId)
                AddProgressBarKillTargets(bot, steps[row].QuestId, GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(steps[row].QuestId),
                    steps[row].ObjectiveIndex), entries);
            for (uint32 entry : entries)
                for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
                {
                    float const d = std::hypot(spawn.X - x, spawn.Y - y);
                    if (spawn.Map != bot->GetMapId() || d > SPAWN_HUNT_RADIUS_YD)
                        continue;
                    CreatureData const* data = sObjectMgr->GetCreatureData(spawn.SpawnId);
                    if (data && data->phaseId && !bot->GetPhaseShift().HasPhase(data->phaseId))
                        continue;
                    spawns.emplace_back(d, &spawn);
                }
        }
        std::ranges::sort(spawns, {}, &std::pair<float, BotCreatureSpawnPoint const*>::first);
        for (auto const& [d, spawn] : spawns)
            add(spawn->X, spawn->Y, spawn->Z);
    }
}

bool BotQuestMgr::HuntsAwayFromPoint(Player const* bot, State const& state)
{
    constexpr float HUNT_RETURN_YD = 500.0f;    // farther off (a graveyard, a port) the step's own trip brings the bot back
    if (!state.Route || state.HuntRoute != state.Route || state.Step < state.HuntGroup || state.Step >= state.HuntGroupEnd
        || state.HuntCurrent >= state.HuntSpots.size())
        return false;
    State::HuntSpot const& spot = state.HuntSpots[state.HuntCurrent];
    if (!std::strcmp(spot.Source, "guide") && std::ranges::find(state.HuntEmpty, true) == state.HuntEmpty.end())
        return false;
    return bot->GetExactDist2d(spot.X, spot.Y) <= HUNT_RETURN_YD;
}

BotQuestMgr::HuntRotation BotQuestMgr::RotateHuntPoints(Player* bot, State& state, BotGuideStep const& step, uint32 questId,
    uint32 entry, uint32 first, uint32 end)
{
    if (sBotConfig->Quest.HuntPoints == 0 || !state.Route)
        return HuntRotation::Off;

    // With the row's own objective full, the spawn of the other open one leads the bot (FightBoundOpenObjective).
    if (BoundOpenObjectiveSpawn(bot, step))
        return HuntRotation::Off;

    constexpr float HUNT_POINT_MERGE_YD = 30.0f;    // the compiler's de-duplication distance
    constexpr float HUNT_POINT_ARRIVE_YD = 10.0f;   // at the point: its search is the bot's
    constexpr uint32 HUNT_ROUND_MS = 30000;         // the wait after a round of empty points

    // The group's points, built once per group: each row's own guide point, then every row's hunt points,
    // on the bot's map, one per 30 yd.
    if (state.HuntRoute != state.Route || state.HuntGroup != first || state.HuntGroupEnd != end)
    {
        ClearHuntPoints(state);
        state.HuntRoute = state.Route;
        state.HuntGroup = first;
        state.HuntGroupEnd = end;
        uint32 const mapId = bot->GetMapId();
        auto add = [&](float x, float y, float z, bool hasZ, char const* source)
        {
            for (State::HuntSpot const& spot : state.HuntSpots)
                if (std::hypot(spot.X - x, spot.Y - y) <= HUNT_POINT_MERGE_YD)
                    return;
            State::HuntSpot spot;
            spot.X = x;
            spot.Y = y;
            spot.Z = z;
            spot.HasZ = hasZ;
            spot.Source = source;
            state.HuntSpots.push_back(spot);
        };
        for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
        {
            BotGuideStep const& rowStep = state.Route->Steps[row];
            if (rowStep.HasCoordinate() && (!rowStep.HasMapId || rowStep.MapId == mapId))
                add(rowStep.WorldX, rowStep.WorldY, 0.0f, false, "guide");
        }
        for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
            if (std::vector<BotGuideHuntPoint> const* points = sBotGuideMgr->GetHuntPoints(state.Route->Steps[row].StepId))
                for (BotGuideHuntPoint const& point : *points)
                    if (point.MapId == mapId)
                        add(point.X, point.Y, point.Z, point.HasZ, point.Spawns ? "spawns" : state.Route->Source.c_str());
        // A group with no other point than an empty guide point hunts at the spawns of its own creatures around it.
        if (state.HuntSpots.size() == 1)
            AddSpawnHuntSpots(bot, state.Route->Steps, first, end, state.HuntSpots.front().X, state.HuntSpots.front().Y,
                [&](float x, float y, float z) { add(x, y, z, true, "world_spawns"); });
        state.HuntEmpty.assign(state.HuntSpots.size(), false);

        // The hunt starts at the point nearest the bot (the row's own point when it stands there).
        float best = 0.0f;
        for (uint32 i = 0; i < state.HuntSpots.size(); ++i)
        {
            float const d = std::hypot(state.HuntSpots[i].X - bot->GetPositionX(), state.HuntSpots[i].Y - bot->GetPositionY());
            if (i == 0 || d < best)
            {
                best = d;
                state.HuntCurrent = i;
            }
        }
    }

    uint32 const count = uint32(state.HuntSpots.size());
    if (count <= 1)
        return HuntRotation::Off;   // one point: today's single-point hold

    // The group's targets: every row's entries the target layer was told, this row's own, each row's npc.
    std::vector<uint32> entries;
    auto addEntry = [&entries](uint32 e) { if (e && std::find(entries.begin(), entries.end(), e) == entries.end()) entries.push_back(e); };
    for (auto const& [row, rowEntries] : state.LayerHints.RowEntries)
        if (row >= first && row < end)
            for (uint32 e : rowEntries)
                addEntry(e);
    addEntry(entry);
    for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
        addEntry(state.Route->Steps[row].NpcId);
    if (entries.empty())
        return HuntRotation::Off;

    // A living target in reach: the rows act on it; every point may hold targets again.
    Creature const* reached = nullptr;
    for (Creature const* creature : CreaturesOfEntries(bot, entries, BOT_CREATURE_SEARCH_RANGE))
        if (creature->IsAlive() && !SpellClickIsSpent(state, creature->GetGUID()) && !SpellClickIsClosed(bot, creature)
            && (!reached || bot->GetExactDist(creature) < bot->GetExactDist(reached)))
            reached = creature;
    if (reached)
    {
        std::fill(state.HuntEmpty.begin(), state.HuntEmpty.end(), false);
        state.HuntAllEmptyLogged = false;
        // A creature to spell-click that the click search did not take from here (out of the bot's sight): the bot walks
        // up to it and not back to the row's own point.
        if (reached->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && !bot->IsValidAttackTarget(reached)
            && bot->GetDistance(reached) > BOT_APPROACH_RANGE)
        {
            WalkToTarget(bot, state, reached->GetPositionX(), reached->GetPositionY(), reached->GetPositionZ());
            return HuntRotation::Walking;
        }
        return HuntRotation::TargetInReach;
    }

    // Every point was found empty: the respawn wait, and then another round of the points - the bot may wait at the
    // one point nothing comes back to.
    if (state.HuntAllEmptyLogged)
    {
        if (getMSTimeDiff(state.HuntAllEmptyMs, getMSTime()) < HUNT_ROUND_MS)
            return HuntRotation::AllEmpty;
        std::fill(state.HuntEmpty.begin(), state.HuntEmpty.end(), false);
        state.HuntAllEmptyLogged = false;
    }

    auto resolve = [bot](State::HuntSpot& spot, float& x, float& y, float& z)
    {
        x = spot.X;
        y = spot.Y;
        z = spot.Z;
        if (!spot.HasZ)
        {
            float ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT);
            // The top-down ground is the hill above a cave. The floor nearest the bot's height wins when it is within
            // 25 yd of it and the top-down ground is farther than that or invalid. It is kept for the point: asked again on
            // the walk, a bot a little below that floor would get the hill.
            float nearGround = 0.0f;
            if ((!std::isfinite(ground) || ground < -10000.0f || std::fabs(ground - bot->GetPositionZ()) > 25.0f)
                && sBotGuideMgr->NearestFloorAt(bot, x, y, bot->GetPositionZ(), nearGround)
                && std::fabs(nearGround - bot->GetPositionZ()) <= 25.0f)
            {
                ground = nearGround;
                spot.Z = nearGround;
                spot.HasZ = true;
            }
            z = (std::isfinite(ground) && ground > -10000.0f) ? ground : bot->GetPositionZ();
        }
    };
    auto walk = [&](uint32 index)
    {
        float x, y, z;
        resolve(state.HuntSpots[index], x, y, z);
        BotTargetHints& hints = state.LayerHints;
        hints.HasPoint = true;
        hints.PointTried = true;
        hints.X = x;
        hints.Y = y;
        hints.Z = z;
        WalkToTarget(bot, state, x, y, z);
        return std::make_tuple(x, y, z);
    };

    // Not at the current point yet: walk on to it (its search is the bot's once there).
    State::HuntSpot const& current = state.HuntSpots[state.HuntCurrent];
    if (std::hypot(current.X - bot->GetPositionX(), current.Y - bot->GetPositionY()) > HUNT_POINT_ARRIVE_YD)
    {
        BOT_QUEST_DIAG(bot, state, "bound group: walking to hunt point " + std::to_string(state.HuntCurrent + 1) + "/"
            + std::to_string(count) + " (" + current.Source + ")");
        walk(state.HuntCurrent);
        return HuntRotation::Walking;
    }

    // At the current point with nothing living in reach: it is empty; the nearest unvisited point is next.
    state.HuntEmpty[state.HuntCurrent] = true;
    uint32 next = UINT32_MAX;
    float best = 0.0f;
    for (uint32 i = 0; i < count; ++i)
    {
        if (state.HuntEmpty[i])
            continue;
        float const d = std::hypot(state.HuntSpots[i].X - bot->GetPositionX(), state.HuntSpots[i].Y - bot->GetPositionY());
        if (next == UINT32_MAX || d < best)
        {
            next = i;
            best = d;
        }
    }

    if (next == UINT32_MAX)
    {
        state.HuntAllEmptyLogged = true;
        state.HuntAllEmptyMs = getMSTime();
        GuideEv("step", "bound", bot, state).Str("kind", "hunt_all_empty").UInt("quest", questId).UInt("points", count).Emit();
        return HuntRotation::AllEmpty;
    }

    state.HuntCurrent = next;
    auto const [x, y, z] = walk(next);
    GuideEv("step", "bound", bot, state).Str("kind", "hunt_point").UInt("quest", questId).UInt("point", next + 1).UInt("points", count)
        .Str("source", state.HuntSpots[next].Source).Real("x", x).Real("y", y).Real("z", z).Emit();
    (void)step;
    return HuntRotation::Walking;
}

namespace
{
    /// Why a bound talk row's interaction credits nothing: its own objective and, when the core refuses it as not
    /// completable, the open objectives it is sequenced behind.
    std::string DescribeTalkRowRefusal(Player* bot, BotGuideStep const& step)
    {
        Quest const* quest = step.QuestId ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
        QuestObjective const* own = quest && step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        std::string detail = "talk to " + std::to_string(step.NpcId) + " for quest " + std::to_string(step.QuestId)
            + " credited nothing";
        if (!own)
            return detail + " (the row names no objective of the quest)";
        detail += "; row objective " + std::to_string(own->ID) + " type " + std::to_string(own->Type) + " object "
            + std::to_string(own->ObjectID) + " ";
        // A PROGRESS_BAR objective has no slot data: the core's complete answer stands for its count.
        if (own->Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            detail += bot->IsQuestObjectiveComplete(step.QuestId, own->ID) ? "bar full" : "bar not full";
        else
            detail += std::to_string(bot->GetQuestObjectiveData(*own)) + "/" + std::to_string(own->Amount);
        if (bot->IsQuestObjectiveCompletable(step.QuestId, own->ID))
            return detail + ", completable but this interaction is not its credit";
        detail += ", not completable: open earlier objectives";
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (&objective == own)
                break;
            if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !bot->IsQuestObjectiveComplete(step.QuestId, objective.ID))
                detail += " " + std::to_string(objective.ID) + " (type " + std::to_string(objective.Type) + " object "
                    + std::to_string(objective.ObjectID) + ")";
        }
        return detail;
    }
}

bool BotQuestMgr::BoundOtherObjectiveOpen(Player* bot, BotGuideStep const& step)
{
    return step.Bound && step.QuestId && StepOwnObjectiveFull(bot, step, step.QuestId) && !EvaluateBotGuideBoundDone(bot, step)
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;
}

bool BotQuestMgr::SpellClickIsSpent(State const& state, ObjectGuid const& guid)
{
    constexpr uint32 SPELL_CLICK_VAIN_TRIES = 3;
    constexpr uint32 SPELL_CLICK_REST_MS = 60000;
    return state.SpellClickVain >= SPELL_CLICK_VAIN_TRIES && state.SpellClickGuid == guid
        && getMSTimeDiff(state.SpellClickMs, getMSTime()) < SPELL_CLICK_REST_MS;
}

bool BotQuestMgr::IsBetterSpellClick(Player const* bot, State const& state, Creature const* creature, Creature const* best)
{
    constexpr uint32 SPELL_CLICK_WALK_MS = 60000;
    if (!best)
        return true;
    if (getMSTimeDiff(state.SpellClickWalkMs, getMSTime()) < SPELL_CLICK_WALK_MS)
    {
        if (best->GetGUID() == state.SpellClickWalkGuid)
            return false;
        if (creature->GetGUID() == state.SpellClickWalkGuid)
            return true;
    }
    return bot->GetDistance(creature) < bot->GetDistance(best);
}

bool BotQuestMgr::SpellClickIsClosed(Player const* bot, Creature const* creature)
{
    auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry());
    if (clicks.begin() == clicks.end() || creature->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP) || bot->IsValidAttackTarget(creature))
        return false;
    if (!creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        return true;
    for (auto const& [entry, click] : clicks)
        if (click.IsFitToRequirements(bot, creature)
            && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), click.spellId, bot, creature))
            return false;
    return true;
}

bool BotQuestMgr::InSpellClickReach(Player const* bot, State const& state, Creature const* creature)
{
    constexpr float SPELL_CLICK_BESIDE_YD = 2.0f;
    bool beside = state.SpellClickVain && state.SpellClickGuid == creature->GetGUID();
    for (auto const& [entry, click] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(click.spellId, DIFFICULTY_NONE))
            beside |= spell->RangeEntry && (spell->RangeEntry->Flags & SPELL_RANGE_MELEE);
    if (beside)
        return bot->GetExactDist(creature) <= SPELL_CLICK_BESIDE_YD;
    return bot->GetDistance(creature) <= BOT_INTERACT_RANGE;
}

bool BotQuestMgr::NoteDelayedTeleport(Player const* bot, State& state, uint32 spellId)
{
    constexpr uint32 LANDING_MARGIN_MS = 1000;
    SpellInfo const* const spell = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID());
    if (!spell)
        return false;
    for (SpellEffectInfo const& effect : spell->GetEffects())
        if (effect.IsEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN))
        {
            state.DelayedTeleportFrom = bot->GetWorldLocation();
            state.DelayedTeleportUntilMs = (getMSTime() + spell->CalcCastTime() + uint32(std::max(effect.MiscValue, 0)) + LANDING_MARGIN_MS) | 1u;
            return true;
        }
    return false;
}

void BotQuestMgr::NoteClickTeleport(Player const* bot, State& state, uint32 entry)
{
    for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
        if (NoteDelayedTeleport(bot, state, info.spellId))
            return;
}

void BotQuestMgr::NoteSpellClick(State& state, ObjectGuid const& guid, bool credited)
{
    // Another creature than the one clicked in vain starts its own count of attempts.
    if (state.SpellClickGuid != guid)
    {
        state.SpellClickGuid = guid;
        state.SpellClickVain = 0;
        state.PaidGossipAttempts = 1;
    }
    state.SpellClickMs = getMSTime();
    state.SpellClickWalkGuid.Clear();
    state.SpellClickVain = credited ? 0 : state.SpellClickVain + 1;
}

BotCreatureSpawnPoint const* BotQuestMgr::BoundOpenObjectiveSpawn(Player* bot, BotGuideStep const& step)
{
    if (!BoundOtherObjectiveOpen(bot, step))
        return nullptr;
    constexpr float OBJECTIVE_SPAWN_YD = 500.0f;
    for (QuestObjective const& objective : sObjectMgr->GetQuestTemplate(step.QuestId)->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || (objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
            || IsGuideQuestObjectiveDone(bot, step.QuestId, objective))
            continue;
        BotCreatureSpawnPoint const* nearest = nullptr;
        float best = OBJECTIVE_SPAWN_YD;
        for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
                if (float const d = std::hypot(spawn.X - bot->GetPositionX(), spawn.Y - bot->GetPositionY());
                    spawn.Map == bot->GetMapId() && d < best)
                {
                    nearest = &spawn;
                    best = d;
                }
        if (nearest)
            return nearest;
    }
    return nullptr;
}

bool BotQuestMgr::SkipUnspawnedKillObjective(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 SUMMON_WAIT_MS = 60000;
    if (!step.QuestId || step.ObjectiveIndex < 1 || bot->IsInCombat())
        return false;
    QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
    // A creature with a script of its own is one a script brings, however long the wait.
    if (CreatureTemplate const* info = own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0
            ? sObjectMgr->GetCreatureTemplate(uint32(own->ObjectID)) : nullptr; info && (info->ScriptID || !info->AIName.empty()))
        return false;
    if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || !ObjectiveIsUncreditable(bot, *own)
        || std::ranges::any_of(CreaturesOfEntries(bot, { uint32(own->ObjectID) }, BOT_CREATURE_SEARCH_RANGE),
            [](Creature const* creature) { return creature->IsAlive(); }))
        return false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        || (!WithinStepArriveRadius(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE))
        return false;
    uint32 const now = getMSTime();
    if (state.UncreditableWaitStep != state.Step)
    {
        state.UncreditableWaitStep = state.Step;
        state.UncreditableWaitMs = now;
    }
    if (getMSTimeDiff(state.UncreditableWaitMs, now) < SUMMON_WAIT_MS)
        return true;
    return MechanicSkipRowObjective(bot, state, step);
}

bool BotQuestMgr::FightBoundOpenObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!BoundOtherObjectiveOpen(bot, step))
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest)
        return false;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || (objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
            || IsGuideQuestObjectiveDone(bot, step.QuestId, objective))
            continue;
        // The target layer engages what is near the bot; from farther off the bot walks to the spawn first.
        constexpr float OBJECTIVE_ENGAGE_YD = 60.0f;
        std::vector<uint32> const& entries = GetKillCreditCreatures(uint32(objective.ObjectID));
        Creature* nearest = nullptr;
        for (Creature* creature : CreaturesOfEntries(bot, entries, BOT_CREATURE_SEARCH_RANGE))
            if (creature->IsAlive() && bot->IsValidAttackTarget(creature)
                && (!nearest || bot->GetDistance(creature) < bot->GetDistance(nearest))
                && WalkableObjective(bot, state, creature))
                nearest = creature;
        if (!nearest)
            continue;
        if (bot->GetDistance(nearest) <= OBJECTIVE_ENGAGE_YD && HandObjectivesToLayer(bot, state, entries, step.QuestId, 0))
            return true;
        // The layer yields one beyond its reach: the bot walks to it rather than waiting at a dead one's spawn.
        if (!bot->IsInCombat())
            WalkToTarget(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
        return true;
    }
    // None near: the bot goes to the nearest place one stands or comes back.
    BotCreatureSpawnPoint const* spawn = BoundOpenObjectiveSpawn(bot, step);
    if (!spawn || std::hypot(spawn->X - bot->GetPositionX(), spawn->Y - bot->GetPositionY()) <= BOT_APPROACH_RANGE)
        return false;
    BOT_QUEST_DIAG(bot, state, "the row's own objective is full; walking to the spawn of its step's other objective");
    WalkToTarget(bot, state, spawn->X, spawn->Y, spawn->Z);
    return true;
}

void BotQuestMgr::DoBoundTalk(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 BOUND_TALK_DIRECT_PAUSE_MS = 3000;
    uint32 const now = getMSTime();
    uint32 const questId = step.QuestId;

    // Rule: talk again only from an idle bot - the last talk may have started a vehicle ride, an
    // escort/follow, a scene or a fight that is still delivering the credit - and only when no
    // objective credit landed in the last BOUND_TALK_CREDIT_QUIET_MS.
    MovementGeneratorType const motion = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    char const* busy = nullptr;
    if (bot->GetVehicle())
        busy = "in a vehicle";
    else if (motion == FOLLOW_MOTION_TYPE || motion == WAYPOINT_MOTION_TYPE || motion == SPLINE_CHAIN_MOTION_TYPE
        || motion == EFFECT_MOTION_TYPE)
        busy = "following/escorted";
    else if (bot->GetSceneMgr().GetActiveSceneCount() > 0)
        busy = "in a scene";
    else if (bot->IsInCombat())
        busy = "in combat";
    else if (bot->HasUnitState(UNIT_STATE_CASTING))
        busy = "casting";
    // A talk whose credit was the interaction itself starts nothing: the next one follows after a short pause.
    else if (state.LastObjectiveCreditMs && getMSTimeDiff(state.LastObjectiveCreditMs, now) < (state.BoundTalkDirectMs
        && getMSTimeDiff(state.BoundTalkDirectMs, state.LastObjectiveCreditMs) < IN_MILLISECONDS
            ? BOUND_TALK_DIRECT_PAUSE_MS : BOUND_TALK_CREDIT_QUIET_MS))
        busy = "credited within the quiet window";

    if (!bot->GetVehicle() && FightBoundOpenObjective(bot, state, step))
        return;

    if (busy)
    {
        if (state.BoundTalkWaitStep != state.Step)
        {
            state.BoundTalkWaitStep = state.Step;
            BOT_QUEST_DIAG(bot, state, std::string("bound talk waits: ") + busy);
        }
        return;
    }
    state.BoundTalkWaitStep = UINT32_MAX;

    // The row stands for an extra action button the bot holds: the press is the interaction, not the talk.
    if (PressRowObjectiveButton(bot, state, step))
        return;

    // The talk summons the creatures the row fights: the bot recovers first.
    if (step.NpcId && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own) && SummoningTalkNpc(*own, step.GossipOptionId) == step.NpcId
            && GoalRest(bot, BOT_EVENT_TALK_HEALTH_PCT))
            return;

    // The row's own objective nothing in the world data credits (a client-side mechanic: a skill track window, a dragon
    // glyph, a trait learned in the client's UI) is credited at the row's point.
    // An objective the row's NPC spell click or gossip option credits is left to that interaction until
    // BOUND_TALK_MAX_UNCREDITED tries in a row credited nothing; then the skip takes it.
    bool clickCredits = false;
    if (step.NpcId && step.QuestId && step.ObjectiveIndex >= 1
        && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            clickCredits = own->Type == QUEST_OBJECTIVE_MONSTER && uint32(own->ObjectID) != step.NpcId
                && ((GetCreatureSpawnPoints(uint32(own->ObjectID)).empty() && SpellClickCanCreditEntry(step.NpcId, uint32(own->ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(own->ObjectID)));
    bool gossipCredits = false;
    if (step.NpcId && step.QuestId && step.ObjectiveIndex >= 1 && state.PaidGossipAttempts < BOUND_TALK_MAX_UNCREDITED)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            gossipCredits = own->Type == QUEST_OBJECTIVE_MONSTER && uint32(own->ObjectID) != step.NpcId
                && GossipSelectSpellCreditsEntry(step.NpcId, uint32(own->ObjectID))
                && bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE);
    bool const clickTriesLeft = state.BoundTalkTryStep != state.Step || state.BoundTalkTries < BOUND_TALK_MAX_UNCREDITED;
    if (((!clickCredits && !gossipCredits) || !clickTriesLeft) && MechanicSkipRowObjective(bot, state, step))
        return;

    // An interaction that leaves the quest's objective total unchanged is counted; past BOUND_TALK_MAX_UNCREDITED of
    // them in a row the step fails with the objective that refuses the credit, instead of talking every quiet window.
    auto const uncreditedTry = [&]() -> bool
    {
        int32 const total = GetQuestObjectiveTotal(bot, questId);
        if (state.BoundTalkTryStep != state.Step || total != state.BoundTalkTryTotal)
        {
            state.BoundTalkTryStep = state.Step;
            state.BoundTalkTryTotal = total;
            state.BoundTalkTries = 0;
        }
        if (++state.BoundTalkTries <= BOUND_TALK_MAX_UNCREDITED)
            return false;
        if (RewindUncreditedStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING))
            return true;
        std::string const detail = DescribeTalkRowRefusal(bot, step);
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", STOP_BOUND_TALK_CREDITS_NOTHING)
            .Str("then", "fail_step").UInt("entry", step.NpcId).UInt("tries", state.BoundTalkTries - 1).Str("detail", detail).Emit();
        state.BoundTalkTryStep = UINT32_MAX;
        FailStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING, detail);
        return true;
    };

    // A talk that credited nothing is not repeated at once; the quiet window lets it be tried again.
    if (state.ObjectiveCreditStalled && state.BoundTalkStallMs && getMSTimeDiff(state.BoundTalkStallMs, now) >= BOUND_TALK_CREDIT_QUIET_MS)
    {
        if (uncreditedTry())
            return;
        state.ObjectiveCreditStalled = false;
        state.BoundTalkStallMs = 0;
    }

    if (CreditEmoteObjective(bot, state, step))
        return;

    if (step.NpcId)
    {
        state.LastInteractNpcId = step.NpcId;

        // A TALKTO objective of the quest: the core's own talk credit.
        if (questId && CreditTalkToObjective(bot, state, questId, &step))
            return;

        // The row's own objective counts a spell learned from the NPC's trainer option.
        if (CreditTrainerObjective(bot, state, step))
            return;

        // The NPC's SmartAI gossip hello credits the row's own MONSTER objective creature: the hello at the creature
        // that stands at the row's point (any creature whose hello gives that credit) runs its whole script.
        if (CreditGossipHelloProxyObjective(bot, state, step, uncreditedTry))
            return;

        // The row's own objective is an ITEM the talk line's NPC drops and the bot can attack it: the item comes from
        // its loot, so the row kills and loots it. The interaction credit below gives the kill credit only, never the
        // item.
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId); quest && step.ObjectiveIndex >= 1)
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0
                && bot->GetQuestObjectiveData(*own) < own->Amount)
            {
                std::vector<uint32> const& sources = GetItemSourceCreatures(uint32(own->ObjectID));
                if (std::find(sources.begin(), sources.end(), step.NpcId) != sources.end())
                {
                    Creature* const npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE);
                    if (!npc || bot->IsValidAttackTarget(npc))
                    {
                        DoKill(bot, state, step);
                        return;
                    }
                }

                // The talk line's NPC hands that item out by its spell click: the click is the row's interaction.
                std::vector<uint32> const& clickSources = GetItemSpellClickCreatures(uint32(own->ObjectID));
                if (std::find(clickSources.begin(), clickSources.end(), step.NpcId) != clickSources.end()
                    && SpellClickStepCreature(bot, state, step, { step.NpcId }, "item_spell_click", /*walkToSpawn*/ false))
                {
                    state.BoundWaitStep = UINT32_MAX;
                    return;
                }
            }

        // A MONSTER objective whose creature *is* the talk line's NPC (a rescue/interaction NPC:
        // `clicknpc Injured Stormwind Infantry##50047 |q 28813/1`): the interaction credit
        // is made by this leg.
        // A MONSTER objective on a credit-only creature (no spawn anywhere: Light's Arsenal's "[DNT] Kill Credit" 240919)
        // is counted by the spellclick creature the line names (the weapon 240963): its spell click is the interaction,
        // the rule CreditNpcGossipObjective's creditsNpc applies. No direct kill credit for it: the NPC is not the
        // objective's creature.
        bool needsInteraction = false;
        bool creditOnlySpellClick = false;
        bool const npcHasSpellClick = sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin()
            != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end();
        if (Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                // A TALKTO objective on a spellclick NPC is credited by its click (Unit::HandleSpellClick).
                if (objective.Type == QUEST_OBJECTIVE_TALKTO && npcHasSpellClick && uint32(objective.ObjectID) == step.NpcId
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    creditOnlySpellClick = true;
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || bot->GetQuestObjectiveData(objective) >= objective.Amount)
                    continue;
                if (uint32(objective.ObjectID) == step.NpcId)
                    needsInteraction = true;
                else if (npcHasSpellClick && ((GetCreatureSpawnPoints(uint32(objective.ObjectID)).empty()
                        && SpellClickCanCreditEntry(step.NpcId, uint32(objective.ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(objective.ObjectID))))
                    creditOnlySpellClick = true;
            }

        // The client's own interaction first: the NPC's spellclick or its scripted gossip option.
        if ((needsInteraction || creditOnlySpellClick) && CreditNpcGossipObjective(bot, state, step, false))
            return;

        if (needsInteraction)
        {
            if (Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE))
            {
                state.BoundWaitStep = UINT32_MAX;
                if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
                {
                    WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
                    return;
                }
                constexpr uint32 CREATURE_SCRIPT_WAIT_MS = 3000;
                if ((npc->GetScriptId() || npc->GetAIName() == "SmartAI")
                    && AwaitCreatureScript(bot, state, npc, questId, CREATURE_SCRIPT_WAIT_MS))
                    return;
                if (uncreditedTry())
                    return;
                CreditKillDirectly(bot, state, npc, questId, "bound_step");
                // The quiet window starts here even if the credit lands a tick later.
                state.LastObjectiveCreditMs = now;
                state.BoundTalkDirectMs = now;
                return;
            }
        }

        // No objective names the NPC: its SmartAI gossip option starts what credits the quest (a spar).
        if (!needsInteraction && questId && CreditStepQuestSmartGossip(bot, state, step, questId))
            return;

        // The crediting gossip cannot be picked (the NPC is busy, away from home or offers no option): a stall, so the
        // quiet window retries count it and the mechanic skip takes the row after BOUND_TALK_MAX_UNCREDITED of them.
        if (gossipCredits)
            state.ObjectiveCreditStalled = true;

        // The row's NPC offers no crediting option, but a same-name creature at the row's point does: that creature is
        // the one the row means.
        if (!needsInteraction && questId && CreditSameNameGossipSelectObjective(bot, state, step))
            return;
    }
    else if (questId)
    {
        // A talk line naming no NPC: the scripted gossip option at the step point,
        // or the quest's TALKTO objective.
        if (CreditGossipSelectObjective(bot, state, step))
            return;
        if (CreditTalkToObjective(bot, state, questId))
            return;

        // A talk line whose quest has an open kill objective with spawned credit creatures, and no talk or gossip
        // credit to take: attacking those creatures credits it, so the row hunts them.
        if (Quest const* const talkQuest = sObjectMgr->GetQuestTemplate(questId))
            for (QuestObjective const& objective : talkQuest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && bot->GetQuestObjectiveData(questId, objective.ID) < objective.Amount
                    && !GetKillCreditCreatures(uint32(objective.ObjectID)).empty())
                {
                    DoKill(bot, state, step);
                    return;
                }
    }

    if (state.ObjectiveCreditStalled && !state.BoundTalkStallMs)
        state.BoundTalkStallMs = now;   // the stalled talk's time, for the quiet-window retry above
    else if (!state.ObjectiveCreditStalled)
        state.BoundTalkStallMs = 0;

    // Nothing to talk to right now: the group's other rows, else hold at the point.
    HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
}
