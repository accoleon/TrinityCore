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

#ifndef TRINITYCORE_BOT_WEDGE_MGR_H
#define TRINITYCORE_BOT_WEDGE_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct BotWedgeRow;
class Player;

/// Roadmap item 223: the **read-only group wedge watchdog** - the port of
/// Voidspark's `GroupWedgeWatchdog` - and its own triage ledger
/// (`characters.bot_group_wedge`).
///
/// A party inside an instance that stops making progress is the one failure no
/// individual bot's log names: every member is doing the right thing locally
/// (following, assisting, holding) and the party as a whole is wedged - the tank
/// in combat with nothing fightable, a member cut off with no path back, the body
/// split from its tank, or simply everyone standing together while nothing
/// advances. This manager buckets every grouped bot on a dungeon map, watches the
/// party's own geometry, classifies a party that has stood still past
/// `Bot.Dungeon.Wedge.WindowSeconds`, logs **one line per episode** and records
/// the episode in the ledger (one row per distinct kind, `occurrences` counted
/// up).
///
/// It is **read-only**: it never moves a bot, opens a pull, edits a group or
/// touches LFG. Shipping the watchdog before the fix is the discipline the item
/// exists for - the ledger is the work list the remediation item is built
/// against.
///
/// The ledger is shaped like the quest-defect one (`bot_problematic_quests` +
/// `BotMgr::RecordQuestProblem` + `.bots problems`): a first sighting inserts the
/// row and logs an error, a known one only counts up and is logged at debug
/// level, and the known set is loaded once (`Load`) so the decision never
/// round-trips to the database.
class TC_GAME_API BotWedgeMgr
{
public:
    static BotWedgeMgr* instance();

    BotWedgeMgr(BotWedgeMgr const&) = delete;
    BotWedgeMgr(BotWedgeMgr&&) = delete;
    BotWedgeMgr& operator=(BotWedgeMgr const&) = delete;
    BotWedgeMgr& operator=(BotWedgeMgr&&) = delete;

    /// Load the known rows of `bot_group_wedge` once, from `BotMgr::Initialize`.
    /// A miss means "first sighting". Called regardless of `Bot.Enabled`, like
    /// `BotMgr::LoadBotProblems`, because the writer needs the known set to tell a
    /// first sighting (an error line + insert) from a repeat (a debug line + count
    /// up).
    void Load();

    /// The scan. Called every world tick from `BotMgr::Update`, internally
    /// throttled to 3000 ms and a no-op while `Bot.Dungeon.Wedge.Enabled = 0`.
    /// Read-only: it never mutates a bot.
    void Update(uint32 now);

    /// Item 833: what the structured log's `Group.wedge.wedge` row carries beside the ledger key - the bot it is
    /// about, the group (empty = none), its member count, the run's LFG dungeon and the measurement.
    struct Sighting
    {
        Player const* Bot = nullptr;
        ObjectGuid Group;
        uint32 Members = 0;
        uint32 LfgDungeon = 0;
        std::string Measurement;
    };

    /// The ledger's write path (`bot_group_wedge`): the first sighting inserts the
    /// row, a known one counts `occurrences` up; either writes one `Group.wedge.wedge`
    /// row (`known`). The loaded `_known` set decides, never a query per call.
    /// A (classification, detail) pair outside the vocabulary is refused (the row's
    /// `result=refused`), so the scan and the ledger cannot disagree about what a row means.
    /// @return true when the ledger holds the row after this call.
    bool RecordWedge(uint32 mapId, std::string const& classification,
        std::string const& detail, std::string const& context, Sighting const* sighting = nullptr);

    /// Decision 2: the parked sweep's source (0296). Classification
    /// `stranded_member`, detail `parked`.
    bool RecordStrandedMember(uint32 mapId, std::string const& context, Player const* bot = nullptr);

    /// Ledger rows, hottest first (`.bots wedge`). \a limit caps the rows read.
    std::vector<BotWedgeRow> GetWedges(bool fixed, uint32 limit);

    /// `.bots wedge fix <mapId> <classification> <detail>`.
    /// @return false with \a error set when no such row exists.
    bool MarkWedgeFixed(uint32 mapId, std::string const& classification,
        std::string const& detail, std::string& error);

    /// `.bots wedge decide <mapId> <classification> <detail> <decision>`; the
    /// vocabulary is `BotMgr::IsKnownProblemDecision` / `GetProblemDecisionNames`
    /// (one vocabulary, reused, never duplicated). `fixed` is untouched.
    /// @return false with \a error set when no such row exists or the decision is
    ///         not in the vocabulary.
    bool SetWedgeDecision(uint32 mapId, std::string const& classification,
        std::string const& detail, std::string_view decision, std::string& error);

    /// `"<map>:<classification>:<detail>"`, mirroring `MakeProblemKey`.
    static std::string MakeWedgeKey(uint32 mapId, std::string const& classification,
        std::string const& detail);

    /// The classification/detail vocabulary of `bot_group_wedge` (one table, so
    /// the scan, the writer and `.bots wedge` cannot disagree).
    struct WedgeKind
    {
        std::string_view Classification;
        std::string_view Detail;
        std::string_view Meaning;
    };
    static std::vector<WedgeKind> const& GetWedgeKinds();
    static bool IsKnownWedgeKind(std::string_view classification, std::string_view detail);

private:
    BotWedgeMgr() = default;
    ~BotWedgeMgr() = default;

    /// Per (group, map) wedge state, keyed `(group_low << 16) ^ map_id`.
    struct GroupState
    {
        ObjectGuid Group;
        uint32 MapId = 0;
        float AnchorX = 0.0f;
        float AnchorY = 0.0f;
        float AnchorZ = 0.0f;
        uint32 ProgressMs = 0;
        uint32 LastLogMs = 0;
        bool Anchored = false;
    };

    std::unordered_map<uint64, GroupState> _groups;
    std::set<std::string> _known;   // rows already in the ledger
    std::set<std::string> _closed;  // the `fixed = 1` subset
    uint32 _lastScanMs = 0;
};

/// One row of `bot_group_wedge`, for `.bots wedge`. Mirrors `BotQuestProblem`.
struct BotWedgeRow
{
    uint32 MapId = 0;
    std::string Classification;
    std::string Detail;
    std::string Context;
    uint32 Occurrences = 0;
    std::string FirstSeen;
    std::string LastSeen;
    std::string Decision;
    std::string Proof;
};

#define sBotWedgeMgr BotWedgeMgr::instance()

#endif // TRINITYCORE_BOT_WEDGE_MGR_H
