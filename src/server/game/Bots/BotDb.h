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

#ifndef TRINITYCORE_BOTDB_H
#define TRINITYCORE_BOTDB_H

#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "QueryCallback.h"
#include <string>

/// The bot framework's own line to the character database. Its statements run one after the other, in the order they were given, on a
/// thread of its own: no map or world thread waits for a write, a later write never overtakes an earlier one, and a read sees every
/// write given before it. The core's asynchronous workers (`CharacterDatabase.Execute`) keep no order between them.
/// Prepared statements need the CONNECTION_SYNCH flag. Thread-safe.
namespace BotDb
{
    /// From `BotMgr::Initialize`. Before it and after `Stop` a statement runs on the calling thread.
    void Start();
    /// From `BotMgr::Shutdown`: returns once every statement given so far has run.
    void Stop();

    void Execute(std::string sql);
    void Execute(CharacterDatabasePreparedStatement* stmt);
    void Commit(CharacterDatabaseTransaction trans);
    /// The result is taken by the owner's `InvokeIfReady`.
    QueryCallback Query(CharacterDatabasePreparedStatement* stmt);
}

#endif // TRINITYCORE_BOTDB_H
