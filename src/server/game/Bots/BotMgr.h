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

#ifndef TRINITYCORE_BOT_MGR_H
#define TRINITYCORE_BOT_MGR_H

#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "QueryCallback.h"
#include "Transaction.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct AreaTriggerEntry;
struct SceneTemplate;
class BotInstanceRegistry;
class Group;
class Player;
class WorldSession;

/// Overarching goal a bot is pursuing. Exactly one is active at a time and it
/// determines what the bot does (see BotAI). `Leveling` is the first
/// implemented goal; `Raiding`, `Dungeoning` and `PvPing` are placeholders for
/// the next milestones.
enum class BotGoal : uint8
{
    None = 0,
    Leveling,
    Raiding,
    Dungeoning,
    PvPing,
    // Appended after the original values so existing persisted goals
    // (`character_bot_goal.goal`) keep their meaning.
    Questing,
    // The Archaeology dig loop (travel, survey, dig, loot, solve).
    Archaeology,
    // Whole Prey hunts (BotPreyMgr): the Hunt Table, the zone, the crystal, the target, the turn-in, the next hunt.
    Prey
};

/// The last value of `BotGoal`: a persisted goal above it is not a goal.
constexpr BotGoal MAX_BOT_GOAL = BotGoal::Prey;

/// Human-readable, lower-case name of a goal (e.g. "leveling"). Used by the
/// `state goal` chat reply and the `.bots list` output.
TC_GAME_API char const* GetBotGoalName(BotGoal goal);

/// Parse a goal name/alias ("leveling", "raiding", "dungeoning", "pvping",
/// "none"; "level", "raid", "dungeon", "pvp" also work), case-insensitively.
/// @return the matching goal, or no value for an unknown name.
TC_GAME_API Optional<BotGoal> ParseBotGoal(std::string_view text);

struct BotInfo
{
    ObjectGuid Guid;
    std::string Name;
    std::string GameAccountName;
    uint32 GameAccountId = 0;
    bool InWorld = false;
    BotGoal Goal = BotGoal::None;
    uint32 RotationSpec = 0;
    /// Current guide frontier of a questing bot, e.g. "Human Starter@29/155".
    /// Empty for a bot that follows no route.
    std::string Frontier;
};

/// Persisted guide-route cursor of a bot (`character_bot_route`): the guide it
/// was following and the step it was executing, together with the goal the
/// cursor was recorded under. A cursor is only resumed while that goal is still
/// the bot's goal, so changing the goal reselects the route from scratch.
/// `character_bot_route.step_order` - the cursor's Zygor step (`bot_guide_step.step_order`).
/// NONE (NULL in the row) = a cursor written before the column: `Step` (a raw route index) is the fallback.
/// END = the route was finished (the index was `Steps.size()`).
constexpr uint32 BOT_ROUTE_STEP_ORDER_NONE = UINT32_MAX;
constexpr uint32 BOT_ROUTE_STEP_ORDER_END = UINT32_MAX - 1;

struct BotRouteCursor
{
    std::string GuideKey;
    uint32 Step = 0;                                    // raw index into the route (fallback only)
    uint32 StepOrder = BOT_ROUTE_STEP_ORDER_NONE;       // The Zygor step the cursor is on
    BotGoal Goal = BotGoal::None;
    /// The failed attempts of (GuideKey, Step) - 1 once the bot relogged to
    /// retry the step. Restored only when the resumed cursor is that same step.
    uint8 StepAttempts = 0;
    /// The step StepAttempts counts (UINT32_MAX = none) - not necessarily `Step`.
    uint32 FailStep = UINT32_MAX;
    /// Played seconds when the cursor entered this step (step-dwell clock).
    uint32 StepPlayedS = 0;
    /// The guide was entered through the previous guide's Zygor `next` chain or a step's `|next`
    /// jump (`character_bot_route.chained`), not selected: a side guide entered that way keeps its cursor.
    bool Chained = false;
    /// The quests the route gave up on for good, `quest=head:reason;` each (`character_bot_route.giveups`).
    std::string GiveUps;
    /// The rewinds its quests have spent (`character_bot_route.rewinds`, BotQuestMgr::PersistedRewinds).
    std::string Rewinds;
    /// The catch-up under way and the quests that failed on this build (`character_bot_route.catch_up`, BotCatchUpRules::Kept).
    std::string CatchUp;
    bool Valid = false;
};

struct BotCreationResult
{
    ObjectGuid Guid;
    uint32 GameAccountId = 0;
    uint32 BnetAccountId = 0;
    std::string GameAccountName;
    bool Created = false;
    bool Ok() const { return !Guid.IsEmpty(); }
};

/// The created-but-not-yet-committed half of a character creation. Defined in `BotMgr.cpp`; the caller holds it and never looks inside.
struct BotPendingCharacter;

/// One bot character creation split over ticks.
///
/// `EnsureCharacter` creates the character and *waits* on its two commits
/// (`CharacterDatabase.AsyncCommitTransaction` and the login database's). That is
/// the right shape where nothing else is running and the next step needs the row -
/// `.bots create`, and the pool's startup creation - and it is impossible for a
/// wait's fill, which creates bots from inside the world tick and must not stall it
/// on a database round trip. This is the same create expressed as a state the
/// caller advances: `BeginBotCreation` passes every gate and queues the row,
/// `CharacterCreationCommitted` is the non-blocking check, and
/// `FinishCharacterCreation` publishes the character once the commits landed
/// (`EnsureCharacter` is those plus the wait, so the two paths cannot create
/// different characters).
struct BotCharacterCreation
{
    /// The character. Valid once `Ready`.
    ObjectGuid Guid;
    /// The dedicated game account the character lives on, and the shared
    /// Battle.net account above it (`Bot.Test.Email`'s) - what `LoginBot` needs.
    uint32 GameAccountId = 0;
    uint32 BnetAccountId = 0;
    std::string GameAccountName;
    std::string Name;
    uint8 Race = 0;
    uint8 Class = 0;
    uint8 Gender = 0;
    /// Who asked for the creation (the `By` of its events): framework or gm.
    char const* By = "framework";
    /// True once the character exists and is in the character cache: either it was
    /// already there (`Existing`), or both commits of a new one finished and
    /// `FinishCharacterCreation` published it.
    bool Ready = false;
    /// The character already existed on the account; nothing was created.
    bool Existing = false;
    /// Set when the character could not be created (`Ready` then stays false).
    std::string Error;
    /// The in-flight create: the queued player row, its throwaway session and the
    /// two pending commits. Null when nothing is pending (already existing,
    /// failed, or finished).
    std::shared_ptr<BotPendingCharacter> Pending;
};

/// The asynchronous account half of a bot creation (`BotMgr::RequestBotAccount`): the shared Battle.net account and a
/// dedicated game account - an empty one reused, or a new one - found and made without a database round trip on the
/// world thread. `Done` once resolved; `Error` set when it failed. The game account stays reserved (no other creation
/// path hands it out) until `BeginBotCreationOnAccount` or `ReleaseBotAccount`.
struct BotAccountTicket
{
    bool Done = false;
    std::string Error;
    std::string Email;
    uint32 BnetAccountId = 0;
    uint32 GameAccountId = 0;
    std::string GameAccountName;
    char const* By = "framework";
};

/// One row of `bot_problematic_quests` (the quest-defect triage ledger), for
/// `.bots problems`. `QuestId` + `Reason` (+ the observing bot's race/class) are
/// the primary key; the rest is context and bookkeeping.
struct BotQuestProblem
{
    uint32 QuestId = 0;
    std::string Reason;
    uint8 Race = 0;
    uint8 BotClass = 0;
    std::string Detail;
    std::string GuideKey;
    uint32 StepIndex = 0;
    uint32 Occurrences = 0;
    std::string FirstSeen;
    std::string LastSeen;
    /// The row's triage state: `undecided` until someone judges it, else one of
    /// BotMgr::IsKnownProblemDecision's values. Independent of `fixed`, which is
    /// the separate "a shipped fix removed this defect" flag (it is not selected
    /// here - `.bots problems` lists fixed rows by what they *were*).
    std::string Decision;
    /// The row's closure proof, written by a triage pass instead of
    /// appending to `detail`: `detail` is the live context and the writer keeps
    /// refreshing it while the row is open, so a proof parked there is destroyed by
    /// the next sighting. The writer never touches this column, and once it is set the
    /// row's `detail` is frozen with it - `occurrences`/`last_seen` keep counting, so
    /// a closed row that comes back is visible as a regression.
    std::string Proof;
};

/// Minimal server-side bot framework for TrinityCore master.
///
/// Bots are characters owned by a real (but usually unused) game account that
/// are driven by a socket-less WorldSession. Because there is no client on the
/// other end, the session never receives packets; the BotMgr feeds the core by
/// calling the normal login path directly and drops all outgoing packets.
///
/// The design is intentionally close to mod-playerbots (AzerothCore): the same
/// account -> character -> session -> login pipeline is used, only adapted to
/// TrinityCore's WorldSession/LoginQueryHolder based login.
class TC_GAME_API BotMgr
{
public:
    static BotMgr* instance();

    BotMgr(BotMgr const&) = delete;
    BotMgr(BotMgr&&) = delete;
    BotMgr& operator=(BotMgr const&) = delete;
    BotMgr& operator=(BotMgr&&) = delete;

    /// Called once from World::SetInitialWorldSettings().
    void Initialize();
    /// Called every world tick from World::Update(). Attaches the per-bot AI
    /// (BotAI) to any bot player that has entered the world.
    void Update(uint32 diff);
    /// Called on world shutdown.
    void Shutdown();

    /// Ensure the shared bot Battle.net account exists, creating it (with its
    /// first game account) if needed.
    /// @return the Battle.net account id, or 0 on failure.
    uint32 EnsureBattlenetAccount(std::string const& email, std::string const& password, char const* by = "framework");

    /// Ensure the named bot has a dedicated game account under the Battle.net
    /// account. The character's existing account is reused, otherwise an empty
    /// game account is reused, otherwise a new game account is created. This is
    /// what lets several bots from one Battle.net account be online at once.
    /// @return the game account id, or 0 on failure.
    uint32 EnsureBotGameAccount(uint32 bnetAccountId, std::string const& email, std::string const& password,
        std::string const& botName, std::string& gameAccountName, char const* by = "framework");

    /// Create a bot (dedicated game account + character) if it does not exist
    /// yet. Uses the shared `Bot.Test.Email`/`Bot.Test.Password` account.
    /// @return the character guid + account info; `Created` tells whether a new
    ///         character was inserted.
    BotCreationResult CreateBot(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
        std::string& error, char const* by = "framework");

    /// A random, currently-unused character name for \a race / \a gender from
    /// the client's `NameGen.db2` (`sDB2Manager.GetNameGenEntry`), the same data
    /// the character-creation screen's randomize button uses. Retries until a
    /// name passes `ObjectMgr::CheckPlayerName` and is not already in the
    /// character cache. Empty when no valid free name could be found.
    std::string GenerateBotName(uint8 race, uint8 gender);

    /// Snapshot of all registered bot sessions (logged in or still loading).
    std::vector<BotInfo> GetBotInfos() const;

    /// Ensure the named character exists on the account, creating it if needed.
    /// @return the character guid, or an empty guid on failure.
    ObjectGuid EnsureCharacter(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail,
        std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by = "framework");

    /// `CreateBot` split so a caller inside the world tick never waits for a
    /// database commit: ensure the shared `Bot.Test.Email`
    /// Battle.net account and a dedicated game account for \a name, then begin the
    /// character creation - every gate `EnsureCharacter` passes (name, race/class
    /// create info, bags) and the same row - but leave the two commits pending.
    ///
    /// Nothing is registered in the roster and nothing is logged in here: both need
    /// the character to exist, so the caller does them once
    /// `CharacterCreationCommitted` says it does. A creation whose `Error` is set
    /// must be dropped; one whose `Ready` is already true needs no polling (the
    /// character was already there).
    BotCharacterCreation BeginBotCreation(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by = "framework");

    /// Queue an asynchronous account allocation for a new bot (`BotAccountTicket`). One allocation is in flight at a
    /// time; `ProcessBotAccounts` advances it on the world thread.
    std::shared_ptr<BotAccountTicket> RequestBotAccount(char const* by = "framework");
    /// World thread: the account allocations' database callbacks, and the next queued allocation once none is in flight.
    void ProcessBotAccounts();
    /// `BeginBotCreation` on a resolved ticket's accounts: no account query, no account creation. Releases the ticket's
    /// reservation (the pending character row holds the account from here, `_pendingCreationAccounts`).
    BotCharacterCreation BeginBotCreationOnAccount(BotAccountTicket const& ticket, std::string const& name, uint8 race, uint8 charClass,
        uint8 gender, bool useNPE);
    /// Drops a ticket's reservation without creating a character.
    void ReleaseBotAccount(BotAccountTicket const& ticket);

    /// Whether a started creation's two commits have finished. **Never waits** -
    /// that is the whole point of the split: the world tick polls with this
    /// (`EnsureCharacter` is the one caller that does wait, on the futures
    /// themselves).
    static bool CharacterCreationCommitted(BotCharacterCreation const& creation);

    /// Publish a committed creation: the character cache entry and the same log
    /// line `EnsureCharacter` writes, then the throwaway player and session are
    /// released. A no-op while the commits are pending (so it is safe in a poll
    /// loop) and for a creation that is `Ready` already.
    void FinishCharacterCreation(BotCharacterCreation& creation);

    /// Give the bot its inventory bags: the client's largest
    /// general-purpose container (`Bot.Bags.ItemId`, 38 slots by default - see
    /// EnsureBotBags' implementation note for where that number was read) in the
    /// `INVENTORY_SLOT_BAG_START`..`INVENTORY_SLOT_BAG_END` bag slots, up to
    /// `Bot.Bags.Count`. Without them a bot has only its backpack, which is what
    /// made "left loot item ... no free inventory slot" structurally inevitable.
    ///
    /// Called from two places, deliberately: the creation path
    /// (`EnsureCharacter`, so both `.bots create` and the pool's auto-created
    /// bots get bags with the character) and the first non-dead, out-of-combat
    /// world tick of every bot session (`BotMgr::Update`), which is the backfill
    /// for a character created before the bags existed - including one the pool
    /// keeps parked, at the moment it is logged in.
    ///
    /// A bot can log in *dead* (death is persisted) or in combat, and the core's
    /// own `CanEquipItem` refuses to move an item for such a player, so the call
    /// is retried until it takes (see `_bagsEnsured`) instead of being a
    /// once-per-session attempt that a dead login would silently lose.
    ///
    /// Idempotent by construction: a slot that already holds the configured bag
    /// is left alone (so a relog never stacks duplicates) and a smaller bag is
    /// only replaced when it is *empty* (its contents are never destroyed, and
    /// the displaced bag goes to the backpack). A bot whose slots hold larger or
    /// non-empty bags is topped up in the remaining slots only.
    ///
    /// @return how many bags were added or upgraded.
    uint32 EnsureBotBags(Player* bot);

    /// Log the character into the world using a socket-less bot session.
    /// \a reason and \a by go to the `Pool.login.requested` event (pool, gm_login, created, lfg_fill).
    bool LoginBot(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, ObjectGuid guid,
        char const* reason, char const* by);

    /// A bot session's login holder finished loading: queue the character to enter the world on a later
    /// world tick (`DrainBotLogins`). World thread (the session's query callback).
    void QueueBotPlayerLogin(WorldSession* session, ObjectGuid guid, std::shared_ptr<SQLQueryHolderBase> holder);
    /// Bot logins requested whose character is not in the world yet (holder loading or queued).
    uint32 CountBotLoginsInFlight() const;
    /// Time the bot logins and logouts of one world tick may take: a quarter of the previous world tick's diff, at least
    /// LOGIN_TICK_BUDGET_MIN_US. The pool's reconcile and the login queue stop for the tick once it is spent (at
    /// least one each), so a bulk resize lengthens the tick by about a third instead of stalling one tick for all of it.
    static constexpr uint32 LOGIN_TICK_BUDGET_MIN_US = 4000;
    static constexpr uint32 LOGIN_TICK_BUDGET_DIFF_DIVISOR = 4;
    /// Whether this world tick's login budget has time left (a login request, an entry or a logout charges it).
    bool LoginBudgetLeft() const { return _loginTickSpentUs < _loginTickBudgetUs; }

    /// Log a bot out and destroy its session. \a reason and \a by go to the `Pool.logout.logout` event.
    /// \a save = false skips the character save and the route-cursor flush (a bot about to be deleted).
    void LogoutBot(ObjectGuid guid, char const* reason, char const* by, bool save = true);

    /// BotMgr's own entry in LogoutBot's teardown list: erases the bot's area trigger presence,
    /// login hold, goal and route caches, bag pass mark, leap mark, resurrect answer and movie clock.
    /// World thread (LogoutBot).
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged BotMgr members still hold \a guid; \a kept receives the count of
    /// kept-tagged ones (BotMgr has none). Each member is read under its own lock.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// Resolve an existing character by name and log it in with a bot session.
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool LoginBotByName(std::string const& name, std::string& error);

    /// True while \a guid is a bot a GM logged in by name this session (`.bots login`).
    /// The pool's over_max cap and the quest controller's step/route logouts leave it online;
    /// a logout of the bot for any reason (`LogoutBot`, e.g. `.bots logout`) ends it. In memory only,
    /// so a server restart drops it.
    bool IsGmLoginHeld(ObjectGuid guid) const;

    /// Resolve an existing bot character by name and log it out.
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool LogoutBotByName(std::string const& name, std::string& error, bool* wasOffline = nullptr);

    /// Delete a roster bot's character (`.bots delete`): the character (Player::DeleteFromDB, final),
    /// its bot state and history rows (character_bot_*, bot_stopped, bot_stop_release, bot_level_history,
    /// bot_route_history, bot_fight*) and its pool entry. The game account (reused by the next bot)
    /// stays. An online
    /// bot is logged out without a save at once and erased by Update() once its session is gone, so
    /// no logout write lands after the delete; \a deferred tells the caller which case ran.
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool DeleteBotByName(std::string const& name, bool& deferred, std::string& error);

    /// React to a group/raid invite that was delivered to a bot session.
    /// Honours `Bot.AcceptInvites` (1 = accept, 0 = ignore). Invoked from
    /// WorldSession::HandlePartyInviteOpcode; non-bot sessions are ignored.
    void HandleBotGroupInvite(Player* invitedPlayer, Optional<uint8> partyIndex);

    /// Have \a inviter invite the named bot through the normal party-invite
    /// path, which the bot then accepts/ignores per `Bot.AcceptInvites`.
    /// @return true if the bot ended up grouped with \a inviter.
    bool InviteBotToGroup(Player* inviter, std::string const& name, std::string& error);

    /// The goal the bot is currently pursuing. The goal is persisted per
    /// character and loaded on login: an explicitly selected goal (see
    /// SetBotGoalByName) is returned, otherwise the default is `Leveling` for a
    /// bot below the expansion's maximum level and `None` at max level. A
    /// `Leveling` goal is also reported as `None` once the bot reaches max level.
    BotGoal GetBotGoal(Player* bot) const;
    void RemoveSkippedCreationStun(Player* player);

    /// The goal a character holds right now without a login: the in-memory goal, else the saved row, else the
    /// default `LoadBotGoal` would store for the character's cached level.
    BotGoal GetStoredBotGoal(ObjectGuid guid);

    /// Persist a new goal for the named bot (works offline too). Also updates
    /// the in-memory cache so a logged-in bot answers `state goal` immediately.
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotGoalByName(std::string const& name, BotGoal goal, std::string& error);

    /// Store \a goal for an online bot from the framework's own decision (the max-level raiding hand-off),
    /// the same way SetBotGoalByName does: the locked cache, the saved row, the quest controller's goal-change
    /// note and one `goal_set` event attributed to \a by. Safe from a map update thread.
    /// @return true when the goal changed; false when the bot already had it (nothing written).
    bool SetBotGoal(Player* bot, BotGoal goal, char const* by);

    /// Called from the party/raid chat handler for every group message. Bots in
    /// the group answer the `state goal` / `state rotation` commands.
    void HandleGroupChat(Player* sender, Group* group, std::string const& msg);

    /// Persist a rotation spec override for the named bot (0 = auto).
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotRotationByName(std::string const& name, uint32 specId, std::string& error);

    /// Persist a strategy override for the named bot ("" = the config default),
    ///. Validated against the bot's rotation: a strategy that
    /// compiles no rotation for it is refused.
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotStrategyByName(std::string const& name, std::string const& strategy, std::string& error);

    WorldSession* GetBotSession(ObjectGuid guid) const;
    bool IsBotLoggedIn(ObjectGuid guid) const;

    /// Self-bot: the bot AI drives a logged-in client's own character. The session is flagged as a
    /// bot session (so the framework treats the character as a party bot) and registered with the
    /// bot sessions, but it keeps its socket: packets still reach the client, the client keeps
    /// answering its own teleports, area triggers and movies, and the server owns the character's
    /// movement (`Player::SetClientControl` off) so the client renders the server's splines.
    /// World thread only.
    bool EnableSelfBot(Player* player, std::string& error);
    /// Hands the character back to its client: the AI and the framework's per-bot state go, the
    /// session is a player's again and the client gets its movement control back. World thread only.
    bool DisableSelfBot(Player* player, char const* by, std::string& error);
    /// Whether \a guid is a self-bot. Any thread.
    bool IsSelfBot(ObjectGuid guid) const;
    /// Whether \a session is a self-bot's (a client's session the AI drives). Any thread.
    bool IsSelfBotSession(WorldSession const* session) const;
    /// A bot session that is not a self-bot's: no client is behind it. Any thread.
    bool IsSocketlessBotSession(WorldSession const* session) const;
    /// A logged-in bot that is not a self-bot: the finder's sweeps count a self-bot as the party's player.
    bool IsDrivenBot(ObjectGuid guid) const { return IsBotLoggedIn(guid) && !IsSelfBot(guid); }

    /// World keys its sessions by game account id, so a second session of an account replaces (and
    /// deletes) the first. True when a login of a character of \a gameAccountId would do that: another
    /// bot session of the account (\a holder), or a World session of it that is not a bot session
    /// already logged out through LogoutBot (\a holder stays empty). World thread only.
    bool IsAccountInUse(uint32 gameAccountId, ObjectGuid except, ObjectGuid& holder) const;

    /// World::AddSession_ is about to delete \a old, the bot session of an account a real client logs in
    /// to: log the bot out through LogoutBot so `_botSessions` does not keep the deleted session.
    void ReleaseSessionForAccount(WorldSession* old, char const* by);

    /// The bot's persisted guide-route cursor, or nullptr when it has none.
    /// Loaded on login (LoadBotRoute) and validated against the bot's current
    /// goal by the caller, which is what makes a goal change reselect the route.
    BotRouteCursor const* GetBotRouteCursor(ObjectGuid guid) const;

    /// Persist the bot's guide frontier to `character_bot_route`. The row records
    /// the bot's current goal, so a cursor written under one goal is not resumed
    /// under another, and the failed attempts of the step (`stepAttempts`, the
    /// relog retry) so the retry count survives the relog.
    /// Called (throttled) by BotQuestMgr as the cursor moves and on logout.
    void SaveBotRoute(ObjectGuid guid, std::string const& guideKey, uint32 step,
        uint8 stepAttempts, uint32 failStep, uint32 stepPlayedS = 0,
        uint32 stepOrder = BOT_ROUTE_STEP_ORDER_NONE, bool chained = false,
        std::string const& giveUps = std::string(), std::string const& rewinds = std::string(),
        std::string const& catchUp = std::string());

    /// Record a structural quest defect in the triage ledger
    /// (`characters.bot_problematic_quests`), one row per distinct defect.
    ///
    /// The first sighting of a (quest, reason, race, class) defect inserts the
    /// row and logs an error; a known one only counts `occurrences` up and is
    /// logged at debug level. Known defects are held in memory (loaded once by
    /// LoadBotProblems), so the decision never round-trips to the database.
    /// `Bot.Questing.LogProblems = 0` keeps the error line but turns the
    /// persistence off, for a noisy investigation (nothing is remembered as known
    /// then, so every sighting logs and this returns false).
    ///
    /// A quest the core *auto-pushes* at login (`Quest::IsAutoPush`, i.e.
    /// `ObjectMgr::_questTemplatesAutoPush` -> `Player::PushQuests`) is never
    /// recorded: no guide runs it and it has no ender to be handed in at, so it is
    /// not a defect of the guide's data. Quest 55660 "Time Trials" - WEEKLY |
    /// AUTO_ACCEPT | PLAYER_CAST_COMPLETE, no `creature_questender` and no
    /// `gameobject_questender` in this world DB, held COMPLETE by 31 characters
    /// while no guide mentions it - is the case that guard exists for.
    ///
    /// \a reason is a stable machine key (the PROBLEM_* constants in
    /// BotQuestMgr.cpp), \a detail the human-readable context, \a race /
    /// \a botClass the observing bot (0 = any; the guide's class/race variants
    /// are flattened, so many defects only occur for one), \a problemType the kind
    /// of row ('quest' for everything written today - records a
    /// dungeon defect through this same writer; see
    /// `sql/updates/characters/bots/bots_1_schema_bot_problematic_quests.sql`). Called from
    /// BotQuestMgr at the exits that would otherwise be silent.
    ///
    /// @return true when the ledger holds the row after this call (written now, or
    ///         already there), false when it was refused (an auto-pushed quest, or
    ///         persistence off) - the give-up paths report the row they wrote.
    /// @param firstSighting set true when this call put a defect the ledger did not know yet.
    bool RecordQuestProblem(uint32 questId, std::string const& reason, std::string const& detail,
        uint8 race, uint8 botClass, std::string const& guideKey, uint32 stepIndex,
        std::string const& problemType = "quest", bool* firstSighting = nullptr);

    /// True when the ledger already holds this defect: the in-memory mirror of the
    /// table's key, which only persisted writes enter (so a write the auto-push
    /// guard or `Bot.Questing.LogProblems = 0` refused is not "there").
    bool HasQuestProblem(uint32 questId, std::string const& reason, uint8 race, uint8 botClass) const;

    /// Ledger rows, hottest first (`.bots problems`): the open defects, or the
    /// ones already marked fixed. \a limit caps the rows read.
    std::vector<BotQuestProblem> GetQuestProblems(bool fixed, uint32 limit);

    /// Mark a ledger row fixed (`.bots problems fix <questId> <reason>`). The row
    /// also leaves the in-memory known set, so a defect that comes back is a
    /// *first* sighting again (an error line rather than a debug one).
    /// @return false with \a error set when no such row exists.
    bool MarkQuestProblemFixed(uint32 questId, std::string const& reason, std::string& error);

    /// The triage vocabulary of the ledger's `Decision` column, in one place so
    /// the column's default, the writer and `.bots problems decide` cannot
    /// disagree. `undecided` is first and is the column default ("not judged
    /// yet"); the header of bots_1_schema_bot_problematic_quests.sql
    /// documents what each state means. Adding a state is one entry here, one
    /// sentence there.
    static std::vector<std::string_view> const& GetProblemDecisions();
    static bool IsKnownProblemDecision(std::string_view decision);
    /// The vocabulary as one comma-separated line, for a command's error text.
    static std::string GetProblemDecisionNames();

    /// Set the triage state of a ledger row (`.bots problems decide <questId>
    /// <reason> <decision>`), for every observed variant of that defect. \a
    /// decision is matched case-insensitively and stored canonically; `fixed` is
    /// deliberately untouched.
    /// @return false with \a error set when no such row exists or the decision is
    ///         not in the vocabulary.
    bool SetQuestProblemDecision(uint32 questId, std::string const& reason,
        std::string_view decision, std::string& error);

    uint32 GetBotCount() const { return uint32(_botSessions.size()); }

    /// Where a bot is. Online: the live position of the session's player.
    /// Parked: what its character row holds, which is where its next login starts.
    struct BotLocation
    {
        bool Online = false;
        uint32 MapId = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        float Orientation = 0.0f;
    };

    /// Read a bot's position by name (case-insensitive). Works for a parked bot
    /// too, from its character row - the live position for an online one, because
    /// a DB read only ever shows the last save (see `SaveBots`).
    /// @return false with \a error set when no such character exists.
    bool GetBotLocation(std::string const& name, BotLocation& location, std::string& error);

    /// Put a bot at a position. An online bot is teleported with the core's own
    /// `Player::TeleportTo`; a parked bot has the position its character row holds
    /// written, so its next login starts there. This is the "wherever the test
    /// needs it" primitive: no walking, no guide step, no SQL.
    /// @return false with \a error set when the name or the destination is invalid.
    bool TeleportBotTo(std::string const& name, uint32 mapId, float x, float y, float z, std::string& error, char const* source);

    /// Save a bot's character row now. TrinityCore writes it on a ~90 s periodic
    /// save, on logout and on `.saveall`, so a DB read taken right after a live
    /// action can be stale; this flush makes the read trustworthy without logging
    /// the bot out. Empty \a name saves every online bot.
    /// @return how many rows were written; 0 with \a error set when the name is
    /// unknown.
    uint32 SaveBots(std::string const& name, std::string& error);

    /// The Chromie Time (Timewalking Campaigns) timeline a bot is in: its live update
    /// field for an online bot, its character row for a parked one (0 = none).
    /// @return false with \a error set when no such character exists.
    bool GetBotChromieTime(std::string const& name, int32& expansionId, std::string& error);

    /// Put a bot into a Chromie Time timeline (0 = back to the present). An online bot
    /// has the state applied live; a parked one has the value its character row holds
    /// written, which its next login restores (a character at or above the deactivation
    /// level keeps nothing, exactly like the live path).
    /// @return false with \a error set when no such character exists or the id is not a
    /// timeline this client ships.
    bool SetBotChromieTime(std::string const& name, int32 expansionId, std::string& error);

    /// Put a bot into the configured timeline (`Bot.ChromieTime.Expansion`) directly, when it is
    /// old enough for one and has none yet; a bot that already carries a timeline (an operator's
    /// `.bots chromietime`, a restored row) is left alone. A levelling bot picks its timeline
    /// itself, at Chromie through the 'Starter Guides\Chromie Time' guide
    /// (BotGuideMgr::SelectChromieTimeChoice, BotQuestMgr::ChooseChromieTimeline); this direct
    /// write is only the dungeon-finder fill's, which puts a bot in a queue before any walk.
    void EnsureChromieTime(Player* bot);

    /// The timeline `Bot.ChromieTime.Expansion` currently resolves to (0 = the policy
    /// puts no bot into one). A bot whose live record is this one is on the *policy's*
    /// timeline, not on a value an operator chose - which is what lets the finder's
    /// per-wait era match tell the two apart (see `BotLfgMgr`).
    int32 GetChromieTimePolicyExpansion() const { return _chromieTimeExpansion; }

    /// One `scene:TriggerServerEvent("<Name>")` of a scene package's Lua (SceneScriptText.db2), in source order.
    /// \a DelayMs is the sum of the script's `Wait(<s>)` calls before it; \a WaitFor names the
    /// `WaitForTrigger("<x>")` the script blocks on before it (empty when none).
    struct SceneTriggerEvent
    {
        std::string Name;
        uint32 DelayMs = 0;
        std::string WaitFor;
    };
    /// The trigger events a client playing \a sceneScriptPackageId sends, in source order (nullptr when none).
    std::vector<SceneTriggerEvent> const* GetSceneTriggerEvents(uint32 sceneScriptPackageId) const;
    /// A bot has no client to run a scene's Lua: `SceneMgr::Update` calls this every tick for each scene playing
    /// to a bot, \a elapsedMs after it started. Sends every trigger event of the scene's package that is due
    /// (index \a nextEvent onward) through `WorldSession::HandleSceneTriggerEvent`, the handler of a client's
    /// CMSG_SCENE_TRIGGER_EVENT, and logs `Bot '<n>' scene <SceneId> trigger '<NAME>'` for each. The core never
    /// sends a scene a trigger, so a `WaitForTrigger` is passed once the script's waits before it have run.
    /// @return true once every event was sent: the scene may then be completed like a client completes it.
    bool PlayBotSceneTriggers(Player* bot, uint32 sceneInstanceId, SceneTemplate const* sceneTemplate, uint32 elapsedMs, uint32& nextEvent) const;

    /// The AreaTrigger.db2 entries on \a mapId whose shape holds the point (\a x, \a y, \a z), by the
    /// test `Player::IsInAreaTrigger` makes for \a bot standing there: its phase (PhasingHandler::InDbPhaseShift) and
    /// the shape (sphere, box, polygon, cylinder) at that point. Read from `_areaTriggerIndex`; appended to \a out.
    void FindAreaTriggersAt(Player const* bot, uint32 mapId, float x, float y, float z, std::vector<AreaTriggerEntry const*>& out) const;

    /// `.bots view <bot>`: the \a observer's client camera rides \a bot through `Player::SetViewpoint` (the far
    /// sight Mind Vision sets: ActivePlayerData::FarsightObject, the bot's shared vision list, visibility from the
    /// bot's position). `UpdateViews` keeps it there across the bot's map changes: the bot's removal from the world
    /// ends the viewpoint (`Unit::RemoveFromWorld`), and once the bot is on another map or instance the observer
    /// is teleported to it in GM mode (the `.appear` route) and the viewpoint is set again. World thread only.
    void StartView(Player* observer, ObjectGuid botGuid);
    /// `.bots view off`: forget the observer's view and end its viewpoint. False when it had none.
    bool StopView(Player* observer);
    /// The bot the observer's view follows (Empty when none).
    ObjectGuid GetViewedBot(ObjectGuid observer) const;

    /// The per-instance controllers of the bot dungeon runs (`BotInstanceController`), by instance id. Any thread.
    BotInstanceRegistry& GetInstanceRegistry();

private:
    std::unique_ptr<BotInstanceRegistry> _instanceRegistry;
    /// One `.bots view` observer: the bot it rides and the next time a follow teleport may be tried.
    struct BotView
    {
        ObjectGuid Bot;
        uint32 NextTeleportMs = 0;
        bool Attached = false;
        bool Waiting = false;
    };
    /// Every 250 ms on the world thread: re-establish each observer's viewpoint on its bot (see `StartView`).
    void UpdateViews();
    std::unordered_map<ObjectGuid, BotView> _views;   // keyed by the observing player, dropped when it logs out or stops viewing; bot-state: lock world-thread
    uint32 _nextViewUpdateMs = 0;

    /// Build `_sceneTriggerIndex`: SceneScriptPackage -> SceneScriptPackageMember (OrderIndex order, child packages
    /// inlined) -> SceneScript chain (NextSceneScriptID) -> SceneScriptText, parsed once (Initialize; read-only afterwards).
    void BuildSceneTriggerIndex();
    std::unordered_map<uint32, std::vector<SceneTriggerEvent>> _sceneTriggerIndex;

    BotMgr();

    /// The character half of a creation: every gate `EnsureCharacter` passes, the
    /// row queued, both commits started and left pending. \a creation already
    /// carries the account ids and the name; on return it is `Ready` (with `Guid`),
    /// failed (`Error`) or `Pending`. Shared by `EnsureCharacter` (which then waits)
    /// and `BeginBotCreation` (which does not).
    void BeginCharacterCreation(BotCharacterCreation& creation, uint32 gameAccountId, uint32 bnetAccountId,
        std::string const& bnetEmail, std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
        std::string const* gameAccountName = nullptr);
    /// The account allocation's steps (`RequestBotAccount`): the account list, the accounts holding characters, a new
    /// account's commit and its id read back.
    void AllocateBotAccount();
    void FinishBotAccount(std::string error, uint32 gameAccountId = 0, std::string const& gameAccountName = {});

    /// (Re-)resolve `Bot.ChromieTime.Expansion` (an era, a record id, or off).
    void ResolveChromieTimePolicy();

    /// The resolved timeline; 0 = do not touch a bot's timeline.
    int32 _chromieTimeExpansion = 0;
    /// The raw setting the resolved timeline came from (so a change is logged once).
    std::string _chromieTimeSetting;
    /// Next `Bot.ChromieTime.Expansion` re-read (`.reload config` reaches it).
    uint32 _nextChromieTimePolicyMs = 0;
    ~BotMgr();

    /// Spawn the test bot described by the Bot.Test.* config options.
    void SpawnTestBot();

    /// Drive the client's teleport acknowledgement for \a bot when one is pending
    /// (no-op otherwise). A socket-less session never sends
    /// `CMSG_MOVE_TELEPORT_ACK`, which is what applies a near teleport and clears
    /// `TeleportState::WaitingForTeleportAck`; without it a bot does not move and
    /// no later teleport is accepted.
    void AcknowledgeTeleport(Player* bot, WorldSession* session, bool waitForGround = false);

    /// Answer the resurrection request a bot is carrying (no-op when it has none,
    /// or when the one it has was already used).
    ///
    /// This is the third member of the "the client never says X" family the two
    /// helpers above belong to: a resurrection request is handed to the *client*
    /// (`Spell::SendResurrectRequest` -> `CMSG_RESURRECT_RESPONSE`) and a
    /// socket-less session never answers it, so the bot would lie dead with the
    /// request pending forever - and the corpse rules would hold its corpse
    /// behind it (`BotAI::HandleCorpseRecovery`). The answer is fed through the
    /// core's own handler on the bot's session (`WorldSession::
    /// HandleResurrectResponse`), so the guards are the core's own: the player
    /// must be dead, the request must be *by* the resurrecter it names, and the
    /// encounter's single combat-resurrection charge is spent by that same path
    /// (`InstanceScript::UseCombatResurrection`, the game's one-battle-res-per-
    /// encounter allowance). It ends in `Player::ResurrectUsingRequestData()`,
    /// which moves the bot onto the resurrecter's own stored location - the
    /// in-place dungeon resurrection, never the entrance.
    void AcceptResurrectRequest(Player* bot, WorldSession* session);

    /// Land a bot whose fall a client would have ended.
    ///
    /// `MotionMaster::MoveFall` - reached when a fly or disable-gravity aura comes off
    /// (`SetCanFly(false)`, `SetDisableGravity(false)`) or when a player dies in the air - sets
    /// MOVEMENTFLAG_FALLING on a *player* and returns: the fall and its landing are the client's,
    /// and only its movement packets clear the flag again. A socket-less bot never sends one, so
    /// the flag stays until the next teleport resets the movement flags, and every reader of
    /// `Unit::IsFalling` treats the bot as airborne meanwhile - `LFGMgr::TeleportPlayer` refuses the
    /// dungeon finder's teleport with LFG_TELEPORT_RESULT_FALLING, which a teleport alone could clear.
    /// The same "the client never says X" stand-in as `AcknowledgeTeleport`: once no fall or jump is
    /// under way (no falling spline, not UNIT_STATE_JUMPING) and the bot stands within
    /// BOT_LANDED_HEIGHT_YD of the floor under it (or in water, or on a transport's deck), the flag
    /// is cleared (`Unit::SetFall(false)`) and a `Travel.fall.landed` row is written. A bot higher
    /// than that with no spline would have fallen on a client: it is sent down to the floor on a
    /// falling spline (`Travel.fall.started`, what `MotionMaster::MoveFall` does for a creature),
    /// and lands when that spline ends. A bot higher than that on a live spline of its own (a walk,
    /// a flight leg) keeps the flag until the spline ends or brings it near the floor.
    void LandFromFall(Player* bot);
    /// A jump (Heroic Leap) or charge stopped mid-air by a stun or death leaves a socket-less bot hanging
    /// where the spline was finalized; this drops it to the floor as a client's gravity would.
    void LandFromStoppedLeap(Player* bot);

    /// Continue a taxi flight that has reached a map boundary.
    ///
    /// A flight whose path changes maps ends its spline at the map end, and the
    /// only thing that continues it is the client's `CMSG_MOVE_SPLINE_DONE` -
    /// `HandleMoveSplineDoneOpcode` reads the boundary off the flight generator and
    /// teleports the player onto the next map. A socket-less bot never sends that
    /// packet, so the flight would stand at the boundary forever; this does the
    /// handler's own work (no-op for a flight that stays on one map).
    void ContinueTaxiAtMapBoundary(Player* bot);

    /// Report the AreaTrigger.db2 entries the bot walks into and out of, as a client does.
    ///
    /// A game client tests its own position against every AreaTrigger.db2 entry on its map each frame and
    /// sends `CMSG_AREA_TRIGGER` (Entered on entry, not Entered on exit) whatever the player is doing; the
    /// server credits exploration objectives, rested state, scripts and teleports only from that packet.
    /// This is the bot's stand-in for that check and the only place the framework sends the packet: at most
    /// every AREA_TRIGGER_SCAN_MS per bot it tests the entries on the bot's map (and its visible terrain-swap
    /// maps) with `Player::IsInAreaTrigger`, the handler's own containment test, and drives
    /// the core's area-trigger handler for every change. Skipped in flight and mid-teleport; the set
    /// is cleared on a map change and starts empty, so a bot that lands inside a trigger reports it.
    /// A teleport trigger (an areatrigger_teleport row) is confirmed when a later scan finds the bot outside
    /// it; while the bot still stands in an unconfirmed one, its enter is re-sent every
    /// AREA_TRIGGER_PORT_RETRY_MS, at most AREA_TRIGGER_PORT_RETRIES times (a refused or undone port).
    void ReportAreaTriggers(Player* bot, WorldSession* session);
    /// The client's answer to a PlayerChoice (SMSG_DISPLAY_PLAYER_CHOICE -> CMSG_CHOICE_RESPONSE): a choice open on
    /// a bot that is a specialization choice (`BotSpecMgr::ChooseSpecChoiceResponse`) is answered through
    /// `WorldSession::HandlePlayerChoiceResponse` with the response its spec pick stands for, then closed.
    void AnswerPlayerChoice(Player* bot, WorldSession* session);
    /// The client's end of a movie (SMSG_TRIGGER_MOVIE -> CMSG_COMPLETE_MOVIE): a movie the core started on a bot
    /// (`Player::GetMovie`) is completed through `WorldSession::HandleCompleteMovie` once it has played for
    /// BOT_MOVIE_HOLD_MS, so `PlayerScript::OnMovieComplete` runs as it does for a client.
    void CompleteBotMovie(Player* bot, WorldSession* session);
    std::unordered_map<ObjectGuid::LowType, std::pair<uint32 /*movie*/, uint32 /*startMs*/>> _botMovieStart;   // bot-state: teardown BotMgr::StopBot
    mutable std::mutex _botMovieMutex;
    /// Build `_areaTriggerIndex` from sAreaTriggerStore (Initialize; read-only afterwards).
    void BuildAreaTriggerIndex();

    struct IndexedAreaTrigger
    {
        AreaTriggerEntry const* Entry = nullptr;
        float MinX = 0.0f, MaxX = 0.0f, MinY = 0.0f, MaxY = 0.0f;   // horizontal bounding box (unbounded for polygons)
    };
    /// AreaTrigger.db2 entries per ContinentID.
    std::map<uint32, std::vector<IndexedAreaTrigger>> _areaTriggerIndex;
    struct AreaTriggerPresence
    {
        uint32 MapId = 0;
        uint32 NextScanMs = 0;
        std::vector<uint32> Inside;         // trigger ids the bot stands in, as last reported
        uint32 LastTeleportTrigger = 0;     // the teleport trigger that last moved the bot ...
        uint32 LastTeleportMs = 0;          // ... and when (the re-entry loop detector)
        uint32 PortPendingTrigger = 0;      // a teleport trigger entered and not yet seen left (its port is unconfirmed) ...
        uint32 PortRetryMs = 0;             // ... when its enter is re-sent if the bot still stands in it ...
        uint32 PortRetries = 0;             // ... and how many re-sends it has had
    };
    /// World thread only (BotMgr::Update and LogoutBot).
    std::map<ObjectGuid, AreaTriggerPresence> _areaTriggerPresence;   // bot-state: teardown BotMgr::StopBot

    /// Load a bot's persisted goal into the cache; if it has no row yet,
    /// derive the default and persist it. Called from LoginBot.
    void LoadBotGoal(ObjectGuid guid, std::vector<QueryCallback>& reads);
    void ApplyStoredGoal(ObjectGuid guid, PreparedQueryResult result);
    /// Write the goal to `character_bot_goal`.
    void SaveBotGoal(ObjectGuid guid, BotGoal goal);

    /// Load a bot's persisted guide-route cursor into the cache. Called from
    /// LoginBot, before the bot enters the world.
    void LoadBotRoute(ObjectGuid guid, std::vector<QueryCallback>& reads);
    void ApplyStoredRoute(ObjectGuid guid, PreparedQueryResult result);

    /// Load the known quest defects of `bot_problematic_quests` into
    /// `_botProblems` (once, from Initialize).
    void LoadBotProblems();

    /// Composed in-memory key of a ledger row: "quest:reason:race:class". The
    /// database primary key is the same tuple, so the set mirrors the table.
    static std::string MakeProblemKey(uint32 questId, std::string const& reason, uint8 race, uint8 botClass);

    std::map<ObjectGuid, WorldSession*> _botSessions;   // bot-state: teardown BotMgr::RunTeardown
    /// The answers a client would have given since the last map update, for every bot session; a bot new in the world gets its AI.
    void SettleBotSessions();
    /// Enter the queued bot characters into the world until the tick's login budget is spent.
    void DrainBotLogins();
    struct QueuedBotLogin
    {
        ObjectGuid Guid;
        WorldSession* Session = nullptr;
        std::shared_ptr<SQLQueryHolderBase> Holder;
        uint32 QueuedMs = 0;
    };
    std::deque<QueuedBotLogin> _queuedLogins;   // bot-state: teardown BotMgr::RunTeardown
    /// The stored goal, route cursor and rotation of a bot logging in, on their way from the database: it enters the world
    /// once they are in (`DrainBotLogins`). World thread only.
    std::map<ObjectGuid, std::vector<QueryCallback>> _loginReads;   // bot-state: teardown BotMgr::RunTeardown
    /// The bot login and logout time spent in this world tick, reset at the top of Update.
    uint32 _loginTickSpentUs = 0;
    uint32 _loginTickBudgetUs = LOGIN_TICK_BUDGET_MIN_US;
    /// The self-bots (a client's session the AI drives), a subset of `_botSessions`; guarded by _selfBotMutex.
    std::map<ObjectGuid, WorldSession const*> _selfBots;   // bot-state: teardown BotMgr::RunTeardown
    mutable std::mutex _selfBotMutex;
    /// Every manager's per-bot state of \a guid, stopped in BOT_TEARDOWN order (the pool's own entry
    /// only for a pool bot's logout).
    void RunTeardown(ObjectGuid guid, Player* player, std::string_view reason, bool withPool);
    /// Game accounts whose character row is queued but not yet committed: the row is invisible to
    /// `AccountMgr::GetCharactersCount` until then, so `EnsureBotGameAccount` must not hand the account out
    /// again. The weak pointer expires when `FinishCharacterCreation` (or an abandoned creation) drops the pending row.
    /// `ReleasedSeq` is the `_accountSeq` value `FinishCharacterCreation` stamped once the commit completed: an asynchronous
    /// characters query numbered at or below it may have read its snapshot before the commit, so it cannot clear the hold.
    struct PendingAccount
    {
        std::weak_ptr<BotPendingCharacter> Pending;
        uint64 ReleasedSeq = 0;
    };
    std::map<uint32, PendingAccount> _pendingCreationAccounts;
    uint64 _accountSeq = 0;
    /// The asynchronous account allocations (`RequestBotAccount`): the queue, the one in flight, its callbacks, the game
    /// accounts tickets hold until their character is begun, and the Battle.net index a new account in flight takes.
    /// Every synchronous path (`EnsureBotGameAccount`) skips the reserved accounts and the index in flight.
    std::deque<std::shared_ptr<BotAccountTicket>> _accountQueue;
    std::shared_ptr<BotAccountTicket> _accountInFlight;
    QueryCallbackProcessor _accountQueries;
    AsyncCallbackProcessor<TransactionCallback> _accountCommits;
    std::set<uint32> _reservedAccounts;
    std::pair<uint32, uint16> _allocatingIndex = { 0, 0 };   // (Battle.net account, index) of the account being created
    /// Bots whose bag pass (`EnsureBotBags`) has completed: it ran at a moment
    /// the bot could actually take items (alive, out of combat - the core's own
    /// CanEquipItem gate), so there is nothing left to retry for this session.
    /// A bot that logs in dead keeps running the pass each tick until it is
    /// resurrected, and the guid leaves the set on logout so the next login
    /// re-runs the pass (which is idempotent - that is what makes a relog safe).
    std::set<ObjectGuid> _bagsEnsured;   // bot-state: teardown BotMgr::StopBot
    /// `.bots delete` of an online bot: logged out without a save, erased by Update() once its
    /// session has left World and a grace period has passed (the session's last async writes).
    struct PendingBotDelete
    {
        ObjectGuid Guid;
        uint32 AccountId = 0;
        std::string Name;
        uint32 NotBeforeMs = 0;
    };
    std::vector<PendingBotDelete> _pendingDeletes;
    /// The queued step logouts of bots a Dungeon Finder wait holds, run by `Update` once the hold drops.
    std::vector<std::pair<ObjectGuid, char const*>> _heldLogouts;   // bot-state: kept world-thread a held bot's deferred step logout; an entry for a bot no longer logged in is dropped by Update
    mutable std::mutex _gmLoginHoldMutex;
    // bot-state: teardown BotMgr::StopBot
    std::set<ObjectGuid> _gmLoginHold;  // guarded by _gmLoginHoldMutex
    void EraseBot(ObjectGuid guid, uint32 accountId, std::string const& name);
    /// Bots whose resurrect request was answered but whose stand-up has not landed
    /// yet: `Player::ResurrectUsingRequestData` starts the world port (or the near
    /// teleport) first and the revive follows when it completes, so the guid is
    /// held from the answer (`BotMgr::AcceptResurrectRequest`) until the bot is
    /// actually alive - that transition is where the stand-up line is printed
    /// once. It never outlives the request: a bot that is alive, or whose request
    /// is gone, leaves the set.
    std::set<ObjectGuid> _resurrectAnswered;   // bot-state: teardown BotMgr::StopBot
    /// A bot seen JUMPING/CHARGING -> {cause, fall launched, launch time ms}; guarded by _tablesMutex.
    struct LeapMark { char const* cause; bool falling; uint32 startMs; uint32 launches; };
    std::map<ObjectGuid, LeapMark> _leapMarks;   // bot-state: teardown BotMgr::StopBot
    /// Persisted goal per bot, mirroring `character_bot_goal`.
    std::map<ObjectGuid, BotGoal> _botGoals;   // bot-state: teardown BotMgr::StopBot
    /// Persisted guide-route cursor per bot, mirroring `character_bot_route`.
    std::map<ObjectGuid, BotRouteCursor> _botRoutes;   // bot-state: teardown BotMgr::StopBot
    /// Known quest defects of `bot_problematic_quests`, as MakeProblemKey
    /// strings. Loaded once at Initialize; a miss means "first sighting".
    std::set<std::string> _botProblems;
    /// Guards _botGoals/_botRoutes/_bagsEnsured/_resurrectAnswered/_botProblems, written from the map-update threads (bot AI ticks) and the login path.
    mutable std::recursive_mutex _tablesMutex;
};

#define sBotMgr BotMgr::instance()

#endif // TRINITYCORE_BOT_MGR_H
