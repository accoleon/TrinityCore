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

// BotQuestMgr: credits a creature's own script gives a player who comes near it, the controller's direct credit that is
// left when nothing in the world gives one, and the idle turns of a bound row group.

#include "BotQuestMgr.h"
#include "BotGuideMgr.h"
#include "BotTravelMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "QuestDef.h"
#include "SmartScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace BotQuestDetail
{
    float ApproachCreditRange(uint32 entry, uint32 creditEntry)
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
        if (!info || info->AIName != "SmartAI")
            return 0.0f;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
        auto const credits = [creditEntry](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == creditEntry;
        };
        float range = 0.0f;
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_OOC_LOS)
                continue;
            bool gives = credits(holder);
            uint32 link = holder.link;
            for (uint32 hop = 0; !gives && link && hop < 8; ++hop)
            {
                auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                if (next == events.end())
                    break;
                gives = credits(*next);
                link = next->link;
            }
            if (gives)
                range = std::max(range, float(holder.event.los.maxDist));
        }
        return range;
    }
}

namespace
{
    /// Whether \a bot can cast \a spellId: it knows it, or an OVERRIDE_SPELLS aura puts it on its action bar.
    bool HasSpellOrButton(Player const* bot, uint32 spellId)
    {
        return bot->HasSpell(spellId)
            || std::ranges::any_of(bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS), [spellId](AuraEffect const* aurEff)
            {
                OverrideSpellDataEntry const* const data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
                return data && std::ranges::find(data->Spells, int32(spellId)) != data->Spells.end();
            });
    }
}

bool BotQuestMgr::IsBoundCastRowSpent(Player const* bot, BotGuideStep const& step)
{
    return step.Bound && step.Action == BotGuideAction::Cast && step.SpellId && !HasSpellOrButton(bot, step.SpellId);
}

void BotQuestMgr::NoteBoundTurn(State& state, uint32 groupFirst, uint32 groupSize)
{
    constexpr uint32 SHORT_TURN_MS = 1000;
    constexpr uint32 MIN_SHORT_TURNS = 3;
    constexpr uint32 IDLE_PAUSE_MS = 5000;

    uint32 const now = getMSTime();
    bool const sameGroup = state.BoundTurnRoute == state.Route && state.BoundTurnGroup == groupFirst;
    if (!sameGroup || getMSTimeDiff(state.BoundTurnMs, now) >= SHORT_TURN_MS)
        state.BoundShortTurns = 0;
    state.BoundTurnRoute = state.Route;
    state.BoundTurnGroup = groupFirst;
    state.BoundTurnMs = now;
    if (++state.BoundShortTurns >= std::max(groupSize, MIN_SHORT_TURNS))
    {
        state.BoundShortTurns = 0;
        state.BoundPauseUntilMs = (now + IDLE_PAUSE_MS) | 1u;
    }
}

bool BotQuestMgr::HoldIdleBoundGroup(Player* bot, State& state, BotGuideStep const& step) const
{
    if (!state.BoundPauseUntilMs)
        return false;
    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    if (!step.Bound || state.BoundTurnRoute != state.Route || state.BoundTurnGroup != first || bot->IsInCombat()
        || int32(state.BoundPauseUntilMs - getMSTime()) <= 0)
    {
        state.BoundPauseUntilMs = 0;
        return false;
    }
    if (state.BoundPauseLogged != first)
    {
        state.BoundPauseLogged = first;
        GuideEv("step", "bound", bot, state).Str("kind", "idle_rotation").Str("guide", state.Route->Key)
            .Str("action", ActionName(step.Action)).UInt("quest", step.QuestId).UInt("group_first", first).UInt("group_end", end - 1).Emit();
    }
    return true;
}

void BotQuestMgr::ApproachPoint(Player* bot, State& state, BotGuideStep const& step, float x, float y, float z)
{
    constexpr uint32 FLIGHT_RETRY_MS = 5000;
    char const* const blocked = "no walk path to the creature";

    uint32 const now = getMSTime();
    bool const flies = !step.ForceWalk && !RowNoTravel(bot, state, step) && BotTravelMgr::CanFlyByTravel(bot) && !bot->IsInCombat();
    bool const inLeg = BotTravelMgr::OnFlightLeg(bot);
    if (flies && (inLeg || !state.ApproachFlightMs || getMSTimeDiff(state.ApproachFlightMs, now) >= FLIGHT_RETRY_MS))
    {
        bool walkable = false;
        if (!inLeg && !BotTravelMgr::InAir(bot))
        {
            PathGenerator path(bot);
            path.CalculatePath(x, y, z, false);
            walkable = path.GetPathType() == PATHFIND_NORMAL;
        }
        if (!walkable)
        {
            state.ApproachFlyMs = now ? now : 1;
            if (bot->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (!bot->IsMounted())
            {
                std::string summary;
                sBotTravelMgr->TryStartMount(bot, bot->GetExactDist2d(x, y), summary, nullptr, /*walkBlocked*/ true);
                if (bot->HasUnitState(UNIT_STATE_CASTING))
                    return;
            }
            if (bot->IsMounted() && sBotTravelMgr->TryFlyTo(bot, x, y, z, blocked))
            {
                BeginTravelPhase(state, now);
                state.HasMoveTarget = true;
                state.MoveX = x;
                state.MoveY = y;
                state.MoveZ = z;
                return;
            }
            state.ApproachFlightMs = now ? now : 1;
        }
    }
    RideToTarget(bot, state, x, y, z);
}

void BotQuestMgr::GoToUseTarget(Player* bot, State& state, Creature const* target)
{
    constexpr float LEVEL_ABOVE_YD = 10.0f;
    float const x = target->GetPositionX(), y = target->GetPositionY();
    float const z = GroundAirPoint(bot, state, x, y, target->GetPositionZ(), "use");
    if (z - bot->GetPositionZ() > LEVEL_ABOVE_YD && state.Route && state.Step < state.Route->Steps.size())
        ApproachPoint(bot, state, state.Route->Steps[state.Step], x, y, z);
    else
        WalkToTarget(bot, state, x, y, z);
}

bool BotQuestMgr::AwaitCreatureScript(Player* bot, State& state, Creature const* creature, uint32 questId, uint32 waitMs)
{
    // A creature whose script took its gossip away is busy with another player (a bout): its talk comes back afterwards.
    constexpr uint32 BUSY_CREATURE_WAIT_MS = 120000;
    uint32 const now = getMSTime();
    bool const busy = (creature->GetCreatureTemplate()->npcflag & UNIT_NPC_FLAG_GOSSIP) && !creature->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    if (busy)
        waitMs = std::max(waitMs, BUSY_CREATURE_WAIT_MS);
    int32 const total = GetQuestObjectiveTotal(bot, questId);
    if (state.ApproachCreditGuid != creature->GetGUID() || state.ApproachCreditTotal != total)
    {
        state.ApproachCreditGuid = creature->GetGUID();
        state.ApproachCreditTotal = total;
        state.ApproachCreditSinceMs = now;
    }
    bool const waiting = getMSTimeDiff(state.ApproachCreditSinceMs, now) < waitMs;
    // The bout ends some time: past the wait the step's own budget runs out.
    if (busy && waiting)
        RefreshStepBudget(state, now);
    return waiting;
}

void BotQuestMgr::ReportDirectCredit(Player* bot, State& state, Creature const* creature, uint32 questId, char const* call, int32 before)
{
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    if (after == before)
        return;
    GuideEv("quest", "direct_credit", bot, state).UInt("quest", questId).Str("call", call).UInt("creature", creature->GetEntry())
        .Str("guid", creature->GetGUID().ToString()).Real("yd", bot->GetDistance(creature)).Int("from", before).Int("to", after).Emit();
}

void BotQuestMgr::CreditKillDirectly(Player* bot, State& state, Creature const* creature, uint32 questId, char const* kind)
{
    // No player-visible interaction with the creature gives its credit: the controller makes the core's own call.
    int32 const before = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
    bot->KilledMonsterCredit(creature->GetEntry(), creature->GetGUID());
    int32 const after = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
    InteractEv("talk", bot, state, creature->GetEntry(), creature->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
        .Str("kind", kind).Int("total_from", before).Int("total_to", after).Emit();
    if (questId)
        ReportDirectCredit(bot, state, creature, questId, "killed_monster", before);
}

bool BotQuestMgr::HuntApproachCredits(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::vector<uint32> const& candidates)
{
    constexpr float SPAWN_SEARCH_YD = 1000.0f;
    constexpr float SEEN_YD = 60.0f;                // the creature of a spawn this near is there or it is gone
    constexpr float RANGE_MARGIN_YD = 1.0f;
    constexpr uint32 SCRIPT_WAIT_MS = 3000;         // standing in the script's range
    constexpr uint32 CLOSE_IN_MS = 9000;            // the rest of the way to the creature, when the range alone gave nothing
    constexpr uint32 SPAWN_TRAVEL_MS = 120000;
    constexpr uint32 REVISIT_MS = 45000;
    constexpr uint32 SILENT_BEFORE_DIRECT = 3;      // creatures in a row whose script gave nothing to a bot beside them

    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || bot->IsInCombat() || bot->GetVehicle())
        return false;

    struct Spot
    {
        BotCreatureSpawnPoint const* Point = nullptr;
        uint32 Entry = 0;
        float Range = 0.0f;
    };
    std::vector<Spot> spots;
    FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
    for (uint32 const entry : candidates)
    {
        float range = 0.0f;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && !bot->IsQuestObjectiveComplete(questId, objective.ID))
                range = std::max(range, ApproachCreditRange(entry, uint32(objective.ObjectID)));
        if (range <= 0.0f)
            continue;
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
        FactionTemplateEntry const* const theirs = info ? sFactionTemplateStore.LookupEntry(info->faction) : nullptr;
        if (!mine || !theirs || theirs->IsHostileTo(mine))
            continue;
        for (BotCreatureSpawnPoint const& point : GetCreatureSpawnPoints(entry))
            if (point.Map == bot->GetMapId() && point.SpawnId && bot->GetExactDist(point.X, point.Y, point.Z) <= SPAWN_SEARCH_YD)
                spots.push_back({ &point, entry, range });
    }
    if (spots.size() < 2)
        return false;       // the row's one creature is walked up to as any friendly target is

    uint32 const now = getMSTime();
    int32 const total = GetQuestObjectiveTotal(bot, questId);
    if (state.ApproachQuest != questId)
    {
        state.ApproachQuest = questId;
        state.ApproachTotal = total;
        state.ApproachVisited.clear();
        state.ApproachSpawn = 0;
        state.ApproachSilent = 0;
    }
    std::erase_if(state.ApproachVisited, [now](std::pair<uint64, uint32> const& visit) { return getMSTimeDiff(visit.second, now) >= REVISIT_MS; });
    auto const visited = [&state](Spot const& spot)
    {
        return std::ranges::any_of(state.ApproachVisited, [&spot](std::pair<uint64, uint32> const& visit) { return visit.first == spot.Point->SpawnId; });
    };
    auto const distance = [bot](Spot const& spot) { return bot->GetExactDist(spot.Point->X, spot.Point->Y, spot.Point->Z); };

    if (total > state.ApproachTotal)
    {
        // A creature credits a player once: the one that did is the nearest within its script's range.
        auto const nearest = std::ranges::min_element(spots, {}, distance);
        if (distance(*nearest) <= nearest->Range + SEEN_YD / 4 && !visited(*nearest))
            state.ApproachVisited.emplace_back(nearest->Point->SpawnId, now);
        state.ApproachSilent = 0;
    }
    state.ApproachTotal = total;

    auto const leave = [&](Spot const& spot, char const* why)
    {
        InteractEv("approach", bot, state, spot.Entry, ObjectGuid::Empty, questId, why).UInt("spawn", spot.Point->SpawnId)
            .Real("yd", distance(spot)).Emit();
        state.ApproachVisited.emplace_back(spot.Point->SpawnId, now);
        state.ApproachSpawn = 0;
    };

    Spot const* target = nullptr;
    for (Spot const& spot : spots)
        if (spot.Point->SpawnId == state.ApproachSpawn && !visited(spot))
            target = &spot;
    if (!target)
    {
        for (Spot const& spot : spots)
            if (!visited(spot) && (!target || distance(spot) < distance(*target)))
                target = &spot;
        if (!target)
        {
            state.ApproachSpawn = 0;
            HoldForLanding(bot, state);
            return true;    // every spawn was visited: the first ones come back
        }
        state.ApproachSpawn = target->Point->SpawnId;
        state.ApproachSpawnMs = now;
        state.ApproachReachedMs = 0;
        InteractEv("approach", bot, state, target->Entry, ObjectGuid::Empty, questId, "next_spawn").UInt("spawn", target->Point->SpawnId)
            .Real("yd", distance(*target)).UInt("visited", uint32(state.ApproachVisited.size())).Emit();
    }

    float const yd = distance(*target);
    Creature* live = nullptr;
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, target->Entry, SEEN_YD + target->Range);
    for (Creature* creature : creatures)
        if (creature->GetSpawnId() == target->Point->SpawnId && creature->IsAlive() && bot->InSamePhase(creature))
            live = creature;
    if (!live && yd <= SEEN_YD)
    {
        leave(*target, "not_there");
        return true;
    }
    if (live && bot->IsValidAttackTarget(live))
        return false;       // it can be fought: the hunt's other layers decide

    float const reachYd = live ? bot->GetExactDist(live) : yd;
    bool const inReach = live && bot->GetDistance(live) <= BOT_INTERACT_RANGE;
    if (live && !state.ApproachReachedMs && (inReach || (reachYd <= target->Range - RANGE_MARGIN_YD && bot->movespline->Finalized())))
        state.ApproachReachedMs = now ? now : 1;
    if (state.ApproachReachedMs)
    {
        uint32 const heldMs = getMSTimeDiff(state.ApproachReachedMs, now);
        if (heldMs < SCRIPT_WAIT_MS)
            return true;    // the script's turn
        if (inReach && ++state.ApproachSilent >= SILENT_BEFORE_DIRECT)
        {
            CreditKillDirectly(bot, state, live, questId, "interacting");
            leave(*target, "script_silent_direct");
            state.ApproachTotal = GetQuestObjectiveTotal(bot, questId);
            return true;
        }
        if (inReach || heldMs >= SCRIPT_WAIT_MS + CLOSE_IN_MS)
        {
            leave(*target, "script_silent");
            return true;
        }
    }
    else if (getMSTimeDiff(state.ApproachSpawnMs, now) >= SPAWN_TRAVEL_MS)
    {
        leave(*target, "not_reached");
        return true;
    }

    if (live)
        ApproachPoint(bot, state, step, live->GetPositionX(), live->GetPositionY(), live->GetPositionZ());
    else
        ApproachPoint(bot, state, step, target->Point->X, target->Point->Y, target->Point->Z);
    return true;
}
