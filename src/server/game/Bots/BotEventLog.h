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

#ifndef TRINITY_BOTEVENTLOG_H
#define TRINITY_BOTEVENTLOG_H

#include "Define.h"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_set>
#include <vector>

class ObjectGuid;
class Player;
struct sqlite3;
struct sqlite3_stmt;

/**
 * BotEventLog (roadmap item 824): the bot framework's structured log, one SQLite file per stack.
 *
 * An event is one typed row - `subsystem.feature.type` (`Guide.step.failed`), the bot it is about, where
 * the bot stood, and a JSON payload of the type's own fields - instead of a Bots.log text line. A call
 * site builds a `BotEvent` and `Emit()`s it; that only appends to an in-memory queue under a mutex (no
 * formatting beyond the payload, no I/O), so map threads and the world thread emit concurrently. One
 * writer thread owns the only SQLite connection and inserts what queued every `FLUSH_MS` in one
 * transaction. The queue is bounded: past `MAX_QUEUED` an event is dropped and counted, and the writer
 * records the count as a `Debug.eventlog.dropped` event.
 *
 * The file (`Bot.EventLog.File`) is a debugging record, not world state: its tables are created by the
 * binary, and a file written under another `SCHEMA_VERSION` (PRAGMA user_version) is moved aside as
 * `<file>.v<old>.<UTC stamp>` and a new one started. One `run` row per server start; `bot` maps a guid to
 * its name, race and class.
 *
 * `Bot.EventLog.Level` = 0 turns it off (every `BotEvent` is then a no-op).
 */
class TC_GAME_API BotEventLog
{
public:
    /// Bump with every change to the tables or to an event's fields.
    static constexpr int32 SCHEMA_VERSION = 1;

    struct Record
    {
        int64 T = 0;                    // UTC epoch milliseconds
        uint64 Guid = 0;                // 0 = not about one bot
        char const* Subsystem = "";
        char const* Feature = "";
        char const* Type = "";
        char const* By = "bot";         // bot | gm | framework
        bool HasPos = false;
        uint32 Map = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 Level = 0;
        std::string Name;               // set with the bot: fills the `bot` table once per run
        uint8 Race = 0, Class = 0;
        std::string Payload;            // a JSON object, "{}" when empty
    };

    static BotEventLog* instance();

    /// Reads the config, opens (or rotates) the file, writes the run row and starts the writer.
    void Start();
    /// Drains the queue and closes the file. Also run by the destructor.
    void Stop();

    bool Enabled() const { return _running.load(std::memory_order_relaxed); }
    void Push(Record&& record);

private:
    BotEventLog() = default;
    ~BotEventLog();

    bool Open(std::string const& path);
    void WriterLoop();
    void WriteBatch(std::vector<Record>& batch);
    void Close();

    std::atomic<bool> _running{ false };
    std::mutex _mutex;
    std::condition_variable _wake;
    std::vector<Record> _queue;         // guarded by _mutex
    uint64 _dropped = 0;                // guarded by _mutex
    bool _stop = false;                 // guarded by _mutex
    std::thread _writer;

    // Writer thread only (and Start/Stop around it).
    sqlite3* _db = nullptr;
    sqlite3_stmt* _insertEvent = nullptr;
    sqlite3_stmt* _upsertBot = nullptr;
    int64 _runId = 0;
    std::unordered_set<uint64> _botsSeen;
};

#define sBotEventLog BotEventLog::instance()

/**
 * One event under construction. Every setter is a no-op while the log is off, so a call site costs a
 * branch when nobody records:
 *
 *   BotEvent("Guide", "step", "failed").Bot(bot).Str("guide", key).UInt("step", index).Emit();
 */
class TC_GAME_API BotEvent
{
public:
    BotEvent(char const* subsystem, char const* feature, char const* type);

    /// The bot it is about: guid, name, race, class, level, map and position.
    BotEvent& Bot(Player const* bot);
    /// A bot that is not in the world (a login being requested, a logout of a session without a player).
    BotEvent& Guid(ObjectGuid const& guid);
    /// The same, from a player guid's counter.
    BotEvent& GuidCounter(uint64 counter);
    /// Who caused it: "bot" (default), "gm" (a GM command) or "framework" (the pool, a shutdown).
    BotEvent& By(char const* by);

    BotEvent& Str(char const* key, std::string_view value);
    BotEvent& Int(char const* key, int64 value);
    BotEvent& UInt(char const* key, uint64 value);
    BotEvent& Real(char const* key, double value);
    BotEvent& Bool(char const* key, bool value);
    /// A value that is already JSON (an array or object built by the caller).
    BotEvent& Json(char const* key, std::string_view json);

    void Emit();

    /// `value` as a JSON string literal, quotes included.
    static std::string Quote(std::string_view value);

private:
    void Key(char const* key);

    bool _on;
    BotEventLog::Record _r;
};

#endif
