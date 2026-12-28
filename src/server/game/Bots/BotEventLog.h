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
#include "ObjectGuid.h"
#include <array>
#include <memory>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <limits>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class ObjectGuid;
class Player;
class Unit;

/// What a bot is doing in one update, the per-update accounting's classes (first match wins, see
/// BotQuestMgr::UpdateActivity). The order is the column order of the totals.
enum class BotActivityClass : uint8
{
    Dead, Transit, Combat, Retreat, Rest, Cast, Walking, MovingOther, Standing, Unclassified, Count
};
constexpr size_t BOT_ACTIVITY_CLASSES = size_t(BotActivityClass::Count);
TC_GAME_API char const* BotActivityClassName(BotActivityClass c);

/// The per-update accounting over one span or segment: ms per class (their sum is the span's ended_ms - opened_ms),
/// the 2D odometer, the largest single-update move and the re-path count.
struct BotSpanTotals
{
    int64 Ms[BOT_ACTIVITY_CLASSES] = {};
    double OdometerYd = 0.0;
    double MaxStepYd = 0.0;
    uint32 Repaths = 0;
};
struct sqlite3;
struct sqlite3_stmt;

/// The tables whose rows are typed columns instead of an event's JSON payload (BotEventLog.cpp, ROW_DEFS: their columns in
/// the order a BotRow gives the cells). The rows of the first six are events too: the view `event` shows them with the
/// payload a JSON event carries.
enum class BotRowTable : uint8
{
    DamageDone, HealDone, DamageTaken, DamageWhite, DamagePetWhite, HealProjection, MemberSample, CreatureSample, MemberAura, Count
};
constexpr std::size_t BOT_ROW_TABLES = std::size_t(BotRowTable::Count);

/**
 * BotEventLog: the bot framework's structured log, one SQLite file per stack.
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
 * `<file>.v<old>.<UTC stamp>` and a new one started; so is a file whose first run is older than
 * `Bot.EventLog.MaxAgeDays`, and only the newest `Bot.EventLog.KeepFiles` set-aside files are kept. One `run`
 * row per server start; `bot` maps a guid to its name, race and class.
 *
 * The rows written many times a second (hits, heals, the healer's projection, the samples of an instance) are typed
 * columns in tables of their own: a call site fills a `BotRow`, which appends integers to a buffer of its table under the
 * same mutex. A unit a typed row names is a row of `unit`, given its id the first time it is named. `event` is a view over
 * `event_row` (the JSON events) and the typed event tables, so a reader of `event` finds every event there. Every event's
 * id comes from one counter: ids are in the order the events were emitted, whatever their table.
 *
 * `Bot.EventLog.Level` = 0 turns it off (every `BotEvent` and `BotRow` is then a no-op).
 */
class TC_GAME_API BotEventLog
{
public:
    /// Bump with every change to the tables or to an event's fields.
    static constexpr int32 SCHEMA_VERSION = 10;

    /// One bound value of a span statement. `Run` binds the current run id.
    struct SqlVal
    {
        enum Kind : uint8 { Null, Int, Real, Text, Run } K = Null;
        int64 I = 0;
        double R = 0.0;
        std::string S;
        SqlVal() = default;
        static SqlVal Nul() { return SqlVal(); }
        static SqlVal Integer(int64 v) { SqlVal x; x.K = Int; x.I = v; return x; }
        static SqlVal Number(double v) { SqlVal x; x.K = Real; x.R = v; return x; }
        static SqlVal Str(std::string_view v) { SqlVal x; x.K = Text; x.S = v; return x; }
        static SqlVal RunId() { SqlVal x; x.K = Run; return x; }
        /// NULL when `v` is 0 (an id that is not set).
        static SqlVal IdOrNull(uint64 v) { return v ? Integer(int64(v)) : Nul(); }
    };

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
        uint32 Instance = 0;            // 0 = NULL: not about an instance
        int64 Id = 0;                   // given in Push
        uint32 Level = 0;
        std::string Name;               // set with the bot: fills the `bot` table once per run
        uint8 Race = 0, Class = 0;
        std::string Payload;            // a JSON object, "{}" when empty
        uint64 AttemptId = 0;           // 0 = NULL: the guide-step attempt open when the event was emitted
        uint64 TripId = 0;              // 0 = NULL: the routed trip open when it was emitted
        // A span statement (Sql != nullptr) instead of an event row: an INSERT at open / UPDATE at close of a
        // step, attempt, trip or hop row, run by the writer in the batch's transaction.
        char const* Sql = nullptr;
        std::vector<SqlVal> Args;
    };

    // Span rows. Each Open* returns the id the row got (from a process counter seeded from the file's
    // MAX(id)), 0 while the log is off; the row is INSERTed now (ended_ms NULL) and the matching Close* UPDATEs it.
    // A crash leaves the open row. Everything goes through the same queue as events, so the order is kept.
    struct StepKey { uint64 Guid; std::string Guide; uint32 Index; uint32 ZygorStep; std::string Action; uint32 QuestId; };
    // `nowMs` is the time the caller's accounting flushed to (opened_ms / ended_ms), `totals` the span's
    // accounting (nullptr leaves the totals NULL).
    uint64 OpenAttempt(int64 nowMs, StepKey const& step, char const* openedBy, uint32 targetNpc, uint32 targetGo, uint32 targetItem);
    void CloseAttempt(int64 nowMs, uint64 id, char const* endedBy, std::string_view reason, uint32 frameworkAttempts, BotSpanTotals const* totals);
    struct TripOpen
    {
        uint64 Guid = 0; uint64 AttemptId = 0; uint32 TripNo = 0; std::string Site;
        uint32 FromUiMap = 0, ToUiMap = 0, ToMap = 0; float ToX = 0, ToY = 0, ToZ = 0; double CostS = 0; uint32 Hops = 0;
    };
    uint64 OpenTrip(int64 nowMs, TripOpen const& t);
    void CloseTrip(int64 nowMs, uint64 id, char const* outcome, std::string_view detail, uint32 hopsDone, uint32 hops, uint32 replans,
        BotSpanTotals const* totals);
    uint64 OpenHop(int64 nowMs, uint64 tripId, uint32 hop, std::string_view kind, uint32 edgeId, std::string_view title);
    void CloseHop(int64 nowMs, uint64 id, char const* outcome, std::string_view how, BotSpanTotals const* totals);

    /// A segment row - one stretch of a bot's timeline with one goal, situation, target, activity class and
    /// movement command, never crossing a span boundary. INSERTed with the open columns, UPDATEd by CloseSegment.
    struct SegmentOpen
    {
        uint64 Guid = 0, AttemptId = 0, TripId = 0, HopId = 0;
        int64 OpenedMs = 0;
        char const* Goal = "";
        char const* Situation = "";
        uint64 TargetGuid = 0;          // 0 = NULL
        uint32 TargetEntry = 0;
        char const* Activity = "";
    };
    uint64 OpenSegment(SegmentOpen const& s);
    /// `pathResult` < 0 and `pathLeftYd` < 0 are NULL (no point movement active).
    void CloseSegment(int64 nowMs, uint64 id, char const* endedBy, BotSpanTotals const& totals, int32 pathResult, double pathLeftYd);

    /// The clock opened_ms / ended_ms / event `t` are written in: UTC epoch milliseconds.
    static int64 NowMs();

    static BotEventLog* instance();

    /// Reads the config, opens (or rotates) the file, writes the run row and starts the writer.
    void Start();
    /// Start with the settings given instead of the config's; false when the file cannot be opened.
    bool StartAt(std::string const& path, int32 maxAgeDays, int32 keepFiles, bool healAmounts);
    /// Drains the queue and closes the file. Also run by the destructor.
    void Stop();

    bool Enabled() const { return _running.load(std::memory_order_relaxed); }
    /// `Bot.EventLog.HealAmounts` (read once at startup): the per-heal `Combat.heal.done` and the per-hit
    /// `Combat.damage.done` rows (every bot) are written; false while the log is off.
    bool HealAmountsEnabled() const { return Enabled() && _healAmounts.load(std::memory_order_relaxed); }
    void Push(Record&& record);
    void PushSql(char const* sql, std::vector<SqlVal>&& args);

    /// A typed row's cells: the value of a column, NULL_CELL for NULL.
    static constexpr int64 NULL_CELL = std::numeric_limits<int64>::min();
    static constexpr std::size_t MAX_ROW_CELLS = 48;
    /// Appends one row: \a cells holds the time and the table's columns (\a units and \a texts name the cells that hold a
    /// unit's id or a text, filled here).
    struct RowUnit { uint8 Cell; Unit const* Who; ObjectGuid Departed; };
    struct RowText { uint8 Cell; std::string Text; };
    void PushRow(BotRowTable table, int64* cells, std::size_t count, RowUnit const* units, std::size_t unitCount,
        RowText* texts, std::size_t textCount);
    /// The `unit` row id of \a unit under its present entry (made when it has none); 0 while the log is off or for none.
    uint64 UnitId(Unit const* unit);

    /// Sets the current run's `label` (queued through the writer thread; overwrites a previous label).
    void SetRunLabel(std::string label);
    /// The label set in this run, empty when none.
    std::string GetRunLabel() const;
    /// The current run's id (set in Open before the writer starts, never changes after).
    int64 GetRunId() const { return _runId; }
    /// The next `encounter` row id (a process counter seeded from the file's MAX(id)); 0 while the log is off.
    uint64 NextEncounterId() { return Enabled() ? ++_lastEncounter : 0; }
    /// The next `keystone_run` and `creature_combat` row ids, from the same kind of counter.
    uint64 NextKeystoneRunId() { return Enabled() ? ++_lastKeystoneRun : 0; }
    uint64 NextCreatureCombatId() { return Enabled() ? ++_lastCreatureCombat : 0; }

private:
    BotEventLog() = default;
    ~BotEventLog();

    bool Open(std::string const& path, int32 maxAgeDays, int32 keepFiles);
    void WriterLoop();
    /// The typed rows of one table: their cells one after the other, the texts their text cells index.
    struct RowBuffer
    {
        std::vector<int64> Cells;
        std::vector<std::string> Texts;
        std::size_t Rows = 0;
        void Clear() { Cells.clear(); Texts.clear(); Rows = 0; }
    };
    struct UnitKey
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        bool operator==(UnitKey const&) const = default;
    };
    struct UnitKeyHash { std::size_t operator()(UnitKey const& key) const; };
    struct UnitRow { int64 Id; ObjectGuid Guid; uint32 Entry; std::string Name; };
    struct Batch
    {
        std::vector<Record> Records;
        std::array<RowBuffer, BOT_ROW_TABLES> Rows;
        std::vector<UnitRow> Units;
    };

    int64 UnitIdLocked(Unit const* unit);
    /// The id of the creature \a guid that has left the world, named after its template.
    int64 UnitIdLocked(ObjectGuid const& guid);
    void WriteBatch(Batch& batch);
    void WriteRows(BotRowTable table, RowBuffer const& rows);
    void Close();

    std::atomic<bool> _running{ false };
    std::atomic<bool> _healAmounts{ true };
    mutable std::mutex _mutex;
    std::string _runLabel;              // guarded by _mutex
    std::condition_variable _wake;
    Batch _queue;                       // guarded by _mutex
    std::size_t _queuedRows = 0;        // guarded by _mutex: the typed rows in _queue
    std::unordered_map<UnitKey, int64, UnitKeyHash> _unitIds;    // guarded by _mutex
    int64 _lastUnit = 0;                // guarded by _mutex
    int64 _lastEvent = 0;               // guarded by _mutex
    uint64 _dropped = 0;                // guarded by _mutex
    bool _stop = false;                 // guarded by _mutex
    std::thread _writer;

    // Writer thread only (and Start/Stop around it).
    sqlite3* _db = nullptr;
    sqlite3_stmt* _insertEvent = nullptr;
    sqlite3_stmt* _upsertBot = nullptr;
    sqlite3_stmt* _insertUnit = nullptr;
    std::array<sqlite3_stmt*, BOT_ROW_TABLES> _insertRow{};
    std::unordered_map<std::string, sqlite3_stmt*> _spanStmts;
    std::atomic<uint64> _lastAttempt{ 0 }, _lastTrip{ 0 }, _lastHop{ 0 }, _lastSegment{ 0 }, _lastEncounter{ 0 },
        _lastKeystoneRun{ 0 }, _lastCreatureCombat{ 0 };
    int64 _runId = 0;
    std::unordered_set<uint64> _botsSeen;
};

#define sBotEventLog BotEventLog::instance()

class Creature;
class BotEvent;
namespace G3D { class Vector3; }

/**
 * The Travel.door rows. A closed door's collision is not in the navmesh, so a path or a spline is cut before
 * it (PathGenerator::CutAtClosedDoor, Map::GetClosedDoorOnSegment); a formation member whose path to the target is cut
 * does not assist (CreatureGroup::MemberEngagingTarget). Each row is about a bot: its own cut, the cut of a creature
 * chasing it, a formation member skipped while it was engaged. One row per mover, door and bot per DOOR_ROW_MS.
 */
namespace BotDoorRows
{
    constexpr int64 DOOR_ROW_MS = 5000;

    /// The bot player \a unit is; nullptr when it is not a player of a bot session.
    TC_GAME_API Player const* AsBot(Unit const* unit);
    /// Travel.door.cut on \a bot: \a mover's path (type \a pathType, from \a via) now ends at (x, y, z) before the door.
    /// \a launched is the row's `launched` field. 1: a spline or leg to the cut point was launched (or the move
    /// request was acted on: a NOPATH cut stands the bot). 0: a probe - the path was searched to test a point (a hazard escape
    /// spot, a steering candidate, a reach check) and no move followed, or the launch was refused. \a atMs: the time the cut
    /// happened (0 = now). Launched and probe rows are deduplicated apart, so a probe never suppresses a launched row.
    TC_GAME_API void Cut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
        float x, float y, float z, uint32 pathType, bool launched, float dstX = 0.0f, float dstY = 0.0f, float dstZ = 0.0f);
    /// A Travel.door.cut row whose fields are read from the bot and the mover when the cut happens and that is
    /// written later (EmitCut) with its `launched` field, so a deferred write reads no unit (the holder can be destroyed with
    /// the bot's MotionMaster). Empty (no Event) while the event log is off.
    struct TC_GAME_API PreparedCut
    {
        std::unique_ptr<BotEvent> Event;
        ObjectGuid Mover;
        uint64 DoorSpawnId = 0;
        uint64 BotCounter = 0;
        PreparedCut();
        PreparedCut(PreparedCut&&) noexcept;
        PreparedCut& operator=(PreparedCut&&) noexcept;
        ~PreparedCut();
    };
    TC_GAME_API PreparedCut PrepareCut(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry,
        float x, float y, float z, uint32 pathType, float dstX = 0.0f, float dstY = 0.0f, float dstZ = 0.0f);
    /// Writes \a cut (when prepared) with `launched` \a launched, at the time it was prepared; deduplicated per mover, door, bot
    /// and launched/probe per DOOR_ROW_MS. \a cut is empty afterwards.
    TC_GAME_API void EmitCut(PreparedCut& cut, bool launched);
    /// Travel.door.formation_skip on \a bot: \a member of the formation led by \a leader (spawn \a formationId) did not
    /// assist because its path to \a bot is cut by the door.
    TC_GAME_API void FormationSkip(Player const* bot, Creature const* member, Creature const* leader, uint64 formationId,
        uint64 doorSpawnId, uint32 doorEntry);
    /// Combat.target.unreachable on \a bot: \a creature chasing it on a path that ends short (type \a pathType; cut before
    /// door \a doorSpawnId, 0 = none) stood out of reach without closing in for \a stallMs, and is set cannot-reach (its
    /// evade follows CREATURE_NOPATH_EVADE_TIME later). Once per creature and bot per DOOR_ROW_MS.
    TC_GAME_API void Unreachable(Player const* bot, Creature const* creature, uint32 pathType, uint64 doorSpawnId, float dist, uint32 stallMs);
    /// Travel.door.around on \a bot: \a mover's path search met the crossing of closed door \a doorSpawnId and the path it
    /// returned goes around it (type \a pathType, \a via path or chase).
    TC_GAME_API void Around(Player const* bot, Unit const* mover, char const* via, uint64 doorSpawnId, uint32 doorEntry, uint32 pathType,
        float endX, float endY, float endZ);
    /// A bot's own move that skips PathGenerator (a raw spline, a straight point move; \a points starts where the bot
    /// starts) cut before the first closed door it crosses (PathGenerator::CutPointsAtClosedDoor), with a Travel.door.cut
    /// row on the bot. 0: no door crossed; 1: \a points now ends before the door; 2: nothing is left (do not move).
    /// A move request - every caller moves on 1 and stands on 2 - so its row is `launched` 1.
    TC_GAME_API int CutBotMove(Player const* bot, std::vector<G3D::Vector3>& points, char const* via);
    /// The same for a straight move from the bot to (x, y, z): on 1 the point is moved before the door.
    TC_GAME_API int CutBotPoint(Player const* bot, float& x, float& y, float& z, char const* via);
}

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
    /// The instance it is about, for an event whose bot does not stand in it (`Bot` sets the one the bot stands in).
    BotEvent& Instance(uint32 instanceId);
    /// The guide-step attempt and the routed trip the event belongs to (0 = none): the ids BotEventLog::Open* gave.
    BotEvent& Span(uint64 attemptId, uint64 tripId);
    /// The event's time in ms (BotEventLog::NowMs) when it is written later than it happened (a deferred door row).
    BotEvent& At(int64 ms) { _atMs = ms; return *this; }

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
    int64 _atMs = 0;
    BotEventLog::Record _r;
};

/**
 * One typed row under construction: the cells of its table's columns in their order (BotEventLog.cpp, ROW_DEFS). No
 * allocation but a text cell's; every setter is a no-op while the log is off.
 *
 *   BotRow(BotRowTable::DamagePetWhite).Bot(owner).Who(pet).Who(victim).Text(outcome).Int(original).Int(absorbed).Emit();
 */
class TC_GAME_API BotRow
{
public:
    explicit BotRow(BotRowTable table);

    /// The bot an event row is about: its guid, instance, map, position (hundredths of a yard) and level.
    BotRow& Bot(Player const* bot);
    BotRow& Int(int64 value);
    /// \a value times \a scale, rounded to a whole number (NULL when it is not finite).
    BotRow& Scaled(double value, double scale);
    /// \a value in thousandths.
    BotRow& Milli(double value) { return Scaled(value, 1000.0); }
    BotRow& Null();
    /// NULL when \a value is 0.
    BotRow& Opt(int64 value) { return value ? Int(value) : Null(); }
    /// The unit's `unit` row (nullptr: NULL).
    BotRow& Who(Unit const* unit);
    /// A creature that has left the world.
    BotRow& Departed(ObjectGuid const& creature);
    /// NULL when \a text is empty.
    BotRow& Text(std::string text);

    void Emit();

private:
    bool _on;
    BotRowTable _table;
    uint8 _count = 1;           // cell 0 is the time
    uint8 _units = 0;
    uint8 _texts = 0;
    std::array<int64, BotEventLog::MAX_ROW_CELLS> _cells;
    std::array<BotEventLog::RowUnit, 4> _unit;
    std::array<BotEventLog::RowText, 4> _text;
};

#endif
