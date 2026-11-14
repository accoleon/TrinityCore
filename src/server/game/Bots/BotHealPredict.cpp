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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotEventLog.h"
#include "BotHealPredict.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Log.h"
#include "Map.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Unit.h"
#include <algorithm>
#include <string_view>
#include <vector>

namespace
{
    // Item 995: the learned store's write-back period, and the hit count after which the moving
    // average stops being the plain mean (each new hit then weighs 1/20).
    constexpr uint32 LEARNED_FLUSH_MS = 60 * IN_MILLISECONDS;
    constexpr uint32 LEARNED_WINDOW_HITS = 20;
}

BotHealPredict* BotHealPredict::instance()
{
    static BotHealPredict instance;
    return &instance;
}

void BotHealPredict::Load()
{
    int32 const value = sConfigMgr->GetIntDefault("Bot.Heal.PredictMs", 2500);
    _predictMs = value > 0 ? uint32(value) : 0;
    BotEvent("Debug", "startup", "heal_predict").By("framework").UInt("predict_ms", _predictMs).Bool("on", _predictMs != 0).Emit();

    // Item 995: the predicted enemy casts and their lead times per heal action type.
    _incoming = sConfigMgr->GetBoolDefault("Bot.Heal.IncomingPredict", true);
    _leadMs[uint8(Lead::Absorb)] = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.Absorb", 2500)));
    _leadMs[uint8(Lead::External)] = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.External", 4000)));
    _leadMs[uint8(Lead::Heal)] = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Heal.LeadMs.Heal", 2000)));
    BotEvent("Debug", "startup", "heal_incoming").By("framework").Bool("on", IsIncomingEnabled()).UInt("lead_absorb_ms", _leadMs[0])
        .UInt("lead_external_ms", _leadMs[1]).UInt("lead_heal_ms", _leadMs[2]).Emit();
}

void BotHealPredict::OnDamage(Unit const* victim, uint64 damage)
{
    if (!IsEnabled() || !victim || !damage)
        return;
    // A creature's window is only the drain rate a HEALTH_PCT prediction reads (item 995).
    if (!victim->IsPlayer() && !IsIncomingEnabled())
        return;
    Add(victim, damage, 0);
}

void BotHealPredict::OnEnemySpellHit(Unit const* attacker, Unit const* victim, SpellInfo const* spell, uint64 amount)
{
    if (!IsIncomingEnabled() || !attacker || !victim || !spell || !amount || !attacker->IsCreature()
        || attacker->IsControlledByPlayer() || !victim->IsPlayer() || !attacker->GetMap())
        return;

    LearnedKey const key(attacker->GetEntry(), spell->Id, uint8(attacker->GetMap()->GetDifficultyID()));
    std::unique_lock<std::shared_mutex> lock(_learnedLock);
    LearnedRow& row = _learned[key];
    ++row.Hits;
    row.Average += (double(amount) - row.Average) / double(std::min(row.Hits, LEARNED_WINDOW_HITS));
    row.Dirty = true;
}

bool BotHealPredict::Learned(uint32 entry, uint32 spellId, uint8 difficulty, float& average, uint32& hits) const
{
    std::shared_lock<std::shared_mutex> lock(_learnedLock);
    auto const itr = _learned.find(LearnedKey(entry, spellId, difficulty));
    if (itr == _learned.end() || !itr->second.Hits)
        return false;
    average = float(itr->second.Average);
    hits = itr->second.Hits;
    return true;
}

void BotHealPredict::LoadLearned()
{
    uint32 count = 0;
    {
        std::unique_lock<std::shared_mutex> lock(_learnedLock);
        _learned.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT entry, spell_id, difficulty, avg_damage, hits FROM bot_enemy_spell_damage"))
        {
            do
            {
                Field* const fields = result->Fetch();
                LearnedRow& row = _learned[LearnedKey(fields[0].GetUInt32(), fields[1].GetUInt32(), fields[2].GetUInt8())];
                row.Average = fields[3].GetDouble();
                row.Hits = fields[4].GetUInt32();
                ++count;
            } while (result->NextRow());
        }
    }
    BotEvent("Debug", "startup", "heal_learned_load").By("framework").UInt("rows", count).Emit();
}

void BotHealPredict::LoadBossEvents()
{
    uint32 count = 0;
    {
        std::unique_lock<std::shared_mutex> lock(_bossLock);
        _bossEvents.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT script_name, event_id, spell_id, CAST(target_kind AS CHAR) FROM bot_boss_event_cast"))
        {
            do
            {
                Field* const fields = result->Fetch();
                std::string const kindName = fields[3].GetString();
                static constexpr std::array<std::string_view, 6> kinds = { "victim", "random", "aoe", "self", "spellinfo", "other" };
                auto const kind = std::find(kinds.begin(), kinds.end(), kindName);
                if (kind == kinds.end())
                    continue;
                _bossEvents[fields[0].GetString()][fields[1].GetUInt32()].push_back({ fields[2].GetUInt32(), BossTarget(kind - kinds.begin()) });
                ++count;
            } while (result->NextRow());
        }
    }
    TC_LOG_INFO("bots", "Bot heal prediction: loaded {} boss event cast rows (bot_boss_event_cast)", count);
    BotEvent("Debug", "startup", "boss_event_load").By("framework").UInt("rows", count).Emit();
}

std::vector<BotHealPredict::BossCast> const* BotHealPredict::BossEventCasts(std::string const& scriptName, uint32 eventId) const
{
    // The table is replaced only at boot, before any rotation tick.
    std::shared_lock<std::shared_mutex> lock(_bossLock);
    auto const script = _bossEvents.find(scriptName);
    if (script == _bossEvents.end())
        return nullptr;
    auto const event = script->second.find(eventId);
    return event == script->second.end() ? nullptr : &event->second;
}

void BotHealPredict::FlushLearned(bool direct)
{
    std::vector<std::pair<LearnedKey, LearnedRow>> dirty;
    {
        std::unique_lock<std::shared_mutex> lock(_learnedLock);
        for (auto& [key, row] : _learned)
            if (row.Dirty)
            {
                dirty.emplace_back(key, row);
                row.Dirty = false;
            }
    }
    if (dirty.empty())
        return;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    for (auto const& [key, row] : dirty)
        trans->Append(Trinity::StringFormat(
            "INSERT INTO bot_enemy_spell_damage (entry, spell_id, difficulty, avg_damage, hits) VALUES ({}, {}, {}, {:.2f}, {}) "
            "ON DUPLICATE KEY UPDATE avg_damage = VALUES(avg_damage), hits = VALUES(hits)",
            std::get<0>(key), std::get<1>(key), uint32(std::get<2>(key)), row.Average, row.Hits).c_str());
    if (direct)
        CharacterDatabase.DirectCommitTransaction(trans);
    else
        CharacterDatabase.CommitTransaction(trans);
    BotEvent("Debug", "heal", "learned_flush").By("framework").UInt("rows", dirty.size()).Bool("shutdown", direct).Emit();
}

void BotHealPredict::Update(uint32 diff)
{
    // Item 995: a creature a player or pet hits gets a window entry; one whose last event is older
    // than the window carries nothing the projection reads, so the entry is erased.
    if (IsEnabled())
    {
        _pruneTimer += diff;
        if (_pruneTimer >= PRUNE_MS)
        {
            _pruneTimer = 0;
            uint32 const now = GameTime::GetGameTimeMS();
            size_t pruned = 0;
            size_t kept = 0;
            {
                std::lock_guard<std::mutex> lock(_lock);
                for (auto it = _entries.begin(); it != _entries.end();)
                {
                    if (now - it->second.LastMs > WINDOW_MS)
                    {
                        it = _entries.erase(it);
                        ++pruned;
                    }
                    else
                        ++it;
                }
                kept = _entries.size();
            }
            if (pruned)
                BotEvent("Debug", "heal", "prune").By("framework").UInt("pruned", pruned).UInt("idle_ms", uint32(WINDOW_MS)).UInt("kept", kept).Emit();
        }
    }

    if (!IsIncomingEnabled())
        return;
    _flushTimer += diff;
    if (_flushTimer < LEARNED_FLUSH_MS)
        return;
    _flushTimer = 0;
    FlushLearned(false);
}

void BotHealPredict::OnHeal(Unit const* target, uint64 heal)
{
    if (!IsEnabled() || !target || !target->IsPlayer() || !heal)
        return;
    Add(target, 0, heal);
}

void BotHealPredict::Add(Unit const* unit, uint64 damage, uint64 heal)
{
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const slot = now / BUCKET_MS;
    uint32 const index = slot % BUCKETS;

    std::lock_guard<std::mutex> lock(_lock);
    Entry& entry = _entries[unit->GetGUID()];

    // 5 s without an event: the window starts over, so its covered time is counted from this event.
    if (!entry.LastMs || now - entry.LastMs > WINDOW_MS)
    {
        entry = Entry();
        entry.FirstMs = now;
    }
    // The events of the window's first moment (item 997): every amount added in the first event's
    // millisecond is the opening hit.
    if (entry.FirstMs == now)
    {
        entry.FirstDamage += damage;
        entry.FirstHeal += heal;
    }

    if (entry.Slot[index] != slot)
    {
        entry.Slot[index] = slot;
        entry.Damage[index] = 0;
        entry.Heal[index] = 0;
        entry.Hits[index] = 0;
    }

    entry.Damage[index] += damage;
    entry.Heal[index] += heal;
    if (damage)
        ++entry.Hits[index];
    entry.LastMs = now;
}

void BotHealPredict::Forget(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_lock);
    _entries.erase(guid);
}

BotHealPredict::Window BotHealPredict::Read(ObjectGuid guid) const
{
    Window window;
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const slot = now / BUCKET_MS;

    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _entries.find(guid);
    if (itr == _entries.end())
        return window;

    Entry const& entry = itr->second;
    if (!entry.LastMs || now - entry.LastMs > WINDOW_MS)
        return window;

    for (uint32 i = 0; i < BUCKETS; ++i)
    {
        // A bucket counts while its slot is one of the last ten (the current one included).
        if (entry.Slot[i] > slot || slot - entry.Slot[i] >= BUCKETS)
            continue;
        window.Damage += entry.Damage[i];
        window.Heal += entry.Heal[i];
        window.Hits += entry.Hits[i];
    }

    // The window covers from its first event, or from the oldest bucket still counted.
    uint32 const oldest = slot >= BUCKETS - 1 ? (slot - (BUCKETS - 1)) * BUCKET_MS : 0;
    uint32 const start = std::max(entry.FirstMs, oldest);
    window.CoveredMs = now > start ? now - start : 0;
    window.FromFirstEvent = entry.FirstMs >= oldest;
    if (window.FromFirstEvent)
    {
        window.FirstDamage = std::min(entry.FirstDamage, window.Damage);
        window.FirstHeal = std::min(entry.FirstHeal, window.Heal);
    }
    return window;
}
