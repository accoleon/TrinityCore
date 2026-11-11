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

#include "BotHealPredict.h"
#include "Config.h"
#include "GameTime.h"
#include "Log.h"
#include "Unit.h"
#include <algorithm>

BotHealPredict* BotHealPredict::instance()
{
    static BotHealPredict instance;
    return &instance;
}

void BotHealPredict::Load()
{
    int32 const value = sConfigMgr->GetIntDefault("Bot.Heal.PredictMs", 2500);
    _predictMs = value > 0 ? uint32(value) : 0;
    TC_LOG_INFO("bots", "Bot heal prediction: Bot.Heal.PredictMs = {} ({})", _predictMs,
        _predictMs ? "the party heal ranks on the projected health" : "off, the party heal ranks on the health now");
}

void BotHealPredict::OnDamage(Unit const* victim, uint64 damage)
{
    if (!IsEnabled() || !victim || !victim->IsPlayer() || !damage)
        return;
    Add(victim, damage, 0);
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
    return window;
}
