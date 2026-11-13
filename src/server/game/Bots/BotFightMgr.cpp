/*
 * Player bots (local/out-of-tree), roadmap item 512: see BotFightMgr.h.
 */
#include "BotFightMgr.h"
#include "BotAI.h"
#include "BotRotationMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "Formulas.h"
#include "GameTime.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellHistory.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Unit.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr uint32 FIGHT_END_GRACE_MS = 3000; // combat flickers between pulls; one fight until quiet this long
constexpr uint32 MAX_EVENTS = 400;

char const* const KIND[] = { "start", "join", "leave", "retreat", "death", "end" };
char const* const RANK[] = { "normal", "elite", "rare" };
char const* const LEFT[] = { "killed", "fled", "evaded", "alive" };
}

BotFightMgr* BotFightMgr::instance()
{
    static BotFightMgr inst;
    return &inst;
}

BotFightMgr::Combatant BotFightMgr::Describe(Player* bot, Unit* unit) const
{
    Combatant c;
    c.Level = uint8(unit->GetLevel());
    c.MaxHp = unit->GetMaxHealth();
    if (Creature* cr = unit->ToCreature())
    {
        c.Entry = cr->GetEntry();
        switch (cr->GetCreatureClassification())
        {
            case CreatureClassifications::Elite:
            case CreatureClassifications::RareElite:
            case CreatureClassifications::Obsolete:
                c.Rank = 1;
                break;
            case CreatureClassifications::Rare:
                c.Rank = 2;
                break;
            default:
                break;
        }
        // RareElite counts both multipliers below.
        bool const rareElite = cr->GetCreatureClassification() == CreatureClassifications::RareElite;
        float const step = _gapStep.load(std::memory_order_relaxed);
        float w = 1.0f + step * (int(c.Level) - int(bot->GetLevel()));
        w = std::clamp(w, 0.25f, 3.0f);
        if (c.Rank == 1)
            w *= _eliteMult.load(std::memory_order_relaxed);
        if (c.Rank == 2 || rareElite)
            w *= _rareMult.load(std::memory_order_relaxed);
        if (c.Level <= Trinity::XP::GetGrayLevel(uint8(bot->GetLevel())))
            w = _greyWeight.load(std::memory_order_relaxed);
        c.Weight = w;
    }
    else
        c.Weight = 1.0f;
    return c;
}

float BotFightMgr::Pressure(Fight const& f) const
{
    float p = 0.0f;
    for (auto const& e : f.Current)
        p += e.second.Weight;
    return p;
}

void BotFightMgr::ReloadConfig()
{
    _record.store(sConfigMgr->GetBoolDefault("Bot.Fight.Record", true, true), std::memory_order_relaxed);
    _gapStep.store(sConfigMgr->GetFloatDefault("Bot.Fight.LevelGapStep", 0.15f, true), std::memory_order_relaxed);
    _eliteMult.store(sConfigMgr->GetFloatDefault("Bot.Fight.EliteMult", 2.5f, true), std::memory_order_relaxed);
    _rareMult.store(sConfigMgr->GetFloatDefault("Bot.Fight.RareMult", 1.5f, true), std::memory_order_relaxed);
    _greyWeight.store(sConfigMgr->GetFloatDefault("Bot.Fight.GreyWeight", 0.25f, true), std::memory_order_relaxed);
}

uint8 BotFightMgr::Bucket(float pressure)
{
    return uint8(std::clamp<int>(int(std::lround(pressure)), 1, 5));
}

float BotFightMgr::WeightOf(Player* bot, Unit* unit) const
{
    return Describe(bot, unit).Weight;
}

float BotFightMgr::AttackerPressure(Player* bot) const
{
    float p = 0.0f;
    for (Unit* a : bot->getAttackers())
        if (a && a->IsAlive() && a->GetTypeId() == TYPEID_UNIT)
            p += Describe(bot, a).Weight;
    return p;
}

void BotFightMgr::MaybeReloadConfig()
{
    uint32 const now = getMSTime();
    uint32 const next = _nextReloadMs.load(std::memory_order_relaxed);
    if (next && now < next)
        return;
    _nextReloadMs.store(now + 10000, std::memory_order_relaxed);
    ReloadConfig();
}

void BotFightMgr::Snapshot(Player* bot, Fight& /*f*/, Event& e, uint32 now) const
{
    e.TimeMs = now;
    uint32 const maxHp = std::max<uint32>(1, bot->GetMaxHealth());
    e.HpPct = uint8(std::min<uint64>(100, uint64(bot->GetHealth()) * 100 / maxHp));
    Powers const pt = bot->GetPowerType();
    e.PowerType = int8(pt);
    int32 const maxP = bot->GetMaxPower(pt);
    e.PowerPct = maxP > 0 ? uint8(std::clamp<int64>(int64(bot->GetPower(pt)) * 100 / maxP, 0, 100)) : 0;
    e.PowerCur = uint32(std::max<int32>(0, bot->GetPower(pt)));
    e.PowerMax = uint32(std::max<int32>(0, maxP));
    // Item 515: the first other power the bot has (Essence for an Evoker).
    for (uint32 p = 0; p < MAX_POWERS; ++p)
    {
        Powers const pw = Powers(p);
        if (pw == pt || bot->GetPowerIndex(pw) >= MAX_POWERS_PER_CLASS || bot->GetMaxPower(pw) <= 0)
            continue;
        e.Power2Type = int8(pw);
        e.Power2Cur = uint16(std::clamp<int32>(bot->GetPower(pw), 0, 65535));
        e.Power2Max = uint16(std::clamp<int32>(bot->GetMaxPower(pw), 0, 65535));
        break;
    }

    // The rotation's spells the bot knows: ready vs on cooldown (short id lists).
    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    if (std::vector<BotRotationStep> const* steps = sBotRotationMgr->ResolveRotation(bot, spec))
    {
        SpellHistory* history = bot->GetSpellHistory();
        for (BotRotationStep const& step : *steps)
        {
            if (!step.SpellId || !bot->HasSpell(step.SpellId))
                continue;
            std::string& list = history->HasCooldown(step.SpellId) ? e.OnCd : e.Ready;
            if (list.size() > 240)
                continue;
            if (!list.empty())
                list += ',';
            list += std::to_string(step.SpellId);
        }
    }
}

void BotFightMgr::AddEvent(Player* bot, Fight& f, uint8 kind, uint32 now, ObjectGuid const* who, Unit* unit, uint8 left)
{
    if (f.Events.size() >= MAX_EVENTS)
        return;
    Event e;
    e.Kind = kind;
    Snapshot(bot, f, e, now - f.StartMs);
    e.Pressure = Pressure(f);
    if (who)
    {
        auto itr = f.Current.find(*who);
        if (itr != f.Current.end())
        {
            e.HasCombatant = true;
            e.C = itr->second;
            e.CLeft = left;
            if (unit)
                e.CHpPct = uint8(std::min<uint64>(100, uint64(unit->GetHealth()) * 100 / std::max<uint64>(1, unit->GetMaxHealth())));
            else
                e.CHpPct = 100;
        }
    }
    f.Events.push_back(std::move(e));
}

void BotFightMgr::Tick(Player* bot, std::unique_ptr<Fight>& slot)
{
    // Idle: one bool read, no lock, no lookup. The state lives on the bot's own BotAI (one map thread).
    bool const inCombat = bot->IsInCombat();
    if (!slot && !inCombat)
        return;
    if (!_record.load(std::memory_order_relaxed))
    {
        slot.reset();
        return;
    }

    uint32 const now = getMSTime();

    // The hostile set right now: everyone hitting the bot plus its victim.
    std::map<ObjectGuid, Unit*> now_set;
    if (inCombat)
    {
        for (Unit* a : bot->getAttackers())
            if (a && a->IsAlive() && a->GetTypeId() == TYPEID_UNIT)
                now_set[a->GetGUID()] = a;
        if (Unit* v = bot->GetVictim())
            if (v->IsAlive() && v->GetTypeId() == TYPEID_UNIT && v->IsInCombatWith(bot))
                now_set[v->GetGUID()] = v;
    }

    if (!slot)
    {
        if (now_set.empty())
            return;
        slot = std::make_unique<Fight>();
        Fight& f = *slot;
        f.Id = (uint64(GameTime::GetGameTime()) << 20) | (++_seq & 0xFFFFF);
        f.StartMs = now;
        f.LastCombatMs = now;
        f.StartedAt = GameTime::GetGameTime();
        f.Level = uint8(bot->GetLevel());
        f.Spec = uint32(bot->GetPrimarySpecialization());
        f.Map = bot->GetMapId();
        for (auto const& p : now_set)
            f.Current[p.first] = Describe(bot, p.second);
        f.Peak = Pressure(f);
        // A start writes one event per initial combatant.
        for (auto const& p : now_set)
            AddEvent(bot, f, 0, now, &p.first, p.second, 3);
        return;
    }

    Fight& f = *slot;
    if (!now_set.empty())
        f.LastCombatMs = now;

    for (auto const& p : now_set)
    {
        if (f.Current.count(p.first))
            continue;
        f.Current[p.first] = Describe(bot, p.second);
        f.Peak = std::max(f.Peak, Pressure(f));
        AddEvent(bot, f, 1, now, &p.first, p.second, 3);
    }
    for (auto cur = f.Current.begin(); cur != f.Current.end();)
    {
        if (now_set.count(cur->first))
        {
            ++cur;
            continue;
        }
        Unit* u = ObjectAccessor::GetUnit(*bot, cur->first);
        uint8 how = 1; // fled
        if (u && !u->IsAlive())
        {
            how = 0;
            ++f.Kills;
            TC_LOG_INFO("bots", "Bot '{}' rtrace kill ms={} fight_t={} entry={} guid={}", bot->GetName(), now, now - f.StartMs,
                u->GetEntry(), cur->first.GetCounter()); // TRACE item 955
        }
        else if (u && u->ToCreature() && u->ToCreature()->IsInEvadeMode())
            how = 2;
        AddEvent(bot, f, 2, now, &cur->first, u, how);
        cur = f.Current.erase(cur);
    }

    if (now_set.empty() && now - f.LastCombatMs >= FIGHT_END_GRACE_MS)
        Finish(bot, slot, false, now);
}

void BotFightMgr::OnRetreat(Player* bot)
{
    // Runs on the bot's own map thread (RetreatFromFight is the bot's tick).
    BotAI* ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !ai->FightSlot() || ai->FightSlot()->Retreated)
        return;
    ai->FightSlot()->Retreated = true;
    AddEvent(bot, *ai->FightSlot(), 3, getMSTime(), nullptr, nullptr, 3);
}

void BotFightMgr::OnDeath(Player* bot)
{
    // Unit::Kill's victim is the bot, so the map thread that runs Kill is the bot's own map thread.
    BotAI* ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !ai->FightSlot())
        return;
    uint32 const now = getMSTime();
    AddEvent(bot, *ai->FightSlot(), 4, now, nullptr, nullptr, 3);
    Finish(bot, ai->FightSlot(), true, now);
}

// Closes and writes the fight (async, thread-safe) and frees the slot.
void BotFightMgr::Finish(Player* bot, std::unique_ptr<Fight>& slot, bool died, uint32 endMs)
{
    Fight& f = *slot;
    for (auto const& c : f.Current)
    {
        // Close each remaining combatant with a leave: `alive` when the bot died, else resolve it.
        Unit* u = ObjectAccessor::GetUnit(*bot, c.first);
        uint8 how = 3;
        if (!died)
            how = (u && !u->IsAlive()) ? 0 : 1;
        AddEvent(bot, f, 2, endMs, &c.first, u, how);
    }
    uint8 const outcome = died ? (f.Retreated ? 3 : 1) : (f.Retreated ? 2 : (f.Kills ? 0 : 4));
    static char const* const OUTCOME[] = { "won", "died", "retreated", "retreat_died", "evaded" };
    AddEvent(bot, f, 5, endMs, nullptr, nullptr, 3);

    float const peak = f.Peak;
    uint8 const peakBucket = Bucket(peak);
    uint32 const dur = (died ? endMs : std::min(endMs, f.LastCombatMs)) - f.StartMs;
    auto trans = CharacterDatabase.BeginTransaction();
    trans->Append(Trinity::StringFormat(
        "INSERT INTO `bot_fight` (`id`,`guid`,`level`,`spec`,`map`,`quest_id`,`started_at`,`duration_ms`,`outcome`,`peak_pressure`,`peak_bucket`) "
        "VALUES ({},{},{},{},{},0,FROM_UNIXTIME({}),{},'{}',{:.2f},{})",
        f.Id, bot->GetGUID().GetCounter(), f.Level, f.Spec, f.Map, f.StartedAt, dur, OUTCOME[outcome], peak,
        peakBucket).c_str());
    uint32 seq = 0;
    for (Event const& e : f.Events)
    {
        std::string row = Trinity::StringFormat(
            "INSERT INTO `bot_fight_event` (`fight_id`,`seq`,`t_ms`,`kind`,`hp_pct`,`power_type`,`power_pct`,`power_cur`,`power_max`,`power2_type`,`power2_cur`,`power2_max`,`pressure_now`,`ready`,`on_cd`,"
            "`c_entry`,`c_level`,`c_rank`,`c_hp_pct`,`c_max_hp`,`c_left`) VALUES ({},{},{},'{}',{},{},{},{},{},{},{},{},{:.2f},'{}','{}',",
            f.Id, seq++, e.TimeMs, KIND[e.Kind], e.HpPct, int(e.PowerType), e.PowerPct, e.PowerCur, e.PowerMax, int(e.Power2Type), e.Power2Cur, e.Power2Max, e.Pressure, e.Ready, e.OnCd);
        if (e.HasCombatant)
            row += Trinity::StringFormat("{},{},'{}',{},{},'{}')", e.C.Entry, e.C.Level, RANK[e.C.Rank], e.CHpPct, e.C.MaxHp, LEFT[e.CLeft]);
        else
            row += "NULL,NULL,NULL,NULL,NULL,NULL)";
        trans->Append(row.c_str());
    }
    CharacterDatabase.CommitTransaction(trans);

    slot.reset();
}
