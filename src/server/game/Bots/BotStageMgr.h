#ifndef TRINITYCORE_BOT_STAGE_MGR_H
#define TRINITYCORE_BOT_STAGE_MGR_H

#include "BotMgr.h"
#include "Define.h"
#include "Optional.h"
#include "ObjectGuid.h"
#include <atomic>
#include <array>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

struct Position;

/// One SimulationCraft slot line of a stage file's `gear` set.
struct BotStageGearSlot
{
    uint8 Slot = 0;
    uint32 ItemId = 0;
    std::vector<int32> BonusListIDs;    // sorted, unique
    uint32 Enchant = 0;
    std::vector<uint32> Gems;
    std::vector<uint32> CraftedStats;
    uint32 CraftingQuality = 0;
    uint8 Context = 0;
};

/// One line of a stage file's `bags` block: a bag container (`bag1=` ... `bag5=`, `IsContainer`) or an item in the
/// backpack (bag 0, slot 0 = `INVENTORY_SLOT_ITEM_START`) or in an equipped bag (1-4, and 5 the reagent bag).
struct BotStageBagItem
{
    uint8 Bag = 0;
    uint8 Slot = 0;
    bool IsContainer = false;
    uint32 ItemId = 0;
    uint32 Count = 1;
    std::vector<int32> BonusListIDs;    // sorted, unique
    uint32 Enchant = 0;
    std::vector<uint32> Gems;
};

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
        Refused,    // not runnable; reported at start with `Reason`
        Commands,   // several console commands in order (`Commands`), the first failure fails the action; verb `route`
                    // is a bot's goal and then its guide stage, with no bot update between them
        Talents,    // the export-string override, then a wait until `BotTalentMgr::UpdateBot` applied it
        Gear,       // the equipped set is exactly `Gear`; unlisted equipment slots are emptied
        Group,      // a party or raid of `Members` (the first leads), run as a barrier
        State       // a saved character's state applied on the bot (`Verb`: rewarded, spells, skills, reputation,
                    // currency, bags, money, facing)
    };

    Kind Type = Kind::Command;
    /// Whether the action sets its bot's goal: a `goal` line, or a stage file's goal and route in one action.
    bool SetsGoal() const
    {
        return (Type == Kind::Command && Verb == "goal") || (Type == Kind::Commands && Verb == "route");
    }
    /// The source line number (1-based) and its text, as reported in the `.out`.
    uint32 LineNo = 0;
    /// An included file's line, `<file>:<line>` (empty for the top file's own lines, reported by `LineNo`).
    std::string Loc;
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
    /// Commands: the console lines (without the leading `.`).
    std::vector<std::string> Commands;
    /// Talents: the export string and the spec it is decoded for.
    std::string Talents;
    uint32 Spec = 0;
    /// Gear: the slots.
    std::vector<BotStageGearSlot> Gear;
    /// Group: a raid (else a party), leader first.
    bool Raid = false;
    std::vector<std::string> Members;
    /// Group: `finder [<dungeonId>]` - the formed group enters that finder dungeon at once
    /// (`BotLfgMgr::EnterStagedGroup`); 0 = the configured one.
    bool Finder = false;
    uint32 FinderDungeon = 0;
    /// Group: `instance <mapId> <difficulty>` - the group's difficulty is set and its members enter the map at its
    /// entrance (the alternative to `finder`).
    bool Instance = false;
    /// Group: `travel <mapId> <difficulty>` - the leader sets the difficulty through the client's handler and the
    /// members travel to the map's entrance and walk in (`BotWalkInOrders::StartWalkIn`); InstanceMap/InstanceDifficulty
    /// carry the map and the difficulty.
    bool Travel = false;
    uint32 InstanceMap = 0;
    uint8 InstanceDifficulty = 0;
    /// Group: `cleared <DungeonEncounter id>[,...]` - those bosses are done once the group is on the instance map; with a keystone of the map
    /// on a member, once the keystone run's clock runs.
    std::vector<uint32> Cleared;
    /// Group: `pulls_done <n>` - the pulls of its keystone route up to number n are dead once the keystone run's clock runs (0: none),
    /// after the bosses of `cleared`.
    uint32 PullsDone = 0;
    /// Group: `used <spawn id> ...` - with `pulls_done`: creature spawns the group has clicked by then (a gate's offerings), clicked once those pulls are dead.
    std::vector<uint64> Used;
    /// Group: `dead <spawn id> ...` - with `pulls_done`: creature spawns of no pull up to it that are dead too, such as a pack the route walks past.
    std::vector<uint64> Dead;
    /// Group: `cooldown <Name> <spell id> <seconds>` - with `pulls_done`: a spell of a member that comes ready only this long after the placement,
    /// which makes every other one ready.
    struct CooldownLeft
    {
        std::string Name;
        uint32 SpellId = 0;
        uint32 Seconds = 0;
    };
    std::vector<CooldownLeft> Cooldowns;
    /// Group: `worldstate <id> <value>` - a per-map world state set on the group's instance map once it is there.
    bool HasWorldState = false;
    int32 WorldStateId = 0;
    int32 WorldStateValue = 0;
    std::string KeystoneRoute;                      // Group: the keystone route its runs follow (`BotInstanceController::GiveRoute`); empty: its tank's
    /// Create: the bot is the recording camera (`camera <Name>` in its group block): its character is created on, or
    /// moved to, the client's game account (`Bot.Stage.CameraAccount`) before its first login.
    /// Group: the camera member's name (empty = none); its deserter and dungeon cooldown auras are cleared before the
    /// group forms, a `finder` group waits until the camera stands on the instance map, and the client's
    /// login on that character takes it over (`CameraSelf`: the bot AI then plays it, as `.bots self on`).
    bool Camera = false;
    std::string CameraName;
    bool CameraSelf = true;
    /// State: quest or spell ids (rewarded, spells); (id, value) pairs (reputation, currency); (skill, value, max)
    /// (skills); the bags block; the money; the orientation (facing).
    std::vector<uint32> Ids;
    std::vector<std::pair<uint32, int64>> Pairs;
    std::vector<std::array<uint32, 3>> Skills;
    std::vector<BotStageBagItem> Bags;
    uint64 Money = 0;
    float Orientation = 0.0f;
};

/// A bot of a structured stage file, for its end-of-run summary line.
struct BotStageBot
{
    std::string Name;
    std::string Talents;
    std::string Faction;                // its race's faction, and whether the race's default form was taken
    uint32 GearSlots = 0;
    uint32 QuestsRewarded = 0;
    uint32 QuestsHeld = 0;
    std::string At;
};

/// A parsed stage file: its actions in file order. Lanes and barriers are read off `Lane`.
struct BotStagePlan
{
    std::string File;
    std::vector<BotStageAction> Actions;
    /// The structured form's bots (empty for a file of `.bots` lines).
    std::vector<BotStageBot> Bots;
};

/// The stage-file runner: a file of `.bots` command lines run asynchronously on the world update,
/// one lane per bot (file order within a lane, lanes concurrent), a line without a bot a barrier.
class TC_GAME_API BotStageMgr
{
public:
    BotStageMgr();
    ~BotStageMgr();
    static BotStageMgr* instance();

    /// Reads the `Bot.Stage.*` keys; a `Bot.Stage.File` is started on the first `Update`.
    void Load();
    /// World thread, from `BotMgr::Update`.
    void Update(uint32 diff);

    /// `.bots stage <file>`: parse the file and start the run. False with `error` when a run is going,
    /// the name is refused or the file cannot be read; `started` is the one-line start reply.
    bool Start(std::string const& file, std::string& error, std::string& started);
    /// `.bots stage check <file>`: the parse and validation pass alone; `lines` is the report.
    bool Check(std::string const& file, std::vector<std::string>& lines);
    bool IsRunning() const { return _run != nullptr; }
    /// A bot a stage file gave an exact `gear` set: the automatic gear pass leaves its equipment alone (any thread).
    bool IsGearPinned(ObjectGuid guid) const;
    /// Pins (or releases) the bot's equipment, in memory and in `character_bot_roster.gear_pinned` (world thread).
    void SetGearPinned(ObjectGuid guid, bool pinned);
    /// Whether the console command running now is a stage line (the runner's own `RunCommand`).
    bool IsRunningStageCommand() const { return _inStageCommand; }
    /// `.bots stage status`: one line per entry.
    std::vector<std::string> Status() const;
    /// `.bots stage save <file> <char>[,<char>...] [as <Name>[,...]]` (the arguments after `save`): checks the names and
    /// queues the save; `started` is the one-line start reply. The file is written by `Update` (BotStageSave.cpp).
    bool StartSave(std::string const& args, std::string& error, std::string& started);

    /// The `.bots`-line front end: one action per non-comment, non-blank line.
    static BotStagePlan ParseBotsLines(std::string const& file, std::vector<std::pair<uint32, std::string>> const& lines);
    /// Whether a file is the structured form (its first block word is `defaults`, `template`, `bot`, `party`,
    /// `raid`, or `bots <count>`).
    static bool IsStructured(std::vector<std::pair<uint32, std::string>> const& lines);
    /// The structured front end (BotStageFile.cpp): validation errors and warnings carry their line; the plan is
    /// complete only without errors.
    /// `include <path>` lines are read through `readInclude` (a path relative to `Bot.Stage.Dir`).
    using IncludeReader = std::function<bool(std::string const& path, std::vector<std::pair<uint32, std::string>>& lines, std::string& error)>;
    static BotStagePlan ParseStructured(std::string const& file, std::vector<std::pair<uint32, std::string>> const& lines,
        std::vector<std::string>& errors, std::vector<std::string>& warnings, IncludeReader const& readInclude);

    /// `.bots atboss`: the member's party, in its instance, is put at the pull point of its next boss with the trash on the
    /// way there killed (`ClearPathTrash`) and the guided run started at that boss's order. With \a target (a DungeonEncounter
    /// id) the bosses before it are killed first (`ClearEncounters`, a stage file's `cleared`), a running keystone's too.
    /// \a data: the instance script's `SetData(first, n)` for n = 1..second, before the path is cleared, or after the bosses
    /// killed for the target. World thread. False with `reply` naming why.
    bool StageAtBoss(class Player* leader, uint32 target, Optional<std::pair<uint32, uint32>> data, std::string& reply) const;
    /// Puts \a leader's party at the end of a boss fight, a running keystone's too: \a encounter (a DungeonEncounter id) and the
    /// bosses before it are killed with the route pulls up to it, the party stands ready at its place, and the guided run goes
    /// on with the guide's next order. The way to the next boss keeps its creatures.
    bool StageAfterBoss(class Player* leader, uint32 encounter, std::string& reply) const;
    /// Puts \a leader's party past the first pulls of its running keystone's route: every creature of the pulls up to number \a pull is killed,
    /// the party stands ready where one of the last pull's creatures stood, the one farthest from what still waits, and the guided run goes on
    /// at the next boss's order.
    bool StageAfterPull(class Player* leader, uint32 pull, std::string& reply) const;
    /// The creature spawn \a spawnId of \a leader's map is dead. False when the map has no such creature.
    static bool KillSpawn(Player* leader, uint64 spawnId, std::string& reply);
    /// \a leader has clicked the creature spawn \a spawnId, which its script then takes as used. False when it takes no click.
    static bool ClickSpawn(class Player* leader, uint64 spawnId, std::string& reply);

    /// Whether the keystone runs of the stage's parties wait: the first begins when every party of the stage is placed, since placing
    /// a party holds the world up for those that play. They also wait for a staged camera until the client has had it for a while, so a
    /// recording holds the key's start. Read by the maps' threads.
    bool HoldsKeys() const { return _holdsKeys.load(std::memory_order_relaxed) || _cameraGuid.load(std::memory_order_relaxed); }
    /// Whether \a guid is the staged camera on its way from its bot to the client: its session is the client's before the bot AI plays it again.
    /// Read by the maps' threads.
    bool IsCameraHandover(ObjectGuid guid) const { return guid.GetCounter() == _cameraGuid.load(std::memory_order_relaxed); }

    /// The bot-state audit's count: nothing is torn down here; `kept` is the camera entry held on purpose.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

private:
    struct Lane
    {
        std::string Name;
        std::vector<size_t> Actions;    // indices into the plan, file order
        size_t Next = 0;
        bool Creating = false;
        std::shared_ptr<BotAccountTicket> Account;  // the create's asynchronous account allocation, until it resolves
        BotCharacterCreation Creation;
        uint32 ReachedMs = 0;           // when the lane reached its current line (0 = not yet)
        uint32 WaitSinceMs = 0;         // 0 = not waiting
        std::string WaitingOn;
        bool Talenting = false;         // a Talents action waits for `UpdateBot`
        uint32 BuildWaitSinceMs = 0;    // the lane waits for the bot's talent build to apply (0 = not waiting)
        bool BuildWaitTimedOut = false; // that wait timed out once: the lane goes on without it
        bool Created = false;           // the lane's create made a new character (else reused)
        bool Aborted = false;           // the create failed: the lane's other lines are skipped
        /// A Group action with `instance` or `cleared` waits for the group to stand on the instance map and clears
        /// its bosses there. Stage: 1 the leader enters, 2 the members are on the map (then the bosses are cleared),
        /// 3 the members reach the placement, 4 a group with a keystone of the map (`StageKeystone`) starts its run, and stands past the
        /// bosses once the key runs (`StageAfterBoss`).
        bool Clearing = false;
        uint8 ClearStage = 0;
        uint32 ClearSinceMs = 0;
        bool ClearOk = true;
        std::string ClearReply;
        uint32 ClearMap = 0;
        bool ClearPlaced = false;
        float ClearX = 0.0f, ClearY = 0.0f, ClearZ = 0.0f, ClearO = 0.0f;
        /// The camera's create of an existing character on another account: the lane waits for its logout, then moves it.
        ObjectGuid CameraMoving;
        uint32 CameraFromAccount = 0;
        uint32 CameraToAccount = 0;
        /// Appended to the create line's reply when it released the finder run of an earlier stage.
        std::string LeftRunNote;
        /// A Group action with a camera and an instance entry waits until the camera stands on the instance map.
        bool CameraEntering = false;
    };

    /// The lanes between two barriers, then the barrier (if any) that closes them.
    struct Segment
    {
        std::vector<Lane> Lanes;
        Optional<size_t> Barrier;
        Lane BarrierLane;               // the barrier, run as a one-line lane once the lanes are done
        bool BarrierQueued = false;
    };

    struct Run
    {
        BotStagePlan Plan;
        /// The placed parties whose keystone runs wait for the last one (`HoldsKeys`), and whether these runs begin now.
        std::vector<Lane> Keys;
        bool KeysBegin = false;
        std::vector<Segment> Segments;
        size_t Segment = 0;
        size_t LaneCount = 0;
        size_t Total = 0;
        size_t Done = 0;
        size_t Ok = 0, Failed = 0, Refused = 0, TimedOut = 0;
        uint32 StartMs = 0;
        std::string StartupHash;   // the Bot.Stage.File content hash recorded when this run is done; empty for any other run
        std::ofstream Out;
        std::set<std::string> CreatedBots;
        std::map<std::string, BotGoal> HeldGoals;   // goal-less lanes held at goal None -> the goal they get back at the lane's end
        uint32 MaxTickMs = 0;           // the runner's longest share of one world update
        uint32 MaxLineMs = 0;           // its longest single line, and which
        uint32 MaxLine = 0;
        std::string MaxLineText;
    };

    enum class Result : uint8 { Ok, Fail, Refused, Timeout, Exists };

    /// A `.bots stage save` in progress (BotStageSave.cpp).
    struct SaveJob;
    std::vector<std::unique_ptr<SaveJob>> _saves;

    /// A staged camera the client has not taken yet: once a client's session (not a bot's) has the character in the
    /// world, the runner turns the self-bot on when `Self` is set.
    struct CameraHandover
    {
        std::string Name;
        bool Self = true;
        uint32 SeenMs = 0;              // when the client's character was first seen in the world (0 = not yet)
    };
    std::map<ObjectGuid, CameraHandover> _cameras;   // bot-state: kept world-thread a staged camera outlives its bot's logout until the client's login takes it over (UpdateCameras erases it)
    void UpdateCameras();
    /// The client's game account a camera is created on or moved to (`Bot.Stage.CameraAccount`, a battle.net email).
    bool ResolveCameraAccount(BotAccountTicket& ticket, std::string& error) const;
    /// Moves an offline character to `toAccount` (`.character changeaccount`'s writes) and the roster with it.
    void MoveCameraCharacter(ObjectGuid guid, uint32 fromAccount, uint32 toAccount) const;
    /// A Group action's wait for its camera on the instance map: reports the action when it ends.
    bool StepCameraEntry(Lane& lane, BotStageAction const& action, uint32 nowMs);
    void UpdateSaves();
    void QueueOfflineReads(SaveJob& job, size_t index);
    void QueueHeaderReads(SaveJob& job, size_t index);
    void FinishSave(SaveJob& job);

    bool RunLane(Lane& lane, uint32 nowMs);
    /// Whether the lane's bot has no talent change left to apply (`BotTalentMgr::HasPendingChange`); a lane waits on
    /// it before it moves the bot, sets its goal, runs an escape line or reports the bot done. `line` is the line
    /// the wait is reported against.
    bool BuildApplied(Lane& lane, BotStageAction const& line, char const* before, uint32 nowMs);
    void Execute(BotStageAction const& action, Lane& lane);
    /// A create's step that runs on the world update outside `Execute` (the character row, its publish): counted as a
    /// line of the update's budget and timed like one.
    void NoteStep(BotStageAction const& action, char const* step, uint32 ms);
    void Report(BotStageAction const& action, Result result, uint32 ms, std::string const& reply);
    /// Whether the bot of `lane` may run `action` now; `why` names what it waits on.
    bool IsLaneReady(Lane const& lane, BotStageAction const& action, std::string& why) const;
    void Finish();
    bool ReadFile(std::string const& file, std::vector<std::pair<uint32, std::string>>& lines, std::string& error, bool subdirs = false) const;
    std::string RunCommand(std::string const& command, bool& ok) const;
    bool ApplyGear(Player* bot, BotStageAction const& action, std::string& reply);
    void ApplyGroup(BotStageAction const& action, bool& ok, std::string& reply) const;
    /// The group of a `instance`/`cleared` block: advances `lane.ClearStage` and reports the action when it ends;
    /// false while it waits.
    bool StepClear(Lane& lane, BotStageAction const& action, uint32 nowMs);
    /// Whether a member of the group block \a action is given a keystone of the block's instance map by the stage file's `keystone` line.
    bool StageKeystone(BotStageAction const& action) const;
    std::atomic<bool> _holdsKeys = false;
    std::atomic<uint64> _cameraGuid = 0;    // the staged camera the bot AI plays, until its keys go in
    uint32 _camerasTakenMs = 0;         // when the client took the last staged camera
    /// Kills (else sets DONE) each listed encounter on the leader's instance map, in order; names each in `reply`.
    /// Then clears the trash on the way to the next boss (`ClearPathTrash`) and sets the lane's placement.
    /// Without \a pathTrash the way stays as it is and the party's place is the last cleared boss's.
    void ClearEncounters(Lane& lane, BotStageAction const& action, class Player* leader, std::string& reply, bool pathTrash = true) const;
    /// Raises the dead of \a members and ends their fights and casts; returns how many it raised.
    static uint32 RaiseParty(std::vector<class Player*> const& members);
    /// Fills \a members (health, mana, cooldowns) and teleports them to the lane's place.
    static void PlaceParty(Lane const& lane, std::vector<class Player*> const& members, uint32 mapId);
    /// After the cleared bosses died: kills every hostile non-encounter creature within aggro reach of the navmesh path
    /// from the group's respawn point (`Player::GetDungeonEntrance`) through the cleared bosses' spawns to the next boss
    /// the group fights (`PickNextBoss`), with its formation and linked-respawn partners, and places the lane at that
    /// boss's pull point (else at the last cleared boss). \a clearedPlaces are the cleared bosses' spawns, in list order.
    void ClearPathTrash(Lane& lane, class Player* leader, std::vector<Position> const& clearedPlaces, std::string& reply) const;
    /// A `State` action (the saved character state) on the online bot; false with the failures in `reply`.
    bool ApplyState(Player* bot, BotStageAction const& action, std::string& reply);
    std::string Summary(BotStageBot const& bot) const;

    std::string _dir = "/stage";
    std::string _startupFile;
    std::string _startupHash;   // SHA-1 of the startup file's bytes
    uint32 _waitTimeoutMs = 120000;
    std::unique_ptr<Run> _run;
    mutable std::mutex _pinnedLock;
    std::set<ObjectGuid> _gearPinned;   // the bots a stage `gear` set pins, loaded from character_bot_roster.gear_pinned at Load; bot-state: lock _pinnedLock
    mutable bool _inStageCommand = false;
};

#define sBotStageMgr BotStageMgr::instance()

#endif // TRINITYCORE_BOT_STAGE_MGR_H
