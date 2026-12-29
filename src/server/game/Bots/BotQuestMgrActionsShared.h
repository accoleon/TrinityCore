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
// Quest action helpers more than one of the BotQuestMgr action files uses.

#ifndef TRINITYCORE_BOT_QUEST_MGR_ACTIONS_SHARED_H
#define TRINITYCORE_BOT_QUEST_MGR_ACTIONS_SHARED_H

#include "BotQuestMgrInternal.h"
#include "Define.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace BotQuestDetail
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
    int64 QuestLevelOf(Player* bot, uint32 questId);

    // Stop this close to a gameobject before using / looting it. Below
    // INTERACTION_DISTANCE (5.0) and the chest/fishing-hole interaction
    // distances, so `GameObject::IsWithinDistInMap(player)` - the check behind
    // Player::GetGameObjectIfCanInteractWith - accepts the interaction.
    constexpr float BOT_GAMEOBJECT_RANGE = 4.0f;

    // One paid attempt per this interval. The credit is a chance per attempt and
    // every attempt pays the option's own price, so the retry is throttled instead
    // of running on all four action ticks a second.
    constexpr uint32 BOT_PAID_GOSSIP_RETRY_MS = 1000;

    // Give the step up after this many paid attempts that credited nothing: an
    // interaction that never credits must not spend the whole step budget in
    // copper. A paid gossip pick that credits starts the count again.
    constexpr uint32 BOT_PAID_GOSSIP_MAX_ATTEMPTS = 12;

    // GossipObjectiveCreature: hellos at the row's own objective creature are one per this interval, and the row stops
    // trying after this many in a row that raised no objective total.
    constexpr uint32 BOT_OBJECTIVE_GOSSIP_RETRY_MS = 1500;

    // Object-delivered credit (CreditGameObjectDeliveredObjective). A spawn-less
    // MONSTER objective whose credit a client gets by *clicking* an object (Zygor's
    // `click Kurzen Cage##4154`, quest 26736) is searched for around the objective
    // step's own guide point, exactly like the priced gossip NPC and for the same
    // reason: the guide's point is what makes the match specific - a scripted
    // gameobject elsewhere on the map is not this quest's interaction.
    constexpr float BOT_OBJECTIVE_OBJECT_RANGE = 60.0f;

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
    bool IsQuestStarterCreature(uint32 questId, uint32 npcEntry);
    char const* const PROBLEM_NO_DROP_SOURCE = "no_drop_source";
    // A kill / loot / talk target whose spawns are all in a non-default phase
    // (`creature.PhaseId`): the bot's phase-filtered searches cannot see it
    // unless the core puts the bot into that phase (a quest, spell_area,
    // phase_area or an aura) - so this key is recorded only while the bot holds
    // none of the spawns' phases. Bot code never adds a phase itself.
    char const* const PROBLEM_TARGET_PHASED = "target_phased";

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
    std::string DescribeGameObjectQuestSource(char const* table, uint32 entry);

    /// The observable state behind `Player::CanInteractWithQuestGiver` saying no
    /// for \a source. The gate is the core's own call; this only lists the
    /// conditions that call tests, in its order, so a ledger row can name *which*
    /// of them is not met (a creature that is dead or in combat, one whose faction
    /// the bot may not interact with, an out-of-range gameobject) instead of "the
    /// interaction was refused".
    std::string DescribeQuestGiverInteraction(Player* bot, Object* source);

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
    std::string DescribeRewardRejection(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32 sentChoiceItemId);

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
    bool SendQuestReward(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32* sentChoiceItemId = nullptr, EvSpan span = EvSpan());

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
    std::string DescribeMissingDropSource(uint32 itemId);

    /// True when \a entry is one of the gameobjects that can yield \a itemId.
    /// Lets the hunt keep a gameobject it already picked without re-running the
    /// 250 yd search every action tick, as IsItemSourceCreature does for the
    /// creature path.
    bool IsItemSourceGameObject(uint32 itemId, uint32 entry, bool withoutQuest = false);

    GameObject* FindItemSourceGameObject(Player* bot, uint32 itemId, float range, bool withoutQuest = false,
        std::function<bool(GameObject*)> const& skip = {});

    /// The first incomplete GAMEOBJECT objective of \a questId, as the gameobject
    /// entry it names (\a goEntry, from the objective's ObjectID). The controller
    /// credits the objective by reaching that gameobject, so the entry is all the
    /// caller needs; false when the quest has no such objective left.
    bool FindIncompleteGameObjectObjective(Player* bot, uint32 questId, uint32& goEntry);

    /// The gossip options \a creature's SmartAI acts on (SMART_EVENT_GOSSIP_SELECT):
    /// one (menu, option) pair per row, 0 meaning "any". A
    /// creature without such a row has no scripted gossip a bot could pick.
    std::vector<std::pair<uint32, uint32>> GetSmartGossipSelects(Creature* creature);

    /// The step names a gossip option to pick - by GossipOptionID (`|gossip N`) or by its text
    /// (`Select _"<text>"_`).
    bool StepNamesGossipOption(BotGuideStep const& step);

    /// The row's own open objective counts a creature that stands nowhere in the world, and the row names a gossip option of
    /// a spawned NPC with a script of its own: that script gives the credit when the option is picked.
    bool StepGossipOptionGivesCredit(Player* bot, BotGuideStep const& step);

    std::string DescribePhasedAway(Player const* bot, std::string const& table, uint32 entry);

    /// DescribePhasedAway for the creatures that can drop \a itemId.
    std::string DescribePhasedAwayItemSource(Player const* bot, uint32 itemId, bool withoutQuest = false);

    /// Spell -> the creature entries whose SmartAI casts it: SMART_ACTION_CAST (11) in the creature's own
    /// script (source_type 0, positive entryorguid), or in a timed action list (source_type 9) that a creature script
    /// calls with SMART_ACTION_CALL_TIMED_ACTIONLIST (80) / CALL_RANDOM_TIMED_ACTIONLIST (87, params 1-6) /
    /// CALL_RANDOM_RANGE_TIMED_ACTIONLIST (88, params 1-2 as a range). Built once from smart_scripts.
    std::unordered_map<uint32, std::vector<uint32>> const& GetSaiSpellCasterIndex();

    bool GossipHelloCreditsEntry(uint32 entry, uint32 creditEntry, Player const* bot = nullptr, Creature const* creature = nullptr);
    /// The friendly creatures near \a bot whose gossip hello gives a kill row's own open objective now, for a row that names
    /// other creatures: those drop what the hello needs (66267: Duskpaw gnolls drop the keys, the Trapped Animals are the
    /// objective). Empty while the bot lacks it.
    std::vector<uint32> RowHelloCreditorsNow(Player* bot, BotGuideStep const& step);

    /// True when the SmartAI of \a entry gives the kill credit \a creditEntry to a player who comes near it (SMART_EVENT_OOC_LOS).
    bool ApproachCreditsEntry(uint32 entry, uint32 creditEntry);

    /// True when a SmartAI timed action list gives the kill credit \a creditEntry.
    bool TimedActionListCredits(uint32 creditEntry);

    // The threats whose aggro reach (BotAggroMap::CoversPoint) covers a friendly creature the bot would walk up to.
    std::vector<Creature*> HelloTargetGuards(Player* bot, Creature const* target);

    /// An objective that fills a share of a progress bar by creature credit.
    bool IsBarCreaturePart(QuestObjective const& objective);

    /// The credit entries of the quest's open optional or hidden objectives that a spawned object's use spell gives, when the
    /// row's own open MONSTER objective is credited by the quest's own script and by no spawned object's spell.
    std::vector<uint32> ScriptCountedOptionalCredits(Player* bot, BotGuideStep const& step);

    /// Whether a gameobject's SmartAI gives kill credit \a creditEntry: the object is what the row's click means.
    bool GameObjectScriptCredits(uint32 creditEntry);

    /// The spawned gameobjects whose script credits the row's own open MONSTER objective, when that objective's
    /// creature is spawned, friendly and has nothing of its own to use (a captive in a cage). Empty for a row that names an
    /// object itself.
    std::vector<uint32> CaptiveObjects(Player* bot, BotGuideStep const& step);
}

#endif // TRINITYCORE_BOT_QUEST_MGR_ACTIONS_SHARED_H
