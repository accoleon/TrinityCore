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
// BotQuestMgr: DoUse - the quest item used at a point, on a creature, a corpse, a summon or the bot itself.

#include "BotQuestMgr.h"
#include "CriteriaHandler.h"
#include "BotConfig.h"
#include "BotHazardMgr.h"
#include "BotLootMgr.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotStageMgr.h"
#include "BotWalkValidator.h"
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
    /// The spell (or one it triggers, two levels deep) summons a creature whose template has a vehicle.
    bool SpellSummonsVehicle(uint32 spellId, Difficulty difficulty, uint32 depth = 0)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, difficulty);
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            switch (effect.Effect)
            {
                case SPELL_EFFECT_SUMMON:
                    if (CreatureTemplate const* summoned = sObjectMgr->GetCreatureTemplate(uint32(effect.MiscValue)); summoned && summoned->VehicleId)
                        return true;
                    break;
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE:
                case SPELL_EFFECT_FORCE_CAST:
                case SPELL_EFFECT_FORCE_CAST_WITH_VALUE:
                    if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                        && SpellSummonsVehicle(effect.TriggerSpell, difficulty, depth + 1))
                        return true;
                    break;
                // A linked summon aura casts its trigger spell on apply (AuraEffect::HandleLinkedSummon): the Empowered
                // Dragonhawk 237221's click 1224696 summons the vehicle 240226 through 1224705 and seats the clicker.
                case SPELL_EFFECT_APPLY_AURA:
                    if (effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON && depth < 2 && effect.TriggerSpell
                        && effect.TriggerSpell != spellId && SpellSummonsVehicle(effect.TriggerSpell, difficulty, depth + 1))
                        return true;
                    break;
                default:
                    break;
            }
        // The spells spell_linked_spell casts with it: the Assault Warframe 247506's click, Suiting Up 1243463, is followed by
        // the linked summon 1243465.
        if (std::vector<int32> const* const linked = depth < 2 ? sSpellMgr->GetSpellLinked(SPELL_LINK_CAST, spellId) : nullptr)
            for (int32 next : *linked)
                if (next > 0 && uint32(next) != spellId && SpellSummonsVehicle(uint32(next), difficulty, depth + 1))
                    return true;
        return false;
    }
}

namespace BotQuestDetail
{
    uint32 GetQuestItemCastSpell(Item* item, uint32 onUseSpell)
    {
        if (!item || !onUseSpell)
            return onUseSpell;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return onUseSpell;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL
                && effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                continue;
            // An aura put on a creature the spell picks by entry reaches its target itself: the item is used.
            if (effect.TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY || effect.TargetB.GetTarget() == TARGET_UNIT_NEARBY_ENTRY)
                return onUseSpell;
            if (effect.TriggerSpell)
                return effect.TriggerSpell;
        }

        return onUseSpell;
    }
}

namespace
{
    /// How many uses of a self-buff item may end without its aura before the row fails (or the keep-up
    /// stops trying on this row), and how long after a use the aura is waited for.
    constexpr uint32 SELF_BUFF_MAX_FAILS = 3;
    constexpr uint32 SELF_BUFF_CONFIRM_MS = 3 * IN_MILLISECONDS;

    /// Consecutive landed uses (SPELL_CAST_OK) of a quest item on its target without the quest's objective
    /// total rising before the step fails. The credit of a projectile spell lands before the next use's 1500 ms
    /// throttle twice over, so six uses with no progress mean nothing credits.
    constexpr uint32 ITEM_USE_MAX_LANDED_NO_CREDIT = 6;

    /// The spell of a *self-buff use* row - a `use` row whose complete condition holds a non-negated
    /// `aura` leaf equal to its item's own on-use spell (ItemTemplate effects): the row is done on that aura, which
    /// the item puts on the bot itself. 0 for every other row (a targeted use: the item's spell differs from the
    /// buff the guide waits for, or the row has no aura condition).
    uint32 SelfBuffUseSpell(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Use || !step.ItemId || !step.HasComplete)
            return 0;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(step.ItemId);
        if (!proto)
            return 0;
        for (ItemEffectEntry const* effect : proto->Effects)
        {
            if (!effect || effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE || effect->SpellID <= 0)
                continue;
            for (BotGuideStepCondition const& c : step.Conditions)
                if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::Aura && !c.Negate
                    && c.HasArg1 && c.Arg1 == effect->SpellID && sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE))
                    return uint32(effect->SpellID);
        }
        return 0;
    }

    /// The bot's copy of a self-buff item whose on-use spell is \a spellId (any item class: a potion is
    /// not always ITEM_CLASS_QUEST), or nullptr.
    Item* FindSelfBuffItem(Player* bot, uint32 itemId, uint32 spellId)
    {
        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item || item->GetEntry() != itemId)
                return ItemSearchCallbackResult::Continue;
            for (ItemEffectEntry const* effect : item->GetEffects())
                if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && uint32(effect->SpellID) == spellId)
                {
                    found = item;
                    return ItemSearchCallbackResult::Stop;
                }
            return ItemSearchCallbackResult::Continue;
        });
        return found;
    }

    /// The item's use on the bot itself, as Player::CastItemUseSpell does it, with the core's answer
    /// (Spell::prepare runs CheckCast - location, cooldown, combat, mount - and returns its result).
    SpellCastResult CastSelfBuffItem(Player* bot, Item* item, SpellInfo const* spellInfo)
    {
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        SpellCastTargets targets;
        targets.SetUnitTarget(bot);
        return spell->prepare(targets);
    }
}

namespace BotQuestDetail
{
    SpellCastResult CastItemUseSpellResult(Player* bot, Item* item, uint32 spellId, SpellCastTargets const& targets)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
            return SPELL_FAILED_UNKNOWN;
        // The core's own validity test (Player::CastItemUseSpell): an on-use item effect on a non-legacy item,
        // else an enchantment's USE_SPELL.
        bool valid = false;
        if (!item->GetTemplate()->HasFlag(ITEM_FLAG_LEGACY))
            valid = std::ranges::any_of(item->GetEffects(), [spellId](ItemEffectEntry const* effect)
            {
                return effect->SpellID == int32(spellId) && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE;
            });
        if (!valid)
            for (uint8 slot = 0; slot < MAX_ENCHANTMENT_SLOT && !valid; ++slot)
                if (SpellItemEnchantmentEntry const* enchant = sSpellItemEnchantmentStore.LookupEntry(item->GetEnchantmentId(EnchantmentSlot(slot))))
                    for (uint8 e = 0; e < MAX_ITEM_ENCHANTMENT_EFFECTS; ++e)
                        if (enchant->Effect[e] == ITEM_ENCHANTMENT_TYPE_USE_SPELL && enchant->EffectArg[e] == spellId)
                            valid = true;
        if (!valid)
            return SPELL_FAILED_UNKNOWN;
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        return spell->prepare(targets);
    }

    SpellCastTargets ItemSpellTargetsAt(Unit const* caster, SpellInfo const* spellInfo, Unit* target, bool unitByDefault, float& destYd)
    {
        SpellCastTargets targets;
        destYd = -1.0f;
        uint32 const mask = spellInfo->GetExplicitTargetMask();
        if (mask & TARGET_FLAG_UNIT_MASK)
            targets.SetUnitTarget(target);
        else if (mask & TARGET_FLAG_DEST_LOCATION)
        {
            targets.SetDst(*target);
            destYd = caster->GetDistance(*target);
        }
        else if (unitByDefault)
            targets.SetUnitTarget(target);
        return targets;
    }
}

namespace
{
    /// The creature entries an item spell reaches through the trap it places: the spell, or a spell it
    /// triggers (SPELL_EFFECT_TRIGGER_SPELL / TRIGGER_MISSILE), summons a GAMEOBJECT_TYPE_TRAP whose own spell's
    /// conditions name them (39253 Gift of the Harvester: 52481 -> 52482 places 190769, whose 52479 works on Scarlet
    /// Miner 28819 / 28822). Empty when no such chain exists.
    std::vector<uint32> TrapSpellCreatureEntries(SpellInfo const* spellInfo, uint32 depth = 0)
    {
        std::vector<uint32> entries;
        if (!spellInfo || depth > 2)
            return entries;
        auto add = [&entries](std::vector<uint32> const& more)
        {
            for (uint32 entry : more)
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
        };
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_MISSILE:
                    if (effect.TriggerSpell)
                        add(TrapSpellCreatureEntries(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), depth + 1));
                    break;
                case SPELL_EFFECT_TRANS_DOOR:
                case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT1:
                {
                    GameObjectTemplate const* go = effect.MiscValue > 0 ? sObjectMgr->GetGameObjectTemplate(uint32(effect.MiscValue)) : nullptr;
                    if (go && go->type == GAMEOBJECT_TYPE_TRAP && go->trap.spell)
                        if (SpellInfo const* trapSpell = sSpellMgr->GetSpellInfo(go->trap.spell, DIFFICULTY_NONE))
                            add(SpellConditionCreatureEntries(trapSpell));
                    break;
                }
                default:
                    break;
            }
        }
        return entries;
    }
}

namespace BotQuestDetail
{
    Creature* FindNearestOfEntriesExcept(Player* bot, std::vector<uint32> const& entries, float range, std::set<ObjectGuid> const* skip,
        std::set<ObjectGuid> const* never)
    {
        if ((!skip || skip->empty()) && (!never || never->empty()))
            return FindNearestOfEntries(bot, entries, range, /*attackableOnly*/ false);
        Creature* best = nullptr;
        Creature* fallback = nullptr;
        float bestDistance = 0.0f;
        float fallbackDistance = 0.0f;
        for (Creature* creature : CreaturesOfEntries(bot, entries, range))
        {
            if (!creature->IsAlive() || !creature->IsInWorld() || (never && never->count(creature->GetGUID())))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!fallback || distance < fallbackDistance)
            {
                fallback = creature;
                fallbackDistance = distance;
            }
            if (skip && skip->count(creature->GetGUID()))
                continue;
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best ? best : fallback;
    }
}

namespace
{
    /// The nearest living creature within \a range wearing \a aura and not \a excludeAura, any entry, skipping those in
    /// \a never (ones an item-use walk did not close on).
    Creature* FindNearestWearingAura(Player* bot, uint32 aura, uint32 excludeAura, float range, std::set<ObjectGuid> const* never)
    {
        FindCreatureOptions options;
        options.AuraSpellId = aura;
        options.IsAlive = FindCreatureAliveState::Alive;
        std::list<Creature*> creatures;
        bot->GetCreatureListWithOptionsInGrid(creatures, range, options);
        Creature* best = nullptr;
        float bestDistance = 0.0f;
        for (Creature* creature : creatures)
        {
            if (!creature->IsInWorld() || (never && never->count(creature->GetGUID()))
                || (excludeAura && creature->HasAura(excludeAura)))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best;
    }

    /// An item-use walk to one creature whose distance does not drop a yard below its best for this long gives that
    /// creature up (ItemUseApproachStalled). Well inside the quest walk's own watchdog (ROUTED_WALK_STALL_MS), whose
    /// fire opens a routed trip that ends the step with hop_failed when the creature has no path to it.
    constexpr uint32 ITEM_USE_APPROACH_STALL_MS = 20000;
    static_assert(ITEM_USE_APPROACH_STALL_MS < BotRoutedWalk::ROUTED_WALK_STALL_MS);
    /// A gap this long between two ticks of one item-use walk (another action had the bot) starts its watch over.
    constexpr uint32 ITEM_USE_APPROACH_GAP_MS = 5000;

    /// A refusal that passes with the bot's next tick (position, motion, cooldown) and does not count
    /// toward the item-use bound; the others (spell focus missing, bad target, ...) repeat until the data changes.
    bool IsTransientItemUseResult(SpellCastResult result)
    {
        switch (result)
        {
            case SPELL_FAILED_LINE_OF_SIGHT:
            case SPELL_FAILED_OUT_OF_RANGE:
            case SPELL_FAILED_MOVING:
            case SPELL_FAILED_NOT_MOUNTED:
            case SPELL_FAILED_NOT_READY:
            case SPELL_FAILED_SPELL_IN_PROGRESS:
            case SPELL_FAILED_AFFECTING_COMBAT:
            case SPELL_FAILED_INTERRUPTED:
            case SPELL_FAILED_STUNNED:
            case SPELL_FAILED_PREVENTED_BY_MECHANIC:     // the bot's own Ice Block, a fear
            case SPELL_FAILED_NOT_STANDING:
                return true;
            default:
                return false;
        }
    }
}

namespace
{
    /// Whether \a summoned's SmartAI gives its summoner the kill credit \a creditEntry when it is summoned.
    bool SummonCreditsSummoner(uint32 summoned, uint32 creditEntry)
    {
        return std::ranges::any_of(sSmartScriptMgr->GetScript(int32(summoned), SMART_SCRIPT_TYPE_CREATURE), [&](SmartScriptHolder const& holder)
        {
            return holder.GetEventType() == SMART_EVENT_JUST_SUMMONED && holder.GetActionType() == SMART_ACTION_CALL_KILLEDMONSTER
                && holder.action.killedMonster.creature == creditEntry
                && (holder.GetTargetType() == SMART_TARGET_ACTION_INVOKER || holder.GetTargetType() == SMART_TARGET_OWNER_OR_SUMMONER);
        });
    }
}

namespace BotQuestDetail
{
    void GetItemCreditedObjectives(uint32 onUseSpell, uint32 castSpell, Quest const* quest,
        std::vector<uint32>& objectiveIds, bool& selfCast)
    {
        objectiveIds.clear();
        selfCast = false;
        if (!quest)
            return;

        for (uint32 spellId : { onUseSpell, castSpell })
        {
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
            if (!spellInfo)
                continue;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                // A created item credits the quest's ITEM objective naming it; the other effects name their
                // objective's ObjectID in MiscValue.
                bool const createsItem = effect.Effect == SPELL_EFFECT_CREATE_ITEM;
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                    case SPELL_EFFECT_CREATE_ITEM:
                        break;
                    default:
                        continue;
                }
                for (QuestObjective const& objective : quest->GetObjectives())
                {
                    // A summoned creature whose own script credits its summoner serves that objective from where the caster stands.
                    bool const summonCredits = effect.Effect == SPELL_EFFECT_SUMMON && effect.MiscValue > 0
                        && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                        && SummonCreditsSummoner(uint32(effect.MiscValue), uint32(objective.ObjectID));
                    if (!summonCredits && (createsItem ? (objective.Type != QUEST_OBJECTIVE_ITEM || effect.ItemType != uint32(objective.ObjectID))
                        : uint32(effect.MiscValue) != uint32(objective.ObjectID)))
                        continue;
                    if (std::find(objectiveIds.begin(), objectiveIds.end(), objective.ID) == objectiveIds.end())
                        objectiveIds.push_back(objective.ID);
                    if (summonCredits || effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                        selfCast = true;
                }
            }
        }
    }
}

namespace
{
    char const* const PROBLEM_QUEST_ITEM_MISSING = "quest_item_missing";
    /// A `cast` step whose spell cannot be cast or credited nothing: the `detail` is `CastStepSpell`'s
    /// reason (spell not known, no item-enchant ability for the main hand, the SpellCastResult, no credit).
    char const* const PROBLEM_CAST_STEP_FAILED = "cast_step_failed";
    /// A quest item used on its objective's target SELF_BUFF_MAX_FAILS times in a row with the core
    /// refusing the cast (the `detail` names the SpellCastResult, item and spell).
    char const* const PROBLEM_ITEM_USE_REFUSED = "item_use_refused";
    /// A quest item used ITEM_USE_MAX_LANDED_NO_CREDIT times in a row, every cast landed, with the quest's
    /// objective total unchanged (the world has nothing that credits the spell).
    char const* const PROBLEM_ITEM_USE_NO_CREDIT = "item_use_no_credit";
    /// A self-buff `use` row (its complete condition is its item's own on-use aura) whose item was used
    /// SELF_BUFF_MAX_FAILS times without the aura, or whose step group has no point where the spell may be cast.
    char const* const PROBLEM_SELF_BUFF_FAILED = "self_buff_failed";
    char const* const STOP_USE_NO_TARGET = "use_no_target";

    /// The scripted gameobject nearest the point \a x,\a y measured horizontally
    /// (any height within the grid search). A guide point carries no z, and on a stacked
    /// interior (the Non-Evoker Dracthyr War Creche, map 2785) the top-down height probe
    /// lands on the roof: a bot stands on the roof at (5811.8,-3032.6,425) over the portals at z 210.
    GameObject* FindObjectiveGameObject2d(Player* bot, float x, float y, float range)
    {
        constexpr float SEARCH_RANGE = 300.0f;
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, SEARCH_RANGE);
        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go) || IsOppositeFactionPortal(bot, go))
                continue;
            float const distance = go->GetExactDist2d(x, y);
            if (distance > range)
                continue;
            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }
        return nearest;
    }

    /// The quests whose *source item* (`quest_template.StartItem`) is \a itemId: the reverse
    /// of `Quest::GetSrcItemId()`. The item-use path needs it because a `use` step carries the
    /// item the guide names and not the quest ("use the Holy Censer##60225",
    /// `bot_guide_step.item_id`), and the quest that hands that item out at accept
    /// (`Player::GiveQuestSourceItem`, `quest_template_addon.ProvidedItemCount`) and takes it
    /// back at turn-in (`TakeQuestSourceItem`) is the item's own statement of which quest it
    /// belongs to. Cached for the lifetime of the process (a guarded lookup-and-fill,
    /// like every cache in this file).
    std::vector<uint32> const& GetQuestsHandingOutItem(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        static std::mutex cacheMutex;

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(itemId);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& quests = cache[itemId];
        if (itemId)
            for (auto const& pair : sObjectMgr->GetQuestTemplates())
                if (pair.second->GetSrcItemId() == itemId)
                    quests.push_back(pair.first);

        // A stable order: several quests share one source item (58165 "Lashtail Hatchling"
        // is handed out by twelve), and the caller has to resolve the same step the same way
        // every time.
        std::sort(quests.begin(), quests.end());

        return quests;
    }
}

namespace BotQuestDetail
{
    uint32 ResolveUseStepQuest(Player* bot, uint32 currentQuest, uint32 itemId)
    {
        if (!bot || !itemId)
            return currentQuest;

        std::vector<uint32> quests = GetQuestsHandingOutItem(itemId);
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            if (uint32 const startQuest = proto->GetStartQuest())
                if (std::find(quests.begin(), quests.end(), startQuest) == quests.end())
                    quests.push_back(startQuest);

        if (quests.empty())
            return currentQuest;

        auto stillOnTheLog = [bot](uint32 questId)
        {
            return questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
        };
        auto handsOutTheItem = [&quests](uint32 questId)
        {
            return std::find(quests.begin(), quests.end(), questId) != quests.end();
        };

        // The caller's answer wins when this item really is that quest's: a guide that
        // interleaves quests still accepts a quest before using its own item (26720's ampule
        // step follows 26720's accept and 26720's objective), and an item shared by twelve
        // quests keeps the guide's own "most recent accept".
        if (stillOnTheLog(currentQuest) && handsOutTheItem(currentQuest))
            return currentQuest;

        for (uint32 questId : quests)
            if (stillOnTheLog(questId))
                return questId;

        // The item's own quest, on the log or not: the step has nothing to act on (the item
        // is not this quest's, or the quest is done) and using it on whatever `CurrentQuest`
        // happens to be would be using one quest's item on another's objective.
        return quests.front();
    }
}

namespace
{
    /// The `quest_item_missing` detail: what the *item* side is missing, or "" when the item is
    /// not what stopped the step (see `DoUse`, which then writes no row for this reason).
    ///
    /// A generic "no usable ITEM_CLASS_QUEST on-use item" text would also cover the `use` steps
    /// whose item sits in the bot's bags and whose *objective* is the dead end: quest
    /// 26674's Mistmantle Family Ring (59363) and 26720's Harris's Ampule (60206) are carried,
    /// while the objectives they have to be used on - 315 Stalvan
    /// Mistmantle and 43860 "Lurking Worgen Kill Credit" - have no spawn in the world at all.
    /// The bucket is only for an item the bot does not have and cannot use.
    std::string DescribeQuestItemUseBlocker(Player* bot, uint32 questId, uint32 guideItemId)
    {
        if (!bot || !questId)
            return "";

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return "the quest template could not be loaded";

        if (guideItemId)
        {
            // The step named the item and the bot carries a usable one: whatever stopped
            // `TryUseQuestItemOnObjective`, it was not the item.
            if (FindUsableQuestItem(bot, guideItemId))
                return "";

            std::string detail = "the guide's item " + std::to_string(guideItemId)
                + " is not in the bot's bags for quest " + std::to_string(questId);
            if (quest->GetSrcItemId() == guideItemId)
                detail += " (the quest hands it out at accept - quest_template.StartItem,"
                    " quest_template_addon.ProvidedItemCount - and it has no loot or vendor source)";
            return detail;
        }

        return "no usable ITEM_CLASS_QUEST on-use item in the bot's bags for the quest's incomplete monster/gameobject objective";
    }
}

void BotQuestDetail::BuildOwnedSummonIndex()
{
    OwnedSummonEntries();
}

namespace BotQuestDetail
{
    bool UseItemTeleportsToRowPoint(Player* bot, BotGuideStep const& step, uint32& spellId, WorldLocation& landing)
    {
        // A row's point and the landing of its item's teleport this far apart are still the same place.
        constexpr float LANDING_NEAR_ROW_YD = 40.0f;
        if (step.Action != BotGuideAction::Use || !step.ItemId || !step.QuestId || !step.HasCoordinate() || !step.HasMapId
            || step.MapId != bot->GetMapId() || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!own || IsGuideQuestObjectiveDone(bot, step.QuestId, *own))
            return false;
        Item* item = FindUsableQuestItem(bot, step.ItemId);
        if (!item || item->GetEntry() != step.ItemId)
            return false;
        uint32 const onUseSpell = GetItemOnUseSpell(item);
        SpellInfo const* spellInfo = onUseSpell ? sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo || (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return false;
        std::vector<uint32> served;
        bool selfCast = false;
        GetItemCreditedObjectives(onUseSpell, GetQuestItemCastSpell(item, onUseSpell), quest, served, selfCast);
        if (!selfCast || std::ranges::find(served, own->ID) == served.end())
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if ((effect.Effect != SPELL_EFFECT_TELEPORT_UNITS
                    && effect.Effect != SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN)
                || effect.TargetA.GetTarget() != TARGET_UNIT_CASTER)
                continue;
            SpellTargetPosition const* position = sSpellMgr->GetSpellTargetPosition(onUseSpell, effect.EffectIndex);
            if (!position || position->GetMapId() != bot->GetMapId()
                || position->GetExactDist2d(step.WorldX, step.WorldY) > LANDING_NEAR_ROW_YD)
                continue;
            spellId = onUseSpell;
            landing = *position;
            return true;
        }
        return false;
    }

    /// A spellclick that can seat the bot on a vehicle: the creature has a vehicle kit, or its click spell
    /// summons a vehicle. The Scourge Gryphons 29501/29488 at Death's Breach (no VehicleId; 54575/54568 fly the clicker
    /// away) were picked as 12680's ride: five clicks, each 'no vehicle kit', then vehicle_not_seated.
    bool SpellClickSeatsOnVehicle(Creature const* creature, uint32 clickSpell)
    {
        return creature->GetVehicleKit() || SpellSummonsVehicle(clickSpell, creature->GetMap()->GetDifficultyID());
    }

    /// how many living, attackable creatures stand within
    /// \a radius of (x, y) that are *not* already attacking the bot - i.e. how
    /// many the bot would *add* to its fight by running there. The retreat prefers a point that scores 0
    /// (a `River Crocolisk` on the escape line of the 26743 camp step). A radius of 0 scores
    /// 0, which leaves the straight-away line.
    uint32 CountNewHostiles(Player* bot, float x, float y, float radius)
    {
        if (radius <= 0.0f)
            return 0;

        std::vector<ObjectGuid> engaged;
        for (Unit* attacker : bot->getAttackers())
            if (attacker)
                engaged.push_back(attacker->GetGUID());

        struct NewHostileCheck
        {
            Player* Bot;
            float X;
            float Y;
            float RadiusSq;
            std::vector<ObjectGuid> const* Engaged;

            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                if (!creature || !creature->IsAlive())
                    return false;

                // Already on the bot: it is part of the fight being left, not a
                // reason the escape point is worse.
                if (std::find(Engaged->begin(), Engaged->end(), creature->GetGUID()) != Engaged->end())
                    return false;

                float const dx = creature->GetPositionX() - X;
                float const dy = creature->GetPositionY() - Y;
                if (dx * dx + dy * dy > RadiusSq)
                    return false;

                if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
                    if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                        || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                        return false;

                return Bot->IsValidAttackTarget(creature);
            }
        } check{ bot, x, y, radius * radius, &engaged };

        std::vector<Unit*> units;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), units, check);
        Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius);

        return uint32(units.size());
    }

    /// the point a break-off runs to. The ideal is still the
    /// line away from the attackers' centre, but it is only the *first candidate*:
    /// turns of +/-45/90/135 degrees are tried after it (never 180, which is back
    /// into the pack), and the first candidate with no creature that is not
    /// already on the bot within `Bot.Retreat.SafeRadius` wins. \a avoidIdeal drops
    /// the straight-away candidate, which is what a re-aim whose walk did not move
    /// the bot needs: the line it is on is blocked. Returns how many new hostiles
    /// the chosen point still has (0 when the preference is off).
    /// Whether (x, y, z) is in magma or slime, the liquids that deal environmental damage.
    bool IsHarmfulLiquidAt(Player* bot, float x, float y, float z)
    {
        LiquidData data;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &data,
            bot->GetCollisionHeight());
        return status != LIQUID_MAP_NO_WATER
            && data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime);
    }

    RetreatLine WalkRetreatLine(Player* bot, float dirX, float dirY, float distance)
    {
        RetreatLine line;
        line.X = bot->GetPositionX() + dirX * distance;
        line.Y = bot->GetPositionY() + dirY * distance;
        line.Z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(line.X, line.Y, line.Z);
        line.OldZ = line.Z;
        line.Reach = distance;
        if (!BotWalkValidator::AppliesTo(bot))
            return line;

        Movement::PointsArray path;
        path.push_back(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
        path.push_back(G3D::Vector3(line.X, line.Y, line.Z));
        BotWalkValidator::Options options;
        options.FollowGround = true;
        BotWalkValidator::Result const walk = BotWalkValidator::Validate(bot, path, options);
        line.Us = walk.Ns / 1000;
        if (!walk.Validated)
            return line;

        line.Traced = true;
        line.X = walk.EndX;
        line.Y = walk.EndY;
        line.Z = walk.EndZ;
        line.Reach = walk.WalkedYd;
        return line;
    }

    RetreatLine TraceRetreatLine(Player* bot, float dirX, float dirY, float distance)
    {
        constexpr float WET_STEP_YD = 1.5f;
        constexpr float WET_FLOOR_YD = 5.0f;    // the line's floor is looked for this far over and under the straight way

        RetreatLine line = WalkRetreatLine(bot, dirX, dirY, distance);
        Position const from = bot->GetPosition();
        auto const wetAt = [bot](float x, float y, float z)
        {
            BotHazard::LiquidContact const contact = BotHazard::GetLiquidContact(bot, x, y, z);
            return contact.Contact && contact.Harmful;
        };
        // out of the liquid every line leads away from the harm
        if (wetAt(from.GetPositionX(), from.GetPositionY(), from.GetPositionZ()))
            return line;

        uint32 const steps = std::max(1u, uint32(std::hypot(line.X - from.GetPositionX(), line.Y - from.GetPositionY()) / WET_STEP_YD));
        for (uint32 i = 1; i <= steps && !line.Wet; ++i)
        {
            float const part = float(i) / float(steps);
            float const x = from.GetPositionX() + (line.X - from.GetPositionX()) * part;
            float const y = from.GetPositionY() + (line.Y - from.GetPositionY()) * part;
            float const z = from.GetPositionZ() + (line.Z - from.GetPositionZ()) * part;
            float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, z + WET_FLOOR_YD, true, 2.0f * WET_FLOOR_YD);
            line.Wet = wetAt(x, y, floor > INVALID_HEIGHT ? floor : z);
        }
        return line;
    }
    /// \a vehicle's own script moves it - its waypoint path is running, or its SmartAI starts one
    /// (SMART_ACTION_WP_START in its creature script or in a timed actionlist the script calls). Crowley's Horse
    /// 35231 starts path 35231 5 s after the summon and ejects the rider at the end: the rider only casts.
    bool VehicleRunsOwnPath(Creature const* vehicle)
    {
        // A waypoint generator counts while it moves the vehicle: an Acherus Deathcharger 28782 left by its
        // Dark Rider kept a stalled one, and the bot that boarded it sat at the stable without the leg completing.
        if (vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE && !vehicle->movespline->Finalized())
            return true;
        if (vehicle->GetAIName() != "SmartAI")
            return false;

        static std::mutex cacheMutex;
        static std::unordered_map<uint32, bool> cache;
        uint32 const entry = vehicle->GetEntry();
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto itr = cache.find(entry); itr != cache.end())
            return itr->second;

        bool starts = false;
        for (SmartScriptHolder const& e : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (e.GetActionType() == SMART_ACTION_WP_START)
                starts = true;
            else if (e.GetActionType() == SMART_ACTION_CALL_TIMED_ACTIONLIST)
                for (SmartScriptHolder const& a : sSmartScriptMgr->GetScript(int32(e.action.timedActionList.id), SMART_SCRIPT_TYPE_TIMED_ACTIONLIST))
                    if (a.GetActionType() == SMART_ACTION_WP_START)
                        starts = true;
            if (starts)
                break;
        }
        cache.emplace(entry, starts);
        return starts;
    }

    /// \a caster is in \a spellInfo's range of \a target: the melee reach for a melee-range spell
    /// (Spell::GetMinMaxRange), else the spell's max range less a margin; a spell that takes no unit
    /// target (a self buff) is "in range" of anything within \a selfReach.
    bool IsInSpellReach(Unit const* caster, Unit const* target, SpellInfo const* spellInfo, float selfReach)
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return caster->GetDistance(target) <= selfReach;
        if (spellInfo->RangeEntry && (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE))
            return caster->IsWithinMeleeRange(target);
        return caster->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, caster) - 1.5f);
    }

    /// \a spellInfo has an effect aimed with a trajectory (TARGET_DEST_TRAJ): the client sends its pitch and speed.
    bool HasTrajDestEffect(SpellInfo const* spellInfo)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.TargetA.GetTarget() == TARGET_DEST_TRAJ || effect.TargetB.GetTarget() == TARGET_DEST_TRAJ)
                return true;
        return false;
    }
}

void BotQuestMgr::DoUse(Player* bot, State& state, BotGuideStep const& step)
{
    // `use` steps name the item to use (`use the Milly's Fire Extinguisher##58362`, carried
    // in `bot_guide_step.item_id`) and the quest is the one *that item* belongs
    // to, not the most recent accept - the compiler drops the quest from these steps and
    // a guide interleaves quests (see ResolveUseStepQuest). A `cast` step's id is a
    // spell, not an item, so it keeps the most recent accept; the item goes on the
    // incomplete objective's target either way.
    uint32 const guideItemId = step.Action == BotGuideAction::Use ? step.ItemId : 0;
    uint32 const questId = ResolveUseStepQuest(bot,
        step.QuestId ? step.QuestId : state.CurrentQuest, guideItemId);

    // A self-buff use (the row is done on its item's own aura) is the bot drinking the potion where its
    // spell may be cast; none of the targeted paths below applies to it.
    if (uint32 const selfBuffSpell = SelfBuffUseSpell(step))
        if (DoSelfBuffUse(bot, state, step, questId, selfBuffSpell))
            return;

    // The row's objective counts casts of a spell one of its group's items has: that item's use is the credit.
    if (questId && guideItemId && step.QuestId == questId && UseItemForCastCriterion(bot, state, step, questId))
        return;

    if (questId && UseQuestVehicleSpell(bot, state, questId))
        return;

    // A row with no item whose quest's `|invehicle` leg just before it boarded the vehicle the row's ability is
    // on: the vehicle is gone (the rider died, Repo 52265 despawned the horse), so the leg is ridden again - not a
    // missing quest item.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && RewindToVehicleLeg(bot, state, step, questId))
        return;

    if (CreditCastRowGossip(bot, state, step))
        return;

    // A `cast` step carrying its spell casts it (a trade-skill opener: one of its recipes). A spell the
    // bot cannot cast for want of the ability (not known, no credit, no recipe) is skipped: the step
    // advances with a `cast` `skipped` event. A cast the core rejects (a SpellCastResult error) fails the
    // step with `cast_step_failed`. Neither falls through to the quest-item paths below, which have no
    // item to use for it and would misreport it as `quest_item_missing`.
    if (step.Action == BotGuideAction::Cast && step.SpellId)
    {
        std::string castFailure;
        bool castError = false;
        if (CastStepSpell(bot, state, step, questId, castFailure, castError))
            return;
        if (!castFailure.empty())
        {
            if (castError)
            {
                RecordProblem(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                FailStep(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                return;
            }
            BOT_QUEST_DIAG(bot, state, "cast step skipped: " + castFailure);
            InteractEv("cast", bot, state, step.SpellId, ObjectGuid::Empty, questId, "skipped")
                .UInt("spell", step.SpellId).Str("reason", castFailure).Emit();
            Advance(bot, state);
            return;
        }
    }

    // An objective credited for each of the bot's own summoned creatures brought to its giver, which the
    // item makes out of the creatures its trap works on (12698's Scarlet Ghouls): gather them here first.
    if (questId && guideItemId && GatherOwnedSummonsWithItem(bot, state, questId, guideItemId))
        return;

    // The item landed on a creature whose gossip hello credits the row's objective: that hello is the credit, on the
    // creature the item reached wherever it stands around the row's point.
    if (questId && guideItemId && state.ItemUseHelloStep == state.Step && state.ItemUseHelloKey == state.EvStepOpenMs
        && step.QuestId == questId)
    {
        constexpr float ITEM_AREA_RADIUS = 120.0f;
        if (CreditGossipHelloProxyObjective(bot, state, step, {}, ITEM_AREA_RADIUS))
            return;
    }

    // The row names the creature the item works on (compiled from its spell's conditions).
    if (questId && guideItemId && step.NpcId && UseItemOnStepCreature(bot, state, step, questId, guideItemId))
        return;

    // A row compile left without a creature (its spell's conditions name several): the conditions
    // pick the nearest of them while a creature objective is open, before the objective-target and
    // self-cast paths below aim the item elsewhere.
    if (questId && guideItemId && !step.NpcId
        && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId, /*interactionObjective*/ true))
        return;

    // The row's item is a container of the bags with no on-use spell: using it opens it.
    if (questId && guideItemId && !FindUsableQuestItem(bot, guideItemId))
        if (Item* container = bot->GetItemByEntry(guideItemId); container && container->GetTemplate()->HasFlag(ITEM_FLAG_HAS_LOOT))
        {
            uint64 const containerGuid = container->GetGUID().GetCounter();
            bool const took = sBotLootMgr->OpenContainerItem(bot, container);
            InteractEv("use", bot, state, guideItemId, ObjectGuid::Empty, questId, took ? "opened" : "nothing_taken")
                .Str("kind", "container").UInt("item", guideItemId).UInt("item_guid", containerGuid).Emit();
            if (took)
                return;
        }

    // A bound row whose item is used beside its group's kills' corpses (an area spell that takes the dead).
    if (questId && guideItemId && step.Bound && UseItemBesideCorpse(bot, state, step, questId))
        return;

    uint32 const landedBefore = state.ItemUseLandedCount;
    uint32 const stepBefore = state.Step;
    int32 const totalBefore = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
    if (questId && TryUseQuestItemOnObjective(bot, state, questId, guideItemId))
    {
        if (step.Bound)
        {
            // A target to use the item on: the row is acting, not waiting.
            state.BoundIdleRows = 0;
            state.BoundWaitStep = UINT32_MAX;
            // The use landed and credited nothing: the group's talk row on that creature is the one that credits.
            if (!state.Halted && state.Step == stepBefore && state.ItemUseLandedCount != landedBefore
                && GetQuestObjectiveTotal(bot, questId) == totalBefore)
                HandOverToBoundTalkRow(bot, state, state.ItemUseLandedEntry);
        }
        return;
    }

    // An itemless use row whose own objective an extra action button the bot holds credits: the press is the interaction.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && step.QuestId == questId
        && PressRowObjectiveButton(bot, state, step))
        return;

    // An itemless use row whose own objective nothing in the world data credits (a client-side mechanic such as the
    // Rostrum of Transformation's appearance change): credited at the row's point.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && step.QuestId == questId
        && MechanicSkipRowObjective(bot, state, step))
    {
        if (!step.Bound && StepOwnObjectiveFull(bot, step, questId))
        {
            state.EvDoneWhy = PROBLEM_MECHANIC_SKIP;
            Advance(bot, state);
        }
        return;
    }

    // A use row whose own objective is full, whatever credited it, has nothing left to use: a row with no item, or one whose
    // item the use has consumed.
    if (questId && (!guideItemId || !FindUsableQuestItem(bot, guideItemId)) && step.Action == BotGuideAction::Use && step.QuestId == questId && step.ObjectiveIndex >= 1
        && !step.Bound && StepOwnObjectiveFull(bot, step, questId))
    {
        Advance(bot, state);
        return;
    }

    // An itemless use row whose own objective the use spell of spawned objects credits: the objects around its point are
    // used one after another until the objective is full.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && step.QuestId == questId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(questId), step.ObjectiveIndex);
            own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && SpawnedGameObjectSpellCredits(uint32(own->ObjectID)))
        {
            if (StepOwnObjectiveFull(bot, step, questId))
            {
                if (!step.Bound)
                    Advance(bot, state);
                return;
            }
            if (CreditGameObjectDeliveredObjective(bot, state, step))
                return;
        }

    if (questId && !guideItemId && UseStepPointGameObject(bot, state, step, questId))
        return;

    if (questId && guideItemId && !step.NpcId && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId))
        return;

    // A row carrying a scripted event is the executor's (DoScriptedEvent); UseSceneItem stays for
    // the rows of an older import without the event columns.
    if (questId && guideItemId && !step.HasScriptedEvent() && UseSceneItem(bot, state, step, questId, guideItemId))
        return;

    // The step cannot be executed. Only the *item* being absent is this bucket's defect:
    // the guide named an item the bot does not have (or the quest has an item objective
    // and the bot carries no usable item for it). A `use` step whose item is in the bags
    // and whose objective's target is not in the world is a different defect, and this is
    // where that was misreported: quests 26674 and 26720 filled `quest_item_missing` (63
    // and 79 row hits) with "no usable ITEM_CLASS_QUEST on-use item ..." while the ring
    // and the ampule sat in their bags and the objective's creature (315 Stalvan
    // Mistmantle, 43860 "Lurking Worgen Kill Credit") has no spawn at all. Say what is
    // actually missing; leave the quest to the give-up path, whose `objective_no_credit`
    // row is the honest bucket for "the world cannot credit this objective" and now names
    // the objective (RecordObjectiveDefect).
    // The guide's item has credited everything its own spell serves (the Teleportation Scroll 227669's
    // KILL_CREDIT 228581 "Use the teleportation scroll", its DUMMY the teleport): the row's use is done, and the
    // quest's other objectives ("Meet Jaina in Silithus") are the next rows'. Zygor's `|complete zone("Silithus")`.
    if (questId && guideItemId && !step.Bound)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            if (Item* item = FindUsableQuestItem(bot, guideItemId))
                if (uint32 const spellId = GetItemOnUseSpell(item))
                {
                    std::vector<uint32> served;
                    bool selfCast = false;
                    GetItemCreditedObjectives(spellId, GetQuestItemCastSpell(item, spellId), quest, served, selfCast);
                    bool const allFull = !served.empty() && std::ranges::all_of(served, [&](uint32 objectiveId)
                    {
                        QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId);
                        return objective && (objective->StorageIndex < 0
                            ? bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective->ID)
                            : bot->GetQuestObjectiveData(*objective) >= objective->Amount);
                    });
                    if (allFull)
                    {
                        BOT_QUEST_DIAG(bot, state, "the item's own credit is full; the quest's other objectives are the next rows'",
                            "item " + std::to_string(guideItemId) + " spell " + std::to_string(spellId));
                        Advance(bot, state);
                        return;
                    }
                }

    // The guide's item is not in the bags and no creature or gameobject loots it, while the quest's open required
    // objective is one nothing in the world data credits (the mechanic the item starts is client-side): the use is
    // passed, and the objective's own row credits it (MechanicSkipObjectives).
    if (questId && guideItemId && !step.Bound && !bot->HasItemCount(guideItemId, 1, true)
        && GetItemSourceCreatures(guideItemId).empty() && GetItemSourceGameObjects(guideItemId).empty()
        && !UncreditableObjectives(bot, questId).empty())
    {
        std::string detail = "item " + std::to_string(guideItemId) + " is not in the bags and no creature or gameobject loots it";
        for (QuestObjective const* objective : UncreditableObjectives(bot, questId))
            detail += "; " + DescribeUncreditableObjective(*objective);
        GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", questId).Str("kind", "item").UInt("item", guideItemId)
            .Str("missing_credit", detail).Emit();
        RecordProblem(bot, state, questId, PROBLEM_MECHANIC_SKIP, "use row passed: " + detail);
        state.EvDoneWhy = PROBLEM_MECHANIC_SKIP;
        Advance(bot, state);
        return;
    }

    if (questId && HasIncompleteInteractionObjective(bot, questId))
    {
        // The use cannot credit the quest's open objective - stop, not skip.
        std::string const blocker = DescribeQuestItemUseBlocker(bot, questId, guideItemId);

        // The guide's item cannot reach the bags on this server (no item template, or no loot source and not the
        // quest's start item) while the row's MONSTER objective is credited by a creature's SmartAI gossip hello:
        // that hello is the server's interaction for the objective, opened on the crediting creatures around the
        // row's point; with none standing there the row holds for their respawn.
        if (!blocker.empty() && guideItemId && step.QuestId == questId && !FindUsableQuestItem(bot, guideItemId))
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            bool const unobtainable = !sObjectMgr->GetItemTemplate(guideItemId)
                || (quest && quest->GetSrcItemId() != guideItemId && GetItemSourceCreatures(guideItemId).empty()
                    && GetItemSourceGameObjects(guideItemId).empty());
            QuestObjective const* objective = quest && step.ObjectiveIndex > 0 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            if (unobtainable && objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
                && GossipHelloCreditRespawnS(uint32(objective->ObjectID)) > 0)
            {
                constexpr float ITEM_AREA_RADIUS = 120.0f;
                if (CreditGossipHelloProxyObjective(bot, state, step, {}, ITEM_AREA_RADIUS))
                    return;
                if (step.Bound && HoldBoundRow(bot, state, step, questId, uint32(objective->ObjectID), /*walkToPoint*/ true))
                    return;
            }
        }

        // A creature at the point can credit the objective for the bot's presence, on its own timer.
        constexpr uint32 PRESENCE_CREDIT_WAIT_MS = 5 * IN_MILLISECONDS;
        if (!blocker.empty() && step.QuestId == questId && state.ItemMissingStep != state.Step)
        {
            state.ItemMissingStep = state.Step;
            state.ItemMissingMs = getMSTime();
        }
        if (!blocker.empty() && step.QuestId == questId && getMSTimeDiff(state.ItemMissingMs, getMSTime()) < PRESENCE_CREDIT_WAIT_MS)
            return;

        if (!blocker.empty())
        {
            RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
            FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
        }
        else if (step.Bound)
        {
            // The item has nothing in the world to land on and the row's MONSTER objective is credited by a creature's
            // gossip hello: that hello is the credit, opened the way a talk row opens it (the item's own effect cannot land,
            // as when its missile needs terrain data this world lacks).
            if (CreditGossipHelloProxyObjective(bot, state, step))
                return;

            // A bound `use` row is its step's objective - with no living target it waits
            // at its point for a respawn (or lets its group's other rows act) instead of handing
            // the objective to a following step.
            // The creature it waits for is the row's own: its group's row naming a creature (`kill X` before `use the
            // item on its corpse`), else the creature whose death credits the row's open objective, else the creature
            // the row's item credits it on by a spell hit, else that objective's entry. Only without an own objective is
            // it the quest's first open required one.
            uint32 entry = 0;
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            QuestObjective const* own = quest && step.QuestId == questId && step.ObjectiveIndex >= 1
                ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            if (own && (own->Type == QUEST_OBJECTIVE_MONSTER || own->Type == QUEST_OBJECTIVE_GAMEOBJECT) && own->ObjectID > 0
                && own->StorageIndex >= 0 && bot->GetQuestObjectiveData(*own) < own->Amount)
            {
                uint32 first = 0, end = 0;
                BoundGroupRange(state, state.Step, first, end);
                for (uint32 i = first; i < end && !entry; ++i)
                {
                    BotGuideStep const& row = state.Route->Steps[i];
                    if (i != state.Step && row.NpcId && row.QuestId == questId && row.ObjectiveIndex == step.ObjectiveIndex)
                        entry = row.NpcId;
                }
                if (!entry && own->Type == QUEST_OBJECTIVE_MONSTER)
                    if (std::vector<uint32> const& killers = GetKillCreditCreatures(uint32(own->ObjectID)); !killers.empty())
                        entry = killers.front();
                if (!entry && own->Type == QUEST_OBJECTIVE_MONSTER && guideItemId)
                    if (SpellHitCreditSources const& hit = ItemSpellHitCreditSources(guideItemId, uint32(own->ObjectID));
                        !hit.Creatures.empty())
                        entry = hit.Creatures.front();
                if (!entry)
                    entry = uint32(own->ObjectID);
            }
            if (!entry && quest)
                for (QuestObjective const& objective : quest->GetObjectives())
                    if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_GAMEOBJECT)
                        && !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
                        && objective.ObjectID > 0 && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    {
                        entry = uint32(objective.ObjectID);
                        break;
                    }
            HoldBoundRow(bot, state, step, questId, entry, /*walkToPoint*/ true);
        }
        else
        {
            // A `use` line that its own step group follows with an objective step of the same
            // quest (`use the Milly's Fire Extinguisher##58362` + `|q 26391/1` at the vineyard)
            // is that step's hint: the objective step hunts the targets' spawns and has its own
            // budget and its own stop. Handing over is a normal advance, not a skip. A `use` row that names no quest
            // looks into the next group too: that group's kill row waits for a target that is dead for now.
            if (state.Route)
            {
                uint32 lastOrder = step.Order;
                for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
                {
                    BotGuideStep const& next = state.Route->Steps[i];
                    if (next.Order != lastOrder)
                    {
                        if (step.QuestId || lastOrder != step.Order)
                            break;
                        lastOrder = next.Order;
                    }
                    if (next.QuestId == questId
                        && (next.Action == BotGuideAction::Objective || next.Action == BotGuideAction::Collect
                            || next.Action == BotGuideAction::Complete || next.Action == BotGuideAction::Kill))
                    {
                        BOT_QUEST_DIAG(bot, state, "no target for the quest item in range; the "
                            + std::string(ActionName(next.Action)) + " step " + std::to_string(i) + " of quest "
                            + std::to_string(questId) + " carries the objective");
                        Advance(bot, state);
                        return;
                    }
                }
            }

            // Otherwise the target is judged where the step means it: a `use` line usually carries
            // no point of its own and inherits its group's, so a bot not there yet walks there first.
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
            {
                BOT_QUEST_DIAG(bot, state, "no target for the quest item in range; walking to the use step's point",
                    DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return;
            }

            std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
            std::string const detail = "no objective target for the carried quest item of quest "
                + std::to_string(questId) + " at the step's point" + (undeliverable.empty() ? std::string() : (": " + undeliverable));
            BOT_QUEST_DIAG(bot, state, detail);
            FailStep(bot, state, questId, STOP_USE_NO_TARGET, detail);
        }
        return;
    }
    else
        BOT_QUEST_DIAG(bot, state, questId ? "no usable quest item for this objective"
                                     : "use step without a quest to use the item on");

    Advance(bot, state);
}

namespace
{
    /// The spells whose casts the criteria of \a tree count (CriteriaType::CastSpell).
    void CollectCastSpellCriteria(CriteriaTree const* tree, std::vector<uint32>& spells, uint32 depth = 0)
    {
        if (!tree || depth > 8)
            return;
        if (::Criteria const* criteria = tree->Criteria)
        {
            if (CriteriaType(criteria->Entry->Type) == CriteriaType::CastSpell && criteria->Entry->Asset.SpellID > 0)
                spells.push_back(uint32(criteria->Entry->Asset.SpellID));
            return;
        }
        for (CriteriaTree const* child : tree->Children)
            CollectCastSpellCriteria(child, spells, depth + 1);
    }

    /// The on-use spell of item \a itemId that is one of \a spells, 0 when it has none.
    uint32 OnUseSpellAmong(uint32 itemId, std::vector<uint32> const& spells)
    {
        if (ItemTemplate const* const proto = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr)
            for (ItemEffectEntry const* effect : proto->Effects)
                if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && std::ranges::find(spells, uint32(effect->SpellID)) != spells.end())
                    return uint32(effect->SpellID);
        return 0;
    }

    /// The item \a spellInfo is used on: one without an enchantment before one whose enchantment would be replaced,
    /// and one in the bags before a worn one.
    Item* FindItemSpellTarget(Player* bot, SpellInfo const* spellInfo, Item const* used)
    {
        Item* best = nullptr;
        uint32 bestRank = 0;
        bot->ForEachItem(ItemSearchLocation::Inventory | ItemSearchLocation::Equipment, [&](Item* item)
        {
            if (item != used && item->GetTemplate()->GetInventoryType() != INVTYPE_NON_EQUIP && item->IsFitToSpellRequirements(spellInfo))
            {
                uint32 const rank = 1 + (item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) ? 0 : 2) + (item->IsEquipped() ? 0 : 1);
                if (rank > bestRank)
                {
                    best = item;
                    bestRank = rank;
                }
            }
            return ItemSearchCallbackResult::Continue;
        });
        return best;
    }
}

bool BotQuestMgr::UseItemForCastCriterion(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    QuestObjective const* const own = quest && step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!own || own->Type != QUEST_OBJECTIVE_CRITERIA_TREE || own->ObjectID <= 0 || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE
        || IsGuideQuestObjectiveDone(bot, questId, *own))
        return false;
    std::vector<uint32> wanted;
    CollectCastSpellCriteria(sCriteriaMgr->GetCriteriaTree(uint32(own->ObjectID)), wanted);
    if (wanted.empty())
        return false;

    // The row's item, or the item of another row of its group: a guide lists every item the step may show.
    uint32 itemId = step.ItemId;
    uint32 spellId = OnUseSpellAmong(itemId, wanted);
    if (!spellId && step.Bound && state.Route)
    {
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        for (uint32 i = first; i < end && !spellId; ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (row.Action == BotGuideAction::Use && row.QuestId == questId && row.ObjectiveIndex == step.ObjectiveIndex)
            {
                itemId = row.ItemId;
                spellId = OnUseSpellAmong(itemId, wanted);
            }
        }
    }
    SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!spellInfo)
        return false;

    if (BotTravelMgr::WaitsOutCast(bot))
        return true;

    // The accept hands the item out, and a quest taken before its data did so never got it.
    Item* const item = bot->GetItemByEntry(itemId);
    if (!item)
        return RetakeQuestForSourceItem(bot, state, questId, itemId);

    SpellCastTargets targets;
    if (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_ITEM)
    {
        Item* const target = FindItemSpellTarget(bot, spellInfo, item);
        if (!target)
        {
            BOT_QUEST_DIAG(bot, state, "no carried item fits the spell of item " + std::to_string(itemId));
            return false;
        }
        targets.SetItemTarget(target);
    }
    else
        targets.SetUnitTarget(bot);

    constexpr uint32 CAST_CRITERION_RETRY_MS = 3000;
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < CAST_CRITERION_RETRY_MS)
        return true;
    if (bot->IsInCombat() && !spellInfo->CanBeUsedInCombat(bot))
        return true;
    if (HoldForLanding(bot, state))
        return true;
    if (bot->isMoving())
        bot->StopMoving();
    if (bot->IsMounted())
        BotTravelMgr::Dismount(bot);

    // The cast may consume the item: what the event names is read before it.
    uint32 const targetEntry = targets.GetItemTarget() ? targets.GetItemTarget()->GetEntry() : 0;
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    state.LastItemUseMs = now;
    InteractEv("use", bot, state, itemId, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "cast" : "cast_failed")
        .Str("kind", "cast_criterion").UInt("item", itemId).UInt("spell", spellId).UInt("target_item", targetEntry)
        .UInt("objective", own->ID).Int("cast_result", int32(result)).Emit();
    return true;
}

bool BotQuestMgr::IsBoundUseRowSpent(Player* bot, BotGuideStep const& step)
{
    if (!step.Bound || step.Action != BotGuideAction::Use || !step.ItemId || !step.QuestId || step.NpcId || SelfBuffUseSpell(step)
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    Item* item = quest ? FindUsableQuestItem(bot, step.ItemId) : nullptr;
    if (!item)
        return false;

    // Every on-use effect counts: an item can carry its credit in a spell of its own beside the one that acts.
    bool credits = false;
    for (ItemEffectEntry const* effect : item->GetEffects())
    {
        SpellInfo const* spellInfo = effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE
            ? sSpellMgr->GetSpellInfo(effect->SpellID, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            continue;
        std::vector<uint32> served;
        bool selfCast = false;
        GetItemCreditedObjectives(spellInfo->Id, GetQuestItemCastSpell(item, spellInfo->Id), quest, served, selfCast);
        if (served.empty())
            continue;
        // A credit that comes with a hit on a creature: the item stays of use in the fights of the quest's kill objectives.
        if (selfCast && (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return false;
        for (uint32 objectiveId : served)
        {
            QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId);
            if (!objective || !IsGuideQuestObjectiveDone(bot, step.QuestId, *objective))
                return false;
        }
        credits = true;
    }
    return credits;
}

Creature* BotQuestMgr::UseStepCreatureInReach(Player* bot, State const& state, BotGuideStep const& step) const
{
    if (step.Action != BotGuideAction::Use || !step.ItemId || !step.NpcId || SelfBuffUseSpell(step))
        return nullptr;
    // DoUse's quest and UseItemOnStepCreature's gates: the quest in progress, the row's own objective still open.
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, step.ItemId);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (IsGuideQuestObjectiveDone(bot, questId, objective))
                return nullptr;
        }
    Item* item = FindUsableQuestItem(bot, step.ItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return nullptr;
    // The nearest living one within the spell's reach is the one UseItemOnStepCreature picks (its nearest in search range).
    float const searchYd = std::max(BOT_QUEST_ITEM_RANGE, spellInfo->GetMaxRange(false, bot)) + 5.0f;
    Creature* target = FindNearestOfEntriesExcept(bot, { step.NpcId }, searchYd, ItemUseSeededThisStep(state),
        ItemUseUnreachableThisStep(state));
    if (!target || !IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
        return nullptr;
    return target;
}

BotGuideStep const* BotQuestMgr::OpenConditionUseRow(Player* bot, State const& state, uint32& questId, uint32& spellId,
    std::vector<uint32>& entries) const
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return nullptr;
    uint32 first = 0;
    uint32 end = 0;
    BoundGroupRange(state, state.Step, first, end);
    for (uint32 i = first; i < end && i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action != BotGuideAction::Use || row.NpcId || !row.ItemId)
            continue;
        uint32 const rowQuest = ResolveUseStepQuest(bot, row.QuestId ? row.QuestId : state.CurrentQuest, row.ItemId);
        if (!rowQuest || bot->GetQuestStatus(rowQuest) != QUEST_STATUS_INCOMPLETE)
            continue;
        if (row.QuestId == rowQuest && row.ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(rowQuest))
                if (QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex))
                    if (IsGuideQuestObjectiveDone(bot, rowQuest, *objective))
                        continue;
        Item* const item = FindUsableQuestItem(bot, row.ItemId);
        if (!item || item->GetEntry() != row.ItemId)
            continue;
        uint32 const rowSpell = GetItemOnUseSpell(item);
        SpellInfo const* const spellInfo = rowSpell ? sSpellMgr->GetSpellInfo(rowSpell, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            continue;
        std::vector<uint32> rowEntries = SpellConditionCreatureEntries(spellInfo);
        if (rowEntries.empty())
            continue;
        questId = rowQuest;
        spellId = rowSpell;
        entries = std::move(rowEntries);
        return &row;
    }
    return nullptr;
}

bool BotQuestMgr::UseConditionItemBeforeFight(Player* bot, State& state, Creature* target)
{
    if (!target || !target->IsAlive())
        return false;
    uint32 questId = 0;
    uint32 spellId = 0;
    std::vector<uint32> entries;
    BotGuideStep const* const row = OpenConditionUseRow(bot, state, questId, spellId, entries);
    if (!row || std::find(entries.begin(), entries.end(), target->GetEntry()) == entries.end())
        return false;

    SyncItemUseStreak(state);
    // Used on it already (or refused on it once): the fight is all that is left.
    if (state.ItemUseSeeded.count(target->GetGUID()) || state.ItemUseUnreachable.count(target->GetGUID())
        || target->HasAura(spellId, bot->GetGUID()))
        return false;

    Item* const item = FindUsableQuestItem(bot, row->ItemId);
    SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!item || !spellInfo)
        return false;
    bool const explicitUnit = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
    bool const inReach = explicitUnit ? IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE)
        : bot->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    if (!inReach || !bot->IsWithinLOSInMap(target))
        return false;           // out of the spell's reach: the fight closes in, the next tick tries again

    if (HoldForLanding(bot, state))
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (explicitUnit)
        BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", row->ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target)).Str("why", "attacker_before_fight");
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    state.LastItemUseMs = getMSTime();
    if (result == SPELL_CAST_OK)
    {
        state.ItemUseSeeded.insert(target->GetGUID());
        RefreshStepBudget(state, state.LastItemUseMs);
        return true;
    }
    state.ItemUseUnreachable.insert(target->GetGUID());
    return false;
}

bool BotQuestMgr::UseItemOnStepCreature(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // The row's own objective (Zygor's 1-based `|q` index) already full: nothing to use the item for.
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (IsGuideQuestObjectiveDone(bot, questId, objective))
                return false;
        }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // A row naming several creatures takes one use on each: those whose own MONSTER objective of the quest is full are done.
    std::vector<uint32> entries = step.NpcEntries();
    if (Quest const* quest = entries.size() > 1 ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
        std::erase_if(entries, [&](uint32 entry)
        {
            return std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
            {
                return objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == entry
                    && bot->GetQuestObjectiveData(objective) >= objective.Amount;
            });
        });

    SyncItemUseStreak(state);
    Creature* target = FindNearestOfEntriesExcept(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded,
        &state.ItemUseUnreachable);
    if (!target)
    {
        // None living in reach: walk to the row's point, then a bound row waits there for a respawn.
        // Never the self-cast the paths below fall back to - the row says what the item is for.
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(step.NpcId) + " for item " + std::to_string(guideItemId)
                + " in reach; walking to the use step's point", DescribeTravelTarget(bot, step));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
        if (step.Bound)
            return HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
        return false;
    }

    // The spell is in flight on it (an aura the item's spell keeps on the creature).
    if (target->HasAura(spellId, bot->GetGUID()))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    if (!IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " on it",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        GoToUseTarget(bot, state, target);
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    BotAI::FaceForAction(bot, target);
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ true, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target));
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    if (NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target, result))
        return true;        // the step failed on the refusal or no-credit bound
    RefreshStepBudget(state, now);
    if (step.Bound)
    {
        state.BoundIdleRows = 0;
        state.BoundWaitStep = UINT32_MAX;
    }
    return true;
}

namespace
{
    constexpr float CORPSE_USE_SEARCH_RANGE = 60.0f;      // the corpses the use row walks to around the bot
    constexpr float CORPSE_USE_HUNT_RADIUS = 60.0f;       // "enemies around this area": around the row's point
    constexpr float CORPSE_USE_HUNT_HEIGHT = 25.0f;       // ... and within this height of it
    constexpr uint32 CORPSE_USE_CREDIT_WAIT_MS = 2500;    // the use's credit lands with the cast; then it is judged
    constexpr uint32 CORPSE_USE_MISSES = 2;               // uses in a row beside an entry's corpses that credit nothing

    /// The item spell is used beside a corpse: it may hit dead units, takes no explicit unit target, and an effect hits
    /// the units in an area around the caster. \a radius is that area's.
    bool CorpseItemSpell(SpellInfo const* info, float& radius)
    {
        if (!info || !info->IsAllowingDeadTarget() || (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA || target.GetObjectType() != TARGET_OBJECT_TYPE_UNIT)
                    continue;
                if (target.GetReferenceType() != TARGET_REFERENCE_TYPE_SRC && target.GetReferenceType() != TARGET_REFERENCE_TYPE_CASTER)
                    continue;
                radius = effect.CalcRadius(nullptr, index).Max;
                if (radius > 0.0f)
                    return true;
            }
        }
        return false;
    }
}

uint32 BotQuestMgr::CorpseUseRow(Player* bot, State const& state, uint32 index, uint32& questId, Item*& item, uint32& spellId,
    float& radius) const
{
    if (!state.Route || index >= state.Route->Steps.size() || !state.Route->Steps[index].Bound)
        return UINT32_MAX;
    uint32 first = 0, end = 0;
    BoundGroupRange(state, index, first, end);
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = first; i < end; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (row.Action != BotGuideAction::Use || !row.ItemId || !row.QuestId || row.NpcId || !BoundRowApplies(bot, row)
            || bot->GetQuestStatus(row.QuestId) != QUEST_STATUS_INCOMPLETE)
            continue;
        bool const killRow = std::ranges::any_of(rows.begin() + first, rows.begin() + end, [&](BotGuideStep const& other)
        {
            return other.Action == BotGuideAction::Kill && other.QuestId == row.QuestId;
        });
        if (!killRow)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        QuestObjective const* own = quest && row.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, row.ObjectiveIndex) : nullptr;
        if (own && IsGuideQuestObjectiveDone(bot, row.QuestId, *own))
            continue;
        Item* carried = FindUsableQuestItem(bot, row.ItemId);
        uint32 const carriedSpell = GetItemOnUseSpell(carried);
        if (!carried || !carriedSpell || !CorpseItemSpell(sSpellMgr->GetSpellInfo(carriedSpell, DIFFICULTY_NONE), radius))
            continue;
        questId = row.QuestId;
        item = carried;
        spellId = carriedSpell;
        return i;
    }
    return UINT32_MAX;
}

std::vector<uint32> BotQuestMgr::CorpseUseKillEntries(Player* bot, State const& state, uint32 useRow) const
{
    std::vector<uint32> entries;
    if (!state.Route || useRow >= state.Route->Steps.size())
        return entries;
    BotGuideStep const& use = state.Route->Steps[useRow];
    uint32 first = 0, end = 0;
    BoundGroupRange(state, useRow, first, end);
    for (uint32 i = first; i < end; ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action == BotGuideAction::Kill && row.QuestId == use.QuestId)
            for (uint32 entry : row.NpcEntries())
                if (std::ranges::find(entries, entry) == entries.end())
                    entries.push_back(entry);
    }

    // The kill rows name no creature: the creatures the bot may fight around the row's point.
    if (entries.empty())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, use, x, y, z)
            || bot->GetExactDist2d(x, y) > CORPSE_USE_HUNT_RADIUS + BOT_CREATURE_SEARCH_RANGE)
            return entries;
        std::list<Creature*> nearby;
        bot->GetCreatureListWithOptionsInGrid(nearby, BOT_CREATURE_SEARCH_RANGE, FindCreatureOptions());
        for (Creature* creature : nearby)
        {
            if (creature->GetExactDist2d(x, y) > CORPSE_USE_HUNT_RADIUS || std::ranges::find(entries, creature->GetEntry()) != entries.end())
                continue;
            // An enemy of the area stands on its ground: no ambient effect (a creature of no type) and none hovering
            // far above or below the point.
            if (creature->GetCreatureType() == CREATURE_TYPE_NOT_SPECIFIED || std::fabs(creature->GetPositionZ() - z) > CORPSE_USE_HUNT_HEIGHT)
                continue;
            // A corpse counts as the kill it was: the entries of the dead ones around are kept with the living.
            if (creature->IsAlive() ? BotTargetMgr::IsFightable(bot, creature) : bot->IsHostileTo(creature))
                entries.push_back(creature->GetEntry());
        }
    }
    std::erase_if(entries, [&](uint32 entry) { return state.CorpseUseNoCredit.contains(entry); });
    return entries;
}

Creature* BotQuestMgr::FindUnusedCorpse(Player* bot, State const& state, std::vector<uint32> const& entries) const
{
    Creature* nearest = nullptr;
    float best = 0.0f;
    for (uint32 entry : entries)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithEntryInGrid(creatures, entry, CORPSE_USE_SEARCH_RANGE);
        for (Creature* creature : creatures)
        {
            if (creature->IsAlive() || !creature->IsInWorld() || state.CorpseUseDone.contains(creature->GetGUID()))
                continue;
            float const distance = bot->GetExactDist(creature);
            if (!nearest || distance < best)
            {
                nearest = creature;
                best = distance;
            }
        }
    }
    return nearest;
}

bool BotQuestMgr::UseItemBesideCorpse(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    uint32 rowQuest = 0;
    Item* item = nullptr;
    uint32 spellId = 0;
    float radius = 0.0f;
    uint32 const useRow = CorpseUseRow(bot, state, state.Step, rowQuest, item, spellId, radius);
    if (useRow != state.Step || rowQuest != questId)
        return false;

    uint32 const now = getMSTime();
    int32 const total = GetQuestObjectiveTotal(bot, questId);
    if (state.CorpseUsePendingEntry)
    {
        if (total != state.CorpseUsePendingTotal)
        {
            state.CorpseUseMisses.erase(state.CorpseUsePendingEntry);
            state.CorpseUsePendingEntry = 0;
        }
        else if (getMSTimeDiff(state.CorpseUsePendingMs, now) >= CORPSE_USE_CREDIT_WAIT_MS)
        {
            // The item was used beside that corpse and nothing rose. A second corpse of the entry in a row that credits
            // nothing: its entry's corpses credit nothing.
            uint32 const misses = ++state.CorpseUseMisses[state.CorpseUsePendingEntry];
            GuideEv("quest", "corpse_use_no_credit", bot, state).UInt("quest", questId).UInt("entry", state.CorpseUsePendingEntry)
                .UInt("item", step.ItemId).UInt("spell", spellId).UInt("misses", misses).Emit();
            if (misses >= CORPSE_USE_MISSES)
                state.CorpseUseNoCredit.insert(state.CorpseUsePendingEntry);
            state.CorpseUsePendingEntry = 0;
        }
        else
            return true;
    }

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, now);
        return true;
    }

    std::vector<uint32> const entries = CorpseUseKillEntries(bot, state, useRow);
    Creature* corpse = FindUnusedCorpse(bot, state, entries);
    if (!corpse)
    {
        // No fresh corpse: the group's kill row makes one.
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        for (uint32 n = end - first; n > 0; --n)
        {
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step == before || state.Route->Steps[state.Step].Action == BotGuideAction::Kill)
                break;
        }
        if (state.Step != useRow)
        {
            BOT_QUEST_DIAG(bot, state, "no fresh corpse for item " + std::to_string(step.ItemId) + "; the group's kill row makes one");
            return true;
        }
        return HoldBoundRow(bot, state, step, questId, entries.empty() ? 0 : entries.front(), /*walkToPoint*/ true);
    }

    // Beside it, well inside the spell's area around the caster.
    float const reach = std::max(1.5f, radius - 2.0f);
    if (bot->GetExactDist(corpse) > reach)
    {
        BOT_QUEST_DIAG(bot, state, "walking beside " + corpse->GetName() + "'s corpse (entry " + std::to_string(corpse->GetEntry())
            + ") to use item " + std::to_string(step.ItemId), std::to_string(uint32(bot->GetExactDist(corpse))) + " yd away");
        WalkToTarget(bot, state, corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ());
        RefreshStepBudget(state, now);
        return true;
    }

    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        return true;
    }
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    state.LastItemUseMs = now;
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
    InteractEv("use", bot, state, corpse->GetEntry(), corpse->GetGUID(), questId, "used").Str("kind", "quest_item_corpse")
        .UInt("item", step.ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result)).Real("yd", bot->GetExactDist(corpse))
        .Int("total", total).Emit();
    if (result == SPELL_CAST_OK)
    {
        // The spell takes every corpse in its area: the others beside this one are used with it.
        for (uint32 entry : entries)
        {
            std::list<Creature*> around;
            bot->GetCreatureListWithEntryInGrid(around, entry, radius);
            for (Creature* other : around)
                if (!other->IsAlive())
                    state.CorpseUseDone.insert(other->GetGUID());
        }
        state.CorpseUseDone.insert(corpse->GetGUID());
        state.CorpseUsePendingEntry = corpse->GetEntry();
        state.CorpseUsePendingTotal = total;
        state.CorpseUsePendingMs = now;
    }
    else if (NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, corpse, result))
        return true;        // the step failed on the refusal
    RefreshStepBudget(state, now);
    state.BoundIdleRows = 0;
    state.BoundWaitStep = UINT32_MAX;
    return true;
}

bool BotQuestMgr::GatherOwnedSummonsWithItem(Player* bot, State& state, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    // The open MONSTER objective whose creature the world never places, that a kill-credit spell credits and that a
    // spell summons as its caster's own (follows it): the credit comes from bringing those summons to the giver's
    // script (npc_dkc1_gothik casts 52517 for each Scarlet Ghoul 28845 within 10 yd whose owner is on 12698).
    QuestObjective const* objective = FindOpenOwnedSummonObjective(bot, quest);
    if (!objective)
        return false;

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;
    // Where the item works: its trap's spell conditions, else its own.
    std::vector<uint32> entries = TrapSpellCreatureEntries(spellInfo);
    if (entries.empty())
        entries = SpellConditionCreatureEntries(spellInfo);
    if (entries.empty())
        return false;

    uint32 const summonEntry = uint32(objective->ObjectID);
    uint32 const have = CountLivingOwnedSummons(bot, summonEntry);
    int32 const need = objective->Amount - bot->GetQuestObjectiveData(*objective);

    SyncItemUseStreak(state);
    if (int32(have) >= need)
    {
        // Enough of them follow the bot: the guide's next rows walk them to the giver.
        InteractEv("use", bot, state, summonEntry, ObjectGuid::Empty, questId, "summons_ready").Str("kind", "owned_summon_item")
            .UInt("item", guideItemId).UInt("spell", spellId).UInt("summon", summonEntry).UInt("have", have).Int("need", need)
            .UInt("objective", objective->ID).UInt("casts", state.ItemUseLanded).Emit();
        Advance(bot, state);
        return true;
    }

    // A new summon resets the streak of uses that made none.
    if (int32(have) > state.ItemUseTotal)
    {
        state.ItemUseTotal = int32(have);
        state.ItemUseLanded = 0;
    }
    else if (int32(have) < state.ItemUseTotal)
        state.ItemUseTotal = int32(have);       // one died or despawned: the count to beat is the one left

    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInCombat())
        return true;                            // the rotation answers what attacks (a Scarlet Ghost), then the next use

    Creature* target = FindNearestOfEntriesExcept(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded,
        &state.ItemUseUnreachable);
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "no creature the item works on in reach",
            "item " + std::to_string(guideItemId) + ", " + std::to_string(have) + " of " + std::to_string(need) + " summons");
        return false;                           // the step's other paths (its point) take the tick
    }

    float const reachYd = std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    if (bot->GetDistance(target) > reachYd || !bot->IsWithinLOSInMap(target))
    {
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        GoToUseTarget(bot, state, target);
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()))
    {
        RefreshStepBudget(state, now);          // the item's own cooldown between two uses
        return true;
    }

    if (state.ItemUseLanded >= ITEM_USE_MAX_LANDED_NO_CREDIT * 2)
    {
        std::string const detail = "item " + std::to_string(guideItemId) + " (spell " + std::to_string(spellId) + ") used "
            + std::to_string(state.ItemUseLanded) + " time(s) at creatures " + BotQuestDetail::JoinCapped(entries, [](uint32 e) { return std::to_string(e); })
            + " with no new summon " + std::to_string(summonEntry) + ": " + std::to_string(have) + " of " + std::to_string(need);
        if (RewindUncreditedStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT))
            return true;
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        return true;
    }

    state.LastItemUseMs = now;
    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "owned_summon_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target)).UInt("summon", summonEntry).UInt("have", have).Int("need", need)
            .UInt("casts", state.ItemUseLanded);
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
    {
        ++state.ItemUseLanded;
        state.ItemUseSeeded.insert(target->GetGUID());
        RefreshStepBudget(state, now);
    }
    else if (!IsTransientItemUseResult(result) && ++state.ItemUseFails >= SELF_BUFF_MAX_FAILS)
    {
        std::string const detail = "item " + std::to_string(guideItemId) + " (spell " + std::to_string(spellId) + ") at "
            + std::to_string(target->GetEntry()) + " refused by the core " + std::to_string(state.ItemUseFails)
            + " time(s) in a row: SpellCastResult " + std::to_string(uint32(result));
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    }
    return true;
}

bool BotQuestMgr::UseItemAtSpellTargetCreature(Player* bot, State& state, uint32 questId, uint32 guideItemId,
    bool interactionObjective)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // Item mode: only while an ITEM objective is open (the item is used to make that item).
    // Interaction mode: only while a MONSTER/TALKTO objective is open - the spell's
    // conditions then name the creature whose hit credits it.
    uint32 objectiveItemId = 0;
    if (!interactionObjective && !FindIncompleteItemObjective(bot, questId, objectiveItemId))
        return false;
    if (interactionObjective)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        bool open = false;
        if (quest)
            for (QuestObjective const& objective : quest->GetObjectives())
                if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                    && (!IsGuideQuestObjectiveDone(bot, questId, objective)))
                    open = true;
        if (!open)
            return false;
    }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;
    if (SpellReagentsMissing(bot, item, spellInfo))
        return false;           // the spell's reagents are still being collected

    // The creature entries the spell's own target selection accepts (its conditions), less those whose every
    // MONSTER objective of the quest is already full: the use credits the creature it lands on.
    std::vector<uint32> entries = SpellConditionCreatureEntries(spellInfo);
    if (Quest const* quest = interactionObjective ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
        std::erase_if(entries, [&](uint32 entry)
        {
            bool named = false;
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == entry)
                {
                    if (!IsGuideQuestObjectiveDone(bot, questId, objective))
                        return false;
                    named = true;
                }
            return named;
        });
    // The item puts an aura on its user whose pulses reach the creatures (a sprayer's cone): the pulse's conditions
    // name them, and its radius is the reach of a use.
    SpellInfo const* pulse = nullptr;
    float pulseYd = 0.0f;
    if (entries.empty() && interactionObjective)
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (SpellInfo const* const triggered = effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && effect.TriggerSpell
                    ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                if (entries = SpellConditionCreatureEntries(triggered); !entries.empty())
                {
                    pulse = triggered;
                    for (SpellEffectInfo const& hit : triggered->GetEffects())
                        pulseYd = std::max(pulseYd, hit.CalcRadius(bot, SpellTargetIndex::TargetA).Max);
                    break;
                }
    // No condition names a creature, but the spell summons the open objective's own creature
    // and that summon's SmartAI acts on creatures in range (57991 Westfall Stew -> 79450 summons 42617,
    // whose "just summoned" rows set data on the homeless within 8 yd; each one that eats credits 42617).
    // Those entries are where the item is used, inside that range, skipping one already wearing the
    // aura its own script puts on itself when it answers (79451 Full Belly).
    SummonReach reach;
    if (entries.empty() && interactionObjective)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            reach = GetSummonReach(bot, quest, spellInfo);
    // No condition and no summon names a creature, but the spell's own effect credits an open MONSTER objective and
    // the spell only takes a target wearing an aura (SpellInfo::TargetAuraSpell): its targets are the creatures that
    // wear that aura, whatever their entry, and the use takes the aura off (each one serves once).
    bool auraTargets = false;
    if (entries.empty() && reach.Entries.empty() && interactionObjective && spellInfo->TargetAuraSpell)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            std::vector<uint32> credited;
            bool selfCast = false;
            GetItemCreditedObjectives(spellId, 0, quest, credited, selfCast);
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && !IsGuideQuestObjectiveDone(bot, questId, objective)
                    && std::ranges::find(credited, objective.ID) != credited.end())
                    auraTargets = true;
        }
    if (entries.empty() && reach.Entries.empty() && !auraTargets)
        return false;

    SyncItemUseStreak(state);
    Creature* target = nullptr;
    if (auraTargets)
        target = FindNearestWearingAura(bot, spellInfo->TargetAuraSpell, spellInfo->ExcludeTargetAuraSpell,
            BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseUnreachable);
    else
        target = reach.Entries.empty()
            ? FindNearestOfEntriesExcept(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded, &state.ItemUseUnreachable)
            : FindNearestUnmarkedOfEntries(bot, reach.Entries, reach.Markers, BOT_QUEST_ITEM_SEARCH_RANGE);
    if (!target)
        return false;

    if (!reach.Entries.empty())
        return UseSummonItemNear(bot, state, questId, guideItemId, item, spellId, reach, target);

    // The spell is in flight: its cast, or the aura it put on the creature (the item is made when
    // the aura's periodic trigger fires).
    if (bot->HasUnitState(UNIT_STATE_CASTING) || target->HasAura(spellId, bot->GetGUID()) || (pulse && bot->HasAura(spellId)))
    {
        if (pulse)
            BotAI::FaceForAction(bot, target);
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    bool const explicitUnit = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
    bool const inReach = explicitUnit ? IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE)
        : bot->GetDistance(target) <= std::max(2.0f, (pulse ? pulseYd : spellInfo->GetMaxRange(false, bot)) - 3.0f);
    // Line of sight as the spell's own target check measures it: from the creature to the caster, M2 doodads ignored.
    bool const inSight = spellInfo->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT)
        || target->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
    if (!inReach || !inSight)
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " in its spell's range",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        GoToUseTarget(bot, state, target);
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    // The item's spell is on its recovery: hold beside the target until it is ready.
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()))
    {
        RefreshStepBudget(state, now);
        return true;
    }
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (explicitUnit || pulse)
        BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target));
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        if (auraTargets)
            ev.Str("why", "spell_target_aura").UInt("target_aura", spellInfo->TargetAuraSpell);
        else if (interactionObjective)
            ev.Str("why", "spell_conditions_name_creature");
        else
            ev.Str("why", "spell_makes_objective_item").UInt("objective_item", objectiveItemId);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    uint32 const stepBefore = state.Step;
    bool const stepFailed = NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target, result);
    if (!stepFailed && state.Step == stepBefore)
        RefreshStepBudget(state, now);
    return true;
}

BotQuestMgr::SummonReach BotQuestMgr::GetSummonReach(Player* bot, Quest const* quest, SpellInfo const* spellInfo)
{
    SummonReach reach;
    if (!bot || !quest || !spellInfo)
        return reach;

    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.Effect != SPELL_EFFECT_SUMMON || effect.MiscValue <= 0)
            continue;
        uint32 const summoned = uint32(effect.MiscValue);
        // Only the open objective's own creature: the summon is the credit (one per creature it serves).
        bool objective = false;
        for (QuestObjective const& o : quest->GetObjectives())
            if (o.Type == QUEST_OBJECTIVE_MONSTER && uint32(o.ObjectID) == summoned
                && bot->GetQuestObjectiveData(o) < o.Amount)
                objective = true;
        if (!objective)
            continue;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(summoned), SMART_SCRIPT_TYPE_CREATURE))
        {
            uint32 entry = 0;
            uint32 range = 0;
            if (holder.GetTargetType() == SMART_TARGET_CREATURE_DISTANCE)
            {
                entry = holder.target.unitDistance.creature;
                range = holder.target.unitDistance.dist;
            }
            else if (holder.GetTargetType() == SMART_TARGET_CREATURE_RANGE)
            {
                entry = holder.target.unitRange.creature;
                range = holder.target.unitRange.maxDist;
            }
            if (!entry || entry == summoned || !range)
                continue;
            if (std::find(reach.Entries.begin(), reach.Entries.end(), entry) == reach.Entries.end())
                reach.Entries.push_back(entry);
            if (!reach.Range || float(range) < reach.Range)
                reach.Range = float(range);
        }
        if (reach.Entries.empty())
            continue;
        reach.Summoned = summoned;

        // What a served one wears: the spell its own data-set (or the row linked from it) casts on itself.
        for (uint32 entry : reach.Entries)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.GetActionType() == SMART_ACTION_CAST && holder.GetTargetType() == SMART_TARGET_SELF
                    && (holder.GetEventType() == SMART_EVENT_DATA_SET || holder.GetEventType() == SMART_EVENT_LINK)
                    && holder.action.cast.spell
                    && std::find(reach.Markers.begin(), reach.Markers.end(), holder.action.cast.spell) == reach.Markers.end())
                    reach.Markers.push_back(holder.action.cast.spell);
        break;
    }
    return reach;
}

Creature* BotQuestMgr::FindNearestUnmarkedOfEntries(Player* bot, std::vector<uint32> const& entries,
    std::vector<uint32> const& markers, float range)
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;
    for (Creature* creature : CreaturesOfEntries(bot, entries, range))
    {
        if (!creature->IsAlive() || !creature->IsInWorld())
            continue;
        if (std::any_of(markers.begin(), markers.end(), [creature](uint32 spell) { return creature->HasAura(spell); }))
            continue;
        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }
    return best;
}

bool BotQuestMgr::UseSummonItemNear(Player* bot, State& state, uint32 questId, uint32 guideItemId, Item* item,
    uint32 spellId, SummonReach const& reach, Creature* target)
{
    // The cast is in flight (79450 has a cast time): wait it out.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The summon lands in front of the caster, so stand well inside the script's range of the target.
    float const reachYd = std::max(2.0f, reach.Range * 0.5f);
    float const distance = bot->GetDistance(target);
    if (distance > reachYd || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + ": its summon " + std::to_string(reach.Summoned)
            + " acts on it within " + std::to_string(uint32(reach.Range)) + " yd",
            std::to_string(uint32(distance)) + " yd away");
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    // In place next to the target: the item's own cooldown (57991: 6 s category cooldown) is a wait at
    // it, not a cast refused with SPELL_FAILED_NOT_READY every throttle window.
    if (bot->GetSpellHistory()->HasCooldown(spellId, item->GetEntry()))
    {
        if (bot->isMoving())
            bot->StopMoving();
        RefreshStepBudget(state, now);
        return true;
    }
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    BotAI::FaceForAction(bot, target);
    bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "summon_near")
        .UInt("item", guideItemId).UInt("spell", spellId).UInt("summon", reach.Summoned)
        .Real("distance", distance).Real("range", reach.Range).Emit();
    RefreshStepBudget(state, now);
    return true;
}

bool BotQuestMgr::UseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    // Only a quest the item cannot be aimed at: no objective at all (Quest::GetObjectives empty), so
    // its credit is an event (QUEST_FLAGS_COMPLETION_EVENT) the item's own spell sets going.
    if (!quest || !quest->GetObjectives().empty())
        return false;

    if (state.SceneStep != state.Step)
    {
        state.SceneStep = state.Step;
        state.SceneUseMs = 0;
        state.SceneUses = 0;
        state.SceneSeated = false;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
    }

    uint32 const now = getMSTime();
    if (state.SceneUseMs)
    {
        uint32 const holdMs = uint32(std::max(0, sBotConfig->Questing.SceneHoldSeconds)) * IN_MILLISECONDS;
        uint32 const elapsed = getMSTimeDiff(state.SceneUseMs, now);
        // The scene is running while the bot rides its vehicle (42500 seats the bot; its
        // "passenger removed" event despawns the actors), else until the hold runs out. A cast still
        // in flight (the item's own cast time) is part of it.
        if (bot->GetVehicle() && !state.SceneSeated)
        {
            state.SceneSeated = true;
            InteractEv("use", bot, state, bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0, ObjectGuid::Empty, questId, "seated")
                .UInt("item", guideItemId).UInt("ms_after_use", elapsed).Emit();
        }
        if (bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING) || elapsed < holdMs)
        {
            if (bot->isMoving())
                bot->StopMoving();
            RefreshStepBudget(state, now);
            return true;
        }
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "scene_ended_no_credit")
            .UInt("item", guideItemId).UInt("seconds", elapsed / IN_MILLISECONDS).UInt("use_no", state.SceneUses).Emit();
        if (state.SceneUses >= 2)
            return false;                       // the give-up path below records it
        state.SceneUseMs = 0;                   // the scene may have been cut short: use it again
    }

    int32 const used = WalkAndUseSceneItem(bot, state, step, questId, guideItemId);
    if (used < 0)
        return false;
    if (used > 0)
    {
        state.SceneUseMs = now;
        ++state.SceneUses;
        RefreshStepBudget(state, now);
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "holding").UInt("item", guideItemId).UInt("use_no", state.SceneUses).Emit();
    }
    return true;
}

bool BotQuestMgr::DoSelfBuffUse(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo)
        return false;
    if (state.SelfBuffStep != state.Step || state.SelfBuffKey != state.EvStepOpenMs)
    {
        state.SelfBuffStep = state.Step;
        state.SelfBuffKey = state.EvStepOpenMs;
        state.SelfBuffFails = 0;
        state.SelfBuffCasts = 0;
        state.SelfBuffWalkPoint = -1;
    }

    // Done on the aura (the skip pass normally sees it first, through the row's complete condition).
    if (bot->HasAura(spellId))
    {
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "done").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).UInt("casts", state.SelfBuffCasts).UInt("area", bot->GetAreaId()).Emit();
        state.EvDoneWhy = "aura_up";
        Advance(bot, state);
        return true;
    }

    // A use in flight: NoteSelfBuffAura confirms it (or counts it failed) within its window.
    if (state.SelfBuffPendingKind || bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    if (state.SelfBuffFails >= SELF_BUFF_MAX_FAILS)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId) + ") used "
            + std::to_string(state.SelfBuffCasts) + " time(s), " + std::to_string(state.SelfBuffFails) + " without the aura (area "
            + std::to_string(bot->GetAreaId()) + ")";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "casts_failed").UInt("fails", state.SelfBuffFails).Emit();
        RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        return true;
    }

    Item* item = FindSelfBuffItem(bot, step.ItemId, spellId);
    if (!item)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
            + ") is not in the bags";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "no_item").Emit();
        RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        return true;
    }

    // Where the spell may be cast is the core's own rule (SpellInfo::CheckLocation: RequiredAreasID, flying-only,
    // instance kind). Off it, the bot walks to the first point of the row's step group - its own, then each later
    // located row of the same step_order - that lies inside; with none inside, to each of them in turn.
    SpellCastResult const where = spellInfo->CheckLocation(bot->GetMapId(), bot->GetMap()->GetDifficultyID(), bot->GetZoneId(), bot->GetAreaId(), bot);
    if (where != SPELL_CAST_OK)
    {
        struct Candidate { uint32 Index; float X, Y, Z; uint32 Area; bool Inside; };
        std::vector<Candidate> points;
        for (uint32 i = state.Step; state.Route && i < state.Route->Steps.size(); ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (i != state.Step && row.Order != step.Order)
                break;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
                continue;
            uint32 const area = bot->GetMap()->GetAreaId(bot->GetPhaseShift(), x, y, z);
            uint32 const zone = bot->GetMap()->GetZoneId(bot->GetPhaseShift(), x, y, z);
            points.push_back({ i, x, y, z, area, spellInfo->CheckLocation(bot->GetMapId(), bot->GetMap()->GetDifficultyID(), zone, area, bot) == SPELL_CAST_OK });
        }
        Candidate const* target = nullptr;
        // A point already reached that still fails the check (its probed height read another floor's area) is passed.
        for (Candidate const& c : points)
            if (c.Inside && bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f)
            {
                target = &c;
                break;
            }
        if (!target)
            for (Candidate const& c : points)
                if (bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f && int32(c.Index) >= state.SelfBuffWalkPoint)
                {
                    target = &c;
                    break;
                }
        if (!target)
        {
            std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
                + ") cannot be used here (cast result " + std::to_string(uint32(where)) + ", area " + std::to_string(bot->GetAreaId())
                + ") and no point of step group " + std::to_string(step.Order) + " lies where it can";
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).Str("reason", "no_point_in_area").UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId())
                .UInt("points", points.size()).Emit();
            RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            return true;
        }
        if (state.SelfBuffWalkPoint != int32(target->Index))
        {
            state.SelfBuffWalkPoint = int32(target->Index);
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "walking").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId()).UInt("point_step", target->Index)
                .UInt("point_area", target->Area).Bool("point_inside", target->Inside).Real("x", target->X).Real("y", target->Y)
                .Real("z", target->Z).Real("yards", bot->GetDistance(target->X, target->Y, target->Z)).Emit();
            BOT_QUEST_DIAG(bot, state, "self-buff item " + std::to_string(step.ItemId) + " cannot be used in area " + std::to_string(bot->GetAreaId())
                + " (cast result " + std::to_string(uint32(where)) + "): walking to step " + std::to_string(target->Index) + "'s point (area "
                + std::to_string(target->Area) + (target->Inside ? ", inside" : ", outside") + ")");
        }
        WalkToTarget(bot, state, target->X, target->Y, target->Z);
        return true;
    }

    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // The item's cooldown or the global cooldown is a wait, not a failed use.
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return true;

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    ++state.SelfBuffCasts;
    InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff").UInt("item", step.ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
        .UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
        .Real("z", bot->GetPositionZ()).UInt("use_no", state.SelfBuffCasts).Emit();
    if (result == SPELL_CAST_OK)
    {
        state.SelfBuffPendingKind = 1;
        state.SelfBuffPendingSpell = spellId;
        state.SelfBuffPendingItem = step.ItemId;
        state.SelfBuffPendingQuest = questId;
        state.SelfBuffPendingMs = getMSTime();
    }
    else
    {
        ++state.SelfBuffFails;
        BOT_QUEST_DIAG(bot, state, "self-buff item " + std::to_string(step.ItemId) + " use failed: cast result " + std::to_string(uint32(result)));
    }
    return true;
}

bool BotQuestMgr::KeepSelfBuffUp(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route)
        return false;
    if (state.KeepUpRoute != state.Route || state.KeepUpStep != state.Step || state.KeepUpOpenMs != state.EvStepOpenMs)
    {
        state.KeepUpRoute = state.Route;
        state.KeepUpStep = state.Step;
        state.KeepUpOpenMs = state.EvStepOpenMs;
        state.KeepUpQuest = 0;
        state.KeepUpItem = 0;
        state.KeepUpSpell = 0;
        state.KeepUpUseStep = 0;
        state.KeepUpFails = 0;
        state.KeepUpStopLogged = false;
        // The row's quest, and the nearest earlier self-buff use row of that quest (a self-buff row is its own
        // action's: DoSelfBuffUse).
        uint32 const quest = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
        if (quest && !SelfBuffUseSpell(step))
            for (uint32 i = std::min<uint32>(state.Step, uint32(state.Route->Steps.size())); i-- > 0;)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                if (row.QuestId != quest)
                    continue;
                if (uint32 const spell = SelfBuffUseSpell(row))
                {
                    state.KeepUpQuest = quest;
                    state.KeepUpItem = row.ItemId;
                    state.KeepUpSpell = spell;
                    state.KeepUpUseStep = i;
                    break;
                }
            }
    }
    if (!state.KeepUpSpell)
        return false;
    if (bot->GetQuestStatus(state.KeepUpQuest) != QUEST_STATUS_INCOMPLETE)
    {
        if (!state.KeepUpStopLogged)
        {
            state.KeepUpStopLogged = true;
            InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, "stopped").Str("kind", "self_buff_keepup")
                .UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("quest_status", uint32(bot->GetQuestStatus(state.KeepUpQuest)))
                .Emit();
        }
        return false;
    }
    if (bot->HasAura(state.KeepUpSpell) || state.SelfBuffPendingKind || state.KeepUpFails >= SELF_BUFF_MAX_FAILS
        || bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(state.KeepUpSpell, DIFFICULTY_NONE);
    Item* item = FindSelfBuffItem(bot, state.KeepUpItem, state.KeepUpSpell);
    if (!spellInfo || !item)
        return false;
    // Outside the spell's area (the walk back from the graveyard) the bot carries on; it is checked again each tick.
    if (spellInfo->CheckLocation(bot->GetMapId(), bot->GetMap()->GetDifficultyID(), bot->GetZoneId(), bot->GetAreaId(), bot) != SPELL_CAST_OK)
        return false;
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return false;
    if (BotTravelMgr::InAir(bot))
        return false;   // no dismount in the air; the travel lands it first
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff_keepup").UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("cast_result", uint32(result))
        .UInt("use_step", state.KeepUpUseStep).Str("action", ActionName(step.Action)).UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId())
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Bool("moving", bot->isMoving()).Emit();
    if (result != SPELL_CAST_OK)
    {
        ++state.KeepUpFails;
        return false;
    }
    state.SelfBuffPendingKind = 2;
    state.SelfBuffPendingSpell = state.KeepUpSpell;
    state.SelfBuffPendingItem = state.KeepUpItem;
    state.SelfBuffPendingQuest = state.KeepUpQuest;
    state.SelfBuffPendingMs = getMSTime();
    return true;
}

void BotQuestMgr::NoteSelfBuffAura(Player* bot, State& state)
{
    if (!state.SelfBuffPendingKind)
        return;
    char const* const kind = state.SelfBuffPendingKind == 2 ? "self_buff_keepup" : "self_buff";
    uint32 const waited = getMSTimeDiff(state.SelfBuffPendingMs, getMSTime());
    if (Aura const* aura = bot->GetAura(state.SelfBuffPendingSpell))
    {
        InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "aura_up").Str("kind", kind)
            .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
            .Int("aura_ms", aura->GetDuration()).UInt("area", bot->GetAreaId()).Emit();
        state.SelfBuffPendingKind = 0;
        return;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || waited < SELF_BUFF_CONFIRM_MS)
        return;
    InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "no_aura").Str("kind", kind)
        .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
        .UInt("area", bot->GetAreaId()).Emit();
    if (state.SelfBuffPendingKind == 2)
        ++state.KeepUpFails;
    else
        ++state.SelfBuffFails;
    state.SelfBuffPendingKind = 0;
}

namespace
{
    /// How far around a scene step's point its item spell's spell-focus object is looked for.
    constexpr float SCENE_FOCUS_SEARCH_RANGE = 60.0f;

    /// The nearest spawned spell-focus gameobject of one focus type (GameObjectFocusCheck without its
    /// in-radius test: the bot is walking to it, not yet casting).
    class NearestSpellFocus
    {
    public:
        NearestSpellFocus(WorldObject const* bot, uint32 focusId, float range) : _bot(bot), _focusId(focusId), _range(range) { }

        bool operator()(GameObject* go)
        {
            if (go->GetGOInfo()->GetSpellFocusType() != _focusId || !go->isSpawned() || !_bot->IsWithinDist(go, _range))
                return false;
            _range = _bot->GetDistance(go);
            return true;
        }

    private:
        WorldObject const* _bot;
        uint32 _focusId;
        float _range;
    };
}

int32 BotQuestMgr::WalkAndUseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId)
        return -1;

    // The scene plays where the guide's point is (the back of Jangolode Mine): walk there first. The
    // point is resolved once, from where the walk starts: re-resolved from a bot already on the hill
    // above the cave it would be the hilltop (ResolveCoordinate probes from the bot's own height).
    if (state.SceneWalkStep != state.Step)
    {
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.SceneX, state.SceneY, state.SceneZ))
            return -1;
    }
    float x = state.SceneX, y = state.SceneY, z = state.SceneZ;

    // A scene spell that needs a spell focus (79262 Summon Lou's House: focus 1672, the Jangolode Mine
    // Spell Focus at the back of the cave) is cast at that object. The guide point's height is a probe
    // from wherever the walk started: from the hill above the cave it is the hillside (z 45.5 against the
    // focus' 38.1 and the bot's 51.5), which the bot never comes within BOT_ARRIVE_RANGE of. Near the
    // point, the focus object itself is the target, and the use is due once the core's own focus check
    // (radius and line of sight) would pass.
    GameObject* focus = nullptr;
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE); spellInfo && spellInfo->RequiresSpellFocus
        && bot->GetExactDist2d(x, y) <= SCENE_FOCUS_SEARCH_RANGE)
    {
        NearestSpellFocus check(bot, spellInfo->RequiresSpellFocus, SCENE_FOCUS_SEARCH_RANGE);
        Trinity::GameObjectLastSearcher<NearestSpellFocus> searcher(bot, focus, check);
        Cell::VisitGridObjects(bot, searcher, SCENE_FOCUS_SEARCH_RANGE);
    }
    if (focus)
    {
        x = focus->GetPositionX();
        y = focus->GetPositionY();
        z = focus->GetPositionZ();
        if (state.SceneFocusStep != state.Step)
        {
            state.SceneFocusStep = state.Step;
            InteractEv("use", bot, state, focus->GetEntry(), focus->GetGUID(), questId, "needs_focus").UInt("item", guideItemId)
                .UInt("gameobject", focus->GetEntry()).UInt("focus_type", focus->GetGOInfo()->GetSpellFocusType())
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(focus)).Emit();
        }
    }
    bool const arrived = focus
        ? (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE
            || (focus->IsWithinDist(bot, focus->GetGOInfo()->GetSpellFocusRadius() - BOT_ARRIVE_RANGE) && bot->IsWithinLOSInMap(focus)))
        : bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE;
    if (!arrived)
    {
        if (state.SceneWalkStep != state.Step)
        {
            state.SceneWalkStep = state.Step;
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "walking_to_scene").UInt("item", guideItemId)
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(x, y, z)).Emit();
        }
        WalkToTarget(bot, state, x, y, z);
        return 0;
    }

    if (HoldForLanding(bot, state))
        return 0;       // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (bot->isMoving())
        bot->StopMoving();
    SpellCastTargets targets;
    targets.SetUnitTarget(bot);
    bot->CastItemUseSpell(item, spellId, targets, ObjectGuid::Empty, {});
    InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").UInt("item", guideItemId).UInt("spell", spellId)
        .Real("yards", bot->GetDistance(x, y, z)).Emit();
    return 1;
}

bool BotQuestMgr::UseStepPointGameObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    // A use already made: wait for the cast (and the teleport it may start) to
    // land the credit, then move on.
    if (state.GoUseBefore >= 0)
    {
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, questId) > state.GoUseBefore)
        {
            InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, questId, "credited").UInt("gameobject", state.GoUseEntry).Emit();
            Advance(bot, state);
            return true;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.GoUseMs, getMSTime()) < 10 * IN_MILLISECONDS)
            return true;
        BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(state.GoUseEntry) + " credited nothing for quest "
            + std::to_string(questId));
        return false;
    }

    if (step.GameObjectId || !step.HasCoordinate() || state.ObjectiveCreditStalled || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    if (GetSpawnlessMonsterObjectives(bot, questId).empty())
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;

    constexpr float USE_OBJECT_RANGE = 15.0f;
    // Walk to the height of the object standing at the point, not to whatever floor the
    // top-down probe found there.
    if (GameObject* pointObject = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE))
        if (std::fabs(pointObject->GetPositionZ() - z) > 10.0f)
            z = pointObject->GetPositionZ();

    if (bot->GetExactDist2d(x, y) > USE_OBJECT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    GameObject* go = FindObjectiveGameObject(bot, x, y, bot->GetPositionZ(), USE_OBJECT_RANGE);
    if (!go)
        go = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE);
    if (!go)
    {
        BOT_QUEST_DIAG(bot, state, "no scripted gameobject within " + std::to_string(uint32(USE_OBJECT_RANGE))
            + " yd of the use point for quest " + std::to_string(questId));
        return false;
    }

    // A client's click on an object behind a key spell casts that spell, which opens the object and gives its credit;
    // its reach is that spell's range.
    SpellInfo const* const keySpell = GetLockKeySpell(go);
    if (keySpell ? !go->IsWithinDistInMap(bot) : !go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry())
            + ") to use it for quest " + std::to_string(questId));
        // Beside the object the arrival is exact: a lock's key spell can reach less far than a walk's arrival radius.
        if (bot->GetExactDist(go) <= BOT_APPROACH_RANGE)
            MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), 0.5f, /*allowFly*/ false);
        else
            WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    if (keySpell && bot->IsMounted())
    {
        sBotTravelMgr->Dismount(bot);
        return true;
    }
    // Only a cast time needs a standstill; an instant key spell goes out on the way to the step's point.
    if (keySpell && bot->isMoving() && keySpell->CalcCastTime() > 0)
    {
        bot->StopMoving();
        return true;
    }

    state.GoUseBefore = GetQuestObjectiveTotal(bot, questId);
    state.GoUseEntry = go->GetEntry();
    state.GoUseMs = getMSTime();
    if (keySpell && bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs()) == SPELL_CAST_OK)
    {
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), questId, "cast_started").Str("kind", "lock_key")
            .UInt("spell", keySpell->Id).Int("total_from", state.GoUseBefore).Emit();
        BotReportGameObjectUse(bot, go);
        return true;
    }
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), questId, "used").UInt("gameobject", go->GetEntry()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, questId, step.GossipOptionText);
    return true;
}

/// Count the core's refusals of a quest item used on its target; the step fails with
/// PROBLEM_ITEM_USE_REFUSED after SELF_BUFF_MAX_FAILS consecutive non-transient ones. Also count the landed
/// uses with no rise of the quest's objective total; the step fails with PROBLEM_ITEM_USE_NO_CREDIT after
/// ITEM_USE_MAX_LANDED_NO_CREDIT of them. Returns true when this call failed the step.
void BotQuestMgr::SyncItemUseStreak(State& state)
{
    if (state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs)
        return;
    state.ItemUseStep = state.Step;
    state.ItemUseKey = state.EvStepOpenMs;
    state.ItemUseFails = 0;
    state.ItemUseLanded = 0;
    state.ItemUseTotal = 0;
    state.ItemUseSeeded.clear();
    state.ItemUseUnreachable.clear();
    ResetItemUseApproach(state);
}

std::set<ObjectGuid> const* BotQuestMgr::ItemUseSeededThisStep(State const& state)
{
    return state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs ? &state.ItemUseSeeded : nullptr;
}

std::set<ObjectGuid> const* BotQuestMgr::ItemUseUnreachableThisStep(State const& state)
{
    return state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs ? &state.ItemUseUnreachable : nullptr;
}

bool BotQuestMgr::FightHolds(Player const* bot)
{
    return bot->IsInCombat() && (bot->GetVictim() || !bot->getAttackers().empty());
}

void BotQuestMgr::WalkIntoAim(Player* bot, State& state, Creature* target, float reach)
{
    if (state.AimTarget != target->GetGUID())
    {
        if (bot->GetDistance(target) > reach || bot->IsWithinLOSInMap(target))
        {
            GoToUseTarget(bot, state, target);
            return;
        }

        // The creature is in reach and hidden: the places around it that see it, the nearest first.
        constexpr uint32 BEARINGS = 16;
        constexpr std::size_t MAX_PLACES = 8;
        constexpr float MAX_FLOOR_GAP_YD = 15.0f;
        state.AimTarget = target->GetGUID();
        state.AimPlaces.clear();
        state.AimWalking = false;
        for (float const share : { 0.4f, 0.6f, 0.8f })
            for (uint32 i = 0; i < BEARINGS; ++i)
            {
                float const angle = 2.0f * float(M_PI) * float(i) / float(BEARINGS);
                float const px = target->GetPositionX() + std::cos(angle) * reach * share;
                float const py = target->GetPositionY() + std::sin(angle) * reach * share;
                float const pz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), px, py, bot->GetPositionZ() + MAX_FLOOR_GAP_YD, true,
                    2.0f * MAX_FLOOR_GAP_YD);
                if (pz > INVALID_HEIGHT && target->GetDistance(px, py, pz) <= reach
                    && target->IsWithinLOS(px, py, pz + bot->GetCollisionHeight()))
                    state.AimPlaces.emplace_back(px, py, pz);
            }
        std::ranges::sort(state.AimPlaces, {}, [bot](Position const& place) { return bot->GetExactDist(place); });
        if (state.AimPlaces.size() > MAX_PLACES)
            state.AimPlaces.resize(MAX_PLACES);
        state.AimNone = state.AimPlaces.empty();
        if (state.AimNone)
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), 0, "no_aim_place").Real("reach", reach).Emit();
    }

    if (state.AimNone)
    {
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    // Standing at a place without seeing the creature gives it up for the next one. With none left the bot stays where it is,
    // and the approach watch excludes the creature.
    if (state.AimWalking && !state.AimPlaces.empty() && bot->GetExactDist2d(state.AimPlaces.front()) <= 1.0f)
    {
        state.AimPlaces.erase(state.AimPlaces.begin());
        state.AimWalking = false;
    }
    while (!state.AimWalking && !state.AimPlaces.empty())
    {
        constexpr float MAX_WALK_YD = 80.0f;
        Position const& place = state.AimPlaces.front();
        PathGenerator path(bot);
        if (path.CalculatePath(place.GetPositionX(), place.GetPositionY(), place.GetPositionZ())
            && path.GetPathType() == PATHFIND_NORMAL && path.GetPathLength() <= MAX_WALK_YD)
        {
            state.AimWalking = true;
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), 0, "aim_place")
                .UInt("left", state.AimPlaces.size()).Real("reach", reach).Real("x", place.GetPositionX())
                .Real("y", place.GetPositionY()).Real("z", place.GetPositionZ()).Emit();
        }
        else
            state.AimPlaces.erase(state.AimPlaces.begin());
    }
    if (state.AimWalking)
        WalkToTarget(bot, state, state.AimPlaces.front().GetPositionX(), state.AimPlaces.front().GetPositionY(),
            state.AimPlaces.front().GetPositionZ());
}

void BotQuestMgr::ResetItemUseApproach(State& state)
{
    state.ItemUseApproachTarget.Clear();
    state.ItemUseApproachSinceMs = 0;
    state.ItemUseApproachTickMs = 0;
    state.ItemUseApproachBest = 0.0f;
    state.AimTarget.Clear();
}

bool BotQuestMgr::ItemUseApproachStalled(Player* bot, State& state, Creature* target, uint32 questId)
{
    uint32 const now = getMSTime();
    float const distance = bot->GetExactDist(target);
    // Combat, a cast, or a gap where another action had the bot: the walk was not the bot's to make, so the watch
    // starts over from where it stands.
    bool const held = FightHolds(bot) || bot->HasUnitState(UNIT_STATE_CASTING)
        || (state.ItemUseApproachTickMs && getMSTimeDiff(state.ItemUseApproachTickMs, now) > ITEM_USE_APPROACH_GAP_MS);
    state.ItemUseApproachTickMs = now;
    if (state.ItemUseApproachTarget != target->GetGUID() || held || distance < state.ItemUseApproachBest - 1.0f)
    {
        state.ItemUseApproachTarget = target->GetGUID();
        state.ItemUseApproachSinceMs = now;
        state.ItemUseApproachBest = distance;
        return false;
    }
    uint32 const stalledMs = getMSTimeDiff(state.ItemUseApproachSinceMs, now);
    if (stalledMs < ITEM_USE_APPROACH_STALL_MS)
        return false;

    state.ItemUseUnreachable.insert(target->GetGUID());
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "target_unreachable")
        .UInt("spawn", uint32(target->GetSpawnId())).Real("closest_yd", state.ItemUseApproachBest).Real("yd", distance)
        .UInt("ms", stalledMs).UInt("excluded", uint32(state.ItemUseUnreachable.size()))
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY()).Real("target_z", target->GetPositionZ())
        .Emit();
    ResetItemUseApproach(state);

    // The walk to it ends here. The step's own walk has no trip (a trip owns the bot and the step action does not run
    // under one); one still open is closed so its watchdog does not keep timing a walk nobody makes.
    if (state.Trip.Mode && !state.Trip.ForRoute)
    {
        CloseTripEvent(bot, state, "abandoned", "item-use target " + std::to_string(target->GetEntry()) + " gave up: no closer in "
            + std::to_string(stalledMs) + " ms");
        ClearTravelPlan(state);
    }
    // The quest walk's watchdog (WatchQuestWalk) starts over with the next target instead of carrying this walk's clock.
    state.HasMoveTarget = false;
    state.QuestWalkBest = 0.0f;
    state.QuestWalkGauge = BotWalkGauge();
    state.QuestWalkAwayLeg = false;
    state.QuestWalkAwaySinceMs = 0;
    state.QuestWalkEvWatch = 0;
    state.QuestWalkFlips = 0;
    state.QuestWalkFlipSinceMs = 0;
    state.QuestWalkHasPrev = false;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    return true;
}

bool BotQuestMgr::NoteItemUseResult(Player* bot, State& state, uint32 questId, uint32 itemId, uint32 spellId, WorldObject const* target, SpellCastResult result)
{
    SyncItemUseStreak(state);
    uint32 const targetEntry = target->GetEntry();
    if (result == SPELL_CAST_OK)
    {
        // A fight outlasts the item's cooldown: its creature gives the credit when it dies.
        Creature const* const fought = target->ToCreature();
        bool const sameFight = target->GetGUID() == state.ItemUseLandedGuid && fought && fought->IsAlive() && bot->IsInCombatWith(fought);
        ++state.ItemUseLandedCount;
        state.ItemUseLandedEntry = targetEntry;
        state.ItemUseLandedGuid = target->GetGUID();
        state.ItemUseFails = 0;
        int32 const total = GetQuestObjectiveTotal(bot, questId);
        if (state.ItemUseLanded == 0 || total > state.ItemUseTotal)
        {
            state.ItemUseTotal = total;     // a new streak starts at the total it saw
            state.ItemUseLanded = 1;
            return false;
        }
        if (sameFight || ++state.ItemUseLanded < ITEM_USE_MAX_LANDED_NO_CREDIT)
            return false;
        // The creature the item lands on credits the row's objective through its gossip hello: the row opens that
        // gossip from here on instead of giving up.
        if (state.Route && state.Step < state.Route->Steps.size()
            && GossipHelloCreditsStepObjective(targetEntry, state.Route->Steps[state.Step]))
        {
            state.ItemUseHelloStep = state.Step;
            state.ItemUseHelloKey = state.EvStepOpenMs;
            state.ItemUseLanded = 0;
            return false;
        }
        std::string const detail = "item " + std::to_string(itemId) + " (spell " + std::to_string(spellId) + ") on " + std::to_string(targetEntry)
            + " landed " + std::to_string(state.ItemUseLanded) + " time(s) in a row with no quest objective progress: objective total "
            + std::to_string(total);
        if (RewindUncreditedStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT))
            return true;
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        return true;
    }
    // A transient result (the item's cooldown, SPELL_FAILED_NOT_READY, between two landed uses) leaves the landed
    // streak alone; only a refusal the core holds to ends it.
    if (IsTransientItemUseResult(result))
        return false;
    state.ItemUseLanded = 0;
    if (++state.ItemUseFails < SELF_BUFF_MAX_FAILS)
        return false;
    std::string const detail = "item " + std::to_string(itemId) + " (spell " + std::to_string(spellId) + ") on " + std::to_string(targetEntry)
        + " refused by the core " + std::to_string(state.ItemUseFails) + " time(s) in a row: SpellCastResult " + std::to_string(uint32(result));
    RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    FailStep(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    return true;
}
