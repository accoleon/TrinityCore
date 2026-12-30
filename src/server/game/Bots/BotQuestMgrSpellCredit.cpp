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
// BotQuestMgr: objectives credited by spell clicks, override bars, carried auras, trainers, emotes and area triggers.

#include "BotQuestMgr.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "BotAggroMap.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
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
#include "Trainer.h"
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

namespace
{
    // An extra action button cast (CastOverrideSpellForObjective): the step waits this long after it for a
    // delayed trigger or a scene to start, and does not repeat the same cast for the same objective within the retry.
    constexpr uint32 BOT_OVERRIDE_CAST_SETTLE_MS = 8000;
    constexpr uint32 BOT_OVERRIDE_CAST_RETRY_MS = 15000;

    /// The text emote (`EmotesText` id) whose `SMART_EVENT_RECEIVE_EMOTE` row on
    /// \a creature's SmartAI ends in `SMART_ACTION_CALL_KILLEDMONSTER` for one of
    /// \a entries - directly, or through the event's `link` chain - or 0. This is
    /// how a spawn-less MONSTER objective that a player delivers with `/kneel`
    /// (quest 58877 "Death's Power Grows": kneel before The Lich King, credit
    /// 162798) is written in the data, and the only path a socket-less bot has
    /// to it: a bot sends no CMSG_SEND_TEXT_EMOTE on its own.
    uint32 FindEmoteCreditFor(Creature* creature, std::vector<uint32> const& entries)
    {
        if (!creature || creature->GetAIName() != "SmartAI")
            return 0;

        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);
        auto credits = [&](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER
                && std::find(entries.begin(), entries.end(), holder.action.killedMonster.creature) != entries.end();
        };

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_RECEIVE_EMOTE || !holder.event.emote.emote)
                continue;

            if (credits(holder))
                return holder.event.emote.emote;

            // Follow the link chain (bounded: a malformed loop must not hang the tick).
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto next = std::find_if(events.begin(), events.end(),
                    [link](SmartScriptHolder const& e) { return e.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return holder.event.emote.emote;
                link = next->link;
            }
        }

        return 0;
    }

    /// The auras \a conditions ask of their first target (the player), at least one in every alternative group; empty when an
    /// alternative asks for none.
    std::vector<uint32> AurasConditionsAsk(ConditionContainer const* conditions)
    {
        std::vector<uint32> auras;
        if (!conditions)
            return auras;
        std::map<uint32, bool> groups;
        for (Condition const& condition : *conditions)
        {
            bool& asks = groups[condition.ElseGroup];
            if (condition.ConditionType != CONDITION_AURA || condition.NegativeCondition || condition.ConditionTarget)
                continue;
            asks = true;
            auras.push_back(condition.ConditionValue1);
        }
        if (std::ranges::any_of(groups, [](auto const& group) { return !group.second; }))
            auras.clear();
        SortUnique(auras);
        return auras;
    }

    /// The auras a player has to carry to be credited \a objective, read from the world data: a MONSTER objective whose
    /// creature credits the player from its own SmartAI, by the conditions of every such event (without one, by the caster
    /// aura and the conditions of every spell that gives the credit); an AREATRIGGER objective by its trigger's
    /// conditions. Empty when a credit asks for none.
    std::vector<uint32> CarryAurasOfObjective(QuestObjective const& objective)
    {
        if (objective.ObjectID <= 0)
            return {};
        uint32 const entry = uint32(objective.ObjectID);
        if (objective.Type == QUEST_OBJECTIVE_AREATRIGGER)
            return AurasConditionsAsk(sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_AREATRIGGER_CLIENT_TRIGGERED, entry));
        if (objective.Type != QUEST_OBJECTIVE_MONSTER)
            return {};

        std::vector<uint32> auras;
        bool scripted = false;
        CreatureTemplate const* const creature = sObjectMgr->GetCreatureTemplate(entry);
        if (creature && creature->AIName == "SmartAI")
        {
            SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
            auto const credits = [entry](SmartScriptHolder const& row)
            {
                switch (row.action.type)
                {
                    case SMART_ACTION_CALL_KILLEDMONSTER:
                        return row.action.killedMonster.creature == entry;
                    case SMART_ACTION_CAST:
                    case SMART_ACTION_SELF_CAST:
                    case SMART_ACTION_INVOKER_CAST:
                        return SpellCreditsEntry(row.action.cast.spell, entry);
                    default:
                        return false;
                }
            };
            for (SmartScriptHolder const& start : events)
            {
                if (start.event.type == SMART_EVENT_LINK)
                    continue;
                SmartScriptHolder const* row = &start;
                for (uint32 hop = 0; row && !credits(*row) && hop < 8; ++hop)
                {
                    auto const next = std::ranges::find_if(events, [link = row->link](SmartScriptHolder const& e) { return link && e.event_id == link; });
                    row = next == events.end() ? nullptr : &*next;
                }
                if (!row || !credits(*row))
                    continue;
                scripted = true;
                std::vector<uint32> const asked = AurasConditionsAsk(sConditionMgr->GetConditionsForSmartEvent(entry, start.event_id,
                    SMART_SCRIPT_TYPE_CREATURE));
                if (asked.empty())
                    return {};
                auras.insert(auras.end(), asked.begin(), asked.end());
            }
        }
        if (!scripted)
            if (auto const itr = GetSpellCreditIndex().find(entry); itr != GetSpellCreditIndex().end())
                for (uint32 spellId : itr->second)
                {
                    std::vector<uint32> asked = AurasConditionsAsk(sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellId));
                    if (SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE); spellInfo && spellInfo->CasterAuraSpell)
                        asked.push_back(spellInfo->CasterAuraSpell);
                    if (asked.empty())
                        return {};
                    auras.insert(auras.end(), asked.begin(), asked.end());
                }
        SortUnique(auras);
        return auras;
    }

    /// \a spellId puts \a aura on a unit: its own aura effect, or that of a spell its trigger effects cast, two levels deep.
    bool SpellGivesAura(uint32 spellId, uint32 aura, uint32 depth = 0)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if ((spellId == aura && effect.IsAura())
                || (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                    && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST)
                        || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2))
                    && SpellGivesAura(effect.TriggerSpell, aura, depth + 1)))
                return true;
        return false;
    }

    bool ItemUseGivesAura(uint32 itemId, uint32 aura)
    {
        ItemTemplate const* const item = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        return item && std::ranges::any_of(item->Effects, [aura](ItemEffectEntry const* effect)
            { return effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && SpellGivesAura(uint32(effect->SpellID), aura); });
    }

    /// The creatures a row has the bot click (the one it names, or those whose click credits its own objective) whose click
    /// spell gives \a aura.
    std::vector<uint32> CarryAuraClickCreatures(BotGuideStep const& step, uint32 aura)
    {
        std::vector<uint32> creatures;
        if (step.NpcId)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId))
                if (SpellGivesAura(info.spellId, aura))
                    creatures.push_back(step.NpcId);
        Quest const* const quest = step.QuestId && step.ObjectiveIndex >= 1 ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
        if (QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0)
            if (auto const itr = GetSpellClickCreditIndex().find(uint32(own->ObjectID)); itr != GetSpellClickCreditIndex().end())
                for (auto const& [creature, spellId] : itr->second)
                    if (SpellGivesAura(spellId, aura))
                        creatures.push_back(creature);
        SortUnique(creatures);
        return creatures;
    }
}

void BotQuestMgr::WalkToSpellClick(Player* bot, State& state, Creature const* creature)
{
    // From another floor or far off the route's own walk gets there; beside it the arrival is exact. A floor that a
    // portal or a lift leads to is reached by the router's trip.
    constexpr float SAME_FLOOR_YD = 6.0f;
    constexpr uint32 FLOOR_ROUTE_RETRY_MS = 10000;
    if (state.SpellClickWalkGuid != creature->GetGUID())
    {
        state.SpellClickWalkGuid = creature->GetGUID();
        state.SpellClickWalkMs = getMSTime();
    }
    float const x = creature->GetPositionX(), y = creature->GetPositionY(), z = creature->GetPositionZ();
    if (uint32 const now = getMSTime(); std::fabs(z - bot->GetPositionZ()) > SAME_FLOOR_YD && !state.Trip.Mode && !bot->IsInCombat()
        && (!state.SpellClickRouteMs || getMSTimeDiff(state.SpellClickRouteMs, now) >= FLOOR_ROUTE_RETRY_MS))
    {
        state.SpellClickRouteMs = now;
        WorldLocation const dest(bot->GetMapId(), x, y, z);
        BotRouterResult const route = PlanRoute(bot, state, dest);
        if (route.Found && std::ranges::any_of(route.Hops, [](BotRouterHop const& hop) { return hop.Kind != "walk"; }))
        {
            TravelHost host(*this, bot, state);
            sBotTravelMgr->StartTrip(bot, state.Trip, host, "same", dest, 0, std::string(), false, route, /*forRoute*/ false);
            return;
        }
    }
    if (std::fabs(z - bot->GetPositionZ()) > SAME_FLOOR_YD || bot->GetExactDist2d(x, y) > BOT_APPROACH_RANGE)
        WalkToTarget(bot, state, x, y, z);
    else
        MoveToArriving(bot, state, x, y, z, 0.5f, /*allowFly*/ false);
}

bool BotQuestMgr::CreditSpellClickObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The cap counts clicks since the last credit: a row that needs several credits gets the full count for each. The
    // credit of a click with a cast lands on a later tick, so it is read here and not after the click.
    if (int32 const total = GetQuestObjectiveTotal(bot, step.QuestId); state.StepGossipTotal >= 0 && total > state.StepGossipTotal)
    {
        state.PaidGossipAttempts = 0;
        state.StepGossipTotal = total;
        state.SpellClickVain = 0;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;
    uint16 const slot = bot->FindQuestSlot(step.QuestId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;

    // The open MONSTER objectives, the step's own (objective_index is 1-based in the guide) first; a TALKTO objective only when
    // it is the step's own: its click can carry the bot away from the rest of the quest.
    std::vector<QuestObjective const*> open;
    // The guide's index is the objective's position in GetObjectives() (loaded in Order), not its StorageIndex.
    QuestObjective const* stepObjective = step.ObjectiveIndex > 0 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size()
        ? &quest->GetObjectives()[step.ObjectiveIndex - 1] : nullptr;
    for (QuestObjective const& objective : quest->Objectives)
        if ((objective.Type == QUEST_OBJECTIVE_MONSTER || (objective.Type == QUEST_OBJECTIVE_TALKTO && &objective == stepObjective))
            && objective.ObjectID > 0 && !bot->IsQuestObjectiveComplete(slot, quest, objective))
        {
            if (&objective == stepObjective)
                open.insert(open.begin(), &objective);
            else
                open.push_back(&objective);
        }
    if (open.empty())
        return false;

    // The creature the bot sees (CanSeeOrDetect drops another player's private summon: clicking it would despawn
    // that player's vision) with a spell click row that fits the bot and whose click credits one of the open
    // objectives' creatures: by the spell's kill-credit effect, or as GetSpellClickCreditIndex names that creature and
    // spell (its own SmartAI gives the credit). A click that credits nothing (a quest vehicle's ride) is not this
    // path's, even on the objective's entry.
    auto const& spellCredits = GetSpellCreditIndex();
    auto const& clickCredits = GetSpellClickCreditIndex();
    std::list<Creature*> nearby;
    bot->GetCreatureListWithOptionsInGrid(nearby, BOT_NPC_SEARCH_RANGE, FindCreatureOptions());
    Creature* best = nullptr;
    for (Creature* c : nearby)
    {
        if (!c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(c) || bot->IsValidAttackTarget(c)
            || SpellClickIsSpent(state, c->GetGUID()))
            continue;
        bool credits = false;
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
        {
            if (credits || !info.IsFitToRequirements(bot, c)
                || !sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                continue;
            for (QuestObjective const* objective : open)
            {
                // Any spell click handled on the creature a TALKTO objective names credits it (Unit::HandleSpellClick).
                if (objective->Type == QUEST_OBJECTIVE_TALKTO)
                {
                    credits |= uint32(objective->ObjectID) == c->GetEntry();
                    continue;
                }
                if (auto const itr = spellCredits.find(uint32(objective->ObjectID)); itr != spellCredits.end()
                    && std::find(itr->second.begin(), itr->second.end(), info.spellId) != itr->second.end())
                    credits = true;
                // The objective's own creature, offered the click only for this quest (its spell click conditions
                // name the quest) and seating no one, is credited by its click spell's script.
                else if (uint32(objective->ObjectID) == c->GetEntry() && !c->GetVehicleKit()
                    && sConditionMgr->SpellClickEventConditionsNameQuest(c->GetEntry(), info.spellId, step.QuestId))
                    credits = true;
                else if (auto const click = clickCredits.find(uint32(objective->ObjectID)); click != clickCredits.end()
                    && std::ranges::find(click->second, std::pair<uint32, uint32>(c->GetEntry(), info.spellId)) != click->second.end())
                    credits = true;
            }
        }
        if (credits && IsBetterSpellClick(bot, state, c, best))
            best = c;
    }
    if (!best)
        return false;

    if (!InSpellClickReach(bot, state, best))
    {
        BOT_QUEST_DIAG(bot, state, "walking to spellclick '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
            + ") that credits quest " + std::to_string(step.QuestId));
        WalkToSpellClick(bot, state, best);
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
        return true;
    if (bot->isMoving())
        bot->StopMoving();

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
    state.StepGossipTotal = before;
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    best->HandleSpellClick(bot);
    NoteClickTeleport(bot, state, best->GetEntry());
    state.LastInteractNpcId = best->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    NoteSpellClick(state, best->GetGUID(), after != before);
    bool const casting = after == before && bot->IsNonMeleeSpellCast(false);
    if (casting)
    {
        state.SpellClickCastQuest = step.QuestId;
        state.SpellClickCastEntry = best->GetEntry();
        state.SpellClickCastGuid = best->GetGUID();
        state.SpellClickCastMs = now;
    }
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), step.QuestId,
        after != before ? "credited" : (casting ? "casting" : "credits_nothing"))
        .Str("kind", "spell_click").Int("total_from", before).Int("total_to", after).Emit();
    return true;    // the credit may land on a later tick; retried up to the attempt cap
}

bool BotQuestMgr::SpellClickStepCreature(Player* bot, State& state, BotGuideStep const& step, std::vector<uint32> const& entries,
    char const* kind, bool walkToSpawn)
{
    if (!bot || entries.empty() || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // This step's click spell is still casting: a move would interrupt it.
    if (state.PaidGossipAttempts && bot->IsNonMeleeSpellCast(false))
        return true;

    auto const clickSpell = [&](Creature* c) -> uint32
    {
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.IsFitToRequirements(bot, c) && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                return info.spellId;
        return 0;
    };

    Creature* best = nullptr;
    uint32 bestSpell = 0;
    for (uint32 entry : entries)
    {
        std::list<Creature*> nearby;
        FindCreatureOptions options;
        options.CreatureId = entry;
        options.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, BOT_NPC_SEARCH_RANGE, options);
        for (Creature* c : nearby)
        {
            if (!c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(c) || bot->IsValidAttackTarget(c)
                || SpellClickIsSpent(state, c->GetGUID()))
                continue;
            if (!IsBetterSpellClick(bot, state, c, best))
                continue;
            if (uint32 const spell = clickSpell(c))
            {
                best = c;
                bestSpell = spell;
            }
        }
    }

    if (!best)
    {
        if (!walkToSpawn)
            return false;
        uint32 spawnEntry = 0;
        float sx = 0.0f, sy = 0.0f, sz = 0.0f, bestDist = 0.0f;
        for (uint32 entry : entries)
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!FindCreatureSpawn(bot, entry, x, y, z))
                continue;
            float const d = bot->GetDistance(x, y, z);
            if (!spawnEntry || d < bestDist)
            {
                spawnEntry = entry; sx = x; sy = y; sz = z; bestDist = d;
            }
        }
        if (!spawnEntry || bestDist <= BOT_ARRIVE_RANGE)
            return false;
        BOT_QUEST_DIAG(bot, state, "walking to the spawn of spellclick creature " + std::to_string(spawnEntry) + " (" + kind
            + ") for quest " + std::to_string(step.QuestId), std::to_string(uint32(bestDist)) + " yd away");
        WalkToTarget(bot, state, sx, sy, sz);
        return true;
    }

    if (!InSpellClickReach(bot, state, best))
    {
        BOT_QUEST_DIAG(bot, state, "walking to spellclick '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
            + ", " + kind + ") for quest " + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(best))) + " yd away");
        WalkToSpellClick(bot, state, best);
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
        return true;
    if (HoldForLanding(bot, state))
        return true;
    if (bot->isMoving())
    {
        bot->StopMoving();
        return true;    // the click's cast goes out from a standstill on the next tick
    }
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
    best->HandleSpellClick(bot);
    NoteClickTeleport(bot, state, best->GetEntry());
    state.LastInteractNpcId = best->GetEntry();
    NoteSpellClick(state, best->GetGUID(), bot->IsNonMeleeSpellCast(false) || GetQuestObjectiveTotal(bot, step.QuestId) != before);
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), step.QuestId,
        bot->IsNonMeleeSpellCast(false) ? "casting" : (GetQuestObjectiveTotal(bot, step.QuestId) != before ? "credited" : "credits_nothing"))
        .Str("kind", kind).UInt("spell", bestSpell).UInt("click", state.PaidGossipAttempts).Emit();
    return true;
}

namespace
{
    /// Whether \a spellInfo credits creature \a creditEntry (KILL_CREDIT / KILL_CREDIT2 on that entry), directly
    /// or through the spells it forces or triggers on its caster (FORCE_CAST, FORCE_CAST_2, FORCE_CAST_WITH_VALUE,
    /// TRIGGER_SPELL, TRIGGER_SPELL_WITH_VALUE), up to three links deep, or by the SmartAI of an event it sends.
    bool SpellChainCreditsCreature(SpellInfo const* spellInfo, uint32 creditEntry, Difficulty difficulty, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3)
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_KILL_CREDIT:
                case SPELL_EFFECT_KILL_CREDIT2:
                    if (effect.MiscValue > 0 && uint32(effect.MiscValue) == creditEntry)
                        return true;
                    break;
                case SPELL_EFFECT_SEND_EVENT:
                    if (effect.MiscValue > 0)
                        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(effect.MiscValue, SMART_SCRIPT_TYPE_EVENT))
                            if (holder.GetActionType() == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == creditEntry)
                                return true;
                    break;
                case SPELL_EFFECT_FORCE_CAST:
                case SPELL_EFFECT_FORCE_CAST_2:
                case SPELL_EFFECT_FORCE_CAST_WITH_VALUE:
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE:
                case SPELL_EFFECT_TRIGGER_MISSILE:
                    if (effect.TriggerSpell && effect.TriggerSpell != spellInfo->Id
                        && SpellChainCreditsCreature(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty), creditEntry, difficulty, depth + 1))
                        return true;
                    break;
                default:
                    break;
            }
        }
        return false;
    }

    /// The creature a SUMMON effect of \a spellInfo summons, 0 without one.
    uint32 SpellSummonedEntry(SpellInfo const* spellInfo)
    {
        if (spellInfo)
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                if (effect.Effect == SPELL_EFFECT_SUMMON && effect.MiscValue > 0)
                    return uint32(effect.MiscValue);
        return 0;
    }

    /// Whether \a spellInfo seats its caster on a vehicle it summons: a SUMMON effect whose creature has a VehicleId or
    /// whose SummonProperties is a vehicle's, directly or through the spells it triggers (an aura's trigger spell such
    /// as a linked summon, FORCE_CAST, TRIGGER_SPELL), up to three links deep.
    bool SpellChainSummonsVehicle(SpellInfo const* spellInfo, Difficulty difficulty, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3)
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_SUMMON)
            {
                if (SummonPropertiesEntry const* props = sSummonPropertiesStore.LookupEntry(effect.MiscValueB);
                    props && props->Control == SUMMON_CATEGORY_VEHICLE)
                    return true;
                if (CreatureTemplate const* summoned = effect.MiscValue > 0 ? sObjectMgr->GetCreatureTemplate(uint32(effect.MiscValue)) : nullptr;
                    summoned && summoned->VehicleId)
                    return true;
            }
            if (effect.TriggerSpell && effect.TriggerSpell != spellInfo->Id
                && SpellChainSummonsVehicle(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty), difficulty, depth + 1))
                return true;
        }
        // The spells spell_linked_spell casts with it (Suiting Up 1243463 -> the linked summon 1243465).
        if (std::vector<int32> const* const linked = sSpellMgr->GetSpellLinked(SPELL_LINK_CAST, spellInfo->Id))
            for (int32 next : *linked)
                if (next > 0 && uint32(next) != spellInfo->Id
                    && SpellChainSummonsVehicle(sSpellMgr->GetSpellInfo(uint32(next), difficulty), difficulty, depth + 1))
                    return true;
        return false;
    }
}

bool BotQuestMgr::ReboardQuestVehicle(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    constexpr uint32 BOT_REBOARD_CLICK_MAX = 5;
    constexpr uint32 BOT_REBOARD_RETRY_MS = 3000;
    constexpr float REBOARD_WALK_YD = 15.0f;
    if (!questId || !state.Route || state.Step >= state.Route->Steps.size() || bot->GetVehicle()
        || bot->HasAuraType(SPELL_AURA_CONTROL_VEHICLE) || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    if (state.ReboardStep != state.Step)
    {
        state.ReboardStep = state.Step;
        state.ReboardClicks = 0;
        state.ReboardClickMs = 0;
    }
    if (state.ReboardClicks >= BOT_REBOARD_CLICK_MAX)
    {
        state.ReboardClickMs = 0;   // given up: the step's travel is planned again
        return false;
    }

    // The nearest earlier row of the quest whose NPC's spell click seats the bot on a vehicle.
    BotGuideStep const* boardRow = nullptr;
    uint32 boardIndex = 0;
    for (uint32 i = state.Step; i-- > 0 && !boardRow;)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.QuestId != questId || !row.NpcId)
            continue;
        CreatureTemplate const* npcTemplate = sObjectMgr->GetCreatureTemplate(row.NpcId);
        if (!npcTemplate)
            continue;
        auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(row.NpcId);
        if (clicks.begin() == clicks.end())
            continue;
        bool seats = npcTemplate->VehicleId != 0;
        for (auto const& [entry, info] : clicks)
            if (!seats)
                seats = SpellChainSummonsVehicle(sSpellMgr->GetSpellInfo(info.spellId, bot->GetMap()->GetDifficultyID()),
                    bot->GetMap()->GetDifficultyID());
        if (seats)
        {
            boardRow = &row;
            boardIndex = i;
        }
    }
    if (!boardRow)
        return false;

    // The nearest one the bot sees that offers this bot the click now.
    std::list<Creature*> sources;
    bot->GetCreatureListWithEntryInGrid(sources, boardRow->NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* source = nullptr;
    for (Creature* c : sources)
    {
        if (!c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(c) || bot->IsValidAttackTarget(c))
            continue;
        bool offered = false;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.IsFitToRequirements(bot, c) && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                offered = true;
        if (offered && (!source || bot->GetDistance(c) < bot->GetDistance(source)))
            source = c;
    }

    if (!state.ReboardClicks && !state.ReboardClickMs)
    {
        state.ReboardClickMs = 1;   // the event below once per step
        GuideEv("step", "reboard", bot, state).UInt("quest", questId).UInt("kill_order", step.Order).UInt("board_step", boardIndex).UInt("board_order", boardRow->Order)
            .UInt("npc", boardRow->NpcId).Bool("source_in_reach", source != nullptr)
            .Real("distance", source ? bot->GetDistance(source) : -1.0f).UInt("skipped", uint32(state.UnreachableSkipped.size())).Emit();
    }

    if (!source)
    {
        // None in the search: the board row's own point is where its NPCs stand.
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!boardRow->HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, *boardRow, x, y, z) || bot->GetExactDist2d(x, y) <= BOT_INTERACT_RANGE)
            return false;
        BOT_QUEST_DIAG(bot, state, "the step's objectives are fought from the vehicle of row " + std::to_string(boardRow->Order)
            + "; walking back to where its '" + boardRow->NpcName + "' (entry " + std::to_string(boardRow->NpcId) + ") stands");
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    if (bot->GetDistance(source) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "the step's objectives are fought from the vehicle of row " + std::to_string(boardRow->Order)
            + "; walking back to '" + source->GetName() + "' (entry " + std::to_string(source->GetEntry()) + ") to board it again",
            std::to_string(uint32(bot->GetDistance(source))) + " yd away");
        // From a ledge or a canyon floor under the NPC no walk leads up to it: that way is flown.
        if (bot->GetDistance(source) > REBOARD_WALK_YD || BotTravelMgr::OnFlightLeg(bot))
            ApproachPoint(bot, state, step, source->GetPositionX(), source->GetPositionY(), source->GetPositionZ());
        else
            MoveToArriving(bot, state, source->GetPositionX(), source->GetPositionY(), source->GetPositionZ(), 0.5f, /*allowFly*/ false);
        return true;
    }

    uint32 const now = getMSTime();
    if (state.ReboardClicks && getMSTimeDiff(state.ReboardClickMs, now) < BOT_REBOARD_RETRY_MS)
        return true;    // the seat a click summons joins on a later tick
    if (bot->IsNonMeleeSpellCast(false))
        return true;
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    ++state.ReboardClicks;
    state.ReboardClickMs = now;
    source->HandleSpellClick(bot);
    state.LastInteractNpcId = source->GetEntry();
    InteractEv("click", bot, state, source->GetEntry(), source->GetGUID(), questId, bot->GetVehicle() ? "seated" : "clicked")
        .Str("kind", "spell_click").Str("why", "reboard").UInt("board_order", boardRow->Order).UInt("clicks", state.ReboardClicks).Emit();
    return true;
}

bool BotQuestMgr::CastOverrideSpellForObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    uint16 const slot = bot->FindQuestSlot(step.QuestId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;

    // The open MONSTER objectives the bot can complete now (a SEQUENCED one waits for the objective before it).
    std::vector<QuestObjective const*> open;
    for (QuestObjective const& objective : quest->Objectives)
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && objective.StorageIndex >= 0
            && !bot->IsQuestObjectiveComplete(slot, quest, objective) && bot->IsQuestObjectiveCompletable(slot, quest, objective))
            open.push_back(&objective);
    if (open.empty())
        return false;

    // While a progress bar and creature parts of it are open, a button that summons a creature is a source of their
    // credit: what it summons starts the event that gives it.
    QuestObjective const* barPart = nullptr;
    if (std::ranges::any_of(quest->Objectives, [&](QuestObjective const& objective)
        { return objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR && !bot->IsQuestObjectiveComplete(slot, quest, objective); }))
        for (QuestObjective const* objective : open)
            if (IsBarCreaturePart(*objective))
            {
                barPart = objective;
                break;
            }

    uint32 const now = getMSTime();
    bool const castThisQuest = state.OverrideCastQuest == step.QuestId && state.OverrideCastMs;

    // What an earlier cast started is still running: its channel/cast, a scene it played (the bot's scene completes
    // from SceneMgr's tick), or the first seconds after it (a delayed trigger such as 1243714's 4 s scene trigger).
    if (castThisQuest)
    {
        uint32 const since = getMSTimeDiff(state.OverrideCastMs, now);
        bool const scene = bot->GetSceneMgr().GetActiveSceneCount() > 0;
        // What a summon button started may attack the bot: a fight ends the wait.
        bool const summonAttacked = barPart && bot->IsInCombat()
            && SpellSummonedEntry(sSpellMgr->GetSpellInfo(state.OverrideCastSpell, bot->GetMap()->GetDifficultyID()));
        if (bot->HasUnitState(UNIT_STATE_CASTING) || scene || (since < BOT_OVERRIDE_CAST_SETTLE_MS && !summonAttacked))
        {
            if (bot->isMoving())
                bot->StopMoving();
            BOT_QUEST_DIAG(bot, state, "waiting for the extra action button's cast to deliver the objective",
                Trinity::StringFormat("spell {} for objective {}, {} ms ago, scene {}", state.OverrideCastSpell,
                    state.OverrideCastObjective, since, scene ? "playing" : "none"));
            return true;
        }
    }

    // The spells the bot's OVERRIDE_SPELLS auras grant (OverrideSpellData), each checked against the open objectives.
    for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        if (!data)
            continue;
        for (uint32 spellId : data->Spells)
        {
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()) : nullptr;
            if (!spellInfo)
                continue;
            // A button that only plays a conversation names no credit: the conversation's script grants it once its lines
            // are spoken. The one objective open while the bot holds such a button is what the button is for.
            bool const conversationButton = open.size() == 1 && std::ranges::any_of(spellInfo->GetEffects(), [](SpellEffectInfo const& effect)
            {
                return (effect.IsEffect(SPELL_EFFECT_CREATE_CONVERSATION) || effect.IsEffect(SPELL_EFFECT_CREATE_PRIVATE_CONVERSATION))
                    && sConversationDataStore->GetConversationTemplate(effect.MiscValue);
            });
            QuestObjective const* objective = nullptr;
            for (QuestObjective const* candidate : open)
                if (conversationButton || SpellChainCreditsCreature(spellInfo, uint32(candidate->ObjectID), bot->GetMap()->GetDifficultyID()))
                {
                    objective = candidate;
                    break;
                }
            if (!objective)
            {
                uint32 const summoned = barPart ? SpellSummonedEntry(spellInfo) : 0;
                if (!summoned || bot->IsInCombat() || !bot->GetSpellHistory()->IsReady(spellInfo))
                    continue;
                // The summoned creature of an earlier press is still at work.
                std::list<Creature*> summons;
                bot->GetCreatureListWithEntryInGrid(summons, summoned, BOT_CREATURE_SEARCH_RANGE);
                if (std::ranges::any_of(summons, [bot](Creature* creature)
                    {
                        TempSummon const* summon = creature->ToTempSummon();
                        return creature->IsAlive() && summon && summon->GetSummonerGUID() == bot->GetGUID();
                    }))
                    return true;
                objective = barPart;
            }

            // once per credit: the same spell for the same objective is not cast again while it may still land
            if (castThisQuest && state.OverrideCastSpell == spellId && state.OverrideCastObjective == objective->ID
                && getMSTimeDiff(state.OverrideCastMs, now) < BOT_OVERRIDE_CAST_RETRY_MS)
            {
                BOT_QUEST_DIAG(bot, state, "extra action button cast made, its credit has not landed yet",
                    Trinity::StringFormat("spell {} objective {}", spellId, objective->ID));
                return true;
            }
            if (bot->HasUnitState(UNIT_STATE_CASTING))
                return true;
            if (HoldForLanding(bot, state))
                return true;
            if (bot->IsInCombat() && !spellInfo->CanBeUsedInCombat(bot) && EndDistantFight(bot, state, step.QuestId))
                return true;
            if (bot->isMoving())
                bot->StopMoving();
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);

            int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
            SpellCastResult const result = bot->CastSpell(bot, spellId, CastSpellExtraArgs(TRIGGERED_NONE));
            state.OverrideCastQuest = step.QuestId;
            state.OverrideCastSpell = spellId;
            state.OverrideCastObjective = objective->ID;
            state.OverrideCastMs = now;
            int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
            InteractEv("cast", bot, state, uint32(objective->ObjectID), ObjectGuid::Empty, step.QuestId,
                result == SPELL_CAST_OK ? (after != before ? "credited" : "cast") : "cast_failed")
                .Str("kind", "override_spell").UInt("spell", spellId).UInt("override", uint32(aurEff->GetMiscValue()))
                .UInt("aura", aurEff->GetId()).UInt("objective", objective->ID).Int("cast_result", int32(result)).Emit();
            BOT_QUEST_DIAG(bot, state, "cast the extra action button's spell for the objective",
                Trinity::StringFormat("spell {} (override {} from aura {}) objective {} result {}", spellId,
                    aurEff->GetMiscValue(), aurEff->GetId(), objective->ID, uint32(result)));
            return true;
        }
    }

    // A bar spell that credits by hitting the objective's creature is aimed at one.
    return CastOverrideSpellAtQuestCreature(bot, state, quest);
}

bool BotQuestMgr::PressRowObjectiveButton(Player* bot, State& state, BotGuideStep const& step)
{
    if (step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    QuestObjective const* const own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
    if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, step.QuestId, *own))
        return false;
    Difficulty const difficulty = bot->GetMap()->GetDifficultyID();
    bool const held = std::ranges::any_of(bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS), [&](AuraEffect const* aurEff)
    {
        OverrideSpellDataEntry const* const data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        return data && std::ranges::any_of(data->Spells, [&](uint32 spellId)
            { return spellId && SpellChainCreditsCreature(sSpellMgr->GetSpellInfo(spellId, difficulty), uint32(own->ObjectID), difficulty); });
    });
    if (!held)
        return false;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && !WithinStepArriveRadius(bot, step, x, y, z)
        && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }
    return CastOverrideSpellForObjective(bot, state, step);
}

bool BotQuestMgr::CastOverrideSpellForAura(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // The auras the step's own `|complete` waits for, and those of the earlier rows of its quest up to its accept: a
    // disguise put on for the quest is worn for its later rows too, and put on again once it drops.
    std::vector<uint32> wanted;
    auto collect = [&wanted](BotGuideStep const& row)
    {
        if (!row.HasComplete)
            return;
        for (BotGuideStepCondition const& c : row.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::Aura && !c.Negate
                && c.HasArg1 && c.Arg1 > 0 && std::find(wanted.begin(), wanted.end(), uint32(c.Arg1)) == wanted.end())
                wanted.push_back(uint32(c.Arg1));
    };
    collect(step);
    if (state.Route && state.Step < state.Route->Steps.size())
        for (uint32 i = state.Step; i > 0 && state.Step - i < 16; --i)
        {
            BotGuideStep const& row = state.Route->Steps[i - 1];
            if (row.QuestId != step.QuestId)
                continue;
            if (row.Action == BotGuideAction::Accept)
                break;
            collect(row);
        }
    std::erase_if(wanted, [bot](uint32 aura) { return bot->HasAura(aura); });
    if (wanted.empty())
        return false;

    // The spell an OVERRIDE_SPELLS aura on the bot grants (the extra action button) that is the wanted aura's own
    // spell or triggers it.
    uint32 const now = getMSTime();
    for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        if (!data)
            continue;
        for (uint32 spellId : data->Spells)
        {
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()) : nullptr;
            if (!spellInfo)
                continue;
            uint32 aura = 0;
            for (uint32 w : wanted)
            {
                if (spellId == w)
                    aura = w;
                else
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_FORCE_CAST)
                            && effect.TriggerSpell == w)
                            aura = w;
                if (aura)
                    break;
            }
            if (!aura)
                continue;

            // A fight puts it off: the aura a disguise applies ends on entering combat, so it is put on after the fight.
            if (bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported())
                return bot->HasUnitState(UNIT_STATE_CASTING);
            if (state.OverrideCastQuest == step.QuestId && state.OverrideCastSpell == spellId && state.OverrideCastMs
                && getMSTimeDiff(state.OverrideCastMs, now) < 3 * IN_MILLISECONDS)
                return true;    // the last cast's aura is about to land
            if (HoldForLanding(bot, state))
                return true;
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);

            SpellCastResult const result = bot->CastSpell(bot, spellId, CastSpellExtraArgs(TRIGGERED_NONE));
            state.OverrideCastQuest = step.QuestId;
            state.OverrideCastSpell = spellId;
            state.OverrideCastObjective = 0;
            state.OverrideCastMs = now;
            InteractEv("cast", bot, state, 0, ObjectGuid::Empty, step.QuestId, result == SPELL_CAST_OK ? "cast" : "cast_failed")
                .Str("kind", "override_spell").Str("why", "complete_aura").UInt("spell", spellId).UInt("override", uint32(aurEff->GetMiscValue()))
                .UInt("aura", aurEff->GetId()).UInt("wanted_aura", aura).Int("cast_result", int32(result)).Emit();
            BOT_QUEST_DIAG(bot, state, "cast the extra action button's spell for the aura the step waits for",
                Trinity::StringFormat("spell {} (override {} from aura {}) for aura {} result {}", spellId,
                    aurEff->GetMiscValue(), aurEff->GetId(), aura, uint32(result)));
            return result == SPELL_CAST_OK;
        }
    }
    return false;
}

namespace
{
    /// The spells a criteria tree counts as learned: every LearnOrKnowSpell criterion under \a tree.
    void CollectLearnSpellCriteria(CriteriaTree const* tree, std::vector<uint32>& spells, uint32 depth = 0)
    {
        if (!tree || depth > 8)
            return;
        if (::Criteria const* criteria = tree->Criteria)
        {
            if (CriteriaType(criteria->Entry->Type) == CriteriaType::LearnOrKnowSpell && criteria->Entry->Asset.SpellID > 0)
                spells.push_back(uint32(criteria->Entry->Asset.SpellID));
            return;
        }
        for (CriteriaTree const* child : tree->Children)
            CollectLearnSpellCriteria(child, spells, depth + 1);
    }

    /// The first text emote a criteria tree counts (a DoEmote criterion under \a tree), 0 when it counts none.
    uint32 FindEmoteCriterion(CriteriaTree const* tree, uint32 depth = 0)
    {
        if (!tree || depth > 8)
            return 0;
        if (::Criteria const* criteria = tree->Criteria)
            return CriteriaType(criteria->Entry->Type) == CriteriaType::DoEmote ? uint32(criteria->Entry->Asset.EmoteID) : 0;
        for (CriteriaTree const* child : tree->Children)
            if (uint32 const emote = FindEmoteCriterion(child, depth + 1))
                return emote;
        return 0;
    }

    /// Learning \a taught at a trainer gives \a wanted: it is that spell, teaches it, or gives the skill that brings it.
    bool TrainerSpellGives(uint32 taught, uint32 wanted)
    {
        if (taught == wanted)
            return true;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(taught, DIFFICULTY_NONE);
        if (!info)
            return false;
        SkillLineAbilityMapBounds const abilities = sSpellMgr->GetSkillLineAbilityMapBounds(wanted);
        return std::ranges::any_of(info->GetEffects(), [&](SpellEffectInfo const& effect)
        {
            if (effect.IsEffect(SPELL_EFFECT_LEARN_SPELL))
                return effect.TriggerSpell == wanted;
            return (effect.IsEffect(SPELL_EFFECT_SKILL) || effect.IsEffect(SPELL_EFFECT_SKILL_STEP)) && std::any_of(abilities.first, abilities.second, [&effect](auto const& ability)
            {
                return int32(ability.second->SkillLine) == effect.MiscValue
                    && ability.second->GetAcquireMethod() == SkillLineAbilityAcquireMethod::AutomaticSkillRank;
            });
        });
    }
}

void BotQuestMgr::LearnFreeTrainerSpells(Player* bot, Creature* npc, uint32 trainerId)
{
    Trainer::Trainer const* const trainer = sObjectMgr->GetTrainer(trainerId);
    if (!bot || !npc || !trainer)
        return;
    for (Trainer::Spell const& taught : trainer->GetSpells())
    {
        if (taught.MoneyCost || bot->HasSpell(taught.SpellId))
            continue;
        WorldPackets::NPC::TrainerBuySpell buy((WorldPacket(CMSG_TRAINER_BUY_SPELL)));
        buy.TrainerGUID = npc->GetGUID();
        buy.TrainerID = int32(trainerId);
        buy.SpellID = int32(taught.SpellId);
        bot->GetSession()->HandleTrainerBuySpellOpcode(buy);
    }
}

bool BotQuestMgr::CreditTrainerObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || state.ObjectiveCreditStalled
        || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || own->Type != QUEST_OBJECTIVE_CRITERIA_TREE || own->ObjectID <= 0 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE
        || bot->GetQuestObjectiveData(*own) >= own->Amount)
        return false;

    // A tree that counts a spell learned is credited by learning it from the row's trainer NPC.
    std::vector<uint32> wanted;
    CollectLearnSpellCriteria(sCriteriaMgr->GetCriteriaTree(uint32(own->ObjectID)), wanted);
    if (wanted.empty())
        return false;
    Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !npc->HasNpcFlag(UNIT_NPC_FLAG_TRAINER) || !npc->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP) || bot->IsValidAttackTarget(npc))
        return false;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to trainer '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to learn the spell objective " + std::to_string(own->ID) + " of quest " + std::to_string(step.QuestId) + " counts");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }
    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    // The client's path: the gossip hello, the menu's trainer option (which opens the trainer list), then a
    // CMSG_TRAINER_BUY_SPELL for each entry of the list that gives a wanted spell.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* option = nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.OptionNpc == GossipOptionNpc::Trainer && sObjectMgr->GetCreatureTrainerForGossipOption(npc->GetEntry(), menuId, item.OrderIndex))
        {
            option = &item;
            break;
        }
    if (!option)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        BOT_QUEST_DIAG(bot, state, "trainer '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry()) + ") lists no trainer option (menu "
            + std::to_string(menuId) + ")");
        return false;
    }
    uint32 const trainerId = sObjectMgr->GetCreatureTrainerForGossipOption(npc->GetEntry(), menuId, option->OrderIndex);
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = option->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    int32 const before = bot->GetQuestObjectiveData(*own);
    if (Trainer::Trainer const* const trainer = sObjectMgr->GetTrainer(trainerId))
        for (uint32 spellId : wanted)
            for (Trainer::Spell const& taught : trainer->GetSpells())
            {
                if (bot->HasSpell(spellId))
                    break;
                if (!TrainerSpellGives(taught.SpellId, spellId))
                    continue;
                WorldPackets::NPC::TrainerBuySpell buy((WorldPacket(CMSG_TRAINER_BUY_SPELL)));
                buy.TrainerGUID = npc->GetGUID();
                buy.TrainerID = int32(trainerId);
                buy.SpellID = int32(taught.SpellId);
                bot->GetSession()->HandleTrainerBuySpellOpcode(buy);
            }
    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = bot->GetQuestObjectiveData(*own);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .Str("kind", "trainer").UInt("menu", menuId).UInt("trainer", trainerId).UInt("objective", own->ID)
        .Int("total_from", before).Int("total_to", after).Emit();
    return true;    // the learn's credit lands in the same call; a miss is retried up to the attempt cap
}

bool BotQuestMgr::CreditEmoteObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || own->Type != QUEST_OBJECTIVE_CRITERIA_TREE || own->ObjectID <= 0)
        return false;
    uint32 const emote = FindEmoteCriterion(sCriteriaMgr->GetCriteriaTree(uint32(own->ObjectID)));
    if (!emote)
        return false;
    if (bot->GetQuestObjectiveData(*own) >= own->Amount)
    {
        state.EvDoneWhy = "emote_credited";
        Advance(bot, state);
        return true;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;
    if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    // The place gives an aura the criterion asks for, on its own timer: the emote is repeated until it counts.
    constexpr uint32 EMOTE_RETRY_MS = 2 * IN_MILLISECONDS;
    constexpr uint32 EMOTE_MAX_TRIES = 15;
    uint32 const now = getMSTime();
    if (state.EmoteStep != state.Step)
    {
        state.EmoteStep = state.Step;
        state.EmoteMs = 0;
        state.EmoteTries = 0;
    }
    if (state.EmoteMs && getMSTimeDiff(state.EmoteMs, now) < EMOTE_RETRY_MS)
        return true;
    if (state.EmoteTries >= EMOTE_MAX_TRIES)
        return false;
    state.EmoteMs = now;
    ++state.EmoteTries;

    int32 const before = bot->GetQuestObjectiveData(*own);
    WorldPackets::Chat::CTextEmote packet{ WorldPacket(CMSG_SEND_TEXT_EMOTE) };
    packet.EmoteID = int32(emote);
    packet.SoundIndex = -1;
    bot->GetSession()->HandleTextEmoteOpcode(packet);
    int32 const after = bot->GetQuestObjectiveData(*own);
    if (after != before || state.EmoteTries >= EMOTE_MAX_TRIES)
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, step.QuestId, after != before ? "credited" : "gave_up").Str("kind", "text_emote")
            .UInt("text_emote", emote).UInt("objective", own->ID).UInt("tries", state.EmoteTries).Emit();
    return true;
}

BotQuestMgr::State::CarryLink const& BotQuestMgr::FindCarryLink(Player* bot, State& state, uint32 row)
{
    State::CarryLink& link = state.CarryLookup;
    if (link.Route == state.Route && link.Row == row)
        return link;
    link = { .Route = state.Route, .Row = row };
    if (!state.Route || row >= state.Route->Steps.size())
        return link;

    BotGuideStep const& carry = state.Route->Steps[row];
    if (!carry.QuestId || carry.ObjectiveIndex < 1 || carry.Action == BotGuideAction::Accept || carry.Action == BotGuideAction::TurnIn)
        return link;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(carry.QuestId);
    QuestObjective const* const objective = quest ? GetGuideQuestObjective(quest, carry.ObjectiveIndex) : nullptr;
    std::vector<uint32> const auras = objective ? CarryAurasOfObjective(*objective) : std::vector<uint32>();
    if (auras.empty())
        return link;

    for (uint32 i = row; i > 0; --i)
    {
        BotGuideStep const& giver = state.Route->Steps[i - 1];
        if (giver.QuestId != carry.QuestId)
            continue;
        if (giver.Action == BotGuideAction::Accept)
            break;
        if (giver.ObjectiveIndex == carry.ObjectiveIndex || !BoundRowApplies(bot, giver))
            continue;
        for (uint32 aura : auras)
            if (!CarryAuraClickCreatures(giver, aura).empty() || ItemUseGivesAura(giver.ItemId, aura))
            {
                link.GiverRow = i - 1;
                link.Aura = aura;
                return link;
            }
    }
    return link;
}

bool BotQuestMgr::TakeCarryAuraAgain(Player* bot, State& state, uint32 row)
{
    constexpr uint32 MAX_ROUNDS = 5;
    if (!state.Route || row >= state.Route->Steps.size() || !bot->IsAlive() || bot->IsBeingTeleported())
        return false;
    BotGuideStep const& carry = state.Route->Steps[row];
    if (!carry.QuestId || carry.ObjectiveIndex < 1 || bot->GetQuestStatus(carry.QuestId) != QUEST_STATUS_INCOMPLETE
        || StepOwnObjectiveFull(bot, carry, carry.QuestId))
        return false;
    State::CarryLink const link = FindCarryLink(bot, state, row);
    if (link.GiverRow == UINT32_MAX || bot->HasAura(link.Aura))
        return false;

    if (state.CarryRetake.Route != link.Route || state.CarryRetake.Row != link.Row)
    {
        state.CarryRetake = link;
        state.CarryRounds = 0;
    }
    if (state.CarryRounds >= MAX_ROUNDS)
    {
        // Refused once in the log; the row then runs without the aura and the turn-in's own rewinds end the quest.
        if (state.CarryRounds++ == MAX_ROUNDS)
            GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "carry_aura_cap").UInt("to_step", link.GiverRow)
                .UInt("quest", carry.QuestId).UInt("aura", link.Aura).UInt("rewinds", MAX_ROUNDS).Emit();
        return false;
    }
    ++state.CarryRounds;
    uint32 const from = state.Step;
    MoveCursorBack(state, link.GiverRow);
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "carry_aura").UInt("to_step", link.GiverRow)
        .UInt("from_step", from).UInt("carry_step", row).UInt("quest", carry.QuestId).UInt("aura", link.Aura).UInt("rewinds", state.CarryRounds).Emit();
    return true;
}

bool BotQuestMgr::IsRetakingCarryAura(Player* bot, State const& state)
{
    State::CarryLink const& link = state.CarryRetake;
    if (!state.Route || link.Route != state.Route || link.GiverRow != state.Step || link.Row >= state.Route->Steps.size())
        return false;
    BotGuideStep const& carry = state.Route->Steps[link.Row];
    return bot->GetQuestStatus(carry.QuestId) == QUEST_STATUS_INCOMPLETE && !StepOwnObjectiveFull(bot, carry, carry.QuestId)
        && !bot->HasAura(link.Aura);
}

void BotQuestMgr::RetakeCarryAura(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr float GIVER_NEAR_POINT_YD = 60.0f;
    uint32 const aura = state.CarryRetake.Aura;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool const hasPoint = step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    // The giver's entry can stand elsewhere too (where the carried thing is set down): the row's point tells which one it is.
    if (hasPoint && bot->GetExactDist2d(x, y) > GIVER_NEAR_POINT_YD)
    {
        WalkToTarget(bot, state, x, y, z);
        return;
    }
    if (std::vector<uint32> const givers = CarryAuraClickCreatures(step, aura);
        !givers.empty() && SpellClickStepCreature(bot, state, step, givers, "carry_aura", /*walkToSpawn*/ !hasPoint))
        return;
    if (hasPoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return;
    }
    if (ItemUseGivesAura(step.ItemId, aura))
        if (Item* const item = bot->GetItemByEntry(step.ItemId))
        {
            uint32 const now = getMSTime();
            if ((state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_PAID_GOSSIP_RETRY_MS)
                || bot->IsNonMeleeSpellCast(false) || HoldForLanding(bot, state))
                return;
            if (bot->isMoving())
            {
                bot->StopMoving();
                return;     // the use goes out from a standstill on the next tick
            }
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            state.LastPaidGossipMs = now;
            SpellCastTargets targets;
            targets.SetUnitTarget(bot);
            bot->CastItemUseSpell(item, GetItemOnUseSpell(item), targets, ObjectGuid::Empty, {});
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, step.QuestId, bot->HasAura(aura) ? "aura" : "casting")
                .Str("kind", "carry_aura").Emit();
            return;
        }
    BOT_QUEST_DIAG(bot, state, "nothing at the row's point gives the carried aura now; waiting", "aura " + std::to_string(aura));
}

namespace
{
    /// A static, scripted area trigger spawn within range of a point.
    struct ScriptedStaticAreaTriggerNearPoint
    {
        Position Point;
        float Range;
        bool operator()(AreaTrigger const* at) const
        {
            return at->IsStaticSpawn() && at->GetScriptId() && at->GetExactDist(Point) <= Range;
        }
    };
}

bool BotQuestMgr::EnterObjectiveAreaTrigger(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled || !step.HasCoordinate())
        return false;

    if (GetSpawnlessMonsterObjectives(bot, step.QuestId).empty())
        return false;

    // The step's own walk gets the bot to the point first (as for the object path),
    // so a trigger elsewhere on the map is never matched.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        return false;

    constexpr float TRIGGER_SEARCH_RANGE = 10.0f;
    constexpr float TRIGGER_ARRIVE_RANGE = 0.2f;

    std::vector<AreaTrigger*> triggers;
    ScriptedStaticAreaTriggerNearPoint check{ Position(x, y, z), TRIGGER_SEARCH_RANGE };
    Trinity::AreaTriggerListSearcher<ScriptedStaticAreaTriggerNearPoint> searcher(bot, triggers, check);
    Cell::VisitGridObjects(bot, searcher, TRIGGER_SEARCH_RANGE + BOT_ARRIVE_RANGE);

    AreaTrigger* target = nullptr;
    for (AreaTrigger* at : triggers)
        if (!target || at->GetExactDist(Position(x, y, z)) < target->GetExactDist(Position(x, y, z)))
            target = at;
    if (!target)
        return false;

    // Already inside: the script ran on entry (its credit is the objective this
    // step waits on), so there is nothing left for this path to do.
    if (target->GetInsideUnits().count(bot->GetGUID()))
        return false;

    BotMoveOutcome const outcome = MoveToArriving(bot, state, target->GetPositionX(), target->GetPositionY(),
        target->GetPositionZ(), TRIGGER_ARRIVE_RANGE, /*allowFly*/ false, "quest", nullptr, BotArriveMetric::Horizontal);
    if (outcome == BotMoveOutcome::Arrived)
    {
        // On the spot but not (yet) inside: the trigger's own update tick enters it.
        // Leave the step's diagnostics to say so when that never happens.
        return false;
    }

    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "area_trigger").Str("kind", "scripted_area_trigger")
        .Str("script", sObjectMgr->GetScriptName(target->GetScriptId())).Real("x", target->GetPositionX()).Real("y", target->GetPositionY())
        .Real("z", target->GetPositionZ()).Emit();
    return true;
}

void BotQuestMgr::NoteSequenceTriggerWalk(Player* bot, State& state, BotGuideStep const& step, AreaTriggerSpawn const* spawn)
{
    if (state.SequenceTriggerStep != state.Step)
    {
        state.SequenceTriggerStep = state.Step;
        state.SequenceTriggerSpawn = 0;
        state.SequenceTriggerWaitMs = 0;
        state.SequenceTriggerGaveUp = false;
    }
    if (!spawn || state.SequenceTriggerSpawn == spawn->spawnId)
        return;
    state.SequenceTriggerSpawn = spawn->spawnId;
    state.SequenceTriggerWaitMs = 0;
    AreaTrigger* at = bot->GetMap()->GetAreaTriggerBySpawnId(spawn->spawnId);
    Position const& centre = spawn->spawnPoint;
    GuideEv("interact", "use", bot, state).Str("kind", "sequence_areatrigger").Str("result", "walking_to_trigger")
        .UInt("quest", step.QuestId).UInt("objective_index", uint32(step.ObjectiveIndex)).UInt("areatrigger", spawn->spawnId)
        .UInt("entry", at ? at->GetEntry() : 0).UInt("loaded", at ? 1 : 0)
        .UInt("inside", at && at->GetInsideUnits().count(bot->GetGUID()) ? 1 : 0).Real("yd", bot->GetExactDist(centre))
        .Real("x", centre.GetPositionX()).Real("y", centre.GetPositionY()).Real("z", centre.GetPositionZ()).Emit();
}

bool BotQuestMgr::EnterSequenceAreaTrigger(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 SEQUENCE_TRIGGER_WAIT_MS = 10 * IN_MILLISECONDS;
    if (!bot || step.Action != BotGuideAction::Kill || !step.QuestId || step.ObjectiveIndex < 1 || !step.HasCoordinate())
        return false;
    NoteSequenceTriggerWalk(bot, state, step, nullptr);

    float x = 0.0f, y = 0.0f, z = 0.0f;
    AreaTriggerSpawn const* spawn = nullptr;
    if (!sBotGuideMgr->PreferCreditAreaTrigger(bot, step, x, y, z, &spawn) || !spawn)
    {
        // The walk ran and the objective ahead is done: the step's own objective is completable now.
        if (state.SequenceTriggerSpawn)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
            QuestObjective const* own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            bool const credited = own && bot->IsQuestObjectiveCompletable(step.QuestId, own->ID);
            GuideEv("interact", "use", bot, state).Str("kind", "sequence_areatrigger").Str("result", credited ? "credited" : "left")
                .UInt("quest", step.QuestId).UInt("areatrigger", state.SequenceTriggerSpawn).Emit();
            state.SequenceTriggerSpawn = 0;
        }
        return false;
    }
    if (state.SequenceTriggerGaveUp)
        return false;

    AreaTrigger* at = bot->GetMap()->GetAreaTriggerBySpawnId(spawn->spawnId);
    bool const inside = at && at->GetInsideUnits().count(bot->GetGUID());
    NoteSequenceTriggerWalk(bot, state, step, spawn);

    // Inside (or at the centre of a loaded trigger) and still uncredited: the trigger's own update credits on entry, so
    // the bot holds a little, then the step's own path runs.
    if (inside || (at && bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE))
    {
        uint32 const now = getMSTime();
        if (!state.SequenceTriggerWaitMs)
            state.SequenceTriggerWaitMs = now;
        else if (getMSTimeDiff(state.SequenceTriggerWaitMs, now) >= SEQUENCE_TRIGGER_WAIT_MS)
        {
            state.SequenceTriggerGaveUp = true;
            BOT_QUEST_DIAG(bot, state, "areatrigger spawn " + std::to_string(spawn->spawnId) + " ahead of the kill objective: "
                + (inside ? "inside" : "at the centre") + " for " + std::to_string(SEQUENCE_TRIGGER_WAIT_MS)
                + " ms and not credited (phase or condition)");
            GuideEv("interact", "use", bot, state).Str("kind", "sequence_areatrigger").Str("result", "not_credited")
                .UInt("quest", step.QuestId).UInt("areatrigger", spawn->spawnId).UInt("inside", inside ? 1 : 0).Emit();
            return false;
        }
        if (bot->isMoving())
            bot->StopMoving();
        BOT_QUEST_DIAG(bot, state, "at areatrigger spawn " + std::to_string(spawn->spawnId)
            + ", waiting for the credit of the objective ahead of the kill");
        return true;
    }

    BOT_QUEST_DIAG(bot, state, "walking into areatrigger spawn " + std::to_string(spawn->spawnId)
        + " first: the kill objective is sequenced behind its open objective",
        Trinity::StringFormat("{:.1f} yd away", bot->GetDistance(x, y, z)));
    WalkToTarget(bot, state, x, y, z);
    return true;
}

bool BotQuestMgr::CreditEmoteDeliveredObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled || !step.HasCoordinate())
        return false;

    std::vector<uint32> const entries = GetSpawnlessMonsterObjectives(bot, step.QuestId);
    if (entries.empty())
        return false;

    // The step's own walk gets the bot to the point first (as for the object path).
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        return false;

    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, 0, BOT_OBJECTIVE_OBJECT_RANGE);

    Creature* target = nullptr;
    uint32 textEmote = 0;
    float nearestDistance = 0.0f;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->InSamePhase(bot))
            continue;
        uint32 const emote = FindEmoteCreditFor(creature, entries);
        if (!emote)
            continue;
        float const distance = creature->GetDistance(x, y, z);
        if (distance > BOT_OBJECTIVE_OBJECT_RANGE)
            continue;
        if (!target || distance < nearestDistance)
        {
            target = creature;
            textEmote = emote;
            nearestDistance = distance;
        }
    }

    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "no creature within " + std::to_string(uint32(BOT_OBJECTIVE_OBJECT_RANGE))
            + " yd of the objective point credits quest " + std::to_string(step.QuestId) + " on a text emote");
        return false;
    }

    if (!bot->IsWithinDistInMap(target, INTERACTION_DISTANCE))
    {
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The client's own path: target the creature, send the text emote. The
    // handler plays the animation, broadcasts it, updates DoEmote criteria and
    // calls the creature's AI ReceiveEmote, which is where the SmartAI credits.
    bot->SetSelection(target->GetGUID());
    bot->SetFacingToObject(target);
    WorldPackets::Chat::CTextEmote packet{ WorldPacket(CMSG_SEND_TEXT_EMOTE) };
    packet.Target = target->GetGUID();
    packet.EmoteID = int32(textEmote);
    packet.SoundIndex = -1;
    bot->GetSession()->HandleTextEmoteOpcode(packet);

    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "gave_up").Str("kind", "text_emote")
            .Str("reason", "nothing_credited").Int("text_emote", textEmote).Emit();
        return false;
    }

    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "credited").Str("kind", "text_emote")
        .Int("text_emote", textEmote).Emit();
    return true;
}

void BotQuestDetail::BuildSpellCasterIndex()
{
    GetSaiSpellCasterIndex();
}
