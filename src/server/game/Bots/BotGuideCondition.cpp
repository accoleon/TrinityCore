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
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotRouter.h"
#include "AchievementMgr.h"
#include "ConditionMgr.h"
#include "CriteriaHandler.h"
#include "DatabaseEnv.h"
#include "GameEventMgr.h"
#include "PhaseShift.h"
#include "DB2Stores.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "Scenario.h"
#include "SpellAuras.h"
#include "StartupQuery.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <map>
#include <set>
#include <unordered_map>

namespace
{
    struct KindName { char const* Name; BotGuideCondKind Kind; };
    constexpr KindName KindNames[] =
    {
        { "unparsed", BotGuideCondKind::Unparsed }, { "never", BotGuideCondKind::Never }, { "future", BotGuideCondKind::Future },
        { "quest_completed", BotGuideCondKind::QuestCompleted }, { "quest_active", BotGuideCondKind::QuestActive },
        { "quest_ready", BotGuideCondKind::QuestReady }, { "currency", BotGuideCondKind::Currency },
        { "currency_max", BotGuideCondKind::CurrencyMax }, { "item", BotGuideCondKind::Item },
        { "objective_remaining", BotGuideCondKind::ObjectiveRemaining }, { "renown", BotGuideCondKind::Renown },
        { "faction", BotGuideCondKind::Faction }, { "race", BotGuideCondKind::Race }, { "class", BotGuideCondKind::Class },
        { "spec", BotGuideCondKind::Spec }, { "gender", BotGuideCondKind::Gender }, { "level", BotGuideCondKind::Level },
        { "skill", BotGuideCondKind::Skill }, { "reputation_rank", BotGuideCondKind::ReputationRank },
        { "reputation_value", BotGuideCondKind::ReputationValue }, { "area_zone", BotGuideCondKind::AreaZone },
        { "area_sub", BotGuideCondKind::AreaSub }, { "aura", BotGuideCondKind::Aura },
        { "in_vehicle", BotGuideCondKind::InVehicle }, { "in_scenario", BotGuideCondKind::InScenario },
        { "walking", BotGuideCondKind::Walking }, { "indoors", BotGuideCondKind::Indoors },
        { "chromie_time", BotGuideCondKind::ChromieTime }, { "achievement", BotGuideCondKind::Achievement },
        { "phase", BotGuideCondKind::Phase }, { "spell_known", BotGuideCondKind::SpellKnown },
        { "game_event", BotGuideCondKind::GameEvent }, { "ui_map", BotGuideCondKind::UiMap },
        { "player_condition", BotGuideCondKind::PlayerCondition },
        { "world_state_expression", BotGuideCondKind::WorldStateExpression },
        { "always", BotGuideCondKind::Always }, { "money", BotGuideCondKind::Money }, { "wmo_area", BotGuideCondKind::WmoArea },
        { "heroic_dung", BotGuideCondKind::HeroicDung }, { "chromie_policy", BotGuideCondKind::ChromiePolicy },
        { "scenario_criteria", BotGuideCondKind::ScenarioCriteria },
    };

    constexpr size_t KindCount = size_t(BotGuideCondKind::Count_);
    // [role][kind][False/True/Unknown]
    std::array<std::array<std::array<std::atomic<uint64>, 3>, KindCount>, 3> Counters;
    std::atomic<uint64> RowsSinceLog{ 0 };

    // Compare with the guide's op; a NULL op is "> 0". Returns Unknown for an op it does not know.
    BotCondValue Compare(int64 have, std::string const& op, bool hasWant, int32 want)
    {
        if (op.empty())
            return have > 0 ? BotCondValue::True : BotCondValue::False;
        if (!hasWant)
            return BotCondValue::Unknown;
        bool r;
        if (op == ">") r = have > want;
        else if (op == ">=") r = have >= want;
        else if (op == "<") r = have < want;
        else if (op == "<=") r = have <= want;
        else if (op == "==") r = have == want;
        else if (op == "~=" || op == "!=") r = have != want;
        else return BotCondValue::Unknown;
        return r ? BotCondValue::True : BotCondValue::False;
    }

    BotCondValue B(bool v) { return v ? BotCondValue::True : BotCondValue::False; }

    // A `chromie_time` row on the real Player, negate applied: arg1 = the UIChromieTimeExpansionInfo id the bot's
    // timeline must equal (Zygor's chromietime() == ERA), a bare row = in any timeline. A bot below
    // Player::ChromieTimeMinLevel cannot hold a timeline: with \a lowLevelTrue its row is true, whatever the negate.
    BotCondValue ChromieTimeRow(Player* bot, BotGuideStepCondition const& c, bool lowLevelTrue)
    {
        if (lowLevelTrue && bot->GetLevel() < Player::ChromieTimeMinLevel)
            return BotCondValue::True;
        int32 const timeline = bot->m_activePlayerData->UiChromieTimeExpansionID;
        bool const in = c.HasArg1 ? timeline == c.Arg1 : timeline != 0;
        return B(in != c.Negate);
    }

    /// A progress bar's progress in the unit a guide row's count \a asked is written in: percent, or the number of parts
    /// done when every part counts once and \a asked is below any part's weight (RestedXP's `.complete 90837,1,3`).
    int32 BarProgress(Player* bot, Quest const& quest, QuestObjective const& bar, int32 asked)
    {
        int32 parts = 0, done = 0;
        bool countsParts = asked >= 1;
        for (QuestObjective const& part : quest.GetObjectives())
        {
            if (!(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
                continue;
            ++parts;
            countsParts = countsParts && part.Amount == 1 && float(asked) < part.ProgressBarWeight;
            if (bot->IsQuestObjectiveComplete(quest.GetQuestId(), part.ID))
                ++done;
        }
        return countsParts && asked <= parts ? done : bot->GetQuestObjectiveData(bar);
    }

    BotCondValue EvalRaw(Player* bot, uint32 ownQuest, BotGuideStepCondition const& c)
    {
        using K = BotGuideCondKind;
        uint32 const a1 = uint32(c.Arg1);
        switch (c.KindId)
        {
            case K::Never: return BotCondValue::False;
            case K::Future: return BotCondValue::True;
            case K::QuestCompleted:
                if (!c.HasArg1) return BotCondValue::Unknown;
                return B(bot->GetQuestStatus(a1) == QUEST_STATUS_REWARDED || bot->IsQuestRewarded(a1));
            case K::QuestActive:
            {
                // bare `questpossible` is compiled with the record's own quest in arg1; tolerate NULL.
                uint32 const q = c.HasArg1 ? a1 : ownQuest;
                if (!q) return BotCondValue::Unknown;
                QuestStatus const st = bot->GetQuestStatus(q);
                return B(st != QUEST_STATUS_NONE && st != QUEST_STATUS_REWARDED && !bot->IsQuestRewarded(q));
            }
            case K::QuestReady:
                if (!c.HasArg1) return BotCondValue::Unknown;
                return B(bot->GetQuestStatus(a1) == QUEST_STATUS_COMPLETE);
            case K::Currency:
                if (!c.HasArg1) return BotCondValue::Unknown;
                return Compare(bot->GetCurrencyQuantity(a1), c.Op, c.HasArg2, c.Arg2);
            case K::CurrencyMax:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                CurrencyTypesEntry const* cur = sCurrencyTypesStore.LookupEntry(a1);
                if (!cur) return BotCondValue::Unknown;
                return Compare(bot->GetCurrencyMaxQuantity(cur), c.Op, c.HasArg2, c.Arg2);
            }
            case K::Item:
                // bags only (no bank): the addon's itemcount reads bags + carried keyring too, not the bank.
                if (!c.HasArg1) return BotCondValue::Unknown;
                return Compare(bot->GetItemCount(a1, false), c.Op, c.HasArg2, c.Arg2);
            case K::ObjectiveRemaining:
            {
                if (!c.HasArg1 || !c.HasArg2 || !c.HasArg3) return BotCondValue::Unknown;
                Quest const* quest = sObjectMgr->GetQuestTemplate(a1);
                if (!quest) return BotCondValue::Unknown;
                if (bot->GetQuestStatus(a1) == QUEST_STATUS_REWARDED || bot->IsQuestRewarded(a1))
                    return Compare(0, c.Op, true, c.Arg3);
                if (bot->GetQuestStatus(a1) == QUEST_STATUS_NONE)
                    return BotCondValue::Unknown;   // not in the log: no progress to read
                QuestObjective const* guideObjective = GetGuideQuestObjective(quest, c.Arg2);
                if (!guideObjective)
                    return BotCondValue::Unknown;
                QuestObjective const& obj = *guideObjective;
                // A progress bar's remaining is the percent it lacks, never 0 until the core counts it full.
                if (obj.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
                {
                    int32 const remaining = IsGuideQuestObjectiveDone(bot, a1, obj)
                        ? 0 : std::max<int32>(1, 100 - BarProgress(bot, *quest, obj, 100 - c.Arg3));
                    return Compare(remaining, c.Op, true, c.Arg3);
                }
                // An objective that feeds a progress bar is 0 remaining once the core counts it done.
                if ((obj.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) && IsGuideQuestObjectiveDone(bot, a1, obj))
                    return Compare(0, c.Op, true, c.Arg3);
                // A flag objective (an areatrigger, a criteria tree) is 1 remaining until the core counts it complete.
                if (obj.IsStoringFlag())
                    return Compare(bot->IsQuestObjectiveComplete(a1, obj.ID) ? 0 : 1, c.Op, true, c.Arg3);
                if (!obj.IsStoringValue())
                    return BotCondValue::Unknown;
                int32 const remaining = std::max<int32>(0, obj.Amount - bot->GetQuestObjectiveData(obj));
                return Compare(remaining, c.Op, true, c.Arg3);
            }
            case K::Renown:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                FactionEntry const* f = sFactionStore.LookupEntry(a1);
                if (!f) return BotCondValue::Unknown;
                return Compare(bot->GetReputationMgr().GetRenownLevel(f), c.Op, c.HasArg2, c.Arg2);
            }
            case K::Faction: return c.HasArg1 ? B(int32(bot->GetTeamId()) == c.Arg1) : BotCondValue::Unknown;
            case K::Race: return c.HasArg1 ? B(int32(bot->GetRace()) == c.Arg1) : BotCondValue::Unknown;
            case K::Class: return c.HasArg1 ? B(int32(bot->GetClass()) == c.Arg1) : BotCondValue::Unknown;
            case K::Spec: return c.HasArg1 ? B(int32(bot->GetPrimarySpecialization()) == c.Arg1) : BotCondValue::Unknown;
            case K::Gender: return c.HasArg1 ? B(int32(bot->GetNativeGender()) + 2 == c.Arg1) : BotCondValue::Unknown;
            case K::Level: return Compare(bot->GetLevel(), c.Op, c.HasArg2, c.Arg2);
            case K::Skill:
                if (!c.HasArg1) return BotCondValue::Unknown;
                return Compare(bot->GetSkillValue(a1), c.Op, c.HasArg2, c.Arg2);
            case K::ReputationRank:
            {
                if (!c.HasArg1 || !sFactionStore.LookupEntry(a1)) return BotCondValue::Unknown;
                return Compare(int32(bot->GetReputationRank(a1)) + 1, c.Op, c.HasArg2, c.Arg2);   // ReputationRank is 0-based
            }
            case K::ReputationValue:
            {
                if (!c.HasArg1 || !sFactionStore.LookupEntry(a1)) return BotCondValue::Unknown;
                return Compare(bot->GetReputationMgr().GetReputation(a1), c.Op, c.HasArg2, c.Arg2);
            }
            case K::AreaZone: return c.HasArg1 ? B(bot->GetZoneId() == a1) : BotCondValue::Unknown;
            case K::AreaSub: return c.HasArg1 ? B(bot->GetAreaId() == a1) : BotCondValue::Unknown;
            case K::Aura:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                Aura const* aura = bot->GetAura(a1);
                if (!aura) return BotCondValue::False;
                return B(!c.HasArg2 || aura->GetStackAmount() >= c.Arg2);
            }
            case K::InVehicle: return B(bot->GetVehicle() != nullptr);
            case K::InScenario:
            {
                Scenario const* sc = bot->GetScenario();
                if (!c.HasArg1) return B(sc != nullptr);
                return B(sc && sc->GetEntry() && int32(sc->GetEntry()->ID) == c.Arg1);
            }
            // RXP's `.scenario <step>,<criteria>[,<max>]`: done once the step is completed or the scenario has moved past it,
            // or the criteria tree is completed or (arg3) its quantity reaches the threshold. False outside that scenario.
            case K::ScenarioCriteria:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                ScenarioStepEntry const* step = sScenarioStepStore.LookupEntry(a1);
                if (!step) return BotCondValue::Unknown;
                Scenario* sc = bot->GetScenario();
                if (!sc || !sc->GetEntry() || sc->GetEntry()->ID != step->ScenarioID) return BotCondValue::False;
                if (sc->GetStepState(step) == SCENARIO_STEP_DONE || sc->IsCompletedStep(step)) return BotCondValue::True;
                ScenarioStepEntry const* current = sc->GetStep();
                if (current && !step->IsBonusObjective() && !current->IsBonusObjective() && current->OrderIndex > step->OrderIndex)
                    return BotCondValue::True;
                uint32 const treeId = c.HasArg2 && c.Arg2 ? uint32(c.Arg2) : step->Criteriatreeid;
                if (!sCriteriaMgr->GetCriteriaTree(treeId)) return BotCondValue::Unknown;
                if (sc->IsCompletedCriteriaTreeById(treeId)) return BotCondValue::True;
                return B(c.HasArg3 && sc->GetCriteriaTreeQuantity(treeId) >= uint64(std::max<int32>(c.Arg3, 0)));
            }
            case K::Walking: return B(!bot->IsFlying());
            case K::Indoors: return B(!bot->IsOutdoors());
            // the raw reading (the caller applies the negate); a bot below the minimum level reads true either way
            case K::ChromieTime:
                return B((ChromieTimeRow(bot, c, true) == BotCondValue::True) != c.Negate);
            case K::Achievement:
                if (!c.HasArg1) return BotCondValue::Unknown;
                if (c.HasArg2) return BotCondValue::Unknown;    // per-criteria progress is not read
                return B(bot->HasAchieved(a1));
            // The kinds the compilers resolve offline to an id the server checks directly.
            case K::Phase: return c.HasArg1 ? B(bot->GetPhaseShift().HasPhase(a1)) : BotCondValue::Unknown;
            case K::SpellKnown: return c.HasArg1 ? B(bot->HasSpell(a1)) : BotCondValue::Unknown;
            case K::GameEvent: return c.HasArg1 ? B(sGameEventMgr->IsActiveEvent(uint16(a1))) : BotCondValue::Unknown;
            case K::UiMap:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                // The zones' boxes overlap (the Peak of Serenity lies in Townlong Steppes' box too): the area decides first.
                if (sBotRouter->UiMapOf(bot) == a1)
                    return BotCondValue::True;
                uint32 ui = 0;
                // areaId 0, like the router's ResolveUiMap: an AreaID-0 assignment outranks a matching one
                if (!DB2Manager::GetUiMapPosition(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), int32(bot->GetMapId()),
                        0, 0, 0, UI_MAP_SYSTEM_WORLD, false, &ui) || !ui)
                    return BotCondValue::Unknown;
                return B(ui == a1);
            }
            case K::PlayerCondition:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                PlayerConditionEntry const* pc = sPlayerConditionStore.LookupEntry(a1);
                if (!pc) return BotCondValue::Unknown;
                return B(ConditionMgr::IsPlayerMeetingCondition(bot, pc));
            }
            case K::WorldStateExpression:
            {
                if (!c.HasArg1) return BotCondValue::Unknown;
                WorldStateExpressionEntry const* wse = sWorldStateExpressionStore.LookupEntry(a1);
                if (!wse) return BotCondValue::Unknown;
                return B(ConditionMgr::IsMeetingWorldStateExpression(bot->GetMap(), wse));
            }
            case K::Always: return BotCondValue::True;
            case K::Money: return Compare(int64(bot->GetMoney()), c.Op, c.HasArg2, c.Arg2);
            case K::WmoArea:
            {
                // arg1 is the lowest WMOAreaTable id of a room name; several rows share a name, so compare names.
                if (!c.HasArg1) return BotCondValue::Unknown;
                WMOAreaTableEntry const* want = sWMOAreaTableStore.LookupEntry(a1);
                if (!want) return BotCondValue::Unknown;
                WmoLocation const* w = bot->GetCurrentWmo();
                if (!w) return BotCondValue::False;
                WMOAreaTableEntry const* have = DB2Manager::GetWMOAreaTable(w->RootId, w->NameSetId, w->GroupId, true);
                if (!have) return BotCondValue::False;
                return B(strcmp(have->AreaName[DEFAULT_LOCALE], want->AreaName[DEFAULT_LOCALE]) == 0);
            }
            // Zygor's heroic_dung() (no argument) - the dungeon the bot stands in is on a heroic
            // difficulty (Map::IsHeroic); unknown outside a dungeon.
            case K::HeroicDung:
            {
                Map const* map = bot->GetMap();
                if (!map || !map->IsDungeon()) return BotCondValue::Unknown;
                return B(map->IsHeroic());
            }
            // The timeline Bot.ChromieTime.Expansion resolves to is the row's UIChromieTimeExpansionInfo id (arg1, else
            // arg2); off is false.
            case K::ChromiePolicy:
            {
                if (!c.HasArg1 && !c.HasArg2) return BotCondValue::Unknown;
                int32 const want = c.HasArg1 ? c.Arg1 : c.Arg2;
                int32 const policy = sBotMgr->GetChromieTimePolicyExpansion();
                return B(policy != 0 && policy == want);
            }
            case K::Unparsed:
            case K::Unknown:
            default: return BotCondValue::Unknown;
        }
    }

    char const* ValueName(BotCondValue v) { return v == BotCondValue::True ? "true" : v == BotCondValue::False ? "false" : "unknown"; }

    // `bot` (traces only) adds, for wmo_area, the target room name and the bot's current WMO area.
    std::string Describe(BotGuideStepCondition const& c, Player* bot = nullptr)
    {
        std::string s = std::string(c.Negate ? "not " : "") + c.Kind;
        if (c.HasArg1) s += Trinity::StringFormat(" {}", c.Arg1);
        if (c.HasArg2) s += Trinity::StringFormat(",{}", c.Arg2);
        if (c.HasArg3) s += Trinity::StringFormat(",{}", c.Arg3);
        if (!c.Op.empty()) s += " " + c.Op;
        if (bot && c.KindId == BotGuideCondKind::WmoArea)
        {
            WMOAreaTableEntry const* want = c.HasArg1 ? sWMOAreaTableStore.LookupEntry(uint32(c.Arg1)) : nullptr;
            s += Trinity::StringFormat(" [target '{}'", want ? want->AreaName[DEFAULT_LOCALE] : "?");
            WmoLocation const* w = bot->GetCurrentWmo();
            WMOAreaTableEntry const* have = w ? DB2Manager::GetWMOAreaTable(w->RootId, w->NameSetId, w->GroupId, true) : nullptr;
            if (have)
                s += Trinity::StringFormat("; bot in wmo area {} '{}']", have->ID, have->AreaName[DEFAULT_LOCALE]);
            else
                s += "; bot in wmo area none]";
        }
        return s;
    }
}

BotGuideCondKind ParseBotGuideCondKind(std::string const& kind)
{
    for (KindName const& k : KindNames)
        if (kind == k.Name)
            return k.Kind;
    return BotGuideCondKind::Unknown;
}

char const* BotGuideCondKindName(BotGuideCondKind kind)
{
    for (KindName const& k : KindNames)
        if (k.Kind == kind)
            return k.Name;
    return "unknown_kind";
}

namespace
{
    BotCondValue EvaluateRow(Player* bot, uint32 ownQuest, BotGuideStepCondition const& cond)
    {
        BotCondValue v = EvalRaw(bot, ownQuest, cond);
        if (v != BotCondValue::Unknown && cond.Negate)
            v = v == BotCondValue::True ? BotCondValue::False : BotCondValue::True;
        return v;
    }

    std::array<std::unordered_map<uint32, BotConditionRows>, 2> ConditionStore;   // [owner][cond_id]
}

static StartupQuery<CharacterDatabaseConnection> BotConditionQuery(CharacterDatabase, 65,
    "SELECT owner, cond_id, alt, kind, arg1, arg2, arg3, op, negate, raw FROM bot_condition ORDER BY owner, cond_id, alt");

void LoadBotConditions()
{
    uint32 const t0 = getMSTime();
    for (auto& m : ConditionStore)
        m.clear();
    std::array<uint64, 2> rows{};
    std::map<std::string, uint64> unknownKinds;
    std::map<std::string, uint64> unknownOwners;
    if (QueryResult r = BotConditionQuery.Get())
    {
        do
        {
            Field* f = r->Fetch();
            std::string const owner = f[0].GetString();
            size_t o;
            if (owner == "guide") o = size_t(BotConditionOwner::Guide);
            else if (owner == "travel") o = size_t(BotConditionOwner::Travel);
            else { ++unknownOwners[owner]; continue; }
            BotGuideStepCondition c;
            c.Alt = f[2].GetUInt16();
            c.Kind = f[3].GetString();
            c.KindId = ParseBotGuideCondKind(c.Kind);
            if (c.KindId == BotGuideCondKind::Unknown)
                ++unknownKinds[owner + "/" + c.Kind];
            if (!f[4].IsNull()) { c.HasArg1 = true; c.Arg1 = f[4].GetInt32(); }
            if (!f[5].IsNull()) { c.HasArg2 = true; c.Arg2 = f[5].GetInt32(); }
            if (!f[6].IsNull()) { c.HasArg3 = true; c.Arg3 = f[6].GetInt32(); }
            c.Op = f[7].IsNull() ? std::string() : f[7].GetString();
            c.Negate = f[8].GetUInt8() != 0;
            c.Raw = f[9].IsNull() ? std::string() : f[9].GetString();
            ConditionStore[o][f[1].GetUInt32()].push_back(std::move(c));
            ++rows[o];
        } while (r->NextRow());
    }
    for (auto const& [kind, n] : unknownKinds)
        BotEvent("Debug", "startup", "conditions").By("framework").Str("problem", "unknown_kind").Str("kind", kind).UInt("rows", n).Emit();
    for (auto const& [owner, n] : unknownOwners)
        BotEvent("Debug", "startup", "conditions").By("framework").Str("problem", "unknown_owner").Str("owner", owner).UInt("rows", n).Emit();
    BotEvent("Debug", "startup", "conditions").By("framework").UInt("guide_rows", rows[0]).UInt("guide_conditions", ConditionStore[0].size())
        .UInt("travel_rows", rows[1]).UInt("travel_conditions", ConditionStore[1].size()).UInt("unknown_kinds", unknownKinds.size())
        .UInt("ms", getMSTimeDiff(t0, getMSTime())).Emit();
}

BotConditionRows const* FindBotCondition(BotConditionOwner owner, uint32 condId)
{
    auto const& m = ConditionStore[size_t(owner)];
    auto itr = m.find(condId);
    return itr == m.end() ? nullptr : &itr->second;
}

bool EvaluateBotConditionRows(Player* bot, BotConditionRows const& rows, bool unknownValue, uint32 ownQuest)
{
    if (rows.empty())
        return true;
    // The rows of one alt are one run (LoadBotConditions reads ORDER BY owner, cond_id, alt): one pass, no allocation.
    for (size_t i = 0; i < rows.size();)
    {
        uint32 const alt = rows[i].Alt;
        bool ok = true;
        for (; i < rows.size() && rows[i].Alt == alt; ++i)
        {
            if (!ok)
                continue;                   // this alt already failed
            BotCondValue const v = EvaluateRow(bot, ownQuest, rows[i]);
            ok = v == BotCondValue::Unknown ? unknownValue : v == BotCondValue::True;
        }
        if (ok)
            return true;
    }
    return false;
}

QuestObjective const* GetGuideQuestObjective(Quest const* quest, int32 index)
{
    if (!quest || index < 1)
        return nullptr;
    if (index >= FIRST_GUIDE_OBJECTIVE_ID)
    {
        auto const itr = std::ranges::find(quest->GetObjectives(), uint32(index), &QuestObjective::ID);
        return itr != quest->GetObjectives().end() ? &*itr : nullptr;
    }
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN)
            continue;
        if (--index == 0)
            return &objective;
    }
    return nullptr;
}

bool IsGuideQuestObjectiveDone(Player* bot, uint32 questId, QuestObjective const& objective)
{
    if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR || objective.StorageIndex < 0)
        return bot->IsQuestObjectiveComplete(questId, objective.ID);
    // A flag objective (an areatrigger, a criteria tree) carries Amount 0: its stored flag is the only done test.
    if (objective.IsStoringFlag() ? bot->IsQuestObjectiveComplete(questId, objective.ID)
                                  : bot->GetQuestObjectiveData(objective) >= objective.Amount)
        return true;
    if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;
    for (QuestObjective const& bar : quest->GetObjectives())
        if (bar.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            return bot->IsQuestObjectiveComplete(questId, bar.ID);
    return false;
}

bool EvaluateBotGuideJumpCondition(Player* bot, BotConditionRows const& rows, std::string* trace)
{
    if (rows.empty())
        return true;
    int32 const timeline = bot->m_activePlayerData->UiChromieTimeExpansionID;
    for (size_t i = 0; i < rows.size();)
    {
        uint32 const alt = rows[i].Alt;
        bool ok = true;
        std::string held;
        for (; i < rows.size() && rows[i].Alt == alt; ++i)
        {
            if (!ok)
                continue;
            BotGuideStepCondition const& c = rows[i];
            BotCondValue v;
            if (c.KindId == BotGuideCondKind::ChromieTime)
                v = ChromieTimeRow(bot, c, false);
            else
                v = EvaluateRow(bot, 0, c);
            ok = v == BotCondValue::True;
            if (ok && trace)
                held += (held.empty() ? "" : ", ") + Describe(c);
        }
        if (ok)
        {
            if (trace)
                *trace = Trinity::StringFormat("alt {}: {} (timeline {})", alt, held, timeline);
            return true;
        }
    }
    return false;
}

bool EvaluateBotGuideValidity(Player* bot, BotConditionRows const& rows, std::string* failing)
{
    if (rows.empty())
        return true;
    std::map<uint32, std::string> altFail;
    std::set<uint32> alts;
    for (BotGuideStepCondition const& cond : rows)
    {
        alts.insert(cond.Alt);
        if (altFail.count(cond.Alt))
            continue;                                   // this alt already failed on an earlier row
        // a chromie_time row reads the bot's timeline (true below Player::ChromieTimeMinLevel, via EvaluateRow)
        if (EvaluateRow(bot, 0, cond) == BotCondValue::False)
            altFail.emplace(cond.Alt, Describe(cond));
    }
    if (altFail.size() < alts.size())
        return true;                                    // some alt has no false row
    if (failing)
    {
        failing->clear();
        for (auto const& [alt, why] : altFail)
            *failing += Trinity::StringFormat("{}alt {}: {}", failing->empty() ? "" : "; ", alt, why);
    }
    return false;
}

BotCondValue EvaluateBotGuideCondition(Player* bot, BotGuideStep const& step, BotGuideStepCondition const& cond)
{
    BotCondValue v = EvalRaw(bot, step.QuestId, cond);
    if (v != BotCondValue::Unknown && cond.Negate)
        v = v == BotCondValue::True ? BotCondValue::False : BotCondValue::True;
    return v;
}

bool EvaluateBotGuideRole(Player* bot, BotGuideStep const& step, BotGuideStepCondition::Role role,
    bool unknownValue, bool count, std::string* trace, std::string* failing, bool pairNotInLogSatisfied)
{
    // Group by alt (rows of one alt are contiguous in practice, but do not rely on it).
    std::map<uint32, bool> altValue;
    std::map<uint32, std::string> altFail;
    bool any = false;
    for (BotGuideStepCondition const& c : step.Conditions)
    {
        if (c.StepRole != role)
            continue;
        any = true;
        BotCondValue v = EvaluateBotGuideCondition(bot, step, c);
        // An objective pair whose quest the bot is not working on (not taken, complete, rewarded,
        // failed) has nothing left to do for this bot - explicitly satisfied, not an unknown.
        if (pairNotInLogSatisfied && c.KindId == BotGuideCondKind::ObjectiveRemaining && c.HasArg1 && !c.Negate
            && bot->GetQuestStatus(uint32(c.Arg1)) != QUEST_STATUS_INCOMPLETE)
            v = BotCondValue::True;
        if (count)
        {
            Counters[size_t(role)][size_t(c.KindId)][size_t(v)].fetch_add(1, std::memory_order_relaxed);
            RowsSinceLog.fetch_add(1, std::memory_order_relaxed);
        }
        bool const b = v == BotCondValue::Unknown ? unknownValue : v == BotCondValue::True;
        auto ins = altValue.emplace(c.Alt, true);
        if (!b)
        {
            if (ins.first->second)
                altFail[c.Alt] = Describe(c);
            ins.first->second = false;
        }
        if (trace)
            *trace += Trinity::StringFormat("  alt {}: {} = {}\n", c.Alt, Describe(c, bot), ValueName(v));
    }
    if (!any)
        return true;
    for (auto const& [alt, ok] : altValue)
        if (ok)
            return true;
    if (failing)
    {
        failing->clear();
        for (auto const& [alt, why] : altFail)
            *failing += Trinity::StringFormat("{}alt {}: {}", failing->empty() ? "" : "; ", alt, why);
    }
    return false;
}

bool EvaluateBotGuideBoundDone(Player* bot, BotGuideStep const& step, std::string* trace, std::string* failing)
{
    if (!bot)
        return false;
    if (!step.HasComplete)
        return !step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE;
    return EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, trace, failing,
        /*pairNotInLogSatisfied*/ true);
}

std::string BotGuideCondCounterSummary()
{
    static char const* const roles[3] = { "only", "complete", "future" };
    std::string s;
    for (size_t r = 0; r < 3; ++r)
    {
        std::string line;
        uint64 total = 0;
        for (size_t k = 0; k < KindCount; ++k)
        {
            uint64 const f = Counters[r][k][0].load(), t = Counters[r][k][1].load(), u = Counters[r][k][2].load();
            if (!(f + t + u))
                continue;
            total += f + t + u;
            line += Trinity::StringFormat(" {}={}/{}/{}", BotGuideCondKindName(BotGuideCondKind(k)), t, f, u);
        }
        if (total)
            s += Trinity::StringFormat("{}[{}]:{}  ", roles[r], total, line);
    }
    return s.empty() ? "none" : s;
}

void BotGuideCondMaybeLogCounters()
{
    uint64 n = RowsSinceLog.load(std::memory_order_relaxed);
    if (n < 500 || !RowsSinceLog.compare_exchange_strong(n, 0))
        return;
    BotEvent("Debug", "perf", "guide_conditions").By("framework").Str("counts", BotGuideCondCounterSummary()).Emit();
}
