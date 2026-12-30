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

#ifndef TRINITYCORE_BOT_PREP_ORDERS_H
#define TRINITYCORE_BOT_PREP_ORDERS_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <limits>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class BotInstanceController;
class Creature;
class Group;
class InstanceMap;
class Player;
struct BotDungeonRun;

namespace BotDungeonPrepRules
{
    struct Leftover;
}

/// The preparation lane of the instance's order board: what a run's party does and waits for before it pulls. The lane
/// decides on the member's or the puller's own tick, with the controller held, issues the order (`BotOrder::PrepFields`)
/// and the member carries it out in the same tick:
///   * Quest: before the first pull a member walks to the questgiver of each pending instance-entry quest
///     (`bot_instance_entry_quest`), accepts it and turns it in;
///   * Take: before the first pull a member walks to each party object (Refreshment Table, Soulwell) a member placed, uses
///     it and waits for its item;
///   * Hold: the puller stands, bounded, while the party is not ready to go on (`Detail` names the hold): before the first
///     pull the objects and the entry quests, between pulls the healers' `ready` line, and before each walk and pull the
///     party's gather, its real player (the human leash) and, at the landing, the members still arriving (the entry settle);
///     before a boss pull the members' combat from the last pack (`settle`) and the countdown (`countdown`);
///   * Spot: during the countdown of a boss the guide walks into, each member stands on its own spot at the edge of the
///     un-engaged creatures' aggro radii.
/// Between the two, a member out of combat is stocked with drinks once and uses its carried pre-pull consumables.
class TC_GAME_API BotPrepOrders
{
public:
    /// Load `world.bot_instance_entry_quest` (map, quest, questgiver entry): the quests a bot takes from a creature
    /// standing at an instance's entrance while the run's party gathers for its first pull. Called once at world
    /// init beside `LoadEventSummoned`.
    static void LoadEntryQuests();
    /// A staged group that starts past the instance's earlier bosses (a stage block's `cleared`) has not walked past the
    /// entrance's quest givers: while \a member stands at the entrance, it takes and turns in each instance-entry quest
    /// of its map from the giver within reach, through the core's quest calls (no walk). Returns the quests rewarded
    /// now; \a missed names each quest left unrewarded and why.
    static uint32 TakeEntryQuestsAtEntrance(Player* member, std::string& missed);

    /// An object a placer put down for the run.
    struct Placement
    {
        ObjectGuid Object;
        uint32 Entry = 0;
        uint32 Item = 0;
        std::string PlacerName;
    };

    struct SightMemoEntry
    {
        ObjectGuid Member;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, Height = 0.0f;
        bool Sees = false;
    };
    struct SightMemoState
    {
        uint32 TickMs = 0;
        ObjectGuid Viewer;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, Height = 0.0f;
        float EyeZ = 0.0f;
        std::vector<SightMemoEntry> Entries;
    };
    struct GatherClock
    {
        uint32 SinceMs = 0;     // when this hold began; 0 = not holding
        uint32 AskedMs = 0;     // the last tick that asked it (a gap past BOT_DUNGEON_GATHER_HOLD_GAP_MS is a new hold)
        bool TimedOut = false;  // its bound has been spent and said
    };
    struct LinkHoldGain
    {
        float BestYd = 0.0f;
        uint32 BestMs = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;   // where it stood when it last moved BOT_DUNGEON_USE_LINK_MOVE_YD
        uint32 MovedMs = 0;
    };
    struct RegroupProbe
    {
        uint32 Ms = 0;
        bool Stranded = false;
    };

    /// The party's wait for one member far behind, over all its holds: how much of the shared bound is spent.
    struct FarWait
    {
        uint32 HeldMs = 0;
        uint32 AskedMs = 0;
        uint32 JudgedMs = 0;    // when its way was last read
        bool NeedsLink = false;
        uint32 ComesMs = 0;
        bool Told = false;      // its row of the spent bound is written
    };

    /// The party gather and hold, the human leash and the entry settle.
    struct GatherState
    {
        std::map<ObjectGuid, FarWait> Far;   // bot-state: owner GatherState - until the member is back within the gather radius
        /// When each member was last seen dead, so the next pull waits its corpse
        /// recovery out - and only that (`BOT_DUNGEON_RECOVERY_HOLD_MS`). Written on the
        /// death transition, erased the tick the member is alive again.
        std::map<ObjectGuid, uint32> RecoveringSinceMs;   // bot-state: owner GatherState
        /// True/False = what the last cohesion line said, -1 = nothing said yet.
        int8 Gathered = -1;
        uint32 CohesionReadMs = 0;          // when the shape was last measured for the row
        uint32 CohesionLogMs = 0;
        uint32 WaitLogMs = 0;
        /// The last `Group.lead.sight` row (the core's one-way, M2-blocked line of sight and the shared
        /// two-way eye test disagreeing on a member), throttled per run.
        uint32 SightLogMs = 0;
        /// The two-way eye test from the run's tank to each member (`PartyGathered`) within one world tick, keyed by
        /// the exact positions and eye heights of both: the cohesion row and the gather hold ask the same question in
        /// the tank's tick, and the second answers from this.
        SightMemoState SightMemo;
        /// The gather hold's bound. When the current hold
        /// began (the tick the pull waited for the party) and whether its bound
        /// (`Bot.Dungeon.GatherTimeoutSeconds`) has already been spent - after it
        /// the pull proceeds *without* the straggler, and the clock stays spent
        /// until the party gathers again, so one hold gives up once and says so
        /// once, however many pulls it covers.
        /// Each hold keeps its own clock - the walk's (distance only), the pull's (distance and sight) and
        /// the `use` link's - so a pass of one never restarts another's bound. A tick that asks the walk (passes) and
        /// then the pull (holds) would reset one shared clock every tick, so the pull hold would never expire.
        GatherClock WalkGather;
        GatherClock PullGather;
        GatherClock LinkGather;
        /// While the `use` link hold runs, each living member's nearest distance to the anchor (3D) and when it
        /// was last cut by BOT_DUNGEON_USE_LINK_GAIN_YD: a member still gaining keeps the hold past its bound.
        std::map<ObjectGuid, LinkHoldGain> LinkHoldBest;   // bot-state: owner GatherState
        /// A gather hold's members beyond the gather radius: each one's best distance to the holding anchor and when it
        /// last cut it (`GatherHolds`'s straggler recovery).
        std::map<ObjectGuid, LinkHoldGain> RegroupGain;   // bot-state: owner GatherState
        /// The walk hold's members beyond the gather radius, out of combat, with no walk of their own to the anchor and no
        /// nav-link approach, and when each was last probed (`GatherHolds`): the walk does not wait for them, the follow
        /// layer's bounded teleport brings them.
        std::map<ObjectGuid, RegroupProbe> RegroupStranded;   // bot-state: owner GatherState
        bool LinkHoldExtended = false;   // the `extended` row of this hold was written
        /// The *human leash* - the hold the team owes a person
        /// rather than a bot. `LeashHoldSinceMs` is when the current hold began
        /// (0 = the leash is not holding: no real player in the run on its map,
        /// or she stands within `Bot.Dungeon.HumanLeashYards` of the puller);
        /// `LeashCallMs` is when the run last called her back in party chat and
        /// `LeashCallToggle` which of the two lines the next call is.
        /// `LeashAnnounced` is the give-up's own announcement - the wait is spent
        /// and the party has been told the player looks away - and `LeashGraceMs`
        /// is the grace that then runs, with `LeashGraceX`/`Y` where she stood
        /// the moment it was announced: *any* real move away from that point
        /// voids the give-up (a player who is moving is not an absent one), and
        /// only a grace that passes with her exactly where she was ends the run.
        /// All of it resets the moment she is inside the leash again.
        uint32 LeashHoldSinceMs = 0;
        uint32 LeashCallMs = 0;
        uint8 LeashCallToggle = 0;
        bool LeashAnnounced = false;
        uint32 LeashGraceMs = 0;
        float LeashGraceX = 0.0f;
        float LeashGraceY = 0.0f;
        /// The entry settle's clocks: `EntrySinceMs` its own clock (the safety net's
        /// bound), `EntryLogMs` the throttle on the phase's line, and `EntrySeen`
        /// where each member was first seen on the map - the movement yardstick
        /// the *human*'s awareness is read against, because a client that has
        /// finished loading is a client that posts its position, while a bot is
        /// awake the moment its session ticks on the map.
        uint32 EntrySinceMs = 0;
        uint32 EntryLogMs = 0;
        std::map<ObjectGuid, std::pair<float, float>> EntrySeen;   // bot-state: owner GatherState
    };

    /// The pre-pull phase of a boss pull (`PrePullHolds`).
    struct PrePullState
    {
        /// The boss, when the countdown began and ends (getMSTime), the moment the members' openers are timed to land (just
        /// after the end), and the boss whose countdown has run (its pull goes ahead; a new boss starts a new countdown).
        ObjectGuid Boss;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        uint32 LandMs = 0;
        ObjectGuid Done;
        /// A countdown on a boss the guide walks into (`WalkIn`): the members walk to the edge of the un-engaged creatures'
        /// aggro radii toward the kill step's point (`CentreX/Y`), on the side the puller holds (`HoldX/Y/Z`), one spot each
        /// (their Spot orders).
        bool WalkIn = false;
        float CentreX = 0.0f;
        float CentreY = 0.0f;
        float HoldX = 0.0f;
        float HoldY = 0.0f;
        float HoldZ = 0.0f;
        /// The boss whose pre-pull waits for the members' combat to end, and since when.
        ObjectGuid SettleBoss;
        uint32 SettleMs = 0;
        /// The boss whose countdown waits for a member still walking to the party, and since when.
        ObjectGuid AwayBoss;
        uint32 AwayMs = 0;              // ... since when it is waited for, or last came closer
        float AwayNearestYd = 0.0f;     // ... and how far it was then
    };

    /// One run's preparation; it moves with its run to another instance's controller and ends with it.
    struct Party
    {
        /// The members whose entry quests are finished or given up, and the bounded first-pull hold for the others.
        std::set<ObjectGuid> EntryQuestDone;   // bot-state: owner Party
        uint32 EntryQuestHoldSinceMs = 0;
        bool EntryQuestTimedOut = false;
        /// When each member last looked for a carried flask to use out of combat (guid -> getMSTime).
        std::map<ObjectGuid, uint32> FlaskCheckMs;   // bot-state: owner Party
        /// The members whose drinks the run has looked at once (`SupplyDrinks` at the run's first tick on the map).
        std::set<ObjectGuid> DrinkChecked;   // bot-state: owner Party
        /// The object each placer put down, recorded once and only while the run has opened no pull (placer guid -> object).
        std::map<ObjectGuid, Placement> ConjurePlaced;   // bot-state: owner Party
        /// Each (member, object) take that is over: it raised the member's count of the object's item, or gave nothing.
        std::set<std::pair<ObjectGuid, ObjectGuid>> ConjureTaken;   // bot-state: owner Party
        /// When the walk of a (member, object) take ran out; it is tried again after a while.
        std::map<std::pair<ObjectGuid, ObjectGuid>, uint32> ConjureRetryMs;   // bot-state: owner Party
        /// The bounded first-pull hold (`Bot.Dungeon.ConjureHoldSeconds`).
        uint32 ConjureHoldSinceMs = 0;
        bool ConjureTimedOut = false;
        /// The bounded between-pulls hold for the healers' `ready` (`HealersHold`): when it began, and the
        /// pull count it was spent for (a spent hold does not hold again until the next pull opens).
        uint32 HealerHoldSinceMs = 0;
        uint32 HealerHoldAskedMs = 0;   // the last tick that asked it (a gap ends the hold, `HoldLapsed`)
        uint32 HealerHoldSpentPull = std::numeric_limits<uint32>::max();
        /// The pull number the `Waiting:` held line was announced for, and whether its ready/pulling-anyway end was.
        uint32 HealerAnnouncedPull = std::numeric_limits<uint32>::max();
        bool HealerAnnounceEnded = false;
        /// A wipe closed with the pulled pack still committed: the puller's re-open on it waits (bounded) for the
        /// healers like a fresh pull does, once.
        bool HealerHoldReopen = false;
        /// The health of each creature fighting the party and its loss a second (`UpdateLeftover`).
        struct LeftoverSample
        {
            uint64 Health = 0;
            double Rate = 0.0;
            uint32 Samples = 0;
        };
        std::map<ObjectGuid, LeftoverSample> Fighting;   // bot-state: owner Party
        uint32 FightingMs = 0;
        /// When the controller last asked whether the next pull fits beside the fight, and until when it does not ask again
        /// after an overlap that found no pull (0: it may).
        uint32 OverlapAskMs = 0;
        uint32 OverlapRetryMs = 0;
        /// Since when a held member keeps the next pull waiting (`BotHeldMember::KeepsPull`; 0: none does).
        uint32 LeftSinceMs = 0;
        /// Why the next pull is not brought to the fight, as last written (`UpdateLeftover`'s `refused` rows).
        std::string OverlapWhy;
        /// The pull under way to the fight is brought to where the party stands, however far it is (`BotDungeonPrepRules::FetchedToFight`).
        bool OverlapFetched = false;
        /// The bosses named as too heavy beside a fight (one row each).
        std::set<ObjectGuid> OverlapTooHeavy;   // bot-state: owner Party
        /// How long the creatures the puller left may live on while they only die out.
        uint32 LeftoverMaxMs = 0;
        /// The pull number a healer that regains no mana (no drink carried, none up) was last logged as not held for.
        uint32 HealerDryLoggedPull = std::numeric_limits<uint32>::max();
        uint32 HealerLastsLoggedPull = std::numeric_limits<uint32>::max();
        uint32 HealerPassageLoggedPull = std::numeric_limits<uint32>::max();
        /// The healer of a keystone party that stays behind to drink while the tank and the others go on (`BeginRest`, `UpdateRest`), and the
        /// puller's wait for it before a draw, a boss or a ranged pull (`RestHolds`).
        struct RestState
        {
            ObjectGuid Healer;
            uint32 SinceMs = 0;         // 0: none stays behind
            uint32 LeftMs = 0;          // it is on its way to the party
            uint32 CheckMs = 0;         // the last look at its place
            bool Safe = true;
            bool AtOnce = false;        // the party waits for it: it comes as soon as it has the mana
            float NeedPct = 0.0f;
            float FromPct = 0.0f;
            uint32 HoldSinceMs = 0;     // the puller waits
            uint32 HoldAskedMs = 0;
            uint32 HeldMs = 0;          // its waits before this one, for pull HoldPull
            uint32 HoldPull = std::numeric_limits<uint32>::max();
        };
        RestState Rest;
        GatherState Gather;
        PrePullState PrePull;
    };

    /// The lane's state on a controller, by the run's group.
    struct State
    {
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner State
        uint32 LastPlanMs = 0;
    };

    /// The controller's tick: closes the orders of runs that are gone and holds no longer asked, drops the closed records
    /// and writes the order rows.
    static void Plan(BotInstanceController& controller, InstanceMap* map);

    /// \a bot's tick before the first pull (`BotInstanceController::UpdateBot`, the controller held): its entry quests, its drinks and
    /// carried consumables, then the party's objects. Returns true while an order owns the bot's movement.
    static bool Execute(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool movementOverridden);

    /// The puller's bounded holds before the first pull: a placer that has not placed or a gathered member that has not
    /// taken, then a member that still owes an entry quest. True while \a tank holds.
    static bool FirstGatherHolds(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now, bool movementOverridden);

    /// The rotation gate `first_gather`: \a bot is a member of a run on the run's map, the run has opened no pull yet, and no
    /// party object (Refreshment Table / Soulwell) placed by \a bot is recorded. False everywhere else (questing, no group,
    /// a later gather, a wipe regroup), so the placing rule fires once per run.
    static bool IsFirstGather(Player* bot);

    /// The first gather owns \a bot's movement: it holds a quest or take order, or it is a placer (knows 190336 / 29893)
    /// that has not placed yet and must stand still for the 3 s cast. The follow layer (`BotAI::UpdateInstanceParty`) and
    /// the spacing step-aside (`BotAI::UpdateSpacing`) yield for as long as this holds, as they do for a nav-link hop; it
    /// ends with the first pull, a wipe or the spent `Bot.Dungeon.ConjureHoldSeconds`.
    static bool OwnsMovement(Player* bot);

    /// The puller's stand after a pack's last kill (`BotDungeonPrepRules::LootStandMs`).
    static uint32 LootStandMs(BotDungeonRun const& run, Player* bot);
    /// Whether \a member fights a living creature that is not what is left of the pack before (`Run::PullState::Leftover`).
    static bool FightsBesidesLeftover(BotDungeonRun const& run, Player const* member);
    /// The same for a member that would leave the puller (a boon, a gate's spawn): the creatures the next pull is brought to
    /// (`Run::PullState::OverlapPull`) are a fight for it, what only dies out is not.
    static bool FightsForErrand(BotDungeonRun const& run, Player const* member);
    /// Whether \a tank's party takes \a boss beside the creatures it is \a fighting: the projection of both says so (`BotGatherCapacity::FitsBoss`,
    /// \a killSec: until those creatures are dead) and none of them goes on to summon creatures that are killed first
    /// (`BotCarryRules::BeginsBeside`).
    /// One `Group.pull.leftover` `too_heavy` row for each boss it does not take.
    static bool BossHolds(BotInstanceController& controller, Player* tank, BotDungeonRun& run, Creature const* boss, std::vector<Creature*> const& fighting,
        double& killSec, double* chance = nullptr);
    /// Whether the party of \a tank is in no state to have a boss brought to its fight (`BotPullApproach::BossLimit`).
    static bool BossLimit(Player const* tank);
    /// Whether a living creature that fights \a tank summons creatures that are killed first and one of those lives: no boss is begun beside them
    /// (`BotCarryRules::BeginsBeside`).
    static bool SummonedBeside(Player* tank);

    /// What the run's party hold decided.
    enum class Decision
    {
        /// Nobody relevant is behind: the run advances.
        Advance,
        /// The run holds where it is - the walk and/or the pull.
        Hold,
        /// The leash's own end: this tick took the party out of the instance and
        /// the caller must not touch `run` again.
        Left,
    };

    /// The run's *party hold*, in one place: who of the party is behind, by how
    /// much, and what the run does about it. Both places the run can *advance*
    /// ask it - the guide walk (before `WalkToGuideStep`, \a beforeWalk) and the
    /// pull (where the gather hold has always sat) - and it is the same
    /// measurement and the same clocks for both.
    ///
    /// Two rules, selected by *who* is behind:
    ///
    ///   * a **real player** in the run, on its map (the human
    ///     leash): held at `Bot.Dungeon.HumanLeashYards` - tighter than any bot,
    ///     because she has to be close enough to *follow* - called back in party
    ///     chat every `Bot.Dungeon.HumanLeashCallSeconds`, and waited out for
    ///     `Bot.Dungeon.HumanLeashWaitSeconds` before the give-up is *announced*
    ///     and `Bot.Dungeon.HumanLeashGraceSeconds` more before the run leaves.
    ///     It holds the *walk* as well as the pull: the anchor does not advance
    ///     ("not move anymore until the player comes closer").
    ///   * a **bot**: the gather hold - radius
    ///     `Bot.Dungeon.PartyGatherRadius`, deadline `Bot.Dungeon.GatherTimeoutSeconds`.
    ///     It holds the pull, and out of combat the *walk* too: the guide walk, the gate walk and use,
    ///     the walk clear and the route wait for a living bot member more than the radius away, or inside it
    ///     without line of sight, that is not mid-crossing a navigation link (`PartyGathered`'s \a walk question). The anchor in combat or mid-hop is
    ///     never held. The same bound and the same `regroup holding/gave_up` rows (`hold` = walk / pull).
    ///
    /// The human rule is asked first and wins whenever it applies: her leash is
    /// stricter than the gather radius, so a held leash *is* an ungathered party,
    /// and the gather hold's line can never name a real player.
    ///
    /// It is also where the run's **entry settle** sits: before
    /// either of the two rules above, a run that has just landed holds everything
    /// until its whole party is on the map and awake. See that block's own comment.
    static Decision PartyHolds(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool beforeWalk,
        bool movementOverridden, bool engaged = false, Creature const* pull = nullptr);
    /// Which advance a gather hold is asked for; each keeps its own clock (`WalkGather` / `PullGather` / `LinkGather`).
    enum class Gather : uint8 { Walk, Pull, UseLink };
    /// The gather hold for a *bot* straggler, bounded by `Bot.Dungeon.GatherTimeoutSeconds`, with its
    /// `Group.lead.regroup` holding / gave_up rows (`hold` = walk / pull / use_link). All but the pull ask the walk's
    /// question (`PartyGathered` \a walk) and stand the anchor while they hold. `PartyHolds` asks it for the walk and the
    /// pull; it is also asked before the anchor starts a `use` link's hop (`BotCrossOrders::TryCross`). \a pull: the head of the pull that waits.
    static Decision GatherHolds(BotInstanceController& controller, Player* bot, BotDungeonRun& run, Gather question, uint32 now,
        bool movementOverridden, Creature const* pull = nullptr);
    /// The party waits this tick, \a hold naming for what: the members far behind (`BotDungeonPrepRules::FAR_BEHIND_YD`) are waited for within one
    /// bound over all holds. True once the bound of a member still far behind is spent, or the next pull goes
    /// without it (`BotDungeonPrepRules::PullsWithout`): the party goes on and it catches up on foot.
    static bool FarBehindSpent(BotInstanceController& controller, Player* anchor, BotDungeonRun const& run, uint32 now, char const* hold);
    /// Whether the last pull hold's bound was spent (the pull row's `gather_timed_out`).
    static bool PullGatherTimedOut(BotInstanceController& controller, BotDungeonRun const& run);
    /// A pull goes ahead: the next hold writes its row at once.
    static void EndWaitRow(BotInstanceController& controller, BotDungeonRun const& run);
    /// The run has just landed: the entry settle opens.
    static void OpenEntrySettle(BotInstanceController& controller, BotDungeonRun& run, uint32 now);
    /// The sync book saw \a member die or come back: the next pull waits its recovery out.
    static void NoteMemberAlive(BotInstanceController& controller, BotDungeonRun const& run, ObjectGuid member, bool alive, uint32 now);
    /// The run's recovery is cut short (a staged guide start): the next pull waits for no member's.
    static void ForgetRecoveries(BotInstanceController& controller, BotDungeonRun const& run);

    /// One line per cohesion transition - "gathered" / "strung out" - with the
    /// distances, so "the party stays together" is readable from the log.
    static void LogCohesion(BotInstanceController& controller, Player* bot, BotDungeonRun const& run, uint32 now);

    /// The gather state the pull row carries - the furthest living member from \a bot (any
    /// distance) and whether every living member has line of sight to it.
    static void MeasureGather(Player* bot, BotDungeonRun const& run, float& outWorstYd, std::string& outWorstName, bool& outAllSight,
        uint32& outLiving);

    /// The leash's *suspension* of the follow layer: whether the
    /// human leash is holding for the run `bot` is in right now - the party's real
    /// player stands past `Bot.Dungeon.HumanLeashYards` behind the run's puller
    /// (or the entry settle has not seen her move from her landing point yet), and
    /// the run is calling her back and waiting.
    ///
    /// `BotAI::ResolveFollowTarget` asks this before it hands out the party's real
    /// player as the follow anchor: with the shipped `Bot.Follow.Enabled = 1` that
    /// anchor is the party's *leader*, the human included, so the layer walks the
    /// whole party - the puller with it - back onto her every tick. Each
    /// re-approach drops her inside the leash, and `ResetHumanLeash` clears the
    /// wait *silently*: the hold never accumulates and the leash's calls, its
    /// announcement, its grace and its departure are all unreachable. While the
    /// leash holds, the layer is inert - every member holds where it stands,
    /// exactly as it does with `Bot.Follow.Enabled = 0`.
    ///
    /// It is the leash's *own* state and not a second measurement: `HoldHumanLeash`
    /// sets it on the tick the hold begins and `ResetHumanLeash` clears it the tick
    /// neither of the leash's two shapes applies (she is back inside the leash, or
    /// the settle saw her move). A bot outside a run this manager drives has no run
    /// entry at all, so nothing outside a dungeon run can be suspended.
    static bool HumanLeashHolds(Player* bot);

    /// The bounded between-pulls hold for the healers: true while no member is in combat and a living
    /// healer on the run's map is not at its rotation row's `ready` condition (drinking back to its mana
    /// line); one hold per pull, bounded by BOT_DUNGEON_HEALER_HOLD_MS.
    /// \a goesOn: the puller may walk on. A keystone party then leaves its healer to drink and holds at the draw (`RestHolds`).
    static bool HealersHold(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now, bool movementOverridden, bool goesOn);
    /// The party waits for its healer at the first draw's place, before a pull that comes to where the party stands, or before a boss.
    enum class RestAt : uint8 { Draw, Place, Boss };
    /// In a keystone party the healer that is short of mana drinks where it is while the others go on. True while the puller waits here
    /// for it, bounded by BOT_DUNGEON_HEALER_HOLD_MS a pull: until it has the mana and is in reach by the time the pack stands.
    static bool RestHolds(BotInstanceController& controller, Player* tank, BotDungeonRun& run, RestAt at, uint32 now);
    static bool RestHolding(BotInstanceController& controller, BotDungeonRun const& run, uint32 now);
    /// Whether \a member is that healer, drinking or on its way after the party.
    static bool RestsBehind(BotInstanceController& controller, BotDungeonRun const& run, Player const* member);
    /// Whether \a healer sits with its drink and may be left with it by a puller that rides to its next draw.
    static bool MayStayToDrink(BotDungeonRun const& run, Player const* healer);
    /// It stays behind for that drink (`BeginRest`): it comes in time for the stand, and the draw waits for it. False: it does not stay.
    static bool StayToDrink(BotInstanceController& controller, Player* tank, BotDungeonRun& run, Player* healer, uint32 now);
    /// Whether \a healer is, and is in reach of the stand by the time \a tank brings the pack there.
    static bool ResterComes(Player* tank, BotDungeonRun const& run, Player* healer);
    /// A healer below its mana line that carries no drink and is not drinking: no hold gives it its mana back.
    static bool HealerRegainsNoMana(Player const* healer);
    /// The mana \a healer has at the stand of the next pull: more than now while it stays behind to drink.
    static uint32 StandMana(Player* healer);
    /// The healers' hold before the puller re-opens on a pack a wipe left committed, once per wipe.
    static bool ReopenHolds(BotInstanceController& controller, Player* tank, BotDungeonRun& run, uint32 now, bool movementOverridden);
    /// The party resumed after a death or a wipe: a new between-fights moment, so the healers' hold runs again.
    static void NoteResume(BotInstanceController& controller, Player const* voice, BotDungeonRun& run);
    /// Whether the healers' hold runs now, and whether it ran out for the pull that has just opened.
    static bool HealersHolding(BotInstanceController& controller, BotDungeonRun const& run);
    static bool HealersGaveUp(BotInstanceController& controller, BotDungeonRun const& run);
    /// The lowest mana percentage among the run's living healers on its map (100 with none), and its name.
    static float HealerManaFloor(Player* bot, BotDungeonRun const& run, std::string& outName);

    /// A boss the guide's current kill step walks into (its encounter starts on its aggro radius) gets its pre-pull phase
    /// before the walk reaches it: true while the puller holds the countdown just outside the radius; it opens on the boss
    /// when the countdown is over.
    static bool WalkInHolds(BotInstanceController& controller, Player* bot, BotDungeonRun& run, uint32 now, bool movementOverridden);
    /// The pre-pull phase of the boss pull the puller is about to open: true while it holds.
    static bool CommitHolds(BotInstanceController& controller, Player* bot, BotDungeonRun& run, Creature* boss, uint32 now,
        bool movementOverridden);
    /// Whether the countdown of \a target has run (its pull was announced when the countdown began).
    static bool PrePullDone(BotInstanceController& controller, BotDungeonRun const& run, ObjectGuid target);
    /// Whether \a creature is the boss of \a run's pre-pull phase while its openers are being cast (`BotPrePull::OpenerWindow`).
    static bool OpenerWindow(BotInstanceController& controller, BotDungeonRun const& run, ObjectGuid creature, uint32 now);
    /// During the countdown of a boss the guide walks into, a member walks to its pre-pull spot at the edge of the boss's
    /// aggro radius and stands there: true while the countdown owns its movement (it moves it).
    static bool PrePullOwnsMovement(Player* bot);
    /// The pre-pull phase \a bot's run is in (the `prepull_opener` / `prepull_target` gates): the boss and the moment the
    /// openers are timed to land (getMSTime). False when the run holds no countdown, or the landing is over 2 s past.
    static bool PrePullOf(Player* bot, ObjectGuid& boss, uint32& landMs);

    /// Whether \a target is the boss a countdown of \a run is for, running or run.
    static bool PrePullNames(BotInstanceController& controller, BotDungeonRun const& run, ObjectGuid target);

    /// Keeps the members with an open boon fetch or gate errand out of \a run's gather (`Gates.Away`) from their order until
    /// they are back by the \a puller.
    static void TrackAway(BotInstanceController& controller, Map* map, BotDungeonRun& run, Player* puller, uint32 now);

    /// Whether the pull \a run brings to its fight is fought where the party stands (`Party::OverlapFetched`).
    static bool FetchesToFight(BotInstanceController& controller, BotDungeonRun const& run);

private:
    using Run = BotDungeonRun;

    static Party& PartyOf(BotInstanceController& controller, Run const& run);

    /// The first unfinished instance-entry quest row of \a run's map for \a member: the quest is not rewarded and its
    /// questgiver stands within reach. Returns the questgiver, or null when the member owes none.
    static Creature* PendingEntryQuest(Player* member, Run const& run, uint32& outQuest);
    /// \a bot's entry quests: the decision and its order, then the walk or the interaction. True while it owns the tick.
    static bool UpdateEntryQuests(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden);
    static bool CarryOutQuest(Player* bot, Run const& run, Creature* giver, uint32 questId, uint32 sinceMs,
        uint32 now, bool movementOverridden);
    /// The controller's twice-a-second look at a keystone run's fight: once what is left of the pack dies within
    /// `Bot.Dungeon.WalkOnLeftoverSeconds` and the party lacks nothing (`BotDungeonPrepRules::LeavesLeftover`), the pack is
    /// over for the puller (`Run::PullState::Leftover`). A leftover that lives on, a death or a wipe makes it the party's
    /// fight again. Else the next route pull is brought to the fight once the two are projected to be survived
    /// (`NextBeside`): the creatures of both are one pack from the moment the pull's fight is on.
    static void UpdateLeftover(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now);
    /// The route pull (its number, 0: none) to bring to the creatures the party is \a fighting: the first of the next
    /// OVERLAP_LOOKAHEAD pending ones whose nearest pack stands within `Bot.Dungeon.OverlapPullYards`, holds nothing carried into a
    /// boss, and fits beside the fight (`BotGatherCapacity::FitsBeside`); a later pull only when the way to it wakes
    /// nothing else. The fight of both holds no more than OVERLAP_MAX_CREATURES and the healers' mana lasts it (`HealerLasts`).
    /// A boss is brought to the fight when it can be pulled now or once the puller is there (`BotCarryOrders::LeavesForBoss`), no door it shuts parts the party, and the party holds it with every creature of the fight
    /// (`BossHolds`); the boss of the guide's kill step, which no route pull names, is `Run::PullState::OVERLAP_BOSS`.
    /// It comes only while the healers have the mana for a boss (`HealerTakesBoss`), and one whose floor hurts outside once the members are
    /// on it (`BotBossFloorOrders::Ask`).
    struct BesideAnswer
    {
        uint32 Pull = 0;
        float Yd = 0.0f;                // to the pack last looked at
        uint32 Creatures = 0;           // of that pack
        Creature* Head = nullptr;       // its nearest creature
        double KillSec = -1.0;          // the projected kill of both
        double SurvSec = -1.0;          // the second the chance of a death passes what the party lives with in that projection (-1: it does not)
        ObjectGuid Boss;                // the boss that comes, empty for a pack
        double Chance = -1.0;           // of a death in the one fight; with a boss, until the creatures of the fight are dead
        double Added = -1.0;            // what the one fight adds to the chances of both on their own (`BotGatherCapacity::EitherWay`)
        double SavedSec = 0.0;          // what it saves over both on their own (`BotGatherCapacity::EitherWay`)
        double SpareSec = 0.0;          // what the key can spare,
        double ShareSec = 0.0;          // and the part of it for this pull (`BotGatherSpare`)
        double FoughtHealth = 0.0;      // what is left of the creatures the party fights, in whole creatures,
        double FoughtSec = 0.0;         // the second by which they are dead in the projected fight (`BotDungeonPrepRules::FoughtSec`),
        double ArriveSec = 0.0;         // and the one the puller is at the pull
        double EndSec = -1.0;           // the one by which those who stay with them have ended them (`BotGatherCapacity::EndSec`; -1: not asked)
        float HealerManaNeed = 0.0f;    // the mana the healers begin that boss with (`BotDungeonPrepRules::BossManaNeed`)
        bool Fetched = false;           // the fight it comes to goes on where it is (`BotDungeonPrepRules::FetchedToFight`)
        bool Far = false;               // that pack stands too far to be brought to the fight
        std::string Why;                // `route pull:reason` for each one refused, comma separated
    };
    static BesideAnswer NextBeside(BotInstanceController& controller, Player* tank, Run& run, std::vector<Creature*> const& fighting,
        BotDungeonPrepRules::Leftover const& left);
    /// The seconds until the next boss of the route turns on the party by the instance's script once a member comes near
    /// (`InstanceBotInfo::GetBossAttackableInMs`), no other pull waiting before it; 0 when it is pulled like any other.
    static float BossStartSec(BotInstanceController& controller, Player* tank, Run& run);
    /// \a bot's drinks (once per run) and its carried pre-pull consumables (every few seconds), out of combat.
    static void SupplyConsumables(BotInstanceController& controller, Player* bot, Run& run, uint32 now);
    /// Records the party objects members placed round \a bot.
    static void RecordPlacements(BotInstanceController& controller, Player* bot, Run& run);
    /// \a bot's take: the decision and its order, then the walk and the use. True while it owns the tick.
    static bool UpdateTake(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// The run's tank has left the first gather for \a bot: it is off the bot's map, farther than
    /// `Bot.Dungeon.PartyGatherRadius` from it, in a use link's mouth, walking a nav-link approach or mid-hop. A member's
    /// take then ends and no new one starts, so the take does not walk a follower back to the table while the tank uses the
    /// hub's Ethereal Pyre.
    static bool TankLeftGather(Player const* bot, Run const& run);
    /// The members still owed by the conjure hold ("'X' has not placed ...").
    static std::vector<std::string> ConjurePending(Player* bot, Run const& run, Party const& party);
    static bool ConjureHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden);
    static bool EntryQuestHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden);

    /// The pre-pull phase of a boss pull: true while the countdown before the puller opens on \a boss runs (the puller
    /// holds, the group countdown is shown, the members' openers are timed to land at `LandMs`). Ends at once when a member
    /// is in combat. One countdown per boss; `Group.pull.prepull` rows (settling, started, pull, aborted).
    static bool PrePullHolds(BotInstanceController& controller, Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden);
    /// \a bot's Spot order for the running countdown: its spot, chosen by its role's band and its place in it.
    static BotOrder::Order& GiveSpot(BotInstanceController& controller, Player* bot, Run const& run, Creature const* boss, uint32 now);

    /// The open preparation order of \a bot for \a step (and the hold \a hold), or null. The pointer is valid until the next
    /// order is issued.
    static BotOrder::Order* OpenOf(BotOrder::Board& board, ObjectGuid bot, BotOrder::PrepStep step, std::string_view hold = {});
    /// Issues \a order for \a step to \a bot; the member takes it at once, as it is decided on its own tick.
    static BotOrder::Order& Issue(BotOrder::Board& board, Player* bot, ObjectGuid party, BotOrder::PrepStep step, uint32 now,
        BotOrder::Order order);

    /// Closes \a bot's open order for \a step, if any.
    static void Close(BotOrder::Board& board, ObjectGuid bot, BotOrder::PrepStep step, BotOrder::OrderState state, BotOrder::Reason why,
        uint32 now);

    /// How long past the countdown a spot holds a member not yet in combat.
    static constexpr uint32 PREPULL_SPOT_GRACE_MS = 1500;

    /// \a tank's hold order named \a hold: issued when the hold begins, kept while it is asked.
    /// The healer left behind: begun where it stands, watched each tick of the controller, and over once it is back.
    static bool BeginRest(BotInstanceController& controller, Player* tank, BotDungeonRun& run, Player* healer, uint32 now);
    static void UpdateRest(BotInstanceController& controller, Map* map, BotDungeonRun& run, uint32 now);
    static void GiveHold(BotInstanceController& controller, Player* tank, Run const& run, char const* hold, uint32 now);
    /// The hold \a hold is over: landed, or expired when its bound ran out (\a spent).
    static void EndHold(BotInstanceController& controller, Player* tank, char const* hold, bool spent, uint32 now);


    /// Whether every other alive member of the run stands within
    /// `Bot.Dungeon.PartyGatherRadius` of \a bot - what the puller waits for
    /// before it opens on the next pack. \a outWorstName / \a outWorstDistance
    /// name the member furthest away (the one being waited for, dead or not), for
    /// the log, and \a outRecovering says the hold is a member's corpse recovery
    /// rather than a straggler. The hold's *policy* - its bound
    /// (`Bot.Dungeon.GatherTimeoutSeconds`) and the stricter human leash
    /// - lives in `PartyHolds`: this predicate stays the
    /// party's honest state, the decision is the caller's.
    ///
    /// \a walk asks the walk's question instead - every *living bot* member that is not mid-crossing a
    /// navigation link (`BotCrossOrders::IsCrossing`) within the radius and in line of sight (the pull's test). A member on the floor, one whose hop is in flight (its
    /// position is the hop's, not where it will stand) and a real player (the human leash's own subject) do not
    /// count; \a outCrossing (optional) is the number of members left out mid-crossing. \a radiusOverride (> 0)
    /// replaces the gather radius: a running walk hold releases at a tighter one.
    /// A member inside the radius without line of sight to \a bot (`BotSteer::UnitsEyesMeet`) is a straggler too, on
    /// the pull and the walk alike; \a outBlind (optional) names the first such member.
    static bool PartyGathered(BotInstanceController& controller, Player* bot, Run const& run, GatherState& gather, std::string& outWorstName, float& outWorstDistance,
        uint32& outNear, uint32& outMembers, bool& outRecovering, std::string* outBlind = nullptr, bool walk = false,
        uint32* outCrossing = nullptr, Player** outWorst = nullptr, float radiusOverride = 0.0f, Creature const* pull = nullptr);

    /// The human leash's own hold: the throttled call, the
    /// wait, the announced give-up, its grace - and, when they are all spent, the
    /// departure. \a human is the party's real player, \a distance how far behind
    /// the puller she stands, and \a reason *why* the run is holding for her, in
    /// its own words for the log ("'Amelia' is 68 yd behind the puller, past
    /// Bot.Dungeon.HumanLeashYards = 15" / "the run has landed and she has not
    /// moved from her landing point yet") - the leash's two shapes differ only in
    /// that sentence and in which of them releases when.
    ///
    /// While it holds, the puller's own walk is stopped where it stands (unless
    /// it is fighting, or the tick's movement belongs to someone else), and the
    /// guide's give-up clocks are kept fresh: a party standing still for its
    /// player is not a walk with no progress.
    static Decision HoldHumanLeash(BotInstanceController& controller, Player* bot, Run& run, uint32 now, Player* human, float distance,
        std::string const& reason, bool movementOverridden);

    /// The leash's end: say why in the run's voice, and take the party out
    /// through the run's existing exit (the same `LeaveDungeonRun` the wipe bound
    /// and the ending phase use - the finder group is left, the human is returned
    /// to her `joinPos`, and every bot is put back on its own route). \a run must
    /// not be touched by the caller after this.
    static Decision LeaveOnHumanLeash(Player* bot, Run& run, GatherState const& gather, uint32 now, Player* human, float distance);

    /// Say one line in the run's party chat as the run's own voice (the puller),
    /// actually broadcasting it to the group's sessions so a real player reads it
    /// - and logging it as *the leash's* call to the human, never as a
    /// compiled-guide tip (`GuideChat`'s own form, with the leash's reason in the
    /// parenthetical). \a what is that reason: the call and the distance behind
    /// it, or the give-up.
    static void LeashChat(Group* group, Player* speaker, std::string const& what, std::string const& text);

    /// The human leash's *case* is one question in two shapes - she is beyond the
    /// leash, or she landed and has not moved yet - so the
    /// hold's own state is set up by `HoldHumanLeash` and torn down here, the tick
    /// neither shape applies any more. Calling it is idempotent.
    static void ResetHumanLeash(BotInstanceController& controller, Player* tank, GatherState& gather, uint32 now);

    /// What the entry settle measured.
    struct EntrySettle
    {
        /// Every live member of the run is on its map and awake.
        bool Ready = false;
        /// The party's real player, when the run has one - the leash's own
        /// subject.
        Player* Human = nullptr;
        /// She is on the run's map, alive and not still transferring, but has not
        /// moved from where she landed. Her *awareness* is the one thing a
        /// session cannot show, so this is the case the leash's own machinery
        /// (the calls, the wait, the announcement, the grace) answers - never the
        /// settle's safety net, which is for a member that never arrived.
        bool HumanSleeping = false;
        /// How far she stands behind the puller, and how far she has moved from
        /// her landing point (the release line's own number).
        float HumanYards = 0.0f;
        float HumanMovedYards = 0.0f;
        /// What the settle is still waiting for, already written as a log clause
        /// ("'Quiver' to land on map 34"), and how many live members are on the map
        /// out of how many there are. Empty / equal when `Ready`.
        std::string Waiting;
        uint32 Landed = 0;
        uint32 Members = 0;
    };

    /// Measure the entry settle: every live member on the run's map, awake. A
    /// *bot* is awake the moment its session ticks on the map (it is not asked to
    /// move - the party is supposed to stand still, so a movement rule would trip
    /// the bound on every entry); the *human* is awake once her position has moved
    /// from where she landed (the loading screen is exactly what this waits out).
    /// A member with no session is not in the run at all and is not waited for.
    static void MeasureEntrySettle(Player* bot, Run const& run, GatherState& gather, EntrySettle& out);
};

// The state under a name a header declares without this one.
struct BotPrepState : BotPrepOrders::State { };

#endif // TRINITYCORE_BOT_PREP_ORDERS_H
