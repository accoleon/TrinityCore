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

#ifndef TRINITYCORE_QUERY_DATA_CACHE_H
#define TRINITYCORE_QUERY_DATA_CACHE_H

#include "Common.h"
#include <atomic>
#include <memory>
#include <utility>

/// The query answers of one template, one for each locale, each built when a client of that locale first asks for it.
/// GetOrBuild may run on several threads at once; nothing else may run beside it.
template <typename T>
class QueryDataCache
{
    struct Node
    {
        LocaleConstant Locale;
        T Data;
        Node* Next;
    };

public:
    QueryDataCache() = default;
    QueryDataCache(QueryDataCache&& other) noexcept : _head(other._head.exchange(nullptr)) { }
    QueryDataCache& operator=(QueryDataCache&& other) noexcept
    {
        if (this != &other)
        {
            Reset();
            _head = other._head.exchange(nullptr);
        }
        return *this;
    }
    ~QueryDataCache() { Reset(); }

    /// The reference stays valid until Reset.
    template <typename Builder>
    T const& GetOrBuild(LocaleConstant locale, Builder&& build) const
    {
        Node* head = _head.load(std::memory_order_acquire);
        if (T const* data = Find(head, locale))
            return *data;

        std::unique_ptr<Node> node(new Node{ locale, std::forward<Builder>(build)(), head });
        while (!_head.compare_exchange_weak(node->Next, node.get(), std::memory_order_release, std::memory_order_acquire))
            if (T const* data = Find(node->Next, locale))   // built by another thread meanwhile
                return *data;

        return node.release()->Data;
    }

    void Reset()
    {
        for (Node* node = _head.exchange(nullptr); node;)
            delete std::exchange(node, node->Next);
    }

private:
    static T const* Find(Node const* node, LocaleConstant locale)
    {
        for (; node; node = node->Next)
            if (node->Locale == locale)
                return &node->Data;
        return nullptr;
    }

    mutable std::atomic<Node*> _head = nullptr;
};

#endif // TRINITYCORE_QUERY_DATA_CACHE_H
