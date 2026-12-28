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
// Item use helpers more than one of the BotQuestMgr use files uses.

#ifndef TRINITYCORE_BOT_QUEST_MGR_USE_SHARED_H
#define TRINITYCORE_BOT_QUEST_MGR_USE_SHARED_H

#include "BotQuestMgrInternal.h"
#include "Define.h"
#include <string>
#include <vector>

namespace BotQuestDetail
{
    // Stop this close before using a quest item on its objective target. The
    // quest item's effect is often a short-range spray/cone (Milly's Fire
    // Extinguisher triggers the 80208 "spray water" cone), so the bot has to
    // stand right next to the fire for it to hit. This is just outside the
    // Northshire fire's own 3 yd damage radius.
    constexpr float BOT_QUEST_ITEM_RANGE = 4.0f;

    /// The spell a quest item's on-use should actually put on the objective.
    /// Some items are self periodic-trigger wrappers: Milly's Fire Extinguisher
    /// casts 80199, a 1 s aura on the caster that triggers the 80208 "spray
    /// water" cone. The triggered spell is what hits the target and fires the
    /// SmartAI, so it is aimed at the objective directly. Items with a normal
    /// on-use spell return the on-use spell unchanged.
    uint32 GetQuestItemCastSpell(Item* item, uint32 onUseSpell);

    /// An item's on-use spell cast on \a targets as Player::CastItemUseSpell does it, but with the core's
    /// SpellCastResult (CheckCast: spell focus, range, line of sight, mount ...). SPELL_FAILED_UNKNOWN when the item
    /// does not carry the spell as an on-use effect.
    SpellCastResult CastItemUseSpellResult(Player* bot, Item* item, uint32 spellId, SpellCastTargets const& targets);

    /// The explicit targets of an item spell used on \a target. A spell whose explicit mask takes a unit gets
    /// \a target; one that takes only a destination (65455 Nature's Fury: TARGET_DEST_DEST with a 3-yd
    /// TARGET_UNIT_DEST_AREA_ENEMY) gets \a target's position, because with neither Spell::InitExplicitTargets puts the
    /// destination on the caster. A spell taking neither gets \a target as its unit when \a unitByDefault, else nothing.
    /// \a destYd is the destination's distance to \a caster, or a negative value when the targets carry no destination.
    SpellCastTargets ItemSpellTargetsAt(Unit const* caster, SpellInfo const* spellInfo, Unit* target, bool unitByDefault, float& destYd);

    /// The creature entries an item spell's own target selection accepts: an effect's `conditions`
    /// (CONDITION_OBJECT_ENTRY_GUID on a unit) name where the item works (51769 Emblazon Runeblade ->
    /// 28481 Runeforge; 79436 Wake Harvest Golem -> 42381; 65455 Nature's Fury -> 2002-2005), whatever the
    /// effect's target type.
    std::vector<uint32> SpellConditionCreatureEntries(SpellInfo const* spellInfo);

    /// Creature entries a spell summons as the caster's own creature (SPELL_EFFECT_SUMMON whose
    /// SummonProperties are not SUMMON_CATEGORY_WILD: a minion, guardian, pet or ally that follows its owner -
    /// 52490 makes Scarlet Ghoul 28845 under properties 494, control 1). Built once.
    std::unordered_set<uint32> const& OwnedSummonEntries();

    /// The open MONSTER objective of \a quest whose creature the world never places, that a kill-credit spell
    /// credits and that a spell summons as its caster's own (12698's Scarlet Ghoul 28845), or null. Shared by the item
    /// use that makes the summons and the turn-in rewind that must go back to it.
    QuestObjective const* FindOpenOwnedSummonObjective(Player* bot, Quest const* quest);

    uint32 CountLivingOwnedSummons(Player* bot, uint32 entry);

    /// FindNearestOfEntries (alive, any faction) preferring a creature not in \a skip - the ones this step's
    /// item use already landed on. With none of those left it falls back to the nearest one: a creature whose credit
    /// repeats takes every use (28521 Nass, the one summon 12630's item is used on 10 times), and one that is spent
    /// ends the step through NoteItemUseResult's no-credit streak. A creature in \a never (one this step's walk did not
    /// close on, ItemUseApproachStalled) is never returned, the fallback included: with only those left the answer
    /// is nullptr, the callers' no-target path.
    Creature* FindNearestOfEntriesExcept(Player* bot, std::vector<uint32> const& entries, float range, std::set<ObjectGuid> const* skip,
        std::set<ObjectGuid> const* never = nullptr);

    /// The objectives (QuestObjective::ID) of \a quest that a quest item's spell credits
    /// through an effect of its own - KILL_CREDIT/KILL_CREDIT2/SUMMON/SUMMON_OBJECT_WILD/QUEST_COMPLETE
    /// whose MiscValue is the objective's ObjectID, or CREATE_ITEM of an ITEM objective's item - over the on-use spell and the spell it actually
    /// casts (a periodic-trigger wrapper's triggered spell). \a selfCast: such an effect targets the
    /// caster (`TARGET_UNIT_CASTER`), so the spell is cast without a target. Empty when the credit is
    /// not a spell effect (the extinguisher's spray is credited by the fire trigger's SmartAI).
    void GetItemCreditedObjectives(uint32 onUseSpell, uint32 castSpell, Quest const* quest,
        std::vector<uint32>& objectiveIds, bool& selfCast);

    /// The quest a `use` step acts on: the one that hands its item out, not the most recent
    /// accept.
    ///
    /// Charging every `use` step to `state.CurrentQuest` ("the quest they belong to is the most
    /// recent accept") is wrong, because a Zygor guide interleaves quests. In Duskwood the
    /// route accepts 26720 "A Curse We Cannot Lift" at its own step, walks quest 26674's steps,
    /// and only twenty steps later uses quest 26777's Holy Censer - charging that step to 26720,
    /// whose incomplete objective (43860 "Lurking Worgen Kill Credit") is not what the censer is
    /// for. The misattribution does not fail loudly, because the item *is* the step's item for
    /// whatever quest is asked about (`IsQuestItemForQuest` accepts the guide's own item id):
    /// the path would look for the wrong target and, when it finds none, report the wrong
    /// quest.
    ///
    /// The caller's own answer is kept whenever it is consistent with the item (the item is
    /// handed out by `CurrentQuest` and that quest is still on the log), so a guide that
    /// accepts a quest and then uses its item keeps the caller's quest; otherwise the item's
    /// own quest wins - still on the log if possible, the lowest id when several quests share
    /// the item, and the item's quest even when it is not on the log, because a step whose
    /// item belongs to no quest the bot has must not use that item on `CurrentQuest`'s
    /// objective. The client's "this item starts the quest" link (`ItemTemplate::GetStartQuest()`)
    /// is a second, independent source of the same fact.
    uint32 ResolveUseStepQuest(Player* bot, uint32 currentQuest, uint32 itemId);
}

#endif // TRINITYCORE_BOT_QUEST_MGR_USE_SHARED_H
