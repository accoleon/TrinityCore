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

#ifndef TRINITYCORE_LIST_UTILS_H
#define TRINITYCORE_LIST_UTILS_H

#include <algorithm>
#include <forward_list>
#include <iterator>
#include <list>
#include <vector>

namespace Trinity::Containers::Lists
{
template<typename T, typename Alloc = std::allocator<T>>
inline typename std::list<T, Alloc>::iterator RemoveUnique(std::list<T, Alloc>& list, std::type_identity_t<T> const& value)
{
    auto itr = std::find(list.begin(), list.end(), value);
    if (itr != list.end())
        return list.erase(itr);

    return list.end();
}

template<typename T, typename Alloc = std::allocator<T>>
inline typename std::forward_list<T, Alloc>::iterator RemoveUnique(std::forward_list<T, Alloc>& list, std::type_identity_t<T> const& value)
{
    auto itr = list.before_begin();
    auto toErase = std::next(itr);
    while (toErase != list.end())
    {
        if (*toErase == value)
            return list.erase_after(itr);

        itr = toErase++;
    }

    return list.end();
}

/// Calls \a visit for each value \a list held at the call and still holds at the value's turn. \a visit may remove any values of the list and add others:
/// a removed value is not visited and an added one is not either, so there are at most as many visits as values at the call.
template<typename T, typename Alloc = std::allocator<T>, typename Visit>
inline void VisitPresent(std::forward_list<T, Alloc> const& list, Visit&& visit)
{
    if (list.empty())
        return;

    std::vector<T> const values(list.begin(), list.end());
    for (T const& value : values)
        if (std::find(list.begin(), list.end(), value) != list.end())
            visit(value);
}
}

#endif // TRINITYCORE_LIST_UTILS_H
