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

#include "BotEventLog.h"
#include "BotConfig.h"
#include "BotGuideMgr.h"
#include "BotSpawnIndex.h"
#include "BotNavLinks.h"
#include "BotSteer.h"
#include "BotMgr.h"
#include "BotGuideCondition.h"
#include "BotPerf.h"
#include "BotQuestMgr.h"
#include "BotQuestMgrInternal.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "DatabaseEnv.h"
#include "PhasingHandler.h"
#include "PreyHuntMgr.h"
#include "QuestDef.h"
#include <algorithm>
#include <cstring>
#include <array>
#include <string_view>
#include <mutex>
#include <optional>
#include <iterator>
#include <set>
#include <map>
#include "CharacterDatabase.h"
#include "DB2Stores.h"
#include "GridDefines.h"
#include "Log.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "StartupQuery.h"
#include "Timer.h"
#include "BotRouter.h"
#include "BotTravelMgr.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "VehicleDefines.h"
#include "World.h"
#include <limits>
#include <cmath>
#include <cstdlib>
#include <future>
#include <unordered_map>
#include <unordered_set>

namespace
{
BotGuideLocSource ParseLocSource(std::string const& s)
{
    if (s == "zone")       return BotGuideLocSource::Zone;
    if (s == "manual")     return BotGuideLocSource::Manual;
    if (s == "inherited")  return BotGuideLocSource::Inherited;
    if (s == "npc")        return BotGuideLocSource::Npc;
    if (s == "poi")        return BotGuideLocSource::Poi;
    if (s == "stand")      return BotGuideLocSource::Stand;
    if (s == "unresolved") return BotGuideLocSource::Unresolved;
    return BotGuideLocSource::None;
}


/// Puts a quest's objective rows of one Zygor step ahead of that step's turn-in row of the same quest, keeping their
/// relative order and that of every other row. A later accept row of the quest ends the search. A row of one faction
/// does not move ahead of the other faction's turn-in. Returns the number of rows moved.
uint32 OrderObjectivesBeforeTurnIns(std::vector<BotGuideStep>& steps)
{
    uint32 moved = 0;
    for (size_t turnIn = 0; turnIn < steps.size(); ++turnIn)
    {
        if (steps[turnIn].Action != BotGuideAction::TurnIn || !steps[turnIn].QuestId)
            continue;

        uint32 const order = steps[turnIn].Order;
        uint32 const questId = steps[turnIn].QuestId;
        uint8 const faction = steps[turnIn].Faction;
        for (size_t i = turnIn + 1; i < steps.size() && steps[i].Order == order; ++i)
        {
            BotGuideStep const& step = steps[i];
            if (step.QuestId != questId)
                continue;
            if (step.Action == BotGuideAction::Accept)
                break;
            if (step.Action == BotGuideAction::TurnIn || step.ObjectiveIndex < 1
                || (step.Faction && faction && step.Faction != faction))
                continue;
            std::rotate(steps.begin() + turnIn, steps.begin() + i, steps.begin() + i + 1);
            ++turnIn;                                   // the turn-in's new position
            ++moved;
        }
    }
    return moved;
}

/// True when killing one of \a entries advances \a objective: a MONSTER objective one of them is or gives kill credit
/// for, an ITEM objective whose item one of them drops, or a PROGRESS_BAR objective one of whose parts they credit.
bool CreaturesCreditObjective(std::vector<uint32> const& entries, QuestObjective const& objective)
{
    if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(objective.QuestID);
        return quest && std::ranges::any_of(quest->GetObjectives(), [&entries](QuestObjective const& part)
        {
            return part.Type != QUEST_OBJECTIVE_PROGRESS_BAR && (part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR)
                && part.ProgressBarWeight > 0.0f && CreaturesCreditObjective(entries, part);
        });
    }

    if (objective.ObjectID <= 0)
        return false;

    std::vector<uint32> const* credited = nullptr;
    if (objective.Type == QUEST_OBJECTIVE_MONSTER)
    {
        if (std::ranges::find(entries, uint32(objective.ObjectID)) != entries.end())
            return true;
        credited = &BotQuestDetail::GetKillCreditCreatures(uint32(objective.ObjectID));
    }
    else if (objective.Type == QUEST_OBJECTIVE_ITEM)
        credited = &BotQuestDetail::GetItemSourceCreatures(uint32(objective.ObjectID));
    else
        return false;

    return std::ranges::any_of(entries, [credited](uint32 entry) { return std::ranges::find(*credited, entry) != credited->end(); });
}

/// A step's `complete` condition can name objective pairs no bound row of the step names. Appends to each bound group a
/// copy of a kill row for every such pair the row's own creatures credit, so the group's loop works on it. A row one of
/// whose alternatives is made only of named pairs needs none: the named rows can end the step. Returns the number of
/// rows added.
uint32 AddBoundKillRowsForCompletePairs(std::vector<BotGuideStep>& steps, std::unordered_set<uint32> const& areaTaskQuests)
{
    using Pair = std::pair<uint32, int32>;
    uint32 added = 0;
    for (size_t first = 0; first < steps.size(); )
    {
        if (!steps[first].Bound)
        {
            ++first;
            continue;
        }

        size_t end = first + 1;
        while (end < steps.size() && steps[end].Bound && steps[end].Order == steps[first].Order)
            ++end;

        std::set<Pair> named;
        for (size_t i = first; i < end; ++i)
            named.emplace(steps[i].QuestId, steps[i].ObjectiveIndex);

        auto const isPair = [](BotGuideStepCondition const& c)
        {
            return c.KindId == BotGuideCondKind::ObjectiveRemaining && !c.Negate && c.HasArg1 && c.HasArg2
                && c.Arg1 > 0 && c.Arg2 >= 1;
        };

        std::vector<BotGuideStep> rows;
        for (size_t i = first; i < end; ++i)
        {
            BotGuideStep const& source = steps[i];
            if ((source.Action != BotGuideAction::Kill && source.Action != BotGuideAction::Mob) || !source.QuestId)
                continue;
            std::vector<uint32> const entries = source.NpcEntries();
            if (entries.empty())
                continue;

            std::map<uint32, bool> altNamed;
            for (BotGuideStepCondition const& c : source.Conditions)
                if (c.StepRole == BotGuideStepCondition::Role::Complete)
                    altNamed.try_emplace(c.Alt, true).first->second &= isPair(c) && named.contains({ uint32(c.Arg1), c.Arg2 });
            if (std::ranges::any_of(altNamed, [](auto const& alt) { return alt.second; }))
                continue;

            std::set<Pair> done;
            for (BotGuideStepCondition const& c : source.Conditions)
            {
                if (c.StepRole != BotGuideStepCondition::Role::Complete || !isPair(c))
                    continue;
                Pair const pair(uint32(c.Arg1), c.Arg2);
                if (named.contains(pair) || !done.insert(pair).second)
                    continue;
                QuestObjective const* objective = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(pair.first), pair.second);
                if (!objective || !CreaturesCreditObjective(entries, *objective))
                    continue;

                BotGuideStep row = source;
                row.QuestId = pair.first;
                row.ObjectiveIndex = pair.second;
                row.AreaQuest = areaTaskQuests.contains(pair.first);
                row.ContentMinLevel = 0;
                row.ContentMaxLevel = 0;
                BotGuideMgr::ResolveStepContentLevels(row.QuestId, row.NpcId, row.ContentMinLevel, row.ContentMaxLevel);
                // A scripted event is resolved for the source row's own objective.
                row.EventTrigger = BotGuideEventTrigger::None;
                row.EventTriggerId = 0;
                row.EventHoldMs = 0;
                row.EventHoldSrc.clear();
                row.EventEnd = BotGuideEventEnd::None;
                row.EventRef.clear();
                rows.push_back(std::move(row));
            }
        }

        steps.insert(steps.begin() + end, std::make_move_iterator(rows.begin()), std::make_move_iterator(rows.end()));
        added += uint32(rows.size());
        first = end + rows.size();
    }
    return added;
}

/// The class name the client uses for \a charClass, for a log line ("it is a
/// Warlock guide and this bot is a Warrior"). Empty when the id is not a class.
std::string GuideClassName(uint8 charClass)
{
    ChrClassesEntry const* entry = sChrClassesStore.LookupEntry(charClass);
    return entry ? entry->Name[sWorld->GetDefaultDbcLocale()] : std::string();
}

/// The content-tuning id a *world spawn* of \a creatureInfo resolves: the
/// default difficulty first (the row `Creature::ApplyLevelScaling` reads), then
/// the *lowest* non-default difficulty that carries a tuning - some templates
/// ship their band on a non-default difficulty only (Kul Tiras' 138318 has
/// tuning 0 on difficulty 0 and 188 on difficulty 1), and "no level" for such a
/// creature would be wrong. Lowest difficulty wins so the answer does not depend
/// on the store's iteration order.
uint32 CreatureTuningId(CreatureTemplate const* creatureInfo)
{
    if (!creatureInfo)
        return 0;

    if (CreatureDifficulty const* difficulty = creatureInfo->GetDifficulty(DIFFICULTY_NONE))
        if (difficulty->ContentTuningID)
            return uint32(difficulty->ContentTuningID);

    std::pair<uint32, uint32> best;   // (difficulty id, tuning id), 0 = none
    for (auto const& [difficultyId, difficultyRow] : creatureInfo->difficultyStore)
        if (difficultyRow.ContentTuningID > 0
            && (!best.first || uint32(difficultyId) < best.first))
            best = { uint32(difficultyId), uint32(difficultyRow.ContentTuningID) };

    return best.second;
}
}

BotGuideAction ParseGuideAction(std::string const& action)
{
    if (action == "goto")      return BotGuideAction::Goto;
    // Zygor `fpath <node>`: walk to the flight master the step stands at (a
    // handler, so the step is executed rather than skipped by the no-handler stop).
    if (action == "fpath")     return BotGuideAction::Goto;
    if (action == "ding")      return BotGuideAction::Ding;
    if (action == "accept")    return BotGuideAction::Accept;
    if (action == "turnin")    return BotGuideAction::TurnIn;
    if (action == "kill")      return BotGuideAction::Kill;
    if (action == "mob")       return BotGuideAction::Mob;
    if (action == "collect")   return BotGuideAction::Collect;
    if (action == "complete")  return BotGuideAction::Complete;
    if (action == "objective") return BotGuideAction::Objective;
    if (action == "target")    return BotGuideAction::Target;
    if (action == "talk")      return BotGuideAction::Talk;
    if (action == "use")       return BotGuideAction::Use;
    if (action == "home")      return BotGuideAction::Home;
    if (action == "buy")       return BotGuideAction::Buy;
    if (action == "click")     return BotGuideAction::Click;
    if (action == "cast")      return BotGuideAction::Cast;
    if (action == "zone")      return BotGuideAction::Zone;
    if (action == "tip")       return BotGuideAction::Tip;
    return BotGuideAction::Other;
}

BotGuideMgr* BotGuideMgr::instance()
{
    static BotGuideMgr instance;
    return &instance;
}

bool BotGuideMgr::ResolveStepContentLevels(uint32 questId, uint32 npcId, uint16& minLevel, uint16& maxLevel)
{
    // The content-tuning id lives on the *quest* when the step has one
    // (`quest_template.ContentTuningID`, the same field `Quest::GetContentTuningId`
    // hands to the XP, money and level code), and on the *creature* otherwise -
    // for a kill/collect step that carries no quest id of its own, the target's
    // default difficulty row (`creature_template_difficulty.ContentTuningID`,
    // the field `Creature::ApplyLevelScaling` resolves a spawn's band from).
    uint32 tuningId = 0;
    if (questId)
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            tuningId = quest->GetContentTuningId();
    }
    else if (npcId)
    {
        // A kill/collect step's target is the creature itself: the same tuning id
        // a world spawn of it resolves.
        tuningId = CreatureTuningId(sObjectMgr->GetCreatureTemplate(npcId));
    }

    if (!tuningId)
        return false;

    // `GetContentTuningData` is the one place the client's `ContentTuning` row is
    // turned into a level band on this branch: it applies the `MinLevelType` /
    // `MaxLevelType` expansion adjustments (that is why a raw `MinLevel` of 0 is
    // not "no level" - a `PrevExpansionMaxLevel` row resolves to the previous
    // expansion's cap), the same way `Creature::ApplyLevelScaling` and
    // `Player::GetQuestMinLevel` read it. A row without a level band (both ends
    // 0, a placeholder/portal tuning) is not a content level, so it is unresolved
    // rather than "level 0".
    Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(tuningId, {});
    if (!levels || levels->MinLevel <= 0 || levels->MaxLevel < levels->MinLevel)
        return false;

    minLevel = uint16(std::min<int16>(levels->MinLevel, int16(MAX_LEVEL)));
    maxLevel = uint16(std::min<int16>(levels->MaxLevel, int16(MAX_LEVEL)));
    return true;
}

uint16 BotGuideMgr::ResolveTargetLevelFor(Player* bot, uint32 creatureEntry)
{
    if (!bot || !creatureEntry)
        return 0;

    uint32 const tuningId = CreatureTuningId(sObjectMgr->GetCreatureTemplate(creatureEntry));
    if (!tuningId)
        return 0;

    // The *viewer's* record, not the spawn's: `Creature::GetViewerScalingLevels`
    // resolves a spawn's tuning through the viewer's own `CtrOptions` flags, so a
    // Chronie Time viewer sees the record its client uses (tuning 18 is [10..30]
    // unredirected and [10..90] for a leveling viewer). The band below is exactly
    // the one `Creature::GetLevelForTarget` clamps the viewer's level into.
    uint32 const viewerTuning = sDB2Manager.GetRedirectedContentTuningId(tuningId,
        bot->m_playerData->CtrOptions->ConditionalFlags);

    Optional<ContentTuningLevels> levels = sDB2Manager.GetContentTuningData(viewerTuning, {});
    if (!levels || levels->MinLevel <= 0 || levels->MaxLevel < levels->MinLevel)
        return 0;

    // `RoundToInterval(targetLevel + targetLevelDelta, scalingLevelMin,
    // scalingLevelMax)`: for a bot the level delta is 0 (a bot's client never set
    // `MaxCreatureScalingLevel`) and the effective level is its own, so a band
    // that *starts* above the bot resolves to its floor. A band the bot sits
    // inside resolves to the bot's own level - the core scales such a spawn to
    // the viewer, so it is not above the bot however far the band's max reaches.
    int32 level = int32(bot->GetEffectiveLevel());
    RoundToInterval<int32>(level, levels->MinLevel, levels->MaxLevel);
    RoundToInterval<int32>(level, 1, MAX_LEVEL + 3);
    return uint16(level);
}

namespace
{
    // How far the `next` chain is followed when looking for a guide on the bot's
    // map. The chains are a handful of guides long; the bound only exists so a
    // cyclic chain (a bad import) cannot spin.
    constexpr uint32 MAX_CHAIN_WALK = 32;

    bool CandidateMatchesBot(BotGuideCandidate const& candidate, uint8 race, uint8 botClass,
        uint16 level, uint8 faction, std::string const& source)
    {
        // A bot is offered only the selection rows of its own guide source.
        if (candidate.Source != source)
            return false;
        // 0 in any column means "any"; the faction (1 = Alliance, 2 = Horde) comes
        // from the guide's own steps (`bot_guide_step.faction`), so a Horde bot is
        // never handed an Alliance guide - it would skip every step as a variant.
        if (candidate.Race && candidate.Race != race)
            return false;
        if (candidate.Class && candidate.Class != botClass)
            return false;
        if (candidate.Faction && candidate.Faction != faction)
            return false;
        return BotGuideMgr::LevelInBand(level, candidate.MinLevel, candidate.MaxLevel);
    }
}

static StartupQuery<CharacterDatabaseConnection> GuideSourceQuery(CharacterDatabase, 70,
    "SELECT DISTINCT source, guide FROM bot_guide_step");

static StartupQuery<CharacterDatabaseConnection> GuideContentQuery(CharacterDatabase, 120,
    "SELECT guide, quest_id, npc_id, id, bound FROM bot_guide_step "
    "WHERE quest_id IS NOT NULL OR (npc_id IS NOT NULL AND action IN ('kill', 'collect', 'mob'))");

static StartupQuery<CharacterDatabaseConnection> GuideStepPointQuery(CharacterDatabase, 90,
    "SELECT step_id, idx, map_id, x, y, z, source FROM bot_guide_step_point ORDER BY step_id, idx");

static StartupStatement<CharacterDatabaseConnection> GuideStartMapsStatement(CharacterDatabase, 560, [] { return CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_START_MAPS); });

static StartupStatement<CharacterDatabaseConnection> GuideMapsStatement(CharacterDatabase, 200, [] { return CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_MAPS); });

void BotGuideMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    if (QueryResult result = WorldDatabase.Query("SELECT DISTINCT QuestId FROM areatrigger_task_quest"))
        do
            _areaTaskQuests.insert(result->Fetch()[0].GetUInt32());
        while (result->NextRow());

    // creature_queststarter is loaded into ObjectMgr as entry -> quest. Build
    // the reverse (quest -> entry) once so accept steps without an explicit NPC
    // id can find their giver.
    // Every entry is kept, not one per quest: the lowest entry of a quest can be
    // unspawned while another one stands where the guide points (quest 28558's
    // gameobject 206111 has no spawn, its Stormwind board 206294 does).
    if (QuestRelations* relations = sObjectMgr->GetCreatureQuestRelationMapHACK())
        for (auto const& pair : *relations)
        {
            std::vector<uint32>& entries = _questStarters[pair.second];
            if (std::ranges::find(entries, pair.first) == entries.end())
            {
                entries.push_back(pair.first);
                ++_questStarterEntries;
            }
        }

    // The same reverse for gameobject_queststarter. ObjectMgr keeps only the
    // entry -> quest direction for that table (the ender table has a reverse
    // bounds accessor, the starter one does not), so it is built here like the
    // creature map above.
    if (QuestRelations* relations = sObjectMgr->GetGOQuestRelationMapHACK())
        for (auto const& pair : *relations)
        {
            std::vector<uint32>& entries = _questGoStarters[pair.second];
            if (std::ranges::find(entries, pair.first) == entries.end())
            {
                entries.push_back(pair.first);
                ++_questGoStarterEntries;
            }
        }

    // QuestRelations is a multimap keyed by entry, so each quest's list is already
    // ascending; sort anyway so GetQuestStarter* (the front) is the lowest entry.
    for (auto& [quest, entries] : _questStarters)
        std::ranges::sort(entries);
    for (auto& [quest, entries] : _questGoStarters)
        std::ranges::sort(entries);

    // The third source is an *item*: `Item::hasQuest` is
    // `GetTemplate()->GetStartQuest() == questId`, and item templates come from
    // the client's `ItemSparse.db2` on this branch (there is no
    // `world.item_template`), so the reverse is built from the loaded item
    // templates instead of from a SQL relation table - one pass, like the two
    // maps above. A quest may in principle be started by several items: the
    // lowest entry id wins, so the map is deterministic.
    for (auto const& pair : sObjectMgr->GetItemTemplateStore())
    {
        uint32 const startQuest = pair.second.GetStartQuest();
        if (!startQuest)
            continue;

        auto itr = _questItemStarters.find(startQuest);
        if (itr == _questItemStarters.end() || pair.first < itr->second)
            _questItemStarters[startQuest] = pair.first;
    }

    // The fourth source is the adventure map: a client starts the quest of an `AdventureMapPOI` row from the map itself.
    for (AdventureMapPOIEntry const* poi : sAdventureMapPOIStore)
        if (poi->QuestID)
            _adventureMapQuests.insert(poi->QuestID);

    // Zygor's guide chain (`next` in the RegisterGuide metadata). Loaded so a
    // finished route can advance to the next guide instead of idling.
    CharacterDatabasePreparedStatement* nextStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_NEXT);
    if (PreparedQueryResult nextResult = CharacterDatabase.Query(nextStmt))
    {
        do
        {
            Field* f = nextResult->Fetch();
            std::string const guide = f[1].GetString();
            std::string const next = f[2].GetString();
            if (!guide.empty() && !next.empty())
                _nextGuide[guide] = next;
        } while (nextResult->NextRow());
    }

    // The source of every guide key. Keys are disjoint across sources, so a route asked for by key alone (a chain
    // successor, a jump target, a persisted cursor) is loaded from its own source's steps.
    _guideSource.clear();
    if (QueryResult sourceResult = GuideSourceQuery.Get())
    {
        std::map<std::string, uint32> perSource;
        do
        {
            Field* f = sourceResult->Fetch();
            std::string const source = f[0].GetString();
            std::string const guide = f[1].GetString();
            if (guide.empty())
                continue;
            auto const [itr, added] = _guideSource.emplace(guide, source);
            if (added)
                ++perSource[source];
            else if (itr->second != source)
                BotEvent("Debug", "startup", "guide_sources").By("framework").Str("problem", "key_in_two_sources").Str("guide", guide)
                    .Str("kept", itr->second).Str("other", source).Emit();
        } while (sourceResult->NextRow());

        for (auto const& [source, guides] : perSource)
            BotEvent("Debug", "startup", "guide_sources").By("framework").Str("source", source).UInt("guides", guides).Emit();
    }

    // The source a bot is offered at selection.
    std::string const sourceSetting = sBotConfig->Questing.GuideSource;
    if (sourceSetting == "rxp")
        _guideSourceMode = GuideSourceMode::Rxp;
    else if (sourceSetting == "mixed")
        _guideSourceMode = GuideSourceMode::Mixed;
    else
        _guideSourceMode = GuideSourceMode::Zygor;
    BotEvent ev("Debug", "startup", "guide_source_mode");
    ev.By("framework").Str("setting", sourceSetting);
    if (sourceSetting != "zygor" && sourceSetting != "rxp" && sourceSetting != "mixed")
        ev.Str("problem", "unknown_setting_zygor_used");
    ev.Emit();

    // The map of every guide, in one aggregate query over `bot_guide_step`. The
    // per-guide step load below also derives it (from the actual steps), but the
    // chain successors of a candidate are not loaded at selection time - and
    // knowing their map is exactly what lets a bot stay on its own continent
    // instead of chaining into a guide it cannot walk to.
    if (PreparedQueryResult mapsResult = GuideMapsStatement.Get())
    {
        std::map<std::string, std::map<uint32, uint32>> guides;            // guide -> map -> step count
        do
        {
            Field* f = mapsResult->Fetch();
            std::string const guide = f[0].GetString();

            if (guide.empty() || f[1].IsNull())
                continue;

            guides[guide][f[1].GetUInt32()] += uint32(f[2].GetUInt64());
        } while (mapsResult->NextRow());

        // Majority map per guide: a canonical guide carries a few capital-city
        // legs among hundreds of zone steps.
        for (auto const& [guide, mapCounts] : guides)
        {
            uint32 best = 0;
            uint32 bestCount = 0;
            bool haveBest = false;
            for (auto const& [mapId, count] : mapCounts)
                if (count > bestCount)
                {
                    bestCount = count;
                    best = mapId;
                    haveBest = true;
                }

            // `haveBest`, not `best`: map 0 is the Eastern Kingdoms, so a guide
            // whose every step is in EK has `best == 0` and a truthiness test
            // silently dropped it from the map index - which then made the chain
            // walk unable to find an EK successor for a map-0 bot.
            if (haveBest)
                _guideMaps[guide] = best;
        }

        BotEvent("Debug", "startup", "guide_maps").By("framework").UInt("guides", _guideMaps.size()).Emit();
    }

    // Start map per guide: the map of the first located step.
    if (PreparedQueryResult startResult = GuideStartMapsStatement.Get())
    {
        do
        {
            Field* f = startResult->Fetch();
            std::string const guide = f[0].GetString();
            if (!guide.empty() && !f[1].IsNull())
            {
                _guideStartMaps.emplace(guide, f[1].GetUInt32());
                GuideStartPoint point;
                point.Map = f[1].GetUInt32();
                point.X = f[2].IsNull() ? 0.0f : f[2].GetFloat();
                point.Y = f[3].IsNull() ? 0.0f : f[3].GetFloat();
                point.UiMap = f[4].IsNull() ? 0u : f[4].GetUInt32();
                _guideStartPoints.emplace(guide, point);
            }
        } while (startResult->NextRow());

        BotEvent("Debug", "startup", "guide_start_maps").By("framework").UInt("guides", _guideStartMaps.size()).Emit();
    }

    // The typed step conditions (bot_condition owner 'guide'): counted here; the rows are loaded once
    // by LoadBotConditions and attached per guide with its steps (only_cond / complete_cond).
    if (PreparedQueryResult kindResult = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_CONDITION_KINDS)))
    {
        uint64 total = 0;
        uint32 kinds = 0;
        do
        {
            ++kinds;
            total += (*kindResult)[1].GetUInt64();
        } while (kindResult->NextRow());

        BotEvent("Debug", "startup", "guide_step_conditions").By("framework").UInt("conditions", total).UInt("kinds", kinds).Emit();
    }
    else
    {
        BotEvent("Debug", "startup", "guide_step_conditions").By("framework").UInt("conditions", 0).UInt("kinds", 0).Emit();
    }

    // What level each guide's content is for, from the client's `ContentTuning`
    // band of its quests / kill targets. The tuning *ids* are in the compiled
    // steps (the quest's, or the creature's), so this is one aggregate pass over
    // `bot_guide_step`; the ids become level bands here, where the DB2 stores
    // (and their `MinLevelType` expansion adjustments) are available. Selection
    // reads this index so a bot is never handed a guide whose content starts
    // above it - Zygor's guide-level label (`Stormsong Valley (10-70)`) is wide
    // and says nothing about where inside the zone the content sits.
    // The scan is not DISTINCT: comparing the guide names in SQL costs more than the rows. A guide's rows follow each other, so its
    // (quest, creature) pairs are told apart here, and the same rows give the dead share its unbound quest steps.
    std::unordered_map<std::string, std::unordered_set<uint64>> contentPairs;
    std::vector<QuestStepRef> questSteps;
    if (QueryResult contentResult = GuideContentQuery.Get())
    {
        constexpr uint32 NO_ID = std::numeric_limits<uint32>::max();
        uint32 rows = 0;
        decltype(contentPairs)::value_type* current = nullptr;
        do
        {
            Field* f = contentResult->Fetch();
            std::string_view const guide = f[0].GetStringView();
            if (!current || current->first != guide)
                current = &*contentPairs.try_emplace(std::string(guide)).first;

            int32 const quest = f[1].IsNull() ? 0 : f[1].GetInt32();
            uint32 const npc = f[2].IsNull() ? 0u : f[2].GetUInt32();
            if (quest > 0 && !f[4].GetUInt8())
                questSteps.push_back({ current->first, uint32(quest), f[3].GetUInt32() });

            if (guide.empty())
                continue;
            if (!current->second.insert((uint64(f[1].IsNull() ? NO_ID : uint32(quest)) << 32) | (f[2].IsNull() ? NO_ID : npc)).second)
                continue;

            ++rows;
            uint16 stepMin = 0;
            uint16 stepMax = 0;
            if (!ResolveStepContentLevels(uint32(quest), npc, stepMin, stepMax))
                continue;

            auto itr = _guideContentLevels.find(current->first);
            if (itr == _guideContentLevels.end())
                _guideContentLevels.emplace(current->first, std::make_pair(stepMin, stepMax));
            else
            {
                itr->second.first = std::min(itr->second.first, stepMin);
                itr->second.second = std::max(itr->second.second, stepMax);
            }
        } while (contentResult->NextRow());

        BotEvent("Debug", "startup", "guide_content_levels").By("framework").UInt("guides", _guideContentLevels.size()).UInt("step_rows", rows).Emit();
    }


    // The class each compiled guide belongs to, when it belongs to one.
    // The compiler carries the guide's level band but **no class**, so
    // a route could be handed to a bot that cannot execute a step of it - a
    // Warrior on `...\Warlock\Warlock Intro & Artifacts`, a Mage on
    // `...\Rogue Pickpocketing Quest Line`. `bot_guide_class` holds what the guide's own metadata says (a
    // class-named key folder, its `RegisterGuide` class gate, or a class condition
    // on its steps); a guide absent from it is not class-restricted and stays
    // available to every class. Read *before* the selection rows because it is
    // merged into them below.
    CharacterDatabasePreparedStatement* classStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_CLASS);
    if (PreparedQueryResult classResult = CharacterDatabase.Query(classStmt))
    {
        do
        {
            Field* classFields = classResult->Fetch();

            std::string const guide = classFields[0].GetString();
            uint8 const guideClass = classFields[1].GetUInt8();
            if (!guide.empty() && guideClass)
                _guideClasses.emplace(guide, guideClass);
        } while (classResult->NextRow());

        BotEvent("Debug", "startup", "guide_classes").By("framework").UInt("guides", _guideClasses.size()).Emit();
    }

    // Each guide's own `condition_valid`, a bot_condition id (owner guide) the compiler wrote.
    _guideValid.clear();
    if (QueryResult validResult = CharacterDatabase.Query("SELECT guide, cond_id FROM bot_guide_valid"))
    {
        do
        {
            Field* validFields = validResult->Fetch();
            std::string const guide = validFields[0].GetString();
            uint32 const condId = validFields[1].GetUInt32();
            if (!FindBotCondition(BotConditionOwner::Guide, condId))
            {
                BotEvent("Debug", "startup", "guide_validity").By("framework").Str("problem", "condition_without_rows").Str("guide", guide)
                    .UInt("cond", condId).Str("owner", "guide").Emit();
            }
            else
                _guideValid.emplace(guide, condId);
        } while (validResult->NextRow());

        BotEvent("Debug", "startup", "guide_validity").By("framework").UInt("guides", _guideValid.size()).Emit();
    }

    CharacterDatabasePreparedStatement* mapStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_MAP);
    if (PreparedQueryResult mapResult = CharacterDatabase.Query(mapStmt))
    {
        do
        {
            Field* mapFields = mapResult->Fetch();

            // The selection rows are kept *without* their steps: there is one per
            // compiled guide now (hundreds), and loading all of their steps here
            // would pull the whole compiled route data (147k steps) into memory at
            // startup. `SelectRoute` loads the one candidate that wins.
            BotGuideCandidate candidate;
            candidate.Race     = mapFields[0].GetUInt8();
            candidate.Class    = mapFields[1].GetUInt8();
            candidate.MinLevel = mapFields[2].GetUInt16();
            candidate.MaxLevel = mapFields[3].GetUInt16();
            candidate.Faction  = mapFields[4].GetUInt8();
            candidate.Source   = mapFields[5].GetString();
            candidate.Key      = mapFields[6].GetString();
            candidate.Kind     = BotGuideKind(mapFields[7].GetUInt8());

            // The guide's own class wins over the row's column: the band rows are
            // re-derived by `import-routes.sh` with `class = 0` on every client
            // update, so a class kept in `bot_guide_map` would be lost on the next
            // import while `bot_guide_class` survives it.
            if (auto classItr = _guideClasses.find(candidate.Key); classItr != _guideClasses.end())
                candidate.Class = classItr->second;

            // First row wins: the query is ordered by `priority DESC, id ASC`, so
            // the index names the same row selection reads first when a key has
            // more than one (a race starter expanded per race). `OrderGuideChains`
            // below then puts a band's guide chain in story order and rebuilds it.
            _candidateByKey.emplace(candidate.Key, _guideCandidates.size());
            _guideCandidates.push_back(std::move(candidate));
        } while (mapResult->NextRow());
    }

    OrderGuideChains();

    // The instance-map key of the compiled *dungeon* guides. Only the key is read
    // here (one row per instance map): a run loads its own map's guide on demand,
    // because the steps of every dungeon guide are as large a set as the leveling
    // ones.
    CharacterDatabasePreparedStatement* dungeonStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_GUIDE);
    _dungeonGuideKeys.clear();
    _wingGuideMaps.clear();
    if (PreparedQueryResult dungeonResult = CharacterDatabase.Query(dungeonStmt))
    {
        do
        {
            Field* dungeonFields = dungeonResult->Fetch();
            uint32 const instanceMap = dungeonFields[0].GetUInt32();
            uint32 const wing = dungeonFields[3].GetUInt32();
            DungeonGuideKey key;
            key.Source = dungeonFields[1].GetString();
            key.Guide  = dungeonFields[2].GetString();
            BotEvent("Debug", "startup", "dungeon_guide_key").By("framework").UInt("map", instanceMap).UInt("lfg_dungeon", wing)
                .Str("guide", key.Guide).Str("source", key.Source).Emit();
            // A native key is never replaced by a non-native one (a stale import of
            // another source sorts after 'native' and must not take the map back).
            auto existing = _dungeonGuideKeys.find({ instanceMap, wing });
            if (existing != _dungeonGuideKeys.end() && existing->second.Source == "native" && key.Source != "native")
                continue;
            if (wing)
                _wingGuideMaps.insert(instanceMap);
            _dungeonGuideKeys[{ instanceMap, wing }] = std::move(key);
        } while (dungeonResult->NextRow());
    }

    // A map with a native guide of any wing is walked from the native guides only: another source's key of the map
    // (a Zygor import from before the native file existed) is dropped, so its rows are never loaded for the map.
    std::set<uint32> nativeMaps;
    for (auto const& [mapWing, key] : _dungeonGuideKeys)
        if (key.Source == "native")
            nativeMaps.insert(mapWing.first);
    for (auto itr = _dungeonGuideKeys.begin(); itr != _dungeonGuideKeys.end();)
    {
        if (itr->second.Source != "native" && nativeMaps.count(itr->first.first))
        {
            BotEvent("Debug", "startup", "dungeon_guide_key_dropped").By("framework").UInt("map", itr->first.first)
                .UInt("lfg_dungeon", itr->first.second).Str("guide", itr->second.Guide).Str("source", itr->second.Source)
                .Str("reason", "map_has_native_guide").Emit();
            TC_LOG_INFO("server.loading", "BotGuideMgr: map {} has a native guide: the {} guide '{}' is not loaded for it",
                itr->first.first, itr->second.Source, itr->second.Guide);
            itr = _dungeonGuideKeys.erase(itr);
        }
        else
            ++itr;
    }

    // The authored instance-route skeleton. Loaded once, all
    // maps, in `ordinal` order. Harmless when the table is empty - the compiler
    // has not emitted rows yet - and read with a plain query, not a prepared
    // statement: it is load-time data, not a hot path, and a table that does not
    // exist yet must not fail the prepared-statement pass.
    uint32 routeMaps = 0;
    uint32 routePoints = 0;
    if (QueryResult routeResult = CharacterDatabase.Query(
        "SELECT instance_map, ordinal, world_x, world_y, world_z, arrive_radius, label, source FROM bot_instance_route ORDER BY instance_map, ordinal"))
    {
        do
        {
            Field* routeFields = routeResult->Fetch();

            BotInstanceRoutePoint point;
            point.Ordinal      = routeFields[1].GetUInt32();
            point.WorldX       = routeFields[2].GetFloat();
            point.WorldY       = routeFields[3].GetFloat();
            point.HasZ         = !routeFields[4].IsNull();
            point.WorldZ       = point.HasZ ? routeFields[4].GetFloat() : 0.0f;
            point.ArriveRadius = routeFields[5].GetFloat();
            point.Label        = routeFields[6].GetString();
            point.Source       = routeFields[7].GetString();

            uint32 const mapId = routeFields[0].GetUInt32();
            if (_instanceRoutes[mapId].empty())
                ++routeMaps;
            _instanceRoutes[mapId].push_back(std::move(point));
            ++routePoints;
        } while (routeResult->NextRow());
    }

    BotEvent("Debug", "startup", "guide_manager").By("framework").UInt("route_candidates", _guideCandidates.size())
        .UInt("quest_starters", _questStarters.size()).UInt("creature_entries", _questStarterEntries)
        .UInt("gameobject_starters", _questGoStarters.size()).UInt("gameobject_entries", _questGoStarterEntries)
        .UInt("item_starters", _questItemStarters.size()).UInt("chain_links", _nextGuide.size())
        .UInt("adventure_map_starters", _adventureMapQuests.size())
        .UInt("dungeon_guides", _dungeonGuideKeys.size()).Emit();

    if (routePoints)
    {
        BotEvent("Debug", "startup", "instance_routes").By("framework").UInt("waypoints", routePoints).UInt("maps", routeMaps).Emit();
    }

    // Hunt points of the bound rows: a plain query like the instance route above - load-time data,
    // and an older characters DB without the table must not fail the prepared-statement pass.
    uint32 huntZygor = 0;
    uint32 huntSpawns = 0;
    if (QueryResult huntResult = GuideStepPointQuery.Get())
    {
        do
        {
            Field* f = huntResult->Fetch();
            BotGuideHuntPoint point;
            point.Idx = f[1].GetUInt8();
            point.MapId = f[2].GetUInt16();
            point.X = f[3].GetFloat();
            point.Y = f[4].GetFloat();
            point.HasZ = !f[5].IsNull();
            point.Z = point.HasZ ? f[5].GetFloat() : 0.0f;
            point.Spawns = f[6].GetString() == "spawns";
            ++(point.Spawns ? huntSpawns : huntZygor);
            _huntPoints[f[0].GetUInt32()].push_back(point);
        } while (huntResult->NextRow());
    }
    BotEvent("Debug", "startup", "guide_hunt_points").By("framework").UInt("points", huntZygor + huntSpawns).UInt("zygor", huntZygor)
        .UInt("spawns", huntSpawns).Emit();

    // The Zygor `path` waypoints of the dungeon steps - a plain query like the hunt points above, so an
    // older characters DB without the table loads none.
    uint32 pathPoints = 0;
    if (QueryResult pathResult = CharacterDatabase.Query(
        "SELECT step_id, idx, map_id, x, y, loc_uimap FROM bot_guide_step_path ORDER BY step_id, idx"))
    {
        do
        {
            Field* f = pathResult->Fetch();
            BotGuidePathRow point;
            point.Idx = f[1].GetUInt16();
            point.MapId = f[2].GetUInt16();
            point.X = f[3].GetFloat();
            point.Y = f[4].GetFloat();
            point.LocUiMap = f[5].IsNull() ? 0u : f[5].GetUInt32();
            _stepPaths[f[0].GetUInt32()].push_back(point);
            ++pathPoints;
        } while (pathResult->NextRow());
    }
    BotEvent("Debug", "startup", "guide_step_paths").By("framework").UInt("points", pathPoints).UInt("steps", uint32(_stepPaths.size())).Emit();

    LoadStepDefects(questSteps);
}

void BotGuideMgr::OrderGuideChains()
{
    // `priority` is min_level*1000 + min(steps, 999), so inside one band the step count decided
    // which guide of a chain came first. Rewrite each chain's candidate positions into story order.
    _chainComponent.clear();
    _chainMembers.clear();
    std::set<std::pair<std::string, std::string>> jumps;
    if (PreparedQueryResult res = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_CHAIN_JUMPS)))
        do
        {
            Field* f = res->Fetch();
            jumps.emplace(f[0].GetString(), f[1].GetString());
        } while (res->NextRow());
    for (auto const& [guide, next] : _nextGuide)
        jumps.emplace(guide, next);

    using Band = std::pair<uint16, uint16>;
    // members: one per key (first index), Kind Zone, Race 0
    std::map<std::string, std::size_t> member;
    std::map<std::string, std::set<Band>> bandsOfKey; // any race/kind
    for (std::size_t i = 0; i < _guideCandidates.size(); ++i)
    {
        BotGuideCandidate const& c = _guideCandidates[i];
        bandsOfKey[c.Key].emplace(c.MinLevel, c.MaxLevel);
        if (c.Kind == BotGuideKind::Zone && c.Race == 0)
            member.emplace(c.Key, i);
    }
    auto bandOf = [&](std::string const& k) { BotGuideCandidate const& c = _guideCandidates[member.at(k)]; return Band(c.MinLevel, c.MaxLevel); };

    std::map<std::string, std::vector<std::string>> succ, pred;
    std::set<std::string> entry;
    for (auto const& [a, b] : jumps)
    {
        if (a == b)
            continue;
        auto bItr = member.find(b);
        if (bItr == member.end())
            continue;
        Band const bb = bandOf(b);
        if (member.contains(a) && bandOf(a) == bb)
        {
            succ[a].push_back(b);
            pred[b].push_back(a);
        }
        else if (!bandsOfKey.contains(a) || !bandsOfKey[a].contains(bb))
            entry.insert(b);
    }

    // weakly connected components over in-group edges
    std::set<std::string> seen;
    uint32 components = 0;
    uint32 moved = 0;
    for (auto const& [start, startIdx] : member)
    {
        if (seen.contains(start) || (!succ.contains(start) && !pred.contains(start)))
            continue;
        std::vector<std::string> comp;
        std::vector<std::string> stack{start};
        seen.insert(start);
        while (!stack.empty())
        {
            std::string cur = stack.back();
            stack.pop_back();
            comp.push_back(cur);
            for (auto const* adj : { &succ, &pred })
                if (auto itr = adj->find(cur); itr != adj->end())
                    for (std::string const& n : itr->second)
                        if (seen.insert(n).second)
                            stack.push_back(n);
        }
        std::ranges::sort(comp, [&](std::string const& l, std::string const& r) { return member[l] < member[r]; });

        std::vector<std::string> heads;
        for (std::string const& k : comp)
            if (entry.contains(k))
                heads.push_back(k);
        if (heads.empty())
            for (std::string const& k : comp)
                if (!pred.contains(k))
                    heads.push_back(k);
        if (heads.empty())
        {
            std::string best;
            std::size_t bestCount = 0;
            for (std::string const& k : comp)
            {
                std::set<std::string> distinct(pred[k].begin(), pred[k].end());
                if (distinct.size() > bestCount)
                {
                    bestCount = distinct.size();
                    best = k;
                }
            }
            heads.push_back(best);
        }

        std::map<std::string, uint32> depth;
        std::deque<std::string> queue;
        for (std::string const& h : heads)
            if (depth.emplace(h, 0).second)
                queue.push_back(h);
        uint32 maxDepth = 0;
        while (!queue.empty())
        {
            std::string cur = queue.front();
            queue.pop_front();
            if (auto itr = succ.find(cur); itr != succ.end())
                for (std::string const& n : itr->second)
                    if (depth.emplace(n, depth[cur] + 1).second)
                    {
                        maxDepth = std::max(maxDepth, depth[n]);
                        queue.push_back(n);
                    }
        }
        for (std::string const& k : comp)
            if (!depth.contains(k))
                depth[k] = maxDepth + 1;

        // every component with an in-group edge: selection reads it at run time (a chain member counts as on
        // the map its chain starts on)
        for (std::string const& k : comp)
            _chainComponent[k] = uint32(_chainMembers.size());
        _chainMembers.push_back(comp);

        std::vector<std::size_t> positions;
        for (std::string const& k : comp)
            positions.push_back(member[k]);
        std::ranges::sort(positions);
        std::vector<std::string> ordered = comp;
        std::ranges::sort(ordered, [&](std::string const& l, std::string const& r)
        {
            return depth[l] != depth[r] ? depth[l] < depth[r] : member[l] < member[r];
        });

        std::vector<BotGuideCandidate> rows;
        for (std::string const& k : ordered)
            rows.push_back(_guideCandidates[member[k]]);

        bool changed = false;
        std::string listing;
        std::map<std::string, std::size_t> oldPos = member;
        for (std::size_t i = 0; i < positions.size(); ++i)
        {
            if (ordered[i] != comp[i])
            {
                changed = true;
                ++moved;
            }
            if (i)
                listing += " | ";
            listing += ordered[i] + " d" + std::to_string(depth[ordered[i]]) + " was " + std::to_string(oldPos[ordered[i]]);
        }
        if (!changed)
            continue;
        for (std::size_t i = 0; i < positions.size(); ++i)
            _guideCandidates[positions[i]] = std::move(rows[i]);
        ++components;
        Band const band = bandOf(ordered.front());
        // the members map is stale for moved keys: refresh them so later components read current positions
        for (std::size_t i = 0; i < positions.size(); ++i)
            member[ordered[i]] = positions[i];
        BotEvent("Debug", "startup", "guide_chain_order").By("framework").UInt("min_level", band.first).UInt("max_level", band.second)
            .UInt("members", ordered.size()).Str("order", listing).Emit();
    }

    _candidateByKey.clear();
    for (std::size_t i = 0; i < _guideCandidates.size(); ++i)
        _candidateByKey.emplace(_guideCandidates[i].Key, i);

    BotEvent("Debug", "startup", "guide_chain_order").By("framework").UInt("components", components).UInt("moved", moved).Emit();
}

bool BotGuideMgr::DefectContradictedByLoadedWorld(BotGuideStepDefect const& defect) const
{
    if (!defect.QuestId)
        return false;
    if (defect.Kind == "quest_missing")
        return sObjectMgr->GetQuestTemplate(defect.QuestId) != nullptr;
    if (defect.Kind == "no_starter")
        return !GetQuestStarters(defect.QuestId).empty() || !GetQuestStarterGameObjects(defect.QuestId).empty()
            || GetQuestStarterItem(defect.QuestId) != 0 || HasAdventureMapStarter(defect.QuestId);
    if (defect.Kind == "no_ender")
        return GetQuestEnder(defect.QuestId) != 0 || GetQuestEnderGameObject(defect.QuestId) != 0;
    // A giver the world spawns now: a later sql/updates file added its spawn row.
    if (defect.Kind == "starter_unspawned")
        return std::ranges::any_of(GetQuestStarters(defect.QuestId), [](uint32 entry) { return BotWorldIndex::Creature(entry).Spawns != 0; })
            || std::ranges::any_of(GetQuestStarterGameObjects(defect.QuestId), [](uint32 entry) { return BotWorldIndex::GameObject(entry).Spawns != 0; });
    if (defect.Kind == "ender_unspawned")
    {
        for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(defect.QuestId))
            if (BotWorldIndex::Creature(entry).Spawns)
                return true;
        for (auto const& [quest, entry] : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(defect.QuestId))
            if (BotWorldIndex::GameObject(entry).Spawns)
                return true;
    }
    return false;
}

static StartupQuery<CharacterDatabaseConnection> GuideStepDefectQuery(CharacterDatabase, 30,
    "SELECT d.ref_id, d.kind, d.quest_id AS row_quest, d.entry, d.src_line, d.detail, s.id AS step_id, s.guide, "
    "s.step_order, s.quest_id AS step_quest "
    "FROM bot_guide_step_defect d LEFT JOIN bot_guide_step s ON s.id = d.ref_id "
    "WHERE d.owner = 'guide' AND d.kind IN ('quest_missing', 'no_starter', 'no_ender', 'starter_unspawned', 'ender_unspawned') "
    "ORDER BY d.ref_id, d.kind");

void BotGuideMgr::LoadStepDefects(std::vector<QuestStepRef> const& questSteps)
{
    // The compiler's dead guide targets (tools/tc-probe, imported by import-routes.sh from the same build as
    // bot_guide_step). The step each row names is joined in, so the stale-row guard sees the step's own quest,
    // guide and order: a row whose ref_id now names another step (or none) came from another build and is dropped.
    uint32 accepted = 0;
    uint32 stale = 0;
    uint32 contradicted = 0;
    if (QueryResult result = GuideStepDefectQuery.Get())
    {
        do
        {
            Field* f = result->Fetch();
            BotGuideStepDefect defect;
            defect.Kind = f[1].GetString();
            defect.QuestId = f[2].IsNull() ? 0u : f[2].GetUInt32();
            defect.Entry = f[3].IsNull() ? 0u : f[3].GetUInt32();
            defect.SrcLine = f[4].GetString();
            defect.Detail = f[5].GetString();

            bool const stepFound = !f[6].IsNull();
            if (!BotGuideDefectRowMatchesStep(defect.SrcLine, defect.QuestId, stepFound,
                    stepFound ? f[7].GetStringView() : std::string_view(), stepFound ? f[8].GetUInt32() : 0u,
                    !stepFound || f[9].IsNull() ? 0u : f[9].GetUInt32()))
            {
                ++stale;
                continue;
            }

            // The rows are the compiler's reading of a world-DB snapshot; a giver or quest the world loaded
            // since (a later sql/updates file) contradicts the row, and the step it would skip is live again.
            if (DefectContradictedByLoadedWorld(defect))
            {
                ++contradicted;
                continue;
            }

            _stepDefects[f[0].GetUInt32()].push_back(std::move(defect));
            ++accepted;
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", "BotGuideMgr: loaded {} dead guide steps ({} rejected as stale, {} contradicted by the loaded world data)",
        accepted, stale, contradicted);

    // The dead share per guide. A quest is dead when any of its steps in the guide has an accepted row.
    _guideDeadShare.clear();
    if (!questSteps.empty())
    {
        std::unordered_map<std::string_view, std::unordered_map<uint32, bool>> quests;
        for (QuestStepRef const& step : questSteps)
        {
            bool& dead = quests[step.Guide][step.QuestId];
            if (_stepDefects.count(step.StepId))
                dead = true;
        }

        for (auto const& [guide, byQuest] : quests)
        {
            uint32 deadQuests = 0;
            for (auto const& [questId, dead] : byQuest)
                deadQuests += dead ? 1u : 0u;
            _guideDeadShare[std::string(guide)] = { uint32(byQuest.size()), deadQuests };
        }
    }
    uint32 deadGuides = 0;
    for (auto const& [guide, counts] : _guideDeadShare)
        if (counts.first && double(counts.second) / double(counts.first) >= DEAD_SHARE_THRESHOLD)
            ++deadGuides;
    BotEvent("Debug", "startup", "guide_dead_share").By("framework").UInt("guides", uint32(_guideDeadShare.size())).UInt("dead_guides", deadGuides)
        .UInt("threshold_permille", uint32(DEAD_SHARE_THRESHOLD * 1000.0 + 0.5)).UInt("stale_rejected", stale).Emit();
    TC_LOG_INFO("server.loading", "BotGuideMgr: {} of {} guides are at or above the dead share threshold {} ({} rejected rows)", deadGuides, _guideDeadShare.size(), DEAD_SHARE_THRESHOLD, stale);
}

bool BotGuideMgr::IsGuideDead(std::string const& key, uint32* quests, uint32* dead) const
{
    auto const itr = _guideDeadShare.find(key);
    uint32 const q = itr == _guideDeadShare.end() ? 0u : itr->second.first;
    uint32 const d = itr == _guideDeadShare.end() ? 0u : itr->second.second;
    if (quests)
        *quests = q;
    if (dead)
        *dead = d;
    return q && double(d) / double(q) >= DEAD_SHARE_THRESHOLD;
}

std::vector<BotGuideStepDefect> const* BotGuideMgr::GetStepDefects(uint32 stepId) const
{
    auto const itr = _stepDefects.find(stepId);
    return itr == _stepDefects.end() ? nullptr : &itr->second;
}

std::vector<BotGuideHuntPoint> const* BotGuideMgr::GetHuntPoints(uint32 stepId) const
{
    auto const itr = _huntPoints.find(stepId);
    return itr == _huntPoints.end() ? nullptr : &itr->second;
}

BotGuideRoute const* BotGuideMgr::GetDungeonRoute(uint32 instanceMap, uint8 faction, uint32 raidFinderWing)
{
    if (!instanceMap)
        return nullptr;

    // A raid finder instance of a map with wing guides takes its own wing's guide or none; any other instance takes
    // the map's own guide (wing 0).
    uint32 const wing = raidFinderWing && _wingGuideMaps.count(instanceMap) ? raidFinderWing : 0;
    if (!wing && raidFinderWing && _wingGuideMaps.count(instanceMap))
        return nullptr;

    std::lock_guard<std::recursive_mutex> lock(_cacheMutex);
    auto cached = _dungeonRouteIndex.find({ instanceMap, faction, wing });
    if (cached != _dungeonRouteIndex.end())
    {
        BotGuideRoute const& route = _dungeonRoutes[cached->second];
        return route.Steps.empty() ? nullptr : &route;
    }

    auto key = _dungeonGuideKeys.find({ instanceMap, wing });
    if (key == _dungeonGuideKeys.end())
    {
        if (wing)
            BotEvent("Guide", "route", "dungeon_loaded").Str("result", "empty").Str("reason", "no_wing_guide").UInt("map", instanceMap)
                .UInt("lfg_dungeon", wing).UInt("faction", faction).Emit();
        return nullptr;
    }

    // Loaded through the same loader a leveling route uses. A dungeon guide whose Alliance and Horde
    // bodies differ compiles one copy per faction (identical bodies stay `Both`), and the two copies share one
    // step_order space, so the party's faction is loaded with the `Both` rows and the cache is per (map, faction).
    //
    // Cache the *miss* too (an empty route) so a map whose guide has no imported
    // steps is not re-queried every tick: `_dungeonRouteIndex` is the cache, and a
    // guide with no steps is remembered as an empty route.
    BotGuideRoute route;
    route.Source = key->second.Source;
    route.Key = key->second.Guide;
    route.MapId = instanceMap;
    route.Faction = faction;
    LoadRouteSteps(route, faction);

    // Each order's `path` waypoints, from the order's first row that carries them (the compiler puts them
    // on the step's first located non-tip row), as located `goto` rows of their own.
    uint32 pathPoints = 0;
    for (BotGuideStep const& step : route.Steps)
    {
        auto const rows = _stepPaths.find(step.StepId);
        if (rows == _stepPaths.end() || route.Paths.count(step.Order))
            continue;
        std::vector<BotGuideStep>& points = route.Paths[step.Order];
        for (BotGuidePathRow const& row : rows->second)
        {
            BotGuideStep point;
            point.StepId = step.StepId;
            point.Order = step.Order;
            point.Action = BotGuideAction::Goto;
            point.Faction = step.Faction;
            point.InstanceMap = row.MapId;
            point.HasMapId = true;
            point.MapId = row.MapId;
            point.HasWorldCoordinate = true;
            point.WorldX = row.X;
            point.WorldY = row.Y;
            point.LocSource = BotGuideLocSource::Zone;
            point.LocUiMap = row.LocUiMap;
            point.GuideText = Trinity::StringFormat("path waypoint {}", row.Idx);
            points.push_back(std::move(point));
            ++pathPoints;
        }
    }

    std::size_t const index = _dungeonRoutes.size();
    _dungeonRoutes.push_back(std::move(route));
    _dungeonRouteIndex.emplace(std::make_tuple(instanceMap, faction, wing), index);

    BotGuideRoute const& loaded = _dungeonRoutes[index];
    if (loaded.Steps.empty())
    {
        BotEvent("Guide", "route", "dungeon_loaded").Str("result", "empty").Str("reason", "no_steps").Str("guide", key->second.Guide)
            .UInt("map", instanceMap).UInt("faction", faction).Emit();
        return nullptr;
    }

    uint32 bosses = 0;
    uint32 tips = 0;
    uint32 bothRows = 0;
    uint32 factionRows = 0;
    uint32 otherRows = 0;
    for (BotGuideStep const& step : loaded.Steps)
    {
        if (step.Action == BotGuideAction::Kill)
            ++bosses;
        else if (step.Action == BotGuideAction::Tip)
            ++tips;
        if (!step.Faction)
            ++bothRows;
        else if (step.Faction == faction)
            ++factionRows;
        else
            ++otherRows;
    }

    // The rows per copy - `other_faction_rows` is 0 unless the guide was loaded with faction 0.
    BotEvent("Guide", "route", "dungeon_loaded").Str("result", "loaded").UInt("map", instanceMap).UInt("lfg_dungeon", wing).Str("guide", loaded.Key)
        .Str("source", loaded.Source).UInt("faction", faction).UInt("steps", uint32(loaded.Steps.size())).UInt("kill_steps", bosses)
        .UInt("tips", tips).UInt("both_rows", bothRows).UInt("faction_rows", factionRows).UInt("other_faction_rows", otherRows)
        .UInt("path_steps", uint32(loaded.Paths.size())).UInt("path_points", pathPoints).Emit();
    TC_LOG_INFO("server.loading", "BotGuideMgr: dungeon guide '{}' ({}) map {} raid finder wing {} faction {}: {} steps ({} Both, {} faction, {} other faction), {} path waypoints in {} steps",
        loaded.Key, loaded.Source, instanceMap, wing, faction, loaded.Steps.size(), bothRows, factionRows, otherRows, pathPoints, loaded.Paths.size());

    return &loaded;
}

std::vector<BotInstanceRoutePoint> const* BotGuideMgr::GetInstanceRoute(uint32 instanceMap) const
{
    auto const itr = _instanceRoutes.find(instanceMap);
    return itr == _instanceRoutes.end() ? nullptr : &itr->second;
}

namespace
{
    /// The map \a mapId's creatures stand on: the parent of a cosmetic copy without a creature spawn (Arathi Highlands 3,
    /// 2796, is a copy of the Eastern Kingdoms in the same coordinates), else \a mapId itself.
    uint32 PopulatedMapOf(uint32 mapId)
    {
        static std::unordered_set<uint32> const populated = []
        {
            std::unordered_set<uint32> maps;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                maps.insert(data.mapId);
            return maps;
        }();
        MapEntry const* const entry = sMapStore.LookupEntry(mapId);
        if (!entry || entry->CosmeticParentMapID < 0 || populated.contains(mapId))
            return mapId;
        return uint32(entry->CosmeticParentMapID);
    }
}

void BotGuideMgr::LoadRouteSteps(BotGuideRoute& route, uint8 faction)
{
    CharacterDatabasePreparedStatement* stepStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_STEPS);
    stepStmt->setString(0, route.Source);
    stepStmt->setString(1, route.Key);
    std::string const factionName = (faction == 2) ? "Horde" : "Alliance";
    stepStmt->setUInt8(2, faction);
    stepStmt->setString(3, factionName);

    if (PreparedQueryResult stepResult = CharacterDatabase.Query(stepStmt))
    {
        do
        {
            Field* f = stepResult->Fetch();

            BotGuideStep step;
            step.Order          = f[0].GetUInt32();
            step.Action         = ParseGuideAction(f[1].GetString());
            step.QuestId        = f[2].IsNull() ? 0u : f[2].GetUInt32();
            step.ObjectiveIndex = f[3].IsNull() ? -1 : f[3].GetInt32();
            step.NpcId          = f[4].IsNull() ? 0u : f[4].GetUInt32();
            step.NpcName        = f[5].IsNull() ? std::string() : f[5].GetString();
            std::string frame   = f[6].IsNull() ? std::string() : f[6].GetString();
            std::string coord   = f[7].IsNull() ? std::string() : f[7].GetString();
            step.X              = f[8].IsNull() ? 0.0f : f[8].GetFloat();
            step.Y              = f[9].IsNull() ? 0.0f : f[9].GetFloat();
            step.ItemId         = f[10].IsNull() ? 0u : f[10].GetUInt32();
            step.NoWalk         = !f[11].IsNull() && f[11].GetUInt8() != 0;
            step.GameObjectId   = f[12].IsNull() ? 0u : f[12].GetUInt32();

            // The dungeon half: the instance map, the floor, the world coordinate
            // the compiler resolved, and - for a `tip` step - the role and text.
            step.InstanceMap    = f[13].IsNull() ? 0u : f[13].GetUInt32();
            step.Floor          = f[14].IsNull() ? -1 : f[14].GetInt32();
            if (!f[15].IsNull() && !f[16].IsNull())
            {
                step.HasWorldCoordinate = true;
                step.WorldX = f[15].GetFloat();
                step.WorldY = f[16].GetFloat();
            }
            step.ArriveRadius    = f[17].IsNull() ? 0.0f : f[17].GetFloat();
            step.Role            = f[18].IsNull() ? std::string() : f[18].GetString();
            step.Tip             = f[19].IsNull() ? std::string() : f[19].GetString();
            step.OutcomeId       = f[20].IsNull() ? 0u : f[20].GetUInt32();
            step.GuideText       = f[21].IsNull() ? std::string() : f[21].GetString();
            step.InVehicle       = !f[22].IsNull() && f[22].GetUInt8() != 0;
            step.StepId          = f[23].GetUInt32();
            if (!f[24].IsNull())
            {
                step.HasMapId = true;
                step.MapId = PopulatedMapOf(f[24].GetUInt32());
            }
            step.AreaId          = f[25].IsNull() ? 0u : f[25].GetUInt32();
            step.LocSource       = ParseLocSource(f[26].IsNull() ? std::string() : f[26].GetString());
            step.Sticky          = !f[27].IsNull() && f[27].GetUInt8() != 0;
            step.LocUiMap        = f[28].IsNull() ? 0u : f[28].GetUInt32();
            // The copy's UiMap has no floor on the parent map.
            if (step.HasMapId && step.MapId != f[24].GetUInt32())
                step.LocUiMap = 0;
            step.NoTravel        = !f[29].IsNull() && f[29].GetUInt8() != 0;
            step.TravelCfg       = f[30].IsNull() ? std::string() : f[30].GetString();
            step.DingLevel       = f[34].IsNull() ? 0u : uint32(f[34].GetUInt16());
            step.RespawnS        = (f[35].IsNull() || f[35].GetInt32() < 0) ? 0u : uint32(f[35].GetInt32());
            step.Bound           = !f[36].IsNull() && f[36].GetUInt8() != 0;
            step.AcceptOr        = !f[44].IsNull() && f[44].GetUInt8() != 0;
            step.SpellId         = f[45].IsNull() ? 0u : f[45].GetUInt32();
            step.PetAction       = f[47].IsNull() ? 0u : uint32(f[47].GetUInt8());
            step.GossipOptionId  = f[48].IsNull() ? 0 : f[48].GetInt32();        // Zygor's `|gossip N`
            step.ItemCount      = f[50].IsNull() ? 0u : f[50].GetUInt32();
            step.ForceWalk       = !f[49].IsNull() && f[49].GetUInt8() != 0;     // Zygor's `|walk`
            if (!f[53].IsNull())
                step.WorldZ = f[53].GetFloat();
            step.GossipOptionText = f[52].IsNull() ? std::string() : f[52].GetString();  // Zygor's `Select _"<text>"_`
            // The copy the row belongs to (a dungeon guide carries one per faction where they differ).
            if (!f[51].IsNull())
            {
                std::string_view const rowFaction = f[51].GetStringView();
                step.Faction = rowFaction == "Alliance" ? 1 : rowFaction == "Horde" ? 2 : 0;
            }
            // Every id of a multi-id target line (`29565,29567`); NULL = the single NpcId/GameObjectId.
            if (!f[46].IsNull())
                for (std::string_view token : Trinity::Tokenize(f[46].GetStringView(), ',', false))
                    if (Optional<uint32> id = Trinity::StringTo<uint32>(token); id && *id)
                        if (std::find(step.TargetIds.begin(), step.TargetIds.end(), *id) == step.TargetIds.end())
                            step.TargetIds.push_back(*id);
            // The later steps this step's Zygor `stickystart` windows name (`17,21`).
            if (!f[37].IsNull())
                for (std::string_view token : Trinity::Tokenize(f[37].GetStringView(), ',', false))
                    if (Optional<uint32> order = Trinity::StringTo<uint32>(token))
                        step.StickyOrders.push_back(*order);
            // The scripted event the compiler resolved for this step (all NULL outside its scope).
            if (!f[38].IsNull() && !f[39].IsNull())
            {
                std::string_view trig = f[38].GetStringView();
                step.EventTrigger = trig == "use" ? BotGuideEventTrigger::Use
                    : trig == "areatrigger" ? BotGuideEventTrigger::AreaTrigger
                    : trig == "talk" ? BotGuideEventTrigger::Talk
                    : trig == "click" ? BotGuideEventTrigger::Click
                    : trig == "at_spawn" ? BotGuideEventTrigger::AtSpawn : BotGuideEventTrigger::None;
                step.EventTriggerId = f[39].GetUInt32();
                step.EventHoldMs  = f[40].IsNull() ? 0u : f[40].GetUInt32();
                step.EventHoldSrc = f[41].IsNull() ? std::string() : f[41].GetString();
                std::string_view end = f[42].IsNull() ? std::string_view() : f[42].GetStringView();
                step.EventEnd = end == "vehicle_exit" ? BotGuideEventEnd::VehicleExit
                    : end == "targets_attackable" ? BotGuideEventEnd::TargetsAttackable
                    : end == "credit" ? BotGuideEventEnd::Credit : BotGuideEventEnd::None;
                step.EventRef = f[43].IsNull() ? std::string() : f[43].GetString();
            }

            // The step's |only / |complete conditions are bot_condition rows (owner 'guide') named by
            // only_cond / complete_cond; |future is the column. Same in-memory shape as before (step.Conditions).
            auto addCond = [&step](Field const& idField, BotGuideStepCondition::Role role)
            {
                if (idField.IsNull())
                    return;
                BotConditionRows const* rows = FindBotCondition(BotConditionOwner::Guide, idField.GetUInt32());
                if (!rows)
                {
                    BotEvent("Guide", "route", "loaded").Str("result", "refused").Str("reason", "condition_without_rows").UInt("step_id", step.StepId)
                        .Str("role", role == BotGuideStepCondition::Role::Only ? "only" : "complete").UInt("cond", idField.GetUInt32()).Emit();
                    return;
                }
                for (BotGuideStepCondition cond : *rows)
                {
                    cond.StepRole = role;
                    step.Conditions.push_back(std::move(cond));
                }
                if (role == BotGuideStepCondition::Role::Only)
                    step.HasOnly = true;
                else if (role == BotGuideStepCondition::Role::Complete)
                    step.HasComplete = true;
            };
            addCond(f[31], BotGuideStepCondition::Role::Only);
            addCond(f[32], BotGuideStepCondition::Role::Complete);
            if (!f[33].IsNull() && f[33].GetUInt8() != 0)
            {
                BotGuideStepCondition fut;
                fut.StepRole = BotGuideStepCondition::Role::Future;
                fut.Kind = "future";
                fut.KindId = BotGuideCondKind::Future;
                step.Conditions.push_back(std::move(fut));
                step.HasFuture = true;
            }
            step.AreaQuest = step.QuestId && _areaTaskQuests.contains(step.QuestId);

            // What this step's content is levelled for, from the client's own
            // `ContentTuning` data (the quest's tuning, or - for a kill/collect
            // step, exactly the rows the guide-content index uses - its creature
            // target's). A `talk`/`goto` NPC carries no content of its own (a
            // citizen's 1..30 band, a portal's 80 would drag a whole guide's
            // content level with them), so those steps stay unresolved.
            uint32 const creatureNpc = (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
                || step.Action == BotGuideAction::Collect) ? step.NpcId : 0u;
            ResolveStepContentLevels(step.QuestId, creatureNpc, step.ContentMinLevel, step.ContentMaxLevel);

            if (StringEqualI(frame, "zone"))
            {
                step.CoordFrame = BotGuideCoordFrame::Zone;
                step.ZoneName = coord;
            }
            else if (StringEqualI(frame, "uimap"))
            {
                step.CoordFrame = BotGuideCoordFrame::UiMap;
                step.UiMapId = uint32(strtoul(coord.c_str(), nullptr, 10));
            }

            route.Steps.push_back(std::move(step));
        } while (stepResult->NextRow());

        // Ahead of every pass below that reads row positions.
        if (uint32 const moved = OrderObjectivesBeforeTurnIns(route.Steps))
            BotEvent("Guide", "route", "loaded").Str("result", "reordered").Str("guide", route.Key).Str("source", route.Source)
                .UInt("rows", moved).Emit();
        if (uint32 const added = AddBoundKillRowsForCompletePairs(route.Steps, _areaTaskQuests))
            BotEvent("Guide", "route", "loaded").Str("result", "objective_rows_added").Str("guide", route.Key)
                .Str("source", route.Source).UInt("rows", added).Emit();

        // The guide's own content band: the earliest and latest level its steps'
        // content is tuned for. Selection reads this (or the pre-built index with
        // the same numbers) to keep a guide whose content starts above the bot
        // from winning, and a resume reads it to leave such a guide for later.
        for (BotGuideStep const& step : route.Steps)
        {
            if (!step.ContentMinLevel)
                continue;

            if (!route.ContentMinLevel)
            {
                route.ContentMinLevel = step.ContentMinLevel;
                route.ContentMaxLevel = step.ContentMaxLevel;
                continue;
            }

            route.ContentMinLevel = std::min(route.ContentMinLevel, step.ContentMinLevel);
            route.ContentMaxLevel = std::max(route.ContentMaxLevel, step.ContentMaxLevel);
        }

        // An `|or` accept group - every accept row of one Zygor step marked accept_or - knows
        // the group's other quests (IsStepSatisfied, DoAccept).
        for (BotGuideStep& step : route.Steps)
        {
            if (!step.AcceptOr || step.Action != BotGuideAction::Accept || !step.QuestId)
                continue;
            for (BotGuideStep const& other : route.Steps)
                if (&other != &step && other.Order == step.Order && other.AcceptOr
                    && other.Action == BotGuideAction::Accept && other.QuestId && other.QuestId != step.QuestId)
                    step.OrQuests.push_back(other.QuestId);
        }

        // A `click` row knows the items the later rows of its Zygor step collect or use (StepLaterItemObjectiveFull).
        for (size_t i = 0; i < route.Steps.size(); ++i)
        {
            BotGuideStep& step = route.Steps[i];
            if (step.Action != BotGuideAction::Click)
                continue;
            for (size_t j = i + 1; j < route.Steps.size() && route.Steps[j].Order == step.Order; ++j)
                if (uint32 itemId = route.Steps[j].ItemId)
                    step.LaterItemIds.push_back(itemId);
        }

        // A `talk` row whose NPC sells its item objective for gold is a purchase.
        for (BotGuideStep& step : route.Steps)
        {
            if (step.Action != BotGuideAction::Talk || !step.NpcId || !step.QuestId || step.ObjectiveIndex < 1 || step.ItemId)
                continue;
            Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
            QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            VendorItemData const* const sold = sObjectMgr->GetNpcVendorItemList(step.NpcId);
            if (!own || own->Type != QUEST_OBJECTIVE_ITEM || own->ObjectID <= 0 || !sold
                || std::ranges::none_of(sold->m_items, [own](VendorItem const& item)
                {
                    return item.Type == ITEM_VENDOR_TYPE_ITEM && item.item == uint32(own->ObjectID) && !item.ExtendedCost;
                }))
                continue;
            step.Action = BotGuideAction::Buy;
            step.ItemId = uint32(own->ObjectID);
        }

        for (BotGuideStep& step : route.Steps)
        {
            if (!step.Bound || step.Action != BotGuideAction::Kill || !step.QuestId || step.ObjectiveIndex < 1)
                continue;
            if (std::ranges::none_of(route.Steps, [&step](BotGuideStep const& other)
                {
                    return other.Order == step.Order && other.QuestId == step.QuestId && other.ObjectiveIndex == step.ObjectiveIndex
                        && ((other.Action == BotGuideAction::Click && other.GameObjectId)
                            || (other.Action == BotGuideAction::Collect && other.ItemId));
                }))
                continue;
            Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
            QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            if (!own || own->Type != QUEST_OBJECTIVE_ITEM || own->ObjectID <= 0
                || !BotQuestDetail::GetItemSourceCreatures(uint32(own->ObjectID)).empty())
                continue;
            step.KillGivesNoItem = std::ranges::any_of(BotQuestDetail::GetItemSourceGameObjects(uint32(own->ObjectID)),
                [](uint32 entry) { return BotQuestDetail::GetPhasedSpawnInfo("gameobject", entry).Spawns != 0; });
        }

        // A row's creature that its own SmartAI despawns with a respawn time comes back after that, not after its spawn's.
        constexpr uint32 SCRIPT_RESPAWN_MAX_S = 300;
        for (BotGuideStep& step : route.Steps)
        {
            if (!step.Bound)
                continue;
            for (uint32 const entry : step.NpcEntries())
            {
                CreatureTemplate const* const creature = sObjectMgr->GetCreatureTemplate(entry);
                if (!creature || creature->AIName != "SmartAI")
                    continue;
                for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
                    if (holder.GetActionType() == SMART_ACTION_FORCE_DESPAWN && holder.GetTargetType() == SMART_TARGET_SELF
                        && holder.action.forceDespawn.forceRespawnTimer <= SCRIPT_RESPAWN_MAX_S)
                        step.RespawnS = std::max(step.RespawnS, holder.action.forceDespawn.forceRespawnTimer);
            }
        }

        // A bound kill row whose creature has one spawn waits for that spawn's respawn.
        constexpr uint32 SINGLE_SPAWN_RESPAWN_MAX_S = 600;
        for (BotGuideStep& step : route.Steps)
        {
            if (!step.Bound || step.Action != BotGuideAction::Kill || step.RespawnS)
                continue;
            std::vector<uint32> const entries = step.NpcEntries();
            if (entries.size() != 1)
                continue;
            auto const& spawns = BotSpawnIndex::Creatures().Of(entries.front());
            if (spawns.size() != 1)
                continue;
            if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawns.front().SpawnId);
                data && data->spawntimesecs > 0 && uint32(data->spawntimesecs) <= SINGLE_SPAWN_RESPAWN_MAX_S)
                step.RespawnS = uint32(data->spawntimesecs);
        }

        // A kill row whose creatures have one or two spawns in all: another player's kill leaves nothing to hunt until one is back.
        constexpr uint32 LONE_RESPAWN_MAX_S = 600;
        constexpr size_t LONE_SPAWNS_MAX = 2;
        for (BotGuideStep& step : route.Steps)
        {
            if (step.Action != BotGuideAction::Kill || !step.QuestId)
                continue;
            size_t spawned = 0;
            uint32 respawnS = 0;
            for (uint32 const entry : step.NpcEntries())
            {
                auto const& spawns = BotSpawnIndex::Creatures().Of(entry);
                spawned += spawns.size();
                if (spawned > LONE_SPAWNS_MAX)
                    break;
                for (auto const& spawn : spawns)
                    if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawn.SpawnId); data && data->spawntimesecs > 0)
                        respawnS = std::max(respawnS, uint32(data->spawntimesecs));
            }
            if (spawned && spawned <= LONE_SPAWNS_MAX && respawnS <= LONE_RESPAWN_MAX_S)
                step.LoneRespawnS = respawnS;
        }

        // The bound rows of one objective take turns on one budget: a use or click row beside a kill row has the kill row's.
        for (BotGuideStep& step : route.Steps)
        {
            if (!step.Bound || !step.QuestId || step.Action == BotGuideAction::Kill)
                continue;
            for (BotGuideStep const& other : route.Steps)
                if (other.Bound && other.Action == BotGuideAction::Kill && other.Order == step.Order && other.QuestId == step.QuestId
                    && other.ObjectiveIndex == step.ObjectiveIndex)
                {
                    step.KillRowBeside = true;
                    step.RespawnS = std::max(step.RespawnS, other.RespawnS);
                }
        }

        LoadRouteJumps(route);

        // The guide's map: the most frequent map_id among the steps. A canonical guide
        // carries a few capital-city legs (Stormwind / Orgrimmar) among hundreds of zone
        // steps, so the majority is what identifies the continent.
        std::map<uint32, uint32> mapCounts;
        for (BotGuideStep const& step : route.Steps)
            if (step.HasMapId)
                ++mapCounts[step.MapId];

        uint32 bestCount = 0;
        for (auto const& [mapId, count] : mapCounts)
            if (count > bestCount)
            {
                bestCount = count;
                route.MapId = mapId;
            }

        // The guide's start map: the first located step's map (StepTargetMap's notion of located).
        for (BotGuideStep const& step : route.Steps)
            if (step.HasCoordinate() && step.HasMapId)
            {
                route.StartMapId = step.MapId;
                break;
            }
    }
    else
    {
        BotEvent("Guide", "route", "loaded").Str("result", "empty").Str("reason", "no_steps").Str("guide", route.Key).Str("source", route.Source).Emit();
    }
}

void BotGuideMgr::LoadRouteJumps(BotGuideRoute& route)
{
    // The guide's `|next` jumps (`bot_guide_step_jump`), keyed by the host row's Zygor step.
    if (route.Steps.empty())
        return;
    std::unordered_map<uint32, uint32> orderOfId;
    uint32 minId = UINT32_MAX, maxId = 0;
    for (BotGuideStep const& step : route.Steps)
    {
        orderOfId.emplace(step.StepId, step.Order);
        minId = std::min(minId, step.StepId);
        maxId = std::max(maxId, step.StepId);
    }
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT step_id, ord, on_complete, cond_id, target_order, target_guide, label FROM bot_guide_step_jump "
        "WHERE step_id BETWEEN {} AND {} ORDER BY step_id, ord", minId, maxId);
    if (!result)
        return;
    uint32 loaded = 0;
    do
    {
        Field* f = result->Fetch();
        auto itr = orderOfId.find(f[0].GetUInt32());
        if (itr == orderOfId.end())
            continue;                                   // another guide's (or the other faction's) row
        BotGuideStepJump jump;
        jump.Ord = f[1].GetUInt8();
        jump.OnComplete = f[2].GetUInt8() != 0;
        jump.CondId = f[3].IsNull() ? 0u : f[3].GetUInt32();
        if (jump.CondId)
        {
            BotConditionRows const* rows = FindBotCondition(BotConditionOwner::Guide, jump.CondId);
            if (!rows)
            {
                BotEvent("Guide", "route", "loaded").Str("result", "jump_dropped").Str("reason", "condition_without_rows").Str("guide", route.Key)
                    .UInt("jump_row", f[0].GetUInt32()).UInt("ord", jump.Ord).UInt("cond", jump.CondId).Emit();
                continue;
            }
            jump.Cond = *rows;
        }
        jump.HasTargetOrder = !f[4].IsNull();
        jump.TargetOrder = jump.HasTargetOrder ? f[4].GetUInt32() : 0u;
        jump.TargetGuide = f[5].IsNull() ? std::string() : f[5].GetString();
        jump.Label = f[6].IsNull() ? std::string() : f[6].GetString();
        if (!jump.HasTargetOrder && jump.TargetGuide.empty())
            continue;
        route.Jumps[itr->second].push_back(std::move(jump));
        ++loaded;
    } while (result->NextRow());
    if (loaded)
        BotEvent("Guide", "route", "loaded").Str("result", "jumps").Str("guide", route.Key).UInt("jumps", loaded)
            .UInt("steps", uint32(route.Jumps.size())).Emit();
}

BotGuideRoute const* BotGuideMgr::LoadRoute(std::string const& source, std::string const& key, uint8 faction)
{
    BotPerf::Scope const perfLookup(BotPerf::Id::QuestRouteLookup);
    if (key.empty())
        return nullptr;

    // One route per (source, key, faction): both factions' copies of a zone can share a
    // key, and each copy carries its own step order (see `FactionOf`).
    RouteKeyView const cacheKey{ source, key, faction };

    // First loads arrive from several map-update threads at boot.
    std::lock_guard<std::recursive_mutex> lock(_cacheMutex);

    auto itr = _routeIndex.find(cacheKey);
    if (itr != _routeIndex.end())
        return &_routes[itr->second];

    BotGuideRoute route;
    route.Source = source;
    route.Key = key;

    {
        BotPerf::Scope const perfScope(BotPerf::Id::RouteLoad);
        LoadRouteSteps(route, faction);
    }
    if (route.Steps.empty())
        return nullptr;

    std::size_t const index = _routes.size();
    _routeIndex.emplace(RouteKey{ source, key, faction }, index);
    _routes.push_back(std::move(route));

    uint32 const boundRows = uint32(std::count_if(_routes[index].Steps.begin(), _routes[index].Steps.end(),
        [](BotGuideStep const& s) { return s.Bound; }));
    BotEvent("Guide", "route", "loaded").Str("result", "loaded").Str("guide", key).Str("source", source)
        .UInt("steps", uint32(_routes[index].Steps.size())).UInt("bound", boundRows)
        .Str("faction", faction == 0 ? "both" : faction == 1 ? "Alliance" : "Horde").Emit();
    return &_routes[index];
}

uint32 BotGuideMgr::StartMapFor(Player* bot, BotGuideRoute const& route)
{
    for (BotGuideStep const& step : route.Steps)
        if (step.HasCoordinate() && step.HasMapId
            && (!step.HasOnly || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr)))
            return step.MapId;
    return route.StartMapId;
}

std::string BotGuideMgr::HousingSkipSuccessor(Player const* bot) const
{
    if (BotGuideSource(bot) != "rxp")
        return {};
    return bot->GetTeam() == ALLIANCE ? "RestedXP Speed Leveling\\ba) DF Alliance Intro Midnight (A)"
        : "RestedXP Speed Leveling\\bq) DF Horde Intro Midnight (H)";
}

BotGuideRoute const* BotGuideMgr::GetNextRouteRaw(std::string const& currentKey, uint8 faction)
{
    auto itr = _nextGuide.find(currentKey);
    if (itr == _nextGuide.end() || itr->second.empty())
        return nullptr;

    return LoadRouteByKey(itr->second, faction);
}

BotGuideRoute const* BotGuideMgr::GetNextRoute(Player* bot, std::string const& currentKey,
    std::vector<std::string> const* exclude, std::string const* jumpTarget)
{
    // A bot that can enter a timeline and holds none picks one first: the successor (an Exile's Reach finisher's
    // Dragonflight intro, a Classic zone guide) is content of the timeline it has not chosen yet.
    if (bot && currentKey != CHROMIE_TIME_GUIDE_KEY)
        if (BotGuideRoute const* chromie = SelectChromieTimeChoice(bot, exclude, "next"))
            return chromie;

    BotGuideRoute const* next = jumpTarget ? LoadRouteByKey(*jumpTarget, FactionOf(bot))
        : GetNextRouteRaw(currentKey, FactionOf(bot));
    if (!next || !bot)
        return next;

    // A successor of another source than the bot's (a route resumed from before `Bot.Questing.GuideSource` changed)
    // is not followed: the bot reselects among its own source's guides.
    if (next->Source != BotGuideSource(bot))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_other_source")
            .Str("source", next->Source).Str("bot_source", BotGuideSource(bot)).UInt("level", bot->GetLevel()).Emit();
        if (BotGuideRoute const* own = SelectRoute(bot, exclude))
            if (own->Key != currentKey)
                return own;
        return nullptr;
    }

    // With `Bot.ChromieTime.Expansion` off a bot picks no timeline, so a starter's `next` into the Chromie Time guide
    // is not walked into: the bot reselects.
    if (next->Key == CHROMIE_TIME_GUIDE_KEY && !sBotMgr->GetChromieTimePolicyExpansion())
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chromie_time_policy_off")
            .UInt("level", bot->GetLevel()).Emit();
        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;
        return nullptr;
    }

    // A mostly-dead successor is refused only when a strict selection finds a non-dead guide
    // other than the one just finished; otherwise it is kept.
    if (uint32 quests = 0, dead = 0; IsGuideDead(next->Key, &quests, &dead))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_dead_share")
            .UInt("dead_quests", dead).UInt("quests", quests).UInt("share_permille", dead * 1000 / quests).UInt("level", bot->GetLevel()).Emit();
        if (BotGuideRoute const* alt = SelectRouteStrict(bot, exclude))
            if (alt->Key != currentKey)
                return alt;
        BotEvent("Guide", "selection", "kept").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_dead_share_no_alternative").Emit();
    }

    // A successor this bot itself keeps dying in (its own route history,
    // `BotQuestMgr::DeadlyRoutes`, passed in \a exclude) is left for later exactly
    // like an above-content one. No guide-wide ledger is read here: another bot's
    // deaths say nothing about this one.
    if (exclude && std::find(exclude->begin(), exclude->end(), next->Key) != exclude->end())
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_deadly").Emit();

        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;

        return nullptr;
    }

    // A successor whose opening accept the bot cannot take (a
    // prerequisite it lacks that the guide does not walk it through) would fail
    // `prereq_missing` on its first step.
    uint32 openingQuest = 0;
    if (uint32 const blocking = OpeningPrerequisiteBlock(bot, *next, &openingQuest))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_prereq_blocked").UInt("quest", openingQuest).UInt("prereq", blocking).Emit();

        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;

        return nullptr;
    }

    // A successor whose own `condition_valid` the bot fails is left for later like any refused guide.
    if (!GuideValidOrLog(bot, next->Key))
    {
        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;

        return nullptr;
    }

    // A chain successor this bot cannot walk - a class guide it is not that class
    // for, or a band it has left - is not walked into either, for the same reason it
    // is not selected: the chain is Zygor's zone order, and the order does not know
    // which class may follow it.
    std::string why;
    if (!GuideFitsBot(next->Key, bot->GetClass(), bot->GetLevel(), &why))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_not_a_route_for_bot").Str("detail", why).Emit();

        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;

        return nullptr;
    }

    // A chain successor whose content starts above the bot is not walked into:
    // the chain is Zygor's zone order, and it assumes a level the bot has not
    // reached. The successor is left for later and the bot takes the best route
    // that *is* open to it on its own map instead of following the chain into
    // content above its level.
    if (!next->ContentFitsLevel(bot->GetLevel()) || !next->OpeningFitsLevel(bot->GetLevel()))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_content_above_level").UInt("content_min", std::max(next->ContentMinLevel, next->OpeningMinLevel())).UInt("level", bot->GetLevel()).Emit();

        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
            if (onMap->Key != currentKey)
                return onMap;

        return nullptr;
    }

    // Zygor's `next` may point at a guide that starts on another continent (a
    // starter zone chains into the expansion it belongs to). The successor is
    // judged by the map of its first located step open to the bot (`StartMapFor`, the map it
    // walks first), not by the map most of its steps are on: a guide
    // that opens with a capital-city lead-in on the bot's own map is walked as is.
    // One that starts elsewhere is left here for a route on the bot's own map;
    // the caller (BotQuestMgr's route-end transition) takes it anyway when the
    // travel router reaches its map. Only when the bot's map has no other matching
    // guide is nullptr returned.
    uint32 const nextStartMap = StartMapFor(bot, *next);
    if (nextStartMap != BotGuideRoute::MAP_UNKNOWN && nextStartMap != bot->GetMapId())
    {
        if (BotGuideRoute const* onMap = SelectRoute(bot, exclude))
        {
            if (StartMapFor(bot, *onMap) == bot->GetMapId() && onMap->Key != currentKey)
            {
                BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_on_other_map").UInt("guide_map", nextStartMap).UInt("map", bot->GetMapId()).Str("followed", onMap->Key).Emit();
                return onMap;
            }
        }

        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", next->Key).Str("reason", "chain_successor_on_other_map_no_route").UInt("guide_map", nextStartMap).UInt("map", bot->GetMapId()).Emit();
        return nullptr;
    }

    return next;
}

BotGuideRoute const* BotGuideMgr::GetRouteByKey(std::string const& key, uint8 faction)
{
    return LoadRouteByKey(key, faction);
}

std::string const& BotGuideMgr::GuideSourceOf(std::string const& key) const
{
    static std::string const zygor = "zygor";
    auto const itr = _guideSource.find(key);
    return itr == _guideSource.end() ? zygor : itr->second;
}

std::string const& BotGuideMgr::BotGuideSource(Player const* bot) const
{
    static std::string const zygor = "zygor";
    static std::string const rxp = "rxp";
    switch (_guideSourceMode)
    {
        case GuideSourceMode::Rxp: return rxp;
        case GuideSourceMode::Mixed: return bot && (bot->GetGUID().GetCounter() & 1) ? rxp : zygor;
        default: return zygor;
    }
}

BotGuideStep const* BotGuideMgr::FindStepById(uint32 stepId, Player* bot)
{
    auto scan = [&]() -> BotGuideStep const*
    {
        std::lock_guard<std::recursive_mutex> lock(_cacheMutex);
        for (BotGuideRoute const& route : _routes)
            for (BotGuideStep const& step : route.Steps)
                if (step.StepId == stepId)
                    return &step;
        return nullptr;
    };

    if (BotGuideStep const* found = scan())
        return found;

    if (QueryResult r = BotPerf::Timed(BotPerf::Id::SyncFindStep, [&] { return CharacterDatabase.PQuery("SELECT source, guide FROM bot_guide_step WHERE id = {}", stepId); }))
    {
        Field* f = r->Fetch();
        LoadRoute(f[0].GetString(), f[1].GetString(), FactionOf(bot));
    }
    return scan();
}

uint8 BotGuideMgr::FactionOf(Player const* bot)
{
    if (!bot)
        return 0;

    return bot->GetTeam() == ALLIANCE ? 1 : 2;
}

BotGuideRoute const* BotGuideMgr::SelectChromieTimeChoice(Player* bot, std::vector<std::string> const* exclude, char const* from)
{
    if (!bot)
        return nullptr;

    // Zygor's Chromie Time guide is the zygor bots' timeline choice; a RestedXP guide carries its own Chromie step
    // (a `chromie_policy` row on its Chromie talk step).
    if (BotGuideSource(bot) != "zygor")
        return nullptr;

    int32 const policy = sBotMgr->GetChromieTimePolicyExpansion();
    uint8 const level = bot->GetLevel();
    if (!policy || bot->m_activePlayerData->UiChromieTimeExpansionID != 0
        || level < Player::ChromieTimeMinLevel || level >= Player::ChromieTimeMaxEntryLevel)
        return nullptr;

    // A bot that walked the guide and still holds no timeline (it found no Chromie, or her menu refused it) is not
    // handed it again on the same route-end pass.
    if (exclude && std::find(exclude->begin(), exclude->end(), CHROMIE_TIME_GUIDE_KEY) != exclude->end())
        return nullptr;

    // Chromie stands in a capital; a bot on a map no loaded travel edge leaves (the Death Knight starting
    // zone, map 609) cannot reach her, so the guide is not offered there: the chain on that map sends the bot out.
    if (!sBotRouter->MapHasExit(bot->GetMapId(), bot))
    {
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", CHROMIE_TIME_GUIDE_KEY).Str("reason", "map_has_no_exit")
            .Str("from", from).UInt("level", level).UInt("map", bot->GetMapId()).Emit();
        return nullptr;
    }

    BotGuideRoute const* route = LoadRoute("zygor", CHROMIE_TIME_GUIDE_KEY, FactionOf(bot));
    if (!route)
        return nullptr;

    BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).UInt("steps", uint32(route->Steps.size()))
        .Str("via", "chromie_time_choice").Str("from", from).Int("record", policy).UInt("level", level).UInt("map", bot->GetMapId()).Emit();
    return route;
}

BotGuideRoute const* BotGuideMgr::SelectRoute(Player* bot, std::vector<std::string> const* exclude)
{
    if (!bot)
        return nullptr;

    if (BotGuideRoute const* chromie = SelectChromieTimeChoice(bot, exclude, "select"))
        return chromie;

    if (BotGuideRoute const* classGuide = SelectExitlessMapClassGuide(bot, exclude))
        return classGuide;

    // Strict first; the exemption runs today's selection when only dead guides were open.
    bool deadRefused = false;
    if (BotGuideRoute const* route = SelectRouteMode(bot, exclude, true, &deadRefused))
        return route;
    if (!deadRefused)
        return nullptr;

    BotGuideRoute const* route = SelectRouteMode(bot, exclude, false, nullptr);
    if (route)
    {
        uint32 quests = 0, dead = 0;
        IsGuideDead(route->Key, &quests, &dead);
        BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).Str("via", "dead_share_exempt")
            .UInt("dead_quests", dead).UInt("quests", quests).UInt("level", bot->GetLevel()).Emit();
    }
    return route;
}

BotGuideRoute const* BotGuideMgr::SelectExitlessMapClassGuide(Player* bot, std::vector<std::string> const* exclude)
{
    // A bot on a map no loaded travel edge leaves (the Death Knight starting zone, map 609) that has
    // levelled past its class guide's band has no other route there: every other guide is on a map it cannot reach.
    // The class guide that starts on the bot's map, refused only for the bot's level above its band maximum, is its
    // route out. A bot on a map with an exit never takes this path.
    if (!bot || sBotRouter->MapHasExit(bot->GetMapId(), bot))
        return nullptr;

    uint8 const race = bot->GetRace();
    uint8 const botClass = bot->GetClass();
    uint16 const level = bot->GetLevel();
    uint32 const mapId = bot->GetMapId();
    uint8 const faction = FactionOf(bot);
    std::string const& source = BotGuideSource(bot);
    for (BotGuideCandidate const& candidate : _guideCandidates)
    {
        if (candidate.Kind != BotGuideKind::Zone || candidate.Source != source)
            continue;
        if ((candidate.Race && candidate.Race != race) || (candidate.Faction && candidate.Faction != faction))
            continue;
        uint8 const guideClass = GuideClass(candidate.Key) ? GuideClass(candidate.Key) : candidate.Class;
        if (guideClass != botClass)
            continue;
        if (exclude && std::find(exclude->begin(), exclude->end(), candidate.Key) != exclude->end())
            continue;
        auto const startItr = _guideStartMaps.find(candidate.Key);
        if (startItr == _guideStartMaps.end() || startItr->second != mapId)
            continue;
        bool aboveBandOnly = false;
        uint16 bandMax = 0;
        if (GuideFitsBot(candidate.Key, botClass, level, nullptr, &aboveBandOnly, &bandMax) || !aboveBandOnly)
            continue;
        if (!GuideValidOrLog(bot, candidate.Key))
            continue;
        BotGuideRoute const* route = LoadRoute(candidate.Source, candidate.Key, faction);
        if (!route)
            continue;
        BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).UInt("steps", uint32(route->Steps.size()))
            .Str("via", "exitless_map_class_guide").UInt("level", level).UInt("band_max", bandMax).UInt("map", mapId).Emit();
        return route;
    }
    return nullptr;
}

BotGuideRoute const* BotGuideMgr::SelectRouteStrict(Player* bot, std::vector<std::string> const* exclude)
{
    return SelectRouteMode(bot, exclude, true, nullptr);
}

BotGuideRoute const* BotGuideMgr::SelectRouteMode(Player* bot, std::vector<std::string> const* exclude, bool refuseDead, bool* deadRefused)
{
    if (!bot)
        return nullptr;

    // Zone guides first, at every level: a max-level bot still finishes unfinished
    // levelling content. Only a bot at the cap with no zone candidate left climbs
    // the max-level kinds.
    bool const atCap = bot->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    if (BotGuideRoute const* route = SelectRouteOfKind(bot, BotGuideKind::Zone, exclude, /*quiet=*/atCap, refuseDead, deadRefused))
        return route;

    if (!atCap)
        return nullptr;

    static constexpr std::array<std::pair<BotGuideKind, char const*>, 7> maxLevelKinds = {{
        { BotGuideKind::Daily,       "daily" },
        { BotGuideKind::Reputation,  "reputation" },
        { BotGuideKind::Side,        "side" },
        { BotGuideKind::Profession,  "profession" },
        { BotGuideKind::PetsMount,   "petsmount" },
        { BotGuideKind::Achievement, "achievement" },
        { BotGuideKind::Title,       "title" }
    }};
    for (auto const& [kind, name] : maxLevelKinds)
    {
        if (BotGuideRoute const* route = SelectRouteOfKind(bot, kind, exclude, /*quiet=*/true, refuseDead, deadRefused))
        {
            BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).Str("kind", name).Str("via", "max_level_kind").Emit();
            return route;
        }
        BotEvent("Guide", "selection", "none").Bot(bot).Str("kind", name).Str("reason", "max_level_kind_empty").Emit();
    }

    // Raiding is the last max-level kind and not a guide: the bot's goal becomes `Raiding` and the raid finder
    // (`BotLfgMgr::QueueRaids`) seats it. A strict pass that refused a dead guide is followed by the exemption
    // pass, and a strict probe (`SelectRouteStrict`, no \a deadRefused) is not the bot's selection: neither hands off.
    if (refuseDead && (!deadRefused || *deadRefused))
        return nullptr;
    HandOffToRaiding(bot);
    return nullptr;
}

void BotGuideMgr::HandOffToRaiding(Player* bot)
{
    // Only the quest controller's own selection hands off: a bot whose goal is not questing reaches the
    // selection only through an instance hold (`BotQuestMgr::HoldsRouteInInstance`), and an already raiding
    // bot was handed off when its goal changed.
    if (sBotMgr->GetBotGoal(bot) != BotGoal::Questing)
        return;

    if (!sBotConfig->Raid.Enabled)
    {
        bool firstTime = false;
        {
            std::lock_guard<std::mutex> lock(_raidingDisabledMutex);
            firstTime = _raidingDisabledLogged.insert(bot->GetGUID()).second;
        }
        if (firstTime)
            BotEvent("Guide", "selection", "none").Bot(bot).Str("kind", "raiding").Str("reason", "raiding_disabled")
                .UInt("level", bot->GetLevel()).Emit();
        return;
    }

    if (!sBotMgr->SetBotGoal(bot, BotGoal::Raiding, "framework"))
        return;

    std::string const dungeons = sBotConfig->Raid.DungeonId;
    BotEvent("Guide", "selection", "handoff").Bot(bot).Str("kind", "raiding").Str("via", "max_level_kind")
        .UInt("level", bot->GetLevel()).Str("dungeon", dungeons).Emit();
}

BotGuideRoute const* BotGuideMgr::SelectRouteOfKind(Player* bot, BotGuideKind kind, std::vector<std::string> const* exclude, bool quiet,
    bool refuseDead, bool* deadRefused)
{
    RouteRefusals refusals;
    BotGuideRoute const* selected = SelectRouteInternal(bot, kind, refusals, exclude, refuseDead);
    if (refusals.DeadShareCount)
    {
        if (deadRefused)
            *deadRefused = true;
        // One event per refused guide, so each dead guide is named (the count is the pass's total).
        for (std::string const& deadKey : refusals.DeadShareKeys)
        {
            uint32 quests = 0, dead = 0;
            IsGuideDead(deadKey, &quests, &dead);
            BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", deadKey).Str("reason", "dead_share").UInt("dead_quests", dead).UInt("quests", quests)
                .UInt("share_permille", quests ? dead * 1000 / quests : 0).UInt("count", refusals.DeadShareCount).UInt("level", bot->GetLevel()).Emit();
        }
    }
    if (refusals.UnreachableCount)
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", refusals.FirstUnreachable ? refusals.FirstUnreachable->Key : std::string()).Str("reason", "router_unreachable").UInt("level", bot->GetLevel()).UInt("count", refusals.UnreachableCount).UInt("from_map", bot->GetMapId()).UInt("from_zone", bot->GetZoneId()).Emit();
    if (selected)
        return selected;

    if (refusals.SideCount && !quiet)
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", refusals.FirstSide ? refusals.FirstSide->Key : std::string()).Str("reason", "side_guides").UInt("level", bot->GetLevel()).UInt("count", refusals.SideCount).Emit();

    // A strict pass that refused a dead guide is followed by the exemption pass (or is a probe), so
    // its "no guide" lines would claim an outcome the bot does not get.
    if (quiet || (refuseDead && refusals.DeadShareCount))
        return nullptr;
    if (refusals.ContentAboveCount)
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", refusals.FirstContentAbove ? refusals.FirstContentAbove->Key : std::string()).Str("reason", "content_above_level").UInt("level", bot->GetLevel()).UInt("count", refusals.ContentAboveCount).UInt("content_min", refusals.FirstContentAboveMin).Emit();
    else
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", std::string()).Str("reason", "no_guide_for_race_class").UInt("level", bot->GetLevel()).UInt("skipped_unreachable", refusals.UnreachableCount).UInt("race", uint32(bot->GetRace())).UInt("class", uint32(bot->GetClass())).Emit();
    if (refusals.PrerequisiteCount)
        BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", std::string()).Str("reason", "opening_quest_prereq_blocked").UInt("level", bot->GetLevel()).UInt("count", refusals.PrerequisiteCount).Emit();
    return nullptr;
}

void BotGuideMgr::NoteTravelRefused(ObjectGuid guid, uint32 mapId)
{
    std::lock_guard<std::mutex> lock(_refusedMapsMutex);
    _refusedMaps[guid].insert(mapId);
}

void BotGuideMgr::ClearRefusedMaps(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_refusedMapsMutex);
    _refusedMaps.erase(guid);
}

void BotGuideMgr::StopBot(ObjectGuid guid)
{
    ClearRefusedMaps(guid);
    {
        std::lock_guard<std::mutex> lock(_raidingDisabledMutex);
        _raidingDisabledLogged.erase(guid);
    }
    std::lock_guard<std::mutex> lock(_floorMutex);
    std::erase_if(_floorCache, [guid](auto const& entry) { return entry.first.first == guid; });
    std::erase_if(_floorDiagAt, [guid](auto const& entry) { return entry.first.first == guid; });
    std::erase_if(_settledZ, [guid](auto const& entry) { return entry.first.first == guid; });
}

bool BotGuideMgr::SettleStepPoint(Player* bot, BotGuideStep const& step, float x, float y)
{
    constexpr float SAME_POINT_YD = 1.0f;
    if (!bot || !step.HasWorldCoordinate || std::hypot(step.WorldX - x, step.WorldY - y) > SAME_POINT_YD)
        return false;
    std::lock_guard<std::mutex> lock(_floorMutex);
    _settledZ[{ bot->GetGUID(), &step }] = bot->GetPositionZ();
    return true;
}

std::size_t BotGuideMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::size_t left = 0;
    {
        std::lock_guard<std::mutex> lock(_refusedMapsMutex);
        left += _refusedMaps.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_raidingDisabledMutex);
        left += _raidingDisabledLogged.count(guid);
    }
    std::lock_guard<std::mutex> lock(_floorMutex);
    auto const ofBot = [guid](auto const& entry) { return entry.first.first == guid; };
    left += std::ranges::any_of(_floorCache, ofBot) ? 1 : 0;
    left += std::ranges::any_of(_floorDiagAt, ofBot) ? 1 : 0;
    left += std::ranges::any_of(_settledZ, ofBot) ? 1 : 0;
    return left;
}

bool BotGuideMgr::SameMapStartReachable(Player* bot, std::string const& key, uint32 map, std::unordered_map<std::string, bool>& memo)
{
    if (auto const m = memo.find(key); m != memo.end())
        return m->second;
    bool found = true;
    if (auto const point = _guideStartPoints.find(key); point != _guideStartPoints.end() && point->second.Map == map)
        found = sBotRouter->Reach(bot, map, point->second.X, point->second.Y, 0.0f, point->second.UiMap).Found;
    memo.emplace(key, found);
    return found;
}

bool BotGuideMgr::OpeningGiverAboard(Player* bot, std::string const& source, std::string const& key, int32 transportMap)
{
    if (transportMap < 0)
        return false;

    BotGuideRoute const* route = LoadRoute(source, key, FactionOf(bot));
    if (!route)
        return false;

    auto const first = std::ranges::find(route->Steps, BotGuideAction::Accept, &BotGuideStep::Action);
    for (auto itr = first; itr != route->Steps.end() && itr->Order == first->Order; ++itr)
    {
        if (itr->Action != BotGuideAction::Accept || !itr->QuestId)
            continue;
        for (uint32 starter : GetQuestStarters(itr->QuestId))
            if (std::ranges::any_of(BotSpawnIndex::Creatures().Of(starter), [transportMap](BotSpawnIndex::Spawn const& spawn) { return spawn.Map == uint32(transportMap); }))
                return true;
    }
    return false;
}

BotGuideRoute const* BotGuideMgr::SelectRouteInternal(Player* bot, BotGuideKind kind, RouteRefusals& refusals, std::vector<std::string> const* exclude, bool refuseDead)
{
    if (!bot)
        return nullptr;

    uint8 const race = bot->GetRace();
    uint8 const botClass = bot->GetClass();
    uint16 const level = bot->GetLevel();
    uint32 const mapId = bot->GetMapId();
    int32 const transportMap = bot->GetTransport() ? bot->GetTransport()->GetMapIdForSpawning() : -1;
    uint8 const faction = FactionOf(bot);
    std::string const& source = BotGuideSource(bot);

    std::set<uint32> refusedMaps;
    {
        std::lock_guard<std::mutex> lock(_refusedMapsMutex);
        if (auto const itr = _refusedMaps.find(bot->GetGUID()); itr != _refusedMaps.end())
            refusedMaps = itr->second;
    }

    // Prefer a candidate whose content is on the map the bot is standing on. A
    // guide from another continent is a trip (the route travel: portal/boat/taxi),
    // not a walk, so it stays a fallback here.
    // The candidates come in the selection table's order (`priority DESC`): the most
    // advanced band the guide's own steps declare first, with the hand-authored race
    // starter guides ahead of all of them. So a level-5 human gets `Human Starter`
    // and a level-40 one gets the latest zone it qualifies for, rather than the
    // starter guide it outgrew.
    // Inside one band a guide chain (intro -> zone -> zone) is in chain order
    // (`OrderGuideChains`), not in step-count order.
    // A chain member counts as on the bot's map when its chain starts there: any
    // member of its component has a start map equal to the bot's map. The Dragonflight
    // intro opens in Stormwind but its chain is on the Dragon Isles.
    // Two passes over the band-matching candidates, because a guide whose zone
    // coordinates do not resolve to a map cannot be placed: a guide the bot is
    // standing on is the answer, and a map-less one is only a guess - it must not
    // outrank one that is *known* to be here.
    // The reachable off-map candidates, in selection order; the first
    // whose opening is not prerequisite-blocked is the last resort below.
    std::vector<BotGuideCandidate const*> fallbacks;
    std::unordered_map<uint32, bool> routerReach;      // map -> the router reaches it (this pass)
    std::unordered_map<std::string, bool> sameMapReach; // guide key -> the router reaches its start from here
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        for (BotGuideCandidate const& candidate : _guideCandidates)
        {
            if (!CandidateMatchesBot(candidate, race, botClass, level, faction, source))
                continue;

            // Guides the caller has already finished (route-end re-selection).
            if (exclude && std::find(exclude->begin(), exclude->end(), candidate.Key) != exclude->end())
                continue;

            // A levelling bot is never handed a side guide (daily, blueprint,
            // glyph, tutorial, `(Story Only)`): it would finish it and park. Not a
            // fallback either - this holds in both passes, so no zone guide that
            // fits means no route (and a visible defect), not a side guide.
            if (candidate.Kind != BotGuideKind::Zone && level < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
            {
                ++refusals.SideCount;
                if (!refusals.FirstSide)
                    refusals.FirstSide = &candidate;

                continue;
            }

            // One kind per call (zone first, then each max-level kind).
            if (candidate.Kind != kind)
                continue;

            // The guide's own `condition_valid` (Zygor hides the guide from a player who fails it).
            if (ValidityRefused(bot, candidate.Key, refusals))
                continue;

            // The band in `bot_guide_map` is Zygor's *guide-level* label
            // (`Stormsong Valley (10-70)`), which is wide and says nothing about
            // where inside the guide the content sits. The content's own level -
            // the `ContentTuning` band of the guide's quests and kill targets -
            // is what must decide: a guide whose content has not opened for this
            // bot is not a route for it (it would walk it against content above
            // its level, which is how the `step_kills_bot` rows start). 0 means
            // "not resolvable" and stays eligible, exactly as before.
            uint16 const contentMin = GetGuideContentMinLevel(candidate.Key);
            if (contentMin && level < contentMin)
            {
                ++refusals.ContentAboveCount;
                if (!refusals.FirstContentAbove)
                {
                    refusals.FirstContentAbove = &candidate;
                    refusals.FirstContentAboveMin = contentMin;
                }

                continue;
            }

            // Most of the guide's quests are dead (the executor would skip them one by one). Counted
            // after the content check so the count is of guides that were otherwise open to the bot.
            if (refuseDead && IsGuideDead(candidate.Key))
            {
                // Both passes see the same candidate: each guide is counted once.
                if (std::find(refusals.DeadShareKeys.begin(), refusals.DeadShareKeys.end(), candidate.Key) == refusals.DeadShareKeys.end())
                {
                    ++refusals.DeadShareCount;
                    if (!refusals.FirstDeadShare)
                        refusals.FirstDeadShare = &candidate;
                    refusals.DeadShareKeys.push_back(candidate.Key);
                }
                continue;
            }

            // Reachability is judged by the guide's START map (its first located step), not the
            // majority map: a starter guide can begin on the race's start map and finish in a capital.
            auto const startItr = _guideStartMaps.find(candidate.Key);
            auto const mapItr = _guideMaps.find(candidate.Key);
            uint32 const candidateMap = startItr != _guideStartMaps.end() ? startItr->second
                : (mapItr == _guideMaps.end() ? BotGuideRoute::MAP_UNKNOWN : mapItr->second);

            // The last resort below: band-appropriate, but only where the bot can
            // get to - a guide on a map the router does not reach would be executed
            // against the bot's own map. The router answers for the
            // guide's first located step on that map, memoised per map for this selection pass.
            auto routerReaches = [&]() -> bool
            {
                if (auto const memo = routerReach.find(candidateMap); memo != routerReach.end())
                    return memo->second;
                bool found = false;
                if (auto const point = _guideStartPoints.find(candidate.Key); point != _guideStartPoints.end() && point->second.Map == candidateMap)
                    found = sBotRouter->Reach(bot, candidateMap, point->second.X, point->second.Y, 0.0f, point->second.UiMap).Found;
                routerReach.emplace(candidateMap, found);
                return found;
            };
            // A bot riding a transport also stands on the transport's own map, the map its
            // passengers spawn on: a guide that starts aboard (the Horde NPE ship's steps are
            // located in its transport-local frame on that map) is a guide the bot is on.
            bool const onBotMap = candidateMap == mapId || (transportMap >= 0 && candidateMap == uint32(transportMap));
            // Standing on the guide's map is not reaching its start (Stormwind and
            // Silvermoon are both map 0). Only the bot's own map is judged here; a guide aboard
            // the bot's transport is unchecked.
            bool const aboard = !(candidateMap == mapId) && onBotMap;
            bool sameMapOk = true;
            if (pass == 0 && onBotMap && !aboard && !SameMapStartReachable(bot, candidate.Key, candidateMap, sameMapReach)
                && !OpeningGiverAboard(bot, candidate.Source, candidate.Key, transportMap))
            {
                sameMapOk = false;
                ++refusals.UnreachableCount;
                if (!refusals.FirstUnreachable)
                    refusals.FirstUnreachable = &candidate;
            }
            if (pass == 0 && !refusedMaps.count(candidateMap)
                && (candidateMap == BotGuideRoute::MAP_UNKNOWN || (onBotMap && sameMapOk)
                    || (!onBotMap && routerReaches())))
                fallbacks.push_back(&candidate);
            // A chain member whose own start map is elsewhere but whose chain starts on the bot's map: wanted
            // when the router reaches its start (the bot's own-map check does not apply to it).
            bool chainOnMap = false;
            if (!onBotMap)
                if (auto const comp = _chainComponent.find(candidate.Key); comp != _chainComponent.end())
                    for (std::string const& memberKey : _chainMembers[comp->second])
                        if (auto const ms = _guideStartMaps.find(memberKey); ms != _guideStartMaps.end()
                            && (ms->second == mapId || (transportMap >= 0 && ms->second == uint32(transportMap))))
                        {
                            chainOnMap = true;
                            break;
                        }
            bool const wanted = (pass == 0) ? ((onBotMap && sameMapOk)
                                                  || (chainOnMap && candidateMap != BotGuideRoute::MAP_UNKNOWN && !refusedMaps.count(candidateMap) && routerReaches()))
                                            : candidateMap == BotGuideRoute::MAP_UNKNOWN;
            if (!wanted)
                continue;

            // Loading the winner costs one query. A guide whose registration is
            // empty (no steps - `Shadowmoon Valley (TBC)` is one) is not a route, so
            // the next candidate gets its turn.
            if (BotGuideRoute const* route = LoadRoute(candidate.Source, candidate.Key, faction))
            {
                if (OpeningRefused(bot, *route, refusals))
                    continue;

                BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).UInt("steps", uint32(route->Steps.size())).Str("via", "level_match")
                    .UInt("level", level).UInt("map", route->MapId).UInt("content_min", contentMin).UInt("band_min", candidate.MinLevel)
                    .UInt("band_max", candidate.MaxLevel).UInt("skipped_content_above", refusals.ContentAboveCount)
                    .UInt("skipped_prereq", refusals.PrerequisiteCount).UInt("skipped_unreachable", refusals.UnreachableCount)
                    .Bool("chain_on_map", chainOnMap).Emit();
                return route;
            }
        }
    }

    // Nothing in band is on this map: walk the guide chain from the band-matching
    // candidates, whose successors may be on it (this is how a bot outgrew its
    // starter guide before the band rows existed, and how a wide-band guide chains
    // into the zone that follows). The walk loads routes, so it is bounded. The
    // level band is deliberately not applied to the *successor*: its band is not
    // part of the chain data.
    constexpr uint32 MAX_CHAIN_CANDIDATES = 32;
    uint32 walked = 0;
    for (BotGuideCandidate const& candidate : _guideCandidates)
    {
        if (!CandidateMatchesBot(candidate, race, botClass, level, faction, source))
            continue;
        if (++walked > MAX_CHAIN_CANDIDATES)
            break;

        if (BotGuideRoute const* onMap = FindChainedRouteOnMap(bot, candidate.Key, mapId, faction, exclude, refusals, refuseDead))
            return onMap;
    }

    // A bot on a map no guide covers (an instance, a scenario map, a continent it
    // has outgrown) keeps the pre-existing behaviour: the first matching guide,
    // wherever it is - but only one whose content is open to the bot, since the
    // whole point is not to walk it against content above its level.
    constexpr uint32 MAX_FALLBACK_LOADS = 8;
    uint32 loaded = 0;
    for (BotGuideCandidate const* fallback : fallbacks)
    {
        if (++loaded > MAX_FALLBACK_LOADS)
            break;

        BotGuideRoute const* route = LoadRoute(fallback->Source, fallback->Key, faction);
        if (!route || OpeningRefused(bot, *route, refusals))
            continue;

        BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key).UInt("steps", uint32(route->Steps.size())).Str("via", "off_map")
            .UInt("level", level).UInt("map", route->MapId).UInt("content_min", GetGuideContentMinLevel(fallback->Key))
            .UInt("skipped_content_above", refusals.ContentAboveCount).UInt("skipped_prereq", refusals.PrerequisiteCount).UInt("skipped_unreachable", refusals.UnreachableCount).Emit();
        return route;
    }

    return nullptr;
}

BotGuideRoute const* BotGuideMgr::FindChainedRouteOnMap(Player* bot, std::string const& key, uint32 mapId, uint8 faction,
    std::vector<std::string> const* exclude, RouteRefusals& refusals, bool refuseDead)
{
    uint8 const botClass = bot->GetClass();
    uint16 const botLevel = bot->GetLevel();
    std::string current = key;
    std::unordered_map<std::string, bool> sameMapReach;
    for (uint32 hop = 0; hop < MAX_CHAIN_WALK; ++hop)
    {
        auto itr = _nextGuide.find(current);
        if (itr == _nextGuide.end() || itr->second.empty() || itr->second == key)
            return nullptr;

        current = itr->second;

        auto mapItr = _guideMaps.find(current);
        if (mapItr == _guideMaps.end())
            return nullptr;      // the chain leaves the imported guides

        if (mapItr->second != mapId)
            continue;

        if (exclude && std::find(exclude->begin(), exclude->end(), current) != exclude->end())
            continue;

        // A successor on the bot's map is not thereby reachable from where it stands.
        auto const startItr = _guideStartMaps.find(current);
        uint32 const startMap = startItr != _guideStartMaps.end() ? startItr->second : mapItr->second;
        if (startMap == mapId && !SameMapStartReachable(bot, current, startMap, sameMapReach))
        {
            ++refusals.UnreachableCount;
            if (!refusals.FirstUnreachable)
                for (BotGuideCandidate const& cand : _guideCandidates)
                    if (cand.Key == current) { refusals.FirstUnreachable = &cand; break; }
            continue;
        }

        // The successor's *content* must be open to the bot too: a chain is
        // Zygor's own zone order, and the order assumes a level the bot may not
        // have reached (which is exactly the "walked into content above its
        // level" this selection fix exists to stop a bot doing).
        if (ValidityRefused(bot, current, refusals))
            continue;

        // A mostly-dead successor is not followed in strict mode.
        if (refuseDead && IsGuideDead(current))
        {
            if (std::find(refusals.DeadShareKeys.begin(), refusals.DeadShareKeys.end(), current) == refusals.DeadShareKeys.end())
            {
                ++refusals.DeadShareCount;
                refusals.DeadShareKeys.push_back(current);
            }
            if (!refusals.FirstDeadShare)
                for (BotGuideCandidate const& cand : _guideCandidates)
                    if (cand.Key == current) { refusals.FirstDeadShare = &cand; break; }
            continue;
        }

        BotGuideRoute const* route = LoadRouteByKey(current, faction);
        if (!route)
            continue;

        // A successor is a guide like any other: the chain says which zone follows,
        // not which class may walk it - the edge's own condition (`|next "...\Warlock
        // Intro & Artifacts" |only Warlock`) is not part of the compiled chain data,
        // so `...\Legion (10-70)\Warlock\Warlock Intro & Artifacts` would be handed
        // to any class that finished the zone before it.
        std::string why;
        if (!GuideFitsBot(route->Key, botClass, botLevel, &why))
        {
            continue;
        }

        if (!route->ContentFitsLevel(botLevel))
        {
            continue;
        }

        if (OpeningRefused(bot, *route, refusals))
            continue;

        return route;
    }

    return nullptr;
}

bool BotGuideMgr::GuideValidForBot(Player* bot, std::string const& key, std::string* why) const
{
    auto const itr = _guideValid.find(key);
    if (itr == _guideValid.end() || !bot)
        return true;
    BotConditionRows const* rows = FindBotCondition(BotConditionOwner::Guide, itr->second);
    return !rows || EvaluateBotGuideValidity(bot, *rows, why);
}

bool BotGuideMgr::GuideValidOrLog(Player* bot, std::string const& key) const
{
    std::string why;
    if (GuideValidForBot(bot, key, &why))
        return true;
    BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", key).Str("reason", "condition_valid_false").Str("detail", why).Emit();
    return false;
}

bool BotGuideMgr::ValidityRefused(Player* bot, std::string const& key, RouteRefusals& refusals) const
{
    if (GuideValidForBot(bot, key))
        return false;
    if (refusals.InvalidKeys.insert(key).second)
    {
        ++refusals.InvalidCount;
        GuideValidOrLog(bot, key);
    }
    return true;
}

uint16 BotGuideMgr::GetGuideContentMinLevel(std::string const& key) const
{
    auto itr = _guideContentLevels.find(key);
    return itr == _guideContentLevels.end() ? 0 : itr->second.first;
}

bool BotGuideMgr::LevelInBand(uint16 level, uint16 minLevel, uint16 maxLevel)
{
    if (minLevel && level < minLevel)
        return false;
    if (!maxLevel)
        return true;
    if (maxLevel != minLevel && IsExpansionBoundaryLevel(maxLevel))
        return level < maxLevel;
    return level <= maxLevel;
}

bool BotGuideMgr::IsExpansionBoundaryLevel(uint16 level)
{
    if (level >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
        return false;
    for (uint32 expansion = EXPANSION_CLASSIC; expansion < MAX_EXPANSIONS; ++expansion)
        if (GetMaxLevelForExpansion(expansion) == level)
            return true;
    return false;
}

uint8 BotGuideMgr::GuideClass(std::string const& key) const
{
    auto itr = _guideClasses.find(key);
    return itr == _guideClasses.end() ? 0 : itr->second;
}

bool BotGuideMgr::GuideFitsBot(std::string const& key, uint8 botClass, uint16 botLevel, std::string* reason,
    bool* aboveBandOnly, uint16* bandMax) const
{
    if (aboveBandOnly)
        *aboveBandOnly = false;
    uint8 guideClass = GuideClass(key);

    uint16 minLevel = 0;
    uint16 maxLevel = 0;
    if (auto itr = _candidateByKey.find(key); itr != _candidateByKey.end())
    {
        BotGuideCandidate const& row = _guideCandidates[itr->second];
        if (!guideClass)
            guideClass = row.Class;
        minLevel = row.MinLevel;
        maxLevel = row.MaxLevel;
    }

    if (guideClass && guideClass != botClass)
    {
        if (reason)
            *reason = Trinity::StringFormat("it is a {} guide and this bot is a {}",
                GuideClassName(guideClass), GuideClassName(botClass));
        return false;
    }

    if (!LevelInBand(botLevel, minLevel, maxLevel))
    {
        if (aboveBandOnly)
            *aboveBandOnly = !(minLevel && botLevel < minLevel);
        if (bandMax)
            *bandMax = maxLevel;
        if (reason)
            *reason = Trinity::StringFormat("its own level band is {}-{} and this bot is level {}",
                minLevel, maxLevel, botLevel);
        return false;
    }

    return true;
}

uint32 BotGuideMgr::OpeningPrerequisiteBlock(Player* bot, BotGuideRoute const& route, uint32* openingQuest)
{
    if (!bot)
        return 0;

    for (BotGuideStep const& step : route.Steps)
    {
        if (step.Action != BotGuideAction::Accept || !step.QuestId)
            continue;
        if (bot->IsQuestRewarded(step.QuestId))
            continue;

        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            continue;

        // A held quest whose previous quest the bot never finished opens a chain the bot has no way into.
        if (QuestStatus const status = bot->GetQuestStatus(step.QuestId); status != QUEST_STATUS_NONE)
        {
            uint32 const prev = quest->GetPrevQuestId() > 0 ? uint32(quest->GetPrevQuestId()) : 0;
            if (status != QUEST_STATUS_INCOMPLETE || !prev || bot->IsQuestRewarded(prev)
                || std::ranges::any_of(route.Steps, [prev](BotGuideStep const& other) { return other.QuestId == prev; }))
                continue;
            if (openingQuest)
                *openingQuest = step.QuestId;
            return prev;
        }

        // A quest of another class or race - or one waiting on a prerequisite chain
        // that reaches one - is a variant the controller skips, not the opening this
        // bot walks into.
        uint32 const reqClass = quest->GetAllowableClasses();
        if ((reqClass && !(reqClass & bot->GetClassMask())) || !quest->GetAllowableRaces().HasRace(bot->GetRace()))
            continue;
        if (BotQuestMgr::NeverOfferedPrerequisiteHead(bot, quest))
            continue;

        if (openingQuest)
            *openingQuest = step.QuestId;

        uint32 const blocking = BotQuestMgr::GetBlockingPrerequisite(bot, quest, &route);
        if (!blocking)
            return 0;

        for (BotGuideStep const& other : route.Steps)
            if (other.QuestId == blocking)
                return 0;   // the guide walks the bot through its own prerequisite

        return blocking;
    }

    return 0;
}

bool BotGuideMgr::OpeningRefused(Player* bot, BotGuideRoute const& route, RouteRefusals& refusals)
{
    if (!route.OpeningFitsLevel(bot->GetLevel()))
    {
        if (refusals.OpeningAboveKeys.insert(route.Key).second)
        {
            ++refusals.ContentAboveCount;
            BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", route.Key).Str("reason", "opening_quests_above_level").UInt("content_min", route.OpeningMinLevel()).UInt("level", bot->GetLevel()).Emit();
        }
        return true;
    }

    uint32 openingQuest = 0;
    uint32 const blocking = OpeningPrerequisiteBlock(bot, route, &openingQuest);
    if (!blocking)
        return false;

    // Once per candidate per selection: the on-map pass, the chain walk and the
    // off-map fallback can each meet the same guide.
    if (!refusals.PrerequisiteKeys.insert(route.Key).second)
        return true;

    ++refusals.PrerequisiteCount;
    BotEvent("Guide", "selection", "refused").Bot(bot).Str("guide", route.Key).Str("reason", "opening_quest_prereq_blocked").UInt("level", bot->GetLevel()).UInt("quest", openingQuest).UInt("prereq", blocking).Emit();
    return true;
}

// The UiMapAssignment rows (DB2Stores.cpp; DB2Stores.h does not export this store).
extern DB2Storage<UiMapAssignmentEntry> sUiMapAssignmentStore;

namespace
{
    using FloorProbe = BotGuideFloorProbe;

    /// The UiMap the client shows a dungeon floor in. DB2Manager::GetUiMapPosition ranks two assignments of
    /// one WMO group by the lower region bottom, so a group's whole-height row always beats its z-limited row and the
    /// z-limited row never answers: Shadowfang Keep's group 1380 above z 127 is UiMap 313 (Lord Walden's laboratory,
    /// the guide's floor 4) and group 1390 above z 137 is UiMap 314, where GetUiMapPosition answers 312 and 313. Of the
    /// group's world-system assignments whose region holds (x, y, z), the one with the highest bottom wins (the lower
    /// OrderIndex on a tie); 0 when the group has none.
    uint32 DungeonFloorUiMap(int32 mapId, int32 placement, int32 group, float x, float y, float z)
    {
        static std::once_flag once;
        static std::unordered_multimap<int32, UiMapAssignmentEntry const*> byGroup;
        std::call_once(once, []()
        {
            for (UiMapAssignmentEntry const* a : sUiMapAssignmentStore)
                if (a->WmoGroupID)
                    if (UiMapEntry const* m = sUiMapStore.LookupEntry(a->UiMapID); m && m->System == UI_MAP_SYSTEM_WORLD)
                        byGroup.emplace(a->WmoGroupID, a);
        });
        if (!group)
            return 0;
        UiMapAssignmentEntry const* best = nullptr;
        auto const [first, last] = byGroup.equal_range(group);
        for (auto itr = first; itr != last; ++itr)
        {
            UiMapAssignmentEntry const* a = itr->second;
            if ((a->MapID >= 0 && a->MapID != mapId) || (placement && a->WmoDoodadPlacementID && a->WmoDoodadPlacementID != placement))
                continue;
            if (x < a->Region[0].X || x > a->Region[1].X || y < a->Region[0].Y || y > a->Region[1].Y || z < a->Region[0].Z || z > a->Region[1].Z)
                continue;
            if (!best || a->Region[0].Z > best->Region[0].Z || (a->Region[0].Z == best->Region[0].Z && a->OrderIndex < best->OrderIndex))
                best = a;
        }
        return best ? best->UiMapID : 0;
    }

    /// Every floor at (x, y), highest first, with the UiMap each maps to. The floors are found top-down - a probe
    /// from MAX_HEIGHT whose ray reaches every floor below it, then again from just under each floor found.
    /// A rock stack (an overhang of piled cliff models over a path) holds a dozen surfaces and more above the floor
    /// a walker stands on: the probe runs on down to the lowest surface, up to MAX_PROBES, so that floor is a candidate.
    void ProbeFloors(Map* map, PhaseShift const& phaseShift, float x, float y, std::vector<FloorProbe>& all)
    {
        constexpr uint32 MAX_PROBES = 64;
        float from = MAX_HEIGHT;
        float previous = std::numeric_limits<float>::infinity();
        float const grid = map->GetGridHeight(phaseShift, x, y);
        for (uint32 i = 0; i < MAX_PROBES; ++i)
        {
            float const h = i ? BotSteer::NextSurfaceDown(map, phaseShift, x, y, from) : map->GetHeight(phaseShift, x, y, from, true, 2.0f * MAX_HEIGHT);
            if (!std::isfinite(h) || h < -10000.0f || h > previous - 0.5f)
                break;
            previous = h;
            from = h - 0.5f;
            // A probe started inside a floor slab reads the slab's underside as a floor (Mortwake's Tower's
            // top floor at 70.40 over its underside at 69.53). Nothing stands there: a point on it is under the floor,
            // where the core finds no building, and a bot sent to it rests under the floor and reads outdoors.
            if (!BotSteer::HasHeadroom(map, phaseShift, x, y, h))
                continue;

            PositionFullTerrainStatus status;
            map->GetFullTerrainStatusForPosition(phaseShift, x, y, h + 1.0f, status);
            uint32 ui = 0;
            int32 placement = status.wmoLocation ? int32(status.wmoLocation->UniqueId) : 0;
            int32 group = status.wmoLocation ? status.wmoLocation->GroupId : 0;
            if (!DB2Manager::GetUiMapPosition(x, y, h, int32(map->GetId()), int32(status.areaId), placement, group,
                    UI_MAP_SYSTEM_WORLD, false, &ui))
                ui = 0;
            // A dungeon floor's UiMap by the group's z-limited assignments (DungeonFloorUiMap).
            if (map->IsDungeon())
                if (uint32 const floorUi = DungeonFloorUiMap(int32(map->GetId()), placement, group, x, y, h))
                    ui = floorUi;
            all.push_back({ h, ui, !status.wmoLocation && std::fabs(h - grid) < 0.05f, status.wmoLocation && !status.outdoors });
        }
    }

    /// Whether \a floorUiMap is a parent of the step's \a stepUiMap. DB2Manager::GetUiMapPosition ranks a continent's
    /// area-less assignment (Eastern Kingdoms, UiMap 13) above a zone's area assignment (Westfall, UiMap 52 for
    /// area 40), so every floor of a zone on a continent - the terrain and each WMO floor over it - answers the
    /// continent, never the zone the step's compiled coordinates put it in.
    bool UiMapIsParentOf(uint32 floorUiMap, uint32 stepUiMap)
    {
        if (!floorUiMap || floorUiMap == stepUiMap)
            return false;
        UiMapEntry const* m = sUiMapStore.LookupEntry(stepUiMap);
        for (uint32 depth = 0; m && depth < 16; ++depth)
        {
            if (!m->ParentUiMapID || m->ParentUiMapID == m->ID)
                break;
            if (m->ParentUiMapID == floorUiMap)
                return true;
            m = sUiMapStore.LookupEntry(m->ParentUiMapID);
        }
        return false;
    }

    constexpr float SKY_SHELL_YD = 1000.0f;

    /// Drops the floors more than SKY_SHELL_YD above \a botZ when a lower one is left: a cavern map's top surfaces are
    /// the shell of its sky, far above everything a player stands on.
    void DropSkyShell(std::vector<FloorProbe>& all, float botZ)
    {
        auto const isShell = [botZ](FloorProbe const& f) { return f.Z - botZ > SKY_SHELL_YD; };
        if (!std::ranges::all_of(all, isShell))
            std::erase_if(all, isShell);
    }

    /// Rule 1: the floors of \a all the client maps to \a uiMapId, highest first.
    void FindFloorsInUiMap(std::vector<FloorProbe> const& all, uint32 uiMapId, std::vector<float>& matches)
    {
        for (FloorProbe const& f : all)
            if (f.UiMap == uiMapId)
                matches.push_back(f.Z);
    }

    /// The floors of \a all the client maps to a parent of \a uiMapId (UiMapIsParentOf), highest first.
    void FindFloorsInParentUiMap(std::vector<FloorProbe> const& all, uint32 uiMapId, std::vector<float>& matches)
    {
        for (FloorProbe const& f : all)
            if (UiMapIsParentOf(f.UiMap, uiMapId))
                matches.push_back(f.Z);
    }

    /// Drops from \a floors the terrain (the map's grid height, no WMO at it) when another candidate floor - a WMO
    /// floor or a gameobject's - lies within TERRAIN_UNDER_FLOOR_YD over it: the ground under a building's floor is
    /// its foundation, not the floor a step at that point means, even where the navmesh reaches it from under the
    /// building. A roofed hall's floor stands on a higher foundation (TERRAIN_UNDER_HALL_YD).
    void DropTerrainUnderFloor(std::vector<FloorProbe> const& all, std::vector<float>& floors)
    {
        constexpr float TERRAIN_UNDER_FLOOR_YD = 8.0f;
        constexpr float TERRAIN_UNDER_HALL_YD = 16.0f;
        auto const isHall = [&all](float z)
        {
            return std::any_of(all.begin(), all.end(), [z](FloorProbe const& f) { return f.Z == z && f.Indoor; });
        };
        auto const isTerrain = [&all](float z)
        {
            return std::any_of(all.begin(), all.end(), [z](FloorProbe const& f) { return f.Z == z && f.Terrain; });
        };
        std::vector<float> kept;
        for (float const h : floors)
        {
            bool const under = isTerrain(h) && std::any_of(floors.begin(), floors.end(), [&](float o)
            {
                return o > h && o - h <= (isHall(o) ? TERRAIN_UNDER_HALL_YD : TERRAIN_UNDER_FLOOR_YD) && !isTerrain(o);
            });
            if (!under)
                kept.push_back(h);
        }
        floors.swap(kept);
    }

    float NearestFloor(std::vector<float> const& floors, float refZ)
    {
        return *std::min_element(floors.begin(), floors.end(), [refZ](float a, float b) { return std::fabs(a - refZ) < std::fabs(b - refZ); });
    }

    /// The ground at (x, y) a walk starts from: the first surface down from \a fromZ, else the terrain, put
    /// on the navmesh polygon there. False when neither has a polygon within reach.
    bool GroundOnMesh(Map* map, PhaseShift const& ps, float x, float y, float fromZ, G3D::Vector3& out)
    {
        dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, x, y);
        for (float const h : { map->GetHeight(ps, x, y, fromZ, true, MAX_FALL_DISTANCE), map->GetHeight(ps, x, y, MAX_HEIGHT, false) })
        {
            if (!(h > INVALID_HEIGHT))
                continue;
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, x, y, h, { 2.0f, 6.0f }, 3.0f);
            if (poly.Found)
            {
                out = G3D::Vector3(poly.X, poly.Y, poly.Z);
                return true;
            }
        }
        return false;
    }

    /// Where a walk to a step point at (x, y) starts - the ground under the bot. A bot on its feet starts
    /// where it stands. A bot in the air (flying, in a flight spline, falling) is projected down to the ground under it
    /// and onto the navmesh: its own height never chooses a floor (a bot flying in at z 44 chose the arch over Mortwake's
    /// Tower's door, 42.41, over the floor at 35.96). A bot farther than WALK_ORIGIN_YD (2D) starts on its approach line
    /// WALK_ORIGIN_YD out from the point, on the ground there: PathGenerator's point limit ends a longer walk short.
    bool WalkOrigin(Player* bot, float x, float y, G3D::Vector3& origin, bool& projected)
    {
        constexpr float WALK_ORIGIN_YD = 60.0f;
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        float ox = bot->GetPositionX(), oy = bot->GetPositionY();
        float const oz = bot->GetPositionZ();
        bool const air = bot->IsFlying() || bot->IsInFlight() || bot->IsFalling()
            || (!bot->movespline->Finalized() && bot->movespline->isFalling());
        float const d = std::hypot(ox - x, oy - y);
        bool const far = d > WALK_ORIGIN_YD;
        if (far)
        {
            ox = x + (ox - x) * (WALK_ORIGIN_YD / d);
            oy = y + (oy - y) * (WALK_ORIGIN_YD / d);
        }
        projected = air || far;
        if (!projected)
        {
            origin = G3D::Vector3(ox, oy, oz);
            return true;
        }
        return GroundOnMesh(map, ps, ox, oy, oz + 0.5f, origin);
    }

    /// The floors of \a floors a walker can stand on and reach: ProbeFloors keeps the ones with standing room,
    /// and of those this keeps the ones with a navmesh polygon at them (the arch over a doorway has none).
    void OnMeshFloors(Map* map, PhaseShift const& ps, float x, float y, std::vector<float> const& floors, std::vector<float>& out)
    {
        dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, x, y);
        for (float const h : floors)
        {
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, x, y, h, { 1.5f }, 2.0f);
            if (poly.Found && std::fabs(poly.Z - h) <= 2.0f)
                out.push_back(h);
        }
    }

    /// A NORMAL navmesh walk from \a from to \a to that ends within 3 yd of it: its length, else infinity.
    float WalkLength(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to)
    {
        PathGenerator path(bot);
        path.CalculatePath(from.x, from.y, from.z, to.x, to.y, to.z, false);
        Movement::PointsArray const& pts = path.GetPath();
        if (path.GetPathType() != PATHFIND_NORMAL || pts.empty() || (pts.back() - to).length() > 3.0f)
            return std::numeric_limits<float>::infinity();
        float len = 0.0f;
        for (size_t i = 1; i < pts.size(); ++i)
            len += (pts[i] - pts[i - 1]).length();
        return len;
    }

    /// The floor of \a floors the navmesh walks \a bot to from \a origin (WalkOrigin) - of several, the shortest walk;
    /// false when the navmesh reaches none of them (a deck reached only by a teleporter).
    /// A walk may cross one authored open-world traversal link the steering crosses too (BotSteer's
    /// PlanNavLink: `walk` both ways when two-way, `drop` from -> to): the walk to its near mouth, the link, and the walk
    /// from its far mouth. The Defias Hideout's wooden planks join the mine path to the cellar; on the navmesh alone the
    /// cellar floor of 'Follow the path' (Westfall order 76) was unreachable and the pit under the planks was chosen.
    bool FindWalkableFloor(Player* bot, G3D::Vector3 const& origin, float x, float y, std::vector<float> const& floors, float& floorZ)
    {
        constexpr float LINK_CONSIDER_YD = 80.0f;
        std::vector<BotNavLinks::Link> links;
        if (!bot->GetMap()->Instanceable())
            for (BotNavLinks::Link const& link : BotNavLinks::Copy(bot->GetMapId()))
                if (link.Kind == "walk" || link.Kind == "drop")
                    links.push_back(link);

        float best = std::numeric_limits<float>::infinity();
        for (float const h : floors)
        {
            G3D::Vector3 const target(x, y, h);
            float len = WalkLength(bot, origin, target);
            if (!std::isfinite(len))
            {
                for (BotNavLinks::Link const& link : links)
                {
                    G3D::Vector3 const a(link.Ax, link.Ay, link.Az), b(link.Bx, link.By, link.Bz);
                    auto viaLink = [&](G3D::Vector3 const& nearMouth, G3D::Vector3 const& farMouth)
                    {
                        if ((nearMouth - origin).length() > LINK_CONSIDER_YD || (farMouth - target).length() > LINK_CONSIDER_YD)
                            return;
                        float const toMouth = WalkLength(bot, origin, nearMouth);
                        if (!std::isfinite(toMouth))
                            return;
                        float const fromMouth = WalkLength(bot, farMouth, target);
                        if (std::isfinite(fromMouth))
                            len = std::min(len, toMouth + (farMouth - nearMouth).length() + fromMouth);
                    };
                    viaLink(a, b);
                    if (link.Bidirectional && link.Kind != "drop")
                        viaLink(b, a);
                }
            }
            if (len < best)
            {
                best = len;
                floorZ = h;
            }
        }
        return std::isfinite(best);
    }
}

/// Rule 2: the spawn of the step's named target nearest the point within Bot.Questing.TargetSnapYd.
bool BotGuideMgr::FindTargetSnap(uint32 mapId, BotGuideStep const& step, float& x, float& y, float& z, bool floorOnly) const
{
    // A floor choice reads only the spawn's z, so a target standing farther from the guide point on the same floor
    // of a tower still names that floor.
    constexpr float TARGET_FLOOR_YD = 40.0f;
    // The spawns of an item's gameobjects name a floor only when they stand on one level.
    constexpr float ITEM_OBJECT_LEVEL_YD = 3.0f;
    float const snapRange = sBotConfig->Questing.TargetSnapYd;
    if (snapRange <= 0.0f || !step.HasWorldCoordinate)
        return false;
    float const range = floorOnly ? std::max(snapRange, TARGET_FLOOR_YD) : snapRange;

    std::vector<uint32> creatures;
    std::vector<uint32> objects;
    bool oneLevel = false;
    switch (step.Action)
    {
        case BotGuideAction::Accept:
            if (step.QuestId)
            {
                for (uint32 c : GetQuestStarters(step.QuestId)) creatures.push_back(c);
                for (uint32 g : GetQuestStarterGameObjects(step.QuestId)) objects.push_back(g);
            }
            break;
        case BotGuideAction::TurnIn:
            if (step.QuestId)
            {
                for (auto const& [q, e] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId)) creatures.push_back(e);
                for (auto const& [q, e] : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(step.QuestId)) objects.push_back(e);
            }
            break;
        case BotGuideAction::Talk:
        case BotGuideAction::Kill:
            if (step.NpcId) creatures.push_back(step.NpcId);
            break;
        case BotGuideAction::Objective:
            // The creature or gameobject the step's quest objective names (QUEST_OBJECTIVE_MONSTER /
            // TALKTO / GAMEOBJECT), or for a floor the gameobjects an ITEM objective's item is looted from when no
            // creature drops it. Only its floor is used (PreferTargetFloor); rule 2 keeps its point for the
            // actions above.
            if (step.QuestId && step.ObjectiveIndex >= 1)
                if (QuestObjective const* objective = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
                {
                    if ((objective->Type == QUEST_OBJECTIVE_MONSTER || objective->Type == QUEST_OBJECTIVE_TALKTO) && objective->ObjectID > 0)
                        creatures.push_back(uint32(objective->ObjectID));
                    else if (objective->Type == QUEST_OBJECTIVE_GAMEOBJECT && objective->ObjectID > 0)
                        objects.push_back(uint32(objective->ObjectID));
                    else if (floorOnly && objective->Type == QUEST_OBJECTIVE_ITEM && objective->ObjectID > 0
                        && BotQuestDetail::GetItemSourceCreatures(uint32(objective->ObjectID)).empty())
                    {
                        objects = BotQuestDetail::GetItemSourceGameObjects(uint32(objective->ObjectID));
                        oneLevel = true;
                    }
                }
            break;
        default:
            return false;
    }
    if (creatures.empty() && objects.empty())
        return false;

    std::lock_guard<std::mutex> lock(_snapMutex);
    auto const [it, inserted] = (floorOnly ? _floorTargetCache : _snapCache).try_emplace(&step);
    if (inserted)
    {
        SnapResult& r = it->second;
        std::optional<BotSpawnIndex::Spawn> best = BotSpawnIndex::Creatures().Nearest(creatures, mapId, step.WorldX, step.WorldY, range);
        float const objectRange = best ? std::hypot(best->X - step.WorldX, best->Y - step.WorldY) : range;
        if (auto const object = BotSpawnIndex::GameObjects().Nearest(objects, mapId, step.WorldX, step.WorldY, objectRange))
            best = object;
        if (best && oneLevel)
            for (uint32 entry : objects)
                for (BotSpawnIndex::Spawn const& spawn : BotSpawnIndex::GameObjects().Of(entry))
                    if (best && spawn.Map == mapId && std::hypot(spawn.X - step.WorldX, spawn.Y - step.WorldY) < range
                        && std::fabs(spawn.Z - best->Z) > ITEM_OBJECT_LEVEL_YD)
                        best.reset();
        if (best)
        {
            r.Found = true;
            r.X = best->X;
            r.Y = best->Y;
            r.Z = best->Z;
        }
    }
    if (!it->second.Found)
        return false;
    x = it->second.X;
    y = it->second.Y;
    z = it->second.Z;
    return true;
}

/// An `objective` step's floor is the floor of the creature or gameobject its quest objective names (or of the
/// gameobjects its item is looted from, when their spawns near the point stand on one level), when that
/// target spawns within FindTargetSnap's floor range of the point and one of \a floors lies within OBJECTIVE_FLOOR_YD of
/// the spawn's z. The point stays the step's: only the floor is taken. A war room over the terrain (Stormwind Keep, area
/// 6292 over area 1519) is the case: the navmesh walks the bot to the terrain 2 yd under the room's floor, a floor whose
/// area phases out the objective's trigger, while the objective's creature stands on the room's floor.
/// A step that names its target the same way (accept, turnin, talk, kill: FindTargetSnap) takes that spawn's
/// floor too. The walk judge measures from a projected origin (WalkOrigin), which for a bot far off lands on whatever
/// level lies under its own height there: from the Sunwell landing it put the origin on a ledge under the Sunwell
/// Ramparts deck, and 'talk to Lady Liadrin' (Midnight Intro & Campaign order 61) chose the terrain 16 yd under the
/// deck she stands on - a point no walk from the deck reaches.
bool BotGuideMgr::PreferTargetFloor(Player* bot, BotGuideStep const& step, std::vector<float> const& floors, float& z) const
{
    constexpr float OBJECTIVE_FLOOR_YD = 3.0f;
    if (floors.size() < 2)
        return false;
    switch (step.Action)
    {
        case BotGuideAction::Objective:
        case BotGuideAction::Accept:
        case BotGuideAction::TurnIn:
        case BotGuideAction::Talk:
        case BotGuideAction::Kill:
            break;
        default:
            return false;
    }
    float tx, ty, tz;
    if (!FindTargetSnap(bot->GetMapId(), step, tx, ty, tz, /*floorOnly*/ true))
        return false;
    float const floor = NearestFloor(floors, tz);
    if (std::fabs(floor - tz) > OBJECTIVE_FLOOR_YD)
        return false;
    z = floor;
    return true;
}

bool BotGuideMgr::PreferHoverFloor(Player* bot, BotGuideStep const& step, std::vector<float> const& floors, float& z) const
{
    constexpr float HOVER_TARGET_YD = 60.0f;
    constexpr float HOVER_MIN_YD = 8.0f;            // over its own floor: more than a slope or a perch
    if (floors.size() < 2 || !step.HasWorldCoordinate || (step.Action != BotGuideAction::Use && step.Action != BotGuideAction::Kill))
        return false;

    std::optional<SnapResult> known;
    {
        std::lock_guard<std::mutex> lock(_snapMutex);
        if (auto const it = _hoverTargetCache.find(&step); it != _hoverTargetCache.end())
            known = it->second;
    }
    if (!known)
    {
        known.emplace();
        std::vector<uint32> creatures = step.NpcEntries();
        if (creatures.empty() && step.QuestId && step.ObjectiveIndex >= 1)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0)
                creatures.push_back(uint32(own->ObjectID));
        if (auto const spawn = BotSpawnIndex::Creatures().Nearest(creatures, bot->GetMapId(), step.WorldX, step.WorldY, HOVER_TARGET_YD))
        {
            std::vector<FloorProbe> under;
            ProbeFloors(bot->GetMap(), bot->GetPhaseShift(), spawn->X, spawn->Y, under);
            bool const stands = std::ranges::any_of(under, [&spawn](FloorProbe const& f) { return std::fabs(f.Z - spawn->Z) < HOVER_MIN_YD; });
            bool const over = std::ranges::any_of(under, [&spawn](FloorProbe const& f) { return f.Z < spawn->Z; });
            known->Found = over && !stands;
            known->X = spawn->X;
            known->Y = spawn->Y;
            known->Z = spawn->Z;
        }
        std::lock_guard<std::mutex> lock(_snapMutex);
        _hoverTargetCache.try_emplace(&step, *known);
    }
    if (!known->Found)
        return false;

    std::optional<float> highest;
    for (float const floor : floors)
        if (floor <= known->Z && (!highest || floor > *highest))
            highest = floor;
    if (!highest)
        return false;
    z = *highest;
    return true;
}

/// An `objective` step whose point has several floors takes the floor that lies inside a scripted
/// (areatrigger_scripts) or quest-bound (areatrigger_involvedrelation) AreaTrigger.db2 trigger, when the floors inside
/// such triggers are one level (within AREA_TRIGGER_LEVEL_YD of each other: a WMO floor and the mesh layer just under
/// it); of those, the one the navmesh walks the bot to. The trigger is where the content runs, so its floor is the one
/// the step means: quest 26290's point under Mortwake's Tower is the ground floor to the navmesh, while trigger 5994
/// that starts the scene is on the top floor. Floors on two levels inside such triggers change nothing.
/// The containment is BotMgr::FindAreaTriggersAt, the test Player::IsInAreaTrigger makes for the bot standing there.
bool BotGuideMgr::PreferAreaTriggerFloor(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors, float& z) const
{
    constexpr float AREA_TRIGGER_LEVEL_YD = 2.0f;
    if (step.Action != BotGuideAction::Objective || floors.size() < 2)
        return false;
    uint32 const mapId = bot->GetMapId();
    std::vector<float> hits;
    std::vector<AreaTriggerEntry const*> triggers;
    for (float const h : floors)
    {
        triggers.clear();
        sBotMgr->FindAreaTriggersAt(bot, mapId, x, y, h, triggers);
        bool const content = std::any_of(triggers.begin(), triggers.end(), [](AreaTriggerEntry const* at)
        {
            if (sObjectMgr->GetAreaTriggerScriptId(at->ID))
                return true;
            std::unordered_set<uint32> const* quests = sObjectMgr->GetQuestsForAreaTrigger(at->ID);
            return quests && !quests->empty();
        });
        if (content)
            hits.push_back(h);
    }
    if (hits.empty() || hits.size() == floors.size())
        return false;
    auto const [lo, hi] = std::minmax_element(hits.begin(), hits.end());
    if (*hi - *lo > AREA_TRIGGER_LEVEL_YD)
        return false;
    z = hits.size() == 1 ? hits.front() : ResolveWalkableFloor(bot, step, x, y, hits);
    return true;
}

namespace
{
    /// The spawned areatriggers (`world.areatrigger`) whose own SmartAI (source_type 11, or 12 for a custom one) gives kill
    /// credit by action 33, keyed by the credited creature entry. The script is keyed by the trigger's template
    /// (areatrigger_create_properties.AreaTriggerId), the spawn by its create properties. Read once from the world DB.
    std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const& GetCreditAreaTriggerSpawns()
    {
        static std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const spawns = []
        {
            std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query(
                    "SELECT DISTINCT s.action_param1, a.SpawnId FROM smart_scripts s"
                    " JOIN areatrigger_create_properties p ON p.AreaTriggerId = s.entryorguid"
                    "  AND p.IsAreatriggerCustom = IF(s.source_type = 12, 1, 0)"
                    " JOIN areatrigger a ON a.AreaTriggerCreatePropertiesId = p.Id AND a.IsCustom = p.IsCustom"
                    " WHERE s.action_type = 33 AND s.source_type IN (11, 12)"); }))
                do
                {
                    Field* fields = result->Fetch();
                    built[fields[0].GetUInt32()].push_back(fields[1].GetUInt64());
                } while (result->NextRow());
            return built;
        }();
        return spawns;
    }

    /// The spawned areatriggers (`world.areatrigger`) keyed by their template's entry (areatrigger_create_properties
    /// .AreaTriggerId of a non-custom template): the entry AreaTrigger::HandleUnitEnter credits to a
    /// QUEST_OBJECTIVE_AREA_TRIGGER_ENTER objective. Read once from the world DB.
    std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const& GetEnterAreaTriggerSpawns()
    {
        static std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const spawns = []
        {
            std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query(
                    "SELECT p.AreaTriggerId, a.SpawnId FROM areatrigger a"
                    " JOIN areatrigger_create_properties p ON p.Id = a.AreaTriggerCreatePropertiesId AND p.IsCustom = a.IsCustom"
                    " WHERE p.IsAreatriggerCustom = 0"); }))
                do
                {
                    Field* fields = result->Fetch();
                    built[fields[0].GetUInt32()].push_back(fields[1].GetUInt64());
                } while (result->NextRow());
            return built;
        }();
        return spawns;
    }
}

std::vector<BotGuideMgr::QuestCreditTrigger> const& BotGuideMgr::GetQuestCreditTriggers(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<QuestCreditTrigger>> const triggers = []
    {
        std::unordered_map<uint32, std::vector<QuestCreditTrigger>> built;
        if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query(
                "SELECT DISTINCT c.ConditionValue1, a.SpawnId, s.action_param1 FROM smart_scripts s"
                " JOIN areatrigger_create_properties p ON p.AreaTriggerId = s.entryorguid"
                "  AND p.IsAreatriggerCustom = IF(s.source_type = 12, 1, 0)"
                " JOIN areatrigger a ON a.AreaTriggerCreatePropertiesId = p.Id AND a.IsCustom = p.IsCustom"
                " JOIN conditions c ON c.SourceTypeOrReferenceId = 22 AND c.SourceGroup = s.id + 1"
                "  AND c.SourceEntry = s.entryorguid AND c.SourceId = s.source_type"
                "  AND c.ConditionTypeOrReference = 47 AND c.NegativeCondition = 0"
                " WHERE s.action_type = 33 AND s.source_type IN (11, 12) ORDER BY a.SpawnId"); }))
            do
            {
                Field* fields = result->Fetch();
                built[fields[0].GetUInt32()].push_back({ .SpawnId = fields[1].GetUInt64(), .CreditEntry = fields[2].GetUInt32() });
            } while (result->NextRow());
        return built;
    }();
    static std::vector<QuestCreditTrigger> const none;
    auto const itr = triggers.find(questId);
    return itr != triggers.end() ? itr->second : none;
}

bool BotGuideMgr::EnterAreaTriggerCanAppear(uint32 entry)
{
    static std::unordered_set<uint32> const spellMade = []
    {
        std::unordered_set<uint32> built;
        if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query(
                "SELECT DISTINCT AreaTriggerId FROM areatrigger_create_properties"
                " WHERE IsCustom = 0 AND IsAreatriggerCustom = 0 AND AreaTriggerId <> 0"); }))
            do
                built.insert(result->Fetch()[0].GetUInt32());
            while (result->NextRow());
        return built;
    }();
    return GetEnterAreaTriggerSpawns().contains(entry) || spellMade.contains(entry);
}

/// A step acting at a place (use, cast, goto, objective) whose open objective is credited by entering a spawned
/// areatrigger stands inside that trigger: of the triggers in the bot's map and phase whose horizontal reach (the shape's
/// search radius plus CREDIT_TRIGGER_SLACK_YD) covers the step's point, the nearest one's centre, on the floor nearest
/// its height. A point with several floors (a waterfall's foot under its cliff top) otherwise resolves to the floor the
/// navmesh walks the bot to from where it stands, which can lie far above or below the trigger's volume.
/// The credited objectives are a MONSTER objective the trigger's SmartAI kill-credits, and an AREA_TRIGGER_ENTER
/// objective naming the trigger's entry (a flag objective: Amount 0, open while its stored flag is unset).
/// A step whose own objective is not completable yet (Player::IsQuestObjectiveCompletable: an earlier sequenced
/// objective is open) stands in the trigger of an open objective ahead of it. A kill step does so only then, since its
/// kill credits nothing until the objective ahead of it is done, or when its own objective's credit creature is never
/// spawned nor credited by another creature's death, so the trigger is its credit.
/// A trigger whose conditions name the quest (GetQuestCreditTriggers) belongs to it wherever the step's point is: the
/// guide points a race's row at its start, its finish is elsewhere.
bool BotGuideMgr::PreferCreditAreaTrigger(Player* bot, BotGuideStep const& step, float& x, float& y, float& z,
    AreaTriggerSpawn const** spawnOut) const
{
    AreaTriggerSpawn const* best = FindCreditAreaTrigger(bot, step);
    if (!best)
        return false;
    x = best->spawnPoint.GetPositionX();
    y = best->spawnPoint.GetPositionY();
    float floor = 0.0f;
    z = NearestFloorAt(bot, x, y, best->spawnPoint.GetPositionZ(), floor) ? floor : best->spawnPoint.GetPositionZ();
    if (spawnOut)
        *spawnOut = best;
    return true;
}

AreaTriggerSpawn const* BotGuideMgr::FindCreditAreaTrigger(Player* bot, BotGuideStep const& step) const
{
    constexpr float CREDIT_TRIGGER_SLACK_YD = 10.0f;
    switch (step.Action)
    {
        case BotGuideAction::Use:
        case BotGuideAction::Cast:
        case BotGuideAction::Goto:
        case BotGuideAction::Objective:
        case BotGuideAction::Kill:
            break;
        default:
            return nullptr;
    }
    if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    uint16 const slot = bot->FindQuestSlot(step.QuestId);
    if (!quest || slot >= MAX_QUEST_LOG_SIZE)
        return nullptr;
    auto const& creditIndex = GetCreditAreaTriggerSpawns();
    auto const& enterIndex = GetEnterAreaTriggerSpawns();
    if (creditIndex.empty() && enterIndex.empty())
        return nullptr;

    QuestObjective const* own = step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    bool const ownBlocked = own && !bot->IsQuestObjectiveCompletable(slot, quest, *own);
    if (step.Action == BotGuideAction::Kill && !ownBlocked
        && (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || !creditIndex.contains(uint32(own->ObjectID))
            || BotQuestDetail::CreatureEntryIsSpawned(uint32(own->ObjectID))
            || !BotQuestDetail::GetKillCreditCreatures(uint32(own->ObjectID)).empty()))
        return nullptr;
    std::vector<QuestCreditTrigger> const& questTriggers = GetQuestCreditTriggers(step.QuestId);
    AreaTriggerSpawn const* best = nullptr;
    float bestYd = std::numeric_limits<float>::max();
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        // Blocked: the open objectives ahead of the step's own; else the step's own (every objective without one).
        if (ownBlocked)
        {
            if (objective.ID == own->ID)
                break;
        }
        else if (own && objective.ID != own->ID)
            continue;
        std::vector<ObjectGuid::LowType> const* spawnIds = nullptr;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && objective.StorageIndex >= 0
            && bot->GetQuestObjectiveData(objective) < objective.Amount)
        {
            if (auto const found = creditIndex.find(uint32(objective.ObjectID)); found != creditIndex.end())
                spawnIds = &found->second;
        }
        else if (objective.Type == QUEST_OBJECTIVE_AREA_TRIGGER_ENTER && objective.ObjectID > 0
            && !bot->IsQuestObjectiveComplete(slot, quest, objective))
        {
            if (auto const found = enterIndex.find(uint32(objective.ObjectID)); found != enterIndex.end())
                spawnIds = &found->second;
        }
        if (!spawnIds)
            continue;
        for (ObjectGuid::LowType const spawnId : *spawnIds)
        {
            AreaTriggerSpawn const* spawn = sAreaTriggerDataStore->GetAreaTriggerSpawn(spawnId);
            if (!spawn || spawn->mapId != bot->GetMapId()
                || !PhasingHandler::InDbPhaseShift(bot, spawn->phaseUseFlags, spawn->phaseId, spawn->phaseGroup))
                continue;
            AreaTriggerCreateProperties const* props = sAreaTriggerDataStore->GetAreaTriggerCreateProperties(spawn->Id);
            float const reach = (props ? props->Shape.GetMaxSearchRadius() : 0.0f) + CREDIT_TRIGGER_SLACK_YD;
            float const yd = std::hypot(spawn->spawnPoint.GetPositionX() - step.WorldX, spawn->spawnPoint.GetPositionY() - step.WorldY);
            bool const ofQuest = std::ranges::any_of(questTriggers, [spawnId](QuestCreditTrigger const& t) { return t.SpawnId == spawnId; });
            if ((yd <= reach || ofQuest) && yd < bestYd)
            {
                bestYd = yd;
                best = spawn;
            }
        }
    }
    return best;
}

namespace
{
    /// The creature spawns by map and 64 yd square, copied once from the ObjectMgr spawn store (a copy, so a spawn a GM
    /// deletes later leaves nothing dangling). Each cell keeps its spawns with their position in the store's iteration
    /// order, so a query sorted by it visits them in the order a walk of the whole store does.
    class CreatureSpawnCells
    {
    public:
        static constexpr float CELL_YD = 64.0f;
        struct Entry { float X, Y, Z; uint32 Id; uint8 PhaseUseFlags; uint32 PhaseId, PhaseGroup; uint32 Order; };

        static CreatureSpawnCells const& Get()
        {
            static CreatureSpawnCells const cells;
            return cells;
        }

        /// The spawns on \a mapId whose cell meets the square of half side \a reach around (x, y), in store order.
        std::vector<Entry> Near(uint32 mapId, float x, float y, float reach) const
        {
            std::vector<Entry> hits;
            int32 const x0 = CellOf(x - reach), x1 = CellOf(x + reach), y0 = CellOf(y - reach), y1 = CellOf(y + reach);
            for (int32 cx = x0; cx <= x1; ++cx)
                for (int32 cy = y0; cy <= y1; ++cy)
                    if (auto const it = _cells.find(Key(mapId, cx, cy)); it != _cells.end())
                        hits.insert(hits.end(), it->second.begin(), it->second.end());
            std::sort(hits.begin(), hits.end(), [](Entry const& a, Entry const& b) { return a.Order < b.Order; });
            return hits;
        }

    private:
        CreatureSpawnCells()
        {
            uint32 order = 0;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                _cells[Key(data.mapId, CellOf(data.spawnPoint.GetPositionX()), CellOf(data.spawnPoint.GetPositionY()))]
                    .push_back({ data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ(), data.id,
                        data.phaseUseFlags, data.phaseId, data.phaseGroup, order++ });
            for (auto& [key, spawns] : _cells)
                spawns.shrink_to_fit();
        }
        static int32 CellOf(float v) { return int32(std::floor(v / CELL_YD)); }
        static uint64 Key(uint32 mapId, int32 cx, int32 cy)
        {
            return (uint64(mapId) << 40) | (uint64(uint32(cx + 0x100000) & 0xFFFFF) << 20) | uint64(uint32(cy + 0x100000) & 0xFFFFF);
        }
        std::unordered_map<uint64, std::vector<Entry>> _cells;
    };
}

bool BotGuideMgr::NearestSpawnHeight(uint32 mapId, float x, float y, float reach, float& z)
{
    float best = reach;
    bool found = false;
    for (CreatureSpawnCells::Entry const& spawn : CreatureSpawnCells::Get().Near(mapId, x, y, reach))
        if (float const yd = std::hypot(spawn.X - x, spawn.Y - y); yd <= best)
        {
            best = yd;
            z = spawn.Z;
            found = true;
        }
    return found;
}

namespace
{
    struct UseSpellObjectSpawn { float X, Y, Z; uint8 PhaseUseFlags; uint32 PhaseId, PhaseGroup; GameObjectTemplate const* Info; };

    /// The gameobject spawns whose use casts a kill credit (GameObjectUseSpells), by map. Built once from the spawn store.
    std::unordered_map<uint32, std::vector<UseSpellObjectSpawn>> const& GetCreditObjectSpawns()
    {
        static std::unordered_map<uint32, std::vector<UseSpellObjectSpawn>> const spawns = []
        {
            std::unordered_map<uint32, std::vector<UseSpellObjectSpawn>> built;
            std::unordered_map<uint32, bool> credits;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
            {
                GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(data.id);
                if (!info)
                    continue;
                auto const [known, added] = credits.try_emplace(data.id, false);
                if (added)
                    known->second = std::ranges::any_of(BotQuestDetail::GameObjectUseSpells(*info), [](uint32 spellId)
                    {
                        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                        return spell && (spell->HasEffect(SPELL_EFFECT_KILL_CREDIT) || spell->HasEffect(SPELL_EFFECT_KILL_CREDIT2));
                    });
                if (known->second)
                    built[data.mapId].push_back({ data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ(),
                        data.phaseUseFlags, data.phaseId, data.phaseGroup, info });
            }
            return built;
        }();
        return spawns;
    }
}

/// The terrain under a building's floor and the floor itself can lie on one point: of the objects within
/// CREDIT_OBJECT_YD of the step's point whose use credits an open objective of its quest, the nearest names the floor. A row
/// that names no quest leads to an object of any quest in the bot's log. Where no probed floor lies near the object (a floor
/// the height probe does not find), the object's own height is the floor.
bool BotGuideMgr::PreferCreditObjectFloor(Player* bot, BotGuideStep const& step, float& x, float& y, float& z) const
{
    constexpr float CREDIT_OBJECT_YD = 5.0f;
    constexpr float OBJECT_FLOOR_YD = 3.0f;
    if (!step.HasWorldCoordinate)
        return false;
    // An object at the point that loots the item the row collects names the floor the same way.
    if ((step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Objective) && step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0)
            if (auto const object = BotSpawnIndex::GameObjects().Nearest(BotQuestDetail::GetItemSourceGameObjects(uint32(own->ObjectID)),
                bot->GetMapId(), step.WorldX, step.WorldY, CREDIT_OBJECT_YD))
            {
                float floor = 0.0f;
                x = step.WorldX;
                y = step.WorldY;
                z = NearestFloorAt(bot, x, y, object->Z, floor) && std::fabs(floor - object->Z) <= OBJECT_FLOOR_YD ? floor : object->Z;
                return true;
            }

    if (step.Action != BotGuideAction::Objective && step.Action != BotGuideAction::Kill)
        return false;
    auto const onMap = GetCreditObjectSpawns().find(bot->GetMapId());
    if (onMap == GetCreditObjectSpawns().end())
        return false;

    UseSpellObjectSpawn const* best = nullptr;
    float bestYd = CREDIT_OBJECT_YD;
    for (UseSpellObjectSpawn const& spawn : onMap->second)
    {
        float const yd = std::hypot(spawn.X - step.WorldX, spawn.Y - step.WorldY);
        if (yd > bestYd || !PhasingHandler::InDbPhaseShift(bot, spawn.PhaseUseFlags, spawn.PhaseId, spawn.PhaseGroup))
            continue;
        auto const creditsQuest = [&](uint32 questId)
        {
            Quest const* quest = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
            return quest && std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
            {
                return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                    && bot->GetQuestObjectiveData(objective) < objective.Amount
                    && std::ranges::any_of(BotQuestDetail::GameObjectUseSpells(*spawn.Info), [&](uint32 spellId)
                    {
                        return BotQuestDetail::SpellCreditsEntry(spellId, uint32(objective.ObjectID));
                    });
            });
        };
        bool credits = step.QuestId && creditsQuest(step.QuestId);
        for (uint16 slot = 0; !step.QuestId && !credits && slot < MAX_QUEST_LOG_SIZE; ++slot)
            credits = creditsQuest(bot->GetQuestSlotQuestId(slot));
        if (credits)
        {
            best = &spawn;
            bestYd = yd;
        }
    }
    if (!best)
        return false;
    float floor = 0.0f;
    x = step.WorldX;
    y = step.WorldY;
    z = NearestFloorAt(bot, x, y, best->Z, floor) && std::fabs(floor - best->Z) <= OBJECT_FLOOR_YD ? floor : best->Z;
    return true;
}

void BotGuideMgr::BuildSpawnIndexes()
{
    GetCreditObjectSpawns();
    CreatureSpawnCells::Get();
    GetCreditAreaTriggerSpawns();
    GetEnterAreaTriggerSpawns();
    EnterAreaTriggerCanAppear(0);
    GetQuestCreditTriggers(0);
}

bool BotGuideMgr::PointCutOffFrom(Player* bot, BotGuideStep const& step, StepCreatureSpawn const& spawn, float floor) const
{
    // A search from the point that ends inside these caps has seen the whole piece it lies on.
    constexpr uint32 SCRAP_NODES = 256;
    constexpr uint32 SCRAP_POLYS = 256;
    std::pair<BotGuideStep const*, uint32> const key(&step, bot->GetMapId());
    {
        std::lock_guard<std::mutex> lock(_snapMutex);
        if (auto const it = _pointCutOffCache.find(key); it != _pointCutOffCache.end()
            && it->second.SpawnX == spawn.X && it->second.SpawnY == spawn.Y && it->second.Floor == floor)
            return it->second.CutOff;
    }
    bot->GetMap()->LoadGridsInRange(step.WorldX, step.WorldY, STEP_CREATURE_YD);
    PathGenerator path(bot);
    PathGenerator::LongPathResult const r = path.SearchLongPath(G3D::Vector3(step.WorldX, step.WorldY, floor),
        G3D::Vector3(spawn.X, spawn.Y, spawn.Z), SCRAP_NODES, SCRAP_POLYS);
    std::lock_guard<std::mutex> lock(_snapMutex);
    _pointCutOffCache[key] = { spawn.X, spawn.Y, floor, r.OffIsland() };
    return r.OffIsland();
}

/// A step naming creatures (talk, buy, accept, turnin, kill) stands on the floor its creature stands on. Of the spawns in the
/// bot's map and phase, the step's creature (its named NPC, the quest's starter or ender) nearest the point within
/// STEP_CREATURE_YD, else any creature within POINT_CREATURE_YD of the point, names the floor: of the floors at the
/// stand point, the one nearest the spawn's height, when within SPAWN_FLOOR_YD of it. The stand point is the step's
/// point, or the spawn's own (x, y) when it is the step's creature within interact reach of the point. A point with one
/// floor is left to the other rules. Without this, a point on a tower's balcony resolves to the floor the navmesh walks
/// to from the bot, or the floor nearest the bot's height when no walk reaches any: the ground far under the balcony,
/// which no flight lands on and no walk reaches.
bool BotGuideMgr::PreferStepCreatureFloor(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, uint32* floorCreatureOut) const
{
    constexpr float POINT_CREATURE_YD = 5.0f;
    constexpr float SPAWN_FLOOR_YD = 8.0f;
    constexpr float SPAWN_FEET_YD = 1.5f;
    if (!step.HasWorldCoordinate)
        return false;
    std::vector<uint32> named = step.NpcEntries();
    bool namedAtPointOnly = false;
    uint32 talkTo = 0;
    switch (step.Action)
    {
        case BotGuideAction::Talk:
        case BotGuideAction::Buy:
            break;
        case BotGuideAction::Kill:
            if (std::ranges::any_of(named, [](uint32 entry) { return BotQuestDetail::CreatureEntryIsSpawned(entry); }))
                break;
            [[fallthrough]];    // a credit nothing spawns
        case BotGuideAction::Objective:
            // The creature the row's own objective is to talk to names the floor of the point beside it.
            if (step.QuestId && step.ObjectiveIndex >= 1)
                if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                    own && own->Type == QUEST_OBJECTIVE_TALKTO && own->ObjectID > 0)
                    talkTo = uint32(own->ObjectID);
            if (talkTo)
                named.push_back(talkTo);
            // An objective of arriving somewhere ends beside the quest's ender: only that creature names the floor.
            if (step.QuestId)
                for (auto const& [q, e] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
                    named.push_back(e);
            namedAtPointOnly = true;
            break;
        case BotGuideAction::Accept:
            if (step.QuestId)
                for (uint32 const c : GetQuestStarters(step.QuestId))
                    named.push_back(c);
            break;
        case BotGuideAction::TurnIn:
            if (step.QuestId)
                for (auto const& [q, e] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
                    named.push_back(e);
            break;
        default:
            return false;
    }

    BotPerf::Scope const perfScope(BotPerf::Id::QuestStepCreatureFloor);
    // The step's spawn list is built once per (step, map) outside the lock; a stored list is never changed or erased,
    // so it is read after the lock is released.
    std::pair<BotGuideStep const*, uint32> const key(&step, bot->GetMapId());
    std::vector<StepCreatureSpawn> const* spawns = nullptr;
    {
        std::lock_guard<std::mutex> lock(_snapMutex);
        if (auto const it = _stepCreatureCache.find(key); it != _stepCreatureCache.end())
            spawns = &it->second;
    }
    if (!spawns)
    {
        BotPerf::CountActed(BotPerf::Id::QuestStepCreatureFloor);
        std::vector<StepCreatureSpawn> built;
        for (CreatureSpawnCells::Entry const& spawn : CreatureSpawnCells::Get().Near(key.second, step.WorldX, step.WorldY, STEP_CREATURE_YD))
        {
            float const yd = std::hypot(spawn.X - step.WorldX, spawn.Y - step.WorldY);
            bool const isNamed = std::find(named.begin(), named.end(), spawn.Id) != named.end();
            if (yd > (isNamed ? STEP_CREATURE_YD : POINT_CREATURE_YD))
                continue;
            built.push_back({ spawn.X, spawn.Y, spawn.Z, yd, isNamed, spawn.PhaseUseFlags, spawn.PhaseId, spawn.PhaseGroup, spawn.Id });
        }
        std::lock_guard<std::mutex> lock(_snapMutex);
        spawns = &_stepCreatureCache.try_emplace(key, std::move(built)).first->second;
    }

    StepCreatureSpawn const* best = nullptr;
    for (StepCreatureSpawn const& s : *spawns)
    {
        if (!PhasingHandler::InDbPhaseShift(bot, s.PhaseUseFlags, s.PhaseId, s.PhaseGroup))
            continue;
        if (!best || (s.Named && !best->Named) || (s.Named == best->Named && s.Yd < best->Yd))
            best = &s;
    }
    if (!best)
        return false;

    // The quest's ender only guesses the floor of an objective: on another floor than the row's own height, that height holds.
    constexpr float SAME_FLOOR_YD = 5.0f;
    if (namedAtPointOnly && !talkTo && step.WorldZ && std::fabs(best->Z - *step.WorldZ) > SAME_FLOOR_YD)
        return false;

    // An `accept` row of an adventure map quest has no starter to name: the creature at its point is the map object the
    // quest is taken at, and the bot stands on its floor.
    bool const atMapObject = step.Action == BotGuideAction::Accept && step.QuestId && HasAdventureMapStarter(step.QuestId);
    bool const atSpawn = (best->Named || atMapObject) && best->Yd <= INTERACTION_DISTANCE;
    if (namedAtPointOnly && !atSpawn && (!talkTo || best->Entry != talkTo))
        return false;
    float const sx = atSpawn ? best->X : step.WorldX;
    float const sy = atSpawn ? best->Y : step.WorldY;
    std::vector<FloorProbe> all;
    ProbeFloors(bot->GetMap(), bot->GetPhaseShift(), sx, sy, all);
    std::vector<float> floors;
    for (FloorProbe const& f : all)
        floors.push_back(f.Z);
    float floor = floors.empty() ? INVALID_HEIGHT : NearestFloor(floors, best->Z);
    // The nearest floor over a creature's own feet is the top of a model it stands under or inside (a portal's arch, a rock):
    // the floor it stands on has no headroom, or none is there. It is met at its feet.
    // A floor the probe passed over between two others (a tent's boards over the hill) is read under the feet too.
    bool underFeet = atSpawn && floor > best->Z + SPAWN_FEET_YD;
    if (underFeet || (atSpawn && floor < best->Z - SPAWN_FEET_YD))
    {
        float const under = bot->GetMap()->GetHeight(bot->GetPhaseShift(), sx, sy, best->Z + SPAWN_FEET_YD, true, 2.0f * SPAWN_FEET_YD);
        bool const stands = std::fabs(under - best->Z) <= SPAWN_FEET_YD;
        if (stands)
            floor = under;
        else if (underFeet)
            floor = best->Z;
        underFeet = underFeet || stands;
    }
    if (!underFeet && (all.size() < 2 || std::fabs(floor - best->Z) > SPAWN_FLOOR_YD))
        return false;
    x = sx;
    y = sy;
    z = floor;
    // The point lies on a broken stair or ledge beside the way to the creature: the bot goes to the creature.
    if (!atSpawn && best->Named && step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Objective
        && PointCutOffFrom(bot, step, *best, floor))
    {
        x = best->X;
        y = best->Y;
        z = best->Z;
    }
    if (floorCreatureOut)
        *floorCreatureOut = best->Entry;
    LogFloorChoice(bot, step, x, y, all, "step-creature", z);
    return true;
}

namespace
{
    /// The mean height of the quest POI blob on \a mapId whose points average to the step's point (a `poi` step is placed
    /// at that average), the blob of the step's own objective first. None for a blob with a point of no recorded height
    /// (z 0) or with heights too far apart for their mean to be a floor.
    std::optional<float> QuestPoiHeight(BotGuideStep const& step, uint32 mapId)
    {
        constexpr float SAME_POINT_YD = 1.0f;
        constexpr int32 SAME_FLOOR_SPREAD_YD = 10;
        QuestPOIData const* poi = sObjectMgr->GetQuestPOIData(step.QuestId);
        if (!poi)
            return {};
        std::optional<float> first;
        for (QuestPOIBlobData const& blob : poi->Blobs)
        {
            if (blob.MapID != int32(mapId) || blob.Points.empty())
                continue;
            float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
            int32 low = blob.Points.front().Z, high = low;
            bool unrecorded = false;
            for (QuestPOIBlobPoint const& point : blob.Points)
            {
                sumX += point.X;
                sumY += point.Y;
                sumZ += point.Z;
                low = std::min(low, point.Z);
                high = std::max(high, point.Z);
                unrecorded = unrecorded || !point.Z;
            }
            float const count = float(blob.Points.size());
            if (unrecorded || high - low > SAME_FLOOR_SPREAD_YD
                || std::hypot(sumX / count - step.WorldX, sumY / count - step.WorldY) > SAME_POINT_YD)
                continue;
            if (blob.ObjectiveIndex == int32(step.ObjectiveIndex) - 1)
                return sumZ / count;
            if (!first)
                first = sumZ / count;
        }
        return first;
    }

    /// The height of the quest POI point on \a mapId at the step's point, a point of the step's own objective first.
    std::optional<float> QuestPoiPointHeight(BotGuideStep const& step, uint32 mapId)
    {
        constexpr float SAME_POINT_YD = 2.0f;
        QuestPOIData const* poi = sObjectMgr->GetQuestPOIData(step.QuestId);
        if (!poi)
            return {};
        std::optional<float> first;
        for (QuestPOIBlobData const& blob : poi->Blobs)
        {
            if (blob.MapID != int32(mapId))
                continue;
            for (QuestPOIBlobPoint const& point : blob.Points)
            {
                if (!point.Z || std::hypot(float(point.X) - step.WorldX, float(point.Y) - step.WorldY) > SAME_POINT_YD)
                    continue;
                if (blob.ObjectiveIndex == int32(step.ObjectiveIndex) - 1)
                    return float(point.Z);
                if (!first)
                    first = float(point.Z);
            }
        }
        return first;
    }

    /// The floor of \a floors at the height the client's quest data records for the step's point. False without such a
    /// height, or with no floor at it.
    bool PreferQuestPoiFloor(BotGuideStep const& step, uint32 mapId, std::vector<float> const& floors, float& z)
    {
        constexpr float SAME_FLOOR_YD = 3.0f;
        if (floors.empty() || !step.QuestId)
            return false;
        std::optional<float> poiZ = QuestPoiPointHeight(step, mapId);
        if (!poiZ)
            poiZ = QuestPoiHeight(step, mapId);
        if (!poiZ)
            return false;
        float const nearest = std::ranges::min(floors, {}, [&poiZ](float floor) { return std::fabs(floor - *poiZ); });
        if (std::fabs(nearest - *poiZ) > SAME_FLOOR_YD)
            return false;
        z = nearest;
        return true;
    }
}

bool BotGuideMgr::ResolveCoordinate(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, char const** ruleOut,
    uint32* floorCreatureOut) const
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestResolveCoord);
    if (ruleOut)
        *ruleOut = "none";
    if (floorCreatureOut)
        *floorCreatureOut = 0;
    if (!bot || !bot->GetMap() || !step.HasCoordinate())
        return false;

    // A step located on the spawn map of the transport the bot rides is a point in that transport's own frame, on the
    // deck the bot stands on: its world position is read from where the transport is now.
    if (TransportBase const* const transport = bot->GetTransport(); transport && step.HasMapId && step.MapId != bot->GetMapId()
        && transport->GetMapIdForSpawning() >= 0 && step.MapId == uint32(transport->GetMapIdForSpawning()))
    {
        Position const world = transport->GetPositionWithOffset(Position(step.WorldX, step.WorldY, bot->GetTransOffsetZ()));
        x = world.GetPositionX();
        y = world.GetPositionY();
        z = world.GetPositionZ();
        if (ruleOut)
            *ruleOut = "transport-deck";
        return true;
    }

    // The height a walk to this point settled on (SettleStepPoint).
    {
        std::lock_guard<std::mutex> lock(_floorMutex);
        if (auto const it = _settledZ.find({ bot->GetGUID(), &step }); it != _settledZ.end())
        {
            x = step.WorldX;
            y = step.WorldY;
            z = it->second;
            if (ruleOut)
                *ruleOut = "settled";
            return true;
        }
    }

    // Rule 0: the open objective's credit is entering a spawned areatrigger whose reach covers the point: its volume.
    if (PreferCreditAreaTrigger(bot, step, x, y, z))
    {
        if (ruleOut)
            *ruleOut = "credit-areatrigger";
        return true;
    }

    // Rule 0a: the open objective's credit is using a gameobject spawned at the point: the floor it stands on.
    if (PreferCreditObjectFloor(bot, step, x, y, z))
    {
        if (ruleOut)
            *ruleOut = "credit-object";
        return true;
    }

    // Rule 0b: a step naming creatures stands on the floor of its creature spawned near the point.
    if (PreferStepCreatureFloor(bot, step, x, y, z, floorCreatureOut))
    {
        if (ruleOut)
            *ruleOut = "step-creature";
        return true;
    }

    x = step.WorldX;
    y = step.WorldY;

    // Rule 0c: the floor at the height the compiler proved for the point. A target in the air or under water has no
    // floor near that height, and a point the corrections moved keeps the rules below.
    if (step.WorldZ && step.HasWorldCoordinate && (!step.HasMapId || step.MapId == bot->GetMapId()))
    {
        constexpr float COMPILED_FLOOR_YD = 5.0f;
        float floor = 0.0f;
        if (NearestFloorAt(bot, x, y, *step.WorldZ, floor) && std::fabs(floor - *step.WorldZ) <= COMPILED_FLOOR_YD)
        {
            z = floor;
            if (ruleOut)
                *ruleOut = "compiled";
            return true;
        }
    }

    // Rule 1: a step with a UiMap takes a floor at (x, y) the client maps to that UiMap. A zone UiMap
    // (Acherus, map 609 = UiMap 124 at every height) matches the terrain, each deck and the roof alike: of
    // several, the floor a player running to the point would end on - the one the navmesh walks the bot to from
    // where it stands. None walkable (a deck reached by a teleporter, or the bot too far for a complete path):
    // the floor of the step's named target spawn (rule 2's snap), else the floor nearest the bot, re-resolved as
    // it closes in.
    std::vector<FloorProbe> all;
    if (step.LocUiMap)
    {
        ProbeFloors(bot->GetMap(), bot->GetPhaseShift(), x, y, all);
        DropSkyShell(all, bot->GetPositionZ());
        std::vector<float> floors;
        FindFloorsInUiMap(all, step.LocUiMap, floors);
        DropTerrainUnderFloor(all, floors);
        char const* rule = nullptr;
        // An indoor floor can answer another UiMap than the step's zone: the quest data's height is read over every floor.
        std::vector<float> every;
        for (FloorProbe const& probe : all)
            every.push_back(probe.Z);
        if (floors.size() == 1)
        {
            z = floors.front();
            rule = every.size() > 1 && PreferQuestPoiFloor(step, bot->GetMapId(), every, z) ? "quest-poi-floor" : "single";
        }
        else if (PreferTargetFloor(bot, step, floors, z))
            rule = step.Action == BotGuideAction::Objective ? "objective-target" : "named-target";
        else if (PreferHoverFloor(bot, step, floors, z))
            rule = "hover-target";
        else if (PreferAreaTriggerFloor(bot, step, x, y, floors, z))
            rule = "area-trigger";
        else if (PreferQuestPoiFloor(step, bot->GetMapId(), every, z))
            rule = "quest-poi-floor";
        else if (!floors.empty())
        {
            char const* how = nullptr;
            z = ResolveWalkableFloor(bot, step, x, y, floors, &how);
            rule = std::strcmp(how, "walk") ? how : "walkable";
        }
        if (rule)
        {
            if (ruleOut)
                *ruleOut = rule;
            if (all.size() > 1)
                if (ruleOut)
                *ruleOut = rule;
            LogFloorChoice(bot, step, x, y, all, rule, z);
            return true;
        }
    }

    // Rule 2: the step's named target spawns within Bot.Questing.TargetSnapYd of the point. An `objective`
    // step keeps its point (its target gives only the floor).
    if (step.Action != BotGuideAction::Objective)
    {
        float tx, ty, tz;
        if (FindTargetSnap(bot->GetMapId(), step, tx, ty, tz))
        {
            x = tx;
            y = ty;
            z = tz;
            if (ruleOut)
                *ruleOut = "snap";
            if (all.size() > 1)
                LogFloorChoice(bot, step, x, y, all, "snap", z);
            return true;
        }
    }

    // Rule 1 over the floors the client maps to a parent of the step's UiMap - a zone on a continent,
    // whose every floor answers the continent (UiMapIsParentOf). Of several (a tower's floors over the terrain),
    // the one the navmesh walks the bot to, as rule 1 chooses; the terrain under a WMO floor is off the navmesh,
    // so it is not that floor. A single floor is the terrain the probes below already read.
    if (step.LocUiMap)
    {
        std::vector<float> floors;
        FindFloorsInParentUiMap(all, step.LocUiMap, floors);
        size_t const probed = floors.size();
        DropTerrainUnderFloor(all, floors);
        if (floors.size() == 1 && probed > 1)
        {
            z = floors.front();
            if (ruleOut)
                *ruleOut = "single-parent";
            LogFloorChoice(bot, step, x, y, all, "single-parent", z);
            return true;
        }
        if (floors.size() > 1)
        {
            char const* rule = nullptr;
            if (PreferTargetFloor(bot, step, floors, z))
                rule = step.Action == BotGuideAction::Objective ? "objective-target-parent" : "named-target-parent";
            else if (PreferHoverFloor(bot, step, floors, z))
                rule = "hover-target-parent";
            else if (PreferAreaTriggerFloor(bot, step, x, y, floors, z))
                rule = "area-trigger-parent";
            else if (PreferQuestPoiFloor(step, bot->GetMapId(), floors, z))
                rule = "quest-poi-floor-parent";
            else
            {
                char const* how = nullptr;
                z = ResolveWalkableFloor(bot, step, x, y, floors, &how);
                rule = std::strcmp(how, "walk") ? how : "walkable-parent";
            }
            if (ruleOut)
                *ruleOut = rule;
            LogFloorChoice(bot, step, x, y, all, rule, z);
            return true;
        }
    }

    // Rule quest-poi: a step placed at a quest POI with no UiMap takes the floor nearest the POI's own height - the
    // terrain the ground rule reads lies under a building's floor. A floor far from that height is not the POI's.
    if (step.LocSource == BotGuideLocSource::Poi && step.QuestId && !step.LocUiMap)
    {
        constexpr float POI_FLOOR_YD = 5.0f;
        std::optional<float> const poiZ = QuestPoiHeight(step, bot->GetMapId());
        float floor = 0.0f;
        if (poiZ && NearestFloorAt(bot, x, y, *poiZ, floor) && std::fabs(floor - *poiZ) <= POI_FLOOR_YD)
        {
            z = floor;
            if (ruleOut)
                *ruleOut = "quest-poi";
            return true;
        }
    }

    float ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT);

    // A map whose playable floor is far below its (stale) terrain heightmap - Mechagon City's start area
    // is at z -238 under a heightmap at +5 - makes the top-down probe put the target out of reach. When a
    // probe from just above the bot finds a floor within 25 yd of it, that is the floor the step means.
    float const nearGround = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 2.0f);
    // A `|notravel` goal is walked in on the floor the bot is on - a cave floor (Jangolode Mine)
    // lies under the hill the top-down probe finds, whatever the two heights' difference.
    if (std::isfinite(nearGround) && nearGround > -10000.0f && std::fabs(nearGround - bot->GetPositionZ()) <= 25.0f
        && (step.NoTravel || !std::isfinite(ground) || std::fabs(ground - bot->GetPositionZ()) > 25.0f))
        ground = nearGround;

    // Under a sky shell the highest floor left is the ground.
    if (std::isfinite(ground) && ground - bot->GetPositionZ() > SKY_SHELL_YD)
    {
        if (all.empty())
            ProbeFloors(bot->GetMap(), bot->GetPhaseShift(), x, y, all);
        DropSkyShell(all, bot->GetPositionZ());
        if (!all.empty())
            ground = std::ranges::max(all, {}, &FloorProbe::Z).Z;
    }

    if (!std::isfinite(ground) || ground < -10000.0f)
        ground = bot->GetPositionZ();
    z = ground;
    if (ruleOut)
        *ruleOut = "ground";
    if (all.size() > 1)
        LogFloorChoice(bot, step, x, y, all, "ground", z);
    return true;
}

bool BotGuideMgr::NearestFloorAt(Player* bot, float x, float y, float refZ, float& z) const
{
    if (!bot || !bot->GetMap())
        return false;
    std::vector<FloorProbe> all;
    ProbeFloors(bot->GetMap(), bot->GetPhaseShift(), x, y, all);
    if (all.empty())
        return false;
    std::vector<float> floors;
    for (FloorProbe const& f : all)
        floors.push_back(f.Z);
    std::vector<float> standable;
    OnMeshFloors(bot->GetMap(), bot->GetPhaseShift(), x, y, floors, standable);
    z = NearestFloor(standable.empty() ? floors : standable, refZ);
    return true;
}

bool BotGuideMgr::ResolveDungeonFloor(Player* bot, BotGuideStep const& step, float& z, char const** ruleOut) const
{
    if (!bot || !step.HasWorldCoordinate)
        return false;
    float tx, ty, tz;
    bool const target = FindTargetSnap(bot->GetMapId(), step, tx, ty, tz);
    if (!NearestFloorAt(bot, step.WorldX, step.WorldY, target ? tz : bot->GetPositionZ(), z))
        return false;
    if (ruleOut)
        *ruleOut = target ? "any-target" : "any-bot";
    return true;
}

/// A step that names a creature or a gameobject standing past the reach of PreferTargetFloor (a cave's boss or altar, the
/// step's point at the cave's mouth under a hill) means a floor the target is walked to from. A search over the navmesh from the target's spawn
/// tells its piece's floors from the ones it is cut off from (the hill's top). The answer does not depend on where the bot
/// is, so a bot in the air or on the hill resolves the point as one on the ground does. Every floor on that piece, none on
/// it, no way onto it from open sky, or several spawns of the target in range: no choice.
std::vector<float> BotGuideMgr::TargetMeshFloors(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors) const
{
    constexpr float TARGET_MESH_YD = 150.0f;
    constexpr uint32 TARGET_MESH_NODES = 8192;
    constexpr uint32 TARGET_MESH_POLYS = 2048;
    constexpr uint32 TARGET_MESH_RETRY_MS = 60000;
    constexpr float TARGET_FLOOR_HEADING_YD = 5.0f;
    Map* const map = bot->GetMap();
    bool const object = step.Action == BotGuideAction::Click;
    uint32 const targetEntry = object ? step.GameObjectId
        : step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Talk ? step.NpcId : 0u;
    if (floors.size() < 2 || !targetEntry || map->Instanceable())
        return {};
    std::pair<BotGuideStep const*, uint32> const key(&step, map->GetId());
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::mutex> lock(_floorMutex);
        auto const it = _targetMeshCache.find(key);
        if (it != _targetMeshCache.end() && (it->second.Final || getMSTimeDiff(it->second.AtMs, now) < TARGET_MESH_RETRY_MS))
            return it->second.Kept;
    }

    MeshFloors answer;
    answer.AtMs = now;
    answer.Final = true;
    BotSpawnIndex::Spawn const* spawn = nullptr;
    uint32 spawns = 0;
    for (BotSpawnIndex::Spawn const& s : (object ? BotSpawnIndex::GameObjects() : BotSpawnIndex::Creatures()).Of(targetEntry))
        if (s.Map == map->GetId() && std::hypot(s.X - x, s.Y - y) < TARGET_MESH_YD)
        {
            spawn = &s;
            ++spawns;
        }
    if (spawns == 1)
    {
        map->LoadGridsInRange(x, y, TARGET_MESH_YD);
        std::vector<float> onMesh;
        OnMeshFloors(map, bot->GetPhaseShift(), x, y, floors, onMesh);
        answer.Final = !onMesh.empty();
        G3D::Vector3 const target(spawn->X, spawn->Y, spawn->Z);
        PathGenerator path(bot);
        std::vector<float> joined;
        uint32 cut = 0;
        for (float const h : onMesh)
        {
            G3D::Vector3 const floor(x, y, h);
            PathGenerator::LongPathResult const r = path.SearchLongPath(target, floor, TARGET_MESH_NODES, TARGET_MESH_POLYS);
            if (r.Reached)
                joined.push_back(h);
            else if (r.OffIsland() || path.EndIsCutOff(target, floor))
                ++cut;
            else
                answer.Final = false;
        }
        if (cut && !joined.empty() && cut + joined.size() == onMesh.size())
        {
            // The heading only orders the search; a bot at the point has none.
            G3D::Vector3 from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            if (std::hypot(from.x - x, from.y - y) < TARGET_FLOOR_HEADING_YD)
                from.x = x + TARGET_FLOOR_HEADING_YD;
            for (float const h : joined)
            {
                float ex = 0.0f, ey = 0.0f, ez = 0.0f;
                std::string why;
                if (sBotTravelMgr->CutBackToOpenSky(bot, from, x, y, h, ex, ey, ez, why))
                    answer.Kept.push_back(h);
            }
        }
    }

    std::lock_guard<std::mutex> lock(_floorMutex);
    return (_targetMeshCache[key] = std::move(answer)).Kept;
}

/// Rule 1's choice among several floors, cached per (bot, step) while the bot stays within
/// UI_FLOOR_RECHECK_YD of where it was made and for at most UI_FLOOR_RECHECK_MS: each floor costs a path query.
/// The candidates are the floors a walker stands on and reaches (OnMeshFloors), chosen by the walk from the
/// ground under the bot (WalkOrigin), never by the bot's own height. None walkable: the floor of the step's named target
/// spawn, else the candidate nearest the height of that ground (\a how says which). A step whose named creature stands on the
/// navmesh piece of some of the floors only (TargetMeshFloors) weighs just those.
float BotGuideMgr::ResolveWalkableFloor(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors,
    char const** how) const
{
    constexpr float UI_FLOOR_RECHECK_YD = 10.0f;
    constexpr uint32 UI_FLOOR_RECHECK_MS = 5000;
    uint32 const now = getMSTime();
    std::pair<ObjectGuid, BotGuideStep const*> const key(bot->GetGUID(), &step);
    {
        std::lock_guard<std::mutex> lock(_floorMutex);
        auto const it = _floorCache.find(key);
        if (it != _floorCache.end() && getMSTimeDiff(it->second.AtMs, now) < UI_FLOOR_RECHECK_MS
            && bot->GetExactDist(it->second.FromX, it->second.FromY, it->second.FromZ) <= UI_FLOOR_RECHECK_YD)
        {
            if (how)
                *how = it->second.How;
            return it->second.Z;
        }
    }

    Map* const map = bot->GetMap();
    std::vector<float> standable;
    OnMeshFloors(map, bot->GetPhaseShift(), x, y, floors, standable);
    std::vector<float> const& candidates = standable.empty() ? floors : standable;
    G3D::Vector3 origin;
    bool projected = false;
    bool const hasOrigin = WalkOrigin(bot, x, y, origin, projected);
    if (!hasOrigin)
        origin = G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());

    // With no walk to any floor, the trip gets there by air: the flight lands at an open-sky point and walks the target's
    // navmesh from it (BotTravelMgr::CutBackToOpenSky). A floor whose navmesh piece is cut off from open sky (a sealed
    // pocket in the rock between a cave's levels) is one no flight lands for and no walk reaches, so of the on-mesh floors
    // nearest \a refZ first, the first the flight planner reaches is taken; none: the nearest, as before. The navmesh tile
    // of a point far from the bot loads with its grid: without it no floor reads as on the mesh, and the bot's own height
    // would choose among floors no walk or flight reaches.
    bool skippedSealed = false;
    auto nearestReachable = [&](float refZ)
    {
        std::vector<float> onMesh = standable;
        if (onMesh.empty() && floors.size() > 1)
        {
            map->LoadGrid(x, y);
            OnMeshFloors(map, bot->GetPhaseShift(), x, y, floors, onMesh);
        }
        if (onMesh.size() < 2)
            return NearestFloor(onMesh.empty() ? candidates : onMesh, refZ);
        std::vector<float> order = onMesh;
        std::sort(order.begin(), order.end(), [refZ](float a, float b) { return std::fabs(a - refZ) < std::fabs(b - refZ); });
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        for (float const h : order)
        {
            float ex = 0.0f, ey = 0.0f, ez = 0.0f;
            std::string why;
            if (sBotTravelMgr->CutBackToOpenSky(bot, from, x, y, h, ex, ey, ez, why))
                return h;
            skippedSealed = true;
        }
        skippedSealed = false;
        return order.front();
    };

    float z = 0.0f;
    char const* rule = "walk";
    std::vector<float> const targetMesh = TargetMeshFloors(bot, step, x, y, floors);
    if (!targetMesh.empty())
    {
        rule = "target-mesh";
        if (!hasOrigin || !FindWalkableFloor(bot, origin, x, y, targetMesh, z))
            z = NearestFloor(targetMesh, origin.z);
    }
    else if (!hasOrigin || !FindWalkableFloor(bot, origin, x, y, candidates, z))
    {
        float tx, ty, tz;
        if (FindTargetSnap(bot->GetMapId(), step, tx, ty, tz))
        {
            z = nearestReachable(tz);
            rule = skippedSealed ? "fallback-target-sky" : "fallback-target";
        }
        else
        {
            z = nearestReachable(origin.z);
            rule = hasOrigin ? (skippedSealed ? "fallback-ground-sky" : "fallback-ground") : (skippedSealed ? "fallback-bot-sky" : "fallback-bot");
        }
    }
    if (standable.empty() && targetMesh.empty())
        rule = rule[0] == 'w' ? "walk-offmesh" : rule;
    if (how)
        *how = rule;

    std::lock_guard<std::mutex> lock(_floorMutex);
    if (_floorCache.size() > 4096)
        _floorCache.clear();
    _floorCache[key] = { z, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), now, rule };
    return z;
}

/// Diagnostic: one Guide.step.floor event per (bot, step) per FLOOR_DIAG_MS for a step point with more than one
/// floor at its (x, y) - every floor, the UiMap it maps to, the navmesh path the bot has to it, and the z rule 1 chose.
/// Under Bot.Questing.Debug only: each row costs a path query per floor, and a city step has floors at every point.
void BotGuideMgr::LogFloorChoice(Player* bot, BotGuideStep const& step, float x, float y, std::vector<BotGuideFloorProbe> const& all,
    char const* rule, float chosenZ) const
{
    if (!sBotConfig->Questing.Debug)
        return;
    constexpr uint32 FLOOR_DIAG_MS = 30000;
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::mutex> lock(_floorMutex);
        auto const [it, inserted] = _floorDiagAt.try_emplace({ bot->GetGUID(), &step }, now);
        if (!inserted)
        {
            if (getMSTimeDiff(it->second, now) < FLOOR_DIAG_MS)
                return;
            it->second = now;
        }
        if (_floorDiagAt.size() > 4096)
            _floorDiagAt.clear();
    }

    // Each floor's walk from the ground under the bot (WalkOrigin), the walk ResolveWalkableFloor judges.
    G3D::Vector3 origin(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    bool projected = false;
    bool const hasOrigin = WalkOrigin(bot, x, y, origin, projected);
    std::vector<float> zs, standable;
    for (BotGuideFloorProbe const& f : all)
        zs.push_back(f.Z);
    OnMeshFloors(bot->GetMap(), bot->GetPhaseShift(), x, y, zs, standable);
    std::string list;
    for (BotGuideFloorProbe const& f : all)
    {
        PathGenerator path(bot);
        path.CalculatePath(origin.x, origin.y, origin.z, x, y, f.Z, false);
        Movement::PointsArray const& pts = path.GetPath();
        float len = 0.0f;
        for (size_t i = 1; i < pts.size(); ++i)
            len += (pts[i] - pts[i - 1]).length();
        float const endOff = pts.empty() ? -1.0f : (pts.back() - G3D::Vector3(x, y, f.Z)).length();
        if (!list.empty())
            list += "; ";
        list += Trinity::StringFormat("z {:.2f} ui {}{} mesh {} path {} len {:.1f} end_off {:.1f}", f.Z, f.UiMap,
            f.UiMap == step.LocUiMap ? "*" : UiMapIsParentOf(f.UiMap, step.LocUiMap) ? "^" : "",
            uint32(std::find(standable.begin(), standable.end(), f.Z) != standable.end()), uint32(path.GetPathType()), len, endOff);
    }
    BotEvent("Guide", "step", "floor").Bot(bot).UInt("zygor_step", step.Order).UInt("step_id", step.StepId).UInt("quest", step.QuestId)
        .Real("x", x).Real("y", y).UInt("uimap", step.LocUiMap).Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY())
        .Real("from_z", bot->GetPositionZ()).Bool("origin_found", hasOrigin).Bool("origin_projected", projected)
        .Real("origin_x", origin.x).Real("origin_y", origin.y).Real("origin_z", origin.z)
        .Bool("flying", bot->IsFlying()).Str("floors", list).Str("rule", rule).Real("z", chosenZ).Emit();
}

uint32 BotGuideMgr::GetQuestStarter(uint32 questId) const
{
    std::vector<uint32> const& entries = GetQuestStarters(questId);
    return entries.empty() ? 0 : entries.front();
}

std::vector<uint32> const& BotGuideMgr::GetQuestStarters(uint32 questId) const
{
    static std::vector<uint32> const none;
    auto itr = _questStarters.find(questId);
    return itr == _questStarters.end() ? none : itr->second;
}

uint32 BotGuideMgr::GetQuestEnder(uint32 questId) const
{
    for (auto const& entry : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        return entry.second;
    return 0;
}

uint32 BotGuideMgr::GetQuestStarterGameObject(uint32 questId) const
{
    std::vector<uint32> const& entries = GetQuestStarterGameObjects(questId);
    return entries.empty() ? 0 : entries.front();
}

std::vector<uint32> const& BotGuideMgr::GetQuestStarterGameObjects(uint32 questId) const
{
    static std::vector<uint32> const none;
    auto itr = _questGoStarters.find(questId);
    return itr == _questGoStarters.end() ? none : itr->second;
}

bool BotGuideMgr::HasAdventureMapStarter(uint32 questId) const
{
    return _adventureMapQuests.contains(questId) && !sPreyHuntMgr->IsHuntQuest(questId);
}

uint32 BotGuideMgr::GetQuestStarterItem(uint32 questId) const
{
    auto itr = _questItemStarters.find(questId);
    return itr == _questItemStarters.end() ? 0 : itr->second;
}

uint32 BotGuideMgr::GetQuestEnderGameObject(uint32 questId) const
{
    for (auto const& entry : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
        return entry.second;
    return 0;
}
