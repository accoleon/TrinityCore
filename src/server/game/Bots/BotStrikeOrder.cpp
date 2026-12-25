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

#include "BotStrikeOrder.h"
#include "BotEventLog.h"
#include "DatabaseEnv.h"
#include <map>
#include <mutex>
#include <shared_mutex>
#include <tuple>

namespace
{
    using Orders = std::map<std::tuple<uint32, uint32, uint32>, std::vector<std::shared_ptr<BotStrikeOrder::Order const>>>;

    std::shared_mutex OrdersLock;
    Orders OrdersBySpec;            // (map, route, specialization); guarded by OrdersLock
}

void BotStrikeOrder::Load(bool reload)
{
    std::map<std::tuple<uint32, uint32, uint32>, std::vector<Order>> read;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_STRIKE)))
    {
        do
        {
            Field* const fields = result->Fetch();
            std::vector<Order>& orders = read[{ fields[0].GetUInt32(), fields[1].GetUInt32(), fields[2].GetUInt32() }];
            uint32 const first = fields[3].GetUInt32();
            if (orders.empty() || orders.back().First != first)
                orders.push_back({ first, fields[4].GetUInt32(), {} });
            orders.back().Steps.push_back({ fields[5].GetUInt32(), fields[6].GetUInt32(), fields[7].GetUInt8() != 0 });
            ++rows;
        } while (result->NextRow());
    }
    Orders fresh;
    for (auto& [key, orders] : read)
        for (Order& order : orders)
            fresh[key].push_back(std::make_shared<Order const>(std::move(order)));
    std::size_t const specs = fresh.size();
    {
        std::unique_lock<std::shared_mutex> const guard(OrdersLock);
        OrdersBySpec.swap(fresh);
    }
    BotEvent ev("Debug", "startup", "strike_plan");
    ev.Str("phase", reload ? "reload" : "startup").UInt("rows", rows).UInt("specs", specs);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

std::shared_ptr<BotStrikeOrder::Order const> BotStrikeOrder::Find(uint32 mapId, uint32 route, uint32 spec, uint32 pull)
{
    std::shared_lock<std::shared_mutex> const guard(OrdersLock);
    auto const it = OrdersBySpec.find({ mapId, route, spec });
    if (it != OrdersBySpec.end())
        for (std::shared_ptr<Order const> const& order : it->second)
            if (order->First <= pull && pull <= order->Last)
                return order;
    return nullptr;
}
