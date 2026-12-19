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

#ifndef TRINITY_CLIENT_GUID_SET_H
#define TRINITY_CLIENT_GUID_SET_H

#include "ObjectGuid.h"
#include <boost/unordered/unordered_flat_map.hpp>
#include <limits>
#include <vector>

// The GUIDs of the objects a player's client has, as an open-addressing hash table. Each entry carries the visibility
// pass generation that last saw it, so a VisibleNotifier finds the entries its pass did not visit without copying the
// set: BeginVisit starts a pass, MarkVisited records a visit, EraseUnvisited removes what the pass did not see.
class ClientGuidSet
{
    struct Hash
    {
        std::size_t operator()(ObjectGuid const& guid) const noexcept
        {
            return std::size_t(guid.GetRawValue(0) * UI64LIT(0x9E3779B97F4A7C15) ^ guid.GetRawValue(1) * UI64LIT(0xC2B2AE3D27D4EB4F));
        }
    };

    using Table = boost::unordered_flat_map<ObjectGuid, uint32, Hash>;

public:
    class const_iterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = ObjectGuid;
        using difference_type = std::ptrdiff_t;
        using pointer = ObjectGuid const*;
        using reference = ObjectGuid const&;

        const_iterator() = default;
        explicit const_iterator(Table::const_iterator itr) : _itr(itr) { }

        reference operator*() const { return _itr->first; }
        pointer operator->() const { return &_itr->first; }
        const_iterator& operator++() { ++_itr; return *this; }
        const_iterator operator++(int) { const_iterator old = *this; ++_itr; return old; }
        bool operator==(const_iterator const& other) const { return _itr == other._itr; }

    private:
        Table::const_iterator _itr;
    };

    const_iterator begin() const { return const_iterator(_entries.begin()); }
    const_iterator end() const { return const_iterator(_entries.end()); }
    const_iterator find(ObjectGuid const& guid) const { return const_iterator(_entries.find(guid)); }
    bool contains(ObjectGuid const& guid) const { return _entries.contains(guid); }
    std::size_t count(ObjectGuid const& guid) const { return _entries.count(guid); }
    bool empty() const { return _entries.empty(); }
    std::size_t size() const { return _entries.size(); }
    void clear() { _entries.clear(); }
    std::size_t erase(ObjectGuid const& guid) { return _entries.erase(guid); }

    // A new entry counts as seen by the running pass; an existing entry keeps its generation.
    bool insert(ObjectGuid const& guid) { return _entries.try_emplace(guid, _generation).second; }

    // Starts a visibility pass: entries with a generation below the returned one are unvisited by it.
    uint32 BeginVisit()
    {
        if (_generation == std::numeric_limits<uint32>::max())
        {
            for (auto& [guid, generation] : _entries)
                generation = 0;
            _generation = 0;
        }
        return ++_generation;
    }

    void MarkVisited(ObjectGuid const& guid, uint32 pass)
    {
        auto itr = _entries.find(guid);
        if (itr != _entries.end() && itr->second < pass)
            itr->second = pass;
    }

    // True when the entry exists and the pass has not visited it; marks it visited.
    bool TakeUnvisited(ObjectGuid const& guid, uint32 pass)
    {
        auto itr = _entries.find(guid);
        if (itr == _entries.end() || itr->second >= pass)
            return false;
        itr->second = pass;
        return true;
    }

    // Removes the entries the pass did not visit and returns their GUIDs.
    std::vector<ObjectGuid> EraseUnvisited(uint32 pass)
    {
        std::vector<ObjectGuid> erased;
        for (auto const& [guid, generation] : _entries)
            if (generation < pass)
                erased.push_back(guid);
        for (ObjectGuid const& guid : erased)
            _entries.erase(guid);
        return erased;
    }

private:
    Table _entries;
    uint32 _generation = 0;
};

#endif
