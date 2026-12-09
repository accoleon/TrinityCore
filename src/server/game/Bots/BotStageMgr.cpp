#include "BotStageMgr.h"
#include "BotPoolMgr.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "Config.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "StringConvert.h"
#include "Timer.h"
#include "Util.h"
#include "WorldSession.h"
#include <cctype>
#include <filesystem>
#include <set>

namespace
{
    /// The per-tick budget: lines run in one world update, and the wall time after which no further
    /// line starts in that update.
    constexpr uint32 MAX_LINES_PER_TICK = 64;
    constexpr uint32 MAX_MS_PER_TICK = 10;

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
    _dir = sConfigMgr->GetStringDefault("Bot.Stage.Dir", "/stage");
    _startupFile = sConfigMgr->GetStringDefault("Bot.Stage.File", "");
    _waitTimeoutMs = uint32(std::max<int32>(1, sConfigMgr->GetIntDefault("Bot.Stage.WaitTimeout", 120))) * IN_MILLISECONDS;
    TC_LOG_INFO("bots", "Stage: files from '{}', startup file '{}', lane wait timeout {} s", _dir, _startupFile, _waitTimeoutMs / IN_MILLISECONDS);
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

bool BotStageMgr::Start(std::string const& file, std::string& error, std::string& started)
{
    if (_run)
    {
        error = Trinity::StringFormat("Stage '{}' is running ({}/{} lines); one run at a time.", _run->Plan.File, _run->Done, _run->Total);
        return false;
    }

    if (file.empty() || file.find('/') != std::string::npos || file.find('\\') != std::string::npos || file.find("..") != std::string::npos)
    {
        error = Trinity::StringFormat("Stage file '{}' refused: a bare file name in {} (no '/', '\\' or '..').", file, _dir);
        return false;
    }

    std::filesystem::path const path = std::filesystem::path(_dir) / file;
    std::ifstream in(path);
    if (!in)
    {
        error = Trinity::StringFormat("Stage file '{}' cannot be read.", path.string());
        return false;
    }

    std::vector<std::pair<uint32, std::string>> lines;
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

    std::unique_ptr<Run> run = std::make_unique<Run>();
    run->Plan = ParseBotsLines(file, lines);
    run->Total = run->Plan.Actions.size();
    run->StartMs = getMSTime();

    // Lanes between barriers form a segment; the barrier closing it runs once every lane of it is done.
    std::set<std::string> laneNames;
    run->Segments.emplace_back();
    for (size_t i = 0; i < run->Plan.Actions.size(); ++i)
    {
        BotStageAction const& action = run->Plan.Actions[i];
        if (action.Type == BotStageAction::Kind::Refused)
            continue;
        if (action.Lane.empty())
        {
            run->Segments.back().Barrier = i;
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
    if (!_startupFile.empty())
    {
        std::string const file = std::move(_startupFile);
        _startupFile.clear();
        std::string error, started;
        if (!Start(file, error, started))
            TC_LOG_ERROR("bots", "Stage '{}' (Bot.Stage.File) not started: {}", file, error);
    }

    if (!_run)
        return;

    _tickLines = 0;
    _tickStartMs = getMSTime();
    uint32 const now = _tickStartMs;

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
            return;

        if (segment.Barrier)
        {
            BotStageAction const& barrier = _run->Plan.Actions[*segment.Barrier];
            Lane none;
            Execute(barrier, none);
            ++_tickLines;
        }
        ++_run->Segment;
    }

    Finish();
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

        if (lane.Creating)
        {
            if (!BotMgr::CharacterCreationCommitted(lane.Creation))
            {
                lane.WaitingOn = "the character commit";
                return false;
            }

            sBotMgr->FinishCharacterCreation(lane.Creation);
            lane.Creating = false;
            lane.WaitingOn.clear();
            if (!lane.Creation.Ready)
                Report(action, Result::Fail, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                    lane.Creation.Error.empty() ? "the character was not committed" : lane.Creation.Error);
            else
            {
                sBotPoolMgr->RegisterBot(lane.Creation.Guid, lane.Creation.GameAccountId);
                sBotPoolMgr->SetBotStaged(lane.Creation.Guid, true);
                Report(action, Result::Ok, getMSTimeDiff(lane.ReachedMs, getMSTime()),
                    Trinity::StringFormat("Created bot '{}' (guid {}) on game account {}, mode staged.", lane.Creation.Name,
                        lane.Creation.Guid.ToString(), lane.Creation.GameAccountName));
            }
            lane.Creation = BotCharacterCreation();
            lane.ReachedMs = 0;
            ++lane.Next;
            continue;
        }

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

        lane.WaitSinceMs = 0;
        lane.WaitingOn.clear();
        Execute(action, lane);
        ++_tickLines;
        if (!lane.Creating)
        {
            lane.ReachedMs = 0;
            ++lane.Next;
        }
    }
    return true;
}

bool BotStageMgr::IsLaneReady(Lane const& lane, BotStageAction const& action, std::string& why) const
{
    if (action.Type == BotStageAction::Kind::Create || action.Type == BotStageAction::Kind::Login)
        return true;

    ObjectGuid const guid = LaneGuid(lane.Name);
    if (guid.IsEmpty())
        return true;                        // the command reports the missing character

    WorldSession* session = sBotMgr->GetBotSession(guid);
    if (!session)
        return true;                        // parked: an offline verb runs, an online one reports "not online"

    Player* bot = session->GetPlayer();
    if (!bot || session->PlayerLoading())
    {
        why = "the login";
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

    // `Player::CanEquipItem`'s in-game refusals (its `not_loading` block): a `give` with an equip slot
    // waits them out instead of failing with the inventory result.
    if (action.Verb == "give")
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
    }

    return true;
}

void BotStageMgr::Execute(BotStageAction const& action, Lane& lane)
{
    uint32 const begin = getMSTime();
    uint32 const reached = lane.ReachedMs ? lane.ReachedMs : begin;

    if (action.Type == BotStageAction::Kind::Create)
    {
        uint8 const race = action.Race.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN)));
        uint8 const charClass = action.Class.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Class", CLASS_WARRIOR)));
        uint8 const gender = action.Gender.value_or(uint8(sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE)));

        // An existing character of that name is reused before any account is touched (`BotMgr::CreateBot`'s order).
        if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(action.Lane))
        {
            sBotPoolMgr->RegisterBot(entry->Guid, entry->AccountId);
            sBotPoolMgr->SetBotStaged(entry->Guid, true);
            Report(action, Result::Exists, getMSTimeDiff(reached, getMSTime()),
                Trinity::StringFormat("Bot '{}' already exists (guid {}, race {}, class {}), mode staged.", entry->Name,
                    entry->Guid.ToString(), uint32(entry->Race), uint32(entry->Class)));
            return;
        }

        lane.Creation = sBotMgr->BeginBotCreation(action.Lane, race, charClass, gender,
            sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false), "gm");
        if (!lane.Creation.Error.empty())
        {
            Report(action, Result::Fail, getMSTimeDiff(reached, getMSTime()), lane.Creation.Error);
            lane.Creation = BotCharacterCreation();
            return;
        }
        if (lane.Creation.Ready)
        {
            sBotPoolMgr->RegisterBot(lane.Creation.Guid, lane.Creation.GameAccountId);
            sBotPoolMgr->SetBotStaged(lane.Creation.Guid, true);
            Report(action, Result::Exists, getMSTimeDiff(reached, getMSTime()),
                Trinity::StringFormat("Bot '{}' already exists (guid {}), mode staged.", lane.Creation.Name, lane.Creation.Guid.ToString()));
            lane.Creation = BotCharacterCreation();
            return;
        }
        lane.Creating = true;
        lane.WaitingOn = "the character commit";
        return;
    }

    if (action.Type == BotStageAction::Kind::Login)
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
    }

    std::string reply;
    CliHandler handler(&reply, &AppendReply);
    handler.ParseCommands(action.Command);
    bool const ok = !handler.HasSentErrorMessage();
    Report(action, ok ? Result::Ok : Result::Fail, getMSTimeDiff(reached, getMSTime()), OneLine(reply));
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
        _run->Out << 'L' << action.LineNo << ' ' << ResultName(uint8(result)) << ' ' << ms << ' ' << action.Text << " | " << reply << '\n';
        _run->Out.flush();
    }
    if (result != Result::Ok && result != Result::Exists)
        TC_LOG_INFO("bots", "Stage '{}' L{} {}: {} | {}", _run->Plan.File, action.LineNo, ResultName(uint8(result)), action.Text, reply);
}

void BotStageMgr::Finish()
{
    std::string const done = Trinity::StringFormat("Stage '{}' done: {} lines, {} ok, {} failed, {} refused, {} timed out, {} ms",
        _run->Plan.File, _run->Total, _run->Ok, _run->Failed, _run->Refused, _run->TimedOut, getMSTimeDiff(_run->StartMs, getMSTime()));
    TC_LOG_INFO("bots", "{}", done);
    if (_run->Out)
    {
        _run->Out << done << '\n';
        _run->Out.close();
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
