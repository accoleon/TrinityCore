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
// BotQuestMgr: taking a quest - DoAccept, its starters, the adventure map, game object and item quest sources.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotHazardMgr.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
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

namespace BotQuestDetail
{
    int64 QuestLevelOf(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        return quest ? int64(bot->GetQuestLevel(quest)) : 0;
    }
}

namespace
{
    /// The maps \a entry's `gameobject` rows stand on, built once from the
    /// ObjectMgr's spawn store like the creature index above. A quest's starter
    /// boards are one entry per city, so this tells the accept step which of
    /// them belongs to the map the bot is on.
    bool HasGameObjectSpawnOnMap(uint32 entry, uint32 mapId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& pair : sObjectMgr->GetAllGameObjectData())
            {
                std::vector<uint32>& maps = built[pair.second.id];
                if (std::ranges::find(maps, pair.second.mapId) == maps.end())
                    maps.push_back(pair.second.mapId);
            }
            return built;
        }();

        auto itr = index.find(entry);
        return itr != index.end() && std::ranges::find(itr->second, mapId) != itr->second.end();
    }

    bool HasCreatureSpawnOnMap(uint32 entry, uint32 mapId)
    {
        return std::ranges::any_of(GetCreatureSpawnPoints(entry),
            [mapId](BotCreatureSpawnPoint const& point) { return point.Map == mapId; });
    }

    /// Of a quest's starter creature entries, the one the accept step uses: the
    /// nearest one found within BOT_NPC_SEARCH_RANGE, else the first with a spawn
    /// on the bot's map, else the first with a spawn anywhere, else the lowest.
    /// The lowest entry alone can be an unspawned one (quest 12973's 30107 Brann,
    /// while 30382 Brann stands at the guide point), and one entry per quest made
    /// the step search for a creature that does not exist. 0 when there is none.
    uint32 PickStarterCreature(Player* bot, std::vector<uint32> const& entries)
    {
        if (entries.empty())
            return 0;
        if (entries.size() == 1)
            return entries.front();

        Creature* nearest = nullptr;
        for (Creature* found : NearestOfEachEntry(bot, entries, BOT_NPC_SEARCH_RANGE, true))
            if (found)
                if (!nearest || bot->GetDistance(found) < bot->GetDistance(nearest))
                    nearest = found;
        if (nearest)
            return nearest->GetEntry();

        for (uint32 entry : entries)
            if (HasCreatureSpawnOnMap(entry, bot->GetMapId()))
                return entry;
        for (uint32 entry : entries)
            if (!GetCreatureSpawnPoints(entry).empty())
                return entry;
        return entries.front();
    }

    /// Why WorldSession::HandleQuestgiverAcceptQuestOpcode rejected the accept.
    /// Mirrors the handler's early returns in the same order so the logged
    /// reason names the check that actually failed. \a giver is a creature, a
    /// gameobject or a carried item - the handler resolves all three - so the
    /// "does not start this quest" wording names the relation of the kind it is
    /// (an `Item` is an `Object` but not a `WorldObject`, hence the parameter).
    std::string ExplainAcceptFailure(Player* bot, Object* giver, Quest const* quest)
    {
        if (!giver)
            return "no quest giver object";
        if (!giver->hasQuest(quest->GetQuestId()))
        {
            switch (giver->GetTypeId())
            {
                case TYPEID_ITEM:
                    return "item does not start this quest (not ItemSparse.StartQuestID)";
                case TYPEID_GAMEOBJECT:
                    return "gameobject does not start this quest (no gameobject_queststarter row)";
                default:
                    return "giver does not start this quest (no creature_queststarter row)";
            }
        }
        if (!bot->CanInteractWithQuestGiver(giver))
            return "cannot interact with giver (distance, npc flag or state)";
        if (!bot->CanTakeQuest(quest, false))
            return "CanTakeQuest false (prerequisite, level or condition)";
        if (!bot->CanAddQuest(quest, false))
            return "CanAddQuest false (quest log full or missing item)";
        return "accept handler rejected";
    }

    /// The members of exclusive group \a groupId with \a bot's state for each, as
    /// "26213 (none), 26214 (none)". `Player::SatisfyQuestDependentPreviousQuests`
    /// demands *every* member of a negative (each-from-all) group be rewarded, so
    /// naming them and their state is what makes such a refusal actionable.
    std::string DescribeExclusiveGroupMembers(Player* bot, int32 groupId)
    {
        std::string result;
        auto bounds = sObjectMgr->GetExclusiveQuestGroupBounds(groupId);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            uint32 const memberId = itr->second;
            if (!result.empty())
                result += ", ";
            result += std::to_string(memberId) + " ("
                + (bot->IsQuestRewarded(memberId) ? "rewarded" : QuestStatusName(bot->GetQuestStatus(memberId))) + ")";
        }

        return result.empty() ? std::string("no member") : result;
    }

    /// Why `Player::SatisfyQuestDependentPreviousQuests` refuses \a quest for
    /// \a bot: the dependent previous quests (the quests whose `NextQuestID` points
    /// at this one) with their state, plus the exclusive-group rule the core applies
    /// to them - any single member when the group is positive, *every* member when
    /// it is negative (the core's each-from-all branch). That negative branch is the
    /// gate quest 26215 was refused by: 26213 and 26214 both carry group -26213, so
    /// nothing short of every member rewarded opens it, which is why the detail has
    /// to name the group and not just say "a dependent quest".
    std::string DescribeDependentPreviousQuests(Player* bot, Quest const* quest)
    {
        std::string members;
        std::vector<int32> eachFromAllGroups;

        for (uint32 prevId : quest->DependentPreviousQuests)
        {
            if (!members.empty())
                members += ", ";
            members += std::to_string(prevId) + " ("
                + (bot->IsQuestRewarded(prevId) ? "rewarded" : QuestStatusName(bot->GetQuestStatus(prevId))) + ")";

            if (Quest const* prev = sObjectMgr->GetQuestTemplate(prevId))
            {
                int32 const group = prev->GetExclusiveGroup();
                if (group < 0
                    && std::find(eachFromAllGroups.begin(), eachFromAllGroups.end(), group) == eachFromAllGroups.end())
                    eachFromAllGroups.push_back(group);
            }
        }

        std::string result = "dependent previous quests " + members;

        if (eachFromAllGroups.empty())
            return result + ": the core wants at least one of them rewarded";

        for (int32 group : eachFromAllGroups)
            result += "; exclusive group " + std::to_string(group)
                + " is each-from-all, so the core demands every member rewarded: "
                + DescribeExclusiveGroupMembers(bot, group);

        return result;
    }

    /// Why `Player::SatisfyQuestDependentBreadcrumbQuests` refuses \a quest for
    /// \a bot: the breadcrumb quests towards it that are on its log (the core's
    /// intended path to the quest, so taking it directly is a correct skip).
    std::string DescribeDependentBreadcrumbQuests(Player* bot, Quest const* quest)
    {
        std::string result;
        for (uint32 breadcrumbId : quest->DependentBreadcrumbQuests)
        {
            QuestStatus const status = bot->GetQuestStatus(breadcrumbId);
            if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
                continue;

            if (!result.empty())
                result += ", ";
            result += std::to_string(breadcrumbId) + " (" + QuestStatusName(status) + ")";
        }

        return result.empty() ? std::string("no breadcrumb quest with a state the core refuses on") : result;
    }

    /// Which gates of `Player::CanTakeQuest(quest, false)` reject \a quest for
    /// \a bot, listed by name. The accept step has four exits; this is what makes the fourth one say *why* (level, race,
    /// prerequisite, condition, ...) instead of just skipping the quest.
    ///
    /// The gates a *data* fix can satisfy are listed by hand. The ones no fix can -
    /// an exclusive group, a dependent-quest chain, a timed quest, a
    /// day/week/month/seasonal cooldown - are asked of the core itself
    /// (`Player::SatisfyQuest*` are the very predicates `CanTakeQuest` calls, all of
    /// them side-effect free with `msg = false`), because a hand-written copy had
    /// drifted: quest 26215 recorded "no inspected gate failed (exclusive group,
    /// cooldown or dependent quest)" for a day while the real gate was its
    /// dependent previous quests' each-from-all exclusive group.
    ///
    /// \a noGateFailed is set when no gate a data fix could satisfy failed, i.e. the
    /// refusal is a correct skip (`TakeQuestFailure::Structural`) rather than a
    /// defect - which is what `ClassifyTakeQuestFailure` reads it as. Purely
    /// diagnostic.
    std::string DescribeTakeQuestGates(Player* bot, Quest const* quest, bool* noGateFailed = nullptr)
    {
        uint32 const questId = quest->GetQuestId();
        std::vector<std::string> failed;

        // How many of `failed` are the structural gates below. Every hand-written
        // gate above them is a quest-data defect, so "no *defect* gate failed" is
        // exactly "every failed gate is structural".
        uint32 structuralGates = 0;

        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, questId, bot))
            failed.emplace_back("disabled in the disables table");

        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_REWARDED)
            failed.emplace_back("already rewarded");
        else if (status != QUEST_STATUS_NONE)
            failed.emplace_back(std::string("already in the quest log (") + QuestStatusName(status) + ")");

        // A positive exclusive group is one-from-all: another member already on the
        // log or rewarded makes this one a correct skip. The negative form is not
        // what the core checks here either (it belongs to the dependent-quest gate
        // below).
        if (!bot->SatisfyQuestExclusiveGroup(quest, false))
        {
            failed.emplace_back("exclusive group " + std::to_string(quest->GetExclusiveGroup())
                + ": another member of it is already on the log or rewarded");
            ++structuralGates;
        }

        uint32 const reqClass = quest->GetAllowableClasses();
        if (reqClass && !(reqClass & bot->GetClassMask()))
            failed.emplace_back("class mask " + std::to_string(reqClass) + " excludes this class");

        if (!quest->GetAllowableRaces().HasRace(bot->GetRace()))
            failed.emplace_back("race mask does not allow race " + std::to_string(uint32(bot->GetRace())));

        int32 const minLevel = bot->GetQuestMinLevel(quest);
        if (bot->GetLevel() < minLevel)
            failed.emplace_back("level " + std::to_string(bot->GetLevel()) + " below min level "
                + std::to_string(minLevel));
        if (quest->GetMaxLevel() && bot->GetLevel() > quest->GetMaxLevel())
            failed.emplace_back("level " + std::to_string(bot->GetLevel()) + " above max level "
                + std::to_string(quest->GetMaxLevel()));

        if (uint32 const skill = quest->GetRequiredSkill();
            skill && bot->GetSkillValue(skill) < quest->GetRequiredSkillValue())
            failed.emplace_back("skill " + std::to_string(skill) + " below "
                + std::to_string(quest->GetRequiredSkillValue()));

        if (uint32 const faction = quest->GetRequiredMinRepFaction();
            faction && bot->GetReputationMgr().GetReputation(faction) < quest->GetRequiredMinRepValue())
            failed.emplace_back("reputation with faction " + std::to_string(faction) + " below min");

        if (uint32 const faction = quest->GetRequiredMaxRepFaction();
            faction && bot->GetReputationMgr().GetReputation(faction) >= quest->GetRequiredMaxRepValue())
            failed.emplace_back("reputation with faction " + std::to_string(faction) + " at or above max");

        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                failed.emplace_back("prerequisite quest " + std::to_string(prevId) + " not "
                    + (prev > 0 ? "rewarded" : "in progress") + " (it is "
                    + QuestStatusName(bot->GetQuestStatus(prevId)) + ")");
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                failed.emplace_back("breadcrumb target quest " + std::to_string(targetId) + " is not available");
        }

        // The quests that name this one as their `NextQuestID`. The core wants at
        // least one of them rewarded - and, for the ones in a *negative*
        // exclusive group, every member of that group (the each-from-all branch).
        if (!bot->SatisfyQuestDependentPreviousQuests(quest, false))
        {
            failed.emplace_back(DescribeDependentPreviousQuests(bot, quest));
            ++structuralGates;
        }

        // The breadcrumbs that lead here. A bot already on one of them reaches the
        // quest through that path, so taking it directly is a correct skip.
        if (!bot->SatisfyQuestDependentBreadcrumbQuests(quest, false))
        {
            failed.emplace_back("a breadcrumb quest towards this one is on the log ("
                + DescribeDependentBreadcrumbQuests(bot, quest) + ")");
            ++structuralGates;
        }

        if (!bot->SatisfyQuestTimed(quest, false))
        {
            failed.emplace_back("another timed quest is in progress (the core allows one timed quest at a time)");
            ++structuralGates;
        }

        if (!sConditionMgr->IsObjectMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_QUEST_AVAILABLE, questId, bot))
            failed.emplace_back("the quest's availability conditions are not met");

        // The reset cooldowns, asked of the core so the four `IsDaily`/`IsWeekly`/
        // `IsMonthly`/`IsSeasonal` flag combinations and their per-player lists are
        // the core's own answer rather than a copy of it.
        if (!sWorldQuestMgr->IsAvailable(questId))
        {
            failed.emplace_back("the world quest is not active");
            ++structuralGates;
        }
        if (!sWorldQuestMgr->MeetsCondition(bot, questId))
        {
            failed.emplace_back("the client's condition of the world quest is not met");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestDay(quest, false))
        {
            failed.emplace_back("daily cooldown: the quest is in the bot's completed-daily list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestWeek(quest, false))
        {
            failed.emplace_back("weekly cooldown: the quest is in the bot's completed-weekly list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestMonth(quest, false))
        {
            failed.emplace_back("monthly cooldown: the quest is in the bot's completed-monthly list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestSeasonal(quest, false))
        {
            failed.emplace_back("seasonal cooldown: the quest is in the bot's completed-seasonal list for event "
                + std::to_string(uint32(quest->GetEventIdForQuest())));
            ++structuralGates;
        }

        if (quest->GetExpansion() > 0 && bot->GetSession()->GetExpansion() < uint8(quest->GetExpansion()))
            failed.emplace_back("needs expansion " + std::to_string(quest->GetExpansion()) + ", session has "
                + std::to_string(uint32(bot->GetSession()->GetExpansion())));

        // The flag is what tells a correct skip (an exclusive group, a dependent
        // quest, a cooldown) from a defect, so it is exactly "every failed gate is
        // one of the structural ones".
        if (noGateFailed)
            *noGateFailed = (failed.size() == structuralGates);

        if (failed.empty())
        {
            std::string result = bot->CanTakeQuest(quest, false)
                ? std::string("no gate failed but the quest cannot be taken")
                : std::string("no inspected gate failed but the core still refuses the quest");

            return result;
        }

        std::string result;
        for (std::string const& reason : failed)
        {
            if (!result.empty())
                result += "; ";
            result += reason;
        }

        return result;
    }
}

namespace BotQuestDetail
{
    bool IsQuestStarterCreature(uint32 questId, uint32 npcEntry)
    {
        if (!npcEntry)
            return false;

        QuestRelations* relations = sObjectMgr->GetCreatureQuestRelationMapHACK();
        if (!relations)
            return false;

        auto const range = relations->equal_range(npcEntry);
        for (auto itr = range.first; itr != range.second; ++itr)
            if (itr->second == questId)
                return true;

        return false;
    }
}

namespace
{
    char const* const PROBLEM_QUEST_MISSING = "quest_missing";
    char const* const PROBLEM_NO_STARTER = "no_starter";
    char const* const PROBLEM_PREREQ_MISSING = "prereq_missing";
    char const* const PROBLEM_NOT_TAKEABLE = "not_takeable";
    char const* const PROBLEM_QUEST_DECLINED = "quest_declined";
    /// The accept step's giver was in range, the bot drove the core's own accept
    /// handler at it, and the core still refused - so the quest never entered the log
    /// even though there was nowhere left to walk. The handler's refusals are silent
    /// `return`s (`WorldSession::HandleQuestgiverAcceptQuestOpcode`), and the step
    /// would spend its whole budget retrying them and then skip the quest with
    /// nothing written; the `detail` names the gate that refused it through
    /// `ExplainAcceptFailure`, exactly like `reward_rejected` does for a refused
    /// reward. A quest whose accept fails this way is invisible to the ledger
    /// otherwise - the silent-refusal defect class.
    char const* const PROBLEM_ACCEPT_REFUSED = "accept_refused";

    /// Why `Player::CanTakeQuest(quest, false)` rejected \a quest for \a bot,
    /// reduced to what the ledger cares about. The compiler flattens the guide's
    /// conditionals, so one step group holds one `accept` per class/race variant:
    /// a variant this bot is not meant to take is a *correct* skip, while a
    /// missing prerequisite is the head of a chain that silently cascades into
    /// every step behind it (the defect that left the Goldshire chain stuck).
    /// Mirrors the gates DescribeTakeQuestGates lists, in the same precedence - a
    /// variant skip wins, because it says nothing about the quest's data.
    ///
    /// An unsatisfied prerequisite chain that reaches a quest outside the bot's race or
    /// class (its mask excludes the bot, `NeverOfferedPrerequisiteHead`) is a variant
    /// skip; any other unsatisfied prerequisite is `Prerequisite`.
    enum class TakeQuestFailure
    {
        Variant,        // correct skip: not this bot's class, race or level band
        Prerequisite,   // a PrevQuestID / breadcrumb target / dependent previous quest (NextQuestID) the bot lacks
        Structural,     // correct skip: a quest disabled for the bot, a failing positive exclusive group (whatever else fails), or every
                        // inspected gate passes and the core still refuses it (a cooldown)
        Other           // reputation, skill, condition, ... - a defect
    };

    TakeQuestFailure ClassifyTakeQuestFailure(Player* bot, Quest const* quest)
    {
        uint32 const reqClass = quest->GetAllowableClasses();
        if (reqClass && !(reqClass & bot->GetClassMask()))
            return TakeQuestFailure::Variant;

        if (!quest->GetAllowableRaces().HasRace(bot->GetRace()))
            return TakeQuestFailure::Variant;

        if (bot->GetLevel() < bot->GetQuestMinLevel(quest))
            return TakeQuestFailure::Variant;
        if (quest->GetMaxLevel() && bot->GetLevel() > quest->GetMaxLevel())
            return TakeQuestFailure::Variant;

        // A quest the disables table turns off for the bot is one the server withholds on purpose: a correct
        // skip, not a data defect the bot should stop on.
        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, quest->GetQuestId(), bot))
            return TakeQuestFailure::Structural;

        // A positive exclusive group another member of which the bot holds or was rewarded is structural
        // whatever other gate also fails.
        if (!bot->SatisfyQuestExclusiveGroup(quest, false))
            return TakeQuestFailure::Structural;

        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                return NeverOfferedPrerequisiteHead(bot, quest) ? TakeQuestFailure::Variant
                                                                : TakeQuestFailure::Prerequisite;
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                return TakeQuestFailure::Prerequisite;
        }

        // A dependent previous quest (a quest whose NextQuestID is this one) the bot lacks: a prerequisite
        // the route can walk back to, or - when every member is one the bot can never be offered - another
        // race's or class's variant, as for a PrevQuestID chain.
        if (!bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return GetBlockingDependentPrevious(bot, quest) ? TakeQuestFailure::Prerequisite
                                                            : TakeQuestFailure::Variant;

        // Nothing this function inspects is failing, so the core's refusal - if there is one - is
        // structural (an exclusive group, a cooldown) and a bot is right to skip
        // the quest rather than to treat it as broken data.
        bool noGateFailed = false;
        DescribeTakeQuestGates(bot, quest, &noGateFailed);
        if (noGateFailed && !bot->CanTakeQuest(quest, false))
            return TakeQuestFailure::Structural;

        return TakeQuestFailure::Other;
    }

    /// The `no_starter` detail: nothing at all starts this quest. A
    /// gameobject-only starter (a wanted poster, a corpse) is handled by DoAccept;
    /// it only reaches the ledger when the core refuses the
    /// interaction, and then DescribeGameObjectQuestSource names the reason.
    std::string DescribeMissingStarter(uint32 questId)
    {
        return "quest " + std::to_string(questId)
            + ": no creature_queststarter row, no gameobject_queststarter row and no item whose"
              " StartQuestID is this quest";
    }
}

namespace BotQuestDetail
{
    std::string DescribeQuestGiverInteraction(Player* bot, Object* source)
    {
        std::string facts;

        if (Creature* creature = source->ToCreature())
            facts = std::to_string(uint32(bot->GetDistance(creature))) + " yd away, "
                + (creature->IsAlive() ? "alive" : "dead")
                + (creature->IsInCombat() ? ", in combat" : ", out of combat")
                + (creature->GetCharmerGUID().IsEmpty() ? "" : ", charmed")
                + ", npcflag " + std::to_string(uint32(creature->GetNpcFlags()))
                + ", reaction " + std::to_string(uint32(creature->GetReactionTo(bot)));
        else if (GameObject* go = source->ToGameObject())
        {
            float const adjusted = bot->GetDistance(go);
            float const exact = bot->GetExactDist(go);
            facts = std::to_string(uint32(adjusted)) + " yd away";
            if (exact - adjusted > 0.5f)
                facts += " (the controller's reach-adjusted number: the core measures positions, "
                    + std::to_string(uint32(exact)) + " yd)";
            facts += ", gameobject type " + std::to_string(uint32(go->GetGoType()));

            // Name *which* condition of Player::CanInteractWithQuestGiver refused
            // the interaction, in the core's own order. The distance alone is not
            // the answer and it is what hid this bucket: the controller reports a
            // *reach-adjusted* distance, while for a gameobject the core asks
            // whether the bot's position is inside the display box expanded by the
            // interaction distance (GameObject::IsAtInteractDistance) - and that
            // distance is the QUESTGIVER's 5.56 yd only until
            // GameObject::GetSpellForLock replaces it with the range of a spell
            // *this bot knows* whose OPEN_LOCK effect matches the gameobject's
            // lock. For quest 26753 the Lightforged Arch's
            // lock 43 matches a kneeling-open spell of the bot's, the bot stands
            // on the crypt roof 5 yd above the arch, and the controller's own
            // "3 yd" is inside a box the core no longer accepts.
            if (go->GetGOInfo()->IconName == "Point")
                facts += " (a Point-icon gameobject, which the core never lets a player interact with)";
            else if (!go->IsQuestGiverObject())
                facts += " (not QUESTGIVER nor a GOOBER without page or gossip, so the core never lets a player use it as a quest giver)";
            else if (!go->IsInMap(bot))
                facts += " (the gameobject is not on the bot's map)";
            else if (!bot->InSamePhase(go))
                facts += " (the gameobject is in another phase: the bot's phase set does not contain it)";
            else if (!go->IsAtInteractDistance(bot))
            {
                SpellInfo const* const lockSpell = go->GetSpellForLock(bot);
                facts += " (the bot is outside the core's interact volume for it: the display box plus ";
                if (lockSpell)
                    facts += std::to_string(lockSpell->GetMaxRange(lockSpell->IsPositive()))
                        + " yd, the range of spell " + std::to_string(lockSpell->Id)
                        + " which this bot knows and which matches the gameobject's lock - not the QUESTGIVER's "
                        + std::to_string(go->GetInteractionDistance()) + " yd";
                else
                    facts += std::to_string(go->GetInteractionDistance()) + " yd";
                facts += "; the bot is at z " + std::to_string(bot->GetPositionZ())
                    + ", the gameobject at z " + std::to_string(go->GetPositionZ()) + ")";
            }
        }
        else
            facts = "not a creature or a gameobject";

        if (!bot->IsInWorld())
            facts += ", the bot is not in the world";
        if (bot->IsInFlight())
            facts += ", the bot is on a flight";

        return facts;
    }
}

namespace
{
    /// True when `gameobject_questitem` lists \a itemId as a quest item a gameobject
    /// contains (the list the client shows as the gameobject's quest items). Used only
    /// by the `no_drop_source` detail: such a gameobject has no loot table to loot, so
    /// the item is not obtainable through the core's loot path at all.
    bool HasGameObjectQuestItem(uint32 itemId)
    {
        static std::unordered_set<uint32> const items = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_set<uint32> built;
            for (auto const& pair : *sObjectMgr->GetGameObjectQuestItemMap())
                built.insert(pair.second.begin(), pair.second.end());
            BotEvent("Debug", "startup", "gameobject_quest_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return items.contains(itemId);
    }

    /// The creatures the client itself lists \a itemId on (`creature_questitem`,
    /// imported from the client's `Creature.db2` `QuestItem` array), as
    /// "Name (entry)" joined for the diagnostics - the shape the item-objective
    /// hunt's *opposite* half needs. The reason key's biggest group is exactly
    /// this: the client's own list names a creature, the guide sends the bot to
    /// kill that creature, and only the `creature_loot_template` row is missing
    /// (the classic row shape for such a pair is `QuestRequired = 1`,
    /// `Chance = 100`). Empty for an item the client lists nowhere, which is the
    /// other two shapes. At most 5 carriers, lowest entry first; one creature
    /// carries the same item once per difficulty, hence the de-duplication.
    std::string GetCreatureQuestItemCarriers(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [key, items] : sObjectMgr->GetCreatureQuestItemMap())
                for (uint32 item : items)
                    built[item].push_back(key.first);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "creature_quest_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();

        std::string carriers;
        auto itr = index.find(itemId);
        if (itr == index.end())
            return carriers;

        uint32 shown = 0;
        for (uint32 entry : itr->second)
        {
            if (shown++ >= 5)
                break;
            CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(entry);
            std::string const name = tmpl ? tmpl->Name : std::string();
            if (!carriers.empty())
                carriers += ", ";
            carriers += name.empty() ? std::to_string(entry) : name + " (" + std::to_string(entry) + ")";
        }
        return carriers;
    }
}

namespace BotQuestDetail
{
    std::string DescribeMissingDropSource(uint32 itemId)
    {
        if (HasGameObjectQuestItem(itemId))
            return "item " + std::to_string(itemId)
                + " is only listed in gameobject_questitem (its gameobject has no loot table the core can hand out)"
                " and no creature loots it";
        if (HasGameObjectLootSource(itemId))
            return "item " + std::to_string(itemId)
                + " is in gameobject_loot_template but no gameobject_template row references that loot id,"
                " and no creature loots it";
        if (std::string const carriers = GetCreatureQuestItemCarriers(itemId); !carriers.empty())
            return "item " + std::to_string(itemId)
                + " is listed in creature_questitem on " + carriers
                + " (the client's own quest-item list) but no creature_loot_template row drops it,"
                " and no gameobject loots it";
        return "item " + std::to_string(itemId)
            + " has no drop source in creature_loot_template or a gameobject loot table";
    }

    GameObject* FindItemSourceGameObject(Player* bot, uint32 itemId, float range, bool withoutQuest,
        std::function<bool(GameObject*)> const& skip)
    {
        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;

        for (uint32 entry : GetItemSourceGameObjects(itemId, withoutQuest))
        {
            // Every spawned instance, not only the nearest: a chest the hunt skips
            // must not hide the entry's other spawns.
            std::list<GameObject*> spawns;
            bot->GetGameObjectListWithEntryInGrid(spawns, entry, range);
            for (GameObject* go : spawns)
            {
                if (!go || !go->isSpawned() || !go->InSamePhase(bot))
                    continue;
                if (!BotLootMgr::ChestOpenableBy(bot, go))
                    continue;   // restocking after its last loot: another spawn, not a wait at this one
                if (skip && skip(go))
                    continue;

                // A multi-item objective (8 bundles of wood) needs eight gameobjects:
                // the one just emptied must not be picked again, or the hunt would
                // stand at it until the step watchdog fired.
                if (Loot const* loot = go->GetLootForPlayer(bot))
                    if (loot->isLooted())
                        continue;

                float const distance = bot->GetDistance(go);
                if (!nearest || distance < nearestDistance)
                {
                    nearest = go;
                    nearestDistance = distance;
                }
            }
        }

        return nearest;
    }
}

namespace
{
    /// "1357 'Captain Sanders' Treasure Map'" (id, then name) for the diagnostics. An item
    /// the server does not know cannot be a quest source in the first place, so
    /// the name is only the readable half.
    std::string DescribeItem(uint32 itemId)
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            return "item " + std::to_string(itemId) + " '" + proto->GetDefaultLocaleName() + "'";
        return "item " + std::to_string(itemId);
    }

    /// The `no_starter` detail for an item quest source the controller could not
    /// use. The three ways that happens are different work items, so the row says
    /// which one it is:
    ///  * the bot carries the item and the core still refused the accept - the
    ///    gate `ExplainAcceptFailure` names is the reason;
    ///  * every loot row for the item needs the quest (`QuestRequired = 1`), so
    ///    the item can never drop *before* the quest it starts is accepted -
    ///    58117 of quest 26296 is exactly that (chicken and egg);
    ///  * neither loot table hands the item out at all.
    std::string DescribeItemQuestSource(Player* bot, Quest const* quest, uint32 itemId)
    {
        std::string const name = DescribeItem(itemId);

        if (Item* carried = bot->GetItemByEntry(itemId, ItemSearchLocation::Inventory))
            return name + " starts this quest and the bot carries it, but the core refused the accept ("
                + ExplainAcceptFailure(bot, carried, quest) + ")";

        if (!GetItemSourceCreatures(itemId).empty() || !GetItemSourceGameObjects(itemId).empty())
            return name + " is the only thing that starts this quest and the bot does not carry it: its loot"
                " can only be rolled for a player already on this quest (creature_loot_template /"
                " gameobject_loot_template QuestRequired = 1), so it can never drop before the quest is taken";

        return name + " is the only thing that starts this quest and the bot does not carry it: "
            + DescribeMissingDropSource(itemId);
    }

    /// The ledger wording for a target no grid search can reach: "" when the entry
    /// has at least one default-visible spawn (no phase, DEFAULT_PHASE, always-visible, inverse; the search simply has not reached it
    /// yet) or no spawn at all (a different defect: no_starter / no_drop_source).
    std::string DescribePhasedSpawns(std::string const& table, uint32 entry)
    {
        if (!entry)
            return "";

        PhasedSpawnInfo const& info = GetPhasedSpawnInfo(table, entry);
        if (!info.Spawns || info.Unphased)
            return "";

        std::string phases;
        for (uint32 phase : info.Phases)
            phases += (phases.empty() ? "" : ", ") + std::to_string(phase);

        return "entry " + std::to_string(entry) + " only spawns in phase(s) " + phases
            + " (" + table + ".PhaseId); the bot is not phased there and cannot see it";
    }

    /// The phases of \a entry's spawns when *every* spawn is phased (the case
    /// DescribePhasedSpawns explains), empty when the entry is reachable in the
    /// default phase.
    std::vector<uint32> GetPhasedSpawnPhases(std::string const& table, uint32 entry)
    {
        if (!entry)
            return {};

        PhasedSpawnInfo const& info = GetPhasedSpawnInfo(table, entry);
        if (!info.Spawns || info.Unphased)
            return {};

        return info.Phases;
    }

    /// DescribePhasedSpawns, but "" while \a bot holds one of the spawns' phases: the core
    /// (quest, spell_area, phase_area, an aura) gives the phase, the bot never adds one, and
    /// a bot already in the phase that cannot find the target is out of range, not phased out.
    std::string DescribeHiddenByBotPhase(Player const* bot, uint32 entry);
}

namespace BotQuestDetail
{
    std::string DescribePhasedAway(Player const* bot, std::string const& table, uint32 entry)
    {
        std::vector<uint32> const phases = GetPhasedSpawnPhases(table, entry);
        if (phases.empty())
            return table == "creature" ? DescribeHiddenByBotPhase(bot, entry) : "";
        for (uint32 phaseId : phases)
            if (bot->GetPhaseShift().HasPhase(phaseId))
                return "";
        return DescribePhasedSpawns(table, entry);
    }
}

namespace
{
    /// The live creature of \a entry's nearest `creature` row on the bot's map within \a range yd (2D), whatever its
    /// phase - what a grid search (FindNearestCreature: the bot's phases, 3D range) would have to find - or nullptr.
    Creature const* FindSpawnedCreatureNear(Player const* bot, uint32 entry, float range, float& dist2d)
    {
        BotCreatureSpawnPoint const* nearest = nullptr;
        dist2d = range;
        for (BotCreatureSpawnPoint const& sp : GetCreatureSpawnPoints(entry))
            if (sp.Map == bot->GetMapId())
                if (float const d = bot->GetExactDist2d(sp.X, sp.Y); d <= dist2d)
                {
                    dist2d = d;
                    nearest = &sp;
                }
        if (!nearest || !bot->GetMap())
            return nullptr;
        auto const bounds = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(nearest->SpawnId);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
            if (itr->second->IsInWorld())
                return itr->second;
        return nullptr;
    }

    /// The other side of DescribePhasedAway: \a entry spawns in the default phase, but the bot holds a phase that
    /// hides it. The core gives that phase in the bot's current area (a `spell_area` phase aura until a quest is
    /// rewarded, a phase_area row) and the bot never drops one itself, so a giver standing next to the bot is
    /// invisible to every search and no walk reaches it: the step only spends its budget unless the ledger names
    /// it. Only a live creature in the bot's own area counts (phases are per area, so one farther away may be
    /// visible once the bot gets there); "" otherwise.
    std::string DescribeHiddenByBotPhase(Player const* bot, uint32 entry)
    {
        float dist2d = 0.0f;
        Creature const* creature = FindSpawnedCreatureNear(bot, entry, BOT_NPC_SEARCH_RANGE, dist2d);
        if (!creature || !creature->IsAlive() || creature->GetAreaId() != bot->GetAreaId() || bot->InSamePhase(creature))
            return "";

        // Name what gives the bot each phase the creature lacks: a phase aura and the spell_area row applying it here.
        std::string sources;
        for (PhaseShift::PhaseRef const& phase : bot->GetPhaseShift().GetPhases())
        {
            if (creature->GetPhaseShift().HasPhase(phase.Id))
                continue;
            std::string source;
            for (AuraEffect const* effect : bot->GetAuraEffectsByType(SPELL_AURA_PHASE))
            {
                if (uint32(effect->GetMiscValueB()) != phase.Id)
                    continue;
                source = "aura " + std::to_string(effect->GetId());
                auto const areas = sSpellMgr->GetSpellAreaMapBounds(effect->GetId());
                for (auto itr = areas.first; itr != areas.second; ++itr)
                    if ((itr->second.areaId == bot->GetAreaId() || itr->second.areaId == bot->GetZoneId())
                        && itr->second.questEnd && itr->second.IsFitToRequirements(bot, bot->GetZoneId(), bot->GetAreaId()))
                    {
                        source += Trinity::StringFormat(" (spell_area {}: kept until quest {} is rewarded; it is {})", itr->second.areaId,
                            itr->second.questEnd, uint32(bot->GetQuestStatus(itr->second.questEnd)));
                        break;
                    }
                break;
            }
            sources += (sources.empty() ? "" : ", ") + std::to_string(phase.Id) + " from "
                + (source.empty() ? std::string("the area (phase_area or another aura)") : source);
        }

        return Trinity::StringFormat("entry {} (spawn {:.0f} yd away, area {}) spawns in phase(s) [{}], but the bot holds phase(s) [{}]: {}; "
            "it cannot see the creature until the core drops that phase", entry, dist2d, creature->GetAreaId(),
            PhasingHandler::FormatPhases(creature->GetPhaseShift()), PhasingHandler::FormatPhases(bot->GetPhaseShift()), sources);
    }
}

namespace BotQuestDetail
{
    std::string DescribePhasedAwayItemSource(Player const* bot, uint32 itemId, bool withoutQuest)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId, withoutQuest))
            if (std::string const detail = DescribePhasedAway(bot, "creature", entry); !detail.empty())
                return detail;
        return "";
    }
}

QuestStatus BotQuestMgr::TakeQuestFromGiver(Player* bot, Creature* giver, uint32 questId)
{
    if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
        packet.QuestGiverGUID = giver->GetGUID();
        packet.QuestID = int32(questId);
        bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);
    }

    if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        SendQuestReward(bot, giver->GetGUID(), questId);

    return bot->GetQuestStatus(questId);
}

namespace
{
    /// The creatures whose death credits one of \a quest's MONSTER objectives and that have a spawn at \a step's own point.
    std::vector<uint32> QuestCreaturesAtPoint(Player* bot, BotGuideStep const& step, Quest const* quest)
    {
        constexpr float SPAWN_AT_POINT_YD = 10.0f;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return {};
        std::vector<uint32> entries;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
                continue;
            for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
                if (std::ranges::find(entries, entry) == entries.end()
                    && std::ranges::any_of(GetCreatureSpawnPoints(entry), [&](BotCreatureSpawnPoint const& spawn)
                        { return spawn.Map == bot->GetMapId() && std::hypot(spawn.X - x, spawn.Y - y) <= SPAWN_AT_POINT_YD; }))
                    entries.push_back(entry);
        }
        return entries;
    }
}

void BotQuestMgr::DoAccept(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        BOT_QUEST_DIAG(bot, state, "accept step without a quest id");
        Advance(bot, state);
        return;
    }

    // A turn-in-type quest (`QUEST_TYPE_TURNIN`, `Quest::IsTurnIn`) is never accepted: it has no
    // starter, its ender lists it in the quest menu and the reward handler takes it at any status
    // (the core may also have put it in the log already). The guide's `accept` step hands it in at
    // its ender instead; a rewarded one falls through to the skip below.
    if (Quest const* turnInQuest = sObjectMgr->GetQuestTemplate(step.QuestId);
        IsPureTurnInQuest(turnInQuest) && bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_REWARDED)
    {
        DoTurnInTypeAccept(bot, state, step);
        return;
    }

    // A dungeon or raid quest whose own rows in this guide lie in an instance the bot is not running is not
    // accepted: the quest is given up for this pass and its later rows are skipped.
    if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE && !bot->IsQuestRewarded(step.QuestId))
        if (uint32 const instanceMap = QuestInstanceRowMap(bot, state.Route, step.QuestId))
        {
            GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", PROBLEM_INSTANCE_CONTENT).UInt("map", instanceMap).Emit();
            GiveUpInstanceContent(bot, state, step.QuestId, instanceMap, "accept");
            AdvancePastQuest(bot, state, step.QuestId, "given_up");
            return;
        }

    QuestStatus const currentStatus = bot->GetQuestStatus(step.QuestId);
    if (currentStatus != QUEST_STATUS_NONE)
    {
        // Conditional variant that is already on the log (or rewarded).
        BOT_QUEST_DIAG(bot, state, std::string("quest is already in the log, nothing to accept (")
            + QuestStatusName(currentStatus) + ")");
        Advance(bot, state);
        return;
    }

    // One alternative of the step's `|or` accept group. Another alternative held or done satisfies
    // the step; an alternative nothing starts (no creature, gameobject or item starter - the server hands it,
    // like the Chromie Time intro quests) is not tried while another alternative of the group has a starter.
    if (!step.OrQuests.empty())
    {
        for (uint32 alt : step.OrQuests)
            if (bot->GetQuestStatus(alt) != QUEST_STATUS_NONE || bot->IsQuestRewarded(alt))
            {
                GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "or_alternative_held").UInt("alternative", alt).Emit();
                Advance(bot, state);
                return;
            }
        auto const hasStarter = [](uint32 q)
        {
            return !sBotGuideMgr->GetQuestStarters(q).empty() || !sBotGuideMgr->GetQuestStarterGameObjects(q).empty()
                || sBotGuideMgr->GetQuestStarterItem(q) != 0 || sBotGuideMgr->HasAdventureMapStarter(q);
        };
        if (!hasStarter(step.QuestId))
            for (uint32 alt : step.OrQuests)
                if (hasStarter(alt))
                {
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "no_starter_alternative_has_one").UInt("alternative", alt).Emit();
                    Advance(bot, state);
                    return;
                }

        // This alternative is one the server will not offer this bot (an availability condition, e.g.
        // 72293 behind 66221) while another alternative of the group can be taken: the step is that other one's.
        if (Quest const* own = sObjectMgr->GetQuestTemplate(step.QuestId); own && !bot->CanTakeQuest(own, false))
            for (uint32 alt : step.OrQuests)
                if (Quest const* altQuest = sObjectMgr->GetQuestTemplate(alt); altQuest && bot->CanTakeQuest(altQuest, false))
                {
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "not_takeable_alternative_is").UInt("alternative", alt).Emit();
                    Advance(bot, state);
                    return;
                }
    }

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest)
    {
        BOT_QUEST_DIAG(bot, state,
            "no quest template loaded for this id (missing from quest_template or rejected at load)");
        RecordProblem(bot, state, step.QuestId, PROBLEM_QUEST_MISSING,
            "the guide names this quest but the server has no quest_template row for it");
        FailStep(bot, state, step.QuestId, PROBLEM_QUEST_MISSING,
            "the guide names this quest but the server has no quest_template row for it");
        return;
    }

    // The compiler flattens the guide's class/race conditionals: a step group
    // contains one accept per variant. Skip every variant this bot cannot take,
    // but say which gate rejected it: a skipped accept is otherwise invisible,
    // and the head of a prerequisite chain cascades into silent skips for every
    // quest behind it.
    if (!bot->CanTakeQuest(quest, false))
    {
        if (sBotConfig->Questing.Debug)
        {
            BOT_QUEST_DIAG(bot, state, "cannot take the quest: " + DescribeTakeQuestGates(bot, quest));

            // Run the core's own message path too: every failing check then logs
            // its precise reason (quest id, mask, level) to the `misc` logger,
            // which is what Logger.misc exposes when more detail is wanted. The
            // resulting packet is dropped, because a bot session has no client.
            bot->CanTakeQuest(quest, true);
        }

        // A class/race/level variant of the flattened guide group is a *correct*
        // skip and must not reach the ledger; anything else is a quest the
        // server cannot give this bot. The gate breakdown is the row's detail.
        switch (ClassifyTakeQuestFailure(bot, quest))
        {
            case TakeQuestFailure::Variant:
                if (uint32 const never = NeverOfferedPrerequisiteHead(bot, quest))
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "variant_prerequisite_outside_race_class")
                        .UInt("prereq", never).Emit();
                break;
            case TakeQuestFailure::Prerequisite:
            {
                uint32 const blocking = GetBlockingPrerequisite(bot, quest, state.Route, state.Step);

                // The other branch of a split the bot already took: this quest and a sibling lead to the same next
                // quest, each behind its own prerequisite, and the bot holds the sibling's (Fel Secrets' spec
                // choice: 39515 needs 39518 Vengeance, 39516 needs 39517 Havoc, both lead to 39663). The step is
                // not this bot's - a correct skip like a class variant, with no ledger row and no stop.
                if (uint32 const sibling = blocking ? FindTakenBranchSibling(bot, quest, blocking) : 0)
                {
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "other_branch_taken").UInt("branch", sibling)
                        .UInt("prereq", blocking).Emit();
                    BOT_QUEST_DIAG(bot, state, "quest " + std::to_string(step.QuestId) + " not applicable: other branch "
                        + std::to_string(sibling) + " taken");
                    Advance(bot, state);
                    return;
                }

                // The prerequisite is one this route's *own* steps still owe: its turn-in sits
                // behind the cursor (the same step group holds both, and the controller reached
                // this accept after the turn-in's step was left behind - a give-up that moved past
                // it, a cursor resumed inside the group, a route re-derived from a later frontier),
                // or its own accept was run past earlier. Retrying the accept from here cannot
                // succeed, and advancing past it records a row that the next pass repeats while the
                // step behind the cursor never runs. Walk back and finish the prerequisite instead;
                // the successor's accept is retried when the cursor comes forward again.
                //
                // Deliberately before the ledger write: a refusal the controller can undo itself is
                // not a defect of the quest's data, and the row would bury the ones that are. The
                // rewound step logs the refusal's gate detail when it, too, is refused.
                if (blocking && RewindToPrerequisite(bot, state, blocking, step.QuestId))
                    return;

                // The successor cascade is gone - a prerequisite the route cannot walk
                // back to stops the bot here, at the first quest it cannot take.
                // The one successor that is still a correct skip: its prerequisite was *declined*
                // (TakeQuestFailure::Structural - an exclusive group's other branch, a cooldown),
                // so it is declined with it, the same structural skip.
                if (blocking)
                    if (auto const itr = state.GivenUpQuests.find(blocking);
                        itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_QUEST_DECLINED)
                    {
                        GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "prerequisite_declined").UInt("prereq", blocking).Emit();
                        state.GivenUpQuests.emplace(step.QuestId, itr->second);
                        AdvancePastQuest(bot, state, step.QuestId, "given_up");
                        return;
                    }

                std::string const detail = DescribeTakeQuestGates(bot, quest) + DescribeGivenUpBlocker(state, blocking);
                RecordProblem(bot, state, step.QuestId, PROBLEM_PREREQ_MISSING, detail);
                FailStep(bot, state, step.QuestId, PROBLEM_PREREQ_MISSING,
                    (blocking ? "blocked by quest " + std::to_string(blocking) + ": " : std::string()) + detail);
                return;
            }
            case TakeQuestFailure::Structural:
            {
                // A quest disabled for the bot, or every named gate passes and the core still refuses: a
                // mutually exclusive group or a daily/weekly cooldown. Not a data defect and not something
                // a bot can influence, so the quest is skipped as a unit rather than retried
                // step by step.
                bool const disabled = DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, step.QuestId, bot);
                RecordProblem(bot, state, step.QuestId, PROBLEM_QUEST_DECLINED,
                    DescribeTakeQuestGates(bot, quest));
                GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", disabled ? "disabled" : "gates").Str("detail", DescribeTakeQuestGates(bot, quest)).Emit();
                state.GivenUpQuests.emplace(step.QuestId,
                    State::GiveUpNote{ step.QuestId, PROBLEM_QUEST_DECLINED });
                AdvancePastQuest(bot, state, step.QuestId, "given_up");
                return;
            }
            default:
                RecordProblem(bot, state, step.QuestId, PROBLEM_NOT_TAKEABLE,
                    DescribeTakeQuestGates(bot, quest));
                FailStep(bot, state, step.QuestId, PROBLEM_NOT_TAKEABLE, DescribeTakeQuestGates(bot, quest));
                return;
        }

        // TakeQuestFailure::Variant: a class/race/level variant of the flattened guide group -
        // a correct skip.
        Advance(bot, state);
        return;
    }

    // The quest is takeable, so the only thing left that can refuse it is the log itself:
    // `Player::CanAddQuest` -> `SatisfyQuestLog` is the handler's last gate, and a bot holding 35
    // quests drives the accept packet at a giver it *can* use and is refused every time - the live
    // `accept_refused` rows whose detail reads `CanAddQuest false`. The step
    // then stands at the giver for its whole interaction budget (`Bot.Questing.TurnInTimeout`) and
    // the route loses the quest. Hand the log's dead weight back first; if there is none, the log
    // is legitimately full and `FreeQuestLogSlot` has said so with the `quest_log_full` rule.
    if (!bot->SatisfyQuestLog(false) && !FreeQuestLogSlot(bot, state, step.QuestId))
    {
        // FreeQuestLogSlot has said why - in the log *and* in the ledger (`quest_log_full`).
        // A full log stops the bot rather than skipping the accept.
        FailStep(bot, state, step.QuestId, PROBLEM_QUEST_LOG_FULL,
            "the quest log is full and none of its quests is the route's to drop");
        return;
    }

    // Three kinds of source can give a quest: a creature, a gameobject (a wanted
    // poster, a corpse, a bounty board) and an item (a treasure map - the core's
    // own `Item::hasQuest` is `GetTemplate()->GetStartQuest() == questId`). They
    // are tried in that order, each as the fallback of the one before it: the
    // guide's own npc id and the `creature_queststarter` relation first, then the
    // `gameobject_queststarter` one, then the item. 840 quests in this world DB
    // have no creature starter at all and 20 accept steps in the Eastern Kingdoms
    // guides have only an item - quest 26353 among them - and one quest no bot can
    // accept blocks everything behind it (the ledger's prereq_missing cascade:
    // quests 37 -> 45 -> 71 -> 59 in Elwynn).
    uint32 npcId = step.NpcId;
    if (!npcId)
        npcId = state.LastInteractNpcId;

    // Which creature the core will hand this quest over at is the
    // `creature_queststarter` relation and nothing else (`Creature::hasQuest`), so
    // a candidate without one *for this quest* can only ever be refused: the
    // guide's own `npc_id` is approximate, and `state.LastInteractNpcId` is
    // whatever the bot last spoke to, which need not belong to this accept at all.
    // Quest 26296's accept step has no `talk` leg of its own, so the last one was
    // Tina Skyden two steps back in Moonbrook while the relation names Captain
    // Alpert: the packet driven at Tina was refused, the step fell through to the
    // item source, and that item's only loot row needs the quest (chicken and egg)
    // - the ledger's `no_starter` row for 26296. The turn-in
    // side orders the same three candidates this way
    // (`DoTurnIn`: the guide's npc counts only when it really is an ender, then the
    // DB's ender, then the last interaction).
    //
    // A quest can have several starter entries (one board per capital, a phased
    // copy of an NPC), and the lowest can be unspawned: the step uses the nearest
    // found, then one spawned on the bot's map (PickStarterCreature), and "no
    // creature starter" means none of the entries.
    uint32 const starterEntry = PickStarterCreature(bot, sBotGuideMgr->GetQuestStarters(step.QuestId));
    if (starterEntry && npcId && npcId != starterEntry
        && !IsQuestStarterCreature(step.QuestId, npcId))
        npcId = starterEntry;

    if (!npcId)
        npcId = starterEntry;

    std::vector<uint32> const& goEntries = sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId);
    uint32 const goEntry = goEntries.empty() ? 0 : goEntries.front();
    uint32 const itemEntry = sBotGuideMgr->GetQuestStarterItem(step.QuestId);

    if (!starterEntry && !goEntry && !itemEntry && sBotGuideMgr->HasAdventureMapStarter(step.QuestId)
        && AcceptFromAdventureMap(bot, state, step, quest))
        return;

    // A quest nothing starts whose own kill objective's creature spawns at the row's point is given by that kill: the
    // creature is the target layer's objective, a dead one's respawn is waited for at the spawn, and no creature is asked
    // for the quest. The step's interaction budget bounds the wait.
    if (std::vector<uint32> const givers = !starterEntry && !goEntry && !itemEntry ? QuestCreaturesAtPoint(bot, step, quest)
        : std::vector<uint32>(); !givers.empty())
    {
        if (HandObjectivesToLayer(bot, state, givers, step.QuestId, 0))
            return;
        BOT_QUEST_DIAG(bot, state, "nothing starts this quest and its kill creature spawns at the row's point; waiting there for the kill");
        MoveToResolved(bot, state, step, 0);
        return;
    }

    // Any npc id is a *guess about this quest* when the quest has no
    // `creature_queststarter` relation at all: the guide's own `npc_id` is
    // approximate (the compiler leaves it empty on an item-sourced accept step and
    // puts the quest's title in `npc_name` - 26353's), and `state.LastInteractNpcId`
    // is simply the last `talk` leg. A quest with no creature relation cannot be
    // handed over by any creature (`Creature::hasQuest`), so when it has a
    // gameobject or item source the guess is dropped here and never walked to or
    // driven: the source the quest really has runs instead. Quest 45's accept row
    // has no npc, its only source is the gameobject 55 it stands on, and the last
    // `talk` leg is Marshal Patterson 345 yd back - found in search range, the
    // guess would walk the bot back to him, where the accept can only be refused,
    // until the step's budget ran out. A guess with no other source is walked to, then tried.
    bool const npcIsGuess = starterEntry == 0;
    if (npcIsGuess && npcId && (goEntry || itemEntry))
    {
        BOT_QUEST_DIAG(bot, state, "npc " + std::to_string(npcId) + " is a guess (no creature starts this quest); using its "
            + std::string(goEntry ? "gameobject" : "item") + " source");
        npcId = 0;
    }

    // A starter spawn inside the reach of a creature far above the bot is left for another starter of the quest when one
    // stands clear (AvoidThreatenedStarter), the guide's own npc included: the bot walks to that spawn, not to the guide's
    // point, and takes the quest there.
    BotStarterChoice clearStarter;
    bool avoidStarter = false;
    if (npcId && starterEntry)
    {
        std::string skipped;
        avoidStarter = AvoidThreatenedStarter(bot, step.QuestId, npcId, clearStarter, skipped);
        if (avoidStarter)
        {
            if (state.StarterSkippedStep != state.Step)
            {
                state.StarterSkippedStep = state.Step;
                GuideEv("quest", "starter_skipped", bot, state).UInt("quest", step.QuestId).Str("action", "accept")
                    .UInt("entry", clearStarter.Entry).UInt("spawn", uint32(clearStarter.Spawn.SpawnId)).Str("detail", skipped).Emit();
            }
            npcId = clearStarter.Entry;
        }
    }

    if (npcId)
    {
        Creature* npc = nullptr;
        if (avoidStarter)
        {
            auto const bounds = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(clearStarter.Spawn.SpawnId);
            for (auto itr = bounds.first; itr != bounds.second; ++itr)
                if (itr->second->IsAlive() && itr->second->IsInWorld() && bot->IsWithinDist(itr->second, BOT_NPC_SEARCH_RANGE))
                {
                    npc = itr->second;
                    break;
                }
            if (!npc)
            {
                float x = clearStarter.Spawn.X, y = clearStarter.Spawn.Y, z = clearStarter.Spawn.Z;
                BOT_QUEST_DIAG(bot, state, "giver " + std::to_string(npcId) + " spawn " + std::to_string(clearStarter.Spawn.SpawnId)
                    + " not in range", DescribeTravelTarget(bot, step));
                DryStandPoint(bot, state, x, y, z);
                WalkToTarget(bot, state, x, y, z);
                return;
            }
        }
        else
            npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            // A giver whose every spawn is in another phase is invisible to the search
            // until the core phases the bot (quest, spell_area, phase_area, aura); the
            // bot never adds a phase itself, so the ledger names it and the step walks on.
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            // The giver the relation names can itself be unspawned - a *credit*
            // placeholder. Quest 27693's `creature_queststarter` is 46339 "Warden's
            // Game Controller", which has no `creature` row anywhere (the objective
            // it credits has none either), while the quest's real and *spawned*
            // source is the Stone Slab the guide's accept step stands on
            // (`gameobject_queststarter` 206335 -> 27693). Walking to the
            // placeholder walks nowhere: the step would re-resolve the same point every
            // tick ("giver 46339 not in range ...") and never try the gameobject. A giver with no spawn anywhere is
            // therefore treated like a guess when the quest has another source to
            // try; with none, the bot walks there.
            std::vector<BotCreatureSpawnPoint> const& giverSpawns = GetCreatureSpawnPoints(npcId);
            bool const giverHasNoSpawn = giverSpawns.empty();
            // A giver whose spawns are all on other maps gives way to the quest's starter gameobject beside the bot.
            bool const objectStarterBeside = goEntry
                && std::ranges::none_of(giverSpawns, [bot](BotCreatureSpawnPoint const& spawn) { return spawn.Map == bot->GetMapId(); })
                && std::ranges::any_of(goEntries, [bot](uint32 entry) { return bot->FindNearestGameObject(entry, BOT_NPC_SEARCH_RANGE) != nullptr; });

            if ((!npcIsGuess && !giverHasNoSpawn && !objectStarterBeside) || (!goEntry && !itemEntry))
            {
                BOT_QUEST_DIAG(bot, state, "giver " + std::to_string(npcId) + " not in range",
                    DescribeTravelTarget(bot, step));
                if (SendToAcceptStarterSpawn(bot, state, step))
                    return;
                MoveToResolved(bot, state, step, npcId);
                return;
            }

            BOT_QUEST_DIAG(bot, state, "giver " + std::to_string(npcId) + " not in range and has no spawn"
                " on this map for this quest; using its "
                + std::string(goEntry ? "gameobject" : "item") + " source instead");
        }
        else
        {
            if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
            {
                MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
                return;
            }

            // Drive the ordinary quest-giver handler with a synthetic packet (same
            // trick as the party-invite code) so every core check stays in play.
            WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
            packet.QuestGiverGUID = npc->GetGUID();
            packet.QuestID = int32(step.QuestId);
            bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

            if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
            {
                GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                    .Str("from", "npc").UInt("entry", npc->GetEntry()).Str("giver_guid", npc->GetGUID().ToString()).Emit();
                Advance(bot, state);
                return;
            }

            // The creature has no relation for this quest (the guide named an
            // approximate npc, or only a gameobject or an item gives it): try the next
            // source instead of giving up on the step.
            //
            // With no other source to try, the accept is over: the giver is in range
            // and the core's handler still refused, and it is the handler's `return`s
            // that are silent, so without this row the step only retries until its
            // budget expires and the quest is skipped with nothing written (the
            // `reward_rejected` shape on the turn-in side). The detail names the gate that refused it,
            // like `reward_rejected` does for a refused reward.
            if (!goEntry && !itemEntry)
            {
                std::string const refused = ExplainAcceptFailure(bot, npc, quest);
                BOT_QUEST_DIAG(bot, state, refused);
                RecordProblem(bot, state, step.QuestId, PROBLEM_ACCEPT_REFUSED,
                    refused + "; " + DescribeTravelTarget(bot, step));
                return;
            }

            BOT_QUEST_DIAG(bot, state, "creature cannot give this quest (" + ExplainAcceptFailure(bot, npc, quest)
                + "); using its " + std::string(goEntry ? "gameobject" : "item") + " source instead");
        }
    }

    if (goEntry)
    {
        uint32 usedEntry = goEntry;
        if (UseGameObjectQuestSource(bot, state, step, goEntries, false, &usedEntry))
            return;

        std::string const detail = DescribeGameObjectQuestSource("gameobject_queststarter", usedEntry);
        BOT_QUEST_DIAG(bot, state, "gameobject quest source refused: " + detail);

        // The gameobject *is* this quest's starter (its entry came from
        // `gameobject_queststarter`) and the core still refused the interaction:
        // that is the defect to record - unless the quest has an item source left
        // to try, which is the next branch.
        if (!itemEntry)
        {
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
                detail + "; " + DescribeTravelTarget(bot, step));
            FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "gameobject quest source refused: " + detail);
            return;
        }

        BOT_QUEST_DIAG(bot, state, "gameobject quest source refused; using its item source instead");
    }

    if (itemEntry)
    {
        if (!UseItemQuestSource(bot, state, step, itemEntry))
        {
            std::string const detail = DescribeItemQuestSource(bot, quest, itemEntry);
            BOT_QUEST_DIAG(bot, state, "item quest source unusable: " + detail);
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
                detail + "; " + DescribeTravelTarget(bot, step));
            FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "item quest source unusable: " + detail);
        }

        return;
    }

    BOT_QUEST_DIAG(bot, state, "no quest giver id (guide named none, world DB has no source of any kind)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
        DescribeMissingStarter(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "no quest giver id: " + DescribeMissingStarter(step.QuestId));
}

bool BotQuestMgr::AcceptStarterSpawnHolds(Player const* bot, State const& state)
{
    return state.Route && state.Step < state.Route->Steps.size() && state.AcceptStarterSpawnStep == state.Step
        && state.AcceptStarterSpawnRoute == state.Route && state.AcceptStarterSpawnMap == bot->GetMapId();
}

bool BotQuestMgr::HoldWalkableAcceptStarter(Player* bot, State& state, BotGuideStep const& step)
{
    // A row's point can be a waypoint on the way to its giver (a cave's entrance), with the giver's spawn the
    // destination itself. It is one when the navmesh walks the bot to the spawn from close by, or when the point's height
    // is the one a giver standing elsewhere lent it: there may be no ground to stand on at that height over the point.
    constexpr float WALKABLE_STARTER_YD = 100.0f;

    if (AcceptStarterSpawnHolds(bot, state) || !state.Route || state.Step >= state.Route->Steps.size()
        || &step != &state.Route->Steps[state.Step] || step.Action != BotGuideAction::Accept || !step.QuestId
        || !step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId())
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE
        || !sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId).empty() || sBotGuideMgr->GetQuestStarterItem(step.QuestId))
        return false;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || !bot->CanTakeQuest(quest, false))
        return false;

    // The giver DoAccept drives: the row's npc, else the last interaction. A threatened one is left to its replacement.
    uint32 const giver = step.NpcId ? step.NpcId : state.LastInteractNpcId;
    BotStarterChoice choice;
    std::string skipped;
    if (AvoidThreatenedStarter(bot, step.QuestId, giver, choice, skipped))
        return false;

    std::vector<uint32> const& starters = sBotGuideMgr->GetQuestStarters(step.QuestId);
    bool const giverStarts = std::ranges::find(starters, giver) != starters.end();
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    char const* rule = "none";
    uint32 floorCreature = 0;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz, &rule, &floorCreature))
        return false;
    // The giver's spawn nearest the bot, and the one nearest the row's point.
    BotCreatureSpawnPoint const* byBot = nullptr;
    BotCreatureSpawnPoint const* byPoint = nullptr;
    uint32 byBotEntry = 0, byPointEntry = 0;
    float botYd = 0.0f, pointYd = 0.0f;
    bool lentByGiver = false;
    for (uint32 entry : starters)
    {
        if ((giverStarts && entry != giver) || !DescribePhasedAway(bot, "creature", entry).empty())
            continue;
        lentByGiver = lentByGiver || entry == floorCreature;
        for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
        {
            if (spawn.Map != bot->GetMapId())
                continue;
            float const d = bot->GetExactDist(spawn.X, spawn.Y, spawn.Z);
            if (!byBot || d < botYd)
            {
                byBot = &spawn;
                byBotEntry = entry;
                botYd = d;
            }
            float const d2 = std::hypot(spawn.X - step.WorldX, spawn.Y - step.WorldY);
            if (!byPoint || d2 < pointYd)
            {
                byPoint = &spawn;
                byPointEntry = entry;
                pointYd = d2;
            }
        }
    }
    if (!byBot)
        return false;
    auto const walks = [bot](float x, float y, float z)
    {
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        Movement::PointsArray const& pts = path.GetPath();
        return path.GetPathType() == PATHFIND_NORMAL && !pts.empty() && (pts.back() - G3D::Vector3(x, y, z)).length() <= 3.0f;
    };
    bool const beside = botYd <= WALKABLE_STARTER_YD && (botYd <= BOT_ARRIVE_RANGE || walks(byBot->X, byBot->Y, byBot->Z));
    if (!beside && !(lentByGiver && !std::strcmp(rule, "step-creature") && pointYd > INTERACTION_DISTANCE
            && pointYd <= BotGuideMgr::STEP_CREATURE_YD))
        return false;
    BotCreatureSpawnPoint const* const nearest = beside ? byBot : byPoint;
    uint32 const nearestEntry = beside ? byBotEntry : byPointEntry;

    state.AcceptStarterSpawnStep = state.Step;
    state.AcceptStarterSpawnRoute = state.Route;
    state.AcceptStarterSpawnMap = nearest->Map;
    state.AcceptStarterSpawnX = nearest->X;
    state.AcceptStarterSpawnY = nearest->Y;
    state.AcceptStarterSpawnZ = nearest->Z;
    GuideEv("step", "accept_starter_spawn", bot, state).UInt("quest", step.QuestId).UInt("starter", nearestEntry)
        .Str("why", beside ? "walkable_beside" : "height_from_starter").Real("x", nearest->X).Real("y", nearest->Y).Real("z", nearest->Z)
        .Real("step_x", step.WorldX).Real("step_y", step.WorldY).Emit();
    return true;
}

bool BotQuestMgr::SendToAcceptStarterSpawn(Player* bot, State& state, BotGuideStep const& step)
{
    // How long the bot waits at the row's point for a starter a script brings in.
    constexpr uint32 STARTER_AT_POINT_GRACE_MS = 10 * IN_MILLISECONDS;

    if (!AcceptStarterSpawnHolds(bot, state) && !HoldWalkableAcceptStarter(bot, state, step))
    {
        if (step.Action != BotGuideAction::Accept || !step.QuestId || !step.HasCoordinate()
            || (step.HasMapId && step.MapId != bot->GetMapId())
            || !sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId).empty() || sBotGuideMgr->GetQuestStarterItem(step.QuestId))
            return false;

        float px = 0.0f, py = 0.0f, pz = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz))
            return false;
        DryStandPoint(bot, state, px, py, pz);
        if (bot->GetDistance(px, py, pz) > BOT_ARRIVE_RANGE)
        {
            state.AcceptNoStarterSinceMs = 0;
            return false;
        }

        uint32 const now = getMSTime();
        if (!state.AcceptNoStarterSinceMs || state.AcceptNoStarterStep != state.Step || state.AcceptNoStarterRoute != state.Route)
        {
            state.AcceptNoStarterStep = state.Step;
            state.AcceptNoStarterRoute = state.Route;
            state.AcceptNoStarterSinceMs = now ? now : 1;
        }
        if (getMSTimeDiff(state.AcceptNoStarterSinceMs, now) < STARTER_AT_POINT_GRACE_MS)
            return false;

        // A spawn within the search range of the point is one the wait here looks for.
        BotCreatureSpawnPoint const* nearest = nullptr;
        uint32 nearestEntry = 0;
        float best = 0.0f;
        for (uint32 entry : sBotGuideMgr->GetQuestStarters(step.QuestId))
        {
            if (!DescribePhasedAway(bot, "creature", entry).empty())
                continue;
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
            {
                if (spawn.Map != bot->GetMapId())
                    continue;
                float const d = bot->GetExactDist(spawn.X, spawn.Y, spawn.Z);
                if (d <= BOT_NPC_SEARCH_RANGE)
                    return false;
                if (!nearest || d < best)
                {
                    nearest = &spawn;
                    nearestEntry = entry;
                    best = d;
                }
            }
        }
        if (!nearest)
            return false;

        state.AcceptStarterSpawnStep = state.Step;
        state.AcceptStarterSpawnRoute = state.Route;
        state.AcceptStarterSpawnMap = nearest->Map;
        state.AcceptStarterSpawnX = nearest->X;
        state.AcceptStarterSpawnY = nearest->Y;
        state.AcceptStarterSpawnZ = nearest->Z;
        state.NoTravelLiftedRoute = state.Route;
        // The row's trip to its point is over: the next travel check plans the one to the spawn.
        state.TravelCheckStep = UINT32_MAX;
        state.TravelStartedStep = UINT32_MAX;
        state.HasMoveTarget = false;
        GuideEv("step", "accept_starter_spawn", bot, state).UInt("quest", step.QuestId).UInt("starter", nearestEntry)
            .Str("why", "no_starter_at_point").Real("x", nearest->X).Real("y", nearest->Y).Real("z", nearest->Z).Real("step_x", step.WorldX).Real("step_y", step.WorldY).Emit();
        // The travel check runs before the row's action: this tick leaves the walk to the trip it plans.
        return true;
    }

    float x = state.AcceptStarterSpawnX, y = state.AcceptStarterSpawnY, z = state.AcceptStarterSpawnZ;
    DryStandPoint(bot, state, x, y, z);
    WalkToTarget(bot, state, x, y, z);
    return true;
}

bool BotQuestMgr::AcceptFromAdventureMap(Player* bot, State& state, BotGuideStep const& step, Quest const* quest)
{
    // The map offers a quest to a player who meets the PlayerCondition of one of its rows, as the start handler tests.
    if (!PreyHuntMgr::IsShownOnMap(bot, step.QuestId))
    {
        GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "adventure_map_not_offered").Emit();
        state.GivenUpQuests.emplace(step.QuestId, State::GiveUpNote{ step.QuestId, PROBLEM_QUEST_DECLINED });
        AdvancePastQuest(bot, state, step.QuestId, "given_up");
        return true;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;
    // The travel layer brings the bot to the row's map.
    if (step.HasMapId && step.MapId != bot->GetMapId())
    {
        BOT_QUEST_DIAG(bot, state, "the adventure map that starts this quest is on another map");
        return true;
    }
    DryStandPoint(bot, state, x, y, z);
    if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
    {
        MoveToResolved(bot, state, step, 0);
        return true;
    }

    WorldPackets::AdventureMap::AdventureMapStartQuest startQuest{ WorldPacket(CMSG_ADVENTURE_MAP_START_QUEST) };
    startQuest.QuestID = step.QuestId;
    bot->GetSession()->HandleAdventureMapStartQuest(startQuest);

    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
            .Str("from", "adventure_map").Emit();
        Advance(bot, state);
        return true;
    }

    std::string const refused = "the adventure map did not start the quest: " + DescribeTakeQuestGates(bot, quest);
    RecordProblem(bot, state, step.QuestId, PROBLEM_ACCEPT_REFUSED, refused);
    FailStep(bot, state, step.QuestId, PROBLEM_ACCEPT_REFUSED, refused);
    return true;
}

bool BotQuestMgr::UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
    uint32 goEntry, bool turnIn)
{
    std::vector<uint32> const entries{ goEntry };
    return UseGameObjectQuestSource(bot, state, step, entries, turnIn, nullptr);
}

bool BotQuestMgr::UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
    std::vector<uint32> const& goEntries, bool turnIn, uint32* usedEntry)
{
    if (goEntries.empty())
        return false;

    auto const isSource = [&goEntries](uint32 entry) { return std::ranges::find(goEntries, entry) != goEntries.end(); };

    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && !isSource(go->GetEntry()))
            go = nullptr;
    }

    // Every entry of the source, nearest first: a quest posted on one board per
    // capital has one entry per board, and the lowest can be unspawned (quest
    // 28558's 206111 - its Trade District board is 206294).
    if (!go)
        for (uint32 entry : goEntries)
            if (GameObject* found = bot->FindNearestGameObject(entry, BOT_GAMEOBJECT_SEARCH_RANGE, true))
                if (!go || bot->GetDistance(found) < bot->GetDistance(go))
                    go = found;

    // No entry of the source has a spawn row (any map, any phase) and the search
    // above already covered the guide point (or there is no point to walk to): a
    // script- or spell-summoned source would have been found there, so the caller
    // records the problem and fails the step. Away from the point the walk below
    // still runs, because a summoned source has no spawn row either.
    auto const searchedGuidePoint = [&]()
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return true;
        return bot->GetDistance(x, y, z) <= BOT_GAMEOBJECT_SEARCH_RANGE;
    };
    if (!go && std::ranges::none_of(goEntries, [](uint32 entry) { return BotWorldIndex::GameObject(entry).Spawns != 0; })
        && searchedGuidePoint())
    {
        if (usedEntry)
            *usedEntry = goEntries.front();
        BOT_QUEST_DIAG(bot, state, "no gameobject of the quest source has a spawn (entries "
            + std::to_string(goEntries.front()) + (goEntries.size() > 1 ? " and others" : "") + ")");
        return false;
    }

    if (!go)
    {
        // The entry the step reports and phases toward: the first one spawned on
        // the bot's map, else the lowest.
        uint32 goEntry = goEntries.front();
        for (uint32 entry : goEntries)
            if (HasGameObjectSpawnOnMap(entry, bot->GetMapId()))
            {
                goEntry = entry;
                break;
            }
        if (usedEntry)
            *usedEntry = goEntry;

        // Every spawn of it is in a phase the bot does not hold: the ledger names it
        // (a phase the bot holds is not a defect), and the walk below closes the distance.
        if (std::string const phased = DescribePhasedAway(bot, "gameobject", goEntry); !phased.empty())
            RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

        // A turn-in whose point no ender spawns at goes to the gameobject ender's spawn, as the trip does.
        if (turnIn)
        {
            float ex = 0.0f, ey = 0.0f, ez = 0.0f;
            uint32 ender = 0;
            bool gameObjectEnder = false;
            if (TurnInEnderSpawnAwayFromPoint(bot, step, ex, ey, ez, ender, gameObjectEnder) && gameObjectEnder)
            {
                if (usedEntry)
                    *usedEntry = ender;
                WalkToTurnInEnderSpawn(bot, state, step, ender, ex, ey, ez);
                return true;
            }
        }
        else
        {
            // An accept whose point has no starter goes to the gameobject starter's spawn, as the trip does.
            float sx = 0.0f, sy = 0.0f, sz = 0.0f;
            if (AcceptObjectSpawnAwayFromPoint(bot, step, sx, sy, sz))
            {
                DryStandPoint(bot, state, sx, sy, sz);
                WalkToTarget(bot, state, sx, sy, sz);
                return true;
            }
        }

        std::string entryList;
        for (uint32 entry : goEntries)
            entryList += (entryList.empty() ? "" : ", ") + std::to_string(entry);

        BOT_QUEST_DIAG(bot, state, "no gameobject " + std::to_string(goEntry) + " within "
            + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd to "
            + (turnIn ? "turn in" : "accept") + " quest " + std::to_string(step.QuestId)
            + " (gameobject quest source; entries " + entryList + "), walking to the guide point");
        MoveToResolved(bot, state, step);
        return true;
    }

    uint32 const goEntry = go->GetEntry();
    if (usedEntry)
        *usedEntry = goEntry;
    state.GameObjectTarget = go->GetGUID();

    if (bot->GetDistance(go) > BOT_GAMEOBJECT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, std::string("walking to gameobject '") + go->GetName() + "' (entry "
            + std::to_string(goEntry) + ") to " + (turnIn ? "turn in" : "accept") + " quest "
            + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The controller measures a distance; the core does not. For a creature both
    // rules are distance ones (`GetNPCIfCanInteractWith` ->
    // `IsWithinDistInMap(INTERACTION_DISTANCE)`), but for a gameobject the core
    // asks whether the bot's position is *inside* the display box expanded by the
    // interaction distance (`Player::CanInteractWithQuestGiver` ->
    // `GameObject::IsAtInteractDistance`) - and `GameObject::GetSpellForLock`
    // replaces that distance with the range of a spell *this bot* knows when the
    // gameobject's lock matches it. A bot that is in range by the rule above can
    // therefore still be outside the volume the core tests: the walk stops
    // BOT_ARRIVE_RANGE (3 yd) short of the gameobject by construction, which is
    // outside a shrunken box. For quest 26753 the
    // Lightforged Arch refuses the turn-in at the controller's 3 yd. Ask the core, and keep closing in while there is
    // ground left to cover - the gameobject's own position is inside its box, and
    // only a map/phase/type mismatch is a refusal no walk can fix.
    if (!bot->CanInteractWithQuestGiver(go))
    {
        bool const walkable = go->IsQuestGiverObject()
            && go->IsInMap(bot) && bot->InSamePhase(go) && bot->IsInWorld() && !bot->IsInFlight();
        float const exact = bot->GetExactDist(go);

        // Close in once per step, and again only while the bot really got closer:
        // a volume the navmesh cannot deliver it into is then attempted (and named
        // in the ledger, or retried by the step's own budget) instead of being
        // walked at until the budget runs out.
        bool const progresses = state.SourceCloseInStep != state.Step
            || exact < state.SourceCloseInDistance - 0.1f;

        if (walkable && !go->IsAtInteractDistance(bot) && exact > CONTACT_DISTANCE && progresses)
        {
            state.SourceCloseInStep = state.Step;
            state.SourceCloseInDistance = exact;
            BOT_QUEST_DIAG(bot, state, "the core's interact volume refuses this gameobject from here, closing in",
                DescribeQuestGiverInteraction(bot, go));
            MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), CONTACT_DISTANCE);
            return true;
        }
    }

    // In range. A gameobject gives or ends a quest through a right-click, so run
    // the core's own Use first - what a client's click runs, what a scripted
    // goober expects, and what prepares the gossip menu that would list the quest
    // - and then drive the same handler a client's packet drives, with the
    // gameobject's guid (the core resolves it through TYPEMASK_GAMEOBJECT and
    // reads GameObject::hasQuest / hasInvolvedQuest, i.e. the
    // gameobject_quest{starter,ender} relations).
    go->Use(bot);
    BotReportGameObjectUse(bot, go);

    if (turnIn)
    {
        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, go->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "gameobject").UInt("entry", goEntry).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return true;
        }

        // The gameobject *is* the quest's ender (its entry came from
        // `gameobject_questender`) and the core still refused the transfer: record
        // the gate it stopped at. A `no_ender` row here claimed the quest has no
        // ender at all, which this source disproves.
        //
        // The step is *kept*, not skipped: `Advance` here is what left quest 26753
        // COMPLETE forever behind a row nobody could triage.
        // `NoteRewardRefused` fails the step once the core has refused it for
        // `REWARD_REFUSED_FAIL_MS`, the same as the creature arm (`DoTurnIn`
        // returns without advancing). A refusal the walk can close was already
        // retried from closer above, so by the time the row is written the bot has
        // been at the gameobject itself and the core still said no.
        std::string const rejected = DescribeRewardRejection(bot, go->GetGUID(), step.QuestId, sentChoiceItemId);
        BOT_QUEST_DIAG(bot, state, "reward refused", rejected);
        NoteRewardRefused(bot, state, step, rejected + "; " + DescribeTravelTarget(bot, step));
        return true;
    }

    WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
    packet.QuestGiverGUID = go->GetGUID();
    packet.QuestID = int32(step.QuestId);
    bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
            .Str("from", "gameobject").UInt("entry", goEntry).Str("giver_guid", go->GetGUID().ToString()).Emit();
        Advance(bot, state);
        return true;
    }

    return false;
}

bool BotQuestMgr::UseItemQuestSource(Player* bot, State& state, BotGuideStep const& step, uint32 itemId)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || !itemId)
        return false;

    // Bags first: an item that starts this quest is the source a client
    // right-clicks, and the accept handler resolves its guid through
    // TYPEMASK_ITEM -> `Player::GetItemByGuid` (`CanInteractWithQuestGiver` for
    // an item is only `IsAlive()`). A bot has no client, so the packet a client's
    // click sends is driven here, exactly as the creature and gameobject sources
    // do.
    if (Item* item = bot->GetItemByEntry(itemId, ItemSearchLocation::Inventory))
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
        packet.QuestGiverGUID = item->GetGUID();
        packet.QuestID = int32(step.QuestId);
        bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

        if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
        {
            GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("from", "item").UInt("entry", itemId).Str("giver_guid", item->GetGUID().ToString()).Emit();
            Advance(bot, state);
            return true;
        }

        return false;      // carried, but the core refused: the caller names the gate
    }

    // Not carried: the item is a hunt, not a defect - the same drop-source
    // machinery a `collect` step uses, restricted to the rows the core can roll
    // for a player who is *not* on the quest, which is exactly what an accept step
    // is (`LootItem::AllowedForPlayer`). A bot kills the dropper; the loot manager
    // picks the item up, and the next tick of this step finds it in the bags.
    std::vector<uint32> const& sources = GetItemSourceCreatures(itemId, /*withoutQuest*/ true);
    if (!sources.empty())
    {
        // The droppers are the target layer's objectives; the step only walks.
        if (HandObjectivesToLayer(bot, state, sources, step.QuestId, itemId))
            return true;

        if (Creature* const source = FindNearestOfEntries(bot, sources, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ true);
            source && WalkableObjective(bot, state, source))
        {
            ApproachUnfoughtObjective(bot, state, source);
            return true;
        }

        // Nothing to kill within the search radius: hunt from the guide's own
        // point, which is where the compiler says the source is (the `kill` and
        // `collect` legs of the same guide step carry that coordinate too).
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                BOT_QUEST_DIAG(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
                    + std::to_string(step.QuestId) + ", walking to the guide point", DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }

        // A dropper whose every spawn is in a phase the bot does not hold cannot be
        // seen by the search: the ledger names it.
        if (std::string const phasedDetail = DescribePhasedAwayItemSource(bot, itemId, /*withoutQuest*/ true); !phasedDetail.empty())
            RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);

        BOT_QUEST_DIAG(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
            + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
            + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
        return true;       // the hunt goes on from wherever the bot stands
    }

    // No creature drops it: a gameobject's loot table can hand it out (a chest a
    // client opens). `LootQuestGameObject` walks to it and empties it with the
    // loot manager, so the item lands in the bags and the next tick accepts.
    if (!GetItemSourceGameObjects(itemId, /*withoutQuest*/ true).empty())
    {
        GameObject* source = nullptr;
        if (!state.GameObjectTarget.IsEmpty())
        {
            source = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
            if (source && !IsItemSourceGameObject(itemId, source->GetEntry(), /*withoutQuest*/ true))
                source = nullptr;
            if (source)
                if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                    source = nullptr;      // already emptied it
            if (source && ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries()))
                source = nullptr;
        }

        if (!source)
            source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE, /*withoutQuest*/ true,
                [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });

        if (source)
        {
            state.GameObjectTarget = source->GetGUID();
            if (LootQuestGameObject(bot, state, source, step.QuestId, itemId))
                return true;
            // The container yielded nothing: carry on with the target cleared, so
            // the next tick looks for another spawn of the entry.
        }

        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                BOT_QUEST_DIAG(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
                    + std::to_string(step.QuestId) + ", walking to the guide point", DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }

        for (uint32 entry : GetItemSourceGameObjects(itemId, /*withoutQuest*/ true))
            if (std::string const phasedDetail = DescribePhasedAway(bot, "gameobject", entry); !phasedDetail.empty())
            {
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);
                break;
            }

        BOT_QUEST_DIAG(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
            + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
            + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
        return true;
    }

    return false;          // an item source no loot table in this world can hand out
}
