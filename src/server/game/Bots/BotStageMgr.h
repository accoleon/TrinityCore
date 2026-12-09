#ifndef TRINITYCORE_BOT_STAGE_MGR_H
#define TRINITYCORE_BOT_STAGE_MGR_H

#include "BotMgr.h"
#include "Define.h"
#include "Optional.h"
#include "ObjectGuid.h"
#include <fstream>
#include <memory>
#include <string>
#include <vector>

/// One action of a stage plan: one `.bots` command, a stage `create`, or a line the parser refused.
/// A front end (the `.bots`-line parser below, or a structured stage-file compiler) produces these;
/// the executor only reads them.
struct BotStageAction
{
    enum class Kind : uint8
    {
        Command,    // run through a console handler (`CliHandler`)
        Create,     // the asynchronous create (`BotMgr::BeginBotCreation`), mode staged
        Login,      // `.bots login`: an already online or logging-in bot is reported `exists`
        Refused     // not runnable; reported at start with `Reason`
    };

    Kind Type = Kind::Command;
    /// The source line number (1-based) and its text, as reported in the `.out`.
    uint32 LineNo = 0;
    std::string Text;
    /// The command without its leading `.`, as the console reads it.
    std::string Command;
    /// The `.bots` verb (`give`, `spec`, ...).
    std::string Verb;
    /// The lane: the normalized bot name the line acts on. Empty = a barrier.
    std::string Lane;
    /// Refused: why.
    std::string Reason;
    /// Create: the new bot's race, class and gender (each optional, the `.bots create` defaults apply).
    Optional<uint8> Race;
    Optional<uint8> Class;
    Optional<uint8> Gender;
};

/// A parsed stage file: its actions in file order. Lanes and barriers are read off `Lane`.
struct BotStagePlan
{
    std::string File;
    std::vector<BotStageAction> Actions;
};

/// The stage-file runner: a file of `.bots` command lines run asynchronously on the world update,
/// one lane per bot (file order within a lane, lanes concurrent), a line without a bot a barrier.
class TC_GAME_API BotStageMgr
{
public:
    static BotStageMgr* instance();

    /// Reads the `Bot.Stage.*` keys; a `Bot.Stage.File` is started on the first `Update`.
    void Load();
    /// World thread, from `BotMgr::Update`.
    void Update(uint32 diff);

    /// `.bots stage <file>`: parse the file and start the run. False with `error` when a run is going,
    /// the name is refused or the file cannot be read; `started` is the one-line start reply.
    bool Start(std::string const& file, std::string& error, std::string& started);
    bool IsRunning() const { return _run != nullptr; }
    /// `.bots stage status`: one line per entry.
    std::vector<std::string> Status() const;

    /// The `.bots`-line front end: one action per non-comment, non-blank line.
    static BotStagePlan ParseBotsLines(std::string const& file, std::vector<std::pair<uint32, std::string>> const& lines);

private:
    struct Lane
    {
        std::string Name;
        std::vector<size_t> Actions;    // indices into the plan, file order
        size_t Next = 0;
        bool Creating = false;
        BotCharacterCreation Creation;
        uint32 ReachedMs = 0;           // when the lane reached its current line (0 = not yet)
        uint32 WaitSinceMs = 0;         // 0 = not waiting
        std::string WaitingOn;
    };

    /// The lanes between two barriers, then the barrier (if any) that closes them.
    struct Segment
    {
        std::vector<Lane> Lanes;
        Optional<size_t> Barrier;
    };

    struct Run
    {
        BotStagePlan Plan;
        std::vector<Segment> Segments;
        size_t Segment = 0;
        size_t LaneCount = 0;
        size_t Total = 0;
        size_t Done = 0;
        size_t Ok = 0, Failed = 0, Refused = 0, TimedOut = 0;
        uint32 StartMs = 0;
        std::ofstream Out;
    };

    enum class Result : uint8 { Ok, Fail, Refused, Timeout, Exists };

    bool RunLane(Lane& lane, uint32 nowMs);
    void Execute(BotStageAction const& action, Lane& lane);
    void Report(BotStageAction const& action, Result result, uint32 ms, std::string const& reply);
    /// Whether the bot of `lane` may run `action` now; `why` names what it waits on.
    bool IsLaneReady(Lane const& lane, BotStageAction const& action, std::string& why) const;
    void Finish();

    std::string _dir = "/stage";
    std::string _startupFile;
    uint32 _waitTimeoutMs = 120000;
    std::unique_ptr<Run> _run;
};

#define sBotStageMgr BotStageMgr::instance()

#endif // TRINITYCORE_BOT_STAGE_MGR_H
