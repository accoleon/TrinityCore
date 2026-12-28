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

#include "BotAmbientHeal.h"
#include "DB2Structure.h"
#include "GameTime.h"
#include "SpellInfo.h"
#include "Timer.h"
#include "Unit.h"
#include <algorithm>
#include <map>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 WINDOW_MS = 6000;
    constexpr std::size_t PRUNE_ABOVE = 64;
    // A spell of one healer that lands this often in the window goes on: at least every two seconds, as a totem or a rain does.
    constexpr uint32 STREAM_HEALS = 3;

    struct Heal
    {
        uint32 Ms = 0;
        uint32 Spell = 0;
        ObjectGuid Healer;
        float Amount = 0.0f;
    };

    // Heals land on the map threads. A player's list is worth nothing after the window: idle ones are dropped as others are written.
    std::mutex Lock;
    std::unordered_map<ObjectGuid, std::vector<Heal>> Received;

    bool Past(Heal const& heal, uint32 now) { return getMSTimeDiff(heal.Ms, now) > WINDOW_MS; }

    bool Costs(SpellInfo const* info)
    {
        return std::ranges::any_of(info->PowerCosts, [](SpellPowerEntry const* cost)
            { return cost && (cost->ManaCost > 0 || cost->PowerCostPct > 0.0f); });
    }
}

void BotAmbientHeal::Note(HealInfo const& healInfo)
{
    Unit const* const target = healInfo.GetTarget();
    if (!target || !target->IsPlayer() || !healInfo.GetEffectiveHeal() || !healInfo.GetSpellInfo() || Costs(healInfo.GetSpellInfo()))
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    std::lock_guard<std::mutex> lock(Lock);
    if (Received.size() > PRUNE_ABOVE)
        std::erase_if(Received, [&](auto const& entry) { return entry.second.empty() || Past(entry.second.back(), now); });
    std::vector<Heal>& heals = Received[target->GetGUID()];
    std::erase_if(heals, [&](Heal const& heal) { return Past(heal, now); });
    heals.push_back({ now, healInfo.GetSpellInfo()->Id, healInfo.GetHealer() ? healInfo.GetHealer()->GetGUID() : ObjectGuid::Empty,
        float(healInfo.GetEffectiveHeal()) });
}

float BotAmbientHeal::PerSec(ObjectGuid player)
{
    uint32 const now = GameTime::GetGameTimeMS();
    std::lock_guard<std::mutex> lock(Lock);
    auto const it = Received.find(player);
    if (it == Received.end())
        return 0.0f;
    struct Stream
    {
        uint32 Count = 0;
        float Sum = 0.0f;
        float Largest = 0.0f;
    };
    std::map<std::pair<ObjectGuid, uint32>, Stream> streams;
    for (Heal const& heal : it->second)
        if (!Past(heal, now))
        {
            Stream& stream = streams[{ heal.Healer, heal.Spell }];
            ++stream.Count;
            stream.Sum += heal.Amount;
            stream.Largest = std::max(stream.Largest, heal.Amount);
        }
    float sum = 0.0f;
    for (auto const& [source, stream] : streams)
        if (stream.Count >= STREAM_HEALS)
            // The largest counts as the mean of the others.
            sum += (stream.Sum - stream.Largest) * float(stream.Count) / float(stream.Count - 1);
    return sum * 1000.0f / float(WINDOW_MS);
}
