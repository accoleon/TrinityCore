#include "BotDb.h"
#include "BotEncounterBoss.h"
#include "BotGuideWalkOrders.h"
#include "BotInstanceController.h"
#include "BotNavLinks.h"
#include "BotPrepOrders.h"
#include "BotPullerOrders.h"
#include "BotStageMgr.h"
#include "MythicPlusMgr.h"
#include "BotConfig.h"
#include "BotCrossOrders.h"
#include "ChallengeModeRun.h"
#include "BotGatherSpare.h"
#include "BotGearMgr.h"
#include "BotLfgMgr.h"
#include "BotGuideMgr.h"
#include "BotDungeonMgr.h"
#include "BotDungeonMgrInternal.h"
#include "BotOmniumFolio.h"
#include "BotPoolMgr.h"
#include "BotSteer.h"
#include "BotTalentMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Group.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "PathGenerator.h"
#include "WaypointManager.h"
#include "Unit.h"
#include "LFGMgr.h"
#include "Bag.h"
#include "Item.h"
#include "PhasingHandler.h"
#include "ReputationMgr.h"
#include "ObjectAccessor.h"
#include "Log.h"
#include "CryptoHash.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "MotionMaster.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "Timer.h"
#include "Util.h"
#include "World.h"
#include "WorldStateMgr.h"
#include "WorldSession.h"
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <limits>
#include <map>
#include <unordered_map>
#include <set>

namespace
{
    /// The per-tick budget: lines run in one world update, and the wall time after which no further
    /// line starts in that update.
    constexpr uint32 MAX_LINES_PER_TICK = 64;
    constexpr uint32 MAX_MS_PER_TICK = 10;
    /// Logins started in one world update: each completes as a `HandlePlayerLogin` in a later update, so a burst of
    /// them lands in one update together.
    constexpr uint32 MAX_LOGINS_PER_TICK = 2;
    /// A line that holds the world update this long is logged with its time.
    constexpr uint32 SLOW_LINE_MS = 50;
    /// How long a talent wait gives a state a spec change may still settle before it fails the line.
    constexpr uint32 TALENT_SETTLE_MS = 5000;
    /// How long a staged key waits after the client has taken its camera: the recording starts in it.
    constexpr uint32 CAMERA_KEY_DELAY_MS = 25000;

    uint32 _tickLogins = 0;
    uint32 _tickLines = 0;
    uint32 _tickStartMs = 0;

    bool TickBudgetLeft()
    {
        return _tickLines < MAX_LINES_PER_TICK && getMSTimeDiff(_tickStartMs, getMSTime()) < MAX_MS_PER_TICK;
    }

    void AppendReply(void* arg, std::string_view text)
    {
        static_cast<std::string*>(arg)->append(text);
    }

    /// A console reply on one line: its line breaks become " / ".
    std::string OneLine(std::string const& text)
    {
        std::string out;
        out.reserve(text.size());
        bool pendingBreak = false;
        for (char c : text)
        {
            if (c == '\r' || c == '\n')
            {
                pendingBreak = !out.empty();
                continue;
            }
            if (pendingBreak)
            {
                out += " / ";
                pendingBreak = false;
            }
            out += c;
        }
        return out;
    }

    std::string Trim(std::string_view text)
    {
        size_t begin = 0;
        size_t end = text.size();
        while (begin < end && std::isspace(static_cast<unsigned char>(text[begin])))
            ++begin;
        while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1])))
            --end;
        return std::string(text.substr(begin, end - begin));
    }

    std::vector<std::string> SplitWords(std::string_view text)
    {
        std::vector<std::string> words;
        std::string word;
        for (char c : text)
        {
            if (std::isspace(static_cast<unsigned char>(c)))
            {
                if (!word.empty())
                    words.push_back(std::move(word));
                word.clear();
            }
            else
                word += c;
        }
        if (!word.empty())
            words.push_back(std::move(word));
        return words;
    }

    char const* ResultName(uint8 result)
    {
        static char const* const NAMES[] = { "ok", "fail", "refused", "timeout", "exists" };
        return NAMES[result];
    }

    ObjectGuid LaneGuid(std::string const& name)
    {
        return sCharacterCache->GetCharacterGuidByName(name);
    }
}

BotStageMgr* BotStageMgr::instance()
{
    static BotStageMgr instance;
    return &instance;
}

void BotStageMgr::Load()
{
    _dir = sBotConfig->Stage.Dir;
    _startupFile = sBotConfig->Stage.File;
    _waitTimeoutMs = uint32(std::max<int32>(1, sBotConfig->Stage.WaitTimeout)) * IN_MILLISECONDS;
    // The pins of earlier runs (startup, before the world updates: a synchronous read).
    {
        std::lock_guard<std::mutex> guard(_pinnedLock);
        _gearPinned.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT guid FROM character_bot_roster WHERE gear_pinned = 1"))
            do
                _gearPinned.insert(ObjectGuid::Create<HighGuid::Player>((*result)[0].GetUInt64()));
            while (result->NextRow());
    }
    // The startup file runs once per characters database: a recorded name with the same content hash is skipped.
    _startupHash.clear();
    if (!_startupFile.empty())
    {
        std::ifstream in(std::filesystem::path(_dir) / _startupFile, std::ios::binary);
        if (in && _startupFile.find('/') == std::string::npos && _startupFile.find("..") == std::string::npos)
        {
            std::string const bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            std::string hex = ByteArrayToHexStr(Trinity::Crypto::SHA1::GetDigestOf(bytes));
            std::transform(hex.begin(), hex.end(), hex.begin(), [](char c) { return char(std::tolower(uint8(c))); });
            _startupHash = hex;
            std::string escaped = _startupFile;
            CharacterDatabase.EscapeString(escaped);
            if (QueryResult result = CharacterDatabase.Query(Trinity::StringFormat("SELECT content_hash, CAST(done_at AS CHAR) FROM bot_stage_startup WHERE file = '{}'", escaped).c_str()))
            {
                if ((*result)[0].GetString() == _startupHash)
                {
                    TC_LOG_INFO("bots", "Stage '{}' (Bot.Stage.File) already ran on this database at {}; not run again", _startupFile,
                        (*result)[1].GetString());
                    _startupFile.clear();
                    _startupHash.clear();
                }
            }
        }
    }
    TC_LOG_INFO("bots", "Stage: files from '{}', startup file '{}', lane wait timeout {} s, {} gear pin(s) loaded", _dir, _startupFile,
        _waitTimeoutMs / IN_MILLISECONDS, _gearPinned.size());
}

BotStagePlan BotStageMgr::ParseBotsLines(std::string const& file, std::vector<std::pair<uint32, std::string>> const& lines)
{
    BotStagePlan plan;
    plan.File = file;

    // The names this file creates: a later line naming one is in its lane though the character does not
    // exist yet when the file is parsed.
    std::set<std::string> created;

    for (auto const& [lineNo, raw] : lines)
    {
        std::string text = Trim(raw);
        if (text.empty() || text[0] == '#')
            continue;

        BotStageAction action;
        action.LineNo = lineNo;
        action.Text = text;
        action.Command = text[0] == '.' ? text.substr(1) : text;

        std::vector<std::string> words = SplitWords(action.Command);
        if (words.size() < 2 || !StringEqualI(words[0], "bots"))
        {
            action.Type = BotStageAction::Kind::Refused;
            action.Reason = "not a .bots line";
            plan.Actions.push_back(std::move(action));
            continue;
        }

        action.Verb = words[1];
        strToLower(action.Verb);

        if (action.Verb == "stage")
        {
            action.Type = BotStageAction::Kind::Refused;
            action.Reason = "a stage file cannot start a stage run";
            plan.Actions.push_back(std::move(action));
            continue;
        }

        if (action.Verb == "create")
        {
            std::string name = words.size() > 2 ? words[2] : "";
            if (name.empty() || StringEqualI(name, "random") || name == "-" || name == "?" || !normalizePlayerName(name))
            {
                action.Type = BotStageAction::Kind::Refused;
                action.Reason = "a stage create names its bot";
                plan.Actions.push_back(std::move(action));
                continue;
            }

            Optional<uint8>* const fields[] = { &action.Race, &action.Class, &action.Gender };
            bool bad = false;
            for (size_t i = 0; i < 3 && i + 3 < words.size(); ++i)
            {
                *fields[i] = Trinity::StringTo<uint8>(words[i + 3]);
                bad = bad || !*fields[i];
            }
            if (bad || words.size() > 6)
            {
                action.Type = BotStageAction::Kind::Refused;
                action.Reason = "usage: .bots create <name> [race] [class] [gender]";
                plan.Actions.push_back(std::move(action));
                continue;
            }

            action.Type = BotStageAction::Kind::Create;
            action.Lane = name;
            created.insert(name);
            plan.Actions.push_back(std::move(action));
            continue;
        }

        // The lane is the verb's bot argument: the first argument, when it names a character this file
        // creates or one that exists. `all`, a subcommand or no argument makes the line a barrier.
        if (words.size() > 2 && !StringEqualI(words[2], "all"))
        {
            std::string name = words[2];
            if (normalizePlayerName(name) && (created.contains(name) || sCharacterCache->GetCharacterCacheByName(name)))
                action.Lane = name;
        }

        action.Type = (action.Verb == "login" && !action.Lane.empty()) ? BotStageAction::Kind::Login : BotStageAction::Kind::Command;
        plan.Actions.push_back(std::move(action));
    }

    return plan;
}

bool BotStageMgr::ReadFile(std::string const& file, std::vector<std::pair<uint32, std::string>>& lines, std::string& error, bool subdirs) const
{
    // A run names a bare file; an include may name a subdirectory of the stage folder, never a path out of it.
    if (file.empty() || (!subdirs && file.find('/') != std::string::npos) || (subdirs && file.front() == '/')
        || file.find('\\') != std::string::npos || file.find("..") != std::string::npos)
    {
        error = subdirs ? Trinity::StringFormat("include '{}' refused: a path relative to {} (no leading '/', '\\' or '..').", file, _dir)
            : Trinity::StringFormat("Stage file '{}' refused: a bare file name in {} (no '/', '\\' or '..').", file, _dir);
        return false;
    }

    std::filesystem::path const path = std::filesystem::path(_dir) / file;
    std::ifstream in(path);
    if (!in)
    {
        error = Trinity::StringFormat("Stage file '{}' cannot be read.", path.string());
        return false;
    }

    std::string line;
    uint32 lineNo = 0;
    while (std::getline(in, line))
    {
        ++lineNo;
        // A UTF-8 byte order mark on the first line.
        if (lineNo == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);
        lines.emplace_back(lineNo, std::move(line));
    }
    return true;
}

bool BotStageMgr::Check(std::string const& file, std::vector<std::string>& out)
{
    std::vector<std::pair<uint32, std::string>> lines;
    std::string error;
    if (!ReadFile(file, lines, error))
    {
        out.push_back(error);
        return false;
    }
    if (!IsStructured(lines))
    {
        BotStagePlan plan = ParseBotsLines(file, lines);
        size_t refused = 0;
        for (BotStageAction const& action : plan.Actions)
            if (action.Type == BotStageAction::Kind::Refused)
            {
                ++refused;
                out.push_back(Trinity::StringFormat("L{}: refused: {} ({})", action.LineNo, action.Text, action.Reason));
            }
        out.push_back(Trinity::StringFormat("Stage '{}' (.bots lines): {} lines, {} refused.", file, plan.Actions.size(), refused));
        return refused == 0;
    }

    std::vector<std::string> errors, warnings;
    IncludeReader const includeReader = [this](std::string const& path, std::vector<std::pair<uint32, std::string>>& out, std::string& error)
    {
        return ReadFile(path, out, error, true);
    };
    BotStagePlan plan = ParseStructured(file, lines, errors, warnings, includeReader);
    out.insert(out.end(), errors.begin(), errors.end());
    out.insert(out.end(), warnings.begin(), warnings.end());
    if (!errors.empty())
    {
        out.push_back(Trinity::StringFormat("Stage '{}' refused: {} error(s), {} warning(s).", file, errors.size(), warnings.size()));
        return false;
    }
    std::string names;
    for (BotStageBot const& bot : plan.Bots)
        names += (names.empty() ? "" : ",") + bot.Name;
    out.push_back(Trinity::StringFormat("Bots: {}", names));
    out.push_back(Trinity::StringFormat("Stage '{}' passes: {} bots, {} actions, {} warning(s).", file, plan.Bots.size(), plan.Actions.size(), warnings.size()));
    return true;
}

bool BotStageMgr::Start(std::string const& file, std::string& error, std::string& started)
{
    if (_run)
    {
        error = Trinity::StringFormat("Stage '{}' is running ({}/{} lines); one run at a time.", _run->Plan.File, _run->Done, _run->Total);
        return false;
    }

    std::vector<std::pair<uint32, std::string>> lines;
    if (!ReadFile(file, lines, error))
        return false;

    std::unique_ptr<Run> run = std::make_unique<Run>();
    if (IsStructured(lines))
    {
        std::vector<std::string> errors, warnings;
        IncludeReader const includeReader = [this](std::string const& path, std::vector<std::pair<uint32, std::string>>& out, std::string& error)
        {
            return ReadFile(path, out, error, true);
        };
        run->Plan = ParseStructured(file, lines, errors, warnings, includeReader);
        if (!errors.empty())
        {
            error = Trinity::StringFormat("Stage '{}' refused: {} error(s)", file, errors.size());
            for (std::string const& e : errors)
                error += "\n" + e;
            return false;
        }
    }
    else
        run->Plan = ParseBotsLines(file, lines);
    run->Total = run->Plan.Actions.size();
    run->StartMs = getMSTime();

    // Lanes between barriers form a segment; the barrier closing it runs once every lane of it is done.
    std::set<std::string> laneNames;
    bool inGroups = false;
    run->Segments.emplace_back();
    for (size_t i = 0; i < run->Plan.Actions.size(); ++i)
    {
        BotStageAction const& action = run->Plan.Actions[i];
        if (action.Type == BotStageAction::Kind::Refused)
            continue;
        // Groups that enter an instance one after another in the file go there side by side: a keystone run whose bosses die once its
        // clock runs holds its line until then, and no group plays while another is still placed.
        bool const entersInstance = action.Lane.empty() && action.Instance;
        if (entersInstance != inGroups && !run->Segments.back().Lanes.empty())
            run->Segments.emplace_back();
        inGroups = entersInstance;
        if (entersInstance)
        {
            run->Segments.back().Lanes.emplace_back();
            run->Segments.back().Lanes.back().Name = action.Members.empty() ? action.Text : action.Members.front();
            run->Segments.back().Lanes.back().Actions.push_back(i);
            continue;
        }
        if (action.Lane.empty())
        {
            run->Segments.back().Barrier = i;
            run->Segments.back().BarrierLane.Actions.push_back(i);
            run->Segments.emplace_back();
            continue;
        }
        laneNames.insert(action.Lane);
        std::vector<Lane>& lanes = run->Segments.back().Lanes;
        auto itr = std::ranges::find_if(lanes, [&](Lane const& lane) { return lane.Name == action.Lane; });
        if (itr == lanes.end())
        {
            lanes.emplace_back();
            lanes.back().Name = action.Lane;
            itr = std::prev(lanes.end());
        }
        itr->Actions.push_back(i);
    }
    run->LaneCount = laneNames.size();

    std::string logsDir = sLog->GetLogsDir();
    if (logsDir.empty())
        logsDir = std::filesystem::exists("/logs") ? "/logs" : ".";
    std::filesystem::path const outDir = std::filesystem::path(logsDir) / "stage";
    std::error_code ec;
    std::filesystem::create_directories(outDir, ec);
    run->Out.open(outDir / (file + ".out"), std::ios::out | std::ios::trunc);
    if (!run->Out)
        TC_LOG_ERROR("bots", "Stage '{}': cannot write {}", file, (outDir / (file + ".out")).string());

    _run = std::move(run);

    for (BotStageAction const& action : _run->Plan.Actions)
        if (action.Type == BotStageAction::Kind::Refused)
            Report(action, Result::Refused, 0, action.Reason);

    started = Trinity::StringFormat("Stage '{}' started: {} lines, {} lanes", file, _run->Total, _run->LaneCount);
    TC_LOG_INFO("bots", "{}", started);
    return true;
}

void BotStageMgr::Update(uint32 /*diff*/)
{
    _tickStartMs = getMSTime();
    // The stage creates' account allocations (their database callbacks run here, inside the runner's timed share).
    sBotMgr->ProcessBotAccounts();
    uint32 const accountsMs = getMSTimeDiff(_tickStartMs, getMSTime());
    // The saves read and write on the world update; they never wait on a stage run.
    if (!_saves.empty())
        UpdateSaves();

    if (!_startupFile.empty())
    {
        std::string const file = std::move(_startupFile);
        _startupFile.clear();
        std::string error, started;
        uint32 const parseStart = getMSTime();
        if (!Start(file, error, started))
            TC_LOG_ERROR("bots", "Stage '{}' (Bot.Stage.File) not started: {}", file, error);
        else if (_run)
            _run->StartupHash = std::move(_startupHash);
        // The parse and validation of the startup file is its own update, as `.bots stage` is a command's.
        TC_LOG_INFO("bots", "Stage '{}' (Bot.Stage.File) parsed and validated in {} ms", file, getMSTimeDiff(parseStart, getMSTime()));
        return;
    }

    if (!_cameras.empty())
        UpdateCameras();
    else if (_cameraGuid.load(std::memory_order_relaxed) && getMSTimeDiff(_camerasTakenMs, getMSTime()) >= CAMERA_KEY_DELAY_MS)
        _cameraGuid.store(0, std::memory_order_relaxed);

    if (!_run)
        return;

    _tickLines = 0;
    _tickLogins = 0;
    uint32 const now = getMSTime();

    while (_run->Segment < _run->Segments.size())
    {
        Segment& segment = _run->Segments[_run->Segment];
        bool allDone = true;
        for (Lane& lane : segment.Lanes)
        {
            if (!RunLane(lane, now))
                allDone = false;
            if (!TickBudgetLeft())
                break;
        }

        if (!allDone || !TickBudgetLeft())
            break;

        // The barrier: a one-line lane of its own, so it waits on its bots like any other line.
        if (segment.Barrier && !RunLane(segment.BarrierLane, now))
        {
            // A party whose run would begin now waits for the last one's placement; the stage goes on to the next.
            if (segment.BarrierLane.ClearStage != 4)
                break;
            _run->Keys.push_back(std::move(segment.BarrierLane));
            segment.BarrierLane = Lane();
        }
        ++_run->Segment;
    }

    // Every party is placed: the runs begin together. One party a world update is put past its bosses and pulls.
    if (_run->Segment >= _run->Segments.size() && !_run->Keys.empty())
    {
        if (!_run->KeysBegin)
        {
            _run->KeysBegin = true;
            for (Lane& lane : _run->Keys)
                lane.ClearSinceMs = now;
            TC_LOG_INFO("bots", "Stage '{}': the keystone runs of {} parties begin", _run->Plan.File, _run->Keys.size());
        }
        for (auto itr = _run->Keys.begin(); itr != _run->Keys.end(); ++itr)
            if (RunLane(*itr, now))
            {
                _run->Keys.erase(itr);
                break;
            }
    }
    _holdsKeys.store(!_run->Keys.empty() && !_run->KeysBegin, std::memory_order_relaxed);

    uint32 const tickMs = getMSTimeDiff(_tickStartMs, getMSTime());
    if (tickMs >= SLOW_LINE_MS)
        TC_LOG_INFO("bots", "Stage '{}' update took {} ms: {} line(s), {} login(s), account callbacks {} ms", _run->Plan.File, tickMs, _tickLines,
            _tickLogins, accountsMs);
    _run->MaxTickMs = std::max(_run->MaxTickMs, tickMs);
    if (_run->Segment >= _run->Segments.size() && _run->Keys.empty())
        Finish();
}

void BotStageMgr::NoteStep(BotStageAction const& action, char const* step, uint32 ms)
{
    ++_tickLines;
    if (ms >= SLOW_LINE_MS)
        TC_LOG_INFO("bots", "Stage '{}' L{} ({}) took {} ms of one world update: {}", _run->Plan.File,
            action.Loc.empty() ? std::to_string(action.LineNo) : action.Loc, step, ms, action.Text);
    if (ms > _run->MaxLineMs)
    {
        _run->MaxLineMs = ms;
        _run->MaxLine = action.LineNo;
        _run->MaxLineText = Trinity::StringFormat("{} ({})", action.Text, step);
    }
}

namespace
{
    /// A lane holds its bot at goal None from the create (or reuse) until its last line has run: the pool's login would
    /// otherwise start the default questing trip in between, and a reused bot's persisted goal would keep it questing
    /// (possessing a unit, casting) while the lane's lines wait on it. A lane with a `goal` line is set by that line; a
    /// lane without one gets the goal it had back in `ReleaseLaneGoal`.
    void HoldLaneGoal(BotStagePlan const& plan, std::map<std::string, BotGoal>& held, std::string const& lane)
    {
        bool const hasGoal = std::ranges::any_of(plan.Actions, [&](BotStageAction const& a)
            { return a.Lane == lane && a.SetsGoal(); });
        if (!hasGoal && !held.contains(lane))
        {
            if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(lane))
                held.emplace(lane, sBotMgr->GetStoredBotGoal(entry->Guid));
        }
        std::string error;
        sBotMgr->SetBotGoalByName(lane, BotGoal::None, error);
    }

    /// Gives a goal-less lane's bot the goal it had before `HoldLaneGoal`, once no later line of the plan is the lane's.
    void ReleaseLaneGoal(BotStagePlan const& plan, std::map<std::string, BotGoal>& held, std::string const& lane, size_t lastIndex)
    {
        auto const itr = held.find(lane);
        if (itr == held.end())
            return;
        for (size_t i = lastIndex + 1; i < plan.Actions.size(); ++i)
            if (plan.Actions[i].Lane == lane)
                return;
        BotGoal const goal = itr->second;
        held.erase(itr);
        std::string error;
        sBotMgr->SetBotGoalByName(lane, goal, error);
    }
}

bool BotStageMgr::RunLane(Lane& lane, uint32 nowMs)
{
    while (lane.Next < lane.Actions.size())
    {
        if (!TickBudgetLeft())
            return false;

        BotStageAction const& action = _run->Plan.Actions[lane.Actions[lane.Next]];
        if (!lane.ReachedMs)
            lane.ReachedMs = nowMs;

        // A lane whose create failed runs nothing else on that character.
        if (lane.Aborted)
        {
            Report(action, Result::Fail, 0, Trinity::StringFormat("skipped: the create of '{}' failed", lane.Name));
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        if (lane.Creating && lane.Account)
        {
            if (!lane.Account->Done)
            {
                lane.WaitingOn = "the bot game account";
                return false;
            }
            std::shared_ptr<BotAccountTicket> const account = std::move(lane.Account);
            if (!account->Error.empty())
            {
                lane.Creating = false;
                lane.Aborted = true;
                lane.WaitingOn.clear();
                Report(action, Result::Fail, getMSTimeDiff(lane.ReachedMs, getMSTime()), account->Error);
                lane.ReachedMs = 0;
                ++lane.Next;
                continue;
            }
            uint32 const beginMs = getMSTime();
            lane.Creation = sBotMgr->BeginBotCreationOnAccount(*account, action.Lane, action.Race.value_or(uint8(sBotConfig->Test.Race)),
                action.Class.value_or(uint8(sBotConfig->Test.Class)),
                action.Gender.value_or(uint8(sBotConfig->Test.Gender)), sBotConfig->Test.UseNPE);
            NoteStep(action, "character row", getMSTimeDiff(beginMs, getMSTime()));
            if (!lane.Creation.Error.empty() || lane.Creation.Ready)
            {
                // A failure, or a character of that name that appeared meanwhile on the same account.
                lane.Creating = false;
                lane.WaitingOn.clear();
                if (lane.Creation.Ready)
                {
                    sBotPoolMgr->RegisterBot(lane.Creation.Guid, lane.Creation.GameAccountId, true);
                    sBotLfgMgr->OnBotStaged(lane.Creation.Guid);
                    HoldLaneGoal(_run->Plan, _run->HeldGoals, lane.Name);
                    Report(action, Result::Exists, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                        Trinity::StringFormat("Bot '{}' already exists (guid {}), mode staged.", lane.Creation.Name, lane.Creation.Guid.ToString()));
                }
                else
                {
                    lane.Aborted = true;
                    Report(action, Result::Fail, getMSTimeDiff(lane.ReachedMs, getMSTime()), lane.Creation.Error);
                }
                lane.Creation = BotCharacterCreation();
                lane.ReachedMs = 0;
                ++lane.Next;
                continue;
            }
            lane.WaitingOn = "the character commit";
            return false;
        }

        if (lane.Creating)
        {
            if (!BotMgr::CharacterCreationCommitted(lane.Creation))
            {
                lane.WaitingOn = "the character commit";
                return false;
            }

            uint32 const finishMs = getMSTime();
            sBotMgr->FinishCharacterCreation(lane.Creation);
            NoteStep(action, "character publish", getMSTimeDiff(finishMs, getMSTime()));
            lane.Creating = false;
            lane.WaitingOn.clear();
            if (!lane.Creation.Ready)
            {
                lane.Aborted = true;
                Report(action, Result::Fail, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                    lane.Creation.Error.empty() ? "the character was not committed" : lane.Creation.Error);
            }
            else
            {
                sBotPoolMgr->RegisterBot(lane.Creation.Guid, lane.Creation.GameAccountId, true);
                lane.Created = true;
                _run->CreatedBots.insert(lane.Name);
                HoldLaneGoal(_run->Plan, _run->HeldGoals, lane.Name);
                Report(action, Result::Ok, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                    Trinity::StringFormat("Created bot '{}' (guid {}) on game account {}, mode staged.", lane.Creation.Name,
                        lane.Creation.Guid.ToString(), lane.Creation.GameAccountName));
            }
            lane.Creation = BotCharacterCreation();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        if (lane.Clearing)
        {
            if (!StepClear(lane, action, nowMs))
                return false;
            lane.Clearing = false;
            lane.WaitSinceMs = 0;
            lane.WaitingOn.clear();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        if (!lane.CameraMoving.IsEmpty())
        {
            ObjectGuid const guid = lane.CameraMoving;
            if (sBotMgr->GetBotSession(guid) || ObjectAccessor::FindConnectedPlayer(guid))
            {
                if (!lane.WaitSinceMs)
                    lane.WaitSinceMs = nowMs;
                lane.WaitingOn = "the camera's logout before its account move";
                if (getMSTimeDiff(lane.WaitSinceMs, nowMs) < _waitTimeoutMs)
                    return false;
                lane.Aborted = true;
                Report(action, Result::Timeout, getMSTimeDiff(lane.ReachedMs, nowMs), Trinity::StringFormat("waited {} s on {}",
                    _waitTimeoutMs / IN_MILLISECONDS, lane.WaitingOn));
            }
            else
            {
                MoveCameraCharacter(guid, lane.CameraFromAccount, lane.CameraToAccount);
                sBotPoolMgr->SetBotStaged(guid, true);
                sBotLfgMgr->OnBotStaged(guid);
                HoldLaneGoal(_run->Plan, _run->HeldGoals, lane.Name);
                Report(action, Result::Exists, getMSTimeDiff(lane.ReachedMs, nowMs), Trinity::StringFormat(
                    "Bot '{}' already exists (guid {}), mode staged; the camera moved from game account {} to the client's game account {}.{}",
                    lane.Name, guid.ToString(), lane.CameraFromAccount, lane.CameraToAccount, lane.LeftRunNote));
            }
            lane.CameraMoving.Clear();
            lane.WaitSinceMs = 0;
            lane.WaitingOn.clear();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        if (lane.CameraEntering)
        {
            if (!StepCameraEntry(lane, action, nowMs))
                return false;
            lane.CameraEntering = false;
            lane.WaitSinceMs = 0;
            lane.WaitingOn.clear();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        if (lane.Talenting)
        {
            // `BotTalentMgr::UpdateBot` applies the override on the bot's own update, out of combat.
            ObjectGuid const guid = LaneGuid(lane.Name);
            WorldSession* session = guid.IsEmpty() ? nullptr : sBotMgr->GetBotSession(guid);
            Player* bot = session ? session->GetPlayer() : nullptr;
            uint32 have = 0, want = 0;
            std::string leftNodes;
            if (bot && sBotTalentMgr->IsOverrideApplied(bot, action.Talents, have, want, &leftNodes))
            {
                lane.Talenting = false;
                lane.WaitSinceMs = 0;
                lane.WaitingOn.clear();
                Report(action, Result::Ok, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                    Trinity::StringFormat("talents {}/{} applied (spec {}){}", have, want, action.Spec,
                        have < want ? Trinity::StringFormat("; ranks the level cannot buy, nodes {}", leftNodes) : std::string()));
                lane.ReachedMs = 0;
                ++lane.Next;
                continue;
            }
            if (!lane.WaitSinceMs)
                lane.WaitSinceMs = nowMs;
            // A state the talent pass never applies the loadout in fails the line now rather than at the timeout; one a
            // spec change may still settle gets a few seconds.
            bool transient = false;
            if (std::string const blocker = bot ? sBotTalentMgr->OverrideBlocker(bot, action.Talents, transient) : std::string();
                !blocker.empty() && (!transient || getMSTimeDiff(lane.WaitSinceMs, nowMs) >= TALENT_SETTLE_MS))
            {
                lane.Talenting = false;
                lane.WaitSinceMs = 0;
                lane.WaitingOn.clear();
                Report(action, Result::Fail, getMSTimeDiff(lane.ReachedMs, nowMs), Trinity::StringFormat("the loadout cannot be applied: {}", blocker));
                lane.ReachedMs = 0;
                ++lane.Next;
                continue;
            }
            lane.WaitingOn = Trinity::StringFormat("the talent loadout ({}/{} ranks)", have, want);
            if (getMSTimeDiff(lane.WaitSinceMs, nowMs) < _waitTimeoutMs)
                return false;
            lane.Talenting = false;
            Report(action, Result::Timeout, getMSTimeDiff(lane.ReachedMs, nowMs), Trinity::StringFormat("waited {} s on {}",
                _waitTimeoutMs / IN_MILLISECONDS, lane.WaitingOn));
            lane.WaitSinceMs = 0;
            lane.WaitingOn.clear();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        // A player changes talents before heading into a fight: the bot's build (a spec's default build at a new level
        // or spec, a commit whose action bars are loading) applies before the lane moves it, sets its goal or runs an
        // escape line. The level, spec, talents, gear and state lines do not take the bot anywhere and run first.
        bool const acts = (action.Type == BotStageAction::Kind::Command && action.Verb != "level" && action.Verb != "spec"
            && action.Verb != "gear" && action.Verb != "give") || (action.Type == BotStageAction::Kind::Commands && action.SetsGoal());
        if (acts && !BuildApplied(lane, action, action.Verb.c_str(), nowMs))
            return false;

        std::string why;
        if (!IsLaneReady(lane, action, why))
        {
            if (!lane.WaitSinceMs)
                lane.WaitSinceMs = nowMs;
            lane.WaitingOn = why;
            if (getMSTimeDiff(lane.WaitSinceMs, nowMs) < _waitTimeoutMs)
                return false;

            Report(action, Result::Timeout, getMSTimeDiff(lane.ReachedMs, nowMs), Trinity::StringFormat("waited {} s on {}",
                _waitTimeoutMs / IN_MILLISECONDS, why));
            lane.WaitSinceMs = 0;
            lane.WaitingOn.clear();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

        // A login waits for the next update once this one has started its share.
        if (action.Type == BotStageAction::Kind::Login)
        {
            if (_tickLogins >= MAX_LOGINS_PER_TICK)
            {
                lane.WaitingOn = "the per-update login budget";
                return false;
            }
            ++_tickLogins;
        }

        lane.WaitSinceMs = 0;
        lane.WaitingOn.clear();
        uint32 const execStart = getMSTime();
        Execute(action, lane);
        uint32 const execMs = getMSTimeDiff(execStart, getMSTime());
        if (execMs >= SLOW_LINE_MS)
            TC_LOG_INFO("bots", "Stage '{}' L{} took {} ms of one world update: {}", _run->Plan.File,
                action.Loc.empty() ? std::to_string(action.LineNo) : action.Loc, execMs, action.Text);
        if (execMs > _run->MaxLineMs)
        {
            _run->MaxLineMs = execMs;
            _run->MaxLine = action.LineNo;
            _run->MaxLineText = action.Text;
        }
        ++_tickLines;
        if (!lane.Creating && !lane.Talenting && !lane.Clearing && lane.CameraMoving.IsEmpty() && !lane.CameraEntering)
        {
            lane.ReachedMs = 0;
            ++lane.Next;
        }
    }
    // The lane reports its bot done once the build has applied.
    if (!lane.Aborted && !lane.Actions.empty()
        && !BuildApplied(lane, _run->Plan.Actions[lane.Actions.back()], "done", nowMs))
        return false;
    if (!lane.Actions.empty())
        ReleaseLaneGoal(_run->Plan, _run->HeldGoals, lane.Name, lane.Actions.back());
    return true;
}

bool BotStageMgr::BuildApplied(Lane& lane, BotStageAction const& line, char const* before, uint32 nowMs)
{
    if (lane.BuildWaitTimedOut || lane.Name.empty())
        return true;
    ObjectGuid const guid = LaneGuid(lane.Name);
    WorldSession* session = guid.IsEmpty() ? nullptr : sBotMgr->GetBotSession(guid);
    Player* bot = session && !session->PlayerLoading() ? session->GetPlayer() : nullptr;
    if (!bot || !bot->IsInWorld())
        return true;   // offline or not in the world yet: the line's own readiness check waits on that

    auto const note = [&](char const* result, std::string const& reply)
    {
        uint32 const ms = getMSTimeDiff(lane.BuildWaitSinceMs, nowMs);
        std::string const loc = line.Loc.empty() ? std::to_string(line.LineNo) : line.Loc;
        if (_run->Out)
        {
            _run->Out << 'L' << loc << ' ' << result << ' ' << ms << ' ' << lane.Name << " talent build before " << before << " | " << reply << '\n';
            _run->Out.flush();
        }
        TC_LOG_INFO("bots", "Stage '{}' L{} {} {} ms: {} talent build before {} | {}", _run->Plan.File, loc, result, ms, lane.Name, before, reply);
    };

    if (!sBotTalentMgr->HasPendingChange(bot))
    {
        if (lane.BuildWaitSinceMs)
        {
            note("waited", Trinity::StringFormat("applied (spec {}, level {})", uint32(bot->GetPrimarySpecialization()), uint32(bot->GetLevel())));
            lane.BuildWaitSinceMs = 0;
            lane.WaitingOn.clear();
        }
        return true;
    }

    if (!lane.BuildWaitSinceMs)
        lane.BuildWaitSinceMs = nowMs;
    lane.WaitingOn = bot->IsInCombat() ? "the talent build (the bot is in combat)" : "the talent build";
    if (getMSTimeDiff(lane.BuildWaitSinceMs, nowMs) < _waitTimeoutMs)
        return false;

    note("timeout", Trinity::StringFormat("waited {} s on {}; the lane goes on without it", _waitTimeoutMs / IN_MILLISECONDS, lane.WaitingOn));
    lane.BuildWaitTimedOut = true;
    lane.BuildWaitSinceMs = 0;
    lane.WaitingOn.clear();
    return true;
}

namespace
{
    /// Whether one bot may take an online line now; `why` names what it waits on.
    bool IsBotReady(std::string const& name, std::string const& verb, bool equip, bool parkedOk, std::string& why)
    {
        ObjectGuid const guid = LaneGuid(name);
        if (guid.IsEmpty())
            return true;                        // the command reports the missing character

        WorldSession* session = sBotMgr->GetBotSession(guid);
        if (!session)
        {
            if (parkedOk)
                return true;                    // parked: an offline verb runs, an online one reports "not online"
            why = Trinity::StringFormat("'{}' to log in", name);
            return false;
        }

        Player* bot = session->GetPlayer();
        if (!bot || session->PlayerLoading())
        {
            why = Trinity::StringFormat("the login of '{}'", name);
            return false;
        }
        if (!bot->IsInWorld())
        {
            why = bot->IsBeingTeleportedFar() ? "a far teleport" : "entering the world";
            return false;
        }
        if (bot->IsBeingTeleported())
        {
            why = "a teleport";
            return false;
        }

        // `.bots spec` and the talent pass refuse a bot in combat.
        if ((verb == "spec" || verb == "talents") && bot->IsInCombat())
        {
            why = "combat";
            return false;
        }

        // `Player::CanEquipItem`'s in-game refusals (its `not_loading` block): an equip waits them out instead of
        // failing with the inventory result.
        if (equip)
        {
            if (bot->IsCharmed())
            {
                why = "a charm (EQUIP_ERR_CLIENT_LOCKED_OUT)";
                return false;
            }
            if (bot->HasUnitState(UNIT_STATE_STUNNED))
            {
                why = "a stun (EQUIP_ERR_GENERIC_STUNNED)";
                return false;
            }
            if (bot->IsInCombat())
            {
                why = "combat (EQUIP_ERR_NOT_IN_COMBAT)";
                return false;
            }
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell* spell = bot->GetCurrentSpell(type))
                    if (!spell->GetSpellInfo()->HasAttribute(SPELL_ATTR6_ALLOW_EQUIP_WHILE_CASTING))
                    {
                        why = Trinity::StringFormat("the cast of spell {} (EQUIP_ERR_CLIENT_LOCKED_OUT)", spell->GetSpellInfo()->Id);
                        return false;
                    }
            // The provision's own refusal (`BotGearMgr::GearChangeBlocker`), so the line waits rather than reports it.
            if (verb == "gear")
                if (char const* blocker = BotGearMgr::GearChangeBlocker(bot))
                {
                    why = Trinity::StringFormat("the gear change ({})", blocker);
                    return false;
                }
        }
        return true;
    }
}

bool BotStageMgr::IsLaneReady(Lane const& lane, BotStageAction const& action, std::string& why) const
{
    switch (action.Type)
    {
        case BotStageAction::Kind::Create:
        case BotStageAction::Kind::Login:
        case BotStageAction::Kind::Refused:
            return true;
        case BotStageAction::Kind::Group:
            // A member that is not a roster bot fails the line at once (`Execute`), it is never waited on.
            for (std::string const& member : action.Members)
                if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(member); entry && !sBotPoolMgr->IsInRoster(entry->Guid))
                    return true;
            for (std::string const& member : action.Members)
                if (!IsBotReady(member, action.Verb, false, false, why))
                    return false;
            if (action.Finder)
            {
                bool stray = false;
                for (std::string const& member : action.Members)
                    if (Player* bot = ObjectAccessor::FindConnectedPlayerByName(member); bot && sBotLfgMgr->LeaveStrayInstance(bot))
                    {
                        why = Trinity::StringFormat("'{}' to leave the instance of an earlier run", member);
                        stray = true;
                    }
                if (stray)
                    return false;
            }
            return true;
        case BotStageAction::Kind::Talents:
        case BotStageAction::Kind::Gear:
            return IsBotReady(lane.Name, action.Verb, action.Type == BotStageAction::Kind::Gear, false, why);
        case BotStageAction::Kind::State:
            // The bags move items: they wait out what `Player::CanStoreItem` refuses in game, as an equip does.
            return IsBotReady(lane.Name, action.Verb, action.Verb == "bags", false, why);
        default:
            if (lane.Name.empty())
                return true;
            // `.bots guide stage` needs the bot online.
            if (action.Verb == "route")
                return IsBotReady(lane.Name, action.Verb, false, false, why);
            // `give` and `gear` (the `gear provision` property and a `.bots gear` escape line) equip items: they wait out
            // what `Player::CanEquipItem` refuses in game, as the exact `gear` set does.
            return IsBotReady(lane.Name, action.Verb, action.Verb == "give" || action.Verb == "gear", true, why);
    }
}

std::string BotStageMgr::RunCommand(std::string const& command, bool& ok) const
{
    std::string reply;
    CliHandler handler(&reply, &AppendReply);
    _inStageCommand = true;
    handler.ParseCommands(command);
    _inStageCommand = false;
    ok = !handler.HasSentErrorMessage();
    return OneLine(reply);
}

constexpr uint32 SPELL_RUNEFORGING = 53428;

bool BotStageMgr::IsGearPinned(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> guard(_pinnedLock);
    return _gearPinned.contains(guid);
}

void BotStageMgr::SetGearPinned(ObjectGuid guid, bool pinned)
{
    {
        std::lock_guard<std::mutex> guard(_pinnedLock);
        if (pinned ? !_gearPinned.insert(guid).second : !_gearPinned.erase(guid))
            return;
    }
    BotDb::Execute(Trinity::StringFormat("UPDATE character_bot_roster SET gear_pinned = {} WHERE guid = {}",
        pinned ? 1 : 0, guid.GetCounter()).c_str());
}

bool BotStageMgr::ApplyGear(Player* bot, BotStageAction const& action, std::string& reply)
{
    // Runeforging comes from a quest of the death knights' starting zone, which a bot made at a higher level never plays; the core applies no
    // weapon rune to a wearer without the skill.
    if (bot->GetClass() == CLASS_DEATH_KNIGHT && !bot->HasSpell(SPELL_RUNEFORGING))
        bot->LearnSpell(SPELL_RUNEFORGING, false);

    SetGearPinned(bot->GetGUID(), true);

    auto matches = [&](Item const* item, BotStageGearSlot const& want)
    {
        if (!item || item->GetEntry() != want.ItemId)
            return false;
        std::vector<int32> bonus = item->GetBonusListIDs();
        std::ranges::sort(bonus);
        bonus.erase(std::unique(bonus.begin(), bonus.end()), bonus.end());
        if (bonus != want.BonusListIDs || item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) != want.Enchant)
            return false;
        for (uint16 i = 0; i < MAX_GEM_SOCKETS; ++i)
        {
            UF::SocketedGem const* gem = item->GetGem(i);
            uint32 const have = gem ? uint32(gem->ItemID) : 0;
            if (have != (i < want.Gems.size() ? want.Gems[i] : 0))
                return false;
        }
        for (size_t i = 0; i < 2; ++i)
            if (item->GetModifier(ItemModifier(ITEM_MODIFIER_CHANGE_MODIFIED_CRAFTING_STAT_1 + i)) != (i < want.CraftedStats.size() ? want.CraftedStats[i] : 0))
                return false;
        return true;
    };

    std::array<BotStageGearSlot const*, EQUIPMENT_SLOT_END> wanted = { };
    for (BotStageGearSlot const& slot : action.Gear)
        wanted[slot.Slot] = &slot;

    // Every slot whose item is not the wanted one is emptied first, so a ring or trinket moving between the paired
    // slots never meets its own unique-equipped copy.
    uint32 kept = 0, removed = 0;
    std::vector<BotStageGearSlot const*> toEquip;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        Item* worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (wanted[slot] && matches(worn, *wanted[slot]))
        {
            ++kept;
            continue;
        }
        if (worn)
        {
            bot->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            ++removed;
        }
        if (wanted[slot])
            toEquip.push_back(wanted[slot]);
    }

    std::string failures;
    uint32 equipped = 0;
    for (BotStageGearSlot const* want : toEquip)
    {
        uint16 dest = 0;
        if (InventoryResult const result = bot->CanEquipNewItem(want->Slot, dest, want->ItemId, false); result != EQUIP_ERR_OK)
        {
            failures += Trinity::StringFormat(" slot {} item {}: inventory result {};", uint32(want->Slot), want->ItemId, uint32(result));
            continue;
        }
        Item* item = bot->EquipNewItem(dest, want->ItemId, ItemContext(want->Context), true);
        if (!item)
        {
            failures += Trinity::StringFormat(" slot {} item {}: EquipNewItem failed;", uint32(want->Slot), want->ItemId);
            continue;
        }

        // The item's mods come off while its bonuses, gems, enchant and crafted stats are written, as the socket
        // handler does, then go back on with them.
        // EquipNewItem gave the item its context's default bonus lists; the line's bonus lists replace them, so the
        // item's bonus data is reset first rather than adding the line's lists on top of the defaults.
        bot->_ApplyItemMods(item, want->Slot, false);
        item->ClearBonuses();
        item->SetBonuses(want->BonusListIDs);
        for (size_t i = 0; i < want->CraftedStats.size(); ++i)
            item->SetModifier(ItemModifier(ITEM_MODIFIER_CHANGE_MODIFIED_CRAFTING_STAT_1 + i), want->CraftedStats[i]);
        if (want->CraftingQuality)
            item->SetModifier(ITEM_MODIFIER_CRAFTING_QUALITY_ID, want->CraftingQuality);
        for (size_t i = 0; i < want->Gems.size() && i < MAX_GEM_SOCKETS; ++i)
        {
            ItemDynamicFieldGems gem = { };
            gem.ItemId = want->Gems[i];
            item->SetGem(uint16(i), &gem, bot->GetLevel());
            if (ItemTemplate const* gemProto = sObjectMgr->GetItemTemplate(want->Gems[i]))
                if (GemPropertiesEntry const* properties = sGemPropertiesStore.LookupEntry(gemProto->GetGemProperties()))
                    if (properties->EnchantId)
                        item->SetEnchantment(EnchantmentSlot(SOCK_ENCHANTMENT_SLOT + i), properties->EnchantId, 0, 0, bot->GetGUID());
        }
        if (want->Enchant)
            item->SetEnchantment(PERM_ENCHANTMENT_SLOT, want->Enchant, 0, 0, bot->GetGUID());
        bot->_ApplyItemMods(item, want->Slot, true);
        ++equipped;
    }

    static char const* const slotNames[EQUIPMENT_SLOT_END] = { "head", "neck", "shoulder", "shirt", "chest", "waist", "legs", "feet", "wrist",
        "hands", "finger1", "finger2", "trinket1", "trinket2", "back", "main_hand", "off_hand", "ranged", "tabard" };
    uint32 ilvlSum = 0, ilvlCount = 0;
    std::string perSlot;
    for (BotStageGearSlot const& slot : action.Gear)
        if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot.Slot))
        {
            uint32 const ilvl = item->GetItemLevel(bot);
            ilvlSum += ilvl;
            ++ilvlCount;
            perSlot += Trinity::StringFormat("{}{} {}", perSlot.empty() ? "" : " ", slot.Slot < EQUIPMENT_SLOT_END ? slotNames[slot.Slot] : "?", ilvl);
        }
    reply = Trinity::StringFormat("gear {}/{}: {} kept, {} equipped, {} emptied, ilvl {:.1f}, equipped average {:.1f} [{}]{}", kept + equipped,
        action.Gear.size(), kept, equipped, removed, ilvlCount ? float(ilvlSum) / ilvlCount : 0.0f, bot->GetAverageItemLevel(), perSlot,
        failures.empty() ? "" : " - failed:" + failures);
    return failures.empty();
}

namespace
{
    /// The bag byte and slot byte of a `bags` line's place.
    std::pair<uint8, uint8> BagPosition(BotStageBagItem const& item)
    {
        auto bagSlot = [](uint8 bag) { return uint8(bag == 5 ? REAGENT_BAG_SLOT_START : INVENTORY_SLOT_BAG_START + bag - 1); };
        if (item.IsContainer)
            return { uint8(INVENTORY_SLOT_BAG_0), bagSlot(item.Bag) };
        if (item.Bag == 0)
            return { uint8(INVENTORY_SLOT_BAG_0), uint8(INVENTORY_SLOT_ITEM_START + item.Slot) };
        return { bagSlot(item.Bag), item.Slot };
    }

    /// The item's bonus lists, enchant and gems as a stage line gives them (the item not equipped).
    void WriteItemData(Player* bot, Item* item, uint32 enchant, std::vector<uint32> const& gems)
    {
        for (size_t i = 0; i < gems.size() && i < MAX_GEM_SOCKETS; ++i)
        {
            ItemDynamicFieldGems gem = { };
            gem.ItemId = gems[i];
            item->SetGem(uint16(i), &gem, bot->GetLevel());
            if (ItemTemplate const* gemProto = sObjectMgr->GetItemTemplate(gems[i]))
                if (GemPropertiesEntry const* properties = sGemPropertiesStore.LookupEntry(gemProto->GetGemProperties()))
                    if (properties->EnchantId)
                        item->SetEnchantment(EnchantmentSlot(SOCK_ENCHANTMENT_SLOT + i), properties->EnchantId, 0, 0, bot->GetGUID());
        }
        if (enchant)
            item->SetEnchantment(PERM_ENCHANTMENT_SLOT, enchant, 0, 0, bot->GetGUID());
    }
}

static bool SavesDataElement(uint32 spellId)
{
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    return spellInfo && (spellInfo->HasEffect(SPELL_EFFECT_SET_PLAYER_DATA_ELEMENT_ACCOUNT) || spellInfo->HasEffect(SPELL_EFFECT_SET_PLAYER_DATA_ELEMENT_CHARACTER));
}

bool BotStageMgr::ApplyState(Player* bot, BotStageAction const& action, std::string& reply)
{
    std::string failures;
    uint32 changed = 0;
    if (action.Verb == "rewarded")
    {
        // The rewarded flag a saved character holds, without the rewards (its experience, money, items and reputation
        // are the file's own lines): a quest still in the log leaves it. An unlock the reward spell saves in a data
        // element belongs to the flag: conditions read it beside the quest.
        std::vector<Quest const*> unlocks;
        for (uint32 id : action.Ids)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(id);
            // a weekly quest done this week is in the weekly set as well, or it is offered again
            if (quest && quest->IsWeekly())
                bot->SetWeeklyQuestStatus(id);
            if (quest && SavesDataElement(quest->GetRewSpell()))
                unlocks.push_back(quest);
            if (bot->IsQuestRewarded(id))
                continue;
            if (bot->IsActiveQuest(id))
            {
                if (uint16 const slot = bot->FindQuestSlot(id); slot < MAX_QUEST_LOG_SIZE)
                    bot->SetQuestSlot(slot, 0);
                bot->RemoveActiveQuest(id, false);
            }
            bot->SetRewardedQuest(id);
            ++changed;
        }
        for (Quest const* quest : unlocks)
        {
            bot->CastSpell(bot, quest->GetRewSpell(), true);
            sScriptMgr->OnQuestStatusChange(bot, quest->GetQuestId());
        }
        PhasingHandler::OnConditionChange(bot);
        reply = Trinity::StringFormat("{} quests rewarded ({} set now)", action.Ids.size(), changed);
    }
    else if (action.Verb == "runes")
        reply = BotOmniumFolio::ApplyBuild(bot, action.Ids, true);
    else if (action.Verb == "spells")
    {
        for (uint32 id : action.Ids)
            if (!bot->HasSpell(id))
            {
                bot->LearnSpell(id, false, 0, true);
                if (bot->HasSpell(id))
                    ++changed;
                else
                    failures += Trinity::StringFormat(" {}", id);
            }
        reply = Trinity::StringFormat("{} spells known ({} learned now){}", action.Ids.size(), changed, failures.empty() ? "" : "; not learned:" + failures);
    }
    else if (action.Verb == "skills")
    {
        for (auto const& [id, value, max] : action.Skills)
        {
            if (bot->GetPureSkillValue(id) == value && bot->GetPureMaxSkillValue(id) == max)
                continue;
            bot->SetSkill(id, bot->HasSkill(id) ? bot->GetSkillStep(id) : 1, value, max);
            if (bot->GetPureSkillValue(id) == value && bot->GetPureMaxSkillValue(id) == max)
                ++changed;
            else
                failures += Trinity::StringFormat(" {} is {}/{};", id, bot->GetPureSkillValue(id), bot->GetPureMaxSkillValue(id));
        }
        reply = Trinity::StringFormat("{} skills ({} set now){}", action.Skills.size(), changed, failures.empty() ? "" : "; failed:" + failures);
    }
    else if (action.Verb == "reputation")
    {
        ReputationMgr& reputation = bot->GetReputationMgr();
        for (auto const& [id, standing] : action.Pairs)
        {
            FactionEntry const* faction = sFactionStore.LookupEntry(id);
            FactionState const* state = faction ? reputation.GetState(faction) : nullptr;
            if (state && state->Standing == standing)
                continue;
            // A renown faction's standing only moves by an increment (SetOneFactionReputation scales it by the gain rate).
            if (faction && reputation.IsRenownReputation(faction))
                reputation.SetOneFactionReputation(faction, int32(std::lround(double(standing - (state ? state->Standing : 0))
                    / std::max(0.0001f, sWorld->getRate(RATE_REPUTATION_GAIN)))), true);
            else if (faction)
                reputation.SetOneFactionReputation(faction, reputation.GetBaseReputation(faction) + int32(standing), false);
            state = faction ? reputation.GetState(faction) : nullptr;
            if (state && state->Standing == standing)
                ++changed;
            else
                failures += Trinity::StringFormat(" {} is {};", id, state ? std::to_string(state->Standing) : std::string("not in the list"));
        }
        reply = Trinity::StringFormat("{} reputations ({} set now){}", action.Pairs.size(), changed, failures.empty() ? "" : "; failed:" + failures);
    }
    else if (action.Verb == "currency")
    {
        for (auto const& [id, amount] : action.Pairs)
        {
            int64 const have = bot->GetCurrencyQuantity(id);
            if (have == amount)
                continue;
            bot->ModifyCurrency(id, int32(amount - have), CurrencyGainSource::Cheat, CurrencyDestroyReason::Cheat);
            if (int64(bot->GetCurrencyQuantity(id)) == amount)
                ++changed;
            else
                failures += Trinity::StringFormat(" {} is {};", id, bot->GetCurrencyQuantity(id));
        }
        reply = Trinity::StringFormat("{} currencies ({} set now){}", action.Pairs.size(), changed, failures.empty() ? "" : "; failed:" + failures);
    }
    else if (action.Verb == "bags")
    {
        // The carried items are exactly the block's: every item in the backpack and the bags goes, the bags that are
        // not the listed ones go, then the listed bags and items are made at their places. The bank is not touched.
        uint32 removed = 0;
        auto bagSlot = [](uint8 bag) { return uint8(bag == 5 ? REAGENT_BAG_SLOT_START : INVENTORY_SLOT_BAG_START + bag - 1); };
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                bot->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                ++removed;
            }
        for (uint8 bag = 1; bag <= 5; ++bag)
        {
            uint8 const container = bagSlot(bag);
            Bag* have = bot->GetBagByPos(container);
            if (!have)
                continue;
            for (uint32 slot = 0; slot < have->GetBagSize(); ++slot)
                if (have->GetItemByPos(uint8(slot)))
                {
                    bot->DestroyItem(container, uint8(slot), true);
                    ++removed;
                }
            auto wanted = std::ranges::find_if(action.Bags, [&](BotStageBagItem const& item) { return item.IsContainer && item.Bag == bag; });
            if (wanted == action.Bags.end() || wanted->ItemId != have->GetEntry())
            {
                bot->DestroyItem(INVENTORY_SLOT_BAG_0, container, true);
                ++removed;
            }
        }
        uint32 made = 0;
        for (bool containers : { true, false })
            for (BotStageBagItem const& want : action.Bags)
            {
                if (want.IsContainer != containers)
                    continue;
                auto const [bag, slot] = BagPosition(want);
                if (containers && bot->GetItemByPos(bag, slot))
                    continue;   // the listed bag is already there
                Item* item = nullptr;
                if (containers)
                {
                    uint16 dest = 0;
                    if (InventoryResult const result = bot->CanEquipNewItem(slot, dest, want.ItemId, false); result == EQUIP_ERR_OK)
                        item = bot->EquipNewItem(dest, want.ItemId, ItemContext::NONE, true);
                    else
                        failures += Trinity::StringFormat(" bag{} item {}: inventory result {};", uint32(want.Bag), want.ItemId, uint32(result));
                }
                else
                {
                    ItemPosCountVec dest;
                    if (InventoryResult const result = bot->CanStoreNewItem(bag, slot, dest, want.ItemId, want.Count); result == EQUIP_ERR_OK)
                        item = bot->StoreNewItem(dest, want.ItemId, true, 0, GuidSet(), ItemContext::NONE, &want.BonusListIDs);
                    else
                        failures += Trinity::StringFormat(" {}.{} item {}: inventory result {};", uint32(want.Bag), uint32(want.Slot), want.ItemId, uint32(result));
                }
                if (!item)
                    continue;
                if (containers)
                {
                    item->ClearBonuses();
                    item->SetBonuses(want.BonusListIDs);
                }
                WriteItemData(bot, item, want.Enchant, want.Gems);
                ++made;
            }
        reply = Trinity::StringFormat("bags: {} lines, {} items removed, {} made{}", action.Bags.size(), removed, made, failures.empty() ? "" : " - failed:" + failures);
        return failures.empty();
    }
    else if (action.Verb == "keystone")
    {
        // The Mythic Keystone the end-of-run reward writes (`MythicPlusMgr::SetKeystone`): its dungeon, level and the
        // week's affixes of that level.
        bool created = false;
        std::string error;
        Item* keystone = action.Ids.size() == 2 ? MythicPlusMgr::GiveKeystone(bot, int32(action.Ids[0]), action.Ids[1], created, error) : nullptr;
        if (!keystone)
        {
            reply = "keystone: " + error;
            return false;
        }
        reply = Trinity::StringFormat("keystone {} {} +{} affixes {} {} {} {}{}", keystone->GetGUID().ToString(),
            keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID), keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL),
            keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1), keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2),
            keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3), keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_4),
            created ? " (new)" : " (rewritten)");
        return keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID) == action.Ids[0]
            && keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL) == action.Ids[1];
    }
    else if (action.Verb == "money")
    {
        bot->SetMoney(action.Money);
        reply = Trinity::StringFormat("money {}", bot->GetMoney());
        return bot->GetMoney() == action.Money;
    }
    else if (action.Verb == "finder_role")
    {
        uint8 const role = action.Ids.empty() ? uint8(0) : uint8(action.Ids.front());
        sBotLfgMgr->SetStagedFinderRole(bot->GetGUID(), role);
        reply = Trinity::StringFormat("finder role {} (spec {})", lfg::GetRolesString(sBotLfgMgr->GetStagedFinderRole(bot->GetGUID())),
            uint32(bot->GetPrimarySpecialization()));
        return sBotLfgMgr->GetStagedFinderRole(bot->GetGUID()) == role;
    }
    else if (action.Verb == "facing")
    {
        bot->SetFacingTo(action.Orientation, true);
        bot->SetOrientation(action.Orientation);
        reply = Trinity::StringFormat("facing {:.3f}", bot->GetOrientation());
        return true;
    }
    else
    {
        reply = Trinity::StringFormat("unknown state '{}'", action.Verb);
        return false;
    }
    return failures.empty();
}

void BotStageMgr::ApplyGroup(BotStageAction const& action, bool& ok, std::string& reply) const
{
    ok = false;
    Player* leader = ObjectAccessor::FindConnectedPlayerByName(action.Members.front());
    if (!leader)
    {
        reply = Trinity::StringFormat("leader '{}' is not online", action.Members.front());
        return;
    }

    uint32 already = 0, invited = 0;
    std::string failures;
    for (size_t i = 1; i < action.Members.size(); ++i)
    {
        Player* member = ObjectAccessor::FindConnectedPlayerByName(action.Members[i]);
        if (member && leader->GetGroup() && member->GetGroup() == leader->GetGroup())
        {
            ++already;
            continue;
        }
        // A raid is converted before its sixth member (a party holds five).
        if (action.Raid)
            if (Group* group = leader->GetGroup(); group && !group->isRaidGroup() && group->GetMembersCount() >= MAX_GROUP_SIZE)
                group->ConvertToRaid();
        std::string error;
        if (sBotMgr->InviteBotToGroup(leader, action.Members[i], error))
            ++invited;
        else
            failures += " " + error;
        if (action.Raid)
            if (Group* group = leader->GetGroup(); group && !group->isRaidGroup())
                group->ConvertToRaid();
    }

    Group* group = leader->GetGroup();
    uint32 const size = group ? group->GetMembersCount() : 1;
    ok = failures.empty() && size == action.Members.size() && (!action.Raid || (group && group->isRaidGroup()));
    reply = Trinity::StringFormat("{} led by '{}': {} members ({} invited, {} already in it){}", group && group->isRaidGroup() ? "raid" : "party",
        leader->GetName(), size, invited, already, failures.empty() ? "" : " - failed:" + failures);
    if (!action.KeystoneRoute.empty() && group)
    {
        bool const given = BotInstanceController::GiveRoute(group->GetGUID(), action.KeystoneRoute);
        ok = ok && given;
        reply += Trinity::StringFormat("; keystone route {}{}", action.KeystoneRoute, given ? "" : " - failed: no dungeon guide has it");
    }
}

namespace
{
    constexpr uint32 CAMERA_SELF_DELAY_MS = 5000;
    constexpr uint32 CLEAR_WAIT_MS = 240000;
    constexpr uint32 CLEAR_PLACE_WAIT_MS = 45000;

    std::vector<Player*> OnlineMembers(BotStageAction const& action)
    {
        std::vector<Player*> out;
        for (std::string const& name : action.Members)
            if (Player* member = ObjectAccessor::FindConnectedPlayerByName(name))
                out.push_back(member);
        return out;
    }
}

bool BotStageMgr::StageKeystone(BotStageAction const& action) const
{
    return action.Instance && _run && std::ranges::any_of(_run->Plan.Actions, [&](BotStageAction const& other)
    {
        MapChallengeModeEntry const* const mode = other.Verb == "keystone" && !other.Ids.empty()
            ? sMapChallengeModeStore.LookupEntry(uint32(other.Ids[0])) : nullptr;
        return mode && mode->MapID == action.InstanceMap && std::ranges::find(action.Members, other.Lane) != action.Members.end();
    });
}

namespace
{
    /// Sets the clock of \a leader's keystone run to the second at which the log of its route (`bot_dungeon_pace`) had the enemy forces and bosses the
    /// staged run has: what the party spends on a pull depends on the time it has left. A route without a log keeps the clock.
    void SetClockToLog(Player const* leader, std::string& reply)
    {
        InstanceMap* const map = leader->GetMap()->ToInstanceMap();
        ChallengeModeRun* const challenge = map ? map->GetChallengeModeRun() : nullptr;
        InstanceScript const* const script = map ? map->GetInstanceScript() : nullptr;
        InstanceScenario* const scenario = map ? map->GetInstanceScenario() : nullptr;
        uint64 forces = 0, needed = 0;
        if (!challenge || !script || !scenario || !scenario->GetProgressBar(forces, needed))
            return;
        uint32 const route = BotInstanceController::RouteOfGroup(leader->GetGroup(), map->GetId(), BotDungeonRoute::RunDifficulty(true, uint32(map->GetDifficultyID())));
        BotGatherSpare::Way way;
        if (QueryResult const result = CharacterDatabase.Query(Trinity::StringFormat(
            "SELECT log_sec, forces, bosses FROM bot_dungeon_pace WHERE map_id = {} AND route = {} ORDER BY log_sec", map->GetId(), route).c_str()))
            do
            {
                Field const* const fields = result->Fetch();
                way.Places.push_back({ double(fields[0].GetUInt32()), fields[1].GetUInt32(), fields[2].GetUInt32() });
            } while (result->NextRow());
        uint32 bosses = 0;
        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            bosses += script->GetBossState(id) == DONE ? 1 : 0;
        double const logSec = BotGatherSpare::LogSec(way, uint32(std::min(forces, needed)), bosses);
        if (logSec * 1000.0 <= double(challenge->GetElapsedMs()))
            return;
        challenge->SetElapsedMs(uint32(logSec * 1000.0));
        reply += Trinity::StringFormat("; the key's clock is at its log's {:.0f} s ({} of {} enemy forces, {} boss(es))", logSec, forces, needed, bosses);
    }
}

bool BotStageMgr::StepClear(Lane& lane, BotStageAction const& action, uint32 /*tickMs*/)
{
    // The tick's own time can precede the moment the action began in the same update.
    uint32 const nowMs = getMSTime();
    BotStageAction const& a = action;
    auto const finish = [&](Result result, std::string const& tail)
    {
        // An `instance` group whose leader stands in the instance is the stage's run from here on: registered, it
        // is driven there with no LFG state.
        std::string registered;
        if (a.Instance && result != Result::Timeout && lane.ClearStage != 4)
            if (Player* lead = ObjectAccessor::FindConnectedPlayerByName(a.Members.front()); lead && lead->GetMapId() == a.InstanceMap)
                if (Group* group = lead->GetGroup())
                {
                    sBotLfgMgr->RegisterStagedGroup(group->GetGUID(), a.InstanceMap,
                        Trinity::StringFormat("instance {} difficulty {}", a.InstanceMap, uint32(a.InstanceDifficulty)));
                    registered = Trinity::StringFormat("; group {} registered as a staged run", group->GetGUID().ToString());
                }
        Report(a, result, getMSTimeDiff(lane.ReachedMs ? lane.ReachedMs : lane.ClearSinceMs, getMSTime()), lane.ClearReply + tail + registered);
        return true;
    };

    Player* leader = ObjectAccessor::FindConnectedPlayerByName(a.Members.front());
    if (!leader)
        return finish(Result::Fail, "; the leader went offline");
    if (getMSTimeDiff(lane.ClearSinceMs, nowMs) >= (lane.ClearStage == 3 ? CLEAR_PLACE_WAIT_MS : CLEAR_WAIT_MS))
    {
        if (lane.ClearStage == 3)
            return finish(lane.ClearOk ? Result::Ok : Result::Fail, "; placement: members still moving after the wait");
        return finish(Result::Timeout, Trinity::StringFormat("; waited {} s for the group on the instance map (stage {})", CLEAR_WAIT_MS / IN_MILLISECONDS, uint32(lane.ClearStage)));
    }

    auto const onInstance = [&](Player* p, uint32 mapId)
    {
        Map* map = p->IsInWorld() && !p->IsBeingTeleported() ? p->GetMap() : nullptr;
        InstanceMap* instance = map ? map->ToInstanceMap() : nullptr;
        return instance && instance->GetInstanceScript() && (!mapId || map->GetId() == mapId);
    };

    if (lane.ClearStage == 4)
    {
        lane.WaitingOn = "the keystone run's clock";
        ChallengeModeRun const* const challenge = onInstance(leader, a.InstanceMap) ? leader->GetMap()->ToInstanceMap()->GetChallengeModeRun() : nullptr;
        if (!challenge || challenge->GetState() != ChallengeModeRunState::Running)
            return false;
        // The placement refuses a member on a nav link's crossing or a teleport.
        lane.WaitingOn = "every member to stand on the instance map";
        for (Player* member : OnlineMembers(a))
            if (member->GetMap() != leader->GetMap() || !member->IsInWorld() || member->IsBeingTeleported() || BotCrossOrders::IsCrossing(member))
                return false;
        std::string placed;
        // The bosses first: the pulls past them set the party's place and the guide's start.
        bool ok = a.Cleared.empty() || StageAfterBoss(leader, a.Cleared.back(), placed);
        if (ok && a.PullsDone)
        {
            std::string pulls;
            ok = StageAfterPull(leader, a.PullsDone, pulls);
            placed += (placed.empty() ? "" : "; ") + pulls;
        }
        for (uint64 const spawnId : a.Dead)
            ok = ok && KillSpawn(leader, spawnId, placed);
        for (uint64 const spawnId : a.Used)
            ok = ok && ClickSpawn(leader, spawnId, placed);
        for (BotStageAction::CooldownLeft const& left : a.Cooldowns)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(left.SpellId, DIFFICULTY_NONE);
            bool set = false;
            for (Player* const member : OnlineMembers(a))
                if (info && member->GetName() == left.Name)
                {
                    // A cooldown the spell's whole category shares, such as a potion's, holds the category's other spells too.
                    uint32 const category = info->CategoryRecoveryTime >= left.Seconds * IN_MILLISECONDS ? info->GetCategory() : 0;
                    SpellHistory::TimePoint const end = std::chrono::time_point_cast<SpellHistory::Duration>(GameTime::GetTime<SpellHistory::Clock>()) + Seconds(left.Seconds);
                    member->GetSpellHistory()->AddCooldown(left.SpellId, 0, end, category, end);
                    set = member->GetSpellHistory()->HasCooldown(left.SpellId);
                }
            ok = ok && set;
            placed += Trinity::StringFormat("; {} {} {}", left.Name, left.SpellId, set ? Trinity::StringFormat("ready in {} s", left.Seconds) : std::string("not set"));
        }
        if (ok)
            SetClockToLog(leader, placed);
        return finish(ok ? Result::Ok : Result::Fail, Trinity::StringFormat("; keystone +{} running, {}", challenge->GetLevel(), placed));
    }

    if (lane.ClearStage == 1)
    {
        lane.WaitingOn = "the leader to enter the instance";
        WorldSafeLocsEntry const* entrance = sObjectMgr->GetMapEntranceTrigger(a.InstanceMap);
        if (!onInstance(leader, a.InstanceMap))
        {
            // A leader that was on a flight path goes in once it has landed.
            if (entrance && leader->IsInWorld() && !leader->IsBeingTeleported() && !leader->IsInFlight() && leader->GetMapId() != a.InstanceMap)
                leader->TeleportTo(entrance->Loc);
            return false;
        }
        // The others follow into the leader's instance by id: a plain map teleport would mint a second copy.
        bool landing = false;
        for (Player* member : OnlineMembers(a))
        {
            if (member->IsInFlight())
                member->FinishTaxiFlight();
            landing |= member->IsInFlight() || member->IsBeingTeleported();
        }
        if (landing)
            return false;
        for (Player* member : OnlineMembers(a))
            if (member != leader && entrance)
                member->TeleportTo(entrance->Loc, TELE_TO_NONE, leader->GetInstanceId());
        lane.ClearStage = 2;
    }

    if (lane.ClearStage == 2)
    {
        lane.WaitingOn = "the group on the instance map";
        if (!onInstance(leader, a.InstanceMap))
            return false;
        for (Player* member : OnlineMembers(a))
            if (member->GetMap() != leader->GetMap() || !member->IsInWorld() || member->IsBeingTeleported())
                return false;
        if (a.HasWorldState)
        {
            WorldStateMgr::SetValue(a.WorldStateId, a.WorldStateValue, false, leader->GetMap());
            lane.ClearReply += Trinity::StringFormat("; worldstate {} = {}", a.WorldStateId, WorldStateMgr::GetValue(a.WorldStateId, leader->GetMap()));
        }
        if (a.Cleared.empty() && !a.PullsDone)
            return finish(Result::Ok, Trinity::StringFormat("; {} members on map {} instance {}", a.Members.size(), leader->GetMapId(), leader->GetInstanceId()));

        // A keystone run begins with every boss alive: the run is registered here, its key goes in, and the bosses die when its clock runs.
        if (Group const* const group = StageKeystone(a) ? leader->GetGroup() : nullptr)
        {
            sBotLfgMgr->RegisterStagedGroup(group->GetGUID(), a.InstanceMap,
                Trinity::StringFormat("instance {} difficulty {}", a.InstanceMap, uint32(a.InstanceDifficulty)));
            lane.ClearReply += Trinity::StringFormat("; group {} registered as a staged run", group->GetGUID().ToString());
            lane.ClearStage = 4;
            lane.ClearSinceMs = nowMs;
            return false;
        }

        if (a.PullsDone)
            return finish(Result::Fail, "; pulls_done needs a member with a keystone of the map");

        // The group stands at the entrance it would have walked from: its members take the entrance's quests there
        // before they are placed past the cleared bosses.
        uint32 entryRewarded = 0;
        std::string entryMissed;
        for (Player* member : OnlineMembers(a))
        {
            std::string missed;
            entryRewarded += BotPrepOrders::TakeEntryQuestsAtEntrance(member, missed);
            if (!missed.empty() && entryMissed.empty())
                entryMissed = member->GetName() + ": " + missed;
        }
        if (entryRewarded || !entryMissed.empty())
            lane.ClearReply += Trinity::StringFormat("; entry quests rewarded {}{}", entryRewarded,
                entryMissed.empty() ? std::string() : " (first miss " + entryMissed + ")");

        std::string detail;
        ClearEncounters(lane, a, leader, detail);
        lane.ClearReply += "; " + detail;
        if (lane.ClearPlaced)
            for (Player* member : OnlineMembers(a))
                member->TeleportTo(leader->GetMapId(), lane.ClearX, lane.ClearY, lane.ClearZ, lane.ClearO);
        lane.ClearStage = 3;
        lane.ClearSinceMs = nowMs;
    }

    lane.WaitingOn = "the group to reach its placement";
    for (Player* member : OnlineMembers(a))
        if (lane.ClearPlaced && (!member->IsInWorld() || member->IsBeingTeleported()))
            return false;
    if (lane.ClearPlaced)
    {
        float far = 0.0f;
        for (Player* member : OnlineMembers(a))
            far = std::max(far, member->GetExactDist2d(lane.ClearX, lane.ClearY));
        lane.ClearReply += Trinity::StringFormat("; placed at {:.1f} {:.1f} {:.1f} (farthest member {:.1f} yd)", lane.ClearX, lane.ClearY, lane.ClearZ, far);
    }
    return finish(lane.ClearOk ? Result::Ok : Result::Fail, "");
}

void BotStageMgr::ClearEncounters(Lane& lane, BotStageAction const& action, Player* leader, std::string& reply, bool pathTrash /*= true*/) const
{
    Map* map = leader->GetMap();
    InstanceMap* instanceMap = map->ToInstanceMap();
    InstanceScript* script = instanceMap->GetInstanceScript();
    Difficulty const difficulty = map->GetDifficultyID();

    auto const add = [&](std::string const& text) { reply += (reply.empty() ? "" : " | ") + text; };

    std::vector<Position> clearedPlaces;
    for (uint32 encounterId : action.Cleared)
    {
        Optional<uint32> boss;
        for (uint32 id = 0; id < script->GetEncounterCount() && !boss; ++id)
            if (DungeonEncounterEntry const* encounter = script->GetBossDungeonEncounter(id); encounter && encounter->ID == encounterId)
                boss = id;
        if (!boss)
        {
            lane.ClearOk = false;
            add(Trinity::StringFormat("{} FAILED: no boss of map {} (difficulty {}) has that encounter", encounterId, map->GetId(), uint32(difficulty)));
            continue;
        }

        std::vector<CreatureData const*> spawns;
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            if (data.mapId == map->GetId() && (data.spawnDifficulties.empty() || std::ranges::find(data.spawnDifficulties, difficulty) != data.spawnDifficulties.end())
                && script->GetEncounterBossIdOfCreatureEntry(data.id) == boss)
                spawns.push_back(&data);
        std::ranges::sort(spawns, [](CreatureData const* x, CreatureData const* y) { return x->spawnId < y->spawnId; });

        uint32 killed = 0, loaded = 0;
        Creature* placeCreature = nullptr;
        Position place;
        bool havePlace = false;
        for (CreatureData const* data : spawns)
        {
            if (!havePlace)
            {
                place = data->spawnPoint;
                havePlace = true;
            }
            map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
            Creature* creature = map->GetCreatureBySpawnId(data->spawnId);
            if (!creature)
                continue;
            ++loaded;
            if (!creature->IsAlive())
                continue;
            if (!placeCreature)
            {
                placeCreature = creature;
                place = data->spawnPoint;
            }
            Unit::Kill(nullptr, creature, false);
            ++killed;
        }

        bool const wasDone = script->GetBossState(*boss) == DONE;
        std::string how;
        if (script->GetBossState(*boss) == DONE)
            how = killed ? Trinity::StringFormat("killed ({} of {} spawns)", killed, spawns.size()) : std::string("already done");
        else
        {
            bool const set = script->SetBossState(*boss, DONE);
            for (CreatureData const* data : spawns)
                if (Creature* creature = map->GetCreatureBySpawnId(data->spawnId))
                    if (creature->IsAlive())
                        creature->DespawnOrUnsummon(Milliseconds(0), Seconds(7 * DAY));
            if (script->GetBossState(*boss) == DONE)
                how = Trinity::StringFormat("state-set ({} killed, {} loaded of {} spawns)", killed, loaded, spawns.size());
            else
            {
                lane.ClearOk = false;
                how = Trinity::StringFormat("FAILED: boss {} stays {} (SetBossState {})", *boss, InstanceScript::GetBossStateName(script->GetBossState(*boss)), set ? "true" : "false");
            }
        }
        (void)wasDone;
        add(Trinity::StringFormat("{} {} (boss {})", encounterId, how, *boss));
        if (havePlace)
        {
            clearedPlaces.push_back(place);
            lane.ClearPlaced = true;
            lane.ClearX = place.GetPositionX();
            lane.ClearY = place.GetPositionY();
            lane.ClearZ = place.GetPositionZ();
            lane.ClearO = place.GetOrientation();
        }
    }

    if (pathTrash && lane.ClearOk && !clearedPlaces.empty())
    {
        std::string trash;
        ClearPathTrash(lane, leader, clearedPlaces, trash);
        add(trash);
    }
}

namespace
{
    /// The yards past a creature's aggro radius (`Creature::GetAttackDistance`) within which the cleared path passes it
    /// (a raid walks several yards to either side of its anchor's line), and how far above or below the path it may stand.
    /// A creature within the run's own pull range (`Bot.Dungeon.PullRange`: the proximity picker opens on any pack that
    /// near the party) of a member walking the path is on the path too: a navmesh path cuts the corners of a hall, a raid
    /// walking it fights the pack standing in the hall's middle, and its members walk up to the group's gather radius
    /// (`Bot.Dungeon.PartyGatherRadius`, grown with the square root of the member count past five) off the anchor's line.
    constexpr float CLEAR_PATH_REACH_MARGIN_YD = 10.0f;
    constexpr float CLEAR_PATH_REACH_HEIGHT_YD = 10.0f;
    /// The height band of a stretch the navmesh search did not cross (a drop, a link): a straight line whose height says
    /// little of the floors under it.
    constexpr float CLEAR_PATH_STRAIGHT_HEIGHT_YD = 30.0f;
    /// The pull point stands this far outside the aggro radius of every creature of the next boss's encounter; the
    /// search for it steps this far along the path.
    constexpr float CLEAR_PULL_MARGIN_YD = 15.0f;
    constexpr float CLEAR_PULL_STEP_YD = 1.0f;
    /// How many navmesh searches one leg of the cleared path chains while each ends closer to the leg's end, and the
    /// node and polygon budget of one search (`PathGenerator::SearchLongPath`, the `.bots navpath` defaults).
    constexpr uint32 CLEAR_PATH_SEARCHES = 8;
    constexpr uint32 CLEAR_PATH_NODES = 65535;
    constexpr uint32 CLEAR_PATH_POLYS = 8192;
    /// How far past a nav link's radius a way may end and still reach its mouth (the mouth stands at the hole's edge).
    constexpr float CLEAR_LINK_MOUTH_SLACK_YD = 3.0f;
    /// How far from its target a member stands in a boss fight (a ranged member at its spell range): the fight reaches
    /// the creatures whose aggro radius touches that far round anywhere in the boss's room.
    constexpr float CLEAR_FIGHT_SPREAD_YD = 40.0f;

    /// The 2D distance from (x, y) to the nearest segment of \a path whose height there is within that segment's
    /// \a bands entry of \a z; FLT_MAX when none is.
    float PathReach(Movement::PointsArray const& path, std::vector<float> const& bands, float x, float y, float z)
    {
        float best = std::numeric_limits<float>::max();
        for (size_t i = 0; i + 1 < path.size(); ++i)
        {
            G3D::Vector3 const& a = path[i];
            G3D::Vector3 const& b = path[i + 1];
            float const dx = b.x - a.x;
            float const dy = b.y - a.y;
            float const lenSq = dx * dx + dy * dy;
            float const t = lenSq > 0.0f ? std::clamp(((x - a.x) * dx + (y - a.y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
            float const pz = a.z + t * (b.z - a.z);
            if (std::fabs(z - pz) > bands[i])
                continue;
            best = std::min(best, std::hypot(x - (a.x + t * dx), y - (a.y + t * dy)));
        }
        return best;
    }

    struct NextBossPick
    {
        Optional<uint32> BossId;
        std::string How;
        BotGuideRoute const* Guide = nullptr;   // the guide whose order names the boss, else none
        uint32 Order = 0;
    };

    /// The dungeon guide the group's run walks on \a map (a raid finder instance: its own wing's), else null.
    BotGuideRoute const* GuideOf(InstanceMap const* map, Player const* leader)
    {
        uint32 const wing = map->IsLFR() ? map->GetLfgDungeonsId().value_or(0) : 0;
        return sBotGuideMgr->GetDungeonRoute(map->GetId(), BotGuideMgr::FactionOf(leader), wing);
    }

    struct GuideKill
    {
        uint32 Order = 0;
        uint32 Entry = 0;
        uint32 BossId = 0;
    };

    /// The creatures of \a guide's kill rows that belong to a boss of the instance, in the guide's order.
    std::vector<GuideKill> GuideKills(BotGuideRoute const& guide, InstanceScript const* script)
    {
        std::vector<GuideKill> kills;
        for (BotGuideStep const& step : guide.Steps)
        {
            if (step.Action != BotGuideAction::Kill)
                continue;
            std::vector<uint32> entries = step.NpcEntries();
            if (step.NpcId)
                entries.push_back(step.NpcId);
            for (uint32 entry : entries)
                if (Optional<uint32> boss = script->GetEncounterBossIdOfCreatureEntry(entry))
                    kills.push_back({ step.Order, entry, *boss });
        }
        std::ranges::stable_sort(kills, {}, &GuideKill::Order);
        return kills;
    }

    /// The bosses the group meets before \a target (a DungeonEncounter id) that are not done, as DungeonEncounter ids in the
    /// guide's kill order (the instance script's boss order without a guide). False with \a why when the target is no open
    /// boss of the instance.
    bool OpenBossesBefore(InstanceMap* map, InstanceScript* script, Player const* leader, uint32 target, std::vector<uint32>& before, std::string& why)
    {
        std::vector<uint32> order;
        if (BotGuideRoute const* guide = GuideOf(map, leader))
            for (GuideKill const& kill : GuideKills(*guide, script))
                if (std::ranges::find(order, kill.BossId) == order.end())
                    order.push_back(kill.BossId);
        if (order.empty())
            for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
                order.push_back(id);
        for (uint32 id : order)
        {
            DungeonEncounterEntry const* encounter = script->GetBossDungeonEncounter(id);
            bool const done = script->GetBossState(id) == DONE;
            if (encounter && encounter->ID == target)
            {
                if (done)
                    why = Trinity::StringFormat("encounter {} is already defeated", target);
                return !done;
            }
            if (encounter && !done)
                before.push_back(encounter->ID);
        }
        why = Trinity::StringFormat("encounter {} is no boss the run on map {} kills", target, map->GetId());
        return false;
    }

    /// The boss the group fights after the cleared ones. With a dungeon guide for the instance (`GetDungeonRoute`: a raid
    /// finder instance's own wing), the guide's first order whose kill rows name a boss of the instance that is not done -
    /// the order the run walks once `SeedGuideFromBosses` moved its cursor past the done bosses.
    /// Without one, the one boss of the instance that is not done and whose requirements are met
    /// (`CheckRequiredBosses`); several such bosses leave the next boss unknown.
    NextBossPick PickNextBoss(InstanceMap* map, InstanceScript* script, Player const* leader)
    {
        NextBossPick pick;
        if (BotGuideRoute const* guide = GuideOf(map, leader))
            for (GuideKill const& kill : GuideKills(*guide, script))
                if (script->GetBossState(kill.BossId) != DONE)
                {
                    pick.BossId = kill.BossId;
                    pick.Guide = guide;
                    pick.Order = kill.Order;
                    pick.How = Trinity::StringFormat("guide '{}' order {}", guide->Key, kill.Order);
                    return pick;
                }

        std::vector<uint32> open;
        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetBossState(id) != DONE && script->CheckRequiredBosses(id))
                open.push_back(id);
        if (open.size() == 1)
        {
            pick.BossId = open.front();
            pick.How = "the one open boss (no guide)";
        }
        else
            pick.How = Trinity::StringFormat("unknown: no guide and {} open bosses", open.size());
        return pick;
    }
}

void BotStageMgr::ClearPathTrash(Lane& lane, Player* leader, std::vector<Position> const& clearedPlaces, std::string& reply) const
{
    Map* map = leader->GetMap();
    InstanceMap* instanceMap = map->ToInstanceMap();
    InstanceScript* script = instanceMap->GetInstanceScript();
    Difficulty const difficulty = map->GetDifficultyID();

    // The point a released member revives at.
    Position respawn = clearedPlaces.empty() ? leader->GetPosition() : clearedPlaces.front();
    std::string respawnFrom = clearedPlaces.empty() ? "the leader (no entrance)" : "the first cleared boss (no entrance)";
    if (Optional<TeleportLocation> entrance = leader->GetDungeonEntrance(); entrance && entrance->Location.GetMapId() == map->GetId())
    {
        respawn.Relocate(entrance->Location);
        respawnFrom = "the dungeon entrance";
    }
    else if (WorldSafeLocsEntry const* trigger = sObjectMgr->GetMapEntranceTrigger(map->GetId()))
    {
        respawn.Relocate(trigger->Loc);
        respawnFrom = "the map entrance";
    }

    // Every spawn of the map at this difficulty, its grid loaded: the creatures and the navmesh tiles the path crosses.
    std::vector<CreatureData const*> spawns;
    for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        if (data.mapId == map->GetId() && (data.spawnDifficulties.empty() || std::ranges::find(data.spawnDifficulties, difficulty) != data.spawnDifficulties.end()))
            spawns.push_back(&data);
    std::ranges::sort(spawns, [](CreatureData const* x, CreatureData const* y) { return x->spawnId < y->spawnId; });
    map->LoadGrid(respawn.GetPositionX(), respawn.GetPositionY());
    for (CreatureData const* data : spawns)
        map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());

    auto const isEncounter = [&](Creature const* creature)
    {
        return BotDungeonDetail::IsEncounterBoss(creature) || script->GetEncounterBossIdOfCreatureEntry(creature->GetEntry())
            || script->GetBossIdOfCreatureEntry(creature->GetEntry());
    };

    // The next boss and its living encounter creatures.
    NextBossPick const next = PickNextBoss(instanceMap, script, leader);
    std::vector<Creature*> nextCreatures;
    if (next.BossId)
        for (CreatureData const* data : spawns)
            if (script->GetEncounterBossIdOfCreatureEntry(data->id) == next.BossId || script->GetBossIdOfCreatureEntry(data->id) == next.BossId)
                if (Creature* creature = map->GetCreatureBySpawnId(data->spawnId); creature && creature->IsAlive())
                    nextCreatures.push_back(creature);
    Position const lastCleared = clearedPlaces.empty() ? respawn : clearedPlaces.back();
    Creature* nextBoss = nullptr;
    bool nextIsBoss = false;
    for (Creature* creature : nextCreatures)
    {
        bool const boss = BotDungeonDetail::IsEncounterBoss(creature);
        if (!nextBoss || (boss && !nextIsBoss) || (boss == nextIsBoss && creature->GetExactDist(lastCleared) < nextBoss->GetExactDist(lastCleared)))
        {
            nextBoss = creature;
            nextIsBoss = boss;
        }
    }
    // The path ends at the boss itself: a guide point can lie on another floor than the boss (The Twin Fangs' order
    // point stands over the Pit of Fangs, 20 yd under the twins).
    Optional<Position> approach;
    if (nextBoss)
        approach = nextBoss->GetPosition();

    // The navmesh path: the respawn point, each cleared boss in list order, then the next boss's point.
    std::vector<Position> legs{ respawn };
    legs.insert(legs.end(), clearedPlaces.begin(), clearedPlaces.end());
    if (approach)
        legs.push_back(*approach);
    PathGenerator gen(leader);
    std::vector<BotNavLinks::Link> const links = BotNavLinks::Copy(map->GetId());
    uint32 linked = 0;
    std::vector<size_t> gaps;
    char const* stopWhy = "no progress";
    Movement::PointsArray path;
    std::vector<float> bands;
    size_t lastLegStart = 0;
    uint32 straight = 0;
    std::string straightLegs;
    float length = 0.0f;
    for (size_t i = 1; i < legs.size(); ++i)
    {
        G3D::Vector3 const a(legs[i - 1].GetPositionX(), legs[i - 1].GetPositionY(), legs[i - 1].GetPositionZ());
        G3D::Vector3 const b(legs[i].GetPositionX(), legs[i].GetPositionY(), legs[i].GetPositionZ());
        // A search that stops short goes on from where it ended while it gets closer, or crosses a verified nav link
        // (`bot_nav_link`: a bridge over a gameobject, a drop the navmesh does not join) the search reaches whose far
        // mouth lies nearer the leg's end.
        Movement::PointsArray leg{ a };
        bool reached = false;
        for (uint32 tries = 0; tries < CLEAR_PATH_SEARCHES && !reached; ++tries)
        {
            G3D::Vector3 const from = leg.back();
            Movement::PointsArray part;
            PathGenerator::LongPathResult const r = gen.SearchLongPath(from, b, CLEAR_PATH_NODES, CLEAR_PATH_POLYS, nullptr, 0, &part);
            if (r.Reached && part.size() >= 2)
            {
                leg.insert(leg.end(), part.begin() + 1, part.end());
                reached = true;
                break;
            }
            float const left = (from - b).length();
            Movement::PointsArray bestWay;
            G3D::Vector3 bestFar;
            float bestCost = left;
            for (BotNavLinks::Link const& link : links)
            {
                if (link.Kind == "use")
                    continue;
                for (bool forward : { true, false })
                {
                    if (!forward && !link.Bidirectional)
                        continue;
                    G3D::Vector3 const near = forward ? G3D::Vector3(link.Ax, link.Ay, link.Az) : G3D::Vector3(link.Bx, link.By, link.Bz);
                    G3D::Vector3 const far = forward ? G3D::Vector3(link.Bx, link.By, link.Bz) : G3D::Vector3(link.Ax, link.Ay, link.Az);
                    if ((far - b).length() + 5.0f > left)
                        continue;
                    // A mouth stands at the hole's edge: a way that ends within the link's radius of it reaches it.
                    Movement::PointsArray way;
                    PathGenerator::LongPathResult const toMouth = gen.SearchLongPath(from, near, CLEAR_PATH_NODES, CLEAR_PATH_POLYS, nullptr, 0, &way);
                    if (way.size() < 2 || (!toMouth.Reached && (way.back() - near).length() > link.Radius + CLEAR_LINK_MOUTH_SLACK_YD))
                        continue;
                    float cost = (far - near).length() + (far - b).length();
                    for (size_t k = 1; k < way.size(); ++k)
                        cost += (way[k] - way[k - 1]).length();
                    if (cost < bestCost || bestWay.empty())
                    {
                        bestCost = cost;
                        bestWay = std::move(way);
                        bestFar = far;
                    }
                }
            }
            if (!bestWay.empty())
            {
                leg.insert(leg.end(), bestWay.begin() + 1, bestWay.end());
                leg.push_back(bestFar);
                ++linked;
                continue;
            }
            if (part.size() < 2 || (part.back() - b).length() + 5.0f > left)
            {
                stopWhy = r.OutOfNodes ? "out of nodes" : r.BufferTooSmall ? "polygon budget" : r.OffIsland() ? "off the start's island"
                    : r.UnloadedEdges ? "unloaded tile" : r.Fail ? r.Fail : "no progress";
                break;
            }
            leg.insert(leg.end(), part.begin() + 1, part.end());
        }
        // Islands the search does not join (a drop, a ledge): the leg's end is searched back toward where the forward
        // search ended, and the gap between the two is a straight stretch.
        size_t gap = SIZE_MAX;
        if (!reached)
        {
            Movement::PointsArray back;
            gen.SearchLongPath(b, leg.back(), CLEAR_PATH_NODES, CLEAR_PATH_POLYS, nullptr, 0, &back);
            if (back.size() < 2)
                back = { b };
            std::reverse(back.begin(), back.end());
            gap = leg.size() - 1;
            G3D::Vector3 const forwardEnd = leg.back();
            leg.insert(leg.end(), back.begin(), back.end());
            ++straight;
            straightLegs += Trinity::StringFormat("{}leg {} from ({:.0f} {:.0f} {:.0f}) gap ({:.0f} {:.0f} {:.0f}) to ({:.0f} {:.0f} {:.0f}): {}",
                straightLegs.empty() ? "" : ", ", i, a.x, a.y, a.z, forwardEnd.x, forwardEnd.y, forwardEnd.z, back.front().x, back.front().y,
                back.front().z, stopWhy);
        }
        lastLegStart = path.size();
        for (size_t k = 1; k < leg.size(); ++k)
            length += (leg[k] - leg[k - 1]).length();
        if (gap != SIZE_MAX)
            gaps.push_back(path.size() + gap);
        path.insert(path.end(), leg.begin(), leg.end());
        bands.resize(path.size(), CLEAR_PATH_REACH_HEIGHT_YD);
        for (size_t g : gaps)
            bands[g] = CLEAR_PATH_STRAIGHT_HEIGHT_YD;
    }

    // A creature's aggro radius from its centre: the core's aggro test (`Creature::GetAttackDistance`) is taken
    // between the two units' edges.
    auto const aggroOf = [&](Creature const* creature) { return creature->GetAttackDistance(leader) + creature->GetCombatReach(); };

    // The pull point: the last point of the path's last leg (the last cleared boss to the next boss) on the navmesh and
    // outside every encounter creature's aggro radius plus the margin.
    Optional<Position> pull;
    Optional<uint32> pullWaypoint;
    if (approach)
    {
        auto const inside = [&](G3D::Vector3 const& p)
        {
            for (Creature* creature : nextCreatures)
                if (creature->GetExactDist(p.x, p.y, p.z) <= aggroOf(creature) + CLEAR_PULL_MARGIN_YD)
                    return true;
            return false;
        };
        G3D::Vector3 last = path[lastLegStart];
        bool entered = inside(last);
        for (size_t i = lastLegStart; i + 1 < path.size() && !entered; ++i)
        {
            G3D::Vector3 const& a = path[i];
            G3D::Vector3 const& b = path[i + 1];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((b - a).length() / CLEAR_PULL_STEP_YD)));
            for (uint32 k = 1; k <= steps; ++k)
            {
                G3D::Vector3 p = a + (b - a) * (float(k) / float(steps));
                if (inside(p))
                {
                    entered = true;
                    break;
                }
                float const floor = BotSteer::NavFloorZ(map, leader->GetPhaseShift(), p.x, p.y, p.z, 1.0f, 8.0f);
                if (std::isnan(floor))
                    continue;
                p.z = floor;
                last = p;
            }
        }
        pull = Position(last.x, last.y, last.z);

        // Where the guide walks to pull: the order's last `path` waypoint outside the same reach, on a floor near the
        // path. The run starts its guide there (`SetStagedGuideStart`), its walk behind it done.
        if (std::vector<BotGuideStep> const* waypoints = next.Guide ? next.Guide->PathAt(next.Order) : nullptr)
            for (size_t idx = waypoints->size(); idx-- > 0; )
            {
                BotGuideStep const& point = (*waypoints)[idx];
                if (point.InstanceMap && point.InstanceMap != map->GetId())
                    continue;
                // The floor: the height of the path's point nearest the waypoint.
                float refZ = nextBoss->GetPositionZ();
                float nearest = std::numeric_limits<float>::max();
                for (G3D::Vector3 const& p : path)
                    if (float const d = std::hypot(p.x - point.WorldX, p.y - point.WorldY); d < nearest)
                    {
                        nearest = d;
                        refZ = p.z;
                    }
                float const floor = BotSteer::NavFloorZ(map, leader->GetPhaseShift(), point.WorldX, point.WorldY, refZ, 2.0f, 6.0f);
                if (std::isnan(floor))
                    continue;
                G3D::Vector3 const at(point.WorldX, point.WorldY, floor);
                if (inside(at))
                    continue;
                pull = Position(at.x, at.y, at.z);
                pullWaypoint = uint32(idx);
                break;
            }
        pull->SetOrientation(pull->GetAbsoluteAngle(nextBoss));
    }

    // The trash: hostile, attackable, no encounter's creature, within reach of the path (its aggro radius plus the margin,
    // or the run's pull range; its spot, its home or a node of its patrol), of the pull point (the run's pull range) or
    // of the next boss's fight (the run's boss room plus the fight's spread plus its aggro radius, in the boss's sight).
    float const pullRange = sBotConfig->Dungeon.PullRange;
    float const roomRange = sBotConfig->Dungeon.BossRoomClearRange;
    uint32 const members = leader->GetGroup() ? leader->GetGroup()->GetMembersCount() : 1;
    float const gatherRadius = std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius)
        * (members > 5 ? std::sqrt(float(members) / 5.0f) : 1.0f);
    // A creature immune to players is no trash the party fights on its way: a scripted event turns it on the party (a
    // boss's trial, an ambush) and is the run's to play.
    auto const isTrash = [&](Creature* creature)
    {
        // The puller's own test beside hostility: a neutral creature a player can attack (Curious Yearling 241809) is pulled too.
        return creature && creature->IsAlive() && !creature->IsTrigger()
            && (creature->IsHostileTo(leader) || BotDungeonDetail::IsFightableHostile(leader, creature))
            && !creature->HasUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE)) && !creature->IsImmuneToPC()
            && !isEncounter(creature);
    };
    auto const reach = [&](Creature* creature) -> char const*
    {
        float const aggro = std::max(aggroOf(creature) + CLEAR_PATH_REACH_MARGIN_YD, pullRange) + gatherRadius;
        Position const& home = creature->GetHomePosition();
        if (PathReach(path, bands, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ()) <= aggro
            || PathReach(path, bands, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ()) <= aggro)
            return "path";
        if (uint32 const pathId = creature->GetWaypointPathId())
            if (WaypointPath const* patrol = sWaypointMgr->GetPath(pathId))
                for (WaypointNode const& node : patrol->Nodes)
                    if (PathReach(path, bands, node.X, node.Y, node.Z) <= aggro)
                        return "patrol";
        if (pull && creature->GetExactDist(*pull) <= pullRange)
            return "pull_point";
        for (Creature* boss : nextCreatures)
            if (creature->GetExactDist2d(boss) <= roomRange + CLEAR_FIGHT_SPREAD_YD + aggroOf(creature)
                && std::fabs(creature->GetPositionZ() - boss->GetPositionZ()) <= CLEAR_PATH_REACH_HEIGHT_YD && boss->IsWithinLOSInMap(creature))
                return "boss_room";
        return nullptr;
    };

    std::map<ObjectGuid::LowType, Creature*> selected;
    std::map<std::string, uint32> byReason;
    std::vector<ObjectGuid::LowType> queue;
    std::map<uint32, std::pair<std::string, uint32>> spared;
    for (CreatureData const* data : spawns)
    {
        Creature* creature = map->GetCreatureBySpawnId(data->spawnId);
        if (creature && creature->IsAlive() && creature->IsImmuneToPC() && creature->IsHostileTo(leader) && !isEncounter(creature)
            && reach(creature))
        {
            auto& [name, count] = spared[creature->GetEntry()];
            name = creature->GetName();
            ++count;
        }
        if (!isTrash(creature))
            continue;
        if (char const* why = reach(creature))
        {
            selected.emplace(data->spawnId, creature);
            ++byReason[why];
            queue.push_back(data->spawnId);
        }
    }

    // The creatures linked to a selected one: its formation's members and its linked-respawn master or followers.
    std::unordered_map<ObjectGuid::LowType, ObjectGuid::LowType> leaderOf;
    std::unordered_map<ObjectGuid::LowType, std::vector<ObjectGuid::LowType>> partners;
    for (CreatureData const* data : spawns)
    {
        if (FormationInfo const* formation = sFormationMgr->GetFormationInfo(data->spawnId))
            leaderOf[data->spawnId] = formation->LeaderSpawnId;
        ObjectGuid const self = ObjectGuid::Create<HighGuid::Creature>(data->mapId, data->id, data->spawnId);
        ObjectGuid const master = sObjectMgr->GetLinkedRespawnGuid(self);
        if (!master.IsEmpty() && master.GetHigh() == HighGuid::Creature && master != self)
        {
            partners[data->spawnId].push_back(master.GetCounter());
            partners[master.GetCounter()].push_back(data->spawnId);
        }
    }
    for (auto const& [member, formationLeader] : leaderOf)
    {
        partners[member].push_back(formationLeader);
        partners[formationLeader].push_back(member);
    }
    for (size_t i = 0; i < queue.size(); ++i)
    {
        auto const itr = partners.find(queue[i]);
        if (itr == partners.end())
            continue;
        for (ObjectGuid::LowType partner : itr->second)
        {
            if (selected.count(partner))
                continue;
            Creature* creature = map->GetCreatureBySpawnId(partner);
            if (!isTrash(creature))
                continue;
            selected.emplace(partner, creature);
            ++byReason["linked"];
            queue.push_back(partner);
        }
    }

    // The route's pulls up to the next boss, those of the bosses before it too: the guide cursor moves to the boss, so none is
    // left to gather.
    if (nextBoss)
    {
        InstanceMap const* const instance = map->ToInstanceMap();
        ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
        uint32 const difficulty = BotDungeonRoute::RunDifficulty(challenge != nullptr, uint32(map->GetDifficultyID()));
        uint32 const route = BotInstanceController::RouteOfGroup(leader->GetGroup(), map->GetId(), difficulty);
        std::set<uint32> bosses{ nextBoss->GetEntry() };
        if (next.Guide)
            for (GuideKill const& kill : GuideKills(*next.Guide, script))
                if (kill.Order <= next.Order)
                    bosses.insert(kill.Entry);
        for (uint32 const boss : bosses)
            for (uint64 const spawnId : BotPullerOrders::RoutePullSpawnsOfBoss(map->GetId(), difficulty, route, boss))
            {
                Creature* creature = map->GetCreatureBySpawnId(spawnId);
                if (!isTrash(creature) || selected.count(spawnId))
                    continue;
                selected.emplace(spawnId, creature);
                ++byReason["route"];
            }
    }

    std::map<uint32, std::pair<std::string, uint32>> byEntry;
    for (auto const& [spawnId, creature] : selected)
    {
        auto& [name, count] = byEntry[creature->GetEntry()];
        name = creature->GetName();
        Unit::Kill(nullptr, creature, false);
        ++count;
    }

    // The summons of the killed creatures: a summon with no spawn of its own that is left alive (Starvation Effigy 245567)
    // keeps the party in combat from across the instance. The next boss's own are its fight's.
    std::vector<Creature*> summons;
    for (auto const& [guid, creature] : map->GetObjectsStore().Data.FindContainer<Creature>())
        if (!creature->GetSpawnId() && isTrash(creature) && !creature->GetCharmerOrOwnerPlayerOrPlayerItself()
            && std::ranges::find(nextCreatures, creature->GetCharmerOrOwner()) == nextCreatures.end())
            summons.push_back(creature);
    for (Creature* creature : summons)
    {
        // A summon killed before it takes the ones it leads or owns with it.
        if (!creature->IsAlive())
            continue;
        auto& [name, count] = byEntry[creature->GetEntry()];
        name = creature->GetName();
        Unit::Kill(nullptr, creature, false);
        ++count;
        ++byReason["summon"];
    }

    std::string entries;
    for (auto const& [entry, named] : byEntry)
        entries += Trinity::StringFormat("{}{} {} x{}", entries.empty() ? "" : ", ", entry, named.first, named.second);
    std::string reasons;
    for (auto const& [why, count] : byReason)
        reasons += Trinity::StringFormat("{}{} {}", reasons.empty() ? "" : " ", why, count);

    DungeonEncounterEntry const* encounter = next.BossId ? script->GetBossDungeonEncounter(*next.BossId) : nullptr;
    std::string nextText = next.BossId
        ? Trinity::StringFormat("next boss {} {} (boss {}, {})", encounter ? encounter->ID : 0, encounter ? encounter->Name[LOCALE_enUS] : "?", *next.BossId, next.How)
        : Trinity::StringFormat("next boss {}", next.How);
    if (next.BossId && !nextBoss)
        nextText += ": no living creature of it";
    std::string sparedText;
    for (auto const& [entry, named] : spared)
        sparedText += Trinity::StringFormat("{}{} {} x{}", sparedText.empty() ? "; spared (immune to players): " : ", ", entry, named.first, named.second);

    reply = Trinity::StringFormat("trash killed {} ({}){}{}; reach {:.0f} yd of the path; path from {} ({:.1f} {:.1f} {:.1f}) through {} cleared boss(es){}: {:.0f} yd, {} point(s), {} nav link(s), {} gap(s){}{}; {}",
        selected.size() + summons.size(), reasons.empty() ? "none" : reasons, entries.empty() ? "" : ": ", entries, pullRange + gatherRadius, respawnFrom, respawn.GetPositionX(),
        respawn.GetPositionY(), respawn.GetPositionZ(), clearedPlaces.size(), approach ? " to the next boss" : "", length, path.size(), linked, straight,
        straightLegs.empty() ? "" : " (the navmesh does not join: ", straightLegs.empty() ? "" : straightLegs + ")", nextText);
    reply += sparedText;

    if (pull)
    {
        lane.ClearPlaced = true;
        lane.ClearX = pull->GetPositionX();
        lane.ClearY = pull->GetPositionY();
        lane.ClearZ = pull->GetPositionZ();
        lane.ClearO = pull->GetOrientation();
        reply += Trinity::StringFormat("; pull point {:.1f} yd from {}{}", nextBoss->GetExactDist(*pull), nextBoss->GetName(),
            pullWaypoint ? Trinity::StringFormat(" (guide order {} path waypoint {})", next.Order, *pullWaypoint) : std::string());
        // The run starts its guide at the next boss's order, from the pull point.
        if (next.Guide)
            if (Group const* group = leader->GetGroup())
            {
                BotGuideWalkOrders::SetStagedGuideStart(group->GetGUID(), map->GetInstanceId(), next.Order, pullWaypoint.value_or(0));
                reply += Trinity::StringFormat("; the guided run starts at order {}", next.Order);
            }
    }
    else
        reply += "; placed at the last cleared boss";
}

namespace
{
    /// \a leader's group members on its map, or it alone.
    std::vector<Player*> PartyOn(Player* leader)
    {
        std::vector<Player*> members{ leader };
        if (Group* group = leader->GetGroup())
        {
            members.clear();
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource(); member && member->GetMap() == leader->GetMap())
                    members.push_back(member);
        }
        return members;
    }
}

uint32 BotStageMgr::RaiseParty(std::vector<Player*> const& members)
{
    uint32 raised = 0;
    for (Player* member : members)
    {
        member->ClearResurrectRequestData();
        if (!member->IsAlive())
        {
            member->ResurrectPlayer(1.0f);
            member->SpawnCorpseBones();
            member->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
            member->SetStandState(UNIT_STAND_STATE_STAND);
            ++raised;
        }
        member->InterruptNonMeleeSpells(true);
        member->CombatStop(true);
    }
    return raised;
}

void BotStageMgr::PlaceParty(Lane const& lane, std::vector<Player*> const& members, uint32 mapId)
{
    for (Player* member : members)
    {
        // The trash died with the party beside it: its last hits and its combat go with it.
        member->CombatStop(true);
        member->SetFullHealth();
        member->SetPower(POWER_MANA, member->GetMaxPower(POWER_MANA));
        member->GetSpellHistory()->ResetAllCooldowns();
        member->GetMotionMaster()->Clear();
        member->TeleportTo(mapId, lane.ClearX, lane.ClearY, lane.ClearZ, lane.ClearO);
    }
}

bool BotStageMgr::StageAtBoss(Player* leader, uint32 target, Optional<std::pair<uint32, uint32>> data, std::string& reply) const
{
    InstanceMap* const instanceMap = leader && leader->IsInWorld() ? leader->GetMap()->ToInstanceMap() : nullptr;
    if (!instanceMap || !instanceMap->GetInstanceScript())
    {
        reply = "not in an instance with a script";
        return false;
    }
    std::vector<Player*> const members = PartyOn(leader);
    InstanceScript* const script = instanceMap->GetInstanceScript();
    // Refused before the party is touched: nothing to place it at.
    BotStageAction clear;
    if (target)
    {
        std::string why;
        if (!OpenBossesBefore(instanceMap, script, leader, target, clear.Cleared, why))
        {
            reply = why;
            return false;
        }
    }
    else if (NextBossPick const next = PickNextBoss(instanceMap, script, leader); !next.BossId)
    {
        reply = "next boss " + next.How;
        return false;
    }
    // The party a fresh pull starts with: alive, out of combat, full, its cooldowns ready. A member that died in the pull
    // the staging cuts short stands up here, and its resurrection offer goes: accepted later, it would carry the member
    // back to the spot it was cast at.
    uint32 const raised = RaiseParty(members);
    // The bosses before the target die the way a stage file's `cleared` line kills them; the instance's own progress comes
    // after them, since a script may ask for them first.
    Lane lane;
    auto const progress = [&]
    {
        if (!data)
            return;
        for (uint32 n = 1; n <= data->second; ++n)
            script->SetData(data->first, n);
        reply += Trinity::StringFormat("{}SetData({}, 1..{}); ", reply.empty() ? "" : " | ", data->first, data->second);
    };
    if (clear.Cleared.empty())
    {
        progress();
        std::string trash;
        ClearPathTrash(lane, leader, {}, trash);
        reply += trash;
    }
    else
    {
        ClearEncounters(lane, clear, leader, reply);
        progress();
    }
    if (!lane.ClearOk || !lane.ClearPlaced)
        return false;
    if (target)
    {
        NextBossPick const next = PickNextBoss(instanceMap, script, leader);
        DungeonEncounterEntry const* encounter = next.BossId ? script->GetBossDungeonEncounter(*next.BossId) : nullptr;
        if (!encounter || encounter->ID != target)
        {
            reply += Trinity::StringFormat("; the next boss is {}, not {}", encounter ? encounter->ID : 0, target);
            return false;
        }
    }
    PlaceParty(lane, members, leader->GetMapId());
    reply += Trinity::StringFormat("; {} member(s) placed at {:.1f} {:.1f} {:.1f}, {} raised, cooldowns reset", members.size(),
        lane.ClearX, lane.ClearY, lane.ClearZ, raised);
    return true;
}

bool BotStageMgr::StageAfterBoss(Player* leader, uint32 encounter, std::string& reply) const
{
    InstanceMap* const map = leader && leader->IsInWorld() ? leader->GetMap()->ToInstanceMap() : nullptr;
    InstanceScript* const script = map ? map->GetInstanceScript() : nullptr;
    if (!script)
    {
        reply = "not in an instance with a script";
        return false;
    }
    // The server's own teleport at the end of a crossing would take the member back from where it is placed.
    for (Player const* const member : PartyOn(leader))
        if (BotCrossOrders::IsCrossing(member))
        {
            reply = Trinity::StringFormat("{} is crossing a nav link: ask again when it is across", member->GetName());
            return false;
        }
    BotStageAction clear;
    std::string why;
    if (!OpenBossesBefore(map, script, leader, encounter, clear.Cleared, why))
    {
        reply = why;
        return false;
    }
    clear.Cleared.push_back(encounter);
    std::vector<Player*> const members = PartyOn(leader);
    uint32 const raised = RaiseParty(members);
    Lane lane;
    ClearEncounters(lane, clear, leader, reply, /*pathTrash=*/false);
    if (!lane.ClearOk || !lane.ClearPlaced)
        return false;

    // The route's pulls up to the boss, and the guide's order after its kill.
    uint32 killed = 0;
    if (BotGuideRoute const* const guide = GuideOf(map, leader))
    {
        uint32 const difficulty = BotDungeonRoute::RunDifficulty(map->GetChallengeModeRun() != nullptr, uint32(map->GetDifficultyID()));
        uint32 const route = BotInstanceController::RouteOfGroup(leader->GetGroup(), map->GetId(), difficulty);
        uint32 lastOrder = 0;
        for (GuideKill const& kill : GuideKills(*guide, script))
        {
            if (script->GetBossState(kill.BossId) != DONE)
                continue;
            lastOrder = std::max(lastOrder, kill.Order);
            for (uint64 const spawnId : BotPullerOrders::RoutePullSpawnsOfBoss(map->GetId(), difficulty, route, kill.Entry))
                if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawnId))
                {
                    map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
                    if (Creature* const creature = map->GetCreatureBySpawnId(spawnId); creature && creature->IsAlive())
                    {
                        // The kill is the party's: a keystone run past that boss has the enemy forces of its route.
                        creature->SetTappedBy(leader);
                        Unit::Kill(leader, creature, false);
                        ++killed;
                    }
                }
        }
        Optional<uint32> next;
        for (BotGuideStep const& step : guide->Steps)
            if (step.Order > lastOrder && (!next || step.Order < *next))
                next = step.Order;
        if (Group const* const group = leader->GetGroup(); group && next)
        {
            BotGuideWalkOrders::SetStagedGuideStart(group->GetGUID(), map->GetInstanceId(), *next, 0);
            reply += Trinity::StringFormat("; the guided run starts at order {}", *next);
        }
    }
    PlaceParty(lane, members, leader->GetMapId());
    reply += Trinity::StringFormat("; {} creature(s) of the route's pulls up to it killed; {} member(s) placed at {:.1f} {:.1f} {:.1f}, {} raised, cooldowns reset",
        killed, members.size(), lane.ClearX, lane.ClearY, lane.ClearZ, raised);
    return true;
}

bool BotStageMgr::KillSpawn(Player* leader, uint64 spawnId, std::string& reply)
{
    CreatureData const* const data = sObjectMgr->GetCreatureData(spawnId);
    if (!data || data->mapId != leader->GetMapId())
    {
        reply += Trinity::StringFormat("; spawn {} is no creature of map {}", spawnId, leader->GetMapId());
        return false;
    }
    leader->GetMap()->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
    Creature* const creature = leader->GetMap()->GetCreatureBySpawnId(spawnId);
    if (creature && creature->IsAlive())
    {
        creature->SetTappedBy(leader);
        Unit::Kill(leader, creature, false);
    }
    reply += Trinity::StringFormat("; spawn {} {}", spawnId, creature ? "dead" : "not there");
    return creature != nullptr;
}

bool BotStageMgr::ClickSpawn(Player* leader, uint64 spawnId, std::string& reply)
{
    CreatureData const* const data = sObjectMgr->GetCreatureData(spawnId);
    if (!data || data->mapId != leader->GetMapId())
    {
        reply += Trinity::StringFormat("; spawn {} is no creature of map {}", spawnId, leader->GetMapId());
        return false;
    }
    leader->GetMap()->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
    Creature* const creature = leader->GetMap()->GetCreatureBySpawnId(spawnId);
    if (!creature || !creature->IsAlive() || !creature->IsAIEnabled() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
    {
        reply += Trinity::StringFormat("; spawn {} takes no click", spawnId);
        return false;
    }
    creature->AI()->OnSpellClick(leader, true);
    bool const taken = !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    reply += Trinity::StringFormat("; {} {} (spawn {}) {}", creature->GetName(), creature->GetEntry(), spawnId, taken ? "used" : "clicked, still open");
    return taken;
}

bool BotStageMgr::StageAfterPull(Player* leader, uint32 pull, std::string& reply) const
{
    InstanceMap* const map = leader && leader->IsInWorld() ? leader->GetMap()->ToInstanceMap() : nullptr;
    InstanceScript* const script = map ? map->GetInstanceScript() : nullptr;
    BotGuideRoute const* const guide = script ? GuideOf(map, leader) : nullptr;
    if (!guide)
    {
        reply = "not in an instance with a script and a guide";
        return false;
    }
    uint32 const difficulty = BotDungeonRoute::RunDifficulty(map->GetChallengeModeRun() != nullptr, uint32(map->GetDifficultyID()));
    std::shared_ptr<BotDungeonRoute::Route const> const route = BotPullerOrders::RouteOf(map->GetId(), difficulty,
        BotInstanceController::RouteOfGroup(leader->GetGroup(), map->GetId(), difficulty));
    uint32 last = 0;
    if (route)
        for (BotDungeonRoute::Pull const& of : route->Pulls)
            if (of.Number <= pull)
                last = std::max(last, of.Number);
    if (!last)
    {
        reply = Trinity::StringFormat("the route has no pull up to number {}", pull);
        return false;
    }
    std::vector<Player*> const members = PartyOn(leader);
    uint32 const raised = RaiseParty(members);
    uint32 killed = 0;
    std::vector<Position> places;
    for (BotDungeonRoute::Pull const& of : route->Pulls)
        for (uint64 const spawnId : of.Spawns)
        {
            CreatureData const* const data = of.Number <= pull ? sObjectMgr->GetCreatureData(spawnId) : nullptr;
            if (!data)
                continue;
            if (of.Number == last)
                places.push_back(data->spawnPoint);
            map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
            if (Creature* const creature = map->GetCreatureBySpawnId(spawnId); creature && creature->IsAlive())
            {
                creature->SetTappedBy(leader);
                Unit::Kill(leader, creature, false);
                ++killed;
            }
        }
    if (places.empty())
    {
        reply = Trinity::StringFormat("pull {} of the route has no creature to stand at", last);
        return false;
    }
    auto const clearYd = [&](Position const& place)
    {
        float least = std::numeric_limits<float>::max();
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && creature->HasReactState(REACT_AGGRESSIVE)
                && BotDungeonDetail::IsFightableHostile(leader, creature))
                least = std::min(least, creature->GetExactDist(&place));
        return least;
    };
    Position const& place = *std::ranges::max_element(places, {}, clearYd);
    Lane lane;
    lane.ClearPlaced = true;
    lane.ClearX = place.GetPositionX();
    lane.ClearY = place.GetPositionY();
    lane.ClearZ = place.GetPositionZ();
    lane.ClearO = place.GetOrientation();
    std::vector<GuideKill> const kills = GuideKills(*guide, script);
    auto const next = std::ranges::find_if(kills, [&](GuideKill const& kill) { return script->GetBossState(kill.BossId) != DONE; });
    if (Group const* const group = leader->GetGroup(); group && next != kills.end())
    {
        // The order's walk is done up to the waypoint nearest to the party.
        uint32 waypoint = 0;
        if (std::vector<BotGuideStep> const* const path = guide->PathAt(next->Order))
        {
            float nearest = std::numeric_limits<float>::max();
            for (std::size_t i = 0; i < path->size(); ++i)
                if (float const yd = place.GetExactDist2d((*path)[i].WorldX, (*path)[i].WorldY); yd < nearest)
                {
                    nearest = yd;
                    waypoint = uint32(i);
                }
        }
        BotGuideWalkOrders::SetStagedGuideStart(group->GetGUID(), map->GetInstanceId(), next->Order, waypoint);
        reply = Trinity::StringFormat("the guided run starts at order {} path waypoint {}; ", next->Order, waypoint);
    }
    PlaceParty(lane, members, leader->GetMapId());
    reply += Trinity::StringFormat("{} creature(s) of the route's pulls up to {} killed; {} member(s) placed at {:.1f} {:.1f} {:.1f}, {:.1f} yd from the next creature, {} raised, cooldowns reset",
        killed, last, members.size(), lane.ClearX, lane.ClearY, lane.ClearZ, clearYd(place), raised);
    return true;
}

void BotStageMgr::Execute(BotStageAction const& action, Lane& lane)
{
    uint32 const begin = getMSTime();
    uint32 const reached = lane.ReachedMs ? lane.ReachedMs : begin;

    switch (action.Type)
    {
        case BotStageAction::Kind::Create:
        {
            uint8 const race = action.Race.value_or(uint8(sBotConfig->Test.Race));
            uint8 const charClass = action.Class.value_or(uint8(sBotConfig->Test.Class));

            BotAccountTicket cameraAccount;
            if (action.Camera)
            {
                std::string error;
                if (!ResolveCameraAccount(cameraAccount, error))
                {
                    lane.Aborted = true;
                    Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), error);
                    return;
                }
                // One character of a game account is online at a time: the client itself, or another stage's camera
                // still played as a bot, keeps this camera from logging in.
                if (WorldSession* holder = sWorld->FindSession(cameraAccount.GameAccountId))
                {
                    Player* held = holder->GetPlayer();
                    if (!holder->IsBotSession() || sBotMgr->IsSelfBotSession(holder))
                    {
                        lane.Aborted = true;
                        Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), Trinity::StringFormat(
                            "the client is logged in on the camera's game account {} ({}): quit the client before staging a camera",
                            cameraAccount.GameAccountId, held ? held->GetName() : std::string("at the character list")));
                        return;
                    }
                    if (held && !held->GetName().empty() && held->GetName() != action.Lane && !holder->IsBotLogoutRequested())
                    {
                        sBotMgr->LogoutBotByName(held->GetName(), error);
                        TC_LOG_INFO("bots", "Stage camera '{}': bot '{}' on the client's game account {} logged out (parked) for it",
                            action.Lane, held->GetName(), cameraAccount.GameAccountId);
                    }
                }
            }

            // An existing character of that name is reused only when it is a roster bot of the race and class asked
            // for; any other character is left exactly as it is, and the lane's other lines are skipped.
            if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(action.Lane))
            {
                if (!sBotPoolMgr->IsInRoster(entry->Guid))
                {
                    lane.Aborted = true;
                    Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()),
                        Trinity::StringFormat("'{}' (guid {}, account {}) is a player character, not a bot; it is not touched.", entry->Name,
                            entry->Guid.ToString(), entry->AccountId));
                    return;
                }
                if (entry->Race != race || entry->Class != charClass)
                {
                    lane.Aborted = true;
                    Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()),
                        Trinity::StringFormat("Bot '{}' already exists (guid {}) as race {} class {}, not the race {} class {} asked for; it is not touched.",
                            entry->Name, entry->Guid.ToString(), uint32(entry->Race), uint32(entry->Class), uint32(race), uint32(charClass)));
                    return;
                }
                // A finder group this stage forms cannot enter while the run of an earlier stage holds its members:
                // they leave it here, before the lane's spec and gear lines.
                for (BotStageAction const& other : _run->Plan.Actions)
                {
                    if (other.Type != BotStageAction::Kind::Group || !other.Finder
                        || std::ranges::find(other.Members, action.Lane) == other.Members.end())
                        continue;

                    std::vector<ObjectGuid> block;
                    for (std::string const& name : other.Members)
                        if (CharacterCacheEntry const* member = sCharacterCache->GetCharacterCacheByName(name); member && sBotPoolMgr->IsInRoster(member->Guid))
                            block.push_back(member->Guid);
                    if (uint32 const released = sBotLfgMgr->ReleaseStagedRun(entry->Guid, block))
                        lane.LeftRunNote = Trinity::StringFormat(" {} bots of its group left the finder run of its last stage.", released);
                }
                // The camera lives on the client's game account: a bot elsewhere is logged out (parked) and moved there.
                if (action.Camera && entry->AccountId != cameraAccount.GameAccountId)
                {
                    lane.CameraMoving = entry->Guid;
                    lane.CameraFromAccount = entry->AccountId;
                    lane.CameraToAccount = cameraAccount.GameAccountId;
                    if (WorldSession* session = sBotMgr->GetBotSession(entry->Guid))
                    {
                        if (!session->IsBotLogoutRequested())
                        {
                            std::string error;
                            sBotMgr->LogoutBotByName(entry->Name, error);
                        }
                    }
                    else if (Player* online = ObjectAccessor::FindConnectedPlayer(entry->Guid))
                    {
                        lane.CameraMoving.Clear();
                        lane.Aborted = true;
                        Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), Trinity::StringFormat(
                            "camera '{}' is online on a client's session (account {}); it is not moved", online->GetName(), entry->AccountId));
                    }
                    lane.WaitingOn = "the camera's logout before its account move";
                    return;
                }
                sBotPoolMgr->SetBotStaged(entry->Guid, true);
                sBotLfgMgr->OnBotStaged(entry->Guid);
                HoldLaneGoal(_run->Plan, _run->HeldGoals, action.Lane);
                Report(action, Result::Exists, getMSTimeDiff(reached, getMSTime()),
                    Trinity::StringFormat("Bot '{}' already exists (guid {}, race {}, class {}), mode staged.{}", entry->Name,
                        entry->Guid.ToString(), uint32(entry->Race), uint32(entry->Class), lane.LeftRunNote));
                return;
            }

            // The game account is found or made off the world thread (`BotMgr::RequestBotAccount`, one allocation in flight
            // at a time across every creation path); the character row follows once it resolves (`RunLane`).
            if (action.Camera)
                lane.Account = std::make_shared<BotAccountTicket>(cameraAccount);
            else
                lane.Account = sBotMgr->RequestBotAccount("gm");
            lane.Creating = true;
            lane.WaitingOn = "the bot game account";
            return;
        }
        case BotStageAction::Kind::Login:
        {
            // The pool logs a staged bot in by itself; a login it already started is this line's login.
            ObjectGuid const guid = LaneGuid(action.Lane);
            if (!guid.IsEmpty())
                if (WorldSession* session = sBotMgr->GetBotSession(guid))
                {
                    Report(action, Result::Exists, getMSTimeDiff(reached, getMSTime()),
                        Trinity::StringFormat("Bot '{}' is {}.", action.Lane, session->GetPlayer() ? "online" : "logging in"));
                    return;
                }
            break;
        }
        case BotStageAction::Kind::Commands:
        {
            std::string replies;
            bool ok = true;
            for (std::string const& command : action.Commands)
            {
                std::string const reply = RunCommand(command, ok);
                replies += (replies.empty() ? "" : " / ") + reply;
                if (!ok)
                    break;
            }
            Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), replies);
            return;
        }
        case BotStageAction::Kind::Talents:
        {
            ObjectGuid const guid = LaneGuid(action.Lane);
            std::string error;
            if (!sBotTalentMgr->SetExportOverride(guid, action.Talents, action.Spec, error))
            {
                Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), "the talent string does not decode: " + error);
                return;
            }
            lane.Talenting = true;
            return;
        }
        case BotStageAction::Kind::Gear:
        {
            Player* bot = ObjectAccessor::FindConnectedPlayerByName(action.Lane);
            std::string reply = Trinity::StringFormat("Bot '{}' is not online.", action.Lane);
            bool const ok = bot && ApplyGear(bot, action, reply);
            Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), reply);
            return;
        }
        case BotStageAction::Kind::State:
        {
            Player* bot = ObjectAccessor::FindConnectedPlayerByName(action.Lane);
            std::string reply = Trinity::StringFormat("Bot '{}' is not online.", action.Lane);
            bool const ok = bot && ApplyState(bot, action, reply);
            Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), reply);
            return;
        }
        case BotStageAction::Kind::Group:
        {
            // Only roster bots are invited: a member whose create refused a player character is not one.
            for (std::string const& member : action.Members)
                if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(member); !entry || !sBotPoolMgr->IsInRoster(entry->Guid))
                {
                    Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), Trinity::StringFormat("'{}' is not a bot; no member is invited", member));
                    return;
                }
            std::string cameraNote;
            if (!action.CameraName.empty())
                if (Player* camera = ObjectAccessor::FindConnectedPlayerByName(action.CameraName))
                {
                    // A party of one is the camera alone: the group of an earlier run (its finder party) is left, which
                    // also takes the camera out of that dungeon (LFGGroupScript::OnRemoveMember).
                    bool const leftGroup = action.Members.size() == 1 && camera->GetGroup();
                    if (leftGroup)
                        camera->RemoveFromGroup(GROUP_REMOVEMETHOD_LEAVE);
                    // `LFGMgr::JoinLfg` and the finder entry refuse a member with either aura; the camera is the client's
                    // character for the run and enters with the group.
                    bool const deserter = camera->HasAura(lfg::LFG_SPELL_DUNGEON_DESERTER);
                    bool const cooldown = camera->HasAura(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
                    camera->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_DESERTER);
                    camera->RemoveAurasDueToSpell(lfg::LFG_SPELL_DUNGEON_COOLDOWN);
                    _cameras[camera->GetGUID()] = CameraHandover{ camera->GetName(), action.CameraSelf, 0 };
                    _cameraGuid.store(action.CameraSelf ? camera->GetGUID().GetCounter() : 0, std::memory_order_relaxed);
                    cameraNote = Trinity::StringFormat("; camera '{}' on game account {}{}{}", camera->GetName(), camera->GetSession()->GetAccountId(),
                        deserter ? ", deserter cleared" : "", cooldown ? ", dungeon cooldown cleared" : "");
                    if (leftGroup)
                        cameraNote += ", left the group of its last run";
                }
            bool ok = false;
            std::string reply;
            ApplyGroup(action, ok, reply);
            reply += cameraNote;
            if (ok && action.Finder)
            {
                uint32 const blockEndMs = getMSTime();
                std::string entry = "finder entry refused: the leader is not online";
                Player* leader = ObjectAccessor::FindConnectedPlayerByName(action.Members.front());
                ok = leader && sBotLfgMgr->EnterStagedGroup(leader, action.FinderDungeon, blockEndMs, entry);
                reply += "; " + entry;
            }
            if (ok && action.Travel)
            {
                Player* leader = ObjectAccessor::FindConnectedPlayerByName(action.Members.front());
                std::string walkIn = "walk-in refused: the leader is not online";
                ok = leader && sBotDungeonMgr->StartWalkIn(leader, action.InstanceMap, action.InstanceDifficulty, walkIn);
                reply += "; " + walkIn;
            }
            if (ok && (action.Instance || !action.Cleared.empty()))
            {
                Player* leader = ObjectAccessor::FindConnectedPlayerByName(action.Members.front());
                Group* group = leader ? leader->GetGroup() : nullptr;
                lane.ClearReply = reply;
                lane.ClearOk = true;
                lane.ClearSinceMs = getMSTime();
                lane.ClearPlaced = false;
                lane.ClearMap = action.InstanceMap;
                if (action.Instance)
                {
                    MapEntry const* mapEntry = sMapStore.LookupEntry(action.InstanceMap);
                    WorldSafeLocsEntry const* entrance = sObjectMgr->GetMapEntranceTrigger(action.InstanceMap);
                    if (!leader || !group || !mapEntry || !entrance)
                    {
                        Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), reply + Trinity::StringFormat("; instance {} has no map entrance (areatrigger_teleport, "
                            "areatrigger_map_entrance) or the leader leads no group", action.InstanceMap));
                        return;
                    }
                    if (mapEntry->IsRaid())
                        group->SetRaidDifficultyID(Difficulty(action.InstanceDifficulty));
                    else
                        group->SetDungeonDifficultyID(Difficulty(action.InstanceDifficulty));
                    // The end of a flight path takes the member to its last node: the flight ends first, and the lane sends the leader on after it.
                    if (leader->IsInFlight())
                        leader->FinishTaxiFlight();
                    else
                        leader->TeleportTo(entrance->Loc);
                    lane.ClearReply += Trinity::StringFormat("; difficulty {}, leader sent to the entrance of map {} ({:.1f} {:.1f} {:.1f})", uint32(action.InstanceDifficulty),
                        action.InstanceMap, entrance->Loc.GetPositionX(), entrance->Loc.GetPositionY(), entrance->Loc.GetPositionZ());
                    lane.ClearStage = 1;
                }
                else
                    lane.ClearStage = 2;
                lane.Clearing = true;
                return;
            }
            // A finder entry ends before the members land in the instance: the camera's client takes the character only
            // once it stands there, as a member that logs out before it entered loses its seat.
            if (ok && action.Finder && !action.CameraName.empty())
            {
                lane.ClearReply = reply;
                lane.ClearSinceMs = getMSTime();
                lane.CameraEntering = true;
                return;
            }
            Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), reply);
            return;
        }
        default:
            break;
    }

    bool ok = false;
    std::string const reply = RunCommand(action.Command, ok);
    Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), reply);
}

void BotStageMgr::Report(BotStageAction const& action, Result result, uint32 ms, std::string const& reply)
{
    switch (result)
    {
        case Result::Ok:
        case Result::Exists:  ++_run->Ok; break;
        case Result::Fail:    ++_run->Failed; break;
        case Result::Refused: ++_run->Refused; break;
        case Result::Timeout: ++_run->TimedOut; break;
    }
    ++_run->Done;

    if (_run->Out)
    {
        _run->Out << 'L' << (action.Loc.empty() ? std::to_string(action.LineNo) : action.Loc) << ' ' << ResultName(uint8(result)) << ' ' << ms << ' ' << action.Text << " | " << reply << '\n';
        _run->Out.flush();
    }
    if (result != Result::Ok && result != Result::Exists)
        TC_LOG_INFO("bots", "Stage '{}' L{} {}: {} | {}", _run->Plan.File, action.Loc.empty() ? std::to_string(action.LineNo) : action.Loc, ResultName(uint8(result)), action.Text, reply);
}

std::string BotStageMgr::Summary(BotStageBot const& planned) const
{
    std::string const origin = _run->CreatedBots.contains(planned.Name) ? "created" : "reused";
    Player* bot = ObjectAccessor::FindConnectedPlayerByName(planned.Name);
    if (!bot)
        return Trinity::StringFormat("{}: {}, offline", planned.Name, origin);

    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));
    std::string text = Trinity::StringFormat("{}: {}, {}, level {}, {}", planned.Name, origin, planned.Faction, uint32(bot->GetLevel()),
        spec ? std::string(spec->Name[LOCALE_enUS]) : std::string("no spec"));
    if (!planned.Talents.empty())
    {
        uint32 have = 0, want = 0;
        sBotTalentMgr->IsOverrideApplied(bot, planned.Talents, have, want);
        text += Trinity::StringFormat(", talents {}/{}", have, want);
    }
    else
        text += sBotTalentMgr->HasPendingChange(bot) ? ", talent build pending" : ", talent build applied";
    uint32 worn = 0, ilvlSum = 0;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        if (slot != EQUIPMENT_SLOT_BODY && slot != EQUIPMENT_SLOT_TABARD)
            if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                ++worn;
                ilvlSum += item->GetItemLevel(bot);
            }
    text += Trinity::StringFormat(", gear {}/{} ilvl {:.1f} (equipped average {:.1f})", worn, planned.GearSlots ? planned.GearSlots : worn,
        worn ? float(ilvlSum) / worn : 0.0f, bot->GetAverageItemLevel());
    if (planned.QuestsRewarded || planned.QuestsHeld)
        text += Trinity::StringFormat(", quests {} rewarded {} held", planned.QuestsRewarded, planned.QuestsHeld);
    if (!planned.At.empty())
        text += Trinity::StringFormat(", at {} (map {} {:.1f} {:.1f} {:.1f})", planned.At, bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    if (Group* group = bot->GetGroup())
        text += Trinity::StringFormat(", {} of {}", group->isRaidGroup() ? "raid" : "party", group->GetMembersCount());
    text += Trinity::StringFormat(", goal {}", GetBotGoalName(sBotMgr->GetBotGoal(bot)));
    return text;
}

bool BotStageMgr::ResolveCameraAccount(BotAccountTicket& ticket, std::string& error) const
{
    std::string email = sBotConfig->Stage.CameraAccount;
    Utf8ToUpperOnlyLatin(email);
    if (email.empty())
    {
        error = "the camera needs the client's game account: Bot.Stage.CameraAccount is empty";
        return false;
    }
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_BNET_ACCOUNT_ID_BY_EMAIL);
    stmt->setString(0, email);
    PreparedQueryResult bnet = LoginDatabase.Query(stmt);
    if (!bnet)
    {
        error = Trinity::StringFormat("the camera needs the client's game account: no battle.net account '{}' (Bot.Stage.CameraAccount)", email);
        return false;
    }
    uint32 const bnetId = (*bnet)[0].GetUInt32();
    QueryResult game = LoginDatabase.PQuery("SELECT id, username FROM account WHERE battlenet_account = {} ORDER BY id LIMIT 1", bnetId);
    if (!game)
    {
        error = Trinity::StringFormat("the camera needs the client's game account: battle.net account '{}' has no game account", email);
        return false;
    }
    ticket.Done = true;
    ticket.Email = email;
    ticket.BnetAccountId = bnetId;
    ticket.GameAccountId = (*game)[0].GetUInt32();
    ticket.GameAccountName = (*game)[1].GetString();
    ticket.By = "stage_camera";
    return true;
}

void BotStageMgr::MoveCameraCharacter(ObjectGuid guid, uint32 fromAccount, uint32 toAccount) const
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_ACCOUNT_BY_GUID);
    stmt->setUInt32(0, toAccount);
    stmt->setUInt64(1, guid.GetCounter());
    CharacterDatabase.DirectExecute(stmt);
    sWorld->UpdateRealmCharCount(fromAccount);
    sWorld->UpdateRealmCharCount(toAccount);
    sCharacterCache->UpdateCharacterAccountId(guid, toAccount);
    sBotPoolMgr->RegisterBot(guid, toAccount, true);
    TC_LOG_INFO("bots", "Stage camera {}: moved from game account {} to the client's game account {}", guid.ToString(), fromAccount, toAccount);
}

bool BotStageMgr::StepCameraEntry(Lane& lane, BotStageAction const& action, uint32 nowMs)
{
    Player* camera = ObjectAccessor::FindConnectedPlayerByName(action.CameraName);
    if (camera && camera->IsInWorld() && camera->GetMap()->IsDungeon() && camera->GetTeleportState() == TeleportState::NotTeleporting)
    {
        Report(action, Result::Ok, getMSTimeDiff(lane.ReachedMs, nowMs), lane.ClearReply + Trinity::StringFormat(
            "; camera '{}' on map {} instance {}", camera->GetName(), camera->GetMapId(), camera->GetInstanceId()));
        return true;
    }
    lane.WaitingOn = Trinity::StringFormat("camera '{}' on the instance map", action.CameraName);
    if (!lane.WaitSinceMs)
        lane.WaitSinceMs = nowMs;
    if (getMSTimeDiff(lane.WaitSinceMs, nowMs) < _waitTimeoutMs)
        return false;
    Report(action, Result::Timeout, getMSTimeDiff(lane.ReachedMs, nowMs), lane.ClearReply + Trinity::StringFormat("; waited {} s on {}",
        _waitTimeoutMs / IN_MILLISECONDS, lane.WaitingOn));
    return true;
}

std::size_t BotStageMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = _cameras.count(guid);
    return 0;
}

void BotStageMgr::UpdateCameras()
{
    uint32 const now = getMSTime();
    for (auto itr = _cameras.begin(); itr != _cameras.end();)
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(itr->first);
        WorldSession* session = player ? player->GetSession() : nullptr;
        // Still the bot's, or not online: the client has not taken it yet.
        if (!session || session->IsBotSession() || !player->IsInWorld() || player->GetTeleportState() != TeleportState::NotTeleporting)
        {
            itr->second.SeenMs = 0;
            ++itr;
            continue;
        }
        if (!itr->second.SeenMs)
        {
            itr->second.SeenMs = now;
            TC_LOG_INFO("bots", "Stage camera '{}': the client's session (game account {}) has the character in the world, map {} instance {}, group {}{}",
                player->GetName(), session->GetAccountId(), player->GetMapId(), player->GetInstanceId(),
                player->GetGroup() ? player->GetGroup()->GetGUID().ToString() : std::string("none"),
                player->GetGroup() ? Trinity::StringFormat(" ({} members)", player->GetGroup()->GetMembersCount()) : std::string());
        }
        // The client finishes its loading screen before the server takes its movement.
        if (getMSTimeDiff(itr->second.SeenMs, now) < CAMERA_SELF_DELAY_MS)
        {
            ++itr;
            continue;
        }
        if (itr->second.Self)
        {
            std::string error;
            if (sBotMgr->EnableSelfBot(player, error))
                TC_LOG_INFO("bots", "Stage camera '{}': self-bot on", player->GetName());
            else
                TC_LOG_INFO("bots", "Stage camera '{}': self-bot not turned on: {}", player->GetName(), error);
        }
        itr = _cameras.erase(itr);
        _camerasTakenMs = now;
    }
}

void BotStageMgr::Finish()
{
    std::string const done = Trinity::StringFormat("Stage '{}' done: {} lines, {} ok, {} failed, {} refused, {} timed out, {} ms",
        _run->Plan.File, _run->Total, _run->Ok, _run->Failed, _run->Refused, _run->TimedOut, getMSTimeDiff(_run->StartMs, getMSTime()));

    // The `.out` is complete and closed before Bots.log says the run is done: a reader waiting on the done line
    // reads the whole file.
    if (_run->Out)
    {
        for (BotStageBot const& bot : _run->Plan.Bots)
            _run->Out << Summary(bot) << '\n';
        _run->Out << done << '\n';
        _run->Out.close();
    }

    TC_LOG_INFO("bots", "Stage '{}' world thread: the runner's longest update {} ms, its longest line {} ms (L{} {})", _run->Plan.File,
        _run->MaxTickMs, _run->MaxLineMs, _run->MaxLine, _run->MaxLineText);
    TC_LOG_INFO("bots", "{}", done);
    if (!_run->StartupHash.empty())
    {
        std::string escaped = _run->Plan.File;
        CharacterDatabase.EscapeString(escaped);
        CharacterDatabase.DirectExecute(Trinity::StringFormat("REPLACE INTO bot_stage_startup (file, content_hash, done_at) VALUES ('{}', '{}', NOW())", escaped, _run->StartupHash).c_str());
    }
    _run.reset();
}

std::vector<std::string> BotStageMgr::Status() const
{
    std::vector<std::string> lines;
    if (!_run)
    {
        lines.emplace_back("No stage run.");
        return lines;
    }

    uint32 const now = getMSTime();
    lines.push_back(Trinity::StringFormat("Stage '{}': {}/{} lines done ({} ok, {} failed, {} refused, {} timed out), segment {}/{}, {} ms",
        _run->Plan.File, _run->Done, _run->Total, _run->Ok, _run->Failed, _run->Refused, _run->TimedOut,
        _run->Segment + 1, _run->Segments.size(), getMSTimeDiff(_run->StartMs, now)));

    if (_run->Segment >= _run->Segments.size())
        return lines;

    Segment const& segment = _run->Segments[_run->Segment];
    for (Lane const& lane : segment.Lanes)
    {
        if (lane.Next >= lane.Actions.size())
            continue;
        BotStageAction const& action = _run->Plan.Actions[lane.Actions[lane.Next]];
        if (lane.WaitingOn.empty())
            lines.push_back(Trinity::StringFormat("  {}: L{} {} ({}/{}), next", lane.Name, action.LineNo, action.Verb, lane.Next, lane.Actions.size()));
        else
            lines.push_back(Trinity::StringFormat("  {}: L{} {} ({}/{}), waiting on {} for {} ms", lane.Name, action.LineNo, action.Verb,
                lane.Next, lane.Actions.size(), lane.WaitingOn, lane.WaitSinceMs ? getMSTimeDiff(lane.WaitSinceMs, now) : 0));
    }
    if (segment.Barrier)
        lines.push_back(Trinity::StringFormat("  then the barrier L{}: {}", _run->Plan.Actions[*segment.Barrier].LineNo,
            _run->Plan.Actions[*segment.Barrier].Text));
    return lines;
}
