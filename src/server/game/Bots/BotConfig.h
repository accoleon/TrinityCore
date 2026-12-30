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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_CONFIG_H
#define TRINITYCORE_BOT_CONFIG_H

#include "Define.h"
#include <string>
#include <vector>

/**
 * Every `Bot.*` worldserver option the bot framework reads, typed and parsed once.
 *
 * `BotConfig::Load` reads each key from sConfigMgr with the default its call sites used, parses the list-valued
 * keys, and publishes the result as an immutable snapshot through one atomic pointer. It runs at the first read
 * (the startup boot, before the bot managers load) and again on `.reload config` (World::LoadConfigSettings).
 * `sBotConfig` is the current snapshot: one acquire load, no string building, no ptree lookup, no conversion.
 * A snapshot is never freed, so a reader on a map thread that holds a reference across a reload keeps reading
 * the consistent older values; a reload allocates one more snapshot of a few kilobytes.
 *
 * Members follow the key's path below `Bot.` (`Bot.Questing.Enabled` is `Questing.Enabled`). A key that is
 * also the prefix of other keys (`Bot.Assist.OpenWorld`, `Bot.AutoGear.RoleSets`) is the `Enabled` member of
 * its group. Integers are the int32 GetIntDefault returns: a call site keeps its own clamp or cast.
 */
class TC_GAME_API BotConfig
{
public:
    bool AcceptInvites = false; // Bot.AcceptInvites
    struct
    {
        /// The non-combat layers' cadence; BotAI::SlowLayerIntervalMs clamps it to 0..1000.
        int32 SlowLayerIntervalMs = 0; // Bot.AI.SlowLayerIntervalMs
        int32 IntervalMs = 0; // Bot.AI.IntervalMs
    } AI;
    /// Skip the packet-only work for receivers whose session has no client (ClientlessReceiver.h).
    bool ClientlessReceivers = false; // Bot.ClientlessReceivers
    bool Enabled = false; // Bot.Enabled
    struct
    {
        float ActReachYd = 0.0f; // Bot.Approach.ActReachYd
        float DetourMarginYd = 0.0f; // Bot.Approach.DetourMarginYd
        float EntryLeadYd = 0.0f; // Bot.Approach.EntryLeadYd
        float FightClearYd = 0.0f; // Bot.Approach.FightClearYd
        float HoldLookaheadYd = 0.0f; // Bot.Approach.HoldLookaheadYd
        float HoldMarginYd = 0.0f; // Bot.Approach.HoldMarginYd
        int32 HoldMaxMs = 0; // Bot.Approach.HoldMaxMs
        int32 LaneRefreshMs = 0; // Bot.Approach.LaneRefreshMs
        float LeaveClearYd = 0.0f; // Bot.Approach.LeaveClearYd
        int32 LeaveMaxMs = 0; // Bot.Approach.LeaveMaxMs
        int32 MaxDetours = 0; // Bot.Approach.MaxDetours
        int32 MaxPackNeighbours = 0; // Bot.Approach.MaxPackNeighbours
        float PackRadiusYd = 0.0f; // Bot.Approach.PackRadiusYd
        int32 PackWaitMs = 0; // Bot.Approach.PackWaitMs
        float PatrolMarginYd = 0.0f; // Bot.Approach.PatrolMarginYd
        float PlanRangeYd = 0.0f; // Bot.Approach.PlanRangeYd
        float PullAheadYd = 0.0f; // Bot.Approach.PullAheadYd
        float PullCostYd = 0.0f; // Bot.Approach.PullCostYd
        float RunForVehicleYd = 0.0f; // Bot.Approach.RunForVehicleYd
        float SwitchCostYd = 0.0f; // Bot.Approach.SwitchCostYd
    } Approach;
    struct
    {
        int32 SiteBlacklistMinutes = 0; // Bot.Archaeology.SiteBlacklistMinutes
        int32 SiteLeaveCombatMinutes = 0; // Bot.Archaeology.SiteLeaveCombatMinutes
        int32 SiteLeaveDeaths = 0; // Bot.Archaeology.SiteLeaveDeaths
        int32 SiteUnreachableSeconds = 0; // Bot.Archaeology.SiteUnreachableSeconds
    } Archaeology;
    struct
    {
        bool Enabled = false; // Bot.Assist.Enabled
        /// How far from the party's anchor the assist may still hold
        /// an enemy. A mob that flees past this is dropped instead of followed, so an
        /// in-instance follower can never be dragged out of the party by a runner.
        float Leash = 0.0f; // Bot.Assist.Leash
        /// The share of the *human* anchor's threat on an
        /// enemy a follower may reach before it stops swinging. `mod-playerbots` holds
        /// its dps at 80% of the best tank's threat on the current target and at 50%
        /// in the AoE case (`ThreatStrategy.cpp:20-33`, fed by the 0-100 gauge
        /// `ThreatValues.cpp:47-88` computes against that tank), and it needs a human
        /// master present at all (`WaitForAttackStrategy.cpp:29-52`); both numbers are
        /// kept here because both are the reference's own.
        float ThreatCeiling = 0.0f; // Bot.Assist.ThreatCeiling
        float ThreatCeilingAoe = 0.0f; // Bot.Assist.ThreatCeilingAoe
        /// ... and the reference's `wait for attack` window (its
        /// `WaitForAttackTimeValue` default of 10 s is a raid's pull, ours is a
        /// levelling dungeon's): after this follower picks its enemy up it gives the
        /// human this long to produce any threat on it before it engages anyway. The
        /// window only ever runs while the human has *no* threat on the target, so in
        /// a live fight - where the tank's first swing lands in a GCD - it expires
        /// unused.
        int32 WaitForAttack = 0; // Bot.Assist.WaitForAttack
        struct
        {
            std::string Melee; // Bot.Assist.Marks.Melee
            std::string NoDamage; // Bot.Assist.Marks.NoDamage
            std::string Ranged; // Bot.Assist.Marks.Ranged
            std::string Tank; // Bot.Assist.Marks.Tank
            bool TankPlaces = false; // Bot.Assist.Marks.TankPlaces
            std::vector<uint8> TankIcons; // Bot.Assist.Marks.Tank, parsed: every digit 0-7 in order
            std::vector<uint8> MeleeIcons; // Bot.Assist.Marks.Melee, parsed
            std::vector<uint8> RangedIcons; // Bot.Assist.Marks.Ranged, parsed
            std::vector<uint8> NoDamageIcons; // Bot.Assist.Marks.NoDamage, parsed
        } Marks;
        struct
        {
            bool Enabled = false; // Bot.Assist.OpenWorld
            bool Questing = false; // Bot.Assist.OpenWorld.Questing
        } OpenWorld;
    } Assist;
    struct
    {
        bool Enabled = false; // Bot.AutoGear.Enabled
        int32 MinQuality = 0; // Bot.AutoGear.MinQuality
        bool SellReplaced = false; // Bot.AutoGear.SellReplaced
        struct
        {
            bool Enabled = false; // Bot.AutoGear.RoleSets
            int32 LevelWindow = 0; // Bot.AutoGear.RoleSets.LevelWindow
            int32 MaxQuality = 0; // Bot.AutoGear.RoleSets.MaxQuality
        } RoleSets;
    } AutoGear;
    struct
    {
        bool CoverCombinations = false; // Bot.AutoLogin.CoverCombinations
        int32 Max = 0; // Bot.AutoLogin.Max
        int32 Min = 0; // Bot.AutoLogin.Min
        std::string Races; // Bot.AutoLogin.Races
        std::vector<uint8> RaceIds; // Bot.AutoLogin.Races, parsed: the race ids in order, a repeated id kept (it weights the race)
        std::string Classes; // Bot.AutoLogin.Classes
        std::vector<uint8> ClassIds; // Bot.AutoLogin.Classes, parsed: the class ids listed (same parsing as RaceIds)
    } AutoLogin;
    struct
    {
        bool Enabled = false; // Bot.AutoRepair.Enabled
        bool Instance = false; // Bot.AutoRepair.Instance
    } AutoRepair;
    struct
    {
        bool Enabled = false; // Bot.AutoSell.Enabled
        int32 Interval = 0; // Bot.AutoSell.Interval
        int32 MaxQuality = 0; // Bot.AutoSell.MaxQuality
    } AutoSell;
    struct
    {
        bool CombatHazards = false; // Bot.Avoid.CombatHazards
        bool Hazards = false; // Bot.Avoid.Hazards
    } Avoid;
    struct
    {
        int32 Count = 0; // Bot.Bags.Count
        int32 ItemId = 0; // Bot.Bags.ItemId
    } Bags;
    struct
    {
        std::string Expansion; // Bot.ChromieTime.Expansion
    } ChromieTime;
    struct
    {
        int32 FacingController = 0; // Bot.Combat.FacingController
        bool MeleeBehind = false; // Bot.Combat.MeleeBehind
        /// How far from the enemy a bot that fights from range
        /// stands. Out of every melee reach and of the front-arc mechanics the hazard
        /// detector's own margin covers, and inside the 30-40 yd the rotation's ranged
        /// abilities cast at. A preference, not a mechanic, so it is configurable.
        float RangedDistance = 0.0f; // Bot.Combat.RangedDistance
        bool TankFrontArc = false; // Bot.Combat.TankFrontArc
    } Combat;
    struct
    {
        bool BattleResOrders = false; // Bot.Controller.BattleResOrders
        bool DefensiveOrders = false; // Bot.Controller.DefensiveOrders
        struct
        {
            bool Enable = false; // Bot.Controller.Chat.Enable
            int32 KindGapMs = 0; // Bot.Controller.Chat.KindGapMs
            int32 LinesPerWindow = 0; // Bot.Controller.Chat.LinesPerWindow
            int32 MergeMs = 0; // Bot.Controller.Chat.MergeMs
            int32 RepeatMs = 0; // Bot.Controller.Chat.RepeatMs
            int32 WindowMs = 0; // Bot.Controller.Chat.WindowMs
        } Chat;
    } Controller;
    struct
    {
        bool Enabled = false; // Bot.CorpseRecovery.Enabled
        /// The server-wide dungeon death rule
        /// (`Death.DungeonReviveAtEntrance`), with the reference's own *timing*
        /// (`State_Dead`): death sticks for a while, then the player stands at the
        /// dungeon's entrance. `kPreReleaseStallMs` is how long a corpse with no group
        /// resurrection in sight holds; `kGroupRezWaitMs` is the same wait when a
        /// resurrection is *actually possible* - the capability test
        /// (`BotAI::ResolveRezWait`: an alive group member that carries a resurrection
        /// spell at all within `Bot.CorpseRecovery.RezReachYards` of the corpse, not the
        /// reference's alive-healer-class list).
        int32 GroupRezWaitMs = 0; // Bot.CorpseRecovery.GroupRezWaitMs
        bool InDungeons = false; // Bot.CorpseRecovery.InDungeons
        int32 ReleaseStallMs = 0; // Bot.CorpseRecovery.ReleaseStallMs
        float RezReachYards = 0.0f; // Bot.CorpseRecovery.RezReachYards
    } CorpseRecovery;
    struct
    {
        bool CombatMetrics = false; // Bot.Debug.CombatMetrics
        bool Empower = false; // Bot.Debug.Empower
        bool InterruptClaimMiss = false; // Bot.Debug.InterruptClaimMiss
        bool SpellHits = false; // Bot.Debug.SpellHits
    } Debug;
    struct
    {
        /// Bot.Dungeon.BossRoomClearRange's default: the trash around a boss head that is pulled before it.
        /// The defaults of the run's own pull reach (`BotPullerOrders`): the proximity picker's range round the party and
        /// the boss room's range round the boss, which the cleared ground covers round the pull point and the next boss.
        float BossRoomClearRange = 0.0f; // Bot.Dungeon.BossRoomClearRange
        /// How long the run keeps clearing *after* the finder's own completion signal
        /// (`Bot.Dungeon.CompletionGraceSeconds`). It is the bound on the decided
        /// shape's one failure mode: the run's completion is a full clear minus the
        /// script's event-summoned bosses, so a boss the party cannot reach would
        /// hold the instance for ever. When the grace is spent the run leaves anyway,
        /// names the encounters it could not finish, and says that it was not a full
        /// clear. 0 disables the bound (hold until the full clear).
        int32 CompletionGraceSeconds = 0; // Bot.Dungeon.CompletionGraceSeconds
        int32 ConjureHoldSeconds = 0; // Bot.Dungeon.ConjureHoldSeconds
        std::string DungeonId; // Bot.Dungeon.DungeonId
        bool Enabled = false; // Bot.Dungeon.Enabled
        /// How long the *ending phase* (`UpdateEnding`) waits after the run's last pack
        /// is done before the party leaves (`Bot.Dungeon.EndingSeconds`). The finder
        /// completes a dungeon by flipping every member to `FINISHED_DUNGEON` on the
        /// tick of the final encounter's killing blow; the run does not stand down
        /// there but keeps its book so the killing blow is credited, logged and looted
        /// (the pack's own `Bot.Dungeon.LootSeconds` window), and this is the grace on
        /// top of it before the finder departure and the return home.
        int32 EndingSeconds = 0; // Bot.Dungeon.EndingSeconds
        /// The *entry settle*: how long the run may stand at its
        /// landing point waiting for a member that has not landed and woken up
        /// (`Bot.Dungeon.EntrySettleTimeoutSeconds`). It is a **safety net, not the
        /// normal path**: the LFG teleport lands a five-man within a second or two
        /// and a member that joins the map is awake by definition (a bot's AI ticks,
        /// the player has to move), so a healthy entry releases long before this. The
        /// bound exists for the member that never arrives at all - a transfer that
        /// never completes, a session that dropped between the proposal and the
        /// teleport - so the run is not held at the door for ever. 60 s is forty
        /// times the honest landing and comfortably under the finder's own patience.
        int32 EntrySettleTimeoutSeconds = 0; // Bot.Dungeon.EntrySettleTimeoutSeconds
        /// The gather hold's own bound. Without a bound a member frozen by
        /// the questing layer holds the pull for good (`holds the pull for the party: 3 of 5
        /// member(s) within 30 yd`, re-stated every 15 s relog). 45 s is three re-statements of that cadence: comfortably
        /// more than the honest walk-back (a member 50 yd out covers it in ~7 s) and
        /// more than the corpse hold it may be waiting on
        /// (`BOT_DUNGEON_RECOVERY_HOLD_MS` = 8 s), while staying under the guide
        /// step's own 60 s bound (`BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS`) so a held
        /// gather never costs the run the step it is on.
        int32 GatherTimeoutSeconds = 0; // Bot.Dungeon.GatherTimeoutSeconds
        bool GuideChat = false; // Bot.Dungeon.GuideChat
        /// How far from the run's own entrance a guide step's point
        /// may lie before the run calls it *not in this instance* and skips it
        /// (`Bot.Dungeon.GuideStepMaxDistanceYards`). Over every compiled dungeon guide, the largest entrance-to-step
        /// distance whose point is inside its own map's content is 1958 yd
        /// (Naxxramas, map 533, whose instance is 1260 x 2326 yd), so the honest
        /// in-instance walks stay below ~2000; the bad rows this guard rejects sit at
        /// 2363 yd for the Wailing Caverns rows (the guide's percentages resolved
        /// against the Barrens' own map rectangle instead of the instance's) and 3946-4130 for Maraudon's. 2200 is the round number inside
        /// that window [1958, 2363]: 242 yd above the largest legitimate walk,
        /// 163 yd below the bad rows. It is a sanity bound,
        /// not a localisation: a step the party is genuinely meant to walk that far
        /// is out of this instance's league, and the run moves on instead of crossing
        /// the map.
        int32 GuideStepMaxDistanceYards = 0; // Bot.Dungeon.GuideStepMaxDistanceYards
        /// How long a guide row may stay un-finished without the party making any
        /// progress on it before the run gives it up, named
        /// (`Bot.Dungeon.GuideWalkTimeoutSeconds`). It is the bounded half of the
        /// step policy: a point the party cannot get any closer to
        /// (a wall, a floor no path crosses) and a row with no point at all (a
        /// target-only `kill`) both end here - a guide row may never hold the run for
        /// ever. Progress, not elapsed time, is the signal, so a long but honest walk
        /// (Gnomeregan's own entrance-to-first-boss leg is 400+ yd) is not cut short.
        int32 GuideWalkTimeoutSeconds = 0; // Bot.Dungeon.GuideWalkTimeoutSeconds
        /// How often the leash says its call while it waits
        /// (`Bot.Dungeon.HumanLeashCallSeconds`). Ten seconds is one chat line the
        /// party can read without it becoming noise, and it sits under the hold's
        /// own 15 s relog (`BOT_DUNGEON_HOLD_RELOG_MS`): the call is the one line a
        /// human is expected to act on, so it is the livelier of the two, and the
        /// throttle is what keeps it to one line per interval however fast the world
        /// ticks.
        int32 HumanLeashCallSeconds = 0; // Bot.Dungeon.HumanLeashCallSeconds
        /// The grace between the announcement and the departure
        /// (`Bot.Dungeon.HumanLeashGraceSeconds`). The announcement is the run's
        /// last word, and this is the room a person gets to answer it - a full 30 s
        /// of it, *refreshed* for as long as she is coming back: the user's own
        /// refinement, "a player who is walking back is not an absent one". Only a
        /// player who is neither inside the leash nor closing for a whole grace is
        /// an absent one, and only then does the run leave.
        int32 HumanLeashGraceSeconds = 0; // Bot.Dungeon.HumanLeashGraceSeconds
        /// How long the leash waits for the human before it says out loud what it is
        /// about to do (`Bot.Dungeon.HumanLeashWaitSeconds`). The user's own number:
        /// "after 3 minutes, give up" - long enough for a person to notice a chat
        /// line, read it and walk back, and short enough that a run is not held for
        /// ever by someone who left. It is the wait *before* the announcement, not
        /// the run's patience: the pull, the walk and the run itself are all still
        /// there, and coming back inside the leash undoes everything this clock did.
        int32 HumanLeashWaitSeconds = 0; // Bot.Dungeon.HumanLeashWaitSeconds
        /// The *human leash*. The gather hold above waits for the
        /// *party*; a person inside it is a different fact with a different rule,
        /// because she has no compiled route to fall back on and no server-side
        /// pathfinder walking her: the run has to be close enough for her to
        /// *follow*. The user's own number - "probably less than 15 yards away" -
        /// and much tighter than the 30 yd the bots are held at. While it holds, the
        /// run calls her back in chat instead of standing there silently.
        float HumanLeashYards = 0.0f; // Bot.Dungeon.HumanLeashYards
        /// How far from the run's march anchor the kill book *observes* what the
        /// party is fighting (`Bot.Dungeon.KillBookRadius`). It exists as its own
        /// radius - and not simply "the committed pack" - because the book's whole
        /// point is the creature the *assist* picked up: the pull
        /// commits a pack inside `Bot.Dungeon.PullRange`, the assist can be in a
        /// fight 20 yd to the side of it, and the boss that walks into the party is
        /// in neither. The default is the pull's own reach, so the book sees at least
        /// everything a pull could have committed.
        float KillBookRadius = 0.0f; // Bot.Dungeon.KillBookRadius
        /// How long the party loots a cleared pack before the puller moves on.
        int32 LootSeconds = 0; // Bot.Dungeon.LootSeconds
        /// `Bot.Dungeon.MaxLevelDelta`'s default: how many levels above the waiting
        /// human a candidate may be before the fill passes it over.
        /// The same number the questing side refuses a target above the bot with
        /// (`Bot.Questing.MaxTargetLevelDelta`): one framework answer to "how far
        /// above is too far". `-1` (or any negative) turns the gate off; the
        /// dungeon's own content-tuning band is checked regardless.
        int32 MaxLevelDelta = 0; // Bot.Dungeon.MaxLevelDelta
        /// The engagement gate's rule, applied to a dungeon pack: the candidate plus
        /// how many of its neighbours the party takes on at once. Above this the
        /// cluster is left alone and the next-nearest eligible one is picked, which
        /// is what stops the puller from opening on a whole room.
        /// changed what this *does*, not what it measures: the cap
        /// now bounds the pack a pull **commits** to - the nearest `MaxPackSize`
        /// creatures of the cluster - instead of refusing the pull. The refusal that
        /// made the cap famous was a room skip: `Bot.Dungeon.PackRadius = 12` makes a
        /// boss's whole room one cluster, so at cap 6 the Stockade run passed over
        /// **95 693** candidates in 951 s (`its pack is 7 creature(s), over
        /// Bot.Dungeon.MaxPackSize = 6` 289x for Randolph Moloch alone), never reached
        /// Hogger and killed no boss. Passing over is the density gate's business now.
        /// The default is 0: the pack is the whole linked group
        /// (`LinkedPack`), because a trimmed pack is not what the pull fights.
        int32 MaxPackSize = 0; // Bot.Dungeon.MaxPackSize
        /// How many of the nearest candidates of a pack pick are probed with the
        /// core's own pathfinder before the pull commits. The nearest creature is not
        /// always one the party can walk to: in an instance the floor above the
        /// entrance is a dozen yards away and twenty-three up, and a pack on a ledge
        /// no path reaches is a pull the puller would walk into a wall for. The probe
        /// is one A* per candidate, so only the nearest few are tested.
        int32 PackProbes = 0; // Bot.Dungeon.PackProbes
        /// How close other living creatures have to stand to count as *one* pack
        /// with the candidate - the cluster the pull drags in (social aggro and the
        /// party's own AoE spread over about this much).
        float PackRadius = 0.0f; // Bot.Dungeon.PackRadius
        int32 PartiesPerDungeon = 0; // Bot.Dungeon.PartiesPerDungeon
        float PartyGatherRadius = 0.0f; // Bot.Dungeon.PartyGatherRadius
        int32 PartySize = 0; // Bot.Dungeon.PartySize
        /// The density-paced pull - the reference mine's own pull
        /// segmentation (`Voidspark`'s `State_Idle.cpp`: `pack_clear_0c =
        /// fightable_attackers_count() < 3 && near_real_hostiles_0c < 4 &&
        /// hp_pct() > 35`). The three caps of the one gate both pull paths ask
        /// (`BotPullerOrders::MeasurePullDensity`):
        ///
        ///   * `Bot.Dungeon.PullMaxEngaged` - how many fightable creatures may
        ///     already be *fighting the party* before the run stops opening new pulls
        ///     (the reference's own 3). This is the half the room skip never had: a
        ///     party already busy with three things does not open on a fourth,
        ///     whatever the room's size.
        ///   * `Bot.Dungeon.PullMaxNearby` - how many *un-engaged* fightable
        ///     hostiles may stand within `Bot.Dungeon.PackRadius` of the candidate
        ///     (the cluster the pull drags in) before it is passed over as too dense.
        ///     The number is the pass-over histogram the room skip produced: pack
        ///     sizes 7/8/9/10/11 seen 289/399/470/938/819 times, 13/14 seen 190/1233 -
        ///     7-11 are the honest trash clusters and the boss rooms (Randolph
        ///     Moloch's room is 7, Hogger's 6), 13-14 the blobs a run should not open
        ///     on. 12 is the top of that honest range.
        ///   * `Bot.Dungeon.PullMinHealthPct` - the puller's own health floor (the
        ///     reference's 35 %): a hurt party does not open on a fresh room.
        /// The engaged cap is 1: one pack at a time. Above 1 the next pull would open
        /// while creatures of the last fight are still on the party. At 1 a creature still fighting the party is the next
        /// pull, and the walk and the route wait for it (`UpdatePuller`).
        int32 PullMaxEngaged = 0; // Bot.Dungeon.PullMaxEngaged
        int32 PullMaxNearby = 0; // Bot.Dungeon.PullMaxNearby
        float PullMinHealthPct = 0.0f; // Bot.Dungeon.PullMinHealthPct
        /// How far from the run's search point the puller looks for the next pack.
        float PullRange = 0.0f; // Bot.Dungeon.PullRange
        /// How long a pull may stay open without the puller closing on the pack
        /// before the pack is given up on (`Bot.Dungeon.PullTimeoutSeconds`). The
        /// path probe above is the decision; this is the watchdog for everything it
        /// cannot see (a mob that moved behind a wall, a navigation grid that changed
        /// under a running pull) - a pull nobody can close is abandoned and logged
        /// instead of held for ever.
        int32 PullTimeoutSeconds = 0; // Bot.Dungeon.PullTimeoutSeconds
        bool QueueWithoutPlayer = false; // Bot.Dungeon.QueueWithoutPlayer
        int32 StuckSeconds = 0; // Bot.Dungeon.StuckSeconds
        /// The guided walk's clear-the-way reach
        /// (`Bot.Dungeon.WalkClearRange`): while the party walks to a guide step's
        /// point, a fightable hostile this close to the puller and in its line of
        /// sight - what would aggro on the party as it walks past - is pulled before
        /// the walk goes on. The Stockade's main hall is the case: its
        /// prisoners line the corridor the guide's first step walks through.
        /// 0 pulls nothing on the way.
        float WalkClearRange = 0.0f; // Bot.Dungeon.WalkClearRange
        /// In a keystone run the tank walks to the next pull once the rest of the pack dies within this many seconds
        /// (`BotDungeonPrepRules::LeavesLeftover`). 0: only once every creature is dead.
        float WalkOnLeftoverSeconds = 0.0f; // Bot.Dungeon.WalkOnLeftoverSeconds
        /// In a keystone run the tank brings the next route pull to the fight while it stands within this many yards of it and
        /// the two together are projected to be survived (`BotGatherCapacity::FitsBeside`). 0: one pull after another.
        float OverlapPullYards = 0.0f; // Bot.Dungeon.OverlapPullYards
        float CarriedBossMaxChance = 0.0f; // Bot.Dungeon.CarriedBossMaxChance
        /// In a keystone run a gather holds at most this many creatures, the ones still fought counted by the share of
        /// their health; its first pull is always taken. 0: no bound. A run's own value (`.bots dungeon gathermax`) wins.
        uint32 GatherMaxCreatures = 0; // Bot.Dungeon.GatherMaxCreatures
        /// Whether the fights move the entries' damage rows (`bot_gather_incoming`). false: they stay as loaded, so waves of parties compare.
        bool GatherLearn = true; // Bot.Dungeon.GatherLearn
        /// A keystone run's route follows its enemy forces (`BotForcesOrders`): a pack off the route is added when the forces fall
        /// short.
        bool KeystoneForces = false; // Bot.Dungeon.KeystoneForces
        /// With `KeystoneForces`: a pack of the route is left standing when the forces are too many.
        bool ForcesLeaveOut = false; // Bot.Dungeon.ForcesLeaveOut
        /// --- the wipe cascade ----------------------------------
        ///
        /// The reference's own tuning, ported as defaults (its wipe pair is hardcoded):
        /// `dead on this map >= max(3, members / 2)` above five members and `>= 3` at
        /// or below (Voidspark, State_Idle.cpp: "3 dead in a 5-man = 60% gone (wipe),
        /// but 3 dead in a 25-man raid = 12%"), a 10 yd arrival radius, and its
        /// `kGroupRezWaitMs` of 90 s as the bound on waiting for a party to re-form -
        /// which is raised to 600 s (a Stockade wipe takes 135 s to
        /// re-form) and amended with the windowed death rate below.
        int32 WipeDeaths = 0; // Bot.Dungeon.WipeDeaths
        int32 WipeMaxRecoveries = 0; // Bot.Dungeon.WipeMaxRecoveries
        int32 WipeRecoverySeconds = 0; // Bot.Dungeon.WipeRecoverySeconds
        float WipeRegroupRadius = 0.0f; // Bot.Dungeon.WipeRegroupRadius
        float WipeReviveOffsetYards = 0.0f; // Bot.Dungeon.WipeReviveOffsetYards
        /// How many seconds of deaths count as one
        /// wipe. The reference's test is a live count, which the shipped revive-on
        /// config disperses as fast as it forms; `Bot.Dungeon.WipeDeaths` members
        /// dying *within* this window open the latch too. 0 measures no window and
        /// leaves the count alone (the pre-w1 behaviour).
        int32 WipeWindowSeconds = 0; // Bot.Dungeon.WipeWindowSeconds
        struct
        {
            bool Enabled = false; // Bot.Dungeon.Goal.Enabled
        } Goal;
        struct
        {
            /// The spread (max member distance from the centroid) below which a party is
            /// "together" for the idle classification.
            float CohereYards = 0.0f; // Bot.Dungeon.GroupStuck.CohereYards
            bool Enabled = false; // Bot.Dungeon.GroupStuck.Enabled
            /// How far the party's centroid may drift before it counts as *having moved* -
            /// which re-anchors the window. Below this a party shuffling in place is still
            /// standing still.
            float MoveYards = 0.0f; // Bot.Dungeon.GroupStuck.MoveYards
            /// The distance from the centroid beyond which a member counts as separated
            /// from the party - the stranded/split threshold, and the tank-forward
            /// threshold.
            float SplitYards = 0.0f; // Bot.Dungeon.GroupStuck.SplitYards
            /// The window the party has to stand still (as a whole) before its standing
            /// still means anything: shorter and a party mid-fight, mid-loot or mid-pull
            /// reads as stuck.
            int32 WindowSeconds = 0; // Bot.Dungeon.GroupStuck.WindowSeconds
        } GroupStuck;
        struct
        {
            bool Enabled = false; // Bot.Dungeon.Route.Enabled
        } Route;
        std::vector<uint32> DungeonIds; // Bot.Dungeon.DungeonId, parsed: the distinct non-zero ids of a comma/space separated list
    } Dungeon;
    struct
    {
        bool Enabled = false; // Bot.EncounterReport.Enabled
    } EncounterReport;
    struct
    {
        std::string File; // Bot.EventLog.File
        bool HealAmounts = false; // Bot.EventLog.HealAmounts
        int32 KeepFiles = 0; // Bot.EventLog.KeepFiles
        int32 Level = 0; // Bot.EventLog.Level
        int32 MaxAgeDays = 0; // Bot.EventLog.MaxAgeDays
        std::vector<uint32> TrackedAuras; // Bot.EventLog.TrackedAuras, parsed: the distinct non-zero spell ids of a comma/space separated list
    } EventLog;
    struct
    {
        float EliteMult = 0.0f; // Bot.Fight.EliteMult
        float GreyWeight = 0.0f; // Bot.Fight.GreyWeight
        float LevelGapStep = 0.0f; // Bot.Fight.LevelGapStep
        float RareMult = 0.0f; // Bot.Fight.RareMult
        bool Record = false; // Bot.Fight.Record
    } Fight;
    struct
    {
        float Distance = 0.0f; // Bot.Follow.Distance
        bool Enabled = false; // Bot.Follow.Enabled
    } Follow;
    struct
    {
        bool Enabled = false; // Bot.Heal.Enabled
        bool IncomingPredict = false; // Bot.Heal.IncomingPredict
        bool OpenWorld = false; // Bot.Heal.OpenWorld
        int32 PredictMs = 0; // Bot.Heal.PredictMs
        float Range = 0.0f; // Bot.Heal.Range
        float SpotDistance = 0.0f; // Bot.Heal.SpotDistance
        /// The heal swap policy's three numbers: the in-flight cast must still have at least this much left
        /// before abandoning it can buy anything (a cast about to land is never
        /// cancelled - "never below the floor"), the emergency member must be at least
        /// this many percentage points below the member the cast is aimed at, and two
        /// cancels by one bot must never follow each other closer than this.
        int32 SwapDeltaPct = 0; // Bot.Heal.SwapDeltaPct
        bool SwapEnabled = false; // Bot.Heal.SwapEnabled
        int32 SwapFloorMs = 0; // Bot.Heal.SwapFloorMs
        int32 SwapIntervalMs = 0; // Bot.Heal.SwapIntervalMs
        struct
        {
            int32 Absorb = 0; // Bot.Heal.LeadMs.Absorb
            int32 External = 0; // Bot.Heal.LeadMs.External
            int32 Heal = 0; // Bot.Heal.LeadMs.Heal
        } LeadMs;
    } Heal;
    struct
    {
        bool Area = false; // Bot.Loot.Area
        bool DiscardJunk = false; // Bot.Loot.DiscardJunk
        bool Enabled = false; // Bot.Loot.Enabled
        bool Money = false; // Bot.Loot.Money
    } Loot;
    struct
    {
        bool DefaultBuild = false; // Bot.OmniumFolio.DefaultBuild
    } OmniumFolio;
    struct
    {
        bool Enable = false; // Bot.Perf.Enable
        int32 WindowSeconds = 0; // Bot.Perf.WindowSeconds
    } Perf;
    struct
    {
        int32 LevelStallMinutes = 0; // Bot.Problems.LevelStallMinutes
        int32 StepDwellMinutes = 0; // Bot.Problems.StepDwellMinutes
    } Problems;
    struct
    {
        int32 HuntPoints = 0; // Bot.Quest.HuntPoints
        std::string RewardedAtAttach; // Bot.Quest.RewardedAtAttach
    } Quest;
    struct
    {
        bool AbandonUnwantedQuests = false; // Bot.Questing.AbandonUnwantedQuests
        bool Debug = false; // Bot.Questing.Debug
        bool Enabled = false; // Bot.Questing.Enabled
        int32 GrindBudget = 0; // Bot.Questing.GrindBudget
        /// The grind's radius (yd) and budget (minutes) defaults - `Bot.Questing.GrindRadius` /
        /// `Bot.Questing.GrindBudget`.
        float GrindRadius = 0.0f; // Bot.Questing.GrindRadius
        std::string GuideSource; // Bot.Questing.GuideSource
        /// Per-step watchdog: abandon a step that has not advanced in this long.
        int32 KillTimeout = 0; // Bot.Questing.KillTimeout
        bool LogProblems = false; // Bot.Questing.LogProblems
        /// --- Target-level guard ----------------------------
        /// How many levels above the bot a step's *target creatures* may resolve to
        /// and still be fought. The level compared is the one the core computes for
        /// this bot (`Creature::GetLevelForTarget`: the target's content band, per the
        /// bot's own Chromie Time flags, clamped into the bot's level), not the
        /// unredirected band's max a spawn is created at - so a 10..30 zone's level-30
        /// spawns resolve to a level-15 bot as level 15 and are *not* refused.
        /// Three levels is the usual "still doable" gap: above it a solo target's
        /// miss/crit/damage tables and its health/armour multipliers move against the
        /// bot faster than its own gear closes the gap. Tunable at runtime
        /// (`Bot.Questing.MaxTargetLevelDelta`); a negative value disables the guard
        /// and leaves only the death counter (`step_kills_bot`).
        int32 MaxTargetLevelDelta = 0; // Bot.Questing.MaxTargetLevelDelta
        /// A multi-target objective (e.g. extinguishing 8 vineyard fires) needs to
        /// travel between its targets, so 30 s is far too short.
        int32 ObjectiveTimeout = 0; // Bot.Questing.ObjectiveTimeout
        int32 SceneHoldSeconds = 0; // Bot.Questing.SceneHoldSeconds
        int32 StepTimeout = 0; // Bot.Questing.StepTimeout
        float StickyKillRadius = 0.0f; // Bot.Questing.StickyKillRadius
        float TargetSnapYd = 0.0f; // Bot.Questing.TargetSnapYd
        /// The *walk* half of a step whose action walks to a target and then interacts
        /// with it. The step's own
        /// budget above bounds the interaction; this bounds the walk, so a distant but
        /// reachable target is not recorded as an uncreditable objective. A walker
        /// covers ~7 yd/s, so 240 s is ~1 600 yd of *path* - the walk that made this
        /// necessary was 1 200 yd with 119 yd left when the 180 s Click budget ran out
        /// (quest 26736's Kurzen Cage), and the fleet's longest single-hop walks are
        /// in the same league. A mounted bot covers more.
        int32 TravelTimeout = 0; // Bot.Questing.TravelTimeout
        /// But a turn-in whose objectives are still pending has nothing to do: rewind
        /// to the objective step quickly instead of idling at the giver for the full
        /// travel timeout.
        int32 TurnInRetry = 0; // Bot.Questing.TurnInRetry
        /// A turn-in normally requires walking back to the quest giver, which can be
        /// much longer than 30 s on a starter route; give it room before deciding it
        /// is stuck.
        int32 TurnInTimeout = 0; // Bot.Questing.TurnInTimeout
    } Questing;
    struct
    {
        std::string DungeonId; // Bot.Raid.DungeonId
        bool Enabled = false; // Bot.Raid.Enabled
        int32 PartiesPerWing = 0; // Bot.Raid.PartiesPerWing
        std::vector<uint32> DungeonIds; // Bot.Raid.DungeonId, parsed like Dungeon.DungeonIds
    } Raid;
    struct
    {
        bool Enabled = false; // Bot.Resurrect.Enabled
        /// The resurrect reach of a bot that knows no resurrection, when `Bot.Resurrect.Range` is unset. A bot's own reach is
        /// `BotRotationMgr::ResurrectRange`, from its resurrections' ranges; the cast re-checks the real range and reports
        /// the refusal. A bot does not walk to a corpse.
        float Range = 0.0f; // Bot.Resurrect.Range
    } Resurrect;
    struct
    {
        int32 CooldownMs = 0; // Bot.Retreat.CooldownMs
        float Distance = 0.0f; // Bot.Retreat.Distance
        bool Enabled = false; // Bot.Retreat.Enabled
        /// --- Pack retreat ----------------------------------
        /// The `step_kills_bot` rows are not a level gap: every target resolves to the bot's own
        /// level (`Kurzen Jungle Fighter`: `level 30 (for this bot 19)`, hp x0.488,
        /// dmg x0.479) - they are a bot losing a fight at *correctly scaled* content.
        /// The shape is a camp, not a mob: the target's neighbours join in (and the
        /// assist/rotation only ever answer what is already hitting the bot), so the
        /// bot trades blows with two or three scaled humanoids at once, or with one
        /// elite, and dies. Self-defence cannot win that; breaking contact can.
        ///
        /// The retreat is the honest lever (a `creature_template_difficulty` change
        /// would be a data lie for content that is fine for a human player at that
        /// level): when the fight is going badly - its projection says the
        /// bot dies before it kills, or it is below the health floor - the bot walks
        /// out of it, holds until it is out of combat and recovered, and the step
        /// re-approaches. `step_kills_bot` stays the last resort it was designed to be.
        ///
        /// A victim that is nearly dead is finished instead: retreating from a fight
        /// the bot is winning wastes the kill (and the loot/credit) for nothing.
        float FinishPct = 0.0f; // Bot.Retreat.FinishPct
        float FloorPct = 0.0f; // Bot.Retreat.FloorPct
        int32 HorizonMs = 0; // Bot.Retreat.HorizonMs
        float Margin = 0.0f; // Bot.Retreat.Margin
        int32 MaxMs = 0; // Bot.Retreat.MaxMs
        int32 MinSampleMs = 0; // Bot.Retreat.MinSampleMs
        /// How far the bot must have moved since the previous re-aim for the escape
        /// line to count as walkable. Below it the line is blocked and the direction
        /// is re-chosen.
        float ProgressYd = 0.0f; // Bot.Retreat.ProgressYd
        float RecoverPct = 0.0f; // Bot.Retreat.RecoverPct
        /// --- A retreat that reaches a *safe* place -----------
        /// A retreat only works when it ends out of the fight and recovered. A break-off that
        /// runs out its budget hands the step back below the health floor or with an attacker still
        /// on the bot, and the step action resumed there walks it straight back into the fight.
        ///
        /// Walking 40 yd along the line away from the attackers' centre fails two ways:
        ///
        /// - The line is chosen *geometrically*, so it can run the bot into a
        ///   creature that is not in the fight yet (the escape line of quest 26743's
        ///   `kill Bloodscalp Scavenger` step runs into a `River Crocolisk`, entry 1150, which
        ///   joins the chasers).
        /// - A re-aim that follows a walk which did *not* move the bot re-issues
        ///   (almost) the same destination, and `MoveTo`'s de-duplication then skips
        ///   it: the bot keeps aiming at the same blocked point while still in the fight.
        ///
        /// So the candidate escape points are scored and the one that does not *add* an
        /// attacker is taken.
        /// How far around a candidate escape point a creature that is not already
        /// attacking the bot makes that point unsafe. 0 disables the preference
        /// (the plain straight-away line).
        float SafeRadius = 0.0f; // Bot.Retreat.SafeRadius
        int32 WindowMs = 0; // Bot.Retreat.WindowMs
    } Retreat;
    struct
    {
        bool AoePreference = false; // Bot.Rotation.AoePreference
        bool CastingKick = false; // Bot.Rotation.CastingKick
        bool Debug = false; // Bot.Rotation.Debug
        bool Enabled = false; // Bot.Rotation.Enabled
        bool InterruptClaim = false; // Bot.Rotation.InterruptClaim
        std::string Strategy; // Bot.Rotation.Strategy
    } Rotation;
    struct
    {
        bool Unstack = false; // Bot.Spacing.Unstack
    } Spacing;
    struct
    {
        bool AutoAssign = false; // Bot.Spec.AutoAssign
    } Spec;
    struct
    {
        std::string CameraAccount; // Bot.Stage.CameraAccount
        std::string Dir; // Bot.Stage.Dir
        std::string File; // Bot.Stage.File
        int32 WaitTimeout = 0; // Bot.Stage.WaitTimeout
    } Stage;
    struct
    {
        float AggroCap = 0.0f; // Bot.Target.AggroCap
        float AggroMargin = 0.0f; // Bot.Target.AggroMargin
        int32 CaughtMs = 0; // Bot.Target.CaughtMs
        float CorridorHalfWidth = 0.0f; // Bot.Target.CorridorHalfWidth
        float CorridorLength = 0.0f; // Bot.Target.CorridorLength
        float EdgeWindow = 0.0f; // Bot.Target.EdgeWindow
        int32 IdleDecisionMs = 0; // Bot.Target.IdleDecisionMs
        int32 MaxLevelAbove = 0; // Bot.Target.MaxLevelAbove
        float PackRadius = 0.0f; // Bot.Target.PackRadius
        float SwitchYd = 0.0f; // Bot.Target.SwitchYd
        int32 UnreachableMs = 0; // Bot.Target.UnreachableMs
        struct
        {
            float AreaYd = 0.0f; // Bot.Target.Hunt.AreaYd
            float DangerLimit = 0.0f; // Bot.Target.Hunt.DangerLimit
            float DangerStep = 0.0f; // Bot.Target.Hunt.DangerStep
            float DefaultKillSec = 0.0f; // Bot.Target.Hunt.DefaultKillSec
            float DefaultLoss = 0.0f; // Bot.Target.Hunt.DefaultLoss
            bool Enabled = false; // Bot.Target.Hunt.Enabled
            int32 HoldMs = 0; // Bot.Target.Hunt.HoldMs
            float MarginYd = 0.0f; // Bot.Target.Hunt.MarginYd
            int32 RankMs = 0; // Bot.Target.Hunt.RankMs
            float RangeYd = 0.0f; // Bot.Target.Hunt.RangeYd
            int32 RecheckMs = 0; // Bot.Target.Hunt.RecheckMs
            int32 SkipMs = 0; // Bot.Target.Hunt.SkipMs
            int32 WaitMs = 0; // Bot.Target.Hunt.WaitMs
            float WalkYd = 0.0f; // Bot.Target.Hunt.WalkYd
        } Hunt;
        struct
        {
            int32 DwellMs = 0; // Bot.Target.Area.DwellMs
            float Enter = 0.0f; // Bot.Target.Area.Enter
            float Exit = 0.0f; // Bot.Target.Area.Exit
            float PointRange = 0.0f; // Bot.Target.Area.PointRange
            float PointWeight = 0.0f; // Bot.Target.Area.PointWeight
            float ViewRange = 0.0f; // Bot.Target.Area.ViewRange
            float ViewWeight = 0.0f; // Bot.Target.Area.ViewWeight
        } Area;
        struct
        {
            int32 MaxBreakOffs = 0; // Bot.Target.Grab.MaxBreakOffs
        } Grab;
        struct
        {
            float ClearYd = 0.0f; // Bot.Target.Leave.ClearYd
            int32 FightBackMs = 0; // Bot.Target.Leave.FightBackMs
        } Leave;
    } Target;
    struct
    {
        std::string CharacterName; // Bot.Test.CharacterName
        int32 Class = 0; // Bot.Test.Class
        std::string Email; // Bot.Test.Email
        int32 Gender = 0; // Bot.Test.Gender
        std::string Password; // Bot.Test.Password
        int32 Race = 0; // Bot.Test.Race
        bool UseNPE = false; // Bot.Test.UseNPE
    } Test;
    struct
    {
        int32 DeadlyFloorPct = 0; // Bot.Timeline.DeadlyFloorPct
        bool Enable = false; // Bot.Timeline.Enable
        bool ExternalReserve = false; // Bot.Timeline.ExternalReserve
        bool GroupCooldown = false; // Bot.Timeline.GroupCooldown
        int32 GroupCooldownMembers = 0; // Bot.Timeline.GroupCooldownMembers
        int32 HealWindowMs = 0; // Bot.Timeline.HealWindowMs
        int32 HorizonMs = 0; // Bot.Timeline.HorizonMs
        bool KickAssign = false; // Bot.Timeline.KickAssign
        float KickStepInYards = 0.0f; // Bot.Timeline.KickStepInYards
        bool PeriodicCounting = false; // Bot.Timeline.PeriodicCounting
        bool PredictedDefensive = false; // Bot.Timeline.PredictedDefensive
        int32 RefreshMs = 0; // Bot.Timeline.RefreshMs
    } Timeline;
    struct
    {
        struct
        {
            bool Enabled = false; // Bot.Travel.Executor.Enabled
            int32 WalkValidator = 0; // Bot.Travel.Executor.WalkValidator
        } Executor;
        struct
        {
            bool Enabled = false; // Bot.Travel.Flight.Enabled
            float MinDistance = 0.0f; // Bot.Travel.Flight.MinDistance
            float Speed = 0.0f; // Bot.Travel.Flight.Speed
        } Flight;
        struct
        {
            int32 CooldownSeconds = 0; // Bot.Travel.NavLink.CooldownSeconds
            bool Enabled = false; // Bot.Travel.NavLink.Enabled
        } NavLink;
    } Travel;
    struct
    {
        int32 CriticalDurabilityPct = 0; // Bot.Vendor.CriticalDurabilityPct
        int32 CriticalFreeSlots = 0; // Bot.Vendor.CriticalFreeSlots
        float DetourRange = 0.0f; // Bot.Vendor.DetourRange
        bool Enabled = false; // Bot.Vendor.Enabled
        int32 RepairBelowPct = 0; // Bot.Vendor.RepairBelowPct
        int32 SellMinItems = 0; // Bot.Vendor.SellMinItems
        struct
        {
            bool Enabled = false; // Bot.Vendor.Mount.Enabled
        } Mount;
    } Vendor;

    /// The current snapshot; the first call loads it.
    static BotConfig const* Get();
    /// Read every key from sConfigMgr into a new snapshot and publish it.
    static void Load();
};

#define sBotConfig BotConfig::Get()

#endif
