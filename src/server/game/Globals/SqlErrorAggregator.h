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

#ifndef TRINITY_SQLERRORAGGREGATOR_H
#define TRINITY_SQLERRORAGGREGATOR_H

// Item 317: a loader that reports one `sql.sql` ERROR per bad row floods DBErrors.log on boot.
// TC_LOG_ERROR_AGG keeps the exact per-row text (now at debug, so the stock ERROR-only sql.sql
// logger drops it) and folds it into one accumulator per family; Flush() emits the single ERROR
// summary carrying the occurrence count, the distinct findings and a few samples.
// The aggregator is header-only (function-local static shared across TUs).

#include "Log.h"
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace SqlErrorAggregator
{
    struct Family
    {
        uint64_t Count = 0;
        std::set<std::string> Distinct;
        std::vector<std::string> Samples;
    };

    inline std::map<std::string, Family>& Store()
    {
        static std::map<std::string, Family> store;
        return store;
    }

    inline void Add(char const* family, std::string finding)
    {
        Family& entry = Store()[family];
        ++entry.Count;
        if (entry.Distinct.insert(finding).second && entry.Samples.size() < 5)
            entry.Samples.push_back(std::move(finding));
    }

    inline void Flush(char const* family)
    {
        auto it = Store().find(family);
        if (it == Store().end())
            return;

        std::string samples;
        for (std::string const& sample : it->second.Samples)
        {
            if (!samples.empty())
                samples += " | ";
            samples += sample;
        }

        TC_LOG_ERROR("sql.sql", "[aggregated] {}: {} occurrence(s), {} distinct, samples: {}",
            family, it->second.Count, it->second.Distinct.size(), samples);
        Store().erase(it);
    }

    inline void FlushAll()
    {
        while (!Store().empty())
            Flush(Store().begin()->first.c_str());
    }
}

// Log the raw finding unchanged (now at debug) and remember it for the family summary.
#define TC_LOG_ERROR_AGG(family, ...) \
    do { \
        TC_LOG_DEBUG("sql.sql", __VA_ARGS__); \
        SqlErrorAggregator::Add(family, fmt::format(__VA_ARGS__)); \
    } while (0)

#endif
