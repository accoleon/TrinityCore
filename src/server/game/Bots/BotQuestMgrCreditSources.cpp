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
// BotQuestMgr: what the world data says credits a quest - loot, kill, gossip, spell click and script sources, and the
// objectives nothing credits.

#include "BotDb.h"
#include "BotGuideCondition.h"
#include "GitRevision.h"
#include "GridNotifiersImpl.h"
#include "BotQuestMgr.h"
#include "BotPerf.h"
#include "Creature.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "CriteriaHandler.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "MoveSplineInit.h"
#include "PhasingHandler.h"
#include "PreyHuntMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <map>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrTravelShared.h"

using namespace BotQuestDetail;

namespace
{
    BotEvent InteractEvBot(char const* type, Player const* bot, uint32 entry, ObjectGuid guid, uint32 questId, char const* result)
    {
        BotEvent ev = GuideEvBot("interact", type, bot);
        ev.UInt("entry", entry).Str("guid", guid.ToString()).UInt("quest", questId).Str("result", result);
        return ev;
    }

    /// The `creature` spawn table of \a entry, grouped by entry once from the
    /// ObjectMgr's in-memory spawn store (no per-entry `WorldDatabase.Query` under a mutex). The whole index is built on
    /// the first call (function-static init, thread-safe) with each entry's spawns
    /// in spawn-id order, and is immutable afterwards, so a reader outside any lock
    /// holds a stable reference. `BotQuestMgr::FindCreatureSpawn` and the engagement
    /// gate share it.
    std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const& GetCreatureSpawnIndex()
    {
        static std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::vector<CreatureData const*> all;
            all.reserve(sObjectMgr->GetAllCreatureData().size());
            for (auto const& pair : sObjectMgr->GetAllCreatureData())
                all.push_back(&pair.second);
            std::sort(all.begin(), all.end(), [](CreatureData const* a, CreatureData const* b) { return a->spawnId < b->spawnId; });

            std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> built;
            for (CreatureData const* data : all)
                built[data->id].push_back({ data->mapId, data->spawnPoint.GetPositionX(),
                    data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ(), data->spawnId });
            for (auto& [entry, spawns] : built)
                spawns.shrink_to_fit();

            BotEvent("Debug", "startup", "creature_spawn_index").By("framework").UInt("spawns", all.size()).UInt("entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
    std::vector<BotCreatureSpawnPoint> const& GetCreatureSpawnPoints(uint32 entry)
    {
        static std::vector<BotCreatureSpawnPoint> const empty;
        auto const& index = GetCreatureSpawnIndex();
        auto itr = index.find(entry);
        return itr != index.end() ? itr->second : empty;
    }

    /// The on-use spell of an item (the first ON_USE effect with a valid
    /// SpellInfo), or 0 when the item has none.
    uint32 GetItemOnUseSpell(Item* item)
    {
        if (!item)
            return 0;

        for (ItemEffectEntry const* effect : item->GetEffects())
        {
            if (effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE)
                continue;
            if (!sSpellMgr->GetSpellInfo(effect->SpellID, DIFFICULTY_NONE))
                continue;
            return uint32(effect->SpellID);
        }

        return 0;
    }

    /// Find a usable quest item in the bot's bags: a QUEST-class item with an
    /// on-use spell. Quest givers hand these out for interaction objectives
    /// (Milly's Fire Extinguisher, quest 26391). The compiled route's `use`
    /// steps name the item but do not carry its id, so the controller infers it
    /// from the inventory.
    /// The item to use on a quest objective. A guide `use` step names the item it
    /// wants (`use the Milly's Fire Extinguisher##58362`), so that entry wins; the
    /// inventory scan stays as the fallback for steps that carry no id.
    Item* FindUsableQuestItem(Player* bot, uint32 preferredItemId /*= 0*/)
    {
        if (!bot)
            return nullptr;

        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item)
                return ItemSearchCallbackResult::Continue;

            if (preferredItemId && item->GetEntry() != preferredItemId)
                return ItemSearchCallbackResult::Continue;

            // The item the guide names is used whatever its class (a consumable whose on-use spell grinds it into
            // the objective item); the inventory scan without one keeps to QUEST-class items.
            ItemTemplate const* proto = item->GetTemplate();
            if (!proto || (!preferredItemId && proto->GetClass() != ITEM_CLASS_QUEST))
                return ItemSearchCallbackResult::Continue;

            if (!GetItemOnUseSpell(item))
                return ItemSearchCallbackResult::Continue;

            found = item;
            return ItemSearchCallbackResult::Continue;
        });

        return found;
    }

    /// True when the bot lacks a reagent item of the spell (Spell::CheckCast refuses
    /// SPELL_FAILED_REAGENTS), as 67402 consumes 7 x 48106. The use waits for the collect to deliver them.
    bool SpellReagentsMissing(Player* bot, Item* castItem, SpellInfo const* spellInfo)
    {
        for (uint32 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (spellInfo->Reagent[i] <= 0)
                continue;
            uint32 count = spellInfo->ReagentCount[i];
            // Spell::CheckCast: the cast item is used up by the cast and does not count as its own reagent.
            if (castItem && castItem->GetEntry() == uint32(spellInfo->Reagent[i]))
                for (ItemEffectEntry const* itemEffect : castItem->GetEffects())
                    if (itemEffect->Charges < 0 && abs(castItem->GetSpellCharges(itemEffect)) < 2)
                    {
                        ++count;
                        break;
                    }
            if (!bot->HasItemCount(uint32(spellInfo->Reagent[i]), count))
                return true;
        }
        return false;
    }

    uint32 GetQuestItemMaking(Quest const* quest, uint32 itemId)
    {
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM || objective.ObjectID <= 0 || uint32(objective.ObjectID) == itemId)
                continue;
            ItemTemplate const* const part = sObjectMgr->GetItemTemplate(uint32(objective.ObjectID));
            if (part && std::ranges::any_of(part->Effects, [itemId](ItemEffectEntry const* use)
            {
                SpellInfo const* const spellInfo = use->TriggerType == ITEM_SPELLTRIGGER_ON_USE
                    ? sSpellMgr->GetSpellInfo(uint32(use->SpellID), DIFFICULTY_NONE) : nullptr;
                return spellInfo && std::ranges::any_of(spellInfo->GetEffects(), [itemId](SpellEffectInfo const& effect)
                    { return effect.IsEffect(SPELL_EFFECT_CREATE_ITEM) && uint32(effect.ItemType) == itemId; });
            }))
                return part->GetId();
        }
        return 0;
    }

    /// True when \a item is *this quest's* item. A bot carries quest items of several quests at
    /// once, and an unrelated one used on an objective does nothing while making the controller
    /// believe it is busy (all vanilla quest items look alike: ITEM_CLASS_QUEST with an on-use
    /// spell), so the item path must be able to tell them apart:
    ///  * the guide named it for the step (`use the Milly's Fire Extinguisher##58362`),
    ///  * the item *starts* this quest,
    ///  * its on-use spell credits or summons one of the quest's objectives - the exact shape of
    ///    "use the item on the objective" (the extinguisher's spray targets the fire trigger, whose
    ///    entry is the objective).
    bool IsQuestItemForQuest(Item* item, uint32 onUseSpell, Quest const* quest, uint32 guideItemId)
    {
        if (!item || !onUseSpell || !quest)
            return false;

        if (guideItemId && item->GetEntry() == guideItemId)
            return true;

        if (ItemTemplate const* proto = item->GetTemplate())
            if (proto->GetStartQuest() == quest->GetQuestId())
                return true;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A spell carries only the effect slots its data has (`SpellInfo::GetEffect` asserts
            // when indexed past them), so the list is walked, not MAX_SPELL_EFFECTS.
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                        if (uint32(effect.MiscValue) == uint32(objective.ObjectID))
                            return true;
                        break;
                    default:
                        break;
                }
            }
        }

        return false;
    }

    /// Sum of all stored objective values for \a questId. Used only as a
    /// monotonic "is this objective still moving forward?" signal.
    int32 GetQuestObjectiveTotal(Player* bot, uint32 questId)
    {
        if (!bot || !questId)
            return 0;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return 0;

        int32 total = 0;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not trackable: its slot data is not stored
            // (`QuestObjective::IsStoringValue` is false) and reading it logs a core ERROR, so it
            // is skipped here - the core computes the bar from the objectives flagged
            // PART_OF_PROGRESS_BAR, which are counted themselves.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
                continue;

            total += bot->GetQuestObjectiveData(objective);
        }

        return total;
    }
}

namespace
{
    /// True when `prevId` is a prerequisite \a bot can never be offered at all: its own race/class
    /// mask excludes the bot. Such a prerequisite is unsatisfiable for this bot, so a quest behind it
    /// is another race's or class's variant of the flattened guide group - a correct skip, not a
    /// quest-data defect.
    bool PrerequisiteNeverOfferedToBot(Player* bot, uint32 prevId)
    {
        Quest const* prevQuest = sObjectMgr->GetQuestTemplate(prevId);
        if (!prevQuest)
            return false;

        if (uint32 const reqClass = prevQuest->GetAllowableClasses(); reqClass && !(reqClass & bot->GetClassMask()))
            return true;

        return !prevQuest->GetAllowableRaces().HasRace(bot->GetRace());
    }

    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered and that every
    /// unsatisfied link between them waits on, or 0. Walks the chain while each link is unsatisfied:
    /// a satisfied link ends it (0), so does a link the bot can be offered whose own chain is clear.
    /// Quest 27184 waits on 27183, which waits on the Horde-only 27182: for an Alliance bot 27184 is
    /// as much another side's variant as 27183 is.
    uint32 NeverOfferedPrevChainHead(Player* bot, Quest const* quest)
    {
        std::set<uint32> seen;
        for (Quest const* link = quest; link; )
        {
            int32 const prev = link->GetPrevQuestId();
            if (!prev)
                return 0;

            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (satisfied)
                return 0;
            if (PrerequisiteNeverOfferedToBot(bot, prevId))
                return prevId;
            if (!seen.insert(prevId).second)
                return 0;

            link = sObjectMgr->GetQuestTemplate(prevId);
        }

        return 0;
    }

    /// True when \a memberId, a quest of some dependent previous quest set, can never be offered to
    /// \a bot: its own race/class mask excludes the bot or its `PrevQuestID` chain reaches such a quest.
    bool DependentMemberNeverOffered(Player* bot, uint32 memberId)
    {
        if (PrerequisiteNeverOfferedToBot(bot, memberId))
            return true;

        Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
        return member && NeverOfferedPrevChainHead(bot, member) != 0;
    }

    /// The first member of \a quest's unsatisfied `DependentPreviousQuests` set (the quests whose
    /// `NextQuestID` is \a quest) when every member can never be offered to \a bot, or 0 (set
    /// satisfied, empty, or some member reachable). Such a quest is another race's or class's variant.
    uint32 DependentSetNeverOfferedHead(Player* bot, Quest const* quest)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
            if (!DependentMemberNeverOffered(bot, memberId))
                return 0;

        return quest->DependentPreviousQuests.front();
    }
}

namespace BotQuestDetail
{
    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered, or, when that
    /// walk finds none, the first member of its dependent previous quest set when every member is
    /// never offered (`DependentSetNeverOfferedHead`), or 0.
    uint32 NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest)
    {
        if (uint32 const head = NeverOfferedPrevChainHead(bot, quest))
            return head;

        return DependentSetNeverOfferedHead(bot, quest);
    }
}

namespace
{
    /// True when \a route has a step of \a questId at an index below \a beforeStep.
    bool RouteHasStepOf(BotGuideRoute const* route, uint32 questId, uint32 beforeStep)
    {
        if (!route)
            return false;

        uint32 const end = std::min<uint32>(beforeStep, uint32(route->Steps.size()));
        for (uint32 i = 0; i < end; ++i)
            if (route->Steps[i].QuestId == questId)
                return true;

        return false;
    }
}

namespace BotQuestDetail
{
    /// The member of \a quest's `DependentPreviousQuests` that blocks it for \a bot, or 0 when the set is
    /// satisfied or no member can ever be offered. The core wants one member rewarded and, for a member in
    /// a negative (each-from-all) exclusive group, every member of that group rewarded. Returns the first
    /// unrewarded member of an incomplete group (one on the log preferred); otherwise the best candidate
    /// the bot can be offered: COMPLETE, INCOMPLETE, a NONE one it can take now, then any other. With a
    /// \a route, a member that has a step of the route below \a beforeStep ranks above every member that
    /// has none: any one member opens the quest, and only a member with such a step is one the route can
    /// walk back to (`RewindToPrerequisite`) or walks the bot through (`OpeningPrerequisiteBlock`).
    uint32 GetBlockingDependentPrevious(Player* bot, Quest const* quest, BotGuideRoute const* route /*= nullptr*/,
        uint32 beforeStep /*= UINT32_MAX*/)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (!bot->IsQuestRewarded(memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member || member->GetExclusiveGroup() >= 0)
                continue;

            uint32 firstUnrewarded = 0;
            auto bounds = sObjectMgr->GetExclusiveQuestGroupBounds(member->GetExclusiveGroup());
            for (auto itr = bounds.first; itr != bounds.second; ++itr)
            {
                uint32 const other = itr->second;
                if (other == memberId || bot->IsQuestRewarded(other))
                    continue;
                if (bot->GetQuestStatus(other) != QUEST_STATUS_NONE)
                    return other;
                if (!firstUnrewarded)
                    firstUnrewarded = other;
            }
            if (firstUnrewarded)
                return firstUnrewarded;
        }

        uint32 best = 0;
        int rank = -1;
        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (DependentMemberNeverOffered(bot, memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member)
                continue;

            QuestStatus const status = bot->GetQuestStatus(memberId);
            int r = 0;
            if (status == QUEST_STATUS_COMPLETE)
                r = 3;
            else if (status == QUEST_STATUS_INCOMPLETE)
                r = 2;
            else if (status == QUEST_STATUS_NONE && bot->CanTakeQuest(member, false))
                r = 1;
            if (RouteHasStepOf(route, memberId, beforeStep))
                r += 4;
            if (r > rank)
            {
                rank = r;
                best = memberId;
            }
        }

        return best;
    }

    /// Is \a npcEntry listed as an *ender* of \a questId (`creature_questender`)?
    ///
    /// The reward and the turn-in may only be driven at the quest's own source: the
    /// core's handler validates `hasInvolvedQuest` against exactly these loaded
    /// relations, so a source without one is refused no matter what, and a source
    /// that cannot succeed must not be picked. \a npcEntry 0 is never an ender.
    bool IsQuestEnderCreature(uint32 questId, uint32 npcEntry)
    {
    if (!npcEntry)
        return false;

    for (auto const& entry : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        if (entry.second == npcEntry)
            return true;

    return false;
    }
    /// The quest \a quest is blocked on - its `PrevQuestID`, the breadcrumb target or a dependent
    /// previous quest (`NextQuestID`, `GetBlockingDependentPrevious`) that is not
    /// satisfied for \a bot - or 0 when none blocks it. Used both to classify an accept failure
    /// and to cascade a give-up to the successors of a quest this route abandoned. \a route and
    /// \a beforeStep pick among the dependent previous quests (`GetBlockingDependentPrevious`).
    uint32 GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route /*= nullptr*/,
        uint32 beforeStep /*= UINT32_MAX*/)
    {
        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);

            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                return prevId;
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                return targetId;
        }

        return GetBlockingDependentPrevious(bot, quest, route, beforeStep);
    }

    /// True when \a questId is still on the log and has an incomplete objective a
    /// quest item could be used on (a MONSTER or GAMEOBJECT objective). Whether
    /// the bot actually carries such an item is a separate question - see
    /// BotQuestMgr::HasIncompleteQuestItemObjective.
    bool HasIncompleteInteractionObjective(Player* bot, uint32 questId)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }

    /// The incomplete objectives of \a questId whose *type* the controller cannot
    /// credit at all, as human-readable text. Empty when every remaining
    /// objective is of a type it does handle (MONSTER, ITEM, GAMEOBJECT, TALKTO,
    /// AREATRIGGER, ...), i.e. when a step that burned its budget did so for
    /// another reason.
    ///
    /// GAMEOBJECT and TALKTO left this list when they got their handlers
    /// (CreditGameObjectObjective / CreditTalkToObjective): a step that reaches
    /// the gameobject/NPC and credits the objective is no longer a defect, so
    /// what remains here is the objective types with *no* handler at all.
    std::string DescribeUnhandledObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return std::string();

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not a bot-side gap and not readable either (see
            // GetQuestObjectiveTotal): the core fills it from the PART_OF_PROGRESS_BAR objectives.
            // It is reported only while the bar itself is short; a full bar leaves the unmet
            // non-bar objectives below to be named.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                uint16 const slot = bot->FindQuestSlot(questId);
                if (slot < MAX_QUEST_LOG_SIZE && !bot->IsQuestObjectiveProgressBarComplete(slot, quest))
                {
                    if (!result.empty())
                        result += "; ";
                    result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                        + " is not full: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR";
                }
                continue;
            }

            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            // Neither type below is a bot-side gap, so the detail states what the
            // *core* is waiting for instead of claiming "no handler": both are
            // credited by the core itself from the data underneath them, and the
            // ledger's job is to name which of those did not complete.
            if (objective.Type == QUEST_OBJECTIVE_CRITERIA_TREE)
            {
                // The tree's criteria are evaluated by CriteriaHandler (the bot's
                // own kills/loot/talk/explore advance them) and
                // QuestObjectiveCriteriaMgr::CompletedObjective then calls
                // Player::KillCreditCriteriaTreeObjective. Which criterion of the
                // tree is missing is what to look up in the client data.
                if (!result.empty())
                    result += "; ";
                result += "CRITERIA_TREE objective " + std::to_string(objective.ID)
                    + " (criteria tree " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core credits it from the tree, so a criterion of that tree did not complete (no bot-side credit path, by design)";
                continue;
            }

            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                // The bar is the core's own aggregate over the objectives flagged
                // QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR
                // (Player::IsQuestObjectiveProgressBarComplete, consulted by both the
                // credit path and CanCompleteQuest).
                if (!result.empty())
                    result += "; ";
                result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                    + " (OBJECTID " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR, so one of those did not complete (no bot-side credit path, by design)";
            }
        }

        return result;
    }
}

namespace
{
    // ---- in-memory reverse indexes over the loaded loot stores ----------
    //
    // No cache below runs a `WorldDatabase.Query` per key from a map thread under the
    // cache's mutex. The data is
    // already in memory (the LootStores, the ObjectMgr quest-item maps, the creature
    // templates), so each index is built whole, once, on first use (a function-
    // static initialiser: thread-safe, and the build happens before any cache mutex is
    // taken) and answers every later key without touching the database.
    //
    // The in-memory rows are the rows the loaders accepted: `LootStoreItem::IsValid`
    // drops a row with MinCount 0, a nonexistent item/currency, a zero chance
    // outside a group, a chance under 0.0001, MaxCount < MinCount, or a reference
    // with zero chance. A row the SQL tables hold but the loader rejects therefore no
    // longer counts as a source - it could never have dropped anyway.

    struct BotLootSourceSet
    {
        std::vector<uint32> All;        ///< loot ids with a matching row
        std::vector<uint32> NoQuest;    ///< the same, rows with QuestRequired = 0 only
    };

    struct BotLootStoreIndex
    {
        std::unordered_map<uint32, BotLootSourceSet> Direct;   ///< item id -> loot ids holding an item row of it
        std::unordered_map<uint32, BotLootSourceSet> ViaRef;   ///< reference id -> loot ids holding a reference row to it
    };
}

namespace BotQuestDetail
{
    void SortUnique(std::vector<uint32>& v)
    {
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        v.shrink_to_fit();
    }
}

namespace
{
    BotLootStoreIndex BuildBotLootStoreIndex(LootStore const& store)
    {
        BotLootStoreIndex built;
        store.ForEachTemplate([&](uint32 lootId, LootTemplate const& tmpl)
        {
            tmpl.ForEachStoreItem([&](LootStoreItem const& row)
            {
                BotLootSourceSet* set = nullptr;
                if (row.type == LootStoreItem::Type::Item)
                    set = &built.Direct[row.itemid];
                else if (row.type == LootStoreItem::Type::Reference)
                    set = &built.ViaRef[row.itemid];
                else
                    return;
                set->All.push_back(lootId);
                if (!row.needs_quest)
                    set->NoQuest.push_back(lootId);
            });
        });
        for (auto* map : { &built.Direct, &built.ViaRef })
            for (auto& pair : *map)
            {
                SortUnique(pair.second.All);
                SortUnique(pair.second.NoQuest);
            }
        return built;
    }

    BotLootStoreIndex const& GetCreatureLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Creature);
            BotEvent("Debug", "startup", "creature_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    BotLootStoreIndex const& GetGameObjectLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Gameobject);
            BotEvent("Debug", "startup", "gameobject_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// `reference_loot_template`, indexed both ways a source lookup reads it.
    struct BotReferenceIndex
    {
        std::unordered_map<uint32, std::vector<uint32>> ItemToRefs;   ///< item id -> reference ids holding an item row of it
        std::unordered_map<uint32, std::vector<uint32>> RefToRefs;    ///< reference id R -> reference ids holding a reference row whose Item is R
    };

    BotReferenceIndex const& GetReferenceLootIndex()
    {
        static BotReferenceIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotReferenceIndex built;
            LootTemplates_Reference.ForEachTemplate([&](uint32 refId, LootTemplate const& tmpl)
            {
                tmpl.ForEachStoreItem([&](LootStoreItem const& row)
                {
                    if (row.type == LootStoreItem::Type::Item)
                        built.ItemToRefs[row.itemid].push_back(refId);
                    else if (row.type == LootStoreItem::Type::Reference)
                        built.RefToRefs[row.itemid].push_back(refId);
                });
            });
            for (auto* map : { &built.ItemToRefs, &built.RefToRefs })
                for (auto& pair : *map)
                    SortUnique(pair.second);
            BotEvent("Debug", "startup", "reference_loot_index").By("framework").UInt("items", built.ItemToRefs.size()).UInt("references", built.RefToRefs.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The loot ids of \a store that can hand out \a itemId: a direct item row, and a
    /// reference row to any reference that reaches the item. The core rolls a
    /// reference row by processing the referenced template, which can hold further
    /// reference rows (LootTemplate::Process), so the references holding the item are
    /// closed over their parent references: reference -> reference -> item is followed
    /// at any depth (a seen set guards a cycle). \a withoutQuest filters the store's
    /// own rows only.
    std::vector<uint32> ResolveBotLootIds(BotLootStoreIndex const& store, uint32 itemId, bool withoutQuest)
    {
        BotReferenceIndex const& refs = GetReferenceLootIndex();
        std::vector<uint32> out;

        auto addSet = [&](BotLootSourceSet const& set)
        {
            std::vector<uint32> const& ids = withoutQuest ? set.NoQuest : set.All;
            out.insert(out.end(), ids.begin(), ids.end());
        };

        if (auto itr = store.Direct.find(itemId); itr != store.Direct.end())
            addSet(itr->second);

        std::vector<uint32> work;
        std::unordered_set<uint32> seen;
        if (auto itr = refs.ItemToRefs.find(itemId); itr != refs.ItemToRefs.end())
            for (uint32 refId : itr->second)
                if (seen.insert(refId).second)
                    work.push_back(refId);
        while (!work.empty())
        {
            uint32 const refId = work.back();
            work.pop_back();
            if (auto itr = store.ViaRef.find(refId); itr != store.ViaRef.end())
                addSet(itr->second);
            if (auto itr = refs.RefToRefs.find(refId); itr != refs.RefToRefs.end())
                for (uint32 parent : itr->second)
                    if (seen.insert(parent).second)
                        work.push_back(parent);
        }

        SortUnique(out);
        return out;
    }
}

namespace BotQuestDetail
{
    /// True when a gameobject loot table yields \a itemId (an item row in
    /// `LootTemplates_Gameobject`). The counterpart of GetItemSourceGameObjects for
    /// the `no_drop_source` detail: a loot table no gameobject references (orphaned
    /// data) is a different defect from an item no loot table mentions at all.
    bool HasGameObjectLootSource(uint32 itemId)
    {
        return GetGameObjectLootIndex().Direct.contains(itemId);
    }
}

namespace
{
    /// loot id -> the gameobject entries that carry it, built once from the
    /// loaded templates. Which columns hold a loot id is the core's business
    /// (`GameObjectTemplate::GetLootId`, plus a chest's personal and push loot),
    /// so this indexes the templates the way the loot loader and
    /// `GameObject::Use` read them instead of hard-coding column names in SQL.
    std::unordered_map<uint32, std::vector<uint32>> const& GetGameObjectLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> index;
        static bool built = false;
        // The index and its `built` flag are one cache; the lock covers
        // both and is what publishes a fully built index to the other threads.
        static std::mutex indexMutex;

        std::lock_guard<std::mutex> lock(indexMutex);

        if (built)
            return index;
        built = true;

        auto addLootId = [](uint32 lootId, uint32 entry)
        {
            if (!lootId)
                return;
            std::vector<uint32>& entries = index[lootId];
            if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                entries.push_back(entry);
        };

        for (auto const& pair : sObjectMgr->GetGameObjectTemplates())
        {
            GameObjectTemplate const& goTemplate = pair.second;
            addLootId(goTemplate.GetLootId(), goTemplate.entry);
            if (goTemplate.type == GAMEOBJECT_TYPE_CHEST)
            {
                addLootId(goTemplate.chest.chestPersonalLoot, goTemplate.entry);
                addLootId(goTemplate.chest.chestPushLoot, goTemplate.entry);
            }
        }

        return index;
    }
    /// item id -> the GOOBER gameobjects whose use spell hands the item out through a
    /// SPELL_EFFECT_LOOT effect (`spell_loot_template` keyed by the effect's MiscValue)
    /// or a SPELL_EFFECT_CREATE_ITEM effect (the effect's item).
    /// Such a gameobject has no loot view: the player-cast goober spell stores the item
    /// straight into the bags. The bool is the loot row's QuestRequired flag, or for a
    /// created item whether the goober is bound to a quest.
    std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const& GetGameObjectSpellLootIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> built;
            for (auto const& pair : sObjectMgr->GetGameObjectTemplates())
            {
                GameObjectTemplate const& goTemplate = pair.second;
                if (goTemplate.type != GAMEOBJECT_TYPE_GOOBER || !goTemplate.goober.spell)
                    continue;
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(goTemplate.goober.spell, DIFFICULTY_NONE);
                if (!spellInfo)
                    continue;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if (effect.Effect == SPELL_EFFECT_CREATE_ITEM && effect.ItemType)
                    {
                        auto& entries = built[effect.ItemType];
                        std::pair<uint32, bool> const value{ goTemplate.entry, goTemplate.goober.questID != 0 };
                        if (std::find(entries.begin(), entries.end(), value) == entries.end())
                            entries.push_back(value);
                        continue;
                    }
                    if (effect.Effect != SPELL_EFFECT_LOOT || effect.MiscValue <= 0)
                        continue;
                    if (SpellInfo const* owner = sSpellMgr->GetSpellInfo(uint32(effect.MiscValue), DIFFICULTY_NONE); owner && owner->IsLootCrafting())
                        continue;
                    LootTemplate const* tmpl = LootTemplates_Spell.GetLootFor(uint32(effect.MiscValue));
                    if (!tmpl)
                        continue;
                    tmpl->ForEachStoreItem([&](LootStoreItem const& row)
                    {
                        if (row.type != LootStoreItem::Type::Item)
                            return;
                        auto& entries = built[row.itemid];
                        std::pair<uint32, bool> const value{ goTemplate.entry, row.needs_quest };
                        if (std::find(entries.begin(), entries.end(), value) == entries.end())
                            entries.push_back(value);
                    });
                }
            }
            return built;
        }();
        return index;
    }

    /// item id -> the gameobjects whose SmartGameObjectAI gives the item to their user: a gossip hello row a use fires
    /// that adds it, itself or along its link chain. Such a gameobject opens no loot view. The bool: the hello is
    /// conditioned or the goober is bound to a quest, so a player without that quest cannot be assumed to get it.
    std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const& GetGameObjectSaiItemIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> built;
            for (auto const& [itemId, sources] : BotQuestDetail::GetSaiItemIndex())
            {
                for (auto const& [sourceType, entryOrGuid] : sources)
                {
                    if (sourceType != SMART_SCRIPT_TYPE_GAMEOBJECT || entryOrGuid <= 0)
                        continue;
                    GameObjectTemplate const* goTemplate = sObjectMgr->GetGameObjectTemplate(uint32(entryOrGuid));
                    if (!goTemplate || goTemplate->AIName != "SmartGameObjectAI")
                        continue;
                    SmartAIEventList const events = sSmartScriptMgr->GetScript(entryOrGuid, SMART_SCRIPT_TYPE_GAMEOBJECT);
                    for (SmartScriptHolder const& hello : events)
                    {
                        // Filter 2 answers a client's use report only, not the use itself.
                        if (hello.event.type != SMART_EVENT_GOSSIP_HELLO || hello.event.gossipHello.filter == 2)
                            continue;
                        SmartScriptHolder const* row = &hello;
                        for (uint32 hop = 0; row && hop < 8; ++hop)
                        {
                            if (row->action.type == SMART_ACTION_ADD_ITEM && row->action.item.entry == itemId)
                                break;
                            uint32 const link = row->link;
                            auto const next = link ? std::ranges::find_if(events,
                                [link](SmartScriptHolder const& h) { return h.event_id == link; }) : events.end();
                            row = next == events.end() ? nullptr : &*next;
                        }
                        if (!row || row->action.type != SMART_ACTION_ADD_ITEM || row->action.item.entry != itemId)
                            continue;
                        bool const bound = (goTemplate->type == GAMEOBJECT_TYPE_GOOBER && goTemplate->goober.questID)
                            || sConditionMgr->GetConditionsForSmartEvent(hello.entryOrGuid, hello.event_id, hello.source_type);
                        built[itemId].emplace_back(goTemplate->entry, bound);
                        break;
                    }
                }
            }
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
    /// The gameobject entries whose loot, use spell or use script can yield \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The item-objective hunt killed creatures only, so an item that comes out
    /// of a chest, a gathering node or a clickable quest object (item 10958 from
    /// Redridge's "Glinting Mud", item 13872 from Elwynn's "Bundle of Wood") was
    /// a dead end: `no_drop_source` rows in the triage ledger. The direction
    /// that has to come from SQL is item -> loot id (`gameobject_loot_template`,
    /// keyed like the creature one and followed through nested references in
    /// `reference_loot_template`); loot id -> gameobject comes from the loaded
    /// templates (GetGameObjectLootIdIndex).
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest the item starts (`QuestRequired = 0`). An accept step
    /// looking for the item that starts its quest is in exactly that position -
    /// and a `QuestRequired = 1` row is skipped for such a player
    /// (`LootItem::AllowedForPlayer` -> `Player::HasQuestForItem`) - so such a
    /// row is not a source there. Quest 26296's item 58117 has one loot row and
    /// it is that one (a chicken-and-egg starter).
    std::vector<uint32> const& GetItemSourceGameObjects(uint32 itemId, bool withoutQuest /*= false*/)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // The lock is held through the fill, so no other thread can see
        // (or grow) this key's vector while it is being built.
        static std::mutex cacheMutex;

        // The (once-built, in-memory) indexes are fetched before the cache
        // lock, so no thread ever waits on the cache mutex for an index build.
        BotLootStoreIndex const& lootStore = GetGameObjectLootIndex();
        GetReferenceLootIndex();
        GetGameObjectLootIdIndex();
        GetGameObjectSpellLootIndex();
        GetGameObjectSaiItemIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIndex = GetGameObjectLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
        {
            auto indexItr = lootIndex.find(lootId);
            if (indexItr == lootIndex.end())
                continue;      // a loot table no gameobject references (orphaned data)
            for (uint32 entry : indexItr->second)
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
        }

        // A goober whose use spell loots the item into the bags is a source too.
        auto const& spellLoot = GetGameObjectSpellLootIndex();
        if (auto spellItr = spellLoot.find(itemId); spellItr != spellLoot.end())
            for (auto const& [entry, needsQuest] : spellItr->second)
                if ((!withoutQuest || !needsQuest) && std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);

        // So is a gameobject whose SmartAI gives the item on use.
        auto const& saiItem = GetGameObjectSaiItemIndex();
        if (auto saiItr = saiItem.find(itemId); saiItr != saiItem.end())
            for (auto const& [entry, bound] : saiItr->second)
                if ((!withoutQuest || !bound) && std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);

        return entries;
    }

    /// The creature entries whose spell click hands \a itemId out: a `npc_spellclick_spells` spell with a
    /// SPELL_EFFECT_LOOT effect (`spell_loot_template` keyed by the effect's MiscValue) or a SPELL_EFFECT_CREATE_ITEM
    /// effect naming the item. The click's spell stores the item straight into the clicker's bags (no loot view),
    /// so such a creature is the item's source the way a dropper or a chest is. Built once, ascending.
    std::vector<uint32> const& GetItemSpellClickCreatures(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
            {
                for (auto const& [npcEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                {
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
                    if (!spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    {
                        if (effect.Effect == SPELL_EFFECT_CREATE_ITEM && effect.ItemType)
                        {
                            built[effect.ItemType].push_back(entry);
                            continue;
                        }
                        if (effect.Effect != SPELL_EFFECT_LOOT || effect.MiscValue <= 0)
                            continue;
                        if (SpellInfo const* owner = sSpellMgr->GetSpellInfo(uint32(effect.MiscValue), DIFFICULTY_NONE); owner && owner->IsLootCrafting())
                            continue;
                        if (LootTemplate const* loot = LootTemplates_Spell.GetLootFor(uint32(effect.MiscValue)))
                            loot->ForEachStoreItem([&](LootStoreItem const& row)
                            {
                                if (row.type == LootStoreItem::Type::Item)
                                    built[row.itemid].push_back(entry);
                            });
                    }
                }
            }
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "spell_click_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        static std::vector<uint32> const none;
        auto const itr = index.find(itemId);
        return itr != index.end() ? itr->second : none;
    }

    /// True when the world spawns \a entry anywhere (any map, any phase) - the
    /// test that separates a kill objective the bot can hunt from a credit
    /// placeholder. Resolved from `world.creature` and cached for the process
    /// lifetime, like the item drop sources (the spawn table does not change while
    /// the server runs).
    bool CreatureEntryIsSpawned(uint32 entry)
    {
        return GetCreatureSpawnIndex().contains(entry);
    }

    /// The incomplete MONSTER objectives of \a questId whose creature entry the
    /// world never spawns. The core credits such an objective by *entry*
    /// (`Player::KilledMonsterCredit` -> `UpdateQuestObjectiveProgress`), so
    /// nothing can be killed for it and the client's interaction is the only thing
    /// that delivers it. Quest 26209's four "Clue #N obtained" rows are the case in
    /// this data: they name the info creatures 42414-42417, none of which has a
    /// spawn in any table, and the homeless NPCs' priced gossip option credits them
    /// (sql/updates/world/bots/bots_2_data_quest_26209.sql).
    std::vector<uint32> GetSpawnlessMonsterObjectives(Player* bot, uint32 questId)
    {
        std::vector<uint32> entries;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return entries;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            uint32 const entry = uint32(objective.ObjectID);
            if (CreatureEntryIsSpawned(entry))
                continue;

            entries.push_back(entry);
        }

        return entries;
    }

    // The spell a gameobject's lock names as its key (LOCK_KEY_SPELL), the one a
    // client's click casts at the object (WorldSession::HandleCastSpellOpcode lets a
    // player cast it unlearned: Player.cpp's GetSpellForLock check). Use() alone skips
    // the lock and the spell, so a door that summons by its key spell does nothing.
    SpellInfo const* GetLockKeySpell(GameObject const* go)
    {
        if (!go)
            return nullptr;

        LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
        if (!lock)
            return nullptr;

        for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
            if (lock->Type[i] == LOCK_KEY_SPELL)
                return sSpellMgr->GetSpellInfo(lock->Index[i], go->GetMap()->GetDifficultyID());

        return nullptr;
    }

    /// True when \a go is a gameobject whose *use* runs server-side logic: a
    /// SmartGameObjectAI script, a C++ script (`gameobject_template.ScriptId`) or a spell the use casts.
    /// A plain doodad standing at the same spot cannot be what credits a quest -
    /// and using one would only log "tries to use object of unknown type"
    /// (`GameObject::Use`).
    bool GameObjectIsScripted(GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info)
            return false;

        // A spellcaster object (type 22, the allied DK starter's Death Gate,
        //) runs its logic through the spell it casts on use.
        if (info->type == GAMEOBJECT_TYPE_SPELLCASTER && info->spellCaster.spell)
            return true;

        // A chest with a spell makes each user cast it on the first opening: its credit is the chest's own.
        if (info->type == GAMEOBJECT_TYPE_CHEST && info->chest.spell)
            return true;

        return info->AIName == "SmartGameObjectAI" || info->ScriptId != 0;
    }

    /// True when \a go is a spellcaster portal whose teleport lands in a zone owned
    /// by the other faction (AreaTable FactionGroupMask of the destination zone).
    /// The Non-Evoker Dracthyr starter stands "Portal to Stormwind"
    /// (462394) and "Portal to Orgrimmar" (467029) on one point, both crediting the
    /// same objective, so nearest-wins picked either; a player only clicks their own.
    bool IsOppositeFactionPortal(Player* bot, GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || info->type != GAMEOBJECT_TYPE_SPELLCASTER || !info->spellCaster.spell)
            return false;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info->spellCaster.spell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS) && !effect.IsEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN))
                continue;

            SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellInfo->Id, effect.EffectIndex);
            if (!dest)
                continue;

            uint32 const zoneId = sTerrainMgr.GetZoneId(PhasingHandler::GetEmptyPhaseShift(), dest->GetMapId(), *dest);
            AreaTableEntry const* zone = sAreaTableStore.LookupEntry(zoneId);
            if (!zone)
                continue;

            uint8 const ownMask = bot->GetTeam() == ALLIANCE ? AREATEAM_ALLY : AREATEAM_HORDE;
            if ((zone->FactionGroupMask & AREATEAM_ANY) && !(zone->FactionGroupMask & ownMask))
                return true;
        }

        return false;
    }

    /// The scripted gameobject closest to the point \a x,\a y,\a z - the object an
    /// objective step's own guide point names, which a client's click would target.
    /// The range is measured from that point and not from the bot, so a bot still
    /// walking in cannot match a different object on the way; nullptr when none
    /// stands there.
    GameObject* FindObjectiveGameObject(Player* bot, float x, float y, float z, float range)
    {
        constexpr float OBJECT_ON_POINT_SPELLCASTER_YD = 10.0f;
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, range);

        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go))
                continue;

            // The core ignores the use of a goober whose quest the player is not on.
            GameObjectTemplate const* const info = go->GetGOInfo();
            if (info->type == GAMEOBJECT_TYPE_GOOBER && info->goober.questID > 0
                && bot->GetQuestStatus(uint32(info->goober.questID)) != QUEST_STATUS_INCOMPLETE)
                continue;

            float const distance = go->GetDistance(x, y, z);
            if (distance <= range && IsOppositeFactionPortal(bot, go))
                continue;
            if (distance > range)
                continue;

            // A spellcaster standing away from the point is not the object the point names (its credit, when it has
            // one, is the spell-credit search's); using a portal there only teleports the bot off its route.
            if (go->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && distance > OBJECT_ON_POINT_SPELLCASTER_YD)
                continue;

            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }

        return nearest;
    }

    /// \a text as a gossip text match compares it: leading and trailing whitespace dropped and every internal
    /// whitespace run collapsed to one space (Zygor's "I am ready, Highlord.  Let the siege of Light's Hope begin!" carries
    /// a doubled space the core's OptionText does not).
    std::string NormalizeGossipText(std::string_view text)
    {
        std::string out;
        out.reserve(text.size());
        bool pendingSpace = false;
        for (char c : text)
        {
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            {
                pendingSpace = !out.empty();
                continue;
            }
            if (pendingSpace)
                out.push_back(' ');
            pendingSpace = false;
            out.push_back(c);
        }
        return out;
    }

    /// The option of \a menu with GossipOptionID \a gossipOptionId, else the one whose OptionText equals
    /// \a text (case-insensitive, after NormalizeGossipText on both). This world DB's gossip_menu_option rows mostly carry
    /// negative placeholder GossipOptionIDs, not the retail ids Zygor's `|gossip N` names, so the text is the match that
    /// holds there. \a pickedBy gets "step_gossip_id" or "step_gossip_text"; nullptr when neither matches.
    GossipMenuItem const* FindGossipOptionByIdOrText(GossipMenu const& menu, int32 gossipOptionId, std::string_view text,
        char const** pickedBy /*= nullptr*/)
    {
        if (gossipOptionId)
            if (GossipMenuItem const* item = menu.GetItem(gossipOptionId))
            {
                if (pickedBy)
                    *pickedBy = "step_gossip_id";
                return item;
            }
        std::string const wanted = NormalizeGossipText(text);
        if (wanted.empty())
            return nullptr;
        for (GossipMenuItem const& item : menu.GetMenuItems())
            if (StringEqualI(NormalizeGossipText(item.OptionText), wanted))
            {
                if (pickedBy)
                    *pickedBy = "step_gossip_text";
                return &item;
            }
        return nullptr;
    }
}

namespace
{
    /// The most gossip pages a gameobject's chain is followed through after the step's own pick.
    constexpr uint32 BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES = 8;

    /// A gameobject gossip whose pages a player reads through one at a time (the Embassy Visitor Log
    /// 378435: 28713 -> 91131 -> 91132 -> 91133, each option's ActionMenuID opening the next page, the last
    /// page's pick being what its SmartGameObjectAI credits). After the step's pick, while the pick opened a new
    /// page of the same object's gossip that offers exactly one option, pick it through the handler a client's
    /// pick drives. Stops on a closed gossip, an empty page, a page of more than one option (a choice the guide
    /// did not name), a page already visited, or BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES. The object and the menu
    /// are re-read after every pick: the object's script may close the gossip or despawn it.
    void FollowGameObjectGossipChain(Player* bot, ObjectGuid goGuid, uint32 goEntry, uint32 firstMenuId, uint32 questId)
    {
        std::set<uint32> visited = { firstMenuId };
        for (uint32 page = 1; page <= BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES; ++page)
        {
            if (!bot->PlayerTalkClass->GetInteractionData().IsInteractingWith(goGuid, PlayerInteractionType::Gossip))
                return;                                         // the pick closed the gossip (a script's close)
            GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
            uint32 const menuId = menu.GetMenuId();
            if (menu.Empty() || visited.count(menuId))
                return;                                         // no new page: the pick's own effect was the end
            if (menu.GetMenuItemCount() != 1)
            {
                InteractEvBot("gossip", bot, goEntry, goGuid, questId, "chain_stopped").Int("menu", menuId)
                    .UInt("options", menu.GetMenuItemCount()).UInt("page", page).Str("reason", "several_options").Emit();
                return;
            }
            GameObject* go = ObjectAccessor::GetGameObject(*bot, goGuid);
            if (!go || !go->IsInWorld())
                return;
            visited.insert(menuId);
            GossipMenuItem const& item = menu.GetMenuItems().front();
            int32 const optionId = item.GossipOptionID;
            std::string const text = item.OptionText;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = goGuid;
            select.GossipOptionID = optionId;
            select.GossipID = int32(menuId);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            InteractEvBot("gossip", bot, goEntry, goGuid, questId, "picked").Int("option", optionId).Int("menu", menuId)
                .Str("option_text", text).Bool("chained", true).UInt("page", page).Emit();
        }
        InteractEvBot("gossip", bot, goEntry, goGuid, questId, "chain_stopped")
            .Int("menu", bot->PlayerTalkClass->GetGossipMenu().GetMenuId()).UInt("page", BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES)
            .Str("reason", "page_bound").Emit();
    }
}

namespace BotQuestDetail
{
    /// After a gameobject's use opened its gossip (a goober's gossipID, or its script's menu), pick the
    /// option the step names by GossipOptionID through the handler a client's pick drives. False when the step
    /// names none or the open menu does not offer it (the use's own effect is then all the click does).
    bool SelectGameObjectGossipOption(Player* bot, GameObject* go, int32 gossipOptionId, uint32 questId, std::string_view gossipOptionText /*= {}*/)
    {
        if (!bot || !go || (!gossipOptionId && NormalizeGossipText(gossipOptionText).empty()))
            return false;
        GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
        uint32 const menuId = menu.GetMenuId();
        char const* pickedBy = "";
        GossipMenuItem const* item = FindGossipOptionByIdOrText(menu, gossipOptionId, gossipOptionText, &pickedBy);
        if (!item)
        {
            // An empty menu: the use opened no gossip (an activated waygate teleports instead); nothing to say.
            if (!menu.Empty())
                InteractEvBot("gossip", bot, go->GetEntry(), go->GetGUID(), questId, "no_option").Int("option", gossipOptionId).Int("menu", menuId)
                    .Str("step_option_text", std::string(gossipOptionText)).UInt("options", menu.GetMenuItemCount()).Emit();
            return false;
        }
        std::string const text = item->OptionText;
        int32 const pickedOptionId = item->GossipOptionID;
        WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
        select.GossipUnit = go->GetGUID();
        select.GossipOptionID = pickedOptionId;
        select.GossipID = int32(menuId);
        ObjectGuid const goGuid = go->GetGUID();
        uint32 const goEntry = go->GetEntry();
        bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        InteractEvBot("gossip", bot, goEntry, goGuid, questId, "picked").Int("option", pickedOptionId).Int("menu", menuId)
            .Str("picked_by", pickedBy).Str("option_text", text).Emit();
        FollowGameObjectGossipChain(bot, goGuid, goEntry, menuId, questId);
        return true;
    }

    /// True when a spawned creature or gameobject loots \a itemId.
    bool ItemHasSpawnedLootSource(uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            if (CreatureEntryIsSpawned(entry))
                return true;
        for (uint32 entry : GetItemSourceGameObjects(itemId))
            if (!BotWorldIndex::GameObjectSpawns(entry).empty())
                return true;
        return false;
    }

    /// The first ITEM objective of \a questId that the bot has not collected
    /// yet, as its item id. Item objectives are only credited by *having* the
    /// item, so an uncollected one means the bot still has to loot the drop.
    /// An optional objective (one of several books, any four of which count) is
    /// picked only when a spawned creature or gameobject loots its item; when
    /// every open one lacks such a source, the first open one is returned.
    bool FindIncompleteItemObjective(Player* bot, uint32 questId, uint32& itemId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        uint32 unsourcedOptional = 0;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            if ((objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !ItemHasSpawnedLootSource(uint32(objective.ObjectID)))
            {
                if (!unsourcedOptional)
                    unsourcedOptional = uint32(objective.ObjectID);
                continue;
            }

            itemId = objective.ObjectID;
            return true;
        }

        if (unsourcedOptional)
        {
            itemId = unsourcedOptional;
            return true;
        }
        return false;
    }

    /// True when \a step is a `collect` whose own item is not one of
    /// its quest's ITEM objectives - a source item the quest hands out through
    /// its `ItemDrop` list and the player turns into the objective item (a sword
    /// looted from a rack and channelled at a runeforge into the item the quest
    /// asks for). Holding such an item credits nothing, so the objective-driven
    /// hunt never looks for it: the step's own item is the one to loot.
    bool IsCollectSourceItemStep(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Collect || !step.QuestId || !step.ItemId)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId)
                return false;

        return true;
    }

    /// True when the row's own Zygor objective (`|q Q/O`, 1-based) of \a questId is complete (Player::IsQuestObjectiveComplete: the
    /// count reached Amount, or a nonzero credit for area trigger / criteria tree objectives) while the quest's
    /// other objectives may not be: the row is done (a `collect ... |q 66112/2` after its item filled).
    bool StepOwnObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId)
    {
        if (!questId || step.QuestId != questId || step.ObjectiveIndex < 1)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!objective)
            return false;
        return IsGuideQuestObjectiveDone(bot, questId, *objective) || StepLaterItemObjectiveFull(bot, step, questId)
            || StepKillsGaveReagents(bot, step, questId);
    }

    bool StepKillsGaveReagents(Player* bot, BotGuideStep const& step, uint32 questId)
    {
        if ((step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob) || !questId || step.QuestId != questId
            || step.ObjectiveIndex < 1)
            return false;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
        QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        uint32 const partId = own && own->Type == QUEST_OBJECTIVE_ITEM ? GetQuestItemMaking(quest, uint32(own->ObjectID)) : 0;
        Item* const part = partId ? bot->GetItemByEntry(partId) : nullptr;
        SpellInfo const* const use = part ? sSpellMgr->GetSpellInfo(GetItemOnUseSpell(part), DIFFICULTY_NONE) : nullptr;
        return use && !SpellReagentsMissing(bot, part, use);
    }

    /// A `click` row whose quest has a full hidden ITEM objective for an item a later row of the same Zygor step collects or
    /// uses: the click only sourced that item, and the visible objective the row names is made by those later rows.
    bool StepLaterItemObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId)
    {
        if (step.Action != BotGuideAction::Click || step.LaterItemIds.empty() || !questId || step.QuestId != questId)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN)
                && std::find(step.LaterItemIds.begin(), step.LaterItemIds.end(), uint32(objective.ObjectID)) != step.LaterItemIds.end()
                && IsGuideQuestObjectiveDone(bot, questId, objective))
                return true;
        return false;
    }

    /// How many of a source item the step collects - Zygor's count on the row, 1 without one.
    uint32 SourceItemCollectCount(BotGuideStep const& step)
    {
        return std::max<uint32>(1, step.ItemCount);
    }
}

namespace
{
    /// creature loot id (`CreatureDifficulty::LootID`, what `Creature::GetLootId`
    /// reads) -> the creature entries that carry it on any difficulty, ascending.
    std::unordered_map<uint32, std::vector<uint32>> const& GetCreatureLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (auto const& diffPair : tmpl.difficultyStore)
                    built[diffPair.second.LootID].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "creature_loot_id_index").By("framework").UInt("loot_ids", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
    /// The creature entries whose loot can contain \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The compiled guide's `collect` steps carry no creature id (Zygor names
    /// the mob on a sibling `kill` step, and several guides omit even that), so
    /// an item objective has to find its own drop source. creature_loot_template
    /// is keyed by the *creature difficulty's* LootID rather than by the creature
    /// entry (see Creature::GetLootId), hence the join; reference rows are
    /// followed through nested references as the core rolls them.
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest \a itemId starts (`QuestRequired = 0`, see
    /// GetItemSourceGameObjects).
    std::vector<uint32> const& GetItemSourceCreatures(uint32 itemId, bool withoutQuest /*= false*/)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // See GetItemSourceGameObjects.
        static std::mutex cacheMutex;

        // See GetItemSourceGameObjects.
        BotLootStoreIndex const& lootStore = GetCreatureLootIndex();
        GetReferenceLootIndex();
        GetCreatureLootIdIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIdToEntries = GetCreatureLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
            if (auto itr2 = lootIdToEntries.find(lootId); itr2 != lootIdToEntries.end())
                entries.insert(entries.end(), itr2->second.begin(), itr2->second.end());
        SortUnique(entries);

        return entries;
    }

    /// The startup index (BotWorldIndex), no query; \a table is "creature" or "gameobject".
    PhasedSpawnInfo const& GetPhasedSpawnInfo(std::string const& table, uint32 entry)
    {
        return table == "gameobject" ? BotWorldIndex::GameObject(entry) : BotWorldIndex::Creature(entry);
    }

    /// Level objective entry -> the counter entries behind it: a SEQUENCED MONSTER objective directly followed by a
    /// HIDDEN and OPTIONAL MONSTER objective of the same quest, whose count the quest's script turns into the level
    /// objective's credit. Built once.
    std::unordered_map<uint32, std::vector<uint32>> const& GetCounterObjectiveIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            uint32 const counterFlags = QUEST_OBJECTIVE_FLAG_HIDDEN | QUEST_OBJECTIVE_FLAG_OPTIONAL;
            for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
            {
                QuestObjectives const& objectives = quest->GetObjectives();
                for (std::size_t i = 1; i < objectives.size(); ++i)
                {
                    QuestObjective const& level = objectives[i - 1];
                    QuestObjective const& counter = objectives[i];
                    if (level.Type == QUEST_OBJECTIVE_MONSTER && level.ObjectID > 0 && (level.Flags & QUEST_OBJECTIVE_FLAG_SEQUENCED)
                        && counter.Type == QUEST_OBJECTIVE_MONSTER && counter.ObjectID > 0 && (counter.Flags & counterFlags) == counterFlags)
                        built[uint32(level.ObjectID)].push_back(uint32(counter.ObjectID));
                }
            }
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// KillCredit entry -> the creature template entries that name it in
    /// `KillCredit[0..MAX_KILL_CREDIT)`, or whose SmartAI death event, or an event linked to it, casts a spell with a
    /// KILL_CREDIT/KILL_CREDIT2 effect naming it, ascending. Built once.
    std::unordered_map<uint32, std::vector<uint32>> const& GetKillCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (uint32 credit : tmpl.KillCredit)
                    if (credit)
                        built[credit].push_back(entry);
            std::string const deathCasts = Trinity::StringFormat("WITH RECURSIVE death AS ("
                "SELECT entryorguid, id, link, action_type, action_param1 FROM smart_scripts WHERE source_type = 0 AND event_type = {}"
                " UNION SELECT s.entryorguid, s.id, s.link, s.action_type, s.action_param1 FROM smart_scripts s JOIN death d"
                " ON s.entryorguid = d.entryorguid AND s.id = d.link AND d.link <> 0 WHERE s.source_type = 0 AND s.event_type = {})"
                " SELECT entryorguid, action_param1 FROM death WHERE action_type IN ({}, {}, {})", uint32(SMART_EVENT_DEATH),
                uint32(SMART_EVENT_LINK), uint32(SMART_ACTION_CAST), uint32(SMART_ACTION_SELF_CAST), uint32(SMART_ACTION_INVOKER_CAST));
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncSaiKillCredit, [&] { return WorldDatabase.Query(deathCasts.c_str()); }))
                do
                {
                    Field* fields = result->Fetch();
                    int64 const owner = fields[0].GetInt64();
                    uint32 entry = owner > 0 ? uint32(owner) : 0;
                    if (owner < 0)
                        if (CreatureData const* data = sObjectMgr->GetCreatureData(ObjectGuid::LowType(-owner)))
                            entry = data->id;
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(fields[1].GetUInt32(), DIFFICULTY_NONE);
                    if (!entry || !spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            built[uint32(effect.MiscValue)].push_back(entry);
                } while (result->NextRow());
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "kill_credit_index").By("framework").UInt("credit_entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// Credit entry -> a creature without a spawn whose C++ script gives the credit in its fight. A quest's script
    /// summons it for the player: the sparring partners of the Exile's Reach ships (npc_sparring_partner_exiles_reach).
    constexpr std::array<std::pair<uint32, uint32>, 2> SCRIPT_SUMMON_CREDITS =
    { {
        { 155607, 157051 },
        { 155607, 166814 },
    } };

    /// The creatures whose death credits \a creditEntry: the entry itself when the
    /// world spawns it, plus every creature of GetKillCreditIndex, most-spawned first.
    /// A level objective's entry that none of these, no SmartAI kill credit and no
    /// spell click credits is hunted through its counter's creatures
    /// (GetCounterObjectiveIndex).
    ///
    /// A MONSTER objective's ObjectID is often a *credit* entry the world never spawns
    /// - "Skullsplitter Troll" (43024), "Splinter Fist Ogre Proxy Kill Credit" (43754),
    /// "Raven Hill Ghoul Kill Credit" (44032) - because the credit arrives with the
    /// death of the real creatures, which name it in `KillCredit1`
    /// (`Player::KilledMonster` credits every `KillCredit` of the corpse). A hunt for
    /// such an objective therefore has to be a hunt for those templates, and a step
    /// that names no creature of its own (Zygor's counted-kill form, "#16# Skullsplitter
    /// Trolls |q 26779/1") has no other way to find a target at all. Cached per credit
    /// entry; entries with no spawn at all are dropped, because they can never be found.
    std::vector<uint32> const& GetKillCreditCreatures(uint32 creditEntry)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        // Map threads call this; the index is built before the lock is taken.
        static std::mutex cacheMutex;

        auto const& index = GetKillCreditIndex();
        auto const& counterIndex = GetCounterObjectiveIndex();
        auto const& saiCredits = GetSaiCreditIndex();
        auto const& clickCredits = GetSpellClickCreditIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(creditEntry);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[creditEntry];
        if (!creditEntry)
            return entries;

        auto const addSpawnedCreditors = [&entries, &index](uint32 credit)
        {
            auto const add = [&entries](uint32 entry)
            {
                if (GetPhasedSpawnInfo("creature", entry).Spawns && std::ranges::find(entries, entry) == entries.end())
                    entries.push_back(entry);
            };
            add(credit);
            if (auto const credited = index.find(credit); credited != index.end())
                for (uint32 entry : credited->second)
                    add(entry);
        };

        addSpawnedCreditors(creditEntry);
        for (auto const& [credit, creature] : SCRIPT_SUMMON_CREDITS)
            if (credit == creditEntry && std::ranges::find(entries, creature) == entries.end())
                entries.push_back(creature);
        if (entries.empty() && !saiCredits.contains(creditEntry) && !clickCredits.contains(creditEntry))
            if (auto const counters = counterIndex.find(creditEntry); counters != counterIndex.end())
                for (uint32 counter : counters->second)
                    addSpawnedCreditors(counter);

        std::stable_sort(entries.begin(), entries.end(), [](uint32 left, uint32 right)
        {
            return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
        });

        return entries;
    }

    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<SaiCreditSource>> const credited = []
        {
            std::unordered_map<uint32, std::vector<SaiCreditSource>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncSaiKillCredit, [] {
                    return WorldDatabase.Query("SELECT action_param1, source_type, entryorguid FROM smart_scripts WHERE action_type = 33"); }))
                do
                {
                    Field* fields = result->Fetch();
                    SaiCreditSource const source(fields[1].GetInt32(), fields[2].GetInt32());
                    std::vector<SaiCreditSource>& sources = built[fields[0].GetUInt32()];
                    if (std::find(sources.begin(), sources.end(), source) == sources.end())
                        sources.push_back(source);
                } while (result->NextRow());
            return built;
        }();
        return credited;
    }

    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiItemIndex()
    {
        static std::unordered_map<uint32, std::vector<SaiCreditSource>> const given = []
        {
            std::unordered_map<uint32, std::vector<SaiCreditSource>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query("SELECT action_param1, source_type, entryorguid FROM smart_scripts WHERE action_type = 56"); }))
                do
                {
                    Field* fields = result->Fetch();
                    SaiCreditSource const source(fields[1].GetInt32(), fields[2].GetInt32());
                    std::vector<SaiCreditSource>& sources = built[fields[0].GetUInt32()];
                    if (std::find(sources.begin(), sources.end(), source) == sources.end())
                        sources.push_back(source);
                } while (result->NextRow());
            return built;
        }();
        return given;
    }
}

namespace
{
    bool SaiCreditsCreature(uint32 entry)
    {
        return GetSaiCreditIndex().contains(entry);
    }

    /// A spawned creature's SmartAI summons \a entry for a player who comes near it (an out of combat line of sight
    /// event, or an event linked to one). A summon behind any other event does not count: a bot may never set it off.
    /// Built once from the scripts and cached for the process lifetime.
    bool SaiSummonsCreatureOnApproach(uint32 entry)
    {
        static std::unordered_set<uint32> const summoned = []
        {
            std::unordered_set<uint32> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, []
                {
                    return WorldDatabase.Query("SELECT s.action_param1, s.entryorguid FROM smart_scripts s "
                        "WHERE s.source_type = 0 AND s.action_type = 12 AND (s.event_type = 10 OR (s.event_type = 61 AND EXISTS "
                        "(SELECT 1 FROM smart_scripts p WHERE p.source_type = 0 AND p.entryorguid = s.entryorguid "
                        "AND p.link = s.id AND p.event_type = 10)))");
                }))
                do
                {
                    Field* fields = result->Fetch();
                    int64 const source = fields[1].GetInt64();
                    if (source < 0 ? sObjectMgr->GetCreatureData(ObjectGuid::LowType(-source)) != nullptr : CreatureEntryIsSpawned(uint32(source)))
                        built.insert(fields[0].GetUInt32());
                } while (result->NextRow());
            return built;
        }();
        return summoned.contains(entry);
    }
}

namespace BotQuestDetail
{
    /// Credit entry -> the spells with a SPELL_EFFECT_KILL_CREDIT / SPELL_EFFECT_KILL_CREDIT2 effect whose
    /// MiscValue is that entry, ascending, one id per spell across difficulties. Built once from the spell store.
    std::unordered_map<uint32, std::vector<uint32>> const& GetSpellCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            BotPerf::Timed(BotPerf::Id::SyncSpellKillCredit, [&]
            {
                sSpellMgr->ForEachSpellInfoWithEffect({ SPELL_EFFECT_KILL_CREDIT, SPELL_EFFECT_KILL_CREDIT2 }, [&](SpellInfo const* spellInfo)
                {
                    // The list is walked, not MAX_SPELL_EFFECTS (`SpellInfo::GetEffect` asserts past the data).
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            built[uint32(effect.MiscValue)].push_back(spellInfo->Id);
                });
                return 0;
            });
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// Credit entry -> the (spellclick creature entry, click spell) pairs whose click gives that credit: the spell or
    /// one it casts carries a SPELL_EFFECT_KILL_CREDIT / KILL_CREDIT2 effect naming the entry, or the clicked creature's own SmartAI
    /// credits an entry other than the creature's (or casts a spell with such an effect) on the click (SMART_EVENT_ON_SPELLCLICK) or on being hit
    /// (SMART_EVENT_SPELLHIT) by the click spell or a spell its TRIGGER_SPELL/TRIGGER_MISSILE/FORCE_CAST/FORCE_CAST_2
    /// effects cast, two levels deep, from that row or along its link chain. Built once from the creature templates with
    /// UNIT_NPC_FLAG_SPELLCLICK and the npc_spellclick_spells rows.
    std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const& GetSpellClickCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> built;
            auto const add = [&built](uint32 credit, uint32 entry, uint32 spellId)
            {
                auto& list = built[credit];
                std::pair<uint32, uint32> const source(entry, spellId);
                if (std::find(list.begin(), list.end(), source) == list.end())
                    list.push_back(source);
            };
            auto const castSpells = [](auto&& self, uint32 spellId, uint32 depth, std::vector<uint32>& spells) -> void
            {
                spells.push_back(spellId);
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                if (!spellInfo || depth >= 2)
                    return;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    if (effect.TriggerSpell && effect.TriggerSpell != spellId
                        && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE)
                            || effect.IsEffect(SPELL_EFFECT_FORCE_CAST) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)))
                        self(self, effect.TriggerSpell, depth + 1, spells);
            };
            for (auto const& [entry, creatureTemplate] : sObjectMgr->GetCreatureTemplates())
            {
                if (!(creatureTemplate.npcflag & UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
                SmartAIEventList const events = creatureTemplate.AIName == "SmartAI"
                    ? sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE) : SmartAIEventList();
                for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                {
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
                    if (!spellInfo)
                        continue;
                    std::vector<uint32> spells;
                    castSpells(castSpells, info.spellId, 0, spells);
                    for (uint32 castId : spells)
                        if (SpellInfo const* cast = sSpellMgr->GetSpellInfo(castId, DIFFICULTY_NONE))
                            for (SpellEffectInfo const& effect : cast->GetEffects())
                                if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                                    add(uint32(effect.MiscValue), entry, info.spellId);
                    if (events.empty())
                        continue;
                    std::vector<uint32> credits;
                    for (SmartScriptHolder const& holder : events)
                        if (holder.event.type == SMART_EVENT_ON_SPELLCLICK || (holder.event.type == SMART_EVENT_SPELLHIT
                                && std::find(spells.begin(), spells.end(), holder.event.spellHit.spell) != spells.end()))
                        {
                            AppendSaiLinkCredits(events, holder, credits);
                            AppendSaiLinkCastCredits(events, holder, credits);
                        }
                    for (uint32 credit : credits)
                        if (credit != entry)
                            add(credit, entry, info.spellId);
                }
            }
            return built;
        }();
        return index;
    }

    /// A sticky kill row is shown beside the steps after it and not waited on: this is how far ahead (in guide steps) a
    /// row of the same objective is looked for to hold the bot instead.
    constexpr uint32 BOT_STICKY_HOLD_STEPS = 10;

    /// A later row of the route, within BOT_STICKY_HOLD_STEPS guide steps and not sticky itself, names the row's quest
    /// objective.
    bool LaterRowHoldsObjective(BotGuideRoute const& route, uint32 index, BotGuideStep const& step)
    {
        for (uint32 i = index + 1; i < route.Steps.size(); ++i)
        {
            BotGuideStep const& later = route.Steps[i];
            if (later.Order > step.Order + BOT_STICKY_HOLD_STEPS)
                break;
            if (!later.Sticky && later.QuestId == step.QuestId && later.ObjectiveIndex == step.ObjectiveIndex)
                return true;
        }
        return false;
    }

    bool StickyKillsGoAlong(BotGuideRoute const& route, uint32 index)
    {
        uint32 const order = route.Steps[index].Order;
        uint32 first = index, end = index;
        while (first > 0 && route.Steps[first - 1].Order == order)
            --first;
        for (; end < route.Steps.size() && route.Steps[end].Order == order; ++end)
        {
            BotGuideStep const& row = route.Steps[end];
            if (!row.Sticky || !row.QuestId || row.ObjectiveIndex < 1 || (row.Action != BotGuideAction::Kill && row.Action != BotGuideAction::Mob)
                || !LaterRowHoldsObjective(route, end, row))
                return false;
        }
        for (uint32 i = end; i < route.Steps.size() && route.Steps[i].Order <= order + BOT_STICKY_HOLD_STEPS; ++i)
            if (std::ranges::find(route.Steps[i].StickyOrders, order) != route.Steps[i].StickyOrders.end())
                return true;
        return false;
    }

    bool SpellClickIsTheCredit(uint32 creditEntry)
    {
        return GetSpellClickCreditIndex().contains(creditEntry)
            && std::ranges::all_of(GetKillCreditCreatures(creditEntry), [creditEntry](uint32 killer)
            {
                return killer == creditEntry || SpellClickCreditsEntry(killer, creditEntry);
            });
    }

    bool IsFriendlyCreditStandIn(Player const* bot, uint32 entry)
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
        FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
        FactionTemplateEntry const* const theirs = info ? sFactionTemplateStore.LookupEntry(info->faction) : nullptr;
        return mine && theirs && mine->IsFriendlyTo(theirs) && CreatureEntryIsSpawned(entry)
            && std::ranges::all_of(GetKillCreditCreatures(entry), [entry](uint32 killed) { return killed == entry; });
    }

    bool SpellClickCreditsEntry(uint32 clickNpc, uint32 creditEntry)
    {
        auto const& index = GetSpellClickCreditIndex();
        auto const it = index.find(creditEntry);
        if (it == index.end())
            return false;
        return std::any_of(it->second.begin(), it->second.end(), [clickNpc](auto const& pair) { return pair.first == clickNpc; });
    }

    bool SpellClickCanCreditEntry(uint32 clickNpc, uint32 creditEntry)
    {
        if (SpellClickCreditsEntry(clickNpc, creditEntry))
            return true;
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(clickNpc);
        if (!creatureTemplate)
            return false;
        // A C++ script on the creature (npc_drowning_watchman credits 36450).
        if (creatureTemplate->ScriptID)
            return true;
        // SmartAI rows on the creature (Staff of Disintegration 240963 credits 240919).
        if (creatureTemplate->AIName == "SmartAI" && !sSmartScriptMgr->GetScript(int32(clickNpc), SMART_SCRIPT_TYPE_CREATURE).empty())
            return true;
        // A spell script on one of its click spells.
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(clickNpc))
        {
            auto const bounds = sObjectMgr->GetSpellScriptsBounds(info.spellId);
            if (bounds.first != bounds.second)
                return true;
        }
        return false;
    }

    bool VendorCastCreditsEntry(uint32 npcEntry, uint32 creditEntry)
    {
        return std::ranges::any_of(sSmartScriptMgr->GetScript(int32(npcEntry), SMART_SCRIPT_TYPE_CREATURE), [creditEntry](SmartScriptHolder const& row)
        {
            return row.event.type == SMART_EVENT_UPDATE && row.action.type == SMART_ACTION_CROSS_CAST
                && SpellCreditsEntry(row.action.crossCast.spell, creditEntry);
        });
    }

    bool GossipSelectSpellCreditsEntry(uint32 npcEntry, uint32 creditEntry)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(npcEntry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
            return false;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(npcEntry), SMART_SCRIPT_TYPE_CREATURE);
        auto const credits = [creditEntry](SmartScriptHolder const& holder)
        {
            switch (holder.action.type)
            {
                case SMART_ACTION_CAST:
                case SMART_ACTION_SELF_CAST:
                case SMART_ACTION_INVOKER_CAST:
                    return SpellCreditsEntry(holder.action.cast.spell, creditEntry);
                case SMART_ACTION_CROSS_CAST:
                    return SpellCreditsEntry(holder.action.crossCast.spell, creditEntry);
                default:
                    return false;
            }
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_SELECT)
                continue;
            if (credits(holder))
                return true;
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }
        return false;
    }

    /// True when \a spellId credits \a entry: a KILL_CREDIT/KILL_CREDIT2 effect naming it, its own or one of the
    /// spell its TRIGGER_SPELL/FORCE_CAST/FORCE_CAST_2 effects cast (a gameobject's use spell that makes its user
    /// cast the credit spell), two levels deep; or the SmartAI spell-hit credit of a creature the spell's target
    /// conditions name (SpellTargetSaiCreditEntries).
    bool SpellCreditsEntry(uint32 spellId, uint32 entry, uint32 depth /*= 0*/)
    {
        SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo || !entry)
            return false;
        {
            std::vector<uint32> const saiCredits = SpellTargetSaiCreditEntries(spellId);
            if (std::find(saiCredits.begin(), saiCredits.end(), entry) != saiCredits.end())
                return true;
        }
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                && uint32(effect.MiscValue) == entry)
                return true;
            if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST)
                    || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2))
                && SpellCreditsEntry(effect.TriggerSpell, entry, depth + 1))
                return true;
        }
        return false;
    }

    std::vector<uint32> GameObjectUseSpells(GameObjectTemplate const& info)
    {
        std::vector<uint32> spells;
        if (info.type == GAMEOBJECT_TYPE_SPELLCASTER && info.spellCaster.spell)
            spells.push_back(info.spellCaster.spell);
        else if (info.type == GAMEOBJECT_TYPE_GOOBER && info.goober.spell)
            spells.push_back(info.goober.spell);
        else if (info.type == GAMEOBJECT_TYPE_CHEST && info.chest.spell)
            spells.push_back(info.chest.spell);
        if ((info.type == GAMEOBJECT_TYPE_GOOBER || (info.type == GAMEOBJECT_TYPE_CHEST && !info.chest.spell))
            && info.AIName == "SmartGameObjectAI")
        {
            SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(info.entry), SMART_SCRIPT_TYPE_GAMEOBJECT);
            auto const collect = [&spells](SmartScriptHolder const& holder)
            {
                // SELF_CAST has its target cast the spell on itself.
                if (holder.action.type == SMART_ACTION_INVOKER_CAST
                    || ((holder.action.type == SMART_ACTION_CAST || holder.action.type == SMART_ACTION_SELF_CAST)
                        && holder.target.type == SMART_TARGET_ACTION_INVOKER))
                    spells.push_back(holder.action.cast.spell);
            };
            for (SmartScriptHolder const& holder : events)
            {
                if (holder.event.type != SMART_EVENT_GOSSIP_HELLO)
                    continue;
                collect(holder);
                uint32 link = holder.link;
                for (uint32 hop = 0; link && hop < 8; ++hop)
                {
                    auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                    if (next == events.end())
                        break;
                    collect(*next);
                    link = next->link;
                }
            }
        }
        // The key spell of the object's lock: a client's click casts it at the object, so its effects are the use's too.
        if (info.type == GAMEOBJECT_TYPE_GOOBER)
            if (LockEntry const* lock = sLockStore.LookupEntry(info.GetLockId()))
                for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
                    if (lock->Type[i] == LOCK_KEY_SPELL && lock->Index[i] > 0)
                        spells.push_back(uint32(lock->Index[i]));
        return spells;
    }

    /// True when a spell that using a spawned gameobject casts on its user (GameObjectUseSpells) credits \a entry
    /// (SpellCreditsEntry). Built once from the gameobject spawns and cached for the process lifetime.
    bool SpawnedGameObjectSpellCredits(uint32 entry)
    {
        static std::unordered_set<uint32> const credited = []
        {
            std::unordered_set<uint32> spells;
            std::unordered_set<uint32> seen;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
            {
                if (!seen.insert(data.id).second)
                    continue;
                if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(data.id))
                    for (uint32 spellId : GameObjectUseSpells(*info))
                        spells.insert(spellId);
            }
            std::unordered_set<uint32> entries;
            auto collect = [&entries](auto&& self, uint32 spellId, uint32 depth) -> void
            {
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                if (!spellInfo)
                    return;
                for (uint32 credit : SpellTargetSaiCreditEntries(spellId))
                    entries.insert(credit);
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2)) && effect.MiscValue > 0)
                        entries.insert(uint32(effect.MiscValue));
                    if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                        && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST)
                            || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)))
                        self(self, effect.TriggerSpell, depth + 1);
                }
            };
            for (uint32 spellId : spells)
                collect(collect, spellId, 0);
            return entries;
        }();
        return credited.contains(entry);
    }

    /// The creatures \a npcEntry's SmartAI summons when one of its gossip options is picked: the summon actions of the
    /// gossip event and of the rows linked to it. Cached per entry for the process lifetime.
    std::vector<uint32> const& GossipSummons(uint32 npcEntry)
    {
        constexpr uint32 MAX_LINKS = 32;
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        static std::mutex cacheMutex;
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const [itr, added] = cache.try_emplace(npcEntry);
        if (!added)
            return itr->second;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(npcEntry), SMART_SCRIPT_TYPE_CREATURE);
        for (SmartScriptHolder const& first : events)
        {
            if (first.event.type != SMART_EVENT_GOSSIP_SELECT)
                continue;
            SmartScriptHolder const* row = &first;
            for (uint32 hop = 0; row && hop < MAX_LINKS; ++hop)
            {
                if (row->action.type == SMART_ACTION_SUMMON_CREATURE)
                    itr->second.push_back(row->action.summonCreature.creature);
                auto const next = row->link ? std::ranges::find(events, row->link, &SmartScriptHolder::event_id) : events.end();
                row = next == events.end() ? nullptr : &*next;
            }
        }
        return itr->second;
    }

    /// The spawned creature one of whose gossip menus holds the option \a gossipOptionId and which summons \a summoned: in any
    /// row of its SmartAI, or by a C++ script of its own. 0 without one.
    uint32 GossipOptionSummoner(int32 gossipOptionId, uint32 summoned)
    {
        static std::unordered_multimap<int32, uint32> const offeredBy = []
        {
            std::unordered_multimap<int32, uint32> result;
            for (auto const& [entry, info] : sObjectMgr->GetCreatureTemplates())
                if ((info.AIName == "SmartAI" || info.ScriptID) && !info.GossipMenuIds.empty() && CreatureEntryIsSpawned(entry))
                    for (uint32 const menuId : info.GossipMenuIds)
                        for (auto const& [_, option] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                            if (option.GossipOptionID)
                                result.emplace(option.GossipOptionID, entry);
            return result;
        }();
        auto const [first, last] = offeredBy.equal_range(gossipOptionId);
        for (auto itr = first; itr != last; ++itr)
            if (sObjectMgr->GetCreatureTemplate(itr->second)->ScriptID || std::ranges::any_of(sSmartScriptMgr->GetScript(int32(itr->second), SMART_SCRIPT_TYPE_CREATURE),
                [summoned](SmartScriptHolder const& row)
                { return row.action.type == SMART_ACTION_SUMMON_CREATURE && row.action.summonCreature.creature == summoned; }))
                return itr->second;
        return 0;
    }

    uint32 SummoningTalkNpc(QuestObjective const& objective, int32 gossipOptionId /*= 0*/)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || CreatureEntryIsSpawned(uint32(objective.ObjectID)))
            return 0;
        CreatureTemplate const* const summoned = sObjectMgr->GetCreatureTemplate(uint32(objective.ObjectID));
        Quest const* const quest = sObjectMgr->GetQuestTemplate(objective.QuestID);
        if (!summoned || !quest)
            return 0;
        for (QuestObjective const& talk : quest->GetObjectives())
        {
            // A talk credited as a kill of the NPC, whose SmartAI names the creature it summons.
            if (talk.Type == QUEST_OBJECTIVE_MONSTER && talk.ObjectID > 0 && talk.ID != objective.ID
                && CreatureEntryIsSpawned(uint32(talk.ObjectID)))
            {
                CreatureTemplate const* const talker = sObjectMgr->GetCreatureTemplate(uint32(talk.ObjectID));
                if (talker && talker->AIName == "SmartAI" && (talker->npcflag & UNIT_NPC_FLAG_GOSSIP)
                    && std::ranges::contains(GossipSummons(talker->Entry), uint32(objective.ObjectID)))
                    return talker->Entry;
            }
            if (!summoned->ScriptID)
                continue;
            if (talk.Type != QUEST_OBJECTIVE_TALKTO || talk.ObjectID <= 0 || !CreatureEntryIsSpawned(uint32(talk.ObjectID)))
                continue;
            CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(uint32(talk.ObjectID));
            if (npc && npc->ScriptID && (npc->npcflag & UNIT_NPC_FLAG_GOSSIP))
                return npc->Entry;
        }
        return gossipOptionId ? GossipOptionSummoner(gossipOptionId, uint32(objective.ObjectID)) : 0;
    }

    bool ObjectsOutyieldCreatures(uint32 itemId)
    {
        constexpr float FACTOR = 10.0f;
        static std::unordered_map<uint32, bool> cache;
        static std::mutex cacheMutex;
        BotLootStoreIndex const& objects = GetGameObjectLootIndex();
        BotLootStoreIndex const& creatures = GetCreatureLootIndex();
        GetReferenceLootIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const [itr, added] = cache.try_emplace(itemId, false);
        if (!added)
            return itr->second;

        // The mean number of the item one roll of the store's best loot id gives; a row inside a reference is not counted.
        auto best = [itemId](BotLootStoreIndex const& index, LootStore const& store, bool* unknown)
        {
            float most = 0.0f;
            for (uint32 const lootId : ResolveBotLootIds(index, itemId, false))
            {
                float mean = 0.0f;
                if (LootTemplate const* const loot = store.GetLootFor(lootId))
                    loot->ForEachStoreItem([&](LootStoreItem const& row)
                    {
                        if (row.type == LootStoreItem::Type::Item && row.itemid == itemId)
                            mean += row.chance / 100.0f * (row.mincount + row.maxcount) / 2.0f;
                    });
                if (unknown && mean <= 0.0f)
                    *unknown = true;
                most = std::max(most, mean);
            }
            return most;
        };
        bool unknownCreature = false;
        float const object = best(objects, LootTemplates_Gameobject, nullptr);
        float const creature = best(creatures, LootTemplates_Creature, &unknownCreature);
        itr->second = !unknownCreature && creature > 0.0f && object >= FACTOR * creature;
        return itr->second;
    }

    std::map<uint32, uint32> GossipItemCosts(uint32 npcEntry)
    {
        std::map<uint32, uint32> costs;
        CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(npcEntry);
        if (!npc)
            return costs;
        for (uint32 const menuId : npc->GossipMenuIds)
            for (auto const& [_, option] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                if (std::shared_ptr<std::vector<Condition>> const conditions = option.Conditions.Conditions.lock())
                    for (Condition const& condition : *conditions)
                        if (condition.ConditionType == CONDITION_ITEM && !condition.NegativeCondition && condition.ConditionValue1)
                        {
                            uint32 const count = std::max<uint32>(1, condition.ConditionValue2);
                            auto const [itr, added] = costs.try_emplace(condition.ConditionValue1, count);
                            if (!added)
                                itr->second = std::min(itr->second, count);
                        }
        return costs;
    }

    /// A SmartAI row casts an OVERRIDE_SPELLS aura (the client's extra action button) whose spell credits \a entry.
    /// Built once from the scripts and cached for the process lifetime.
    bool SaiGivesCreditButton(uint32 entry)
    {
        static std::unordered_set<uint32> const credited = []
        {
            std::unordered_set<uint32> built;
            // cast, add aura, self cast, cross cast and invoker cast
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, []
                { return WorldDatabase.Query("SELECT DISTINCT action_param1 FROM smart_scripts WHERE action_type IN (11, 75, 85, 86, 134)"); }))
                do
                {
                    SpellInfo const* const aura = sSpellMgr->GetSpellInfo(result->Fetch()[0].GetUInt32(), DIFFICULTY_NONE);
                    if (!aura)
                        continue;
                    for (SpellEffectInfo const& given : aura->GetEffects())
                    {
                        OverrideSpellDataEntry const* const data = given.IsAura(SPELL_AURA_OVERRIDE_SPELLS)
                            ? sOverrideSpellDataStore.LookupEntry(uint32(given.MiscValue)) : nullptr;
                        if (!data)
                            continue;
                        for (int32 const spellId : data->Spells)
                            if (SpellInfo const* const button = spellId ? sSpellMgr->GetSpellInfo(uint32(spellId), DIFFICULTY_NONE) : nullptr)
                                for (SpellEffectInfo const& effect : button->GetEffects())
                                    if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2)) && effect.MiscValue > 0)
                                        built.insert(uint32(effect.MiscValue));
                    }
                } while (result->NextRow());
            return built;
        }();
        return credited.contains(entry);
    }

    bool MonsterObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            return false;
        int32 const data = bot->GetQuestObjectiveData(objective);
        if (data >= objective.Amount)
            return false;

        uint32 const entry = uint32(objective.ObjectID);
        // An objective that already gained credit is deliverable by definition, unless a spell kill-credit
        // effect is what credits it: that credit came from the quest item's own use, and the next credit
        // needs the next use.
        if (data > 0 && !GetSpellCreditIndex().contains(entry))
            return false;

        return !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty() && !SaiCreditsCreature(entry)
            && !SaiSummonsCreatureOnApproach(entry)            // The bot's arrival summons it
            && !SummoningTalkNpc(objective)                    // A talk of the same quest summons it
            && !GetSpellClickCreditIndex().contains(entry)     // A script-summoned creature the bot spell-clicks
            && !SpawnedGameObjectSpellCredits(entry)           // A spawned object whose use casts a spell that credits it
            && !SaiGivesCreditButton(entry);                   // An extra action button the bot presses
    }
    /// The give-up detail for the objectives above. A give-up row is recorded per quest, and
    /// "objective total 0 at the give-up after 3 rewind(s)" does not say which objective or why.
    /// For 26674/26720/26777 the answer is the whole defect: their creatures are unspawned
    /// kill-credit placeholders (43860 "Lurking Worgen Kill Credit", 43930 "Forlorn Spirit Kill
    /// Credit") or a boss the world never places (315 Stalvan Mistmantle), so neither the bot nor
    /// a real player can credit them from this data. The controller does try the interaction such
    /// a quest's own step names before this detail is written - a priced gossip option, a scripted
    /// gameobject at the step's guide point and the quest's own item
    /// (`CreditGossipObjective`, `CreditGameObjectDeliveredObjective`, `TryUseQuestItemOnObjective`)
    /// - so a row that carries it means those credited nothing *and* no creature can be killed for
    /// the objective either.
    std::string DescribeUndeliverableObjective(uint32 objectiveId, uint32 entry)
    {
        std::string result = "objective " + std::to_string(objectiveId) + " (creature " + std::to_string(entry)
            + ") has no spawn anywhere, no creature_template names " + std::to_string(entry)
            + " in KillCredit1/KillCredit2 and no smart_scripts action 33 credits it";
        // A spell kill-credit effect is the one source left that the objective's checks above do not search.
        auto const& spells = GetSpellCreditIndex();
        if (auto const itr = spells.find(entry); itr != spells.end())
            result += "; kill-credit effect of spell " + JoinCapped(itr->second, [](uint32 id) { return std::to_string(id); })
                + " names it";
        else
            result += "; no spell kill-credit effect names it either, so no credit source exists in the world data"
                " (a C++ creature script is not searched)";
        return result;
    }

    std::string DescribeUndeliverableObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!bot || !quest)
            return "";

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (!MonsterObjectiveIsUndeliverable(bot, objective))
                continue;

            if (!result.empty())
                result += "; ";
            result += DescribeUndeliverableObjective(objective.ID, uint32(objective.ObjectID));
        }

        return result;
    }
}

namespace
{
        /// The spells a trait node grants (TraitDefinition.SpellID): the client's trait UI learns them.
        std::unordered_set<uint32> const& GetTraitDefinitionSpells()
        {
            static std::unordered_set<uint32> const spells = []
            {
                std::unordered_set<uint32> result;
                for (TraitDefinitionEntry const* definition : sTraitDefinitionStore)
                    if (definition->SpellID > 0)
                        result.insert(uint32(definition->SpellID));
                return result;
            }();
            return spells;
        }

        /// The spells the gossip options of the spawned C++-scripted creatures carry (`gossip_menu_option`.`SpellID`): picking
        /// such an option gives the player the criterion of gaining the spell's aura.
        std::unordered_set<uint32> const& GetScriptedGossipOptionSpells()
        {
            static std::unordered_set<uint32> const spells = []
            {
                std::unordered_set<uint32> result;
                for (auto const& [entry, info] : sObjectMgr->GetCreatureTemplates())
                    if (info.ScriptID && !info.GossipMenuIds.empty() && CreatureEntryIsSpawned(entry))
                        for (uint32 const menuId : info.GossipMenuIds)
                            for (auto const& [_, option] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                                if (option.SpellID && *option.SpellID > 0)
                                    result.insert(uint32(*option.SpellID));
                return result;
            }();
            return spells;
        }

        /// The first criterion under \a tree that nothing server-side delivers to a bot, as "criteria 56161 (earn
        /// achievement 16668, which has no criteria tree)"; empty when the tree has a credit source. An achievement with
        /// no criteria tree is earned by nothing the server runs; an aura that only a trait node's spell gives is learned
        /// in the client's trait UI, unless a creature's gossip option gives it. Every other criterion type counts as deliverable.
        std::string CriteriaTreeMissingCredit(CriteriaTree const* tree, uint32 depth = 0)
        {
            if (!tree || depth > 8)
                return "";
            if (::Criteria const* criteria = tree->Criteria)
            {
                CriteriaEntry const* entry = criteria->Entry;
                switch (CriteriaType(entry->Type))
                {
                    case CriteriaType::EarnAchievement:
                    {
                        AchievementEntry const* achievement = sAchievementStore.LookupEntry(uint32(entry->Asset.AchievementID));
                        if (!achievement || !achievement->CriteriaTree)
                            return "criteria " + std::to_string(criteria->ID) + " (earn achievement "
                                + std::to_string(entry->Asset.AchievementID) + ", which has no criteria tree)";
                        std::string const inner = CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(achievement->CriteriaTree), depth + 1);
                        return inner.empty() ? "" : "criteria " + std::to_string(criteria->ID) + " (earn achievement "
                            + std::to_string(entry->Asset.AchievementID) + ": " + inner + ")";
                    }
                    case CriteriaType::GainAura:
                        if (GetTraitDefinitionSpells().contains(uint32(entry->Asset.SpellID))
                            && !GetScriptedGossipOptionSpells().contains(uint32(entry->Asset.SpellID)))
                            return "criteria " + std::to_string(criteria->ID) + " (gain aura " + std::to_string(entry->Asset.SpellID)
                                + ", a trait node's spell learned in the client's trait UI)";
                        return "";
                    default:
                        return "";
                }
            }
            if (tree->Children.empty())
                return "criteria tree " + std::to_string(tree->ID) + " has no criteria";

            // Complete All needs every child; every other operator is met by one child that has a source.
            bool const all = tree->Entry && CriteriaTreeOperator(tree->Entry->Operator) == CriteriaTreeOperator::CompleteAll;
            std::string first;
            for (CriteriaTree const* child : tree->Children)
            {
                std::string const missing = CriteriaTreeMissingCredit(child, depth + 1);
                if (all && !missing.empty())
                    return missing;
                if (!all && missing.empty())
                    return "";
                if (first.empty())
                    first = missing;
            }
            return all ? "" : first;
        }

        bool TalkToObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            if (objective.Type != QUEST_OBJECTIVE_TALKTO || objective.ObjectID <= 0 || bot->GetQuestObjectiveData(objective) > 0)
                return false;
            uint32 const entry = uint32(objective.ObjectID);
            return !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty();
        }

        bool AreaTriggerObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_AREA_TRIGGER_ENTER && objective.ObjectID > 0
                && !bot->IsQuestObjectiveComplete(objective.QuestID, objective.ID)
                && !BotGuideMgr::EnterAreaTriggerCanAppear(uint32(objective.ObjectID));
        }

        bool CriteriaTreeObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            if (objective.Type != QUEST_OBJECTIVE_CRITERIA_TREE || objective.ObjectID <= 0 || bot->GetQuestObjectiveData(objective) > 0)
                return false;
            return !CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(uint32(objective.ObjectID))).empty();
        }
}

namespace BotQuestDetail
{
    bool ScriptedGossipCreditsCriteriaTree(uint32 npcEntry, uint32 criteriaTreeId)
    {
        CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(npcEntry);
        CriteriaTree const* const tree = sCriteriaMgr->GetCriteriaTree(criteriaTreeId);
        if (!npc || !npc->ScriptID || !tree)
            return false;
        bool credits = false;
        CriteriaMgr::WalkCriteriaTree(tree, [&](CriteriaTree const* node)
        {
            if (!node->Criteria || CriteriaType(node->Criteria->Entry->Type) != CriteriaType::GainAura)
                return;
            for (uint32 const menuId : npc->GossipMenuIds)
                for (auto const& [_, option] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                    if (option.SpellID && *option.SpellID == node->Criteria->Entry->Asset.SpellID)
                        credits = true;
        });
        return credits;
    }

    bool ObjectiveIsUncreditable(Player* bot, QuestObjective const& objective)
    {
        return MonsterObjectiveIsUndeliverable(bot, objective) || TalkToObjectiveIsUndeliverable(bot, objective)
            || CriteriaTreeObjectiveIsUndeliverable(bot, objective) || AreaTriggerObjectiveIsUndeliverable(bot, objective);
    }

    bool QuestScriptMayCredit(QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(objective.QuestID);
        if (!quest || !quest->GetScriptId())
            return false;
        std::string const& script = sObjectMgr->GetScriptName(quest->GetScriptId());
        return !script.empty() && script != "SmartQuest" && GetSpellCreditIndex().contains(uint32(objective.ObjectID));
    }

    std::string DescribeUncreditableObjective(QuestObjective const& objective)
    {
        uint32 const entry = objective.ObjectID > 0 ? uint32(objective.ObjectID) : 0;
        switch (objective.Type)
        {
            case QUEST_OBJECTIVE_TALKTO:
                return "objective " + std::to_string(objective.ID) + " (talk to creature " + std::to_string(entry)
                    + ") has no spawn of " + std::to_string(entry) + " anywhere and no creature_template names it in"
                    " KillCredit1/KillCredit2, so nothing a bot talks to credits it";
            case QUEST_OBJECTIVE_AREA_TRIGGER_ENTER:
                return "objective " + std::to_string(objective.ID) + " (enter areatrigger " + std::to_string(entry)
                    + ") has no spawn of that areatrigger anywhere and no spell makes it";
            case QUEST_OBJECTIVE_CRITERIA_TREE:
                return "objective " + std::to_string(objective.ID) + " (criteria tree " + std::to_string(entry) + ") needs "
                    + CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(entry)) + ", which nothing server-side delivers";
            default:
                return DescribeUndeliverableObjective(objective.ID, entry);
        }
    }

    std::vector<QuestObjective const*> UncreditableObjectives(Player* bot, uint32 questId)
    {
        std::vector<QuestObjective const*> result;
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return result;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && objective.StorageIndex >= 0
                && ObjectiveIsUncreditable(bot, objective))
                result.push_back(&objective);
        return result;
    }
// A pure turn-in quest: QUEST_TYPE_TURNIN, no objective that is required, and no gameobject starter
// nor a creature starter that is not also its ender. Only such a quest is handed in at its ender by
// an `accept` step; every other turn-in-typed quest accepts through the normal path. A starter that
// is its own ender (King Genn Greymane 36332, 14375) is the client's case too: the questgiver offers
// a turn-in-typed quest straight as its hand-in (WorldSession::HandleQuestgiverQueryQuestOpcode).
bool IsPureTurnInQuest(Quest const* quest)
{
    if (!quest || !quest->IsTurnIn())
        return false;
    if (sBotGuideMgr->GetQuestStarterGameObject(quest->GetQuestId()))
        return false;
    for (uint32 starter : sBotGuideMgr->GetQuestStarters(quest->GetQuestId()))
        if (!IsQuestEnderCreature(quest->GetQuestId(), starter))
            return false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
            return false;
    return true;
}
}

void BotQuestDetail::BuildCreatureIndexes()
{
    GetCreatureLootIndex();
    GetReferenceLootIndex();
    GetCreatureLootIdIndex();
    GetKillCreditIndex();
    GetCreatureSpawnIndex();
    GetGameObjectLootIndex();
    GetGameObjectSpellLootIndex();
    GetSaiCreditIndex();
    GetSaiItemIndex();
    GetGameObjectSaiItemIndex();
    BuildSpellCasterIndex();
    SaiSummonsCreatureOnApproach(0);
    SaiGivesCreditButton(0);
    GetSpellCreditIndex();
    GetSpellClickCreditIndex();
    TransportEntriesBySpawnMap();
    BuildOwnedSummonIndex();
}
