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

#ifndef TRINITY_PARALLEL_RANGE_H
#define TRINITY_PARALLEL_RANGE_H

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <functional>
#include <thread>
#include <vector>

namespace Trinity
{
/// Calls work(index) once for every index below count, in ascending order of start, on several threads.
/// The destructor waits until all calls have returned. work must not throw.
class ParallelRange
{
public:
    ParallelRange(std::size_t count, std::function<void(std::size_t)> work) : _count(count), _work(std::move(work)), _next(0)
    {
        std::size_t const threads = std::min<std::size_t>(count, std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, 8));
        _threads.reserve(threads);
        for (std::size_t i = 0; i < threads; ++i)
            _threads.emplace_back([this]
            {
                for (std::size_t index = _next++; index < _count; index = _next++)
                    _work(index);
            });
    }

    ParallelRange(ParallelRange const&) = delete;
    ParallelRange& operator=(ParallelRange const&) = delete;

private:
    std::size_t const _count;
    std::function<void(std::size_t)> const _work;
    std::atomic<std::size_t> _next;
    std::vector<std::jthread> _threads;
};
}

#endif // TRINITY_PARALLEL_RANGE_H
