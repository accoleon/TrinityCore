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
#include "Creature.h"
#include "MotionMaster.h"
#include "GitRevision.h"
#include "Log.h"
#include "ObjectGuid.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <sqlite3.h>
#include <chrono>
#include <cmath>
#include <ctime>
#include <algorithm>
#include <filesystem>
#include <map>
#include <tuple>
#include <vector>

namespace
{
    constexpr auto FLUSH_MS = std::chrono::milliseconds(250);
    constexpr size_t MAX_QUEUED = 200000;
    char const* const DEFAULT_FILE = "/logs/bots-events.sqlite";

    int64 NowMs()
    {
        return BotEventLog::NowMs();
    }

    // The per-update accounting's totals, the same columns on attempt, trip, hop and segment.
#define BOT_TOTALS_COLS \
        "  dead_ms INTEGER, transit_ms INTEGER, combat_ms INTEGER, retreat_ms INTEGER, rest_ms INTEGER, cast_ms INTEGER," \
        "  walking_ms INTEGER, moving_other_ms INTEGER, standing_ms INTEGER, unclassified_ms INTEGER, odometer_yd REAL," \
        "  max_step_yd REAL, repaths INTEGER"
#define BOT_TOTALS_SET \
        "dead_ms = ?, transit_ms = ?, combat_ms = ?, retreat_ms = ?, rest_ms = ?, cast_ms = ?, walking_ms = ?," \
        " moving_other_ms = ?, standing_ms = ?, unclassified_ms = ?, odometer_yd = ?, max_step_yd = ?, repaths = ?"

    char const* const SCHEMA_SQL =
        "CREATE TABLE IF NOT EXISTS run ("
        "  run_id INTEGER PRIMARY KEY, started_ms INTEGER NOT NULL, build TEXT NOT NULL, label TEXT);"
        "CREATE TABLE IF NOT EXISTS bot ("
        "  guid INTEGER PRIMARY KEY, name TEXT NOT NULL, race INTEGER, class INTEGER);"
        "CREATE TABLE IF NOT EXISTS event ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, t INTEGER NOT NULL, guid INTEGER,"
        "  subsystem TEXT NOT NULL, feature TEXT NOT NULL, type TEXT NOT NULL, by TEXT NOT NULL,"
        "  map INTEGER, x REAL, y REAL, z REAL, level INTEGER, payload TEXT NOT NULL,"
        "  attempt_id INTEGER, trip_id INTEGER);"
        "CREATE INDEX IF NOT EXISTS event_guid_t ON event (guid, t);"
        "CREATE INDEX IF NOT EXISTS event_kind ON event (subsystem, feature, type);"
        "CREATE INDEX IF NOT EXISTS event_attempt ON event (attempt_id);"
        "CREATE INDEX IF NOT EXISTS event_trip ON event (trip_id);"
        // The spans. A step is one row per (character, guide, step index), kept across logins and runs.
        // An attempt / trip / hop row is INSERTed when it opens (ended_ms NULL) and UPDATEd when it closes.
        "CREATE TABLE IF NOT EXISTS step ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, guide TEXT NOT NULL, step_index INTEGER NOT NULL,"
        "  zygor_step INTEGER, action TEXT, quest_id INTEGER, UNIQUE (guid, guide, step_index));"
        "CREATE TABLE IF NOT EXISTS attempt ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, step_id INTEGER, run_id INTEGER NOT NULL,"
        "  opened_ms INTEGER NOT NULL, opened_by TEXT NOT NULL, ended_ms INTEGER, ended_by TEXT, reason TEXT,"
        "  framework_attempts INTEGER, target_npc INTEGER, target_go INTEGER, target_item INTEGER," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS attempt_step ON attempt (step_id);"
        "CREATE INDEX IF NOT EXISTS attempt_guid ON attempt (guid, opened_ms);"
        "CREATE TABLE IF NOT EXISTS trip ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, attempt_id INTEGER, run_id INTEGER NOT NULL, trip_no INTEGER,"
        "  site TEXT, opened_ms INTEGER NOT NULL, ended_ms INTEGER, outcome TEXT, detail TEXT,"
        "  from_uimap INTEGER, to_uimap INTEGER, to_map INTEGER, to_x REAL, to_y REAL, to_z REAL, cost_s REAL,"
        "  hops INTEGER, hops_done INTEGER, replans INTEGER," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS trip_attempt ON trip (attempt_id);"
        "CREATE INDEX IF NOT EXISTS trip_guid ON trip (guid, opened_ms);"
        "CREATE TABLE IF NOT EXISTS hop ("
        "  id INTEGER PRIMARY KEY, trip_id INTEGER NOT NULL, hop INTEGER NOT NULL, kind TEXT, edge_id INTEGER, title TEXT,"
        "  opened_ms INTEGER NOT NULL, ended_ms INTEGER, outcome TEXT, how TEXT," BOT_TOTALS_COLS ");"
        "CREATE INDEX IF NOT EXISTS hop_trip ON hop (trip_id);"
        // One row per stretch of a bot's timeline with one goal, situation, target, activity and movement
        // command; a segment never crosses an attempt/trip/hop boundary.
        "CREATE TABLE IF NOT EXISTS segment ("
        "  id INTEGER PRIMARY KEY, guid INTEGER NOT NULL, run_id INTEGER NOT NULL, attempt_id INTEGER, trip_id INTEGER,"
        "  hop_id INTEGER, opened_ms INTEGER NOT NULL, ended_ms INTEGER, ended_by TEXT, goal TEXT, situation TEXT,"
        "  target_guid INTEGER, target_entry INTEGER, activity TEXT," BOT_TOTALS_COLS ", path_result INTEGER, path_left_yd REAL);"
        "CREATE INDEX IF NOT EXISTS segment_guid ON segment (guid, opened_ms);"
        "CREATE INDEX IF NOT EXISTS segment_trip ON segment (trip_id);"
        "CREATE INDEX IF NOT EXISTS segment_attempt ON segment (attempt_id);"
        // One boss encounter pull (BotEncounterReport), its rows written once at the encounter's end. Amounts are
        // 64-bit integers, *_ms UTC epoch ms, guid the player's guid counter.
        "CREATE TABLE IF NOT EXISTS encounter ("
        "  id INTEGER PRIMARY KEY, run_id INTEGER NOT NULL, map INTEGER NOT NULL, instance_id INTEGER NOT NULL,"
        "  difficulty INTEGER NOT NULL, encounter_id INTEGER NOT NULL, name TEXT NOT NULL, lfg_dungeon INTEGER NOT NULL,"
        "  group_size INTEGER NOT NULL, opened_ms INTEGER NOT NULL, ended_ms INTEGER NOT NULL, result TEXT NOT NULL);"
        "CREATE TABLE IF NOT EXISTS encounter_player ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, name TEXT NOT NULL, class INTEGER, spec INTEGER, role TEXT,"
        "  queued_role TEXT, is_bot INTEGER NOT NULL, strategy TEXT NOT NULL, item_level REAL, present_ms INTEGER NOT NULL,"
        "  active_ms INTEGER NOT NULL, deaths INTEGER NOT NULL, PRIMARY KEY (encounter, guid));"
        "CREATE TABLE IF NOT EXISTS encounter_spell ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, source_entry INTEGER NOT NULL, spell INTEGER NOT NULL,"
        "  kind TEXT NOT NULL, amount INTEGER NOT NULL, overkill INTEGER NOT NULL, absorbed INTEGER NOT NULL,"
        "  overheal INTEGER NOT NULL, hits INTEGER NOT NULL, crits INTEGER NOT NULL, max_hit INTEGER NOT NULL,"
        "  UNIQUE (encounter, guid, source_entry, spell, kind));"
        "CREATE TABLE IF NOT EXISTS encounter_target ("
        "  encounter INTEGER NOT NULL, target_guid INTEGER NOT NULL, entry INTEGER NOT NULL, name TEXT NOT NULL,"
        "  max_health INTEGER NOT NULL, health_start INTEGER NOT NULL, health_end INTEGER NOT NULL,"
        "  damage_all INTEGER NOT NULL, damage_players INTEGER NOT NULL, healed INTEGER NOT NULL, killed INTEGER NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_target_enc ON encounter_target (encounter);"
        "CREATE TABLE IF NOT EXISTS encounter_death ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, t_ms INTEGER NOT NULL, spell INTEGER NOT NULL,"
        "  killer_entry INTEGER NOT NULL, killer_name TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_death_enc ON encounter_death (encounter);"
        // An encounter's own lines (BotEncounterReport::Note): t_ms since the pull, a key, a number and a text.
        "CREATE TABLE IF NOT EXISTS encounter_note ("
        "  encounter INTEGER NOT NULL, t_ms INTEGER NOT NULL, key TEXT NOT NULL, value REAL NOT NULL, text TEXT NOT NULL);"
        "CREATE INDEX IF NOT EXISTS encounter_note_enc ON encounter_note (encounter);"
        // The auras a player received during the encounter: per (player, spell, source player, source pet entry) the
        // applications and the uptime in ms; self = the player's own aura (source_guid = guid), with its refreshes and
        // sources (BotEncounterReport's class comment).
        "CREATE TABLE IF NOT EXISTS encounter_aura ("
        "  encounter INTEGER NOT NULL, guid INTEGER NOT NULL, spell INTEGER NOT NULL, source_guid INTEGER NOT NULL,"
        "  source_entry INTEGER NOT NULL, source_name TEXT NOT NULL, applications INTEGER NOT NULL, uptime_ms INTEGER NOT NULL,"
        "  self INTEGER NOT NULL DEFAULT 0, refreshes INTEGER NOT NULL DEFAULT 0, sources TEXT NOT NULL DEFAULT '');"
        "CREATE INDEX IF NOT EXISTS encounter_aura_enc ON encounter_aura (encounter);";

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

    /// First run's start (UTC epoch ms) of a file at the current schema; -1 when it has no `run` row.
    int64 FirstRunMs(std::string const& path)
    {
        sqlite3* db = nullptr;
        int64 first = -1;
        if (sqlite3_open_v2(path.c_str(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK)
        {
            sqlite3_stmt* st = nullptr;
            if (sqlite3_prepare_v2(db, "SELECT MIN(started_ms) FROM run", -1, &st, nullptr) == SQLITE_OK
                && sqlite3_step(st) == SQLITE_ROW && sqlite3_column_type(st, 0) != SQLITE_NULL)
                first = sqlite3_column_int64(st, 0);
            sqlite3_finalize(st);
        }
        sqlite3_close(db);
        return first;
    }

    /// A file is kept beside the new one, renamed with its version and the UTC time it was set aside (its
    /// -wal/-shm with it). `reason` completes the log line.
    void SetAside(std::string const& path, int32 version, std::string const& reason)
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
        TC_LOG_INFO("bots", "BotEventLog: {} {}; kept as {}", path, reason, aside);
    }

    /// True for `<base>.v<digits>.<YYYYmmddTHHMMSSZ>` exactly.
    bool IsAsideName(std::string const& name, std::string const& base)
    {
        std::string const prefix = base + ".v";
        if (name.size() <= prefix.size() || name.compare(0, prefix.size(), prefix) != 0)
            return false;
        size_t i = prefix.size();
        size_t const digits = i;
        while (i < name.size() && name[i] >= '0' && name[i] <= '9')
            ++i;
        if (i == digits || i >= name.size() || name[i] != '.')
            return false;
        std::string const stamp = name.substr(i + 1);
        if (stamp.size() != 16 || stamp[8] != 'T' || stamp[15] != 'Z')
            return false;
        for (size_t k = 0; k < 15; ++k)
            if (k != 8 && (stamp[k] < '0' || stamp[k] > '9'))
                return false;
        return true;
    }

    /// Removes all but the newest `keep` set-aside files (by stamp) with their -wal/-shm.
    void PruneAsides(std::string const& path, int32 keep)
    {
        if (keep <= 0)
            return;
        namespace fs = std::filesystem;
        std::error_code ec;
        fs::path const file(path);
        fs::path dir = file.parent_path();
        if (dir.empty())
            dir = ".";
        std::string const base = file.filename().string();
        std::vector<std::pair<std::string, fs::path>> asides;      // stamp, path
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        {
            std::string const name = it->path().filename().string();
            if (IsAsideName(name, base))
                asides.emplace_back(name.substr(name.rfind('.') + 1), it->path());
        }
        if (ec)
            TC_LOG_ERROR("bots", "BotEventLog: cannot list {}: {}", dir.string(), ec.message());
        if (asides.size() <= size_t(keep))
            return;
        std::sort(asides.begin(), asides.end());
        for (size_t i = 0; i + size_t(keep) < asides.size(); ++i)
        {
            fs::path const& victim = asides[i].second;
            for (char const* suffix : { "", "-wal", "-shm" })
            {
                std::error_code rc;
                fs::path const target = victim.string() + suffix;
                if (fs::exists(target, rc) && !fs::remove(target, rc) && rc)
                    TC_LOG_ERROR("bots", "BotEventLog: cannot remove {}: {}", target.string(), rc.message());
            }
            TC_LOG_INFO("bots", "BotEventLog: removed {} (Bot.EventLog.KeepFiles = {})", victim.string(), keep);
        }
    }
}

char const* BotActivityClassName(BotActivityClass c)
{
    switch (c)
    {
        case BotActivityClass::Dead:         return "dead";
        case BotActivityClass::Transit:      return "transit";
        case BotActivityClass::Combat:       return "combat";
        case BotActivityClass::Retreat:      return "retreat";
        case BotActivityClass::Rest:         return "rest";
        case BotActivityClass::Cast:         return "cast";
        case BotActivityClass::Walking:      return "walking";
        case BotActivityClass::MovingOther:  return "moving_other";
        case BotActivityClass::Standing:     return "standing";
        case BotActivityClass::Unclassified: return "unclassified";
        case BotActivityClass::Count:        break;
    }
    return "unclassified";
}

int64 BotEventLog::NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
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

    _healAmounts.store(sConfigMgr->GetBoolDefault("Bot.EventLog.HealAmounts", true, true));
    std::string const path = sConfigMgr->GetStringDefault("Bot.EventLog.File", DEFAULT_FILE, true);
    int32 const maxAgeDays = sConfigMgr->GetIntDefault("Bot.EventLog.MaxAgeDays", 7, true);
    int32 const keepFiles = sConfigMgr->GetIntDefault("Bot.EventLog.KeepFiles", 4, true);
    if (!Open(path, maxAgeDays, keepFiles))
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

bool BotEventLog::Open(std::string const& path, int32 maxAgeDays, int32 keepFiles)
{
    std::error_code ec;
    if (std::filesystem::exists(path, ec))
    {
        int32 const version = UserVersion(path);
        if (version != SCHEMA_VERSION)
            SetAside(path, version, Trinity::StringFormat("was written under schema v{} (this build writes v{})",
                version, SCHEMA_VERSION));
        else if (maxAgeDays > 0)
        {
            int64 const first = FirstRunMs(path);
            int64 const ageMs = NowMs() - first;
            if (first >= 0 && ageMs > int64(maxAgeDays) * 86400000)
                SetAside(path, version, Trinity::StringFormat("first run {} days ago, past Bot.EventLog.MaxAgeDays = {}",
                    ageMs / 86400000, maxAgeDays));
        }
    }
    PruneAsides(path, keepFiles);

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

    for (auto const& [table, counter] : { std::pair<char const*, std::atomic<uint64>*>{ "attempt", &_lastAttempt },
            { "trip", &_lastTrip }, { "hop", &_lastHop }, { "segment", &_lastSegment }, { "encounter", &_lastEncounter } })
    {
        sqlite3_stmt* max = nullptr;
        uint64 last = 0;
        if (sqlite3_prepare_v2(_db, Trinity::StringFormat("SELECT COALESCE(MAX(id), 0) FROM {}", table).c_str(), -1, &max, nullptr) == SQLITE_OK
            && sqlite3_step(max) == SQLITE_ROW)
            last = uint64(sqlite3_column_int64(max, 0));
        sqlite3_finalize(max);
        counter->store(last);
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
            "INSERT INTO event (run_id, t, guid, subsystem, feature, type, by, map, x, y, z, level, payload, attempt_id, trip_id) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", -1, &_insertEvent, nullptr) != SQLITE_OK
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
    for (auto& [sql, st] : _spanStmts)
        sqlite3_finalize(st);
    _spanStmts.clear();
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

void BotEventLog::PushSql(char const* sql, std::vector<SqlVal>&& args)
{
    Record r;
    r.Sql = sql;
    r.Args = std::move(args);
    Push(std::move(r));
}

void BotEventLog::SetRunLabel(std::string label)
{
    if (!Enabled())
        return;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _runLabel = label;
    }
    std::vector<SqlVal> args;
    args.push_back(SqlVal::Str(label));
    args.push_back(SqlVal::RunId());
    PushSql("UPDATE run SET label = ? WHERE run_id = ?", std::move(args));
}

std::string BotEventLog::GetRunLabel() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _runLabel;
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
        if (r.Sql)
        {
            sqlite3_stmt*& st = _spanStmts[r.Sql];
            if (!st && sqlite3_prepare_v2(_db, r.Sql, -1, &st, nullptr) != SQLITE_OK)
            {
                TC_LOG_ERROR("bots", "BotEventLog: cannot prepare `{:.80}`: {}", r.Sql, sqlite3_errmsg(_db));
                st = nullptr;
                continue;
            }
            int i = 0;
            for (SqlVal const& v : r.Args)
            {
                ++i;
                switch (v.K)
                {
                    case SqlVal::Null: sqlite3_bind_null(st, i); break;
                    case SqlVal::Int: sqlite3_bind_int64(st, i, v.I); break;
                    case SqlVal::Real: sqlite3_bind_double(st, i, v.R); break;
                    case SqlVal::Text: sqlite3_bind_text(st, i, v.S.c_str(), int(v.S.size()), SQLITE_STATIC); break;
                    case SqlVal::Run: sqlite3_bind_int64(st, i, _runId); break;
                }
            }
            if (sqlite3_step(st) != SQLITE_DONE)
                TC_LOG_ERROR("bots", "BotEventLog: `{:.60}` failed: {}", r.Sql, sqlite3_errmsg(_db));
            sqlite3_reset(st);
            continue;
        }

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
        if (r.AttemptId) sqlite3_bind_int64(st, 14, int64(r.AttemptId)); else sqlite3_bind_null(st, 14);
        if (r.TripId) sqlite3_bind_int64(st, 15, int64(r.TripId)); else sqlite3_bind_null(st, 15);
        if (sqlite3_step(st) != SQLITE_DONE)
            TC_LOG_ERROR("bots", "BotEventLog: insert of {}.{}.{} failed: {}", r.Subsystem, r.Feature, r.Type, sqlite3_errmsg(_db));
        sqlite3_reset(st);
    }

    Exec(_db, "COMMIT");
}

using SV = BotEventLog::SqlVal;

namespace
{
    /// The totals' 13 values in BOT_TOTALS_SET order, NULLs when there are none.
    void AppendTotals(std::vector<SV>& args, BotSpanTotals const* t)
    {
        for (size_t i = 0; i < BOT_ACTIVITY_CLASSES; ++i)
            args.push_back(t ? SV::Integer(t->Ms[i]) : SV::Nul());
        args.push_back(t ? SV::Number(t->OdometerYd) : SV::Nul());
        args.push_back(t ? SV::Number(t->MaxStepYd) : SV::Nul());
        args.push_back(t ? SV::Integer(t->Repaths) : SV::Nul());
    }
}

uint64 BotEventLog::OpenAttempt(int64 nowMs, StepKey const& step, char const* openedBy, uint32 targetNpc, uint32 targetGo, uint32 targetItem)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastAttempt;
    PushSql("INSERT OR IGNORE INTO step (guid, guide, step_index, zygor_step, action, quest_id) VALUES (?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(step.Guid)), SV::Str(step.Guide), SV::Integer(step.Index), SV::Integer(step.ZygorStep), SV::Str(step.Action),
          SV::Integer(step.QuestId) });
    PushSql("INSERT INTO attempt (id, guid, step_id, run_id, opened_ms, opened_by, target_npc, target_go, target_item) "
        "VALUES (?, ?, (SELECT id FROM step WHERE guid = ? AND guide = ? AND step_index = ?), ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(step.Guid)), SV::Integer(int64(step.Guid)), SV::Str(step.Guide), SV::Integer(step.Index),
          SV::RunId(), SV::Integer(nowMs), SV::Str(openedBy), SV::Integer(targetNpc), SV::Integer(targetGo), SV::Integer(targetItem) });
    return id;
}

void BotEventLog::CloseAttempt(int64 nowMs, uint64 id, char const* endedBy, std::string_view reason, uint32 frameworkAttempts,
    BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(endedBy), SV::Str(reason), SV::Integer(frameworkAttempts) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE attempt SET ended_ms = ?, ended_by = ?, reason = ?, framework_attempts = ?, " BOT_TOTALS_SET " WHERE id = ?",
        std::move(args));
}

uint64 BotEventLog::OpenTrip(int64 nowMs, TripOpen const& t)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastTrip;
    PushSql("INSERT INTO trip (id, guid, attempt_id, run_id, trip_no, site, opened_ms, from_uimap, to_uimap, to_map, to_x, to_y, to_z, cost_s, hops) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(t.Guid)), SV::IdOrNull(t.AttemptId), SV::RunId(), SV::Integer(t.TripNo), SV::Str(t.Site),
          SV::Integer(nowMs), SV::Integer(t.FromUiMap), SV::Integer(t.ToUiMap), SV::Integer(t.ToMap), SV::Number(t.ToX), SV::Number(t.ToY),
          SV::Number(t.ToZ), SV::Number(t.CostS), SV::Integer(t.Hops) });
    return id;
}

void BotEventLog::CloseTrip(int64 nowMs, uint64 id, char const* outcome, std::string_view detail, uint32 hopsDone, uint32 hops, uint32 replans,
    BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(outcome), SV::Str(detail), SV::Integer(hopsDone), SV::Integer(hops), SV::Integer(replans) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE trip SET ended_ms = ?, outcome = ?, detail = ?, hops_done = ?, hops = ?, replans = ?, " BOT_TOTALS_SET " WHERE id = ?",
        std::move(args));
}

uint64 BotEventLog::OpenHop(int64 nowMs, uint64 tripId, uint32 hop, std::string_view kind, uint32 edgeId, std::string_view title)
{
    if (!tripId || !Enabled())
        return 0;
    uint64 const id = ++_lastHop;
    PushSql("INSERT INTO hop (id, trip_id, hop, kind, edge_id, title, opened_ms) VALUES (?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(tripId)), SV::Integer(hop), SV::Str(kind), SV::Integer(edgeId), SV::Str(title),
          SV::Integer(nowMs) });
    return id;
}

void BotEventLog::CloseHop(int64 nowMs, uint64 id, char const* outcome, std::string_view how, BotSpanTotals const* totals)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(outcome), SV::Str(how) };
    AppendTotals(args, totals);
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE hop SET ended_ms = ?, outcome = ?, how = ?, " BOT_TOTALS_SET " WHERE id = ?", std::move(args));
}

uint64 BotEventLog::OpenSegment(SegmentOpen const& g)
{
    if (!Enabled())
        return 0;
    uint64 const id = ++_lastSegment;
    PushSql("INSERT INTO segment (id, guid, run_id, attempt_id, trip_id, hop_id, opened_ms, goal, situation, target_guid, target_entry, activity) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        { SV::Integer(int64(id)), SV::Integer(int64(g.Guid)), SV::RunId(), SV::IdOrNull(g.AttemptId), SV::IdOrNull(g.TripId), SV::IdOrNull(g.HopId),
          SV::Integer(g.OpenedMs), SV::Str(g.Goal), SV::Str(g.Situation), SV::IdOrNull(g.TargetGuid),
          g.TargetGuid ? SV::Integer(g.TargetEntry) : SV::Nul(), SV::Str(g.Activity) });
    return id;
}

void BotEventLog::CloseSegment(int64 nowMs, uint64 id, char const* endedBy, BotSpanTotals const& totals, int32 pathResult, double pathLeftYd)
{
    if (!id || !Enabled())
        return;
    std::vector<SV> args{ SV::Integer(nowMs), SV::Str(endedBy) };
    AppendTotals(args, &totals);
    args.push_back(pathResult >= 0 ? SV::Integer(pathResult) : SV::Nul());
    args.push_back(pathLeftYd >= 0.0 ? SV::Number(pathLeftYd) : SV::Nul());
    args.push_back(SV::Integer(int64(id)));
    PushSql("UPDATE segment SET ended_ms = ?, ended_by = ?, " BOT_TOTALS_SET ", path_result = ?, path_left_yd = ? WHERE id = ?", std::move(args));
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

BotEvent& BotEvent::Span(uint64 attemptId, uint64 tripId)
{
    if (_on)
    {
        _r.AttemptId = attemptId;
        _r.TripId = tripId;
    }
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
    _r.T = _atMs ? _atMs : NowMs();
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

namespace
{
    // The last Travel.door row per (mover, door, bot); a chase re-paths every tick its target moves.
    std::mutex DoorRowLock;
    std::map<std::tuple<ObjectGuid, uint64, uint64>, int64> DoorRowLast;

    bool DoorRowDue(ObjectGuid const& mover, uint64 door, uint64 bot)
    {
        int64 const now = BotEventLog::NowMs();
        std::lock_guard<std::mutex> lock(DoorRowLock);
        if (DoorRowLast.size() > 4096)
            for (auto it = DoorRowLast.begin(); it != DoorRowLast.end();)
                it = now - it->second > BotDoorRows::DOOR_ROW_MS ? DoorRowLast.erase(it) : std::next(it);
        int64& last = DoorRowLast[std::make_tuple(mover, door, bot)];
        if (last && now - last < BotDoorRows::DOOR_ROW_MS)
            return false;
        last = now;
        return true;
    }
}

Player const* BotDoorRows::AsBot(Unit const* unit)
{
    Player const* const player = unit ? unit->ToPlayer() : nullptr;
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
        return nullptr;
    return player;
}

BotDoorRows::PreparedCut::PreparedCut() = default;
BotDoorRows::PreparedCut::PreparedCut(PreparedCut&&) noexcept = default;
BotDoorRows::PreparedCut& BotDoorRows::PreparedCut::operator=(PreparedCut&&) noexcept = default;
BotDoorRows::PreparedCut::~PreparedCut() = default;

BotDoorRows::PreparedCut BotDoorRows::PrepareCut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
    float x, float y, float z, uint32 pathType, float dstX, float dstY, float dstZ)
{
    PreparedCut cut;
    if (!bot || !mover || !sBotEventLog->Enabled())
        return cut;
    Creature const* const creature = mover->ToCreature();
    cut.Event = std::make_unique<BotEvent>("Travel", "door", "cut");
    cut.Event->At(BotEventLog::NowMs()).Bot(bot).Str("unit", mover->GetGUID().ToString()).UInt("entry", creature ? creature->GetEntry() : 0)
        .Str("name", mover->GetName()).Str("via", via).UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry)
        .Real("cut_x", x).Real("cut_y", y).Real("cut_z", z).UInt("path_type", pathType)
        .Real("dst_x", dstX).Real("dst_y", dstY).Real("dst_z", dstZ)
        .UInt("motion", uint32(mover->GetMotionMaster()->GetCurrentMovementGeneratorType()))
        .Real("unit_x", mover->GetPositionX()).Real("unit_y", mover->GetPositionY()).Real("unit_z", mover->GetPositionZ());
    cut.Mover = mover->GetGUID();
    cut.DoorSpawnId = doorSpawnId;
    cut.BotCounter = bot->GetGUID().GetCounter();
    return cut;
}

void BotDoorRows::EmitCut(PreparedCut& cut, bool launched)
{
    std::unique_ptr<BotEvent> event = std::move(cut.Event);
    if (!event)
        return;
    // A probe row is deduplicated under its own key (bit 60), so it never suppresses a launched row.
    if (!DoorRowDue(cut.Mover, launched ? cut.DoorSpawnId : (cut.DoorSpawnId | (uint64(1) << 60)), cut.BotCounter))
        return;
    event->UInt("launched", launched ? 1 : 0).Emit();
}

void BotDoorRows::Cut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
    float x, float y, float z, uint32 pathType, bool launched, float dstX, float dstY, float dstZ)
{
    PreparedCut cut = PrepareCut(bot, mover, via, doorSpawnId, doorEntry, x, y, z, pathType, dstX, dstY, dstZ);
    EmitCut(cut, launched);
}

void BotDoorRows::FormationSkip(Player const* bot, Creature const* member, Creature const* leader, uint64 formationId,
    uint64 doorSpawnId, uint32 doorEntry)
{
    if (!bot || !member || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(member->GetGUID(), doorSpawnId | (uint64(1) << 63), bot->GetGUID().GetCounter()))
        return;
    BotEvent("Travel", "door", "formation_skip").Bot(bot).Str("member", member->GetGUID().ToString()).UInt("entry", member->GetEntry())
        .Str("name", member->GetName()).Str("leader", leader ? leader->GetGUID().ToString() : std::string())
        .UInt("leader_entry", leader ? leader->GetEntry() : 0).UInt("formation", formationId)
        .UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry)
        .Real("member_x", member->GetPositionX()).Real("member_y", member->GetPositionY()).Real("member_z", member->GetPositionZ()).Emit();
}

int BotDoorRows::CutBotMove(Player const* bot, std::vector<G3D::Vector3>& points, char const* via)
{
    if (!bot || points.size() < 2)
        return 0;
    PathGenerator::DoorCut cut;
    PathGenerator::DoorCutResult const result = PathGenerator::CutPointsAtClosedDoor(bot, points, cut);
    if (result == PathGenerator::DoorCutResult::None)
        return 0;
    bool const nothing = result == PathGenerator::DoorCutResult::Nothing;
    Cut(bot, bot, via, cut.DoorSpawnId, cut.DoorEntry, cut.Point.x, cut.Point.y, cut.Point.z,
        uint32(nothing ? PATHFIND_NOPATH : PATHFIND_INCOMPLETE), true);
    return nothing ? 2 : 1;
}

int BotDoorRows::CutBotPoint(Player const* bot, float& x, float& y, float& z, char const* via)
{
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->HasDoors())
        return 0;
    std::vector<G3D::Vector3> points{ G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()), G3D::Vector3(x, y, z) };
    int const result = CutBotMove(bot, points, via);
    if (result == 1)
    {
        x = points.back().x;
        y = points.back().y;
        z = points.back().z;
    }
    return result;
}

void BotDoorRows::Unreachable(Player const* bot, Creature const* creature, uint32 pathType, uint64 doorSpawnId, float dist, uint32 stallMs)
{
    if (!bot || !creature || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(creature->GetGUID(), doorSpawnId | (uint64(1) << 62), bot->GetGUID().GetCounter()))
        return;
    BotEvent("Combat", "target", "unreachable").Bot(bot).Str("unit", creature->GetGUID().ToString()).UInt("entry", creature->GetEntry())
        .Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId()).UInt("path_type", pathType).UInt("door_spawn", doorSpawnId)
        .Real("dist", dist).UInt("stall_ms", stallMs)
        .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ()).Emit();
}

void BotDoorRows::Around(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry, uint32 pathType,
    float endX, float endY, float endZ)
{
    if (!bot || !mover || !sBotEventLog->Enabled())
        return;
    if (!DoorRowDue(mover->GetGUID(), doorSpawnId | (uint64(3) << 61), bot->GetGUID().GetCounter()))
        return;
    Creature const* const creature = mover->ToCreature();
    BotEvent("Travel", "door", "around").Bot(bot).Str("unit", mover->GetGUID().ToString()).UInt("entry", creature ? creature->GetEntry() : 0)
        .Str("via", via).UInt("door_spawn", doorSpawnId).UInt("door_entry", doorEntry).UInt("path_type", pathType)
        .Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ)
        .Real("unit_x", mover->GetPositionX()).Real("unit_y", mover->GetPositionY()).Real("unit_z", mover->GetPositionZ()).Emit();
}
