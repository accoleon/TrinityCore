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

#include "BotDb.h"
#include "BotDbQueue.h"
#include "DatabaseEnv.h"
#include <future>
#include <memory>
#include <utility>

namespace
{
    BotDbQueue writer;
}

void BotDb::Start()
{
    writer.Start();
}

void BotDb::Stop()
{
    writer.Stop();
}

void BotDb::Execute(std::string sql)
{
    writer.Give([sql = std::move(sql)] { CharacterDatabase.DirectExecute(sql.c_str()); });
}

void BotDb::Execute(CharacterDatabasePreparedStatement* stmt)
{
    writer.Give([stmt] { CharacterDatabase.DirectExecute(stmt); });
}

void BotDb::Commit(CharacterDatabaseTransaction trans)
{
    writer.Give([trans = std::move(trans)]() mutable { CharacterDatabase.DirectCommitTransaction(trans); });
}

QueryCallback BotDb::Query(CharacterDatabasePreparedStatement* stmt)
{
    auto const result = std::make_shared<std::promise<PreparedQueryResult>>();
    QueryCallback callback(result->get_future());
    writer.Give([stmt, result] { result->set_value(CharacterDatabase.Query(stmt)); });
    return callback;
}
