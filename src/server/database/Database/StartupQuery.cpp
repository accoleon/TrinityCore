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
#include "StartupQuery.h"
#include "DatabaseEnv.h"
#include <algorithm>
#include <vector>

namespace
{
std::vector<StartupQueryBase*>& GetRegisteredQueries()
{
    static std::vector<StartupQueryBase*> queries;
    return queries;
}
}

StartupQueryBase::StartupQueryBase(uint32 weight) : _weight(weight)
{
    GetRegisteredQueries().push_back(this);
}

template <class Result>
Result StartupQueryResult<Result>::Get()
{
    // get() leaves the future without a state, so a later call, a .reload command's, reads the table again
    if (_early.valid())
        return _early.get();

    return QueryNow();
}

template <class Result>
void StartupQueryResult<Result>::Start()
{
    _early = QueryAsync();
}

template <class Result>
void StartupQueryResult<Result>::Drop()
{
    _early = {};
}

template <class T>
std::future<QueryResult> StartupQuery<T>::QueryAsync()
{
    return _pool.AsyncQuery(_sql).template TakeFuture<QueryResult>();
}

template <class T>
QueryResult StartupQuery<T>::QueryNow()
{
    return _pool.Query(_sql);
}

template <class T>
std::future<PreparedQueryResult> StartupStatement<T>::QueryAsync()
{
    return _pool.AsyncQuery(_make()).template TakeFuture<PreparedQueryResult>();
}

template <class T>
PreparedQueryResult StartupStatement<T>::QueryNow()
{
    return _pool.Query(_make());
}

StartupQueries::StartupQueries()
{
    std::vector<StartupQueryBase*> queries = GetRegisteredQueries();
    std::ranges::stable_sort(queries, std::ranges::greater(), &StartupQueryBase::_weight);
    for (StartupQueryBase* query : queries)
        query->Start();
}

StartupQueries::~StartupQueries()
{
    for (StartupQueryBase* query : GetRegisteredQueries())
        query->Drop();
}

template class TC_DATABASE_API StartupQueryResult<QueryResult>;
template class TC_DATABASE_API StartupQueryResult<PreparedQueryResult>;
template class TC_DATABASE_API StartupQuery<WorldDatabaseConnection>;
template class TC_DATABASE_API StartupQuery<CharacterDatabaseConnection>;
template class TC_DATABASE_API StartupQuery<HotfixDatabaseConnection>;
template class TC_DATABASE_API StartupStatement<WorldDatabaseConnection>;
template class TC_DATABASE_API StartupStatement<CharacterDatabaseConnection>;
