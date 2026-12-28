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

#ifndef TRINITY_BOTLOADEDTABLE_H
#define TRINITY_BOTLOADEDTABLE_H

#include "Define.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <utility>

/// A table read from the database at startup or by a reload, and asked by every map thread. A thread takes the lock once after a load and
/// keeps the loaded table; every other question reads one counter that nobody writes. \a Tag is a type of the table's own: it tells two
/// tables of one type apart.
template <typename Table, typename Tag>
class BotLoadedTable
{
public:
    /// Puts \a fresh in the place of the table. A question asked after it sees the new one.
    static void Load(Table&& fresh)
    {
        std::shared_ptr<Table const> table = std::make_shared<Table const>(std::move(fresh));
        std::lock_guard<std::mutex> guard(_lock);
        _table.swap(table);
        _loads.fetch_add(1, std::memory_order_release);
    }

    /// The table loaded last; empty before the first load. It holds until this thread asks again after another load.
    static Table const& Get()
    {
        thread_local uint32 loads = 0;
        thread_local std::shared_ptr<Table const> own = std::make_shared<Table const>();
        if (_loads.load(std::memory_order_acquire) != loads)
        {
            std::lock_guard<std::mutex> guard(_lock);
            own = _table;
            loads = _loads.load(std::memory_order_relaxed);
        }
        return *own;
    }

private:
    static inline std::mutex _lock;
    static inline std::shared_ptr<Table const> _table;      // guarded by _lock
    static inline std::atomic<uint32> _loads{ 0 };
};

#endif // TRINITY_BOTLOADEDTABLE_H
