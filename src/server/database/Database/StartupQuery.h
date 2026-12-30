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
#ifndef _STARTUPQUERY_H
#define _STARTUPQUERY_H

#include "DatabaseEnvFwd.h"
#include "Define.h"
#include <functional>
#include <future>

template<typename T>
class DatabaseWorkerPool;

/// The SELECT of a whole table that a startup loader reads.
///
/// An object is defined beside its loader. StartupQueries sends the registered SELECTs to the asynchronous connections of their
/// database when the startup begins, so they run while other data loads; Get() waits for the rows. The loader keeps its place in
/// the load order, and nothing but the time at which the table is read changes: a table that anything writes during the startup
/// before its loader runs must not be read through this class.
class TC_DATABASE_API StartupQueryBase
{
public:
    StartupQueryBase(StartupQueryBase const&) = delete;
    StartupQueryBase& operator=(StartupQueryBase const&) = delete;

protected:
    explicit StartupQueryBase(uint32 weight);
    ~StartupQueryBase() = default;

private:
    friend class StartupQueries;

    virtual void Start() = 0;
    virtual void Drop() = 0;

    uint32 _weight;
};

template <class Result>
class TC_DATABASE_API StartupQueryResult : public StartupQueryBase
{
public:
    /// The rows of the early query the first time after it was started, of a new query on the calling thread otherwise.
    Result Get();

protected:
    using StartupQueryBase::StartupQueryBase;
    ~StartupQueryResult() = default;

    virtual std::future<Result> QueryAsync() = 0;
    virtual Result QueryNow() = 0;

private:
    void Start() override;
    void Drop() override;

    std::future<Result> _early;
};

/// A SELECT given as text. The queries with the highest weight, a rough duration in milliseconds, start first.
template <class T>
class TC_DATABASE_API StartupQuery final : public StartupQueryResult<QueryResult>
{
public:
    StartupQuery(DatabaseWorkerPool<T>& pool, uint32 weight, char const* sql) : StartupQueryResult(weight), _pool(pool), _sql(sql) { }

private:
    std::future<QueryResult> QueryAsync() override;
    QueryResult QueryNow() override;

    DatabaseWorkerPool<T>& _pool;
    char const* _sql;
};

/// A prepared SELECT; its statement must be prepared with the CONNECTION_BOTH flag.
template <class T>
class TC_DATABASE_API StartupStatement final : public StartupQueryResult<PreparedQueryResult>
{
public:
    using MakeStatement = PreparedStatement<T>*(*)();

    StartupStatement(DatabaseWorkerPool<T>& pool, uint32 weight, MakeStatement make) : StartupQueryResult(weight), _pool(pool), _make(make) { }

private:
    std::future<PreparedQueryResult> QueryAsync() override;
    PreparedQueryResult QueryNow() override;

    DatabaseWorkerPool<T>& _pool;
    MakeStatement _make;
};

/// Starts every registered query; the destructor frees the results no loader took.
class TC_DATABASE_API StartupQueries
{
public:
    StartupQueries();
    ~StartupQueries();

    StartupQueries(StartupQueries const&) = delete;
    StartupQueries& operator=(StartupQueries const&) = delete;
};

#endif // _STARTUPQUERY_H
