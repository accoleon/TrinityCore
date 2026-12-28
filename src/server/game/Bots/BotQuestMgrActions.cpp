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

// BotQuestMgr: quest actions - DoAccept, DoTurnIn, loot, gameobject/item quest sources, objective credit, Chromie Time,
// area triggers, DoKill, DoHint, DoHome, DoBuy, DoClick.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "BotAI.h"
#include "BotAggroMap.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotGearMgr.h"
#include "BotHazardMgr.h"
#include "BotGuideCondition.h"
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

using namespace BotQuestDetail;

namespace
{

    /// A Guide event of the bot's current attempt/trip with the guide step index (-1 = none).
    struct EvSpan
    {
        uint64 Attempt = 0;
        uint64 Trip = 0;
        int64 Step = -1;
    };
    template <class S>
    EvSpan SpanOf(S const& state)
    {
        return EvSpan{ state.EvAttemptId, state.Trip.EvTripId, state.Route ? int64(state.Step) : -1 };
    }

    /// The quest-level of a quest for this bot, for the quest.* payloads.
    int64 QuestLevelOf(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        return quest ? int64(bot->GetQuestLevel(quest)) : 0;
    }

    // Stop this close to a kill target before it counts as "in melee range".
    constexpr float BOT_KILL_RANGE = 3.0f;

    // How often the approach to a distant objective creature may be re-issued
    // while the bot is not closing in. A rejected spline logs a movement warning
    // each time, so the retry is throttled instead of running every tick.
    constexpr uint32 BOT_APPROACH_RETRY_MS = 2000;
    // How long a ranged posture stands inside its stand-off with its victim set and no fight started before it walks
    // in to melee: long enough for a cast and its projectile, short of a visible freeze.
    constexpr uint32 BOT_ENGAGE_STALL_MS = 6000;

    // How close to the guide's own exploration point a bound area trigger has to
    // be before the bot walks to it and announces entering it, instead of
    // crediting the objective at that point. Quest 62's involvedrelation rows
    // point ~600 yd away at (x, 0, 0), under the world, and the bot that walked
    // there died in the mine; a trigger that really is at the guide's point is
    // worth the faithful path.
    constexpr float BOT_TRIGGER_AT_POINT_RANGE = 40.0f;

    // Stop this close to a gameobject before using / looting it. Below
    // INTERACTION_DISTANCE (5.0) and the chest/fishing-hole interaction
    // distances, so `GameObject::IsWithinDistInMap(player)` - the check behind
    // Player::GetGameObjectIfCanInteractWith - accepts the interaction.
    constexpr float BOT_GAMEOBJECT_RANGE = 4.0f;

    // How long a `click` step waits after its lock key spell landed for the credit the
    // spell's effect delivers (a summoned NPC walking to its stalker, Gilneas' Knocking
    // 67869) before it clicks the next instance.
    constexpr uint32 BOT_CLICK_CREDIT_WAIT_MS = 12000;
    constexpr uint32 BOT_CLICK_REUSE_MS = 5000;     // a quest-bound plain use of one object repeats no sooner
    /// Uses a quest-less click on a teleporting spellcaster object gets while its cast keeps being interrupted.
    constexpr uint8 BOT_CLICK_TELEPORT_USES = 3;

    /// How long a `|noway` arrival row waits on its walk row's point for the transport (the Heart of Acherus
    /// pad's aura teleports within its 1 s period).
    constexpr uint32 NOWAY_ARRIVAL_WAIT_MS = 15000;

    // Gossip credit interaction (CreditGossipObjective). The NPC is one near the
    // objective step's own guide point whose SmartAI credits an open objective: a
    // priced gossip option of another kind (towns have a few: pet healers, talent
    // masters, the Darkmoon Faire) is not this quest's interaction, and a free
    // option counts only when the NPC's own script answers that very option with
    // the objective's credit.
    constexpr float BOT_PAID_GOSSIP_RANGE = 60.0f;

    // One paid attempt per this interval. The credit is a chance per attempt and
    // every attempt pays the option's own price, so the retry is throttled instead
    // of running on all four action ticks a second.
    constexpr uint32 BOT_PAID_GOSSIP_RETRY_MS = 1000;
    // An extra action button cast (CastOverrideSpellForObjective): the step waits this long after it for a
    // delayed trigger or a scene to start, and does not repeat the same cast for the same objective within the retry.
    constexpr uint32 BOT_OVERRIDE_CAST_SETTLE_MS = 8000;
    constexpr uint32 BOT_OVERRIDE_CAST_RETRY_MS = 15000;
    // A bound talk row's gossip pick that credited nothing at once is not repeated for this long - the NPC's
    // answer to it is still on its way (the Death Knight Initiate 28406 turns hostile and attacks 5 s after the duel pick).
    constexpr uint32 BOT_STEP_GOSSIP_ANSWER_MS = 7000;

    // Give the step up after this many paid attempts that credited nothing: an
    // interaction that never credits must not spend the whole step budget in
    // copper. A paid gossip pick that credits starts the count again.
    constexpr uint32 BOT_PAID_GOSSIP_MAX_ATTEMPTS = 12;

    // GossipObjectiveCreature: hellos at the row's own objective creature are one per this interval, and the row stops
    // trying after this many in a row that raised no objective total.
    constexpr uint32 BOT_OBJECTIVE_GOSSIP_RETRY_MS = 1500;
    constexpr uint32 BOT_OBJECTIVE_GOSSIP_MAX_TRIES = 4;
    // How far from the bot the row's objective creatures are looked for (the row's own walk brings it to their point).
    constexpr float BOT_OBJECTIVE_GOSSIP_RANGE = 80.0f;

    // Object-delivered credit (CreditGameObjectDeliveredObjective). A spawn-less
    // MONSTER objective whose credit a client gets by *clicking* an object (Zygor's
    // `click Kurzen Cage##4154`, quest 26736) is searched for around the objective
    // step's own guide point, exactly like the priced gossip NPC and for the same
    // reason: the guide's point is what makes the match specific - a scripted
    // gameobject elsewhere on the map is not this quest's interaction.
    constexpr float BOT_OBJECTIVE_OBJECT_RANGE = 60.0f;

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

    /// The environmental harm at a rest spot and the point a rest moves to off it (BotHazard::SpotHarmAt, FindSafePoint).
    using RestHarm = BotHazard::SpotHarm;
    using RestSafePoint = BotHazard::SafePoint;

    // --- Step diagnostics ------------------------------------
    // A step that cannot proceed is otherwise silent until the watchdog skips
    // it, which says nothing about *why*. Bot.Questing.Debug=1 makes the
    // controller explain itself; see DiagStep() for the throttling.

    /// Is \a entry one of the kill objectives of \a questId, regardless of how
    /// far the objective has progressed? Killing anything else earns no credit,
    /// which is otherwise invisible in the log.
    bool IsQuestObjectiveCreature(uint32 questId, uint32 entry)
    {
        if (!questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == entry)
                return true;
        }
        return false;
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

    // --- Quest-defect ledger (bot_problematic_quests, Bot.Questing.LogProblems) --
    // The `reason` of a bot_problematic_quests row: stable machine keys, one per
    // structural defect the controller can detect. Every *correct* skip - a
    // class/race variant of a flattened guide step group, content that is already
    // on the log or rewarded, a step that is merely travelling - is deliberately
    // absent: recording those would bury the real defects, and the table is meant
    // to stay a work list.
    /// Is \a npcEntry listed as a *starter* of \a questId (`creature_queststarter`)?
    ///
    /// The mirror of IsQuestEnderCreature on the accept side. The core hands a
    /// quest over at exactly these relations (`Creature::hasQuest`), so a candidate
    /// that has none for this quest can only be refused - which is what makes it
    /// worth checking before a candidate is preferred over the quest's real giver.
    /// ObjectMgr keeps only the entry -> quest direction for this table (the ender
    /// table has a reverse bounds accessor, the starter one does not), so the
    /// lookup walks the entry's own range. \a npcEntry 0 is never a starter.
    static bool IsQuestStarterCreature(uint32 questId, uint32 npcEntry)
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

    char const* const PROBLEM_QUEST_MISSING = "quest_missing";
    char const* const PROBLEM_NO_STARTER = "no_starter";
    char const* const PROBLEM_PREREQ_MISSING = "prereq_missing";
    char const* const PROBLEM_NOT_TAKEABLE = "not_takeable";
    char const* const PROBLEM_NO_ENDER = "no_ender";
    char const* const PROBLEM_NO_DROP_SOURCE = "no_drop_source";
    /// The core refused to hand a completed quest's reward over. The `detail` names
    /// the gate it stopped at (`DescribeRewardRejection`): the quest giver the core
    /// could not resolve or would not let the bot interact with, one that does not
    /// have the quest involved, the quest's own status, or `CanRewardQuest`. The
    /// handler's refusals are silent `return`s, so without this row a refused reward
    /// left no trace at all.
    char const* const PROBLEM_REWARD_REJECTED = "reward_rejected";
    /// How long the core refuses the same turn-in step before the step fails, and the gap between two
    /// refusals that starts the count over.
    constexpr uint32 REWARD_REFUSED_FAIL_MS = 30000;
    constexpr uint32 REWARD_REFUSED_GAP_MS = 10000;
    char const* const PROBLEM_QUEST_DECLINED = "quest_declined";
    char const* const PROBLEM_AREATRIGGER_STALE = "areatrigger_stale";
    // A kill / loot / talk target whose spawns are all in a non-default phase
    // (`creature.PhaseId`): the bot's phase-filtered searches cannot see it
    // unless the core puts the bot into that phase (a quest, spell_area,
    // phase_area or an aura) - so this key is recorded only while the bot holds
    // none of the spawns' phases. Bot code never adds a phase itself.
    char const* const PROBLEM_TARGET_PHASED = "target_phased";
    /// A step whose *target creatures* the core resolves to a level above the bot
    /// (the step guard): the step is refused before the bot engages
    /// it, so the death counter never has to give it up. It is the per-step half
    /// of the route-content check, which can only see a *guide's* band -
    /// a guide whose head is at the bot's level can still end in content above it,
    /// because the guides are zone-wide (Duskwood's 10..30 band is one band for
    /// the whole zone, and a Chronie Time viewer's own record widens it further).
    /// The `detail` carries the bot level, the target level and the configured
    /// delta. Unlike `step_kills_bot` this is not "the bot died here": it is the
    /// guard firing, and a row for content the bot may well be able to do later.
    char const* const PROBLEM_STEP_TARGET_TOO_HIGH = "step_target_too_high";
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
    char const* const STOP_CHROMIE_TIME_CHOICE = "chromie_time_choice_failed";
    char const* const STOP_KILL_NO_TARGET = "kill_no_target";
    char const* const STOP_INTERACTION_NO_CREDIT = "interaction_no_credit";
    char const* const STOP_HOME_NO_INNKEEPER = "home_no_innkeeper";
    char const* const STOP_BUY_NOT_SOLD = "not_sold";
    char const* const STOP_CLICK_NO_GAMEOBJECT = "click_no_gameobject";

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

    /// The `no_ender` detail, as DescribeMissingStarter for the turn-in side.
    std::string DescribeMissingEnder(uint32 questId)
    {
        return "quest " + std::to_string(questId)
            + ": no creature_questender row and no gameobject_questender row";
    }

    /// The `no_starter` detail for a gameobject quest source that cannot be used:
    /// one with no spawn anywhere, or one the core refused to use. A player can only use a gameobject as a quest giver when it is a
    /// QUESTGIVER, or a GOOBER with no page and no gossip that has quest relations
    /// (`Player::CanInteractWithQuestGiver` -> `GameObject::IsQuestGiverObject`,
    /// `ObjectMgr::IsQuestGiverGameObject`), so a type outside that rule is the
    /// reason and belongs in the detail: such a row stays on the triage list,
    /// because the core's own interaction rule is what blocks it (a human hits
    /// the same wall).
    ///
    /// The reward path does not use this for a `no_ender` row: reaching it means the gameobject *is* the
    /// ender (`gameobject_questender`) and the core refused the transfer, which is
    /// what `DescribeRewardRejection` names.
    std::string DescribeGameObjectQuestSource(char const* table, uint32 entry)
    {
        uint32 type = 0;
        if (GameObjectTemplate const* goTemplate = sObjectMgr->GetGameObjectTemplate(entry))
            type = goTemplate->type;

        std::string detail = std::string("only a ") + table + " row (gameobject entry "
            + std::to_string(entry) + ", type " + std::to_string(type);
        if (BotWorldIndex::GameObject(entry).Spawns == 0)
            return detail + " - the gameobject has no spawn row in any map, so nothing in the world gives or ends the quest)";
        if (!sObjectMgr->IsQuestGiverGameObject(sObjectMgr->GetGameObjectTemplate(entry)))
            detail += " - not QUESTGIVER nor a GOOBER without page or gossip, so the core refuses the interaction";
        return detail + ")";
    }

    /// The name of a quest source (a creature or a gameobject) for the diagnostics:
    /// `Object` is only the guid/type base and has no name of its own.
    std::string DescribeQuestSourceName(Object* source)
    {
        if (Creature* creature = source->ToCreature())
            return creature->GetName();
        if (GameObject* go = source->ToGameObject())
            return go->GetName();

        return std::string();
    }

    /// The observable state behind `Player::CanInteractWithQuestGiver` saying no
    /// for \a source. The gate is the core's own call; this only lists the
    /// conditions that call tests, in its order, so a ledger row can name *which*
    /// of them is not met (a creature that is dead or in combat, one whose faction
    /// the bot may not interact with, an out-of-range gameobject) instead of "the
    /// interaction was refused".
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

    /// The first reward item `Player::CanRewardQuest(quest, LootItemType::Item,
    /// rewardId, ...)` cannot hand over, with the core's own `CanStoreNewItem`
    /// verdict for it (`ItemId` 0 = no item the diagnostic can replay explains the
    /// refusal, i.e. the package branch the core only walks for a package item that
    /// matches the reward id).
    struct RewardStorageFailure
    {
        uint32 ItemId = 0;
        uint32 Count = 0;
        InventoryResult Result = EQUIP_ERR_OK;
    };

    /// Replays the storage half of the core's reward gate: the chosen choice item,
    /// then the quest's fixed reward items, exactly the list `CanRewardQuest` walks,
    /// so the item this names is one the core really tried.
    ///
    /// The core's gate answers with a bare bool, so "no room in the bags, or a unique-copy/currency limit" would hide the
    /// two cases that are *not* about room: an item the item store does not have
    /// (no vendor sale frees a slot for it) and a unique copy the bot already
    /// carries. The loot path names its own refusal with the same words for the same
    /// reason (`BotLootMgr`: an item absent from the item store is not "no room").
    RewardStorageFailure FindRewardStorageFailure(Player* bot, Quest const* quest, uint32 choiceItemId)
    {
        RewardStorageFailure failure;
        ItemPosCountVec dest;

        auto storeFailed = [&](uint32 itemId, uint32 count) -> bool
        {
            InventoryResult const result = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count);
            if (result == EQUIP_ERR_OK)
                return false;

            failure.ItemId = itemId;
            failure.Count = count;
            failure.Result = result;
            return true;
        };

        for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
            if (quest->RewardChoiceItemId[i] && quest->RewardChoiceItemType[i] == LootItemType::Item
                && quest->RewardChoiceItemId[i] == choiceItemId
                && storeFailed(quest->RewardChoiceItemId[i], quest->RewardChoiceItemCount[i]))
                return failure;

        // A package pick is not one of the quest's choice rows: the stack size is the package row's.
        if (choiceItemId && quest->GetQuestPackageID())
        {
            bool isChoiceRow = false;
            for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
                if (quest->RewardChoiceItemId[i] == choiceItemId)
                    isChoiceRow = true;

            if (!isChoiceRow)
                for (auto const* rows : { sDB2Manager.GetQuestPackageItems(quest->GetQuestPackageID()),
                        sDB2Manager.GetQuestPackageItemsFallback(quest->GetQuestPackageID()) })
                    if (rows)
                        for (QuestPackageItemEntry const* row : *rows)
                            if (uint32(row->ItemID) == choiceItemId
                                && storeFailed(choiceItemId, uint32(std::max<int32>(row->ItemQuantity, 1))))
                                return failure;
        }

        for (uint32 i = 0; i < quest->GetRewItemsCount(); ++i)
            if (quest->RewardItemId[i] && storeFailed(quest->RewardItemId[i], quest->RewardItemCount[i]))
                return failure;

        return failure;
    }

    /// The `detail` wording for a storage failure (`FindRewardStorageFailure`):
    /// the reason, the item it applies to, and the core's own result number.
    std::string DescribeRewardStorageFailure(RewardStorageFailure const& failure)
    {
        char const* reason = "the core refused to store it";
        switch (failure.Result)
        {
            case EQUIP_ERR_INV_FULL:          reason = "no free inventory slot"; break;
            case EQUIP_ERR_ITEM_NOT_FOUND:    reason = "the item is not in the item store"; break;
            case EQUIP_ERR_ITEM_MAX_COUNT:
            case EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED_IS:
                                              reason = "the bot already carries as many as it may"; break;
            default: break;
        }

        return std::string(reason) + " for reward item " + std::to_string(failure.ItemId)
            + " x" + std::to_string(failure.Count) + " (the core's CanStoreNewItem returned "
            + std::to_string(uint32(failure.Result)) + ")";
    }

    /// Which gate of `WorldSession::HandleQuestgiverChooseRewardOpcode` refused to
    /// reward \a questId from \a sourceGuid, by name.
    ///
    /// `SendQuestReward` can only observe "the quest is not rewarded", and the
    /// handler's refusals are mostly silent `return`s - the core logs nothing at
    /// all - so a refused reward would leave no trace (quest 35 "Further
    /// Concerns" sits COMPLETE and un-rewarded). This walks the handler's gates
    /// in its order and calls the *same* predicates it calls
    /// (`Object::hasInvolvedQuest`, `Player::CanInteractWithQuestGiver`,
    /// `Player::CanSeeStartQuest`, `Player::CanRewardQuest`), all of them
    /// side-effect free with the handler's own `msg` flag left false, so the ledger
    /// row names the gate instead of repeating that the reward was refused.
    ///
    /// \a sentChoiceItemId is the reward choice `SendQuestReward` put in the packet
    /// (0 = none, which is also the packet's own default), so the handler's
    /// item-validity gate can be replayed without re-running the reward picker
    /// (which builds and scores items). That picker only ever returns an index whose
    /// id is one of the quest's ITEM choices, so the packet's LootItemType is always
    /// `Item` - the type the storage gate below is replayed with.
    std::string DescribeRewardRejection(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32 sentChoiceItemId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return "no quest_template row for quest " + std::to_string(questId);

        // 1. the handler validates the packet's reward choice before anything else
        if (sentChoiceItemId)
        {
            bool valid = false;
            for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
                if (quest->RewardChoiceItemId[i] == sentChoiceItemId)
                    valid = true;

            // a quest-package item the core would accept (the handler's second gate)
            if (!valid && quest->GetQuestPackageID())
            {
                auto const* items = sDB2Manager.GetQuestPackageItems(quest->GetQuestPackageID());
                if (items)
                    for (QuestPackageItemEntry const* qpi : *items)
                        if (uint32(qpi->ItemID) == sentChoiceItemId && bot->CanSelectQuestPackageItem(qpi))
                            valid = true;
                if (!valid)
                    if (auto const* fb = sDB2Manager.GetQuestPackageItemsFallback(quest->GetQuestPackageID()))
                        for (QuestPackageItemEntry const* qpi : *fb)
                            if (uint32(qpi->ItemID) == sentChoiceItemId)
                                valid = true;
            }

            if (!valid)
                return "the chosen reward " + std::to_string(sentChoiceItemId)
                    + " is not one of the quest's reward choices";
        }

        // 2. the quest giver: resolved by guid, involved in the quest, interactable.
        //    The core skips all of this for an auto-complete quest (`object =
        //    _player`), so this does too.
        if (!quest->HasFlag(QUEST_FLAGS_AUTO_COMPLETE))
        {
            Object* source = ObjectAccessor::GetObjectByTypeMask(*bot, sourceGuid, TYPEMASK_UNIT | TYPEMASK_GAMEOBJECT);
            if (!source)
                return "the reward source " + sourceGuid.ToString()
                    + " is not a creature or gameobject the bot can see any more";

            if (!source->hasInvolvedQuest(questId))
            {
                std::string detail = "the reward source '" + DescribeQuestSourceName(source) + "' ("
                    + sourceGuid.ToString() + ") does not have quest " + std::to_string(questId)
                    + " involved (no creature_questender / gameobject_questender row for it)";
                if (Creature* creature = source->ToCreature())
                    if (creature->hasQuest(questId))
                        detail += "; it is that quest's starter, so the controller picked the wrong source for the turn-in";
                return detail;
            }

            if (!bot->CanInteractWithQuestGiver(source))
                return "the core refuses the interaction with '" + DescribeQuestSourceName(source) + "' ("
                    + DescribeQuestGiverInteraction(bot, source) + ")";
        }

        // 3. the quest's own state, as the handler checks it before the reward
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (!bot->CanSeeStartQuest(quest) && status == QUEST_STATUS_NONE)
            return "the bot cannot see the start of the quest and the quest is not on its log";

        if (status != QUEST_STATUS_COMPLETE && !quest->IsTurnIn())
            return std::string("the quest is ") + QuestStatusName(status)
                + " on the bot's log (the core rewards only a completed quest, and this is not a turn-in quest)";

        // 4. `CanRewardQuest`, in the handler's two steps: may the quest be rewarded
        //    at all, and can the chosen reward be handed out (the second one names
        //    the reward item and the core's own storage result)
        if (!bot->CanRewardQuest(quest, false))
            return "CanRewardQuest=false (the core's own reward gate: the quest is not complete for it, a "
                "day/week/month/seasonal cooldown is active, a level/skill/reputation requirement is no longer "
                "met, or an objective item is no longer in the bags) [status " + std::to_string(uint32(bot->GetQuestStatus(quest->GetQuestId())))
                + ", day " + std::to_string(bot->SatisfyQuestDay(quest, false)) + ", week " + std::to_string(bot->SatisfyQuestWeek(quest, false))
                + ", month " + std::to_string(bot->SatisfyQuestMonth(quest, false)) + ", seasonal " + std::to_string(bot->SatisfyQuestSeasonal(quest, false))
                + ", level " + std::to_string(bot->SatisfyQuestLevel(quest, false)) + ", skill " + std::to_string(bot->SatisfyQuestSkill(quest, false))
                + ", rep " + std::to_string(bot->SatisfyQuestReputation(quest, false)) + ", rewarded " + std::to_string(bot->GetQuestRewardStatus(quest->GetQuestId())) + "]";

        if (!bot->CanRewardQuest(quest, LootItemType::Item, sentChoiceItemId, false))
        {
            RewardStorageFailure const failure = FindRewardStorageFailure(bot, quest, sentChoiceItemId);
            return "the reward cannot be handed out: " + (failure.ItemId
                ? DescribeRewardStorageFailure(failure)
                : std::string("the core's storage gate refused it and no reward item the diagnostic replays explains it"));
        }

        // Nothing in the handler's path refuses it and the quest is still not
        // rewarded: say exactly that instead of guessing a gate.
        return std::string("no gate this diagnostic knows refused it (status ") + QuestStatusName(status)
            + ", CanRewardQuest=true)";
    }

    /// Send `CMSG_QUEST_GIVER_CHOOSE_REWARD` for \a questId to \a sourceGuid - a
    /// creature or a gameobject, the core resolves either through
    /// TYPEMASK_UNIT | TYPEMASK_GAMEOBJECT. Without a client there is nobody to
    /// pick a reward, so `PickBestQuestReward` takes Zygor's choice for a human
    /// (an upgrade, else the choice that sells for the most money) and the reason
    /// is logged; a quest with no item choice sends an empty choice, which the
    /// handler accepts.
    ///
    /// Shared by DoTurnIn and UseGameObjectQuestSource so the reward rule has one
    /// implementation.
    ///
    /// \a sentChoiceItemId receives the reward choice the packet carried (0 = none),
    /// which is what `DescribeRewardRejection` needs to replay the handler's gates
    /// against the exact packet that was refused.
    /// `Guide.quest.reward_picked` is written once the core has rewarded the quest
    /// (before the equip pass, so the event order is pick, equip, the caller's
    /// `turned_in`); a call the core refuses writes none, so a refused turn-in that
    /// is retried every tick does not log a pick per tick.
    /// @return true when the core rewarded the quest.
    bool SendQuestReward(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32* sentChoiceItemId = nullptr, EvSpan span = EvSpan())
    {
        WorldPackets::Quest::QuestGiverChooseReward packet((WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)));
        packet.QuestGiverGUID = sourceGuid;
        packet.QuestID = int32(questId);

        uint32 choiceItemId = 0;
        BotRewardPick pick;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (quest)
        {
            // A socket-less bot never sees the reward list, so the gear advisor
            // picks Zygor's way: the biggest upgrade, else the choice that sells
            // for the most money (see `PickBestQuestReward`). The reason is logged
            // with the pick so a taken reward says *why* it was taken.
            pick = sBotGearMgr->PickBestQuestReward(bot, questId);
            if (pick.ItemId)
            {
                packet.Choice.LootItemType = pick.ItemType;
                packet.Choice.Item.ItemID = int32(pick.ItemId);
                choiceItemId = pick.ItemId;
            }
        }

        if (sentChoiceItemId)
            *sentChoiceItemId = choiceItemId;

        // Written only once the core has rewarded the quest, before the equip pass.
        auto const rewarded = [&]()
        {
            if (quest && pick.ItemId)
            {
                BotEvent ev("Guide", "quest", "reward_picked");
                ev.Bot(bot).Span(span.Attempt, span.Trip)
                    .Int("step", span.Step)
                    .UInt("quest", questId).UInt("item", pick.ItemId).Int("choice", pick.PackageId ? -1 : int64(pick.Index))
                    .UInt("of", quest->GetRewChoiceItemsCount()).UInt("package", pick.PackageId).Str("why", pick.Reason).Emit();
            }
            sBotGearMgr->TryEquipUpgrades(bot);
            return true;
        };

        // A repeatable quest (a daily one) keeps no rewarded status: it leaves the log.
        bool const wasComplete = bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE;
        auto const given = [&]()
        {
            QuestStatus const status = bot->GetQuestStatus(questId);
            return status == QUEST_STATUS_REWARDED || (status == QUEST_STATUS_NONE && wasComplete && quest && quest->IsRepeatable());
        };

        bot->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
        if (given())
        {
            // Only loot ticks ran the equip pass, so a reward upgrade sat in the bags until some later
            // drop (a picked reward such as 55948 stays unequipped).
            return rewarded();
        }

        // A reward the core will not hand out because the bags are full is the
        // framework's to fix: a human vendors the junk and asks again. The loot path
        // already does that (`BotLootMgr::SellSurplus`, which never sells what the
        // gear advisor would wear or grow into, nor a quest/key item, heirloom or
        // bag) and `BotAI` sweeps with it periodically, but the reward path did not -
        // so a bot whose backpack filled up while questing left the quest COMPLETE
        // and every successor behind it blocked (live: quest 26356 "Captain Sanders'
        // Hidden Treasure" refused on the storage gate; reproduced in
        // `slice-precheck` with a full bag). Only *room* can be made this way: a
        // unique copy the bot already carries, or an item the item store does not
        // have, is not what a vendor sale frees - those stay in the ledger, named.
        if (quest && bot->CanRewardQuest(quest, false))
        {
            RewardStorageFailure const failure = FindRewardStorageFailure(bot, quest, choiceItemId);
            if (failure.ItemId && (failure.Result == EQUIP_ERR_INV_FULL
                || failure.Result == EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED_IS))
            {
                // The sale is the `Items.sell.sold` event (why=quest_reward).
                if (sBotLootMgr->SellSurplus(bot, "quest_reward"))
                    bot->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
            }
        }

        if (!given())
            return false;

        return rewarded();
    }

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

    /// The `no_drop_source` detail: neither loot table the hunt resolves - the
    /// creature one and the gameobject one - can hand the item out. The cases
    /// worth telling apart are the data gaps, because they are different work
    /// items: an item the *client* lists on a creature (`creature_questitem`)
    /// whose loot row was never imported - the hunt's own half of the pair is
    /// fine, the row is what is missing; an item no list anywhere mentions
    /// (missing data); an item a gobject *lists* in `gameobject_questitem`
    /// without having a loot table of its own (the core has no path that hands
    /// those out - not even to a real client); and an item in
    /// `gameobject_loot_template` whose loot id no `gameobject_template` row
    /// references (the loot table is orphaned).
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

    /// True when \a entry is one of the gameobjects that can yield \a itemId.
    /// Lets the hunt keep a gameobject it already picked without re-running the
    /// 250 yd search every action tick, as IsItemSourceCreature does for the
    /// creature path.
    bool IsItemSourceGameObject(uint32 itemId, uint32 entry, bool withoutQuest = false)
    {
        std::vector<uint32> const& entries = GetItemSourceGameObjects(itemId, withoutQuest);
        return std::find(entries.begin(), entries.end(), entry) != entries.end();
    }

    /// The nearest spawned, phase-compatible gameobject whose loot can yield
    /// \a itemId, skipping the ones this bot has already emptied. Used to hunt
    /// the drop source of an item objective when no creature drops it.
    ///
    /// The grid search (`WorldObject::FindNearestGameObject`) is the same one the
    /// creature hunt uses and already filters on phase, so a gameobject the bot
    /// cannot see is never picked.
    /// True when the gameobject entry's SmartAI credits a quest: a
    /// call-areaexplored / call-groupevent / kill-credit action, or a cast of a spell
    /// with a Kill Credit, Kill Credit2 or Quest Complete effect. Computed once per
    /// entry from smart_scripts and the spell data.
    bool GameObjectScriptCreditsQuest(uint32 entry)
    {
        static std::unordered_map<uint32, bool> cache;
        // Bots update on the map threads: the lock covers the lookup and the fill,
        // as GetItemSourceGameObjects' cache does.
        static std::mutex cacheMutex;
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const it = cache.find(entry);
        if (it != cache.end())
            return it->second;

        bool credits = false;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_GAMEOBJECT))
        {
            switch (holder.GetActionType())
            {
                case SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS:
                case SMART_ACTION_CALL_GROUPEVENTHAPPENS:
                case SMART_ACTION_CALL_KILLEDMONSTER:
                    credits = true;
                    break;
                case SMART_ACTION_CAST:
                case SMART_ACTION_SELF_CAST:
                case SMART_ACTION_CROSS_CAST:
                    if (SpellInfo const* info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE))
                        credits = info->HasEffect(SPELL_EFFECT_KILL_CREDIT) || info->HasEffect(SPELL_EFFECT_KILL_CREDIT2)
                            || info->HasEffect(SPELL_EFFECT_QUEST_COMPLETE);
                    break;
                default:
                    break;
            }
            if (credits)
                break;
        }

        cache.emplace(entry, credits);
        return credits;
    }

    GameObject* FindItemSourceGameObject(Player* bot, uint32 itemId, float range, bool withoutQuest = false,
        std::function<bool(GameObject*)> const& skip = {})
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

    /// The first incomplete GAMEOBJECT objective of \a questId, as the gameobject
    /// entry it names (\a goEntry, from the objective's ObjectID). The controller
    /// credits the objective by reaching that gameobject, so the entry is all the
    /// caller needs; false when the quest has no such objective left.
    bool FindIncompleteGameObjectObjective(Player* bot, uint32 questId, uint32& goEntry)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            goEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }

    /// The first incomplete TALKTO objective of \a questId, as the creature entry
    /// the bot has to talk to (\a npcEntry, from the objective's ObjectID). Zygor
    /// guides walk to these NPCs on a `talk` step (`talk with Wrathion |q
    /// 66577/1`), which is where the credit belongs; false when the quest has no
    /// such objective left.
    bool FindIncompleteTalkToObjective(Player* bot, uint32 questId, uint32& npcEntry, uint32 stepNpc = 0)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        // A step that names a creature one of the quest's TALKTO objectives names talks to that creature only.
        bool const stepNpcNamed = stepNpc && std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_TALKTO && objective.ObjectID == int32(stepNpc);
        });

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_TALKTO)
                continue;
            if (stepNpcNamed && objective.ObjectID != int32(stepNpc))
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            // Sequenced behind an open objective: the talk would credit nothing yet.
            if (objective.ObjectID <= 0 || !bot->IsQuestObjectiveCompletable(questId, objective.ID))
                continue;

            npcEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }

    /// True when \a creature's gossip menu - the one this *bot* would be shown,
    /// conditions included - has an option that costs money. A priced option is the
    /// shape of a "pay for the interaction" objective; only 22 exist in this
    /// dataset's whole `gossip_menu_option`.
    bool CreatureHasPricedGossipOption(Player* bot, Creature* creature)
    {
        uint32 const menuId = bot->GetGossipMenuForSource(creature);
        if (!menuId)
            return false;

        for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
            if (item.BoxMoney > 0 && item.Conditions.Meets(bot, creature))
                return true;

        return false;
    }

    /// Whether \a creature may be asked for a free gossip pick: a friendly, calm NPC in the bot's phase.
    bool IsFreeGossipSource(Player* bot, Creature* creature)
    {
        return bot->InSamePhase(creature) && !creature->IsInCombat() && !bot->IsValidAttackTarget(creature);
    }

    /// Whether \a creature's SmartAI answers a pick of option \a orderIndex in menu \a menuId with the kill credit of
    /// one of \a entries (SMART_ACTION_CALL_KILLEDMONSTER on the gossip-select row or along its link chain), for the
    /// script keyed by the creature's spawn when it has one, else by its entry.
    bool SmartGossipSelectCredits(Player* bot, Creature* creature, uint32 menuId, uint32 orderIndex,
        std::vector<uint32> const& entries)
    {
        if (creature->GetAIName() != "SmartAI")
            return false;

        SmartAIEventList events;
        if (creature->GetSpawnId())
            events = sSmartScriptMgr->GetScript(-int32(creature->GetSpawnId()), SMART_SCRIPT_TYPE_CREATURE);
        if (events.empty())
            events = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);

        auto const credits = [&entries](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER
                && std::find(entries.begin(), entries.end(), holder.action.killedMonster.creature) != entries.end();
        };

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_SELECT || holder.event.gossip.sender != menuId
                || holder.event.gossip.action != orderIndex
                || !sConditionMgr->IsObjectMeetingSmartEventConditions(holder.entryOrGuid, holder.event_id,
                    holder.source_type, bot, creature))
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

    /// True when the menu \a bot would be shown by \a creature, conditions included, has a free option the
    /// creature's script answers with the credit of one of \a entries.
    bool CreatureHasFreeCreditOption(Player* bot, Creature* creature, std::vector<uint32> const& entries)
    {
        if (entries.empty() || !IsFreeGossipSource(bot, creature))
            return false;

        uint32 const menuId = bot->GetGossipMenuForSource(creature);
        if (!menuId)
            return false;

        for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
            if (!item.BoxMoney && item.Conditions.Meets(bot, creature)
                && SmartGossipSelectCredits(bot, creature, menuId, item.OrderIndex, entries))
                return true;

        return false;
    }

    /// The NPC a gossip-credited objective belongs to: the creature nearest the bot that has a priced gossip option and
    /// whose SmartAI credits one of \a entries, else the nearest one with a free option that credits one of
    /// \a freeEntries. It stands within BOT_PAID_GOSSIP_RANGE (2d) of the step's point \a x, \a y; the bot stands
    /// within that range of the point too, so the search around the bot is twice as wide. The option itself is re-read
    /// from the menu the bot is actually offered before it is selected. nullptr when none.
    Creature* FindCreditGossipNpc(Player* bot, std::vector<uint32> const& entries,
        std::vector<uint32> const& freeEntries, float x, float y)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * BOT_PAID_GOSSIP_RANGE, FindCreatureOptions());

        auto const& index = GetSaiCreditIndex();
        auto const creditsEntry = [&](Creature const* creature)
        {
            for (uint32 const entry : entries)
                if (auto const itr = index.find(entry); itr != index.end())
                    for (auto const& [sourceType, entryOrGuid] : itr->second)
                        if (sourceType == SMART_SCRIPT_TYPE_CREATURE
                            && (entryOrGuid == int32(creature->GetEntry()) || entryOrGuid == -int32(creature->GetSpawnId())))
                            return true;
            return false;
        };

        Creature* priced = nullptr;
        Creature* free = nullptr;
        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive() || !creature->IsGossip() || creature->GetExactDist2d(x, y) > BOT_PAID_GOSSIP_RANGE)
                continue;

            if (creditsEntry(creature) && CreatureHasPricedGossipOption(bot, creature))
            {
                if (!priced || bot->GetDistance(creature) < bot->GetDistance(priced))
                    priced = creature;
            }
            else if (CreatureHasFreeCreditOption(bot, creature, freeEntries))
            {
                if (!free || bot->GetDistance(creature) < bot->GetDistance(free))
                    free = creature;
            }
        }

        return priced ? priced : free;
    }

    /// The spawned gameobject whose use casts a spell (GameObjectUseSpells) crediting one of \a entries (a KILL_CREDIT effect naming
    /// it): quest 67700's 'Take the portal or the ship' (194131) is effect 1 of spell 464137, which the Stormwind
    /// docks' 'Portal to the Dragon Isles' (466766, a type-22 spellcaster) casts on its user. Bounded twice: the
    /// object must stand within \a range (2d) of the step's guide point - the radius the point-gated search uses -
    /// and its spell must name the objective's credit entry, so neither a far object nor an unrelated scripted one
    /// next to the point matches. The grid search is the bot's own (BOT_GAMEOBJECT_SEARCH_RANGE): until the object
    /// is that close, the step's walk toward the point goes on. An object in \a used is not offered again, nor is a
    /// chest the bot cannot activate (its quest loot is already held, or it is restocking). nullptr when none.
    GameObject* FindSpellCreditGameObject(Player* bot, std::vector<uint32> const& entries, float x, float y, float range,
        std::vector<ObjectGuid> const& used)
    {
        if (entries.empty())
            return nullptr;

        auto credits = [&entries](GameObjectTemplate const* info) -> bool
        {
            for (uint32 spellId : GameObjectUseSpells(*info))
                for (uint32 entry : entries)
                    if (SpellCreditsEntry(spellId, entry))
                        return true;
            return false;
        };

        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, BOT_GAMEOBJECT_SEARCH_RANGE);
        GameObject* nearest = nullptr;
        for (GameObject* go : gameObjects)
        {
            GameObjectTemplate const* info = go->GetGOInfo();
            if (!info || !go->isSpawned() || !go->InSamePhase(bot) || go->GetExactDist2d(x, y) > range
                || IsOppositeFactionPortal(bot, go) || !credits(info) || !BotLootMgr::ChestOpenableBy(bot, go))
                continue;
            if (std::ranges::find(used, go->GetGUID()) != used.end())
                continue;
            if (!nearest || go->GetExactDist2d(x, y) < nearest->GetExactDist2d(x, y))
                nearest = go;
        }
        return nearest;
    }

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

    /// The gossip options \a creature's SmartAI acts on (SMART_EVENT_GOSSIP_SELECT):
    /// one (menu, option) pair per row, 0 meaning "any". A
    /// creature without such a row has no scripted gossip a bot could pick.
    std::vector<std::pair<uint32, uint32>> GetSmartGossipSelects(Creature* creature)
    {
        std::vector<std::pair<uint32, uint32>> selects;
        if (!creature || creature->GetAIName() != "SmartAI")
            return selects;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.event.type == SMART_EVENT_GOSSIP_SELECT)
                selects.emplace_back(holder.event.gossip.sender, holder.event.gossip.action);
        return selects;
    }

    /// A gossip creature whose options a C++ script acts on (its AI's OnGossipSelect): no SmartAI row
    /// lists them, so only the guide's `|gossip <GossipOptionID>` names the option to pick.
    bool IsCppGossipCreature(Creature const* creature)
    {
        return creature && creature->IsGossip() && creature->GetScriptId() && creature->GetAIName() != "SmartAI";
    }

    /// The step names a gossip option to pick - by GossipOptionID (`|gossip N`) or by its text
    /// (`Select _"<text>"_`).
    bool StepNamesGossipOption(BotGuideStep const& step)
    {
        return step.GossipOptionId != 0 || !step.GossipOptionText.empty();
    }

    /// The gossip menu the creature shows this bot holds the option the step names (by id or text).
    bool CreatureOffersStepOption(Player const* bot, Creature const* creature, BotGuideStep const& step)
    {
        if (!StepNamesGossipOption(step))
            return false;
        for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(bot->GetGossipMenuForSource(creature)))
            if ((step.GossipOptionId && item.GossipOptionID == step.GossipOptionId)
                || (!step.GossipOptionText.empty() && item.OptionText == step.GossipOptionText))
                return true;
        return false;
    }

    /// The row's own open objective counts a creature that stands nowhere in the world, and the row names a gossip option of
    /// a spawned NPC with a script of its own: that script gives the credit when the option is picked.
    bool StepGossipOptionGivesCredit(Player* bot, BotGuideStep const& step)
    {
        if ((step.Action != BotGuideAction::Talk && step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob)
            || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || !StepNamesGossipOption(step)
            || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE || !CreatureEntryIsSpawned(step.NpcId))
            return false;
        CreatureTemplate const* npc = sObjectMgr->GetCreatureTemplate(step.NpcId);
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        return npc && npc->ScriptID && own && own->Type == QUEST_OBJECTIVE_MONSTER && !bot->IsQuestObjectiveComplete(step.QuestId, own->ID)
            && !CreatureEntryIsSpawned(uint32(own->ObjectID));
    }

    /// The option of the bot's open gossip menu the step names - by its `|gossip N` GossipOptionID
    /// (Zygor's `Select _"I'm ready."_ |gossip 122851`), else by its `Select _"<text>"_`; nullptr when the
    /// step names none or the menu does not offer it. \a pickedBy gets the matcher that picked.
    GossipMenuItem const* FindStepGossipOption(Player* bot, BotGuideStep const& step, char const** pickedBy = nullptr)
    {
        if (!bot || !StepNamesGossipOption(step))
            return nullptr;
        return FindGossipOptionByIdOrText(bot->PlayerTalkClass->GetGossipMenu(), step.GossipOptionId, step.GossipOptionText, pickedBy);
    }

    /// How many options a gossip walk picks in the submenus behind the first pick.
    constexpr uint32 BOT_GOSSIP_SUBMENU_MAX_PICKS = 4;

    /// The option of the bot's open gossip menu that leads, through ActionMenuID, to a submenu option \a npc's SmartAI
    /// answers with the kill credit of one of \a questId's open MONSTER objectives, within
    /// BOT_GOSSIP_SUBMENU_MAX_PICKS submenus, the shortest path first. Priced options are not followed. nullptr when no
    /// option leads to a credit.
    GossipMenuItem const* FindGossipSubmenuCreditOption(Player* bot, Creature* npc, uint32 questId)
    {
        Quest const* quest = bot && npc ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest)
            return nullptr;
        std::vector<uint32> entries;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && !bot->IsQuestObjectiveComplete(questId, objective.ID))
                entries.push_back(uint32(objective.ObjectID));
        if (entries.empty())
            return nullptr;

        GossipMenu const& shown = bot->PlayerTalkClass->GetGossipMenu();
        std::set<uint32> visited = { shown.GetMenuId() };
        // The menus of one depth, each with the shown menu's option that leads to it.
        std::vector<std::pair<uint32, GossipMenuItem const*>> level;
        for (GossipMenuItem const& item : shown.GetMenuItems())
            if (!item.BoxMoney && item.ActionMenuID && visited.insert(item.ActionMenuID).second)
                level.emplace_back(item.ActionMenuID, &item);

        for (uint32 depth = 0; depth < BOT_GOSSIP_SUBMENU_MAX_PICKS && !level.empty(); ++depth)
        {
            std::vector<std::pair<uint32, GossipMenuItem const*>> next;
            for (auto const& [menuId, first] : level)
                for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                {
                    if (item.BoxMoney || !item.Conditions.Meets(bot, npc))
                        continue;
                    if (SmartGossipSelectCredits(bot, npc, menuId, item.OrderIndex, entries))
                        return first;
                    if (item.ActionMenuID && visited.insert(item.ActionMenuID).second)
                        next.emplace_back(item.ActionMenuID, first);
                }
            level = std::move(next);
        }
        return nullptr;
    }

    /// What FollowGossipSubmenus picked: the menus it went through and the last option it selected.
    struct GossipSubmenuWalk
    {
        uint32 Picks = 0;
        uint32 LastMenu = 0;
        int32 LastGossipOptionId = 0;
        std::string LastOptionText;
    };

    /// After a pick opened a submenu of \a npc (`Select _"What do you mean, "high quality"?"_` ->
    /// `Select _"What do you want to give Miguel?"_` -> `Select _"I will find these for you."_`), keep picking as a
    /// client's player clicks through it: the option the NPC's SmartAI acts on in the shown menu, else the option that
    /// leads to a submenu crediting the quest, else the menu's only option that opens a menu not shown yet. Stops once
    /// \a questId's objective total moves, at a menu already shown, at a menu with no such option, or after
    /// BOT_GOSSIP_SUBMENU_MAX_PICKS picks. \a firstMenu is the menu the first pick was made in.
    GossipSubmenuWalk FollowGossipSubmenus(Player* bot, Creature* npc, uint32 firstMenu, uint32 questId, int32 before)
    {
        GossipSubmenuWalk walk;
        if (!bot || !npc)
            return walk;
        std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
        std::set<uint32> shown = { firstMenu };
        for (uint32 depth = 0; depth < BOT_GOSSIP_SUBMENU_MAX_PICKS; ++depth)
        {
            if (!bot->IsInWorld() || GetQuestObjectiveTotal(bot, questId) != before)
                break;
            GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
            uint32 const shownMenu = menu.GetMenuId();
            if (!shownMenu || menu.Empty() || !shown.insert(shownMenu).second)
                break;

            // A row naming the option's index exactly wins over a row whose action 0 matches any option: SmartAI
            // fires a gossip-select row only for that index, so a quiz's right answer at index 0 is not the wildcard.
            GossipMenuItem const* pick = nullptr;
            GossipMenuItem const* exact = nullptr;
            for (GossipMenuItem const& item : menu.GetMenuItems())
                for (auto const& [sender, action] : selects)
                    if (sender == shownMenu && (!action || action == item.OrderIndex))
                    {
                        pick = &item;
                        if (action == item.OrderIndex && !exact)
                            exact = &item;
                    }
            if (exact)
                pick = exact;
            if (!pick)
                pick = FindGossipSubmenuCreditOption(bot, npc, questId);
            if (!pick && menu.GetMenuItemCount() == 1)
            {
                GossipMenuItem const& only = menu.GetMenuItems().front();
                if (only.ActionMenuID && !shown.contains(only.ActionMenuID))
                    pick = &only;
            }
            if (!pick)
                break;

            walk.LastMenu = shownMenu;
            walk.LastGossipOptionId = pick->GossipOptionID;
            walk.LastOptionText = pick->OptionText;
            ++walk.Picks;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = pick->GossipOptionID;
            select.GossipID = int32(shownMenu);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        }
        return walk;
    }

    /// A `collect` row whose own item is an ITEM objective of its quest still short of its amount: the row gathers
    /// that item. The same item can also be the quest's use item for another objective; using it or waiting to use
    /// it then spends what the row is still collecting, so neither comes before the hunt.
    bool CollectRowItemObjectiveOpen(Player* bot, BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Collect || !step.ItemId || !step.QuestId)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId
                && bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        return false;
    }

    /// The item a `collect`/hint step hunts: the step's own source item while the
    /// bot does not hold it (IsCollectSourceItemStep), else the first incomplete
    /// ITEM objective of the step's quest (FindIncompleteItemObjective).
    bool FindStepHuntItem(Player* bot, BotGuideStep const& step, uint32& itemId)
    {
        if (IsCollectSourceItemStep(step))
        {
            if (bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true))
                return false;
            itemId = step.ItemId;
            return true;
        }

        // A `collect` whose own item is an open ITEM objective of its quest hunts that item, not the quest's
        // first open one (66112: 190386 at Baron Crustcore, not 194548 at Baron Ashflow).
        if (step.Action == BotGuideAction::Collect && step.ItemId)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId
                        && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    {
                        itemId = step.ItemId;
                        return true;
                    }

        // Any other row naming an open ITEM objective (`|q Q/N`) hunts that objective's item when the world has a source for
        // it: the quest's other items are its other rows' business, and one of them can come from a talk no hunt finds.
        if (step.ObjectiveIndex >= 1)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0 && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                && bot->GetQuestObjectiveData(*own) < own->Amount)
                if (uint32 const ownItem = uint32(own->ObjectID); !GetItemSourceCreatures(ownItem).empty()
                    || !GetItemSourceGameObjects(ownItem).empty() || !GetItemSpellClickCreatures(ownItem).empty())
                {
                    itemId = ownItem;
                    return true;
                }

        if (!FindIncompleteItemObjective(bot, step.QuestId, itemId))
            return false;

        // An `objective` row naming its own open MONSTER objective does not hunt an ITEM objective sequenced behind an
        // open one: the item can be looted early (a quest's item drop list allows it) but credits nothing then, and the
        // row's own credit would never be tried.
        if (step.Action == BotGuideAction::Objective && step.ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
                if (QuestObjective const* own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                    own && own->Type == QUEST_OBJECTIVE_MONSTER && bot->GetQuestObjectiveData(*own) < own->Amount)
                    for (QuestObjective const& objective : quest->GetObjectives())
                        if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId
                            && !bot->IsQuestObjectiveCompletable(step.QuestId, objective.ID))
                        {
                            itemId = 0;
                            return false;
                        }
        return true;
    }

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

    /// DescribePhasedAway for the creatures that can drop \a itemId.
    std::string DescribePhasedAwayItemSource(Player const* bot, uint32 itemId, bool withoutQuest = false)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId, withoutQuest))
            if (std::string const detail = DescribePhasedAway(bot, "creature", entry); !detail.empty())
                return detail;
        return "";
    }

    /// True when \a entry is one of the creatures that can drop \a itemId.
    /// Lets the hunt keep a dropper it already picked without re-running the
    /// 250 yd search every action tick (which would make every bot scan the
    /// grids around it four times a second).
    bool IsItemSourceCreature(uint32 itemId, uint32 entry, bool withoutQuest = false)
    {
        std::vector<uint32> const& entries = GetItemSourceCreatures(itemId, withoutQuest);
        return std::find(entries.begin(), entries.end(), entry) != entries.end();
    }

    /// The creature entries a step that names no creature of its own must hunt for
    /// \a questId: for every still-incomplete MONSTER objective, the creatures whose
    /// death credits it (GetKillCreditCreatures), most-spawned first so the walk
    /// target of a step whose guide point is vague is a real camp of them.
    std::vector<uint32> GetQuestKillTargets(Player* bot, uint32 questId)
    {
        std::vector<uint32> targets;
        if (!bot || !questId)
            return targets;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return targets;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            // A part without a share of the progress bar moves nothing (a counter the quest's own scripts read).
            if ((objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && objective.ProgressBarWeight <= 0.0f)
                continue;
            if (bot->GetQuestObjectiveData(questId, objective.ID) >= objective.Amount)
                continue;

            for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
                if (std::find(targets.begin(), targets.end(), entry) == targets.end())
                    targets.push_back(entry);
        }

        std::stable_sort(targets.begin(), targets.end(), [](uint32 left, uint32 right)
        {
            return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
        });
        return targets;
    }
}

namespace BotQuestDetail
{
    void AddProgressBarKillTargets(Player* bot, uint32 questId, QuestObjective const* objective, std::vector<uint32>& targets)
    {
        if (!bot || !questId || !objective)
            return;
        if (objective->Type != QUEST_OBJECTIVE_PROGRESS_BAR && !(objective->Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return;
        for (QuestObjective const& part : quest->GetObjectives())
        {
            if (!(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) || part.Type != QUEST_OBJECTIVE_MONSTER
                || part.ObjectID <= 0 || part.StorageIndex < 0 || part.ProgressBarWeight <= 0.0f)
                continue;
            if (bot->GetQuestObjectiveData(part) >= part.Amount)
                continue;
            for (uint32 entry : GetKillCreditCreatures(uint32(part.ObjectID)))
                if (std::find(targets.begin(), targets.end(), entry) == targets.end())
                    targets.push_back(entry);
        }
    }
}

namespace
{
    /// The gameobjects whose use fills \a questId's progress bar when \a objective is that bar or one of its parts: for
    /// every PART_OF_PROGRESS_BAR objective still below its Amount, the object of a GAMEOBJECT part and the loot sources
    /// of an ITEM part's item, appended to \a targets after what is already there. A guide row names one object of the
    /// bar; the bar fills from any of them.
    void AddProgressBarGatherTargets(Player* bot, uint32 questId, QuestObjective const* objective, std::vector<uint32>& targets)
    {
        if (!bot || !questId || !objective || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return;
        if (objective->Type != QUEST_OBJECTIVE_PROGRESS_BAR && !(objective->Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return;
        auto const add = [&targets](uint32 entry)
        {
            if (entry && std::find(targets.begin(), targets.end(), entry) == targets.end())
                targets.push_back(entry);
        };
        for (QuestObjective const& part : quest->GetObjectives())
        {
            if (!(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) || part.ObjectID <= 0 || part.StorageIndex < 0)
                continue;
            if (bot->GetQuestObjectiveData(part) >= part.Amount)
                continue;
            if (part.Type == QUEST_OBJECTIVE_GAMEOBJECT)
                add(uint32(part.ObjectID));
            else if (part.Type == QUEST_OBJECTIVE_ITEM)
                for (uint32 entry : GetItemSourceGameObjects(uint32(part.ObjectID)))
                    add(entry);
        }
    }

    /// Does killing \a entry credit any of \a questId's kill objectives - directly, or
    /// through the `KillCredit1`/`KillCredit2` of its template? The direct comparison
    /// alone (`IsQuestObjectiveCreature`) calls every attack on a proxy-kill creature
    /// "not a kill objective of quest ...", which is the opposite of the truth.
    bool CreatureCreditsKillObjective(uint32 questId, uint32 entry)
    {
        if (!questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;

            std::vector<uint32> const& crediting = GetKillCreditCreatures(uint32(objective.ObjectID));
            if (std::find(crediting.begin(), crediting.end(), entry) != crediting.end())
                return true;
        }

        return false;
    }

    /// The area triggers the world database binds to \a questId (areatrigger_involvedrelation, through
    /// ObjectMgr's quest area trigger store).
    ///
    /// An AREATRIGGER objective has no usable ObjectID (the client stores -1 and
    /// resolves the trigger from that table), and it is only credited when the
    /// *client* reports entering the trigger; see AnnounceQuestAreaTrigger.
    std::vector<uint32> const& GetQuestAreaTriggers(uint32 questId)
    {
        return BotWorldIndex::QuestAreaTriggers(questId);
    }

    /// True when \a questId is on the log, still incomplete, and is an exploration
    /// quest: one with an AREATRIGGER objective ("scout through the mine") or the
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` flag. Those are completed by walking
    /// the area, which a socket-less bot can never report.
    ///
    /// Deliberately not "has an uncredited objective": a bot whose objective was
    /// credited by an earlier run (or by a real client) but whose explored flag is
    /// unset still cannot complete the quest - `Player::CanCompleteQuest` refuses a
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` quest until `QuestStatusData::Explored`
    /// is true - and the credit path below is idempotent, so it is safe to run on
    /// every visit until the quest is done.
    /// \a questId is incomplete only for its completion event (QUEST_FLAGS_COMPLETION_EVENT or
    /// COMPLETION_AREA_TRIGGER, Player::CanCompleteQuest's `Explored`): every required objective is complete.
    bool AwaitsQuestCompletionEvent(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || !(quest->HasFlag(QUEST_FLAGS_COMPLETION_EVENT) || quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER)))
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & (QUEST_OBJECTIVE_FLAG_OPTIONAL | QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
                && !bot->IsQuestObjectiveComplete(slot, quest, objective))
                return false;
        return true;
    }

    bool NeedsExplorationCredit(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->FindQuestSlot(questId) >= MAX_QUEST_LOG_SIZE)
            return false;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER))
            return true;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_AREATRIGGER)
                return true;

        return false;
    }

    /// \a at as "id (map M, x, y, z, radius R)", for the step diagnostics.
    std::string DescribeAreaTrigger(AreaTriggerEntry const* at)
    {
        if (!at)
            return "missing from AreaTrigger.db2";

        return "id " + std::to_string(at->ID) + " (map " + std::to_string(uint32(at->ContinentID))
            + ", " + std::to_string(int32(at->Pos.X)) + ", " + std::to_string(int32(at->Pos.Y))
            + ", " + std::to_string(int32(at->Pos.Z)) + ", radius " + std::to_string(uint32(at->Radius))
            + ", shape " + std::to_string(int32(at->ShapeType)) + ")";
    }

    /// Spell -> the creature entries whose SmartAI casts it: SMART_ACTION_CAST (11) in the creature's own
    /// script (source_type 0, positive entryorguid), or in a timed action list (source_type 9) that a creature script
    /// calls with SMART_ACTION_CALL_TIMED_ACTIONLIST (80) / CALL_RANDOM_TIMED_ACTIONLIST (87, params 1-6) /
    /// CALL_RANDOM_RANGE_TIMED_ACTIONLIST (88, params 1-2 as a range). Built once from smart_scripts.
    std::unordered_map<uint32, std::vector<uint32>> const& GetSaiSpellCasterIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            std::unordered_map<int64, std::vector<uint32>> spellsOfList;      // timed action list id -> spells it casts
            std::unordered_map<int64, std::vector<uint32>> directSpells;      // creature entry -> spells
            std::vector<std::pair<uint32, std::vector<int64>>> calls;         // creature entry -> lists it calls
            // Getters match the column types (source_type/action_type tinyint unsigned, entryorguid bigint,
            // action_param* int unsigned): a narrower getter ASSERTs on a value it would truncate.
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query("SELECT source_type, entryorguid, action_type, action_param1, action_param2,"
                    " action_param3, action_param4, action_param5, action_param6 FROM smart_scripts"
                    " WHERE action_type IN (11, 80, 87, 88)"); }))
                do
                {
                    Field* f = result->Fetch();
                    uint8 const sourceType = f[0].GetUInt8();
                    int64 const owner = f[1].GetInt64();
                    uint8 const action = f[2].GetUInt8();
                    if (action == 11)
                    {
                        if (sourceType == 9)
                            spellsOfList[owner].push_back(f[3].GetUInt32());
                        else if (sourceType == 0 && owner > 0)
                            directSpells[owner].push_back(f[3].GetUInt32());
                        continue;
                    }
                    if (sourceType != 0 || owner <= 0 || owner > int64(std::numeric_limits<uint32>::max()))
                        continue;
                    std::vector<int64> lists;
                    if (action == 80)
                        lists.push_back(f[3].GetUInt32());
                    else if (action == 87)
                    {
                        for (int i = 3; i < 9; ++i)
                            if (uint32 const id = f[i].GetUInt32())
                                lists.push_back(id);
                    }
                    else
                    {
                        int64 const first = f[3].GetUInt32();
                        int64 const last = f[4].GetUInt32();
                        for (int64 id = first; id > 0 && id <= last && id < first + 16; ++id)
                            lists.push_back(id);
                    }
                    calls.emplace_back(uint32(owner), std::move(lists));
                } while (result->NextRow());
            for (auto const& [entry, spells] : directSpells)
                for (uint32 spell : spells)
                    built[spell].push_back(uint32(entry));
            for (auto const& [entry, lists] : calls)
                for (int64 list : lists)
                    if (auto const itr = spellsOfList.find(list); itr != spellsOfList.end())
                        for (uint32 spell : itr->second)
                            built[spell].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// The creature entries whose SmartAI casts a spell with a KILL_CREDIT/KILL_CREDIT2 effect naming \a creditEntry.
    std::vector<uint32> GetCreditCasterEntries(uint32 creditEntry)
    {
        std::vector<uint32> casters;
        auto const& spellIndex = GetSpellCreditIndex();
        auto const& casterIndex = GetSaiSpellCasterIndex();
        if (auto const itr = spellIndex.find(creditEntry); itr != spellIndex.end())
            for (uint32 spell : itr->second)
                if (auto const c = casterIndex.find(spell); c != casterIndex.end())
                    casters.insert(casters.end(), c->second.begin(), c->second.end());
        SortUnique(casters);
        return casters;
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
            bool const giverHasNoSpawn = GetCreatureSpawnPoints(npcId).empty();

            if ((!npcIsGuess && !giverHasNoSpawn) || (!goEntry && !itemEntry))
            {
                BOT_QUEST_DIAG(bot, state, "giver " + std::to_string(npcId) + " not in range",
                    DescribeTravelTarget(bot, step));
                if (SendToAcceptStarterSpawn(bot, state, step))
                    return;
                MoveToResolved(bot, state, step, npcId);
                return;
            }

            BOT_QUEST_DIAG(bot, state, "giver " + std::to_string(npcId) + " not in range and has no spawn"
                " anywhere for this quest; using its "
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

void BotQuestMgr::NoteRewardRefused(Player* bot, State& state, BotGuideStep const& step, std::string const& rejected)
{
    RecordProblem(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED, rejected);

    uint32 const now = getMSTime();
    if (state.RewardRefusedStep != state.Step || state.RewardRefusedRoute != state.Route
        || getMSTimeDiff(state.RewardRefusedLastMs, now) > REWARD_REFUSED_GAP_MS)
    {
        state.RewardRefusedStep = state.Step;
        state.RewardRefusedRoute = state.Route;
        state.RewardRefusedFirstMs = now;
    }
    state.RewardRefusedLastMs = now;

    if (getMSTimeDiff(state.RewardRefusedFirstMs, now) < REWARD_REFUSED_FAIL_MS)
        return;

    state.RewardRefusedStep = UINT32_MAX;
    state.RewardRefusedRoute = nullptr;
    FailStep(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED, rejected);
}

bool BotQuestMgr::GoalTurnIn(Player* bot, uint32 questId)
{
    return SendQuestReward(bot, bot->GetGUID(), questId);
}

bool BotQuestMgr::ShowGossipToClient(Player* bot, State& state, Creature* npc)
{
    constexpr uint32 MENU_READ_MS = 1500;
    constexpr uint32 MENU_KNOWN_MS = 60 * IN_MILLISECONDS;

    if (!sBotMgr->IsSelfBot(bot->GetGUID()))
        return false;

    uint32 const now = getMSTime();
    if (state.GossipShownNpc == npc->GetGUID() && getMSTimeDiff(state.GossipShownMs, now) < MENU_KNOWN_MS)
        return getMSTimeDiff(state.GossipShownMs, now) < MENU_READ_MS;

    state.GossipShownNpc = npc->GetGUID();
    state.GossipShownMs = now;
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    return true;
}

bool BotQuestMgr::ShowRewardToClient(Player* bot, State& state, Creature* ender, uint32 questId) const
{
    constexpr uint32 REWARD_WINDOW_MS = 5 * IN_MILLISECONDS;
    constexpr uint32 LOADING_SCREEN_MAX_MS = 20 * IN_MILLISECONDS;

    if (!sBotMgr->IsSelfBot(bot->GetGUID()) || bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
        return false;

    uint32 const now = getMSTime();
    if (state.RewardShownQuest != questId)
    {
        state.RewardShownQuest = questId;
        state.RewardShownMs = 0;
        state.RewardWaitSinceMs = now;
    }
    if (state.RewardShownMs)
        return getMSTimeDiff(state.RewardShownMs, now) < REWARD_WINDOW_MS;
    if (bot->GetSession()->IsLoadingScreenShown() && getMSTimeDiff(state.RewardWaitSinceMs, now) < LOADING_SCREEN_MAX_MS)
        return true;

    bot->StopMoving();
    bot->SetFacingToObject(ender);
    bot->PlayerTalkClass->SendQuestGiverOfferReward(sObjectMgr->GetQuestTemplate(questId), ender->GetGUID(), true);
    state.RewardShownMs = std::max(now, 1u);
    return true;
}

void BotQuestMgr::DoTurnInTypeAccept(Player* bot, State& state, BotGuideStep const& step)
{
    // Same ender order as DoTurnIn: the guide's npc when it really is an ender, the DB's ender,
    // then the last interaction (which must be an ender too), then the gameobject ender.
    uint32 npcId = 0;
    if (IsQuestEnderCreature(step.QuestId, step.NpcId))
        npcId = step.NpcId;
    if (!npcId)
        npcId = sBotGuideMgr->GetQuestEnder(step.QuestId);
    if (!npcId && IsQuestEnderCreature(step.QuestId, state.LastInteractNpcId))
        npcId = state.LastInteractNpcId;

    uint32 const goEntry = sBotGuideMgr->GetQuestEnderGameObject(step.QuestId);

    if (npcId)
    {
        Creature* npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            BOT_QUEST_DIAG(bot, state, "turn-in-type quest: ender " + std::to_string(npcId) + " not in range",
                DescribeTravelTarget(bot, step));
            MoveToResolved(bot, state, step, npcId);
            return;
        }

        if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
        {
            MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
            return;
        }

        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, npc->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "npc").UInt("entry", npc->GetEntry()).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return;
        }

        if (!goEntry)
        {
            std::string const rejected = DescribeRewardRejection(bot, npc->GetGUID(), step.QuestId, sentChoiceItemId);
            BOT_QUEST_DIAG(bot, state, "reward refused", rejected);
            NoteRewardRefused(bot, state, step, rejected + "; " + DescribeTravelTarget(bot, step));
            return;
        }
    }

    if (goEntry)
    {
        if (!UseGameObjectQuestSource(bot, state, step, goEntry, true))
            FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "gameobject quest ender refused: "
                + DescribeGameObjectQuestSource("gameobject_questender", goEntry));
        return;
    }

    BOT_QUEST_DIAG(bot, state, "turn-in-type quest with no quest ender id (guide named none, world DB has no ender)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_ENDER,
        DescribeMissingEnder(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "no quest ender id: " + DescribeMissingEnder(step.QuestId));
}

void BotQuestMgr::DoTurnIn(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        BOT_QUEST_DIAG(bot, state, "turn-in step without a quest id");
        Advance(bot, state);
        return;
    }

    QuestStatus const status = bot->GetQuestStatus(step.QuestId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        BOT_QUEST_DIAG(bot, state, std::string("quest is not in the log, nothing to turn in (")
            + QuestStatusName(status) + ")");
        Advance(bot, state);
        return;
    }

    // Objectives still pending that nothing in the world data credits, and nothing else open (a trait learned in the
    // client's UI, sequenced after the quest's last talk): the mechanic skip credits them here.
    if (status == QUEST_STATUS_INCOMPLETE && MechanicSkipObjectives(bot, state, step)
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE)
        return;     // turned in from the next tick, with the quest complete

    if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        // Objectives still pending: either the preceding objective step is about
        // to finish them, or the step times out and is rewound.
        BOT_QUEST_DIAG(bot, state, "objectives still pending",
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, step.QuestId)));
        return;
    }

    // The quest-log "Complete Quest" button submits auto-complete quests with
    // the player as source. These quests have no creature_questender relation:
    // 26810-26813 are a chain of such buttons, and walking to the last NPC
    // spoken to cannot turn them in.
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        quest && quest->HasFlag(QUEST_FLAGS_AUTO_COMPLETE))
    {
        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, bot->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "self").UInt("entry", 0).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
        }
        else
        {
            std::string const rejected = DescribeRewardRejection(bot, bot->GetGUID(), step.QuestId, sentChoiceItemId);
            BOT_QUEST_DIAG(bot, state, "automatic reward refused", rejected);
            NoteRewardRefused(bot, state, step, rejected);
        }
        return;
    }

    // The reward may only be handed to the quest's *own* ender: the core refuses a
    // source whose `creature_questender` relation is missing
    // (`HandleQuestgiverChooseRewardOpcode` -> `Object::hasInvolvedQuest`), so such
    // a source can never succeed. A *stale* `LastInteractNpcId` (whatever the bot
    // last spoke to) must not win over the quest's real ender: the reward is
    // refused and the quest stays COMPLETE (the ledger's `reward_rejected` rows). The guide's npc therefore counts
    // only when it really is an ender, the DB's ender comes next, and the last
    // interaction is the final fallback (it too must be an ender).
    uint32 npcId = 0;
    // Of the quest's ender creatures in the bot's search range, the one nearest the bot in 3D: an ender already within
    // interaction reach is handed the quest where the bot stands, and of two spawns of the same ender on different
    // floors the bot walks to the one on its own floor, not to the one under or over it.
    Creature* nearestEnder = nullptr;
    for (auto const& [enderQuest, enderEntry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
        if (Creature* found = bot->FindNearestCreature(enderEntry, BOT_NPC_SEARCH_RANGE))
            if (!nearestEnder || bot->GetDistance(found) < bot->GetDistance(nearestEnder))
                nearestEnder = found;
    if (nearestEnder && bot->GetDistance(nearestEnder) <= BOT_INTERACT_RANGE)
        npcId = nearestEnder->GetEntry();
    if (!npcId && IsQuestEnderCreature(step.QuestId, step.NpcId))
        npcId = step.NpcId;
    // An ender with a spawn in the bot's search range comes before the DB's first ender, which may have none.
    if (!npcId && nearestEnder)
        npcId = nearestEnder->GetEntry();
    if (!npcId)
        npcId = sBotGuideMgr->GetQuestEnder(step.QuestId);
    if (!npcId && IsQuestEnderCreature(step.QuestId, state.LastInteractNpcId))
        npcId = state.LastInteractNpcId;

    uint32 const goEntry = sBotGuideMgr->GetQuestEnderGameObject(step.QuestId);

    // A creature ender out of range is not walked to when the hand-in is at a gameobject ender's spawn: the gameobject
    // arm below takes the step.
    if (npcId && !bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE))
    {
        float ex = 0.0f, ey = 0.0f, ez = 0.0f;
        uint32 ender = 0;
        bool gameObjectEnder = false;
        if (TurnInEnderSpawnAwayFromPoint(bot, step, ex, ey, ez, ender, gameObjectEnder) && gameObjectEnder)
            npcId = 0;
    }

    if (npcId)
    {
        Creature* npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            BOT_QUEST_DIAG(bot, state, "ender " + std::to_string(npcId) + " not in range",
                DescribeTravelTarget(bot, step));
            // No ender spawns at the row's point: the nearest spawn of one is where the quest is handed in.
            float ex = 0.0f, ey = 0.0f, ez = 0.0f;
            uint32 ender = 0;
            bool gameObjectEnder = false;
            if (TurnInEnderSpawnAwayFromPoint(bot, step, ex, ey, ez, ender, gameObjectEnder))
            {
                WalkToTurnInEnderSpawn(bot, state, step, ender, ex, ey, ez);
                return;
            }
            MoveToResolved(bot, state, step, npcId);
            return;
        }

        if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
        {
            MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
            return;
        }

        if (ShowRewardToClient(bot, state, npc, step.QuestId))
            return;

        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, npc->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "npc").UInt("entry", npc->GetEntry()).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return;
        }

        // The core refused the transfer (or the creature has no relation for this
        // quest, which is the same refusal from a different gate): try the
        // gameobject ender before treating the step as stuck.
        if (!goEntry)
        {
            // Nothing else to try, and the core's `return` left no trace anywhere -
            // so the gate that refused it is the ledger's, or the quest sits
            // COMPLETE forever with only a diagnostic line to show for it (quest 35
            // "Further Concerns" on five characters).
            std::string const rejected = DescribeRewardRejection(bot, npc->GetGUID(), step.QuestId, sentChoiceItemId);
            BOT_QUEST_DIAG(bot, state, "reward refused", rejected);
            NoteRewardRefused(bot, state, step, rejected + "; " + DescribeTravelTarget(bot, step));
            return;
        }
    }

    if (goEntry)
    {
        // UseGameObjectQuestSource records the `reward_rejected` row itself when the
        // core refuses the reward there (the gameobject *is* an ender, so a
        // `no_ender` row would be false). The step is kept on such a refusal: it
        // retries and then skips it through its own budget, and `Advance` here
        // would leave the quest COMPLETE forever.
        std::vector<uint32> goEntries;
        for (auto const& [quest, ender] : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(step.QuestId))
            goEntries.push_back(ender);

        uint32 usedEntry = goEntry;
        if (!UseGameObjectQuestSource(bot, state, step, goEntries, true, &usedEntry))
            FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "gameobject quest ender refused: "
                + DescribeGameObjectQuestSource("gameobject_questender", usedEntry));

        return;
    }

    BOT_QUEST_DIAG(bot, state, "no quest ender id (guide named none, world DB has no ender)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_ENDER,
        DescribeMissingEnder(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "no quest ender id: " + DescribeMissingEnder(step.QuestId));
}

bool BotQuestMgr::SimTurnIn(Player* bot, uint32 questId, std::string& outcome)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
    {
        outcome = "no quest " + std::to_string(questId);
        return false;
    }

    if (bot->GetQuestStatus(questId) == QUEST_STATUS_REWARDED)
    {
        outcome = "quest already rewarded";
        return false;
    }

    if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
    {
        if (!bot->CanAddQuest(quest, false))
        {
            outcome = "bot cannot take the quest (CanAddQuest refused)";
            return false;
        }
        bot->AddQuestAndCheckCompletion(quest, nullptr);
    }
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
        bot->CompleteQuest(questId);

    Creature* npc = nullptr;
    for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        if (Creature* c = bot->FindNearestCreature(e.second, 60.0f))
            if (!npc || bot->GetDistance(c) < bot->GetDistance(npc))
                npc = c;
    GameObject* go = nullptr;
    for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
        if (GameObject* g = bot->FindNearestGameObject(e.second, 60.0f))
            if (!go || bot->GetDistance(g) < bot->GetDistance(go))
                go = g;

    if (!npc && !go)
    {
        outcome = "no quest ender within 60 yd (bot at " + std::to_string(bot->GetPositionX()) + "," + std::to_string(bot->GetPositionY()) + " map " + std::to_string(bot->GetMapId()) + "); enders:";
        for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        {
            outcome += " creature " + std::to_string(e.second);
            if (Creature* far = bot->FindNearestCreature(e.second, 500.0f))
                outcome += " (nearest " + std::to_string(bot->GetDistance(far)) + " yd)";
        }
        for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
            outcome += " gameobject " + std::to_string(e.second);
        return false;
    }

    // Staging: a walking bot leaves the ender's 5 yd before this command arrives, so a ender within 60 yd
    // pulls the bot to it (plain Relocate, the core's interaction check reads the stored position).
    WorldObject* enderObj = npc ? static_cast<WorldObject*>(npc) : static_cast<WorldObject*>(go);
    if (bot->GetDistance(enderObj) > 4.0f)
    {
        Position const near = enderObj->GetNearPosition(2.0f, enderObj->GetAbsoluteAngle(bot));
        bot->Relocate(near.GetPositionX(), near.GetPositionY(), enderObj->GetPositionZ());
    }
    if (bot->IsInFlight())
    {
        // A bot parked mid-taxi (a teleport does not end the flight) cannot interact: land it (staging only).
        bot->FinishTaxiFlight();
    }
    ObjectGuid const source = npc ? npc->GetGUID() : go->GetGUID();
    uint32 sent = 0;
    if (SendQuestReward(bot, source, questId, &sent))
    {
        outcome = "rewarded (choice item " + std::to_string(sent) + ")";
        return true;
    }

    outcome = "reward refused: " + DescribeRewardRejection(bot, source, questId, sent);
    return false;
}

uint32 BotQuestMgr::ResolveStepQuest(State& state, BotGuideStep const& step) const
{
    if (step.QuestId)
        return step.QuestId;

    if (!state.Route)
        return state.CurrentQuest;

    // Zygor puts the quest id on the `collect`/`objective` line, not on the
    // `kill` that feeds it. Prefer a quest-bearing step in the same `Order`
    // group (forward first, then back) over the last objective seen, so a kill
    // is gated by its own quest (e.g. Blackrock Invasion, not the fire quest
    // that ran just before it).
    uint32 const forwardLimit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
    for (uint32 i = state.Step + 1; i < forwardLimit; ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    // A row whose done rule names one quest (`|complete readyq(N) or completedq(N)`) belongs to that quest.
    uint32 condQuest = 0;
    for (BotGuideStepCondition const& cond : step.Conditions)
    {
        if (cond.StepRole != BotGuideStepCondition::Role::Complete || cond.Negate || !cond.HasArg1 || cond.Arg1 <= 0)
            continue;
        if (cond.KindId != BotGuideCondKind::QuestReady && cond.KindId != BotGuideCondKind::QuestCompleted
            && cond.KindId != BotGuideCondKind::ObjectiveRemaining)
            continue;
        if (condQuest && condQuest != uint32(cond.Arg1))
        {
            condQuest = 0;
            break;
        }
        condQuest = uint32(cond.Arg1);
    }
    if (condQuest)
        return condQuest;

    return state.CurrentQuest;
}

uint16 BotQuestMgr::GetStepTargetLevel(Player* bot, State& state, BotGuideStep const& step, uint32& entry) const
{
    entry = 0;

    std::vector<uint32> candidates;
    if (step.NpcId)
        candidates.push_back(step.NpcId);
    else
    {
        // A step that names no creature of its own (`collect` with only an item
        // id, Zygor's counted-kill form) hunts the quest's own kill objectives,
        // exactly as `DoKill` does - and, for an ITEM objective, its drop sources,
        // exactly as `DoCollect` does. Without the latter the candidate set was
        // *empty* for every item objective (a `collect` step carries no creature),
        // so the guard saw no target and the hunt walked the bot into a mob the
        // core resolves far above it: live, quest 26599's `collect Smotts' Chest`
        // engaged Gorlash (entry 1492) at "level 30 (for this bot 17), bot level
        // 17" and burned the whole 240 s budget into `objective_no_credit`.
        // A gameobject drop source is looted rather than fought, so it stays out.
        uint32 const questId = ResolveStepQuest(state, step);
        if (!questId)
            return 0;

        candidates = GetQuestKillTargets(bot, questId);

        uint32 dropItemId = 0;
        if (FindIncompleteItemObjective(bot, questId, dropItemId))
        {
            std::vector<uint32> sources = GetItemSourceCreatures(dropItemId);
            // Most-spawned first, like GetQuestKillTargets, so the bounded prefix below
            // keeps the dropper the hunt would actually pick.
            std::stable_sort(sources.begin(), sources.end(), [](uint32 left, uint32 right)
            {
                return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
            });

            for (uint32 source : sources)
                if (std::find(candidates.begin(), candidates.end(), source) == candidates.end())
                    candidates.push_back(source);
        }
    }

    // A creature friendly to the bot is never fought - a "talk to" objective counts as a
    // monster objective (84424's Emberthal 229075, level 80), so it must not trip the level guard.
    if (FactionTemplateEntry const* botFaction = bot->GetFactionTemplateEntry())
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [botFaction](uint32 candidate)
        {
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(candidate);
            FactionTemplateEntry const* faction = info ? sFactionTemplateStore.LookupEntry(info->faction) : nullptr;
            return faction && botFaction->IsFriendlyTo(faction);
        }), candidates.end());

    if (candidates.empty())
        return 0;

    // The entries a hunt would consider are ordered most-spawned first; a bounded
    // prefix keeps the search cheap on the step's own action tick.
    constexpr std::size_t MAX_TARGET_ENTRIES = 8;
    if (candidates.size() > MAX_TARGET_ENTRIES)
        candidates.resize(MAX_TARGET_ENTRIES);

    // The step is in reach when any attackable creature that credits it is: the hunt
    // skips the ones above the bot (DropKillTargetsAboveBot), so the lowest level decides.
    uint16 lowest = 0;
    for (uint32 candidate : candidates)
    {
        uint16 const level = KillTargetLevelFor(bot, candidate);
        if (level && (!lowest || level < lowest))
        {
            lowest = level;
            entry = candidate;
        }
    }

    return lowest;
}

uint16 BotQuestMgr::KillTargetLevelFor(Player* bot, uint32 entry)
{
    // A spawn the bot can see answers exactly what the core will use for it -
    // `GetLevelForTarget` is the number damage, aggro and XP read. With no
    // spawn in sight the same number is computed from the data.
    if (Creature* spawn = bot->FindNearestCreature(entry, BOT_CREATURE_SEARCH_RANGE, true))
    {
        // A MONSTER objective on a friendly NPC (58902's "Speak with Highlord
        // Darion Mograine") is credited by talking to it, never by a fight, so
        // its level does not count.
        if (!bot->IsValidAttackTarget(spawn))
            return 0;
        return uint16(spawn->GetLevelForTarget(bot));
    }
    return sBotGuideMgr->ResolveTargetLevelFor(bot, entry);
}

void BotQuestMgr::DropKillTargetsAboveBot(Player* bot, std::vector<uint32>& entries)
{
    int32 const delta = sBotConfig->Questing.MaxTargetLevelDelta;
    if (delta < 0 || entries.size() < 2)
        return;

    int32 const limit = int32(bot->GetLevel()) + delta;
    std::vector<uint32> within;
    for (uint32 entry : entries)
        if (int32(KillTargetLevelFor(bot, entry)) <= limit)
            within.push_back(entry);

    // With none within the delta the step's level guard grinds; the list stays whole.
    if (!within.empty() && within.size() < entries.size())
        entries = std::move(within);
}

bool BotQuestMgr::AvoidOutmatchedCreature(Player* bot, State& state, uint32 questId)
{
    uint32 const entry = state.OutmatchedEntry;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
    if (!quest || !info || (state.OutmatchedQuest == questId && state.OutmatchedAvoid.contains(entry)))
        return false;

    std::vector<uint32> others;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, questId, objective))
            continue;
        uint32 const credit = uint32(objective.ObjectID);
        if (credit != entry && std::ranges::find(info->KillCredit, credit) == std::end(info->KillCredit))
            continue;
        others.push_back(credit);
        others.insert(others.end(), GetKillCreditCreatures(credit).begin(), GetKillCreditCreatures(credit).end());
        AddProgressBarKillTargets(bot, questId, &objective, others);
    }

    bool const sameQuest = state.OutmatchedQuest == questId;
    auto const dropLost = [&]
    {
        std::erase_if(others, [&](uint32 other)
        {
            return other == entry || (sameQuest && state.OutmatchedAvoid.contains(other)) || !CreatureEntryIsSpawned(other);
        });
    };
    dropLost();
    // Nothing else credits that objective, but other parts of the quest's progress bar are open: their creatures fill it.
    if (others.empty())
    {
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && !IsGuideQuestObjectiveDone(bot, questId, objective))
            {
                others.push_back(uint32(objective.ObjectID));
                others.insert(others.end(), GetKillCreditCreatures(uint32(objective.ObjectID)).begin(),
                    GetKillCreditCreatures(uint32(objective.ObjectID)).end());
            }
        dropLost();
        if (others.empty())
            return false;
    }

    if (!sameQuest)
        state.OutmatchedAvoid.clear();
    state.OutmatchedQuest = questId;
    state.OutmatchedAvoid.insert(entry);
    state.OutmatchedOthers = std::move(others);
    return true;
}

void BotQuestMgr::DropOutmatchedTargets(State const& state, uint32 questId, std::vector<uint32>& entries)
{
    if (!questId || state.OutmatchedQuest != questId
        || !std::erase_if(entries, [&state](uint32 entry) { return state.OutmatchedAvoid.contains(entry); }))
        return;
    for (uint32 other : state.OutmatchedOthers)
        if (std::ranges::find(entries, other) == entries.end())
            entries.push_back(other);
}

bool BotQuestMgr::RefuseTargetAboveBot(Player* bot, State& state, BotGuideStep const& step)
{
    // Tunable at runtime like every other step budget (`.reload config`); a
    // negative value turns the guard off, and the existing death counter
    // (`step_kills_bot`) stays the last resort exactly as it was.
    int32 const delta = sBotConfig->Questing.MaxTargetLevelDelta;
    if (delta < 0)
        return false;

    uint32 entry = 0;
    uint16 const targetLevel = GetStepTargetLevel(bot, state, step, entry);
    if (!targetLevel)
        return false;       // no resolvable target: the step is executed as before

    uint16 const botLevel = bot->GetLevel();
    if (int32(targetLevel) <= int32(botLevel) + delta)
    {
        // A grind this step ran got the bot there - close its ledger row, resume.
        Grind(bot, state, step, ResolveStepQuest(state, step), true,
            "target level " + std::to_string(targetLevel) + " within " + std::to_string(delta));
        return false;       // the core scales it to this bot: fight it as today
    }

    uint32 const questId = ResolveStepQuest(state, step);
    CreatureTemplate const* const targetInfo = entry ? sObjectMgr->GetCreatureTemplate(entry) : nullptr;
    std::string const targetName = (targetInfo && !targetInfo->Name.empty()) ? targetInfo->Name : "?";
    std::string const detail = "target '" + targetName
        + "' (entry " + std::to_string(entry) + ") is level " + std::to_string(targetLevel)
        + " for this bot at level " + std::to_string(botLevel)
        + " (Bot.Questing.MaxTargetLevelDelta = " + std::to_string(delta) + ")";

    // Grind band mobs near the step until the target is within the delta; the same
    // step then resumes. The ledger keeps the refusal's own row too.
    if (state.GrindStep != state.Step && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        RecordProblem(bot, state, questId, PROBLEM_STEP_TARGET_TOO_HIGH, detail);
    Grind(bot, state, step, questId, false, "target level " + std::to_string(targetLevel) + " within "
        + std::to_string(delta) + " (" + detail + ")");
    return true;
}

void BotQuestMgr::LootKilledTarget(Player* bot, State& state)
{
    if (state.AttackTarget.IsEmpty())
        return;

    Creature* killed = ObjectAccessor::GetCreature(*bot, state.AttackTarget);
    if (killed && killed->IsAlive())
        return;

    // This is what completes item-collection objectives; the loot manager also
    // vendors junk when the bags are full (Bot.AutoSell.*).
    if (killed && sBotLootMgr->LootCreature(bot, killed))
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "creature")
            .UInt("entry", killed->GetEntry()).UInt("guid", killed->GetGUID().GetCounter()).Str("name", killed->GetName())
            .UInt("quest", 0).UInt("item", 0).Emit();

    // a dropper this step's item hunt killed and looted came
    // from a spawn that is now empty - remember it, so the hunt's own spawn walk
    // (`DoHint`) advances to the entry's next spawn instead of walking the bot
    // back here and waiting out this one's respawn. A kill the *visibility search*
    // found (not the walk) is marked here; the walk marks its own destination once
    // the bot is standing on it with no dropper in sight. The step and the item
    // are the hunt's own (`HuntSpawn*`), so a `kill` step can never match them.
    if (killed)
        NoteLootedCorpse(bot, state, killed);

    state.AttackTarget.Clear();
}

void BotQuestMgr::NoteLootedCorpse(Player* bot, State& state, Creature* killed)
{
    if (killed && state.HuntSpawnItemId && state.HuntSpawnStep == state.Step
        && IsItemSourceCreature(state.HuntSpawnItemId, killed->GetEntry()))
        RememberEmptiedHuntSpawn(bot, state, killed->GetEntry(),
            killed->GetPositionX(), killed->GetPositionY(), killed->GetPositionZ());
}

bool BotQuestMgr::ItemHuntSkipsChest(Player* bot, State& state, GameObject* go, std::vector<uint32> const& allowEntries)
{
    if (!go)
        return false;

    char const* why = nullptr;
    if (state.EmptiedChestStep == state.Step && std::ranges::find(state.EmptiedChests, go->GetGUID()) != state.EmptiedChests.end())
        why = "emptied";
    // A personal-loot chest the bot emptied is hidden from it until its respawn, as it is from a client.
    else if (go->IsInvisibleDueToDespawn(bot))
        why = "despawned_for_bot";
    else if (GameObjectScriptCreditsQuest(go->GetEntry()) && std::ranges::find(allowEntries, go->GetEntry()) == allowEntries.end())
        why = "quest_script";
    if (!why)
        return false;

    if (state.EmptiedChestStep != state.Step)
    {
        state.EmptiedChestStep = state.Step;
        state.EmptiedChests.clear();
        state.SkipReportedChests.clear();
    }
    if (std::ranges::find(state.SkipReportedChests, go->GetGUID()) == state.SkipReportedChests.end())
    {
        state.SkipReportedChests.push_back(go->GetGUID());
        BotEvent("Items", "loot", "skip").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", why)
            .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Emit();
    }
    return true;
}

bool BotQuestMgr::TakeClickCastLoot(Player* bot, State& state, BotGuideStep const& step)
{
    if (state.ClickCastStep != state.Step || bot->IsNonMeleeSpellCast(false) || !step.QuestId
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    GameObject* chest = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
    if (!chest || chest->GetGoType() != GAMEOBJECT_TYPE_CHEST || !GetLockKeySpell(chest))
        return false;

    // A chest the key spell opened shows its loot to the caster, as a client's loot window does: the view is taken
    // the way the client's autoloot takes it, at once (in a fight too), then released.
    if (bot->GetLootGUID() == chest->GetGUID())
    {
        // Carried out of reach before the view was taken (a fight moved the bot): the click walks back and opens it again.
        if (!bot->GetGameObjectIfCanInteractWith(chest->GetGUID()))
        {
            state.ClickCastStep = UINT32_MAX;
            return false;
        }
        uint32 questItem = 0;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), chest->GetEntry()))
                    questItem = uint32(objective.ObjectID);
        std::string outcome;
        bool const took = sBotLootMgr->OpenGameObject(bot, chest, outcome);
        BotEvent("Items", "loot", took ? "looted" : "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Str("from", "gameobject").UInt("entry", chest->GetEntry()).UInt("guid", chest->GetGUID().GetCounter())
            .Str("name", chest->GetName()).UInt("quest", step.QuestId).UInt("item", questItem).Str("via", "lock_key")
            .Int("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Str("outcome", outcome).Emit();
        if (!took)
        {
            if (state.EmptiedChestStep != state.Step)
            {
                state.EmptiedChestStep = state.Step;
                state.EmptiedChests.clear();
                state.SkipReportedChests.clear();
            }
            if (std::ranges::find(state.EmptiedChests, chest->GetGUID()) == state.EmptiedChests.end())
                state.EmptiedChests.push_back(chest->GetGUID());
        }
        state.ClickCastStep = UINT32_MAX;
        state.GameObjectTarget.Clear();
        return true;
    }

    // The cast ended and the chest is still closed: a hit, a pull or a move interrupted it. The chest is clicked again
    // at once rather than after the credit wait.
    if (chest->getLootState() == GO_READY)
    {
        InteractEv("click", bot, state, chest->GetEntry(), chest->GetGUID(), step.QuestId, "cast_interrupted")
            .UInt("spell", GetLockKeySpell(chest)->Id).Bool("in_combat", bot->IsInCombat()).Emit();
        state.ClickCastStep = UINT32_MAX;
        return true;
    }
    return false;
}

bool BotQuestMgr::LootQuestGameObject(Player* bot, State& state, GameObject* go, uint32 questId, uint32 itemId)
{
    if (!bot || !go)
        return false;

    float const distance = bot->GetDistance(go);
    if (distance > BOT_GAMEOBJECT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to loot item " + std::to_string(itemId)
            + " of quest " + std::to_string(questId), std::to_string(uint32(distance)) + " yd away");
        // The objects hunted before their item's creatures stand far apart.
        if (ObjectsOutyieldCreatures(itemId))
            RideToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        else
            WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The core asks for a position inside the display box grown by the interaction distance, which a bot in range
    // by distance can still be outside: close in on this chest while the walk moves the bot or brings it nearer. A box
    // the walk cannot deliver it into is clicked from where the bot stands, and the refusal drops the chest.
    float const exact = bot->GetExactDist(go);
    if (!go->IsAtInteractDistance(bot) && exact > CONTACT_DISTANCE
        && (state.ChestCloseInTarget != go->GetGUID() || bot->isMoving() || exact < state.ChestCloseInDistance - 0.1f))
    {
        state.ChestCloseInTarget = go->GetGUID();
        state.ChestCloseInDistance = exact;
        MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), CONTACT_DISTANCE);
        return true;
    }
    state.ChestCloseInTarget.Clear();

    if (bot->IsMounted())
        BotTravelMgr::Dismount(bot);

    // In range: click it. The loot manager drives the core's own path
    // (GameObject::Use -> the loot view -> StoreLootItem), so the item objective
    // is credited exactly as it would be for a client that opened the chest.
    uint32 const countBefore = bot->GetItemCount(itemId, true);
    std::string why;
    bool const looted = sBotLootMgr->LootGameObject(bot, go, &why);
    // A goober whose use spell stores the item directly opens no loot view: the
    // bags gaining the item is its success.
    bool const stored = !looted && bot->GetItemCount(itemId, true) > countBefore;
    if (looted || stored)
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "gameobject")
            .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("name", go->GetName())
            .UInt("quest", questId).UInt("item", itemId).Str("via", looted ? "loot_view" : "use_spell").Emit();
        if (stored)
        {
            // The used goober is not picked again for this step: the next item comes from another spawn.
            if (state.EmptiedChestStep != state.Step)
            {
                state.EmptiedChestStep = state.Step;
                state.EmptiedChests.clear();
                state.SkipReportedChests.clear();
            }
            if (std::ranges::find(state.EmptiedChests, go->GetGUID()) == state.EmptiedChests.end())
                state.EmptiedChests.push_back(go->GetGUID());
            state.GameObjectTarget.Clear();
        }
        return true;
    }

    // Nothing lootable here: the gameobject was already emptied, has no loot for
    // this bot, or its loot table does not hand the item out. Drop it so the next
    // tick searches for another spawn, and let the caller carry on with the step
    // (the objective stays as it was).
    BotEvent("Items", "loot", "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("entry", go->GetEntry())
        .UInt("guid", go->GetGUID().GetCounter()).UInt("item", itemId).Str("why", why).Emit();
    // Remembered for the step: the item hunt does not pick this chest again.
    if (state.EmptiedChestStep != state.Step)
    {
        state.EmptiedChestStep = state.Step;
        state.EmptiedChests.clear();
        state.SkipReportedChests.clear();
    }
    if (std::ranges::find(state.EmptiedChests, go->GetGUID()) == state.EmptiedChests.end())
        state.EmptiedChests.push_back(go->GetGUID());
    state.GameObjectTarget.Clear();
    return false;
}

void BotQuestMgr::WalkToTurnInEnderSpawn(Player* bot, State& state, BotGuideStep const& step, uint32 ender,
    float x, float y, float z)
{
    if (state.TurnInEnderSpawnStep != state.Step || state.TurnInEnderSpawnRoute != state.Route)
    {
        state.TurnInEnderSpawnStep = state.Step;
        state.TurnInEnderSpawnRoute = state.Route;
        GuideEv("step", "turnin_ender_spawn", bot, state).UInt("quest", step.QuestId).UInt("ender", ender)
            .Real("x", x).Real("y", y).Real("z", z).Real("step_x", step.WorldX).Real("step_y", step.WorldY).Emit();
    }
    DryStandPoint(bot, state, x, y, z);
    WalkToTarget(bot, state, x, y, z);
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

bool BotQuestMgr::CreditGameObjectObjective(Player* bot, State& state, uint32 questId, uint32 goEntryHint, int32 gossipOptionId, std::string_view gossipOptionText)
{
    if (!bot || !questId)
        return false;

    // The object to use: the one a `click` step names (the guide's own choice), or
    // the incomplete GAMEOBJECT objective's own `ObjectID`. A hint whose quest has
    // no GAMEOBJECT objective left is not this path's business - its objective is
    // the spawn-less MONSTER kind the object's *use* delivers - so it returns before
    // using anything (`CreditGameObjectDeliveredObjective` takes it from there).
    uint32 goEntry = goEntryHint;
    uint32 objectiveEntry = 0;
    bool const hasObjective = FindIncompleteGameObjectObjective(bot, questId, objectiveEntry);
    if (!goEntry)
    {
        if (!hasObjective)
            return false;
        goEntry = objectiveEntry;
    }
    else if (!hasObjective)
        return false;

    // The core already refused to credit this objective for this step: repeating
    // the interaction would not change that (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && go->GetEntry() != goEntry)
            go = nullptr;
    }

    // An Allow Multi-Interact goober is used once per player (GameObject::Use leaves it active for that user
    // alone): the next use is the nearest spawn this bot has not used for the quest. With none in reach the step
    // holds rather than re-using a spent one.
    ResetUsedGoobers(state, questId);
    if (go && IsSpentGoober(bot, state, go))
        go = nullptr;

    if (!go)
    {
        bool anySpent = false;
        auto const pickNearest = [&](uint32 entry)
        {
            std::list<GameObject*> candidates;
            bot->GetGameObjectListWithEntryInGrid(candidates, entry, BOT_GAMEOBJECT_SEARCH_RANGE);
            for (GameObject* candidate : candidates)
            {
                if (!candidate->isSpawned() || !bot->InSamePhase(candidate))
                    continue;
                if (IsSpentGoober(bot, state, candidate))
                {
                    anySpent = true;
                    continue;
                }
                if (!go || bot->GetDistance(candidate) < bot->GetDistance(go))
                    go = candidate;
            }
        };
        pickNearest(goEntry);
        // A progress bar fills from any of its parts: with every object of one part spent for this bot, the next open
        // GAMEOBJECT part's object is used.
        if (!go && anySpent && !goEntryHint)
            for (QuestObjective const& part : quest->GetObjectives())
            {
                if (part.Type != QUEST_OBJECTIVE_GAMEOBJECT || !(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR)
                    || part.ObjectID <= 0 || uint32(part.ObjectID) == goEntry || bot->GetQuestObjectiveData(part) >= part.Amount)
                    continue;
                pickNearest(uint32(part.ObjectID));
                if (go)
                {
                    goEntry = go->GetEntry();
                    break;
                }
            }
        if (!go && anySpent)
        {
            BOT_QUEST_DIAG(bot, state, "every gameobject " + std::to_string(goEntry) + " within "
                + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd is spent for this bot (quest "
                + std::to_string(questId) + "), waiting for a respawn");
            return true;
        }
    }

    if (!go)
    {
        // Every spawn of the objective's gameobject is in a phase the bot does not
        // hold: the ledger names it. Nothing to walk to from here: the guide's own
        // point is where Zygor says the objective is, so the step's hint handling takes over.
        if (std::string const phased = DescribePhasedAway(bot, "gameobject", goEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        BOT_QUEST_DIAG(bot, state, "no gameobject " + std::to_string(goEntry) + " within "
            + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    state.GameObjectTarget = go->GetGUID();

    // In reach by the core's own rule for a click too (the object's display box expanded by its interaction distance):
    // an object floating above the bot (a beacon over a lava pool) is used from under it.
    if (bot->GetDistance(go) > BOT_GAMEOBJECT_RANGE && !go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(goEntry) + ") for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // In range. The faithful path first: a goober credits its own GAMEOBJECT
    // objective inside GameObject::Use (that is what a client's click triggers),
    // and a scripted gameobject gets to credit the objective itself. Only when
    // the objective is still pending afterwards is it credited directly, with the
    // same core helper - the precedent of the AREATRIGGER handler .
    // "Scripted" is `GameObjectIsScripted` (a `SmartGameObjectAI` *or* a
    // `ScriptId`), not `ScriptId` alone: a gameobject credited by a
    // `smart_scripts` row (the Kurzen Cage) has no ScriptId and
    // would otherwise be used without its script ever running.
    bool const faithful = GameObjectIsScripted(go)
        || go->GetGoType() == GAMEOBJECT_TYPE_GOOBER
        || go->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER;

    // The object's spell may have a cast time, which a step or a landing would interrupt: it is used from a standstill on
    // the ground. An object out of reach from the ground under the bot is used in the air.
    if (faithful && BotTravelMgr::InAir(bot))
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ() + 0.5f, true, 200.0f);
        if (ground > INVALID_HEIGHT && std::fabs(go->GetPositionZ() - ground) <= BOT_GAMEOBJECT_RANGE && HoldForLanding(bot, state))
            return true;
    }
    if (faithful && bot->isMoving())
    {
        bot->StopMoving();
        return true;
    }
    // An aura that disables casting (a whirl of blades) makes the object's spell fail, and the object is used up.
    if (faithful && bot->HasAuraType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES))
        return true;

    int32 const before = GetQuestObjectiveTotal(bot, questId);

    if (faithful)
    {
        InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "used").Str("kind", "gameobject").UInt("gameobject", goEntry)
            .Str("name", go->GetName()).Emit();
        go->Use(bot);
        state.GameObjectUseMs = getMSTime();
        BotReportGameObjectUse(bot, go);
        SelectGameObjectGossipOption(bot, go, gossipOptionId, questId, gossipOptionText);
    }

    // Re-read the progress: Use() may have credited the objective (the goober
    // path) or run a script that did.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        // The direct credit is scoped to the object that was clicked: a `click`
        // step whose quest has no incomplete GAMEOBJECT objective naming *this*
        // object has nothing here to credit directly, and the caller's own path
        // (`CreditGameObjectDeliveredObjective`, reached from DoClick) does it.
        bool const creditsThisEntry = !goEntryHint || objectiveEntry == goEntryHint;
        if (creditsThisEntry)
        {
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "credited").Str("kind", "gameobject_objective")
                .UInt("gameobject", goEntry).Bool("use_did_not_credit", faithful).Emit();
            bot->KillCreditGO(goEntry, go->GetGUID());
        }
        else
        {
            BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(goEntry) + " is not the entry of quest "
                + std::to_string(questId) + "'s unfinished GAMEOBJECT objective (" + std::to_string(objectiveEntry)
                + "); nothing credited by this click");
            return false;
        }

        // Still nothing: the core refuses the credit (the objective is sequenced
        // behind an incomplete one, or not completable yet). The bot has done
        // everything this step can do, so stop re-using the gameobject every tick
        // and let the step finish - the turn-in of a quest still blocked by the
        // objective rewinds to it as usual.
        if (GetQuestObjectiveTotal(bot, questId) == before)
        {
            state.ObjectiveCreditStalled = true;
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "gave_up").Str("kind", "gameobject_objective")
                .Str("reason", "objective_not_credited").UInt("gameobject", goEntry).Emit();
            BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(goEntry) + " credited nothing for quest "
                + std::to_string(questId) + " (objective sequenced or not completable)");
            return false;
        }
    }

    if (faithful)
        MarkGooberUsed(state, go);

    return true;
}

void BotQuestMgr::ResetUsedGoobers(State& state, uint32 questId)
{
    if (state.UsedGooberQuest == questId)
        return;
    state.UsedGooberQuest = questId;
    state.UsedGoobers.clear();
    state.UsedGooberSpots.clear();
    state.NextGooberSpawnStep = UINT32_MAX;
}

namespace
{
    constexpr float GOOBER_SPOT_MATCH_YD = 2.0f;

    bool IsMultiInteractGoober(GameObjectTemplate const* info)
    {
        return info && info->type == GAMEOBJECT_TYPE_GOOBER && info->goober.AllowMultiInteract;
    }

    /// Whether \a at is the place of a spawn of \a entry among \a spots.
    bool IsUsedGooberSpot(std::vector<std::pair<uint32, Position>> const& spots, uint32 entry, Position const& at)
    {
        return std::ranges::any_of(spots, [&](std::pair<uint32, Position> const& spot)
            { return spot.first == entry && at.GetExactDist(spot.second) <= GOOBER_SPOT_MATCH_YD; });
    }
}

bool BotQuestMgr::IsSpentGoober(Player const* bot, State const& state, GameObject const* go)
{
    return IsMultiInteractGoober(go->GetGOInfo())
        && (go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY
            || std::ranges::find(state.UsedGoobers, go->GetGUID()) != state.UsedGoobers.end()
            || IsUsedGooberSpot(state.UsedGooberSpots, go->GetEntry(), go->GetPosition()));
}

void BotQuestMgr::MarkGooberUsed(State& state, GameObject const* go)
{
    if (!IsMultiInteractGoober(go->GetGOInfo()))
        return;
    state.UsedGoobers.push_back(go->GetGUID());
    state.UsedGooberSpots.emplace_back(go->GetEntry(), go->GetPosition());
}

bool BotQuestMgr::FindUnusedGooberSpawn(Player const* bot, State const& state, uint32 entry, Position& spawn)
{
    constexpr float GOOBER_SPAWN_WALK_YD = 500.0f;
    float best = GOOBER_SPAWN_WALK_YD;
    bool found = false;
    for (BotWorldIndex::SpawnPos const& each : BotWorldIndex::GameObjectSpawns(entry))
    {
        if (each.Map != bot->GetMapId())
            continue;
        Position const at(each.X, each.Y, each.Z);
        float const dist = bot->GetExactDist(at);
        if (dist > best || IsUsedGooberSpot(state.UsedGooberSpots, entry, at))
            continue;
        best = dist;
        spawn = at;
        found = true;
    }
    return found;
}

bool BotQuestMgr::HuntsUnusedGooberSpawns(Player const* bot, State const& state, BotGuideStep const& step)
{
    Position spawn;
    return step.Action == BotGuideAction::Click && step.GameObjectId && step.QuestId
        && state.UsedGooberQuest == step.QuestId && !state.UsedGoobers.empty()
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && IsMultiInteractGoober(sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
        && FindUnusedGooberSpawn(bot, state, step.GameObjectId, spawn);
}

bool BotQuestMgr::HasUnspentGooberAt(Player* bot, State const& state, uint32 entry, Position const& spawn)
{
    std::list<GameObject*> candidates;
    bot->GetGameObjectListWithEntryInGrid(candidates, entry, BOT_GAMEOBJECT_SEARCH_RANGE);
    return std::ranges::any_of(candidates, [&](GameObject* candidate)
    {
        return candidate->GetExactDist(spawn) <= GOOBER_SPOT_MATCH_YD && candidate->isSpawned() && bot->InSamePhase(candidate)
            && !candidate->IsInvisibleDueToDespawn(bot) && !IsSpentGoober(bot, state, candidate);
    });
}

bool BotQuestMgr::WalkToUnusedGooberSpawn(Player* bot, State& state, uint32 questId, uint32 entry)
{
    // A spawn walked up to with nothing usable there (another phase, not spawned) is visited.
    constexpr float GOOBER_SPAWN_VISIT_YD = 10.0f;

    if (state.UsedGooberSpots.empty())
        return false;

    bool walking = state.NextGooberSpawnStep == state.Step
        && !IsUsedGooberSpot(state.UsedGooberSpots, entry, state.NextGooberSpawn);
    if (walking && bot->GetExactDist(state.NextGooberSpawn) <= GOOBER_SPAWN_VISIT_YD
        && !HasUnspentGooberAt(bot, state, entry, state.NextGooberSpawn))
    {
        state.UsedGooberSpots.emplace_back(entry, state.NextGooberSpawn);
        walking = false;
    }
    if (!walking)
    {
        Position spawn;
        if (!FindUnusedGooberSpawn(bot, state, entry, spawn))
            return false;
        // A group of bound rows changes the step while the walk stays the same one.
        if (state.NextGooberSpawnStep == UINT32_MAX || spawn.GetExactDist(state.NextGooberSpawn) > GOOBER_SPOT_MATCH_YD)
            InteractEv("click", bot, state, entry, ObjectGuid::Empty, questId, "next_unused_spawn")
                .Real("x", spawn.GetPositionX()).Real("y", spawn.GetPositionY()).Real("z", spawn.GetPositionZ())
                .UInt("used", uint32(state.UsedGoobers.size())).Emit();
        state.NextGooberSpawn = spawn;
        state.NextGooberSpawnStep = state.Step;
    }

    WalkToTarget(bot, state, state.NextGooberSpawn.GetPositionX(), state.NextGooberSpawn.GetPositionY(),
        state.NextGooberSpawn.GetPositionZ());
    return true;
}

bool BotQuestMgr::CreditTalkToObjective(Player* bot, State& state, uint32 questId, uint32 stepNpc)
{
    if (!bot || !questId)
        return false;

    uint32 npcEntry = 0;
    if (!FindIncompleteTalkToObjective(bot, questId, npcEntry, stepNpc))
        return false;

    // Already tried and refused for this step (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Creature* npc = bot->FindNearestCreature(npcEntry, BOT_NPC_SEARCH_RANGE, true);
    if (!npc)
    {
        // A creature whose spawns are all in a phase the bot does not hold cannot be
        // reached by the search: the ledger names it.
        if (std::string const phased = DescribePhasedAway(bot, "creature", npcEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        // The guide's own point is where Zygor says to go for the objective, so
        // the step's hint handling (or the route's next step) takes over.
        BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(npcEntry) + " within "
            + std::to_string(uint32(BOT_NPC_SEARCH_RANGE)) + " yd to talk to for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    // A creature that offers this bot a spell click is talked to by that click (Unit::HandleSpellClick credits the
    // objective once the click's spell is cast): the click path (CreditNpcGossipObjective) does it, so the click's ride
    // or summon happens as it does for a client.
    if (npc->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(npc->GetEntry()))
            if (info.IsFitToRequirements(bot, npc)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(npc->GetEntry(), info.spellId, bot, npc))
            {
                BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npcEntry)
                    + ") offers a spell click: the click is the talk for quest " + std::to_string(questId));
                return false;
            }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npcEntry) + ") to talk for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(npc))) + " yd away");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    state.LastInteractNpcId = npcEntry;

    // The core's own credit call for a TALKTO objective, which is what a client's
    // interaction ends up doing (a quest script's TALK event calls exactly this).
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    bot->TalkedToCreature(npcEntry, npc->GetGUID());
    {
        int32 const after = GetQuestObjectiveTotal(bot, questId);
        InteractEv("talk", bot, state, npcEntry, npc->GetGUID(), questId, after == before ? "credits_nothing" : "credited")
            .Str("kind", "talked_to").Int("total_from", before).Int("total_to", after).Emit();
    }

    // The core credited nothing (the objective is sequenced behind an incomplete
    // one, or not completable yet): do not repeat the talk every tick.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        state.ObjectiveCreditStalled = true;
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", "talk_objective_credited_nothing")
            .Str("then", "kept").UInt("entry", npcEntry).Emit();
        BOT_QUEST_DIAG(bot, state, "talking to " + std::to_string(npcEntry) + " credited nothing for quest "
            + std::to_string(questId) + " (objective sequenced or not completable)");
        return false;
    }

    return true;
}

bool BotQuestMgr::GossipObjectiveCreature(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || step.Action != BotGuideAction::Objective || !step.QuestId || step.ObjectiveIndex < 1 || step.NpcId
        || state.ObjectiveCreditStalled || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0 || objective->StorageIndex < 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        return false;

    // The creature's own SmartAI gives its own entry's credit, and the creature opens a gossip: the client's click on
    // it, or the option the row names, is the interaction.
    uint32 const entry = uint32(objective->ObjectID);
    CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
    if (!creatureTemplate || !(creatureTemplate->npcflag & UNIT_NPC_FLAG_GOSSIP))
        return false;
    auto const& index = GetSaiCreditIndex();
    auto const sources = index.find(entry);
    if (sources == index.end() || std::ranges::none_of(sources->second, [entry](SaiCreditSource const& source)
        {
            return source.first == SMART_SCRIPT_TYPE_CREATURE && source.second == int32(entry);
        }))
        return false;

    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, entry, BOT_OBJECTIVE_GOSSIP_RANGE);
    Creature* npc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || creature->IsInCombat())
            continue;
        if (!npc || bot->GetDistance(creature) < bot->GetDistance(npc))
            npc = creature;
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no gossip creature " + std::to_string(entry) + " within "
            + std::to_string(uint32(BOT_OBJECTIVE_GOSSIP_RANGE)) + " yd for the row's objective " + std::to_string(objective->ID));
        return false;
    }

    state.CurrentQuest = step.QuestId;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(entry)
            + ") to open its gossip for the row's objective " + std::to_string(objective->ID));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_OBJECTIVE_GOSSIP_RETRY_MS)
        return true;

    // The previous hello's credit has landed by now: a rise of the total starts a new streak.
    int32 const total = GetQuestObjectiveTotal(bot, step.QuestId);
    if (state.ObjectiveGossipTries && total > state.ObjectiveGossipTotal)
        state.ObjectiveGossipTries = 0;
    if (state.ObjectiveGossipTries >= BOT_OBJECTIVE_GOSSIP_MAX_TRIES)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("talk", bot, state, entry, npc->GetGUID(), step.QuestId, "credits_nothing").Str("kind", "objective_gossip")
            .UInt("objective", objective->ID).UInt("tries", state.ObjectiveGossipTries).Emit();
        return false;
    }

    state.LastPaidGossipMs = now;
    state.ObjectiveGossipTotal = total;
    ++state.ObjectiveGossipTries;
    if (bot->isMoving())
        bot->StopMoving();

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    // The menu's option the row names (`|gossip N`) gives the credit when the hello alone does not.
    char const* pickedBy = "";
    int32 pickedOption = 0;
    if (GetQuestObjectiveTotal(bot, step.QuestId) == total)
        if (GossipMenuItem const* option = FindStepGossipOption(bot, step, &pickedBy))
        {
            pickedOption = option->GossipOptionID;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = pickedOption;
            select.GossipID = int32(bot->PlayerTalkClass->GetGossipMenu().GetMenuId());
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        }
    bot->PlayerTalkClass->SendCloseGossip();

    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("talk", bot, state, entry, npc->GetGUID(), step.QuestId, after > total ? "credited" : "interacted")
        .Str("kind", "objective_gossip").UInt("objective", objective->ID).Int("gossip_option_id", pickedOption)
        .Str("picked_by", pickedBy).Int("total_from", total).Int("total_to", after).Emit();
    if (bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        Advance(bot, state);
    return true;
}

namespace
{
    /// Whether the creature entry's SmartAI gossip hello gives the kill credit \a id, or with \a item the item \a id
    /// (directly or along the hello row's link chain). With \a bot and \a creature, only a hello row whose SMART_EVENT
    /// conditions the bot meets on that creature counts.
    bool GossipHelloGives(uint32 entry, uint32 id, QuestObjectiveType type, Player const* bot, Creature const* creature)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI" || !(creatureTemplate->npcflag & UNIT_NPC_FLAG_GOSSIP))
            return false;
        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
        auto credits = [id, type](SmartScriptHolder const& holder)
        {
            if (type == QUEST_OBJECTIVE_ITEM)
                return holder.action.type == SMART_ACTION_ADD_ITEM && holder.action.item.entry == id;
            if (type == QUEST_OBJECTIVE_KILL_WITH_LABEL)
            {
                SpellInfo const* const spell = holder.action.type == SMART_ACTION_INVOKER_CAST
                    ? sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE) : nullptr;
                return spell && std::ranges::any_of(spell->GetEffects(), [id](SpellEffectInfo const& effect)
                {
                    return (effect.IsEffect(SPELL_EFFECT_KILL_CREDIT_LABEL_1) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT_LABEL_2))
                        && uint32(effect.MiscValue) == id;
                });
            }
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == id;
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_HELLO || holder.event.gossipHello.filter == 2)
                continue;
            if (bot && creature && !sConditionMgr->IsObjectMeetingSmartEventConditions(holder.entryOrGuid, holder.event_id,
                    holder.source_type, bot, creature))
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

    bool GossipHelloCreditsEntry(uint32 entry, uint32 creditEntry, Player const* bot = nullptr, Creature const* creature = nullptr)
    {
        return GossipHelloGives(entry, creditEntry, QUEST_OBJECTIVE_MONSTER, bot, creature);
    }

    /// True when the SmartAI of \a entry gives the kill credit \a creditEntry to a player who comes near it (SMART_EVENT_OOC_LOS).
    bool ApproachCreditsEntry(uint32 entry, uint32 creditEntry)
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
        if (!info || info->AIName != "SmartAI")
            return false;
        return std::ranges::any_of(sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE), [creditEntry](SmartScriptHolder const& holder)
        {
            return holder.event.type == SMART_EVENT_OOC_LOS && holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER
                && holder.action.killedMonster.creature == creditEntry;
        });
    }

    // The threats whose aggro reach (BotAggroMap::CoversPoint) covers a friendly creature the bot would walk up to.
    std::vector<Creature*> HelloTargetGuards(Player* bot, Creature const* target)
    {
        constexpr float GUARD_SEARCH_YD = 50.0f;
        struct Guard
        {
            Player const* Bot;
            G3D::Vector3 At;
            bool operator()(Creature* c) const
            {
                float yd = 0.0f;
                return BotAggroMap::IsThreat(c, Bot) && BotAggroMap::CoversPoint(c, c->GetPosition(), Bot, At, yd);
            }
        } check{ bot, G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()) };
        std::vector<Creature*> guards;
        Trinity::CreatureListSearcher searcher(target, guards, check);
        Cell::VisitGridObjects(target, searcher, GUARD_SEARCH_YD);
        return guards;
    }
}

std::vector<Creature*> BotQuestMgr::FightableHelloGuards(Player* bot, State& state, Creature const* target)
{
    std::vector<Creature*> guards = HelloTargetGuards(bot, target);
    std::erase_if(guards, [&](Creature* guard)
    {
        char const* why = "";
        return !BotTargetMgr::IsFightable(bot, guard, &state.LayerHints.EventActors)
            || BotAggroMap::Classify(guard, bot, sBotConfig->Target.MaxLevelAbove, why) != BotAggroMap::Kind::Pullable
            || !WalkableObjective(bot, state, guard);
    });
    return guards;
}

uint32 BotQuestDetail::GossipHelloCreditRespawnS(uint32 creditEntry)
{
    if (!creditEntry)
        return 0;
    static std::mutex cacheMutex;
    static std::unordered_map<uint32, uint32> cache;
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto itr = cache.find(creditEntry); itr != cache.end())
            return itr->second;
    }

    // The longest respawn among the creatures whose hello gives the credit: their spawns' own respawn time and the
    // respawn their script forces when it despawns them.
    std::vector<uint32> sources;
    auto const& index = GetSaiCreditIndex();
    if (auto const found = index.find(creditEntry); found != index.end())
        for (SaiCreditSource const& source : found->second)
            if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && GossipHelloCreditsEntry(uint32(source.second), creditEntry)
                && std::ranges::find(sources, uint32(source.second)) == sources.end())
                sources.push_back(uint32(source.second));
    uint32 respawnS = 0;
    if (!sources.empty())
    {
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            if (std::ranges::find(sources, data.id) != sources.end() && data.spawntimesecs > 0)
                respawnS = std::max(respawnS, uint32(data.spawntimesecs));
        for (uint32 source : sources)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(source), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.GetActionType() == SMART_ACTION_FORCE_DESPAWN)
                    respawnS = std::max(respawnS, holder.action.forceDespawn.forceRespawnTimer);
    }
    std::lock_guard<std::mutex> lock(cacheMutex);
    cache.emplace(creditEntry, respawnS);
    return respawnS;
}

bool BotQuestMgr::GossipHelloCreditsStepObjective(uint32 entry, BotGuideStep const& step)
{
    Quest const* quest = step.QuestId && step.ObjectiveIndex > 0 ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    return objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
        && GossipHelloCreditsEntry(entry, uint32(objective->ObjectID));
}

bool BotQuestMgr::CreditGossipHelloProxyObjective(Player* bot, State& state, BotGuideStep const& step,
    std::function<bool()> const& refuseHello, float pointRadius)
{
    if (!bot || !step.QuestId || step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    // A MONSTER objective is credited by a hello that gives its kill credit, an ITEM objective by a hello that adds
    // its item, a KILL_WITH_LABEL objective by a hello whose spell gives the label's credit.
    if (!objective || (objective->Type != QUEST_OBJECTIVE_MONSTER && objective->Type != QUEST_OBJECTIVE_ITEM
            && objective->Type != QUEST_OBJECTIVE_KILL_WITH_LABEL) || objective->ObjectID <= 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID) || !bot->IsQuestObjectiveCompletable(step.QuestId, objective->ID))
        return false;
    bool const itemObjective = objective->Type == QUEST_OBJECTIVE_ITEM;
    uint32 const creditEntry = uint32(objective->ObjectID);
    bool const labelObjective = objective->Type == QUEST_OBJECTIVE_KILL_WITH_LABEL;
    auto const gives = [creditEntry, type = QuestObjectiveType(objective->Type)](uint32 entry, Player const* player = nullptr, Creature const* creature = nullptr)
    {
        return GossipHelloGives(entry, creditEntry, type, player, creature);
    };

    // A row whose NPC's hello gives the credit takes any crediting creature; a row whose NPC does not (Zygor names a
    // template that has no script and no spawn) takes only a crediting creature of the same name; a row without an NPC
    // (an `objective` row: "Watch the dialogue") takes any creature whose hello gives it. A row whose NPC does not
    // credit and has no spawn on the bot's map cannot be talked to at all: the crediting creature at the row's point,
    // whatever its name, is the one the objective means.
    bool const rowCredits = step.NpcId && gives(step.NpcId);
    CreatureTemplate const* rowTemplate = step.NpcId ? sObjectMgr->GetCreatureTemplate(step.NpcId) : nullptr;
    uint32 const botMap = bot->GetMapId();
    bool const rowUnspawned = step.NpcId && !rowCredits && std::ranges::none_of(GetCreatureSpawnPoints(step.NpcId),
        [botMap](BotCreatureSpawnPoint const& spawn) { return spawn.Map == botMap; });
    bool const anyName = rowCredits || !step.NpcId || rowUnspawned;
    if (!anyName && (!rowTemplate || rowTemplate->Name.empty()))
        return false;

    // Every creature whose gossip hello gives the same credit stands in for the row's NPC: Zygor names one entry for
    // several distinct creatures at several points.
    std::vector<uint32> entries;
    if (rowCredits)
        entries.push_back(step.NpcId);
    auto const& index = itemObjective ? GetSaiItemIndex() : GetSaiCreditIndex();
    // A label is no creature entry: its row's own NPC is the only one asked.
    if (auto const sources = index.find(creditEntry); !labelObjective && sources != index.end())
        for (SaiCreditSource const& source : sources->second)
            if (source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && uint32(source.second) != step.NpcId
                && gives(uint32(source.second)))
            {
                CreatureTemplate const* sourceTemplate = sObjectMgr->GetCreatureTemplate(uint32(source.second));
                if (anyName || (sourceTemplate && rowTemplate && sourceTemplate->Name == rowTemplate->Name))
                    entries.push_back(uint32(source.second));
            }
    if (entries.empty())
        return false;

    // The row's point is where the creature it means stands; without one, the bot's own position.
    float px = bot->GetPositionX(), py = bot->GetPositionY(), pz = bot->GetPositionZ();
    bool const hasPoint = sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz);
    float const PROXY_POINT_RADIUS = pointRadius;

    // An entry that is itself an incomplete objective of the quest (the per-creature hidden kill or talk-to objective)
    // is preferred.
    auto ownCreditOpen = [&](uint32 entry)
    {
        for (QuestObjective const& other : quest->GetObjectives())
            if ((other.Type == QUEST_OBJECTIVE_MONSTER || other.Type == QUEST_OBJECTIVE_TALKTO) && uint32(other.ObjectID) == entry
                && !bot->IsQuestObjectiveComplete(step.QuestId, other.ID))
                return true;
        return false;
    };

    Creature* npc = nullptr;
    bool npcOpen = false;
    float npcDist = 0.0f;
    auto const pick = [&](float radius)
    {
        for (uint32 entry : entries)
        {
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, entry, BOT_NPC_SEARCH_RANGE);
            bool const open = ownCreditOpen(entry);
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
                    || creature->IsInCombat())
                    continue;
                float const dist = std::hypot(creature->GetPositionX() - px, creature->GetPositionY() - py);
                if (hasPoint && dist > radius)
                    continue;
                // A creature whose crediting hello row is condition-gated off for the bot gives no credit.
                if (!gives(entry, bot, creature))
                    continue;
                if (!npc || (open && !npcOpen) || (open == npcOpen && dist < npcDist))
                {
                    npc = creature;
                    npcOpen = open;
                    npcDist = dist;
                }
            }
        }
    };
    pick(PROXY_POINT_RADIUS);
    // An `objective` row naming no creature whose point has no crediting creature within reach takes the nearest
    // crediting creature in grid range: the point is where the guide stood, not where the creatures are.
    if (!npc && step.Action == BotGuideAction::Objective && !step.NpcId && hasPoint)
        pick(BOT_NPC_SEARCH_RANGE);
    float searchedRadius = PROXY_POINT_RADIUS;
    // A talk row whose own NPC gives the credit, with none standing within the point radius, takes a crediting creature
    // within the range HoldByUnusableTalkTarget sees the NPC in: the row never holds beside an NPC whose hello would
    // credit it.
    if (!npc && hasPoint && rowCredits && step.Action == BotGuideAction::Talk && PROXY_POINT_RADIUS < BOT_CREATURE_SEARCH_RANGE)
    {
        searchedRadius = BOT_CREATURE_SEARCH_RANGE;
        pick(searchedRadius);
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no gossip creature crediting " + std::to_string(creditEntry) + " within "
            + std::to_string(uint32(searchedRadius)) + " yd of the row's point for objective " + std::to_string(objective->ID));
        return false;
    }

    state.CurrentQuest = step.QuestId;
    state.BoundWaitStep = UINT32_MAX;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to open its gossip, which credits " + std::to_string(creditEntry) + " for objective " + std::to_string(objective->ID));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;
    if (refuseHello && refuseHello())
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
    state.LastInteractNpcId = npc->GetEntry();
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    bot->PlayerTalkClass->SendCloseGossip();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("talk", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "interacted")
        .Str("kind", "gossip_hello_proxy").UInt("objective", objective->ID).UInt("credit", creditEntry).Bool("item", itemObjective)
        .Int("total_from", before).Int("total_to", after).Emit();
    state.LastObjectiveCreditMs = getMSTime();
    return true;
}

bool BotQuestMgr::CreditGossipHelloRowObjective(Player* bot, State& state, BotGuideStep const& step, bool forgetRow)
{
    auto const paceHello = [&]() -> bool
    {
        uint32 const now = getMSTime();
        if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_OBJECTIVE_GOSSIP_RETRY_MS)
            return true;
        int32 const total = GetQuestObjectiveTotal(bot, step.QuestId);
        if (state.ObjectiveGossipTries && total > state.ObjectiveGossipTotal)
            state.ObjectiveGossipTries = 0;
        if (state.ObjectiveGossipTries >= BOT_OBJECTIVE_GOSSIP_MAX_TRIES)
        {
            state.ObjectiveCreditStalled = true;
            InteractEv("talk", bot, state, state.LastInteractNpcId, ObjectGuid::Empty, step.QuestId, "credits_nothing")
                .Str("kind", "gossip_hello_proxy").UInt("tries", state.ObjectiveGossipTries).Emit();
            return true;
        }
        state.LastPaidGossipMs = now;
        state.ObjectiveGossipTotal = total;
        ++state.ObjectiveGossipTries;
        return false;
    };
    if (!CreditGossipHelloProxyObjective(bot, state, step, paceHello))
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr)
        if (bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        {
            if (forgetRow)
                ForgetObjectiveRow(state);
            Advance(bot, state);
        }
    return true;
}

bool BotQuestMgr::CreditGossipObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || !step.HasCoordinate() || state.ObjectiveCreditStalled)
        return false;

    if (state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // Only for an objective the world cannot deliver by killing: a MONSTER row
    // whose creature entry has no spawn anywhere is a credit placeholder (see
    // GetSpawnlessMonsterObjectives).
    std::vector<uint32> const spawnless = GetSpawnlessMonsterObjectives(bot, step.QuestId);
    if (spawnless.empty())
        return false;

    // A free pick is taken only for the row's own objective; a row that names no objective takes any open one.
    std::vector<uint32> freeEntries = spawnless;
    if (step.ObjectiveIndex >= 1)
    {
        freeEntries.clear();
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0
            && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            && std::ranges::find(spawnless, uint32(own->ObjectID)) != spawnless.end())
            freeEntries.push_back(uint32(own->ObjectID));
    }

    // The interaction belongs to the step's own guide point, so wait for the
    // step's own walk to bring the bot near it first. The walk from the point to an
    // NPC and on to the next one stays within the same range.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_PAID_GOSSIP_RANGE)
        return false;

    Creature* npc = FindCreditGossipNpc(bot, spawnless, freeEntries, x, y);
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no crediting gossip NPC with a priced or free option within "
            + std::to_string(uint32(BOT_PAID_GOSSIP_RANGE)) + " yd of the objective point for quest "
            + std::to_string(step.QuestId));
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npc->GetEntry()) + ") for its gossip option for quest " + std::to_string(step.QuestId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    // One attempt per interval; a pick that credits nothing is retried.
    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip window the way a client does (CMSG_TALK_TO_GOSSIP is this
    // client's gossip-open opcode - Opcodes.cpp:1113 - and the handler reads the
    // Legacy `NPC::Hello` form), and read the menu the bot was actually offered:
    // the option to select is the cheapest one that costs money, else a free one
    // the NPC's script answers with the wanted credit.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    GossipMenuItem const* paid = nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.BoxMoney > 0 && (!paid || item.BoxMoney < paid->BoxMoney))
            paid = &item;

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* pick = paid;
    if (!pick && IsFreeGossipSource(bot, npc))
        for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            if (!item.BoxMoney && SmartGossipSelectCredits(bot, npc, menuId, item.OrderIndex, freeEntries))
            {
                pick = &item;
                break;
            }

    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no priced or crediting gossip option for quest " + std::to_string(step.QuestId));
        return false;
    }

    // Copy what the select needs: the handler may re-prepare (and so clear) the
    // menu, which would leave the pointer above dangling.
    int32 const optionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    uint64 const cost = pick->BoxMoney;

    // The core refuses an unaffordable option itself (Player::OnGossipSelect ->
    // HasEnoughMoney), so do not walk the bot into that every tick: give the step
    // up instead.
    if (bot->GetMoney() < cost)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "cannot afford the " + std::to_string(cost) + " copper gossip option of '"
            + npc->GetName() + "' for quest " + std::to_string(step.QuestId));
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The faithful path: the same select a client sends, through the same handler,
    // so the NPC's own script credits whatever the data grants the option - and the
    // core takes the money itself (Player::OnGossipSelect).
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    bool const credited = after != before;
    if (credited)
        state.PaidGossipAttempts = 0;
    else
    {
        // Expected of a priced clue: the credit is a chance per attempt, so this is a bribe that
        // bought nothing (or the objective is sequenced) - the next attempt is due
        // after the retry interval, and the attempt budget is what ends the step.
        BOT_QUEST_DIAG(bot, state, "picked the gossip option of '" + npc->GetName() + "' (entry "
            + std::to_string(npc->GetEntry()) + ", " + std::to_string(cost) + " copper) and quest "
            + std::to_string(step.QuestId) + " credited nothing (attempt " + std::to_string(state.PaidGossipAttempts) + "/"
            + std::to_string(BOT_PAID_GOSSIP_MAX_ATTEMPTS) + ")");
    }

    if (cost)
        InteractEv("use", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, credited ? "paid" : "not_credited")
            .Str("kind", "pay").Str("name", npc->GetName()).UInt("copper", cost)
            .UInt("total_from", before).UInt("total_to", after).Emit();
    else
        InteractEv("use", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, credited ? "credited" : "not_credited")
            .Str("kind", "gossip_select").Str("name", npc->GetName()).UInt("menu", menuId).UInt("option", orderIndex)
            .Int("gossip_option_id", optionId).UInt("total_from", before).UInt("total_to", after).Emit();
    return true;
}

bool BotQuestMgr::ChestSourcesShortItemObjective(Player* bot, uint32 questId, uint32 goEntry)
{
    GameObjectTemplate const* info = goEntry ? sObjectMgr->GetGameObjectTemplate(goEntry) : nullptr;
    if (!bot || !info || info->type != GAMEOBJECT_TYPE_CHEST || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;
    for (QuestObjective const& objective : quest->Objectives)
        if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), goEntry)
            && bot->GetQuestObjectiveData(objective) < objective.Amount)
            return true;
    return false;
}

namespace
{
    /// The credit entries of the quest's open optional or hidden objectives that a spawned object's use spell gives, when the
    /// row's own open MONSTER objective is credited by the quest's own script and by no spawned object's spell.
    std::vector<uint32> ScriptCountedOptionalCredits(Player* bot, BotGuideStep const& step)
    {
        std::vector<uint32> optional;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0
            || bot->GetQuestObjectiveData(*own) >= own->Amount || SpawnedGameObjectSpellCredits(uint32(own->ObjectID)))
            return optional;
        auto const& index = GetSaiCreditIndex();
        auto const sources = index.find(uint32(own->ObjectID));
        if (sources == index.end() || std::ranges::find(sources->second,
                SaiCreditSource(SMART_SCRIPT_TYPE_QUEST, int32(step.QuestId))) == sources->second.end())
            return optional;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && (objective.Flags & (QUEST_OBJECTIVE_FLAG_OPTIONAL | QUEST_OBJECTIVE_FLAG_HIDDEN))
                && bot->GetQuestObjectiveData(objective) < objective.Amount
                && bot->IsQuestObjectiveCompletable(step.QuestId, objective.ID)
                && SpawnedGameObjectSpellCredits(uint32(objective.ObjectID)))
                optional.push_back(uint32(objective.ObjectID));
        return optional;
    }
}

bool BotQuestMgr::CreditGameObjectDeliveredObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled)
        return false;

    // Only for a MONSTER objective no creature can be killed for: the world spawns
    // none of the objective's entry, so the interaction is the only thing that can
    // deliver it (see GetSpawnlessMonsterObjectives). A spawned objective creature
    // is the kill path's business, not this one's.
    std::vector<uint32> spawnless = GetSpawnlessMonsterObjectives(bot, step.QuestId);

    // A row that names its open MONSTER objective and no object, whose credit entry has a spawn (a proxy creature
    // that cannot be killed for it) while a spawned object's use spell gives that credit: the object at the row's
    // point is the interaction, found by its spell only (no on-point or scripted-object guess).
    // A kill row's object is found the same way whether or not its credit entry has a spawn: another scripted object
    // near its point is not the row's.
    bool ownSpellCreditOnly = false;
    if (step.ObjectiveIndex >= 1 && !step.GameObjectId)
    {
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0
            && bot->GetQuestObjectiveData(*own) < own->Amount
            && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob || CreatureEntryIsSpawned(uint32(own->ObjectID)))
            && SpawnedGameObjectSpellCredits(uint32(own->ObjectID)))
        {
            spawnless = { uint32(own->ObjectID) };
            ownSpellCreditOnly = true;
        }
    }

    // An objective or kill row whose open MONSTER objective the quest's own script credits, and no spawned object's
    // spell, is filled through the quest's open optional or hidden objectives: the objects at the row's point that credit one of
    // those by their spell are what the script counts.
    if (!ownSpellCreditOnly && step.ObjectiveIndex >= 1 && !step.GameObjectId
        && (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob))
    {
        std::vector<uint32> optional = ScriptCountedOptionalCredits(bot, step);
        if (!optional.empty())
        {
            spawnless = std::move(optional);
            ownSpellCreditOnly = true;
        }
    }

    if (spawnless.empty())
        return false;

    // A row that names its objective (`|q q/n`) serves that objective only: another open spawnless objective of
    // the quest is a later row's (78464's "Speak to Brann outside the delve", a gossip credit), and an object -
    // the step's named one or one near its point - is not what delivers it; a named chest of an ITEM objective
    // is the loot path's.
    if (step.ObjectiveIndex >= 1 && !ownSpellCreditOnly)
    {
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER
            || std::find(spawnless.begin(), spawnless.end(), uint32(own->ObjectID)) == spawnless.end())
            return false;
    }

    GameObject* go = nullptr;
    bool spellCredit = false;      // the object's own spell names the objective's credit
    if (step.GameObjectId)
    {
        // A compiled `click` step names the object: no proximity
        // guess and no "must be scripted" filter - the object is the guide's own,
        // and the fallback below credits by *entry* when its use does nothing, which
        // is what a `SMART_ACTION_CALL_KILLEDMONSTER` row does for the 14 scripted
        // ones of the class. DoClick has already walked the bot to it, so all this
        // path needs is the instance it found.
        if (!state.GameObjectTarget.IsEmpty())
            go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (!go || go->GetEntry() != step.GameObjectId)
            return false;

        // A chest that sources a short ITEM objective of the quest is looted by the click path, which then gives the
        // stand-in credit; a bare use here would credit the objective without the chest's item ever being taken.
        if (ChestSourcesShortItemObjective(bot, step.QuestId, go->GetEntry()))
            return false;

        // The object's own spell credits only objectives the bot already holds full (the Tower Fragment
        // 414919's 211995 / 212457, delivered when the previous `objective` row used it from its point): the click
        // is done, and the quest's other objectives are the next rows'. A use now would credit nothing and stall the row -
        // a bound row's `|count` too, which this object can no longer raise.
        {
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            {
                GameObjectTemplate const* info = go->GetGOInfo();
                uint32 const spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
                    : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0;
                uint32 served = 0;
                bool allFull = true;
                // Kill credit counts from the object's spell and from the spells it force-casts or triggers, one level deep.
                auto countCredits = [&](SpellInfo const* from, auto&& self, bool follow) -> void
                {
                    for (SpellEffectInfo const& effect : from->GetEffects())
                    {
                        if (follow && (effect.IsEffect(SPELL_EFFECT_FORCE_CAST) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)
                            || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_2)))
                        {
                            if (SpellInfo const* inner = effect.TriggerSpell ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                                self(inner, self, false);
                            continue;
                        }
                        if (!effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) && !effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                            continue;
                        for (QuestObjective const& objective : quest->GetObjectives())
                            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == effect.MiscValue)
                            {
                                ++served;
                                if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                                    allFull = false;
                            }
                    }
                };
                if (SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr)
                    countCredits(spellInfo, countCredits, true);
                if (served && allFull)
                {
                    // A bound row alone in its group: no other row of the group can raise its `|count` either.
                    bool loneBound = false;
                    if (step.Bound && state.Route && state.Step < state.Route->Steps.size())
                    {
                        auto groupRow = [&](uint32 i) { return i < state.Route->Steps.size() && state.Route->Steps[i].Bound
                            && state.Route->Steps[i].Order == step.Order; };
                        loneBound = !(state.Step > 0 && groupRow(state.Step - 1)) && !groupRow(state.Step + 1);
                    }
                    if (step.Bound && !loneBound)
                        return false;
                    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "already_credited")
                        .Str("kind", "gameobject_spell_credit").UInt("gameobject", go->GetEntry()).UInt("spell", spellId)
                        .Bool("bound", step.Bound).Emit();
                    if (step.Bound)
                        AdvancePastBoundGroup(bot, state);
                    else
                        Advance(bot, state);
                    return true;
                }
            }
        }
    }
    else
    {
        // The object belongs to the step's own guide point - that is the whole match
        // (Zygor's `click Kurzen Cage` line carries the step's own coordinate) - so wait
        // for the step's own walk to get there first. That is what keeps the search
        // below from matching a scripted gameobject on the other side of the map.
        if (!step.HasCoordinate())
            return false;

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;

        // An objective credited by a spawned object's own spell is that object's: the bot walks to and uses
        // it, not the guide's point (67700's point is the pier end over the water, 30 yd from the docks portal, and
        // the walk from there was refused), so the 3 yd point gate does not apply. The search only runs once the bot
        // is near enough for its grid search to reach an object within BOT_OBJECTIVE_OBJECT_RANGE of the point:
        // farther out none can match, and the grid scan is not paid on every tick of the walk.
        if (bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE + BOT_OBJECTIVE_OBJECT_RANGE)
        {
            // An Allow Multi-Interact goober is used once per player, as on a `click` step (State::UsedGoobers).
            ResetUsedGoobers(state, step.QuestId);
            go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE, state.UsedGoobers);
            // Every object in reach is used and the objective is still open (fewer objects than credits, or the quest
            // taken again): a new round over the same objects.
            if (!go && !state.UsedGoobers.empty())
            {
                state.UsedGoobers.clear();
                state.UsedGooberSpots.clear();
                go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE, state.UsedGoobers);
            }
        }
        spellCredit = go != nullptr;
        if (ownSpellCreditOnly && !go)
            return false;
        // A scripted object standing on the step's own point is the one the guide names, ahead of a
        // spell-credit object elsewhere in the radius (the Hastily-Prepared Antidote 414957 on Zygor's point, the
        // Tower Fragment 414919 50 yd off: using the fragment here spent the next `click` row's own object).
        constexpr float OBJECT_ON_POINT_YD = 5.0f;
        if (go && !ownSpellCreditOnly && go->GetExactDist2d(x, y) > OBJECT_ON_POINT_YD
            && bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE - OBJECT_ON_POINT_YD)
            if (GameObject* onPoint = FindObjectiveGameObject(bot, x, y, z, OBJECT_ON_POINT_YD))
            {
                go = onPoint;
                spellCredit = false;
            }
        if (!go && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            return false;

        if (!go)
            go = FindObjectiveGameObject(bot, x, y, z, BOT_OBJECTIVE_OBJECT_RANGE);
        if (!go)
        {
            BOT_QUEST_DIAG(bot, state, "no scripted gameobject within "
                + std::to_string(uint32(BOT_OBJECTIVE_OBJECT_RANGE)) + " yd of the objective point for quest "
                + std::to_string(step.QuestId) + " (its MONSTER objective has no spawn, so the interaction the guide"
                  " names is missing from this data)");
            return false;
        }
    }

    // An object hidden from the player by its visibility conditions (a portal not yet opened) cannot be clicked: the
    // row waits for it, whichever way the object was matched.
    if (!sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(go, bot))
        return false;

    // In range by the core's own rule for a click: WorldSession::HandleGameObjectUseOpcode
    // only calls Use() when Player::GetGameObjectIfCanInteractWith accepted, which is
    // GameObject::IsWithinDistInMap - the object's display box expanded by its type's
    // interaction distance (5 yd for a door). The box, not a fixed radius from the object's
    // origin, is what lets a large object like the cage be used from the room its origin sits
    // inside; a fixed sphere had the bot oscillate 5-7 yd short of it and never click.
    if (!go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") for quest " + std::to_string(step.QuestId)
            + (spellCredit ? " (its spell credits the objective)" : ""),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The object's spell is still being cast, or its teleport is under way: the credit comes with it.
    if (spellCredit && (bot->IsBeingTeleported() || BotTravelMgr::WaitsOutCast(bot)))
        return true;

    if (spellCredit)
    {
        // The last use's credit is still on its way (the object's spell makes its user cast the credit spell, which
        // has a cast time): hold still until it lands or the wait runs out, as DoClick does.
        if (state.ClickCastStep == state.Step && state.ClickUseWaitStep == state.Step
            && GetQuestObjectiveTotal(bot, step.QuestId) == state.ClickCastBefore
            && getMSTimeDiff(state.ClickCastMs, getMSTime()) < BOT_CLICK_CREDIT_WAIT_MS)
            return true;

        // A cast the use starts is interrupted by movement: the walk that brought the bot into the object's
        // interaction range stops first, and the use goes out on the next tick from a standstill.
        if (bot->isMoving())
        {
            bot->StopMoving();
            return true;
        }
    }

    // A player-cast use spell with a cast time is refused while the user moves (SPELL_FAILED_MOVING): the walk that
    // brought the bot into range stops first, and the use goes out on the next tick from a standstill, as a player's would.
    // The same spell's effect aimed at the object by entry (TARGET_GAMEOBJECT_NEARBY_ENTRY)
    // finds it only within the spell's own range of the user (5 yd, the Interact range), which is shorter than the
    // object's interaction box the click is accepted from: the bot steps up to the object first, or the cast fails
    // with no target.
    if (GameObjectTemplate const* info = go->GetGOInfo(); info && info->type == GAMEOBJECT_TYPE_GOOBER
        && info->goober.spell && info->goober.playerCast)
        if (SpellInfo const* useSpell = sSpellMgr->GetSpellInfo(info->goober.spell, bot->GetMap()->GetDifficultyID()))
        {
            bool targetsNearbyObject = false;
            for (SpellEffectInfo const& effect : useSpell->GetEffects())
                if (effect.TargetA.GetTarget() == TARGET_GAMEOBJECT_NEARBY_ENTRY || effect.TargetB.GetTarget() == TARGET_GAMEOBJECT_NEARBY_ENTRY)
                    targetsNearbyObject = true;
            float const spellRange = useSpell->GetMaxRange(true, bot);
            if (targetsNearbyObject && spellRange > 1.0f && go->GetDistance(*bot) >= spellRange - 1.0f)
            {
                BOT_QUEST_DIAG(bot, state, "stepping up to gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry())
                    + ") within its use spell " + std::to_string(useSpell->Id) + "'s range",
                    std::to_string(go->GetDistance(*bot)) + " yd away");
                WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
                return true;
            }
            if (bot->isMoving() && useSpell->CalcCastTime() > 0)
            {
                bot->StopMoving();
                return true;
            }
        }

    // A quest chest the player cannot activate (it no longer needs the chest's quest loot) is one a client cannot
    // click: using it anyway would run the chest's own credit again.
    if (!BotLootMgr::ChestOpenableBy(bot, go))
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "gave_up").Str("kind", "gameobject_objective")
            .Str("reason", "not_interactable").UInt("gameobject", go->GetEntry()).Emit();
        return false;
    }

    // The click row of an object behind a key spell casts that spell at it (DoClick): a plain use credits nothing.
    SpellInfo const* const keySpell = GetLockKeySpell(go);
    if (step.Action == BotGuideAction::Click && keySpell)
        return false;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // Another row whose open MONSTER objective the key spell itself credits: the client's click is that cast, which opens
    // the object. The credit wait above holds the bot still until it lands.
    if (spellCredit && keySpell)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        bool const credits = quest && std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && bot->GetQuestObjectiveData(objective) < objective.Amount && SpellCreditsEntry(keySpell->Id, uint32(objective.ObjectID));
        });
        if (credits)
        {
            if (bot->IsMounted())
            {
                sBotTravelMgr->Dismount(bot);
                return true;
            }
            SpellCastResult const result = bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs());
            InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, result == SPELL_CAST_OK ? "cast_started" : "cast_refused")
                .Str("kind", "lock_key").UInt("spell", keySpell->Id).UInt("cast_result", uint32(result)).Int("total_from", before).Emit();
            if (result == SPELL_CAST_OK)
            {
                BotReportGameObjectUse(bot, go);
                state.ClickCastStep = state.Step;
                state.ClickUseWaitStep = state.Step;
                state.ClickCastMs = getMSTime();
                state.ClickCastBefore = before;
                return true;
            }
            // Refused: the plain use below, whose missing credit gives the object up.
        }
    }

    // The faithful path: the same `GameObject::Use` a client's click drives
    // (WorldSession::HandleGameObjectUseOpcode -> obj->Use(player)), so the object's
    // own script credits whatever the data grants it. For this shape that is a
    // SmartGameObjectAI's SMART_ACTION_CALL_KILLEDMONSTER, which credits by *entry*
    // and therefore needs no spawn.
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "used").Str("kind", "spawnless_monster")
        .UInt("gameobject", go->GetEntry()).Str("name", go->GetName()).Real("dist", go->GetDistance(*bot)).Emit();
    // A chest found by its spell is looted as well as used: its on-use credit is given again on every use until the
    // bot holds the chest's own loot. A use spell that stores that item itself leaves nothing in the loot view: a
    // quest item objective rising is then what was taken.
    bool looted = false;
    uint32 storedItem = 0;
    if (spellCredit && go->GetGoType() == GAMEOBJECT_TYPE_CHEST)
    {
        std::vector<std::pair<QuestObjective const*, int32>> itemCounts;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_ITEM)
                    itemCounts.emplace_back(&objective, bot->GetQuestObjectiveData(objective));
        std::string why;
        looted = sBotLootMgr->LootGameObject(bot, go, &why);
        if (!looted)
            for (auto const& [objective, count] : itemCounts)
                if (bot->GetQuestObjectiveData(*objective) > count)
                    storedItem = uint32(objective->ObjectID);
        if (!looted && !storedItem)
            BotEvent("Items", "loot", "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("why", why).Emit();
    }
    else
    {
        go->Use(bot);
        BotReportGameObjectUse(bot, go);
    }
    auto const reportLoot = [&]
    {
        if (looted || storedItem)
            BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "gameobject")
                .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("name", go->GetName())
                .UInt("quest", step.QuestId).UInt("item", storedItem).Str("via", looted ? "loot_view" : "use_spell").Emit();
    };
    // The use opened the object's gossip; the option the guide names is the interaction (Zygor's
    // `click Deactivated Waygate` + `Select _"<Gently tap the center of the waypoint.>"_ |gossip 122852`).
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, step.QuestId, step.GossipOptionText);

    // The use's own credit may land later than this tick: the object's spell, the scene it plays or a script's
    // delayed credit. A client's player waits for it; so does the step, once per step, before the by-entry
    // fallback below (DoClick holds while ClickCastStep is this step).
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && (step.GameObjectId || spellCredit) && state.ClickUseWaitStep != state.Step)
    {
        state.ClickUseWaitStep = state.Step;
        state.ClickCastStep = state.Step;
        state.ClickCastMs = getMSTime();
        state.ClickCastBefore = before;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "holding").Str("kind", "click_credit_wait")
            .UInt("gameobject", go->GetEntry()).UInt("wait_ms", BOT_CLICK_CREDIT_WAIT_MS).Emit();
        reportLoot();
        return true;
    }

    // Nothing moved: the object's data credits nothing for this quest (there is no
    // script, or a script that does not grant it). A `click` step's object is the one
    // the guide names, so the interaction itself is the credit: `Player::KilledMonsterCredit`
    // is the tail of `SMART_ACTION_CALL_KILLEDMONSTER` (its rows end there) and
    // credits by *entry*, which is exactly what a spawn-less objective needs. The
    // object's own guid goes with it - it is the credited source, and an empty guid is
    // refused for a MONSTER objective of a `QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY` quest.
    // 523 of the class's 537 objects have no script at all, so this is the path that
    // delivers them.
    // A scripted object (SmartGameObjectAI, ScriptName, or a spellcaster) is not faked: its own conditions
    // (the user lacks the item, the quest is in progress) decide the credit, and a refusal stands.
    bool const scripted = GameObjectIsScripted(go);
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && step.GameObjectId && !scripted)
    {
        for (uint32 const entry : GetSpawnlessMonsterObjectives(bot, step.QuestId))
        {
            InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
                .UInt("gameobject", go->GetEntry()).UInt("objective_entry", entry).Emit();
            bot->KilledMonsterCredit(entry, go->GetGUID());
        }
    }

    // Still nothing: the objective is sequenced behind an incomplete one, the script
    // grants it under a condition the bot does not meet, or the credit is refused.
    // Do not use the object every tick - the step finishes, and a turn-in still
    // blocked by the objective rewinds and gives up as usual.
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "gave_up").Str("kind", "gameobject_objective")
            .Str("reason", scripted ? "script_refused" : "objective_not_credited").UInt("gameobject", go->GetEntry()).Emit();
        BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(go->GetEntry())
            + " credited nothing for quest " + std::to_string(step.QuestId)
            + " (its script does not grant the objective)");
        reportLoot();
        return false;
    }

    if (spellCredit)
        MarkGooberUsed(state, go);

    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
        .UInt("gameobject", go->GetEntry()).UInt("total_from", before).UInt("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Emit();
    reportLoot();
    return true;
}

bool BotQuestMgr::CreditGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step, Position const* at /*= nullptr*/)
{
    if (!bot || !step.QuestId || (!at && !step.HasCoordinate()))
        return false;
    // A duel's credit comes from the fight, after its pick: the picks are counted again from each one.
    if (int32 const total = GetQuestObjectiveTotal(bot, step.QuestId); total != state.GossipSelectTotal)
    {
        if (total > state.GossipSelectTotal && state.GossipSelectTotal >= 0)
            state.PaidGossipAttempts = 0;
        state.GossipSelectTotal = total;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip for quest " + std::to_string(step.QuestId) + " given up ("
            + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (at)
        at->GetPosition(x, y, z);
    else if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip: the step point does not resolve on this map");
        return false;
    }

    // The step's own objective (`|q 42782/4`): when it is full the pick is done, and the NPCs whose script credits it are
    // the ones to pick (the duelists of 42782 whose SmartAI gives 108722, not the others of the circle that offer the
    // same "Let's duel." and whose SmartAI gives their own entry).
    QuestObjective const* own = step.ObjectiveIndex >= 1
        ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
    if (own && own->Type != QUEST_OBJECTIVE_MONSTER)
        own = nullptr;
    if (own && bot->GetQuestObjectiveData(*own) >= own->Amount)
    {
        InteractEv("gossip", bot, state, state.LastInteractNpcId, state.GossipSelectNpc, step.QuestId, "credited")
            .Str("kind", "objective_full").UInt("objective", own->ID).UInt("credit_entry", uint32(own->ObjectID)).Emit();
        Advance(bot, state);
        return true;
    }

    // The last pick turned its NPC hostile (a duel: "Let's duel." sets the duelist's faction to one hostile to
    // players and its script gives the credit near death): fight it until the credit lands or it is friendly again.
    if (!state.GossipSelectNpc.IsEmpty())
    {
        Creature* partner = ObjectAccessor::GetCreature(*bot, state.GossipSelectNpc);
        if (partner && partner->IsAlive() && bot->InSamePhase(partner) && bot->IsValidAttackTarget(partner))
        {
            BOT_QUEST_DIAG(bot, state, "fighting '" + partner->GetName() + "' (entry " + std::to_string(partner->GetEntry())
                + ") its gossip pick turned hostile, for quest " + std::to_string(step.QuestId));
            state.AttackTarget = partner->GetGUID();
            EngageObjectiveCreature(bot, state, partner, step.QuestId, 0, true);
            return true;
        }
        if (partner && (partner->IsInCombat() || partner->IsInEvadeMode()))
            return true;    // the fight is ending (the credit is given as it stops combat and evades)
        state.GossipSelectNpc.Clear();
    }

    // The NPC belongs to the step's point: get near it first (the talk leg has no walk of its own), then look around
    // the point - not around the bot, so a walk to one NPC does not leave the area the NPCs are looked for in.
    constexpr float GOSSIP_NPC_RANGE = 30.0f;
    constexpr float GOSSIP_POINT_RANGE = 10.0f;
    bool const onMap = at || !step.HasMapId || bot->GetMapId() == step.MapId;
    if (onMap && bot->GetExactDist2d(x, y) > GOSSIP_NPC_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    std::list<Creature*> creatures;
    bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * GOSSIP_NPC_RANGE, FindCreatureOptions());

    uint32 const creditEntry = own ? uint32(own->ObjectID) : 0u;
    auto creditsObjective = [&](Creature const* creature)
    {
        if (!creditEntry)
            return false;
        if (creature->GetEntry() == creditEntry)
            return true;
        // The script's own credit, not the template's KillCredit: a creature the option starts a fight with is held
        // at 1 HP and never dies, so only what its script gives counts (the duelists of 42782 all carry KillCredit1
        // 108722, and those whose SmartAI gives their own entry credit nothing for it).
        auto const& index = GetSaiCreditIndex();
        auto const itr = index.find(creditEntry);
        if (itr == index.end())
            return false;
        for (auto const& [sourceType, entryOrGuid] : itr->second)
            if (sourceType == SMART_SCRIPT_TYPE_CREATURE
                && (entryOrGuid == int32(creature->GetEntry()) || entryOrGuid == -int32(creature->GetSpawnId())))
                return true;
        return false;
    };
    // Rank: credits the step's objective, then offers the step's option, then is the one the step's text names;
    // the nearest to the bot within a rank.
    Creature* npc = nullptr;
    uint32 npcRank = 0;
    Creature* unreachableNpc = nullptr;
    uint32 unreachableRank = 0;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || creature->IsInCombat() || creature->IsInEvadeMode() || creature->GetExactDist2d(x, y) > GOSSIP_NPC_RANGE)
            continue;
        // A C++-scripted gossip NPC has no SmartAI row; the step's `|gossip N` names its option.
        if (GetSmartGossipSelects(creature).empty() && !(StepNamesGossipOption(step) && IsCppGossipCreature(creature)))
            continue;
        bool const credits = creditsObjective(creature);
        bool const named = !step.NpcName.empty() && step.NpcName.find(creature->GetName()) != std::string::npos;
        uint32 const rank = (credits ? 4u : 0u) + (CreatureOffersStepOption(bot, creature, step) ? 2u : 0u) + (named ? 1u : 0u);
        // One a walk does not reach is taken only when no reachable candidate is left: its walk then goes to the
        // routed stall recovery.
        bool const walkable = WalkableObjective(bot, state, creature);
        Creature*& best = walkable ? npc : unreachableNpc;
        uint32& bestRank = walkable ? npcRank : unreachableRank;
        if (!best || rank > bestRank || (rank == bestRank && best->GetGUID() != state.GossipChoice
            && (creature->GetGUID() == state.GossipChoice || bot->GetDistance(creature) < bot->GetDistance(best))))
        {
            best = creature;
            bestRank = rank;
        }
    }
    if (!npc && unreachableNpc)
    {
        npc = unreachableNpc;
        npcRank = unreachableRank;
    }
    if (!npc && onMap && bot->GetExactDist2d(x, y) > GOSSIP_POINT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "no friendly gossip NPC with a SmartAI gossip-select row within "
            + std::to_string(uint32(GOSSIP_NPC_RANGE)) + " yd of the step point for quest " + std::to_string(step.QuestId),
            std::to_string(creatures.size()) + " creature(s) looked at, bot at ("
            + std::to_string(int32(bot->GetPositionX())) + ", " + std::to_string(int32(bot->GetPositionY()))
            + "), point " + std::to_string(uint32(bot->GetExactDist2d(x, y))) + " yd, first '"
            + (creatures.empty() ? std::string("-") : creatures.front()->GetName()) + "'");
        return false;
    }

    state.GossipChoice = npc->GetGUID();
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(step.QuestId));
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        // A refused walk holds this NPC unreachable for the step; the next tick picks another candidate.
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip the way a client does, and pick the offered option the
    // NPC's SmartAI acts on (the conditions on the menu decide what is offered).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    // Else the option whose submenus end in the credit.
    if (!pick)
    {
        pick = FindGossipSubmenuCreditOption(bot, npc, step.QuestId);
        if (pick)
            pickedBy = "submenu_credit";
    }

    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest "
            + std::to_string(step.QuestId), "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    int32 const optionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    GossipSubmenuWalk const walk = FollowGossipSubmenus(bot, npc, menuId, step.QuestId, before);

    state.LastInteractNpcId = npc->GetEntry();
    state.GossipSelectNpc = npc->GetGUID();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", optionId).Str("picked_by", pickedBy)
        .Str("option_text", pickText).UInt("submenu_picks", walk.Picks).UInt("last_menu", walk.LastMenu)
        .Int("last_gossip_option_id", walk.LastGossipOptionId).Str("last_option_text", walk.LastOptionText)
        .Int("total_from", before).Int("total_to", after).UInt("rank", npcRank).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    Advance(bot, state);
    return true;
}

bool BotQuestMgr::CreditSameNameGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || !step.HasCoordinate()
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0
        || bot->IsQuestObjectiveComplete(step.QuestId, objective->ID))
        return false;
    CreatureTemplate const* rowTemplate = sObjectMgr->GetCreatureTemplate(step.NpcId);
    if (!rowTemplate || rowTemplate->Name.empty())
        return false;

    uint32 const creditEntry = uint32(objective->ObjectID);
    auto const& index = GetSaiCreditIndex();
    auto const sources = index.find(creditEntry);
    if (sources == index.end())
        return false;
    bool sameNameSelectCredits = false;
    for (auto const& [sourceType, entryOrGuid] : sources->second)
    {
        if (sameNameSelectCredits)
            break;
        if (sourceType != SMART_SCRIPT_TYPE_CREATURE || entryOrGuid <= 0 || uint32(entryOrGuid) == step.NpcId)
            continue;
        CreatureTemplate const* sourceTemplate = sObjectMgr->GetCreatureTemplate(uint32(entryOrGuid));
        if (!sourceTemplate || sourceTemplate->Name != rowTemplate->Name)
            continue;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(entryOrGuid, SMART_SCRIPT_TYPE_CREATURE))
            if (holder.GetEventType() == SMART_EVENT_GOSSIP_SELECT && holder.GetActionType() == SMART_ACTION_CALL_KILLEDMONSTER
                && holder.action.killedMonster.creature == creditEntry)
            {
                sameNameSelectCredits = true;
                break;
            }
    }
    if (!sameNameSelectCredits)
        return false;
    return CreditGossipSelectObjective(bot, state, step);
}

bool BotQuestMgr::CreditStepQuestSmartGossip(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    if (!bot || !step.NpcId || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The cap counts picks that credited nothing: one spar per credit, six credits for six spars.
    if (int32 const total = GetQuestObjectiveTotal(bot, questId); state.StepGossipTotal >= 0 && total > state.StepGossipTotal)
    {
        state.PaidGossipAttempts = 0;
        state.StepGossipTotal = total;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip of npc " + std::to_string(step.NpcId) + " for quest " + std::to_string(questId)
            + " given up (" + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }
    // The last pick credited nothing at once; what it started (a duel's countdown) is still answering.
    if (state.StepGossipAnswerMs && getMSTimeDiff(state.StepGossipAnswerMs, getMSTime()) < BOT_STEP_GOSSIP_ANSWER_MS)
    {
        BOT_QUEST_DIAG(bot, state, "scripted gossip of npc " + std::to_string(step.NpcId) + " for quest " + std::to_string(questId)
            + ": waiting for the NPC's answer to the last pick");
        return true;
    }
    state.StepGossipAnswerMs = 0;

    // A SmartAI NPC's gossip-select rows name its option; a C++-scripted one is picked by the step's
    // `|gossip N` (blank: the match below finds nothing and says so).
    CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(step.NpcId);
    if (!tmpl || (tmpl->AIName != "SmartAI" && !(StepNamesGossipOption(step) && tmpl->ScriptID)))
        return false;

    // The nearest idle one: alive, friendly, out of combat and not resetting (one that just sparred is evading home).
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* npc = nullptr;
    Creature* unreachableNpc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || creature->IsInCombat() || creature->IsInEvadeMode()
            || creature->HasUnitState(UNIT_STATE_EVADE) || creature->GetExactDist(creature->GetHomePosition()) > 2.0f
            || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || (GetSmartGossipSelects(creature).empty() && !(StepNamesGossipOption(step) && IsCppGossipCreature(creature))))
            continue;
        // One a walk does not reach is taken only when no reachable one is left.
        Creature*& best = WalkableObjective(bot, state, creature) ? npc : unreachableNpc;
        if (!best || (best->GetGUID() != state.GossipChoice
            && (creature->GetGUID() == state.GossipChoice || bot->GetDistance(creature) < bot->GetDistance(best))))
            best = creature;
    }
    if (!npc)
        npc = unreachableNpc;
    if (!npc)
        return false;
    state.GossipChoice = npc->GetGUID();

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    // Else the option whose submenus end in the credit.
    if (!pick)
    {
        pick = FindGossipSubmenuCreditOption(bot, npc, questId);
        if (pick)
            pickedBy = "submenu_credit";
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    state.StepGossipTotal = before;
    int32 const pickedOptionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    std::string const text = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    GossipSubmenuWalk const walk = FollowGossipSubmenus(bot, npc, menuId, questId, before);

    state.LastInteractNpcId = npc->GetEntry();
    {
        int32 const afterBound = GetQuestObjectiveTotal(bot, questId);
        if (afterBound != before)
            bot->PlayerTalkClass->SendCloseGossip();    // a client keeps the menu open otherwise
        state.StepGossipAnswerMs = afterBound != before ? 0 : now;
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterBound != before ? "credited" : "credits_nothing")
            .Str("kind", "bound_step").UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", pickedOptionId)
            .Str("picked_by", pickedBy).Str("option_text", text).UInt("submenu_picks", walk.Picks).UInt("last_menu", walk.LastMenu)
            .Int("last_gossip_option_id", walk.LastGossipOptionId).Str("last_option_text", walk.LastOptionText)
            .Int("total_from", before).Int("total_to", afterBound).UInt("attempt", state.PaidGossipAttempts).UInt("attempts_max", BOT_PAID_GOSSIP_MAX_ATTEMPTS).Emit();

        // The pick credited the quest but not the row's own objective, and only another creature's SmartAI gives that
        // objective's credit (a meeting at the end of the walk the option starts): the talk is done, and a later row
        // of the quest goes where that credit lands.
        if (afterBound > before && step.Action == BotGuideAction::Talk && step.ObjectiveIndex >= 1 && state.Route)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(questId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && uint32(own->ObjectID) != step.NpcId
                && !IsGuideQuestObjectiveDone(bot, questId, *own))
            {
                auto const& index = GetSaiCreditIndex();
                auto const sources = index.find(uint32(own->ObjectID));
                bool const elsewhere = sources != index.end() && !sources->second.empty()
                    && std::ranges::all_of(sources->second, [&step](SaiCreditSource const& source)
                    {
                        return source.first == SMART_SCRIPT_TYPE_CREATURE && source.second > 0 && uint32(source.second) != step.NpcId;
                    });
                bool laterRow = false;
                for (uint32 i = state.Step + 1; elsewhere && i < state.Route->Steps.size(); ++i)
                {
                    BotGuideStep const& later = state.Route->Steps[i];
                    if (later.QuestId != questId)
                        continue;
                    if (later.Action == BotGuideAction::TurnIn)
                        break;
                    laterRow = true;
                    break;
                }
                // A bound row passes only alone in its group: the group's other rows still have their own work.
                bool loneBound = true;
                if (step.Bound && state.Step < state.Route->Steps.size())
                {
                    auto groupRow = [&](uint32 i) { return i < state.Route->Steps.size() && state.Route->Steps[i].Bound
                        && state.Route->Steps[i].Order == step.Order; };
                    loneBound = !(state.Step > 0 && groupRow(state.Step - 1)) && !groupRow(state.Step + 1);
                }
                if (elsewhere && laterRow && loneBound)
                {
                    GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order)
                        .Str("action", ActionName(step.Action)).Str("kind", "talk_credit_elsewhere").UInt("quest", questId).UInt("entry", npc->GetEntry())
                        .UInt("objective", own->ID).UInt("credit_entry", uint32(own->ObjectID))
                        .Int("credit_source", sources->second.front().second).Emit();
                    // A bound row's Advance holds it until its objective is done; the talk passes its group itself.
                    if (step.Bound)
                        AdvancePastBoundGroup(bot, state);
                    else
                        Advance(bot, state);
                }
            }
    }
    return true;    // what the option starts (a fight) credits later; the talk row repeats while the quest is incomplete
}

GameObject* BotQuestMgr::FindStepZoneExitCaster(Player* bot, BotGuideStep const& step) const
{
    if (!bot || !step.HasComplete || !step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId()))
        return nullptr;

    bool zoneComplete = false;
    for (BotGuideStepCondition const& c : step.Conditions)
        if (c.StepRole == BotGuideStepCondition::Role::Complete)
        {
            if (c.KindId != BotGuideCondKind::AreaZone)
                return nullptr;
            zoneComplete = true;
        }
    if (!zoneComplete || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr))
        return nullptr;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return nullptr;

    constexpr float ZONE_EXIT_CASTER_RANGE = 15.0f;
    std::list<GameObject*> objects;
    bot->GetGameObjectListWithOptionsInGrid(objects, BOT_GAMEOBJECT_SEARCH_RANGE, FindGameObjectOptions());
    GameObject* best = nullptr;
    for (GameObject* go : objects)
    {
        if (go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || !go->isSpawned() || !bot->InSamePhase(go)
            || !go->GetGOInfo()->spellCaster.spell || go->GetExactDist2d(x, y) > ZONE_EXIT_CASTER_RANGE)
            continue;
        if (!best || go->GetExactDist2d(x, y) < best->GetExactDist2d(x, y))
            best = go;
    }
    return best;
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
    /// TRIGGER_SPELL, TRIGGER_SPELL_WITH_VALUE), up to three links deep.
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
                case SPELL_EFFECT_FORCE_CAST:
                case SPELL_EFFECT_FORCE_CAST_2:
                case SPELL_EFFECT_FORCE_CAST_WITH_VALUE:
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE:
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

    /// An objective that fills a share of a progress bar by creature credit.
    bool IsBarCreaturePart(QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && objective.StorageIndex >= 0
            && (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && objective.ProgressBarWeight > 0.0f;
    }

    /// Whether the world has a source for an open part of \a questId's progress bar that comes and goes: a spawned
    /// creature whose spell click credits it, or a hostile creature with no spawn, which a script summons.
    bool WorldHasBarPartSource(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;
        auto const& clickCredits = GetSpellClickCreditIndex();
        for (QuestObjective const& part : quest->GetObjectives())
        {
            if (!IsBarCreaturePart(part) || bot->GetQuestObjectiveData(part) >= part.Amount)
                continue;
            uint32 const entry = uint32(part.ObjectID);
            if (auto const click = clickCredits.find(entry); click != clickCredits.end()
                && std::ranges::any_of(click->second, [](auto const& source) { return CreatureEntryIsSpawned(source.first); }))
                return true;
            if (CreatureEntryIsSpawned(entry))
                continue;
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(entry);
            FactionTemplateEntry const* mine = bot->GetFactionTemplateEntry();
            FactionTemplateEntry const* theirs = info ? sFactionTemplateStore.LookupEntry(info->faction) : nullptr;
            if (mine && theirs && theirs->IsHostileTo(mine)
                && !(info->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE)))
                return true;
        }
        return false;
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
        return false;
    }
}

bool BotQuestMgr::ReboardQuestVehicle(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    constexpr uint32 BOT_REBOARD_CLICK_MAX = 5;
    constexpr uint32 BOT_REBOARD_RETRY_MS = 3000;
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

bool BotQuestMgr::EndDistantFight(Player* bot, State& state, uint32 questId)
{
    if (!bot->getAttackers().empty())
        return false;
    Creature* nearest = nullptr;
    for (auto const& [guid, ref] : bot->GetCombatManager().GetPvECombatRefs())
        if (Creature* other = ref->GetOther(bot)->ToCreature(); other && other->IsAlive() && bot->IsValidAttackTarget(other)
            && (!nearest || bot->GetExactDist(other) < bot->GetExactDist(nearest)))
            nearest = other;
    if (!nearest)
        return false;
    // The target layer engages what is near the bot; from farther off the bot walks up to it first.
    constexpr float ENGAGE_YD = 40.0f;
    if (bot->GetExactDist(nearest) > ENGAGE_YD)
        WalkToTarget(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
    else
        HandObjectivesToLayer(bot, state, { nearest->GetEntry() }, questId, 0);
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

    // The client's path: the gossip hello, the menu's trainer option (which opens the trainer list), then one
    // CMSG_TRAINER_BUY_SPELL per wanted spell the trainer teaches.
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
    for (uint32 spellId : wanted)
    {
        if (bot->HasSpell(spellId))
            continue;
        WorldPackets::NPC::TrainerBuySpell buy((WorldPacket(CMSG_TRAINER_BUY_SPELL)));
        buy.TrainerGUID = npc->GetGUID();
        buy.TrainerID = int32(trainerId);
        buy.SpellID = int32(spellId);
        bot->GetSession()->HandleTrainerBuySpellOpcode(buy);
    }
    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = bot->GetQuestObjectiveData(*own);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .Str("kind", "trainer").UInt("menu", menuId).UInt("trainer", trainerId).UInt("objective", own->ID)
        .Int("total_from", before).Int("total_to", after).Emit();
    return true;    // the learn's credit lands in the same call; a miss is retried up to the attempt cap
}

bool BotQuestMgr::CreditNpcGossipObjective(Player* bot, State& state, BotGuideStep const& step, bool advance)
{
    if (!bot || !step.NpcId || state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // The quest the NPC's credit is for: an incomplete kill/talk objective naming the NPC.
    auto creditsNpc = [bot, &step](uint32 questId) -> bool
    {
        Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->Objectives)
        {
            if (bot->IsQuestObjectiveComplete(slot, quest, objective))
                continue;
            if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                && uint32(objective.ObjectID) == step.NpcId)
                return true;
            // A credit-only creature (no spawn anywhere: "Drowning Watchman Credit" 36450) is credited by the spellclick
            // creature the guide names (36440) when that creature scripts credit (SpellClickCanCreditEntry; a bare ride click does not): the NPC's spell click is the interaction the objective counts.
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && ((GetCreatureSpawnPoints(uint32(objective.ObjectID)).empty()
                        && SpellClickCanCreditEntry(step.NpcId, uint32(objective.ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(objective.ObjectID)))
                && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
                return true;
        }
        return questId == step.QuestId && StepGossipOptionGivesCredit(bot, step);
    };
    uint32 questId = creditsNpc(step.QuestId) ? step.QuestId : 0;
    for (uint16 slot = 0; !questId && slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (uint32 const logged = bot->GetQuestSlotQuestId(slot); logged && creditsNpc(logged))
            questId = logged;
    if (!questId)
    {
        BOT_QUEST_DIAG(bot, state, "spellclick credit: no incomplete objective of a logged quest credits NPC " + std::to_string(step.NpcId));
        return false;
    }

    // The click gave the bot a vehicle kit with a passenger it must deliver (the credit lands once the carrier is
    // out of the water): swim to the next dry anchor of the quest's route, then click the next one.
    if (Vehicle* kit = bot->GetVehicleKit(); kit && kit->IsVehicleInUse() && bot->IsInWater()
        && state.Route && state.Step + 1 < state.Route->Steps.size())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, state.Route->Steps[state.Step + 1], x, y, z))
        {
            BOT_QUEST_DIAG(bot, state, "carrying a passenger in the water: swimming to the next anchor");
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
    }
    else if (Vehicle* carrying = bot->GetVehicleKit(); carrying && carrying->IsVehicleInUse())
        return true;    // out of the water: hold until the passenger's credit lands

    if (state.UsedClickQuest != questId)
    {
        state.UsedClickQuest = questId;
        state.UsedClicks.clear();
        state.ClickChoice.Clear();
        state.ClickCreditUntilMs = 0;
    }
    // The last click's cast has ended and its credit is still due: another creature is not chosen or walked to until it
    // lands or its time is up. The personal clone a click's script summons still offers the click until then.
    if (state.ClickCreditUntilMs && int32(state.ClickCreditUntilMs - getMSTime()) > 0
        && GetQuestObjectiveTotal(bot, questId) == state.ClickCreditTotal)
        return true;
    // A click whose cast credited the quest starts the count of attempts anew: the cap bounds clicks in vain.
    if (state.ClickCreditUntilMs && GetQuestObjectiveTotal(bot, questId) != state.ClickCreditTotal)
        state.PaidGossipAttempts = 0;
    state.ClickCreditUntilMs = 0;
    auto usedClick = [&state](Creature const* c) { return std::ranges::find(state.UsedClicks, c->GetGUID()) != state.UsedClicks.end(); };
    // A spell click the creature offers this bot: its flag, its click row's user type and the row's conditions.
    auto offersClick = [bot](Creature* c)
    {
        if (!c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return false;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.IsFitToRequirements(bot, c)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                return true;
        return false;
    };
    auto clickable = [&](Creature* c)
    {
        return c->IsAlive() && bot->InSamePhase(c) && !usedClick(c) && !bot->IsValidAttackTarget(c) && offersClick(c);
    };
    // The water is read in the bot's phase shift: a creature's own one lacks the terrain swap of the bot's quest phase, and
    // reads the dry terrain that swap replaces.
    auto submerged = [bot](Creature const* c)
    {
        return c->GetPositionZ() < bot->GetPositionZ() - 2.0f
            && (bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), {},
                nullptr, c->GetCollisionHeight()) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER));
    };

    // The chosen creature stays the step's target while the bot can click it and walk to it: the nearest one changes along
    // the way to it.
    Creature* chosen = state.ClickChoice.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.ClickChoice);
    if (chosen && (chosen->GetEntry() != step.NpcId || !clickable(chosen)))
        chosen = nullptr;
    Creature* npc = chosen && WalkableObjective(bot, state, chosen) ? chosen : nullptr;
    if (!npc)
    {
        npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
        std::vector<Creature*> candidates;
        if (npc && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
        {
            std::list<Creature*> all;
            bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
            std::ranges::copy_if(all, std::back_inserter(candidates), clickable);
            std::ranges::sort(candidates, {}, [bot](Creature const* c) { return bot->GetExactDist(c); });
        }
        if (!candidates.empty())
        {
            // The nearest one the navmesh path reaches, else the nearest one a walk is not known to miss. With none of
            // those the earlier choice stays.
            Creature* reached = nullptr;
            Creature* walkable = nullptr;
            for (Creature* c : candidates)
            {
                if (!WalkableObjective(bot, state, c))
                    continue;
                if (!walkable)
                    walkable = c;
                if (candidates.size() == 1)
                    break;
                PathGenerator path(bot);
                path.CalculatePath(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), false);
                if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT) || path.GetPath().empty())
                    continue;
                // A creature under water is clicked from above it.
                G3D::Vector3 const& end = path.GetPath().back();
                if ((submerged(c) ? c->GetExactDist2d(end.x, end.y) : c->GetExactDist(end.x, end.y, end.z)) <= BOT_INTERACT_RANGE)
                {
                    reached = c;
                    break;
                }
            }
            npc = reached ? reached : walkable ? walkable : chosen ? chosen : candidates.front();
            state.ClickChoice = npc->GetGUID();
        }
        else if (Creature* const kept = state.GossipChoice.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.GossipChoice);
            kept && kept->GetEntry() == step.NpcId && kept->IsAlive() && kept->IsGossip() && bot->InSamePhase(kept)
            && !bot->IsValidAttackTarget(kept) && WalkableObjective(bot, state, kept))
            npc = kept;
    }
    // The nearest one a walk does not reach (held unreachable, or its walk was refused) gives way to the nearest one it
    // does; with none left it stays, and its walk goes to the routed stall recovery.
    if (npc && !WalkableObjective(bot, state, npc))
    {
        std::list<Creature*> all;
        bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
        Creature* reachable = nullptr;
        for (Creature* c : all)
            if (c->IsAlive() && bot->InSamePhase(c) && !usedClick(c) && (c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || c->IsGossip())
                && !bot->IsValidAttackTarget(c) && WalkableObjective(bot, state, c) && (!reachable || bot->GetExactDist2d(c) < bot->GetExactDist2d(reachable)))
                reachable = c;
        if (reachable)
            npc = reachable;
    }
    if (!npc || bot->IsValidAttackTarget(npc))
    {
        BOT_QUEST_DIAG(bot, state, npc ? "spellclick credit: NPC is an attack target" : "spellclick credit: no live NPC in range");
        return false;
    }

    // The client's right-click on a spellclick NPC (CMSG_SPELL_CLICK -> Unit::HandleSpellClick).
    bool const spellClick = offersClick(npc);

    // A gossip NPC scripted in C++ (its AI's OnGossipSelect) lists no SmartAI option to match: a client's player reads
    // the menu and picks an option, following its submenus.
    bool const scriptedGossip = !spellClick && npc->IsGossip() && GetSmartGossipSelects(npc).empty()
        && npc->GetScriptId() && npc->GetAIName() != "SmartAI";

    // A SmartAI NPC whose gossip hello (its conditions met by this bot) gives an open MONSTER objective's kill credit,
    // on a row that names no option to pick: opening its gossip is the interaction, as a client's click is.
    bool helloCredit = false;
    if (!spellClick && !scriptedGossip && npc->IsGossip() && GetSmartGossipSelects(npc).empty() && !StepNamesGossipOption(step))
        if (Quest const* helloQuest = sObjectMgr->GetQuestTemplate(questId))
            for (QuestObjective const& objective : helloQuest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                    && !bot->IsQuestObjectiveComplete(questId, objective.ID)
                    && GossipHelloCreditsEntry(npc->GetEntry(), uint32(objective.ObjectID), bot, npc))
                {
                    helloCredit = true;
                    break;
                }

    if (!spellClick && !scriptedGossip && !helloCredit && (!npc->IsGossip() || GetSmartGossipSelects(npc).empty()))
    {
        BOT_QUEST_DIAG(bot, state, "spellclick credit: '" + npc->GetName() + "' offers no spell click or gossip to this bot (npcflags "
            + std::to_string(uint64(npc->GetNpcFlags())) + ")");
        return false;
    }

    if (!spellClick)
        state.GossipChoice = npc->GetGUID();

    // An NPC under water well below the bot is clicked from above it: the bot only has to be over it. One on dry ground
    // below the bot is walked to where it stands.
    bool const npcSubmerged = spellClick && submerged(npc);
    bool const overSubmerged = npcSubmerged && bot->GetPositionZ() > npc->GetPositionZ()
        && bot->GetExactDist2d(npc) <= BOT_INTERACT_RANGE;
    // A click spell of melee range is cast only within the core's melee range, measured between the centres and shorter
    // than the interaction range between two small units; the yard kept off it is for a creature that walks on.
    constexpr float MELEE_CLICK_MARGIN_YD = 1.0f;
    bool meleeClick = false;
    if (spellClick && !npcSubmerged)
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(npc->GetEntry()))
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                meleeClick |= (info.castFlags & NPC_CLICK_CAST_CASTER_CLICKER) && !(info.castFlags & NPC_CLICK_CAST_TARGET_CLICKER)
                    && spell->RangeEntry && (spell->RangeEntry->Flags & SPELL_RANGE_MELEE);
    if (meleeClick && bot->GetDistance(npc) <= BOT_INTERACT_RANGE
        && bot->GetExactDist(npc) > bot->GetMeleeRange(npc) - MELEE_CLICK_MARGIN_YD)
    {
        MoveToArriving(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ(), 0.5f, /*allowFly*/ false);
        return true;
    }
    if (!overSubmerged && bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        float const z = npcSubmerged ? std::max(npc->GetPositionZ(), bot->GetPositionZ()) : npc->GetPositionZ();
        state.QuestWalkRefused = false;
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), z);
        if (state.QuestWalkRefused)
        {
            if (state.WalkBlockedStep != state.Step)
            {
                state.WalkBlockedStep = state.Step;
                state.WalkBlocked.clear();
            }
            state.WalkBlocked.insert(npc->GetGUID());
        }
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    if (spellClick)
    {
        if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
            return true;

        if (HoldForLanding(bot, state))
            return true;    // no dismount in the air: wait for the landing
        if (bot->isMoving())
        {
            bot->StopMoving();
            return true;    // a cast time spell is refused to a moving caster: the click goes out from a standstill next tick
        }
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        // The click's cast (Unit::HandleSpellClick's seat -1 path) carries no trigger flags: a mounted bot is refused
        // SPELL_FAILED_NOT_MOUNTED, as on a quest-vehicle ride click.
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        npc->HandleSpellClick(bot);
        NoteClickTeleport(bot, state, npc->GetEntry());
        state.LastInteractNpcId = npc->GetEntry();
        if (Spell const* cast = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
        {
            state.ClickCreditUntilMs = (now + uint32(cast->GetCastTime()) + BOT_PAID_GOSSIP_RETRY_MS) | 1u;
            state.ClickCreditTotal = before;
        }
        {
            int32 const afterClick = GetQuestObjectiveTotal(bot, questId);
            InteractEv("click", bot, state, npc->GetEntry(), npc->GetGUID(), questId,
                afterClick != before ? "credited" : bot->IsNonMeleeSpellCast(false) ? "casting" : "credits_nothing")
                .Str("kind", "spell_click").Int("total_from", before).Int("total_to", afterClick).Emit();
            // A click can land later (a spell's credit): one with no credit yet is not retried on the same creature
            // when another is clickable, and a credited creature is passed over for the next.
            if (state.PaidGossipAttempts >= 1 && afterClick == before && !usedClick(npc))
                state.UsedClicks.push_back(npc->GetGUID());
        }
        // A row whose Zygor `|complete` counts several clicks (`Destroy #5# Damaged Arcane Relics`) holds
        // until that count is met; each click credits one and the next click takes the nearest one still standing.
        if (advance && GetQuestObjectiveTotal(bot, questId) != before
            && (!step.HasComplete || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr)))
            Advance(bot, state);
        return true;    // a credit the click's spell delivers lands on a later tick; retried up to the attempt cap
    }

    if (helloCredit)
    {
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        if (bot->isMoving())
            bot->StopMoving();
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
        hello.Unit = npc->GetGUID();
        bot->GetSession()->HandleGossipHelloOpcode(hello);
        bot->PlayerTalkClass->SendCloseGossip();
        state.LastInteractNpcId = npc->GetEntry();
        int32 const after = GetQuestObjectiveTotal(bot, questId);
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
            .Str("kind", "hello_credit").Int("total_from", before).Int("total_to", after).Emit();
        if (after != before && advance)
            Advance(bot, state);
        return true;    // a hello that credited nothing is retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap
    }

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    if (scriptedGossip)
    {
        // Pick an option at random (a player's choice), follow the submenu it opens, never back to a menu already
        // shown, up to three menus deep; the script's OnGossipSelect runs on each pick as it does for a client.
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        std::set<uint32> shown;
        for (uint32 depth = 0; depth < 3; ++depth)
        {
            uint32 const shownMenu = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
            GossipMenuItemContainer const& items = bot->PlayerTalkClass->GetGossipMenu().GetMenuItems();
            if (!shownMenu || items.empty() || !shown.insert(shownMenu).second)
                break;
            std::vector<GossipMenuItem const*> choices;
            for (GossipMenuItem const& item : items)
                if (!item.ActionMenuID || !shown.contains(item.ActionMenuID))
                    choices.push_back(&item);
            if (choices.empty())
                break;
            // The option the guide names by GossipOptionID, else a player's random choice.
            char const* choiceBy = "random";
            GossipMenuItem const* choice = FindStepGossipOption(bot, step, &choiceBy);
            if (!choice)
                choice = Trinity::Containers::SelectRandomContainerElement(choices);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, "picked")
                .Str("kind", "scripted_pick").Str("picked_by", choiceBy).UInt("menu", shownMenu).UInt("option", choice->OrderIndex).Str("option_text", choice->OptionText).Emit();
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = choice->GossipOptionID;
            select.GossipID = int32(shownMenu);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            if (!bot->IsInWorld() || bot->PlayerTalkClass->GetGossipMenu().GetMenuId() == shownMenu)
                break;
        }
        state.LastInteractNpcId = npc->GetEntry();
        {
            int32 const afterScripted = GetQuestObjectiveTotal(bot, questId);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterScripted != before ? "credited" : "credits_nothing")
                .Str("kind", "scripted").Int("total_from", before).Int("total_to", afterScripted).Emit();
        }
        return true;    // the script's credit may land later (an event, a scene); retried up to the attempt cap
    }

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // The option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    char const* pickedBy = "smart_ai";
    GossipMenuItem const* pick = FindStepGossipOption(bot, step, &pickedBy);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        BOT_QUEST_DIAG(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId) + " / '" + step.GossipOptionText + "'");
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    if (after != before)
        bot->PlayerTalkClass->SendCloseGossip();    // a client keeps the menu open otherwise
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Str("picked_by", pickedBy).Str("option_text", pickText).Int("total_from", before).Int("total_to", after).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    if (advance)
        Advance(bot, state);
    return true;
}

bool BotQuestMgr::SummonByTalk(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 GROUP_WAIT_MS = 120000;
    constexpr float GROUP_NEAR_YD = 8.0f;
    constexpr uint32 SMALL_PARTS = 4;
    constexpr float GROUP_COMING_YD = 1500.0f;
    Quest const* const quest = step.QuestId && step.ObjectiveIndex >= 1 ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
    QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE || bot->IsQuestObjectiveComplete(step.QuestId, own->ID))
        return false;
    uint32 const npcEntry = SummoningTalkNpc(*own);
    if (!npcEntry || bot->IsInCombat())
        return false;
    if (bot->FindNearestCreature(uint32(own->ObjectID), BOT_CREATURE_SEARCH_RANGE, true))
        return false;
    Creature* const npc = bot->FindNearestCreature(npcEntry, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !bot->InSamePhase(npc))
        return false;
    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (!npc->IsGossip() || (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < BOT_PAID_GOSSIP_RETRY_MS))
        return true;                                        // the talk is done and the creature is on its way
    if (!state.PaidGossipAttempts)
    {
        // Who has no part in the talk may have none in the kill, so the first pick waits for those still on their way.
        if (!state.SummonTalkSinceMs)
            state.SummonTalkSinceMs = now | 1u;
        if (Group const* const group = bot->GetGroup(); group && getMSTimeDiff(state.SummonTalkSinceMs, now) < GROUP_WAIT_MS)
            for (GroupReference const& ref : group->GetMembers())
                if (Player const* const member = ref.GetSource(); member != bot && member->IsInMap(bot) && member->IsAlive()
                    && member->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                    && member->GetDistance(npc) > GROUP_NEAR_YD && member->GetDistance(npc) < GROUP_COMING_YD)
                    return true;
    }

    if (ShowGossipToClient(bot, state, npc))
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    state.LastPaidGossipMs = now;
    GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
    std::vector<GossipMenuItem> const items(menu.GetMenuItems().begin(), menu.GetMenuItems().end());
    int32 const menuId = int32(menu.GetMenuId());
    if (items.empty())
    {
        CollectSummonCostAgain(bot, state, step, npcEntry, uint32(own->ObjectID));
        return true;
    }
    // The first option first, the smallest part a player can take in it, for as long as the group's last member needs to
    // take his; any of them after that.
    GossipMenuItem const& pick = state.PaidGossipAttempts >= SMALL_PARTS ? Trinity::Containers::SelectRandomContainerElement(items) : items.front();
    ++state.PaidGossipAttempts;
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, "picked").Str("kind", "summon_talk")
        .UInt("creature", uint32(own->ObjectID)).UInt("menu", uint32(menuId)).UInt("option", pick.OrderIndex).Str("option_text", pick.OptionText).Emit();
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick.GossipOptionID;
    select.GossipID = menuId;
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    return true;
}

Creature* BotQuestMgr::FindPointGossipNpc(Player* bot, State& state, BotGuideStep const& step)
{
    // The creature already found for this step entry is kept while the bot walks to it, off the point.
    if (!state.PointGossipNpc.IsEmpty())
        return ObjectAccessor::GetCreature(*bot, state.PointGossipNpc);

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        || (!WithinStepArriveRadius(bot, step, x, y, z) && (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE || BotTravelMgr::InAir(bot))))
        return nullptr;

    constexpr float POINT_NPC_RANGE = 30.0f;
    std::list<Creature*> creatures;
    bot->GetCreatureListWithOptionsInGrid(creatures, 2.0f * POINT_NPC_RANGE, FindCreatureOptions());
    Creature* npc = nullptr;
    for (Creature* creature : creatures)
        if (creature->IsAlive() && creature->IsGossip() && bot->InSamePhase(creature) && !bot->IsValidAttackTarget(creature)
            && !creature->IsInCombat() && !creature->IsInEvadeMode() && creature->GetExactDist2d(x, y) <= POINT_NPC_RANGE
            && CreatureOffersStepOption(bot, creature, step) && (!npc || bot->GetDistance(creature) < bot->GetDistance(npc))
            && WalkableObjective(bot, state, creature))
            npc = creature;
    if (npc)
        state.PointGossipNpc = npc->GetGUID();
    return npc;
}

bool BotQuestMgr::CollectSummonCostAgain(Player* bot, State& state, BotGuideStep const& step, uint32 npcEntry, uint32 creature)
{
    constexpr uint32 MAX_ROUNDS = 5;
    if (!state.Route)
        return false;
    for (auto const& [itemId, fewest] : GossipItemCosts(npcEntry))
    {
        if (bot->HasItemCount(itemId, fewest))
            continue;
        uint32 row = state.Step;
        while (row > 0)
        {
            BotGuideStep const& candidate = state.Route->Steps[--row];
            if (candidate.QuestId != step.QuestId || candidate.ItemId != itemId || !IsCollectSourceItemStep(candidate))
                continue;
            if (state.SummonCostRoute != state.Route || state.SummonCostTalkRow != state.Step)
            {
                state.SummonCostRoute = state.Route;
                state.SummonCostTalkRow = state.Step;
                state.SummonCostRounds = 0;
            }
            uint32 const from = state.Step;
            uint32 const held = bot->GetItemCount(itemId);
            if (state.SummonCostRounds >= MAX_ROUNDS)
            {
                GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "summon_cost_cap").UInt("to_step", row)
                    .UInt("quest", step.QuestId).UInt("rewinds", state.SummonCostRounds).Emit();
                return false;
            }
            ++state.SummonCostRounds;
            state.SummonCostRow = row;
            MoveCursorBack(state, row);
            GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "summon_cost").UInt("to_step", row)
                .UInt("from_step", from).UInt("quest", step.QuestId).UInt("npc", npcEntry).UInt("creature", creature).UInt("item", itemId)
                .UInt("held", held).UInt("needed", SourceItemCollectCount(state.Route->Steps[row])).UInt("rewinds", state.SummonCostRounds).Emit();
            return true;
        }
    }
    return false;
}

bool BotQuestMgr::IsCollectingSummonCost(Player* bot, State const& state)
{
    if (!state.Route || state.SummonCostRoute != state.Route || state.SummonCostRow != state.Step || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[state.Step];
    return bot->GetQuestStatus(row.QuestId) == QUEST_STATUS_INCOMPLETE && !bot->HasItemCount(row.ItemId, SourceItemCollectCount(row), true);
}

void BotQuestMgr::MoveCursorBack(State& state, uint32 row)
{
    state.Step = row;
    state.EvWhy = "rewind";
    ResetStepInteraction(state);
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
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

bool BotQuestMgr::PickTalkStepGossipOption(Player* bot, State& state, BotGuideStep const& step)
{
    // A quest-less row only: a quest's row picks its option through CreditNpcGossipObjective, and a re-pick here each
    // retry would restart whatever the option starts (an escort, a scripted event) until the attempt cap.
    if (!bot || step.QuestId || !StepNamesGossipOption(step))
        return false;
    // An objective row naming no creature or object takes the option from a creature standing at its point.
    bool const atPointRow = !step.NpcId;
    if (atPointRow && (step.Action != BotGuideAction::Objective || step.GameObjectId))
        return false;
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    Creature* npc = atPointRow ? FindPointGossipNpc(bot, state, step)
        : bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !npc->IsAlive() || !bot->InSamePhase(npc) || bot->IsValidAttackTarget(npc) || !npc->IsGossip())
    {
        // The creature found at the point is lost: the row advances from where the bot stands, not walks back.
        if (atPointRow && !state.PointGossipNpc.IsEmpty())
        {
            Advance(bot, state);
            return true;
        }
        return false;
    }
    uint32 const npcEntry = npc->GetEntry();

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick the step's gossip option", "step gossip option " + std::to_string(step.GossipOptionId)
            + " / '" + step.GossipOptionText + "'");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // The client's sequence: CMSG_TALK_TO_GOSSIP, then the option of the menu the server sent this bot (its conditions
    // decide what is offered: 123176 only with 79573 rewarded).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    char const* pickedBy = "gossip_option_id";
    GossipMenuItem const* item = FindStepGossipOption(bot, step, &pickedBy);
    if (!item)
    {
        std::string offered;
        for (GossipMenuItem const& option : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            offered += (offered.empty() ? "" : ",") + std::to_string(option.GossipOptionID);
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, "not_offered").Str("kind", "step_option")
            .Int("gossip_option_id", step.GossipOptionId).UInt("menu", menuId).Str("offered", offered).Emit();
        bot->PlayerTalkClass->SendCloseGossip();
        if (atPointRow)
        {
            Advance(bot, state);
            return true;
        }
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const optionId = item->GossipOptionID;
    std::string const optionText = item->OptionText;
    uint32 const mapBefore = bot->GetMapId();

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npcEntry;

    InteractEv("gossip", bot, state, npcEntry, npc->GetGUID(), step.QuestId, "picked").Str("kind", "step_option")
        .Str("picked_by", pickedBy).Int("gossip_option_id", optionId).UInt("menu", menuId).Str("option_text", optionText)
        .UInt("map", mapBefore).Bool("teleporting", bot->IsBeingTeleported())
        .Emit();

    Advance(bot, state);

    // What the option did is done before the teleport it started lands: the intro skip rewards the Dalaran
    // introduction's quests, so the rows that serve them are passed here, in full, rather than read as a step on
    // their map (2731) that the landing would arm a trip to before the tick's bounded skip pass reaches them.
    uint32 skipped = 0;
    for (uint32 round = 0; round < 16; ++round)
    {
        uint32 const n = SkipSatisfiedSteps(bot, state, 64);
        skipped += n;
        if (!n)
            break;
    }
    if (skipped && state.Route)
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key).UInt("n", skipped)
            .UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("after", "step_gossip_option").Emit();
    return true;
}

bool BotQuestMgr::RideTaxiClick(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    // Only Zygor's `clicknpc` shape: a quest-less, gossip-less talk row. A talk row bound to a quest (a TALKTO credit) or
    // one whose order also accepts or turns in at the creature is an interaction with it, not a ride.
    if (step.QuestId || step.GossipOptionId || !step.GossipOptionText.empty())
        return false;
    {
        std::vector<BotGuideStep> const& rows = state.Route->Steps;
        auto interactsAtNpc = [&](BotGuideStep const& row)
        {
            return row.Action == BotGuideAction::Accept || row.Action == BotGuideAction::TurnIn;
        };
        for (uint32 i = state.Step; i > 0 && rows[i - 1].Order == step.Order; --i)
            if (interactsAtNpc(rows[i - 1]))
                return false;
        for (uint32 i = state.Step + 1; i < rows.size() && rows[i].Order == step.Order; ++i)
            if (interactsAtNpc(rows[i]))
                return false;
    }

    // The creature's spell click that sends a taxi, whatever conditions it carries (npc_spellclick_spells: 29501's 54575,
    // TaxiPath 1054 from Death's Breach up to Acherus; 29488's 54568, TaxiPath 1053 down).
    uint32 taxiSpell = 0;
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId))
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE); spell && spell->HasEffect(SPELL_EFFECT_SEND_TAXI))
        {
            taxiSpell = info.spellId;
            break;
        }
    if (!taxiSpell)
        return false;

    if (state.TaxiClickRoute != state.Route || state.TaxiClickStep != state.Step)
    {
        state.TaxiClickRoute = state.Route;
        state.TaxiClickStep = state.Step;
        state.TaxiClickTries = 0;
        state.TaxiClickMs = 0;
        state.TaxiClickFlown = false;
        state.TaxiHoldLogged = false;
    }

    // The flight this row started has landed (the step tick holds while the bot is on it, NoteTaxiFlight marks it).
    if (state.TaxiClickFlown && !bot->IsInFlight() && bot->m_taxi.empty())
    {
        InteractEv("click", bot, state, step.NpcId, ObjectGuid::Empty, state.CurrentQuest, "taxi_landed").UInt("spell", taxiSpell)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        state.EvDoneWhy = "taxi_landed";
        Advance(bot, state);
        return true;
    }

    // The bot is already on the flight's destination side (on Acherus, away from the arrival row's point).
    {
        float toNode = 0.0f, toClick = 0.0f;
        if (TaxiClickDestinationSide(bot, *state.Route, state.Step, toNode, toClick))
        {
            InteractEv("click", bot, state, step.NpcId, ObjectGuid::Empty, state.CurrentQuest, "taxi_destination_side").UInt("spell", taxiSpell)
                .Real("to_node", toNode).Real("to_click", toClick).Emit();
            BOT_QUEST_DIAG(bot, state, "taxi click row: bot on the destination side", Trinity::StringFormat("to_node {:.1f} to_click {:.1f}", toNode, toClick));
            state.EvDoneWhy = "taxi_destination_side";
            Advance(bot, state);
            return true;
        }
    }

    // The bot already stands where the flight lands (the arrival row after it, `Fly Up to Archerus |goto ... < 10 |noway`):
    // a resumed or re-staged row does not fly again.
    for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && state.Route->Steps[i].Order == step.Order; ++i)
        if (IsCompletableArrivalRow(state.Route->Steps[i]))
        {
            if (AtArrivalRowPoint(bot, state.Route->Steps[i]))
            {
                BOT_QUEST_DIAG(bot, state, "taxi click row: already on the arrival row's point", std::to_string(i));
                state.EvDoneWhy = "taxi_arrival_reached";
                Advance(bot, state);
                return true;
            }
            break;
        }

    constexpr uint32 TAXI_CLICK_MAX_TRIES = 3;
    constexpr uint32 TAXI_CLICK_RETRY_MS = 3000;
    if (state.TaxiClickTries >= TAXI_CLICK_MAX_TRIES)
    {
        BOT_QUEST_DIAG(bot, state, "taxi click row: no flight after " + std::to_string(TAXI_CLICK_MAX_TRIES) + " clicks on NPC "
            + std::to_string(step.NpcId));
        return false;
    }

    // The nearest one this bot can click (its npcflag set, the click's conditions met: 29501's "only for DKs").
    std::list<Creature*> all;
    bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* npc = nullptr;
    SpellClickInfo const* click = nullptr;
    for (Creature* c : all)
    {
        if (!c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->InSamePhase(c) || bot->IsValidAttackTarget(c))
            continue;
        SpellClickInfo const* fits = nullptr;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.spellId == taxiSpell && info.IsFitToRequirements(bot, c)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                fits = &info;
        if (fits && (!npc || bot->GetExactDist(c) < bot->GetExactDist(npc)))
        {
            npc = c;
            click = fits;
        }
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "taxi click row: no " + std::to_string(step.NpcId) + " this bot can click in range");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry()) + ") to ride its taxi");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.TaxiClickMs && getMSTimeDiff(state.TaxiClickMs, now) < TAXI_CLICK_RETRY_MS)
        return true;    // the click's flight starts on a later tick
    if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle() || bot->IsInCombat())
        return true;
    if (HoldForLanding(bot, state))
        return true;
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    bot->StopMoving();
    state.HasMoveTarget = false;
    state.TaxiClickMs = now;
    ++state.TaxiClickTries;
    // The client's right-click: CMSG_SPELL_CLICK -> Unit::HandleSpellClick -> the SEND_TAXI effect's ActivateTaxiPathTo.
    bool const handled = npc->HandleSpellClick(bot, -1, click->spellId, TRIGGERED_NONE, click);
    // A handled click credits a talk-to objective naming the creature, as the core's loop does.
    if (handled)
        bot->TalkedToCreature(npc->GetEntry(), npc->GetGUID());
    if (npc->IsAIEnabled())
        npc->AI()->OnSpellClick(bot, handled);
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("click", bot, state, npc->GetEntry(), npc->GetGUID(), state.CurrentQuest, handled ? "clicked" : "refused")
        .Str("kind", "spell_click_taxi").UInt("spell", taxiSpell).UInt("try", state.TaxiClickTries)
        .Bool("in_flight", bot->IsInFlight()).Emit();
    if (bot->IsInFlight())
        state.TaxiClickFlown = true;
    return true;
}

bool BotQuestMgr::ChooseChromieTimeline(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId)
        return false;

    int32 const record = sBotMgr->GetChromieTimePolicyExpansion();
    if (!record)
    {
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: Bot.ChromieTime.Expansion is off, no timeline to pick");
        return false;
    }
    // Already in a timeline: the step's jumps dispatch on it.
    if (bot->m_activePlayerData->UiChromieTimeExpansionID != 0)
        return false;
    // Out of attempts with no timeline: none of the step's jumps can fire and the guide's next section is another
    // timeline's, so the bot stops here rather than walking on.
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        FailStep(bot, state, 0, STOP_CHROMIE_TIME_CHOICE, "Chromie (" + std::to_string(step.NpcId) + ") did not take the "
            + std::to_string(record) + " timeline selection after " + std::to_string(state.PaidGossipAttempts) + " attempt(s)");
        return true;
    }

    Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (!npc || !bot->InSamePhase(npc))
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "Chromie Time choice: walking to the step point of NPC " + std::to_string(step.NpcId));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: no live NPC " + std::to_string(step.NpcId) + " in range of the step point");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "Chromie Time choice: walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry()) + ")");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    // The client's sequence: open the gossip (CMSG_TALK_TO_GOSSIP), pick "Select a timeline" from the menu the bot was
    // offered (CMSG_GOSSIP_SELECT_OPTION: Player::OnGossipSelect opens the ChromieTime interaction for a ChromieTimeNpc
    // option), then answer the picker with the timeline (CMSG_CHROMIE_TIME_SELECT_EXPANSION's validation and calls).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* item = FindStepGossipOption(bot, step);
    if (!item || item->OptionNpc != GossipOptionNpc::ChromieTimeNpc)
    {
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), 0, "no_option").Str("kind", "chromie_time")
            .Int("gossip_option_id", step.GossipOptionId).UInt("menu", menuId)
            .UInt("options", bot->PlayerTalkClass->GetGossipMenu().GetMenuItemCount()).Emit();
        bot->PlayerTalkClass->SendCloseGossip();
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap
    }

    int32 const optionId = item->GossipOptionID;
    std::string const optionText = item->OptionText;
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), 0, "picked").Str("kind", "chromie_time")
        .Int("gossip_option_id", optionId).UInt("menu", menuId).Str("option_text", optionText).Emit();

    ChromieTimeSelectResult const result = bot->SelectChromieTimeExpansion(npc->GetGUID(), record);
    UIChromieTimeExpansionInfoEntry const* entry = sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(record));
    BotEvent("Guide", "selection", "chromie").Bot(bot).Str("what", result == ChromieTimeSelectResult::Ok ? "chosen" : "choice_refused")
        .Int("record", record).Str("era", entry ? Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)) : "")
        .Str("result", Player::GetChromieTimeSelectResultName(result)).UInt("npc", npc->GetEntry()).UInt("level", uint32(bot->GetLevel()))
        .Int("timeline", int32(bot->m_activePlayerData->UiChromieTimeExpansionID)).Emit();
    bot->PlayerTalkClass->SendCloseGossip();

    if (result != ChromieTimeSelectResult::Ok)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    Advance(bot, state);
    return true;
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

void BotQuestMgr::EngageObjectiveCreature(Player* bot, State& state, Creature* target, uint32 questId,
    uint32 itemId, bool isKillObjective)
{
    float const distance = bot->GetDistance(target);

    // Long approach: walk it as a point move, the way every guide step travels.
    // The chase generator is only reliable over a short distance. A ranged posture engages as soon as it is inside its stand-off (and
    // the mob is in sight), not at the melee walker's 30 yd.
    float const engageStandOff = BotAI::ResolveEngageStandOff(bot);
    float const approachRange = (engageStandOff > BOT_APPROACH_RANGE && bot->IsWithinLOSInMap(target))
        ? engageStandOff : BOT_APPROACH_RANGE;
    if (distance > approachRange)
    {
        uint32 const now = getMSTime();
        state.EngageStallTarget.Clear();

        // A rejected spline (a path much longer than the straight line) installs
        // the point generator without starting it, and MoveTo's de-duplication
        // would then skip every retry: the bot stands still while its target
        // stays 150 yd away. Re-issue the move when the distance has not shrunk
        // since the previous attempt, throttled so a permanently unreachable
        // target cannot flood the movement log.
        if (state.ApproachTarget == target->GetGUID()
            && distance >= state.ApproachDistance - 1.0f
            && now - state.ApproachRetryMs >= BOT_APPROACH_RETRY_MS)
        {
            state.HasMoveTarget = false;
            state.ApproachRetryMs = now;
        }

        state.ApproachTarget = target->GetGUID();
        state.ApproachDistance = distance;

        BOT_QUEST_DIAG(bot, state, std::string("walking to '") + target->GetName() + "' (entry "
            + std::to_string(target->GetEntry()) + ")"
            + (isKillObjective ? std::string() : (" to loot item " + std::to_string(itemId)))
            + " before engaging", std::to_string(uint32(distance)) + " yd away");
        if (state.Route && state.Step < state.Route->Steps.size()
            && (state.Route->Steps[state.Step].Action == BotGuideAction::Kill
                || state.Route->Steps[state.Step].Action == BotGuideAction::Mob))
            BeginTravelPhase(state, now);
        state.RestExit = "approach";
        MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    state.ApproachTarget.Clear();

    if (bot->GetVictim() != target)
    {
        // `GetLevel()` is the spawn's own level (the shared health pool's), while
        // `GetLevelForTarget(bot)` is the level this bot's client is shown and the one the core
        // uses for the bot's combat, XP and aggro: with per-viewer content tuning the two differ,
        // so a diagnostic prints both.
        uint32 const spawnLevel = uint32(target->GetLevel());
        uint32 const botLevelForTarget = uint32(target->GetLevelForTarget(bot));

        // The target layer passes the quest only for one of its objectives: an attacker or a creature in the way
        // is fought with no quest and is not an objective.
        if (isKillObjective)
            BotEvent("Combat", "target", "attack").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("name", target->GetName())
                .UInt("entry", target->GetEntry()).Str("guid", target->GetGUID().ToString()).UInt("level", spawnLevel)
                .UInt("level_for_bot", botLevelForTarget).UInt("bot_level", uint32(bot->GetLevel())).Real("bot_hp", bot->GetHealthPct())
                .Bool("objective", questId != 0).Emit();
        else
            BotEvent("Combat", "target", "attack").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("name", target->GetName())
                .UInt("entry", target->GetEntry()).Str("guid", target->GetGUID().ToString()).UInt("level", spawnLevel)
                .UInt("level_for_bot", botLevelForTarget).UInt("bot_level", uint32(bot->GetLevel())).Real("bot_hp", bot->GetHealthPct())
                .Bool("objective", false).UInt("item", itemId).UInt("quest", questId).Emit();

        // A mounted player cannot start an attack at all: `Unit::Attack` returns
        // false while `IsMounted()` ("player cannot attack in mount state"), and
        // the travel layer keeps a questing bot mounted - the mount aura is even
        // persisted (`character_aura` -> spell 458), so a bot that logged out
        // mounted logs back in mounted. Without a dismount, a mounted bot logs
        // `attacking '<mob>'` on every action tick but never grows a victim. The client
        // dismounts when the player attacks.
        // (`BotAI::EngageTarget` dismounts.) A ranged posture
        // opens from its spells' range instead of walking into melee first.
        BotAI::EngageTarget(bot, target, MoveOwner::Assist, "quest_engage");
    }

    if (!isKillObjective)
    {
        // Item objectives are credited by looting the drop, so the useful
        // progress signal is the quest's objective total, not a kill count.
        BOT_QUEST_DIAG(bot, state, "hunting '" + target->GetName() + "' (entry " + std::to_string(target->GetEntry())
            + ") for item " + std::to_string(itemId) + " of quest " + std::to_string(questId),
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId)));
    }
    // Killing a creature that is not one of the quest's kill objectives earns no
    // credit, so it is reported. A creature whose template names an
    // objective in `KillCredit1`/`KillCredit2` *does* credit it, so it is not reported.
    else if (questId && !IsQuestObjectiveCreature(questId, target->GetEntry())
        && !CreatureCreditsKillObjective(questId, target->GetEntry()))
        BOT_QUEST_DIAG(bot, state, "'" + target->GetName() + "' (entry " + std::to_string(target->GetEntry())
            + ") is not a kill objective of quest " + std::to_string(questId));

    // Log the quest's objective total whenever it changes, so it is obvious
    // whether the kills are actually crediting anything.
    else if (questId)
        BOT_QUEST_DIAG(bot, state, "objective progress " + std::to_string(GetQuestObjectiveTotal(bot, questId))
            + " for quest " + std::to_string(questId) + " (killing entry "
            + std::to_string(target->GetEntry()) + ")");

    // Auto-attack only swings inside a 120-degree frontal arc, and MoveChase
    // only turns the bot while it is moving, so keep facing the target.
    BotAI::FaceForAction(bot, target);

    // a ranged posture's reach is its stand-off, not melee's.
    float const standOff = BotAI::ResolveEngageStandOff(bot);
    bool const chasing = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    if (bot->GetDistance(target) > (standOff > 0.0f ? standOff : BOT_KILL_RANGE) && !chasing)
        BotAI::ChaseForEngage(bot, target, standOff, MoveOwner::Assist, "quest_chase");
    // The chase generator does test line of sight (`PositionOkay`), but only when
    // the target moves or while its own spline runs: a caster whose path ended in
    // range behind a wall of an idle mob stays parked there and never casts. A
    // fresh chase out of sight walks toward the mob until it is in sight (the
    // generator's own "too far/too close" branch with LOS in its arrival test).
    else if (standOff > 0.0f && chasing && !bot->HasUnitState(UNIT_STATE_CHASE_MOVE)
        && !bot->IsWithinLOSInMap(target))
        BotAI::ChaseForEngage(bot, target, standOff, MoveOwner::Assist, "quest_chase");

    // A ranged posture parked in its stand-off whose spells never start the fight (each one refused: a form, the
    // mana, a lockout) walks in and swings, as a player whose spells fail does; the chase above only closes to the
    // stand-off and would leave it standing there.
    if (standOff > 0.0f && bot->GetVictim() == target && !bot->IsInCombatWith(target))
    {
        uint32 const now = getMSTime();
        if (state.EngageStallTarget != target->GetGUID())
        {
            state.EngageStallTarget = target->GetGUID();
            state.EngageStallSinceMs = now;
            state.EngageStallClosed = false;
        }
        else if (!state.EngageStallClosed && !bot->HasUnitState(UNIT_STATE_CASTING) && now - state.EngageStallSinceMs >= BOT_ENGAGE_STALL_MS)
        {
            state.EngageStallClosed = true;
            BotEvent("Combat", "target", "engage_stall").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "close")
                .Str("name", target->GetName()).UInt("entry", target->GetEntry()).Real("distance", distance).Real("stand_off", standOff)
                .UInt("ms", now - state.EngageStallSinceMs).UInt("form", uint32(bot->GetShapeshiftForm()))
                .Real("mana_pct", bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f).Emit();
            BotAI::ChaseForEngage(bot, target, 0.0f, MoveOwner::Assist, "quest_chase");
        }
    }
    else if (bot->IsInCombatWith(target))
        state.EngageStallTarget.Clear();
}

void BotQuestMgr::CollectStickyEntries(Player* bot, State const& state, BotGuideStep const& step, std::vector<uint32>& out) const
{
    // Zygor shows a `stickystart "L"` window's step beside every step it covers (Parser.lua:2077-2085,
    // ZygorGuidesViewer.lua:2554-2573): a player kills those quest mobs on the way to the current
    // objective instead of making a second trip. The kill rows of those steps whose objective is
    // still open are the kill list; the target layer fights them as objectives within
    // `Bot.Questing.StickyKillRadius`.
    out.clear();
    if (step.StickyOrders.empty() || !state.Route)
        return;

    // The objective a sticky kill row serves is still open (Zygor's `|q q/n`, 1-based).
    auto const objectiveOpen = [bot](uint32 questId, int32 index)
    {
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;
        QuestObjective const* guideObjective = GetGuideQuestObjective(quest, index);
        if (!guideObjective)
            return true;
        QuestObjective const& objective = *guideObjective;
        // An objective with no storage slot (progress bar, reputation, ...) has no data to read
        // (the read logs a core ERROR and returns 0): ask the core whether it is complete instead.
        if (objective.StorageIndex < 0)
            return !bot->IsQuestObjectiveComplete(questId, objective.ID);
        return bot->GetQuestObjectiveData(objective) < objective.Amount;
    };

    for (BotGuideStep const& row : state.Route->Steps)
    {
        if (row.Action != BotGuideAction::Kill && row.Action != BotGuideAction::Mob)
            continue;
        if (std::find(step.StickyOrders.begin(), step.StickyOrders.end(), row.Order) == step.StickyOrders.end())
            continue;
        if (!objectiveOpen(row.QuestId, row.ObjectiveIndex))
            continue;
        std::vector<uint32> rowEntries = row.NpcEntries();
        if (rowEntries.empty())
            rowEntries = GetQuestKillTargets(bot, row.QuestId);
        for (uint32 entry : rowEntries)
            if (std::find(out.begin(), out.end(), entry) == out.end())
                out.push_back(entry);
    }
}

void BotQuestMgr::DoKill(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const questId = ResolveStepQuest(state, step);

    if (questId)
    {
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        {
            // Conditional variant that is not on this bot's quest log.
            BOT_QUEST_DIAG(bot, state, std::string("kill step's quest is not in the log (")
                + QuestStatusName(status) + ")");
            ForgetObjectiveRow(state);
            Advance(bot, state);
            return;
        }

        if (status == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            ForgetObjectiveRow(state);
            Advance(bot, state);
            return;
        }

        // The row's own objective is a credit entry nothing spawns or gives a kill for: a priced gossip option credits it,
        // and the quest's other such objectives with it, so it is paid for before the row's own count ends the row;
        // else a creature near the row's point whose gossip hello gives that credit is greeted, retried a few times
        // while it credits nothing; else a spawned object whose use spell gives that credit is used at the row's point.
        // A still open credit entry that a spell click gives, with no other creature to kill for it and no attackable
        // creature of its own near, is clicked; a spawned creature of the entry itself does not make it a hunt, and in a
        // fight the row waits for the click.
        if (step.QuestId == questId && step.ObjectiveIndex >= 1)
            if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId))
                if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                    if (own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0)
                    {
                        uint32 const entry = uint32(own->ObjectID);
                        // A sticky row is not waited on: an objective nothing can be killed for is left to the later
                        // row that names it, once no creature near the row's own point gives the credit by its gossip
                        // hello (the later row's point is another source's).
                        if (step.Sticky && !step.Bound && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob)
                            && !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty()
                            && !IsGuideQuestObjectiveDone(bot, questId, *own) && state.Route
                            && LaterRowHoldsObjective(*state.Route, state.Step, step))
                        {
                            if (!bot->IsInCombat() && !state.ObjectiveCreditStalled
                                && CreditGossipHelloRowObjective(bot, state, step, /*forgetRow*/ true))
                                return;
                            state.EvDoneWhy = "sticky_left_to_later_row";
                            ForgetObjectiveRow(state);
                            Advance(bot, state);
                            return;
                        }

                        if (!bot->IsInCombat() && !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty()
                            && (CreditGossipObjective(bot, state, step)
                                || (!state.ObjectiveCreditStalled
                                    && CreditGossipHelloRowObjective(bot, state, step, /*forgetRow*/ true))
                                || ((SpawnedGameObjectSpellCredits(entry) || !ScriptCountedOptionalCredits(bot, step).empty())
                                    && CreditGameObjectDeliveredObjective(bot, state, step))))
                            return;

                        if (!IsGuideQuestObjectiveDone(bot, questId, *own) && SpellClickIsTheCredit(entry)
                            && std::ranges::none_of(CreaturesOfEntries(bot, { entry }, BOT_CREATURE_SEARCH_RANGE),
                                [bot](Creature const* creature) { return bot->IsValidAttackTarget(creature); }))
                        {
                            if (bot->IsInCombat())
                            {
                                if (CreatureEntryIsSpawned(entry))
                                    return;
                            }
                            else if (CreditSpellClickObjective(bot, state, step))
                                return;
                        }
                    }

        // The row's own objective (Zygor's 1-based `|q q/n`) is full while the quest's others are not: the row is done
        // (14382: "kill Captain Anson |q 14382/1" on one ship, then a second catapult to Captain Morris |q 14382/2 on the
        // other). Held, the bot waits at the dead creature's spawn for its respawn (7200 s) instead.
        if (StepOwnObjectiveFull(bot, step, questId))
        {
            if (FightBoundOpenObjective(bot, state, step))
                return;
            StopCombat(bot, state);
            BOT_QUEST_DIAG(bot, state, "objective " + std::to_string(step.ObjectiveIndex) + " of quest "
                + std::to_string(questId) + " is full; the row is done");
            ForgetObjectiveRow(state);
            Advance(bot, state);
            return;
        }

        // An extra action button the bot holds (an OVERRIDE_SPELLS aura's spell) whose spell chain credits an open kill
        // objective of the row's quest is pressed instead of fighting the creature, and before the row is judged to have
        // no source for its credit.
        if (step.QuestId == questId && CastOverrideSpellForObjective(bot, state, step))
            return;

        // The row's own objective counts a creature nothing in the world data spawns or credits.
        if (step.QuestId == questId && SkipUnspawnedKillObjective(bot, state, step))
            return;

        // The row's own objective is sequenced behind an open objective credited by entering a spawned areatrigger:
        // the bot enters it before it fights, since a kill before that credit credits nothing.
        if (step.QuestId == questId && EnterSequenceAreaTrigger(bot, state, step))
            return;

        // The group's corpse-use row (its item is used beside the kills' corpses): a fresh corpse near and nothing on
        // the bot hands the cursor to it before the next pull.
        if (step.Bound && !bot->IsInCombat())
        {
            uint32 useQuest = 0;
            Item* useItem = nullptr;
            uint32 useSpell = 0;
            float useRadius = 0.0f;
            uint32 const useRow = CorpseUseRow(bot, state, state.Step, useQuest, useItem, useSpell, useRadius);
            if (useRow != UINT32_MAX && FindUnusedCorpse(bot, state, CorpseUseKillEntries(bot, state, useRow)))
            {
                uint32 first = 0, end = 0;
                BoundGroupRange(state, state.Step, first, end);
                for (uint32 n = end - first; n > 0 && state.Step != useRow; --n)
                {
                    uint32 const before = state.Step;
                    NextBoundRow(bot, state);
                    if (state.Step == before)
                        break;
                }
                if (state.Step == useRow)
                    return;
            }
        }

        if (step.QuestId == questId && SummonByTalk(bot, state, step))
            return;

        // The row's own objective is an ITEM that no creature or gameobject loots and no gold vendor sells: killing
        // the named creatures can never credit it, so the row stops with `no_drop_source` instead of fighting on.
        if (step.QuestId == questId && step.ObjectiveIndex >= 1)
            if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId))
                if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                    if (own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0
                        && bot->GetQuestObjectiveData(*own) < own->Amount)
                    {
                        uint32 const itemId = uint32(own->ObjectID);
                        if (GetItemSourceCreatures(itemId).empty() && GetItemSourceGameObjects(itemId).empty()
                            && GetItemSpellClickCreatures(itemId).empty() && GetItemGoldVendors(itemId).empty())
                        {
                            std::string const detail = DescribeMissingDropSource(itemId);
                            RecordProblem(bot, state, questId, PROBLEM_NO_DROP_SOURCE, detail);
                            FailStep(bot, state, questId, PROBLEM_NO_DROP_SOURCE,
                                "nothing in this world loots item " + std::to_string(itemId) + ": " + detail);
                            return;
                        }
                    }
    }

    // Zygor's *counted-kill* form names no creature at all ("#16# Skullsplitter Trolls
    // |q 26779/1", "#5# Shadowmaw Panthers |q 192/1"): the target then has to come
    // from the quest's own kill objective - which is frequently a credit entry the
    // world never spawns (43024, 43754, 44032) whose credit arrives with the death of
    // the creatures that name it (GetKillCreditCreatures). Without this the step is
    // a no-op ("kill step without a creature id") that advances where the bot
    // stands, so the quest stalls until the route gives up on it (`objective_no_credit`).
    // A target line naming several `##ids` (`kill Unworthy Initiate##29565, Unworthy
    // Initiate##29567`) hunts every one of them, not only the first.
    std::vector<uint32> candidates = step.NpcEntries();
    if (candidates.empty() && questId)
    {
        candidates = GetQuestKillTargets(bot, questId);
        // A row naming its creature by name only hunts the quest's kill targets of that name when any carries it.
        if (!step.NpcName.empty())
        {
            std::vector<uint32> named;
            for (uint32 entry : candidates)
                if (CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(entry))
                    if (info->Name == step.NpcName)
                        named.push_back(entry);
            if (!named.empty())
                candidates = std::move(named);
        }
    }
    // A row naming its creatures also fights its open objective's own creature and the creatures its step's other
    // kill rows name for that objective: the bound row a cursor holds on is one of several lines of one objective.
    else if (!candidates.empty())
    {
        std::vector<uint32> objectiveEntries;
        StepKillObjectiveEntries(bot, state, step, objectiveEntries);
        for (uint32 entry : objectiveEntries)
            if (std::find(candidates.begin(), candidates.end(), entry) == candidates.end())
                candidates.push_back(entry);
    }
    // A row whose objective is a progress bar (or a part of one) hunts every creature that fills the bar, after the
    // ones it names: the bar takes any mix of them, and the named camp alone can be a few slow respawns.
    if (questId && step.QuestId == questId && step.ObjectiveIndex >= 1)
        if (Quest const* const barQuest = sObjectMgr->GetQuestTemplate(questId))
            AddProgressBarKillTargets(bot, questId, GetGuideQuestObjective(barQuest, step.ObjectiveIndex), candidates);
    // A creature above the bot by more than the level delta is not hunted while one within it credits the same step.
    DropKillTargetsAboveBot(bot, candidates);
    // A creature that beat the bot repeatedly is left for the others that credit the same objective.
    DropOutmatchedTargets(state, questId, candidates);

    bool helloGated = false;
    std::vector<ObjectGuid> guardGuids;
    state.GuardedHello.Clear();
    // A friendly creature whose SmartAI gossip hello credits an open MONSTER objective is the step's target while its
    // hello credits this bot (its conditions met, such as a key the hello needs in the bags) and no threat's aggro
    // reach covers it: the step frees it before it hunts anything else. While its
    // conditions are not met, or while the camp around the nearest one still stands, it is no candidate and the step
    // hunts the row's other creatures (the key's droppers, its guards), nearest first. A row left with no other
    // creature hunts the guards the bot may fight, and with none of those walks up to the guarded creature itself.
    if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* const helloQuest = sObjectMgr->GetQuestTemplate(questId))
        {
            std::vector<uint32> helloNow;
            std::vector<uint32> helloLater;
            std::vector<uint32> guardedEntries;
            std::vector<Creature*> guardedHello;
            std::vector<Creature*> const nearestHello = NearestOfEachEntry(bot, candidates, BOT_CREATURE_SEARCH_RANGE, true);
            for (std::size_t i = 0; i < candidates.size(); ++i)
            {
                uint32 const entry = candidates[i];
                Creature* const creature = nearestHello[i];
                if (!creature || bot->IsValidAttackTarget(creature))
                    continue;
                bool credits = false;
                bool gated = false;
                for (QuestObjective const& objective : helloQuest->Objectives)
                {
                    if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
                        || bot->IsQuestObjectiveComplete(questId, objective.ID)
                        || !GossipHelloCreditsEntry(entry, uint32(objective.ObjectID)))
                        continue;
                    if (GossipHelloCreditsEntry(entry, uint32(objective.ObjectID), bot, creature))
                        credits = true;
                    else
                        gated = true;
                }
                std::vector<Creature*> const guards = credits ? HelloTargetGuards(bot, creature) : std::vector<Creature*>();
                if (credits && guards.empty())
                    helloNow.push_back(entry);
                else if (credits || gated)
                    helloLater.push_back(entry);
                if (!guards.empty())
                {
                    guardedEntries.push_back(entry);
                    guardedHello.push_back(creature);
                }
            }
            helloGated = !helloLater.empty() && helloNow.empty();
            if (!helloNow.empty())
                candidates = std::move(helloNow);
            else
                std::erase_if(candidates, [&helloLater](uint32 entry)
                {
                    return std::find(helloLater.begin(), helloLater.end(), entry) != helloLater.end();
                });
            if (candidates.empty() && !guardedEntries.empty())
            {
                std::vector<uint32> guardEntries;
                std::size_t const nearest = std::size_t(std::ranges::min_element(guardedHello, {},
                    [bot](Creature const* creature) { return bot->GetDistance(creature); }) - guardedHello.begin());
                for (Creature* const guard : FightableHelloGuards(bot, state, guardedHello[nearest]))
                {
                    guardGuids.push_back(guard->GetGUID());
                    if (std::ranges::find(guardEntries, guard->GetEntry()) == guardEntries.end())
                        guardEntries.push_back(guard->GetEntry());
                }
                std::ranges::sort(guardEntries);
                bool const fightGuards = !guardEntries.empty();
                std::string guardNames;
                for (uint32 entry : guardEntries)
                    guardNames += (guardNames.empty() ? "" : ", ") + std::to_string(entry);
                BOT_QUEST_DIAG(bot, state, "hello-credit creature " + std::to_string(guardedEntries[nearest])
                    + " stands in a threat's aggro reach; " + (fightGuards ? "fighting its guards first (" + guardNames + ")"
                        : std::string("no guard is the bot's to fight, walking up to it")));
                if (fightGuards)
                {
                    state.GuardedHello = guardedHello[nearest]->GetGUID();
                    state.GuardedHelloStep = state.Step;
                    state.GuardedHelloRoute = state.Route;
                }
                candidates = fightGuards ? std::move(guardEntries) : std::move(guardedEntries);
            }
        }

    // A quest completed by its own event (QUEST_FLAGS_COMPLETION_EVENT) whose accept
    // spell is still running on the bot: the spell is the event - "survive for 2 minutes"
    // (14154's 68218 triggers the QUEST_COMPLETE spell 66915 when its aura ticks) - so the
    // step holds where the guide stands it and lets the aura finish, fighting whatever
    // comes at it, instead of failing for want of a creature to kill.
    if (candidates.empty() && questId)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
        if (quest && quest->HasFlag(QUEST_FLAGS_COMPLETION_EVENT) && quest->GetSrcSpell()
            && bot->HasAura(quest->GetSrcSpell()))
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && (DryStandPoint(bot, state, x, y, z), true) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                WalkToTarget(bot, state, x, y, z);
                return;
            }
            BOT_QUEST_DIAG(bot, state, "waiting for quest " + std::to_string(questId)
                + "'s completion event (its accept spell " + std::to_string(quest->GetSrcSpell()) + " is running)");
            return;
        }
    }

    // A row naming no creature on a quest whose open objective is an ITEM ("Kill Windyfin enemies around this area"
    // beside "collect 15 Wind-Infused Shell##191546 |q 66106/1"): its creatures are the item's droppers, so the row
    // hunts them and the loot pass picks the item up. The item is the row's own objective when that is an item, else
    // the quest's first open item objective; a bound row holds until that objective is full.
    if (candidates.empty() && questId && step.NpcEntries().empty())
    {
        uint32 dropItemId = 0;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
        QuestObjective const* const own = quest && step.QuestId == questId && step.ObjectiveIndex >= 1
            ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (own && own->Type == QUEST_OBJECTIVE_ITEM && bot->GetQuestObjectiveData(*own) < own->Amount)
            dropItemId = uint32(own->ObjectID);
        else if (!own || own->Type == QUEST_OBJECTIVE_ITEM || helloGated)
            FindIncompleteItemObjective(bot, questId, dropItemId);

        if (dropItemId)
        {
            candidates = GetItemSourceCreatures(dropItemId);
            std::stable_sort(candidates.begin(), candidates.end(), [](uint32 left, uint32 right)
            {
                return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
            });
        }
    }

    // A row naming no creature beside its group's corpse-use row: the creatures whose corpses that row's item works on.
    if (candidates.empty() && questId && step.Bound && step.NpcEntries().empty())
    {
        uint32 useQuest = 0;
        Item* useItem = nullptr;
        uint32 useSpell = 0;
        float useRadius = 0.0f;
        uint32 const useRow = CorpseUseRow(bot, state, state.Step, useQuest, useItem, useSpell, useRadius);
        if (useRow != UINT32_MAX && useQuest == questId)
        {
            candidates = CorpseUseKillEntries(bot, state, useRow);
            std::vector<Creature*> const nearestCorpse = NearestOfEachEntry(bot, candidates, BOT_CREATURE_SEARCH_RANGE, true);
            std::vector<uint32> seen;
            for (std::size_t i = 0; i < candidates.size(); ++i)
                if (nearestCorpse[i])
                    seen.push_back(candidates[i]);
            candidates = std::move(seen);
        }
    }

    // Creatures a vehicle event summons have no spawn and exist only while the bot rides it: with none alive in the
    // search, a bot off the quest's vehicle boards it again. A creature with spawns is waited for as usual.
    if (questId && !bot->GetVehicle()
        && std::all_of(candidates.begin(), candidates.end(), [](uint32 entry) { return GetCreatureSpawnPoints(entry).empty(); }))
    {
        std::vector<Creature*> const near = CreaturesOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE);
        if (std::none_of(near.begin(), near.end(), [](Creature const* creature) { return creature->IsAlive(); })
            && ReboardQuestVehicle(bot, state, step, questId))
            return;
    }

    // A row whose objective is a progress bar (or a part of one) with no creature of it to fight near: a creature
    // whose spell click credits an open part is clicked. When the bar's creatures have no spawn and nothing is there to
    // act on just now, the row waits at its point for its sources to come back, within its interaction budget.
    if (questId && step.QuestId == questId && step.ObjectiveIndex >= 1)
        if (Quest const* const barQuest = sObjectMgr->GetQuestTemplate(questId))
            if (QuestObjective const* const own = GetGuideQuestObjective(barQuest, step.ObjectiveIndex);
                own && (own->Type == QUEST_OBJECTIVE_PROGRESS_BAR || (own->Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
                && std::ranges::none_of(CreaturesOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE), [&](Creature* creature)
                    { return BotTargetMgr::IsFightable(bot, creature, &state.LayerHints.EventActors, &candidates); }))
            {
                if (!bot->IsInCombat() && CreditSpellClickObjective(bot, state, step))
                    return;
                if (std::ranges::all_of(candidates, [](uint32 entry) { return GetCreatureSpawnPoints(entry).empty(); })
                    && WorldHasBarPartSource(bot, questId))
                {
                    // A fight is one the bar's source started, or in its way: it is fought where the bot stands.
                    if (bot->IsInCombat())
                        return;
                    if (step.Sticky)
                    {
                        HoldBoundRow(bot, state, step, questId, 0, /*walkToPoint*/ true);
                        return;
                    }
                    // The point may lie under other ground: its floor nearest the bot's height, not the top one.
                    float x = 0.0f, y = 0.0f, z = 0.0f, floor = 0.0f;
                    if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
                    {
                        if (sBotGuideMgr->NearestFloorAt(bot, x, y, bot->GetPositionZ(), floor))
                            z = floor;
                        DryStandPoint(bot, state, x, y, z);
                        if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                        {
                            WalkToTarget(bot, state, x, y, z);
                            return;
                        }
                    }
                    BOT_QUEST_DIAG(bot, state, "waiting for a source of quest " + std::to_string(questId) + "'s progress bar");
                    return;
                }
            }

    if (candidates.empty() && step.Bound && questId)
    {
        // A bound kill row whose credit no spawned creature's death gives (79202's 'Earthen in Combat', credited by a
        // sparring NPC at low health): its group's other rows start the fight (a gossip option), and the target layer
        // fights whatever then attacks the bot. The row holds instead of stopping the bot, as a row with no living
        // target does.
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        if (end - first > 1)
        {
            BOT_QUEST_DIAG(bot, state, "bound kill row: no spawned creature's death credits quest " + std::to_string(questId)
                + "; the group's other rows and the target layer act");
            HoldBoundRow(bot, state, step, questId, 0, /*walkToPoint*/ true);
            return;
        }

        // A row alone in its group whose own objective counts a hostile creature with no spawn: a script summons it
        // (an event an earlier row started). It is the row's target once it appears; until then the row waits at its
        // point, within its interaction budget, and the target layer fights whatever attacks the bot.
        Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
        QuestObjective const* const own = quest && step.QuestId == questId && step.ObjectiveIndex >= 1
            ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && !CreatureEntryIsSpawned(uint32(own->ObjectID)))
            if (CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(uint32(own->ObjectID)))
            {
                FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
                FactionTemplateEntry const* const theirs = sFactionTemplateStore.LookupEntry(info->faction);
                if (mine && theirs && theirs->IsHostileTo(mine)
                    && !(info->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE)))
                    candidates.push_back(info->Entry);
            }
    }

    if (candidates.empty())
    {
        // No explicit creature id and nothing in the quest's objectives the world can
        // spawn: nothing to do, exactly as before.
        BOT_QUEST_DIAG(bot, state, questId
            ? ("kill step without a creature id (no spawned creature credits quest "
                + std::to_string(questId) + "'s remaining kill objective)")
            : "kill step without a creature id");
        FailStep(bot, state, questId, STOP_KILL_NO_TARGET, questId
            ? "no spawned creature credits quest " + std::to_string(questId) + "'s remaining kill objective"
            : std::string("the kill step names no creature and no quest"));
        return;
    }

    // The target layer fights the step's objectives - it is told them here and engages
    // them on its own decision, after whatever is attacking the bot or standing in its way. What
    // is left to the step is what the layer cannot fight: an interaction-only objective, one that
    // is not the bot's to take yet, and the walk to where the objectives are.
    if (HandObjectivesToLayer(bot, state, candidates, questId, 0))
        return;

    // The nearest one the bot may fight is the one to walk to; only without one is a busy or
    // interaction-only objective the step's business.
    Creature* target = nullptr;
    {
        float best = 0.0f;
        for (Creature* creature : CreaturesOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE))
            if (BotTargetMgr::IsFightable(bot, creature, &state.LayerHints.EventActors, &candidates)
                && (guardGuids.empty() || std::ranges::find(guardGuids, creature->GetGUID()) != guardGuids.end())
                && (!target || bot->GetDistance(creature) < best)
                && WalkableObjective(bot, state, creature))
            {
                target = creature;
                best = bot->GetDistance(creature);
            }
    }
    if (!target)
    {
        // A busy or interaction-only objective: the nearest live one the step may walk to.
        float best = 0.0f;
        for (Creature* creature : CreaturesOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE))
            if (creature->IsAlive() && creature->IsInWorld() && (!target || bot->GetDistance(creature) < best)
                && (guardGuids.empty() || std::ranges::find(guardGuids, creature->GetGUID()) != guardGuids.end())
                && WalkableObjective(bot, state, creature))
            {
                target = creature;
                best = bot->GetDistance(creature);
            }
    }
    // Every objective creature within the search is one the step passed over (held unreachable, or hovering out of
    // reach) and the guide point is inside the same search: its spawns and the guide point are where those same
    // creatures are, so a walk there ends under them again. The bot holds where it stands; the target layer engages
    // one that comes within reach, and the step's interaction budget bounds the wait. A bot still far from the guide
    // point walks on to it (its camp may hold walkable ones).
    float pointX = 0.0f, pointY = 0.0f, pointZ = 0.0f;
    if (!target && state.UnreachableSkipStep == state.Step && !state.UnreachableSkipped.empty()
        && (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, pointX, pointY, pointZ)
            || bot->GetExactDist2d(pointX, pointY) <= BOT_CREATURE_SEARCH_RANGE))
    {
        // The quest's vehicle reaches them: an earlier row's click boards it again.
        if (ReboardQuestVehicle(bot, state, step, questId))
            return;
        uint32 const live = uint32(std::count_if(state.UnreachableSkipped.begin(), state.UnreachableSkipped.end(),
            [bot](ObjectGuid const& guid) { Creature const* c = ObjectAccessor::GetCreature(*bot, guid); return c && c->IsAlive(); }));
        if (bot->isMoving() && !bot->IsFlying())
            bot->StopMoving();
        state.HasMoveTarget = false;
        BOT_QUEST_DIAG(bot, state, "every objective creature within " + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE))
            + " yd is out of the walk's reach (held unreachable or airborne); holding here for one that comes within reach",
            std::to_string(live) + " passed over");
        return;
    }
    // The row's own ITEM objective also lies in gameobjects' loot: with no dropper to fight, the nearest of them is
    // looted instead of waiting for a dropper's respawn. The one the bot already walks to is kept while it is nearer
    // than a dropper that turns up: a dropper at the edge of the search leaves it again on the first yards of the walk.
    GameObject const* const heldSource = target && !state.GameObjectTarget.IsEmpty()
        ? ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget) : nullptr;
    if ((!target || (heldSource && bot->GetDistance(heldSource) < bot->GetDistance(target))) && !bot->IsInCombat() && step.QuestId == questId && step.ObjectiveIndex >= 1)
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId))
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                if (own->Type == QUEST_OBJECTIVE_ITEM && bot->GetQuestObjectiveData(*own) < own->Amount)
                {
                    uint32 const itemId = uint32(own->ObjectID);
                    GameObject* source = state.GameObjectTarget.IsEmpty() ? nullptr
                        : ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
                    if (source && (!IsItemSourceGameObject(itemId, source->GetEntry())
                            || !BotLootMgr::ChestOpenableBy(bot, source)
                            || ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries())))
                        source = nullptr;
                    if (!source && !target)
                        source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE, false,
                            [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });
                    if (source)
                    {
                        state.GameObjectTarget = source->GetGUID();
                        if (LootQuestGameObject(bot, state, source, questId, itemId))
                        {
                            state.BoundIdleRows = 0;
                            return;
                        }
                    }
                }

    if (!target)
    {
        uint32 const walkEntry = candidates.front();

        // A row with no `|q` of its own naming a creature that is no objective of the quest (14382's "kill Forsaken
        // Machinist##36292" before "clicknpc Forsaken Catapult##36283" and the `|invehicle` goal) is the way into its
        // Zygor step's goal, not that goal: with none of them left in reach, the step's next row acts. Held, it is
        // "done" only once the quest is, which the later rows of its own step are what complete.
        if (!step.QuestId && questId && !IsQuestObjectiveCreature(questId, walkEntry) && state.Route
            && state.Step + 1 < state.Route->Steps.size() && state.Route->Steps[state.Step + 1].Order == step.Order)
        {
            BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd, and it is no objective of quest "
                + std::to_string(questId) + "; the step's next row acts");
            Advance(bot, state);
            return;
        }

        // A bound kill row with no living target lets its group's other rows act, and
        // logs its wait once; the search walk below (the guide point, then the nearest spawn of
        // the entry - where it respawns) is its hold.
        if (step.Bound && HoldBoundRow(bot, state, step, questId, walkEntry, /*walkToPoint*/ false))
            return;

        // Every spawn of the entry in a phase the bot does not hold: the ledger names
        // it (a phase the bot holds is not a defect); the walk below closes the distance.
        if (questId)
            if (std::string const phased = DescribePhasedAway(bot, "creature", walkEntry); !phased.empty())
                RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        // The guide's point is where Zygor says the camp is, and `MoveToResolved`
        // walks there - but the search above measures from the *bot*, so a bot that
        // already stands on the point (the walk is then a no-op it never leaves)
        // with the entry's spawns spread wider than BOT_CREATURE_SEARCH_RANGE can
        // never see them: quest 27795's "Stonard Ogre" spots - the client's own
        // `quest_poi_points` for the objective - sit 47..144 yd from the kill
        // coordinate, and the step would burn its whole watchdog on "no creature 46765
        // within 120 yd ...; walking to the guide point" with the bot standing still. From the point, the nearest spawn of the entry is the
        // destination the step means - the same one `MoveToResolved` resolves for a
        // step that carries no coordinate at all.
        //
        // The spawn chosen from the point stays the row's destination until a step opens: once the bot walks
        // off the point it is no longer on it, and walking back to the point would turn the bot around at the
        // arrival radius' edge every tick. At the spawn the walk is a no-op: the bot waits there for the respawn.
        if (state.KillSpawnWaitStep == state.Step && state.KillSpawnWaitEntry == walkEntry)
        {
            BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd"
                + (questId ? (" for quest " + std::to_string(questId)) : std::string())
                + "; waiting at the nearest spawn of " + std::to_string(walkEntry) + " to the guide point",
                std::to_string(uint32(bot->GetDistance(state.KillSpawnWaitX, state.KillSpawnWaitY, state.KillSpawnWaitZ))) + " yd away");
            WalkToTarget(bot, state, state.KillSpawnWaitX, state.KillSpawnWaitY, state.KillSpawnWaitZ);
            return;
        }
        if (step.HasCoordinate())
        {
            float guideX = 0.0f;
            float guideY = 0.0f;
            float guideZ = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, guideX, guideY, guideZ)
                && (DryStandPoint(bot, state, guideX, guideY, guideZ), true)
                && bot->GetDistance(guideX, guideY, guideZ) <= BOT_ARRIVE_RANGE)
            {
                float spawnX = 0.0f;
                float spawnY = 0.0f;
                float spawnZ = 0.0f;
                if (FindCreatureSpawn(bot, walkEntry, spawnX, spawnY, spawnZ))
                {
                    DryStandPoint(bot, state, spawnX, spawnY, spawnZ);

                    // A spawn off the bot's navmesh (a ledge or perch its creature leaves once it aggroes) is no
                    // place to walk to: the walk ends against the slope and stalls. The bot waits on the guide
                    // point instead, from where the respawn is inside the creature search.
                    PathGenerator spawnPath(bot);
                    spawnPath.CalculatePath(spawnX, spawnY, spawnZ, false);
                    Movement::PointsArray const& spawnPoints = spawnPath.GetPath();
                    bool const spawnReached = spawnPath.GetPathType() == PATHFIND_NORMAL && !spawnPoints.empty()
                        && (spawnPoints.back() - G3D::Vector3(spawnX, spawnY, spawnZ)).length() <= 3.0f;
                    if (!spawnReached)
                    {
                        BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                            + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd of the guide point"
                            + (questId ? (" for quest " + std::to_string(questId)) : std::string())
                            + "; its nearest spawn is off the navmesh the bot stands on, waiting on the guide point",
                            Trinity::StringFormat("spawn ({:.0f}, {:.0f}, {:.0f}) {} yd away, path type {}", spawnX, spawnY,
                                spawnZ, uint32(bot->GetDistance(spawnX, spawnY, spawnZ)), uint32(spawnPath.GetPathType())));
                        spawnX = bot->GetPositionX();
                        spawnY = bot->GetPositionY();
                        spawnZ = bot->GetPositionZ();
                    }
                    else
                        BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                            + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd of the guide point"
                            + (questId ? (" for quest " + std::to_string(questId)) : std::string())
                            + "; walking to the nearest spawn of " + std::to_string(walkEntry),
                            std::to_string(uint32(bot->GetDistance(spawnX, spawnY, spawnZ))) + " yd away");
                    state.KillSpawnWaitStep = state.Step;
                    state.KillSpawnWaitEntry = walkEntry;
                    state.KillSpawnWaitX = spawnX;
                    state.KillSpawnWaitY = spawnY;
                    state.KillSpawnWaitZ = spawnZ;
                    WalkToTarget(bot, state, spawnX, spawnY, spawnZ);
                    return;
                }
            }
        }

        BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(walkEntry) + " within "
            + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd"
            + (questId ? (" for quest " + std::to_string(questId)) : std::string())
            + "; walking to the guide point");
        MoveToResolved(bot, state, step, walkEntry);
        return;
    }

    if (step.Bound)
    {
        state.BoundIdleRows = 0;
        state.BoundWaitStep = UINT32_MAX;
    }

    // Some Zygor `kill` targets are friendly, interaction-only creatures (an
    // objective on a rescue NPC). Credit those instead of attacking.
    if (!bot->IsValidAttackTarget(target))
    {
        // ...but only when the interaction can credit *something*.
        // `Player::KilledMonsterCredit` credits the quest's MONSTER
        // objectives whose ObjectID is that entry, so for an NPC that is not an
        // objective - and, since a `kill` step also names a giver/ender in some
        // guides, not a starter or ender either - the branch below is a no-op.
        // Because it returns without advancing, the controller would re-enter it on
        // every action tick for the step's whole budget (quest 26595's `kill
        // Ephram "Midriff" Moonfall`, entry 43377, world faction 80 / npcflag 1:
        // "interacting with ... for quest 26595" every 250 ms, no `attacking`
        // line, the quest's own objective untouched). The core states the
        // same thing in the sibling case ("is not a kill objective of
        // quest ...") - so say it here, once, and move on. A genuine
        // interaction-only objective (the entry *is* one of the quest's MONSTER
        // objectives) keeps the credit branch below untouched.
        // A scripted-event row's targets are a proxy for the credit (the Westfall Thugs 42387 credit
        // 42417): one still immune is waited for, never "credited" or reported as interaction_no_credit.
        if (step.HasScriptedEvent())
            return;
        // A bound kill row naming the creature its group's talk row picks a gossip option of: the pick is what
        // turns it (the Death Knight Initiate 28406's duel; its credit spell 52994 gives 29025 at the end of the fight, so
        // the compiler names the caster). Friendly until then, it is the talk row's to start and the target layer's to
        // fight once it attacks: the row holds and the group's other rows act, instead of failing as a no-credit talk.
        if (step.Bound && questId && state.Route)
        {
            uint32 first = 0, end = 0;
            BoundGroupRange(state, state.Step, first, end);
            bool talkRowStartsIt = false;
            for (uint32 i = first; i < end && !talkRowStartsIt; ++i)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                talkRowStartsIt = i != state.Step && row.Action == BotGuideAction::Talk && StepNamesGossipOption(row)
                    && (row.NpcId == target->GetEntry()
                        || std::find(row.TargetIds.begin(), row.TargetIds.end(), target->GetEntry()) != row.TargetIds.end());
            }
            if (talkRowStartsIt)
            {
                BOT_QUEST_DIAG(bot, state, "bound kill row: '" + target->GetName() + "' (entry " + std::to_string(target->GetEntry())
                    + ") is friendly until its group's talk row picks its gossip option; the talk row acts");
                HoldBoundRow(bot, state, step, questId, target->GetEntry(), /*walkToPoint*/ false);
                return;
            }
        }
        // A friendly creature whose script credits a player who comes near it, or takes the player through a portal then,
        // is walked up to and given time to notice the bot; one no path reaches, or whose script stays silent, is credited below.
        if (questId && ApproachCreditsEntry(target->GetEntry(), target->GetEntry()))
        {
            constexpr float APPROACH_CREDIT_YD = 3.5f;
            constexpr uint32 APPROACH_CREDIT_WAIT_MS = 3000;
            if (bot->GetExactDist(target) > APPROACH_CREDIT_YD)
            {
                PathGenerator path(bot);
                path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false);
                if (path.GetPathType() == PATHFIND_NORMAL)
                {
                    WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
                    return;
                }
            }
            else
            {
                uint32 const nowMs = getMSTime();
                if (state.ApproachCreditGuid != target->GetGUID())
                {
                    state.ApproachCreditGuid = target->GetGUID();
                    state.ApproachCreditSinceMs = nowMs;
                }
                if (getMSTimeDiff(state.ApproachCreditSinceMs, nowMs) < APPROACH_CREDIT_WAIT_MS)
                    return;
            }
        }
        // A friendly creature whose SmartAI gossip hello (conditions met by this bot) gives a MONSTER objective's kill
        // credit is freed by opening its gossip, as a client's click does.
        if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            Quest const* helloQuest = sObjectMgr->GetQuestTemplate(questId);
            bool helloCredits = false;
            if (helloQuest)
                for (QuestObjective const& objective : helloQuest->Objectives)
                    if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                        && !bot->IsQuestObjectiveComplete(questId, objective.ID)
                        && GossipHelloCreditsEntry(target->GetEntry(), uint32(objective.ObjectID), bot, target))
                    {
                        helloCredits = true;
                        break;
                    }
            if (helloCredits)
            {
                if (bot->GetDistance(target) > BOT_INTERACT_RANGE)
                {
                    WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
                    return;
                }
                uint32 const helloNow = getMSTime();
                if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, helloNow) < BOT_OBJECTIVE_GOSSIP_RETRY_MS)
                    return;
                state.LastPaidGossipMs = helloNow;
                if (bot->isMoving())
                    bot->StopMoving();
                int32 const helloBefore = GetQuestObjectiveTotal(bot, questId);
                WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
                hello.Unit = target->GetGUID();
                bot->GetSession()->HandleGossipHelloOpcode(hello);
                bot->PlayerTalkClass->SendCloseGossip();
                int32 const helloAfter = GetQuestObjectiveTotal(bot, questId);
                InteractEv("talk", bot, state, target->GetEntry(), target->GetGUID(), questId, helloAfter != helloBefore ? "credited" : "interacted")
                    .Str("kind", "hello_credit").Int("total_from", helloBefore).Int("total_to", helloAfter).Emit();
                if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
                {
                    StopCombat(bot, state);
                    Advance(bot, state);
                }
                return;
            }
        }
        // The row names the option that starts the fight with the creature (a duel whose script gives the credit): it is
        // picked and the partner fought as a talk row does, around the creature found. With every one there busy or
        // beaten the row waits for the next; that such a creature offers nothing now is no answer for the row.
        if (questId && questId == step.QuestId && StepNamesGossipOption(step) && !target->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK)
            && !GetSmartGossipSelects(target).empty())
        {
            Position const at = target->GetPosition();
            if (CreditGossipSelectObjective(bot, state, step, &at))
                return;
            if (!target->IsGossip() || target->IsInCombat() || target->IsInEvadeMode())
                state.ObjectiveCreditStalled = false;
            if (step.Bound && !state.ObjectiveCreditStalled && state.PaidGossipAttempts < BOT_PAID_GOSSIP_MAX_ATTEMPTS)
            {
                HoldBoundRow(bot, state, step, questId, target->GetEntry(), /*walkToPoint*/ true);
                return;
            }
        }
        // A friendly creature whose gossip option gives the row's own objective is asked for it.
        if (questId && CreditGossipObjective(bot, state, step))
            return;
        // The creature credits the quest by its spell click or its scripted gossip option: the row acts on it as a talk row
        // naming it does. With the click used up (a despawned or already clicked creature) the row waits for the next one.
        if (questId)
        {
            BotGuideStep onTarget = step;
            onTarget.NpcId = target->GetEntry();
            if (CreditNpcGossipObjective(bot, state, onTarget, false))
                return;
            if (Quest const* const clickQuest = sObjectMgr->GetQuestTemplate(questId);
                clickQuest && step.Bound && std::ranges::any_of(clickQuest->GetObjectives(), [&](QuestObjective const& objective)
                {
                    return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                        && !IsGuideQuestObjectiveDone(bot, questId, objective) && SpellClickCreditsEntry(target->GetEntry(), uint32(objective.ObjectID));
                }))
            {
                HoldBoundRow(bot, state, step, questId, target->GetEntry(), /*walkToPoint*/ true);
                return;
            }
        }
        // No player can click it (a defeated creature that yields): the row waits for its script or for the next spawn.
        if (questId && target->IsUninteractible())
        {
            HoldBoundRow(bot, state, step, questId, target->GetEntry(), /*walkToPoint*/ false);
            return;
        }
        if (questId && !IsQuestObjectiveCreature(questId, target->GetEntry())
            && !IsQuestStarterCreature(questId, target->GetEntry())
            && !IsQuestEnderCreature(questId, target->GetEntry()))
        {
            InteractEv("talk", bot, state, target->GetEntry(), target->GetGUID(), questId, "credits_nothing")
                .Str("kind", "not_an_objective").Str("action", ActionName(step.Action)).Emit();
            FailStep(bot, state, questId, STOP_INTERACTION_NO_CREDIT, "'" + target->GetName() + "' (entry "
                + std::to_string(target->GetEntry()) + ") is not an objective, starter or ender of quest "
                + std::to_string(questId));
            return;
        }

        // ...but a target the bot cannot even *see* is not one of those: an
        // undetectable spawn has to be approached, not credited. `KilledMonsterCredit`
        // on a creature the bot cannot see credits nothing, and this branch returns
        // without advancing the step, so the controller would spin here for the step's whole
        // budget (Elder Shadowmaw Panther 1713, stealth aura 22766, for quest 26818, the objective
        // staying at 0). Walking onto it makes it
        // detectable (stealth is only a range) and the next tick attacks it.
        if (!bot->CanSeeOrDetect(target))
        {
            MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return;
        }

        // The *resolved* entry, not `step.NpcId`: with a counted-kill step that is 0,
        // and `KilledMonsterCredit(0)` credits nothing.
        int32 const totalBefore = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
        bot->KilledMonsterCredit(target->GetEntry(), target->GetGUID());
        {
            int32 const totalAfter = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
            InteractEv("talk", bot, state, target->GetEntry(), target->GetGUID(), questId, totalAfter != totalBefore ? "credited" : "credits_nothing")
                .Str("kind", "interacting").Int("total_from", totalBefore).Int("total_to", totalAfter).Emit();
        }
        if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            Advance(bot, state);
        }
        return;
    }

    ApproachUnfoughtObjective(bot, state, target);
}

bool BotQuestMgr::AnnounceQuestAreaTrigger(Player* bot, State& state, uint32 questId)
{
    for (uint32 triggerId : GetQuestAreaTriggers(questId))
    {
        AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(triggerId);
        if (!at || uint32(at->ContinentID) != bot->GetMapId())
            continue;

        if (bot->IsInAreaTrigger(at))
        {
            // Inside: the client stand-in (BotMgr::ReportAreaTriggers) reports the entry,
            // as a client does, and the handler credits the objective. The step waits.
            return true;
        }

        // Walk to a trigger only when it sits at the exploration point the guide
        // itself names. The bound rows cannot be trusted further than that: quest
        // 62's sit ~600 yd away at (x, 0, 0) under the world, and a bot that
        // walked to them died in the mine, 35 yd short.
        if (!state.Route || state.Step >= state.Route->Steps.size())
            continue;

        BotGuideStep const& step = state.Route->Steps[state.Step];
        if (!step.HasCoordinate())
            continue;

        float guideX = 0.0f;
        float guideY = 0.0f;
        float guideZ = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, guideX, guideY, guideZ))
            continue;

        // Compare in 2D: a tunnel trigger's Z sits well below the surface, which
        // is exactly the case that must not be walked to from the entrance.
        float const dx = at->Pos.X - guideX;
        float const dy = at->Pos.Y - guideY;
        if (std::sqrt(dx * dx + dy * dy) > BOT_TRIGGER_AT_POINT_RANGE)
            continue;

        WalkToTarget(bot, state, at->Pos.X, at->Pos.Y, at->Pos.Z);
        return true;
    }

    return false;
}

bool BotQuestMgr::HasIncompleteQuestItemObjective(Player* bot, uint32 questId, uint32 guideItemId) const
{
    // Both halves are needed: an item *of this quest* to use, and an objective to use it on. The
    // interaction-objective test also requires the quest to still be INCOMPLETE, so a FAILED quest
    // no longer keeps the step waiting for an item it can no longer use (TryUseQuestItemOnObjective
    // already refuses that state).
    if (!bot || !questId)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    if (!item || !IsQuestItemForQuest(item, GetItemOnUseSpell(item), quest, guideItemId))
        return false;

    // An item whose spell consumes reagents the bot does not hold yet is not waited for.
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(GetItemOnUseSpell(item), DIFFICULTY_NONE))
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;

    return HasIncompleteInteractionObjective(bot, questId);
}

bool BotQuestMgr::QuestHasActionableStep(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    // The quest's own steps are one contiguous block of the route (the compiled
    // order *is* the guide's), so an unbound interaction line the compiler could
    // not attribute to a quest (`|q` absent) sits inside it. Only a `click` with a
    // gameobject is allowed to count from that neighbourhood: it is the one
    // interaction a quest's own spawn-less objective is delivered by in this data
    // (quest 26736's Kurzen Cage), while the `talk` steps a
    // block carries between its accept and its turn-in are the ordinary
    // "talk to the giver" lines and credit nothing.
    size_t first = state.Route->Steps.size();
    size_t last = 0;
    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
    {
        if (state.Route->Steps[i].QuestId != questId)
            continue;

        first = std::min(first, i);
        last = std::max(last, i);
    }

    if (first > last)
        return false;

    for (size_t i = first; i <= last; ++i)
    {
        BotGuideStep const& step = state.Route->Steps[i];

        if (!step.QuestId && step.Action == BotGuideAction::Click && step.GameObjectId)
            return true;

        if (step.QuestId != questId)
            continue;

        switch (step.Action)
        {
            // These resolve their own target from the world (a dropper, a spawn
            // grid, a friendly NPC), so the step itself carries all it needs.
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Collect:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                return true;

            // A hint step is only executable when it names where to go or what to
            // interact with: DoHint's own order is NPC, quest item, walk, and with
            // none of the three it can do nothing but advance.
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
                if (step.HasCoordinate() || step.NpcId || step.GameObjectId || step.ItemId)
                    return true;
                break;

            default:
                break;
        }
    }

    return false;
}

bool BotQuestMgr::LaterStepDeliversQuest(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    for (size_t i = size_t(state.Step) + 1; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& later = state.Route->Steps[i];
        if (!later.QuestId && later.Action == BotGuideAction::Click && later.GameObjectId)
            return true;
        if (later.QuestId != questId)
            continue;
        // The quest's turn-in ends its block: nothing after it delivers this quest's event.
        return later.Action != BotGuideAction::TurnIn;
    }

    return false;
}

bool BotQuestMgr::LaterRowNamesOpenObjective(Player* bot, State const& state, uint32 questId) const
{
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!state.Route || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    for (std::size_t i = std::size_t(state.Step) + 1; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& later = state.Route->Steps[i];
        if (later.QuestId != questId)
            continue;
        if (later.Action == BotGuideAction::TurnIn)
            return false;
        if (QuestObjective const* const objective = GetGuideQuestObjective(quest, later.ObjectiveIndex);
            objective && !IsGuideQuestObjectiveDone(bot, questId, *objective))
            return true;
    }
    return false;
}

void BotQuestMgr::DoHint(Player* bot, State& state, BotGuideStep const& step)
{
    // A `collect` row with no quest of its own (Zygor's `collect <item> |n` ahead of the `use` that turns the item into
    // the objective item) gathers its item for the quest on the log whose ITEM objective names it (the core's own
    // Player::GetQuestObjectiveForItem, the rule its quest loot follows): the row hunts the item under that quest while
    // the objective is open, and is done once it is full.
    if (step.Action == BotGuideAction::Collect && !step.QuestId && step.ItemId)
    {
        if (QuestObjective const* objective = bot->GetQuestObjectiveForItem(step.ItemId, true))
        {
            BotGuideStep adopted = step;
            adopted.QuestId = objective->QuestID;
            DoHint(bot, state, adopted);
            return;
        }
        if (bot->GetQuestObjectiveForItem(step.ItemId, false))
        {
            BOT_QUEST_DIAG(bot, state, "the quest objective naming the row's item is full");
            state.EvDoneWhy = "item_objective_full";
            Advance(bot, state);
            return;
        }
    }

    // A zone change through the spellcaster object at the step point (a portal): use it the way a client's click
    // does (GameObject::Use casts its spell on the user); the step ends when the zone condition holds.
    if (step.Action == BotGuideAction::Objective)
    {
        if (GameObject* caster = FindStepZoneExitCaster(bot, step))
        {
            if (step.QuestId)
                state.CurrentQuest = step.QuestId;
            if (bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (!caster->IsWithinDistInMap(bot))
            {
                BOT_QUEST_DIAG(bot, state, "walking to spellcaster '" + caster->GetName() + "' (entry "
                    + std::to_string(caster->GetEntry()) + ") for the step's zone change",
                    std::to_string(uint32(bot->GetDistance(caster))) + " yd away");
                WalkToTarget(bot, state, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
                return;
            }
            uint32 const now = getMSTime();
            if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < 5000)
                return;     // the last use's cast/teleport is still under way
            state.LastPaidGossipMs = now;
            if (bot->isMoving())
                bot->StopMoving();
            InteractEv("use", bot, state, caster->GetEntry(), caster->GetGUID(), step.QuestId, "used").Str("kind", "spellcaster")
                .UInt("spell", caster->GetGOInfo()->spellCaster.spell).Str("why", "zone_change").Emit();
            caster->Use(bot);
            BotReportGameObjectUse(bot, caster);
            return;
        }
    }

    // A completable arrival row whose quest is complete in the log is done by its goto distance test
    // (IsStepSatisfied), which the cursor reads: the bot gets there. A `|noway` row is reached by its step's walk row
    // (the pad it was walked onto): it stands on that point, on its exact spot, until the transport lands it; without
    // a walk row it is a hop (advanced; the router takes the bot to the next step). Any other walks to its point.
    if (IsCompletableArrivalRow(step) && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE
        && !bot->IsQuestRewarded(step.QuestId) && state.Route)
    {
        state.CurrentQuest = step.QuestId;
        BotGuideStep const* const walk = step.NoWalk ? WalkRowBefore(*state.Route, state.Step) : nullptr;
        if (!step.NoWalk || walk)
        {
            BotGuideStep const& target = walk ? *walk : step;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!sBotGuideMgr->ResolveCoordinate(bot, target, x, y, z))
                BOT_QUEST_DIAG(bot, state, "arrival row's coordinate could not be resolved");
            else if (!walk)
            {
                if (AtArrivalRowPoint(bot, step))
                {
                    BOT_QUEST_DIAG(bot, state, "arrival row reached", Trinity::StringFormat("{:.1f} yd (2D)", bot->GetExactDist2d(x, y)));
                    Advance(bot, state);
                }
                // WalkToTarget's arrival (3D, less the bot's reach) is wider than the row's 2D radius: a bot it holds
                // as arrived outside that radius steps in to half of it.
                else if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
                    MoveToArriving(bot, state, x, y, z, 0.5f * (step.ArriveRadius > 0.0f ? step.ArriveRadius : BOT_ARRIVE_RANGE));
                else
                    WalkToTarget(bot, state, x, y, z);
            }
            else if (bot->IsBeingTeleported())
                return;
            else if (bot->GetExactDist2d(x, y) > 2.0f * BOT_ARRIVE_RANGE)
            {
                // Not on the walk row's point (staged or resumed onto this row): walk there first; the wait starts on it.
                state.NowayWaitStep = UINT32_MAX;
                WalkToTarget(bot, state, x, y, z);
            }
            else if (state.NowayWaitStep != state.Step || state.NowayWaitRoute != state.Route)
            {
                state.NowayWaitStep = state.Step;
                state.NowayWaitRoute = state.Route;
                state.NowayWaitMs = getMSTime();
            }
            // A walk row whose transport the controller does not take (a portal or lift to click, a gossip) lands the
            // bot nowhere: after the wait the row is a hop (advanced; the router takes the bot to the next step).
            else if (getMSTimeDiff(state.NowayWaitMs, getMSTime()) >= NOWAY_ARRIVAL_WAIT_MS)
            {
                BOT_QUEST_DIAG(bot, state, "no `|noway` arrival from the walk row's point; advancing as the hop",
                    Trinity::StringFormat("{} s, {:.1f} yd (2D) of the walk point", NOWAY_ARRIVAL_WAIT_MS / 1000, bot->GetExactDist2d(x, y)));
                state.EvDoneWhy = "noway_arrival_wait_ended";
                Advance(bot, state);
            }
            else if (bot->GetExactDist2d(x, y) > 1.0f && !bot->isMoving())
            {
                // The walk row's arrival (3 yd) can stop the bot at the edge of a pad whose aura reaches 3 yd from
                // its trigger: the exact point is the pad's centre.
                BOT_QUEST_DIAG(bot, state, "onto the walk row's exact point for the `|noway` arrival",
                    Trinity::StringFormat("{:.1f} yd (2D)", bot->GetExactDist2d(x, y)));
                bot->GetMotionMaster()->MovePoint(0, x, y, z);
            }
            else
                BOT_QUEST_DIAG(bot, state, "at the walk row's point, waiting for the `|noway` arrival",
                    Trinity::StringFormat("quest {} complete, arrival {:.0f} yd", step.QuestId, step.ArriveRadius));
            return;
        }
    }

    if (step.QuestId)
    {
        state.CurrentQuest = step.QuestId;

        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED)
        {
            BOT_QUEST_DIAG(bot, state, std::string("objective step's quest is not active (")
                + QuestStatusName(status) + ")");
            Advance(bot, state);
            return;
        }

        // The aura the step waits for comes from an extra action button the bot holds: press it.
        if (CastOverrideSpellForAura(bot, state, step))
            return;

        // The row's own objective is still open and the quest's `|invehicle` leg just before it is where its credit
        // comes from (Luminous Wings 86806: Distressed civilians are rescued only by the Empowered Dragonhawk 240226's
        // Grappling Rope): a bot that is not seated (the vehicle died, or it was never boarded) rides the leg again
        // instead of reaching the point on foot and advancing with nothing credited.
        // Only a leg whose row names a spellclick creature (the vehicle a player right-clicks) is ridden again; a scene
        // `|invehicle` leg has nothing to board.
        if (step.Action == BotGuideAction::Objective && step.ObjectiveIndex >= 1 && state.Route && !bot->GetVehicle()
            && !StepOwnObjectiveFull(bot, step, step.QuestId))
        {
            BotGuideStep const* clickLeg = nullptr;
            for (uint32 i = state.Step; i > 0 && state.Step - i < 6; --i)
            {
                BotGuideStep const& row = state.Route->Steps[i - 1];
                if (row.InVehicle && row.QuestId == step.QuestId)
                {
                    auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(row.NpcId);
                    if (row.NpcId && clicks.begin() != clicks.end())
                        clickLeg = &row;
                    break;
                }
            }
            // A bound leg already done (its click's credit is held) would be passed again at once: its NPC is clicked
            // from this row instead.
            if (clickLeg)
            {
                if (clickLeg->Bound && IsBoundStepDone(bot, *clickLeg)
                        ? ReboardQuestVehicle(bot, state, step, step.QuestId)
                        : RewindToVehicleLeg(bot, state, step, step.QuestId))
                    return;
            }
        }
    }

    if (step.Action == BotGuideAction::Objective && SummonByTalk(bot, state, step))
        return;

    // A quest-less objective row naming a gossip option and no creature picks it from a creature at its point.
    if (step.Action == BotGuideAction::Objective && !step.QuestId && !step.NpcId && PickTalkStepGossipOption(bot, state, step))
        return;

    // An open required objective nothing in the world data credits (no spawn, no KillCredit1/KillCredit2, no
    // SmartAI credit: a client-side course such as skyriding rings) is credited at the point the guide names for it;
    // a point no walk path reaches is where the mechanic lands a player, and the bot is set down there.
    if (step.Action == BotGuideAction::Objective && step.QuestId && step.HasCoordinate()
        && !UncreditableObjectives(bot, step.QuestId).empty())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        {
            bool const setDown = state.GlideStep == state.Step && state.GlideRoute == state.Route;
            if (setDown || WithinStepArriveRadius(bot, step, x, y, z)
                || (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE && !BotTravelMgr::InAir(bot)))
            {
                if (!AwaitsQuestScriptCredit(bot, state, step) && MechanicSkipObjectives(bot, state, step))
                    return;
            }
            else if (MechanicSkipGlideToRow(bot, state, step, x, y, z))
                return;
        }
    }

    // The interaction credit for the preceding `talk`
    // leg (`state.LastInteractNpcId`) is the bound `talk` row's own (DoBoundTalk): the
    // compiler binds that talk line to its step's `|q` objective and emits no objective row.

    // Interaction objectives are sometimes completed by using the quest item
    // the giver provided (Milly's Fire Extinguisher). Do it before walking to
    // the objective's hint coordinate: the coordinate may itself sit inside a
    // hazard the item is supposed to remove.
    bool const collectingOwnItem = CollectRowItemObjectiveOpen(bot, step);
    if (step.QuestId && !collectingOwnItem && TryUseQuestItemOnObjective(bot, state, step.QuestId, step.ItemId))
        return;

    // The row's own objective creature is a friendly gossip creature its own SmartAI credits (`click Lush Seed Pod+`).
    if (GossipObjectiveCreature(bot, state, step))
        return;

    // The row's objective creature is a credit-only entry a nearby creature's SmartAI gossip hello gives: that hello
    // at the creature within reach of the row's point, retried a few times while it credits nothing.
    // A `collect` row's ITEM objective whose item a nearby creature's gossip hello adds is that hello the same way.
    if (((step.Action == BotGuideAction::Objective && !step.NpcId) || step.Action == BotGuideAction::Collect) && step.QuestId
        && !state.ObjectiveCreditStalled)
    {
        if (CreditGossipHelloRowObjective(bot, state, step, /*forgetRow*/ false))
            return;
    }

    // A row naming no creature, gameobject or item whose own objective is an open MONSTER objective is that
    // objective's kill when the world spawns a creature crediting it that the bot may fight: the row hunts those
    // creatures as a `kill` row does, and walks up to a friendly one whose script credits that. The guide's own way to the
    // credit (a vehicle, a minigame the core does not run) is not needed for a kill credit. A row with no objective index takes the quest's only open MONSTER objective.
    if ((step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Collect) && step.QuestId && !step.NpcId
        && !step.GameObjectId && !step.ItemId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* own = nullptr;
        if (quest && step.ObjectiveIndex >= 1)
            own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
        else if (quest && step.ObjectiveIndex < 0)
        {
            uint32 open = 0;
            for (QuestObjective const& candidate : quest->Objectives)
                if (candidate.Type == QUEST_OBJECTIVE_MONSTER && candidate.ObjectID > 0 && candidate.StorageIndex >= 0
                    && !IsGuideQuestObjectiveDone(bot, step.QuestId, candidate))
                {
                    own = &candidate;
                    ++open;
                }
            if (open != 1)
                own = nullptr;
        }
        // A progress bar fills from the kills of its parts.
        bool const bar = own && own->Type == QUEST_OBJECTIVE_PROGRESS_BAR;
        if (own && (bar || (own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && own->StorageIndex >= 0))
            && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own))
        {
            std::vector<uint32> creditors;
            if (bar)
                AddProgressBarKillTargets(bot, step.QuestId, own, creditors);
            else
                creditors = GetKillCreditCreatures(uint32(own->ObjectID));
            if (!bar && creditors.empty() && SummoningTalkNpc(*own)
                && bot->FindNearestCreature(uint32(own->ObjectID), BOT_CREATURE_SEARCH_RANGE, true))
                creditors.push_back(uint32(own->ObjectID));
            std::vector<uint32> prey;
            std::vector<Creature*> const seenCreditors = NearestOfEachEntry(bot, creditors, BOT_CREATURE_SEARCH_RANGE, true);
            for (std::size_t i = 0; i < creditors.size(); ++i)
            {
                uint32 const entry = creditors[i];
                // A spawned one in sight answers for itself; otherwise its template's faction and flags do. One another
                // player fights is prey too: the hunt goes on to the next.
                bool fightable = false;
                if (Creature* const seen = seenCreditors[i])
                    fightable = BotTargetMgr::IsFightable(bot, seen, nullptr, &creditors)
                        || (!seen->GetTapList().empty() && !seen->isTappedBy(bot) && bot->IsValidAttackTarget(seen));
                else if (CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry))
                {
                    FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
                    FactionTemplateEntry const* const theirs = sFactionTemplateStore.LookupEntry(info->faction);
                    fightable = mine && theirs && !mine->IsFriendlyTo(theirs) && info->type != CREATURE_TYPE_NON_COMBAT_PET
                        && info->type != CREATURE_TYPE_TOTEM
                        && !(info->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE));
                }
                if (fightable || ApproachCreditsEntry(entry, bar ? entry : uint32(own->ObjectID)))
                    prey.push_back(entry);
            }
            if (!prey.empty())
            {
                if (state.ObjectiveKillStep != state.Step || state.ObjectiveKillRoute != state.Route)
                {
                    state.ObjectiveKillStep = state.Step;
                    state.ObjectiveKillRoute = state.Route;
                    // The layer's hunt point resolves again without the row's point.
                    state.LayerHints.PointTried = false;
                    state.LayerHints.HasPoint = false;
                    // The trip the step opened to the row's point ends: the hunt walks to the creature's spawn.
                    if (state.Trip.Mode && !state.Trip.ForRoute && !state.CrossMapActive)
                    {
                        CloseTripEvent(bot, state, "arrived", "the row hunts its quest's kill objective");
                        ClearTravelPlan(state);
                        state.HasMoveTarget = false;
                    }
                    GuideEv("step", "objective_kill", bot, state).UInt("quest", step.QuestId).UInt("objective", own->ID)
                        .UInt("creature", uint32(own->ObjectID)).UInt("prey", prey.front()).UInt("prey_entries", uint32(prey.size()))
                        .Emit();
                }
                BotGuideStep kill = step;
                kill.Action = BotGuideAction::Kill;
                kill.TargetIds = std::move(prey);
                // The row's point is the guide's way to the credit, not the creatures' camp: with none in sight the
                // hunt walks to the nearest spawn of the creature.
                kill.HasWorldCoordinate = false;
                DoKill(bot, state, kill);
                return;
            }
        }
    }

    // An arrival row is done at its point when a later row of the quest names an objective that is still open: that row
    // gets the credit, and hunting its item from here would search round the wrong place.
    if (IsCompletableArrivalRow(step) && LaterRowNamesOpenObjective(bot, state, step.QuestId) && AtArrivalRowPoint(bot, step))
    {
        BOT_QUEST_DIAG(bot, state, "arrival row reached, a later row names the open objective");
        Advance(bot, state);
        return;
    }

    // A quest-item objective that is still incomplete must not be skipped just
    // because the bot happens to be standing on the hint coordinate. Walk to
    // the coordinate if needed, then keep trying (the watchdog / next item use
    // handles the rest). This is what lets an 8-fire objective finish in one
    // pass instead of one fire per turn-in retry.
    // A row naming no item whose quest has an open GAMEOBJECT objective is that object's credit (a goober's use), not
    // an item use: a quest item the bot carries from an earlier row is not waited for here.
    uint32 ownGameObjectEntry = 0;
    bool const gameObjectCredit = step.Action == BotGuideAction::Objective && !step.ItemId && step.QuestId
        && FindIncompleteGameObjectObjective(bot, step.QuestId, ownGameObjectEntry);
    if (step.QuestId && !gameObjectCredit && !collectingOwnItem
        && HasIncompleteQuestItemObjective(bot, step.QuestId, step.ItemId))
    {
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                WalkToTarget(bot, state, x, y, z);
        }

        BOT_QUEST_DIAG(bot, state, "waiting to use the quest item on the remaining objective",
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, step.QuestId)));
        return;
    }

    // A quest whose ITEM objective has no drop source at all - neither a
    // creature nor a gameobject loots the item - can never be credited by
    // hunting. The hunt below resolves its prey from `creature_loot_template` /
    // `gameobject_loot_template`, so with both empty there is nothing for the
    // controller to walk *to*: falling through to the hint handling below walks
    // the step's coordinate for the whole travel budget (`Bot.Questing.TravelTimeout`,
    // 900 s) and is then recorded as `objective_unreachable` - a row that blames
    // the walk for a defect of the data. Record `no_drop_source` and give the
    // quest up for this route pass instead.
    //
    // The give-up is not permanent: `character_bot_route.giveups` restores it only
    // while this row is open, so fixing the data - or a mechanism the
    // runtime does not model (a reward handed out by another turn-in, a spell that
    // creates the item) - gets another attempt on the next route pass.
    if (step.QuestId)
    {
        uint32 itemId = 0;
        // A creature whose spell click stores the item in the bags is its source: walk to it and click it.
        if (!gameObjectCredit && FindStepHuntItem(bot, step, itemId) && GetItemSourceCreatures(itemId).empty()
            && GetItemSourceGameObjects(itemId).empty() && !GetItemSpellClickCreatures(itemId).empty())
        {
            if (SpellClickStepCreature(bot, state, step, GetItemSpellClickCreatures(itemId), "item_spell_click", /*walkToSpawn*/ true))
                return;
            BOT_QUEST_DIAG(bot, state, "no creature in sight whose spell click hands out item " + std::to_string(itemId)
                + " for quest " + std::to_string(step.QuestId));
        }
        else if (!gameObjectCredit && FindStepHuntItem(bot, step, itemId)
            && GetItemSourceCreatures(itemId).empty() && GetItemSourceGameObjects(itemId).empty())
        {
            std::string detail = DescribeMissingDropSource(itemId);

            // A gold vendor with a spawn on this map sells the item: buy it here (the step stays
            // current; the next tick finds the objective complete).
            uint32 vendorEntry = 0;
            float vx = 0.0f, vy = 0.0f, vz = 0.0f, bestDist = 0.0f;
            for (uint32 entry : GetItemGoldVendors(itemId))
            {
                float x = 0.0f, y = 0.0f, z = 0.0f;
                if (!FindCreatureSpawn(bot, entry, x, y, z))
                    continue;
                float const d = (x - bot->GetPositionX()) * (x - bot->GetPositionX()) + (y - bot->GetPositionY()) * (y - bot->GetPositionY());
                if (!vendorEntry || d < bestDist)
                {
                    vendorEntry = entry; vx = x; vy = y; vz = z; bestDist = d;
                }
            }
            if (vendorEntry)
            {
                BotGuideStep buy = step;
                buy.Action = BotGuideAction::Buy;
                buy.ItemId = itemId;
                buy.NpcId = vendorEntry;
                float const pt[3] = { vx, vy, vz };
                char const* reason = "";
                if (BuyCore(bot, state, buy, "collect_fallback", reason, pt) != BuyResult::Failed)
                    return;
                detail += std::string("; vendor fallback: ") + reason;
            }
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE, detail);
            FailStep(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE,
                "nothing in this world loots item " + std::to_string(itemId) + ": " + detail);
            return;
        }
    }

    // An item objective (e.g. 8x Large Candle for Kobold Candles) is only
    // credited by *looting* the drop, and the compiled `collect` step carries no
    // creature id: Zygor names the mob on a sibling `kill` step, and several
    // guides omit even that. Resolve the drop source from the world database and
    // hunt it exactly like a `kill` step. Item objectives with no known drop
    // source fall through to the hint-coordinate handling below.
    //
    // A `collect` of a source item (one the quest hands out and the
    // player turns into the objective item, not an objective itself) hunts the
    // step's own item - the objective item has no loot source, and the gate
    // above would otherwise give the quest up at the step that loots its source.
    if (step.QuestId)
    {
        uint32 itemId = 0;
        if (FindStepHuntItem(bot, step, itemId))
        {
            // the spawns the hunt below empties are remembered
            // for *this* step and *this* item. A different step - or a hunt that
            // moved on to the quest's other item objective once this one filled
            // up - starts a fresh list, so one item's spawns never stand in for
            // the other's.
            if (state.HuntSpawnStep != state.Step || state.HuntSpawnItemId != itemId)
            {
                state.HuntSpawnStep = state.Step;
                state.HuntSpawnItemId = itemId;
                state.HuntEmptiedSpawns.clear();
            }

            // Creatures first: a mob the guide names is the drop source of most
            // item objectives, and killing it is what a player would do. An object that hands out many times more
            // comes before them.
            std::vector<uint32> const& sources = GetItemSourceCreatures(itemId);
            float objectX = 0.0f, objectY = 0.0f, objectZ = 0.0f;
            bool const objectsFirst = !sources.empty() && ObjectsOutyieldCreatures(itemId)
                && std::ranges::any_of(GetItemSourceGameObjects(itemId), [&](uint32 entry) { return FindGameObjectSpawn(bot, entry, objectX, objectY, objectZ); });
            if (!sources.empty() && !objectsFirst)
            {
                // The droppers are the target layer's objectives (it engages them on
                // its decision, from wherever the bot stands); the step walks to them and hunts
                // their spawns.
                if (HandObjectivesToLayer(bot, state, sources, step.QuestId, itemId))
                    return;

                if (Creature* const source = FindNearestOfEntries(bot, sources, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ true);
                    source && WalkableObjective(bot, state, source))
                {
                    ApproachUnfoughtObjective(bot, state, source);
                    return;
                }

                // A dropper whose spawns are all in a phase the bot does not hold:
                // the ledger explains the stall.
                if (std::string const phasedDetail = DescribePhasedAwayItemSource(bot, itemId); !phasedDetail.empty())
                    RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);

                // A dropper the bot cannot *see* yet is still a dropper. The search
                // above is a visibility-filtered one (`IsValidAttackTarget` ->
                // `CanSeeOrDetect`), so a source whose creature is undetectable from
                // where the bot stands is invisible to it while the spawn list is
                // full: Stranglethorn's Elder Shadowmaw Panther (1713) carries the
                // stealth aura 22766 (`creature_template_addon.auras`) and most of its
                // spawns stand within 250 yd of quest 26818's own guide point, yet the
                // step would report "no creature dropping 58813 within
                // 250 yd" on every pass until its budget wrote `objective_no_credit`. Walk to the nearest spawn of a source entry
                // - the same resolution a `kill` step's `MoveToResolved` uses - and
                // the creature is detectable there and the hunt engages it.
                //
                // and *then the next one*. The resolution above is
                // the nearest spawn period, which right after a kill is the spawn the
                // bot is standing on - walking back onto it would wait out its respawn
                // (creature 1713: one kill per ~130 s against `spawntimesecs` 120) while the
                // entry's other spawns stand 30-60 yd away. The spawn the bot has
                // arrived at without a dropper appearing (its creature killed and
                // respawning, or never spawned) - and the spawn a dropper it looted
                // stood on (`LootKilledTarget`) - is remembered, and the walk moves to
                // the entry's next spawn. The walk destination itself is *not* marked:
                // it stays the nearest un-tried spawn until the bot gets there, which
                // is what keeps `MoveToArriving` from re-pathing every tick.
                bool advance = true;
                while (advance)
                {
                    advance = false;

                    for (uint32 entry : sources)
                    {
                        float spawnX = 0.0f;
                        float spawnY = 0.0f;
                        float spawnZ = 0.0f;
                        if (!FindCreatureSpawnNear(bot->GetMapId(), entry, bot->GetPositionX(), bot->GetPositionY(),
                                spawnX, spawnY, spawnZ, &state))
                            continue;

                        float standX = spawnX;
                        float standY = spawnY;
                        float standZ = spawnZ;
                        DryStandPoint(bot, state, standX, standY, standZ);
                        if (bot->GetDistance(standX, standY, standZ) > BOT_ARRIVE_RANGE)
                        {
                            BOT_QUEST_DIAG(bot, state, "no visible creature dropping item " + std::to_string(itemId)
                                + " within " + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE))
                                + " yd for quest " + std::to_string(step.QuestId)
                                + "; walking to the next spawn of a source entry, ("
                                + std::to_string(int32(spawnX)) + ", " + std::to_string(int32(spawnY))
                                + ") (an undetectable source is only visible inside its own range; "
                                + std::to_string(uint32(state.HuntEmptiedSpawns.size())) + " spawn(s) tried here)");
                            WalkToTarget(bot, state, standX, standY, standZ);
                            return;
                        }

                        // Standing on this spawn and still nothing visible: its
                        // creature is not here, so look at the entry's next one
                        // instead of waiting out this one's respawn.
                        RememberEmptiedHuntSpawnPoint(state, spawnX, spawnY, spawnZ);
                        advance = true;
                    }
                }

                // Every spawn of every source entry has been tried this step, or the
                // table has none: fall back to the guide's own point - where the guide
                // says the droppers are, and where their respawns wander into the
                // visibility search. Deliberately *after* the spawn walk:
                // insisting on the guide's point first fights the spawn
                // approach tick by tick and, when the point itself is unreachable,
                // parks the bot in front of it while the known spawns stand 30-60 yd away.
                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
                        && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                BOT_QUEST_DIAG(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }

            // No creature drops it, or far fewer than an object does: the source is a gameobject (10958 from
            // Redridge's "Glinting Mud", 13872 from Elwynn's "Bundle of
            // Wood"). Walk to a spawn and loot it
            // the way a client clicks a chest - `StoreLootItem` credits the ITEM
            // objective, so this is the same credit path as the creature hunt.
            if (!GetItemSourceGameObjects(itemId).empty())
            {
                GameObject* source = nullptr;
                if (!state.GameObjectTarget.IsEmpty())
                {
                    source = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
                    if (source && !IsItemSourceGameObject(itemId, source->GetEntry()))
                        source = nullptr;
                    if (source)
                        if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                            source = nullptr;   // already emptied it
                    if (source && !BotLootMgr::ChestOpenableBy(bot, source))
                        source = nullptr;   // restocking after its last loot
                    if (source && ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries()))
                        source = nullptr;
                }

                if (!source)
                    source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE, false,
                        [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });

                if (source && objectsFirst && HuntSpawnUnreached(bot, state, source->GetPositionX(), source->GetPositionY(), source->GetPositionZ()))
                {
                    BotEvent("Items", "loot", "skip").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", "unreached")
                        .UInt("entry", source->GetEntry()).UInt("guid", source->GetGUID().GetCounter()).Emit();
                    if (state.EmptiedChestStep != state.Step)
                    {
                        state.EmptiedChestStep = state.Step;
                        state.EmptiedChests.clear();
                        state.SkipReportedChests.clear();
                    }
                    state.EmptiedChests.push_back(source->GetGUID());
                    state.GameObjectTarget.Clear();
                    return;     // the next tick looks for another
                }

                if (source)
                {
                    state.GameObjectTarget = source->GetGUID();
                    if (LootQuestGameObject(bot, state, source, step.QuestId, itemId))
                        return;
                    // The gameobject yielded nothing: fall through with the target
                    // cleared, so the next tick finds another spawn of the entry.
                }

                if (objectsFirst)
                {
                    if (!NextObjectSourceSpawn(bot, state, GetItemSourceGameObjects(itemId), objectX, objectY, objectZ))
                        return;
                    if (HuntSpawnUnreached(bot, state, objectX, objectY, objectZ))
                        RememberEmptiedHuntSpawnPoint(state, objectX, objectY, objectZ);
                    else
                        RideToTarget(bot, state, objectX, objectY, objectZ);
                    return;
                }

                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
                        && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                // A container whose spawns are all in a phase the bot does not hold
                // cannot be reached by the search: the ledger says so.
                for (uint32 entry : GetItemSourceGameObjects(itemId))
                    if (std::string const phasedDetail = DescribePhasedAway(bot, "gameobject", entry); !phasedDetail.empty())
                    {
                        RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);
                        break;
                    }

                BOT_QUEST_DIAG(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }
        }
    }

    // A GAMEOBJECT objective ("use the detonator", "loot the mound") is credited
    // by reaching the gameobject it names: 3 078 guide steps / 816 quests were
    // "walk to the hint coordinate and time out" before this. Tried after the
    // quest-item path above, which is the content's own way of doing some of
    // these, and before the AREATRIGGER handling below.
    // A row naming its own open objective of another type leaves the quest's GAMEOBJECT objective to its own row: used
    // here it is out of sequence, credits nothing and stalls the row's own credit.
    bool ownOtherObjectiveOpen = false;
    if (step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            ownOtherObjectiveOpen = own->Type != QUEST_OBJECTIVE_GAMEOBJECT && own->StorageIndex >= 0
                && bot->GetQuestObjectiveData(*own) < own->Amount;
    if (step.QuestId && !ownOtherObjectiveOpen
        && CreditGameObjectObjective(bot, state, step.QuestId, 0, step.GossipOptionId, step.GossipOptionText))
        return;

    // A TALKTO objective ("speak with Wrathion") is credited by talking to the
    // creature it names. Guides walk to these NPCs on a `talk` step, so the step
    // dispatch below credits it too; an objective/complete step that carries the
    // quest credits it here.
    if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId))
        return;

    // A creature whose spell click credits an open MONSTER objective of the step's quest: one a script summoned for
    // the bot (no spawn row), or the objective's own spawned creature its quest-bound click credits.
    if (CreditSpellClickObjective(bot, state, step))
        return;

    // A MONSTER objective the world never spawns is a *credit placeholder*: there
    // is no creature to hunt, and what credits it instead is an interaction at the
    // step's own point - quest 26209's four "Clue #N obtained" rows are credited by
    // the homeless NPCs the guide tells the player to click, one clue per 2-copper
    // gossip option.
    if (CreditGossipObjective(bot, state, step))
        return;

    // The same spawn-less MONSTER objective can be delivered by an *object*
    // instead: Zygor's step for quest 26736's three "Rescue ..." objectives is
    // `click Kurzen Cage`, and that line is dropped by the route compiler (no
    // gameobject-click verb), so the objective step survives with only its
    // coordinate - which is the cage's own spot. Using the scripted gameobject
    // standing there is what a client's click does.
    if (CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // ... or by a text emote at a creature: quest 58877's "Fealty sworn" is a
    // `/kneel` before The Lich King (the allied death knight starter).
    if (CreditEmoteDeliveredObjective(bot, state, step))
        return;

    // ... or by standing inside a scripted area trigger at the point: quest 58146's
    // "Teleport to Stormwind" is the Mechagon teleporter's OnUnitEnter.
    if (EnterObjectiveAreaTrigger(bot, state, step))
        return;

    // An AREATRIGGER objective ("explore the Fargodeep Mine") is credited only
    // when the *client* reports entering the trigger the quest is bound to
    // (CMSG_AREA_TRIGGER). A socket-less bot never sends that
    // packet, so the objective stayed at zero: the step advanced, and its turn-in
    // then looped between rewind and retry forever, wedging the whole Goldshire
    // chain behind it.
    //
    // The client stand-in (BotMgr::ReportAreaTriggers) sends that packet for every
    // trigger the bot walks into, whatever it is doing, so this step only gets the
    // bot there: into a bound trigger near the guide's point, else to the point
    // itself, and waits for the objective. Nothing here credits it.
    if (step.QuestId && NeedsExplorationCredit(bot, step.QuestId))
    {
        if (AnnounceQuestAreaTrigger(bot, state, step.QuestId))
            return;

        // Walk the guide's own point first: that is where Zygor says to go for
        // this objective, and unlike the bound triggers it is on the surface.
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                WalkToTarget(bot, state, x, y, z);
                return;
            }
        }

        std::string detail;
        for (uint32 triggerId : GetQuestAreaTriggers(step.QuestId))
            detail += (detail.empty() ? "" : "; ") + DescribeAreaTrigger(sAreaTriggerStore.LookupEntry(triggerId));
        if (!detail.empty())
        {
            // Bound rows exist, but the bot stands at the guide point and inside none of
            // them (none sits within reach of the point): a data defect. Nothing credits
            // the objective without the client packet, so it is reported, not credited.
            RecordProblem(bot, state, step.QuestId, PROBLEM_AREATRIGGER_STALE, detail);
            BOT_QUEST_DIAG(bot, state, "at the guide point, outside every bound trigger: the exploration is not credited", detail);
            return;
        }
    }

    // The step's own objective is a MONSTER objective whose creature has no spawn and is named by a
    // KILL_CREDIT/KILL_CREDIT2 spell that a creature's SmartAI casts (the Soothsayer of quest 24489 casts it
    // ~13 s after a periodic aura's spell hits it within 10 yd). The kill credit lands on players near the
    // caster, so the bot walks to the nearest such caster and waits there, bounded by the step's interaction
    // budget (the step watchdog). No caster in reach: the step advances as before.
    float nearX = 0.0f, nearY = 0.0f, nearZ = 0.0f;
    if (step.QuestId && step.ObjectiveIndex >= 1 && step.HasCoordinate()
        && sBotGuideMgr->ResolveCoordinate(bot, step, nearX, nearY, nearZ) && bot->GetExactDist2d(nearX, nearY) <= 40.0f)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex);
        uint16 const slot = bot->FindQuestSlot(step.QuestId);
        if (objective && slot < MAX_QUEST_LOG_SIZE && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
            && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
            && objective->StorageIndex >= 0 && !bot->IsQuestObjectiveComplete(slot, quest, *objective)
            && !CreatureEntryIsSpawned(uint32(objective->ObjectID)))
        {
            Creature* caster = nullptr;
            for (Creature* found : NearestOfEachEntry(bot, GetCreditCasterEntries(uint32(objective->ObjectID)), 60.0f, true))
                if (found)
                    if (!caster || bot->GetExactDist2d(found) < bot->GetExactDist2d(caster))
                        caster = found;
            if (caster)
            {
                float const dist = bot->GetExactDist2d(caster);
                if (dist > 4.0f)
                {
                    BOT_QUEST_DIAG(bot, state, "walking to the credit caster of the objective",
                        "creature " + std::to_string(caster->GetEntry()) + " " + std::to_string(uint32(dist))
                        + " yd (2D) away, objective creature " + std::to_string(objective->ObjectID));
                    WalkToTarget(bot, state, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
                    return;
                }
                if (bot->isMoving())
                    bot->StopMoving();
                BOT_QUEST_DIAG(bot, state, "waiting at the credit caster for the objective",
                    "creature " + std::to_string(caster->GetEntry()) + " (SmartAI casts the kill-credit spell of creature "
                    + std::to_string(objective->ObjectID) + ") " + Trinity::StringFormat("{:.1f}", dist) + " yd (2D) away");
                return;
            }
        }
    }

    if (step.HasCoordinate())
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool atPoint = false;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            BOT_QUEST_DIAG(bot, state, "objective coordinate could not be resolved");
        else if (WithinStepArriveRadius(bot, step, x, y, z))
        {
            atPoint = true;
            BOT_QUEST_DIAG(bot, state, "objective hint reached within the guide's arrive radius",
                Trinity::StringFormat("{:.1f} yd (2D) of {:.0f}", bot->GetExactDist2d(x, y), step.ArriveRadius));
        }
        else if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE || BotTravelMgr::InAir(bot))
        {
            WalkToTarget(bot, state, x, y, z);   // the point is reached on the ground
            return;
        }
        else
        {
            atPoint = true;
            if (!step.QuestId || !AwaitsQuestCompletionEvent(bot, step.QuestId))
                BOT_QUEST_DIAG(bot, state, "objective hint reached, nothing left to credit");
        }

        // An extra action button (an OVERRIDE_SPELLS aura the point gives) whose spell credits an open
        // objective of the step's quest is pressed here, and the step waits while what it started runs.
        if (atPoint && step.QuestId && CastOverrideSpellForObjective(bot, state, step))
            return;

        // A quest completed by an event (QUEST_FLAGS_COMPLETION_EVENT / COMPLETION_AREA_TRIGGER) whose
        // objectives are all done - quest 26290 has none - is credited by what happens at the point: trigger 5994's
        // scene on Mortwake's Tower casts its credit spell some 55 s after the bot steps in. Advancing would put the
        // bot on the turn-in with the quest incomplete (objective_no_credit); it waits at the point instead, bounded
        // by the step's interaction budget (Bot.Questing.ObjectiveTimeout). DoHint's status check above advances it
        // once the quest is complete.
        // A later step of the same quest (12687's `use`, 13562's `click`, 27261's `kill`) delivers the event
        // instead: the step advances to it, as before.
        if (atPoint && step.QuestId && AwaitsQuestCompletionEvent(bot, step.QuestId)
            && !LaterStepDeliversQuest(state, step.QuestId))
        {
            BOT_QUEST_DIAG(bot, state, "at the point, waiting for the quest's completion event",
                "quest " + std::to_string(step.QuestId) + " incomplete, no objective left");
            return;
        }

        // The row's own objective (`|q Q/N`) is an open MONSTER objective whose creature has no spawn (a credit
        // placeholder such as "Kill Credit: Find Eggs [DNT]") and no later row of the quest names that objective:
        // nothing the route does afterwards can credit it, and what credits it is at the point (a creature's SmartAI
        // line-of-sight credit). The bot waits there, bounded by the step's interaction budget
        // (Bot.Questing.ObjectiveTimeout); the cursor leaves the row once the objective is full (IsStepSatisfied).
        if (atPoint && step.QuestId && step.ObjectiveIndex >= 1 && state.Route
            && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
            QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex);
            uint16 const slot = bot->FindQuestSlot(step.QuestId);
            bool laterRowNamesIt = false;
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && !laterRowNamesIt; ++i)
            {
                BotGuideStep const& later = state.Route->Steps[i];
                if (later.QuestId != step.QuestId)
                    continue;
                if (later.Action == BotGuideAction::TurnIn)
                    break;
                laterRowNamesIt = later.ObjectiveIndex == step.ObjectiveIndex;
            }
            if (!laterRowNamesIt && objective && slot < MAX_QUEST_LOG_SIZE && objective->Type == QUEST_OBJECTIVE_MONSTER
                && objective->ObjectID > 0 && objective->StorageIndex >= 0 && !bot->IsQuestObjectiveComplete(slot, quest, *objective)
                && !CreatureEntryIsSpawned(uint32(objective->ObjectID)))
            {
                if (bot->isMoving())
                    bot->StopMoving();
                BOT_QUEST_DIAG(bot, state, "at the point, waiting for the row's own objective credit",
                    "quest " + std::to_string(step.QuestId) + " objective " + std::to_string(objective->ID)
                    + " (creature " + std::to_string(objective->ObjectID) + " has no spawn; no later row names it)");
                return;
            }
        }
    }
    else
    {
        BOT_QUEST_DIAG(bot, state, "objective step without a coordinate, no usable quest item and no matching NPC");

        // ... unless that is *all* this quest's route gives the controller. The
        // guide's own line for such a quest is an interaction the compiler did not
        // carry: Zygor's `Begin the Mind Vision |invehicle` (quest 26773) is the
        // shape - the `|invehicle` marker is on a sibling line the compiler maps to
        // an `objective` step of its own (with no `|q`), so the step the bot lands
        // on names the quest's objective and carries no coordinate, no NPC, no
        // gameobject and no item. Walking the route to its turn-in and rewinding
        // three times (three `Bot.Questing.TurnInTimeout` budgets, 9 minutes at the
        // default) cannot change that: the rewind target is this same no-op step.
        // Record *that* instead of an objective failure, and give the quest up now.
        if (step.QuestId && !QuestHasActionableStep(state, step.QuestId))
        {
            std::string const undeliverable = DescribeUndeliverableObjectives(bot, step.QuestId);
            if (!undeliverable.empty())
            {
                std::string const detail = "the step this quest's objective lands on is an objective with no"
                    " coordinate, no NPC, no gameobject and no item, so the controller never runs it (the"
                    " guide's own line for it is an interaction the compiled route does not carry - Zygor's"
                    " `|invehicle` vehicle/scene step is the shape); " + undeliverable;

                RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                return;
            }
        }
    }

    // The controller has nothing left to try at this step. If the quest still has
    // an incomplete objective whose *type* it cannot credit at all (a GAMEOBJECT
    // without a usable quest item, CRITERIA_TREE, PROGRESS_BAR), that is a
    // structural defect - and this is exactly where such a step would vanish
    // silently, because the controller just advances. A quest whose remaining
    // objectives are of handleable types (MONSTER, ITEM, AREATRIGGER, ...) is not
    // recorded: "hint reached, nothing left to credit" is normal for those.
    if (step.QuestId)
    {
        std::string const unhandled = DescribeUnhandledObjectives(bot, step.QuestId);

        // A later row of the quest (before its turn-in) is where such an objective gets credited (the delve's
        // criteria objectives follow the rows that open its supplies): only the quest's last row fails on it.
        bool laterQuestRow = false;
        if (!unhandled.empty() && state.Route)
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
            {
                BotGuideStep const& later = state.Route->Steps[i];
                if (later.QuestId != step.QuestId)
                    continue;
                if (later.Action == BotGuideAction::TurnIn)
                    break;
                if (later.Action != BotGuideAction::Accept)
                {
                    laterQuestRow = true;
                    break;
                }
            }

        if (!unhandled.empty() && !laterQuestRow)
        {
            // An objective no handler can credit is a defect - stop, not skip.
            RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            return;
        }
    }

    // The hint was reached and its quest's remaining objectives are of handled types: the
    // steps that credit them follow (a normal advance).
    Advance(bot, state);
}

void BotQuestMgr::DoHome(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool const havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);

    // A repeated `home <inn>`: already bound near this point.
    if (havePoint && bot->m_homebind.GetMapId() == bot->GetMapId() && bot->m_homebind.GetExactDist(x, y, z) <= 50.0f)
    {
        BOT_QUEST_DIAG(bot, state, "hearthstone already bound within 50 yd of the home step point");
        Advance(bot, state);
        return;
    }

    // The innkeeper is searched around the step point (walk there when it is not loaded).
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    constexpr float INN_RANGE = 30.0f;
    Creature* inn = nullptr;
    float best = 0.0f;
    auto consider = [&](Creature* c)
    {
        float const d = c->GetExactDist(px, py, pz);
        if (d <= INN_RANGE && (!inn || d < best))
        {
            inn = c;
            best = d;
        }
    };

    std::list<Creature*> nearby;
    if (step.NpcId)
    {
        FindCreatureOptions opts;
        opts.CreatureId = step.NpcId;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            consider(c);
    }
    if (!inn)
    {
        nearby.clear();
        FindCreatureOptions opts;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (c->HasNpcFlag(UNIT_NPC_FLAG_INNKEEPER))
                consider(c);
    }

    if (!inn)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "walking to the innkeeper point for a home step",
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }
        BOT_QUEST_DIAG(bot, state, "no innkeeper (entry " + std::to_string(step.NpcId) + " or any) within 30 yd of the home step point");
        FailStep(bot, state, 0, STOP_HOME_NO_INNKEEPER, "no innkeeper (entry " + std::to_string(step.NpcId)
            + " or any) within 30 yd of the home step point");
        return;
    }

    if (bot->GetDistance(inn) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to innkeeper '" + inn->GetName() + "' (entry "
            + std::to_string(inn->GetEntry()) + ") to bind", std::to_string(uint32(bot->GetDistance(inn))) + " yd away");
        WalkToTarget(bot, state, inn->GetPositionX(), inn->GetPositionY(), inn->GetPositionZ());
        return;
    }

    bot->GetSession()->SendBindPoint(inn);

    if (bot->m_homebind.GetMapId() == inn->GetMapId() && bot->m_homebind.GetExactDist(inn) <= 50.0f)
        GuideEv("interact", "use", bot, state).UInt("entry", inn->GetEntry()).Str("guid", inn->GetGUID().ToString()).UInt("quest", 0)
            .Str("result", "bound_hearthstone").Str("kind", "inn").UInt("home_map", bot->m_homebind.GetMapId())
            .Real("home_x", bot->m_homebind.GetPositionX()).Real("home_y", bot->m_homebind.GetPositionY())
            .Real("home_z", bot->m_homebind.GetPositionZ()).Emit();
    else
        BOT_QUEST_DIAG(bot, state, "bind at '" + inn->GetName() + "' did not move the homebind (instance map or refused)");
    Advance(bot, state);
}

void BotQuestMgr::DoBuy(Player* bot, State& state, BotGuideStep const& step)
{
    // The buy step: any outcome but a walk moves the route on (a failure is one event, then the step is skipped),
    // except a vendor that does not sell the item: the quest cannot be finished from here, so the step stops.
    char const* reason = "";
    BuyResult const result = BuyCore(bot, state, step, "buy_step", reason);
    if (result == BuyResult::Failed && !strcmp(reason, STOP_BUY_NOT_SOLD))
    {
        FailStep(bot, state, step.QuestId, STOP_BUY_NOT_SOLD, "vendor " + std::to_string(step.NpcId)
            + " does not sell item " + std::to_string(step.ItemId));
        return;
    }
    // A purchase credits a creature objective of the row's quest that nothing in the world data credits: the
    // mechanic skip counts it once the item is in the bags.
    if (result == BuyResult::Done && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetItemCount(step.ItemId))
        MechanicSkipObjectives(bot, state, step);
    if (result != BuyResult::Walking)
        Advance(bot, state);
}

BotQuestMgr::BuyResult BotQuestMgr::BuyCore(Player* bot, State& state, BotGuideStep const& step, char const* from, char const*& failReason, float const* point)
{
    uint32 const itemId = step.ItemId;
    uint32 const vendorEntry = step.NpcId;
    uint32 const questId = step.QuestId;

    // One outcome: a structured event, then the route moves on (never FailStep).
    auto skip = [&](char const* reason)
    {
        GuideEv("buy", reason, bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
            .UInt("quest_id", questId).UInt("count", 0).UInt("copper", 0).Str("from", from).Emit();
        failReason = reason;
        return BuyResult::Failed;
    };

    if (!vendorEntry || !itemId)
        return skip("no_vendor");

    // Want: the objective's amount (the row's 1-based ObjectiveIndex, as everywhere else) less what the bot holds.
    int64 required = 1;
    QuestObjective const* boundObjective = nullptr;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
    {
        auto const& objectives = quest->GetObjectives();
        QuestObjective const* found = nullptr;
        if (step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= objectives.size())
        {
            QuestObjective const& objective = objectives[size_t(step.ObjectiveIndex - 1)];
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId)
                found = &objective;
        }
        // The collect fallback's row names another objective: take the quest's item objective for this item.
        if (!found)
            for (QuestObjective const& objective : objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId)
                {
                    found = &objective;
                    break;
                }
        if (found)
        {
            required = found->Amount;
            // A quest-bound item is never stored: the objective counter is what the purchase fills.
            if (found->Flags2 & QUEST_OBJECTIVE_FLAG_2_QUEST_BOUND_ITEM)
                boundObjective = found;
        }
    }
    int64 const held = boundObjective ? int64(bot->GetQuestObjectiveData(*boundObjective)) : int64(bot->GetItemCount(itemId));
    int64 const want = required - held;
    if (want <= 0)
    {
        BOT_QUEST_DIAG(bot, state, "buy step: the bot already holds the item");
        return BuyResult::Done;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool havePoint = false;
    if (point)
    {
        x = point[0]; y = point[1]; z = point[2];
        havePoint = true;
    }
    else
        havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    // The guide's point can be a stop on the way to the vendor: the vendor in sight nearest the point is the one meant.
    Creature* vendor = nullptr;
    {
        std::list<Creature*> nearby;
        FindCreatureOptions opts;
        opts.CreatureId = vendorEntry;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (!vendor || c->GetExactDist(px, py, pz) < vendor->GetExactDist(px, py, pz))
                vendor = c;
    }

    if (!vendor)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "walking to the vendor point for a buy step", std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return BuyResult::Walking;
        }
        return skip("no_vendor");
    }

    if (bot->GetDistance(vendor) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to vendor '" + vendor->GetName() + "' (entry " + std::to_string(vendorEntry) + ") to buy",
            std::to_string(uint32(bot->GetDistance(vendor))) + " yd away");
        WalkToTarget(bot, state, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ());
        return BuyResult::Walking;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    VendorItemData const* vItems = vendor->GetVendorItems();
    uint32 index = 0;
    VendorItem const* vItem = nullptr;
    if (vItems)
        for (uint32 i = 0; i < vItems->GetItemCount(); ++i)
            if (VendorItem const* candidate = vItems->GetItem(i); candidate && candidate->item == itemId && candidate->Type == ITEM_VENDOR_TYPE_ITEM)
            {
                vItem = candidate;
                index = i;
                break;
            }
    if (!proto || !vItem)
        return skip("not_sold");
    if (vItem->ExtendedCost)
        return skip("extended_cost");

    // The price TC charges (Player::BuyItemFromVendorSlot): base per item x count, reputation discount, aura modifier.
    uint32 const stack = std::max<uint32>(1, proto->GetBuyCount());
    auto priceOf = [&](uint32 count) -> uint64
    {
        uint64 basePrice = proto->GetBuyPrice();
        if (!basePrice)
            return 0;
        uint64 price = uint64(double(basePrice) / stack * count);
        price = uint64(floor(price * bot->GetReputationPriceDiscount(vendor)));
        price = std::max(uint64(1), price);
        if (float priceMod = bot->GetTotalAuraModifier(SPELL_AURA_MOD_VENDOR_ITEMS_PRICES))
            price -= CalculatePct(price, priceMod);
        return price;
    };
    uint32 const chunks = uint32((want + stack - 1) / stack);
    uint64 const need = priceOf(stack) * chunks;
    if (bot->GetMoney() < need)
        return skip("could_not_afford");

    uint64 const moneyBefore = bot->GetMoney();
    uint32 bought = 0;
    std::string refusal;
    for (uint32 i = 0; i < chunks; ++i)
    {
        // The return value is "limited stock" (maxcount != 0), not success: the purchase is what grew - the item count,
        // or the objective counter of a quest-bound item. The core stores a real item instead when it does not credit
        // the bound objective (an earlier sequenced objective still open), so both are read.
        auto objectiveNow = [&]() -> uint32 { return boundObjective ? uint32(bot->GetQuestObjectiveData(*boundObjective)) : 0; };
        uint32 const itemsBefore = bot->GetItemCount(itemId);
        uint32 const creditBefore = objectiveNow();
        bot->GetSession()->SetBotRefusal({});
        bot->BuyItemFromVendorSlot(vendor->GetGUID(), index, itemId, stack, NULL_BAG, NULL_SLOT);
        uint32 const itemsAfter = bot->GetItemCount(itemId);
        uint32 const creditAfter = objectiveNow();
        uint32 const gained = (itemsAfter > itemsBefore ? itemsAfter - itemsBefore : 0)
            + (creditAfter > creditBefore ? creditAfter - creditBefore : 0);
        if (!gained)
        {
            refusal = bot->GetSession()->GetBotRefusal();
            break;
        }
        bought += gained;
    }
    uint64 const spent = moneyBefore - bot->GetMoney();
    if (!bought)
    {
        GuideEv("buy", "buy_refused", bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
            .UInt("quest_id", questId).UInt("count", 0).UInt("copper", 0).Str("from", from)
            .Str("reason", !refusal.empty() ? refusal : boundObjective ? "none_sent_objective_not_credited" : "none_sent").Emit();
        failReason = "buy_refused";
        return BuyResult::Failed;
    }

    GuideEv("buy", "bought", bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
        .UInt("quest_id", questId).UInt("count", bought).UInt("copper", spent).Str("from", from).Emit();
    return BuyResult::Done;
}

/// Item -> gold-priced vendor entries, built once from the vendor store.
std::vector<uint32> const& BotQuestMgr::GetItemGoldVendors(uint32 itemId)
{
    static std::unordered_map<uint32, std::vector<uint32>> const index = []
    {
        std::unordered_map<uint32, std::vector<uint32>> out;
        for (auto const& [entry, data] : sObjectMgr->GetCacheVendorItemContainer())
            for (VendorItem const& vi : data.m_items)
                if (vi.Type == ITEM_VENDOR_TYPE_ITEM && !vi.ExtendedCost)
                    out[vi.item].push_back(entry);
        return out;
    }();
    static std::vector<uint32> const none;
    auto itr = index.find(itemId);
    return itr == index.end() ? none : itr->second;
}

GameObject* BotQuestMgr::PickClickObject(Player* bot, std::vector<uint32> const& entries, uint32 questId /*= 0*/,
    uint32 ownEntry /*= 0*/, State const* state /*= nullptr*/) const
{
    // An object whose own GAMEOBJECT objective of the step's quest the bot already filled is spent for this quest.
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    auto objectiveFilled = [bot, quest](GameObject* go)
    {
        if (!quest || bot->GetQuestStatus(quest->GetQuestId()) != QUEST_STATUS_INCOMPLETE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && uint32(objective.ObjectID) == go->GetEntry())
                return bot->GetQuestObjectiveData(objective) >= objective.Amount;
        return false;
    };

    std::vector<GameObjectTemplate const*> templates;
    for (uint32 entry : entries)
        if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(entry))
            templates.push_back(info);
    if (templates.empty())
        return nullptr;

    std::list<GameObject*> candidates;
    FindGameObjectOptions options;
    if (std::all_of(templates.begin(), templates.end(), [&](GameObjectTemplate const* t) { return t->type == templates.front()->type; }))
        options.GameObjectType = GameobjectTypes(templates.front()->type);
    bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, options);

    // A use that leaves the object active until a reset: the button/door/goober state, or a lock key spell. The state
    // read is the one this bot sees: a multi-interact object keeps its use per player, and stays ready for the others.
    auto leftUsed = [bot, questId, state, &objectiveFilled](GameObject* go)
    {
        if (objectiveFilled(go))
            return true;
        // A multi-interact goober this bot used for the quest takes no second use, whatever state it shows.
        if (state && state->UsedGooberQuest == questId && IsSpentGoober(bot, *state, go))
            return true;
        if (go->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY)
            return false;
        GameobjectTypes const type = go->GetGoType();
        return type == GAMEOBJECT_TYPE_BUTTON || type == GAMEOBJECT_TYPE_DOOR || type == GAMEOBJECT_TYPE_GOOBER
            || GetLockKeySpell(go);
    };

    // The entries named come first, as DoClick's own search: a same-named object stands in only for one left used.
    GameObject* nearestOwn = nullptr;
    GameObject* nearestNamed = nullptr;
    GameObject* nearestAlike = nullptr;
    GameObject* nearestReady = nullptr;
    for (GameObject* candidate : candidates)
    {
        bool const named = std::find(entries.begin(), entries.end(), candidate->GetEntry()) != entries.end();
        bool const alike = named || std::any_of(templates.begin(), templates.end(), [&](GameObjectTemplate const* t)
            { return t->type == candidate->GetGoType() && t->name == candidate->GetGOInfo()->name; });
        if (!alike || candidate->IsInvisibleDueToDespawn(bot))
            continue;
        float const dist = bot->GetDistance(candidate);
        if (ownEntry && candidate->GetEntry() == ownEntry && !leftUsed(candidate)
            && (!nearestOwn || dist < bot->GetDistance(nearestOwn)))
            nearestOwn = candidate;
        if (named && (!nearestNamed || dist < bot->GetDistance(nearestNamed)))
            nearestNamed = candidate;
        if (!nearestAlike || dist < bot->GetDistance(nearestAlike))
            nearestAlike = candidate;
        if (!leftUsed(candidate) && (!nearestReady || dist < bot->GetDistance(nearestReady)))
            nearestReady = candidate;
    }
    if (nearestOwn)
        return nearestOwn;
    if (nearestNamed && !leftUsed(nearestNamed))
        return nearestNamed;
    if (nearestReady)
        return nearestReady;
    return nearestNamed ? nearestNamed : nearestAlike;
}

bool BotQuestMgr::WalkOutOfHeldCreaturePull(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.SpellClickGuid.IsEmpty() || !bot->IsAlive() || bot->IsInCombat())
        return false;
    Creature const* creature = ObjectAccessor::GetCreature(*bot, state.SpellClickGuid);
    if (!creature || !creature->IsAlive())
        return false;
    SpellInfo const* pull = nullptr;
    for (auto const& [entry, click] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
        if (Aura const* held = bot->GetAura(click.spellId, bot->GetGUID());
            held && creature->HasAura(click.spellId, bot->GetGUID()) && held->GetSpellInfo()->HasAura(SPELL_AURA_PERIODIC_DUMMY)
            && !held->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Moving))
            pull = held->GetSpellInfo();
    if (!pull)
        return false;
    if (bot->isMoving())
        return true;    // the pull ends with the credit or with the aura

    // The distance is the spell script's: a walk that ended short of it is followed by a longer one.
    constexpr float PULL_WALK_YD = 14.0f;
    float const fromYd = bot->GetExactDist2d(creature);
    float const angle = fromYd > 0.5f ? creature->GetAbsoluteAngle(bot) : bot->GetOrientation();
    float px = 0.0f;
    float py = 0.0f;
    float pz = 0.0f;
    creature->GetNearPoint(bot, px, py, pz, fromYd + PULL_WALK_YD, angle);
    InteractEv("click", bot, state, creature->GetEntry(), creature->GetGUID(), step.QuestId, "pull_walk")
        .UInt("spell", pull->Id).Real("yd", fromYd + PULL_WALK_YD).Real("from_yd", fromYd).Emit();
    WalkToTarget(bot, state, px, py, pz);
    return true;
}

bool BotQuestMgr::WalkOutOfHeldPull(Player* bot, State& state, BotGuideStep const& step)
{
    // A `click` step whose object's use left the bot holding it: an aura of the object's own use spell that ticks a
    // periodic dummy and that moving does not break (a channel that credits when the user walks away from the
    // object). The credit comes from the walk, so the bot walks
    // away from the object while the aura lasts instead of standing in the channel until it expires.
    if (WalkOutOfHeldCreaturePull(bot, state, step))
        return true;
    if (!bot || state.ClickCastStep != state.Step || !step.QuestId || !step.GameObjectId || bot->isMoving()
        || GetQuestObjectiveTotal(bot, step.QuestId) != state.ClickCastBefore)
        return false;
    GameObject* go = state.GameObjectTarget.IsEmpty() ? nullptr : ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
    if (!go || go->GetEntry() != step.GameObjectId)
        go = bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true);
    GameObjectTemplate const* info = go ? go->GetGOInfo() : nullptr;
    if (!info || info->type != GAMEOBJECT_TYPE_GOOBER || !info->goober.spell)
        return false;
    Aura const* held = bot->GetAura(info->goober.spell);
    if (!held || !held->GetSpellInfo()->HasAura(SPELL_AURA_PERIODIC_DUMMY)
        || held->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Moving))
        return false;

    // The pull's distance is the object's script's, not the data's: each walk goes PULL_WALK_YD beyond where the bot
    // stands, so a walk that ended short of the credit is followed by a longer one.
    constexpr float PULL_WALK_YD = 12.0f;
    float const fromYd = bot->GetExactDist2d(go);
    float const angle = fromYd > 0.5f ? go->GetAbsoluteAngle(bot) : bot->GetOrientation();
    float px = 0.0f;
    float py = 0.0f;
    float pz = 0.0f;
    go->GetNearPoint(bot, px, py, pz, fromYd + PULL_WALK_YD, angle);
    InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "pull_walk")
        .UInt("spell", info->goober.spell).Real("yd", fromYd + PULL_WALK_YD).Real("from_yd", fromYd).Emit();
    WalkToTarget(bot, state, px, py, pz);
    return true;
}

// True when the bot's own GAMEOBJECT objective of the quest for this entry is already full.
static bool GameObjectObjectiveFull(Player* bot, uint32 questId, uint32 entry)
{
    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && uint32(objective.ObjectID) == entry)
            return bot->GetQuestObjectiveData(objective) >= objective.Amount;
    return false;
}

namespace
{
    constexpr float BOT_CLICK_IN_RANGE_SEARCH_YD = 30.0f;   // past every click object's interaction box
}

void BotQuestMgr::DoClick(Player* bot, State& state, BotGuideStep const& step)
{
    // DoClick re-enters itself once per substitution (several ids, same-name alias, sibling objective, ready object);
    // a chain of substitutions that never settles stops here instead of exhausting the map thread's stack.
    static thread_local uint32 clickDepth = 0;
    struct DepthScope
    {
        DepthScope() { ++clickDepth; }
        ~DepthScope() { --clickDepth; }
    } depthScope;
    if (clickDepth > 6)
    {
        InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "substitution_loop").Emit();
        return;
    }

    // The spell of the object just used is still casting: the walk to the next object would interrupt it.
    constexpr uint32 GAMEOBJECT_CAST_MAX_MS = 10000;
    if (state.GameObjectUseMs && getMSTimeDiff(state.GameObjectUseMs, getMSTime()) < GAMEOBJECT_CAST_MAX_MS
        && bot->IsNonMeleeSpellCast(false))
        return;

    // The row's own objective counts a creature nothing spawns or credits, and its object is not there: a client-side
    // mechanic, credited at the row's point.
    if (step.GameObjectId && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && !bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE))
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            && MechanicSkipRowObjective(bot, state, step))
            return;

    // A `click` step carries the gameobject Zygor's line clicks (`click Kurzen
    // Cage##4154` -> 204828). Without one (a hand-written row, or
    // a route compiled without it) the step is an objective step walking to its own point.
    if (!step.GameObjectId)
    {
        DoHint(bot, state, step);
        return;
    }

    // The click names a creature when the row's own objective is a MONSTER objective of that same id: the guide's
    // `##id` is the creature's, and a gameobject template sharing the number is a different object. The row is that
    // creature's interaction, run as the `objective` row of that objective (the creature's own gossip credit, or the
    // creature whose gossip hello gives it), not a gameobject use.
    if (step.TargetIds.empty() && step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && own->Type == QUEST_OBJECTIVE_MONSTER && uint32(own->ObjectID) == step.GameObjectId
            && sObjectMgr->GetCreatureTemplate(step.GameObjectId))
        {
            BotGuideStep creatureStep = step;
            creatureStep.Action = BotGuideAction::Objective;
            creatureStep.NpcId = 0;
            creatureStep.GameObjectId = 0;
            DoHint(bot, state, creatureStep);
            return;
        }

    // The row's own objective (`|q Q/N`) full while the quest's others are open is the row done: clicking on
    // only loots what the full objective no longer takes. A chest that sources a short item objective of the quest
    // is still looted: the row is done by the chest's item (IsBoundStepDone).
    if (StepOwnObjectiveFull(bot, step, step.QuestId)
        && !ChestSourcesShortItemObjective(bot, step.QuestId, step.GameObjectId))
    {
        BOT_QUEST_DIAG(bot, state, "objective " + std::to_string(step.ObjectiveIndex) + " of quest "
            + std::to_string(step.QuestId) + " is full; the row is done");
        Advance(bot, state);
        return;
    }

    // A disguise the quest's earlier row put on is put on again before the click when it has dropped.
    if (step.TargetIds.empty() && CastOverrideSpellForAura(bot, state, step))
        return;

    // A click line naming several `##ids` clicks the nearest spawned one of them (the
    // nearest one not left used by an earlier click, when one is).
    // The step's own GAMEOBJECT objective names which of them credits it, so its object is preferred.
    // A row whose objective is a progress bar (or a part of one) also clicks every object that fills the bar, after the
    // ones it names: the bar takes any mix of them, and the named object alone can be a few slow respawns.
    // The picked object is passed on as the row's single target (TargetIds of one), which this expansion leaves alone.
    std::vector<uint32> clickEntries = step.TargetIds.empty() ? step.GameObjectEntries() : step.TargetIds;
    if (step.TargetIds.empty() && step.QuestId && step.ObjectiveIndex >= 1)
        if (Quest const* const barQuest = sObjectMgr->GetQuestTemplate(step.QuestId))
            AddProgressBarGatherTargets(bot, step.QuestId, GetGuideQuestObjective(barQuest, step.ObjectiveIndex), clickEntries);
    if (clickEntries.size() > 1 && step.TargetIds.size() <= 1)
    {
        // The object whose lock key cast or loot view this row is waiting on, or the loot source it holds, stays the
        // target until that use resolves.
        GameObject* pick = nullptr;
        auto const keep = [&](ObjectGuid guid)
        {
            if (GameObject* held = ObjectAccessor::GetGameObject(*bot, guid);
                held && std::find(clickEntries.begin(), clickEntries.end(), held->GetEntry()) != clickEntries.end())
                pick = held;
        };
        if (state.ClickCastStep == state.Step && !state.GameObjectTarget.IsEmpty()
            && (BotTravelMgr::WaitsOutCast(bot) || bot->GetLootGUID() == state.GameObjectTarget))
            keep(state.GameObjectTarget);
        if (!pick && state.ClickLootStep == state.Step)
            keep(state.ClickLootSource);
        if (!pick)
            pick = PickClickObject(bot, clickEntries, step.QuestId, 0, &state);
        BotGuideStep single = step;
        if (pick)
            single.GameObjectId = pick->GetEntry();
        single.TargetIds = { single.GameObjectId };
        DoClick(bot, state, single);
        return;
    }
    if (step.TargetIds.size() > 1)
    {
        uint32 ownEntry = 0;
        if (step.QuestId && step.ObjectiveIndex >= 1)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_GAMEOBJECT
                && std::find(step.TargetIds.begin(), step.TargetIds.end(), uint32(own->ObjectID)) != step.TargetIds.end())
                ownEntry = uint32(own->ObjectID);
        GameObject* nearest = PickClickObject(bot, step.TargetIds, step.QuestId, ownEntry, &state);
        BotGuideStep single = step;
        single.TargetIds.clear();
        if (nearest)
            single.GameObjectId = nearest->GetEntry();
        DoClick(bot, state, single);
        return;
    }

    // An entry the world does not have is neither walkable nor usable, so the step
    // is skipped *with a reason* rather than walked (or held) forever: this is what
    // the 333 stale ids of the guide's own `click` lines hit when the compiler could
    // not resolve them (a compile without the world DB), and what a row naming an
    // object this data never had hits.
    if (!sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
    {
        InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "no_such_gameobject").Emit();
        FailStep(bot, state, step.QuestId, STOP_CLICK_NO_GAMEOBJECT, "the gameobject the click names (entry "
            + std::to_string(step.GameObjectId) + ") has no gameobject_template");
        return;
    }

    // The guide names one entry for objects a player tells apart only by place: Mardum's three Legion Gateway
    // Activators are 241751 (Ashtongue), 241756 (Coilskar) and 241757 (Shivarra), and every click line names 241757.
    // A player clicks the object in front of them: when no object of the named entry is in reach but one of the
    // same name and type is, the step clicks that one.
    if (GameObjectTemplate const* named = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
        named && !bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true))
    {
        std::list<GameObject*> candidates;
        FindGameObjectOptions options;
        options.GameObjectType = GameobjectTypes(named->type);
        bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, options);
        GameObject* alias = nullptr;
        for (GameObject* candidate : candidates)
            if (candidate->GetEntry() != step.GameObjectId && candidate->GetGOInfo()->name == named->name
                && !GameObjectObjectiveFull(bot, step.QuestId, candidate->GetEntry())
                && (!alias || bot->GetDistance(candidate) < bot->GetDistance(alias)))
                alias = candidate;
        if (alias)
        {
            if (state.GameObjectTarget != alias->GetGUID())
                InteractEv("click", bot, state, alias->GetEntry(), alias->GetGUID(), step.QuestId, "substituted_same_name")
                    .UInt("wanted_entry", step.GameObjectId).Emit();
            BotGuideStep aliased = step;
            aliased.GameObjectId = alias->GetEntry();
            DoClick(bot, state, aliased);
            return;
        }

        // Nor one of its name: a creature here whose spell click credits the row's quest stands in for the object.
        if (CreditSpellClickObjective(bot, state, step))
            return;

        // Nor a spell click: a gossip creature of the object's name stands in, when the row names the option to pick.
        if (step.QuestId && (step.GossipOptionId || !step.GossipOptionText.empty()))
        {
            std::list<Creature*> nearby;
            bot->GetCreatureListWithOptionsInGrid(nearby, BOT_NPC_SEARCH_RANGE, FindCreatureOptions());
            for (Creature* creature : nearby)
                if (creature->IsAlive() && creature->IsGossip() && bot->InSamePhase(creature) && creature->GetName() == named->name)
                {
                    BotGuideStep aliased = step;
                    aliased.Action = BotGuideAction::Talk;
                    aliased.NpcId = creature->GetEntry();
                    aliased.GameObjectId = 0;
                    if (CreditGossipSelectObjective(bot, state, aliased))
                        return;
                    break;
                }
        }
    }

    // A click line names one tablet-like object of a quest whose objectives are several gameobjects (one objective per
    // object, the line repeated per spot): once this entry's objective is full, the click goes to the quest's other
    // unfinished gameobject objective, whose object is the one that credits.
    if (step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
        {
            bool ownFull = false;
            uint32 sibling = 0;
            for (QuestObjective const& objective : quest->Objectives)
            {
                if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                    continue;
                bool const full = bot->GetQuestObjectiveData(objective) >= objective.Amount;
                if (uint32(objective.ObjectID) == step.GameObjectId)
                    ownFull = ownFull || full;
                else if (!full && !sibling && sObjectMgr->GetGameObjectTemplate(uint32(objective.ObjectID))
                    && bot->FindNearestGameObject(uint32(objective.ObjectID), BOT_GAMEOBJECT_SEARCH_RANGE, true))
                    sibling = uint32(objective.ObjectID);
            }
            if (ownFull && sibling)
            {
                if (state.GameObjectTarget.IsEmpty() || ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget) == nullptr
                    || ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget)->GetEntry() != sibling)
                    InteractEv("click", bot, state, sibling, ObjectGuid::Empty, step.QuestId, "substituted_objective")
                        .UInt("wanted_entry", step.GameObjectId).Emit();
                BotGuideStep aliased = step;
                aliased.GameObjectId = sibling;
                aliased.TargetIds.clear();
                DoClick(bot, state, aliased);
                return;
            }
        }

    if (step.QuestId)
        state.CurrentQuest = step.QuestId;

    // Where the object is: the step's own point first (the compiler copies it from
    // the guide block the click line belongs to), else the object's own spawn from
    // `world.gameobject`.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    if (havePoint)
        SnapClickPointToSpawn(bot, step, x, y, z);   // the object's own floor, as the step's trip takes
    else
        havePoint = FindGameObjectSpawn(bot, step.GameObjectId, x, y, z);

    // With the quest's GAMEOBJECT objective open, a multi-interact goober spent for this bot is no walk target while an
    // unused one is left.
    uint32 openObjectEntry = 0;
    bool const usesOncePerSpawn = step.QuestId && IsMultiInteractGoober(sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
        && FindIncompleteGameObjectObjective(bot, step.QuestId, openObjectEntry);
    if (usesOncePerSpawn)
        ResetUsedGoobers(state, step.QuestId);
    auto const spentGoober = [&](GameObject const* candidate)
    {
        return usesOncePerSpawn && IsSpentGoober(bot, state, candidate);
    };

    // A live instance of the named object, kept across ticks like every other
    // target. The search is the same one the objective paths use, so the object
    // cannot be missed just because the walk stopped a few yards short.
    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && (go->GetEntry() != step.GameObjectId || spentGoober(go)))
            go = nullptr;
    }

    // A click whose lock key spell is in flight, or whose effect's credit is still on
    // its way (the summoned citizen walking to its stalker): hold still - a walk would
    // interrupt the cast - and let the credit land before the next click.
    uint32 const nowMs = getMSTime();
    if (TakeClickCastLoot(bot, state, step))
        return;
    if (state.ClickCastStep == state.Step)
    {
        if (BotTravelMgr::WaitsOutCast(bot))
            return;

        // The use's own credit landed during the wait: the object credits through its own use, so the step's next use
        // waits for its credit again rather than taking the by-entry fallback.
        if (step.QuestId && state.ClickUseWaitStep == state.Step && GetQuestObjectiveTotal(bot, step.QuestId) != state.ClickCastBefore)
            state.ClickUseWaitStep = UINT32_MAX;

        // A quest-less use's cast waits for no credit: its effect is the step.
        if (step.QuestId && getMSTimeDiff(state.ClickCastMs, nowMs) < BOT_CLICK_CREDIT_WAIT_MS
            && GetQuestObjectiveTotal(bot, step.QuestId) == state.ClickCastBefore)
            return;

        // A quest-less use whose spell teleports, and the bot still stands where the cast started: the cast was
        // interrupted (an attacker's hit, a pull), so the object is used again rather than the step advanced with
        // the bot left on the wrong floor. Three uses per step, then the step advances as before.
        if (!step.QuestId && state.ClickCastUseStep == state.Step && state.ClickCastUses < BOT_CLICK_TELEPORT_USES
            && bot->GetExactDist(state.ClickCastFrom) < 2.0f)
            if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
                info && info->type == GAMEOBJECT_TYPE_SPELLCASTER)
                if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info->spellCaster.spell, bot->GetMap()->GetDifficultyID());
                    spell && (spell->HasEffect(SPELL_EFFECT_TELEPORT_UNITS)
                        || spell->HasEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN)))
                {
                    InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, 0, "cast_interrupted")
                        .UInt("spell", spell->Id).UInt("uses", state.ClickCastUses).Emit();
                    state.ClickCastStep = UINT32_MAX;
                    return;     // the next tick uses the object again
                }

        if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, step.QuestId ? "lock_key_finished" : "cast_finished")
                .Int("total_to", GetQuestObjectiveTotal(bot, step.QuestId))
                .Real("z", bot->GetPositionZ()).Emit();
            Advance(bot, state);
            return;
        }
    }

    // The item of the step's quest's ITEM objectives that a chest of `entry` yields and the bot is still short of.
    auto const shortLootItem = [&](uint32 entry) -> uint32
    {
        if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return 0;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), entry)
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    return uint32(objective.ObjectID);
        return 0;
    };
    auto const lootSkips = [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); };
    auto const lootSpent = [&](GameObject* chest)
    {
        Loot const* loot = chest->GetLootForPlayer(bot);
        return (loot && loot->isLooted()) || lootSkips(chest);
    };

    // The loot source this step entry chose stays its destination until it is looted, despawns or is found unusable.
    if (!go && state.ClickLootStep == state.Step)
    {
        GameObject* held = ObjectAccessor::GetGameObject(*bot, state.ClickLootSource);
        if (held && held->isSpawned() && held->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, held)
            && !lootSpent(held) && shortLootItem(held->GetEntry()))
            go = held;
        else
            state.ClickLootStep = UINT32_MAX;
    }

    // An object of the step's entry the bot already stands in range of is clicked from there, before any other is
    // walked to (a fuse on a beam the bot has landed on). A used object's state for the bot is not ready, so it is
    // not taken again.
    if (!go)
    {
        std::list<GameObject*> near;
        bot->GetGameObjectListWithEntryInGrid(near, step.GameObjectId, BOT_CLICK_IN_RANGE_SEARCH_YD);
        for (GameObject* each : near)
            if (each->IsWithinDistInMap(bot) && each->isSpawned() && !each->IsInvisibleDueToDespawn(bot)
                && each->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, each) && !lootSpent(each)
                && each->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY && !spentGoober(each) && (!go || bot->GetDistance(each) < bot->GetDistance(go)))
                go = each;
    }

    // After the first use the walk goes spawn by spawn: the nearest unused one, kept while others come into range.
    if (!go && usesOncePerSpawn && WalkToUnusedGooberSpawn(bot, state, step.QuestId, step.GameObjectId))
        return;

    // The approach lane planner's pick among the step's objects (the one with the cheapest way in, the one whose way
    // the target layer clears) is the one walked to and clicked.
    if (!go)
        if (ObjectGuid const planned = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); planned.IsGameObject())
            if (GameObject* pick = ObjectAccessor::GetGameObject(*bot, planned); pick && pick->GetEntry() == step.GameObjectId
                && pick->isSpawned() && !pick->IsInvisibleDueToDespawn(bot) && pick->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, pick) && !lootSpent(pick) && !spentGoober(pick))
                go = pick;

    if (!go)
        go = bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true);

    // A chest this step entry already emptied is not walked back to: the nearest unspent source of the item it was
    // looted for becomes the destination, and is held.
    if (go && lootSpent(go))
        if (uint32 const item = shortLootItem(go->GetEntry()))
            if (GameObject* next = FindItemSourceGameObject(bot, item, BOT_QUEST_ITEM_SEARCH_RANGE, false, lootSkips))
            {
                go = next;
                state.ClickLootStep = state.Step;
                state.ClickLootSource = next->GetGUID();
            }

    // An object opened by its lock key spell is clicked once per instance until it
    // resets (a Merchant Square Door stays open for its autoClose time): take the
    // nearest instance that is still closed, so a quest needing several clicks walks
    // from door to door instead of re-casting at an open one. The same for
    // a button, door or goober a use leaves active until its script resets it - an
    // Acherus Soul Prison (191577, 191580-191590, autoClose 0) stays active until its
    // freed Unworthy Initiate respawns, and a click on it then frees nobody - and among
    // the same-named objects too, since the guide pins one of them.
    if (go && go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY)
        if (GameObject* ready = PickClickObject(bot, { step.GameObjectId }, 0, 0, &state);
            ready && ready != go && ready->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY)
        {
            if (ready->GetEntry() != step.GameObjectId)
            {
                if (state.GameObjectTarget != ready->GetGUID())
                    InteractEv("click", bot, state, ready->GetEntry(), ready->GetGUID(), step.QuestId, "substituted_ready")
                        .UInt("wanted_entry", step.GameObjectId).UInt("used_guid", go->GetSpawnId()).Emit();
                state.GameObjectTarget = ready->GetGUID();
                BotGuideStep aliased = step;
                aliased.GameObjectId = ready->GetEntry();
                DoClick(bot, state, aliased);
                return;
            }
            go = ready;
        }

    // No object of the entry stands here while a creature of the same entry offers the bot a spell click: the guide's
    // `##id` is that creature's (the two template tables share the number), and the click is its spell click.
    if (!go && sObjectMgr->GetCreatureTemplate(step.GameObjectId)
        && SpellClickStepCreature(bot, state, step, { step.GameObjectId }, "click_creature", /*walkToSpawn*/ false))
        return;

    if (!go)
    {
        // Nothing of that entry is in the bot's grid yet. Walk to where the guide -
        // or the spawn table - says it is, and look again from there - once: a bot that
        // already stood there and found nothing keeps the hint fallback below (it walks
        // to a loot source of the objective's item, say), instead of being pulled back
        // to the empty point every other tick (Worgen Starter's Supply Crate 234563 for
        // quest 14094, whose real crates are 195306 spawns 20 yd off the point).
        if (havePoint && state.ClickAbsentStep != state.Step && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "walking to gameobject " + std::to_string(step.GameObjectId)
                + " for quest " + std::to_string(step.QuestId),
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }

        // The bot is where the object should be and it is not there: it is spawned
        // in another phase, is created dynamically by a script the world data does
        // not carry, or this map simply has none. Fall back to the step's own hint
        // handling - which is what the runtime did with this line before the click
        // was compiled - instead of holding the step on an object that is not here.
        // What the search could not see: an instance hidden by phase or not spawned, or none in the grid at all.
        std::string seen = "none in the grid even ignoring phases";
        FindGameObjectOptions anyPhase;
        anyPhase.GameObjectId = step.GameObjectId;
        anyPhase.IgnorePhases = true;
        if (GameObject const* hidden = bot->FindNearestGameObjectWithOptions(BOT_GAMEOBJECT_SEARCH_RANGE, anyPhase))
            seen = "an instance " + std::to_string(uint32(bot->GetDistance(hidden))) + " yd away, spawned "
                + (hidden->isSpawned() ? "yes" : "no") + ", in the bot's phase " + (bot->InSamePhase(hidden) ? "yes" : "no")
                + ", its phases [" + PhasingHandler::FormatPhases(hidden->GetPhaseShift()) + "], the bot's ["
                + PhasingHandler::FormatPhases(bot->GetPhaseShift()) + "]";
        BOT_QUEST_DIAG(bot, state, "no gameobject " + std::to_string(step.GameObjectId)
            + " within " + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd of the guide point for quest "
            + std::to_string(step.QuestId) + " (`click` step's object is not spawned here)", seen);
        state.ClickAbsentStep = state.Step;
        DoHint(bot, state, step);
        return;
    }

    // In range by the core's own rule for a click (the object's display box expanded
    // by its type's interaction distance), not a fixed radius from its origin.
    if (!go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to click for quest " + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return;
    }

    state.GameObjectTarget = go->GetGUID();

    // The two credit paths a spawn-less-objective step already takes, aimed at the
    // object the guide names: the quest's own GAMEOBJECT objective (the object's
    // `Use`, then `Player::KillCreditGO`), and then the
    // spawn-less MONSTER objective the object *delivers* (which needs
    // no script once the entry is known).
    if (step.QuestId && CreditGameObjectObjective(bot, state, step.QuestId, step.GameObjectId, step.GossipOptionId, step.GossipOptionText))
        return;

    if (step.QuestId && CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // An Allow Multi-Interact goober this bot has used stays active for it alone until it resets, and takes no second
    // use: a bound row leaves it for the group's other rows.
    if (GameObjectTemplate const* info = go->GetGOInfo(); step.Bound && info->type == GAMEOBJECT_TYPE_GOOBER
        && info->goober.AllowMultiInteract && go->GetGoState() == GO_STATE_READY && go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY)
    {
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "spent").Str("kind", "multi_interact").Emit();
        Advance(bot, state);
        return;
    }

    // A locked object whose lock names a key spell: a client's click casts that spell at
    // the object (CMSG_CAST_SPELL; Spell::EffectOpenLock then calls GameObject::Use), and
    // the spell's own effects are what the quest credits - Knocking (67869) at a Merchant
    // Square Door summons a Frightened Citizen whose walk to the evacuation stalker
    // credits quest 14098. `Use` alone skips the spell. While the step's quest is
    // incomplete the step holds and clicks the next closed instance after each credit.
    if (SpellInfo const* keySpell = GetLockKeySpell(go))
    {
        bool const questOpen = step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;

        if (go->GetGoState() != GO_STATE_READY)
        {
            BOT_QUEST_DIAG(bot, state, "waiting for gameobject '" + go->GetName() + "' (entry "
                + std::to_string(go->GetEntry()) + ") to close before casting its lock key spell "
                + std::to_string(keySpell->Id));
            return;
        }

        // The key spell has a cast time and the core refuses it while moving
        // (SPELL_FAILED_MOVING): the walk that brought the bot into range stops first,
        // and the cast goes out on the next tick from a standstill, as a player's would.
        if (bot->isMoving())
        {
            bot->StopMoving();
            return;
        }

        // The key spell is refused while mounted (SPELL_FAILED_NOT_MOUNTED): a player dismounts before the click.
        if (bot->IsMounted())
        {
            sBotTravelMgr->Dismount(bot);
            return;
        }

        int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
        SpellCastResult const result = bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs());
        if (result == SPELL_CAST_OK)
            BotReportGameObjectUse(bot, go);
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, result == SPELL_CAST_OK ? "cast_started" : "cast_refused")
            .Str("kind", "lock_key").UInt("spell", keySpell->Id).UInt("cast_result", uint32(result)).Int("total_from", before).Emit();
        if (result == SPELL_CAST_OK)
        {
            if (questOpen)
            {
                state.ClickCastStep = state.Step;
                state.ClickCastMs = nowMs;
                state.ClickCastBefore = before;
            }
            else
                Advance(bot, state);
            return;
        }
        // Refused: fall through to the plain use below, which advances the step.
    }

    // A chest whose loot holds the item of one of the step's quest's ITEM objectives
    // ("click Melithar's Stolen Bag" for quest 28715's five Stolen Bags 46700): a
    // client's click opens the loot window and takes the item, so the step loots it
    // through the same path as the item hunt (`LootQuestGameObject`: Use, the loot
    // view, StoreLootItem, release) instead of a bare `Use` that leaves the loot
    // unread. The step holds while the objective is short - each emptied spawn
    // despawns and the next tick takes the nearest one this bot has not emptied - and
    // advances once every such objective is full; a plain `Use` and `Advance` would
    // re-click the same spawn forever on a bound one-row group.
    if (step.QuestId && bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        uint32 lootItem = 0;
        bool sourced = false;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
            {
                if (objective.Type != QUEST_OBJECTIVE_ITEM || !IsItemSourceGameObject(uint32(objective.ObjectID), go->GetEntry()))
                    continue;
                sourced = true;
                if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                {
                    lootItem = uint32(objective.ObjectID);
                    break;
                }
            }

        if (sourced && !lootItem)
        {
            state.EvDoneWhy = "item_objectives_full";
            Advance(bot, state);
            return;
        }

        if (lootItem)
        {
            GameObject* source = go;
            bool const looted = [&] { Loot const* loot = source->GetLootForPlayer(bot); return loot && loot->isLooted(); }();
            if (looted || ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries()))
                source = FindItemSourceGameObject(bot, lootItem, BOT_QUEST_ITEM_SEARCH_RANGE, false,   // emptied: the next spawn
                    [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });

            if (source)
            {
                state.GameObjectTarget = source->GetGUID();
                state.ClickLootStep = state.Step;
                state.ClickLootSource = source->GetGUID();
                bool const inReach = bot->GetDistance(source) <= BOT_GAMEOBJECT_RANGE && source->IsAtInteractDistance(bot);
                QuestObjective const* const own = step.ObjectiveIndex >= 1
                    ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
                int32 const ownBefore = own ? bot->GetQuestObjectiveData(*own) : 0;
                if (LootQuestGameObject(bot, state, source, step.QuestId, lootItem))
                {
                    // The chest was opened in reach (its item goes to the bags with the loot view): the open spawnless
                    // MONSTER objective the row names (`|q Q/N`) is credited once, by entry with the chest's guid, as the
                    // bare-use fallback does for an unscripted object. Another spawnless objective of the quest is a
                    // later row's. A loot whose own completion effect raised the objective already gave the credit.
                    if (inReach && own && own->Type == QUEST_OBJECTIVE_MONSTER && !GameObjectIsScripted(source)
                        && bot->GetQuestObjectiveData(*own) == ownBefore)
                        for (uint32 const entry : GetSpawnlessMonsterObjectives(bot, step.QuestId))
                        {
                            if (entry != uint32(own->ObjectID))
                                continue;
                            InteractEv("use", bot, state, source->GetEntry(), source->GetGUID(), step.QuestId, "credited")
                                .Str("kind", "spawnless_objective").UInt("gameobject", source->GetEntry())
                                .UInt("objective_entry", entry).Emit();
                            bot->KilledMonsterCredit(entry, source->GetGUID());
                        }
                    // The loot that fills the quest closes the step it was taken for (as
                    // DoKill does for its last kill), rather than leaving it to be skipped
                    // as satisfied on the next tick.
                    if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE)
                    {
                        state.EvDoneWhy = "objectives_complete";
                        Advance(bot, state);
                    }
                    return;   // looted, or walking to it; the next tick re-reads the objective
                }
            }

            // No spawn in reach this bot has not emptied, or the chest yielded nothing:
            // hold the step (the target is cleared, so the next tick searches again) and
            // leave a credit that never comes to the quest's own give-up path.
            BOT_QUEST_DIAG(bot, state, "no lootable gameobject yielding item " + std::to_string(lootItem)
                + " of quest " + std::to_string(step.QuestId) + " for click step on entry "
                + std::to_string(step.GameObjectId));
            return;
        }
    }

    // Nothing credited. Either the step is a navigation click with no quest of its
    // own (Zygor uses the line for a mail box, a waygate, a soulwell), or the quest's
    // objectives are ones no path could move. Use the object - the step *is* the
    // click - and move on: a credit nothing can deliver is the quest's own give-up
    // path's business (`objective_no_credit`), and holding the step only delays it.
    // A spellcaster object (GAMEOBJECT_TYPE_SPELLCASTER) makes its user cast the object's spell, and a
    // spell with a cast time is refused while moving and interrupted by a move (the Translocation Portal 540373 casts
    // teleport 1235253, 3 s). The walk that brought the bot stops first; a quest-less use then holds its step until
    // the cast ends, since the next step's walk or pull would break it.
    // A goober whose spell its user casts (playerCast) is the same: the user's own cast, refused while moving.
    GameObjectTemplate const* const useInfo = go->GetGOInfo();
    uint32 const useSpell = useInfo->type == GAMEOBJECT_TYPE_SPELLCASTER ? useInfo->spellCaster.spell
        : useInfo->type == GAMEOBJECT_TYPE_GOOBER && useInfo->goober.playerCast ? useInfo->goober.spell : 0;
    SpellInfo const* const useSpellInfo = useSpell ? sSpellMgr->GetSpellInfo(useSpell, bot->GetMap()->GetDifficultyID()) : nullptr;
    if (useSpellInfo && useSpellInfo->CalcCastTime() > 0 && bot->isMoving())
    {
        bot->StopMoving();
        return;
    }

    int32 const totalBeforeUse = step.QuestId ? GetQuestObjectiveTotal(bot, step.QuestId) : 0;
    // A quest-bound use that credited nothing is not repeated on the same object every tick: the bound row's loop
    // comes back to this click until the quest's objective moves.
    if (step.QuestId)
    {
        if (state.PlainUseGuid == go->GetGUID() && getMSTimeDiff(state.PlainUseMs, nowMs) < BOT_CLICK_REUSE_MS)
        {
            BOT_QUEST_DIAG(bot, state, "gameobject '" + go->GetName() + "' was used " + std::to_string(getMSTimeDiff(state.PlainUseMs, nowMs))
                + " ms ago for quest " + std::to_string(step.QuestId) + " and credited nothing; holding before the next use");
            return;
        }
        state.PlainUseGuid = go->GetGUID();
        state.PlainUseMs = nowMs;
    }
    InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, step.QuestId ? "used_no_credit" : "used").Str("kind", "plain_use").Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    // A goober that answers the use with a gossip menu: the option the step names is the interaction.
    if (StepNamesGossipOption(step))
        SelectGameObjectGossipOption(bot, go, step.GossipOptionId, step.QuestId, step.GossipOptionText);

    // A use whose spell the bot now casts, for a quest still open: the credit comes with the spell (its effects, or the
    // walk away that a held pull's aura waits for, WalkOutOfHeldPull), so the step holds for it as a lock key cast does,
    // and the next step's walk does not break the cast.
    if (step.QuestId && useSpellInfo && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id == useSpell)
    {
        state.ClickCastStep = state.Step;
        state.ClickCastMs = nowMs;
        state.ClickCastBefore = totalBeforeUse;
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "cast_started").Str("kind", "use_spell")
            .UInt("spell", useSpell).UInt("cast_ms", uint32(useSpellInfo->CalcCastTime())).Int("total_from", totalBeforeUse).Emit();
        return;
    }
    if (!step.QuestId && useSpellInfo && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id == useSpell)
    {
        state.ClickCastStep = state.Step;
        state.ClickCastMs = nowMs;
        state.ClickCastBefore = 0;
        if (state.ClickCastUseStep != state.Step)
        {
            state.ClickCastUseStep = state.Step;
            state.ClickCastUses = 0;
        }
        ++state.ClickCastUses;
        state.ClickCastFrom = bot->GetPosition();
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), 0, "cast_started").Str("kind", "use_spell")
            .UInt("spell", useSpell).UInt("cast_ms", uint32(useSpellInfo->CalcCastTime())).Emit();
        return;
    }
    Advance(bot, state);
}

bool BotQuestMgr::ReenterQuestGossip(Player* bot, State& state, uint32 questId)
{
    // Not gated on combat: the step action runs only on a tick the target layer yields, and a bot left in combat by an
    // attacker it is not fighting (a Scarlet Infantryman by the Havenshire stable) walks on, as a player does.
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || bot->GetVehicle())
        return false;

    if (state.QuestGossipRoute != state.Route || state.QuestGossipStep != state.Step || state.QuestGossipAttempt != state.EvAttemptId)
    {
        state.QuestGossipRoute = state.Route;
        state.QuestGossipStep = state.Step;
        state.QuestGossipAttempt = state.EvAttemptId;
        state.QuestGossipDone = false;
        state.QuestGossipEntry = 0;
    }
    if (state.QuestGossipDone)
        return false;

    uint32 const now = getMSTime();
    auto finish = [&](char const* result, ObjectGuid guid = ObjectGuid::Empty)
    {
        state.QuestGossipDone = true;
        InteractEv("quest_gossip", bot, state, state.QuestGossipEntry, guid, questId, result)
            .UInt("menu", state.QuestGossipMenu).UInt("option", state.QuestGossipOption)
            .UInt("walk_ms", state.QuestGossipStartMs ? getMSTimeDiff(state.QuestGossipStartMs, now) : 0).Emit();
        return false;
    };

    if (!state.QuestGossipEntry)
    {
        // The quest's own NPCs: its enders, then its starters.
        std::vector<uint32> entries;
        for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
            entries.push_back(entry);
        for (auto const& [entry, quest] : *sObjectMgr->GetCreatureQuestRelationMapHACK())
            if (quest == questId && std::find(entries.begin(), entries.end(), entry) == entries.end())
                entries.push_back(entry);

        // An option of theirs that their SmartAI acts on, whose conditions name the quest and that the bot meets.
        std::unordered_map<uint32, std::pair<uint32, uint32>> options;   // entry -> (menu, option)
        for (uint32 entry : entries)
        {
            CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(entry);
            if (!tmpl || tmpl->AIName != "SmartAI")
                continue;
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
            {
                if (holder.event.type != SMART_EVENT_GOSSIP_SELECT || !holder.event.gossip.sender)
                    continue;
                uint32 const menu = holder.event.gossip.sender, option = holder.event.gossip.action;
                if (!sConditionMgr->GossipMenuOptionConditionsNameQuest(menu, option, questId))
                    continue;
                for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menu))
                    if (item.OrderIndex == option && item.Conditions.Meets(bot))
                    {
                        options.try_emplace(entry, menu, option);
                        break;
                    }
            }
        }
        if (options.empty())
        {
            state.QuestGossipDone = true;   // the quest has no such option: nothing to log
            return false;
        }

        // The nearest spawn of one of them on the bot's map, in a phase the bot is in.
        BotPerf::Scope const perfPick(BotPerf::Id::QuestGossipReenter);
        float bestDist = -1.0f;
        for (auto const& [entry, opt] : options)
            for (BotCreatureSpawnPoint const& point : GetCreatureSpawnPoints(entry))
            {
                if (point.Map != bot->GetMapId())
                    continue;
                CreatureData const* const data = sObjectMgr->GetCreatureData(point.SpawnId);
                if (!data || !PhasingHandler::InDbPhaseShift(bot, data->phaseUseFlags, data->phaseId, data->phaseGroup))
                    continue;
                float const dist = bot->GetExactDist(data->spawnPoint);
                if (bestDist < 0.0f || dist < bestDist)
                {
                    bestDist = dist;
                    state.QuestGossipEntry = data->id;
                    state.QuestGossipMenu = opt.first;
                    state.QuestGossipOption = opt.second;
                    data->spawnPoint.GetPosition(state.QuestGossipX, state.QuestGossipY, state.QuestGossipZ);
                }
            }
        state.QuestGossipStartMs = now;
        if (!state.QuestGossipEntry)
        {
            state.QuestGossipEntry = options.begin()->first;
            state.QuestGossipMenu = options.begin()->second.first;
            state.QuestGossipOption = options.begin()->second.second;
            return finish("no_spawn_in_phase");
        }
        InteractEv("quest_gossip", bot, state, state.QuestGossipEntry, ObjectGuid::Empty, questId, "walking")
            .UInt("menu", state.QuestGossipMenu).UInt("option", state.QuestGossipOption).Real("spawn_yd", bestDist).Emit();
    }

    constexpr uint32 BOT_QUEST_GOSSIP_WALK_MS = 180000;
    // The walk is a way in among hostiles, as the approach block plays one: out of a fight it starts and goes on rested to
    // 95% (a Wave B bot relogged at 25% after its Dark Rider fights died to a Scarlet Medic on the walk to Salanar). The
    // rest is not charged to the walk's clock.
    constexpr uint8 BOT_QUEST_GOSSIP_REST_PCT = 95;
    if (!bot->IsInCombat() && bot->GetHealthPct() < float(BOT_QUEST_GOSSIP_REST_PCT)
        && RestInPlace(bot, state, BOT_QUEST_GOSSIP_REST_PCT, false))
    {
        state.QuestGossipStartMs += std::min<uint32>(getMSTimeDiff(state.QuestGossipStartMs, now), 250);
        RefreshStepBudget(state, now);
        return true;
    }
    Creature* npc = bot->FindNearestCreature(state.QuestGossipEntry, 40.0f);
    if (npc && !bot->CanSeeOrDetect(npc))
        npc = nullptr;
    if (!npc || bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        if (getMSTimeDiff(state.QuestGossipStartMs, now) > BOT_QUEST_GOSSIP_WALK_MS)
            return finish("walk_timeout");
        if (npc)
            WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        else if (bot->GetExactDist2d(state.QuestGossipX, state.QuestGossipY) > BOT_INTERACT_RANGE)
            WalkToTarget(bot, state, state.QuestGossipX, state.QuestGossipY, state.QuestGossipZ);
        else
            return finish("npc_not_found");
        RefreshStepBudget(state, now);
        return true;
    }

    // Open the gossip the way a client does and pick the option, if the menu offers it.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);
    uint32 const shownMenu = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    GossipMenuItem const* pick = nullptr;
    if (shownMenu == state.QuestGossipMenu)
        for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
            if (item.OrderIndex == state.QuestGossipOption)
                pick = &item;
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        return finish("not_offered", npc->GetGUID());
    }

    size_t const phasesBefore = bot->GetPhaseShift().GetPhases().size();
    auto const phaseAuras = [bot]
    {
        Unit::AuraEffectList const& effects = bot->GetAuraEffectsByType(SPELL_AURA_PHASE);
        return uint32(std::distance(effects.begin(), effects.end()));
    };
    uint32 const phaseAurasBefore = phaseAuras();
    std::string const pickText = pick->OptionText;
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(shownMenu);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    state.LastInteractNpcId = npc->GetEntry();

    state.QuestGossipDone = true;
    state.RideNoneStep = UINT32_MAX;     // the step's next search is logged afresh
    state.RidePick.Clear();              // the vehicle walked to before is picked afresh among what the bot now sees
    state.HasMoveTarget = false;
    InteractEv("quest_gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, "selected")
        .UInt("menu", shownMenu).UInt("option", state.QuestGossipOption).Str("option_text", pickText)
        .UInt("phases_from", uint32(phasesBefore)).UInt("phases_to", uint32(bot->GetPhaseShift().GetPhases().size()))
        .UInt("phase_auras_from", phaseAurasBefore).UInt("phase_auras_to", phaseAuras())
        .UInt("walk_ms", getMSTimeDiff(state.QuestGossipStartMs, now)).Emit();
    RefreshStepBudget(state, now);
    return true;
}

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
            if (objective != own && laterRowNames(objective))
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
    // How long the bot waits for the next credit of a scripted quest: the longest talk or scene of such a quest and the
    // press of its button.
    constexpr uint32 QUEST_SCRIPT_CREDIT_WAIT_MS = 45 * IN_MILLISECONDS;

    if (std::ranges::none_of(UncreditableObjectives(bot, step.QuestId), [](QuestObjective const* objective) { return QuestScriptMayCredit(*objective); }))
        return false;

    uint32 const now = getMSTime();
    int32 const total = GetQuestObjectiveTotal(bot, step.QuestId);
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

void BotQuestDetail::BuildSpellCasterIndex()
{
    GetSaiSpellCasterIndex();
}
