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

#ifndef TRINITYCORE_BOT_LFG_MGR_H
#define TRINITYCORE_BOT_LFG_MGR_H

#include "Define.h"
#include "LFG.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include <array>
#include <map>
#include <mutex>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <vector>

struct BotPoolIdleMember;
class Player;

/// One bot a wait's fill is creating. Defined in
/// `BotLfgMgrFill.cpp`; the manager holds it and advances it one phase per sweep.
struct BotLfgGeneration;

/// Per-bot LFG snapshot for `.bots dungeon status`.
struct BotLfgStatus
{
    ObjectGuid Guid;
    std::string Name;
    /// `lfg::LfgState` of the bot (NONE when it is not using the finder).
    uint8 State = 0;
    uint8 OldState = 0;
    /// The role the finder holds for it (`lfg::LfgRoles`). Only meaningful while
    /// the bot is in an LFG state.
    uint8 Roles = 0;
    /// The dungeon the bot queued for (0 when nothing is selected).
    uint32 DungeonId = 0;
    /// The join proposal waiting for this bot's answer, or 0.
    uint32 ProposalId = 0;
    /// The role this manager queued the bot with, so the command can show what
    /// the queue's own bookkeeping may not have (0 when the bot is not ours).
    uint8 AssignedRole = 0;
    /// The dungeon this manager queued the bot for, and whether it is part of the
    /// `Bot.Dungeon.QueueWithoutPlayer` party rather than a waiting human's fill.
    uint32 AssignedDungeonId = 0;
    bool AssignedSelfQueue = false;
    /// The bot's live Chromie Time record (0 = no timeline), and the timeline a
    /// wait fill moved it off (0 = this manager did not move it). The second is the
    /// value the bot goes back to when it leaves the finder.
    uint32 EraRecordId = 0;
    uint32 EraRestoreRecordId = 0;
};

/// One waiting player and the fill the manager computes for them. `BotLfgMgr::PlanFill` produces it read-only and
/// `.bots dungeon status`/`plan` print it: without it the *human* half of the
/// queue - what the wait resolved to, what it still needs and why a fill is
/// short - is invisible server-side.
struct BotLfgFillPlan
{
    /// The waiting player, and whether it is a bot. The automatic sweep only ever
    /// plans for a real player; `.bots dungeon plan <name>` also accepts a bot,
    /// which is how the composition can be exercised with no client around.
    ObjectGuid HumanGuid;
    std::string HumanName;
    bool HumanIsBot = false;
    /// Its `lfg::LfgState` and the roles the finder holds for it.
    uint8 HumanState = 0;
    uint8 HumanRoles = 0;
    /// The entry the player itself picked. A random category stays a category
    /// here (that is what `GetSelectedDungeons` holds).
    uint32 SelectedDungeonId = 0;
    bool SelectedIsRandom = false;
    /// What the *queue* holds for it: the random category expanded to its
    /// concrete dungeons, each already filtered against the player's own locks.
    /// Empty when the guid is not in the queue at all.
    lfg::LfgDungeonSet ResolvedDungeons;
    /// The concrete dungeon the bots are queued for, and which rule picked it.
    uint32 TargetDungeonId = 0;
    bool TargetFromConfig = false;
    /// The target dungeon's expansion (an `Expansions` value - the very bit the
    /// finder's era gate tests against the bots' `ChromieTimeExpansionMask`). A
    /// display aid for the command's fill line: a `Member::EraRecordId` on the
    /// chosen bots is the era match that answers it.
    uint8 TargetExpansion = 0;
    /// The composition this fill means to add: `1 tank + 1 healer + 3 damage`
    /// minus what the wait already covers (the waiting players and the bots a
    /// previous sweep queued for the same dungeon).
    uint32 NeededTanks = 0;
    uint32 NeededHealers = 0;
    uint32 NeededDamage = 0;
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        uint8 Role = 0;
        /// The Chromie Time record a fill has to put this bot into before its
        /// individual `JoinLfg`, so that the finder's era gate lets it queue the
        /// target dungeon (0 = the bot already qualifies). The gate is evaluated at
        /// the join and an already-queued bot is never re-validated, so the timeline
        /// has to be right *before* the join and is put back only when the bot
        /// leaves the finder.
        uint32 EraRecordId = 0;
    };
    /// The bots this manager already has in the queue for that dungeon, and the
    /// ones this plan would add now.
    std::vector<Member> Queued;
    std::vector<Member> Chosen;
    /// One line per online bot it passed over, "<name>: <why>".
    std::vector<std::string> Passed;
    /// The bots the fill has to *create*: one per slot the
    /// eligible pool cannot cover at all. The class is chosen for the missing role
    /// *and* the pool's own class census (the `ChrSpecialization` role map, i.e. the
    /// very table `AllowedLfgRoles` is built from), the level is the waiting human's
    /// own - inside the dungeon's band, and at delta 0 from them, by construction -
    /// and the era is the policy's (`Bot.ChromieTime.Expansion`), so the fill's own
    /// era match then covers the dungeon.
    ///
    /// `PlanFill` only computes this list. `FillPlayer` queues the requests and
    /// `ProcessGenerations` advances them over the following ticks: a character
    /// creation's two database commits must not be waited on inside the world tick.
    struct Generated
    {
        /// The slot it is created for (one `lfg::PLAYER_ROLE_*` bit).
        uint8 Role = 0;
        uint8 Class = 0;
        /// The race it is created as, already resolved for the *waiting player's*
        /// faction: the finder queues the two teams separately, so a bot of the other
        /// one could never be matched with this wait (see `PlanGeneration`).
        uint8 Race = 0;
        /// The class's display name, resolved where the pick happens so a command
        /// need not touch the DB2 store.
        std::string ClassName;
        uint8 Level = 0;
        /// How many bots of that class the pool's census held when it was picked - 0
        /// for a class the pool holds none of, for a role the finder asks for.
        uint32 Census = 0;
    };
    /// The offline pool members this plan would put back online instead of creating
    /// a character: one per short slot no *online* candidate
    /// could cover, carrying the member and the slot it is drafted for. Only a slot
    /// no offline member matches reaches `ToGenerate`, and a member already tried
    /// for this wait (`_reuseTried`) is never drafted twice.
    struct Woken
    {
        ObjectGuid Guid;
        std::string Name;
        /// The slot it is drafted for (one `lfg::PLAYER_ROLE_*` bit).
        uint8 Role = 0;
        uint8 Class = 0;
        uint8 Race = 0;
        uint8 Level = 0;
    };
    std::vector<Woken> ToWake;
    std::vector<Generated> ToGenerate;
    /// True when `ToGenerate` is not empty although the pool sits at or above
    /// `Bot.AutoLogin.Max`. The cap bounds *idle* pool growth, so it never blocks a
    /// wait: the created bot is held online for the wait
    /// (`BotPoolMgr::SetBotHeld`) and the cap takes it back once the wait releases
    /// its seat. The flag is a note for the command, never a block.
    bool GeneratingAboveCap = false;
    /// Why the short slots are *not* created although the pool cannot cover them
    /// (empty when generation is either not needed or what the plan does): no class
    /// can fill the role (no specialization, no compiled rotation, no race of the
    /// waiting player's faction), or a bot already created for the slot was never
    /// seated (a data gap the fill cannot use, so no second one is created for it).
    std::string GenerateBlocked;
    /// Why the plan adds nothing (or fewer slots than it needs); empty when the
    /// current sweep can add everything that was missing.
    std::string Reason;
    /// True once the chosen bots were actually joined to the queue.
    bool Applied = false;
};

/// Dungeon Finder controller for server-side bots.
///
/// A bot has no client, so it never sends `CMSG_DF_JOIN` and never answers
/// `SMSG_LFG_PROPOSAL` / `SMSG_LFG_ROLE_CHECK_UPDATE`. This manager drives the
/// same state machine from the bot's own AI tick instead, through `LFGMgr`'s
/// entry points - it never builds or sends a packet:
///
///   * **The human half (the fill slice).** A slow sweep over the online
///     *non-bot* players finds the ones waiting in the finder (`GetState ==
///     LFG_STATE_QUEUED`), reads what the queue resolved their entry to
///     (`LFGMgr::GetQueuedDungeons`, the one place a random category's concrete
///     dungeon is observable) and queues the missing composition - `1 tank + 1
///     healer + 3 damage` minus what the wait already covers - as **individually
///     queued bots**, so the finder merges them with the human exactly as it
///     merges two real players. `Bot.Dungeon.DungeonId = 0` follows the waiting
///     player's own dungeon; a non-zero id keeps the fixed-dungeon behaviour.
///     The candidate pool is gated by the finder's own lock map
///     (`LFGMgr::GetLockedDungeons`), so a bot outside the dungeon's level band
///     - or one already using the finder - is reported as the reason rather than
///     silently joined and refused. A fill whose wait resolves (the group forms,
///     or the human leaves) is `LeaveLfg`ed so no bot lingers.
///   * **The era match.** The finder's era gate
///     (`ChromieTimeExpansionMask` vs the dungeon's expansion, `LFGMgr.cpp`)
///     refuses a mixed-timeline party, and it is read *at the join* - an entry
///     already in the queue is never re-validated. So a bot whose timeline does
///     not cover the wait's target dungeon is moved into a timeline that does,
///     right before its own `JoinLfg`, and put back on the timeline it came from
///     only when it leaves the finder (the release below, the logout, or the
///     tick that first sees it in no LFG state at all - never while it waits). The
///     target dungeon decides the era (not the human's category id, which is a
///     category), the bot's home era stays whatever `Bot.ChromieTime.Expansion`
///     put it in, and a timeline an operator chose by hand is never moved (see
///     `EraRecordToQueue`).
///   * **The self-queue half (the queue half).** With
///     `Bot.Dungeon.Enabled` and `Bot.Dungeon.QueueWithoutPlayer` (the flag that
///     lets an all-bot party exercise the path with no human waiting) it picks an
///     eligible party of `Bot.Dungeon.PartySize` bots and queues each of them
///     individually for `Bot.Dungeon.DungeonId` with 1 tank / 1 healer / rest
///     damage, the composition `LFGQueue::CheckGroupRoles` accepts for a 5-man.
///     With a list of dungeon ids it keeps `Bot.Dungeon.PartiesPerDungeon`
///     parties queued for each; every attempt starts the list at the next id
///     and seats at most one group's composition of new members per dungeon, so
///     an over-committed pool is shared evenly rather than drained by the first
///     ids of the list.
///     The finder itself merges those solo queue entries into one group. "Eligible"
///     includes the finder's own lock map for that dungeon - the `ContentTuning`
///     level band and the Chromie Time era mask among its rows - so the party this
///     half builds is one the join accepts, and the "only N/M are eligible" line
///     names which gate actually excluded the rest.
///   * **Handshakes.** Each tick it answers the join proposal
///     (`GetActiveProposalIdForPlayer` -> `UpdateProposal`) and any role check a
///     bot is pending on (`IsRoleCheckPending` -> `UpdateRoleCheck`): the bots it
///     queued with the role it queued them with, and the bots of a party whose
///     *own* join started the check with the role the party's composition leaves
///     for them (`FitRoleCheckRole`, the same 1/1/3 fit the self-queue half uses).
///     The answer is *deferred* to the bot's next tick, never issued from inside
///     `LFGMgr::AddProposal`/`LFGMgr::Update` where the proposal and role-check
///     tables are mid-iteration, and it carries a small deterministic per-bot
///     stagger so a party does not answer in the same tick.
///   * **The stuck watchdog (`Bot.Dungeon.StuckSeconds`).** `LFGMgr::MakeNewGroup`
///     writes `LFG_STATE_DUNGEON` for the group *and* every member, and `_SaveToDB`
///     persists it, so `GroupMgr::LoadGroups` resurrects the state on the next
///     boot (`Group::LoadGroupFromDB` -> `LFGMgr::_LoadFromDB` -> `SetState`, and
///     `Group::LoadMemberFromDB` -> `SetupGroupMember` for every member). A group
///     whose run ended while the process was down therefore comes back *saying it
///     is in a dungeon* with every member standing on the mainland: nothing
///     re-validates the claim, and both gates a fill candidate passes - "not in a
///     group" and "not using the finder" - refuse the bot forever. Each tick this
///     manager therefore asks the core's own question - does the bot's LFG group's
///     dungeon resolve to the map it is actually standing on, the test
///     `LFGPlayerScript::OnMapChanged` makes - and a contradiction that outlives the
///     grace window (the moment the state is written is *before* the teleport lands)
///     is cleared: a bot-only stale group is disbanded through the core's own path
///     (`Group::Disband` -> `OnDisband` -> `LFGMgr::RemoveGroupData`, which drops the
///     `groups` / `group_member` / `lfg_data` rows too), and a bot in a group this
///     manager must not touch is `LeaveLfg`ed on its own. Either way the state stops
///     lying and the bot returns to the fill candidate pool.
///
/// Every join is re-checked against the LFG state afterwards: `LFGMgr::JoinLfg`
/// rejects silently (a deserter or cooldown aura, a battleground queue, the
/// level/gear/timeline locks) and the state is the only diagnostic it leaves.
class TC_GAME_API BotLfgMgr
{
public:
    /// The seats a shutdown kept (`bot_lfg_seat_restore`), read once at startup.
    void LoadSavedSeats();
    static BotLfgMgr* instance();

    BotLfgMgr(BotLfgMgr const&) = delete;
    BotLfgMgr(BotLfgMgr&&) = delete;
    BotLfgMgr& operator=(BotLfgMgr const&) = delete;
    BotLfgMgr& operator=(BotLfgMgr&&) = delete;

    /// The whole finder layer, once per world tick, on the world thread (from BotMgr::Update,
    /// before sMapMgr->Update). `bots` is every online bot; those not in the world
    /// are skipped. Runs the global sweeps once and the per-bot steps for each bot.
    void WorldTick(std::vector<Player*> const& bots);

    /// Forget a bot's per-bot state on logout. `shutdown` is a logout of the
    /// worldserver's own shutdown (`BotMgr::Shutdown`): a bot whose finder state is
    /// `dungeon` / `finished-dungeon` then keeps its seat spec and era, and its seat
    /// and pending restore are saved in `bot_lfg_seat_restore` for its next login.
    void StopBot(ObjectGuid guid, bool shutdown = false);
    /// A stage file has taken \a guid (`BotStageMgr`, a created or reused bot): its finder run since its last
    /// staging no longer holds it back from the self-queue, and a seat a shutdown kept for it
    /// (`bot_lfg_seat_restore`, not yet adopted) is dropped, so its next login takes the stage's goal and group
    /// instead of the old run's seat.
    void OnBotStaged(ObjectGuid guid);

    /// A stage reuses \a guid while the finder run of an earlier stage still holds it: the members of \a block
    /// (the stage's finder group) that are in \a guid's LFG group leave that run through `LeaveDungeonRun`,
    /// alive and out of combat, so the stage's group enters a fresh one. A group with a real player's session in
    /// it is left as it is. World thread. @return the number of bots released.
    uint32 ReleaseStagedRun(ObjectGuid guid, std::vector<ObjectGuid> const& block);

    /// A member of a stage's finder group that stands in an instance without a group is sent out: it logged in
    /// there after `ReleaseStagedRun` took it from its run while offline, and the invite refuses a target in
    /// another copy of the leader's map. World thread. @return true when \a bot was in one.
    bool LeaveStrayInstance(Player* bot);
    /// How many teardown-tagged members still hold \a guid; \a kept receives the kept-tagged ones
    /// (`_savedSeats`, `_seatRows`). World thread, like every table here.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// The finder has just *sent* a join proposal to \a guid:
    /// called from `LFGMgr::Update` at the moment `SendLfgUpdateProposal` would
    /// reach a real client, for every candidate of a new proposal. A server-side
    /// bot has no socket to answer with, so this is where its manager learns of the
    /// proposal at the send. It
    /// never answers here: the proposal table is mid-iteration. Only a bot's guid is
    /// recorded; a real player's own client answers for them.
    void OnProposalReceived(ObjectGuid guid, uint32 proposalId);
    /// A stage file's `finder` group: the group `leader` leads enters finder dungeon `dungeonId` at once, made
    /// into the finder's LFG group with every member accepted (`LFGMgr::MakeGroupFromPremade`), without the queue
    /// or a proposal wait. 0 = the first `Bot.Raid.DungeonId` raid finder wing that takes a raid's size, or the
    /// first `Bot.Dungeon.DungeonId` for a party. The roles are the members' specs, checked against the
    /// dungeon's role counts. Writes one `Group.finder.instant` row (`ms` from `blockEndMs` to the join) and
    /// the outcome or the refusal's reason to `reply`. World thread only.
    bool EnterStagedGroup(Player* leader, uint32 dungeonId, uint32 blockEndMs, std::string& reply);

    /// The groups a stage file formed, by group guid: a `finder` group (`instanceMap` 0) and an `instance` group
    /// (the map its line entered). The all-bot teardown of `CheckHumanDungeonRuns` skips them, and an `instance`
    /// group's run is driven without an LFG state (`BotInstanceController::IsDrivingRun`). An entry is dropped when its
    /// group disbands (`CheckHumanDungeonRuns`' sweep) or its run ends (`BotInstanceController::EndRun`). Each
    /// add and drop writes one `bots` log line. Any thread.
    /// \a travel: the group is not placed; its members travel to the map's entrance and walk in (`BotWalkInOrders::UpdateWalkIn`).
    void RegisterStagedGroup(ObjectGuid group, uint32 instanceMap, std::string const& how, bool travel = false);
    void DropStagedGroup(ObjectGuid group, std::string const& why);
    bool IsStagedGroup(ObjectGuid group) const;
    /// The map of a registered `instance` group, else 0.
    uint32 GetStagedInstanceMap(ObjectGuid group) const;
    /// The map a registered `travel` group walks into, else 0.
    uint32 GetStagedTravelMap(ObjectGuid group) const;

    /// `LFGMgr::TeleportPlayer` refused the teleport into \a groupGuid's run to bot \a guid for a
    /// state of the bot's own that ends by itself, and kept it in the group: its own teleport was
    /// still pending (`Player::TeleportTo` refuses a second one; \a reason "teleport_pending"), it was
    /// falling or jumping (LFG_TELEPORT_RESULT_FALLING; "falling", "jumping") - or
    /// `LFGMgr::MakeNewGroup` skipped the bot because a cross-map teleport had taken it out of the
    /// world ("out_of_world"). Called on the world thread; only records the bot - the re-send happens
    /// on the bot's own tick (`RetryRefusedLfgTeleport`). A repeat refusal keeps the attempts already
    /// spent.
    void OnLfgTeleportRefused(ObjectGuid guid, ObjectGuid groupGuid, char const* reason);

    /// The LFG state of every logged-in bot, for `.bots dungeon status`.
    std::vector<BotLfgStatus> GetStatus() const;

    /// The primary specialization \a guid goes back to when it leaves the
    /// finder (0 = none pending). Read by the loot keep layer so a seated bot does
    /// not vendor the weapons of the spec it returns to.
    uint32 GetPendingRestoreSpec(ObjectGuid guid) const;

    /// Whether the finder holds \a guid: this manager queued or seated it (`_assignment`), a
    /// spec restore is parked for it (`_deferredSpecRestore`), a shutdown kept its seat for
    /// the next login (`_savedSeats`), or `LFGMgr` has it in any state but none. Read by the
    /// solo spec rule on map workers; every writer of these tables runs on the world thread
    /// outside `sMapMgr->Update`.
    bool IsFinderOwned(ObjectGuid guid) const;

    /// The live fill computation for every *real* player waiting in the finder
    /// (`lfg::LFG_STATE_QUEUED`), recomputed read-only for `.bots dungeon status`
    /// so the command always shows what the next sweep would do.
    std::vector<BotLfgFillPlan> GetHumanPlans();

    /// The fill one player would get: what its wait resolved to, what it still
    /// needs and which bots can supply it. Read-only - it queues nothing.
    BotLfgFillPlan PlanFill(Player* human) const;

    /// `PlanFill` plus queueing each chosen bot individually. This is the sweep's
    /// apply step and what `.bots dungeon fill <name>` calls.
    BotLfgFillPlan FillPlayer(Player* human);

    /// Stable English name of an `lfg::LfgState` value ("queued", "proposal", ...),
    /// for the command output and the logs. Deliberately not the localized
    /// `lfg::GetStateString`, which a log line cannot be grepped for.
    static char const* LfgStateName(uint8 state);

    /// The single Dungeon Finder role this manager can name for \a guid:
    /// the role it queued the bot with (one exact bit), else - for a bot
    /// of a human's premade party, which this manager never queued - the role the
    /// finder holds for it once its LFG state is settled. 0 when there is no role
    /// at all, or when several are declared: the caller resolves one role to one
    /// spec (`BotRotationMgr::GetRoleSpec`) and cannot pick from a mask.
    ///
    /// The gear manager reads this instead of keeping a copy of the assignment,
    /// so there is one answer to "which seat is this bot in".
    uint8 GetSettledRole(ObjectGuid guid) const;
    /// The dungeon \a guid's seat is for: the dungeon of the finder group the bot is in, else the
    /// dungeon this manager queued the bot for, else the one concrete dungeon it selected.
    /// 0 when none resolves.
    uint32 GetSeatDungeon(ObjectGuid guid) const;
    /// The role held for a player by the finder or by this manager
    /// (`lfg::LfgRoles`): the finder's own record first (it holds the role a real
    /// client declared and the one a seated fill was given), else the role this
    /// manager queued the bot with. 0 when neither knows one. Works for a human
    /// party member too - the finder holds their role and this manager never
    /// queued them.
    uint8 GetRole(ObjectGuid guid) const;
    /// `GetRole` for a member in the world: the role its LFG group holds for it (`Group::GetLfgRoles`, set when
    /// the finder made the group) first, then `GetRole(guid)`. `PLAYER_ROLE_LEADER` is masked out.
    uint8 GetRole(Player const* member) const;

    /// The role a stage file's `finder_role` gives \a guid for the finder (one `lfg::LfgRoles` bit), apart from
    /// its specialization; 0 when the stage gave none. Kept until the bot is staged again (`OnBotStaged`).
    uint8 GetStagedFinderRole(ObjectGuid guid) const;
    /// Set (or, with 0, clear) \a guid's staged finder role. World thread (the stage runner).
    void SetStagedFinderRole(ObjectGuid guid, uint8 role);
    /// The role \a bot queues as: its staged finder role, else the role its specialization fills (one bit,
    /// 0 below the specialization level or on the `Initial` spec).
    uint8 QueuedRole(Player const* bot) const;
    /// The roles \a charClass can declare to the finder (`lfg::LfgRoles` bits, the leader bit included):
    /// the class's specializations' roles, as the finder's own `FilterClassRoles` builds them.
    static uint8 ClassFinderRoles(uint8 charClass);

    /// Whether the class can fill the healer role at all: any of its
    /// specializations is a healer one (`BotLfgMgr::AllowedLfgRoles`, the mirror
    /// of the finder's own `FilterClassRoles`). A warrior, a warlock, a mage and
    /// the rest have no heal specialization and can therefore never be taken for
    /// the party's healer by the role gate.
    static bool ClassCanFillHealer(Player const* bot);

    /// Whether a party member holds the tank role: the role the finder (or this
    /// manager) holds for it says `PLAYER_ROLE_TANK`, or its specialization is a
    /// tank one. The healer's target picker heals the tank
    /// first, and this is the one definition of who that is.
    bool IsPartyTank(Player const* member) const;

    /// Whether `bot`'s level makes it a legitimate member of a party running
    /// `dungeonId` for `human`. Two gates, and the reason is
    /// always spelled out for the plan's `passed:` lines:
    ///
    ///  * the dungeon's own level band, resolved the way the finder's join gate
    ///    resolves it (`DB2Manager::GetContentTuningData` of the dungeon's
    ///    `ContentTuningID`, with the candidate's own Chromie Time conditional
    ///    flags) - the same `[MinLevel..MaxLevel]` `LFGMgr::GetLockedDungeons`
    ///    refuses a join with, so a candidate this refuses could never have
    ///    queued the dungeon in the first place;
    ///  * `Bot.Dungeon.MaxLevelDelta` levels *above the waiting human*. The
    ///    instance's content is scaled to the party, so a bot ten levels above
    ///    the human is not a valid Dungeon Finder match even when the dungeon's
    ///    own band (a leveling dungeon's band can span 15..70) admits it. The
    ///    bound is one-sided on purpose: a bot below the human is scaled up by
    ///    the content, exactly like a retail LFG member, and only the ones above
    ///    trivialize (or, if they lead, endanger) the run.
    bool CandidateLevelFits(Player const* bot, Player const* human, uint32 dungeonId, std::string& why) const;

    /// Re-validate a real player's LFG dungeon claim the way
    /// `CheckStuckDungeonState` re-validates a bot's: a
    /// `LFG_STATE_DUNGEON` / `LFG_STATE_FINISHED_DUNGEON` that the core's own
    /// `inLfgDungeonMap` test contradicts, while the player is in **no** LFG
    /// group (they left the run), held for `Bot.Dungeon.StuckSeconds`, is
    /// cleared - and the deserter/random-cooldown auras of that vanished run
    /// with it, because the finder refuses a join while they are up and the run
    /// they were earned from no longer exists. Without it a player who left a
    /// run whose teardown did not run is shown a dungeon group by their own
    /// client and is invisible to the fill - the live case this fixes.
    void CheckStuckHumanState(Player* human);

    /// Watch the LFG dungeon runs real players are in and react when one of them
    /// loses its human. Two shapes:
    ///
    ///  * a tracked run whose human left the group (or the world): with
    ///    `Bot.Dungeon.QueueWithoutPlayer` the bots left behind re-queue in the
    ///    finder to find the roles the party is missing, or they leave the run
    ///    too - through the core's own roll-out and with the deserter debuff
    ///    removed, so they are immediately available to another fill;
    ///  * with `QueueWithoutPlayer = 0` (bots only dungeon to fill a human), any
    ///    dungeon run whose members are **all** bots is by definition one whose
  ///    human is gone - including one resurrected from a persisted `lfg_data`
  ///    row before this process ever saw the human - so it is abandoned the same
  ///    way. This is the stateless half, and what frees a bot pinned in an
  ///    abandoned run (which `CheckStuckDungeonState` cannot see: its claim is
  ///    backed by the map it is standing on).
    void CheckHumanDungeonRuns();

    /// Tear down the dungeon runs a restart resurrected, and any other run the
    /// finder still claims but no session is in.
    /// `GroupMgr::LoadGroups` + `LFGMgr::_LoadFromDB` bring back the
    /// `groups` / `group_member` / `lfg_data` rows of a run whose teardown never
    /// ran, and `Group::LoadMemberFromDB`'s `SetupGroupMember` hands every member
    /// the `DUNGEON` state the row was written with. Two faces of one row:
    ///
    ///  * every bot of the group that logged in where it was saved - inside the
    ///    run's own map - holds a claim `CheckStuckDungeonState`'s first condition
    ///    reads as satisfied (the map *is* that dungeon's), so nothing ever clears
    ///    it; its guide route stays frozen ("inside instance map N with nobody to
    ///    follow") and it is out of every fill's candidate pool;
    ///  * the group itself is a live entry for the finder: a real player who was
    ///    its member is put back into it at login (the `group_member` row), and
    ///    their own queue join takes `LFGMgr::JoinLfg`'s *group* branch - the one
    ///    path that queues this group for the dungeon its `lfg_data` row names and
    ///    teleports its members into it.
    ///
    /// The runs this acts on are decided from evidence the sweep can recompute,
    /// never from a bookkeeping flag: every member is a bot this process drives,
    /// the finder's state is `DUNGEON`/`FINISHED_DUNGEON`, no driver owns the group
    /// (`BotInstanceController::IsDrivingGroup`), and no real player *session* is in the
    /// party. A run a real player is connected to - live, or a restored one they
    /// are rejoining - is left alone, wherever they stand; the rest are torn down
    /// through the core's own roll-out (`LeaveDungeonRun`, which also sends the
    /// bots out of the instance) once `Bot.Dungeon.StuckSeconds` has passed with
    /// no member moving on the run's map, which deletes the rows, clears every
    /// member's state and puts the bots back on the mainland.
    void CheckResurrectedLfgRuns();

    /// The throttled sweep of the finder's own stale records (`CheckResurrectedLfgRuns`),
    /// run whichever way `Bot.Dungeon.Enabled` is set: a persisted run whose human
    /// never came back is not a queueing decision, and with the queueing half off
    /// nothing else in this layer runs at all.
    void UpdateFinderJanitor();

    /// Take the bots out of a dungeon run through the core's own roll-out
    /// (`Group::RemoveMember` with `GROUP_REMOVEMETHOD_DEFAULT`, so no deserter is
    /// cast), clearing the LFG assignment, any in-flight teleport and the two
    /// dungeon auras of the run they are leaving - the finder leave
    /// (`LFGGroupScript::OnRemoveMember` -> `LFGMgr::LeaveLfg`) included - and then
    /// make sure each of them is *out of the instance* too
    /// (`SendBotOutOfInstance`, the return-home path). `why` is carried
    /// into every member's own leave line.
    ///
    /// The finder janitor's teardown of an abandoned run calls this; so does
    /// `BotCompletionOrders`' ending phase, which is the same departure for a run that
    /// *finished* its dungeon (leaving a run is one path, and a completion must not
    /// need a second one).
    void LeaveDungeonRun(ObjectGuid ggroupId, std::vector<ObjectGuid> const& bots, std::string const& why);

    /// A dead bot a stage takes over stands up at full health, without resurrection sickness.
    static void RaiseForStage(Player* bot);

    /// The map-thread entry point (BotCompletionOrders::UpdateEnding/LeaveOnHumanLeash, BotRecoveryOrders' wipe bound
    /// run on MapUpdate.Threads workers). `LeaveDungeonRun` writes `_assignment`, `_staleDungeonSinceMs`
    /// and `_fills` and removes group members, so the map side only appends the request here and
    /// `WorldTick` drains it on the world thread (one tick later). Safe from any thread.
    void QueueLeaveDungeonRun(ObjectGuid ggroupId, std::vector<ObjectGuid> const& bots, std::string const& why);

    /// Drop the assignments of bots that are no longer in the finder at all, so a
    /// bot that left a run stops being counted as covering a slot (and stops
    /// showing a `wait fill` marker it no longer holds) - the state that made a
    /// group one member short look already filled.
    void PruneStaleAssignments();

    /// Create the bots a wait needs, when the pool cannot cover
    /// the wait's slots: every piece exists in the framework, and this is the half
    /// that puts them in the right order from inside the world tick. `PlanFill`
    /// resolves *what* to create (`BotLfgFillPlan::ToGenerate`), `FillPlayer` queues
    /// the requests (`QueueGeneration`) and `ProcessGenerations` - a step per human
    /// sweep, never per bot - walks each one through:
    ///
    ///   * **the character**: `BotMgr::BeginBotCreation` (the shared Battle.net
    ///     account, a dedicated game account, the character row with its bags) whose
    ///     two commits are *polled* (`CharacterCreationCommitted`), never waited on;
    ///   * **the roster row and the login**: `BotPoolMgr::RegisterBot` +
    ///     `BotMgr::LoginBot`, once the character exists ("logged in");
    ///   * **the level**: the waiting human's own, applied with `Player::GiveLevel`
    ///     to the live bot - the dungeon's own band already admits the human (the
    ///     finder queued them) and the delta is 0, so both of `CandidateLevelFits`'
    ///     gates hold by construction. Deliberately *after* the login: a level
    ///     written into the row before it is a race the login's query holder can lose;
    ///   * **the era**: the policy's (`BotMgr::EnsureChromieTime`), applied right
    ///     away rather than at the AI's next throttle window. The fill's own era match
    ///     then moves it if the dungeon's era differs;
    ///   * **the seat**: `ApplyFill` is the one place that seats a bot (era match,
    ///     individual join, assignment, fill bookkeeping), so a generated bot is a
    ///     candidate like any other and the request simply makes sure this wait's fill
    ///     is not throttled. The request then waits for the seat and gives up on it
    ///     after `BOT_LFG_GENERATION_SEAT_TIMEOUT_MS`: the bot exists, is in the
    ///     roster and stays a pool member either way, and the request is what stops a
    ///     second one from being created for the same slot.
    ///
    /// `Bot.AutoLogin.Max` never stops a wait from being served: the bot created
    /// at or above the cap is *held* online for the wait
    /// (`BotPoolMgr::SetBotHeld`) and the cap takes it back when the wait releases
    /// the seat - see `PlanGeneration`, `SyncPoolHolds`.
    void ProcessGenerations();
    /// Queue one request per planned slot that no request already in flight for the
    /// same wait covers, and log what is being created.
    void QueueGeneration(BotLfgFillPlan const& plan);

    /// One step of one request (see `ProcessGenerations` for the phases). Returns
    /// true when the request is finished with - its bot is seated, it gave up on the
    /// seat, or the wait is gone - and it should be dropped; false when the next
    /// sweep should advance it again.
    bool AdvanceGeneration(BotLfgGeneration& request);

private:
    /// Apply `Bot.Dungeon.QueueWithoutPlayer` to a dungeon run that has lost its
    /// human: re-queue it (`RequeueDungeonRun`), or take the bots out of it
    /// (`LeaveDungeonRun`) when the re-queue is not what the config asks for or
    /// the finder refuses it. `humanName` is empty for the stateless all-bot case.
    void ResolveHeadlessDungeonRun(Group* group, std::string const& humanName, uint32 dungeonId,
        std::vector<ObjectGuid> const& bots, std::string const& why);
    /// Re-queue an existing LFG dungeon group for its own dungeon through
    /// `LFGMgr::JoinLfg`'s group branch (the only path that starts a role check
    /// for a whole party), so the finder looks for the roles the party is
    /// missing. False when the finder refused the join.
    bool RequeueDungeonRun(Group* group, uint32 dungeonId, std::vector<ObjectGuid> const& bots);
    /// Make sure a bot the roll-out above took out of a run is *out of the
    /// instance* too (and remember it for `CheckBotsSentOut`). `LFGMgr::TeleportPlayer
    /// (player, true)` sends a member to the battleground entry point it entered the
    /// run through, which is a no-op for a bot that logged in where it was saved
    /// (inside the run's map): it never entered through a portal, so it has no entry
    /// point - the state "inside with no group
    /// and no LFG state at all" (`Bot 'X' is online at (..., ..., ...) map 2515`
    /// with LFG state `none` after the teardown). `when` names the moment for
    /// the log ("after the run ended", "while parked inside it").
    void SendBotOutOfInstance(Player* bot, std::string const& when);
    /// One attempt of that, for a bot on an instance map: false while the attempt
    /// could not be made (a teleport is already in flight) so the caller keeps it
    /// for the next sweep. A bot still on a dungeon map when nothing is in flight
    /// goes to its homebind, so it rejoins the mainland and its route resumes.
    bool SendBotOutOfInstanceIfStuck(Player* bot, std::string const& when);
    /// Retry, once per sweep, for every bot a roll-out left on an instance map.
    void CheckBotsSentOut();
    /// Send a bot that is *already* parked inside an instance out of it: on a
    /// dungeon map, in no group and in no LFG state, and not moving for
    /// `Bot.Dungeon.StuckSeconds`. That is the residue of a roll-out that never
    /// moved it (a bot left standing in The Azure Vault with LFG state `none`) or of a group removed around it.
    /// No fill can see it, its guide route stays frozen ("inside instance map N with
    /// nobody to follow"), and nothing else in the framework moves a bot that is
    /// not in a run. A grouped bot, and one that is moving, is never touched.
    void CheckBotsLeftInInstances();

private:
    BotLfgMgr() = default;
    ~BotLfgMgr() = default;

    /// Answer an outstanding LFG role check. A bot this manager queued answers
    /// with the role it queued it with; a bot in a party whose *own* join started
    /// the check answers with the role the party's composition leaves for it
    /// (`FitRoleCheckRole`), never with `PLAYER_ROLE_LEADER`.
    void AnswerRoleCheck(Player* bot);
    /// Take the specialization the bot's LFG role needs.
    ///
    /// The role comes from this manager's own assignment (one bit, exact) or,
    /// for a bot it did not queue - a member of a human's premade party that
    /// answered the role check - from the finder's own record once its state is
    /// settled (`LFGMgr::UpdateRoleCheck` ends by storing the role
    /// `CheckGroupRoles` narrowed the hybrid declarations to). No role, no spec:
    /// a bot that is not using the finder is never respecced, so the open-world
    /// questing path is untouched, and so is a bot below the specialization
    /// unlock level (`BotRotationMgr::ApplyRoleSpec` gates both).
    void ApplyQueuedRoleSpec(Player* bot);
    /// Answer an outstanding join proposal for the bot, deferred and staggered.
    void AnswerProposal(Player* bot);
    /// Queue (or re-queue) the party's missing members for `Bot.Dungeon.DungeonId`,
    /// drawn only from the bots the finder's own lock map accepts for that dungeon
    /// (`LFGMgr::GetLockedDungeons`: the level band, the era mask, gear, ...), so the
    /// attempt loop cannot draft-and-refuse the same bots forever and the shortfall
    /// line names the gate that caused it. With several
    /// configured ids the attempt asks each in turn, starting one id further down
    /// the list every attempt (`_queueRotation`), and each takes at most one
    /// group's composition of new seats.
    void QueueParty();
    /// Re-queue the all-bot LFG groups of `dungeonId`'s self-queue members that sit in their dungeon
    /// (`LFG_STATE_DUNGEON`) with fewer than `groupSize` members, through `RequeueDungeonRun`: the finder
    /// searches only the missing roles. One `Group.finder.refill` row per decision; a refusal backs the group off.
    void RefillShortDungeonRuns(uint32 dungeonId, uint32 groupSize, uint32 now);
    /// One configured dungeon's share of `QueueParty`. With
    /// `oneGroupPerAttempt` (a `Bot.Dungeon.DungeonId` list of more than one id)
    /// the attempt seats at most one group's composition of new members - its
    /// tanks, healers and damage, each capped by the dungeon's quota - so the
    /// candidate pool is shared out a group at a time between the dungeons
    /// instead of going to whichever one is asked first.
    /// \a pool picks the candidates: `AnyBot` (the `Bot.Dungeon.DungeonId` queue: every online bot, a raiding
    /// bot excluded while `Bot.Raid.Enabled` is on) or `Raiding` (the `Bot.Raid.DungeonId` queue: only the
    /// bots whose goal is `Raiding` at the maximum level, `Bot.Raid.PartiesPerWing` groups of the wing's own
    /// composition, the `Bot.Dungeon.PartiesPerDungeon`/`PartySize` overrides not applied).
    /// A candidate is seated in the role its current spec fills; a slot that stays open for
    /// `BOT_LFG_OFF_SPEC_WAIT_MS` takes a candidate of another spec its class can play.
    enum class QueuePool : uint8 { AnyBot, Raiding };
    void QueuePartyFor(uint32 dungeonId, uint32 now, bool oneGroupPerAttempt, QueuePool pool = QueuePool::AnyBot);
    /// Queue the max-level raiding bots for every `Bot.Raid.DungeonId` wing (`Bot.Raid.Enabled`), through
    /// `QueuePartyFor` with the `Raiding` pool; its own attempt clock, independent of
    /// `Bot.Dungeon.QueueWithoutPlayer`.
    void QueueRaids();
    /// Queue each fully formed premade raid (not a finder group) led by a max-level raiding bot for the first
    /// `Bot.Raid.DungeonId` wing that takes its size: one `JoinLfg` from the leader, with the group's own role check.
    void QueuePremadeRaids(std::vector<Player*> const& bots);
    struct PremadeRaid
    {
        uint32 Members = 0;         // the membership the settle time runs for
        uint32 SinceMs = 0;
        uint32 RetryAfterMs = 0;
        bool Queued = false;        // the group was seen in the finder
    };
    std::map<ObjectGuid, PremadeRaid> _premadeRaids;   // group -> watch; pruned every sweep; bot-state: lock world-thread
    /// A `Group.finder.candidate` row for `bot`, written only when its (verdict, reason) for `dungeonId` differs
    /// from the last one written for it (the queue attempt runs every 5 s).
    void EmitCandidate(Player* bot, uint32 dungeonId, char const* verdict, char const* reason, std::string const& detail = {});
    /// The slow sweep of the human side (`BOT_LFG_HUMAN_SWEEP_INTERVAL_MS`).
    void UpdateHumanQueues();
    /// Drop the fills whose wait is over and `LeaveLfg` the bots they left in the
    /// queue (never one that made it into the group).
    void ReleaseResolvedFills();
    /// `LeaveLfg` a bot still waiting in the finder whose queue entry's dungeons
    /// intersect no live wait: `ReleaseResolvedFills` forgets a
    /// bot as soon as it is in the group, and a group that then dissolves leaves the
    /// finder handing its entry back with nothing left that owns it. Never touches a
    /// bot in a group or past the resting queue state, a fill's own stand-in, or the
    /// `QueueWithoutPlayer` party while its configured dungeon is there.
    void ReleaseUnheldQueueEntries();
    /// Join the bots a plan chose, one solo queue entry each.
    bool ApplyFill(BotLfgFillPlan& plan);

    /// Resolve the *class* a generated bot has for \a role:
    /// the classes whose specializations can declare it (`ChrSpecialization.Role`,
    /// the table `AllowedLfgRoles` is built from) *and* whose spec for that role has
    /// a compiled rotation (a class the rotation data does not cover would be created
    /// with no spec, no rotation and no role set - a bot that cannot do the job it
    /// was created for) *and* that this client can create on \a team (the finder's
    /// queues are per team). The class with the lowest \a census count wins, the
    /// lowest class id breaking a tie. 0 when no class can fill the role.
    ///
    /// \a census is the pool's class census (`BotPoolMgr::ClassCensus`) grown by the
    /// classes the wait's group already holds and by every bot the caller has already
    /// decided to create, so a wait several slots short gets several *different*
    /// classes instead of three more warriors.
    /// The offline pool member to draft for \a role before a character is created
    ///: the member whose class can declare the role with a
    /// compiled rotation (`ChrSpecialization.Role` + `BotRotationMgr::GetRoleSpec`),
    /// whose race is on the waiting player's team (the finder queues the two teams
    /// separately), whose level passes both of `CandidateLevelFits`' gates read from
    /// the character cache, and which this wait has not tried yet (\a tried) nor the
    /// finder refused recently. The lowest census count wins and the lowest class id
    /// breaks a tie, exactly like `GenerationClassFor`, so a wait several slots
    /// short gets several different classes.
    ///
    /// False - with the reason in \a why for the plan's `passed:` lines - when no
    /// offline member matches, which is what sends the slot to character creation.
    bool ReuseCandidateFor(uint8 role, std::vector<BotPoolIdleMember> const& idle,
        std::map<uint8, uint32> const& census, TeamId team, Player const* human, uint32 dungeonId,
        std::set<ObjectGuid> const& tried, uint32 now, BotLfgFillPlan::Woken& out, std::string& why) const;

    static uint8 GenerationClassFor(uint8 role, std::map<uint8, uint32> const& census, TeamId team);

    /// Work out what a short wait has to create and put it in \a plan
    /// (`ToGenerate` / `GenerateBlocked` / `GeneratingAboveCap`): one bot per slot
    /// `assign` left, with the class from the pool's census and the level of the
    /// waiting human. `Bot.AutoLogin.Max` never blocks a wait here - it only sets
    /// `GeneratingAboveCap`, because the bot created for a wait is held online for
    /// it (`BotPoolMgr::SetBotHeld`) instead of being logged straight out again.
    void PlanGeneration(BotLfgFillPlan& plan, Player const* human, uint32 wantTanks, uint32 wantHealers, uint32 wantDamage) const;

    /// Tell the pool which bots a wait holds (`BotPoolMgr::SetBotHeld`), once per
    /// human sweep: the bots a fill has seated (a wait-fill `Assignment`, never the
    /// `QueueWithoutPlayer` party's own) and the ones still being created for a wait
    /// (`_generations`). The hold is what keeps them online while the pool is at
    /// `Bot.AutoLogin.Max`, and dropping it is what puts the surplus back under the
    /// cap once no wait needs it - so the set is recomputed here rather than mutated
    /// at each of the many places an assignment can end.
    void SyncPoolHolds();

    /// How many of \a _generations have no character yet (so the pool's own count of
    /// what it holds does not include them): what `PlanGeneration`'s note has to add
    /// to the roster's enabled count when it decides whether the plan is creating
    /// above `Bot.AutoLogin.Max`.
    uint32 PendingGenerationCount() const;

    /// Clear a bot's LFG state when it claims a dungeon run the bot is demonstrably
    /// not in (the "stuck watchdog", see the class comment): a `LFG_STATE_DUNGEON` /
    /// `LFG_STATE_FINISHED_DUNGEON` that the bot's own map does not back once the
    /// `Bot.Dungeon.StuckSeconds` grace has passed. A bot-only group in that state is
    /// disbanded through the core's own path; a bot in a group this manager must not
    /// touch (one with a real member in it) is only `LeaveLfg`ed. Both put the bot
    /// back into the candidate pool a fill picks from. While another member still stands
    /// on the run's dungeon map the run is live: the bot is sent back in through
    /// `LFGMgr::TeleportPlayer` (once per run), and a bot that cannot go back
    /// is only `LeaveLfg`ed - the group is never disbanded under a live run.
    /// The ungated era-restore step, and the handshake steps (stuck check, role check, proposal,
    /// queued role spec) - both per bot, both called only from WorldTick.
    void UpdateBot(Player* bot);
    void UpdateBotHandshakes(Player* bot);
    /// `AdoptSavedSeat` makes a logged-in bot's saved seat its assignment
    /// again (role, dungeon, pending spec/era restore); `DropSavedSeat` deletes the row.
    void AdoptSavedSeat(Player* bot);
    void DropSavedSeat(ObjectGuid guid);
    void CheckStuckDungeonState(Player* bot);
    /// The name of a member of `group` other than `except` that stands on the
    /// group's LFG dungeon map (empty: none - an offline or unloaded member counts as off it).
    std::string MemberOnRunMap(Group const* group, ObjectGuid except) const;
    /// Whether the instance a member of `group` (other than `except`) stands in on the
    /// group's dungeon map has an encounter in progress - the core refuses a zone-in then.
    bool RunEncounterInProgress(Group const* group, ObjectGuid except) const;
    /// Re-send the finder's teleport into the run to a bot `LFGMgr::TeleportPlayer` refused for a
    /// state that ends by itself (`OnLfgTeleportRefused`), once the bot has settled: its own teleport
    /// done, landed (not `IsFalling`, not UNIT_STATE_JUMPING - `BotMgr::LandFromFall` ends a fall the
    /// client would have ended). The wait spends no attempt; the re-sends run before
    /// `CheckStuckDungeonState`, at most `LFG_TELEPORT_RETRIES` times, `LFG_TELEPORT_RETRY_MS` apart -
    /// well inside `Bot.Dungeon.StuckSeconds`, which stays the bound for a bot that never settles.
    void RetryRefusedLfgTeleport(Player* bot);

    /// The Chromie Time record a fill has to put \a bot into so that the finder's
    /// era gate lets it queue the dungeon \a dungeonId, or 0 when no move is needed
    /// or none is allowed. \a why always carries the reason, for the plan's per-bot
    /// lines and the logs. What it refuses to move and why is the *policy* question
    /// this half answers: a bot on the timeline `Bot.ChromieTime.Expansion` resolves
    /// to (or on one this manager moved it to for a wait) is fair game, a timeline an
    /// operator chose by hand (`.bots chromietime`, a row it saved) is not, and a
    /// bot with no timeline at all is left without one - the gate only fires on a
    /// non-zero mask, so giving it one could only take options away.
    uint32 EraRecordToQueue(Player* bot, uint32 dungeonId, std::string& why) const;

    /// The record of this client whose `ExpansionMask` covers \a expansion, or 0
    /// when it ships none: the expansion's own campaign when there is one (its
    /// mask's highest bit is that expansion), else the lowest id that carries the
    /// bit (the Classic bit has no campaign of its own - `The Cataclysm` carries it).
    static uint32 RecordCoveringExpansion(uint32 expansion);

    /// Put a bot back on the timeline a wait fill moved it off, if it moved it at
    /// all (no-op otherwise). Called only where the bot *leaves the finder*: the
    /// era gate is read at the join and a queued bot is never re-validated, so a
    /// restore while it waits would be invisible to the finder and is never done.
    ///
    /// Also puts back the primary specialization the manager's role
    /// respec moved the bot off (`Assignment::RestoreSpecId`) through
    /// `BotRotationMgr::TakeSpecialization`. A restore refused only because the bot
    /// is in combat is parked in `_deferredSpecRestore` (the assignment is erased by
    /// the callers) and retried by `UpdateBot`.
    void RestoreAfterLfg(Player* bot, ObjectGuid guid, std::string const& why);

    /// Try the spec half of a restore for \a bot (the id came from an assignment or
    /// from `_deferredSpecRestore`). @return true when nothing is left to retry.
    bool TryRestoreSpec(Player* bot, uint32 specId, std::string const& why);

    /// A bot this manager queued, and what for: the handshake paths and the
    /// status command read the role, the fill books coverage by dungeon, and
    /// `QueueParty` only ever owns the entries it tagged itself.
    struct Assignment
    {
        uint8 Role = 0;
        uint32 DungeonId = 0;
        bool SelfQueue = false;
        /// The Chromie Time record the bot was in before this manager moved it into
        /// the wait's target era (0 = it did not move it). Set at the moment of the
        /// move and consumed at the moment the bot leaves the finder - never while
        /// it is queued (see `RestoreEraAfterLfg`).
        uint32 RestoreEraRecordId = 0;
        /// The primary specialization the bot had before this manager's
        /// role respec (`ApplyRoleSpec` took a different one); 0 = it did not move
        /// it. Set once per stay (a second role respec never overwrites it) and put
        /// back where the era is (`RestoreAfterLfg`).
        uint32 RestoreSpecId = 0;
    };

    /// Restores `RestoreAfterLfg` could not do yet because the bot was in combat
    /// (guid -> the spec to go back to); retried from `UpdateBot`.
    std::map<ObjectGuid, uint32> _deferredSpecRestore;   // bot-state: teardown BotLfgMgr::StopBot

    /// `bot_lfg_seat_restore` rows read at boot and not yet adopted by a
    /// login (guid -> the seat), whether they were read, and the bots that have a row.
    std::map<ObjectGuid, Assignment> _savedSeats;   // bot-state: kept world-thread the seat a shutdown saved, adopted by the bot's next login
    std::set<ObjectGuid> _seatRows;   // bot-state: kept world-thread the bots with a bot_lfg_seat_restore row, cleared when the login adopts it
    /// Staged bots (`BotPoolMgr::IsBotStaged`) that have left a finder run since they were last staged: the
    /// dungeon and raid self-queue passes over them, so a staged roster plays the run its stage file set up and
    /// does not queue again on its own. Cleared by `OnBotStaged`.
    std::set<ObjectGuid> _stagedRunDone;   // bot-state: kept world-thread a staged bot's finished run holds over a relog until it is staged again
    /// A stage file's `finder_role` per bot (one `lfg::LfgRoles` bit): the role the bot queues and is seated as
    /// in place of its specialization's. Set by the stage's `finder_role` line, cleared by `OnBotStaged`.
    std::map<ObjectGuid, uint8> _stagedFinderRole;   // bot-state: kept world-thread a staged bot's finder role holds over a relog until it is staged again

    /// One LFG dungeon run a real player is in, as `CheckHumanDungeonRuns` tracks
    /// it: the human it belongs to, and the dungeon the run was for.
    struct HumanDungeonGroup
    {
        ObjectGuid HumanGuid;
        std::string HumanName;
        uint32 DungeonId = 0;
    };

    /// The fill running for one waiting human.
    struct HumanFill
    {
        /// One bot this fill queued, and what the fill has since seen of it.
        ///
        /// `Placed` is the record the release needs and cannot read back from the
        /// finder: it is set once a sweep sees the bot in the *wait's own*
        /// handshake (`LFG_STATE_PROPOSAL` / `LFG_STATE_ROLECHECK`). Accepting a
        /// proposal does not create the group - the group appears when the proposal
        /// resolves - so a bot that has just answered is still
        /// `LFG_STATE_QUEUED` with no group, i.e. indistinguishable from a leftover
        /// fill bot by the group pointer alone, which is how the live client's four
        /// bots were pulled out of the queue they had just been placed in. With
        /// this flag the release can tell the two apart *while the finder still
        /// holds the wait*: a placed bot is kept, an unplaced one is released. It
        /// is not the wait's liveness - that is re-read from the finder every
        /// sweep - so a placed bot is still released once the wait is really over
        ///
        struct FillBot
        {
            /// The role this fill queued the bot with.
            uint8 Role = 0;
            /// True once a sweep saw it in the wait's handshake (see above).
            bool Placed = false;
            /// True once the deliberate keep of a `Placed` bot was named in the
            /// log, so a sweep every 2 s does not repeat the line.
            bool KeptLogged = false;
        };

        /// The waiting player's name as it was when the fill started, so the
        /// release can still name the wait after the player is gone (a disconnect
        /// or a relog leaves no `Player` to read it from).
        std::string HumanName;
        uint32 TargetDungeonId = 0;
        std::map<ObjectGuid, FillBot> Bots;   // bot-state: owner HumanFill
        uint32 NextAttemptMs = 0;
        /// True once the wait itself is no longer live (cancelled, disconnected,
        /// relogged, or resolved into a group) while bots of this fill are still
        /// queued. The fill stays tracked - and is retried every sweep - until
        /// every bot is accounted for, because a join proposal that fails hands its
        /// members back to `LFG_STATE_QUEUED` and this entry is then the only thing
        /// that knows whose wait they were filling. Whether the wait is
        /// live is re-asked of the finder every sweep (its state in any of its
        /// waiting forms, or the queue entry it holds): this flag is only the
        /// fill's record that it has *said* so once.
        bool WaitOver = false;
        /// The wait's state and old state at the moment it ended (`LFGMgr::GetState`
        /// / `GetOldState` of the waiting player). This snapshot feeds the release
        /// *message* only - the release decision is taken from the finder's own
        /// current record every sweep (see `ReleaseResolvedFills`), because a
        /// snapshot of one instant is exactly what let a wait the finder was still
        /// holding read as over.
        uint8 WaitEndStateNow = 0;
        uint8 WaitEndStateWas = 0;
    };

    /// Next allowed party queue attempt (the whole party, not per bot).
    uint32 _nextQueueAttemptMs = 0;
    /// The index in the `Bot.Dungeon.DungeonId` list `QueueParty` asks first at
    /// the next attempt: with several ids it advances every attempt, so each
    /// dungeon draws from the candidate pool first in turn.
    uint32 _queueRotation = 0;
    /// Next allowed `QueueRaids` attempt.
    uint32 _nextRaidQueueAttemptMs = 0;
    /// Next allowed human sweep (the whole sweep, not per bot).
    uint32 _nextHumanSweepMs = 0;
    /// The bots this manager keeps queued: bot -> what it queued them for.
    std::map<ObjectGuid, Assignment> _assignment;   // bot-state: teardown BotLfgMgr::StopBot
    /// The dungeon `ReleaseUnheldQueueEntries` last named a bot as still
    /// intersecting a live wait for, so the 2 s sweep - and the assignment
    /// `QueueParty` rewrites every attempt - does not repeat that line. Pruned
    /// alongside `_assignment`.
    std::map<ObjectGuid, uint32> _waitKeptLogged;   // bot-state: teardown BotLfgMgr::StopBot
    /// The fills it keeps alive, one per waiting human.
    std::map<ObjectGuid, HumanFill> _fills;   // bot-state: lock world-thread
    /// Bots the finder refused (level/gear/timeline lock, deserter aura, ...) and
    /// the time before which they are not tried again, so a party with one locked
    /// member seats a replacement instead of retrying the locked bot forever.
    std::map<ObjectGuid, uint32> _refillBackoffMs;   // group -> no refill before this time; bot-state: lock world-thread
    std::map<ObjectGuid, uint32> _refusedUntilMs;   // bot-state: teardown BotLfgMgr::StopBot
    /// Proposal the bot has seen and when, so the answer is deferred (and so a
    /// *new* proposal restarts the stagger instead of reusing the old one).
    struct SeenProposal
    {
        uint32 Id = 0;
        /// When the answer began waiting for the bot's talent change to apply (0 = it has not waited).
        uint32 TalentWaitMs = 0;
    };
    std::map<ObjectGuid, SeenProposal> _seenProposals;   // bot-state: teardown BotLfgMgr::StopBot
    /// When the watchdog first saw a bot's dungeon claim contradicted by its own map
    /// (`CheckStuckDungeonState`); absent while the claim and the map agree.
    std::map<ObjectGuid, uint32> _staleDungeonSinceMs;   // bot-state: teardown BotLfgMgr::StopBot
    /// Off-map members of a live run `CheckStuckDungeonState` already sent back in,
    /// and the LFG group (the run) they were sent back into: one return per run, so a return the
    /// core ejects again (a leftover instance) cannot repeat; a second stale reading in the same
    /// group makes the member leave the run alone.
    std::map<ObjectGuid, ObjectGuid> _staleReturnTried;   // bot-state: teardown BotLfgMgr::StopBot
    /// Bots whose teleport into a run was refused for a state that ends by itself (their own
    /// teleport pending, falling, jumping), and where the re-send stands (`RetryRefusedLfgTeleport`).
    struct RefusedLfgTeleport
    {
        ObjectGuid Group;
        /// What the first refusal of this run named (`OnLfgTeleportRefused`'s reason).
        char const* Reason = "";
        uint32 Tries = 0;
        uint32 NextTryMs = 0;
    };
    std::map<ObjectGuid, RefusedLfgTeleport> _refusedLfgTeleports;   // bot-state: teardown BotLfgMgr::StopBot

    struct PendingLeave
    {
        ObjectGuid Group;
        std::vector<ObjectGuid> Bots;
        std::string Why;
    };
    struct StagedGroup
    {
        uint32 InstanceMap = 0;
        std::string How;
        bool Travel = false;
    };
    mutable std::mutex _stagedGroupsMutex;
    std::map<ObjectGuid, StagedGroup> _stagedGroups;   // bot-state: lock _stagedGroupsMutex
    std::mutex _pendingLeaveMutex;
    std::vector<PendingLeave> _pendingLeaves; // guarded by _pendingLeaveMutex; drained by WorldTick
    /// The LFG dungeon runs real players are in, group guid -> the human.
    /// Refreshed from the live sessions on every human sweep; an entry
    /// is dropped once its run is gone and acted on once its human has left it.
    std::map<ObjectGuid, HumanDungeonGroup> _humanDungeonGroups;   // bot-state: lock world-thread
    /// The resurrected runs `CheckResurrectedLfgRuns` is watching, group guid ->
    /// when the run was first seen to hold no real player's session, and where
    /// each of its members was standing then (a run whose bots are still moving is
    /// being played - a human who disconnected mid-run leaves bots that keep
    /// fighting - and is left alone).
    struct ResurrectedRun
    {
        uint32 SinceMs = 0;
        std::map<ObjectGuid, std::array<float, 3>> Positions;   // bot-state: owner ResurrectedRun
    };
    std::map<ObjectGuid, ResurrectedRun> _resurrectedRuns;   // bot-state: lock world-thread
    /// The throttled sweep of the finder's own stale records (`UpdateFinderJanitor`),
    /// which runs even with `Bot.Dungeon.Enabled` off.
    uint32 _nextJanitorSweepMs = 0;
    /// Bots a roll-out took out of a run that were still inside its instance at
    /// that moment, and when the manager first tried to send them out
    /// (`CheckBotsSentOut` retries every sweep until they are off the map).
    /// When the run ended and the instance the bot has to leave (0 = not on a dungeon map then).
    struct SendOut { uint32 SinceMs = 0; uint32 InstanceId = 0; };
    std::map<ObjectGuid, SendOut> _botsToSendOut;   // bot-state: teardown BotLfgMgr::StopBot
    /// A bot parked inside an instance in no group and in no LFG state, and where
    /// it stood when that was first seen (`CheckBotsLeftInInstances`); a bot that
    /// moves is watched afresh.
    struct ParkedBot
    {
        uint32 SinceMs = 0;
        std::array<float, 3> Position = { 0.0f, 0.0f, 0.0f };
    };
    std::map<ObjectGuid, ParkedBot> _parkedBots;   // bot-state: teardown BotLfgMgr::StopBot
    /// When the watchdog first saw a *player's* dungeon claim contradicted by
    /// their own map and group (`CheckStuckHumanState`); absent while the claim
    /// and the world agree.
    std::map<ObjectGuid, uint32> _staleHumanDungeonSinceMs;   // bot-state: lock world-thread
    /// The last "this wait cannot be filled" reason logged for a waiting player, so a
    /// sweep that keeps re-planning an unfillable wait names the reason once instead
    /// of every attempt. Keyed by the waiting player; cleared as soon as a fill for
    /// them applies (or on logout).
    std::map<ObjectGuid, std::string> _noFillReasonLogged;   // bot-state: lock world-thread
    /// The structured log's on-change state (world thread only, like every table here): the last
    /// `finder.candidate` (verdict|reason|detail) per bot and configured dungeon (`QueueParty` walks each one every
    /// attempt, so a per-bot key would flip between them), the last `finder.queue result=short` seated/size per
    /// dungeon, and the last LFG state a `finder.queue result=kept` row was written for per bot.
    std::map<std::pair<ObjectGuid, uint32>, std::string> _candidateLogged;   // bot-state: teardown BotLfgMgr::StopBot
    std::map<uint32, std::string> _shortLogged;
    /// Since when a self-queue role slot of a dungeon (role bit) has been open: the off-spec seating wait.
    std::map<std::pair<uint32, uint8>, uint32> _roleOpenSinceMs;
    /// The raiding pool's candidate set per wing (a signature of its guids) and since when it has not changed.
    struct PoolSettle
    {
        uint64 Signature = 0;
        uint32 SinceMs = 0;
    };
    std::map<uint32, PoolSettle> _poolSettle;
    std::map<ObjectGuid, uint8> _queueKeptLogged;   // bot-state: teardown BotLfgMgr::StopBot
    /// The bots this manager is creating for waits, oldest first.
    /// One entry per in-flight request, so a sweep that re-plans a wait while its bot
    /// is being created does not start a second one for the same slot.
    /// `BotLfgGeneration` is defined in the .cpp: it holds a
    /// `BotCharacterCreation`, which carries the two pending commit futures.
    std::vector<std::shared_ptr<BotLfgGeneration>> _generations;
    /// The bots this sweep asked the pool to hold (`BotPoolMgr::SetBotHeld`), so the
    /// next sweep can release the ones that stopped qualifying.
    std::set<ObjectGuid> _heldBots;   // bot-state: teardown BotLfgMgr::StopBot
    /// Slots whose generated bot was never seated within
    /// `BOT_LFG_GENERATION_SEAT_TIMEOUT_MS`, per waiting human, as an
    /// `lfg::LfgRoles` mask. `PlanGeneration` reports one instead of creating a
    /// second bot for the same slot: a bot that exists and was never seated is a
    /// data gap (`CandidateLevelFits`, the era or the finder's locks), and retrying
    /// it would grow the roster by one bot per timeout without ever filling the
    /// slot. Cleared when the wait ends (a fresh wait starts clean) and on logout.
    mutable std::map<ObjectGuid, uint8> _generationGaveUp;   // bot-state: lock world-thread
    /// Offline pool members a wait has already drafted for reuse,
    /// per waiting human: a member a reuse request woke and the fill never seated is
    /// not drafted again for the same wait - the next sweep drafts the next match,
    /// and a character is created only once the matches run out. Cleared with
    /// `_generationGaveUp` when the wait ends.
    std::map<ObjectGuid, std::set<ObjectGuid>> _reuseTried;   // bot-state: lock world-thread
};

#define sBotLfgMgr BotLfgMgr::instance()

#endif // TRINITYCORE_BOT_LFG_MGR_H
