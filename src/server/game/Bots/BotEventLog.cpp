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

#include "BotEventLog.h"
#include "Config.h"
#include "GitRevision.h"
#include "Log.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "StringFormat.h"
#include <sqlite3.h>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>

namespace
{
    constexpr auto FLUSH_MS = std::chrono::milliseconds(250);
    constexpr size_t MAX_QUEUED = 200000;
    char const* const DEFAULT_FILE = "/logs/bots-events.sqlite";

    int64 NowMs()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    }

    char const* const SCHEMA_SQL =
        "CREATE TABLE IF NOT EXISTS run ("
        "  run_id INTEGER PRIMARY KEY, started_ms INTEGER NOT NULL, build TEXT NOT NULL, label TEXT);"
        "CREATE TABLE IF NOT EXISTS bot ("
        "  guid INTEGER PRIMARY KEY, name TEXT NOT NULL, race INTEGER, class INTEGER);"
        "CREATE TABLE IF NOT EXISTS event ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER,"
        "  subsystem TEXT NOT NULL, feature TEXT NOT NULL, type TEXT NOT NULL, by TEXT NOT NULL,"
        "  map INTEGER, x REAL, y REAL, z REAL, level INTEGER, payload TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS event_guid_t ON event (guid, t);"
        "CREATE INDEX IF NOT EXISTS event_kind ON event (subsystem, feature, type);";

    bool Exec(sqlite3* db, char const* sql)
    {
        char* err = nullptr;
        if (sqlite3_exec(db, sql, nullptr, nullptr, &err) == SQLITE_OK)
            return true;
        TC_LOG_ERROR("bots", "BotEventLog: `{:.80}` failed: {}", sql, err ? err : "?");
        sqlite3_free(err);
        return false;
    }

    int32 UserVersion(std::string const& path)
    {
        sqlite3* db = nullptr;
        int32 version = -1;
        if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK)
        {
            sqlite3_stmt* st = nullptr;
            if (sqlite3_prepare_v2(db, "PRAGMA user_version", -1, &st, nullptr) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW)
                version = sqlite3_column_int(st, 0);
            sqlite3_finalize(st);
        }
        sqlite3_close(db);
        return version;
    }

    /// A file written under another schema version is kept beside the new one, renamed with its version and the
    /// UTC time it was set aside (its -wal/-shm with it).
    void SetAside(std::string const& path, int32 version)
    {
        std::time_t const now = std::time(nullptr);
        std::tm utc{};
        gmtime_r(&now, &utc);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y%m%dT%H%M%SZ", &utc);
        std::string const aside = Trinity::StringFormat("{}.v{}.{}", path, version, stamp);
        std::error_code ec;
        for (char const* suffix : { "", "-wal", "-shm" })
            if (std::filesystem::exists(path + suffix, ec))
                std::filesystem::rename(path + suffix, aside + suffix, ec);
        TC_LOG_INFO("bots", "BotEventLog: {} was written under schema v{} (this build writes v{}); kept as {}",
            path, version, BotEventLog::SCHEMA_VERSION, aside);
    }
}

BotEventLog* BotEventLog::instance()
{
    static BotEventLog log;
    return &log;
}

BotEventLog::~BotEventLog()
{
    Stop();
}

void BotEventLog::Start()
{
    if (_running.load())
        return;

    int32 const level = sConfigMgr->GetIntDefault("Bot.EventLog.Level", 1, true);
    if (level <= 0)
    {
        TC_LOG_INFO("bots", "BotEventLog: off (Bot.EventLog.Level = {})", level);
        return;
    }

    std::string const path = sConfigMgr->GetStringDefault("Bot.EventLog.File", DEFAULT_FILE, true);
    if (!Open(path))
        return;

    {
        std::lock_guard<std::mutex> lock(_mutex);
        _stop = false;
        _queue.clear();
        _dropped = 0;
    }
    _running.store(true);
    _writer = std::thread(&BotEventLog::WriterLoop, this);
    TC_LOG_INFO("bots", "BotEventLog: writing {} (schema v{}, run {})", path, SCHEMA_VERSION, _runId);
}

bool BotEventLog::Open(std::string const& path)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec))
    {
        int32 const version = UserVersion(path);
        if (version != SCHEMA_VERSION)
            SetAside(path, version);
    }

    if (sqlite3_open_v2(path.c_str(), &_db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) != SQLITE_OK)
    {
        TC_LOG_ERROR("bots", "BotEventLog: cannot open {}: {}; the event log is off", path, _db ? sqlite3_errmsg(_db) : "?");
        Close();
        return false;
    }

    sqlite3_busy_timeout(_db, 2000);    // a reader's checkpoint, never another writer
    if (!Exec(_db, "PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL;")
        || !Exec(_db, SCHEMA_SQL)
        || !Exec(_db, Trinity::StringFormat("PRAGMA user_version = {}", SCHEMA_VERSION).c_str()))
    {
        Close();
        return false;
    }

    sqlite3_stmt* run = nullptr;
    if (sqlite3_prepare_v2(_db, "INSERT INTO run (started_ms, build) VALUES (?, ?)", -1, &run, nullptr) != SQLITE_OK)
    {
        Close();
        return false;
    }
    sqlite3_bind_int64(run, 1, NowMs());
    sqlite3_bind_text(run, 2, GitRevision::GetHash(), -1, SQLITE_TRANSIENT);
    bool const inserted = sqlite3_step(run) == SQLITE_DONE;
    sqlite3_finalize(run);
    if (!inserted)
    {
        Close();
        return false;
    }
    _runId = sqlite3_last_insert_rowid(_db);

    if (sqlite3_prepare_v2(_db,
            "INSERT INTO event (run_id, t, guid, subsystem, feature, type, by, map, x, y, z, level, payload) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", -1, &_insertEvent, nullptr) != SQLITE_OK
        || sqlite3_prepare_v2(_db, "INSERT OR REPLACE INTO bot (guid, name, race, class) VALUES (?, ?, ?, ?)", -1,
            &_upsertBot, nullptr) != SQLITE_OK)
    {
        TC_LOG_ERROR("bots", "BotEventLog: cannot prepare the inserts: {}", sqlite3_errmsg(_db));
        Close();
        return false;
    }
    _botsSeen.clear();
    return true;
}

void BotEventLog::Stop()
{
    if (!_running.exchange(false))
        return;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _stop = true;
    }
    _wake.notify_one();
    if (_writer.joinable())
        _writer.join();
    Close();
}

void BotEventLog::Close()
{
    sqlite3_finalize(_insertEvent);
    sqlite3_finalize(_upsertBot);
    _insertEvent = nullptr;
    _upsertBot = nullptr;
    if (_db)
        sqlite3_close(_db);
    _db = nullptr;
}

void BotEventLog::Push(Record&& record)
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (_stop)
        return;
    if (_queue.size() >= MAX_QUEUED)
    {
        ++_dropped;
        return;
    }
    _queue.push_back(std::move(record));
}

void BotEventLog::WriterLoop()
{
    std::vector<Record> batch;
    for (;;)
    {
        uint64 dropped = 0;
        bool stop = false;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _wake.wait_for(lock, FLUSH_MS, [this] { return _stop; });
            batch.swap(_queue);
            dropped = _dropped;
            _dropped = 0;
            stop = _stop;
        }

        if (dropped)
        {
            Record r;
            r.T = NowMs();
            r.Subsystem = "Debug";
            r.Feature = "eventlog";
            r.Type = "dropped";
            r.By = "framework";
            r.Payload = Trinity::StringFormat("{{\"n\":{},\"max_queued\":{}}}", dropped, MAX_QUEUED);
            batch.push_back(std::move(r));
        }

        if (!batch.empty())
            WriteBatch(batch);
        batch.clear();

        if (stop)
            return;
    }
}

void BotEventLog::WriteBatch(std::vector<Record>& batch)
{
    if (!Exec(_db, "BEGIN"))
        return;

    for (Record const& r : batch)
    {
        if (r.Guid && !r.Name.empty() && _botsSeen.insert(r.Guid).second)
        {
            sqlite3_bind_int64(_upsertBot, 1, int64(r.Guid));
            sqlite3_bind_text(_upsertBot, 2, r.Name.c_str(), int(r.Name.size()), SQLITE_STATIC);
            sqlite3_bind_int(_upsertBot, 3, r.Race);
            sqlite3_bind_int(_upsertBot, 4, r.Class);
            sqlite3_step(_upsertBot);
            sqlite3_reset(_upsertBot);
        }

        sqlite3_stmt* st = _insertEvent;
        sqlite3_bind_int64(st, 1, _runId);
        sqlite3_bind_int64(st, 2, r.T);
        if (r.Guid) sqlite3_bind_int64(st, 3, int64(r.Guid)); else sqlite3_bind_null(st, 3);
        sqlite3_bind_text(st, 4, r.Subsystem, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 5, r.Feature, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 6, r.Type, -1, SQLITE_STATIC);
        sqlite3_bind_text(st, 7, r.By, -1, SQLITE_STATIC);
        if (r.HasPos)
        {
            sqlite3_bind_int64(st, 8, r.Map);
            sqlite3_bind_double(st, 9, r.X);
            sqlite3_bind_double(st, 10, r.Y);
            sqlite3_bind_double(st, 11, r.Z);
        }
        else
            for (int i = 8; i <= 11; ++i)
                sqlite3_bind_null(st, i);
        if (r.Level) sqlite3_bind_int(st, 12, int(r.Level)); else sqlite3_bind_null(st, 12);
        sqlite3_bind_text(st, 13, r.Payload.c_str(), int(r.Payload.size()), SQLITE_STATIC);
        if (sqlite3_step(st) != SQLITE_DONE)
            TC_LOG_ERROR("bots", "BotEventLog: insert of {}.{}.{} failed: {}", r.Subsystem, r.Feature, r.Type, sqlite3_errmsg(_db));
        sqlite3_reset(st);
    }

    Exec(_db, "COMMIT");
}

BotEvent::BotEvent(char const* subsystem, char const* feature, char const* type) : _on(sBotEventLog->Enabled())
{
    if (!_on)
        return;
    _r.Subsystem = subsystem;
    _r.Feature = feature;
    _r.Type = type;
    _r.Payload = "{";
}

BotEvent& BotEvent::Bot(Player const* bot)
{
    if (!_on || !bot)
        return *this;
    _r.Guid = bot->GetGUID().GetCounter();
    _r.Name = bot->GetName();
    _r.Race = bot->GetRace();
    _r.Class = bot->GetClass();
    _r.Level = bot->GetLevel();
    _r.HasPos = true;
    _r.Map = bot->GetMapId();
    _r.X = bot->GetPositionX();
    _r.Y = bot->GetPositionY();
    _r.Z = bot->GetPositionZ();
    return *this;
}

BotEvent& BotEvent::Guid(ObjectGuid const& guid)
{
    if (_on)
        _r.Guid = guid.GetCounter();
    return *this;
}

BotEvent& BotEvent::GuidCounter(uint64 counter)
{
    if (_on)
        _r.Guid = counter;
    return *this;
}

BotEvent& BotEvent::By(char const* by)
{
    if (_on)
        _r.By = by;
    return *this;
}

void BotEvent::Key(char const* key)
{
    if (_r.Payload.size() > 1)
        _r.Payload += ',';
    _r.Payload += Quote(key);
    _r.Payload += ':';
}

BotEvent& BotEvent::Str(char const* key, std::string_view value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Quote(value);
    return *this;
}

BotEvent& BotEvent::Int(char const* key, int64 value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Trinity::StringFormat("{}", value);
    return *this;
}

BotEvent& BotEvent::UInt(char const* key, uint64 value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += Trinity::StringFormat("{}", value);
    return *this;
}

BotEvent& BotEvent::Real(char const* key, double value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += std::isfinite(value) ? Trinity::StringFormat("{}", value) : std::string("null");
    return *this;
}

BotEvent& BotEvent::Bool(char const* key, bool value)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += value ? "true" : "false";
    return *this;
}

BotEvent& BotEvent::Json(char const* key, std::string_view json)
{
    if (!_on)
        return *this;
    Key(key);
    _r.Payload += json.empty() ? std::string_view("null") : json;
    return *this;
}

void BotEvent::Emit()
{
    if (!_on)
        return;
    _on = false;    // one Emit per event
    _r.Payload += '}';
    _r.T = NowMs();
    sBotEventLog->Push(std::move(_r));
}

std::string BotEvent::Quote(std::string_view value)
{
    std::string o;
    o.reserve(value.size() + 2);
    o += '"';
    for (char c : value)
    {
        switch (c)
        {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (uint8(c) < 0x20)
                    o += Trinity::StringFormat("\\u{:04x}", uint32(uint8(c)));
                else
                    o += c;
        }
    }
    o += '"';
    return o;
}
