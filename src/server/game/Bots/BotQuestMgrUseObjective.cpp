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
// BotQuestMgr: an open objective credited by a quest item or an override bar used on a creature.

#include "BotQuestMgr.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotStageMgr.h"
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
#include "BotQuestMgrUseShared.h"

using namespace BotQuestDetail;

namespace
{
    // The farthest a quest item aimed at a unit is cast from (TryUseQuestItemOnObjective), inside the spell's own range.
    constexpr float BOT_QUEST_ITEM_UNIT_REACH_MAX = 25.0f;
    // How near the step's point a quest item used on its caster is used from.
    constexpr float BOT_QUEST_ITEM_SELF_POINT_RANGE = 5.0f;
    // How near a creature this step's credit item already hit stays the bot's fight when it is not yet in combat with it.
    constexpr float BOT_CREDIT_ITEM_FIGHT_REACH = 40.0f;

    // A quest item whose own effect credits the caster is cast again at most this often.
    constexpr uint32 ITEM_SELF_CREDIT_RETRY_MS = 10000;

    /// True when every effect of \a spell applies water breathing or swim speed.
    bool IsSwimBuffOnly(SpellInfo const* spell)
    {
        bool any = false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (!effect.IsAura(SPELL_AURA_WATER_BREATHING) && !effect.IsAura(SPELL_AURA_MOD_INCREASE_SWIM_SPEED))
                return false;
            any = true;
        }
        return any;
    }
}

namespace BotQuestDetail
{
    std::vector<uint32> SpellConditionCreatureEntries(SpellInfo const* spellInfo)
    {
        std::vector<uint32> entries;
        if (!spellInfo)
            return entries;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect() || !effect.ImplicitTargetConditions)
                continue;
            for (Condition const& condition : *effect.ImplicitTargetConditions)
                if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && condition.ConditionValue1 == TYPEID_UNIT
                    && condition.ConditionValue2 && !condition.NegativeCondition
                    && std::find(entries.begin(), entries.end(), condition.ConditionValue2) == entries.end())
                    entries.push_back(condition.ConditionValue2);
        }
        // A spell whose explicit unit target (TARGET_UNIT_TARGET_ANY) is not filtered by the effect's own conditions
        // (SourceType 13 is not evaluated for an explicit target) is limited by its CONDITION_SOURCE_TYPE_SPELL rows:
        // Spell::CheckCast tests them against ConditionTarget 1, the explicit object target (85144 Gather Liquid
        // Sample -> Blighted Surge 8519 / Plague Ravager 8520).
        if (ConditionContainer const* castConditions = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellInfo->Id))
            for (Condition const& condition : *castConditions)
                if (condition.ConditionTarget == 1 && condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID
                    && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2 && !condition.NegativeCondition
                    && std::find(entries.begin(), entries.end(), condition.ConditionValue2) == entries.end())
                    entries.push_back(condition.ConditionValue2);
        return entries;
    }
}

namespace
{
    /// An action bar an item spell puts on its caster: the spell whose SPELL_AURA_OVERRIDE_SPELLS aura carries it and
    /// the OverrideSpellData id (Wulferd's Award-Winning Camera: 372822 -> TRIGGER_SPELL 372817 -> OverrideSpellData
    /// 2144, whose one spell is 372815 Catalog).
    struct ItemOverrideBar
    {
        uint32 AuraSpell = 0;
        uint32 OverrideId = 0;
    };

    /// The override bars \a spellInfo applies to its caster, directly or through the spells it triggers or forces
    /// (TRIGGER_SPELL, FORCE_CAST), up to three links deep.
    void CollectItemOverrideBars(SpellInfo const* spellInfo, std::vector<ItemOverrideBar>& bars, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3)
            return;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_OVERRIDE_SPELLS) && effect.MiscValue > 0
                && sOverrideSpellDataStore.LookupEntry(uint32(effect.MiscValue)))
                bars.push_back({ spellInfo->Id, uint32(effect.MiscValue) });
            else if ((effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_FORCE_CAST) && effect.TriggerSpell)
                CollectItemOverrideBars(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), bars, depth + 1);
        }
    }

    /// True when \a events has a SMART_EVENT_SPELLHIT row for \a spellId (or any spell) that ends in
    /// SMART_ACTION_CALL_KILLEDMONSTER for \a creditEntry, directly or through its link chain.
    bool EventsCreditSpellHit(SmartAIEventList const& events, uint32 spellId, uint32 creditEntry)
    {
        auto credits = [creditEntry](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == creditEntry;
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_SPELLHIT || (holder.event.spellHit.spell && holder.event.spellHit.spell != spellId))
                continue;
            if (credits(holder))
                return true;
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto next = std::find_if(events.begin(), events.end(),
                    [link](SmartScriptHolder const& e) { return e.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }
        return false;
    }

    /// The script a spawned creature runs: its own per-spawn script (entryorguid = -spawnId) replaces the entry's.
    SmartAIEventList SpawnScript(uint32 entry, ObjectGuid::LowType spawnId)
    {
        SmartAIEventList events = spawnId ? sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE) : SmartAIEventList();
        return events.empty() ? sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE) : events;
    }

    /// True when this spawned creature's SmartAI credits \a creditEntry on a hit of \a spellId.
    bool CreatureSpellHitCredits(Creature const* creature, uint32 spellId, uint32 creditEntry)
    {
        if (!creature || !creature->GetCreatureTemplate() || creature->GetCreatureTemplate()->AIName != "SmartAI")
            return false;
        return EventsCreditSpellHit(SpawnScript(creature->GetEntry(), creature->GetSpawnId()), spellId, creditEntry);
    }

    /// The spawns that carry their own SmartAI script (entryorguid = -spawnId), by creature entry: built once from the
    /// creature spawns, so a per-spawn credit lookup does not walk every spawn of the world on each use.
    std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const& SpawnsWithOwnScript()
    {
        static std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const index = []
        {
            std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> built;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                if (!sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE).empty())
                    built[data.id].push_back(spawnId);
            return built;
        }();
        return index;
    }

    /// True when creature \a entry's SmartAI, or the per-spawn script of one of its spawns, has a SMART_EVENT_SPELLHIT
    /// row for \a spellId (or any spell) that ends in SMART_ACTION_CALL_KILLEDMONSTER for \a creditEntry, directly or
    /// through its link chain.
    bool SpellHitCreditsEntry(uint32 entry, uint32 spellId, uint32 creditEntry)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
            return false;
        if (EventsCreditSpellHit(sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE), spellId, creditEntry))
            return true;
        auto const spawns = SpawnsWithOwnScript().find(entry);
        if (spawns == SpawnsWithOwnScript().end())
            return false;
        for (ObjectGuid::LowType const spawnId : spawns->second)
            if (EventsCreditSpellHit(sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE), spellId, creditEntry))
                return true;
        return false;
    }

    /// True when \a itemId's *creature* sources are all unspawned: the hunt's own resolution
    /// (GetItemSourceCreatures) finds them in `creature_loot_template`, but no grid search can
    /// ever see one, so the drop can only arrive from a creature something else summons - the
    /// shape of quest 26731, whose Heart of Naias (23681) is looted off Naias (17207) and no
    /// `creature` row exists for him: the Gift of Naias (23680, the quest's own provided item) is
    /// what summons him (`SPELL_EFFECT_SEND_EVENT` 30015 -> `event_scripts` 10554
    /// `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`). An empty source list is *not* a special case here -
    /// the caller tests "no source at all" itself, and a gameobject source is reachable on its own.
    bool ItemSourceCreaturesAreUnspawned(uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            if (CreatureEntryIsSpawned(entry))
                return false;

        return true;
    }
}

BotQuestDetail::SpellHitCreditSources const& BotQuestDetail::ItemSpellHitCreditSources(uint32 itemId, uint32 creditEntry)
{
    static std::mutex cacheMutex;
    static std::map<std::pair<uint32, uint32>, SpellHitCreditSources> cache;
    std::pair<uint32, uint32> const key{ itemId, creditEntry };
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto const itr = cache.find(key); itr != cache.end())
            return itr->second;
    }

    SpellHitCreditSources sources;
    ItemTemplate const* itemTemplate = itemId && creditEntry ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
    std::vector<uint32> spells;
    if (itemTemplate)
        for (ItemEffectEntry const* effect : itemTemplate->Effects)
            if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && effect->SpellID > 0
                && sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE))
            {
                spells.push_back(uint32(effect->SpellID));
                std::vector<ItemOverrideBar> bars;
                CollectItemOverrideBars(sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE), bars);
                for (ItemOverrideBar const& bar : bars)
                    if (OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(bar.OverrideId))
                        for (uint32 barSpell : data->Spells)
                            if (barSpell && std::ranges::find(spells, barSpell) == spells.end())
                                spells.push_back(barSpell);
                break;
            }
    for (uint32 spellId : spells)
        for (uint32 entry : SpellConditionCreatureEntries(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE)))
            if (std::ranges::find(sources.Creatures, entry) == sources.Creatures.end() && SpellHitCreditsEntry(entry, spellId, creditEntry))
                sources.Creatures.push_back(entry);
    if (!sources.Creatures.empty())
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            if (data.spawntimesecs > 0 && std::ranges::find(sources.Creatures, data.id) != sources.Creatures.end())
                sources.RespawnS = std::max(sources.RespawnS, uint32(data.spawntimesecs));

    std::lock_guard<std::mutex> lock(cacheMutex);
    return cache.emplace(key, std::move(sources)).first->second;
}

bool BotQuestMgr::UseCreditItemOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
    SpellInfo const* spellInfo, std::vector<uint32> const& served, bool servedOpen)
{
    uint32 const questId = quest->GetQuestId();

    // The creatures the spell is for: its conditions, else the quest's other MONSTER objectives (the Ruby Spear's
    // proto-dragons credit "Slay 3 Proto-Dragons" 189618 through their KillCredit1).
    std::vector<uint32> entries = SpellConditionCreatureEntries(spellInfo);
    bool const byCondition = !entries.empty();
    bool otherOpen = false;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
            || std::find(served.begin(), served.end(), objective.ID) != served.end())
            continue;
        std::vector<uint32> const& crediting = GetKillCreditCreatures(uint32(objective.ObjectID));
        bool const listed = std::ranges::any_of(crediting, [&](uint32 entry)
            { return std::find(entries.begin(), entries.end(), entry) != entries.end(); });
        if (bot->GetQuestObjectiveData(objective) < objective.Amount && (listed || !byCondition))
            otherOpen = true;
        if (!byCondition)
        {
            entries.push_back(uint32(objective.ObjectID));
            entries.insert(entries.end(), crediting.begin(), crediting.end());
        }
    }
    if ((!servedOpen && !otherOpen) || entries.empty())
        return false;

    // The nearest creature the spell accepts as its explicit target (Spell::CheckExplicitTarget: hostile for an enemy
    // target), a grounded one before one in the air: a walk ends under a flyer. One this step's item already hit (the
    // spell's aura from this bot, or ItemUseSeeded) is the fight's while one of the quest's kill objectives is open.
    SyncItemUseStreak(state);
    Creature* target = nullptr;
    bool targetGrounded = false;
    float targetDistance = 0.0f;
    Creature* hit = nullptr;
    for (uint32 entry : entries)
    {
        std::list<Creature*> candidates;
        bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
        for (Creature* candidate : candidates)
        {
            if (!candidate->IsAlive() || !candidate->IsInWorld() || !bot->InSamePhase(candidate)
                || state.ItemUseUnreachable.count(candidate->GetGUID())
                || spellInfo->CheckExplicitTarget(bot, candidate) != SPELL_CAST_OK)
                continue;
            float const distance = bot->GetDistance(candidate);
            if (candidate->HasAura(spellId, bot->GetGUID()) || state.ItemUseSeeded.count(candidate->GetGUID()))
            {
                if ((candidate->IsInCombatWith(bot) || distance <= BOT_CREDIT_ITEM_FIGHT_REACH)
                    && (!hit || distance < bot->GetDistance(hit)))
                    hit = candidate;
                continue;
            }
            float const floor = candidate->GetMap()->GetHeight(candidate->GetPhaseShift(), candidate->GetPositionX(),
                candidate->GetPositionY(), candidate->GetPositionZ() + 0.5f, true, 400.0f);
            bool const grounded = floor > INVALID_HEIGHT ? candidate->GetPositionZ() - floor <= BOT_OBJECTIVE_AIRBORNE_HEIGHT
                                                         : !candidate->IsFlying();
            if (!target || (grounded && !targetGrounded) || (grounded == targetGrounded && distance < targetDistance))
            {
                target = candidate;
                targetGrounded = grounded;
                targetDistance = distance;
            }
        }
    }
    if (hit && otherOpen)
    {
        EngageObjectiveCreature(bot, state, hit, questId, 0, /*isKillObjective*/ true);
        return true;
    }
    if (!target)
        return false;

    // The item's cooldown: the creature is fought without it while a kill objective is open.
    bool const ready = bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry());
    if (!ready && otherOpen)
    {
        EngageObjectiveCreature(bot, state, target, questId, 0, /*isKillObjective*/ true);
        return true;
    }

    if (!IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
    {
        // No navmesh path to it (a ledge spawn): the next tick picks another one instead of a walk that never ends.
        if (state.ItemUseApproachTarget != target->GetGUID())
        {
            PathGenerator path(bot);
            path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false);
            if (path.GetPathType() & PATHFIND_NOPATH)
            {
                state.ItemUseUnreachable.insert(target->GetGUID());
                InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "target_unreachable")
                    .UInt("spawn", uint32(target->GetSpawnId())).Str("why", "no_path").Real("yd", targetDistance)
                    .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY())
                    .Real("target_z", target->GetPositionZ()).Emit();
                return true;
            }
        }
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to hit it with item " + std::to_string(item->GetEntry()) + ": its spell credits the caster on the hit",
            std::to_string(uint32(targetDistance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        GoToUseTarget(bot, state, target);
        return true;
    }
    if (!ready)
        return true;            // the credit is open: the item's cooldown runs out first

    ResetItemUseApproach(state);
    state.LastItemUseMs = getMSTime();
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    BotAI::FaceForAction(bot, target);

    SpellCastTargets targets;
    targets.SetUnitTarget(target);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item")
        .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_result", uint32(result))
        .Real("yd", bot->GetDistance(target)).Str("why", "credit_on_hit").Bool("credit_open", servedOpen).Emit();
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target, result);
    return true;
}

bool BotQuestMgr::UseOverrideBarBeforeFight(Player* bot, State& state, Creature* target)
{
    if (!target || !target->IsAlive() || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    if (step.Action != BotGuideAction::Use || !step.ItemId)
        return false;
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, step.ItemId);
    Quest const* quest = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE
        ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return false;
    Item* const item = FindUsableQuestItem(bot, step.ItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || item->GetEntry() != step.ItemId || !spellId)
        return false;

    // The objectives of the group's rows that use this item (the cursor's row alone outside a bound group).
    std::vector<uint32> served;
    uint32 first = state.Step;
    uint32 end = state.Step + 1;
    if (step.Bound)
        BoundGroupRange(state, state.Step, first, end);
    for (uint32 i = first; i < end && i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action == BotGuideAction::Use && row.ItemId == step.ItemId && row.QuestId == questId && row.ObjectiveIndex >= 1)
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex))
                served.push_back(objective->ID);
    }
    if (served.empty())
        return false;
    return UseOverrideBarOnQuestCreature(bot, state, quest, item, spellId, served, target);
}

bool BotQuestMgr::UseOverrideBarOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
    std::vector<uint32> const& served, Creature* only)
{
    std::vector<ItemOverrideBar> bars;
    CollectItemOverrideBars(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE), bars);
    if (bars.empty())
        return false;

    uint32 const questId = quest->GetQuestId();
    Difficulty const difficulty = bot->GetMap()->GetDifficultyID();

    // One bar spell, an open objective it credits and the creatures whose spell hit credits it.
    struct Aim
    {
        ItemOverrideBar Bar;
        SpellInfo const* Spell = nullptr;
        QuestObjective const* Objective = nullptr;
        std::vector<uint32> Creatures;
    };
    std::vector<Aim> aims;
    for (ItemOverrideBar const& bar : bars)
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(bar.OverrideId);
        for (uint32 barSpell : data->Spells)
        {
            SpellInfo const* barInfo = barSpell ? sSpellMgr->GetSpellInfo(barSpell, difficulty) : nullptr;
            if (!barInfo)
                continue;
            std::vector<uint32> const entries = SpellConditionCreatureEntries(barInfo);
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
                    || bot->GetQuestObjectiveData(objective) >= objective.Amount
                    || (!served.empty() && std::find(served.begin(), served.end(), objective.ID) == served.end()))
                    continue;
                Aim aim{ bar, barInfo, &objective, {} };
                for (uint32 entry : entries)
                    if (SpellHitCreditsEntry(entry, barSpell, uint32(objective.ObjectID)))
                        aim.Creatures.push_back(entry);
                if (!aim.Creatures.empty())
                    aims.push_back(std::move(aim));
            }
        }
    }
    if (aims.empty())
        return false;

    auto hasBar = [bot](ItemOverrideBar const& bar)
    {
        for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
            if (uint32(aurEff->GetMiscValue()) == bar.OverrideId)
                return true;
        return false;
    };

    // The nearest creature one of the bar's spells credits on the hit (\a only, when given).
    if (only && state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, getMSTime()) < 1500)
        return false;
    Aim const* chosen = nullptr;
    Creature* target = nullptr;
    for (Aim const& aim : aims)
        for (uint32 entry : aim.Creatures)
        {
            std::list<Creature*> candidates;
            if (only)
            {
                if (only->GetEntry() == entry)
                    candidates.push_back(only);
            }
            else
                bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && candidate->IsInWorld() && bot->InSamePhase(candidate)
                    && CreatureSpellHitCredits(candidate, aim.Spell->Id, uint32(aim.Objective->ObjectID))
                    && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && (!target || bot->GetDistance(candidate) < bot->GetDistance(target)))
                {
                    target = candidate;
                    chosen = &aim;
                }
        }
    if (!target && only)
        return false;
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "the item's action bar credits on a creature's spell hit, none is in range",
            Trinity::StringFormat("item {} spell {} objective {}", item->GetEntry(), aims.front().Spell->Id, aims.front().Objective->ID));
        return false;
    }

    // The bar's spell picks its targets itself (a cone in front of the caster: Catalog 372815, 30 degrees, 70 yd):
    // the bot closes to well inside the radius and line of sight, then faces the creature.
    float reach = chosen->Spell->GetMaxRange(true, bot);
    for (SpellEffectInfo const& effect : chosen->Spell->GetEffects())
        if (effect.IsEffect() && effect.HasRadius(SpellTargetIndex::TargetA))
            reach = std::max(reach, effect.CalcRadius(bot, SpellTargetIndex::TargetA).Max);
    reach = std::clamp(reach - 5.0f, BOT_QUEST_ITEM_RANGE, 25.0f);
    float const distance = bot->GetDistance(target);
    if (only && (distance > reach || !bot->IsWithinLOSInMap(target) || !bot->GetSpellHistory()->IsReady(chosen->Spell)))
        return false;       // the fight closes in or waits out the spell's cooldown; a later tick casts it
    if (distance > reach || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to aim the item's action bar spell " + std::to_string(chosen->Spell->Id) + " at it",
            std::to_string(uint32(distance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;
        WalkIntoAim(bot, state, target, reach);
        return true;
    }
    ResetItemUseApproach(state);

    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    state.LastItemUseMs = getMSTime();

    // The item's use puts the bar on the bot (the client's action bar swap). A bar the use applies at once has its
    // spell pressed in the same tick, before the creature it is aimed at can turn the bot's fight on it and die;
    // otherwise it is pressed on a later tick.
    if (!hasBar(chosen->Bar))
    {
        SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
        bool const barUp = result == SPELL_CAST_OK && hasBar(chosen->Bar);
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item_override_bar")
            .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("override", chosen->Bar.OverrideId)
            .UInt("objective", chosen->Objective->ID).UInt("cast_result", uint32(result)).Bool("bar_up", barUp)
            .Bool("in_fight", only != nullptr).Emit();
        // The bar goes when the bot moves, attacks or takes damage: its spell is pressed on the next tick, not after
        // the retry throttle.
        if (result == SPELL_CAST_OK)
            state.LastItemUseMs = 0;
        if (!barUp || !bot->GetSpellHistory()->IsReady(chosen->Spell) || bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
    }

    BotAI::FaceForAction(bot, target);
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    SpellCastResult const result = bot->CastSpell(target, chosen->Spell->Id, CastSpellExtraArgs(TRIGGERED_NONE));
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId,
        result == SPELL_CAST_OK ? (after != before ? "credited" : "cast") : "cast_failed")
        .Str("kind", "override_spell_aimed").UInt("spell", chosen->Spell->Id).UInt("override", chosen->Bar.OverrideId)
        .UInt("aura", chosen->Bar.AuraSpell).UInt("objective", chosen->Objective->ID).Int("cast_result", int32(result))
        .Real("yd", distance).Bool("in_fight", only != nullptr).Emit();

    // The bar stays until the client leaves it: once nothing of the quest is left for it, the bot leaves it too.
    std::vector<uint32> const entries = SpellConditionCreatureEntries(chosen->Spell);
    bool barNeeded = false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
            && bot->GetQuestObjectiveData(objective) < objective.Amount
            && std::ranges::any_of(entries, [&](uint32 entry)
                { return SpellHitCreditsEntry(entry, chosen->Spell->Id, uint32(objective.ObjectID)); }))
            barNeeded = true;
    if (!barNeeded)
        bot->RemoveAurasDueToSpell(chosen->Bar.AuraSpell);
    return true;
}

namespace
{
    /// \a spellInfo and the spells it triggers or forces (TRIGGER_SPELL, TRIGGER_MISSILE, FORCE_CAST), up to three links
    /// deep: the spells whose hit a creature may take from one cast of it.
    void CollectSpellHitChain(SpellInfo const* spellInfo, Difficulty difficulty, std::vector<SpellInfo const*>& chain, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3 || std::ranges::find(chain, spellInfo) != chain.end())
            return;
        chain.push_back(spellInfo);
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if ((effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE
                || effect.Effect == SPELL_EFFECT_FORCE_CAST) && effect.TriggerSpell)
                CollectSpellHitChain(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty), difficulty, chain, depth + 1);
    }
}

bool BotQuestMgr::CastOverrideSpellAtQuestCreature(Player* bot, State& state, Quest const* quest)
{
    if (!bot || !quest)
        return false;
    uint32 const questId = quest->GetQuestId();
    uint16 const slot = bot->FindQuestSlot(questId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;
    Difficulty const difficulty = bot->GetMap()->GetDifficultyID();

    // One bar spell, the open objective it credits, the creature entries whose hit credits it and the spell of the
    // chain that hit is.
    struct Aim
    {
        uint32 OverrideId = 0;
        uint32 AuraSpell = 0;
        SpellInfo const* Spell = nullptr;
        QuestObjective const* Objective = nullptr;
        std::vector<std::pair<uint32, uint32>> Creatures;   // entry, hit spell
    };
    std::vector<Aim> aims;
    for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        if (!data)
            continue;
        for (uint32 barSpell : data->Spells)
        {
            SpellInfo const* barInfo = barSpell ? sSpellMgr->GetSpellInfo(barSpell, difficulty) : nullptr;
            if (!barInfo)
                continue;
            std::vector<SpellInfo const*> chain;
            CollectSpellHitChain(barInfo, difficulty, chain);
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || objective.StorageIndex < 0
                    || bot->IsQuestObjectiveComplete(slot, quest, objective) || !bot->IsQuestObjectiveCompletable(slot, quest, objective))
                    continue;
                Aim aim{ uint32(aurEff->GetMiscValue()), aurEff->GetId(), barInfo, &objective, {} };
                for (SpellInfo const* hit : chain)
                {
                    std::vector<uint32> entries = SpellConditionCreatureEntries(hit);
                    if (std::ranges::find(entries, uint32(objective.ObjectID)) == entries.end())
                        entries.push_back(uint32(objective.ObjectID));
                    for (uint32 entry : entries)
                        if (SpellHitCreditsEntry(entry, hit->Id, uint32(objective.ObjectID)))
                            aim.Creatures.emplace_back(entry, hit->Id);
                }
                if (!aim.Creatures.empty())
                    aims.push_back(std::move(aim));
            }
        }
    }
    if (aims.empty())
        return false;

    // The cast in flight, and the moment after it while its missile flies and the credit lands.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;

    Aim const* chosen = nullptr;
    Creature* target = nullptr;
    for (Aim const& aim : aims)
        for (auto const& [entry, hitSpell] : aim.Creatures)
        {
            std::list<Creature*> candidates;
            bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && candidate->IsInWorld() && bot->InSamePhase(candidate)
                    && CreatureSpellHitCredits(candidate, hitSpell, uint32(aim.Objective->ObjectID))
                    && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && (!target || bot->GetDistance(candidate) < bot->GetDistance(target)))
                {
                    target = candidate;
                    chosen = &aim;
                }
        }
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "the override bar's spell credits on a creature's spell hit, none is in range",
            Trinity::StringFormat("spell {} objective {}", aims.front().Spell->Id, aims.front().Objective->ID));
        return false;
    }

    float const reach = std::clamp(chosen->Spell->GetMaxRange(false, bot) - 5.0f, BOT_QUEST_ITEM_RANGE, 25.0f);
    float const distance = bot->GetDistance(target);
    if (distance > reach || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to aim the override bar's spell " + std::to_string(chosen->Spell->Id) + " at it",
            std::to_string(uint32(distance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;
        WalkIntoAim(bot, state, target, reach);
        return true;
    }
    ResetItemUseApproach(state);

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    state.HasMoveTarget = false;
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (!bot->GetSpellHistory()->IsReady(chosen->Spell))
        return true;
    state.LastItemUseMs = now;

    BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets targets = ItemSpellTargetsAt(bot, chosen->Spell, target, /*unitByDefault*/ true, destYd);
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    SpellCastResult const result = bot->CastSpell(CastSpellTargetArg(std::move(targets)), chosen->Spell->Id, CastSpellExtraArgs(TRIGGERED_NONE));
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId,
        result == SPELL_CAST_OK ? (after != before ? "credited" : "cast") : "cast_failed")
        .Str("kind", "override_spell_aimed").UInt("spell", chosen->Spell->Id).UInt("override", chosen->OverrideId)
        .UInt("aura", chosen->AuraSpell).UInt("objective", chosen->Objective->ID).Int("cast_result", int32(result))
        .Real("yd", distance).Real("dest_yd", destYd).Emit();
    return true;
}

bool BotQuestMgr::TryUseQuestItemOnObjective(Player* bot, State& state, uint32 questId, uint32 guideItemId)
{
    if (!bot || !questId)
        return false;

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE
        || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        return false;

    // While the item's cast/channel is in flight, wait it out instead of
    // starting another one (the extinguisher channels for 5 seconds).
    if (BotTravelMgr::WaitsOutCast(bot))
        return true;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    // Throttle failed attempts so a bad cast (line of sight, cooldown, ...)
    // does not fire the item every action tick.
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && now - state.LastItemUseMs < 1500)
        return true;

    // The guide's item first; then any carried item that is *this quest's* (see
    // IsQuestItemForQuest). An unrelated quest item must not be used: it credits nothing and, by
    // reporting "busy", keeps the step looping until its watchdog fires.
    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId || !IsQuestItemForQuest(item, spellId, quest, guideItemId))
        return false;
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
    {
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;       // the spell's reagents (7 x 48106) are still being collected
        // A spell that needs a spell focus is refused outside its radius: a guide point is a few yards off the object.
        constexpr float ITEM_FOCUS_SEARCH_RANGE = 60.0f;
        constexpr float ITEM_FOCUS_MARGIN = 3.0f;
        if (GameObject* const focus = useInfo->RequiresSpellFocus
                ? NearestSpellFocusObject(bot, useInfo->RequiresSpellFocus, ITEM_FOCUS_SEARCH_RANGE) : nullptr)
            if (!focus->IsWithinDist(bot, std::max(1.0f, float(focus->GetGOInfo()->GetSpellFocusRadius()) - ITEM_FOCUS_MARGIN)))
            {
                WalkToTarget(bot, state, focus->GetPositionX(), focus->GetPositionY(), focus->GetPositionZ());
                return true;
            }
    }

    // The item is aimed only at an objective it serves. A spell that credits an objective
    // through its own effect serves that objective alone - and once it is full the item is not used
    // at all (191763's disguise, KILL_CREDIT 187351, was cast 180 times at Matriarch Avethyra, the
    // quest's *kill* objective). A guide item (`##id` on a bound row) serves the row's `|q` pairs.
    std::vector<uint32> served;
    bool selfCast = false;
    GetItemCreditedObjectives(spellId, GetQuestItemCastSpell(item, spellId), quest, served, selfCast);
    if (!served.empty())
    {
        QuestObjective const* open = nullptr;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (std::find(served.begin(), served.end(), objective.ID) != served.end()
                && (objective.StorageIndex < 0
                    ? !bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective.ID)
                    : bot->GetQuestObjectiveData(objective) < objective.Amount))
            {
                open = &objective;
                break;
            }
        // A credit on the caster that lands only when the spell hits its explicit unit target (Ruby Spear 372533:
        // KILL_CREDIT 195126 on the caster, its auras on TARGET_UNIT_TARGET_ENEMY) is not a self-cast: the item is
        // aimed at the creatures it is for.
        SpellInfo const* aimInfo = selfCast ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (aimInfo && (aimInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return UseCreditItemOnQuestCreature(bot, state, quest, item, spellId, aimInfo, served, open != nullptr);

        if (!open)
            return false;       // what the item credits is full: nothing to use it for

        if (selfCast)
        {
            // The credit lands on the caster: no target to aim at. One cast per retry window - a
            // credit that did not land (sequenced behind another objective) is not spammed.
            if (state.ItemSelfCastMs && getMSTimeDiff(state.ItemSelfCastMs, now) < ITEM_SELF_CREDIT_RETRY_MS)
                return true;
            state.LastItemUseMs = now;
            state.ItemSelfCastMs = now;
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).UInt("objective", open->ID).UInt("objective_entry", open->ObjectID).Emit();
            return true;
        }
    }
    else if (guideItemId && item->GetEntry() == guideItemId && state.Route && state.Step < state.Route->Steps.size()
        && state.Route->Steps[state.Step].Bound)
    {
        BotGuideStep const& row = state.Route->Steps[state.Step];
        auto const addPair = [&](uint32 pairQuest, int32 index)
        {
            auto const& objs = quest->GetObjectives();
            if (pairQuest == questId && index >= 1 && size_t(index) <= objs.size())
                served.push_back(objs[size_t(index - 1)].ID);     // Zygor's 1-based objective index
        };
        if (row.QuestId)
            addPair(row.QuestId, row.ObjectiveIndex);
        for (BotGuideStepCondition const& c : row.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::ObjectiveRemaining
                && c.HasArg1 && c.HasArg2)
                addPair(uint32(c.Arg1), c.Arg2);

        // A row's open ITEM objective counting another item than the guide's is that item's source: the use yields
        // it (a bag searched for the tool the quest counts). A spell that takes no unit or gameobject target is cast
        // on the bot itself, once per retry window.
        SpellInfo const* yieldInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        auto const yields = std::ranges::find_if(served, [&](uint32 objectiveId)
        {
            QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId);
            return objective && objective->Type == QUEST_OBJECTIVE_ITEM && uint32(objective->ObjectID) != item->GetEntry()
                && !IsGuideQuestObjectiveDone(bot, questId, *objective);
        });
        // A spell that only lets its caster breathe and swim yields nothing: it is drunk while its aura is down, and
        // the row goes on to the rows that collect the objective's item.
        bool const swimBuff = yieldInfo && IsSwimBuffOnly(yieldInfo);
        if (swimBuff && bot->HasAura(spellId))
            return false;
        if (yields != served.end() && yieldInfo
            && !(yieldInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_GAMEOBJECT_MASK)))
        {
            if (state.ItemSelfCastMs && getMSTimeDiff(state.ItemSelfCastMs, now) < ITEM_SELF_CREDIT_RETRY_MS)
                return true;
            state.LastItemUseMs = now;
            state.ItemSelfCastMs = now;
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->StopMoving();
            SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
            QuestObjective const* yielded = sObjectMgr->GetQuestObjective(*yields);
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_yield").UInt("item", item->GetEntry())
                .UInt("spell", spellId).UInt("cast_result", uint32(result)).UInt("objective", *yields)
                .UInt("objective_entry", yielded ? uint32(yielded->ObjectID) : 0u).Emit();
            return true;
        }
    }

    // The item's use swaps in an action bar whose spell credits on the hit of a creature (Catalog on a Proto-Dragon
    // Egg): the bar's spell is aimed at that creature.
    if (UseOverrideBarOnQuestCreature(bot, state, quest, item, spellId, served))
        return true;

    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
            continue;
        if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
            continue;
        if (!served.empty() && std::find(served.begin(), served.end(), objective.ID) == served.end())
            continue;

        // A creature the walk could not bring into the item's reach this step (ItemUseApproachStalled) is not picked again.
        WorldObject* target = nullptr;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
        {
            SyncItemUseStreak(state);
            target = FindNearestOfEntriesExcept(bot, { uint32(objective.ObjectID) }, BOT_QUEST_ITEM_SEARCH_RANGE, nullptr,
                &state.ItemUseUnreachable);
        }
        else
            target = bot->FindNearestGameObject(objective.ObjectID, BOT_QUEST_ITEM_SEARCH_RANGE);

        if (!target)
            continue;

        // A spell aimed at a unit (Throw Rake 375570 at a Ripened Dragonfruit on a tree) is cast from its own range:
        // the creature of the entry in that range and in line of sight is the target, nearest first; with none, the
        // walk below closes on the nearest one. A creature up in a tree is never within the 4 yd walk reach. "In that
        // range" is the bot's own distance measure, the one the reach test below uses; the grid search counts the
        // creature's size, so a large creature found by it can stand outside that range. A creature above the bot (a
        // flyer over the floor the walk ends on) within that range horizontally is in reach up to the spell's own range.
        float unitReach = 0.0f;
        float unitSpellReach = 0.0f;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
            if (SpellInfo const* aimInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                aimInfo && (aimInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            {
                unitSpellReach = aimInfo->GetMaxRange(false, bot) - 4.0f;
                unitReach = std::min(BOT_QUEST_ITEM_UNIT_REACH_MAX, unitSpellReach);
            }
        auto const inUnitReach = [&](WorldObject const* object)
        {
            float const distance = bot->GetDistance(object);
            return (distance <= unitReach || (bot->GetExactDist2d(object) <= unitReach && distance <= unitSpellReach))
                && bot->IsWithinLOSInMap(object);
        };
        if (unitReach > BOT_QUEST_ITEM_RANGE)
        {
            std::list<Creature*> candidates;
            bot->GetCreatureListWithEntryInGrid(candidates, uint32(objective.ObjectID), std::max(unitReach, unitSpellReach));
            Creature* aimed = nullptr;
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && bot->InSamePhase(candidate) && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && inUnitReach(candidate) && (!aimed || bot->GetDistance(candidate) < bot->GetDistance(aimed)))
                    aimed = candidate;
            if (aimed)
                target = aimed;
        }

        // A spell that picks its target itself by entry (TARGET_UNIT_NEARBY_ENTRY, no explicit unit target:
        // Signal Flare 77488 on the Frostmane Retreat bunnies) searches the caster's max range in 3D
        // (Spell::SelectImplicitNearbyTargets), so the bot stops walking once the target is inside that range less a
        // margin and in line of sight - a bunny floating 16 yd over the walkable ground is never within 4 yd.
        float itemReach = BOT_QUEST_ITEM_RANGE;
        if (SpellInfo const* reachInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        {
            bool nearbyEntry = false;
            for (SpellEffectInfo const& effect : reachInfo->GetEffects())
                if (effect.IsEffect() && effect.TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY)
                    nearbyEntry = true;
            if (nearbyEntry && !(reachInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            {
                float const maxRange = reachInfo->GetMaxRange(false, bot);
                if (maxRange > 0.0f)
                    itemReach = std::max(BOT_QUEST_ITEM_RANGE, maxRange - 4.0f);
            }
        }
        bool const inItemReach = unitReach > itemReach ? inUnitReach(target)
            : bot->GetDistance(target) <= itemReach && (itemReach <= BOT_QUEST_ITEM_RANGE || bot->IsWithinLOSInMap(target));
        if (!inItemReach)
        {
            // The item's spell range (200 yd for the extinguisher) is longer
            // than the walk distance, but closing in keeps the bot in line of
            // sight and lets it reach targets outside the search radius.
            Creature* const creature = target->ToCreature();
            if (creature && ItemUseApproachStalled(bot, state, creature, questId))
                return true;        // the next tick picks another one
            if (creature)
                GoToUseTarget(bot, state, creature);
            else
                WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return true;
        }

        state.LastItemUseMs = now;

        // Stop inside the item's range instead of walking onto the target; the
        // extinguisher's channel must not keep dragging the bot into the fire.
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
        BotAI::FaceForAction(bot, target);

        // A mounted player cannot cast the item's on-use spell (mounted bots were
        // refused every quest item with SPELL_FAILED_NOT_MOUNTED), so step off the
        // mount first.
        if (HoldForLanding(bot, state))
            return true;    // no dismount in the air: wait for the landing
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);

        uint32 const castSpell = GetQuestItemCastSpell(item, spellId);

        if (castSpell != spellId)
        {
            // Periodic-trigger wrapper: the triggered spell is the "point and
            // shoot" hit the objective's SmartAI reacts to, so cast it at the
            // target directly (the wrapper only ever targets the caster).
            SpellCastResult const result = bot->CastSpell(target, castSpell);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item_cast")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_spell", castSpell).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
        }
        else
        {
            SpellCastTargets targets;
            if (target->IsCreature())
                targets.SetUnitTarget(target->ToUnit());
            else if (target->IsGameObject())
                targets.SetGOTarget(target->ToGameObject());

            SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
            NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target, result);
        }
        return true;
    }

    // The guide's own `use` step, on the item the quest *hands out*, with nothing left to point
    // it at: the on-use spell is then the quest's own action and it acts on its caster. Quest
    // 26746 "A Nose for This Sort of Thing" hands the bot 58165 "Lashtail Raptor Egg Fragment" at
    // accept (quest_template.StartItem + quest_template_addon.ProvidedItemCount 1, so
    // Player::GiveQuestSourceItem puts it in the bags) and using it summons the Lashtail Hatchling
    // (spell 79648 -> creature 42736), whose dig is what creates the Tkashi Fetish (60291, spell
    // 82324) the quest's ITEM objective collects eight of. The loop above found no
    // monster/gameobject objective - the remaining objective is an ITEM one - so before this
    // branch the step never used the item and the objective stayed at 0 forever.
    //
    // The item is the world's deliverer in three shapes, and the gates below are the tests that
    // tell them apart from a quest the world *can* deliver (which must keep its existing path - the
    // `use` step would otherwise stay on this branch forever):
    //  * the objective item has no drop source at all (neither loot table names it). 26746's
    //    Tkashi Fetish is created by the summoned hatchling's own script, and quest 26730
    //    "You Can Take the Murloc Out of the Ocean..." - whose provided Telling-Sphere summons
    //    Emerine but whose 60274 Sea Salt is a real drop - keeps its existing path;
    //  * every creature its loot tables name has no spawn anywhere (ItemSourceCreaturesAreUnspawned):
    //    26731's Heart of Naias (23681) is the loot of Naias (17207), whom the *Gift of Naias*
    //    (23680, the quest's own provided item) summons through its on-use spell's
    //    `SPELL_EFFECT_SEND_EVENT` -> `event_scripts` 10554 `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`.
    //    Nothing else can place him, so the hunt loop above only ever walks to the guide point and
    //    times out (the `objective_no_credit` rows at 21 live hits);
    //  * an incomplete MONSTER objective no kill can deliver (MonsterObjectiveIsUndeliverable):
    //    26674's 315 Stalvan Mistmantle is credited by the Mistmantle Family Ring's own use
    //    (`event_scripts` 25759 `SCRIPT_COMMAND_KILL_CREDIT`), and the ring (59363) is the quest's
    //    provided item; the guide's `use the Mistmantle Family Ring##59363` step is the client's
    //    own instruction for it;
    // and the last one is the same as it was: the item belongs on an interaction target when
    // there is one, which the loop above already tried - *unless* that MONSTER objective cannot
    // be delivered at all (no spawn anywhere, nothing credits it), because then there is no
    // target left to point the item at and the client's own `use` is the summon or the credit.
    // The step stays on this path until the objective is credited, exactly like the extinguisher's
    // "one use per fire" path (`HasIncompleteQuestItemObjective`).
    if (guideItemId && item->GetEntry() == guideItemId && quest->GetSrcItemId() == item->GetEntry())
    {
        uint32 objectiveItemId = 0;

        // An ITEM objective the world cannot drop for this bot: the item is in no loot table at
        // all, or every creature that loots it has no spawn anywhere (a summoned/missing dropper).
        bool const unreachableItemObjective = FindIncompleteItemObjective(bot, questId, objectiveItemId)
            && GetItemSourceGameObjects(objectiveItemId).empty()
            && ItemSourceCreaturesAreUnspawned(objectiveItemId);

        // A MONSTER objective the world cannot deliver: the item's own use is the summon or the
        // credit the client's data spells for it (`event_scripts`: the ring, the Gift of Naias).
        std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
        bool const unreachableMonsterObjective = !undeliverable.empty();

        if (!unreachableMonsterObjective && HasIncompleteInteractionObjective(bot, questId))
            return false;   // the item belongs on that (reachable) target, which the loop above tried

        // The item's spell names the creatures it works on (its conditions): the item belongs on them, through
        // UseItemAtSpellTargetCreature, and a cast on its caster only makes the objective item from nothing.
        if (unreachableItemObjective && !SpellConditionCreatureEntries(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE)).empty())
            return false;

        if (unreachableItemObjective || unreachableMonsterObjective)
        {
            // One use per step entry. The summon the spell starts needs a tick to appear and the
            // credit is the following kill/collect step's business (the guide pairs them: 26731's
            // `use` is followed by its `kill Naias`/`collect Heart of Naias`), so the step is done
            // once the item has been used - casting it every action tick would only pile up
            // summons (the Gift of Naias' event spawns Naias with a 50-minute despawn).
            if (state.ItemUseSelfStep == state.Step)
            {
                Advance(bot, state);
                return true;
            }

            // A step that names a point is used at that point: what the use summons or credits is around it (the
            // corpse whose spirit a totem calls), so a use from wherever the bot stands - its revive spot - is
            // wasted and would spend the step's one use. The bot walks there first.
            if (state.Route && state.Step < state.Route->Steps.size())
            {
                BotGuideStep const& row = state.Route->Steps[state.Step];
                float x = 0.0f, y = 0.0f, z = 0.0f;
                if (row.HasCoordinate() && (!row.HasMapId || row.MapId == bot->GetMapId())
                    && sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z) && bot->GetExactDist2d(x, y) > BOT_QUEST_ITEM_SELF_POINT_RANGE)
                {
                    WalkToTarget(bot, state, x, y, z);
                    return true;
                }
                // The walk's spline is still running on arrival: a cast now fails while moving.
                if (bot->isMoving() || !bot->movespline->Finalized())
                {
                    bot->StopMoving();
                    return true;
                }
            }

            state.LastItemUseMs = now;
            state.ItemUseSelfStep = state.Step;

            // A mounted player cannot cast the item's on-use spell (see the note on the target
            // path above), so step off the mount first.
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);

            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).Str("why", unreachableMonsterObjective ? "monster_objective_not_in_world" : "objective_item_no_source")
                .Str("detail", unreachableMonsterObjective ? undeliverable : std::to_string(objectiveItemId)).Emit();
            return true;
        }
    }

    return false;
}

namespace BotQuestDetail
{
    /// Appends to \a credits the SMART_ACTION_CALL_KILLEDMONSTER entries of the row \a start and of the rows along its
    /// link chain, without repeats.
    void AppendSaiLinkCredits(SmartAIEventList const& events, SmartScriptHolder const& start, std::vector<uint32>& credits)
    {
        SmartScriptHolder const* row = &start;
        for (uint32 hop = 0; row && hop < 8; ++hop)
        {
            if (row->action.type == SMART_ACTION_CALL_KILLEDMONSTER && row->action.killedMonster.creature
                && std::find(credits.begin(), credits.end(), row->action.killedMonster.creature) == credits.end())
                credits.push_back(row->action.killedMonster.creature);
            uint32 const link = row->link;
            auto const next = link ? std::find_if(events.begin(), events.end(),
                [link](SmartScriptHolder const& e) { return e.event_id == link; }) : events.end();
            row = next == events.end() ? nullptr : &*next;
        }
    }

    /// Appends to \a credits the kill-credit entries of the spells the row \a start and the rows along its link chain cast
    /// (SMART_ACTION_CAST, SMART_ACTION_SELF_CAST, SMART_ACTION_INVOKER_CAST), without repeats.
    void AppendSaiLinkCastCredits(SmartAIEventList const& events, SmartScriptHolder const& start, std::vector<uint32>& credits)
    {
        SmartScriptHolder const* row = &start;
        for (uint32 hop = 0; row && hop < 8; ++hop)
        {
            if (row->action.type == SMART_ACTION_CAST || row->action.type == SMART_ACTION_SELF_CAST
                || row->action.type == SMART_ACTION_INVOKER_CAST)
                if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(row->action.cast.spell, DIFFICULTY_NONE))
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0
                            && std::find(credits.begin(), credits.end(), uint32(effect.MiscValue)) == credits.end())
                            credits.push_back(uint32(effect.MiscValue));
            uint32 const link = row->link;
            auto const next = link ? std::find_if(events.begin(), events.end(),
                [link](SmartScriptHolder const& e) { return e.event_id == link; }) : events.end();
            row = next == events.end() ? nullptr : &*next;
        }
    }

    /// The credit entries a spell gives through the creatures it hits: the creatures its effects' implicit-target
    /// conditions name (SpellConditionCreatureEntries) whose SmartAI has a SMART_EVENT_SPELLHIT row for the spell
    /// ending in SMART_ACTION_CALL_KILLEDMONSTER, directly or through its link chain. A goober whose use spell is a
    /// dummy aimed at a nearby creature credits that way: the creature's own script gives the kill credit.
    std::vector<uint32> SpellTargetSaiCreditEntries(uint32 spellId)
    {
        std::vector<uint32> credits;
        SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            return credits;
        for (uint32 entry : SpellConditionCreatureEntries(spellInfo))
        {
            CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
            if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
                continue;
            SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
            for (SmartScriptHolder const& holder : events)
            {
                if (holder.event.type != SMART_EVENT_SPELLHIT || (holder.event.spellHit.spell && holder.event.spellHit.spell != spellId))
                    continue;
                AppendSaiLinkCredits(events, holder, credits);
            }
        }
        return credits;
    }
}
