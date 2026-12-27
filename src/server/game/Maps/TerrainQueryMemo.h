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

#ifndef TRINITY_TERRAIN_QUERY_MEMO_H
#define TRINITY_TERRAIN_QUERY_MEMO_H

#include "Define.h"
#include <array>
#include <atomic>
#include <bit>

/// The answers of the queries of the static models (line of sight, height) this thread asked last, by the exact question. An answer holds
/// while the loaded tiles and the disables are the same; units that stand ask the same again in every update. Doors and other objects of
/// the dynamic tree are no part of it.
namespace TerrainQueryMemo
{
    inline std::atomic<uint32> Changes{ 1 };

    /// Models were loaded or unloaded, or their use was disabled: what is kept no longer holds.
    inline void NoteChanged() { Changes.fetch_add(1, std::memory_order_acq_rel); }

    template <typename Answer, std::size_t Floats, std::size_t Places = 4096>
    class Memo
    {
    public:
        /// The answer to \a question about the terrain map \a mapId with \a flags: a kept one (\a kept is set), else \a ask()'s.
        template <typename Ask>
        Answer Get(uint32 mapId, uint32 flags, std::array<float, Floats> const& question, bool& kept, Ask&& ask)
        {
            uint32 const changes = Changes.load(std::memory_order_acquire);
            std::array<uint32, Floats> const bits = std::bit_cast<std::array<uint32, Floats>>(question);
            uint64 place = (uint64(mapId) << 32) | flags;
            for (uint32 const part : bits)
                place = (place ^ part) * UI64LIT(0x9E3779B97F4A7C15);
            Entry& entry = _entries[(place >> 40) % Places];
            kept = entry.Changes == changes && entry.MapId == mapId && entry.Flags == flags && entry.Question == bits;
            if (!kept)
                entry = { changes, mapId, flags, bits, ask() };
            return entry.Given;
        }

    private:
        struct Entry
        {
            uint32 Changes = 0;     // `TerrainQueryMemo::Changes` when it was asked, 0 = empty
            uint32 MapId = 0;
            uint32 Flags = 0;
            std::array<uint32, Floats> Question{};
            Answer Given{};
        };

        std::array<Entry, Places> _entries{};
    };
}

#endif
