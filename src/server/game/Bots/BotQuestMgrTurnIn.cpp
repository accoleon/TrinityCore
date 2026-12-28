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
// BotQuestMgr: handing a quest in - DoTurnIn, the reward and what refuses it.

#include "BotQuestMgr.h"
#include "BotGuideMgr.h"
#include "AdventureMapPackets.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotGearMgr.h"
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

namespace
{
    char const* const PROBLEM_NO_ENDER = "no_ender";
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

    /// The `no_ender` detail, as DescribeMissingStarter for the turn-in side.
    std::string DescribeMissingEnder(uint32 questId)
    {
        return "quest " + std::to_string(questId)
            + ": no creature_questender row and no gameobject_questender row";
    }
}

namespace BotQuestDetail
{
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
}

namespace
{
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
}

namespace BotQuestDetail
{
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

    bool SendQuestReward(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32* sentChoiceItemId, EvSpan span)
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
}

namespace
{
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
