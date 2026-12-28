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

#ifndef TRINITYCORE_BOT_POOL_MGR_H
#define TRINITYCORE_BOT_POOL_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "QueryCallback.h"
#include <map>
#include <memory>
#include <optional>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/// One persisted roster entry (`characters.character_bot_roster`): a character
/// the framework knows to be a bot, the game account it logs in on, and whether
/// the auto-login pool manages it.
struct BotRosterEntry
{
    ObjectGuid Guid;
    uint32 GameAccountId = 0;
    bool Enabled = false;
    /// A staged bot is a test's or an agent's bot. The pool never caps or sweeps
    /// it, does not count it, and logs it in only while its row is enabled.
    bool Staged = false;
    /// The saved `characters.primarySpecialization`, read with the roster
    /// and refreshed at the bot's logout, so the offline pool reuse can prefer a
    /// member whose spec already fills a role without a query per fill sweep.
    uint32 PrimarySpecialization = 0;
    /// The saved `characters.chromieTimeExpansionId` (UIChromieTimeExpansionInfo record), read with
    /// the roster and refreshed at logout and by an offline `.bots chromietime`, so the offline reuse can
    /// predict the era the member logs in with.
    uint32 ChromieTimeExpansionId = 0;
    /// The average equipped item level saved at the bot's last logout (`character_bot_roster.avg_item_level`),
    /// 0 = not known.
    float AverageItemLevel = 0.0f;
};

/// Alliance race/class coverage of the roster (`Bot.AutoLogin.CoverCombinations`).
struct BotPoolCoverage
{
    uint32 Covered = 0;
    uint32 Total = 0;
    std::vector<std::pair<uint8, uint8>> Missing;
};

struct BotPoolStatus
{
    bool Active = false;
    uint32 Min = 0;
    uint32 Max = 0;
    uint32 RosterSize = 0;
    uint32 Enabled = 0;
    uint32 Online = 0;
    /// Enabled bots the pool asked to log in that have no player yet.
    uint32 Pending = 0;
};

/// One offline member of the pool the Dungeon Finder fill can put back online
/// instead of creating a character: the character-cache view of
/// a roster bot that has no session. The fill matches the three keys itself -
/// class, race and level - the same three Voidspark's JIT-reuse query matches on.
struct BotPoolIdleMember
{
    ObjectGuid Guid;
    std::string Name;
    uint8 Class = 0;
    uint8 Race = 0;
    uint8 Level = 0;
    /// The saved primary specialization (`BotRosterEntry::PrimarySpecialization`).
    uint32 PrimarySpecialization = 0;
    /// The saved Chromie Time record (`BotRosterEntry::ChromieTimeExpansionId`), 0 = none.
    uint32 ChromieTimeExpansionId = 0;
    /// The saved average equipped item level (`BotRosterEntry::AverageItemLevel`), 0 = not known.
    float AverageItemLevel = 0.0f;
};

/// Persisted bot roster + auto-login pool.
///
/// The roster is the framework's list of bots: per bot character it records the
/// game account the bot logs in on and whether the pool should keep it online,
/// so the framework does not have to re-derive "which characters are bots" from
/// the shared Battle.net account on every start. Bots created by the framework
/// (`.bots create`, the pool itself) are registered as they are created, and
/// the existing bot characters of the shared Battle.net account are adopted at
/// startup, so pre-existing bots appear in the roster without manual SQL.
///
/// The pool is a *reconciler*: every few seconds it compares the roster with the
/// live bot sessions and
///  * logs in a bot of the desired online set that has no session -- the
///    relogin-on-disconnect path (a session dropped by the world, a login that
///    never produced a player, a bot enabled in the DB while the server runs);
///  * logs out a bot the roster disabled while it was online, so a `.bots
///    logout` (which writes that state) is never undone by the pool;
///  * tears down a login that never produced a player and retries it with a
///    growing backoff, parking the bot after repeated failures so a character
///    that cannot enter the world does not spin forever.
///
/// The desired online set is the first `min(Max, enabled)` bots in roster (guid)
/// order, which makes the reconcile deterministic: a wanted bot with no session
/// is logged in, and an enabled bot that is online beyond the set (Max was
/// lowered, an operator logged one in by hand) is logged out, so `Max` is a hard
/// cap rather than a target that can overshoot while logins are still loading.
///
/// `Bot.AutoLogin.Min`/`Max` size the pool: `Min` bots are created (random
/// `NameGen.db2` names) while the roster holds fewer enabled bots than that, and
/// at most `Max` are kept online (`0` = no cap). Both `0` leaves the pool
/// inactive and keeps the single-bot `Bot.Test.CharacterName` path. `Max` (and
/// the active flag) are re-read together with the roster, so a `.reload config`
/// resizes the pool without a restart -- a lower `Max` logs the surplus out, a
/// higher one brings more bots up -- while `Min`'s creation step only runs at
/// startup, where creating characters is safe.
///
/// `Max` bounds *idle* pool growth, not the bots that are doing work for a real
/// player. The Dungeon Finder fill (`BotLfgMgr`) therefore *holds* a bot it has
/// seated in a waiting player's queue -- and the one it is still creating for
/// that wait -- with `SetBotHeld`: a held bot is beyond the cap but is neither
/// logged out for it nor left offline (the reconcile logs a held bot with no
/// session back in, so a seat survives a dropped session). The hold is dropped
/// with the seat, so the cap takes the surplus back as soon as no wait needs it.
/// The fill also drafts a bot the pool had parked, not only one it is capped out
/// of: `WakeMember` holds a character of the roster that has no session and issues
/// its login, and the hold is what keeps the reconcile from treating a parked row
/// as an administrative exclusion for as long as a real player's wait needs it.
class TC_GAME_API BotPoolMgr
{
public:
    static BotPoolMgr* instance();

    BotPoolMgr(BotPoolMgr const&) = delete;
    BotPoolMgr(BotPoolMgr&&) = delete;
    BotPoolMgr& operator=(BotPoolMgr const&) = delete;
    BotPoolMgr& operator=(BotPoolMgr&&) = delete;

    /// Called once from BotMgr::Initialize(): load the persisted roster, adopt
    /// the existing bot characters of the shared Battle.net account and, when
    /// the framework is enabled and `Bot.AutoLogin.Min`/`Max` configure a pool,
    /// create the missing bots and log in up to `Max` of them.
    void Initialize();
    /// Called every world tick from BotMgr::Update(): reconcile the roster with
    /// the live sessions, and judge the logins the pool issued.
    void Update(uint32 diff);
    /// Called on world shutdown: stop reconciling so the teardown logout of
    /// every bot is not immediately undone.
    void Shutdown();

    /// Add/refresh a bot in the roster. A bot the framework creates is enabled;
    /// an entry that already exists keeps its `enabled` flag. `staged` registers the
    /// bot staged in the same row write.
    void RegisterBot(ObjectGuid guid, uint32 gameAccountId, bool staged = false);

    /// Enable (or disable) a bot in the roster, persisting it. Enabling resets
    /// the pool's retry bookkeeping so the bot is logged in immediately.
    void SetBotEnabled(ObjectGuid guid, uint32 gameAccountId, bool enabled, char const* by, std::string_view why);
    bool IsBotEnabled(ObjectGuid guid) const;
    bool IsInRoster(ObjectGuid guid) const;
    /// Set (or clear) the staged mode of a roster bot, persisting it. False when the roster does not hold it.
    bool SetBotStaged(ObjectGuid guid, bool staged);
    bool IsBotStaged(ObjectGuid guid) const;

    /// Drop a deleted bot from the in-memory roster and its login/hold bookkeeping
    /// (`.bots delete`; the caller deletes the roster row).
    void ForgetBot(ObjectGuid guid);

    /// Hold (or release) a bot beyond `Bot.AutoLogin.Max`. A held bot is not
    /// logged out for being outside the desired online set, and, if it has no
    /// session, is logged back in like one inside it: `Max` bounds idle pool
    /// growth, and a bot serving a real player's wait is not idle. The caller is
    /// the Dungeon Finder fill, which holds a bot from the moment it is created
    /// for a wait until the wait releases its seat; releasing the hold puts the
    /// bot back under the cap, so the steady state is `Max` again. A bot the
    /// roster disables (`.bots logout`, a park after repeated login failures)
    /// loses the hold: an administrative decision outranks the wait. A hold the
    /// fill placed on a *parked* bot to serve a wait (`WakeMember`) is the one that
    /// outlives the row's own `enabled = 0` for as long as the wait needs it, and the
    /// park applies again the moment the hold is dropped.
    void SetBotHeld(ObjectGuid guid, bool held);
    bool IsBotHeld(ObjectGuid guid) const;

    /// Record that a login for \a guid has been issued by someone other than the
    /// pool -- the wait fill's own `BotMgr::LoginBot`, which runs inside the world
    /// tick -- so the reconcile does not judge the session while it is still
    /// resolving and issue a second login on top of it. The pool's usual
    /// grace/retry/backoff then applies to that login like to one it issued.
    void MarkBotLoginIssued(ObjectGuid guid);

    /// Record the login/logout timestamp of a bot in the roster (no-op for a
    /// character the roster does not know).
    void MarkBotLogin(ObjectGuid guid);
    /// `primarySpecialization`, `chromieTimeExpansionId` and `averageItemLevel` are the bot's
    /// spec, timeline and average equipped item level at the logout, kept for the offline pool reuse.
    /// The game account \a gameAccountId exists with this name under this Battle.net account.
    void NoteGameAccount(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, std::string const& name);
    /// The name of a game account. False when there is none.
    bool GameAccountName(uint32 gameAccountId, std::string& name);
    void MarkBotLogout(ObjectGuid guid, uint32 primarySpecialization, uint32 chromieTimeExpansionId, float averageItemLevel);
    /// Refresh a roster member's saved Chromie Time record after an offline write.
    void SetRosterChromieTime(ObjectGuid guid, uint32 chromieTimeExpansionId);
    /// The Pool entry of BotMgr::LogoutBot's teardown list counts 0 teardown-tagged members; \a kept
    /// receives how many kept-tagged ones hold \a guid (`_roster`, `_logins`, `_held`). World thread.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    bool IsActive() const { return _active && !_stopped; }
    BotPoolStatus GetStatus() const;

    /// Which Alliance race/class pairs the roster holds a bot for (every roster bot,
    /// enabled or not); the one enumeration `EnsureMinimumRoster` and `.bots coverage` share.
    BotPoolCoverage GetCoverage() const;

    /// How many bots the persisted roster holds per class: the
    /// pool census a wait's fill reads to pick the class of a bot it has to create
    /// (`character_bot_roster` × `characters.class`, the class read from the
    /// character cache, which holds every character the framework knows - created,
    /// parked or online). Classes the roster holds none of are absent from the map,
    /// so a caller asking for a count reads 0, which is what it wants.
    ///
    /// A census, not the live count: a parked bot is still a bot of its class the
    /// fill can log back in, and `Max` allows exactly as many online as the roster
    /// has enabled.
    std::map<uint8, uint32> ClassCensus() const;

    /// Every roster bot the pool holds *offline* (no session), with the class, race
    /// and level the character cache reports, in roster (guid) order. The roster is
    /// the framework's own list of bots, so an offline entry is a character that
    /// already exists - bags, account and roster row included - and only lacks a
    /// session: the pool the Dungeon Finder fill reuses before it creates a
    /// character. A bot the pool is bringing online right now (a
    /// login in flight, or one backing off after a failure) is deliberately absent:
    /// it is not idle and a wake of it would fail.
    std::vector<BotPoolIdleMember> IdleMembers() const;

    /// Bring one offline roster member online for a wait, now: hold it against
    /// `Bot.AutoLogin.Max` and issue its login through the pool's own path. The
    /// Dungeon Finder fill calls this instead of creating a character; the hold is a *wait's* hold, so the caller's release (`SetBotHeld`
    /// false) returns the bot under the cap (and a parked row to parked).
    ///
    /// Works for a disabled (parked) roster row too, and never changes the row's
    /// `enabled` flag: the fill drafts a parked character for the wait and the pool
    /// parks it again when the wait releases it (the reconcile's disabled-logout and
    /// its desired-online set both exempt a held bot). False - with the reason in
    /// \a why - when the roster does not hold it, it is already online, a login for
    /// it is in flight or backing off, or the login is refused.
    bool WakeMember(ObjectGuid guid, std::string& why);

private:
    BotPoolMgr() = default;
    ~BotPoolMgr() = default;

    struct LoginState
    {
        uint32 Failures = 0;
        /// Milliseconds until the next attempt is allowed (retry backoff).
        uint32 RetryIn = 0;
        /// A login was issued by the pool and has not been judged yet.
        bool Pending = false;
        /// Milliseconds until that login is judged.
        uint32 PendingIn = 0;
        /// The bot session of the same game account the last deferral waited on (one event per holder).
        ObjectGuid DeferredHolder;
        bool Deferred = false;
    };

    /// The roster of `character_bot_roster` into `_roster`. \a wait blocks (startup); without it the rows are taken on a later tick, and
    /// only when the roster in memory did not change meanwhile.
    void LoadRoster(bool wait);
    void TakeRoster(PreparedQueryResult result);
    /// The names and Battle.net accounts of the roster's game accounts, read once at startup.
    void LoadGameAccounts();
    void ReadPoolConfig(uint32& min, uint32& max) const;
    void ReloadPoolConfig();
    void AdoptExistingBots();
    void AdoptAccount(uint32 gameAccountId, uint32& adopted);
    /// Create bots until the enabled roster holds `Min`. `budget` caps the overflow
    /// creations of one call (0 = no cap: the startup fill); the cover set runs only uncapped.
    void EnsureMinimumRoster(uint32 budget = 0);
    /// Runtime roster growth: one small batch of creations toward `Min`, paced by the world tick.
    void GrowRoster();
    /// Advance the in-flight growth creations (account ticket, character row, commit) without blocking the tick.
    void AdvanceGrowth();
    std::vector<std::pair<uint8, uint8>> AlliancePairs() const;
    void StartPool();
    void Reconcile();
    bool AttemptLogin(BotRosterEntry const& entry);
    void RecordLoginFailure(ObjectGuid guid, LoginState& state, std::string const& reason);
    void ParkBot(ObjectGuid guid, std::string const& reason, std::string const& detail, uint32 attempts, uint32 account);
    void WriteRosterRow(BotRosterEntry const& entry);
    /// The Battle.net account of a game account, from `_gameAccounts`; one not in it is read from the login database.
    bool ResolveAccountIds(uint32 gameAccountId, uint32& bnetAccountId, std::string& bnetEmail);
    uint32 CountEnabled() const;
    uint32 CountOnlineEnabled() const;
    uint32 CountPendingLogins() const;
    uint32 TargetOnline() const;

    /// Persisted roster, mirroring `character_bot_roster` (ordered by guid, so
    /// every pass works in a stable order).
    std::map<ObjectGuid, BotRosterEntry> _roster;   // bot-state: kept world-thread the persisted roster (character_bot_roster) the pool logs bots in from
    /// Retry bookkeeping per bot the pool tried to log in.
    std::map<ObjectGuid, LoginState> _logins;   // bot-state: kept world-thread the pool's login retry bookkeeping, which brings an enabled bot back after a logout
    /// Whether an entry of `_logins` may be waiting (`Pending`, `RetryIn`): with none, `Update` has nothing to count down.
    bool _loginsPaced = false;
    /// Name, and id and email of the Battle.net account, per game account: a login does not make the world thread wait for the login database.
    struct GameAccount
    {
        uint32 BnetAccountId = 0;
        std::string BnetEmail;
        std::string Name;
    };
    std::map<uint32, GameAccount> _gameAccounts;
    /// The roster reload on its way from the database, and `_rosterChanges` when it was asked for.
    std::optional<QueryCallback> _rosterRead;
    uint32 _rosterReadAt = 0;
    /// Counts every change of `_roster` made in memory.
    uint32 _rosterChanges = 0;
    /// Enabled bots that are kept online beyond `Bot.AutoLogin.Max` because a
    /// wait's fill holds them (`SetBotHeld`).
    void EraseHeld(ObjectGuid guid);
    mutable std::mutex _heldMutex;   // guards _held (read by BotQuestMgr::UpdateBot on map threads)
    std::set<ObjectGuid> _held;   // bot-state: kept _heldMutex a wait fill's hold, released by SetBotHeld, SetBotEnabled off or SetBotStaged
    uint32 _min = 0;
    uint32 _max = 0;
    bool _active = false;
    bool _stopped = false;
    uint32 _reconcileTimer = 0;
    uint32 _reloadTimer = 0;
    uint32 _growTimer = 0;
    /// One bot being created by the runtime growth: the account ticket, then the character row and its commits.
    struct GrowingBot;
    std::vector<std::shared_ptr<GrowingBot>> _growing;   // bot-state: kept world-thread creations in flight toward Min
    /// The config snapshot the pool last read; a different pointer means a reload published a new one.
    void const* _configSeen = nullptr;
    /// Race/gender rotation of the overflow creation, kept across the growth batches.
    std::map<uint8, uint32> _raceCursor;
    std::map<uint8, uint32> _genderCursor;
};

#define sBotPoolMgr BotPoolMgr::instance()

#endif // TRINITYCORE_BOT_POOL_MGR_H
