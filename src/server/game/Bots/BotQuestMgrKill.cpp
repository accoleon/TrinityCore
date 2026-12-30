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
// BotQuestMgr: DoKill, the creatures an objective counts, those too strong for the bot and the loot of a kill.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotGuideCondition.h"
#include "BotLootMgr.h"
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
    /// Whether using the objects of the quest's open GAMEOBJECT objectives is what brings \a own, a MONSTER objective of
    /// the same quest: a use casts its credit, or it is sequenced behind one of them.
    bool QuestObjectsBringObjective(Player* bot, Quest const* quest, QuestObjective const& own)
    {
        bool const completable = bot->IsQuestObjectiveCompletable(quest->GetQuestId(), own.ID);
        bool before = true;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            before = before && objective.ID != own.ID;
            if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT || objective.ObjectID <= 0
                || bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (!completable && before && !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
                return true;
            if (GameObjectTemplate const* const info = sObjectMgr->GetGameObjectTemplate(uint32(objective.ObjectID)))
                if (std::ranges::any_of(GameObjectUseSpells(*info), [&](uint32 spellId) { return SpellCreditsEntry(spellId, uint32(own.ObjectID)); }))
                    return true;
        }
        return false;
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
    char const* const STOP_KILL_NO_TARGET = "kill_no_target";
    char const* const STOP_INTERACTION_NO_CREDIT = "interaction_no_credit";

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
        std::vector<uint32> normals, elites;
        for (QuestObjective const& part : quest->GetObjectives())
        {
            if (!(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) || part.Type != QUEST_OBJECTIVE_MONSTER
                || part.ObjectID <= 0 || part.StorageIndex < 0 || part.ProgressBarWeight <= 0.0f)
                continue;
            if (bot->GetQuestObjectiveData(part) >= part.Amount)
                continue;
            for (uint32 entry : GetKillCreditCreatures(uint32(part.ObjectID)))
            {
                CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
                bool const elite = info && (info->Classification == CreatureClassifications::Elite
                    || info->Classification == CreatureClassifications::RareElite || info->Classification == CreatureClassifications::Obsolete);
                std::vector<uint32>& list = elite ? elites : normals;
                if (std::find(list.begin(), list.end(), entry) == list.end())
                    list.push_back(entry);
            }
        }
        // The bar takes any mix: a bot without a group leaves its elites alone while a creature that is none fills it.
        if (bot->GetGroup() || std::ranges::none_of(normals, [](uint32 entry) { return CreatureEntryIsSpawned(entry); }))
            normals.insert(normals.end(), elites.begin(), elites.end());
        for (uint32 entry : normals)
            if (std::find(targets.begin(), targets.end(), entry) == targets.end())
                targets.push_back(entry);
    }
}

namespace
{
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
            return other == entry || (sameQuest && state.OutmatchedAvoid.contains(other)) || !CreatureEntryIsSpawned(other)
                || !sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(TYPEID_UNIT, other, bot);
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

namespace BotQuestDetail
{
    bool IsBarCreaturePart(QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && objective.StorageIndex >= 0
            && (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && objective.ProgressBarWeight > 0.0f;
    }
}

namespace
{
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

bool BotQuestMgr::TakeBoonBeforeElite(Player* bot, State& state, Creature* target, uint32 questId)
{
    constexpr float BOON_RANGE_YD = 80.0f;
    constexpr float BOON_Z_YD = 20.0f;
    constexpr uint32 BOON_WALK_MS = 40 * IN_MILLISECONDS;
    constexpr uint32 BOON_RETRY_MS = 5 * MINUTE * IN_MILLISECONDS;

    if (!questId || !target->IsElite() || !target->IsAlive() || bot->IsInCombat())
    {
        state.BoonWalk.Clear();
        return false;
    }

    uint32 const now = getMSTime();
    std::erase_if(state.BoonsTried, [now](std::pair<ObjectGuid, uint32> const& tried) { return getMSTimeDiff(tried.second, now) >= BOON_RETRY_MS; });

    // The spell is cast by the user on itself, has no harmful effect and outlasts the walk back.
    auto boonSpell = [bot](GameObject const* go) -> uint32
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || info->type != GAMEOBJECT_TYPE_GOOBER || !info->goober.playerCast || !info->goober.spell || info->goober.questID > 0)
            return 0;
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(info->goober.spell, bot->GetMap()->GetDifficultyID());
        if (!spell || spell->GetMaxDuration() < int32(MINUTE * IN_MILLISECONDS) || bot->HasAura(spell->Id))
            return 0;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect() && (!effect.IsAura() || effect.TargetA.GetTarget() != TARGET_UNIT_CASTER || !spell->IsPositiveEffect(effect.EffectIndex)))
                return 0;
        return spell->Id;
    };

    std::vector<GameObject*> objects;
    target->GetGameObjectListWithEntryInGrid(objects, 0, BOON_RANGE_YD);
    GameObject* best = nullptr;
    for (GameObject* go : objects)
    {
        if (!go->isSpawned() || std::fabs(go->GetPositionZ() - target->GetPositionZ()) > BOON_Z_YD || !boonSpell(go)
            || std::ranges::any_of(state.BoonsTried, [go](std::pair<ObjectGuid, uint32> const& tried) { return tried.first == go->GetGUID(); })
            || !bot->CanSeeOrDetect(go) || !go->CanActivateForPlayer(bot)
            || !sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(go, bot))
            continue;
        if (!best || bot->GetExactDistSq(go) < bot->GetExactDistSq(best))
            best = go;
    }
    if (!best)
    {
        state.BoonWalk.Clear();
        return false;
    }

    if (state.BoonWalk != best->GetGUID())
    {
        state.BoonWalk = best->GetGUID();
        state.BoonWalkSinceMs = now;
    }

    if (best->IsWithinDistInMap(bot, best->GetInteractionDistance()))
    {
        uint32 const spellId = boonSpell(best);
        BotTravelMgr::Dismount(bot);
        bot->StopMoving();
        best->Use(bot);
        BotReportGameObjectUse(bot, best);
        state.BoonsTried.emplace_back(best->GetGUID(), now);
        state.BoonWalk.Clear();
        InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, bot->HasAura(spellId) ? "boon_taken" : "boon_no_aura")
            .Str("kind", "boon").UInt("spell", spellId).UInt("before", target->GetEntry()).Emit();
        return true;
    }

    if (getMSTimeDiff(state.BoonWalkSinceMs, now) >= BOON_WALK_MS)
    {
        state.BoonsTried.emplace_back(best->GetGUID(), now);
        state.BoonWalk.Clear();
        InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, "boon_unreached").Str("kind", "boon")
            .UInt("before", target->GetEntry()).Emit();
        return false;
    }

    state.RestExit = "approach";
    MoveTo(bot, state, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ());
    return true;
}

void BotQuestMgr::EngageObjectiveCreature(Player* bot, State& state, Creature* target, uint32 questId,
    uint32 itemId, bool isKillObjective)
{
    if (isKillObjective && TakeBoonBeforeElite(bot, state, target, questId))
        return;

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

bool BotQuestMgr::VehicleLegBefore(State const& state, uint32 questId)
{
    constexpr uint32 VEHICLE_LEG_ROWS = 6;
    if (!state.Route)
        return false;
    for (uint32 i = state.Step; i > 0 && state.Step - i < VEHICLE_LEG_ROWS; --i)
        if (BotGuideStep const& row = state.Route->Steps[i - 1]; row.InVehicle && row.QuestId == questId && row.NpcId)
            return true;
    return false;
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

        // The kills are taken on the way through the steps after this one instead of in a trip of their own.
        if (step.Sticky && state.Route && StickyKillsGoAlong(*state.Route, state.Step))
        {
            state.EvDoneWhy = "sticky_goes_along";
            ForgetObjectiveRow(state);
            AdvancePastBoundGroup(bot, state);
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

                        // The quest's own objects bring the credit: they are used one after another, as a player uses them,
                        // so each one's own objective is credited too.
                        // One that stands elsewhere on the map is walked to.
                        if (!bot->IsInCombat() && !IsGuideQuestObjectiveDone(bot, questId, *own))
                            if (GameObjectData const* const open = OpenCounterObjectSpawn(bot, quest, *own))
                            {
                                if (bot->GetExactDist2d(open->spawnPoint) > BOT_NPC_SEARCH_RANGE)
                                {
                                    WalkToTarget(bot, state, open->spawnPoint.GetPositionX(), open->spawnPoint.GetPositionY(), open->spawnPoint.GetPositionZ());
                                    return;
                                }
                                if (CreditGameObjectObjective(bot, state, questId, open->id, step.GossipOptionId, step.GossipOptionText))
                                    return;
                            }
                        if (!bot->IsInCombat() && !IsGuideQuestObjectiveDone(bot, questId, *own) && QuestObjectsBringObjective(bot, quest, *own)
                            && CreditGameObjectObjective(bot, state, questId, 0, step.GossipOptionId, step.GossipOptionText))
                            return;

                        // They are all used and the credit one of them gives is still open: that object is used again.
                        if (!bot->IsInCombat() && !IsGuideQuestObjectiveDone(bot, questId, *own) && IsFriendlyCreditStandIn(bot, entry)
                            && SpawnedGameObjectSpellCredits(entry) && CreditGameObjectDeliveredObjective(bot, state, step))
                            return;

                        // The row's creature is a friendly one that nothing else is killed for: its own quest-bound spell click
                        // credits it.
                        if (!bot->IsInCombat() && !IsGuideQuestObjectiveDone(bot, questId, *own) && IsFriendlyCreditStandIn(bot, entry)
                            && CreditSpellClickObjective(bot, state, step))
                            return;

                        if (!bot->IsInCombat() && !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty()
                            && (CreditGossipObjective(bot, state, step)
                                || (!state.ObjectiveCreditStalled
                                    && CreditGossipHelloRowObjective(bot, state, step, /*forgetRow*/ true))
                                || ((SpawnedGameObjectSpellCredits(entry) || GameObjectScriptCredits(entry)
                                        || !ScriptCountedOptionalCredits(bot, step).empty())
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
                            && GetItemSpellClickCreatures(itemId).empty() && GetItemGoldVendors(itemId).empty()
                            && !GetQuestItemMaking(quest, itemId))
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
    for (uint32 entry : RowHelloCreditorsNow(bot, step))
        if (std::ranges::find(candidates, entry) == candidates.end())
            candidates.push_back(entry);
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

    // Friendly creatures that credit whoever comes near them are visited one spawn after another.
    if (HuntApproachCredits(bot, state, step, questId, candidates))
    {
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
            Advance(bot, state);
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
        // A busy or interaction-only objective: the nearest live one the step may walk to. One summoned for another
        // player (a sparring partner) credits only that player: the row waits for the bot's own.
        auto const summonedForOther = [bot](Creature const* creature)
        {
            return creature->GetDemonCreatorGUID().IsPlayer() && creature->GetDemonCreatorGUID() != bot->GetGUID();
        };
        // The one the bot already walks to stays its target unless another is beside the bot: on a way with turns the
        // nearest in a straight line changes with every step, and the bot would walk to and fro between two.
        constexpr float BESIDE_YD = 10.0f;
        bool const walking = state.FriendlyTargetStep == state.Step;
        Creature* kept = nullptr;
        float best = 0.0f;
        for (Creature* creature : CreaturesOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE))
        {
            bool const isKept = walking && creature->GetGUID() == state.FriendlyTarget;
            if (creature->IsAlive() && creature->IsInWorld() && !summonedForOther(creature)
                && (isKept || !target || bot->GetDistance(creature) < best)
                && (guardGuids.empty() || std::ranges::find(guardGuids, creature->GetGUID()) != guardGuids.end())
                && WalkableObjective(bot, state, creature))
            {
                if (isKept)
                    kept = creature;
                if (!target || bot->GetDistance(creature) < best)
                {
                    target = creature;
                    best = bot->GetDistance(creature);
                }
            }
        }
        if (kept && best > BESIDE_YD)
            target = kept;
        state.FriendlyTarget = target ? target->GetGUID() : ObjectGuid::Empty;
        state.FriendlyTargetStep = state.Step;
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

    // One that cannot be fought may leave the row with nothing to do: the group's idle count goes on.
    if (step.Bound && bot->IsValidAttackTarget(target))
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
            else if (AwaitCreatureScript(bot, state, target, questId, APPROACH_CREDIT_WAIT_MS))
                return;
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
        // The credit of a creature that stands for an object is given by the object's use spell: the object is used.
        if (questId && !bot->IsInCombat() && SpawnedGameObjectSpellCredits(target->GetEntry())
            && CreditGameObjectDeliveredObjective(bot, state, step))
            return;
        // No player can click it (a defeated creature that yields): the row waits for its script or for the next spawn.
        if (questId && target->IsUninteractible())
        {
            HoldBoundRow(bot, state, step, questId, target->GetEntry(), /*walkToPoint*/ false);
            return;
        }
        // The credit comes at the end of a scene a timed action list plays: the row waits for it.
        if (questId && TimedActionListCredits(target->GetEntry()))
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
            if (RewindUncreditedStep(bot, state, questId, STOP_INTERACTION_NO_CREDIT))
                return;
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

        // A credit is taken beside the creature only, and after its own script had the time to give it.
        if (questId && bot->GetDistance(target) > BOT_INTERACT_RANGE)
        {
            ApproachPoint(bot, state, step, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return;
        }
        constexpr uint32 CREATURE_SCRIPT_WAIT_MS = 3000;
        if (questId && (target->GetScriptId() || target->GetAIName() == "SmartAI")
            && AwaitCreatureScript(bot, state, target, questId, CREATURE_SCRIPT_WAIT_MS))
            return;

        // The *resolved* entry, not `step.NpcId`: with a counted-kill step that is 0,
        // and `KilledMonsterCredit(0)` credits nothing.
        CreditKillDirectly(bot, state, target, questId, "interacting");
        if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            Advance(bot, state);
        }
        return;
    }

    ApproachUnfoughtObjective(bot, state, target);
}
