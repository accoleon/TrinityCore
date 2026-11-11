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

#ifndef TRINITYCORE_BOT_HEAL_PREDICT_H
#define TRINITYCORE_BOT_HEAL_PREDICT_H

#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <mutex>
#include <unordered_map>

class Unit;

/// The rolling damage/heal window a healer bot's projected-health pick reads
/// (`Bot.Heal.PredictMs`). Always on while the key is above 0, independent of
/// `Bot.Debug.CombatMetrics`: every hit through `Unit::DealDamage` and every heal
/// through `Unit::DealHeal` on a player is added to that player's window - ten
/// 500 ms buckets of damage taken, healing received and hit count. With the key
/// at 0 the two call sites return on one bool read and nothing is stored.
///
/// `DealDamage`/`DealHeal` run on the map worker threads, and a player's window
/// is read by the healer's rotation tick on its own map's thread, so every access
/// goes through one mutex (a write is a few integer adds).
class TC_GAME_API BotHealPredict
{
public:
    static constexpr uint32 BUCKET_MS = 500;
    static constexpr uint32 BUCKETS = 10;
    static constexpr uint32 WINDOW_MS = BUCKET_MS * BUCKETS;

    static BotHealPredict* instance();

    BotHealPredict(BotHealPredict const&) = delete;
    BotHealPredict& operator=(BotHealPredict const&) = delete;

    /// Resolve `Bot.Heal.PredictMs` (called once from `BotMgr::Initialize`).
    void Load();

    /// The gate both call sites read first.
    bool IsEnabled() const { return _predictMs > 0; }
    uint32 GetPredictMs() const { return _predictMs; }

    /// Damage \a victim really took (the applied amount).
    void OnDamage(Unit const* victim, uint64 damage);
    /// Healing \a target really received (the effective gain, overheal excluded).
    void OnHeal(Unit const* target, uint64 heal);
    /// Drop \a guid's window (logout).
    void Forget(ObjectGuid guid);

    /// One player's window now: the sums over the buckets still inside the last
    /// 5 s, and the time the window actually covers (from its first event, at most
    /// 5 s). All zero when the player has had no event for 5 s.
    struct Window
    {
        uint64 Damage = 0;
        uint64 Heal = 0;
        uint32 Hits = 0;
        uint32 CoveredMs = 0;
    };
    Window Read(ObjectGuid guid) const;

private:
    BotHealPredict() = default;

    struct Entry
    {
        std::array<uint32, BUCKETS> Slot = { };
        std::array<uint64, BUCKETS> Damage = { };
        std::array<uint64, BUCKETS> Heal = { };
        std::array<uint32, BUCKETS> Hits = { };
        uint32 FirstMs = 0;
        uint32 LastMs = 0;
    };

    void Add(Unit const* unit, uint64 damage, uint64 heal);

    uint32 _predictMs = 0;
    mutable std::mutex _lock;
    std::unordered_map<ObjectGuid, Entry> _entries;
};

#define sBotHealPredict BotHealPredict::instance()

#endif
