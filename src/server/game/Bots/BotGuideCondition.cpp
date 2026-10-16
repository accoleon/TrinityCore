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


#include "BotGuideCondition.h"
#include "AchievementMgr.h"
#include "DB2Stores.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "Scenario.h"
#include "SpellAuras.h"
#include "StringFormat.h"
#include <array>
#include <atomic>
#include <cstring>
#include <map>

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
        { "world_phase", BotGuideCondKind::WorldPhase },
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

    BotCondValue EvalRaw(Player* bot, BotGuideStep const& step, BotGuideStepCondition const& c)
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
                uint32 const q = c.HasArg1 ? a1 : step.QuestId;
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
                auto const& objs = quest->GetObjectives();
                if (c.Arg2 < 1 || size_t(c.Arg2) > objs.size())
                    return BotCondValue::Unknown;
                QuestObjective const& obj = objs[size_t(c.Arg2 - 1)];     // Zygor's 1-based objective index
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
            case K::Walking: return B(!bot->IsFlying());
            case K::Indoors: return B(!bot->IsOutdoors());
            case K::ChromieTime: return BotCondValue::False;      // bots are never in Chromie Time
            case K::Achievement:
                if (!c.HasArg1) return BotCondValue::Unknown;
                if (c.HasArg2) return BotCondValue::Unknown;    // per-criteria progress is not read
                return B(bot->HasAchieved(a1));
            case K::WorldPhase: return BotCondValue::Unknown;   // deferred, see NOTES
            case K::Unparsed:
            case K::Unknown:
            default: return BotCondValue::Unknown;
        }
    }

    char const* ValueName(BotCondValue v) { return v == BotCondValue::True ? "true" : v == BotCondValue::False ? "false" : "unknown"; }

    std::string Describe(BotGuideStepCondition const& c)
    {
        std::string s = std::string(c.Negate ? "not " : "") + c.Kind;
        if (c.HasArg1) s += Trinity::StringFormat(" {}", c.Arg1);
        if (c.HasArg2) s += Trinity::StringFormat(",{}", c.Arg2);
        if (c.HasArg3) s += Trinity::StringFormat(",{}", c.Arg3);
        if (!c.Op.empty()) s += " " + c.Op;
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

BotCondValue EvaluateBotGuideCondition(Player* bot, BotGuideStep const& step, BotGuideStepCondition const& cond)
{
    BotCondValue v = EvalRaw(bot, step, cond);
    if (v != BotCondValue::Unknown && cond.Negate)
        v = v == BotCondValue::True ? BotCondValue::False : BotCondValue::True;
    return v;
}

bool EvaluateBotGuideRole(Player* bot, BotGuideStep const& step, BotGuideStepCondition::Role role,
    bool unknownValue, bool count, std::string* trace, std::string* failing)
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
        BotCondValue const v = EvaluateBotGuideCondition(bot, step, c);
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
            *trace += Trinity::StringFormat("  alt {}: {} = {}\n", c.Alt, Describe(c), ValueName(v));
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
    TC_LOG_INFO("bots", "Guide conditions (kind=true/false/unknown): {}", BotGuideCondCounterSummary());
}
