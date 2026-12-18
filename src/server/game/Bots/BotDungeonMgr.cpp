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

#include "BotDungeonMgr.h"
#include "BotIds.h"
#include "BotPerf.h"
#include "BotInstanceController.h"
#include "BotPrePull.h"
#include "BotEventLog.h"
#include "BotWalkValidator.h"
#include "BotAI.h"
#include "Random.h"
#include "BotSteer.h"
#include "BotCombatMetrics.h"
#include "BotConsumables.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "AbstractFollower.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "SpellHistory.h"
#include "BotEncounter.h"
#include "BotGuideMgr.h"
#include "BotHazardMgr.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotLootMgr.h"
#include "BotRotationMgr.h"
#include "BotTravelMgr.h"
#include "BotMgr.h"
#include "GameTime.h"
#include "DB2Structure.h"
#include "ObjectMgr.h"
#include "WorldStateMgr.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "Config.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "GameObject.h"
#include "DatabaseEnv.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "Log.h"
#include "LootItemType.h"
#include <chrono>
#include "Map.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Pet.h"
#include "Player.h"
#include "QuestDef.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "WaypointManager.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace
{
    /// How far from the run's search point the puller looks for the next pack.
    constexpr float BOT_DUNGEON_PULL_RANGE = 60.0f;
    /// The guided walk's clear-the-way reach
    /// (`Bot.Dungeon.WalkClearRange`): while the party walks to a guide step's
    /// point, a fightable hostile this close to the puller and in its line of
    /// sight - what would aggro on the party as it walks past - is pulled before
    /// the walk goes on. The Stockade's main hall is the case: its
    /// prisoners line the corridor the guide's first step walks through.
    /// 0 pulls nothing on the way.
    constexpr float BOT_DUNGEON_WALK_CLEAR_RANGE = 30.0f;
    // Bot.Dungeon.BossRoomClearRange's default: the trash around a boss head that is pulled before it.
    constexpr float BOT_DUNGEON_BOSS_ROOM_CLEAR_RANGE = 40.0f;
    /// A creature out of the puller's sight is on the walk's way while the puller stands within its harmful aura's
    /// radius plus this.
    constexpr float BOT_DUNGEON_HAZARD_AURA_WAY_YD = 5.0f;
    /// How close other living creatures have to stand to count as *one* pack
    /// with the candidate - the cluster the pull drags in (social aggro and the
    /// party's own AoE spread over about this much).
    constexpr float BOT_DUNGEON_PACK_RADIUS = 12.0f;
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
    constexpr int32 BOT_DUNGEON_MAX_PACK = 0;
    /// How far around a head (a guide target, or the head `PickNextPack` chose,
    /// whatever its distance from the puller) the pack pool is gathered, for the
    /// creatures its one assistance hop can reach (`PackRadius` + the core's
    /// `CreatureFamilyAssistanceRadius`, with room to spare).
    constexpr float BOT_DUNGEON_LINK_POOL_YARDS = 40.0f;
    /// The density-paced pull - the reference mine's own pull
    /// segmentation (`Voidspark`'s `State_Idle.cpp`: `pack_clear_0c =
    /// fightable_attackers_count() < 3 && near_real_hostiles_0c < 4 &&
    /// hp_pct() > 35`). The three caps of the one gate both pull paths ask
    /// (`BotDungeonMgr::PullDensity`):
    ///
    ///   * `BOT_DUNGEON_PULL_MAX_ENGAGED` - how many fightable creatures may
    ///     already be *fighting the party* before the run stops opening new pulls
    ///     (the reference's own 3). This is the half the room skip never had: a
    ///     party already busy with three things does not open on a fourth,
    ///     whatever the room's size.
    ///   * `BOT_DUNGEON_PULL_MAX_NEARBY` - how many *un-engaged* fightable
    ///     hostiles may stand within `Bot.Dungeon.PackRadius` of the candidate
    ///     (the cluster the pull drags in) before it is passed over as too dense.
    ///     The number is the pass-over histogram the room skip produced: pack
    ///     sizes 7/8/9/10/11 seen 289/399/470/938/819 times, 13/14 seen 190/1233 -
    ///     7-11 are the honest trash clusters and the boss rooms (Randolph
    ///     Moloch's room is 7, Hogger's 6), 13-14 the blobs a run should not open
    ///     on. 12 is the top of that honest range.
    ///   * `BOT_DUNGEON_PULL_MIN_HEALTH_PCT` - the puller's own health floor (the
    ///     reference's 35 %): a hurt party does not open on a fresh room.
    /// The engaged cap is 1: one pack at a time. Above 1 the next pull would open
    /// while creatures of the last fight are still on the party. At 1 a creature still fighting the party is the next
    /// pull, and the walk and the route wait for it (`UpdatePuller`).
    constexpr int32 BOT_DUNGEON_PULL_MAX_ENGAGED = 1;
    /// How close the end of the puller's path has to come to a
    /// candidate, beyond its melee range, for the candidate to count as one the
    /// puller can walk to. The pathfinder returns a partial path
    /// (`PATHFIND_INCOMPLETE`) to a creature off the mesh; a Stone Sleeper on
    /// Shadowfang Keep's courtyard wall (z 100 over a courtyard at z 80) was
    /// picked that way, and the puller chased the partial path for the whole
    /// `Bot.Dungeon.PullTimeoutSeconds` through the courtyard's packs.
    constexpr float BOT_DUNGEON_PULL_REACH_YARDS = 5.0f;
    /// A partial path's last segment that climbs or drops more than this, and more than twice its length on
    /// the ground, is not a walk: it is the end point Detour appends at the destination's own height (see
    /// `PullPointReach`).
    constexpr float BOT_DUNGEON_PULL_SNAP_CLIMB_YARDS = 2.5f;
    /// How long a patrol's verdict (every node of its waypoint path reached from the puller) is kept, and how
    /// far the puller may move from where it was asked before it is asked again. Door states change during a run (the
    /// Courtyard Door opens when Baron Ashbury dies), so the verdict is short-lived.
    constexpr uint32 BOT_DUNGEON_PATROL_REACH_MS = 10000;
    constexpr float BOT_DUNGEON_PATROL_REACH_MOVED_YARDS = 15.0f;
    /// How far beyond a creature's own aggro radius
    /// (`Creature::GetAttackDistance`) the puller's path counts as passing it -
    /// the party walks a few yards to either side of the puller's line - and how
    /// far above or below the path it may stand. A creature the path passes this
    /// close to, in its line of sight, before the path reaches the pack's own
    /// aggro radius, is pulled first.
    constexpr float BOT_DUNGEON_PATH_AGGRO_MARGIN = 5.0f;
    constexpr float BOT_DUNGEON_PATH_AGGRO_HEIGHT = 6.0f;
    /// The reach of the trash list written as a guide order's encounter goes in progress (`LogBossPullTrash`): the
    /// boss's floor and the way the party walked onto it.
    constexpr float BOT_DUNGEON_BOSS_PULL_TRASH_RANGE = 130.0f;
    constexpr float BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT = 12.0f;
    /// How long `PickNextPack` reuses a head's path answer while the puller has not moved
    /// (`BOT_DUNGEON_HEAD_REACH_STILL_YARDS`) and the head has moved no farther than a walk covers in that time
    /// (`BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS`), and how many answers a run keeps before the stale ones are dropped.
    constexpr uint32 BOT_DUNGEON_HEAD_REACH_MS = 500;
    constexpr float BOT_DUNGEON_HEAD_REACH_STILL_YARDS = 0.5f;
    constexpr float BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS = 2.0f;
    constexpr std::size_t BOT_DUNGEON_HEAD_REACH_KEEP = 128;
    /// The margin past `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE` the near-boss gather adds for the combat reaches.
    constexpr float BOT_DUNGEON_NEAR_BOSS_GATHER_SLACK_YD = 50.0f;
    /// A creature within an un-engaged encounter boss's aggro distance plus this is pulled by a ranged taunt, not walked to:
    /// the tank's melee spot and the party's spread round it would reach the boss.
    constexpr float BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD = 15.0f;
    /// A creature out of the puller's sight this far or more below its feet is under the floor's edge: the ranged pull's
    /// sight point reaches it.
    constexpr float BOT_DUNGEON_RANGED_PULL_BELOW_YD = 2.5f;
    /// How many times one pick may move to the group its path passes
    /// before the candidate is given up for this tick.
    constexpr uint32 BOT_DUNGEON_PATH_HOPS = 3;
    constexpr int32 BOT_DUNGEON_PULL_MAX_NEARBY = 12;
    constexpr int32 BOT_DUNGEON_PULL_MIN_HEALTH_PCT = 35;
    /// How close the party has to be to the puller before it opens on the next
    /// pack: the pull waits for the party rather than leaving it behind (the
    /// same shape as the quest layer's `Bot.Assist.Leash`, but this one holds the
    /// puller *before* the fight instead of dropping a target after it).
    /// 12 yd, every member in line of sight of the tank (`PartyGathered`). At 30 yd a Shadowfang Keep
    /// pull opened with the healer 34-38 yd from the tank once it walked in, and the tank died out of its reach.
    /// How long the tank holds against one unsafe target that does not come closer.
    constexpr uint32 BOT_DUNGEON_UNSAFE_HOLD_MS = 15000;
    constexpr float BOT_DUNGEON_GATHER_RADIUS = 12.0f;
    /// The gather radius of \a bot's group: `Bot.Dungeon.PartyGatherRadius` for a party of five, grown with the square
    /// root of the member count past five, so the area it holds grows with the bodies standing in it (a raid of 25
    /// gathers within 2.2 times the party's radius). A raid column walking behind its anchor is longer than a party's,
    /// and a party radius held it still every few yards.
    float GatherRadiusFor(Player const* bot)
    {
        float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", BOT_DUNGEON_GATHER_RADIUS));
        Group const* const group = bot ? bot->GetGroup() : nullptr;
        uint32 const members = group ? group->GetMembersCount() : 1;
        return members > 5 ? radius * std::sqrt(float(members) / 5.0f) : radius;
    }
    /// The tank's hold spot. The margin on an un-engaged hostile's aggro radius
    /// (`Creature::GetAttackDistance`) a hold spot, a chase or a step back has to stay out of; the height band of
    /// that test; how far back along its trail the tank looks for a spot; the trail's spacing and length; how
    /// long the tank waits on the spot for a pack member that holds range before it may chase one standing clear;
    /// how close to the spot a target counts as at it; and the refused-move row's throttle.
    constexpr float BOT_DUNGEON_CLEAR_SPOT_MARGIN = 5.0f;
    constexpr float BOT_DUNGEON_CLEAR_SPOT_HEIGHT = 6.0f;
    /// The extra search radius of `ClearOfUnengaged` for an encounter boss's combat reach.
    constexpr float BOT_DUNGEON_BOSS_REACH_SEARCH_YD = 40.0f;
    constexpr float BOT_DUNGEON_HOLD_SPOT_BACK_YD = 25.0f;
    /// The farthest a member's own point in a nav link's mouth lies from the mouth coordinate.
    constexpr float BOT_DUNGEON_NAV_APPROACH_SPREAD_YD = 2.5f;
    /// How long after the run's tank used a use link its followers on the near side walk to that link.
    constexpr uint32 BOT_DUNGEON_USE_FOLLOW_MS = 120000;
    constexpr float BOT_DUNGEON_TRAIL_STEP_YD = 3.0f;
    constexpr size_t BOT_DUNGEON_TRAIL_POINTS = 24;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_WAIT_MS = 8000;
    constexpr float BOT_DUNGEON_HOLD_SPOT_AT_YD = 2.5f;
    constexpr float BOT_DUNGEON_HOLD_SPOT_REACH_YD = 6.0f;
    /// The spot wait holds only while the target comes to the spot: a target that has not come this many yards
    /// closer to it within `BOT_DUNGEON_HOLD_SPOT_COME_MS` (it fights a member where it stands, casts from range or
    /// is held by something else) ends the wait, and the tank goes to it.
    /// A target whose victim is another unit (a member it fights where it stands, the second tank) is not coming:
    /// the wait ends for it once `BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS` of the wait have passed (the opener's threat lands).
    constexpr float BOT_DUNGEON_HOLD_SPOT_COME_YD = 2.0f;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_COME_MS = 2000;
    constexpr uint32 BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS = 1000;
    constexpr uint32 BOT_DUNGEON_MOVE_REFUSED_RELOG_MS = 3000;
    /// The party's melee spread round a target the tank fights: the yards the chase test adds to every
    /// un-engaged hostile's aggro radius around the target's point.
    constexpr float BOT_DUNGEON_PARTY_SPREAD_YD = 8.0f;
    /// The sight pull (`BotDungeonMgr::TankSightPull`): a target whose melee points are all inside an encounter
    /// boss's aggro radius is taunted, then the party stands on a point out of its line of sight so it walks out of the
    /// radius to its victim. The yards the point's clear test adds for the party standing round it; the ring the points
    /// are searched on round the tank (nearest first) and how many get a navmesh path; the distance that counts as beyond
    /// a caster's spell range when the point still sees it (Shadow Bolt 12739 reaches 40 yd); how long the tank waits for
    /// its taunt to turn the target before the party moves anyway; the pull's whole bound (the target walks 7 yd/s, the
    /// party's walk to the point is under 10 s: a target that has not left the radius by then is not coming and the
    /// melee gate's behaviour resumes); how long a member follows the point after the tank last asked for it; and how
    /// often the start test (12 melee points) runs per run.
    constexpr float BOT_DUNGEON_SIGHT_SPREAD_YD = 3.0f;
    constexpr float BOT_DUNGEON_SIGHT_RING_MIN_YD = 6.0f;
    constexpr float BOT_DUNGEON_SIGHT_RING_MAX_YD = 45.0f;
    constexpr float BOT_DUNGEON_SIGHT_RING_STEP_YD = 3.0f;
    constexpr uint32 BOT_DUNGEON_SIGHT_BEARINGS = 16;
    constexpr uint32 BOT_DUNGEON_SIGHT_MAX_PATHS = 12;
    constexpr float BOT_DUNGEON_SIGHT_RANGE_YD = 40.0f;
    constexpr float BOT_DUNGEON_SIGHT_STEP_YD = 1.5f;
    constexpr uint32 BOT_DUNGEON_SIGHT_MAX_STOPS = 24;
    constexpr uint32 BOT_DUNGEON_SIGHT_TAUNT_WAIT_MS = 4000;
    constexpr float BOT_DUNGEON_SIGHT_TAUNT_YD = 30.0f;
    constexpr uint32 BOT_DUNGEON_SIGHT_PULL_MS = 30000;
    constexpr uint32 BOT_DUNGEON_SIGHT_SEEN_MS = 1500;
    constexpr uint32 BOT_DUNGEON_SIGHT_TEST_MS = 1000;
    /// The conjure search radius (Refreshment Table / Soulwell place detection and take). It
    /// is an object search, not the party's spacing: a member within the gather radius of the anchor on one side
    /// stands up to twice that from a table a placer put down on the other, so it keeps the 30 yd it always had.
    constexpr float BOT_DUNGEON_CONJURE_RADIUS = 30.0f;
    /// An instance-entry questgiver farther than this from a member is out of its reach (the member skips the quest).
    constexpr float BOT_DUNGEON_ENTRY_QUEST_RADIUS = 60.0f;
    /// The walk and the interaction of one member are dropped after this long.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_WALK_MS = 25000;
    /// How often a member out of combat looks for a carried flask whose aura it lacks.
    constexpr uint32 BOT_DUNGEON_FLASK_CHECK_MS = 5000;
    /// The party's first-pull hold for the members that still owe an entry quest.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_HOLD_MS = 30000;
    /// A walk hold, once begun, ends only when every member is within this fraction of the gather radius
    /// (12 yd -> 8 yd). Released at the radius itself, the anchor stepped on the tick a trailing follower crossed back
    /// inside it, the shape flipped to strung out again, and the party crept along with one member at the radius edge.
    /// A member standing on its arrived follow stop (`BotAI::StandsOnFollowStop`) releases at the full gather radius.
    constexpr float BOT_DUNGEON_WALK_RELEASE_FRACTION = 2.0f / 3.0f;
    /// The yards an area spell's radius is widened by when a non-tank's area spell is tested against the
    /// creatures that are not fighting the party (the caster or its pet moves between two tests).
    constexpr float BOT_DUNGEON_AREA_OPEN_MARGIN = 5.0f;
    /// The gather hold's own bound. Without a bound a member frozen by
    /// the questing layer holds the pull for good (`holds the pull for the party: 3 of 5
    /// member(s) within 30 yd`, re-stated every 15 s relog). 45 s is three re-statements of that cadence: comfortably
    /// more than the honest walk-back (a member 50 yd out covers it in ~7 s) and
    /// more than the corpse hold it may be waiting on
    /// (`BOT_DUNGEON_RECOVERY_HOLD_MS` = 8 s), while staying under the guide
    /// step's own 60 s bound (`BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS`) so a held
    /// gather never costs the run the step it is on.
    constexpr int32 BOT_DUNGEON_GATHER_TIMEOUT_SECONDS = 45;
    /// The `use` link hold (the anchor in a use link's mouth, the Den's snow Ethereal Pyre) does not give up at
    /// the gather bound while a living member is still walking to it: the member holds a nav-link approach to that link's
    /// mouth, or cut its distance to the anchor by BOT_DUNGEON_USE_LINK_GAIN_YD within the last BOT_DUNGEON_USE_LINK_GAIN_MS
    /// or moved BOT_DUNGEON_USE_LINK_MOVE_YD from where it stood (a member walking round a winding corridor moves; one
    /// standing at a dead end does not). The hard bound
    /// is BOT_DUNGEON_USE_LINK_HOLD_MAX_MS from the hold's start: the Hoardmonger respawn to the snow pyre is about 600 yd
    /// of walk (about 90 s at run speed) plus the fights on the way, and the long approach itself is allowed 300 s
    /// (BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS).
    constexpr float BOT_DUNGEON_USE_LINK_GAIN_YD = 5.0f;
    constexpr float BOT_DUNGEON_USE_LINK_MOVE_YD = 20.0f;
    /// The tank stands "in" a use link's mouth for its members within the link's radius plus this (the tank's
    /// use_link hold stood 6.0 yd from the snow pyre's mouth point, the radius).
    constexpr float BOT_DUNGEON_USE_TANK_MOUTH_SLACK_YD = 3.0f;
    constexpr uint32 BOT_DUNGEON_USE_LINK_GAIN_MS = 20000;
    constexpr uint32 BOT_DUNGEON_USE_LINK_HOLD_MAX_MS = 300000;
    /// A gather hold not asked for this long has ended (the run walked, fought or left the question):
    /// the next ask starts a new hold with a fresh bound. A hold asked every tick keeps its clock.
    constexpr uint32 BOT_DUNGEON_GATHER_HOLD_GAP_MS = 5000;
    /// A gather hold does not wait out its bound for a member that cannot come: a living bot member out of combat,
    /// not crossing a link and holding no nav-link approach, beyond the gather radius, that has not cut its distance to
    /// the holding anchor by BOT_DUNGEON_REGROUP_GAIN_YD within BOT_DUNGEON_REGROUP_STUCK_MS and whose own path to the
    /// anchor does not get there (NOPATH, or INCOMPLETE short of the polygon cap with its end beyond the gather radius)
    /// is put beside the anchor by the follow layer's teleport (`BotAI::RegroupUnstick`). A member with a walk or a link
    /// walks it.
    constexpr float BOT_DUNGEON_REGROUP_GAIN_YD = 5.0f;
    constexpr uint32 BOT_DUNGEON_REGROUP_STUCK_MS = 15000;
    constexpr uint32 BOT_DUNGEON_REGROUP_PROBE_MS = 1000;   // a walk hold's stranded member is probed this often
    /// The *human leash*. The gather hold above waits for the
    /// *party*; a person inside it is a different fact with a different rule,
    /// because she has no compiled route to fall back on and no server-side
    /// pathfinder walking her: the run has to be close enough for her to
    /// *follow*. The user's own number - "probably less than 15 yards away" -
    /// and much tighter than the 30 yd the bots are held at. While it holds, the
    /// run calls her back in chat instead of standing there silently.
    constexpr float BOT_DUNGEON_HUMAN_LEASH_YARDS = 15.0f;
    /// How long the leash waits for the human before it says out loud what it is
    /// about to do (`Bot.Dungeon.HumanLeashWaitSeconds`). The user's own number:
    /// "after 3 minutes, give up" - long enough for a person to notice a chat
    /// line, read it and walk back, and short enough that a run is not held for
    /// ever by someone who left. It is the wait *before* the announcement, not
    /// the run's patience: the pull, the walk and the run itself are all still
    /// there, and coming back inside the leash undoes everything this clock did.
    constexpr int32 BOT_DUNGEON_HUMAN_LEASH_WAIT_SECONDS = 180;
    /// The grace between the announcement and the departure
    /// (`Bot.Dungeon.HumanLeashGraceSeconds`). The announcement is the run's
    /// last word, and this is the room a person gets to answer it - a full 30 s
    /// of it, *refreshed* for as long as she is coming back: the user's own
    /// refinement, "a player who is walking back is not an absent one". Only a
    /// player who is neither inside the leash nor closing for a whole grace is
    /// an absent one, and only then does the run leave.
    constexpr int32 BOT_DUNGEON_HUMAN_LEASH_GRACE_SECONDS = 30;
    /// How often the leash says its call while it waits
    /// (`Bot.Dungeon.HumanLeashCallSeconds`). Ten seconds is one chat line the
    /// party can read without it becoming noise, and it sits under the hold's
    /// own 15 s relog (`BOT_DUNGEON_HOLD_RELOG_MS`): the call is the one line a
    /// human is expected to act on, so it is the livelier of the two, and the
    /// throttle is what keeps it to one line per interval however fast the world
    /// ticks.
    constexpr int32 BOT_DUNGEON_HUMAN_LEASH_CALL_SECONDS = 10;
    /// What counts as a *move* between the give-up's announcement and the end of
    /// its grace, in yards. The player's position is sampled against where she
    /// stood the moment the announcement was made, and any real delta voids the
    /// give-up - the user's own trigger, "one step is enough": movement is what a
    /// person answers a chat line with, and a player who is *trying* is not an
    /// absent one whatever her distance. A client that is not moving reports the
    /// same position, so the floor only has to clear a synced position's own
    /// rounding; it is not a speed, so even the shortest step clears it.
    constexpr float BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS = 0.5f;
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
    constexpr int32 BOT_DUNGEON_ENTRY_SETTLE_TIMEOUT_SECONDS = 60;
    /// How far from the landing point the entry settle *looks* for a creature
    /// that would aggro it (`Creature::GetAttackDistance` clamps every aggro
    /// radius at 45 yd, so a scan this wide cannot miss the one that matters).
    /// The scan is a diagnostic, not a gate: what it finds is a fact about the
    /// instance's entrance coordinate (point), which no behaviour can
    /// fix - the run says so instead of pretending the settle keeps a party out
    /// of a fight it never had a choice about.
    constexpr float BOT_DUNGEON_ENTRY_POCKET_YARDS = 45.0f;
    /// How long the party loots a cleared pack before the puller moves on.
    constexpr uint32 BOT_DUNGEON_LOOT_SECONDS = 4;
    /// How far from the run's march anchor the kill book *observes* what the
    /// party is fighting (`Bot.Dungeon.KillBookRadius`). It exists as its own
    /// radius - and not simply "the committed pack" - because the book's whole
    /// point is the creature the *assist* picked up: the pull
    /// commits a pack inside `Bot.Dungeon.PullRange`, the assist can be in a
    /// fight 20 yd to the side of it, and the boss that walks into the party is
    /// in neither. The default is the pull's own reach, so the book sees at least
    /// everything a pull could have committed.
    constexpr float BOT_DUNGEON_BOOK_RADIUS = 60.0f;
    /// How often the kill book looks at the party's surroundings. A kill is
    /// credited from the corpse the book already recorded, so the scan only has
    /// to be faster than a creature's corpse stays: once a second.
    constexpr uint32 BOT_DUNGEON_BOOK_SCAN_MS = 1000;
    /// How often the credited corpses are looted. The pack's own loot window
    /// (`Bot.Dungeon.LootSeconds`) paces the *pack*; the book's loot pass is what
    /// covers a corpse the assist's fight left behind, and it runs on its own
    /// slower clock so a party does not re-open five loot views a tick.
    constexpr uint32 BOT_DUNGEON_LOOT_INTERVAL_MS = 1000;
    /// How long the run keeps clearing *after* the finder's own completion signal
    /// (`Bot.Dungeon.CompletionGraceSeconds`). It is the bound on the decided
    /// shape's one failure mode: the run's completion is a full clear minus the
    /// script's event-summoned bosses, so a boss the party cannot reach would
    /// hold the instance for ever. When the grace is spent the run leaves anyway,
    /// names the encounters it could not finish, and says that it was not a full
    /// clear. 0 disables the bound (hold until the full clear).
    constexpr int32 BOT_DUNGEON_COMPLETION_GRACE_SECONDS = 300;
    /// How long the *ending phase* (`UpdateEnding`) waits after the run's last pack
    /// is done before the party leaves (`Bot.Dungeon.EndingSeconds`). The finder
    /// completes a dungeon by flipping every member to `FINISHED_DUNGEON` on the
    /// tick of the final encounter's killing blow; the run does not stand down
    /// there but keeps its book so the killing blow is credited, logged and looted
    /// (the pack's own `Bot.Dungeon.LootSeconds` window), and this is the grace on
    /// top of it before the finder departure and the return home.
    constexpr int32 BOT_DUNGEON_ENDING_SECONDS = 5;
    /// The reason a run's summary line carries when it ended *completed* rather than
    /// because the party walked out or the group fell apart. From the LFG state
    /// alone the two look identical: one is a finished dungeon, the other an
    /// abandoned one. Every ending this manager starts names its own reason
    /// (`Run::EndingReason` - a full clear, the finder's completion on a map with no
    /// boss list, or the grace's bound on a full clear that never came); this is the
    /// safety net for a run whose reason is somehow empty.
    constexpr char const* BOT_DUNGEON_ENDED_COMPLETE =
        "the dungeon's final encounter is done and the finder declared the run finished - the party left the finder group and the instance";
    /// How many of the nearest candidates of a pack pick are probed with the
    /// core's own pathfinder before the pull commits. The nearest creature is not
    /// always one the party can walk to: in an instance the floor above the
    /// entrance is a dozen yards away and twenty-three up, and a pack on a ledge
    /// no path reaches is a pull the puller would walk into a wall for. The probe
    /// is one A* per candidate, so only the nearest few are tested.
    constexpr int32 BOT_DUNGEON_PACK_PROBES = 8;
    /// How long a pull may stay open without the puller closing on the pack
    /// before the pack is given up on (`Bot.Dungeon.PullTimeoutSeconds`). The
    /// path probe above is the decision; this is the watchdog for everything it
    /// cannot see (a mob that moved behind a wall, a navigation grid that changed
    /// under a running pull) - a pull nobody can close is abandoned and logged
    /// instead of held for ever.
    constexpr int32 BOT_DUNGEON_PULL_TIMEOUT_SECONDS = 25;
    /// How often a *held* run re-states why it is held (waiting for the party,
    /// no pack in range). The transition is logged at once; this is the
    /// re-statement, so a long pause is never silent.
    constexpr uint32 BOT_DUNGEON_HOLD_RELOG_MS = 15000;
    /// How often a strung-out party re-states its distances while it is strung
    /// out (the transition and the "gathered" line are logged at once).
    constexpr uint32 BOT_DUNGEON_COHESION_RELOG_MS = 20000;
    /// How long the next pull is held for a member recovering from corpse recovery (`BotAI`'s
    /// `BOT_CORPSE_RECOVERY_DELAY_MS` is 4 s): the party does not open the next pack while one of
    /// its own is on the floor. The Stockade runs showed what pulling into a collapsing party
    /// costs - 43 deaths in one 14-minute run, kills frozen at 15 while the corpse came back into
    /// the same pack every 4 s. Twice the recovery delay covers the delay, the resurrection and a
    /// tick, and keeps a corpse that is *not* coming back (recovery off, or a member that cannot
    /// be revived) from holding the run for good.
    constexpr uint32 BOT_DUNGEON_RECOVERY_HOLD_MS = 8000;

    /// How long the puller waits between pulls for its healers' `ready` (a Conjured Mana Bun takes a healer
    /// from a quarter of its mana to full in about 20 s).
    constexpr uint32 BOT_DUNGEON_HEALER_HOLD_MS = 45000;

    /// The pre-pull countdown before a boss pull: the group countdown the members see and time their openers to.
    constexpr uint32 BOT_DUNGEON_PREPULL_COUNTDOWN_S = 5;
    /// A countdown that never reaches its end (the puller is stuck between holds) is dropped after this long.
    constexpr uint32 BOT_DUNGEON_PREPULL_STALE_MS = 30000;
    /// The pre-pull spots of a boss the guide walks into: ranged and healers this far behind the melee edge, members of a
    /// band this far apart, the height a spot may differ from the puller's hold, the arrival test, and how long past the
    /// countdown the spot holds a member not yet in combat.
    constexpr float BOT_DUNGEON_PREPULL_MELEE_BACK_YD = 2.5f;
    constexpr float BOT_DUNGEON_PREPULL_RANGED_BACK_YD = 6.0f;
    constexpr float BOT_DUNGEON_PREPULL_HEALER_BACK_YD = 9.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_SPACING_YD = 2.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_DZ = 3.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_ARRIVED_YD = 1.0f;
    constexpr uint32 BOT_DUNGEON_PREPULL_SPOT_GRACE_MS = 1500;
    /// A chained pull's gather (`bot_dungeon_pull_chain`): its bound, the bound on one creature that does not join,
    /// the tank's health below which it stops walking to more, and the members' wait radius round the stop point.
    constexpr uint32 BOT_DUNGEON_CHAIN_GATHER_MS = 45000;
    constexpr uint32 BOT_DUNGEON_CHAIN_TARGET_MS = 10000;
    constexpr float BOT_DUNGEON_CHAIN_TANK_HP_PCT = 45.0f;
    constexpr float BOT_DUNGEON_CHAIN_MEMBER_YD = 6.0f;
    // How far from a chained pull's stop point a creature fighting the party may be for a waiting member to damage it
    // (a 40 yd spell from a member up to 6 yd off), and for its pet to run to it.
    constexpr float BOT_DUNGEON_CHAIN_ASSIST_YD = 34.0f;
    constexpr float BOT_DUNGEON_CHAIN_PET_YD = 10.0f;
    // The gather's trail: a point every 3 yd of the tank's walk; the members wait at the newest point at least 12 yd
    // behind the tank, re-chosen every 500 ms, and walk up the trail in steps of 8 yd.
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_STEP_YD = 3.0f;
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_BACK_YD = 12.0f;
    constexpr uint32 BOT_DUNGEON_CHAIN_WAIT_PICK_MS = 500;
    constexpr float BOT_DUNGEON_CHAIN_WALK_STEP_YD = 8.0f;
    /// The longest the puller waits, before a countdown, for the members' combat from the last pack to end.
    constexpr uint32 BOT_DUNGEON_PREPULL_SETTLE_MS = 12000;
    /// How far past a boss's aggro radius the puller starts the pre-pull phase of a boss the guide walks into.
    constexpr float BOT_DUNGEON_PREPULL_REACH_YD = 15.0f;
    /// The openers' casts end this long after the countdown, so the puller's opening comes first.
    constexpr uint32 BOT_DUNGEON_PREPULL_LAND_SLACK_MS = 800;
    /// Whether \a creature is the boss \a prePullBoss of a run's pre-pull phase while its openers are being cast: from the
    /// countdown's start \a startMs to two seconds past the openers' moment \a landMs.
    bool PrePullOpenerWindow(ObjectGuid prePullBoss, uint32 startMs, uint32 landMs, ObjectGuid creature, uint32 now)
    {
        return !prePullBoss.IsEmpty() && prePullBoss == creature && startMs && landMs && int32(now - startMs) >= 0
            && int32(now - landMs) <= 2000;
    }

    /// How often the puller re-reads the next boss of the guide for the cooldown reserve.
    constexpr uint32 BOT_DUNGEON_NEXT_BOSS_REFRESH_MS = 2000;
    /// The reach the next boss's live creature is searched in round the puller.
    constexpr float BOT_DUNGEON_NEXT_BOSS_SEARCH_YD = 400.0f;
    // --- the wipe cascade ----------------------------------
    //
    // The reference's own tuning, ported as defaults (its wipe pair is hardcoded):
    // `dead on this map >= max(3, members / 2)` above five members and `>= 3` at
    // or below (Voidspark, State_Idle.cpp: "3 dead in a 5-man = 60% gone (wipe),
    // but 3 dead in a 25-man raid = 12%"), a 10 yd arrival radius, and its
    // `kGroupRezWaitMs` of 90 s as the bound on waiting for a party to re-form -
    // which is raised to 600 s (a Stockade wipe takes 135 s to
    // re-form) and amended with the windowed death rate below.
    constexpr int32 BOT_DUNGEON_WIPE_DEATHS = 3;
    constexpr float BOT_DUNGEON_WIPE_REGROUP_RADIUS = 10.0f;
    constexpr int32 BOT_DUNGEON_WIPE_RECOVERY_SECONDS = 600;
    constexpr int32 BOT_DUNGEON_WIPE_MAX_RECOVERIES = 2;
    /// How many seconds of deaths count as one
    /// wipe. The reference's test is a live count, which the shipped revive-on
    /// config disperses as fast as it forms; `Bot.Dungeon.WipeDeaths` members
    /// dying *within* this window open the latch too. 0 measures no window and
    /// leaves the count alone (the pre-w1 behaviour).
    constexpr uint32 BOT_DUNGEON_WIPE_WINDOW_SECONDS = 30;

    /// R7 (the reference's `kStrandStuckMs`): how long a member
    /// of a wipe may stand without a path back to the entrance before it is
    /// relocated there rather than left in the camp for the rest of the recovery.
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_STUCK_MS = 8000;
    /// ... and the reference's `kStrandHardStuckMs`: the bound for a member that
    /// *has* a path but is making no progress along it (a wall, a movement layer
    /// holding it, a mob that keeps re-rooting it).
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_HARD_STUCK_MS = 18000;
    /// How often the pathfinder is asked about one member's walk to the entrance.
    /// The verdict changes slowly and a path is not free, so once a second is
    /// plenty - the R7 clocks are measured in seconds too.
    constexpr uint32 BOT_DUNGEON_WIPE_STRAND_PROBE_MS = 1000;

    /// The nav-link crossing. The authored traversal links of
    /// `characters.bot_nav_link` (the SFK courtyard stairs are the first) let a
    /// party cross a geometric split the navmesh cannot route. Four clocks:
    ///
    ///   * how long one hop may stay in flight before it is given up (a straight
    ///     spline the bot cannot finish in twelve seconds is not crossing);
    ///   * how close to the far mouth counts as *crossed*;
    ///   * how often a bot already standing in a mouth re-asks the pathfinder
    ///     (the march's emit sites run every tick, and a path is not free);
    ///   * how often the straight spline is re-emitted while the hop lasts.
    constexpr uint32 BOT_DUNGEON_NAV_CROSS_DEADLINE_MS = 12000;
    /// A link whose crossing the walk validator refused from inside its mouth is neither crossed nor approached by that
    /// bot again for this long: its geometry does not change, and a shorter cooldown walked a follower round the
    /// mouths of a ledge's drop links, refused at each, without end.
    constexpr uint32 BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS = 120000;
    // A `use` crossing walks to the object, uses it and waits out the server's script (Den of Nalorakk: the
    // meditation is 3 s, then the teleport): 45 s from the commit.
    constexpr uint32 BOT_DUNGEON_NAV_USE_DEADLINE_MS = 45000;
    constexpr uint32 BOT_DUNGEON_NAV_USE_RETRY_MS = 1000;
    // The dungeon gate: how close the puller stands to a spawn before a member uses it, how long a gate may
    // hold its step, and the failed uses after which a spawn is given up.
    constexpr float BOT_DUNGEON_GATE_ARRIVE_YARDS = 8.0f;
    constexpr uint32 BOT_DUNGEON_GATE_MAX_MS = 900000;
    constexpr uint32 BOT_DUNGEON_GATE_SETTLE_MS = 3500;   // a click's cast (Den of Nalorakk's Placing Offering, 2 s) ends before the next use
    // A spawn the puller gets no nearer than a yard to in this long (the approach to a use link ended without a crossing,
    // or the walk cannot reach it) is given up, so the march never walks at an unreachable target for ever.
    constexpr uint32 BOT_DUNGEON_GATE_STALL_MS = 120000;
    constexpr uint32 BOT_DUNGEON_GATE_MAX_FAILS = 5;
    // A held use: a member sent walking to the spawn holds its feet for the walk and is not asked again for this long, so
    // the members already in reach start their channels meanwhile.
    constexpr uint32 BOT_DUNGEON_GATE_HELD_WALK_MS = 3000;
    constexpr float BOT_DUNGEON_NAV_ARRIVE_YARDS = 3.0f;
    constexpr uint32 BOT_DUNGEON_NAV_REPROBE_MS = 1000;
    constexpr uint32 BOT_DUNGEON_NAV_REEMIT_MS = 250;
    /// The near-mouth approach (`TryNavLinkApproach`): how often a bot outside every mouth probes for one,
    /// how far (3D) a near mouth may be, how short of the target the bot's own path must stop, how much nearer the far
    /// side's path must end (PlanNavLink's NAV_LINK_GAIN_YD), how long one approach may last, and how near the
    /// target of a held approach must stay.
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_PROBE_MS = 2000;
    constexpr float BOT_DUNGEON_NAV_APPROACH_YARDS = 40.0f;
    // A `use` link's object is where the server's script puts it (the Den's pyre is 70+ yd from the entrance
    // landing): its mouth is approached from this far. The Den's snow Ethereal Pyre is 352 yd (3D) from the
    // Hoardmonger respawn (4251.6, -5283.6, 109.5) and 326 yd from the dream wing's ledge (4369.3, -4942.1, 109.4) where
    // followers whose anchor stood in the hub were left: the reach covers the whole dream wing.
    constexpr float BOT_DUNGEON_NAV_USE_APPROACH_YARDS = 400.0f;
    // ... and the walk there is allowed 2 minutes (a fight on the way holds it), and is not put on cooldown when it ends.
    constexpr uint32 BOT_DUNGEON_NAV_USE_APPROACH_MS = 120000;
    // A walk to a `use` link's mouth whose corridor is cut at the polygon cap (the Den's dream wing to the snow
    // pyre: about 600 yd round the south valley and the tunnel) is allowed 5 minutes; the wider corridor search
    // (PathGenerator::SearchLongPath, BotSteer's CappedWayReaches budget) must reach the mouth's polygon from the bot.
    constexpr uint32 BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS = 300000;
    // A held `use` approach is released when the bot's z moved this far from where it began.
    constexpr float BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD = 10.0f;
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_MS = 1000;   // ... within one z sample this far apart
    constexpr uint32 BOT_DUNGEON_NAV_LONG_SEARCH_NODES = 8192;
    constexpr uint32 BOT_DUNGEON_NAV_LONG_SEARCH_POLYS = 2048;
    constexpr float BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS = 5.0f;
    constexpr float BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS = 2.0f;
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_MS = 20000;
    /// A held approach to a walk, drop or jump link that has not cut its distance to the near mouth by
    /// BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD within BOT_DUNGEON_NAV_APPROACH_STUCK_MS is released.
    constexpr uint32 BOT_DUNGEON_NAV_APPROACH_STUCK_MS = 6000;
    constexpr float BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD = 1.0f;
    constexpr float BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS = 2.0f;
    // The link chain planner's navmesh islands (PlanNavChain): a flood visits at most this many polygons, and a map's
    // islands are flooded again after this long.
    constexpr uint32 BOT_DUNGEON_NAV_ISLAND_POLYS = 32768;
    constexpr uint32 BOT_DUNGEON_NAV_ISLAND_TTL_MS = 60000;
    // A chain approach is allowed this long when the walk to its near mouth is not cut at the polygon cap.
    constexpr uint32 BOT_DUNGEON_NAV_CHAIN_APPROACH_MS = 120000;
    /// Phase 2b (the dead-end probe): how long a bot may stand
    /// within a yard of where it was before it is treated as *stuck* and the
    /// crossing is asked against the target it cannot close on. Four seconds is
    /// well past a melee re-position and well under any of the run's own hold
    /// clocks, so it only ever names a genuine freeze.
    constexpr uint32 BOT_DUNGEON_NAV_STALL_MS = 4000;
    // A bot this far below a swim link's far mouth (the shore) is in the pool's depth, where the link's mouth holds it.
    constexpr float BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD = 5.0f;

    /// How close the puller has to be to a guide
    /// step's own point to count as "there" when the guide names no arrival
    /// tolerance of its own (Zygor writes one on most `|goto` lines - `< 8` - and
    /// a *floor change* carries a loose `< 200`).
    constexpr float BOT_DUNGEON_GUIDE_ARRIVE_RADIUS = 8.0f;
    // How long a guide step's resolved point height (GuideStepZ) is kept before it is resolved again.
    constexpr uint32 BOT_DUNGEON_GUIDE_Z_MS = 2000;
    // How close the puller has to be to a Zygor `path` waypoint (which names no tolerance) to count as there.
    constexpr float BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS = 6.0f;
    // How far the resolved height of the row walked to has to move before a new Guide.step.point_z row.
    constexpr float BOT_DUNGEON_GUIDE_Z_LOG_YD = 1.0f;
    /// ... and how long the party holds a step's point whose outcome the run
    /// cannot observe (an event spawn, a door click, a talk) before moving on.
    /// Long enough for the event to start and its wave to be pulled.
    constexpr uint32 BOT_DUNGEON_GUIDE_ARRIVE_HOLD_MS = 25000;
    /// How often the "walking to the guide's step N" line repeats while the walk
    /// lasts.
    constexpr uint32 BOT_DUNGEON_GUIDE_WALK_RELOG_MS = 20000;
    /// How long a guide row may stay un-finished without the party making any
    /// progress on it before the run gives it up, named
    /// (`Bot.Dungeon.GuideWalkTimeoutSeconds`). It is the bounded half of the
    /// step policy: a point the party cannot get any closer to
    /// (a wall, a floor no path crosses) and a row with no point at all (a
    /// target-only `kill`) both end here - a guide row may never hold the run for
    /// ever. Progress, not elapsed time, is the signal, so a long but honest walk
    /// (Gnomeregan's own entrance-to-first-boss leg is 400+ yd) is not cut short.
    constexpr int32 BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS = 60;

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
    constexpr int32 BOT_DUNGEON_GUIDE_MAX_DISTANCE_YARDS = 2200;

    /// Whether a guide row is one the run can *never* satisfy, and therefore
    /// skips as done instead of waiting on it:
    ///
    ///   * the guide's own quest interactions - the run does not accept, turn in
    ///     or talk through the guide's quests;
    ///   * a `click` row whose object the compiler could not resolve. Zygor's
    ///     informative steps are written for a human reading the viewer
    ///     (`Click here to skip Bael'Gar |confirm`), so they name nothing the run
    ///     can click; walking to the point and holding there for the arrival
    ///     window would spend a step on a button the party cannot press. The row
    ///     is logged and the cursor moves on; its text is still announced, so a
    ///     human in the party reads what the guide said.
    bool IsUncompletableGuideStep(BotGuideStep const& step)
    {
        if (step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Accept
            || step.Action == BotGuideAction::TurnIn)
            return true;

        return step.Action == BotGuideAction::Click && !step.GameObjectId;
    }

    /// Whether the run can *act on* a guide row: it has a point to walk to, or it
    /// is a `kill`. The guide's own quest interactions (`talk`/`accept`/`turnin`
    /// - the run does not take the guide's quests), a `click` row with no object
    /// to click, and its tactic lines (`tip`, which carry a coordinate but are
    /// not an instruction) are not actionable, and selecting one is exactly how a
    /// run parked on a step it could not finish.
    bool IsActionableGuideStep(BotGuideStep const& step)
    {
        switch (step.Action)
        {
            case BotGuideAction::Tip:
            case BotGuideAction::None:
                return false;
            default:
                break;
        }

        if (IsUncompletableGuideStep(step))
            return false;

        return step.HasWorldCoordinate || step.Action == BotGuideAction::Kill;
    }

    /// The guide vocabulary's own name for a row's action, for the log lines that
    /// name a skipped row.
    char const* GuideActionName(BotGuideAction action)
    {
        switch (action)
        {
            case BotGuideAction::Talk:      return "talk";
            case BotGuideAction::Accept:    return "accept";
            case BotGuideAction::TurnIn:    return "turnin";
            case BotGuideAction::Kill:      return "kill";
            case BotGuideAction::Click:     return "click";
            case BotGuideAction::Use:       return "use";
            case BotGuideAction::Home:      return "home";
            case BotGuideAction::Buy:       return "buy";
            case BotGuideAction::Goto:      return "goto";
            case BotGuideAction::Objective: return "objective";
            default:                        return "step";
        }
    }

    /// The party role a member holds in the run, resolved the way the framework
    /// already resolves it everywhere else (the finder's own role or the
    /// specialization behind it): `BotLfgMgr::IsPartyTank` first, then
    /// `BotRotationMgr::IsPartyHealer`, then damage. Indexed 0/1/2 so a chat line
    /// can pick one speaker per role without a second classifier.
    enum GuideRole : uint8
    {
        GUIDE_ROLE_TANK = 0,
        GUIDE_ROLE_HEALER = 1,
        GUIDE_ROLE_DAMAGE = 2,
        GUIDE_ROLE_COUNT = 3
    };

    uint8 GuideRoleIndex(Player* member)
    {
        if (sBotLfgMgr->IsPartyTank(member))
            return GUIDE_ROLE_TANK;
        if (sBotRotationMgr->IsPartyHealer(member))
            return GUIDE_ROLE_HEALER;
        return GUIDE_ROLE_DAMAGE;
    }

    /// The lower-case role name a member's own log line carries ("tank").
    char const* GuideRoleName(uint8 role)
    {
        switch (role)
        {
            case GUIDE_ROLE_TANK:   return "tank";
            case GUIDE_ROLE_HEALER: return "healer";
            default:                return "damage";
        }
    }

    /// The guide's own upper-case tag for the role, as the compiled `role`
    /// column spells it (`TANK`, `HEALER`, `DAMAGE`).
    char const* GuideRoleTag(uint8 role)
    {
        switch (role)
        {
            case GUIDE_ROLE_TANK:   return "TANK";
            case GUIDE_ROLE_HEALER: return "HEALER";
            default:                return "DAMAGE";
        }
    }

    /// Which member a chat line goes through when the guide addresses \a role:
    /// the first member of the party holding that role, and - for a general line
    /// or Zygor's `EVERYONE` - the tank, which is the run's voice. nullptr when
    /// nobody holds the role the line is for (the line still reaches the
    /// members' own logs, it is just not spoken).
    ///
    /// One speaker per role on purpose: three damage bots reading the same tactic
    /// line is noise in a party's chat, not guidance.
    Player* PickGuideSpeaker(Player* const (&speakers)[GUIDE_ROLE_COUNT], std::string const& role)
    {
        if (role.empty() || role.find("EVERYONE") != std::string::npos)
            return speakers[GUIDE_ROLE_TANK];

        for (uint8 r = GUIDE_ROLE_TANK; r < GUIDE_ROLE_COUNT; ++r)
            if (role.find(GuideRoleTag(r)) != std::string::npos)
                return speakers[r];

        return nullptr;
    }

    /// The mechanic the framework already implements for a tactic line, or an
    /// empty string. Zygor's tips are prose; the ones that name a mechanic the
    /// server actually models are worth pointing at the code that runs it, and
    /// the rest are carried to the bot's own log as the data they are.
    char const* GuideTipMechanism(std::string const& tip)
    {
        std::string const lower = [&tip]
        {
            std::string s = tip;
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            return s;
        }();

        if (lower.find("in front") != std::string::npos || lower.find("frontal") != std::string::npos
            || lower.find("cone") != std::string::npos)
            return "the front-arc avoidance (Bot.Avoid.CombatHazards) is the mechanic for it";
        if (lower.find("spread") != std::string::npos || lower.find("spread out") != std::string::npos)
            return "the party's own spread (the follow/posture arcs) is the mechanic for it";
        if (lower.find("avoid standing") != std::string::npos || lower.find("dodge") != std::string::npos
            || lower.find("ground") != std::string::npos)
            return "the ground-hazard avoidance (Bot.Avoid.CombatHazards) is the mechanic for it";
        if (lower.find("interrupt") != std::string::npos)
            return "not implemented: the rotation has no interrupt gate";
        if (lower.find("range") != std::string::npos)
            return "partly implemented: the ranged posture (Bot.Combat.RangedDistance) holds the distance";
        return "carried to the bot's own log only";
    }

    /// The run's search point and its march anchor both have to know a real player: a human in the party stays
    /// the centre (the party never pulls away from her).
    using BotIds::IsRealPlayer;

    /// Whether any member of `group` is a *real* player's session - the finder
    /// janitor's own question (`IsRealPlayer`). A run a human is in is hers to end
    /// through the finder's own UI, so the ending phase's departure is reserved for
    /// the all-bot parties this process drives.
    bool GroupHasRealPlayer(Group* group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (IsRealPlayer(reference.GetSource()))
                return true;

        return false;
    }

    /// A group a stage file's `instance` line put into an instance (`BotLfgMgr::RegisterStagedGroup`) holds its
    /// run on `map` with no LFG record: the stage registered it for that map, the bot stands on it, and every
    /// member online is a bot. A finder group is not one of these; it is driven by its LFG state.
    bool StagedInstanceRunHolds(Group* group, Map const* map)
    {
        if (!group || !map || group->isLFGGroup())
            return false;
        uint32 const stagedMap = sBotLfgMgr->GetStagedInstanceMap(group->GetGUID());
        return stagedMap && stagedMap == map->GetId() && !GroupHasRealPlayer(group);
    }

    /// The creature is a shape the party can actually fight: alive, and not a
    /// critter, a totem or a non-combat pet (never a real fight's participant -
    /// the same exclusion `BotQuestMgr::CountNearbyHostiles` makes).
    bool IsFightableHostile(Player* bot, Creature* creature)
    {
        if (!creature || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
            return false;

        if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                return false;

        return true;
    }

    /// One `creature` spawn row of an instance map, for the runtime spawn-anchor
    /// fallback of. The live creature is resolved from the map's
    /// spawn store by id, so a dead, despawned or off-phase spawn simply does not
    /// resolve and is skipped.
    struct BotMapSpawnPoint
    {
        ObjectGuid::LowType SpawnId;
        uint32 Entry;
        float X;
        float Y;
    };

    /// The `creature` spawn table of \a mapId, grouped by map once from the
    /// ObjectMgr's in-memory spawn store (no per-map `WorldDatabase.Query` under a mutex on a map thread). The index
    /// is built whole on the first call (function-static init, thread-safe), each
    /// map's vector is in spawn-id order (as `ORDER BY guid` would give), and the index
    /// is immutable afterwards, so a reader holds a stable reference.
    std::vector<BotMapSpawnPoint> const& GetMapSpawnPoints(uint32 mapId)
    {
        static std::unordered_map<uint32, std::vector<BotMapSpawnPoint>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::vector<CreatureData const*> all;
            all.reserve(sObjectMgr->GetAllCreatureData().size());
            for (auto const& pair : sObjectMgr->GetAllCreatureData())
                all.push_back(&pair.second);
            std::sort(all.begin(), all.end(), [](CreatureData const* a, CreatureData const* b) { return a->spawnId < b->spawnId; });

            std::unordered_map<uint32, std::vector<BotMapSpawnPoint>> built;
            for (CreatureData const* data : all)
                built[data->mapId].push_back({ data->spawnId, data->id, data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY() });

            BotEvent("Debug", "startup", "map_spawn_index").By("framework").UInt("spawns", all.size()).UInt("maps", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();

        static std::vector<BotMapSpawnPoint> const empty;
        auto itr = index.find(mapId);
        return itr != index.end() ? itr->second : empty;
    }

    /// Whether \a creature is an encounter boss whose instance script still has
    /// it unfinished (`GetBossState != DONE`) - the cheap "encounter-directed"
    /// preference of the spawn-anchor fill. A creature that is not
    /// a dungeon boss, a map with no instance script (map 34 has none), or a boss
    /// whose script does not map it to an encounter answers false: the anchor is
    /// then just another creature, which is correct.
    bool IsUnfinishedEncounterBoss(InstanceScript* script, Creature* creature)
    {
        if (!script || !creature || !creature->IsDungeonBoss())
            return false;

        DungeonEncounterEntry const* const encounter = script->GetBossDungeonEncounter(creature);
        if (!encounter)
            return false;

        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetBossDungeonEncounter(id) == encounter)
                return script->GetBossState(id) != DONE;

        return false;
    }

    /// The 2D radius inside which \a creature aggroes on \a unit: the core's test (`Creature::CanStartAttack`,
    /// `IsWithinDistInMap`) adds both combat reaches to `Creature::GetAttackDistance`, and for a creature with a large
    /// combat reach (a raid boss scaled up: The Twin Fangs' 17.5 x 1.6) the reaches are most of the radius.
    float AggroRadius(Creature const* creature, Unit const* unit)
    {
        return creature->GetAttackDistance(unit) + creature->GetCombatReach() + unit->GetCombatReach();
    }

    /// The part of `AggroRadius` past a pair of default-sized units: the clear-spot test's margin
    /// (`BOT_DUNGEON_CLEAR_SPOT_MARGIN`) already covers a default pair's reaches, not a large creature's.
    float AggroReachExcess(Creature const* creature, Unit const* unit)
    {
        return std::max(0.0f, creature->GetCombatReach() + unit->GetCombatReach() - 2.0f * DEFAULT_PLAYER_COMBAT_REACH);
    }

    /// \a creature is an encounter boss: the dungeon-boss flag, a boss AI the instance script maps to a dungeon
    /// encounter, or the creature the script's object data holds for one of its boss ids (Shadowfang Keep's Baron
    /// Silverlaine 3887 has neither the flag nor a script: `creatureData` maps it to BOSS_BARON_SILVERLAINE).
    bool IsEncounterBoss(Creature* creature)
    {
        if (!creature)
            return false;
        if (creature->IsDungeonBoss())
            return true;
        InstanceScript* const script = creature->GetInstanceScript();
        if (!script)
            return false;
        if (script->GetBossDungeonEncounter(creature))
            return true;
        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetObjectGuid(id) == creature->GetGUID())
                return true;
        return false;
    }

    /// A Group row about `bot` with the run's join key (`group`, `instance_id`).
    BotEvent RunRow(char const* feature, char const* type, Player const* bot, ObjectGuid const& group, uint32 instanceId,
        char const* by = "bot")
    {
        BotEvent ev("Group", feature, type);
        ev.Bot(bot).By(by);
        GroupJoinKey(ev, group, instanceId);
        return ev;
    }

    /// A `Group.run.<type>` row with the instance block (`run.enter` / `run.end` / `run.leave`).
    BotEvent RunBlockRow(char const* type, Player const* bot, uint32 dungeonId, ObjectGuid const& group, uint32 instanceId,
        char const* by = "framework")
    {
        BotEvent ev("Group", "run", type);
        if (bot)
            ev.Bot(bot);
        ev.By(by);
        GroupInstanceBlock(ev, dungeonId, group, instanceId);
        return ev;
    }

    /// A `Guide.step.<type>` row about a compiled dungeon guide's step, with the run's join key. `step` is the
    /// guide's step order (a dungeon guide's cursor is its order, not a row index).
    BotEvent DungeonGuideRow(char const* type, Player const* bot, std::string const& guide, BotGuideStep const& step,
        ObjectGuid const& group, uint32 instanceId)
    {
        BotEvent ev("Guide", "step", type);
        ev.Bot(bot);
        ev.Str("guide", guide).UInt("step", step.Order).Str("action", GuideActionName(step.Action))
            .UInt("quest_id", step.QuestId).UInt("npc_id", step.NpcId).Str("npc_name", step.NpcName);
        GroupJoinKey(ev, group, instanceId);
        return ev;
    }

    /// The per-reason key a pull refusal is counted under (the density gate's three caps, by its own words).
    char const* PullRefusalKey(std::string const& why)
    {
        if (why.find("% health") != std::string::npos)
            return "puller_health";
        if (why.find("already fighting") != std::string::npos)
            return "max_engaged";
        if (why.find("un-engaged") != std::string::npos)
            return "max_nearby";
        return "other";
    }

    /// The counts as a JSON object, `{"max_engaged":12,...}`.
    std::string PullRefusalJson(std::map<std::string, uint32> const& counts)
    {
        std::string json = "{";
        for (std::pair<std::string const, uint32> const& count : counts)
            json += Trinity::StringFormat("{}{}:{}", json.size() > 1 ? "," : "", BotEvent::Quote(count.first), count.second);
        return json + "}";
    }

    /// The pull's reach test - whether the puller's own path (the core's `PathGenerator`, the one a
    /// movement generator walks) ends within \a reachYards of a point. `Snapped` is a partial path whose end point is
    /// not a walk: when the last polygon of a `PATHFIND_INCOMPLETE` corridor lies under (or over) the destination,
    /// Detour's closest point on that polygon's boundary is the destination itself, height included, so the path's last
    /// segment rises straight to the creature (Shadowfang Keep: from the step-14 floor at z 100 to a Dark Creeper on
    /// waypoint path 29684800 at z 141.6, and from the stair landing at z 113.1 to five of its nodes at z 145-150; the
    /// bot-side drop in `BotAI::DropUnreachableUnengaged` calls the same paths unreachable). The end is then judged where
    /// that segment starts. `DoorCut` is a path the closed-door cut ends before a door.
    enum class PullReach { Yes, NoPath, Short, Snapped, DoorCut, Patrol };

    char const* PullReachKey(PullReach reach)
    {
        switch (reach)
        {
            case PullReach::NoPath: return "no_path";
            case PullReach::Short: return "path_short";
            case PullReach::Snapped: return "end_snapped";
            case PullReach::DoorCut: return "door_cut";
            case PullReach::Patrol: return "patrol_unreachable";
            default: return "reached";
        }
    }

    PullReach PullPointReach(Player* bot, float x, float y, float z, float reachYards, Movement::PointsArray* outPoints)
    {
        PathGenerator path(bot);
        bool reachable = path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), x, y, z);
        PathType const type = path.GetPathType();
        if (reachable)
            reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK));
        if (!reachable)
            return PullReach::NoPath;
        if (path.GetDoorCut().Cut)
            return PullReach::DoorCut;

        Movement::PointsArray const& points = path.GetPath();
        if (outPoints)
            *outPoints = points;
        if (points.empty())
            return PullReach::Yes;

        G3D::Vector3 end = points.back();
        bool snapped = false;
        if ((type & PATHFIND_INCOMPLETE) && points.size() >= 2)
        {
            G3D::Vector3 const& before = points[points.size() - 2];
            float const climb = std::fabs(end.z - before.z);
            float const ground = std::hypot(end.x - before.x, end.y - before.y);
            if (climb > BOT_DUNGEON_PULL_SNAP_CLIMB_YARDS && climb > 2.0f * ground)
            {
                end = before;
                snapped = true;
            }
        }

        float const dx = end.x - x;
        float const dy = end.y - y;
        float const dz = end.z - z;
        if (dx * dx + dy * dy + dz * dz <= reachYards * reachYards)
            return PullReach::Yes;
        return snapped ? PullReach::Snapped : PullReach::Short;
    }

    /// Collects the encounter bosses alive and out of combat in the visited cells, whatever their phase (the
    /// per-candidate test applies the phase).
    struct UnengagedBossGather
    {
        std::vector<Creature*>& Out;

        void Visit(CreatureMapType& m)
        {
            for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
            {
                Creature* const creature = itr->GetSource();
                if (creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature))
                    Out.push_back(creature);
            }
        }

        template<class NotInterested>
        void Visit(GridRefManager<NotInterested>&) { }
    };

    // The reach test a pull head faces, asked by `PickNextPack`'s heads and `PickGuideTarget`: the pull path's
    // end within melee range (plus `BOT_DUNGEON_PULL_REACH_YARDS`), then \a patrolOk (`PatrolReachable`).
    template <typename PatrolFn>
    PullReach HeadReach(Player* bot, Creature* creature, Movement::PointsArray* points, PatrolFn&& patrolOk)
    {
        PullReach const reach = PullPointReach(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
            bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS, points);
        if (reach != PullReach::Yes)
            return reach;
        return patrolOk(creature) ? PullReach::Yes : PullReach::Patrol;
    }

    /// The waypoint path a creature walks - its own (`WAYPOINT_MOTION_TYPE`), or its formation leader's - or 0.
    /// A creature in combat walks no path (its chase holds it).
    uint32 PatrolPathOf(Creature* creature)
    {
        if (!creature || creature->IsInCombat() || creature->IsEngaged())
            return 0;
        Creature const* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature const* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;
        if (uint32 const current = walker->GetCurrentWaypointInfo().second)
            return current;
        if (walker->GetDefaultMovementType() == WAYPOINT_MOTION_TYPE)
            return walker->GetWaypointPathId();
        return 0;
    }


    /// How far a patrol's path (or a wanderer's wander area) comes to a point. `Distance` is the nearest
    /// 2D distance of the path's segments (nodes included) at the point's height, or of the wander area's home;
    /// `Reach` the aggro radius plus the extra plus `BOT_DUNGEON_CLEAR_SPOT_MARGIN` (a wanderer: plus its wander
    /// distance, or with \a nearMove the larger of the two); `Reaches` is Distance <= Reach with a line of sight from
    /// the path's nearest point.
    struct RoamThreat
    {
        float Distance = std::numeric_limits<float>::max();
        float Reach = 0.0f;
        uint32 PathId = 0;
        float Wander = 0.0f;
        bool Reaches = false;
    };

    /// False for a creature that walks no path and wanders nowhere (or is already fighting).
    bool RoamThreatOf(Player* bot, Creature* creature, float x, float y, float z, float extraYd, RoamThreat& out,
        bool nearMove = false)
    {
        out = RoamThreat();
        if (!creature || creature->IsInCombat() || creature->IsEngaged())
            return false;

        float const reach = creature->GetAttackDistance(bot) + AggroReachExcess(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
        if (uint32 const pathId = PatrolPathOf(creature))
        {
            WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
            if (!path || path->Nodes.empty())
                return false;

            out.PathId = pathId;
            out.Reach = reach;
            float bestPx = 0.0f;
            float bestPy = 0.0f;
            float bestPz = 0.0f;
            for (size_t i = 0; i < path->Nodes.size(); ++i)
            {
                WaypointNode const& a = path->Nodes[i];
                WaypointNode const& b = path->Nodes[i + 1 < path->Nodes.size() ? i + 1 : i];
                float const dx = b.X - a.X;
                float const dy = b.Y - a.Y;
                float const lenSq = dx * dx + dy * dy;
                float const t = lenSq > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
                float const px = a.X + t * dx;
                float const py = a.Y + t * dy;
                float const pz = a.Z + t * (b.Z - a.Z);
                if (std::fabs(pz - z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
                    continue;
                float const d = std::hypot(px - x, py - y);
                if (d < out.Distance)
                {
                    out.Distance = d;
                    bestPx = px;
                    bestPy = py;
                    bestPz = pz;
                }
            }
            if (out.Distance == std::numeric_limits<float>::max())
                return false;
            out.Reaches = out.Distance <= reach
                && bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), bestPx, bestPy, bestPz + 2.0f, x, y, z + 2.0f,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
            return true;
        }

        Creature const* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature const* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;
        if (walker->GetDefaultMovementType() != RANDOM_MOTION_TYPE || walker->GetWanderDistance() <= 0.0f)
            return false;

        Position const& home = walker->GetHomePosition();
        if (std::fabs(home.GetPositionZ() - z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            return false;
        out.Wander = walker->GetWanderDistance();
        out.Reach = nearMove
            ? creature->GetAttackDistance(bot) + extraYd + std::max(BOT_DUNGEON_CLEAR_SPOT_MARGIN, out.Wander)
            : reach + out.Wander;
        out.Distance = std::hypot(home.GetPositionX() - x, home.GetPositionY() - y);
        out.Reaches = out.Distance <= out.Reach;
        return true;
    }

    /// How far out a patrol or wanderer is looked for (a path's nodes are far from where it stands now).
    constexpr float BOT_DUNGEON_ROAM_SEARCH_YARDS = 120.0f;
    /// A member's move counts a roamer only when it stands within its reach plus this of the point now;
    /// the hold spot and the patrol gate count every path.
    constexpr float BOT_DUNGEON_ROAM_NEAR_YD = 12.0f;
    /// A member's move counts a waypoint patrol only when `PatrolCourseOf`'s walk brings it into reach of
    /// the point within the expected rest of the fight (a patrol whose walk cannot be estimated counts as before):
    /// `..._PER_PACK_MS` per living creature of the pulled pack, clamped to `..._MIN_MS` .. `..._MAX_MS`.
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS = 5000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MIN_MS = 10000;
    constexpr uint32 BOT_DUNGEON_ROAM_HORIZON_MAX_MS = 30000;
    /// The patrol gate's wait (case a): the pull commits on the planned pack once the patrol walks away with
    /// an estimated walk back into reach of at least this plus `..._PER_MEMBER_MS` per pack member; the wait is capped.
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_RETURN_MS = 15000;
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_PER_MEMBER_MS = 5000;
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_MAX_MS = 30000;
    /// How often the gate re-evaluates while it waits, and the spacing of the tank's walk samples (case b).
    constexpr uint32 BOT_DUNGEON_PATROL_WAIT_EVAL_MS = 500;
    constexpr float BOT_DUNGEON_PATROL_WALK_STEP_YD = 5.0f;

    /// A point the patrol gate measures a roamer against (the tank's spot with the party spread, the head).
    struct RoamSpot
    {
        float X;
        float Y;
        float Z;
        float ExtraYd;
    };

    /// The margin of (\a px, \a py, \a pz) to the nearest spot: 2D distance minus the creature's reach there
    /// (aggro radius + `BOT_DUNGEON_CLEAR_SPOT_MARGIN` + the spot's extra); a point off the spot's floor never reaches.
    float RoamSpotMargin(std::vector<RoamSpot> const& spots, float aggro, float px, float py, float pz)
    {
        float best = std::numeric_limits<float>::max();
        for (RoamSpot const& spot : spots)
        {
            if (std::fabs(pz - spot.Z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
                continue;
            best = std::min(best, std::hypot(px - spot.X, py - spot.Y) - (aggro + BOT_DUNGEON_CLEAR_SPOT_MARGIN + spot.ExtraYd));
        }
        return best;
    }

    /// Where a waypoint patrol is going. `Away`: out of reach of every spot now and its next node farther
    /// than where it stands; `ReturnMs`: the estimated walk (path length along its direction, node delays included,
    /// at its walk speed) until a point of its path is in reach again (`std::numeric_limits<uint32>::max()` when two
    /// laps never reach); `NowMargin`: its own margin now.
    struct PatrolCourse
    {
        bool Away = false;
        uint32 ReturnMs = 0;
        float NowMargin = 0.0f;
        uint32 Node = 0;
    };

    bool PatrolCourseOf(Creature* creature, uint32 pathId, float aggro, std::vector<RoamSpot> const& spots, PatrolCourse& out)
    {
        out = PatrolCourse();
        WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
        if (!creature || !path || path->Nodes.size() < 2)
            return false;

        Creature* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;

        std::vector<WaypointNode> const& nodes = path->Nodes;
        size_t const count = nodes.size();
        float const px = walker->GetPositionX();
        float const py = walker->GetPositionY();
        float const pz = walker->GetPositionZ();

        // The node it last arrived at (the movement generator's own record), else the nearest.
        size_t at = count;
        if (walker->GetCurrentWaypointInfo().second == pathId)
            for (size_t i = 0; i < count; ++i)
                if (nodes[i].Id == walker->GetCurrentWaypointInfo().first)
                    at = i;
        if (at == count)
        {
            float bestD = std::numeric_limits<float>::max();
            for (size_t i = 0; i < count; ++i)
            {
                float const d = std::hypot(nodes[i].X - px, nodes[i].Y - py);
                if (d < bestD)
                {
                    bestD = d;
                    at = i;
                }
            }
        }

        auto const segDist = [](WaypointNode const& a, WaypointNode const& b, float x, float y)
        {
            float const dx = b.X - a.X;
            float const dy = b.Y - a.Y;
            float const lenSq = dx * dx + dy * dy;
            float const t = lenSq > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
            return std::hypot(a.X + t * dx - x, a.Y + t * dy - y);
        };

        bool const backAndForth = path->Flags.HasFlag(WaypointPathFlags::FollowPathBackwardsFromEndToStart);
        int dir = 1;
        if (backAndForth)
        {
            if (at + 1 >= count)
                dir = -1;
            else if (at > 0 && segDist(nodes[at], nodes[at - 1], px, py) < segDist(nodes[at], nodes[at + 1], px, py))
                dir = -1;
        }
        auto const step = [&](size_t i, int& d) -> size_t
        {
            if (!backAndForth)
                return (i + 1) % count;
            if (d > 0 && i + 1 >= count)
                d = -1;
            else if (d < 0 && i == 0)
                d = 1;
            return d > 0 ? i + 1 : i - 1;
        };

        int d = dir;
        size_t next = step(at, d);
        out.Node = nodes[at].Id;
        out.NowMargin = RoamSpotMargin(spots, aggro, px, py, pz);
        float const nextMargin = RoamSpotMargin(spots, aggro, nodes[next].X, nodes[next].Y, nodes[next].Z);
        out.Away = out.NowMargin > 0.0f && nextMargin >= out.NowMargin;

        float speed = path->Velocity ? *path->Velocity
            : walker->GetSpeed(path->MoveType == WaypointMoveType::Run ? MOVE_RUN : MOVE_WALK);
        if (speed < 0.5f)
            speed = 0.5f;

        // Walk the course in short steps until a point of it is in reach.
        float walked = 0.0f;
        uint32 delayMs = 0;
        float fx = px;
        float fy = py;
        float fz = pz;
        size_t to = next;
        for (size_t guard = 0; guard < 2 * count + 2; ++guard)
        {
            WaypointNode const& b = nodes[to];
            float const len = std::hypot(b.X - fx, b.Y - fy);
            uint32 const steps = std::max<uint32>(1, uint32(len / 2.0f));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                if (RoamSpotMargin(spots, aggro, fx + t * (b.X - fx), fy + t * (b.Y - fy), fz + t * (b.Z - fz)) <= 0.0f)
                {
                    out.ReturnMs = uint32((walked + t * len) / speed * 1000.0f) + delayMs;
                    return true;
                }
            }
            walked += len;
            if (b.Delay)
                delayMs += uint32(b.Delay->count());
            fx = b.X;
            fy = b.Y;
            fz = b.Z;
            to = step(to, d);
        }
        out.ReturnMs = std::numeric_limits<uint32>::max();
        return true;
    }

    /// The creatures a pull on \a head draws in - the pack the pull
    /// commits to. The head and the creatures of \a pool within \a packRadius of
    /// it and in its line of sight (the cluster the party fights directly; a
    /// creature behind a wall, such as a prisoner in its cell, is not drawn into
    /// the fight by the head's), then **one hop** of assistance
    /// from them by the core's own rule, plus their `creature_formations` members.
    /// A creature that enters a fight calls the creatures `AnyAssistCreatureInRangeCheck`
    /// accepts (`Creature::CallAssistance`): within `CreatureFamilyAssistanceRadius`
    /// (exact 3D distance, no combat reach), in the caller's line of sight, of the
    /// caller's own faction (`Creature::CanAssistTo` with checkfaction - the faction
    /// id, not `IsFriendlyTo`) and aggressive. `AssistDelayEvent` sets
    /// `SetNoCallAssistance` on every assistant, so an assistant calls nobody in
    /// turn: the chain is one hop long, and a transitive closure committed pulls to
    /// creatures the core never brings. Head first, then nearest to \a bot;
    /// \a maxPack > 0 still trims it.
    std::vector<ObjectGuid> LinkedPack(Player* bot, Creature* head, std::vector<Unit*> const& pool, float packRadius,
        uint32 maxPack)
    {
        float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);

        std::vector<Creature*> members{ head };
        std::set<Creature*> in{ head };
        for (Unit* unit : pool)
            if (Creature* const creature = unit ? unit->ToCreature() : nullptr)
                if (!in.count(creature) && head->IsWithinDist(creature, packRadius) && head->IsWithinLOSInMap(creature))
                {
                    members.push_back(creature);
                    in.insert(creature);
                }

        // One hop: only the cluster's own creatures call; what they bring in does not.
        size_t const callers = members.size();
        for (size_t i = 0; i < callers; ++i)
        {
            Creature* const caller = members[i];
            for (Unit* unit : pool)
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                if (!creature || in.count(creature))
                    continue;

                bool const assists = assist > 0.0f && creature->GetFaction() == caller->GetFaction()
                    && creature->HasReactState(REACT_AGGRESSIVE) && !creature->IsCivilian()
                    && caller->IsWithinDist(creature, assist, true, false, false) && caller->IsWithinLOSInMap(creature);
                bool const formation = caller->GetFormation() && caller->GetFormation() == creature->GetFormation();
                if (assists || formation)
                {
                    members.push_back(creature);
                    in.insert(creature);
                }
            }
        }

        std::sort(members.begin() + 1, members.end(), [bot](Creature const* left, Creature const* right)
        {
            return bot->GetDistance(left) < bot->GetDistance(right);
        });

        std::vector<ObjectGuid> pack;
        for (Creature const* member : members)
        {
            if (maxPack && pack.size() >= maxPack)
                break;
            pack.push_back(member->GetGUID());
        }

        return pack;
    }
}

uint32 BotDungeonMgr::CountFightableAttackers(Player* bot, float maxDistanceYards) const
{
    if (!bot)
        return 0;

    // The fightable creatures already attacking \a bot, counted per creature with
    // the very predicate the pull density gate's `Engaged` uses (three members
    // hitting one mob is one attacker, not three). `IsFightableHostile` stays
    // file-local; this is the reference's `fightable_attackers_count()` exposed
    // for the group stuck watchdog. `maxDistanceYards <= 0` counts every attacker (the
    // false-combat test's unbounded meaning); a positive bound keeps only the
    // attackers the party can actually reach (the group stuck watchdog's "within reach" gate).
    uint32 count = 0;
    std::set<ObjectGuid> seen;
    for (Unit* attacker : bot->getAttackers())
    {
        Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
        if (!IsFightableHostile(bot, creature))
            continue;

        if (maxDistanceYards > 0.0f
            && !bot->IsWithinDist(creature, maxDistanceYards)
            && !bot->IsWithinMeleeRange(creature))
            continue;

        if (seen.insert(creature->GetGUID()).second)
            ++count;
    }

    return count;
}

BotDungeonMgr* BotDungeonMgr::instance()
{
    static BotDungeonMgr instance;
    return &instance;
}

bool BotDungeonMgr::IsRefillState(Group* group, uint8 state) const
{
    if (state != lfg::LFG_STATE_ROLECHECK && state != lfg::LFG_STATE_QUEUED && state != lfg::LFG_STATE_PROPOSAL)
        return false;
    if (!group || !group->isLFGGroup() || !IsDrivingGroup(group->GetGUID()) || GroupHasRealPlayer(group))
        return false;
    BotRunRef const run = BotRunRef::OfGroup(group->GetGUID());
    return run && !run->Ending && run->EndedBy.empty();
}

bool BotDungeonMgr::IsRunEnding(ObjectGuid group) const
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    return run && (run->Ending || !run->EndedBy.empty() || run->EndWritten);
}

bool BotDungeonMgr::IsDrivingGroup(ObjectGuid group) const
{
    return !group.IsEmpty() && BotRunRef::OfGroup(group);
}

bool BotDungeonMgr::HoldsRunOnMap(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    {
        BotRunRef const run = BotRunRef::OfGroup(group->GetGUID());
        if (!run || run->MapId != bot->GetMapId())
            return false;
    }

    Map const* const map = bot->GetMap();
    if (StagedInstanceRunHolds(group, map))
        return true;
    return map && sLFGMgr->inLfgDungeonMap(bot->GetGUID(), map->GetId(), map->GetDifficultyID());
}

uint32 BotDungeonMgr::GetRunInstanceId(ObjectGuid group) const
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    return run ? run->InstanceId : 0;
}

bool BotDungeonMgr::LatchRunEnd(ObjectGuid group, char const* endedBy, std::string const& why)
{
    BotRunRef const run = BotRunRef::OfGroup(group);
    if (!run)
        return false;
    if (run->EndedBy.empty())
        run->EndedBy = endedBy;
    WriteRunEnd(*run, why, nullptr);
    return true;
}

bool BotDungeonMgr::IsDrivingRun(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return false;

    if (!sConfigMgr->GetBoolDefault("Bot.Dungeon.Goal.Enabled", true))
        return false;

    // The parent's own trigger: the bot's LFG state is
    // `dungeon` *and* the map it stands on is that dungeon's.
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    Map const* const map = bot->GetMap();
    if (StagedInstanceRunHolds(group, map))
        return true;

    if (!map || !sLFGMgr->inLfgDungeonMap(bot->GetGUID(), map->GetId(), map->GetDifficultyID()))
        return false;

    if (sLFGMgr->GetState(bot->GetGUID()) == lfg::LFG_STATE_DUNGEON)
        return true;

    // A driven all-bot run that re-queues for its missing roles (`BotLfgMgr::RefillShortDungeonRuns`) is in
    // role check / queue / proposal while it stays in its dungeon: it keeps going, the finder only adds members.
    if (IsRefillState(group, uint8(sLFGMgr->GetState(bot->GetGUID()))))
        return true;

    // `FINISHED_DUNGEON` is the *ending phase* (`Run::Ending`): the finder flips
    // every member to it on the tick of the final encounter's killing blow, and a
    // run this manager is already driving stays its own until the party is really
    // out. Standing down on that state is exactly what lost the kill that ended
    // the dungeon, its loot and the departure. A group this process never drove is
    // not entered here - a run always starts in the `dungeon` state.
    if (sLFGMgr->GetState(bot->GetGUID()) != lfg::LFG_STATE_FINISHED_DUNGEON)
        return false;

    // ... but only for the all-bot parties this process drives: a run a human is
    // in is hers to end through the finder's own UI, and the layer stands down
    // there exactly as it always did.
    return IsDrivingGroup(group->GetGUID()) && !GroupHasRealPlayer(group);
}

Player* BotDungeonMgr::ResolvePuller(Player* bot)
{
    if (!IsDrivingRun(bot))
        return nullptr;

    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    // The party's tank: the role the finder holds for this run, else - for a
    // party the finder knows no role for - the specialization's own
    // (`BotLfgMgr::IsPartyTank` is the one definition of "the party's tank",
    // which the threat discipline and the healer's target picker already read).
    // Resolved from the group every time and never cached across ticks, so it is
    // the same answer the first tick of a run as the hundredth.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive())
            continue;

        if (sBotLfgMgr->IsPartyTank(member))
            return member;
    }

    return nullptr;
}

Player* BotDungeonMgr::GetMarchAnchor(Player* bot)
{
    if (!bot)
        return nullptr;

    Player* const puller = ResolvePuller(bot);
    return (puller && puller != bot) ? puller : nullptr;
}

bool BotDungeonMgr::IsMarchAnchor(Player* bot)
{
    return bot && ResolvePuller(bot) == bot;
}

bool BotDungeonMgr::IsWipeRecovery(Player* bot) const
{
    if (!bot)
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->Wipe;
}

bool BotDungeonMgr::HumanLeashHolds(Player* bot) const
{
    if (!bot)
        return false;

    // The run's own leash state - the flag `HoldHumanLeash` sets when the hold
    // begins and `ResetHumanLeash` clears when it is over - and never a second
    // measurement of the same distance: the follow layer must be suspended for
    // exactly as long as the leash holds, no longer and no shorter. A bot that has
    // no run here (outside a driven run, or before its first tick in one) is not
    // suspended by anything.
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->LeashHoldSinceMs != 0;
}

bool BotDungeonMgr::IsFirstGather(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& r = *entry;
    return r.MapId == bot->GetMapId() && !r.Pulls && !r.Wipe && !r.Ending
        && r.ConjurePlaced.find(bot->GetGUID()) == r.ConjurePlaced.end();
}

bool BotDungeonMgr::ConjureOwnsMovement(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& r = *entry;
    if (r.EntryQuestWalks.count(bot->GetGUID()))
        return !r.Pulls && !r.Wipe && !r.Ending;

    // A take walk ends when the tank leaves the gather (UpdateConjure drops it on the member's next update).
    if (r.ConjureWalks.count(bot->GetGUID()))
        return !TankLeftGather(bot, r);

    // A placer that still owes its object stands still for the cast.
    if (r.MapId != bot->GetMapId() || r.Pulls || r.Wipe || r.Ending || r.ConjureTimedOut
        || r.ConjurePlaced.count(bot->GetGUID()))
        return false;

    return bot->HasSpell(BotIds::CONJURE_REFRESHMENT_SPELL) || bot->HasSpell(BotIds::CREATE_SOULWELL_SPELL);
}

void BotDungeonMgr::UpdateBot(Player* bot, uint32 /*diff*/, bool movementOverridden, bool& mayHoldRunPlace)
{
    BotPerf::Scope const perfScope(BotPerf::Id::DungeonUpdateBot);
    if (!bot || !bot->IsInWorld())
        return;

    Group* const group = bot->GetGroup();

    // `IsDrivingRun` is false for a bot with no group, so the group is tested first.
    if (!group || !BotPerf::Timed(BotPerf::Id::DungeonDrivingCheck, [&] { return IsDrivingRun(bot); }))
    {
        // Not in a run any more (or the layer is off): give up the bot's place.
        // The run's summary line is written when the last member has left.
        // A place (and the nav state that goes with one) is only ever made by this bot's own run path below
        // (`EnsureRun`) or moved with its group's run while it holds one, so once the registry holds none for it
        // there is nothing to give up until the run path is taken again.
        if (!mayHoldRunPlace)
            return;
        BotPerf::Scope const leaveScope(BotPerf::Id::DungeonLeaveRun);
        BotInstanceController::LeaveRun(bot->GetGUID(), bot);
        mayHoldRunPlace = sBotMgr->GetInstanceRegistry().CountBot(bot->GetGUID()) != 0;
        return;
    }

    mayHoldRunPlace = true;

    uint32 const now = getMSTime();
    // The instance's controller holds the run; its lock is held for the rest of this tick, so the per-bot steps
    // below take the run as `Run&` (a step that ends the run releases the controller from the registry; this
    // reference keeps it alive until the tick returns).
    std::shared_ptr<BotInstanceController> controller;
    BotInstanceController::Lock controllerLock;
    Run* const ensured = BotPerf::Timed(BotPerf::Id::DungeonEnsureRun,
        [&] { return BotInstanceController::EnsureRun(bot, group, controller, controllerLock); });
    if (!ensured)
        return;
    Run& run = *ensured;

    // The run's own damage/threat account (Bot.Debug.CombatMetrics): a no-op
    // with the key off, and only ever ticked for a bot inside a driven run.
    sBotCombatMetrics->UpdateRun(bot);

    {
        BotPerf::Scope const syncScope(BotPerf::Id::DungeonSyncRun);
        SyncRun(bot, run, now);
    }

    // The guide of the instance map the party is running (once per run): the
    // whole guide-driven branch hangs on it, and a map without one keeps the
    // proximity pack finder.
    {
        BotPerf::Scope const guideScope(BotPerf::Id::DungeonGuide);
        ResolveGuide(bot, run);
        SeedGuideFromBosses(bot, run);
        ApplyStagedGuideStart(bot, run);
    }

    if (!bot->IsAlive())
    {
        // A downed member's own tick still drives the run's wipe book: a party
        // wiped to its *last* member has no living tick, so without this the wipe's
        // latch could never open again, the recovery bound
        // (`Bot.Dungeon.WipeRecoverySeconds` / `WipeMaxRecoveries`) could never
        // fire, and the death that took the last member would not be counted. The
        // caller (`BotAI::UpdateAI`) routes a downed bot here before its
        // corpse-recovery gate returns; `SyncRun` above has just recorded the
        // death, and `UpdateWipeDowned` runs the policy that must not depend on
        // anyone being alive.
        //
        // A bot that dies mid-hop drops the hop with its life.
        {
            BotPerf::Scope const wipeScope(BotPerf::Id::DungeonWipe);
            UpdateWipeDowned(bot, run, now);
        }
        ClearNavState(bot->GetGUID());
        return;
    }

    BotPerf::Scope crossScope(BotPerf::Id::DungeonCross);
    // A run with no tank can never pull; past its bound it is left.
    if (UpdateTankless(bot, run, now))
        return;

    // A nav-link hop owns the tick while it is in flight - the
    // straight spline is re-emitted, the march's own point moves are held off,
    // and the hop ends on arrival at the far mouth or on its deadline. It sits
    // after the run's own bookkeeping (`SyncRun` / `ResolveGuide`) and before the
    // wipe cascade, exactly where the march would otherwise begin. A hazard
    // escape or a wipe outranks the hop (it is dropped inside `UpdateCross`),
    // so passing both in lets the mechanic own the tick.
    if (UpdateCross(bot, now, movementOverridden, run))
        return;
    crossScope.Stop();

    // A bot frozen by a chase the pathfinder cannot
    // route never reaches a march emit site, so the crossing is asked here
    // against the target it cannot close on. Only after `UpdateCross` (a hop in
    // flight owns the tick) and before the wipe cascade.
    if (BotPerf::Timed(BotPerf::Id::DungeonStallProbe, [&] { return UpdateStallProbe(bot, run, now, movementOverridden); }))
        return;

    // The wipe cascade comes before the run's own advance: a
    // party that has lost its threshold of members holds the pull and re-forms at
    // its entrance before it does anything else. It may also *end* the run (the
    // recovery bound), in which case its own tick is over - `run` must not be
    // touched after the teardown has been handed the members.
    if (BotPerf::Timed(BotPerf::Id::DungeonWipe, [&] { return UpdateWipe(bot, run, now, movementOverridden); }))
        return;

    // The ending phase (the finish half of), now entered on the
    // run's *own* completion decision: a full clear of the
    // map's boss encounters minus the ones the instance script summons. The
    // finder completes a dungeon by flipping every member to `FINISHED_DUNGEON`
    // *in the same tick* as the final encounter's killing blow, and the layer used
    // to stand down on that state - which is exactly why the kill that ended the
    // dungeon was never credited, its corpse never looted, and nobody ever left
    // either the finder group or the instance. It is no longer the trigger: a run
    // whose final encounter dies before the rest keeps clearing, and the flip is
    // only the fallback (a map with no boss list) and the clock for
    // `Bot.Dungeon.CompletionGraceSeconds`.
    if (!run.Ending)
    {
        BotPerf::Scope const completionScope(BotPerf::Id::DungeonCompletion);
        UpdateCompletion(bot, run, now);
    }

    // The pack's own book runs *before* anything state-driven: the creature whose
    // death ended the dungeon has to be credited, logged and looted before the
    // party can be taken out from under it.
    {
        BotPerf::Scope const packScope(BotPerf::Id::DungeonPack);
        UpdatePack(bot, run, now);
    }

    BotPerf::Scope tailScope(BotPerf::Id::DungeonTail);
    if (run.Ending)
    {
        FinishLinkedGuideSteps(bot, run, now);
        UpdateEnding(bot, run, now);
        return;
    }

    // An instance hazard with shelters: the member walks into its shelter for the hazard and holds there. The
    // walk owns the member's movement for the tick (the tank's pull and walk wait for it).
    if (UpdateShelter(bot, run, now, movementOverridden))
        return;

    // The party's conjured objects at the run's first gather
    // (place detection for everyone, the take for this member). A take in
    // progress owns the member's movement for the tick.
    if (UpdateEntryQuests(bot, run, now, movementOverridden))
        return;

    // A carried flask goes on out of combat before a pull, as a player drinks one in the raid.
    if (!bot->IsInCombat())
    {
        uint32& flaskCheck = run.FlaskCheckMs[bot->GetGUID()];
        if (!flaskCheck || getMSTimeDiff(flaskCheck, now) >= BOT_DUNGEON_FLASK_CHECK_MS)
        {
            flaskCheck = now ? now : 1;
            BotConsumables::UsePrePullFlask(bot);
        }
    }

    if (BotPerf::Timed(BotPerf::Id::DungeonConjure, [&] { return UpdateConjure(bot, run, now, movementOverridden); }))
        return;

    // The cohesion row is written before the puller acts, so a gate use or a pull in this tick reads
    // after the shape it was decided on (the leash's own end below takes the whole tick: the run has been left and
    // `run` must not be touched again).
    {
        BotPerf::Scope const cohesionScope(BotPerf::Id::DungeonCohesion);
        LogPartyCohesion(bot, run, now);
    }
    tailScope.Stop();

    if (run.Tank == bot->GetGUID())
        if (BotPerf::Timed(BotPerf::Id::DungeonPuller, [&] { return UpdatePuller(bot, run, now, movementOverridden); }))
            return;
}

namespace
{
    /// The party objects a run's placers put down, and the item
    /// each one gives - the mage's Refreshment Table (190336 in a group -> 167145
    /// -> GO 233282, Data0 167143 = Conjured Mana Bun 113509) and the warlock's
    /// Soulwell (29893 -> GO 303148, Data0 34130 -> Healthstone 5512).
    struct ConjureObject
    {
        uint32 GoEntry;
        uint32 Item;
        uint32 PlaceSpell;
        char const* Name;
    };

    constexpr ConjureObject CONJURE_OBJECTS[] =
    {
        { 233282, 113509, BotIds::CONJURE_REFRESHMENT_SPELL, "Refreshment Table" },
        { 303148, BotIds::HEALTHSTONE_ITEM, BotIds::CREATE_SOULWELL_SPELL, "Soulwell" },
    };

    constexpr uint32 CONJURE_TAKE_WALK_MS = 20000;  // a walk that never arrives is dropped
    constexpr uint32 CONJURE_TAKE_WAIT_MS = 4000;   // after the use, how long the item may take
    constexpr uint32 CONJURE_TAKE_RETRY_MS = 10000; // a use that gave nothing is tried again after this

    ConjureObject const* FindConjureObject(uint32 goEntry)
    {
        for (ConjureObject const& object : CONJURE_OBJECTS)
            if (object.GoEntry == goEntry)
                return &object;
        return nullptr;
    }
}

bool BotDungeonMgr::UpdateConjure(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();

    // Only the run's first gather: once the first pull is open (and through a
    // wipe regroup or the ending) nothing is placed, recorded or taken any more.
    if (run.Pulls || run.Wipe || run.Ending)
    {
        run.ConjureWalks.erase(guid);
        return false;
    }

    Group* const group = bot->GetGroup();
    if (!group || !bot->IsAlive())
    {
        run.ConjureWalks.erase(guid);
        return false;
    }

    float const radius = BOT_DUNGEON_CONJURE_RADIUS;

    // --- place detection: an object of ours whose creator is a member --------
    for (ConjureObject const& object : CONJURE_OBJECTS)
    {
        std::list<GameObject*> found;
        bot->GetGameObjectListWithEntryInGrid(found, object.GoEntry, radius);
        for (GameObject* const go : found)
        {
            ObjectGuid const owner = go->GetOwnerGUID();
            if (owner.IsEmpty() || run.ConjurePlaced.count(owner))
                continue;

            Player* placer = nullptr;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->GetGUID() == owner && member->IsInWorld() && member->GetMapId() == run.MapId)
                    placer = member;
            }
            if (!placer)
                continue;

            Run::ConjurePlacement& placed = run.ConjurePlaced[owner];
            placed.Object = go->GetGUID();
            placed.Entry = object.GoEntry;
            placed.Item = object.Item;
            placed.PlacerName = placer->GetName();

            RunRow("run", "conjure", placer, run.Group, run.InstanceId).Str("result", "placed").Str("object", object.Name)
                .UInt("go", object.GoEntry).UInt("item", object.Item).Emit();
        }
    }

    // --- the take ------------------------------------------------------------
    // Once the tank has left the gather, no take walk runs or starts: the follower follows.
    if (bot->IsInCombat() || TankLeftGather(bot, run))
    {
        run.ConjureWalks.erase(guid);
        return false;
    }

    std::map<ObjectGuid, Run::ConjureWalk>::iterator walk = run.ConjureWalks.find(guid);
    if (walk == run.ConjureWalks.end())
    {
        for (std::pair<ObjectGuid const, Run::ConjurePlacement> const& entry : run.ConjurePlaced)
        {
            Run::ConjurePlacement const& placed = entry.second;
            std::pair<ObjectGuid, ObjectGuid> const key(guid, placed.Object);
            if (run.ConjureTaken.count(key))
                continue;

            std::map<std::pair<ObjectGuid, ObjectGuid>, uint32>::const_iterator const retry = run.ConjureRetryMs.find(key);
            if (retry != run.ConjureRetryMs.end() && getMSTimeDiff(retry->second, now) < CONJURE_TAKE_RETRY_MS)
                continue;

            GameObject* const go = bot->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || bot->GetDistance(go) > radius)
                continue;

            // A member that already carries the object's item has nothing to take.
            if (bot->GetItemCount(placed.Item) > 0)
                continue;

            Run::ConjureWalk& started = run.ConjureWalks[guid];
            started.Object = placed.Object;
            started.Entry = placed.Entry;
            started.Item = placed.Item;
            started.Baseline = bot->GetItemCount(placed.Item);
            started.SinceMs = now;
            started.UsedMs = 0;
            started.PlacerName = placed.PlacerName;
            walk = run.ConjureWalks.find(guid);
            break;
        }

        if (walk == run.ConjureWalks.end())
            return false;
    }

    Run::ConjureWalk& take = walk->second;
    std::pair<ObjectGuid, ObjectGuid> const key(guid, take.Object);
    GameObject* const go = bot->GetMap()->GetGameObject(take.Object);
    if (!go || !go->isSpawned())
    {
        run.ConjureWalks.erase(walk);
        return false;
    }

    if (!take.UsedMs)
    {
        if (getMSTimeDiff(take.SinceMs, now) >= CONJURE_TAKE_WALK_MS)
        {
            run.ConjureRetryMs[key] = now;
            run.ConjureWalks.erase(walk);
            return false;
        }

        if (!bot->IsWithinDistInMap(go, INTERACTION_DISTANCE - 1.0f))
        {
            if (movementOverridden)
                return false;

            if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            {
                // The leg MovePoint would run (the same PathGenerator query) is walked by the client's
                // ground rules first; a refused leg is not launched - the take waits out CONJURE_TAKE_WALK_MS.
                PathGenerator walkPath(bot);
                walkPath.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
                BotWalkValidator::Mode const walkMode = BotWalkValidator::CurrentMode();
                if (walkMode != BotWalkValidator::Mode::Off && BotWalkValidator::AppliesTo(bot)
                    && !(walkPath.GetPathType() & PATHFIND_NOPATH))
                {
                    BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, walkPath.GetPath());
                    if (!verdict.Ok())
                    {
                        BotEvent("Group", "run", "conjure").Bot(bot).Str("result", "walk_checked")
                            .Str("verdict", walkMode == BotWalkValidator::Mode::Enforce ? "refused" : "would_refuse").UInt("go", go->GetEntry())
                            .Real("go_x", go->GetPositionX()).Real("go_y", go->GetPositionY()).Real("go_z", go->GetPositionZ())
                            .Str("why", BotWalkValidator::ReasonName(verdict.Why)).UInt("segment", verdict.Segment)
                            .Real("at_x", verdict.X).Real("at_y", verdict.Y).Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Emit();
                        if (walkMode == BotWalkValidator::Mode::Enforce)
                            return true;
                    }
                }
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_conjure"))
                    bot->GetMotionMaster()->MovePoint(0, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
            }
            return true;
        }

        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }

        if (bot->IsNonMeleeSpellCast(false))
            return true;

        take.UsedMs = now ? now : 1;
        go->Use(bot);
        return true;
    }

    uint32 const count = bot->GetItemCount(take.Item);
    if (count > take.Baseline)
    {
        RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "took").UInt("item", take.Item)
            .UInt("count", count - take.Baseline).UInt("go", take.Entry).Str("owner", take.PlacerName).Emit();
        run.ConjureTaken.insert(key);
        run.ConjureRetryMs.erase(key);
        run.ConjureWalks.erase(walk);
        return false;
    }

    if (getMSTimeDiff(take.UsedMs, now) >= CONJURE_TAKE_WAIT_MS)
    {
        // The use gave nothing (yet): stand down and try again later, so the
        // bounded hold - not this member - decides when the run moves on.
        RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "no_item").UInt("item", take.Item)
            .UInt("go", take.Entry).Str("owner", take.PlacerName).UInt("spell", go->GetGOInfo()->spellCaster.spell)
            .UInt("retry_s", CONJURE_TAKE_RETRY_MS / 1000).Emit();
        // A use that gave nothing is not tried again at this gather (the 10 s retry walked the Den's healers
        // back to the Refreshment Table while the tank used the hub's Ethereal Pyre: 16-17 no_item rows each).
        // Nor is another placed object that gives the same item: its use fails the same way (a Guardian druid in Bear
        // Form gets no Conjured Mana Bun from any of a raid's Refreshment Tables), and the conjure hold would wait
        // its bound out on the walks to each one.
        run.ConjureTaken.insert(key);
        for (std::pair<ObjectGuid const, Run::ConjurePlacement> const& entry : run.ConjurePlaced)
            if (entry.second.Item == take.Item)
                run.ConjureTaken.insert(std::make_pair(guid, entry.second.Object));
        run.ConjureWalks.erase(walk);
        return false;
    }

    return true;
}

bool BotDungeonMgr::TankLeftGather(Player const* bot, Run const& run) const
{
    if (!bot || run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return false;
    Player const* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!tank || !tank->IsInWorld())
        return false;
    if (tank->GetMap() != bot->GetMap())
        return true;
    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", BOT_DUNGEON_GATHER_RADIUS));
    if (bot->GetExactDist2d(tank) > radius)
        return true;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (_navHops.count(tank->GetGUID()) || _navApproach.count(tank->GetGUID()))
        return true;
    std::map<uint32, std::vector<NavLink>>::const_iterator const links = _navLinks.find(bot->GetMapId());
    if (links != _navLinks.end())
        for (NavLink const& link : links->second)
            if (link.UseType && tank->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
                return true;
    return false;
}

std::vector<std::string> BotDungeonMgr::ConjurePending(Player* bot, Run const& run) const
{
    std::vector<std::string> pending;
    Group* const group = bot->GetGroup();
    if (!group)
        return pending;

    float const radius = BOT_DUNGEON_CONJURE_RADIUS;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        // A placer that has not placed: alive, on the map, knows a place spell.
        if (!run.ConjurePlaced.count(member->GetGUID()))
            for (ConjureObject const& object : CONJURE_OBJECTS)
                if (member->HasSpell(object.PlaceSpell))
                {
                    pending.push_back(Trinity::StringFormat("'{}' has not placed its {}", member->GetName(), object.Name));
                    break;
                }

        // A gathered member that has not taken from a placed object.
        for (std::pair<ObjectGuid const, Run::ConjurePlacement> const& entry : run.ConjurePlaced)
        {
            Run::ConjurePlacement const& placed = entry.second;
            if (run.ConjureTaken.count(std::make_pair(member->GetGUID(), placed.Object)))
                continue;

            GameObject* const go = member->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || member->GetDistance(go) > radius)
                continue;

            if (member->GetItemCount(placed.Item) > 0)
                continue;

            ConjureObject const* const object = FindConjureObject(placed.Entry);
            pending.push_back(Trinity::StringFormat("'{}' has not taken item {} from '{}''s {}", member->GetName(),
                placed.Item, placed.PlacerName, object ? object->Name : "object"));
        }
    }

    return pending;
}

// A between-fights hold (conjure, entry quest, healer ready) keeps the party standing by choice: the guide step it
// holds is not a walk that got nowhere nor a target that stayed absent, so both of the step's give-up clocks
// (`Bot.Dungeon.GuideWalkTimeoutSeconds`) restart while it holds, as `UpdateWipe` and the leash hold do.
void BotDungeonMgr::KeepGuideClocks(Run& run, uint32 now)
{
    if (!run.Guided)
        return;
    run.GuideStepMs = now;
    run.GuideProgressMs = now;
}

bool BotDungeonMgr::ConjureHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pulls || run.Wipe || run.Entry || run.ConjureTimedOut)
        return false;

    std::vector<std::string> const pending = ConjurePending(bot, run);
    if (pending.empty())
        return false;

    uint32 const boundMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.ConjureHoldSeconds", 30))) * 1000u;
    if (!boundMs)
        return false;

    if (!run.ConjureHoldSinceMs)
        run.ConjureHoldSinceMs = now ? now : 1;

    if (getMSTimeDiff(run.ConjureHoldSinceMs, now) < boundMs)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    run.ConjureTimedOut = true;
    std::string who;
    for (std::string const& line : pending)
        who += (who.empty() ? "" : "; ") + line;
    RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "waited").UInt("seconds", boundMs / 1000)
        .Str("pending", who).Emit();
    return false;
}

float BotDungeonMgr::HealerManaFloor(Player* bot, Run const& run, std::string& outName) const
{
    float floor = 100.0f;
    outName.clear();
    Group* const group = bot->GetGroup();
    if (!group)
        return floor;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive()
            || !sBotRotationMgr->IsPartyHealer(member) || member->GetMaxPower(POWER_MANA) <= 0)
            continue;
        float const pct = member->GetPowerPct(POWER_MANA);
        if (pct < floor)
        {
            floor = pct;
            outName = member->GetName();
        }
    }
    return floor;
}

bool BotDungeonMgr::HealerReadyHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Wipe || run.Entry || run.Ending || run.HealerHoldSpentPull == run.Pulls)
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    // Only between fights: any member in combat (a pack still on the party, a patrol) ends the question.
    std::vector<Player*> waiting;
    std::size_t healers = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        if (member->IsInCombat())
        {
            run.HealerHoldSinceMs = 0;
            return false;
        }
        if (IsRealPlayer(member) || !sBotRotationMgr->IsPartyHealer(member))
            continue;
        ++healers;
        if (!sBotRotationMgr->IsReadyForCombat(member))
            waiting.push_back(member);
    }

    // A raid's healers cover one another: the raid waits only while most of them are not ready, a party for each.
    if (group->isRaidGroup() && waiting.size() * 2 <= healers)
        waiting.clear();

    // The raid buffs (Power Word: Fortitude, Arcane Intellect, Battle Shout, Mark of the Wild, Skyfury; Blessing of
    // the Bronze lands a different aura on each class, so it is not read here): a member lacking one that a bot in the group can cast holds the pull until it is recast, as after
    // a wipe.
    struct RaidBuff { uint32 Cast; uint32 Aura; };
    static constexpr RaidBuff raidBuffs[] = { { 21562, 21562 }, { 1459, 1459 }, { 6673, 6673 }, { 1126, 1126 },
        { 462854, 462854 } };
    bool castable[std::size(raidBuffs)] = { };
    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        members.push_back(member);
        for (std::size_t i = 0; i < std::size(raidBuffs); ++i)
            if (!IsRealPlayer(member) && member->HasSpell(raidBuffs[i].Cast))
                castable[i] = true;
    }
    for (Player* const member : members)
        for (std::size_t i = 0; i < std::size(raidBuffs); ++i)
            if (castable[i] && !member->HasAura(raidBuffs[i].Aura))
            {
                if (std::find(waiting.begin(), waiting.end(), member) == waiting.end())
                    waiting.push_back(member);
                break;
            }

    auto const describe = [&waiting]()
    {
        std::string who;
        for (Player* const member : waiting)
            who += Trinity::StringFormat("{}{} {:.0f}% mana {:.0f}% health", who.empty() ? "" : ", ", member->GetName(),
                member->GetPowerPct(POWER_MANA), member->GetHealthPct());
        return who;
    };

    if (waiting.empty())
    {
        if (run.HealerHoldSinceMs)
        {
            RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "ready").UInt("pull_n", run.Pulls)
                .Real("seconds", getMSTimeDiff(run.HealerHoldSinceMs, now) / 1000.0).Emit();
            run.HealerHoldSinceMs = 0;
        }
        return false;
    }

    if (!run.HealerHoldSinceMs)
    {
        run.HealerHoldSinceMs = now ? now : 1;
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "held").UInt("pull_n", run.Pulls)
            .UInt("healers", waiting.size()).Str("waiting", describe()).Emit();
    }

    if (getMSTimeDiff(run.HealerHoldSinceMs, now) < BOT_DUNGEON_HEALER_HOLD_MS)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "gave_up").UInt("pull_n", run.Pulls)
        .UInt("seconds", BOT_DUNGEON_HEALER_HOLD_MS / 1000).Str("waiting", describe()).Emit();
    run.HealerHoldSinceMs = 0;
    run.HealerHoldSpentPull = run.Pulls;
    return false;
}

bool BotDungeonMgr::PrePullHolds(Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden)
{
    if (run.Wipe || run.Ending || run.PrePullDone == boss->GetGUID())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    auto const clear = [&run]()
    {
        run.PrePullBoss = ObjectGuid::Empty;
        run.PrePullStartMs = 0;
        run.PrePullEndMs = 0;
        run.PrePullLandMs = 0;
    };

    // A fight on the party ends the phase: the pull goes ahead as the fight stands.
    uint32 members = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        ++members;
        if (member->IsInCombat())
        {
            // Before the countdown, a member still in combat from the last pack (its combat outlasts the pack by a few
            // seconds) is waited for at the hold, bounded: the walk on would carry the puller into the boss's radius.
            bool const counting = run.PrePullBoss == boss->GetGUID() && run.PrePullEndMs;
            if (!counting && !boss->IsInCombat())
            {
                if (run.PrePullSettleBoss != boss->GetGUID())
                {
                    run.PrePullSettleBoss = boss->GetGUID();
                    run.PrePullSettleMs = now ? now : 1;
                    RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "settling")
                        .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", member->GetName()).Emit();
                }
                if (getMSTimeDiff(run.PrePullSettleMs, now) < BOT_DUNGEON_PREPULL_SETTLE_MS)
                {
                    KeepGuideClocks(run, now);
                    HoldAnchor(bot, movementOverridden);
                    return true;
                }
            }
            if (counting || run.PrePullSettleBoss == boss->GetGUID())
                RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "aborted").Str("why", "in_combat")
                    .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", member->GetName())
                    .Real("seconds", getMSTimeDiff(run.PrePullStartMs, now) / 1000.0).Emit();
            run.PrePullDone = boss->GetGUID();
            clear();
            return false;
        }
    }

    if (run.PrePullBoss != boss->GetGUID() || !run.PrePullEndMs
        || getMSTimeDiff(run.PrePullStartMs, now) >= BOT_DUNGEON_PREPULL_STALE_MS)
    {
        run.PrePullBoss = boss->GetGUID();
        run.PrePullStartMs = now ? now : 1;
        run.PrePullSpots.clear();
        run.PrePullEndMs = run.PrePullStartMs + BOT_DUNGEON_PREPULL_COUNTDOWN_S * IN_MILLISECONDS;
        // The puller's opening at the countdown's end puts the boss, and with the encounter the raid, in combat: the openers
        // land just after it.
        float const walkYd = std::max(0.0f, bot->GetExactDist2d(boss) - bot->GetMeleeRange(boss));
        run.PrePullLandMs = BotPrePull::LandMs(run.PrePullStartMs, BOT_DUNGEON_PREPULL_COUNTDOWN_S * IN_MILLISECONDS,
            BOT_DUNGEON_PREPULL_LAND_SLACK_MS);

        // The group countdown a player sees (`/countdown`): the same timer a member's own countdown starts.
        group->StartCountdown(CountdownTimerType::PlayerCountdown, Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S));
        WorldPackets::Misc::StartTimer timer;
        timer.Type = CountdownTimerType::PlayerCountdown;
        timer.TotalTime = Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S);
        timer.TimeLeft = Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S);
        timer.PlayerGuid = bot->GetGUID();
        group->BroadcastPacket(timer.Write(), false);

        RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "started").UInt("entry", boss->GetEntry())
            .Str("name", boss->GetName()).Str("guid", boss->GetGUID().ToString()).UInt("countdown_s", BOT_DUNGEON_PREPULL_COUNTDOWN_S)
            .UInt("land_ms", run.PrePullLandMs - run.PrePullStartMs).Real("walk_yd", walkYd).UInt("members", members).Emit();
        TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown {} s on {} '{}' ({} members), openers land {} ms after it starts",
            bot->GetName(), BOT_DUNGEON_PREPULL_COUNTDOWN_S, boss->GetEntry(), boss->GetName(), members,
            run.PrePullLandMs - run.PrePullStartMs);
    }

    if (int32(now - run.PrePullEndMs) < 0)
    {
        KeepGuideClocks(run, now);
        // A boss the guide walks into: the puller takes its own spot on the edge with the members.
        if (!run.PrePullWalkIn || movementOverridden || !PrePullOwnsMovement(bot))
            HoldAnchor(bot, movementOverridden);
        return true;
    }

    // The countdown is over: the puller opens on the boss; `PrePullLandMs` stays for the openers until the fight is on.
    RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "pull").UInt("entry", boss->GetEntry())
        .Str("name", boss->GetName()).Real("seconds", getMSTimeDiff(run.PrePullStartMs, now) / 1000.0)
        .Real("boss_yd", bot->GetExactDist2d(boss)).Emit();
    TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown over, pulling {} '{}'", bot->GetName(), boss->GetEntry(), boss->GetName());
    run.PrePullDone = boss->GetGUID();
    run.PrePullEndMs = 0;
    return false;
}

namespace
{
    char const* MemberRole(Player* bot);
}

bool BotDungeonMgr::PrePullOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run& run = *entry;
    uint32 const now = getMSTime();
    if (!run.PrePullWalkIn || run.PrePullBoss.IsEmpty() || !run.PrePullEndMs || run.Wipe || run.Ending
        || int32(now - run.PrePullEndMs) > int32(BOT_DUNGEON_PREPULL_SPOT_GRACE_MS))
        return false;
    Creature* const boss = ObjectAccessor::GetCreature(*bot, run.PrePullBoss);
    if (!boss || !boss->IsAlive() || boss->IsInCombat())
        return false;

    auto spot = run.PrePullSpots.find(bot->GetGUID());
    if (spot == run.PrePullSpots.end())
    {
        // The member's band: the tanks on the edge (the puller in the middle), so the bosses' first threat is theirs, then
        // melee, ranged and healers a few yards further back; its place in the band is its slot among the members of its
        // band, alternating either side of the puller's bearing.
        bool const puller = run.Tank == bot->GetGUID();
        char const* const role = puller ? "tank" : MemberRole(bot);
        float const backYd = !strcmp(role, "tank") ? 0.0f : !strcmp(role, "melee") ? BOT_DUNGEON_PREPULL_MELEE_BACK_YD
            : !strcmp(role, "healer") ? BOT_DUNGEON_PREPULL_HEALER_BACK_YD : BOT_DUNGEON_PREPULL_RANGED_BACK_YD;
        uint32 slot = 0;
        if (Group* const group = bot->GetGroup(); group && !puller)
        {
            if (!strcmp(role, "tank"))
                slot = 1;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member == bot)
                    break;
                if (!member || member->GetGUID() == run.Tank)
                    continue;
                if (!strcmp(MemberRole(member), role))
                    ++slot;
            }
        }

        float const cx = run.PrePullCentreX;
        float const cy = run.PrePullCentreY;
        float const holdR = std::hypot(run.PrePullHoldX - cx, run.PrePullHoldY - cy);
        float const bearing = std::atan2(run.PrePullHoldY - cy, run.PrePullHoldX - cx);
        int32 const side = (slot % 2) ? -1 : 1;
        float const offsetYd = float((slot + 1) / 2) * BOT_DUNGEON_PREPULL_SPOT_SPACING_YD * float(side);
        float const angle = bearing + (holdR > 1.0f ? offsetYd / holdR : 0.0f);
        Map* const map = bot->GetMap();

        // Inward from the hold's radius along the member's bearing while the spot stays clear of every un-engaged
        // creature's aggro radius and its margin (`ClearOfUnengaged`), then back by the band's yards.
        std::array<float, 3> best = { run.PrePullHoldX, run.PrePullHoldY, run.PrePullHoldZ };
        bool found = false;
        float edgeR = holdR;
        for (float r = holdR; r >= 2.0f; r -= 1.0f)
        {
            float const x = cx + std::cos(angle) * r;
            float const y = cy + std::sin(angle) * r;
            float const z = map->GetHeight(bot->GetPhaseShift(), x, y, run.PrePullHoldZ + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - run.PrePullHoldZ) > BOT_DUNGEON_PREPULL_SPOT_DZ)
                break;
            Creature* nearest = nullptr;
            float margin = 0.0f;
            if (!ClearOfUnengaged(bot, run, x, y, z, nearest, margin))
                break;
            edgeR = r;
            found = true;
        }
        if (found)
        {
            float const r = std::min(holdR, edgeR + backYd);
            float const x = cx + std::cos(angle) * r;
            float const y = cy + std::sin(angle) * r;
            float const z = map->GetHeight(bot->GetPhaseShift(), x, y, run.PrePullHoldZ + 4.0f, true, 10.0f);
            if (std::isfinite(z) && z > INVALID_HEIGHT)
                best = { x, y, z };
        }
        spot = run.PrePullSpots.emplace(bot->GetGUID(), best).first;
        RunRow("pull", "prepull_spot", bot, run.Group, run.InstanceId).Str("role", role).UInt("slot", slot)
            .Bool("found", found).Real("centre_yd", std::hypot(best[0] - cx, best[1] - cy)).Real("hold_centre_yd", holdR)
            .Real("boss_yd", boss->GetExactDist2d(best[0], best[1])).Real("walk_yd", bot->GetExactDist2d(best[0], best[1]))
            .Real("x", best[0]).Real("y", best[1]).Real("z", best[2]).Emit();
    }

    std::array<float, 3> const& at = spot->second;
    MotionMaster* const motion = bot->GetMotionMaster();
    if (bot->GetExactDist2d(at[0], at[1]) > BOT_DUNGEON_PREPULL_SPOT_ARRIVED_YD)
    {
        if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !bot->isMoving())
            && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_prepull_spot"))
            motion->MovePoint(0, at[0], at[1], at[2], true);
    }
    else
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        BotAI::FaceForAction(bot, boss);
    }
    return true;
}

bool BotDungeonMgr::PrePullOf(Player* bot, ObjectGuid& boss, uint32& landMs) const
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || run->PrePullBoss.IsEmpty() || !run->PrePullLandMs)
        return false;
    if (int32(getMSTime() - run->PrePullLandMs) > 2000)
        return false;
    boss = run->PrePullBoss;
    landMs = run->PrePullLandMs;
    return true;
}

bool BotDungeonMgr::NextBossOf(Player* bot, float& distanceYd, uint32& bossEntry) const
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || !run->Guided || !run->NextBossKnown)
        return false;
    bossEntry = run->NextBossEntry;
    distanceYd = run->NextBossHasPoint && bot->GetMapId() == run->MapId
        ? bot->GetExactDist2d(run->NextBossX, run->NextBossY) : 0.0f;
    return true;
}

bool BotDungeonMgr::IsRunFinished(Player* bot) const
{
    return uint8(sLFGMgr->GetState(bot->GetGUID())) == lfg::LFG_STATE_FINISHED_DUNGEON;
}

void BotDungeonMgr::EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy)
{
    run.Ending = true;
    run.EndingMs = now ? now : 1;
    run.EndingReason = reason;

    // The run's one `run.end` row is written when it closes (`EndRun`: the last kill is credited during the
    // ending phase); the decision is latched here and this row marks the ending phase's start.
    run.EndedBy = endedBy;
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "ending").Str("ended_by", run.EndedBy)
        .Str("why", reason).UInt("ending_s", uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.EndingSeconds", BOT_DUNGEON_ENDING_SECONDS))))
        .Emit();
}

void BotDungeonMgr::UpdateEnding(Player* bot, Run& run, uint32 now)
{
    if (run.Departed)
        return;

    // The killing blow is credited, logged and looted by `UpdatePack`, the
    // caller's own call, for `Bot.Dungeon.LootSeconds` exactly as for any other
    // pack: `run.Pack` empties when that window is over. Only then does the
    // departure's own grace start.
    if (!run.Pack.empty())
        return;

    uint32 const endingMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.EndingSeconds", BOT_DUNGEON_ENDING_SECONDS))) * 1000u;
    if (endingMs && now - run.EndingMs < endingMs)
        return;

    Group* const group = bot->GetGroup();
    if (!group)
        return;

    ObjectGuid const groupGuid = run.Group;
    uint32 const mapId = run.MapId;

    std::vector<ObjectGuid> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsInWorld() && member->GetMapId() == mapId)
            members.push_back(member->GetGUID());
    }

    if (members.empty())
        return;

    run.Departed = true;

    WriteRunEnd(run, EndedReason(run), bot);
    RunBlockRow("leave", bot, run.DungeonId, groupGuid, run.InstanceId).Str("result", "ending_over")
        .Str("why", EndedReason(run)).UInt("members", members.size()).Str("to", "entry").Emit();

    // The departure, reused rather than reinvented: the core's own roll-out
    // (`Group::RemoveMember` -> `LFGMgr::LeaveLfg` + the teleport out, with no
    // deserter), and the return-home path for bots a roll-out
    // left stranded on an instance map (`SendBotOutOfInstance`, which the roll-out
    // itself cannot do for a bot that never entered through an entry point). It is
    // the same path the finder janitor's own teardown uses. `run` must not be
    // touched after this call - a member's next tick may close the run. The reason
    // the run left is its own: a full clear and the finder's completion are not the
    // same thing and the summary must say which one happened.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, members, EndedReason(run));
}

namespace
{
    /// How long an all-bot run may have no tank before it is left.
    constexpr uint32 BOT_DUNGEON_TANKLESS_SECONDS = 60;
}

bool BotDungeonMgr::UpdateTankless(Player* bot, Run& run, uint32 now)
{
    Group* const group = bot->GetGroup();
    if (!group || run.Ending || run.EndWritten || GroupHasRealPlayer(group))
    {
        run.TanklessSinceMs = 0;
        return false;
    }

    // Any member of the group, on any map, dead or alive: a tank that died or stands
    // outside is still the party's tank (the wipe policy owns that), one that logged
    // out or respecced is not.
    std::vector<ObjectGuid> present;
    std::string roster;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member)
            continue;

        if (sBotLfgMgr->IsPartyTank(member))
        {
            run.TanklessSinceMs = 0;
            return false;
        }

        if (member->IsInWorld() && member->GetMapId() == run.MapId)
            present.push_back(member->GetGUID());
        if (!roster.empty())
            roster.append(", ");
        roster.append(Trinity::StringFormat("{} ({}, role {})", member->GetName(),
            BotRotationMgr::GetSpecName(uint32(member->GetPrimarySpecialization())),
            uint32(sBotLfgMgr->GetRole(member->GetGUID()))));
    }

    if (!run.TanklessSinceMs)
    {
        run.TanklessSinceMs = now ? now : 1;
        return false;
    }

    if (getMSTimeDiff(run.TanklessSinceMs, now) < BOT_DUNGEON_TANKLESS_SECONDS * 1000u || present.empty())
        return false;

    std::string const why = Trinity::StringFormat(
        "the run stood down with no tank: no member of the party has been its tank for {:.0f} s (bound {} s) - {} of {} member(s) on map {}: {}",
        getMSTimeDiff(run.TanklessSinceMs, now) / 1000.0f, BOT_DUNGEON_TANKLESS_SECONDS, present.size(),
        uint32(group->GetMembersCount()), run.MapId, roster);

    run.EndedBy = "tankless";
    WriteRunEnd(run, why, bot);

    // The run's existing exit, as the wipe bound and the human leash take it: out of
    // the finder group and the instance, the bots back onto their own routes and free
    // to queue. `run` must not be touched after this call.
    sBotLfgMgr->QueueLeaveDungeonRun(run.Group, present, why);
    return true;
}

bool BotDungeonMgr::MemberStillInRun(Player* member, Run const& run) const
{
    if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
        return false;

    if (StagedInstanceRunHolds(member->GetGroup(), member->GetMap()))
        return true;

    uint8 const state = uint8(sLFGMgr->GetState(member->GetGUID()));
    if (state == lfg::LFG_STATE_DUNGEON)
        return true;

    // The refill re-queue (see `IsDrivingRun`) keeps the run's books open.
    if (IsRefillState(member->GetGroup(), state))
        return true;

    // A member the finder has flipped to `FINISHED_DUNGEON` is still this run's
    // party while the run is in its ending phase, or while no real player is in
    // its group: an all-bot run keeps clearing after the finder's final encounter
    // dies (`UpdateCompletion` enters the ending phase only on its own full clear)
    // and `IsDrivingRun` keeps those bots driving. The run closes when the party is
    // really out, not when the dungeon's last boss died.
    if (state != lfg::LFG_STATE_FINISHED_DUNGEON)
        return false;

    if (run.Ending)
        return true;

    Group* const group = member->GetGroup();
    return group && !GroupHasRealPlayer(group);
}

void BotDungeonMgr::SyncRun(Player* bot, Run& run, uint32 now)
{
    Group* const group = bot->GetGroup();
    if (!group)
        return;

    run.MapId = bot->GetMapId();
    // A stage's `instance` group has no LFG record: its run has no finder dungeon.
    run.DungeonId = group->isLFGGroup() ? sLFGMgr->GetDungeon(run.Group, true) : 0;
    // The run's instance, the join key of its structured-log rows.
    if (uint32 const instanceId = GroupInstanceIdOf(bot, run.MapId))
        run.InstanceId = instanceId;

    // A run whose map changed is a different run: the entrance captured on the old
    // map says nothing about this one.
    if (run.EntranceMap && run.EntranceMap != run.MapId)
    {
        run.EntranceMap = 0;
        run.EntranceX = run.EntranceY = run.EntranceZ = 0.0f;
    }

    // The puller: the party's tank (`ResolvePuller`), kept on the run for the
    // lines and for the tick's own gate - recomputed every tick, so a member
    // that leaves or logs in re-answers it.
    Player* const puller = ResolvePuller(bot);
    run.Tank = puller ? puller->GetGUID() : ObjectGuid::Empty;

    uint32 members = 0;
    uint32 deadOnMap = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        ++members;

        // The run's own entrance: the first position this
        // party is seen at *on this map* - which is where the finder put the first
        // member in (`LFGMgr::TeleportPlayer` sends everyone else to that member),
        // and so the point a wipe regroups at. Captured once per run, by whichever
        // member ticks first.
        if (!run.EntranceMap)
        {
            run.EntranceMap = run.MapId;
            run.EntranceX = member->GetPositionX();
            run.EntranceY = member->GetPositionY();
            run.EntranceZ = member->GetPositionZ();

            RunBlockRow("enter", member, run.DungeonId, run.Group, run.InstanceId).Str("what", "entrance")
                .Real("x", run.EntranceX).Real("y", run.EntranceY).Real("z", run.EntranceZ).Emit();
        }

        bool const alive = member->IsAlive();
        if (!alive)
            ++deadOnMap;

        // One `run.enter what=member` row per member, the first tick it is seen on the run's map.
        if (run.Alive.find(member->GetGUID()) == run.Alive.end())
            RunBlockRow("enter", member, run.DungeonId, run.Group, run.InstanceId, "bot").Str("what", "member")
                .Bool("alive", alive).Emit();

        bool& wasAlive = run.Alive[member->GetGUID()];
        if (wasAlive && !alive)
        {
            ++run.Deaths;
            // The windowed death rate reads the
            // deaths inside `Bot.Dungeon.WipeWindowSeconds`; the new death is
            // recorded and everything that has fallen out of the window is
            // pruned here, so the book never grows past the window's own rate.
            uint32 const deathMs = now ? now : 1;
            run.DeathTimes.push_back(deathMs);
            int32 const wipeWindowSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeWindowSeconds", BOT_DUNGEON_WIPE_WINDOW_SECONDS);
            if (wipeWindowSeconds > 0)
            {
                uint32 const windowMs = uint32(wipeWindowSeconds) * 1000u;
                while (!run.DeathTimes.empty() && getMSTimeDiff(run.DeathTimes.front(), deathMs) > windowMs)
                    run.DeathTimes.pop_front();
            }
            run.RecoveringSinceMs[member->GetGUID()] = now ? now : 1;
            // The death's own position is on the line: the whole
            // item is about a party dying at the *same* two coordinates over and
            // over, and a distance to the ticking member cannot show that.
            // The member's own `Combat.death.died` row (dungeon_map) is the record.
            (void)bot;
        }
        else if (!wasAlive && alive)
        {
            // A member that just came back (or joined) is a member again: only
            // the death transition is logged, the recovery line is
            // `BotAI::HandleCorpseRecovery`'s own. The run may pull again once the
            // last recovering member is up.
            run.RecoveringSinceMs.erase(member->GetGUID());
            BotEvent("Group", "run", "sync").Bot(member).Str("result", "alive_again").Str("group", run.Group.ToString()).Emit();
        }

        wasAlive = alive;
    }

    // The live roster the wipe test reads: never
    // `run.Deaths`, which is cumulative - a run that has taken three deaths over
    // ten minutes and stands at full health is not wiping.
    run.MembersOnMap = members;
    run.DeadOnMap = deadOnMap;

    if (!run.StartLogged)
    {
        // One line per run, once, naming what the run is and who leads it. A run
        // with *no* tank says so - it is the reason a party stands still instead
        // of advancing, and a silent start would hide that.
        run.StartLogged = true;
        run.StartedMs = now ? now : 1;

        Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "start")
            .Str("puller", tank ? tank->GetName() : std::string()).UInt("members", members).Bool("has_tank", tank != nullptr).Emit();

        // The run has just landed, so the entry settle opens
        // with it - the tank walks and pulls nothing until every live member of
        // the party is on this map and awake (see `PartyHoldHolds`), which keeps
        // the party at the landing point instead of marching away from the
        // members who are still on the loading screen. Whether that point is even
        // *safe* is a fact about the entrance coordinate rather than about
        // behaviour, so it is checked and said out loud here.
        run.Entry = true;
        run.EntrySinceMs = now ? now : 1;

        LogEntryPocket(bot, run);

        RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "open")
            .UInt("timeout_s", uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.EntrySettleTimeoutSeconds", BOT_DUNGEON_ENTRY_SETTLE_TIMEOUT_SECONDS))))
            .Emit();
    }
}

void BotDungeonMgr::UpdatePack(Player* bot, Run& run, uint32 now)
{
    // The run's kill book always runs, pack or no pack: a
    // run with no committed pack is still in a fight - the assist's own, the fight
    // an event started, the boss that walked into the party - and those kills
    // belong in the book exactly the same. Crediting from the book rather than
    // from `run.Pack` counts a boss the assist picked up.
    ScanKillBook(bot, run, now);
    // The book is the run's: every member ticks it, and the members of one instance tick in turn inside the same
    // map update, so it is credited once per world tick (the game time stamps the tick).
    if (uint32 const tickMs = GameTime::GetGameTimeMS(); run.BookCreditTickMs != tickMs || !tickMs)
    {
        run.BookCreditTickMs = tickMs;
        BotPerf::Scope const creditScope(BotPerf::Id::DungeonCreditKillBook);
        CreditKillBook(bot, run);
    }
    LootKillBook(bot, run, now);

    if (run.Pack.empty())
        return;

    // The committed pack's own liveness: it is what the puller's tick and the loot
    // window below are paced on. The pack members are in the book too (they were
    // committed from a scan of the same creatures), so their *kills* are credited
    // by `CreditKillBook` and not here - one book, one credit.
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        // A boss defeated by turning friendly (Nalorakk 246404 ends at 1% as a friend of the party) is out of
        // the fight although alive: kept as alive, the pack never cleared and the run's ending never began.
        run.PackAlive[guid] = creature && creature->IsAlive()
            && !(creature->IsFriendlyTo(bot) && !bot->IsValidAttackTarget(creature));
    }

    bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
        [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });

    if (anyAlive)
        return;

    if (!run.PackClearedLogged)
    {
        run.PackClearedLogged = true;
        run.PackClearedMs = now;
        run.ChainFighting = false;
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "cleared").UInt("pull_n", run.Pulls)
            .UInt("kills", run.Kills).UInt("deaths", run.Deaths).Emit();
        return;
    }

    // The loot window: the puller holds while the party loots for
    // `Bot.Dungeon.LootSeconds` before the next pull is picked. The looting itself
    // is `LootKillBook`'s, above - it walks every corpse the *book* credited, not
    // only the committed pack's, so a kill the assist made is looted like any
    // other (credit → loot → leave).
    uint32 const lootMs = uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Dungeon.LootSeconds", int32(BOT_DUNGEON_LOOT_SECONDS)), 0, 300)) * 1000u;
    if (now - run.PackClearedMs < lootMs)
        return;

    // The pack is looted (or the window is over): the next tick picks the next
    // one, so the party keeps moving deeper into the instance.
    run.Pack.clear();
    run.PackAlive.clear();
    run.PackClearedLogged = false;
    run.PackClearedMs = 0;
    run.PackStartedMs = 0;
}

void BotDungeonMgr::ScanKillBook(Player* bot, Run& run, uint32 now)
{
    if (run.BookScanMs && now - run.BookScanMs < BOT_DUNGEON_BOOK_SCAN_MS)
        return;

    run.BookScanMs = now ? now : 1;

    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.KillBookRadius", BOT_DUNGEON_BOOK_RADIUS));
    if (radius <= 0.0f)
        return;

    // Observed from the party's march anchor, not from this tick's bot: this runs
    // for every member in turn, and the anchor is where the party *is* - the same
    // point `PickNextPack` searches from (a human in the party is the centre).
    Player* anchor = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!anchor || anchor->GetMapId() != run.MapId)
        anchor = bot;

    struct BookScanCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature))
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, anchor->GetPositionX(), anchor->GetPositionY(), radius * radius };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(anchor->GetPositionX(), anchor->GetPositionY(), bot->GetMap(), searcher, radius);

    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (!creature)
            continue;

        // First sighting wins: the book keeps the entry and the name the creature
        // had when the party met it, and a creature that changed entry under the
        // party (Stratholme's Dathrohan -> Balnazzar) stays one book row.
        // The book entry is on the creature's `pull.kill` row (`booked`), not a row of its own.
        run.Book.emplace(creature->GetGUID(), Run::BookEntry{ creature->GetEntry(), creature->GetName() });
    }
}

void BotDungeonMgr::CreditKillBook(Player* bot, Run& run)
{
    std::vector<ObjectGuid> gone;

    for (std::pair<ObjectGuid const, Run::BookEntry> const& entry : run.Book)
    {
        ObjectGuid const guid = entry.first;
        if (run.BookCounted.count(guid))
            continue;

        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature)
        {
            // The creature left the world without the party seeing a corpse: nothing
            // to credit and nothing to loot. *Not* credited - crediting a creature
            // the party can no longer see would count a scripted despawn as a kill; a creature that is no longer there is not
            // evidence of a kill, and the book is what the completion reads.
            gone.push_back(guid);
            continue;
        }

        if (creature->IsAlive())
            continue;

        // Once per creature for the whole run: a creature that respawns under the
        // party is reaped again but is still one kill ("831 killed" after three
        // pulls is what counting death *events* reads like).
        run.BookCounted.insert(guid);
        ++run.Kills;

        // The guide's own progress: a `kill` step the guide names is done the
        // moment its creature entry dies, whatever pulled it - the guide's own
        // target, a body that walked into the party, or the assist's own pick.
        run.GuideKilled.insert(creature->GetEntry());

        run.Lootable.insert(guid);

        RunRow("pull", "kill", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
            .Str("name", creature->GetName()).Str("guid", guid.ToString()).UInt("spawn_id", creature->GetSpawnId())
            .UInt("kill_n", run.Kills).Bool("booked", true)
            .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end()).Emit();
    }

    for (ObjectGuid const& guid : gone)
    {
        run.Book.erase(guid);
        run.BookCounted.erase(guid);
    }
}

void BotDungeonMgr::LootKillBook(Player* bot, Run& run, uint32 now)
{
    if (run.Lootable.empty())
        return;

    if (run.LootScanMs && now - run.LootScanMs < BOT_DUNGEON_LOOT_INTERVAL_MS)
        return;

    run.LootScanMs = now ? now : 1;

    // The pass is run by whichever member ticked first, and that member is not
    // necessarily the one standing next to the corpse: the looter of each corpse is
    // the nearest *alive* member of the party on the run's map, so a kill the
    // assist's fight left behind is still looted (a socket-less bot's loot is
    // silent - the line below is the only record of it).
    Group* const group = bot->GetGroup();
    std::vector<Player*> members;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member->IsInWorld() && member->IsAlive() && member->GetMapId() == run.MapId)
                members.push_back(member);
        }

    if (members.empty())
        return;

    for (std::set<ObjectGuid>::iterator it = run.Lootable.begin(); it != run.Lootable.end();)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, *it);
        if (!creature || creature->IsAlive())
        {
            it = run.Lootable.erase(it);
            continue;
        }

        // The loot's own gate decides *who* may take a corpse
        // (`Player::isAllowedToLoot` - a group's round-robin owner, a master looter,
        // the loot's own recipient), so every member is offered it, nearest first,
        // and the first the gate lets through takes it. A corpse none of them may
        // take stays in the list until it despawns (and a corpse with no loot at all
        // - The Stockade's trash and its two other bosses carry `LootID = 0` in the
        // shipped data - is simply attempted again until it is gone).
        std::vector<Player*> byDistance = members;
        std::sort(byDistance.begin(), byDistance.end(), [creature](Player* left, Player* right)
        {
            return left->GetDistance(creature) < right->GetDistance(creature);
        });

        Player* looter = nullptr;
        for (Player* const member : byDistance)
            if (sBotLootMgr->LootCreature(member, creature))
            {
                looter = member;
                break;
            }

        if (!looter)
        {
            ++it;
            continue;
        }

        BotEvent("Items", "loot", "looted").Bot(looter).Str("from", "dungeon").UInt("entry", creature->GetEntry())
            .UInt("guid", creature->GetGUID().GetCounter()).Str("name", creature->GetName()).UInt("quest", 0)
            .UInt("item", 0).Emit();
        it = run.Lootable.erase(it);
    }
}

bool BotDungeonMgr::FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded) const
{
    outDone = outTotal = outExcluded = 0;

    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    if (!script)
        return false;

    uint32 const encounters = script->GetEncounterCount();
    if (!encounters)
        return false;

    // The reference's own rule (Voidspark's `BotSnapshotBuilder`): "every decided
    // boss is DONE (full clear)", an encounter the script has never decided
    // (`TO_BE_DECIDED`) not being required, and a boss the script *summons*
    // excluded from the count instead of holding the run at "not done" for ever
    // ("a clientless bot squad can never trigger the summon event"). The exclusion
    // list is data here - `world.instance_event_summoned` - not a
    // per-dungeon C++ override, and the count is what the mechanism consumes: a map
    // whose rows do not cover every unkillable encounter simply never reports a
    // full clear, which is the safe direction (the run keeps clearing).
    //
    // A raid finder instance holds one wing of the raid: the encounters of the
    // other wings are never reachable there, and its script holds them shut
    // (`CheckRequiredBosses` false while they are not DONE). Such an encounter is
    // not counted, so the wing's own bosses are the whole count; a wing boss
    // gated on the one before it opens when that one dies, and is counted again
    // from then on.
    bool const wingOnly = instance->IsLFR();
    uint32 decided = 0;
    uint32 done = 0;
    for (uint32 i = 0; i < encounters; ++i)
    {
        EncounterState const state = script->GetBossState(i);
        if (state == TO_BE_DECIDED)
            continue;

        if (wingOnly && state != DONE && !script->CheckRequiredBosses(i))
            continue;

        ++decided;
        if (state == DONE)
            ++done;
    }

    if (!decided)
        return false;

    uint32 excluded = uint32(EventSummoned(bot->GetMapId()).size());
    if (excluded > decided)
        excluded = decided;

    outDone = done;
    outTotal = decided;
    outExcluded = excluded;

    return (decided - done) <= excluded;
}

void BotDungeonMgr::UpdateCompletion(Player* bot, Run& run, uint32 now)
{
    uint32 done = 0;
    uint32 total = 0;
    uint32 excluded = 0;
    bool const reached = FullClear(bot, done, total, excluded);
    run.BossDone = done;
    run.BossTotal = total;

    // A run with a real player in it is *hers* to end, through the finder's own UI:
    // the completion is still read (it is the run's own book, and the numbers are
    // what the log is for) but the departure is never taken for her - the same gate
    // `IsDrivingRun` applies to a finished state, kept here because this decision
    // is read while the run is still in the `dungeon` state.
    Group* const group = bot->GetGroup();
    if (!group || GroupHasRealPlayer(group))
        return;

    if (reached)
    {
        if (!done)
        {
            // Nothing to clear: every boss encounter this map's script knows is one
            // it summons, so a clientless party can never progress here at all.
            // Named as what it is - the run leaves at once rather than standing in
            // an instance it cannot clear - and the line does not pretend that a
            // full clear happened.
            EnterEnding(bot, run, now, Trinity::StringFormat(
                "every boss encounter this map's instance script knows is one it summons ({} of {}, all event-summoned for "
                "map {}: {}) - a clientless party has nothing it can clear here, so the run leaves at once",
                excluded, total, run.MapId, EventSummonedText(run.MapId)));
            return;
        }

        EnterEnding(bot, run, now, Trinity::StringFormat(
            "the run's own book declared the dungeon a *full clear* - every boss encounter the map's instance script knows "
            "is DONE ({} of {}, the {} the script summons excluded as event-summoned for map {}: {})",
            done, total, excluded, run.MapId, EventSummonedText(run.MapId)));
        return;
    }

    if (!IsRunFinished(bot))
        return;

    // The finder's own completion - the final encounter's killing blow flipped
    // every member to `FINISHED_DUNGEON` - is *not* the decision any more: a run
    // whose final encounter died first keeps clearing until its own full clear. It
    // stays the fallback for a map the run cannot decide, and the clock for the
    // bound below.
    if (!run.FinderFinishedMs)
    {
        run.FinderFinishedMs = now ? now : 1;

        // A map whose instance script has no boss list cannot be decided by the
        // run at all, so the finder's own completion is the only completion there
        // is - the finder's completion trigger, kept for those maps rather than
        // holding them for ever.
        if (!total)
        {
            EnterEnding(bot, run, now,
                "the finder declared the dungeon complete on its last encounter's killing blow and this map's instance "
                "script carries no boss list, so the finder's own completion is all the run can decide a completion with",
                "finder_complete");
            return;
        }
    }

    if (!run.FinderFinishedLogged && total)
    {
        run.FinderFinishedLogged = true;
        // The finder's completion while the run's own full clear is not reached does not end the run; it
        // is a drive fact (the run keeps advancing), and its counts go on the run's `run.end` too.
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "finder_complete").UInt("done", done)
            .UInt("total", total).UInt("excluded", excluded).Emit();
    }

    uint32 const graceMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.CompletionGraceSeconds", BOT_DUNGEON_COMPLETION_GRACE_SECONDS))) * 1000u;
    if (!graceMs || !run.FinderFinishedMs || now - run.FinderFinishedMs < graceMs)
        return;

    EnterEnding(bot, run, now, Trinity::StringFormat(
        "the finder declared the dungeon complete on its last encounter's killing blow and the run kept clearing for {} s "
        "without reaching its own full clear - {} of {} boss encounter(s) done on map {} ({} excluded as event-summoned: {}) "
        "- so the party leaves rather than holding the instance (Bot.Dungeon.CompletionGraceSeconds)",
        graceMs / 1000, done, total, run.MapId, excluded, EventSummonedText(run.MapId)), "finder_complete");
}

std::vector<BotDungeonMgr::EventSummonedBoss> const& BotDungeonMgr::EventSummoned(uint32 mapId) const
{
    static std::vector<EventSummonedBoss> const none;

    std::map<uint32, std::vector<EventSummonedBoss>>::const_iterator const it = _eventSummoned.find(mapId);
    return it == _eventSummoned.end() ? none : it->second;
}

std::string BotDungeonMgr::EventSummonedText(uint32 mapId) const
{
    std::vector<EventSummonedBoss> const& rows = EventSummoned(mapId);
    if (rows.empty())
        return "no row for this map: every boss its instance script knows has a static spawn";

    std::string text;
    for (EventSummonedBoss const& row : rows)
    {
        if (!text.empty())
            text += "; ";
        text += Trinity::StringFormat("{} ({})", row.Entry, row.Source);
    }

    return text;
}

void BotDungeonMgr::LoadEventSummoned()
{
    _eventSummoned.clear();

    QueryResult result = WorldDatabase.Query("SELECT map, entry, source_script FROM instance_event_summoned");
    if (!result)
    {
        BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", 0).UInt("maps", 0).Emit();
        return;
    }

    uint32 rows = 0;
    do
    {
        Field* const fields = result->Fetch();
        uint32 const mapId = fields[0].GetUInt32();
        uint32 const entry = fields[1].GetUInt32();
        std::string const source = fields[2].IsNull() ? std::string() : fields[2].GetString();
        if (!mapId || !entry)
            continue;

        _eventSummoned[mapId].push_back(EventSummonedBoss{ entry, source });
        ++rows;
    } while (result->NextRow());

    BotEvent("Debug", "startup", "event_summoned").By("framework").UInt("rows", rows).UInt("maps", _eventSummoned.size()).Emit();

    for (std::pair<uint32 const, std::vector<EventSummonedBoss>> const& map : _eventSummoned)
        BotEvent("Debug", "startup", "event_summoned_map").By("framework").UInt("map", map.first).UInt("bosses", map.second.size())
            .Str("text", EventSummonedText(map.first)).Emit();
}

void BotDungeonMgr::LoadEntryQuests()
{
    _entryQuests.clear();

    uint32 rows = 0;
    if (QueryResult result = WorldDatabase.Query("SELECT map_id, quest_id, giver_entry FROM bot_instance_entry_quest ORDER BY map_id, quest_id"))
    {
        do
        {
            Field* const fields = result->Fetch();
            EntryQuest row;
            uint32 const mapId = fields[0].GetUInt32();
            row.QuestId = fields[1].GetUInt32();
            row.GiverEntry = fields[2].GetUInt32();
            if (!row.QuestId || !row.GiverEntry)
                continue;
            _entryQuests[mapId].push_back(row);
            ++rows;
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "entry_quests").By("framework").UInt("rows", rows).UInt("maps", _entryQuests.size()).Emit();
}

uint32 BotDungeonMgr::TakeEntryQuestsAtEntrance(Player* member, std::string& missed) const
{
    uint32 rewarded = 0;
    auto const miss = [&](std::string const& text) { missed += (missed.empty() ? "" : ", ") + text; };
    if (!member || !member->IsInWorld())
        return rewarded;

    std::map<uint32, std::vector<EntryQuest>>::const_iterator const rows = _entryQuests.find(member->GetMapId());
    if (rows == _entryQuests.end())
        return rewarded;

    for (EntryQuest const& row : rows->second)
    {
        if (member->IsQuestRewarded(row.QuestId))
            continue;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        if (!quest)
        {
            miss(Trinity::StringFormat("{} no quest template", row.QuestId));
            continue;
        }
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
        {
            miss(Trinity::StringFormat("{} no giver {} within {:.0f} yd", row.QuestId, row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS));
            continue;
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_NONE)
        {
            if (!member->CanTakeQuest(quest, false) || !member->CanAddQuest(quest, false))
            {
                miss(Trinity::StringFormat("{} cannot be taken", row.QuestId));
                continue;
            }
            member->AddQuestAndCheckCompletion(quest, giver);
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_COMPLETE && member->CanRewardQuest(quest, false))
            member->RewardQuest(quest, LootItemType::Item, 0, giver, false);
        if (member->IsQuestRewarded(row.QuestId))
            ++rewarded;
        else
            miss(Trinity::StringFormat("{} status {}", row.QuestId, uint32(member->GetQuestStatus(row.QuestId))));
    }
    return rewarded;
}

Creature* BotDungeonMgr::PendingEntryQuest(Player* member, Run const& run, uint32& outQuest) const
{
    outQuest = 0;
    if (!member || !member->IsInWorld() || !member->IsAlive() || member->GetMapId() != run.MapId)
        return nullptr;

    std::map<uint32, std::vector<EntryQuest>>::const_iterator const rows = _entryQuests.find(run.MapId);
    if (rows == _entryQuests.end())
        return nullptr;

    for (EntryQuest const& row : rows->second)
    {
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_REWARDED || member->IsQuestRewarded(row.QuestId))
            continue;
        if (!sObjectMgr->GetQuestTemplate(row.QuestId))
            continue;
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
            continue;
        outQuest = row.QuestId;
        return giver;
    }
    return nullptr;
}

bool BotDungeonMgr::UpdateEntryQuests(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();

    if (run.Pulls || run.Wipe || run.Ending || run.Entry || _entryQuests.empty() || bot->IsInCombat()
        || run.EntryQuestDone.count(guid))
    {
        run.EntryQuestWalks.erase(guid);
        return false;
    }

    uint32 questId = 0;
    Creature* const giver = PendingEntryQuest(bot, run, questId);
    if (!giver)
    {
        std::map<ObjectGuid, uint32>::iterator const walk = run.EntryQuestWalks.find(guid);
        run.EntryQuestDone.insert(guid);
        if (walk != run.EntryQuestWalks.end())
        {
            RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "done")
                .Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
            run.EntryQuestWalks.erase(walk);
        }
        return false;
    }

    std::map<ObjectGuid, uint32>::iterator walk = run.EntryQuestWalks.find(guid);
    if (walk == run.EntryQuestWalks.end())
    {
        walk = run.EntryQuestWalks.emplace(guid, now ? now : 1).first;
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "walk").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
    }

    if (getMSTimeDiff(walk->second, now) >= BOT_DUNGEON_ENTRY_QUEST_WALK_MS)
    {
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "timeout").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
        run.EntryQuestDone.insert(guid);
        run.EntryQuestWalks.erase(walk);
        return false;
    }

    if (!bot->IsWithinDistInMap(giver, INTERACTION_DISTANCE - 1.0f))
    {
        if (movementOverridden)
            return false;
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_entry_quest"))
                bot->GetMotionMaster()->MovePoint(0, giver->GetPositionX(), giver->GetPositionY(), giver->GetPositionZ());
        return true;
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }

    QuestStatus const before = bot->GetQuestStatus(questId);
    QuestStatus const after = BotQuestMgr::TakeQuestFromGiver(bot, giver, questId);
    if (before == QUEST_STATUS_NONE && after != QUEST_STATUS_NONE)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "accepted").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
    if (after == QUEST_STATUS_REWARDED)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "turned_in").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
    return true;
}

bool BotDungeonMgr::EntryQuestHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pulls || run.Wipe || run.Entry || run.EntryQuestTimedOut || _entryQuests.empty())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    std::string pending;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        uint32 questId = 0;
        if (!member || run.EntryQuestDone.count(member->GetGUID()) || !PendingEntryQuest(member, run, questId))
            continue;
        pending += (pending.empty() ? "" : "; ") + member->GetName();
    }

    if (pending.empty())
        return false;

    if (!run.EntryQuestHoldSinceMs)
        run.EntryQuestHoldSinceMs = now ? now : 1;

    if (getMSTimeDiff(run.EntryQuestHoldSinceMs, now) < BOT_DUNGEON_ENTRY_QUEST_HOLD_MS)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    run.EntryQuestTimedOut = true;
    RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "waited")
        .UInt("seconds", BOT_DUNGEON_ENTRY_QUEST_HOLD_MS / 1000).Str("pending", pending).Emit();
    return false;
}

void BotDungeonMgr::LoadNavLinks(bool reload)
{
    // Build into a fresh table and swap it in: one swap, no
    // window where the table is empty, so a `.bots navlinks reload` can never be
    // observed half-done by a crossing on the same world tick.
    std::map<uint32, std::vector<NavLink>> fresh;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_NAV_LINKS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* const fields = result->Fetch();

            NavLink link;
            link.Id = fields[0].GetUInt32();
            link.MapId = fields[1].GetUInt32();
            link.Ax = fields[2].GetFloat();
            link.Ay = fields[3].GetFloat();
            link.Az = fields[4].GetFloat();
            link.Bx = fields[5].GetFloat();
            link.By = fields[6].GetFloat();
            link.Bz = fields[7].GetFloat();
            link.Radius = fields[8].GetFloat();
            link.Bidirectional = fields[9].GetUInt8() != 0;
            link.Kind = fields[10].IsNull() ? std::string() : fields[10].GetString();
            // Kind `use` names the object to use (gameobject | creature) and, optionally, its gossip option.
            if (!fields[11].IsNull() && !fields[12].IsNull())
            {
                std::string const useType = fields[11].GetString();
                link.UseType = useType == "gameobject" ? 1 : useType == "creature" ? 2 : 0;
                link.UseEntry = fields[12].GetUInt32();
                link.HasGossip = !fields[13].IsNull() && !fields[14].IsNull();
                link.GossipMenu = fields[13].IsNull() ? 0 : fields[13].GetUInt32();
                link.GossipOption = fields[14].IsNull() ? 0 : fields[14].GetUInt32();
            }
            if (link.Kind == "use" && !link.UseType)
                continue;       // a use link that names nothing to use cannot be crossed

            // Map 0 (Eastern Kingdoms) is a map like any other; only a mouth without a radius is skipped.
            if (link.Radius <= 0.0f)
                continue;

            fresh[link.MapId].push_back(std::move(link));
        } while (result->NextRow());
    }

    uint32 count = 0;
    for (std::pair<uint32 const, std::vector<NavLink>> const& map : fresh)
        count += uint32(map.second.size());

    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _navLinks.swap(fresh);
    }

    {
        BotEvent ev("Debug", "startup", "navlinks");
        ev.Str("phase", reload ? "reload" : "startup").UInt("links", count).UInt("maps", _navLinks.size());
        ev.By(reload ? "gm" : "framework");
        ev.Emit();
    }
}

void BotDungeonMgr::LoadDungeonGates(bool reload)
{
    std::map<uint32, std::vector<DungeonGate>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_GATES)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const boss = fields[1].GetUInt32();
            std::string const type = fields[2].GetString();
            GateUse use;
            use.UseType = type == "gameobject" ? 1 : type == "creature" ? 2 : 0;
            use.Entry = fields[3].GetUInt32();
            use.HasGossip = !fields[4].IsNull() && !fields[5].IsNull();
            use.GossipMenu = fields[4].IsNull() ? 0 : fields[4].GetUInt32();
            use.GossipOption = fields[5].IsNull() ? 0 : fields[5].GetUInt32();
            if (!use.UseType || !use.Entry)
                continue;

            std::vector<DungeonGate>& gates = fresh[mapId];
            auto it = std::find_if(gates.begin(), gates.end(), [boss](DungeonGate const& g) { return g.BossEntry == boss; });
            if (it == gates.end())
            {
                DungeonGate gate;
                gate.MapId = mapId;
                gate.BossEntry = boss;
                gate.WsId = fields[6].GetUInt32();
                gate.WsValue = fields[7].GetInt32();
                gates.push_back(std::move(gate));
                it = gates.end() - 1;
            }
            it->Uses.push_back(use);
            ++rows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _gates.swap(fresh);
    }
    BotEvent("Debug", "startup", "dungeon_gates").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
    LoadPullChains(reload);
}

void BotDungeonMgr::LoadPullChains(bool reload)
{
    std::map<uint32, std::map<uint64, uint32>> freshOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_PULL_CHAINS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const chain = fields[1].GetUInt32();
            uint64 const spawn = fields[2].GetUInt64();
            if (!chain || !spawn || !freshOf[mapId].emplace(spawn, chain).second)
                continue;
            fresh[mapId][chain].push_back(spawn);
            ++rows;
        } while (result->NextRow());
    }

    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        _pullChainOf.swap(freshOf);
        _pullChains.swap(fresh);
    }
    BotEvent("Debug", "startup", "pull_chains").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
}

std::vector<BotDungeonMgr::DungeonGate> BotDungeonMgr::CopyDungeonGates(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const it = _gates.find(mapId);
    return it == _gates.end() ? std::vector<DungeonGate>() : it->second;
}

std::vector<uint32> BotDungeonMgr::GetGateMaps() const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::vector<uint32> maps;
    for (auto const& m : _gates)
        maps.push_back(m.first);
    return maps;
}

std::vector<BotDungeonMgr::NavLink> const& BotDungeonMgr::GetNavLinks(uint32 mapId) const
{
    static std::vector<NavLink> const empty;
    std::map<uint32, std::vector<NavLink>>::const_iterator const it = _navLinks.find(mapId);
    return it == _navLinks.end() ? empty : it->second;
}

std::vector<BotDungeonMgr::NavLink> BotDungeonMgr::CopyNavLinks(uint32 mapId) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::map<uint32, std::vector<NavLink>>::const_iterator const it = _navLinks.find(mapId);
    return it == _navLinks.end() ? std::vector<NavLink>() : it->second;
}

std::vector<uint32> BotDungeonMgr::GetNavLinkMaps() const
{
    std::vector<uint32> maps;
    maps.reserve(_navLinks.size());
    for (std::pair<uint32 const, std::vector<NavLink>> const& map : _navLinks)
        maps.push_back(map.first);
    return maps;
}

namespace
{
// A walk's re-issue test: true when no point walk runs (another generator, or its spline ended). A cast or a NOT_MOVE
// state holds the point walk's own generator (PointMovementGenerator waits, INTERRUPTED, and resumes the walk on the
// first update after the hold), so a held walk is not issued again: each new MovePoint replaced it with the same leg.
bool DungeonMoveNeedsIssue(Player* bot)
{
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
        return true;
    if (!bot->movespline->Finalized())
        return false;
    return !(bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting());
}
}

bool BotDungeonMgr::IsCrossing(Player* bot) const
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    return bot && _navHops.find(bot->GetGUID()) != _navHops.end();
}

bool BotDungeonMgr::PlanNavChain(Player* bot, std::vector<NavLink> const& links, float tx, float ty, float tz, NavChainHop& first,
    uint32& hops, std::string& trail)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || links.empty())
        return false;
    uint32 const now = getMSTime();
    NavIslands& cache = _navIslands[bot->GetMapId()];
    if (!cache.BuiltMs || getMSTimeDiff(cache.BuiltMs, now) >= BOT_DUNGEON_NAV_ISLAND_TTL_MS)
    {
        cache.ByPoly.clear();
        cache.Complete.clear();
        cache.BuiltMs = now ? now : 1;
    }

    PathGenerator gen(bot);
    // The island of a point: its polygon's, flooded the first time a polygon off every known island is asked for.
    // A flood that reaches a known island's polygon (a flood bounded by an unloaded tile, now loaded) takes that
    // island's polygons over.
    auto islandOf = [&](float x, float y, float z) -> int32
    {
        uint64 const poly = gen.PolyOf(G3D::Vector3(x, y, z));
        if (!poly)
            return -1;
        if (auto const it = cache.ByPoly.find(poly); it != cache.ByPoly.end())
            return int32(it->second);
        PathGenerator::IslandFlood const flood = gen.FloodIsland(G3D::Vector3(x, y, z), BOT_DUNGEON_NAV_ISLAND_POLYS);
        if (!flood.Ran)
            return -1;
        uint32 const idx = uint32(cache.Complete.size());
        cache.Complete.push_back(flood.Complete);
        for (uint64 const p : flood.Polys)
            cache.ByPoly[p] = idx;
        cache.ByPoly[poly] = idx;
        return int32(idx);
    };

    int32 const start = islandOf(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    int32 const goal = islandOf(tx, ty, tz);
    if (start < 0 || goal < 0 || start == goal)
        return false;

    // Every crossing direction whose two mouths lie on two known islands.
    struct Dir
    {
        NavLink const* Link;
        G3D::Vector3 N, F;
        int32 Ni, Fi;
    };
    std::vector<Dir> dirs;
    for (NavLink const& link : links)
    {
        auto add = [&](G3D::Vector3 const& n, G3D::Vector3 const& f)
        {
            int32 const ni = islandOf(n.x, n.y, n.z);
            int32 const fi = islandOf(f.x, f.y, f.z);
            if (ni >= 0 && fi >= 0 && ni != fi)
                dirs.push_back({ &link, n, f, ni, fi });
        };
        add(G3D::Vector3(link.Ax, link.Ay, link.Az), G3D::Vector3(link.Bx, link.By, link.Bz));
        if (link.Bidirectional && link.Kind != "drop")
            add(G3D::Vector3(link.Bx, link.By, link.Bz), G3D::Vector3(link.Ax, link.Ay, link.Az));
    }
    if (dirs.empty())
        return false;

    // Shortest chain over the crossings (a handful per map): dist[d] is the straight-leg length from the bot to
    // crossing d's far mouth.
    std::map<uint32, uint32> const& cooldowns = _navLinkCooldown[bot->GetGUID()];
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const to(tx, ty, tz);
    std::vector<float> dist(dirs.size(), std::numeric_limits<float>::max());
    std::vector<int32> parent(dirs.size(), -1);
    std::vector<bool> done(dirs.size(), false);
    for (std::size_t i = 0; i < dirs.size(); ++i)
    {
        if (dirs[i].Ni != start)
            continue;
        if (auto const cd = cooldowns.find(dirs[i].Link->Id); cd != cooldowns.end() && now < cd->second)
            continue;
        dist[i] = (dirs[i].N - from).length() + (dirs[i].F - dirs[i].N).length();
    }
    int32 best = -1;
    float bestTotal = std::numeric_limits<float>::max();
    for (;;)
    {
        int32 u = -1;
        for (std::size_t i = 0; i < dirs.size(); ++i)
            if (!done[i] && dist[i] < std::numeric_limits<float>::max() && (u < 0 || dist[i] < dist[u]))
                u = int32(i);
        if (u < 0)
            break;
        done[u] = true;
        if (dirs[u].Fi == goal)
        {
            float const total = dist[u] + (to - dirs[u].F).length();
            if (total < bestTotal)
            {
                bestTotal = total;
                best = u;
            }
            continue;
        }
        for (std::size_t v = 0; v < dirs.size(); ++v)
        {
            if (done[v] || dirs[v].Ni != dirs[u].Fi || dirs[v].Fi == start)
                continue;
            float const d = dist[u] + (dirs[v].N - dirs[u].F).length() + (dirs[v].F - dirs[v].N).length();
            if (d < dist[v])
            {
                dist[v] = d;
                parent[v] = u;
            }
        }
    }
    if (best < 0)
        return false;

    std::vector<int32> chain;
    for (int32 c = best; c >= 0; c = parent[c])
        chain.push_back(c);
    std::reverse(chain.begin(), chain.end());
    Dir const& d0 = dirs[chain.front()];
    first.Link = d0.Link;
    first.Nx = d0.N.x; first.Ny = d0.N.y; first.Nz = d0.N.z;
    first.Fx = d0.F.x; first.Fy = d0.F.y; first.Fz = d0.F.z;
    hops = uint32(chain.size());
    trail.clear();
    for (int32 c : chain)
        trail += Trinity::StringFormat("{}{}", trail.empty() ? "" : ">", dirs[c].Link->Id);
    trail += Trinity::StringFormat(" islands:{}>{} len:{:.0f}", start, goal, bestTotal);
    return true;
}

bool BotDungeonMgr::TryNavLinkApproach(Player* bot, float tx, float ty, float tz, char const* reason, ObjectGuid targetGuid)
{
    // Lock order controller -> nav: the bot's run (and its controller's lock) first.
    BotRunRef const runRef = bot ? BotRunRef::OfBot(bot->GetGUID()) : BotRunRef();
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    if (!sConfigMgr->GetBoolDefault("Bot.Travel.NavLink.Enabled", true))
        return false;
    if (_navHops.find(bot->GetGUID()) != _navHops.end())
        return false;
    if (!runRef.Member())
        return false;

    std::map<uint32, std::vector<NavLink>>::const_iterator const map = _navLinks.find(bot->GetMapId());
    if (map == _navLinks.end() || map->second.empty())
        return false;

    uint32 const now = getMSTime();
    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    float const bz = bot->GetPositionZ();
    auto gap = [](G3D::Vector3 const& end, float x, float y, float z)
    {
        return std::sqrt((end.x - x) * (end.x - x) + (end.y - y) * (end.y - y) + (end.z - z) * (end.z - z));
    };

    // An approach held for this target: walk on to the near mouth until the bot stands in it (TryNavLinkCross,
    // asked first at every emit site, takes the link there) or the approach's time is up.
    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end())
    {
        NavApproach const& a = held->second;
        // The point in 2D: the walk's floor read (GuideStepZ) of one guide point can change with where the bot stands.
        // The walk to a `use` link's mouth is held while the target moves (a follower's anchor stands on the far
        // side and walks on): the mouth is where the bot must go either way.
        // A chain approach is held for the walk's own callers; a chase ends it (the fight's target is another walk).
        bool approachUse = a.Chain && targetGuid.IsEmpty() && !(reason && std::string(reason) == "chase");
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                approachUse = approachUse || l.UseType != 0;
        // A chase approach is held for its creature wherever it moves; another creature or another caller ends it.
        bool const chaseSame = !a.TargetGuid.IsEmpty() && a.TargetGuid == targetGuid;
        bool const chaseChanged = !approachUse && a.TargetGuid != targetGuid;
        bool const sameTarget = !chaseChanged && (approachUse || chaseSame || (std::fabs(a.Tx - tx) <= BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS
            && std::fabs(a.Ty - ty) <= BOT_DUNGEON_NAV_APPROACH_TARGET_YARDS));
        float const toMouth = bot->GetExactDist(a.Nx, a.Ny, a.Nz);
        // A held `use` approach is checked again every BOT_DUNGEON_NAV_APPROACH_PROBE_MS and released when the
        // link stopped being the way: the bot's own path now reaches the target (or stops within
        // BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS of it), the far mouth is no nearer the target than the bot, or the bot's z
        // moved more than BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD from where the approach began (a fall off the dream
        // wing ledge into the hub beside its anchor kept the snow pyre's approach for 360 s).
        if (sameTarget && (a.Use || a.Chain) && toMouth > a.Radius)
        {
            char const* release = nullptr;
            // A fall or a knockback: more than BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD of z within about a second (a walk
            // cannot climb or descend that fast; the dream wing's route to the snow pyre descends 57 yd over 600 and a
            // drift from the start z released every long approach of round 4 every few seconds).
            if (!a.ZMs || getMSTimeDiff(a.ZMs, now) >= BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_MS)
            {
                if (a.ZMs && std::fabs(bz - a.LastZ) > BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_YD)
                    release = "z_change";
                held->second.LastZ = bz;
                held->second.ZMs = now ? now : 1;
            }
            else if (!a.CheckMs || getMSTimeDiff(a.CheckMs, now) >= BOT_DUNGEON_NAV_APPROACH_PROBE_MS)
            {
                held->second.CheckMs = now ? now : 1;
                float const botGap = std::sqrt((bx - tx) * (bx - tx) + (by - ty) * (by - ty) + (bz - tz) * (bz - tz));
                float const farGap = std::sqrt((a.Fx - tx) * (a.Fx - tx) + (a.Fy - ty) * (a.Fy - ty) + (a.Fz - tz) * (a.Fz - tz));
                PathGenerator own(bot);
                bool const built = own.CalculatePath(bx, by, bz, tx, ty, tz);
                PathType const ownType = own.GetPathType();
                if (built && ownType == PATHFIND_NORMAL)
                    release = "own_path_normal";
                else if (!(ownType & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY)) && !(ownType & PATHFIND_INCOMPLETE && own.GetPolyLength() <= 1)
                    && gap(own.GetActualEndPosition(), tx, ty, tz) <= BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS)
                    release = "own_path_short";
                else if (!a.Chain && farGap >= botGap)
                    release = "far_no_nearer";
            }
            if (release)
            {
                BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                    .Str("result", "released").Str("why", release).Str("reason", reason ? reason : "").Real("to_mouth", toMouth)
                    .Real("start_z", a.StartZ).Real("target_x", tx).Real("target_y", ty).Real("target_z", tz).Emit();
                _navApproach.erase(held);
                return false;
            }
        }
        // A walk to the mouth that gains no ground (the steer refuses every leg from a ledge off the navmesh) is given
        // up after BOT_DUNGEON_NAV_APPROACH_STUCK_MS: the link is left for BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS and the
        // follow layer's stall and cut recovery take the bot.
        bool linkUse = false;
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                linkUse = l.UseType != 0;
        if (sameTarget && toMouth > a.Radius && !linkUse)
        {
            if (!a.MouthGainMs || toMouth < a.BestMouthYd - BOT_DUNGEON_NAV_APPROACH_STUCK_GAIN_YD)
            {
                held->second.BestMouthYd = toMouth;
                held->second.MouthGainMs = now ? now : 1;
            }
            else if (getMSTimeDiff(a.MouthGainMs, now) >= BOT_DUNGEON_NAV_APPROACH_STUCK_MS)
            {
                BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                    .Str("result", "released").Str("why", "no_progress").Str("reason", reason ? reason : "").Real("to_mouth", toMouth)
                    .UInt("stuck_ms", getMSTimeDiff(a.MouthGainMs, now)).Real("x", bx).Real("y", by).Real("z", bz).Emit();
                _navLinkCooldown[bot->GetGUID()][a.LinkId] = now + BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS;
                _navApproach.erase(held);
                return false;
            }
        }
        if (sameTarget && now < a.UntilMs && toMouth > a.Radius)
        {
            if (DungeonMoveNeedsIssue(bot))
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_approach"))
                    BotSteer::MoveTo(bot, a.Px, a.Py, a.Pz, "dungeon_navlink_approach");
            return true;
        }
        {
            BotEvent endRow("Travel", "navlink", "approach");
            endRow.Bot(bot).Str("via", "dungeon").UInt("link", a.LinkId)
                .Str("result", toMouth <= a.Radius ? "in_mouth" : !sameTarget ? "target_changed" : "timed_out")
                .Str("reason", reason ? reason : "").Real("to_mouth", toMouth);
            if (!a.TargetGuid.IsEmpty())
                endRow.UInt("target_guid", a.TargetGuid.GetCounter())
                    .Real("target_moved", std::sqrt((a.Tx - tx) * (a.Tx - tx) + (a.Ty - ty) * (a.Ty - ty)));
            endRow.Emit();
        }
        // A link reached or given up on is not approached again within the crossing's cooldown.
        uint32 const cooldownMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Travel.NavLink.CooldownSeconds", 15))) * 1000;
        bool useLink = false;
        for (NavLink const& l : map->second)
            if (l.Id == a.LinkId)
                useLink = l.UseType != 0;
        // A changed target leaves the link open and is probed at once; so does a chain approach whose time ran
        // out (a fight on a long walk across the venom hall), which plans again from where the bot stands.
        if (chaseChanged || a.Chain)
            _navApproachProbeMs.erase(bot->GetGUID());
        else if (toMouth > a.Radius && !useLink)
            _navLinkCooldown[bot->GetGUID()][a.LinkId] = now + cooldownMs;
        _navApproach.erase(held);
        return false;
    }

    uint32& probeMs = _navApproachProbeMs[bot->GetGUID()];
    if (probeMs && getMSTimeDiff(probeMs, now) < BOT_DUNGEON_NAV_APPROACH_PROBE_MS)
        return false;
    probeMs = now ? now : 1;

    // The bot's own walk: one that reaches the target, or stops within a few yards of it, needs no link; nor does a
    // corridor cut at PathGenerator's polygon cap (its end is only the first stretch of a long walk).
    PathGenerator own(bot);
    bool const built = own.CalculatePath(bx, by, bz, tx, ty, tz);
    PathType const ownType = own.GetPathType();
    if (built && ownType == PATHFIND_NORMAL)
        return false;
    // A corridor cut at the polygon cap is only the first stretch of a long walk, so it does not say the
    // walk is short - but a `use` link (an object the party uses to travel, the Den's snow Ethereal Pyre back to the
    // hub) may still be the way: the long walk around it is what the followers took instead. Such a walk is measured by the bot's straight-line gap to the target and only
    // `use` links are considered; the far-side check below still has to put the far mouth nearer the target.
    bool const capped = (ownType & PATHFIND_INCOMPLETE) && own.GetPolyLength() >= MAX_PATH_LENGTH;
    float ownGap = (capped || !built || (ownType & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY)))
        ? bot->GetExactDist(tx, ty, tz) : gap(own.GetActualEndPosition(), tx, ty, tz);
    // A walk that never leaves the bot's own polygon (the Den's entrance landing: the target is on another
    // island, the path is the one polygon) ends at the target in GetActualEndPosition; the bot's own gap to the target is
    // what the walk left.
    if ((ownType & PATHFIND_INCOMPLETE) && own.GetPolyLength() <= 1)
        ownGap = bot->GetExactDist(tx, ty, tz);
    if (ownGap <= BOT_DUNGEON_NAV_APPROACH_SHORT_YARDS)
        return false;

    std::map<uint32, uint32> const& cooldowns = _navLinkCooldown[bot->GetGUID()];

    // A target on another navmesh island is reached over the chain of links that joins the two islands, whatever
    // the straight-line gain of its first crossing: Mor'zahi's Tomb floor to Sszorak crosses the west bridge into the
    // venom hall and the causeway, while the east bridge's far side walks the navmesh toward the target and ends in the
    // entrance corridor. A chase keeps the near-mouth rule below.
    NavChainHop chainHop;
    uint32 chainHops = 0;
    std::string chainTrail;
    bool const chainAsk = targetGuid.IsEmpty() && !(reason && std::string(reason) == "chase");
    bool const chained = chainAsk && PlanNavChain(bot, map->second, tx, ty, tz, chainHop, chainHops, chainTrail);

    NavLink const* best = nullptr;
    bool bestLong = false;
    std::string useRefusal;   // Why the last `use` link considered was refused (the `stalled` ask's row)
    float bestFarGap = 0.0f, bestWalk = 0.0f;
    float nX = 0.0f, nY = 0.0f, nZ = 0.0f, fX = 0.0f, fY = 0.0f, fZ = 0.0f;
    uint32 considered = 0;

    auto consider = [&](NavLink const& link, float nx, float ny, float nz, float ox, float oy, float oz)
    {
        float const toNear = bot->GetExactDist(nx, ny, nz);
        // In the mouth the crossing decides; past the reach, the mouth serves another part of the map.
        if (toNear <= link.Radius || toNear > (link.UseType ? BOT_DUNGEON_NAV_USE_APPROACH_YARDS : BOT_DUNGEON_NAV_APPROACH_YARDS))
            return;
        // Past the polygon cap only a `use` link is a way (above), and only one whose far mouth itself
        // stands nearer the target than the bot does: a long walk that passes a use mouth whose far side merely
        // paths somewhere toward the target does not take it.
        if (capped && (!link.UseType
            || std::sqrt((ox - tx) * (ox - tx) + (oy - ty) * (oy - ty) + (oz - tz) * (oz - tz)) >= ownGap - BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS))
            return;
        if (auto const cd = cooldowns.find(link.Id); cd != cooldowns.end() && now < cd->second)
            return;
        ++considered;

        // The far side must end nearer the target than the bot's own walk does.
        PathGenerator farSide(bot);
        farSide.CalculatePath(ox, oy, oz, tx, ty, tz);
        if (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START | PATHFIND_NOT_USING_PATH))
            return;
        float const farGap = gap(farSide.GetActualEndPosition(), tx, ty, tz);
        if (farGap >= ownGap - BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS || (best && farGap >= bestFarGap))
        {
            if (link.UseType)
                useRefusal = Trinity::StringFormat("link{}:far_gap:{:.0f}>=own_gap:{:.0f}", link.Id, farGap, ownGap);
            return;
        }

        // The walk to the near mouth: a NORMAL path on the bot's own part of the mesh, ending in the mouth.
        // For a `use` link, a corridor cut at the polygon cap (a walk longer than MAX_PATH_LENGTH polygons: the
        // Den's dream wing to the snow pyre) is the first stretch of the long walk to the mouth when the wider corridor
        // search reaches the mouth's polygon from the bot; the walk is then BotSteer's far leg (`capped_path`), leg after leg.
        PathGenerator toMouth(bot);
        toMouth.CalculatePath(bx, by, bz, nx, ny, nz);
        bool longWalk = false;
        if (toMouth.GetPathType() != PATHFIND_NORMAL || gap(toMouth.GetActualEndPosition(), nx, ny, nz) > link.Radius)
        {
            // Any INCOMPLETE answer: the production query's 1024-node search also runs out short of the cap and answers the
            // explored polygon nearest the mouth (the dream wing ledge's own polygon, anchor_path_polys 1).
            PathType const mouthType = toMouth.GetPathType();
            if (!link.UseType || !(mouthType & PATHFIND_INCOMPLETE) || (mouthType & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
            {
                if (link.UseType)
                    useRefusal = Trinity::StringFormat("link{}:to_mouth_type:{}", link.Id, uint32(mouthType));
                return;
            }
            PathGenerator::LongPathResult const r = toMouth.SearchLongPath(G3D::Vector3(bx, by, bz), G3D::Vector3(nx, ny, nz),
                BOT_DUNGEON_NAV_LONG_SEARCH_NODES, BOT_DUNGEON_NAV_LONG_SEARCH_POLYS);
            if (!r.Reached)
            {
                useRefusal = Trinity::StringFormat("link{}:long_search_unreached:searched={}", link.Id, r.Searched);
                return;
            }
            longWalk = true;
        }

        best = &link;
        bestLong = longWalk;
        bestFarGap = farGap;
        bestWalk = toNear;
        nX = nx; nY = ny; nZ = nz;
        fX = ox; fY = oy; fZ = oz;
    };
    if (chained)
    {
        // The walk to the chain's near mouth: on the bot's own island, so a path that does not end in the mouth is
        // a walk cut at the polygon cap, walked leg after leg when the wider corridor search reaches the mouth.
        PathGenerator toMouth(bot);
        toMouth.CalculatePath(bx, by, bz, chainHop.Nx, chainHop.Ny, chainHop.Nz);
        bool reached = toMouth.GetPathType() == PATHFIND_NORMAL
            && gap(toMouth.GetActualEndPosition(), chainHop.Nx, chainHop.Ny, chainHop.Nz) <= chainHop.Link->Radius;
        bool longWalk = false;
        if (!reached)
        {
            PathGenerator::LongPathResult const r = toMouth.SearchLongPath(G3D::Vector3(bx, by, bz),
                G3D::Vector3(chainHop.Nx, chainHop.Ny, chainHop.Nz), BOT_DUNGEON_NAV_LONG_SEARCH_NODES, BOT_DUNGEON_NAV_LONG_SEARCH_POLYS);
            reached = r.Reached;
            longWalk = r.Reached;
        }
        if (reached)
        {
            best = chainHop.Link;
            bestLong = longWalk;
            bestFarGap = gap(G3D::Vector3(chainHop.Fx, chainHop.Fy, chainHop.Fz), tx, ty, tz);
            bestWalk = bot->GetExactDist(chainHop.Nx, chainHop.Ny, chainHop.Nz);
            nX = chainHop.Nx; nY = chainHop.Ny; nZ = chainHop.Nz;
            fX = chainHop.Fx; fY = chainHop.Fy; fZ = chainHop.Fz;
        }
        else
            useRefusal = Trinity::StringFormat("chain:{}:near_mouth_unreached", chainTrail);
    }
    if (!best)
        for (NavLink const& link : map->second)
        {
            consider(link, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz);
            if (link.Bidirectional && link.Kind != "drop")
                consider(link, link.Bx, link.By, link.Bz, link.Ax, link.Ay, link.Az);
        }

    if (!best)
    {
        if (reason && std::string(reason) == "stalled")
            BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").Str("result", "none").Str("reason", reason)
                .UInt("own_path_type", uint32(ownType)).Real("own_gap", ownGap).UInt("mouths", considered).Str("use_refusal", useRefusal)
                .Real("target_x", tx).Real("target_y", ty).Real("target_z", tz).Emit();
        return false;
    }

    NavApproach approach;
    approach.LinkId = best->Id;
    approach.Tx = tx;
    approach.Ty = ty;
    approach.Tz = tz;
    approach.TargetGuid = targetGuid;
    approach.Nx = nX;
    approach.Ny = nY;
    approach.Nz = nZ;
    approach.Radius = best->Radius;
    approach.Fx = fX;
    approach.Fy = fY;
    approach.Fz = fZ;
    approach.StartZ = bz;
    approach.LastZ = bz;
    approach.ZMs = now ? now : 1;
    approach.CheckMs = now ? now : 1;
    approach.Use = best->UseType != 0;
    approach.Chain = chained && best == chainHop.Link;
    approach.UntilMs = now + (bestLong ? BOT_DUNGEON_NAV_USE_LONG_APPROACH_MS
        : best->UseType ? BOT_DUNGEON_NAV_USE_APPROACH_MS : approach.Chain ? BOT_DUNGEON_NAV_CHAIN_APPROACH_MS : BOT_DUNGEON_NAV_APPROACH_MS);
    // Every member walks to a point of its own inside the mouth, not the mouth coordinate (the Den's pyre
    // mouths: 244 of 316 out-of-combat stacks under 0.1 yd were members who all walked to one mouth point). A random
    // bearing and offset within half the radius (at most BOT_DUNGEON_NAV_APPROACH_SPREAD_YD), on the navmesh along a
    // straight walk from the mouth, away from the other members and their spots; the mouth itself when none passes.
    approach.Px = nX;
    approach.Py = nY;
    approach.Pz = nZ;
    {
        float const reach = std::min(BOT_DUNGEON_NAV_APPROACH_SPREAD_YD, best->Radius * 0.5f);
        for (uint32 draw = 0; draw < 8 && reach > 0.5f; ++draw)
        {
            float const a = frand(0.0f, float(2.0 * M_PI));
            float const r = frand(0.5f, reach);
            float px = nX + std::cos(a) * r, py = nY + std::sin(a) * r, pz = nZ;
            bool hit = false;
            if (!BotSteer::MeshRay(bot->GetMap(), bot->GetPhaseShift(), nX, nY, nZ, px, py, pz, hit) || hit
                || std::fabs(pz - nZ) > 2.0f || BotAI::SpotCrowded(bot, px, py, 0.5f))
                continue;
            approach.Px = px;
            approach.Py = py;
            approach.Pz = pz;
            break;
        }
        if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
            ai->ClaimSpot(approach.Px, approach.Py);
    }
    _navApproach[bot->GetGUID()] = approach;

    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", best->Id).Str("kind", best->Kind)
        .Str("result", "walking").Str("reason", reason ? reason : "")
        .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
        .Real("near_x", nX).Real("near_y", nY).Real("near_z", nZ)
        .Real("far_x", fX).Real("far_y", fY).Real("far_z", fZ)
        .Real("target_x", tx).Real("target_y", ty).Real("target_z", tz)
        .UInt("own_path_type", uint32(ownType)).Real("own_gap", ownGap).Real("far_gap", bestFarGap)
        .Real("to_mouth", bestWalk).UInt("mouths", considered).Bool("long_walk", bestLong)
        .Str("chain", approach.Chain ? chainTrail : std::string()).UInt("chain_hops", approach.Chain ? chainHops : 0u)
        .Real("point_x", approach.Px).Real("point_y", approach.Py).Real("point_z", approach.Pz).Emit();

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_approach"))
        BotSteer::MoveTo(bot, approach.Px, approach.Py, approach.Pz, "dungeon_navlink_approach");
    return true;
}

bool BotDungeonMgr::TryNavLinkCross(Player* bot, float tx, float ty, float tz, char const* reason)
{
    // Lock order controller -> nav (BotAI calls this outside UpdateBot too).
    BotRunRef const runRef = bot ? BotRunRef::OfBot(bot->GetGUID()) : BotRunRef();
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    // Config-gated (`Bot.Travel.NavLink.Enabled`): the key's off arm is the
    // control, every probe is skipped and the march behaves exactly as it did
    // without nav links.
    if (!sConfigMgr->GetBoolDefault("Bot.Travel.NavLink.Enabled", true))
        return false;

    // One hop at a time.
    if (_navHops.find(bot->GetGUID()) != _navHops.end())
        return false;

    // Links are the run's business: no run, no crossing (there is no march left
    // to hand the far mouth back to).
    if (!runRef.Member())
        return false;

    std::map<uint32, std::vector<NavLink>>::const_iterator const map = _navLinks.find(bot->GetMapId());
    if (map == _navLinks.end() || map->second.empty())
        return false;

    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    float const bz = bot->GetPositionZ();

    uint32 const now = getMSTime();
    uint32 const cooldownMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Travel.NavLink.CooldownSeconds", 15))) * 1000;
    std::map<uint32, uint32>& cooldowns = _navLinkCooldown[bot->GetGUID()];

    // The mouths the bot stands in right now, its cooldown clear. A mouth is the
    // near end A always, and B only when the link is bidirectional; the hop goes
    // to the *other* end. The pathfinder answer is the same whichever mouth
    // matched, so this pass only selects and the path is asked once below.
    NavLink const* chosen = nullptr;
    float farX = 0.0f, farY = 0.0f, farZ = 0.0f;
    float nearX = 0.0f, nearY = 0.0f, nearZ = 0.0f;

    // `swim` mouths overlap (they cover a pool's bed between them): of those the bot stands in, the nearest is taken.
    float chosenDistSq = 0.0f;
    auto inMouth = [&](NavLink const& link, float nx, float ny, float nz, float ox, float oy, float oz)
    {
        if (chosen && !(chosen->Kind == "swim" && link.Kind == "swim"))
            return;
        // A swim mouth holds a bot that has sunk below the shore (on the bed or on its way down), never one that
        // wades at the surface or stands on the shore.
        if (link.Kind == "swim" && bz > oz - BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD)
            return;
        float const dx = bx - nx, dy = by - ny, dz = bz - nz;
        float const distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > link.Radius * link.Radius || (chosen && distSq >= chosenDistSq))
            return;
        std::map<uint32, uint32>::const_iterator const cd = cooldowns.find(link.Id);
        if (cd != cooldowns.end() && now < cd->second)
            return;
        chosen = &link;
        chosenDistSq = distSq;
        farX = ox; farY = oy; farZ = oz;
        nearX = nx; nearY = ny; nearZ = nz;
    };

    for (NavLink const& link : map->second)
    {
        inMouth(link, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz);
        if (link.Bidirectional)
            inMouth(link, link.Bx, link.By, link.Bz, link.Ax, link.Ay, link.Az);
        if (chosen && chosen->Kind != "swim")
            break;
    }

    if (!chosen)
        return false;

    // A member does not use a `use` link while its run's tank stands in that link's near mouth: the tank's
    // use_link hold decides the hop and the members follow it across (FollowUseLink). A member that reached the mouth
    // while the tank held there took the snow Ethereal Pyre toward the guide's next point (the stall probe), then the
    // hub pyre back toward the tank, and fought in the dream alone (staged round 2, instance 2).
    if (chosen->UseType)
    {
        if (runRef && runRef->Tank != bot->GetGUID())
            if (Player* const tank = ObjectAccessor::FindConnectedPlayer(runRef->Tank))
                if (tank->IsInWorld() && tank->IsAlive() && tank->GetMap() == bot->GetMap()
                    && tank->GetExactDist(nearX, nearY, nearZ) <= chosen->Radius + BOT_DUNGEON_USE_TANK_MOUTH_SLACK_YD)
                    return false;
    }

    // The re-probe cadence: the march reaches its emit sites every tick, and a
    // path is not free, so a bot that is *in* a mouth asks at most once a second.
    uint32& probeMs = _navProbeMs[bot->GetGUID()];
    if (probeMs && getMSTimeDiff(probeMs, now) < BOT_DUNGEON_NAV_REPROBE_MS)
        return false;
    probeMs = now ? now : 1;

    PathGenerator path(bot);
    bool const reachable = path.CalculatePath(bx, by, bz, tx, ty, tz);
    PathType const type = path.GetPathType();

    // NOPATH (and BLANK / FARFROMPOLY) commits outright; INCOMPLETE commits only
    // when the truncated path makes no net progress toward the target (the
    // reference's own rule); NORMAL never commits.
    bool commit = false;
    // A target on another navmesh island: the chain of links that joins the two islands (PlanNavChain) decides. The
    // link is taken when it is the chain's first crossing and its near mouth is the one the bot stands in, and never
    // otherwise: a bot that has just crossed the west bridge from Mor'zahi's Tomb floor stands in the bridge's far mouth,
    // its walk toward Sszorak ends no nearer, and the rules below would take the bridge back.
    std::string chainTrail;
    bool chainDecides = false;
    // Every swim link of a pool leads to its shore: the nearest mouth is the way out, whatever chain the islands make.
    if (type != PATHFIND_NORMAL && !(reason && std::string(reason) == "chase") && chosen->Kind != "swim")
    {
        NavChainHop hop;
        uint32 hops = 0;
        if (PlanNavChain(bot, map->second, tx, ty, tz, hop, hops, chainTrail))
        {
            chainDecides = true;
            commit = hop.Link == chosen && std::fabs(hop.Nx - nearX) < 0.01f && std::fabs(hop.Ny - nearY) < 0.01f
                && std::fabs(hop.Nz - nearZ) < 0.01f;
        }
        if (!commit)
            chainTrail.clear();
    }
    if (!chainDecides && (!reachable || (type & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_FARFROMPOLY))))
    {
        commit = true;
        // A `use` link is not a free hop: with no path from here, the bot uses it only when the far mouth gets it
        // nearer the target than it stands (a NOPATH from the far side means no).
        if (chosen->UseType)
        {
            PathGenerator farSide(bot);
            farSide.CalculatePath(farX, farY, farZ, tx, ty, tz);
            G3D::Vector3 const& sideEnd = farSide.GetActualEndPosition();
            float const gx = sideEnd.x - tx, gy = sideEnd.y - ty, gz = sideEnd.z - tz;
            float const farGap = (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_FARFROMPOLY | PATHFIND_FARFROMPOLY_START))
                ? std::numeric_limits<float>::max() : std::sqrt(gx * gx + gy * gy + gz * gz);
            float const sx = bx - tx, sy = by - ty, sz = bz - tz;
            commit = farGap < std::sqrt(sx * sx + sy * sy + sz * sz) - 1.0f;
        }
    }
    else if (!chainDecides && (type & PATHFIND_INCOMPLETE))
    {
        G3D::Vector3 const& end = path.GetActualEndPosition();
        float const sx = bx - tx, sy = by - ty, sz = bz - tz;
        float const ex = end.x - tx, ey = end.y - ty, ez = end.z - tz;
        float const startDist = std::sqrt(sx * sx + sy * sy + sz * sz);
        float const endDist = std::sqrt(ex * ex + ey * ey + ez * ez);
        commit = endDist >= startDist - 1.0f;

        // A bot in a mouth whose navmesh walk to the far mouth stops short of it stands where the mesh does
        // not cross (Shadowfang Keep's loft ramp: the default navmesh splits the ramp, and the walk from the loft mouth to
        // the hallway mouth is INCOMPLETE). Its INCOMPLETE path toward the target can still end nearer the target (a
        // corridor elsewhere, cut about 10 yd on), which the rule above reads as progress, so the link was never taken.
        // The link is taken when the far side's walk to the target ends nearer the target than the bot's own path does.
        if (!commit)
        {
            PathGenerator toFar(bot);
            toFar.CalculatePath(bx, by, bz, farX, farY, farZ);
            G3D::Vector3 const& farEnd = toFar.GetActualEndPosition();
            float const fdx = farEnd.x - farX, fdy = farEnd.y - farY, fdz = farEnd.z - farZ;
            bool const meshCrosses = toFar.GetPathType() == PATHFIND_NORMAL
                && std::sqrt(fdx * fdx + fdy * fdy + fdz * fdz) <= chosen->Radius;
            if (!meshCrosses)
            {
                PathGenerator farSide(bot);
                farSide.CalculatePath(farX, farY, farZ, tx, ty, tz);
                G3D::Vector3 const& sideEnd = farSide.GetActualEndPosition();
                float const gx = sideEnd.x - tx, gy = sideEnd.y - ty, gz = sideEnd.z - tz;
                float const farGap = (farSide.GetPathType() & (PATHFIND_NOPATH | PATHFIND_FARFROMPOLY_START))
                    ? std::numeric_limits<float>::max() : std::sqrt(gx * gx + gy * gy + gz * gz);
                commit = farGap < endDist - 1.0f;
            }
        }
    }

    // A bot sunk below the shore in a swim mouth leaves the pool whatever its target's path says: the navmesh snaps a
    // target above the pool (a boss wading at the surface) onto the bed below it, and that walk is no way out.
    if (chosen->Kind == "swim")
        commit = true;

    if (!commit)
        return false;

    // The run's anchor does not start a `use` link's hop (the Den's hub and snow Ethereal Pyres) ahead of
    // its party: in the near mouth it stands until every living bot member passes the walk's question (within
    // `Bot.Dungeon.PartyGatherRadius`, none mid-hop), with the gather hold's bound and rows (hold = use_link). A party
    // left behind in a fight's last seconds crossed after it or not at all. The
    // probe cadence is not spent while it holds, so the hop goes the tick the party has closed up.
    if (chosen->UseType)
    {
        if (runRef && runRef->Tank == bot->GetGUID()
            && GatherHold(bot, *runRef, runRef->LinkGather, now, /*beforeWalk=*/true, "use_link",
                /*movementOverridden=*/false) == PartyHoldDecision::Hold)
        {
            probeMs = 0;
            return true;
        }
    }

    // A `walk` link is a walk (a ramp, stairs): from where the bot stands in the mouth to the near mouth on
    // its own floor, then along the link to the far mouth, judged by the client's ground rules like any walked leg. The
    // jump line straight from the bot to the far mouth ran into the loft floor before the ramp's lip (a bot 3 yd behind
    // the near mouth on the level loft: the line's knee height falls below the floor within 1.5 yd, knee_hit).
    // A `drop` hop also walks to its near mouth first: the mouth is the edge, and the straight line from a bot standing
    // a few yards back on the ledge dives into a steep slope's face before the edge.
    bool const walkLink = chosen->Kind == "walk";
    bool const dropLink = chosen->Kind == "drop";
    // A `swim` link leaves a pool the way a swimmer does: it rises from wherever the bot stands on the bed to the
    // surface above the near mouth (the near mouth's x/y at the far mouth's height), then crosses to the far mouth on
    // the shore. The near mouth lies on the bed; its rise point is the first leg.
    bool const swimLink = chosen->Kind == "swim";
    if (swimLink && chosen->UseType == 0)
        nearZ = farZ;
    bool const viaMouth = chosen->UseType == 0 && (((walkLink || dropLink) && std::hypot(bx - nearX, by - nearY) > 0.5f)
        || swimLink);

    // A jump hop (a link neither `walk` nor `drop`) is a straight spline: its line must clear geometry at knee and head
    // height (BotWalkValidator, Jump). A refused link is not launched, and is not taken or approached by this bot again
    // for BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS.
    // A `drop` hop walks to the edge and falls off it: it is judged as a walk that drops on purpose (DeliberateDrop: the
    // ground rules and the rays of every walked step, a fall allowed), the way dev-tools/nav-links validates the link.
    // Judged as one straight jump line, its knee ray hits the lip of the edge within half a yard of the near mouth (every
    // drop link of the Soulcoil Well's outer ledge: knee_hit from its own mouth), so the link was never crossed and the
    // approach walked the follower from mouth to mouth.
    {
        BotWalkValidator::Mode const walkMode = BotWalkValidator::CurrentMode();
        if (chosen->UseType == 0 && walkMode != BotWalkValidator::Mode::Off && !bot->GetTransport() && !bot->GetVehicle())
        {
            Movement::PointsArray hopPath = { G3D::Vector3(bx, by, bz), G3D::Vector3(farX, farY, farZ) };
            if (viaMouth)
                hopPath.insert(hopPath.begin() + 1, G3D::Vector3(nearX, nearY, nearZ));
            BotWalkValidator::Options walkOptions;
            walkOptions.Jump = !walkLink && !dropLink;
            walkOptions.DeliberateDrop = dropLink;
            BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, hopPath, walkOptions);
            if (!verdict.Ok())
            {
                BotEvent("Travel", "navlink", "cross").Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id)
                    .Str("kind", chosen->Kind)
                    .Str("result", walkMode == BotWalkValidator::Mode::Enforce ? "refused" : "would_refuse")
                    .Str("reason", reason ? reason : "")
                    .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
                    .Real("near_x", nearX).Real("near_y", nearY).Real("near_z", nearZ)
                    .Real("far_x", farX).Real("far_y", farY).Real("far_z", farZ)
                    .UInt("segment", verdict.Segment).Real("at_x", verdict.X).Real("at_y", verdict.Y)
                    .Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Real("detail", verdict.Detail)
                    .Str("why", BotWalkValidator::ReasonName(verdict.Why)).Emit();
                if (walkMode == BotWalkValidator::Mode::Enforce)
                {
                    cooldowns[chosen->Id] = now + std::max(cooldownMs, BOT_DUNGEON_NAV_REFUSED_COOLDOWN_MS);
                    // An approach that led into this mouth ends here, not at the next ask's in_mouth row.
                    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end() && held->second.LinkId == chosen->Id)
                    {
                        BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id)
                            .Str("result", "refused").Str("reason", reason ? reason : "")
                            .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz)).Emit();
                        _navApproach.erase(held);
                    }
                    return false;
                }
            }
        }
    }

    cooldowns[chosen->Id] = now + cooldownMs;

    // The run's tank using a use link: its followers on the near side walk into that mouth (FollowUseLink).
    if (chosen->UseType)
    {
        if (runRef && runRef->Tank == bot->GetGUID())
        {
            runRef->TankUseLinkId = chosen->Id;
            runRef->TankUseLinkMs = now ? now : 1;
        }
    }

    NavHop hop;
    hop.Tx = farX;
    hop.Ty = farY;
    hop.Tz = farZ;
    hop.LinkId = chosen->Id;
    hop.UntilMs = now + (chosen->UseType ? BOT_DUNGEON_NAV_USE_DEADLINE_MS : BOT_DUNGEON_NAV_CROSS_DEADLINE_MS);
    hop.ReemitMs = now ? now : 1;
    hop.UseType = chosen->UseType;
    hop.UseEntry = chosen->UseEntry;
    hop.HasGossip = chosen->HasGossip;
    hop.GossipMenu = chosen->GossipMenu;
    hop.GossipOption = chosen->GossipOption;
    hop.Kind = chosen->Kind;
    hop.Reason = reason ? reason : "";
    hop.Fx = bx;
    hop.Fy = by;
    hop.Fz = bz;
    hop.ViaMouth = viaMouth;
    hop.Swim = swimLink;
    hop.StartMs = now ? now : 1;
    hop.Nx = nearX;
    hop.Ny = nearY;
    hop.Nz = nearZ;
    _navHops[bot->GetGUID()] = hop;

    // A near-mouth approach that led here ends with the hop.
    if (auto const held = _navApproach.find(bot->GetGUID()); held != _navApproach.end())
    {
        BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
            .Str("result", held->second.LinkId == chosen->Id ? "crossing" : "crossing_other").Str("reason", reason ? reason : "")
            .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz)).Emit();
        _navApproach.erase(held);
    }

    {
        BotEvent ev("Travel", "navlink", "cross");
        ev.Bot(bot).Str("via", "dungeon").UInt("link", chosen->Id).Str("kind", chosen->Kind)
            .Str("result", "hop").Str("reason", hop.Reason)
            .Real("from_x", bx).Real("from_y", by).Real("from_z", bz)
            .Real("far_x", farX).Real("far_y", farY).Real("far_z", farZ).Bool("via_mouth", viaMouth);
        if (!chainTrail.empty())
            ev.Str("chain", chainTrail);
        if (chosen->UseType)
            ev.Str("use_type", chosen->UseType == 1 ? "gameobject" : "creature").UInt("use_entry", chosen->UseEntry)
                .UInt("gossip_menu", chosen->GossipMenu).UInt("gossip_option", chosen->GossipOption);
        ev.Emit();
    }

    if (swimLink)
        TC_LOG_INFO("bots", "Bot '{}' swim link {} ({}): rises from ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}), then to ({:.1f}, {:.1f}, {:.1f})",
            bot->GetName(), chosen->Id, hop.Reason, bx, by, bz, nearX, nearY, nearZ, farX, farY, farZ);

    // A `use` link is crossed by using the object (UpdateCross drives it): no spline.
    if (chosen->UseType)
        return true;

    // The straight no-pathfind spline: `generatePath = false` is exactly the
    // fallback `PointMovementGenerator` takes on its own when a path is NOPATH,
    // sent deliberately here.
    // The hop ends before a closed door it would cross; a walk hop's first leg ends at the near mouth.
    float hx = viaMouth ? nearX : farX, hy = viaMouth ? nearY : farY, hz = viaMouth ? nearZ : farZ;
    if (BotDoorRows::CutBotPoint(bot, hx, hy, hz, "dungeon_nav_link") != 2)
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_nav_link"))
            bot->GetMotionMaster()->MovePoint(0, hx, hy, hz, false);
    return true;
}

bool BotDungeonMgr::UpdateCross(Player* bot, uint32 now, bool movementOverridden, Run const& run)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    std::map<ObjectGuid, NavHop>::iterator const it = _navHops.find(bot->GetGUID());
    if (it == _navHops.end())
        return false;

    NavHop& hop = it->second;
    // The hop's end, one Travel.navlink.cross row.
    auto crossRow = [&](char const* result)
    {
        BotEvent ev("Travel", "navlink", "cross");
        ev.Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId).Str("kind", hop.Kind).Str("result", result)
            .Str("reason", hop.Reason)
            .Real("from_x", hop.Fx).Real("from_y", hop.Fy).Real("from_z", hop.Fz)
            .Real("far_x", hop.Tx).Real("far_y", hop.Ty).Real("far_z", hop.Tz);
        if (hop.UseType)
        {
            ev.Str("use_type", hop.UseType == 1 ? "gameobject" : "creature").UInt("use_entry", hop.UseEntry)
                .UInt("gossip_menu", hop.GossipMenu).UInt("gossip_option", hop.GossipOption).Bool("used", hop.Used)
                .Str("use_summary", hop.LastSummary).Str("use_fail", hop.LastFail);
        }
        return ev;
    };

    // A hop yields to a mechanic. A ground/front-arc hazard owns the bot's
    // movement and its escape spline must not be overwritten by the
    // hop's re-emit; a wipe owns it too, and a hop that returned true
    // here would make `UpdateWipe` unreachable for this bot for up to the 12 s
    // deadline. Either way the hop is *dropped* (one line) and the tick handed
    // back - the per-link cooldown still keeps the crossing from re-committing at
    // once.
    if (movementOverridden || run.Wipe)
    {
        crossRow("dropped").Str("why", movementOverridden ? "hazard" : "wipe").Emit();
        // A swim hop a mechanic cut short leaves the bot in the pool: its link is free again for the next probe.
        if (hop.Swim)
        {
            _navLinkCooldown[bot->GetGUID()].erase(hop.LinkId);
            TC_LOG_INFO("bots", "Bot '{}' swim link {} dropped ({}) at ({:.1f}, {:.1f}, {:.1f})", bot->GetName(), hop.LinkId,
                movementOverridden ? "hazard" : "wipe", bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        }
        _navHops.erase(it);
        return false;
    }

    float const dx = bot->GetPositionX() - hop.Tx;
    float const dy = bot->GetPositionY() - hop.Ty;
    float const dz = bot->GetPositionZ() - hop.Tz;
    float const distance = std::sqrt(dx * dx + dy * dy + dz * dz);

    // A `use` hop. The bot walks to the object, uses it through the core's own handlers and then only waits:
    // no spline, nothing that fights the server's teleport. Crossed = at the far mouth; timed_out = the deadline.
    if (hop.UseType)
    {
        if (distance <= BOT_DUNGEON_NAV_ARRIVE_YARDS)
        {
            crossRow("crossed").Real("distance", distance).Emit();
            _navHops.erase(it);
            return true;
        }
        if (now >= hop.UntilMs)
        {
            crossRow("timed_out").Real("distance", distance).UInt("after_s", BOT_DUNGEON_NAV_USE_DEADLINE_MS / 1000).Emit();
            _navHops.erase(it);
            return true;
        }
        if (hop.Used || bot->IsBeingTeleported() || (hop.NextTryMs && now < hop.NextTryMs))
            return true;

        BotTravelMgr::PlanHop plan;
        plan.Kind = hop.HasGossip ? 4 : (hop.UseType == 1 ? 1 : 2);
        plan.HasSrc = true;
        plan.Src = WorldLocation(bot->GetMapId(), hop.Nx, hop.Ny, hop.Nz, 0.0f);
        plan.RefType = hop.UseType == 1 ? 2 : 1;
        plan.RefId = hop.UseEntry;
        plan.HasGossip = hop.HasGossip;
        plan.GossipMenuId = hop.GossipMenu;
        plan.GossipOptionId = hop.GossipOption;
        plan.Title = "dungeon nav link use";
        WorldLocation walkTo;
        float walkArrive = 0.0f;
        std::string summary;
        BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
        BotTravelMgr::HopOutcome const outcome = sBotTravelMgr->ExecutePlanHop(bot, plan, walkTo, walkArrive, summary, reason);
        if (outcome == BotTravelMgr::HopOutcome::Walk)
        {
            if (DungeonMoveNeedsIssue(bot))
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_navlink_use"))
                    BotSteer::MoveTo(bot, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_navlink_use");
        }
        else if (outcome == BotTravelMgr::HopOutcome::Wait)
            hop.LastSummary = summary;
        else if (outcome == BotTravelMgr::HopOutcome::Executed)
        {
            hop.Used = true;
            hop.LastSummary = summary;
            BotEvent("Travel", "navlink", "use").Bot(bot).Str("via", "dungeon").UInt("link", hop.LinkId)
                .Str("use_type", hop.UseType == 1 ? "gameobject" : "creature").UInt("use_entry", hop.UseEntry)
                .UInt("gossip_menu", hop.GossipMenu).UInt("gossip_option", hop.GossipOption).Str("summary", summary).Emit();
        }
        else
        {
            hop.LastFail = std::string(BotTravelMgr::HopFailReasonName(reason)) + ": " + summary;
            hop.NextTryMs = now + BOT_DUNGEON_NAV_USE_RETRY_MS;
        }
        return true;
    }

    if (distance <= BOT_DUNGEON_NAV_ARRIVE_YARDS)
    {
        crossRow("crossed").Real("distance", distance).Emit();
        if (hop.Swim)
            TC_LOG_INFO("bots", "Bot '{}' swim link {} out of the pool: reached ({:.1f}, {:.1f}, {:.1f}) from ({:.1f}, {:.1f}, {:.1f}) in {:.1f} s",
                bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), hop.Fx, hop.Fy, hop.Fz,
                getMSTimeDiff(hop.StartMs, now) / 1000.0f);
        _navHops.erase(it);
        return true;
    }

    if (now >= hop.UntilMs)
    {
        crossRow("timed_out").Real("distance", distance).UInt("after_s", BOT_DUNGEON_NAV_CROSS_DEADLINE_MS / 1000).Emit();
        if (hop.Swim)
            TC_LOG_INFO("bots", "Bot '{}' swim link {} timed out at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd short",
                bot->GetName(), hop.LinkId, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), distance);
        _navHops.erase(it);
        return true;
    }

    // Re-emit the straight spline on the cadence, and whenever the movement slot
    // is no longer the point move this hop installed (a follow/chase stomped it)
    // or that move's spline has finished without reaching the mouth. The hop's
    // own deadline is what bounds the re-issuing.
    bool const pointsToHop = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    bool const finalized = bot->movespline && bot->movespline->Finalized();

    // A walk hop's first leg ends at the near mouth (within half a yard, or once the bot stands no further
    // from the far mouth than the near mouth does); the next emit walks the link itself.
    bool legSwitched = false;
    if (hop.ViaMouth)
    {
        // A swim hop's first leg is the rise: it ends at the surface point (within a yard, in 3D), never on the
        // bed below it.
        float const mouthToFar = std::hypot(hop.Nx - hop.Tx, hop.Ny - hop.Ty);
        if (hop.Swim
            ? bot->GetExactDist(hop.Nx, hop.Ny, hop.Nz) <= 1.0f
            : (std::hypot(bot->GetPositionX() - hop.Nx, bot->GetPositionY() - hop.Ny) <= 0.5f
                || std::hypot(bot->GetPositionX() - hop.Tx, bot->GetPositionY() - hop.Ty) <= mouthToFar))
        {
            hop.ViaMouth = false;
            legSwitched = true;
        }
    }

    if (legSwitched || !hop.ReemitMs || getMSTimeDiff(hop.ReemitMs, now) >= BOT_DUNGEON_NAV_REEMIT_MS || !pointsToHop || finalized)
    {
        hop.ReemitMs = now ? now : 1;
        float hx = hop.ViaMouth ? hop.Nx : hop.Tx, hy = hop.ViaMouth ? hop.Ny : hop.Ty, hz = hop.ViaMouth ? hop.Nz : hop.Tz;
        if (BotDoorRows::CutBotPoint(bot, hx, hy, hz, "dungeon_nav_link") != 2)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_nav_link"))
                bot->GetMotionMaster()->MovePoint(0, hx, hy, hz, false);
    }

    return true;
}

bool BotDungeonMgr::UpdateStallProbe(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    // A chase whose pathfinder returns NOPATH does
    // not fall back to a straight line the way a point move does - the chase
    // movement generator stops the owner where it stands - so an in-combat
    // close-in across a geometric split freezes the bot *before* any march emit
    // site is reached, `TryNavLinkCross` is never asked, and the crossing cannot
    // fire. This is that missing ask. It is sampled every tick and only probes a
    // bot that has stood within a yard of where it was four seconds ago.
    //
    // Sampled at `UpdateBot`'s top, after `UpdateCross`, so a hop in flight is
    // never fought with; the mouth gate, the once-a-second re-probe cadence
    // (`_navProbeMs`), the per-link cooldown and `Bot.Travel.NavLink.Enabled`
    // all still bound it, and a bot not standing in a mouth returns on the map
    // lookup before a probe.
    NavWatch& watch = _navStall[bot->GetGUID()];
    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    float const z = bot->GetPositionZ();

    // A bot in a `swim` link's near mouth (a pool's bed, where no fight is fought) asks at once: a player who falls
    // into the pool swims out without waiting.
    bool inSwimMouth = false;
    if (auto const links = _navLinks.find(bot->GetMapId()); links != _navLinks.end())
        for (NavLink const& link : links->second)
            if (link.Kind == "swim" && z <= link.Bz - BOT_DUNGEON_NAV_SWIM_BELOW_SHORE_YD
                && bot->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            {
                inSwimMouth = true;
                break;
            }

    if (!inSwimMouth)
    {
        if (!watch.LastMoveMs)
        {
            watch.X = x;
            watch.Y = y;
            watch.Z = z;
            watch.LastMoveMs = now ? now : 1;
            return false;
        }

        float const dx = x - watch.X;
        float const dy = y - watch.Y;
        float const dz = z - watch.Z;
        if (dx * dx + dy * dy + dz * dz > 1.0f)
        {
            watch.X = x;
            watch.Y = y;
            watch.Z = z;
            watch.LastMoveMs = now ? now : 1;
            return false;
        }

        if (getMSTimeDiff(watch.LastMoveMs, now) < BOT_DUNGEON_NAV_STALL_MS)
            return false;
    }

    // The same guards the run's own advance is subject to: a wiping run owns its
    // members' movement, and a tick whose movement belongs to a hazard is not
    // ours.
    if (run.Wipe || movementOverridden)
        return false;

    // The target: the creature it cannot close on, else the guide point it is
    // walking to. (The route fallback's own anchor is only reached when no guide
    // step and no pack are current, where nothing is stuck to probe.)
    float tx, ty, tz;
    if (Unit* const victim = bot->GetVictim())
    {
        tx = victim->GetPositionX();
        ty = victim->GetPositionY();
        tz = victim->GetPositionZ();
    }
    else if (BotGuideStep const* const step = CurrentGuideStep(run);
             step && step->HasWorldCoordinate && step->InstanceMap == run.MapId)
    {
        // The row the guide walk heads for (the step's next `path` waypoint, else its point, moved onto the named
        // creature's live spawn as WalkToGuideStep walks it) on its floor. The guide's own point of a raid boss's kill step
        // can lie elsewhere on the map (Sszorak's lies in the entrance hall).
        BotGuideStep const& walkTarget = GuideWalkTarget(run, SpawnAnchoredStep(bot, run, *step));
        tx = walkTarget.WorldX;
        ty = walkTarget.WorldY;
        // The floor the guide walk goes to (GuideStepZ).
        GuideStepZ(bot, run, walkTarget, tz);
    }
    else
        return false;

    if (TryNavLinkCross(bot, tx, ty, tz, "stalled"))
    {
        watch.X = x;
        watch.Y = y;
        watch.Z = z;
        watch.LastMoveMs = now ? now : 1;
        return true;
    }

    return false;
}

bool BotDungeonMgr::UpdatePuller(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.ChainGathering && (!bot->IsAlive() || run.Wipe || run.Ending || run.Pack.empty()))
        ChainEnd(bot, run, now, !bot->IsAlive() ? "tank_dead" : run.Wipe ? "wipe" : run.Ending ? "ending" : "pack_gone");

    if (!bot->IsAlive())
    {
        run.PackLastTickMs = 0;
        return false;
    }

    // The pull does not restart the wipe. While the party is
    // regrouping, the run opens no new pack, does not re-open the one it lost, and
    // does not let the close-in watchdog tear the pulled pack's book down (that
    // would lose the pull it has already paid for). `WipeRegroup` owns the
    // members' movement; 0204's rule still holds one level up - a corpse that is
    // not coming back must not hold the run for good - because the wipe itself is
    // bounded (`Bot.Dungeon.WipeRecoverySeconds` / `WipeMaxRecoveries`) and the
    // run *ends* when the bound is spent.
    if (run.Wipe)
    {
        // The wipe's duration is not time the party spent not
        // fighting the pack; the close-in clock restarts its tick stamp on return.
        run.PackLastTickMs = 0;
        return false;
    }

    // A creature that starts attacking a member writes one Group.pull.engaged row: when each pack member joined the fight.
    if (Group* const group = bot->GetGroup())
    {
        bool any = false;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || creature->IsControlledByPlayer())
                    continue;
                any = true;
                if (!run.EngagedSeen.insert(creature->GetGUID()).second)
                    continue;
                RunRow("pull", "engaged", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry())
                    .Str("name", creature->GetName()).UInt("spawn_id", uint32(creature->GetSpawnId()))
                    .Str("guid", creature->GetGUID().ToString()).Str("victim", member->GetName())
                    .Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
            }
        }
        if (!any)
            run.EngagedSeen.clear();
    }

    // The trash still alive round a guide order's boss as its encounter goes in progress, once per order.
    if (run.Guided && run.Guide)
        if (BotGuideStep const* const killStep = CurrentGuideStep(run))
            if (killStep->Action == BotGuideAction::Kill && run.BossPullTrashOrder != killStep->Order)
            {
                if (KillStepBossState(bot, run, *killStep) == uint32(IN_PROGRESS))
                {
                    run.BossPullTrashOrder = killStep->Order;
                    bool const point = killStep->HasWorldCoordinate && killStep->InstanceMap == run.MapId;
                    LogBossPullTrash(bot, run, *killStep, point ? killStep->WorldX : bot->GetPositionX(),
                        point ? killStep->WorldY : bot->GetPositionY(), bot->GetPositionZ());
                }
            }

    // The next boss of the guide, for the members' cooldown reserve (`NextBossOf`).
    if (run.Guided && run.Guide && (!run.NextBossRefreshMs || getMSTimeDiff(run.NextBossRefreshMs, now) >= BOT_DUNGEON_NEXT_BOSS_REFRESH_MS))
    {
        run.NextBossRefreshMs = now ? now : 1;
        run.NextBossKnown = false;
        run.NextBossHasPoint = false;
        run.NextBossEntry = 0;
        if (BotGuideStep const* const current = CurrentGuideStep(run))
            for (BotGuideStep const& step : run.Guide->Steps)
            {
                if (step.Order < current->Order || step.Action != BotGuideAction::Kill || !step.NpcId)
                    continue;
                uint32 const state = KillStepBossState(bot, run, step);
                if (state == uint32(TO_BE_DECIDED) || state == uint32(DONE))
                    continue;
                run.NextBossKnown = true;
                run.NextBossEntry = step.NpcId;
                if (Creature const* const live = bot->FindNearestCreature(step.NpcId, BOT_DUNGEON_NEXT_BOSS_SEARCH_YD))
                {
                    run.NextBossHasPoint = true;
                    run.NextBossX = live->GetPositionX();
                    run.NextBossY = live->GetPositionY();
                }
                else if (step.HasWorldCoordinate && step.InstanceMap == run.MapId)
                {
                    run.NextBossHasPoint = true;
                    run.NextBossX = step.WorldX;
                    run.NextBossY = step.WorldY;
                }
                break;
            }
    }

    float const pullRangeYards = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    uint32 const pullRange = uint32(pullRangeYards);

    // The tank's trail out of combat, the hold spot's candidates behind the next pull point.
    if (!bot->IsInCombat() && bot->GetMapId() == run.MapId)
    {
        std::array<float, 3> const here{ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        if (run.Trail.empty() || bot->GetExactDist(run.Trail.back()[0], run.Trail.back()[1], run.Trail.back()[2]) >= BOT_DUNGEON_TRAIL_STEP_YD)
        {
            run.Trail.push_back(here);
            while (run.Trail.size() > BOT_DUNGEON_TRAIL_POINTS)
                run.Trail.pop_front();
        }
    }

    if (!run.Pack.empty())
    {
        // A pack being fought or looted is not a stuck walk.
        // The guide's give-up watchdog (`Bot.Dungeon.GuideWalkTimeoutSeconds`)
        // measures the walk's progress, and a guided walk now stops to clear
        // what stands on its way - the time those pulls take must not read as a
        // point the party cannot get closer to.
        if (run.Guided)
            run.GuideProgressMs = now;

        // A pack is being fought or looted. `run.PackClearedLogged` says the
        // loot window is on: the puller holds where it is.
        if (run.PackClearedLogged)
            return false;

        bool const anyAlive = std::any_of(run.PackAlive.begin(), run.PackAlive.end(),
            [](std::pair<ObjectGuid const, bool> const& entry) { return entry.second; });
        if (!anyAlive)
            return false;

        // After a wipe regroup the committed pack is re-opened, not picked: the healers' hold runs here first, once
        // (it ends at once when a member is in combat). The hold is not time the party spent not fighting the pack.
        if (run.HealerHoldReopen)
        {
            if (HealerReadyHolds(bot, run, now, movementOverridden))
            {
                run.PackLastTickMs = 0;
                return false;
            }
            run.HealerHoldReopen = false;
        }

        // Every member left standing is one the puller dropped as unreachable and never engaged
        // (`BotAI::DropUnreachableUnengaged`): the pack is given up on now, not after the close-in timeout.
        if (std::all_of(run.PackAlive.begin(), run.PackAlive.end(), [bot](std::pair<ObjectGuid const, bool> const& entry)
            { return !entry.second || BotAI::HoldsUnreachable(bot, entry.first); }))
        {
            Creature* const left = [&]() -> Creature*
            {
                for (auto const& [guid, alive] : run.PackAlive)
                    if (alive)
                        if (Creature* const creature = ObjectAccessor::GetCreature(*bot, guid))
                            return creature;
                return nullptr;
            }();
            BotEvent row = RunRow("pull", "pull", bot, run.Group, run.InstanceId);
            row.Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", "unreachable")
                .Real("seconds", (now - run.PackStartedMs) / 1000.0);
            if (left)
                row.UInt("entry", left->GetEntry()).Str("name", left->GetName()).Real("distance", bot->GetDistance(left));
            row.Emit();

            for (auto const& [guid, alive] : run.PackAlive)
                if (alive && run.PullSkip.insert(guid).second)
                    if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                        RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                            .Str("name", member->GetName()).UInt("guide_step", run.GuideClockOrder)
                            .Str("reason", "unreachable").Emit();

            run.Pack.clear();
            run.PackAlive.clear();
            run.PackHealth.clear();
            run.PackClearedLogged = false;
            run.PackClearedMs = 0;
            run.PackStartedMs = 0;
            run.PackIdleMs = 0;
            run.PackLastTickMs = 0;
            run.PackEngaged = false;
            run.PackWalkClear = false;
            return false;
        }

        // A chained pull is gathered before the close-in watchdog and the re-open below own the tank: the gather walks
        // it to each chain creature and back to the stop point, and is bounded by itself.
        if (run.ChainGathering)
        {
            ChainGatherStep(bot, run, now, movementOverridden);
            run.PackIdleMs = 0;
            run.PackLastTickMs = now;
            return false;
        }

        // The close-in watchdog: the puller has to be *in* the fight by now. A
        // pack it never reaches (a mob behind a wall, a navmesh that changed
        // under the pull) would otherwise hold the run for ever, with the puller
        // chasing a point its pathfinder keeps refusing - the exact shape the
        // first flat-distance pick produced. The pack is given up on, named, and
        // the puller picks the next one.
        uint32 const timeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullTimeoutSeconds", BOT_DUNGEON_PULL_TIMEOUT_SECONDS))) * 1000u;

        // The fight the party is in is not the pack it committed to.
        // Creatures are fighting the party (at `Bot.Dungeon.PullMaxEngaged`) and
        // none of them is a member of the pack: the puller's walk to the pack met
        // another group, or a patrol walked in. The pack is let go, so the next
        // tick's engaged pick makes the creatures that are fighting the party the
        // pull - the puller turns to them instead of dragging the fight on toward
        // a pack it has not reached.
        {
            PullDensity const live = MeasurePullDensity(bot, run);
            NoteAdds(bot, run, live);
            if (live.MaxEngaged && live.Engaged >= live.MaxEngaged
                && std::none_of(run.Pack.begin(), run.Pack.end(),
                    [&live](ObjectGuid const& guid) { return live.EngagedGuids.count(guid) != 0; }))
            {
                Creature* const nearest = NearestAlivePackMember(bot, run);
                RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("why", "engaged_elsewhere")
                    .UInt("pull_n", run.Pulls).Real("seconds", (now - run.PackStartedMs) / 1000.0)
                    .UInt("engaged", live.Engaged).UInt("entry", nearest ? nearest->GetEntry() : 0)
                    .Str("name", nearest ? nearest->GetName() : std::string())
                    .Real("distance", nearest ? bot->GetDistance(nearest) : 0.0f).Emit();

                run.Pack.clear();
                run.PackAlive.clear();
                run.PackClearedLogged = false;
                run.PackClearedMs = 0;
                run.PackStartedMs = 0;
                run.PackHealth.clear();
                run.PackIdleMs = 0;
                run.PackLastTickMs = 0;
                run.PackEngaged = false;
                run.PackWalkClear = false;
                run.PackRanged = false;
                run.RangedPullWalking = false;
                return false;
            }
        }

        // One clock, measuring "the party has not fought this
        // pack". Melee range was the wrong test: a tank that stepped back, dodged a
        // hazard or switched target in a fight past the timeout lost the pack it
        // was fighting, and the puller then picked it (or a neighbour) again. The
        // clock is reset only by progress on the pack (a member lost health or
        // died since the last tick), not by combat flags: the pull's own
        // Attack / SetInCombatWith made those true from the first tick. It holds
        // while the party assist keeps the puller on a live creature outside the
        // pack (it is fighting, just not this pack), and while the party shelters from an instance hazard (it comes
        // back to the pack when the hazard has passed).
        if (timeoutMs && run.PackStartedMs)
        {
            uint32 const dt = run.PackLastTickMs ? now - run.PackLastTickMs : 0;
            run.PackLastTickMs = now;

            // Progress on the pack: a member's health lower than at the previous
            // tick, or a member that died since (`PackAlive` flipped, or it no
            // longer resolves after being alive). A heal back to full (an evade)
            // is not progress; the stored value follows it so the next drop counts.
            bool engaged = false;
            for (ObjectGuid const& guid : run.Pack)
            {
                auto const prevIt = run.PackHealth.find(guid);
                uint64 const prev = prevIt != run.PackHealth.end() ? prevIt->second : 0;
                Creature* const member = ObjectAccessor::GetCreature(*bot, guid);
                if (member)
                {
                    // Damage the creature takes outside combat is no fight: a player in GM mode deals it and starts
                    // none (`CombatManager::CanBeginCombat`), and the creature regenerates it.
                    uint64 const hp = member->IsAlive() ? member->GetHealth() : 0;
                    if (hp < prev && member->IsInCombat())
                        engaged = true;
                    run.PackHealth[guid] = hp;
                }
                else
                {
                    auto const aliveIt = run.PackAlive.find(guid);
                    if (prev > 0 && aliveIt != run.PackAlive.end() && !aliveIt->second)
                    {
                        engaged = true;
                        run.PackHealth[guid] = 0;
                    }
                }
            }

            Unit* const victim = bot->GetVictim();
            bool const elsewhere = victim && victim->IsAlive() && BotAI::PartyAssistHoldsTarget(bot)
                && std::find(run.Pack.begin(), run.Pack.end(), victim->GetGUID()) == run.Pack.end();

            if (engaged)
            {
                run.PackEngaged = true;
                run.PackIdleMs = 0;
            }
            else if (!elsewhere && !run.ShelterSeek)
                run.PackIdleMs += dt;

            if (run.PackIdleMs >= timeoutMs)
            {
                Creature* const nearest = NearestAlivePackMember(bot, run);
                char const* const reason = !nearest ? "gone" : run.PackEngaged ? "disengaged" : "never_engaged";

                BotEvent row = RunRow("pull", "pull", bot, run.Group, run.InstanceId);
                row.Str("result", "gave_up").UInt("pull_n", run.Pulls).Str("reason", reason)
                    .Real("seconds", (now - run.PackStartedMs) / 1000.0);
                if (nearest)
                    row.UInt("entry", nearest->GetEntry()).Str("name", nearest->GetName()).Real("distance", bot->GetDistance(nearest));
                row.Emit();

                if (run.PackRanged)
                    for (ObjectGuid const& guid : run.Pack)
                        if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid); member && member->IsAlive())
                            TC_LOG_INFO("bots", "Bot '{}' ranged pull given up ({}, {:.1f} s): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f})",
                                bot->GetName(), reason, (now - run.PackStartedMs) / 1000.0, member->GetEntry(), member->GetName(),
                                member->GetSpawnId(), member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());

                // A walk-clear pack given up on is not picked
                // again for this guide step, once per creature.
                if (run.PackWalkClear)
                    for (ObjectGuid const& guid : run.Pack)
                    {
                        if (!run.PullSkip.insert(guid).second)
                            continue;
                        if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                            RunRow("pull", "skip", bot, run.Group, run.InstanceId).UInt("entry", member->GetEntry())
                                .Str("name", member->GetName()).UInt("guide_step", run.GuideClockOrder)
                                .Str("reason", reason).Emit();
                    }

                run.Pack.clear();
                run.PackAlive.clear();
                run.PackHealth.clear();
                run.PackClearedLogged = false;
                run.PackClearedMs = 0;
                run.PackStartedMs = 0;
                run.PackIdleMs = 0;
                run.PackLastTickMs = 0;
                run.PackEngaged = false;
                run.PackWalkClear = false;
                run.PackRanged = false;
                run.RangedPullWalking = false;
                return false;
            }
        }

        // Nobody is fighting the pack any more (the assist dropped it - a flee,
        // a leash, or the tank's own target died): re-open on the nearest member
        // that is still standing, so a pulled pack is never left half done.
        // While the tank's party assist holds a living target it owns the tank's
        // victim: a re-open here would swap it back to the nearest pack member and
        // the rotation, which casts on the victim, would never reach the pick.
        if (BotAI::PartyAssistHoldsTarget(bot))
            return false;

        // A ranged pull is fought where the party stands: the tank does not walk to its creature (the pack's idle
        // timeout above gives it up when it never comes).
        if (run.PackRanged)
        {
            if (run.RangedPullWalking)
                RangedPullWalkStep(bot, run);
            return false;
        }

        if (!PartyFightingPack(bot, run))
        {
            if (Creature* const target = NearestAlivePackMember(bot, run))
                OpenOn(bot, target, movementOverridden);
            return false;
        }

        if (!movementOverridden)
            if (Creature* const target = NearestAlivePackMember(bot, run))
                OpenOn(bot, target, false);

        return false;
    }

    // Before the run's first pull, the party waits (bounded)
    // for its placers to put down their Refreshment Table / Soulwell and for the
    // gathered members to take from them - the walk and the pull alike.
    if (!run.Pulls && ConjureHolds(bot, run, now, movementOverridden))
        return false;

    if (!run.Pulls && EntryQuestHolds(bot, run, now, movementOverridden))
        return false;

    // Between pulls (the first, after a kill and after a wipe regroup alike) the party waits, bounded, for
    // its healers to stand at their rotation row's `ready` line: a raid that pulls the next boss with its
    // healers at a quarter of their mana loses it.
    if (HealerReadyHolds(bot, run, now, movementOverridden))
        return false;

    // While the party shelters from an instance hazard the tank opens no pack and does not walk on; the fight it is
    // in goes on from the shelter (`TankHoldsSpot`).
    if (ShelterSeeking(bot, run))
    {
        if (run.Guided)
            run.GuideProgressMs = now;
        return false;
    }

    // A boss the guide walks into (its encounter starts on its aggro radius, The Twin Fangs) gets its pre-pull phase
    // before the walk reaches it: the puller holds the countdown just outside the radius and opens on the boss after it.
    if (run.Guided && run.Guide)
        if (BotGuideStep const* const killStep = CurrentGuideStep(run); killStep && killStep->Action == BotGuideAction::Kill)
            for (uint32 const entry : killStep->NpcEntries())
            {
                Creature* const boss = bot->FindNearestCreature(entry, BOT_DUNGEON_PREPULL_REACH_YD + 30.0f);
                if (!boss || !IsEncounterBoss(boss) || boss->IsInCombat() || run.PrePullDone == boss->GetGUID()
                    || bot->GetExactDist2d(boss) > AggroRadius(boss, bot) + BOT_DUNGEON_PREPULL_REACH_YD)
                    continue;
                if (run.PrePullBoss != boss->GetGUID() || !run.PrePullEndMs)
                {
                    run.PrePullWalkIn = killStep->HasWorldCoordinate;
                    run.PrePullCentreX = killStep->HasWorldCoordinate ? killStep->WorldX : boss->GetPositionX();
                    run.PrePullCentreY = killStep->HasWorldCoordinate ? killStep->WorldY : boss->GetPositionY();
                    run.PrePullHoldX = bot->GetPositionX();
                    run.PrePullHoldY = bot->GetPositionY();
                    run.PrePullHoldZ = bot->GetPositionZ();
                }
                if (PrePullHolds(bot, run, boss, now, movementOverridden))
                {
                    run.GuideProgressMs = now;
                    return false;
                }
                if (run.PrePullDone == boss->GetGUID() && !run.Wipe)
                    OpenOn(bot, boss, movementOverridden);
                break;
            }

    // No pack: pick the next one.
    std::vector<ObjectGuid> pack;
    Creature* target = nullptr;
    // Which pull path chose `target` (the pull row's `picker`): the guide's own
    // target, the guided walk's clear-the-way pick, or the proximity finder.
    char const* picker = "";
    run.PackLinked = 0;
    run.PackLinkedPuller = 0;

    // The density gate's own measurement, taken once per pull
    // decision. Both paths below (the guide's target and the proximity finder)
    // ask the same `PullDensity` about their own candidate, so the run has one
    // pass-over rule whatever picked the candidate.
    PullDensity const density = MeasurePullDensity(bot, run);

    // The run's throttled "held" row, shared by the proximity finder's hold and
    // the guided walk's density hold.
    auto const EmitPullHeld = [&](char const* why, char const* heldBy, float range)
    {
        if (run.NoPackLogMs && getMSTimeDiff(run.NoPackLogMs, now) < BOT_DUNGEON_HOLD_RELOG_MS)
            return;

        run.NoPackLogMs = now;

        // "no fightable creature in range" is no longer the
        // only way to hold. When the candidates were there and the *density
        // gate* refused them all, the line says so - otherwise a run that is
        // simply too hurt, or already fighting three things, would read as an
        // empty room.
        // The `passes over` refusals counted since the last pull row go on this one.
        RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held")
            .Str("why", why).Str("picker", heldBy).Real("range", range)
            .UInt("engaged", density.Engaged).Real("puller_hp_pct", density.HealthPct)
            .Json("refused", PullRefusalJson(run.PullRefused)).Emit();
        run.PullRefused.clear();
    };

    // A boss pull waits while its room holds a pack the density gate refuses, for at most
    // `Bot.Dungeon.PullTimeoutSeconds`; after that the boss is pulled with the room as it stands.
    auto const BossRoomHolds = [&]() -> bool
    {
        uint32 const holdMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullTimeoutSeconds", BOT_DUNGEON_PULL_TIMEOUT_SECONDS))) * 1000u;
        if (!run.BossRoomHoldSinceMs)
        {
            run.BossRoomHoldSinceMs = now ? now : 1;
            run.BossRoomHoldGaveUp = false;
        }

        if (!holdMs || getMSTimeDiff(run.BossRoomHoldSinceMs, now) >= holdMs)
        {
            if (!run.BossRoomHoldGaveUp)
            {
                run.BossRoomHoldGaveUp = true;
                RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "boss_room")
                    .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(run.BossRoomHoldSinceMs, now) / 1000.0).Emit();
            }
            return false;
        }

        if (run.Guided)
            run.GuideProgressMs = now;
        HoldAnchor(bot, movementOverridden);
        EmitPullHeld("density", "boss_room", 0.0f);
        return true;
    };

    float const walkClearRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkClearRange", BOT_DUNGEON_WALK_CLEAR_RANGE));

    // One pack at a time. While creatures are still fighting the
    // party (at `Bot.Dungeon.PullMaxEngaged`) the run neither opens a new pack
    // nor walks on: the next pull is one of the creatures already fighting it
    // (the rest of the last pack, a group the walk met, a patrol that walked in),
    // and with none of them one the puller can open on - out of reach, out of
    // range - the guide walk, the walk clear and the route all hold, so the
    // party finishes the fight where it stands before it advances. The hold is
    // bounded by `Bot.Dungeon.PullTimeoutSeconds`: a creature that fights the
    // party from where nobody can reach it must not hold the run for good.
    // A party fighting is not stuck: the guide walk's progress clock runs from the end of the fight, so the trash
    // the walk clears on the way does not use up the step's walk timeout.
    if (run.Guided && density.Engaged)
        run.GuideProgressMs = now;

    if (density.MaxEngaged && density.Engaged >= density.MaxEngaged)
    {
        target = PickNextPack(bot, run, density, pack, pullRangeYards, /*onTheWay=*/false, nullptr, /*engagedOnly=*/true);
        if (target)
        {
            picker = "engaged";
            // The engaged pull commits to every creature fighting the party, not
            // only the linked pack of the one it opens on: the fight it finishes
            // before the walk goes on is all of them.
            for (ObjectGuid const& guid : density.EngagedGuids)
                if (std::find(pack.begin(), pack.end(), guid) == pack.end())
                    pack.push_back(guid);
        }
        else if (IsCrossing(bot))
            return false;
        else
        {
            uint32 const holdMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullTimeoutSeconds", BOT_DUNGEON_PULL_TIMEOUT_SECONDS))) * 1000u;
            if (!run.EngagedHoldSinceMs)
            {
                run.EngagedHoldSinceMs = now ? now : 1;
                run.EngagedHoldGaveUp = false;
            }

            if (!holdMs || getMSTimeDiff(run.EngagedHoldSinceMs, now) < holdMs)
            {
                // The party is fighting, not stuck: the guide walk's progress
                // clock is kept, as it is for a pack in hand.
                if (run.Guided)
                    run.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                EmitPullHeld("engaged", "engaged", pullRangeYards);
                return false;
            }

            if (!run.EngagedHoldGaveUp)
            {
                run.EngagedHoldGaveUp = true;
                RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "held_gave_up").Str("why", "engaged")
                    .UInt("engaged", density.Engaged).Real("seconds", getMSTimeDiff(run.EngagedHoldSinceMs, now) / 1000.0).Emit();
            }
        }
    }
    else
    {
        run.EngagedHoldSinceMs = 0;
        run.EngagedHoldGaveUp = false;
    }

    // A guided run takes its next step - and then
    // its next target - from the compiled dungeon guide. The party walks to the
    // step's own point (the coordinate the compiler resolved onto this instance
    // map) and pulls the creature the step names; a step that names none, or one
    // no spawn of which is in range, falls through to the proximity picker, so a
    // guide step can never stop the run dead.
    if (!target && run.Guided)
    {
        BotGuideStep const* step = CurrentGuideStep(run);
        uint32 const walkTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS))) * 1000u;

        // Several rows can be disposed of in one tick (a row the party already
        // stands on whose arrive-hold has run out, a row whose point cannot be
        // reached), so the selection loops - bounded, so a broken guide can never
        // chase the run down its whole length in a single tick.
        for (uint32 guard = 0; step && guard < 8; ++guard)
        {
            // Entering an order starts its give-up clocks, and says the rows of
            // the order the run can never satisfy (the guide's own quest
            // interactions) once - skipped as done, named, not waited on.
            if (run.GuideClockOrder != step->Order)
            {
                for (BotGuideStep const& row : run.Guide->Steps)
                    if (row.Order == step->Order && IsUncompletableGuideStep(row) && !run.GuideOnlyFalse.count(row.StepId))
                        LogSkippedGuideRow(bot, run, row);

                run.GuideClockOrder = step->Order;
                run.PullSkip.clear();
                run.GuideStepMs = now;
                run.GuideProgressMs = now;
                run.GuideBestDistance = 0.0f;

                // The step's point height is resolved (and its Guide.step.point_z row written) when the run
                // enters the order, also for a step already done on entry (a boss the walk-clear pulled earlier).
                if (step->HasWorldCoordinate && step->InstanceMap == run.MapId)
                {
                    float entryZ = 0.0f;
                    GuideStepZ(bot, run, *step, entryZ);
                }
            }

            // The orders of a compiled guide are its
            // instructions, and an instruction whose point is not in *this*
            // instance cannot be followed - the party would be walked across the
            // map to a coordinate that belongs to another one (or to a
            // pre-instance placeholder resolved onto the wrong map). It is named
            // and stepped over exactly like the un-satisfiable rows above, and
            // *before* the step is announced or walked, so it never becomes what
            // the party marches to and never becomes the point the target search
            // probes from. Whole orders are stepped over together: a compiled
            // order's actionable rows and its tactics all carry the one `|goto`
            // the compiler resolved, so a row outside the instance speaks for its
            // order.
            float outOfInstanceYards = 0.0f;
            if (!GuideStepInsideInstance(run, *step, outOfInstanceYards))
            {
                LogOutOfInstanceGuideRow(bot, run, *step, outOfInstanceYards);
                AdvanceGuide(bot, run);
                step = CurrentGuideStep(run);
                continue;
            }

            // Say the step *before* asking whether it is already done: an order
            // the run arrives at already satisfied (the kill happened while the
            // cursor sat on an earlier order) is still the guide's next
            // instruction, and would otherwise be finished silently - observed
            // live, the duplicated `kill Lord Overheat` order whose objective was
            // complete announced nothing while every other order did.
            AnnounceGuideStep(run, *step, bot);

            DungeonEncounterEntry const* doneEncounter = nullptr;
            if (GuideStepDone(bot, run, *step, now, doneEncounter))
            {
                auto doneRow = DungeonGuideRow("done", bot, run.Guide->Key, *step, run.Group, run.InstanceId);
                doneRow.UInt("ms", run.GuideStepMs ? getMSTimeDiff(run.GuideStepMs, now) : 0);
                // An order linked to an instance boss is done by that encounter reaching DONE.
                if (doneEncounter)
                    doneRow.UInt("encounter", doneEncounter->ID).Str("encounter_name", doneEncounter->Name[LOCALE_enUS]).Str("by", "encounter");
                doneRow.Emit();

                AdvanceGuide(bot, run);
                step = CurrentGuideStep(run);
                continue;
            }

            // An order whose bosses this instance holds out of reach (a raid finder wing's instance holds only the
            // wing's bosses; a gated boss) is not walked to: it is named and stepped over.
            {
                uint32 lockedBoss = 0;
                if (GuideOrderEncounterLocked(bot, run, *step, lockedBoss))
                {
                    DungeonGuideRow("failed", bot, run.Guide->Key, *step, run.Group, run.InstanceId)
                        .Str("reason", "encounter_not_engageable").UInt("boss", lockedBoss).Str("then", "skipped").Emit();
                    AdvanceGuide(bot, run);
                    step = CurrentGuideStep(run);
                    continue;
                }
            }

            // The bounded give-ups: a point the party cannot
            // get any closer to, and a row with no point at all (a target-only
            // `kill`), after `Bot.Dungeon.GuideWalkTimeoutSeconds` without
            // progress. Named, and the cursor moves on - a guide row may never
            // hold the run for ever.
            {
                // A linked order's boss in progress is the party's progress.
                InstanceScript* linkedScript = nullptr;
                uint32 linkedBoss = 0;
                if (GuideLinkedEncounter(bot, run, *step, linkedScript, linkedBoss) && linkedScript->GetBossState(linkedBoss) == IN_PROGRESS)
                {
                    run.GuideProgressMs = now;
                    run.GuideStepMs = now;
                }
            }

            if (walkTimeoutMs && run.GuideStepMs)
            {
                bool const noPoint = !step->HasWorldCoordinate || step->InstanceMap != run.MapId;
                uint32 const idleSince = noPoint ? run.GuideStepMs : run.GuideProgressMs;

                if (idleSince && now - idleSince >= walkTimeoutMs)
                {
                    DungeonGuideRow("failed", bot, run.Guide->Key, *step, run.Group, run.InstanceId)
                        .Str("reason", noPoint ? "no_point_target_absent" : "no_progress")
                        .Real("idle_s", (now - idleSince) / 1000.0).Str("then", "gave_up").Emit();

                    AdvanceGuide(bot, run);
                    step = CurrentGuideStep(run);
                    continue;
                }
            }

            // The run asks its *party hold* before it walks. A
            // real player who cannot follow stops the march where it stands -
            // the walk is as much an advance as the pull is, and "not move
            // anymore until the player comes closer" is about exactly this -
            // while a *bot* straggler has never held the walk and still does not
            // (`PartyHoldHolds`' own `beforeWalk` rule).
            switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/true, movementOverridden))
            {
                case PartyHoldDecision::Advance:
                    break;
                case PartyHoldDecision::Hold:
                    return false;
                case PartyHoldDecision::Left:
                    return true;
            }

            // A guided walk clears its way. While the step's
            // point is still ahead, what stands on the way - a fightable hostile
            // within `Bot.Dungeon.WalkClearRange` of the puller and in its line
            // of sight, i.e. what aggros on a party walking past it - heads the
            // pull (its pack is the whole linked group around that head, whatever
            // the range or sight) and is pulled first, through the same pull path as any other pack (the gather
            // hold, the pull row, `OpenOn`). Candidates the density gate refused
            // all of hold the walk where it stands instead of marching the party
            // on into them; with nothing on the way the walk goes on as before.
            // A dungeon gate (`bot_dungeon_gate`) holds the step that kills its boss: the walk and the walk
            // clear aim at the gate's next spawn, and the member nearest it uses it.
            GateTarget gate;
            bool const gateActive = GateEval(bot, run, *step, now, gate);
            BotGuideStep const& walkStep = SpawnAnchoredStep(bot, run, *step);
            if (walkClearRange > 0.0f && !IsCrossing(bot) && (gateActive ? !gate.Arrived : GuideStepAhead(bot, run, walkStep)))
            {
                uint32 refusedOnTheWay = 0;
                target = PickNextPack(bot, run, density, pack, walkClearRange, /*onTheWay=*/true, &refusedOnTheWay);

                if (target)
                {
                    // The walk's point move is still in flight from earlier
                    // ticks: stop it here, so the gather hold below waits with
                    // the puller standing in front of the pack, not walking in.
                    HoldAnchor(bot, movementOverridden);
                    picker = "walk_clear";
                    break;
                }

                // A navigation-link hop took the tick.
                if (IsCrossing(bot))
                    return false;

                // Only a refusal that ends by itself holds the walk (the puller's
                // health, the creatures already fighting the party), and while
                // it holds the party is fighting or healing, not stuck: the
                // walk's progress clock is kept, as it is for a pack in hand. A
                // crowded cluster (`max_nearby`) stays crowded, so it is not
                // counted and the walk goes on as it did before the walk clear.
                // Once the engaged hold's bound is spent (creatures
                // fighting the party that nobody can reach), the walk goes on.
                if (refusedOnTheWay && !run.EngagedHoldGaveUp)
                {
                    run.GuideProgressMs = now;
                    HoldAnchor(bot, movementOverridden);
                    EmitPullHeld("density", "walk_clear", walkClearRange);
                    return false;
                }
            }

            // On a shelter in the calm the tank starts the walk only when the next shelter along the path is reached
            // before the hazard; until then it holds where it stands.
            if (ShelterLeaveHolds(bot, run, now, nullptr))
            {
                run.GuideProgressMs = now;
                HoldAnchor(bot, movementOverridden);
                return false;
            }

            // The step's encounter boss waits for its room before the walk reaches it: the walk's point can stand
            // inside the boss's reach, so the room's trash is pulled from where the walk is once the boss is near. The
            // step's own `path` waypoints are walked first: each leads the walk clear to a pack of its own, and the room
            // is the last leg's.
            if (!gateActive && !IsCrossing(bot) && &GuideWalkTarget(run, walkStep) == &walkStep)
            {
                bool refused = false;
                Creature* const trash = PickBossRoomTrashAhead(bot, run, walkStep, density, pack, refused);
                if (trash)
                {
                    HoldAnchor(bot, movementOverridden);
                    target = trash;
                    picker = "boss_room";
                    break;
                }
                if (IsCrossing(bot))
                    return false;
                if (refused && BossRoomHolds())
                    return false;
            }

            if (gateActive ? GateAct(bot, run, gate, now, movementOverridden) : WalkToGuideStep(bot, run, walkStep, now, movementOverridden))
                return false;

            bool bossRoom = false;
            bool bossRoomHold = false;
            target = PickGuideTarget(bot, run, walkStep, density, pack, &bossRoom, &bossRoomHold);
            // The boss's room holds a pack the density gate refused: the boss waits with it, bounded.
            if (target && bossRoomHold && BossRoomHolds())
                return false;
            if (target)
                picker = bossRoom ? "boss_room" : "guide";
            // A navigation-link hop toward a guide head took the tick.
            else if (IsCrossing(bot))
                return false;
            break;
        }
    }

    if (!target)
    {
        target = PickNextPack(bot, run, density, pack, pullRangeYards);
        if (target)
            picker = "proximity";

        // An encounter boss the proximity finder heads waits for its room as a guide head does (`PickGuideTarget`).
        if (target && IsEncounterBoss(target))
        {
            std::vector<ObjectGuid> roomPack;
            bool refused = false;
            if (Creature* trash = PickBossRoomTrash(bot, run, target, pack, density, roomPack, refused))
            {
                target = trash;
                pack = std::move(roomPack);
                picker = "boss_room";
            }
            else if (refused && BossRoomHolds())
                return false;
        }
    }

    // Route fallback: with no compiled guide order left -
    // the guide is exhausted, or the map has none - and no fightable creature
    // within `Bot.Dungeon.PullRange`, the run advances along the instance route
    // instead of holding where it stands. Once a hostile comes within the pull
    // range, the proximity picker above takes over again. The key's off arm
    // (Bot.Dungeon.Route.Enabled = 0) skips this entirely and keeps the plain
    // hold. A `nopath` commit inside `PickNextPack` above owns the tick:
    // with `IsCrossing(bot)` true the fallback is skipped so it cannot emit its
    // own `MovePoint` over the hop's just-installed spline.
    bool leftRun = false;
    if (!target && !IsCrossing(bot) && !CurrentGuideStep(run) && RouteFallbackEnabled()
        && AdvanceRoute(bot, run, now, movementOverridden, leftRun))
        return leftRun;

    if (!target)
    {
        EmitPullHeld(density.Refused ? "density" : "no_candidate", "proximity", float(pullRange));
        return false;
    }

    // The run's *party hold*, in one place: the pull
    // waits for the party. A person in it is waited for on her own terms - closer
    // (she has to be able to follow), called back in party chat, and waited out
    // for minutes before the run gives up - and a bot straggler on the gather
    // terms it has always had: 30 yd and 45 s, after which the pull opens without
    // it and the assist re-acquires whoever catches up. Both live in
    // `PartyHoldHolds`, asked here at the gather check's place.
    switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/false, movementOverridden,
        /*engaged=*/std::string_view(picker) == "engaged"))
    {
        case PartyHoldDecision::Advance:
            break;
        case PartyHoldDecision::Hold:
            return false;
        case PartyHoldDecision::Left:
            return true;
    }

    run.WaitLogMs = 0;
    run.NoPackLogMs = 0;
    run.BossRoomHoldSinceMs = 0;
    run.BossRoomHoldGaveUp = false;

    // On a shelter in the calm the tank opens a pack only when the walk to it and back ends before the hazard.
    if (std::string_view(picker) != "engaged" && ShelterLeaveHolds(bot, run, now, target))
    {
        if (run.Guided)
            run.GuideProgressMs = now;
        HoldAnchor(bot, movementOverridden);
        return false;
    }

    // A patrol or wanderer whose path or wander area reaches the planned fight is pulled alone first when it
    // stands clear of everything else, or the pull waits for it to walk away. A fight already under way is not held.
    if (std::string_view(picker) != "engaged")
    {
        if (!PatrolGate(bot, run, density, target, pack, picker, now))
        {
            if (run.Guided)
                run.GuideProgressMs = now;
            HoldAnchor(bot, movementOverridden);
            return false;
        }
    }
    run.PatrolWaitRoamer = ObjectGuid::Empty;
    run.PatrolWaitSinceMs = 0;
    run.PatrolWaitEvalMs = 0;
    run.PatrolWaitTotalSinceMs = 0;
    run.PatrolWaitDone.clear();
    run.PatrolInPack.clear();

    // A boss pull opens after the pre-pull phase: the countdown, the members' openers timed to land at the pull.
    if (std::string_view(picker) != "engaged")
        if (Creature* const boss = target->ToCreature(); boss && IsEncounterBoss(boss) && !boss->IsInCombat()
            && ((run.PrePullBoss == boss->GetGUID() && run.PrePullEndMs) || !(run.PrePullWalkIn = false))
            && PrePullHolds(bot, run, boss, now, movementOverridden))
        {
            if (run.Guided)
                run.GuideProgressMs = now;
            return false;
        }

    // The pack the pull commits to holds only the creatures the puller can reach - the head's own reach
    // test, once per commit, on every other member (the creatures already fighting the party are kept: they are in
    // the fight whatever the pull does). The re-open (`NearestAlivePackMember`) never opens on one left out.
    DropUnreachableMembers(bot, run, target, pack, density.EngagedGuids);

    // A pack of a chained pull the guide names takes the chain's other creatures: the tank gathers them before the
    // party engages. Never while the party fights already, nor on a ranged pull.
    if (std::string_view(picker) != "engaged" && run.RangedPullTarget != target->GetGUID())
    {
        bool fighting = false;
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMapId() == run.MapId
                    && member->IsAlive() && member->IsInCombat())
                    fighting = true;
        if (!fighting)
            ChainBegin(bot, run, pack, now);
    }

    ++run.Pulls;
    run.Pack = std::move(pack);
    run.PackAlive.clear();
    run.PackHealth.clear();
    for (ObjectGuid const& guid : run.Pack)
    {
        run.PackAlive[guid] = true;
        Creature const* const seeded = ObjectAccessor::GetCreature(*bot, guid);
        run.PackHealth[guid] = seeded && seeded->IsAlive() ? seeded->GetHealth() : 0;
    }
    run.PackClearedLogged = false;
    run.PackClearedMs = 0;
    run.PackStartedMs = now;
    run.PackIdleMs = 0;
    run.PackLastTickMs = now;
    run.PackEngaged = false;
    run.PackWalkClear = std::string_view(picker) == "walk_clear";
    if (std::string_view(picker) == "guide")
        run.PackLinked = run.PackLinkedPuller = uint32(run.Pack.size());

    // The gather state at the moment the pull opens, and the committed pack by spawn id.
    float gatherWorstYd = 0.0f;
    std::string gatherWorstName;
    bool gatherAllSight = true;
    uint32 gatherLiving = 0;
    MeasureGather(bot, run, gatherWorstYd, gatherWorstName, gatherAllSight, gatherLiving);
    std::string packSpawns;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
            packSpawns += Trinity::StringFormat("{}{}", packSpawns.empty() ? "" : ",", member->GetSpawnId());

    std::string healerManaName;
    float const healerMana = HealerManaFloor(bot, run, healerManaName);
    // How the healers' hold gated this pull: `in_combat` (a member was fighting when it was picked: the fight is
    // already on and no hold applies), `gave_up` (the hold ran out for this pull), else `ready`; and the healers
    // below their `ready` line as it opens.
    bool partyInCombat = false;
    uint32 healersNotReady = 0;
    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
                continue;
            partyInCombat = partyInCombat || member->IsInCombat();
            if (!IsRealPlayer(member) && sBotRotationMgr->IsPartyHealer(member) && !sBotRotationMgr->IsReadyForCombat(member))
                ++healersNotReady;
        }
    char const* const healerGate = partyInCombat ? "in_combat" : run.HealerHoldSpentPull + 1 == run.Pulls ? "gave_up" : "ready";
    RunRow("pull", "pull", bot, run.Group, run.InstanceId).Str("result", "pulling").Str("picker", picker).UInt("entry", target->GetEntry())
        .Str("name", target->GetName()).UInt("pack", run.Pack.size()).UInt("linked", run.PackLinked)
        .UInt("linked_puller_pool", run.PackLinkedPuller).UInt("pull_n", run.Pulls)
        .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY())
        .Real("target_yd", bot->GetDistance(target)).Real("tank_hp_pct", bot->GetHealthPct())
        .Real("gather_worst_yd", gatherWorstYd).Str("gather_worst", gatherWorstName).Bool("gather_all_sight", gatherAllSight)
        .UInt("gather_living", gatherLiving).Real("gather_radius", std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PartyGatherRadius", BOT_DUNGEON_GATHER_RADIUS)))
        .Bool("gather_timed_out", run.PullGather.TimedOut).Str("pack_spawns", packSpawns)
        .Real("healer_mana_min", healerMana).Str("healer_mana_min_name", healerManaName)
        .Str("healer_gate", healerGate).UInt("healers_not_ready", healersNotReady)
        .Json("refused", PullRefusalJson(run.PullRefused)).Emit();
    run.PullRefused.clear();

    run.AddsSeen.clear();
    PickHoldSpot(bot, run, target);
    if (run.ChainGathering && run.HoldSpotSet)
    {
        run.ChainStopX = run.HoldX;
        run.ChainStopY = run.HoldY;
        run.ChainStopZ = run.HoldZ;
    }

    // A ranged pull: the tank's taunt brings the creature to where the party stands, and the tank does not walk to it.
    run.PackRanged = run.RangedPullTarget == target->GetGUID();
    run.RangedPullTarget = ObjectGuid::Empty;
    if (run.PackRanged)
    {
        run.PackWalkClear = true;
        run.RangedPullDone.insert(target->GetGUID());
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        if (run.RangedPullPointTarget == target->GetGUID())
        {
            run.RangedPullPointTarget = ObjectGuid::Empty;
            run.RangedPullWalking = true;
            TC_LOG_INFO("bots", "Bot '{}' ranged pull: {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) out of sight, walking to the sight point ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd away",
                bot->GetName(), target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
                target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), run.RangedPullX, run.RangedPullY, run.RangedPullZ,
                bot->GetExactDist(run.RangedPullX, run.RangedPullY, run.RangedPullZ));
            RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "walking")
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).Real("target_yd", bot->GetExactDist(target))
                .Real("x", run.RangedPullX).Real("y", run.RangedPullY).Real("z", run.RangedPullZ)
                .Real("point_yd", bot->GetExactDist(run.RangedPullX, run.RangedPullY, run.RangedPullZ)).Emit();
            RangedPullWalkStep(bot, run);
            return false;
        }
        run.RangedPullWalking = false;
        if (!RangedPullTaunt(bot, run, target))
            RangedPullGiveUp(bot, run, target, "taunt_failed");
        return false;
    }

    OpenOn(bot, target, movementOverridden);
    return false;
}

bool BotDungeonMgr::EncounterInProgress(Player* bot) const
{
    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return false;

    InstanceScript* const script = instance->GetInstanceScript();
    return script && script->IsEncounterInProgress();
}

bool BotDungeonMgr::WipeReformed(Player* bot, Run const& run) const
{
    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

    Group* const group = bot->GetGroup();
    if (!group)
        return true;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        // At the entrance = within the radius and on its floor (the entrance is where a member stood).
        if (!BotTravelMgr::InReach(member, run.EntranceX, run.EntranceY, run.EntranceZ, radius))
            return false;
    }

    return true;
}

bool BotDungeonMgr::UpdateWipe(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // The ending phase owns the run's last ticks, and R8's stand-down reuses the
    // same departure: a wipe on the way out is not something to recover from.
    if (run.Ending)
        return false;

    int32 const wipeDeaths = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeDeaths", BOT_DUNGEON_WIPE_DEATHS);

    // 0 = the policy is off and today's behaviour stands: the party fights on
    // whatever the count is (the A/B's control arm). A `.reload config` that turns
    // it off under a live wipe opens the latch rather than leaving the party
    // disengaged for ever.
    if (wipeDeaths <= 0)
    {
        run.Wipe = false;
        run.WipeShape = -1;
        run.WipeStrand.clear();
        run.DeathTimes.clear();
        return false;
    }

    // Decision w1's second half: the deaths inside a rolling window, kept on
    // `run.DeathTimes` by the death transition. Pruned here as well as there, so
    // a window narrowed by a `.reload config` takes effect on the next tick. 0
    // measures no window at all: `windowDeaths` stays 0 and the trigger is the
    // live count alone (the pre-w1 behaviour).
    int32 const wipeWindowSeconds = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeWindowSeconds", BOT_DUNGEON_WIPE_WINDOW_SECONDS);
    uint32 windowDeaths = 0;
    if (wipeWindowSeconds > 0)
    {
        uint32 const windowMs = uint32(wipeWindowSeconds) * 1000u;
        while (!run.DeathTimes.empty() && getMSTimeDiff(run.DeathTimes.front(), now ? now : 1) > windowMs)
            run.DeathTimes.pop_front();
        windowDeaths = uint32(run.DeathTimes.size());
    }

    uint32 const members = run.MembersOnMap;

    // The reference's own test and its own scaling: the *live* count of members
    // dead on the run's map, against `max(3, members / 2)` above five members and
    // the key's value at or below. A party of fewer than three cannot wipe in any
    // useful sense - there is nobody left to re-form with.
    uint32 const threshold = members > 5
        ? std::max<uint32>(uint32(wipeDeaths), members / 2)
        : uint32(wipeDeaths);

    if (!run.Wipe)
    {
        if (members < 3 || (run.DeadOnMap < threshold && windowDeaths < threshold))
            return false;

        bool const encounter = EncounterInProgress(bot);

        run.Wipe = true;
        run.WipeSinceMs = now ? now : 1;
        run.WipeShape = -1;
        run.WipeLogMs = 0;
        run.WipeStrand.clear();
        ++run.WipeRecoveries;

        RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "detected").UInt("dead", run.DeadOnMap)
            .UInt("members", members).UInt("window_deaths", windowDeaths).Int("window_s", wipeWindowSeconds)
            .Bool("encounter", encounter).UInt("wipe_n", run.WipeRecoveries).Emit();
    }

    // The guide's give-up clocks are wall-clock and know nothing about a retreat:
    // left running, the walk back to the entrance would time a boss step out
    // (`Bot.Dungeon.GuideWalkTimeoutSeconds`) and the run would skip it. The
    // arrival hold is reset for the same reason - the entrance is not the step's
    // point, and holding there must not finish the step.
    run.GuideStepMs = now;
    run.GuideProgressMs = now;
    run.GuideBestDistance = 0.0f;
    run.GuideInPlaceMs = 0;

    // The latch opens when the wipe is over. A bot's corpse recovery stands it up
    // in four seconds, so a zero count alone is not enough in either shape. After a
    // *regroup* the party would pull again from inside the camp it is walking out
    // of, so the survivors have to have re-formed at the entrance first. A
    // *disengage* is over only when the encounter has ended (the boss reset or
    // died) and every living member stands at the entrance: closing it while the
    // fight runs hands the revived members back to the follow, which walks them
    // to the sealed arena door. Once the encounter has reset, a member away from
    // the entrance goes through `WipeRegroup`, which walks it back, and R8's
    // bound still ends a wipe that never resolves.
    bool const wipeOver = run.WipeShape == 1 ? WipeReformed(bot, run)
        : run.WipeShape == 0 ? (!EncounterInProgress(bot) && WipeReformed(bot, run))
        : true;

    if (run.DeadOnMap == 0 && wipeOver)
    {
        float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

        RunRow("wipe", "recover", bot, run.Group, run.InstanceId).Str("result", "regrouped")
            .Real("seconds", run.WipeSinceMs ? getMSTimeDiff(run.WipeSinceMs, now) / 1000.0 : 0.0).Real("radius", radius)
            .UInt("wipe_n", run.WipeRecoveries).Emit();

        run.Wipe = false;
        run.WipeShape = -1;
        run.WipeLogMs = 0;
        run.WipeStrand.clear();
        // The regroup is a new between-fights moment: the healers' hold runs again (a hold spent before the pull
        // that wiped does not carry over), on the next pick or, with the wiped pack still committed, on its re-open.
        run.HealerHoldSinceMs = 0;
        run.HealerHoldSpentPull = std::numeric_limits<uint32>::max();
        run.HealerHoldReopen = !run.Pack.empty();
        // The deaths that opened this latch are consumed by it. Left on the book,
        // the window that triggered the wipe still holds them the tick the latch
        // closes - and since the close fires the moment nobody is down, the same
        // batch would re-open the latch every tick, racking `WipeRecoveries` up to
        // R8's bound within seconds (the shipped revive-on config disperses the
        // corpses far faster than the window drains). A closed wipe is over: the
        // next one needs fresh deaths inside the window.
        run.DeathTimes.clear();
        return false;
    }

    // R8, the bound: a wipe may not hold the run for ever. Past
    // `Bot.Dungeon.WipeRecoverySeconds` in the wipe, or after
    // `Bot.Dungeon.WipeMaxRecoveries` wipes, the run *ends* - the reference's own
    // intent ("the run ends instead of dying forever"), in the one form an instance
    // allows, because its death-spiral escape is excluded from instances by its own
    // design. The departure is the ending phase's own path.
    uint32 const recoverySeconds = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.WipeRecoverySeconds", BOT_DUNGEON_WIPE_RECOVERY_SECONDS)));
    int32 const maxRecoveries = sConfigMgr->GetIntDefault("Bot.Dungeon.WipeMaxRecoveries", BOT_DUNGEON_WIPE_MAX_RECOVERIES);

    bool const outOfTime = recoverySeconds && run.WipeSinceMs
        && getMSTimeDiff(run.WipeSinceMs, now) >= recoverySeconds * 1000u;
    bool const outOfWipes = maxRecoveries > 0 && run.WipeRecoveries > uint32(maxRecoveries);

    if (outOfTime || outOfWipes)
    {
        Group* const group = bot->GetGroup();
        if (!group)
            return false;

        ObjectGuid const groupGuid = run.Group;
        uint32 const mapId = run.MapId;

        std::vector<ObjectGuid> present;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member->IsInWorld() && member->GetMapId() == mapId)
                present.push_back(member->GetGUID());
        }

        if (present.empty())
            return false;

        std::string const how = outOfWipes
            ? Trinity::StringFormat("{} wipe(s) of the run, over Bot.Dungeon.WipeMaxRecoveries = {}",
                run.WipeRecoveries, uint32(std::max(0, maxRecoveries)))
            : Trinity::StringFormat("{:.0f} s in the wipe, past Bot.Dungeon.WipeRecoverySeconds = {}",
                getMSTimeDiff(run.WipeSinceMs, now) / 1000.0f, recoverySeconds);

        std::string const why = Trinity::StringFormat(
            "the run stood down on its wipe policy: {} of {} member(s) are dead on map {} and {} - the run ends instead of regrouping again",
            run.DeadOnMap, run.MembersOnMap, run.MapId, how);

        // Every member's tick reaches this until the queued leave drains; the stand-down is written once.
        if (!run.EndWritten)
        {
            run.EndedBy = "wipe_policy";
            RunRow("wipe", "recover", bot, run.Group, run.InstanceId).Str("result", "stood_down").Str("why", why)
                .UInt("members", present.size()).UInt("wipe_n", run.WipeRecoveries).Bool("out_of_wipes", outOfWipes).Emit();
            WriteRunEnd(run, why, bot);
        }

        // `run` must not be touched after this: a member's next tick may close it.
        sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
        return true;
    }

    // A downed member's tick owns the policy above and nothing below it (a wiped
    // party's last member). The latch and the recovery bound are exactly what must keep
    // running when the whole party is down - a wiped party has no living tick
    // left - but the two *shapes* need what only a living member has: the assist
    // to stop feeding the fight, and the movement to walk back to the entrance.
    // `movementOverridden` is true on this path, so the retreat must not be
    // issued either.
    if (!bot->IsAlive())
        return false;

    // The reference's two shapes of a wipe, split on the encounter state. While an
    // encounter is in progress the answer is *disengage* - a bot that keeps swinging
    // at a boss which has already killed three of five is only feeding it; with no
    // encounter in progress it is *re-form at the entrance*, so the corpses come
    // back to a party rather than trickling into the camp one at a time.
    if (EncounterInProgress(bot))
    {
        if (run.WipeShape != 0 || !run.WipeLogMs || getMSTimeDiff(run.WipeLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            // A row on the shape's change only (the relog clock still paces the shape itself).
            if (run.WipeShape != 0)
                RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "disengage").UInt("dead", run.DeadOnMap)
                    .UInt("members", members).Real("seconds", run.WipeSinceMs ? getMSTimeDiff(run.WipeSinceMs, now) / 1000.0 : 0.0)
                    .UInt("wipe_n", run.WipeRecoveries).Emit();
            run.WipeShape = 0;
            run.WipeLogMs = now;
        }

        return false;
    }

    return WipeRegroup(bot, run, now, movementOverridden);
}

void BotDungeonMgr::UpdateWipeDowned(Player* bot, Run& run, uint32 now)
{
    // The wipe's own book first: the latch (in and out) and R8's bound, which is
    // the whole reason this tick exists - a run whose last member just died must
    // still be able to reach its summary. `UpdateWipe` stops before the shapes for
    // a downed caller, so nothing here moves the corpse.
    if (UpdateWipe(bot, run, now, /*movementOverridden=*/true))
        return;

    // The ending phase is the other book that a living member's tick would otherwise own. `UpdateEnding` holds while the run's last pack is still being
    // credited, so this is a no-op for a party that died mid-ending with the pack
    // still standing - but once that pack is paid (or the run ended without one)
    // every member must still be taken out, however they are.
    if (run.Ending)
    {
        FinishLinkedGuideSteps(bot, run, now);
        UpdateEnding(bot, run, now);
    }
}

void BotDungeonMgr::FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now)
{
    // The final boss's death enters the ending phase in the same tick, before the guide loop runs again,
    // so the order linked to that boss would never get its `done` row. The run's tank says it here.
    if (!run.Guided || !run.Guide || run.Tank != bot->GetGUID())
        return;

    for (uint32 guard = 0; guard < 8; ++guard)
    {
        BotGuideStep const* step = CurrentGuideStep(run);
        DungeonEncounterEntry const* encounter = nullptr;
        if (!step || !GuideStepDone(bot, run, *step, now, encounter) || !encounter)
            return;

        auto doneRow = DungeonGuideRow("done", bot, run.Guide->Key, *step, run.Group, run.InstanceId);
        doneRow.UInt("ms", run.GuideStepMs ? getMSTimeDiff(run.GuideStepMs, now) : 0);
        doneRow.UInt("encounter", encounter->ID).Str("encounter_name", encounter->Name[LOCALE_enUS]).Str("by", "encounter");
        doneRow.Emit();
        AdvanceGuide(bot, run);
    }
}

bool BotDungeonMgr::WipeRegroup(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    // The point to re-form at is the run's own entrance. Without one (a map that
    // changed under the run, or a party the run has not seen on its own map yet)
    // there is nowhere to retreat to, and the wipe is only the pull hold and the
    // count.
    if (!run.EntranceMap || run.EntranceMap != run.MapId)
        return false;

    // A member still trading blows with the pack is not walked out from under its
    // fight: the disengage stopped the assist, but a mob can pull a bot back in,
    // and this member is the one thing the retreat must not break. It is not
    // stranded either - R7's clocks only run for a member that is trying to walk.
    if (Unit* const victim = bot->GetVictim())
        if (std::find(run.Pack.begin(), run.Pack.end(), victim->GetGUID()) != run.Pack.end())
            return false;

    float const radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WipeRegroupRadius", BOT_DUNGEON_WIPE_REGROUP_RADIUS));

    float const dx = bot->GetPositionX() - run.EntranceX;
    float const dy = bot->GetPositionY() - run.EntranceY;
    float const distance = std::sqrt(dx * dx + dy * dy);

    // Back = within the radius and on the entrance's floor (BotTravelMgr::InReach).
    if (BotTravelMgr::InReach(bot, run.EntranceX, run.EntranceY, run.EntranceZ, radius))
    {
        // Back at the entrance: this member's walk (and R7's clock on it) is done.
        run.WipeStrand.erase(bot->GetGUID());
        return false;
    }

    // The line, on the shape's transition and then periodically: it names the point
    // the party is re-forming at and how far there is to go.
    if (run.WipeShape != 1 || !run.WipeLogMs || getMSTimeDiff(run.WipeLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
    {
        // A row on the shape's change only.
        if (run.WipeShape != 1)
            RunRow("wipe", "wipe", bot, run.Group, run.InstanceId).Str("result", "regroup").UInt("dead", run.DeadOnMap)
                .UInt("members", run.MembersOnMap).Real("distance", distance).Real("radius", radius)
                .UInt("wipe_n", run.WipeRecoveries).Emit();
        run.WipeShape = 1;
        run.WipeLogMs = now;
    }

    // A member that cannot get to the entrance is relocated
    // there, on the reference's own two clocks - `kStrandStuckMs` for a path the
    // pathfinder refuses, `kStrandHardStuckMs` for a path it makes no progress
    // along. The wipe's own recovery bound stays the outer limit: past it the run
    // ends instead of chasing a straggler for ever.
    Run::StrandClock& strand = run.WipeStrand[bot->GetGUID()];
    if (!strand.ProgressMs)
        strand.ProgressMs = now ? now : 1;

    if (strand.BestYards <= 0.0f || distance < strand.BestYards - 0.5f)
    {
        strand.BestYards = distance;
        strand.ProgressMs = now ? now : 1;
    }

    if (!strand.ProbeMs || getMSTimeDiff(strand.ProbeMs, now) >= BOT_DUNGEON_WIPE_STRAND_PROBE_MS)
    {
        strand.ProbeMs = now ? now : 1;

        PathGenerator path(bot);
        bool reachable = path.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            run.EntranceX, run.EntranceY, run.EntranceZ);

        if (reachable)
        {
            PathType const type = path.GetPathType();
            reachable = !(type & (PATHFIND_NOPATH | PATHFIND_BLANK));
        }

        uint32 const stuckMs = getMSTimeDiff(strand.ProgressMs, now);

        if ((!reachable && stuckMs >= BOT_DUNGEON_WIPE_STRAND_STUCK_MS)
            || stuckMs >= BOT_DUNGEON_WIPE_STRAND_HARD_STUCK_MS)
        {
            // A corpse is the only thing a teleport cannot move; an alive member can
            // walk, so this is the reference's own `near_teleport_to` used on the one
            // member that cannot.
            // The entrance's own floor (where a member stood), not the terrain's top over it.
            float const z = run.EntranceZ;

            RunRow("wipe", "recover", bot, run.Group, run.InstanceId, "framework").Str("result", "relocated")
                .Real("stuck_s", stuckMs / 1000.0).Bool("reachable", reachable).Emit();

            bot->NearTeleportTo(run.EntranceX, run.EntranceY, z, bot->GetOrientation());
            run.WipeStrand.erase(bot->GetGUID());
            return true;
        }
    }

    if (movementOverridden)
        return true;

    // The same walk `WalkToGuideStep` uses: a point move, so no attack is opened
    // (this is a retreat, not a pull), and only when the bot is not already walking
    // one - a retreat re-issued every tick would restart its own path.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
    {
        // The entrance's own floor (where a member stood), not the terrain's top over it.
        float const z = run.EntranceZ;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_retreat"))
            BotSteer::MoveTo(bot, run.EntranceX, run.EntranceY, z, "dungeon_retreat");
    }

    return true;
}

BotDungeonMgr::PullDensity BotDungeonMgr::MeasurePullDensity(Player* bot, Run const& run) const
{
    PullDensity density;
    density.MaxEngaged = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullMaxEngaged", BOT_DUNGEON_PULL_MAX_ENGAGED)));
    density.MaxNearby = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PullMaxNearby", BOT_DUNGEON_PULL_MAX_NEARBY)));
    density.MinHealthPct = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullMinHealthPct", float(BOT_DUNGEON_PULL_MIN_HEALTH_PCT)));
    density.Radius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", BOT_DUNGEON_PACK_RADIUS));
    density.HealthPct = bot->GetHealthPct();

    // Live engagement: what is *already* fighting the party, read from the
    // attackers the core itself tracks (`Unit::getAttackers`), so "engaged" means
    // exactly what the combat code means by it and cannot drift from the fight.
    // Counted per creature, not per attacking member: three members hitting one
    // mob is one attacker, not three.
    auto count = [&density](Player* member)
    {
        if (!member)
            return;

        for (Unit* attacker : member->getAttackers())
        {
            Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
            if (!IsFightableHostile(member, creature))
                continue;

            if (density.EngagedGuids.insert(creature->GetGUID()).second)
                ++density.Engaged;
        }
    };

    Group* const group = bot->GetGroup();
    if (!group)
    {
        count(bot);
        return density;
    }

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        count(member);
    }

    return density;
}

std::string BotDungeonMgr::PullDensity::Refusal(Player* bot, Creature const* candidate) const
{
    if (!candidate)
        return std::string();

    // The candidate that is *already* in the party's fight is not an addition:
    // the run is committed to it by the assist whatever the puller decides, so
    // the gate opens on it. The caps below pace *new* engagement, which is what
    // a dungeon run has to avoid adding to a fight it is already in. (Without this a
    // dungeon whose entrance blob aggros the party on sight passes over every
    // candidate as "already fighting the party".)
    if (EngagedGuids.count(candidate->GetGUID()) != 0)
        return std::string();

    ++Refused;

    if (MinHealthPct > 0.0f && HealthPct < MinHealthPct)
        return Trinity::StringFormat("the run's puller is at {:.0f}% health, under Bot.Dungeon.PullMinHealthPct = {:.0f} (the pull opens once it has healed)",
            HealthPct, MinHealthPct);

    if (MaxEngaged && Engaged >= MaxEngaged)
        return Trinity::StringFormat("{} creature(s) are already fighting the party, at Bot.Dungeon.PullMaxEngaged = {} (the pull opens once they are down)",
            Engaged, MaxEngaged);

    if (!MaxNearby || Radius <= 0.0f)
        return std::string();

    // The density: the *un-engaged* hostiles that would join this pull, within
    // the pull's own reach (`Bot.Dungeon.PackRadius` - the cluster the pull drags
    // in). The candidate is one of them (it cannot be engaged yet: the pull has
    // not opened), which is what makes the count comparable with the cluster
    // sizes of a room.
    struct AroundCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;
        std::set<ObjectGuid> const* Engaged;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature) || Engaged->count(creature->GetGUID()) != 0)
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, candidate->GetPositionX(), candidate->GetPositionY(), Radius * Radius, &EngagedGuids };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(candidate->GetPositionX(), candidate->GetPositionY(), bot->GetMap(), searcher, Radius);

    uint32 const hostiles = uint32(nearby.size());
    if (hostiles > MaxNearby)
        return Trinity::StringFormat("{} un-engaged hostile(s) stand within {:.0f} yd of it, over Bot.Dungeon.PullMaxNearby = {}",
            hostiles, Radius, MaxNearby);

    return std::string();
}

void BotDungeonMgr::LogPullRefusal(Player* bot, Creature const* creature, std::string const& why) const
{
    if (!creature)
        return;

    // A refusal writes no row of its own (it fires per candidate per tick); it is counted per reason on the
    // bot's run and the counts go on the next `Group.pull.pull` row (`refused`).
    if (BotRunRef const run = BotRunRef::OfBot(bot->GetGUID()))
        ++run->PullRefused[PullRefusalKey(why)];
}

Creature* BotDungeonMgr::PickNextPack(Player* bot, Run& run, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, float range, bool onTheWay, uint32* densityRefused, bool engagedOnly)
{
    BotPerf::Scope const perfScope(BotPerf::Id::DungeonPickNextPack);
    if (range <= 0.0f)
        return nullptr;

    float const packRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", BOT_DUNGEON_PACK_RADIUS));
    uint32 const maxPack = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.MaxPackSize", BOT_DUNGEON_MAX_PACK)));

    // Where the pull is searched from: a human in the party is the centre of it -
    // the puller must not drag the party away from her - and otherwise it is the
    // puller itself, which is where the party has gathered. The walk's own
    // search (`onTheWay`) is always the puller's: it is the puller that walks
    // into whatever stands on the way.
    float searchX = bot->GetPositionX();
    float searchY = bot->GetPositionY();

    if (Group* const group = onTheWay ? nullptr : bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
            {
                searchX = member->GetPositionX();
                searchY = member->GetPositionY();
                break;
            }
        }

    // Every fightable creature of the instance around the search point. The scan
    // is the quest layer's own (a `UnitListSearcher` over the map's cells), so
    // "what is around" means the same thing in both places.
    struct PackCandidateCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature))
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, searchX, searchY, range * range };

    std::vector<Unit*> candidates;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), candidates, check);
    Cell::VisitAllObjects(searchX, searchY, bot->GetMap(), searcher, range);

    // On the walk, only what the puller can *see* is on the
    // way - the creature that aggros on a party walking past it. A prisoner
    // behind its cell wall is not, and neither joins a pack nor heads one.
    // A creature out of sight whose own harmful aura covers the ground round the puller (a periodic-trigger aura,
    // BotHazard::GetCreatureHazardRadius) is on the way too: the hazard layer steps the puller back out of that ground
    // every time the walk leads it in, and only its death clears the way.
    // A creature out of sight that stands below the puller's floor (in a pit under a ledge the walk passes) is kept
    // aside: when nothing in sight is left on the way, the ranged pull taunts it from a point that sees it.
    std::vector<Unit*> belowSight;
    if (onTheWay)
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
            [bot, &belowSight](Unit* unit)
            {
                if (bot->IsWithinLOSInMap(unit))
                    return false;
                Creature* const creature = unit->ToCreature();
                float radius = 0.0f;
                bool const drop = !creature || !BotHazard::GetCreatureHazardRadius(creature, radius)
                    || bot->GetExactDist2d(creature) > radius + BOT_DUNGEON_HAZARD_AURA_WAY_YD;
                if (drop && creature && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE)
                    && creature->GetPositionZ() < bot->GetPositionZ() - BOT_DUNGEON_RANGED_PULL_BELOW_YD)
                    belowSight.push_back(unit);
                return drop;
            }), candidates.end());

    // A creature the puller dropped as unreachable and never engaged is neither a head, a pack member nor
    // the first on a path (a patrol on the way was picked and given up ten times in a second).
    candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
        [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), candidates.end());

    // The cluster a candidate is the head of: the fightable creatures standing
    // within `Bot.Dungeon.PackRadius`. The pack is what the pull actually draws
    // in: `Bot.Dungeon.MaxPackSize` now *bounds* the members this pull commits to
    // (nearest first) rather than refusing the pull, and the pass-over decision is
    // the density gate's (`PullDensity`), taken per candidate below.
    uint32 const probes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PackProbes", BOT_DUNGEON_PACK_PROBES)));

    // Nearest first: the pull is the closest eligible pack the puller can
    // actually walk to, so the near candidates are the ones worth probing.
    std::sort(candidates.begin(), candidates.end(), [searchX, searchY](Unit const* left, Unit const* right)
    {
        auto const distanceSq = [searchX, searchY](Unit const* unit)
        {
            float const dx = unit->GetPositionX() - searchX;
            float const dy = unit->GetPositionY() - searchY;
            return dx * dx + dy * dy;
        };
        return distanceSq(left) < distanceSq(right);
    });

    // The pack a pull commits to (`LinkedPack`): the head, the fightable creatures
    // within `Bot.Dungeon.PackRadius` of it and the ones they call to their side.
    // The pool is gathered around the *head* (`BOT_DUNGEON_LINK_POOL_YARDS`, the
    // way `CollectPackAround` does), not taken from the head candidates: the
    // candidates are limited to the pull range of the puller (and, on the walk, to
    // its line of sight), and a head at that range's edge has its assistants
    // behind it, beyond it. A creature the puller holds as unreachable is not in
    // the pool, and a creature of `run.PullSkip` joins only while it is in combat
    // with a party member. `Bot.Dungeon.MaxPackSize` > 0 trims the pack (it never
    // refuses the pull - a boss's room is one cluster by construction); 0, the
    // default, keeps it whole.
    float const linkPoolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);
    auto const skipFiltered = [&](std::vector<Unit*>& pool, Creature* head)
    {
        if (!onTheWay || run.PullSkip.empty())
            return;

        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](Unit* other)
        {
            if (other == head || !run.PullSkip.count(other->GetGUID()))
                return false;
            if (Group* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (other->IsInCombatWith(reference.GetSource()))
                        return false;
            return true;
        }), pool.end());
    };
    auto const headPool = [&](Creature* head)
    {
        PackCandidateCheck const around{ bot, head->GetPositionX(), head->GetPositionY(), linkPoolRadius * linkPoolRadius };
        std::vector<Unit*> pool;
        Trinity::UnitListSearcher poolSearcher(bot->GetPhaseShift(), pool, around);
        Cell::VisitAllObjects(head->GetPositionX(), head->GetPositionY(), bot->GetMap(), poolSearcher, linkPoolRadius);
        pool.erase(std::remove_if(pool.begin(), pool.end(),
            [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), pool.end());
        skipFiltered(pool, head);
        return pool;
    };
    auto const packOf = [&](Creature* head)
    {
        return LinkedPack(bot, head, headPool(head), packRadius, maxPack);
    };

    // The puller has to be able to *walk* to it. A flat distance does not answer
    // that (the floor above the entrance is a dozen yards away and twenty-three
    // up), so the core's own pathfinder is asked - the same `PathGenerator` a
    // movement generator walks - and a pack no path reaches is passed over like a
    // pack the gate refuses. A path *reaches* the creature when it ends
    // within melee range of it (plus `BOT_DUNGEON_PULL_REACH_YARDS`); a partial
    // path that stops short - a creature on a wall or a floor the mesh does not
    // join - is not one the puller can close on, and walking it only drags the
    // party through whatever lies under it.
    // The path's end is judged where the walk ends (`PullPointReach`: a partial path's appended end at the
    // creature's own height is not), and a creature that walks a waypoint path is reachable only when every node of
    // that path is (`PatrolReachable`).
    // The path test is asked of the same heads tick after tick while the puller stands: an answer is reused for
    // `BOT_DUNGEON_HEAD_REACH_MS` while the puller has not moved and the head has moved at most a walk's distance
    // (`Run::HeadReachCache`).
    uint32 const reachNow = getMSTime();
    auto const reaches = [this, bot, &run, reachNow](Creature* creature, Movement::PointsArray& points)
    {
        BotPerf::Scope const reachScope(BotPerf::Id::DungeonHeadReach);
        float const reachYards = bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS;
        auto const within = [](float ax, float ay, float az, float bx, float by, float bz, float yards)
        {
            float const dx = ax - bx;
            float const dy = ay - by;
            float const dz = az - bz;
            return dx * dx + dy * dy + dz * dz <= yards * yards;
        };

        PullReach reach;
        Run::HeadReachEntry* const cached = [&]() -> Run::HeadReachEntry*
        {
            auto const found = run.HeadReachCache.find(creature->GetGUID());
            if (found == run.HeadReachCache.end())
                return nullptr;
            Run::HeadReachEntry& entry = found->second;
            if (!entry.Ms || getMSTimeDiff(entry.Ms, reachNow) >= BOT_DUNGEON_HEAD_REACH_MS || entry.ReachYards != reachYards)
                return nullptr;
            if (!within(entry.BotX, entry.BotY, entry.BotZ, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
                BOT_DUNGEON_HEAD_REACH_STILL_YARDS))
            {
                BotPerf::CountCall(BotPerf::Id::DungeonHeadReachMoved, true);
                return nullptr;
            }
            if (!within(entry.HeadX, entry.HeadY, entry.HeadZ, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
                BOT_DUNGEON_HEAD_REACH_HEAD_MOVED_YARDS))
            {
                BotPerf::CountCall(BotPerf::Id::DungeonHeadReachMoved, false);
                return nullptr;
            }
            return &entry;
        }();

        if (cached)
        {
            BotPerf::CountActed(BotPerf::Id::DungeonHeadReach);
            reach = PullReach(cached->Reach);
            points.clear();
            points.reserve(cached->Points.size() / 3);
            for (std::size_t i = 0; i + 2 < cached->Points.size(); i += 3)
                points.emplace_back(cached->Points[i], cached->Points[i + 1], cached->Points[i + 2]);
        }
        else
        {
            reach = PullPointReach(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), reachYards, &points);

            if (run.HeadReachCache.size() >= BOT_DUNGEON_HEAD_REACH_KEEP)
                for (auto it = run.HeadReachCache.begin(); it != run.HeadReachCache.end();)
                    it = getMSTimeDiff(it->second.Ms, reachNow) >= BOT_DUNGEON_HEAD_REACH_MS ? run.HeadReachCache.erase(it) : std::next(it);

            Run::HeadReachEntry& entry = run.HeadReachCache[creature->GetGUID()];
            entry.Ms = reachNow ? reachNow : 1;
            entry.BotX = bot->GetPositionX();
            entry.BotY = bot->GetPositionY();
            entry.BotZ = bot->GetPositionZ();
            entry.HeadX = creature->GetPositionX();
            entry.HeadY = creature->GetPositionY();
            entry.HeadZ = creature->GetPositionZ();
            entry.ReachYards = reachYards;
            entry.Reach = uint8(reach);
            entry.Points.clear();
            entry.Points.reserve(points.size() * 3);
            for (G3D::Vector3 const& point : points)
            {
                entry.Points.push_back(point.x);
                entry.Points.push_back(point.y);
                entry.Points.push_back(point.z);
            }
        }

        if (reach != PullReach::Yes)
            return reach;
        return PatrolReachable(bot, run, creature) ? PullReach::Yes : PullReach::Patrol;
    };

    // The encounter bosses alive and out of combat round the search point, gathered on the first near-boss test
    // and asked for every candidate (the candidates stand within \a range of the search point).
    std::optional<std::vector<Creature*>> unengagedBosses;
    auto const nearUnengagedBoss = [&](Creature* creature)
    {
        if (!unengagedBosses)
        {
            BotPerf::Scope const gatherScope(BotPerf::Id::DungeonNearBossGather);
            unengagedBosses.emplace();
            UnengagedBossGather gather{ *unengagedBosses };
            Cell::VisitGridObjects(searchX, searchY, bot->GetMap(), gather,
                range + BOT_DUNGEON_BOSS_PULL_TRASH_RANGE + BOT_DUNGEON_NEAR_BOSS_GATHER_SLACK_YD);
        }
        return NearUnengagedBossAmong(bot, creature, *unengagedBosses);
    };

    // The group the puller's path passes before it reaches the pack.
    // The puller walks the path with the party behind it, so a creature whose
    // aggro radius (`Creature::GetAttackDistance`, plus
    // `BOT_DUNGEON_PATH_AGGRO_MARGIN` for the party's spread) the path enters, in
    // its line of sight, joins the fight on the way - the chain pull a far pick makes in the
    // Shadowfang Keep courtyard. The path is measured
    // up to the point where it enters the head's own aggro radius: past it the
    // head is already coming. The first such creature along the path is returned.
    auto const firstOnPath = [&](Creature* head, std::vector<ObjectGuid> const& pack,
        Movement::PointsArray const& points, std::set<ObjectGuid> const& visited) -> Creature*
    {
        if (points.size() < 2)
            return nullptr;

        float const headReach = head->GetAttackDistance(bot) + BOT_DUNGEON_PATH_AGGRO_MARGIN;

        // The path's length up to where it enters the head's aggro radius.
        float stopAlong = 0.0f;
        {
            float along = 0.0f;
            stopAlong = -1.0f;
            for (size_t i = 0; i + 1 < points.size(); ++i)
            {
                G3D::Vector3 const& a = points[i];
                G3D::Vector3 const& b = points[i + 1];
                if (head->GetExactDist(a.x, a.y, a.z) <= headReach)
                {
                    stopAlong = along;
                    break;
                }
                along += (b - a).length();
            }
            if (stopAlong < 0.0f)
                stopAlong = along;
        }

        Creature* best = nullptr;
        float bestAlong = stopAlong;

        for (Unit* unit : candidates)
        {
            Creature* const other = unit->ToCreature();
            if (!other || other == head || visited.count(other->GetGUID())
                || std::find(pack.begin(), pack.end(), other->GetGUID()) != pack.end()
                || density.EngagedGuids.count(other->GetGUID()) || !other->HasReactState(REACT_AGGRESSIVE))
                continue;

            float const aggro = other->GetAttackDistance(bot) + BOT_DUNGEON_PATH_AGGRO_MARGIN;
            float const ox = other->GetPositionX();
            float const oy = other->GetPositionY();
            float const oz = other->GetPositionZ();

            float along = 0.0f;
            for (size_t i = 0; i + 1 < points.size() && along < bestAlong; ++i)
            {
                G3D::Vector3 const& a = points[i];
                G3D::Vector3 const& b = points[i + 1];
                float const dx = b.x - a.x;
                float const dy = b.y - a.y;
                float const lenSq = dx * dx + dy * dy;
                float const t = lenSq > 0.0f ? std::clamp(((ox - a.x) * dx + (oy - a.y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
                float const px = a.x + t * dx;
                float const py = a.y + t * dy;
                float const pz = a.z + t * (b.z - a.z);
                float const segment = (b - a).length();

                if (std::hypot(ox - px, oy - py) <= aggro && std::fabs(oz - pz) <= BOT_DUNGEON_PATH_AGGRO_HEIGHT
                    && other->IsWithinLOS(px, py, pz + 2.0f))
                {
                    float const at = along + t * segment;
                    if (at < bestAlong)
                    {
                        best = other;
                        bestAlong = at;
                    }
                    break;
                }

                along += segment;
            }
        }

        return best;
    };

    // A creature named by a later Kill step of the run's guide, whose aggro radius (plus margin) does not
    // reach the puller. Asked of every candidate and of every creature the path substitutes for it (`firstOnPath`).
    auto const laterStepKill = [&](Creature* creature) -> bool
    {
        return run.Guided && run.Guide
            && creature->GetExactDist2d(bot) > creature->GetAttackDistance(bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN
            && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [&](BotGuideStep const& step)
                {
                    return step.Action == BotGuideAction::Kill && step.Order > run.GuideOrder
                        && (step.NpcId ? step.NpcId == creature->GetEntry() : (!step.NpcName.empty() && step.NpcName == creature->GetName()));
                });
    };

    uint32 probed = 0;
    for (Unit* unit : candidates)
    {
        Creature* creature = unit->ToCreature();
        if (!creature)
            continue;

        // With the party's fight still on (`UpdatePuller`'s engaged
        // pick) the next pull is one of the creatures already fighting it.
        if (engagedOnly && !density.EngagedGuids.count(creature->GetGUID()))
            continue;

        // A walk-clear pack given up on this guide step is not
        // a head again.
        if (onTheWay && run.PullSkip.count(creature->GetGUID()))
            continue;

        BotPerf::Scope refusalScope(BotPerf::Id::DungeonPickRefusals);
        // A later guide step's kill target (Baron Silverlaine, step 7 of Shadowfang Keep, 28-31 yd from
        // the step-6 point) heads no walk-clear or proximity pull while its aggro radius does not reach the
        // puller: it is in sight, not on the way, and the guide takes the party to it in its own order (the
        // guide picker, `PickGuideTarget`). The engaged pick is a fight already on and is not filtered.
        if (!engagedOnly && laterStepKill(creature))
        {
            ++run.PullRefused["later_step_kill"];
            continue;
        }

        // An encounter boss heads no walk-clear pull: the guide's kill step (or the proximity pick) opens on it once
        // its room is clear (`PickBossRoomTrash`), whichever boss of the encounter the step names.
        if (onTheWay && IsEncounterBoss(creature))
        {
            ++run.PullRefused["walk_clear_boss"];
            continue;
        }

        // The density gate: the one pass-over decision both
        // pull paths ask. It replaces the room skip above, because the room skip
        // was a property of the room that never became false - the party could
        // stand in front of a boss for ever and never open on it. What the gate
        // reads is live: how many creatures are already fighting the party, how
        // many un-engaged hostiles the pull would drag in, and how hurt the
        // puller is.
        if (std::string const why = density.Refusal(bot, creature); !why.empty())
        {
            LogPullRefusal(bot, creature, why);
            if (densityRefused && std::string_view(PullRefusalKey(why)) != "max_nearby")
                ++*densityRefused;
            continue;
        }

        // A creature beside an encounter boss that is not fighting is never walked to: on the walk it is pulled by a
        // ranged taunt (or passed over), and in a fight already on the party waits for it where it stands.
        bool const nearBoss = nearUnengagedBoss(creature);
        if (nearBoss && (engagedOnly || !onTheWay || !RangedPullable(bot, run, creature)))
        {
            ++run.PullRefused["near_boss"];
            continue;
        }
        if (nearBoss)
        {
            ++run.PullRefused["ranged_near_boss"];
            run.RangedPullTarget = creature->GetGUID();
            outPack = { creature->GetGUID() };
            return creature;
        }

        refusalScope.Stop();

        if (probes && probed >= probes)
            break;

        ++probed;

        Movement::PointsArray points;
        PullReach const reach = reaches(creature, points);

        if (reach != PullReach::Yes)
        {
            // A pack the on-mesh pathfinder cannot reach *from
            // a link mouth* is exactly what an authored traversal link is for.
            // The hop consumes the pick, and the march re-asks from the far mouth.
            if (TryNavLinkCross(bot, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), "nopath"))
                return nullptr;

            ++run.PullRefused[PullReachKey(reach)];
            // On the walk, a creature the puller cannot walk to (one over a liquid) is pulled to it by its taunt.
            if (onTheWay && !engagedOnly && RangedPullable(bot, run, creature))
            {
                run.RangedPullTarget = creature->GetGUID();
                outPack = { creature->GetGUID() };
                return creature;
            }
            continue;
        }

        // The head's pack (line-of-sight tests over the pool round it) is built only for a candidate that passed the
        // refusal tests and the reach test above: none of them reads it.
        std::vector<ObjectGuid> pack = packOf(creature);

        // A group the path passes is pulled first - it is the one the
        // party meets first. Its own path is asked the same question, a bounded
        // number of times; a group on the way that the gate refuses, or that the
        // puller cannot reach, gives the whole candidate up for this tick (the
        // way to it goes through a fight the run may not open).
        std::set<ObjectGuid> visited{ creature->GetGUID() };
        bool blocked = false;
        for (uint32 hop = 0; hop < BOT_DUNGEON_PATH_HOPS; ++hop)
        {
            Creature* const first = firstOnPath(creature, pack, points, visited);
            if (!first)
                break;

            if (hop + 1 == BOT_DUNGEON_PATH_HOPS)
            {
                blocked = true;
                break;
            }

            visited.insert(first->GetGUID());

            // The path's first group is the head instead: a later guide step's kill target is no head either.
            if (!engagedOnly && laterStepKill(first))
            {
                ++run.PullRefused["later_step_kill"];
                blocked = true;
                break;
            }

            if (std::string const why = density.Refusal(bot, first); !why.empty())
            {
                LogPullRefusal(bot, first, why);
                if (densityRefused && std::string_view(PullRefusalKey(why)) != "max_nearby")
                    ++*densityRefused;
                blocked = true;
                break;
            }

            Movement::PointsArray firstPoints;
            if (PullReach const firstReach = reaches(first, firstPoints); firstReach != PullReach::Yes)
            {
                ++run.PullRefused[Trinity::StringFormat("on_path_{}", PullReachKey(firstReach))];
                blocked = true;
                break;
            }

            creature = first;
            pack = packOf(first);
            points = std::move(firstPoints);
            ++run.PullRefused["on_path"];
        }

        if (blocked)
        {
            ++run.PullRefused["on_path_blocked"];
            continue;
        }

        // The pull row's `linked`: the whole one-hop group over the head's pool; `linked_puller_pool`: what the same
        // rule gives over the candidates limited to the puller's range (and sight, on the walk).
        run.PackLinked = uint32(LinkedPack(bot, creature, headPool(creature), packRadius, 0).size());
        std::vector<Unit*> pullerPool = candidates;
        skipFiltered(pullerPool, creature);
        run.PackLinkedPuller = uint32(LinkedPack(bot, creature, pullerPool, packRadius, 0).size());

        outPack = std::move(pack);
        return creature;
    }

    // Nothing in sight on the way: a creature below the puller's floor out of its sight is pulled by the ranged pull
    // from a sight point (`PickRangedPullPoint`); one with no such point is given up once, named.
    if (onTheWay && !engagedOnly && !belowSight.empty())
    {
        std::sort(belowSight.begin(), belowSight.end(), [bot](Unit const* a, Unit const* b)
            { return bot->GetExactDist2d(a) < bot->GetExactDist2d(b); });
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
        for (Unit* unit : belowSight)
        {
            Creature* const creature = unit->ToCreature();
            if (!info || !creature || !creature->IsAlive() || run.PullSkip.count(creature->GetGUID())
                || run.RangedPullDone.count(creature->GetGUID()) || IsEncounterBoss(creature) || laterStepKill(creature)
                || BotAI::HoldsUnreachable(bot, creature->GetGUID()) || !density.Refusal(bot, creature).empty()
                || !RangedPullable(bot, run, creature, /*fromPoint=*/true))
                continue;
            float x = run.RangedPullX, y = run.RangedPullY, z = run.RangedPullZ;
            uint32 tested = 0;
            if (run.RangedPullPointTarget != creature->GetGUID()
                && !PickRangedPullPoint(bot, run, creature, info->GetMaxRange(false, bot), x, y, z, tested))
            {
                run.RangedPullDone.insert(creature->GetGUID());
                TC_LOG_INFO("bots", "Bot '{}' ranged pull given up (no_sight_point, {} points tested): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd",
                    bot->GetName(), tested, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(), creature->GetPositionX(),
                    creature->GetPositionY(), creature->GetPositionZ(), bot->GetExactDist(creature));
                RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "no_sight_point")
                    .UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
                    .UInt("tested", tested).Real("target_yd", bot->GetExactDist(creature)).Emit();
                continue;
            }
            ++run.PullRefused["ranged_sight_point"];
            run.RangedPullTarget = creature->GetGUID();
            run.RangedPullPointTarget = creature->GetGUID();
            run.RangedPullX = x;
            run.RangedPullY = y;
            run.RangedPullZ = z;
            outPack = { creature->GetGUID() };
            return creature;
        }
    }

    return nullptr;
}

bool BotDungeonMgr::PatrolReachable(Player* bot, Run& run, Creature* creature) const
{
    uint32 const pathId = PatrolPathOf(creature);
    if (!pathId)
        return true;
    WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
    if (!path || path->Nodes.empty())
        return true;

    uint32 const now = getMSTime();
    Run::PatrolReachEntry& entry = run.PatrolReachCache[pathId];
    if (entry.Ms && getMSTimeDiff(entry.Ms, now) < BOT_DUNGEON_PATROL_REACH_MS
        && bot->GetExactDist(entry.X, entry.Y, entry.Z) <= BOT_DUNGEON_PATROL_REACH_MOVED_YARDS)
        return entry.Reached;

    // Every node once (a path walked out and back lists its nodes twice); the first node the puller cannot reach
    // settles it.
    float const reachYards = bot->GetMeleeRange(creature) + BOT_DUNGEON_PULL_REACH_YARDS;
    std::set<std::tuple<int32, int32, int32>> asked;
    bool reached = true;
    uint32 nodes = 0;
    uint32 failedNode = 0;
    PullReach failed = PullReach::Yes;
    for (WaypointNode const& node : path->Nodes)
    {
        if (!asked.emplace(int32(std::lround(node.X)), int32(std::lround(node.Y)), int32(std::lround(node.Z))).second)
            continue;
        ++nodes;
        PullReach const reach = PullPointReach(bot, node.X, node.Y, node.Z, reachYards, nullptr);
        if (reach != PullReach::Yes)
        {
            reached = false;
            failedNode = node.Id;
            failed = reach;
            break;
        }
    }

    entry.Ms = now ? now : 1;
    entry.X = bot->GetPositionX();
    entry.Y = bot->GetPositionY();
    entry.Z = bot->GetPositionZ();
    entry.Reached = reached;

    RunRow("pull", "patrol", bot, run.Group, run.InstanceId).UInt("path", pathId).UInt("entry", creature->GetEntry())
        .Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId()).Bool("reached", reached)
        .UInt("nodes_asked", nodes).UInt("failed_node", failedNode).Str("failed_reach", reached ? "" : PullReachKey(failed))
        .Emit();
    return reached;
}

bool BotDungeonMgr::PatrolGate(Player* bot, Run& run, PullDensity const& density, Creature*& target,
    std::vector<ObjectGuid>& pack, char const* picker, uint32 now)
{
    if (!target)
        return true;

    // While it waits, the gate is asked again every `BOT_DUNGEON_PATROL_WAIT_EVAL_MS`; the ticks between hold.
    if (!run.PatrolWaitRoamer.IsEmpty() && run.PatrolWaitEvalMs && getMSTimeDiff(run.PatrolWaitEvalMs, now) < BOT_DUNGEON_PATROL_WAIT_EVAL_MS)
        return false;
    run.PatrolWaitEvalMs = now ? now : 1;

    // The wanderers an earlier evaluation of this pull planned in stay in (the pack is picked afresh every tick).
    for (ObjectGuid const& guid : run.PatrolInPack)
        if (std::find(pack.begin(), pack.end(), guid) == pack.end())
            pack.push_back(guid);

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return IsFightableHostile(Bot, creature) && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE);
        }
    } check{ bot };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(bot->GetPositionX(), bot->GetPositionY(), bot->GetMap(), searcher, BOT_DUNGEON_ROAM_SEARCH_YARDS);

    // The planned fight: the tank's spot (the members stand round it) and the head the pull is about to open on.
    std::vector<RoamSpot> const spots{
        { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), BOT_DUNGEON_PARTY_SPREAD_YD },
        { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 0.0f } };

    struct Candidate
    {
        Creature* Roamer;
        RoamThreat Threat;
        float Margin;
        char const* Spot;
    };
    std::vector<Candidate> threats;
    bool waitedStillThreat = false;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (creature == target || std::find(pack.begin(), pack.end(), creature->GetGUID()) != pack.end()
            || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
            || run.PatrolWaitDone.count(creature->GetGUID()) || BotAI::HoldsUnreachable(bot, creature->GetGUID()))
            continue;

        RoamThreat atTank;
        RoamThreat atHead;
        bool const tank = RoamThreatOf(bot, creature, spots[0].X, spots[0].Y, spots[0].Z, spots[0].ExtraYd, atTank) && atTank.Reaches;
        bool const head = RoamThreatOf(bot, creature, spots[1].X, spots[1].Y, spots[1].Z, 0.0f, atHead) && atHead.Reaches;
        if (!tank && !head)
            continue;
        if (creature->GetGUID() == run.PatrolWaitRoamer)
            waitedStillThreat = true;
        float const tankMargin = tank ? atTank.Distance - atTank.Reach : std::numeric_limits<float>::max();
        float const headMargin = head ? atHead.Distance - atHead.Reach : std::numeric_limits<float>::max();
        if (tankMargin <= headMargin)
            threats.push_back({ creature, atTank, tankMargin, "tank" });
        else
            threats.push_back({ creature, atHead, headMargin, "head" });
    }

    // The patrol waited on is gone (killed, engaged, its path no longer reaches): the wait ends.
    auto const endWait = [&](char const* result, Creature* roamer, PatrolCourse const* course, uint32 needMs)
    {
        BotEvent row = RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId);
        row.Str("result", result).UInt("pull_n", run.Pulls + 1)
            .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
            .UInt("wait_ms", run.PatrolWaitSinceMs ? getMSTimeDiff(run.PatrolWaitSinceMs, now) : 0).Str("picker", picker);
        if (roamer)
            row.UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", PatrolPathOf(roamer)).Real("roamer_yd", bot->GetExactDist2d(roamer));
        if (course)
            row.UInt("node", course->Node).Real("now_margin_yd", course->NowMargin).Bool("away", course->Away)
                .UInt("return_ms", course->ReturnMs == std::numeric_limits<uint32>::max() ? 0 : course->ReturnMs)
                .Bool("never_returns", course->ReturnMs == std::numeric_limits<uint32>::max()).UInt("need_ms", needMs);
        row.Emit();
        // A patrol that only stopped reaching the fight (the tank or the head moved) is asked again next time.
        if (roamer && std::string_view(result) != "gone" && std::string_view(result) != "switched")
            run.PatrolWaitDone.insert(roamer->GetGUID());
        run.PatrolWaitRoamer = ObjectGuid::Empty;
        run.PatrolWaitSinceMs = 0;
    };
    if (!run.PatrolWaitRoamer.IsEmpty() && !waitedStillThreat)
    {
        Creature* const gone = ObjectAccessor::GetCreature(*bot, run.PatrolWaitRoamer);
        endWait("gone", gone && gone->IsAlive() ? gone : nullptr, nullptr, 0);
    }

    if (threats.empty())
        return true;

    // The patrol waited on stays first (so two threats cannot hand the wait back and forth), then the nearest threat.
    ObjectGuid const waited = run.PatrolWaitRoamer;
    std::sort(threats.begin(), threats.end(), [waited](Candidate const& l, Candidate const& r)
    {
        bool const lw = l.Roamer->GetGUID() == waited;
        bool const rw = r.Roamer->GetGUID() == waited;
        if (lw != rw)
            return lw;
        return l.Margin < r.Margin;
    });

    // Every wait of one pull together is bounded at twice the one-patrol cap.
    bool const waitSpent = run.PatrolWaitTotalSinceMs
        && getMSTimeDiff(run.PatrolWaitTotalSinceMs, now) >= 2 * BOT_DUNGEON_PATROL_WAIT_MAX_MS;

    float const packRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", BOT_DUNGEON_PACK_RADIUS));
    uint32 const maxPack = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.MaxPackSize", BOT_DUNGEON_MAX_PACK)));
    float const linkPoolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);
    float const assistRadius = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);

    auto const laterStepKill = [&](Creature const* creature) -> bool
    {
        return run.Guided && run.Guide
            && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [&](BotGuideStep const& step)
                {
                    return step.Action == BotGuideAction::Kill && step.Order > run.GuideOrder
                        && (step.NpcId ? step.NpcId == creature->GetEntry() : (!step.NpcName.empty() && step.NpcName == creature->GetName()));
                });
    };

    // Case b: whether the roamer can be pulled alone from here. Empty = yes (\a outPack is its pack).
    auto const aloneRefusal = [&](Creature* roamer, std::vector<ObjectGuid>& outPack) -> std::string
    {
        if (laterStepKill(roamer))
            return "later_step_kill";
        if (!density.Refusal(bot, roamer).empty())
            return "density";

        struct Around
        {
            Player* Bot;
            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                return IsFightableHostile(Bot, creature);
            }
        } const around{ bot };
        std::vector<Unit*> pool;
        Trinity::UnitListSearcher poolSearcher(bot->GetPhaseShift(), pool, around);
        Cell::VisitAllObjects(roamer->GetPositionX(), roamer->GetPositionY(), bot->GetMap(), poolSearcher, linkPoolRadius);
        pool.erase(std::remove_if(pool.begin(), pool.end(),
            [bot](Unit const* unit) { return BotAI::HoldsUnreachable(bot, unit->GetGUID()); }), pool.end());
        outPack = LinkedPack(bot, roamer, pool, packRadius, maxPack);

        CreatureGroup const* const formation = roamer->GetFormation();
        for (ObjectGuid const& guid : outPack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid))
            {
                if (member != roamer && (!formation || member->GetFormation() != formation))
                    return "pack_linked";
                if (laterStepKill(member))
                    return "pack_later_step_kill";
            }

        // No other un-engaged creature's aggro or assist radius covers the roamer where it stands.
        for (Unit* unit : pool)
        {
            Creature* const other = unit ? unit->ToCreature() : nullptr;
            if (!other || other->IsInCombat() || !other->HasReactState(REACT_AGGRESSIVE)
                || std::find(outPack.begin(), outPack.end(), other->GetGUID()) != outPack.end())
                continue;
            float const d = other->GetExactDist2d(roamer);
            if (d <= other->GetAttackDistance(bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN || d <= assistRadius)
                return "covered";
        }

        // Nor the tank's spot, where the fight is held.
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (!ClearOfUnengaged(bot, run, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), nearest, margin, 0.0f,
                /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD, &outPack))
            return "spot_not_clear";

        Movement::PointsArray points;
        PullReach reach = PullPointReach(bot, roamer->GetPositionX(), roamer->GetPositionY(), roamer->GetPositionZ(),
            bot->GetMeleeRange(roamer) + BOT_DUNGEON_PULL_REACH_YARDS, &points);
        if (reach == PullReach::Yes && !PatrolReachable(bot, run, roamer))
            reach = PullReach::Patrol;
        if (reach != PullReach::Yes)
            return PullReachKey(reach);

        // Nor the tank's walk out to it.
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const& a = points[i - 1];
            G3D::Vector3 const& b = points[i];
            float const len = std::hypot(b.x - a.x, b.y - a.y);
            uint32 const steps = std::max<uint32>(1, uint32(len / BOT_DUNGEON_PATROL_WALK_STEP_YD));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                float const x = a.x + t * (b.x - a.x);
                float const y = a.y + t * (b.y - a.y);
                float const z = a.z + t * (b.z - a.z);
                if (roamer->GetExactDist2d(x, y) <= bot->GetMeleeRange(roamer) + BOT_DUNGEON_PULL_REACH_YARDS)
                    return std::string();
                if (!ClearOfUnengaged(bot, run, x, y, z, nearest, margin, 0.0f, false, 0.0f, &outPack))
                    return "walk_not_clear";
            }
        }
        return std::string();
    };

    uint32 const needMs = BOT_DUNGEON_PATROL_WAIT_RETURN_MS + BOT_DUNGEON_PATROL_WAIT_PER_MEMBER_MS * uint32(std::max<size_t>(1, pack.size()));

    for (Candidate const& candidate : threats)
    {
        Creature* const roamer = candidate.Roamer;

        std::vector<ObjectGuid> roamPack;
        std::string const refused = aloneRefusal(roamer, roamPack);
        if (refused.empty())
        {
            if (run.PatrolWaitRoamer == roamer->GetGUID())
                endWait("first", roamer, nullptr, 0);
            RunRow("pull", "patrol_first", bot, run.Group, run.InstanceId).UInt("pull_n", run.Pulls + 1)
                .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName())
                .UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("wander_yd", candidate.Threat.Wander)
                .Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Real("roamer_yd", bot->GetExactDist2d(roamer)).UInt("pack", uint32(roamPack.size()))
                .Str("spot", candidate.Spot).Str("picker", picker).Emit();

            run.PackLinked = run.PackLinkedPuller = uint32(roamPack.size());
            target = roamer;
            pack = std::move(roamPack);
            return true;
        }

        if (run.PatrolFirstRefused.insert(roamer->GetGUID()).second)
            RunRow("pull", "patrol_first_refused", bot, run.Group, run.InstanceId).Str("why", refused)
                .UInt("head_entry", target->GetEntry()).UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("wander_yd", candidate.Threat.Wander)
                .Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Str("spot", candidate.Spot).Str("picker", picker).Emit();

        // A wanderer has no path to walk away along: it stays a part of the fight, so the pull plans it in.
        if (!candidate.Threat.PathId)
        {
            if (!laterStepKill(roamer))
            {
                pack.push_back(roamer->GetGUID());
                run.PatrolInPack.insert(roamer->GetGUID());
                BotEvent row = RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId);
                row.Str("result", "in_pack").Str("why", refused).UInt("pull_n", run.Pulls + 1)
                    .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
                    .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                    .Real("wander_yd", candidate.Threat.Wander).Real("path_yd", candidate.Threat.Distance)
                    .Real("reach_yd", candidate.Threat.Reach).Real("roamer_yd", bot->GetExactDist2d(roamer))
                    .UInt("wait_ms", 0).Str("picker", picker).Emit();
            }
            run.PatrolWaitDone.insert(roamer->GetGUID());
            continue;
        }

        // Case a: wait until it walks away with a long enough walk back.
        PatrolCourse course;
        if (!PatrolCourseOf(roamer, candidate.Threat.PathId, roamer->GetAttackDistance(bot), spots, course))
        {
            run.PatrolWaitDone.insert(roamer->GetGUID());
            continue;
        }

        bool const waitingOnIt = run.PatrolWaitRoamer == roamer->GetGUID();
        if (course.Away && course.ReturnMs >= needMs)
        {
            if (!waitingOnIt)
                run.PatrolWaitSinceMs = 0;
            endWait("away", roamer, &course, needMs);
            continue;
        }

        if ((waitingOnIt && getMSTimeDiff(run.PatrolWaitSinceMs, now) >= BOT_DUNGEON_PATROL_WAIT_MAX_MS) || waitSpent)
        {
            if (!waitingOnIt)
                run.PatrolWaitSinceMs = 0;
            // The cap: case b was asked above and refused, so the planned pull goes on.
            endWait("gave_up", roamer, &course, needMs);
            continue;
        }

        if (!waitingOnIt)
        {
            if (!run.PatrolWaitRoamer.IsEmpty())
            {
                Creature* const prior = ObjectAccessor::GetCreature(*bot, run.PatrolWaitRoamer);
                endWait("switched", prior, nullptr, 0);
            }
            run.PatrolWaitRoamer = roamer->GetGUID();
            run.PatrolWaitSinceMs = now ? now : 1;
            if (!run.PatrolWaitTotalSinceMs)
                run.PatrolWaitTotalSinceMs = run.PatrolWaitSinceMs;
            RunRow("pull", "patrol_wait", bot, run.Group, run.InstanceId).Str("result", "begin").Str("why", refused)
                .UInt("pull_n", run.Pulls + 1)
                .UInt("head_entry", target->GetEntry()).Str("head_name", target->GetName()).UInt("head_spawn", uint32(target->GetSpawnId()))
                .UInt("entry", roamer->GetEntry()).Str("name", roamer->GetName()).UInt("spawn_id", uint32(roamer->GetSpawnId()))
                .UInt("path", candidate.Threat.PathId).Real("path_yd", candidate.Threat.Distance).Real("reach_yd", candidate.Threat.Reach)
                .Real("roamer_yd", bot->GetExactDist2d(roamer)).UInt("node", course.Node).Real("now_margin_yd", course.NowMargin)
                .Bool("away", course.Away).UInt("return_ms", course.ReturnMs == std::numeric_limits<uint32>::max() ? 0 : course.ReturnMs)
                .UInt("need_ms", needMs).UInt("pack", uint32(pack.size())).Str("spot", candidate.Spot).Str("picker", picker).Emit();
        }
        return false;
    }

    return true;
}

void BotDungeonMgr::DropUnreachableMembers(Player* bot, Run& run, Creature* head, std::vector<ObjectGuid>& pack,
    std::set<ObjectGuid> const& engaged) const
{
    pack.erase(std::remove_if(pack.begin(), pack.end(), [&](ObjectGuid const& guid)
    {
        if ((head && guid == head->GetGUID()) || engaged.count(guid))
            return false;
        Creature* const member = ObjectAccessor::GetCreature(*bot, guid);
        if (!member || !member->IsAlive())
            return false;
        PullReach reach = PullPointReach(bot, member->GetPositionX(), member->GetPositionY(), member->GetPositionZ(),
            bot->GetMeleeRange(member) + BOT_DUNGEON_PULL_REACH_YARDS, nullptr);
        if (reach == PullReach::Yes && !PatrolReachable(bot, run, member))
            reach = PullReach::Patrol;
        if (reach == PullReach::Yes)
            return false;
        ++run.PullRefused["member_unreachable"];
        ++run.PullRefused[Trinity::StringFormat("member_{}", PullReachKey(reach))];
        return true;
    }), pack.end());
}

void BotDungeonMgr::ResolveGuide(Player* bot, Run& run)
{
    if (run.GuideResolved)
        return;

    // A raid finder instance walks its own wing's guide: the wing is the LFGDungeons row the finder created the
    // instance for, else the party's finder dungeon. A map with wing guides waits until the wing is known.
    uint32 raidFinderWing = 0;
    if (Map* const map = bot->GetMap(); map && map->IsLFR() && map->GetId() == run.MapId)
    {
        if (InstanceMap* const instance = map->ToInstanceMap())
            raidFinderWing = instance->GetLfgDungeonsId().value_or(0);
        if (!raidFinderWing)
            raidFinderWing = run.DungeonId;
        if (!raidFinderWing && sBotGuideMgr->HasRaidFinderWingGuides(run.MapId))
            return;
    }

    run.GuideResolved = true;
    // The party's own copy of the guide - its leader's faction (the resolving member's when the leader is
    // not online), with the guide's `Both` rows.
    Player const* factionOf = bot;
    if (Group const* group = bot->GetGroup())
        if (Player const* leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID()))
            factionOf = leader;
    uint8 const faction = BotGuideMgr::FactionOf(factionOf);
    run.Guide = sBotGuideMgr->GetDungeonRoute(run.MapId, faction, raidFinderWing);
    run.Guided = run.Guide != nullptr;
    run.GuideOnlyFalse.clear();

    if (!run.Guided)
    {
        // The control case, stated so a run's log says *which* case it is: this
        // instance map has no compiled dungeon guide, so the party advances by
        // the proximity pack finder exactly as it did before the guide existed.
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "guide").Str("guide", std::string())
            .UInt("steps", 0).UInt("raid_finder_wing", raidFinderWing).Emit();
        return;
    }

    // A row whose `|only if` the party fails is not this run's (`heroic_dung()` tips on a normal run, and the
    // reverse). Evaluated once, on the resolving member, so only a row whose every `only` atom is `heroic_dung` (the
    // difficulty, fixed for the run) is judged here; a row that also tests a quest, a scenario or the bot's area keeps
    // every row as before, since its answer at entry is not its answer later in the run (a `quest_active` kill row whose
    // quest the run accepts inside).
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (!step.HasOnly)
            continue;
        bool difficultyOnly = true;
        for (BotGuideStepCondition const& c : step.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Only && c.KindId != BotGuideCondKind::HeroicDung)
                difficultyOnly = false;
        if (!difficultyOnly)
            continue;
        std::string failing;
        if (EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, &failing))
            continue;
        run.GuideOnlyFalse.insert(step.StepId);
        DungeonGuideRow("failed", bot, run.Guide->Key, step, run.Group, run.InstanceId).Str("reason", "only_false")
            .UInt("step_id", step.StepId).Str("failing", failing).Str("then", "skipped").Emit();
    }

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "guide").Str("guide", run.Guide->Key)
        .Str("source", run.Guide->Source).UInt("raid_finder_wing", raidFinderWing)
        .UInt("steps", run.Guide->Steps.size()).UInt("faction", faction).UInt("only_false", uint32(run.GuideOnlyFalse.size()))
        .Bool("heroic", bot->GetMap() && bot->GetMap()->IsHeroic()).Emit();
}

void BotDungeonMgr::SeedGuideFromBosses(Player* bot, Run& run)
{
    if (!run.Guided || !run.Guide || run.GuideOrder == UINT32_MAX)
        return;
    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return;

    uint32 done = 0;
    for (uint32 id = 0; id < instance->GetEncounterCount(); ++id)
        if (instance->GetBossState(id) == DONE)
            ++done;
    if (done == run.GuideSeedDone)
        return;
    run.GuideSeedDone = done;
    if (!done)
        return;

    // Per order: whether it names a boss of the instance, and whether all of them are DONE.
    std::map<uint32, bool> bossOrders;
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (step.Action != BotGuideAction::Kill || run.GuideOnlyFalse.count(step.StepId))
            continue;
        std::vector<uint32> entries = step.NpcEntries();
        if (step.NpcId)
            entries.push_back(step.NpcId);
        bool named = false, allDone = true;
        for (uint32 entry : entries)
            if (Optional<uint32> const boss = instance->GetEncounterBossIdOfCreatureEntry(entry))
            {
                named = true;
                allDone = allDone && instance->GetBossState(*boss) == DONE;
            }
        if (!named)
        {
            InstanceScript* linkedScript = nullptr;
            uint32 bossIndex = 0;
            if (GuideLinkedEncounter(bot, run, step, linkedScript, bossIndex))
            {
                named = true;
                allDone = linkedScript->GetBossState(bossIndex) == DONE;
            }
        }
        if (!named)
            continue;
        auto [itr, added] = bossOrders.emplace(step.Order, allDone);
        if (!added)
            itr->second = itr->second && allDone;
    }

    uint32 seed = 0;
    bool any = false;
    for (auto const& [order, orderDone] : bossOrders)
    {
        if (!orderDone)
            break;
        seed = order;
        any = true;
    }
    if (!any || seed <= run.GuideOrder)
        return;

    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_seed").Str("guide", run.Guide->Key)
        .UInt("from", run.GuideOrder).UInt("to", seed).UInt("bosses_done", done).Emit();
    run.GuideOrder = seed;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    run.GuideClockOrder = UINT32_MAX;
}

void BotDungeonMgr::SetStagedGuideStart(ObjectGuid group, uint32 instanceId, uint32 order, uint32 pathIdx)
{
    std::lock_guard<std::mutex> lock(_stagedStartMutex);
    _stagedStarts[group] = { instanceId, order, pathIdx };
    _stagedStartsPending.store(true, std::memory_order_release);
}

void BotDungeonMgr::ApplyStagedGuideStart(Player* bot, Run& run)
{
    if (!_stagedStartsPending.load(std::memory_order_acquire) || !run.Guided || !run.Guide)
        return;
    StagedGuideStart start;
    {
        std::lock_guard<std::mutex> lock(_stagedStartMutex);
        auto const itr = _stagedStarts.find(run.Group);
        if (itr == _stagedStarts.end() || itr->second.InstanceId != run.InstanceId)
            return;
        start = itr->second;
        _stagedStarts.erase(itr);
        _stagedStartsPending.store(!_stagedStarts.empty(), std::memory_order_release);
    }
    if (start.Order < run.GuideOrder)
        return;

    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_staged_start").Str("guide", run.Guide->Key)
        .UInt("from", run.GuideOrder).UInt("to", start.Order).UInt("path_idx", start.PathIdx).Emit();
    uint32 const now = getMSTime();
    run.GuideOrder = start.Order;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    run.GuideClockOrder = UINT32_MAX;
    run.GuidePathOrder = start.Order;
    run.GuidePathIdx = start.PathIdx;
    run.GuidePathMs = now ? now : 1;
}

BotGuideStep const* BotDungeonMgr::CurrentGuideStep(Run const& run) const
{
    if (!run.Guided || !run.Guide)
        return nullptr;

    // The first order at or after the cursor that carries a row the run can *act
    // on*, and within it the row to act on: a point to walk to beats a
    // target-only `kill`, and a `kill` that names its creature entry beats one
    // that does not (the run can observe the former finishing). The guide's own
    // quest interactions (`talk`/`accept`/`turnin`) and its tactic lines (`tip`)
    // are never selected, whatever else they carry: acting on the `talk` row of
    // Gnomeregan's order 1 walked nowhere and pulled nothing, because it names a
    // friendly NPC and no point, while the order's own objective (200+ yd inside)
    // has the coordinate the party has to reach.
    BotGuideStep const* best = nullptr;
    int bestScore = -1;
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (step.Order < run.GuideOrder || !IsActionableGuideStep(step) || run.GuideOnlyFalse.count(step.StepId))
            continue;

        int score = 0;
        if (step.HasWorldCoordinate)
            score += 4;
        if (step.Action == BotGuideAction::Kill)
            score += step.NpcId ? 3 : 2;

        if (!best || step.Order < best->Order || (step.Order == best->Order && score > bestScore))
        {
            best = &step;
            bestScore = score;
        }
    }

    return best;
}

DungeonEncounterEntry const* BotDungeonMgr::GuideLinkedEncounter(Player* bot, Run const& run, BotGuideStep const& step,
    InstanceScript*& script, uint32& bossIndex) const
{
    // An order with no kill row naming an npc id and a kill row naming only a boss (Zygor's
    // `Defeat Tribunal of Ages`) is linked to the instance boss whose encounter name it matches.
    script = nullptr;
    if (!bot || !run.Guide || step.Action != BotGuideAction::Kill)
        return nullptr;

    std::string rowName;
    for (BotGuideStep const& row : run.Guide->Steps)
    {
        if (row.Order != step.Order || row.Action != BotGuideAction::Kill)
            continue;
        if (!row.NpcEntries().empty())
            return nullptr;
        if (rowName.empty() && !row.NpcName.empty())
            rowName = row.NpcName;
    }
    if (rowName.empty())
        return nullptr;

    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return nullptr;

    auto norm = [](std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        if (text.rfind("the ", 0) == 0)
            text.erase(0, 4);
        return text;
    };
    std::string const wanted = norm(rowName);
    for (uint32 i = 0; i < instance->GetEncounterCount(); ++i)
    {
        DungeonEncounterEntry const* encounter = instance->GetBossDungeonEncounter(i);
        if (!encounter)
            continue;
        char const* raw = encounter->Name[LOCALE_enUS];
        std::string const name = norm(raw ? raw : "");
        if (name.empty())
            continue;
        if (wanted == name || wanted.rfind(name + " ", 0) == 0)
        {
            script = instance;
            bossIndex = i;
            return encounter;
        }
    }
    return nullptr;
}

bool BotDungeonMgr::GuideOrderEncounterLocked(Player* bot, Run const& run, BotGuideStep const& step, uint32& bossId) const
{
    bossId = 0;
    if (!bot || !run.Guide || step.Action != BotGuideAction::Kill)
        return false;

    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return false;

    bool locked = false;
    for (BotGuideStep const& row : run.Guide->Steps)
    {
        if (row.Order != step.Order || row.Action != BotGuideAction::Kill)
            continue;
        for (uint32 entry : row.NpcEntries())
        {
            Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(entry);
            if (!boss)
                continue;
            if (instance->GetBossState(*boss) == DONE || instance->CheckRequiredBosses(*boss))
                return false;
            locked = true;
            bossId = *boss;
        }
    }
    return locked;
}

bool BotDungeonMgr::GuideStepDone(Player* bot, Run const& run, BotGuideStep const& step, uint32 now,
    DungeonEncounterEntry const*& encounter) const
{
    encounter = nullptr;
    {
        InstanceScript* script = nullptr;
        uint32 bossIndex = 0;
        if (DungeonEncounterEntry const* linked = GuideLinkedEncounter(bot, run, step, script, bossIndex))
        {
            // A linked order is done by its boss, and never by the arrival hold.
            if (script->GetBossState(bossIndex) == DONE)
            {
                encounter = linked;
                return true;
            }
            return false;
        }
    }

    // A kill the run can see: the creature entry the guide names has died in this
    // run (the counter is fed by `CreditKillBook`'s booked kills, whatever pulled them).
    // A creature the instance script maps to an encounter is done with that encounter: the guide can name a creature
    // of the encounter that never dies (The Lost Explorers' Mor'zahi, 267077, a friendly at the camp).
    if (step.Action == BotGuideAction::Kill && step.NpcId)
    {
        if (run.GuideKilled.count(step.NpcId) != 0)
            return true;
        Map* map = bot ? bot->GetMap() : nullptr;
        InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
        if (InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr)
            if (Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(step.NpcId))
                return instance->GetBossState(*boss) == DONE;
        return false;
    }

    // Everything else the guide names - an event spawn (`Defeat Grubbis`), a door
    // (`click The Final Chamber`), a talk - is not something a headless bot party
    // can satisfy, and the run must not hold at its point for ever. The step is
    // given up on once the party has held the point long enough for the fight it
    // triggers to happen.
    if (step.HasWorldCoordinate && run.GuideInPlaceMs && now - run.GuideInPlaceMs >= BOT_DUNGEON_GUIDE_ARRIVE_HOLD_MS)
        return true;

    return false;
}

void BotDungeonMgr::AdvanceGuide(Player* bot, Run& run)
{
    if (!run.Guided || !run.Guide)
        return;

    // The step the run is on is the first actionable order at or after the
    // stored cursor, not the cursor itself: a run starts at order 0 while its
    // first actionable order is later, and advancing from the stored value would
    // land on that same order again (its rows re-logged, its point held twice).
    BotGuideStep const* const current = CurrentGuideStep(run);
    uint32 const from = current ? current->Order : run.GuideOrder;
    uint32 next = UINT32_MAX;
    for (BotGuideStep const& step : run.Guide->Steps)
        if (step.Order > from && step.Order < next && IsActionableGuideStep(step) && !run.GuideOnlyFalse.count(step.StepId))
            next = step.Order;

    if (next == UINT32_MAX)
    {
        run.GuideOrder = UINT32_MAX;
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_end").Str("guide", run.Guide->Key).Emit();
        return;
    }

    // The orders the cursor steps over carry nothing the run can act on: say
    // each of their un-completable rows (the guide's own quest interactions), so
    // a skipped guide block is visible in the log instead of silent. The filter
    // above is what stops a `talk` row from being the next step merely because it
    // names an NPC. The rows between the stored cursor and the
    // current order (a run's opening quest rows) are said here too; the current
    // order's own rows were said when the run entered it.
    for (BotGuideStep const& step : run.Guide->Steps)
        if (step.Order >= run.GuideOrder && step.Order != from && step.Order < next && IsUncompletableGuideStep(step)
            && !run.GuideOnlyFalse.count(step.StepId))
            LogSkippedGuideRow(bot, run, step);

    run.GuideOrder = next;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    // The new order's give-up clocks start when the run first acts on it.
    run.GuideClockOrder = UINT32_MAX;
}

void BotDungeonMgr::LogSkippedGuideRow(Player* bot, Run const& run, BotGuideStep const& step) const
{
    // Two classes of row the run can never satisfy, each named for what it is: a
    // quest interaction the run does not take, and a `click` row whose object the
    // compiler could not resolve (`Click here to skip Bael'Gar |confirm` - an
    // informative line of the human guide, not a step to walk to and hold).
    char const* const reason = step.Action == BotGuideAction::Click
        ? "it names no object this world has, so the run cannot click it"
        : "the run does not take the guide's quests";

    DungeonGuideRow("failed", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("reason", step.Action == BotGuideAction::Click ? "unresolved_object" : "quest_row").Str("detail", reason)
        .Str("then", "skipped").Emit();
}

bool BotDungeonMgr::GuideStepInsideInstance(Run const& run, BotGuideStep const& step, float& outYards) const
{
    outYards = 0.0f;

    // A row with no point has nothing to walk to: which step to take *because* of
    // that is the give-up watchdog's question (and `PickGuideTarget`'s), not this
    // one.
    if (!step.HasWorldCoordinate)
        return true;

    // The run has not captured its own entrance yet (the first ticks on the map);
    // it cannot judge a step's distance before it knows where the party came in.
    if (run.EntranceMap != run.MapId)
        return true;

    float const dx = step.WorldX - run.EntranceX;
    float const dy = step.WorldY - run.EntranceY;
    float const yardsSq = dx * dx + dy * dy;

    // A row the compiler filed under another map, *with* a point: the guide is
    // keyed by instance map, so this is a row out of a different map's body -
    // walked to it would be a cross-map teleport (the `walk` refuses it already,
    // but the step's point would still be the anchor the target search probes
    // from). It is out of this instance by construction, whatever its distance.
    if (step.InstanceMap != run.MapId)
    {
        outYards = std::sqrt(yardsSq);
        return false;
    }

    float const maxYards = float(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideStepMaxDistanceYards", BOT_DUNGEON_GUIDE_MAX_DISTANCE_YARDS)));
    if (!maxYards || yardsSq <= maxYards * maxYards)
        return true;

    outYards = std::sqrt(yardsSq);
    return false;
}

void BotDungeonMgr::LogOutOfInstanceGuideRow(Player* bot, Run const& run, BotGuideStep const& step, float yards) const
{
    DungeonGuideRow("failed", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("reason", "outside_instance").Real("yards", yards).Real("step_x", step.WorldX).Real("step_y", step.WorldY)
        .Int("floor", int64(step.Floor)).Str("then", "skipped").Emit();
}

bool BotDungeonMgr::CollectPackAround(Player* bot, Creature* anchor, std::vector<ObjectGuid>& outPack) const
{
    float const packRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PackRadius", BOT_DUNGEON_PACK_RADIUS));
    uint32 const maxPack = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.MaxPackSize", BOT_DUNGEON_MAX_PACK)));

    // The pool the linked pack is drawn from reaches past the pack
    // radius, so the assistance hop from the pack's edge is still in it.
    float const poolRadius = std::max(packRadius, BOT_DUNGEON_LINK_POOL_YARDS);

    struct AroundCheck
    {
        Player* Bot;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature))
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, anchor->GetPositionX(), anchor->GetPositionY(), poolRadius * poolRadius };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(anchor->GetPositionX(), anchor->GetPositionY(), bot->GetMap(), searcher, poolRadius);

    outPack = LinkedPack(bot, anchor, nearby, packRadius, maxPack);
    return true;
}

bool BotDungeonMgr::NearUnengagedBoss(Player* bot, Creature* creature) const
{
    if (!creature || IsEncounterBoss(creature))
        return false;
    std::list<Creature*> near;
    Trinity::AnyUnitInObjectRangeCheck check(creature, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, false, true);
    Trinity::CreatureListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(creature, near, check);
    Cell::VisitGridObjects(creature, searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    for (Creature* boss : near)
    {
        if (!boss->IsAlive() || boss->IsInCombat() || !IsEncounterBoss(boss) || !bot->IsValidAttackTarget(boss))
            continue;
        if (std::fabs(boss->GetPositionZ() - creature->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (creature->GetExactDist2d(boss) <= AggroRadius(boss, bot) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
            return true;
    }
    return false;
}

bool BotDungeonMgr::NearUnengagedBossAmong(Player* bot, Creature* creature, std::vector<Creature*> const& bosses) const
{
    if (!creature || IsEncounterBoss(creature))
        return false;
    for (Creature* boss : bosses)
    {
        if (!boss->InSamePhase(creature->GetPhaseShift()) || !creature->IsWithinDist(boss, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, false))
            continue;
        if (!bot->IsValidAttackTarget(boss))
            continue;
        if (std::fabs(boss->GetPositionZ() - creature->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (creature->GetExactDist2d(boss) <= AggroRadius(boss, bot) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
            return true;
    }
    return false;
}

bool BotDungeonMgr::RangedPullable(Player* bot, Run& run, Creature const* creature, bool fromPoint) const
{
    char const* why = nullptr;
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
    if (!creature || !creature->IsAlive() || creature->IsInCombat())
        why = "in_combat";
    else if (run.RangedPullDone.count(creature->GetGUID()))
        why = "tried";
    else if (!info)
        why = "no_taunt";
    else if (bot->GetSpellHistory()->HasCooldown(info))
        why = "taunt_cooldown";
    else if (!fromPoint && !bot->IsWithinDistInMap(creature, info->GetMaxRange(false, bot)))
        why = "out_of_range";
    else if (!fromPoint && !bot->IsWithinLOSInMap(creature))
        why = "out_of_sight";
    if (!why)
        return true;
    // Each refusal reason once per creature, so a creature the ranged pull never reaches says why.
    if (creature && std::string_view(why) != "in_combat" && std::string_view(why) != "tried"
        && run.RangedPullRefusedLogged.insert({ creature->GetGUID(), why }).second)
        TC_LOG_INFO("bots", "Bot '{}' ranged pull refused ({}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd from ({:.1f}, {:.1f}, {:.1f})",
            bot->GetName(), why, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(), creature->GetPositionX(),
            creature->GetPositionY(), creature->GetPositionZ(), bot->GetExactDist(creature), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ());
    return false;
}

bool BotDungeonMgr::RangedPullTaunt(Player* bot, Run& run, Unit* target)
{
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    if (bot->IsNonMeleeSpellCast(false))
        bot->InterruptNonMeleeSpells(false);
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "ranged_pull"))
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
    BotAI::FaceForAction(bot, target);
    SpellCastResult const result = taunt ? bot->CastSpell(target, taunt, CastSpellExtraArgs()) : SPELL_FAILED_UNKNOWN;
    TC_LOG_INFO("bots", "Bot '{}' ranged pull: {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd, taunt {}: {}",
        bot->GetName(), target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
        target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bot->GetExactDist(target), taunt,
        result == SPELL_CAST_OK ? "cast" : "failed");
    RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "taunted" : "failed")
        .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("taunt", taunt).UInt("cast_result", uint32(result))
        .Real("target_yd", bot->GetExactDist(target)).Emit();
    if (result == SPELL_CAST_OK && bot->GetVictim() != target)
        bot->Attack(target, false);
    return result == SPELL_CAST_OK;
}

void BotDungeonMgr::RangedPullGiveUp(Player* bot, Run& run, Unit* target, char const* why)
{
    TC_LOG_INFO("bots", "Bot '{}' ranged pull given up ({}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd",
        bot->GetName(), why, target->GetEntry(), target->GetName(), target->ToCreature() ? target->ToCreature()->GetSpawnId() : 0,
        target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bot->GetExactDist(target));
    RunRow("pull", "ranged_pull", bot, run.Group, run.InstanceId).Str("result", "given_up").Str("why", why)
        .UInt("entry", target->GetEntry()).Str("name", target->GetName()).Real("target_yd", bot->GetExactDist(target)).Emit();
    // The pack's idle clock is spent: the next tick gives the pack up (`never_engaged`) and the walk goes on.
    run.PackIdleMs = std::numeric_limits<uint32>::max() / 2;
}

void BotDungeonMgr::RangedPullWalkStep(Player* bot, Run& run)
{
    Creature* const target = run.Pack.empty() ? nullptr : ObjectAccessor::GetCreature(*bot, run.Pack.front());
    if (!target || !target->IsAlive() || target->IsInCombat())
    {
        run.RangedPullWalking = false;
        return;
    }
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
    bool const arrived = bot->GetExactDist(run.RangedPullX, run.RangedPullY, run.RangedPullZ) <= 1.5f;
    bool const sees = info && bot->IsWithinDistInMap(target, info->GetMaxRange(false, bot)) && bot->IsWithinLOSInMap(target);
    // On the point the taunt is cast once (a failure there is left to the pack's idle timeout); on the way, whenever the
    // tank sees the target in range, at most once a second, and the walk goes on after a failure.
    uint32 const now = getMSTime();
    if (arrived || (sees && (!run.RangedPullTryMs || getMSTimeDiff(run.RangedPullTryMs, now) >= 1000)))
    {
        run.RangedPullTryMs = now ? now : 1;
        bool const cast = RangedPullTaunt(bot, run, target);
        if (cast || arrived)
        {
            run.RangedPullWalking = false;
            if (!cast)
                RangedPullGiveUp(bot, run, target, "taunt_failed_on_point");
            return;
        }
    }
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->isMoving();
    if (!pointing && BotAI::MayMoveBot(bot, MoveOwner::Run, "ranged_pull_point"))
        motion->MovePoint(0, run.RangedPullX, run.RangedPullY, run.RangedPullZ);
}

bool BotDungeonMgr::PickRangedPullPoint(Player* tank, Run const& run, Creature* target, float range, float& outX, float& outY,
    float& outZ, uint32& tested) const
{
    tested = 0;
    Map* const map = tank->GetMap();
    PhaseShift const& phase = tank->GetPhaseShift();
    float const eye = tank->GetCollisionHeight();
    float const tz = tank->GetPositionZ();

    struct BossCheck
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature)
                && Bot->IsValidAttackTarget(creature);
        }
    } bossCheck{ tank };
    std::vector<Unit*> bosses;
    Trinity::UnitListSearcher bossSearcher(phase, bosses, bossCheck);
    Cell::VisitAllObjects(tank->GetPositionX(), tank->GetPositionY(), map, bossSearcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    auto const nearBoss = [&](float x, float y, float z)
    {
        for (Unit* unit : bosses)
            if (std::fabs(unit->GetPositionZ() - z) <= BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT
                && unit->GetExactDist2d(x, y) <= AggroRadius(unit->ToCreature(), tank) + BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD)
                return true;
        return false;
    };
    std::vector<ObjectGuid> const exclude{ target->GetGUID() };
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return !nearBoss(x, y, z) && ClearOfUnengaged(tank, run, x, y, z, nearest, margin, 0.0f, false, 0.0f, &exclude);
    };

    // The candidates: points of the tank's own floor on rings round the target, inside the taunt's range, nearest to
    // the tank first.
    struct Candidate { float X, Y, Z, Walk; };
    std::vector<Candidate> candidates;
    for (float r = 6.0f; r <= range - 1.0f; r += BOT_DUNGEON_SIGHT_RING_STEP_YD)
        for (uint32 i = 0; i < BOT_DUNGEON_SIGHT_BEARINGS; ++i)
        {
            float const a = float(i) * 2.0f * float(M_PI) / float(BOT_DUNGEON_SIGHT_BEARINGS);
            float const x = target->GetPositionX() + std::cos(a) * r;
            float const y = target->GetPositionY() + std::sin(a) * r;
            float const z = map->GetHeight(phase, x, y, tz + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - tz) > 1.5f || map->IsInWater(phase, x, y, z)
                || target->GetExactDist(x, y, z) > range - 1.0f || !clear(x, y, z))
                continue;
            candidates.push_back({ x, y, z, tank->GetExactDist2d(x, y) });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Walk < b.Walk; });

    uint32 paths = 0;
    for (Candidate const& c : candidates)
    {
        if (tested >= BOT_DUNGEON_SIGHT_MAX_STOPS || paths >= BOT_DUNGEON_SIGHT_MAX_PATHS)
            break;
        ++tested;
        float ux, uy, uz;
        target->GetHitSpherePointFor({ c.X, c.Y, c.Z + eye }, ux, uy, uz);
        if (!BotSteer::EyesMeetAt(map, phase, c.X, c.Y, c.Z + eye, ux, uy, uz))
            continue;
        // The taunt's own test (`Spell::IsWithinLOS` with the target as the source, `WorldObject::IsWithinLOSInMap`): from
        // the target's hit-sphere point to the caster's position raised by the target's collision height.
        if (!map->isInLineOfSight(phase, ux, uy, uz, c.X, c.Y, c.Z + target->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::M2))
            continue;
        ++paths;
        PathGenerator path(tank);
        if (!path.CalculatePath(c.X, c.Y, c.Z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            continue;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty())
            continue;
        G3D::Vector3 const end = points.back();
        if (std::hypot(end.x - c.X, end.y - c.Y) > 2.0f || std::fabs(end.z - c.Z) > 3.0f
            || path.GetPathLength() > c.Walk * 1.8f + 10.0f)
            continue;
        bool blocked = false;
        for (size_t i = 1; i < points.size() && !blocked; ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to - from).length() / 2.0f)));
            for (uint32 step = 1; step <= steps && !blocked; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                blocked = !clear(p.x, p.y, p.z);
            }
        }
        if (blocked)
            continue;
        outX = end.x;
        outY = end.y;
        outZ = end.z;
        return true;
    }
    return false;
}

uint32 BotDungeonMgr::KillStepBossState(Player* bot, Run const& run, BotGuideStep const& step) const
{
    InstanceScript* script = nullptr;
    uint32 bossIndex = 0;
    if (GuideLinkedEncounter(bot, run, step, script, bossIndex))
        return script->GetBossState(bossIndex);
    if (step.Action != BotGuideAction::Kill || !step.NpcId)
        return TO_BE_DECIDED;
    Map* const map = bot ? bot->GetMap() : nullptr;
    InstanceMap* const instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    if (InstanceScript* const instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr)
        if (Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(step.NpcId))
            return instance->GetBossState(*boss);
    return TO_BE_DECIDED;
}

void BotDungeonMgr::LogBossPullTrash(Player* bot, Run& run, BotGuideStep const& step, float x, float y, float z)
{
    struct TrashCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || IsEncounterBoss(creature) || !IsFightableHostile(Bot, creature))
                return false;
            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq && std::fabs(creature->GetPositionZ() - Z) <= BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT;
        }
    } check{ bot, x, y, z, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE * BOT_DUNGEON_BOSS_PULL_TRASH_RANGE };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);

    uint32 inCombat = 0;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        Unit* const victim = creature->GetVictim();
        if (creature->IsInCombat())
            ++inCombat;
        TC_LOG_INFO("bots", "Bot '{}' boss pull: trash alive at '{}' (order {}): {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) {:.1f} yd, {:.1f} yd from the tank{}, {}, victim '{}', {}{}",
            bot->GetName(), step.NpcName, step.Order, creature->GetEntry(), creature->GetName(), creature->GetSpawnId(),
            creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetExactDist2d(x, y),
            bot->GetExactDist(creature), bot->IsWithinLOSInMap(creature) ? "" : " (out of its sight)",
            creature->IsInCombat() ? "in combat" : "out of combat", victim ? victim->GetName() : std::string(),
            creature->IsFlying() || creature->CanFly() ? "flying" : "ground",
            BotAI::HoldsUnreachable(bot, creature->GetGUID()) || run.PullSkip.count(creature->GetGUID())
                || run.BossRoomUnreachable.count(creature->GetGUID()) ? ", given up" : "");
    }
    TC_LOG_INFO("bots", "Bot '{}' boss pull: '{}' (order {}) in progress with {} trash alive within {:.0f} yd ({} in combat)",
        bot->GetName(), step.NpcName, step.Order, uint32(found.size()), BOT_DUNGEON_BOSS_PULL_TRASH_RANGE, inCombat);
    RunRow("pull", "boss_pull_trash", bot, run.Group, run.InstanceId).UInt("order", step.Order).Str("boss_name", step.NpcName)
        .UInt("alive", uint32(found.size())).UInt("in_combat", inCombat).Emit();
}

Creature* BotDungeonMgr::PickBossRoomTrash(Player* bot, Run& run, Creature* boss, std::vector<ObjectGuid> const& bossPack,
    PullDensity const& density, std::vector<ObjectGuid>& outPack, bool& refused)
{
    refused = false;
    float const range = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.BossRoomClearRange", BOT_DUNGEON_BOSS_ROOM_CLEAR_RANGE));
    if (range <= 0.0f)
        return nullptr;

    // The room is measured round every living boss of the boss's encounter (the twins of a council fight each have one).
    std::vector<Creature*> centres{ boss };
    for (BotEncounter::Policy const& policy : BotEncounter::Policies())
    {
        if (policy.MapId != boss->GetMapId()
            || std::find(policy.BossEntries.begin(), policy.BossEntries.end(), boss->GetEntry()) == policy.BossEntries.end())
            continue;
        for (uint32 entry : policy.BossEntries)
        {
            if (entry == boss->GetEntry())
                continue;
            std::list<Creature*> others;
            boss->GetCreatureListWithEntryInGrid(others, entry, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
            for (Creature* other : others)
                if (other->IsAlive() && std::find(centres.begin(), centres.end(), other) == centres.end())
                    centres.push_back(other);
        }
        break;
    }

    struct RoomCheck
    {
        Player* Bot;
        Creature* Centre;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || creature == Centre || IsEncounterBoss(creature) || !IsFightableHostile(Bot, creature))
                return false;
            if (creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE))
                return false;
            float const dx = creature->GetPositionX() - Centre->GetPositionX();
            float const dy = creature->GetPositionY() - Centre->GetPositionY();
            return dx * dx + dy * dy <= RadiusSq && std::fabs(creature->GetPositionZ() - Centre->GetPositionZ()) <= BOT_DUNGEON_PATH_AGGRO_HEIGHT;
        }
    };

    std::vector<Unit*> found;
    std::map<ObjectGuid, Creature*> seenBy;   // a room creature and the boss whose room it stands in
    for (Creature* centre : centres)
    {
        float const reach = range;
        RoomCheck check{ bot, centre, reach * reach };
        std::vector<Unit*> near;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), near, check);
        Cell::VisitAllObjects(centre->GetPositionX(), centre->GetPositionY(), bot->GetMap(), searcher, reach);
        for (Unit* unit : near)
            if (seenBy.emplace(unit->GetGUID(), centre).second)
                found.push_back(unit);
    }

    found.erase(std::remove_if(found.begin(), found.end(), [&](Unit* unit)
    {
        Creature* const creature = unit->ToCreature();
        if (std::find(bossPack.begin(), bossPack.end(), creature->GetGUID()) != bossPack.end())
            return true;
        if (BotAI::HoldsUnreachable(bot, creature->GetGUID()) || run.PullSkip.count(creature->GetGUID()))
            return true;
        if (!seenBy[creature->GetGUID()]->IsWithinLOSInMap(creature))
            return true;
        // A creature a guide kill order names is the guide's own target, pulled in its order.
        return run.Guide && std::any_of(run.Guide->Steps.begin(), run.Guide->Steps.end(), [creature](BotGuideStep const& row)
            {
                return row.Action == BotGuideAction::Kill
                    && (row.NpcId ? row.NpcId == creature->GetEntry() : (!row.NpcName.empty() && row.NpcName == creature->GetName()));
            });
    }), found.end());

    if (found.empty())
        return nullptr;

    std::sort(found.begin(), found.end(), [bot](Unit const* left, Unit const* right)
    {
        return bot->GetDistance(left) < bot->GetDistance(right);
    });

    uint32 const probes = std::max<uint32>(1, uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PackProbes", BOT_DUNGEON_PACK_PROBES))));
    uint32 probed = 0;
    for (Unit* unit : found)
    {
        Creature* const head = unit->ToCreature();
        std::vector<ObjectGuid> pack;
        if (!CollectPackAround(bot, head, pack))
            continue;

        if (std::string const why = density.Refusal(bot, head); !why.empty())
        {
            LogPullRefusal(bot, head, why);
            refused = true;
            return nullptr;
        }

        if (probed >= probes)
            break;
        ++probed;

        // A room creature the puller cannot walk to (one flying over a liquid), or whose melee spot would reach a boss
        // that is not fighting, is pulled to the puller by its taunt; once that was tried, or when the taunt does not
        // reach it, it does not hold the boss: it is named once, and the boss is pulled with it alive.
        bool const nearBoss = NearUnengagedBoss(bot, head);
        PullReach const reach = nearBoss ? PullReach::Yes
            : HeadReach(bot, head, nullptr, [this, &run, bot](Creature* c) { return PatrolReachable(bot, run, c); });
        if ((nearBoss || reach != PullReach::Yes) && RangedPullable(bot, run, head))
        {
            run.RangedPullTarget = head->GetGUID();
            RunRow("pull", "boss_room", bot, run.Group, run.InstanceId).Str("result", "ranged_pull").UInt("boss", boss->GetEntry())
                .Str("boss_name", boss->GetName()).UInt("entry", head->GetEntry()).Str("name", head->GetName())
                .UInt("spawn_id", head->GetSpawnId()).Real("boss_yd", head->GetExactDist2d(boss)).Bool("near_boss", nearBoss)
                .Str("reach", PullReachKey(reach)).Emit();
            outPack = { head->GetGUID() };
            return head;
        }
        if (nearBoss || reach != PullReach::Yes)
        {
            ++run.PullRefused[Trinity::StringFormat("boss_room_{}", nearBoss ? "near_boss" : PullReachKey(reach))];
            if (run.BossRoomUnreachable.insert(head->GetGUID()).second)
                TC_LOG_INFO("bots", "Bot '{}' boss room of '{}': {} '{}' spawn {} at ({:.1f}, {:.1f}, {:.1f}) is not reached ({}), the boss is not held for it",
                    bot->GetName(), boss->GetName(), head->GetEntry(), head->GetName(), head->GetSpawnId(), head->GetPositionX(),
                    head->GetPositionY(), head->GetPositionZ(), nearBoss ? "near_boss" : PullReachKey(reach));
            continue;
        }

        RunRow("pull", "boss_room", bot, run.Group, run.InstanceId).Str("result", "clear_first").UInt("boss", boss->GetEntry())
            .Str("boss_name", boss->GetName()).UInt("entry", head->GetEntry()).Str("name", head->GetName())
            .UInt("spawn_id", head->GetSpawnId()).Real("boss_yd", head->GetExactDist2d(boss)).UInt("pack", uint32(pack.size()))
            .UInt("left", uint32(found.size())).Emit();
        outPack = std::move(pack);
        return head;
    }

    return nullptr;
}

Creature* BotDungeonMgr::PickBossRoomTrashAhead(Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, bool& refused)
{
    refused = false;
    if (!step.NpcId || step.Action != BotGuideAction::Kill)
        return nullptr;

    float const roomRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.BossRoomClearRange", BOT_DUNGEON_BOSS_ROOM_CLEAR_RANGE));
    float const walkClearRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkClearRange", BOT_DUNGEON_WALK_CLEAR_RANGE));
    if (roomRange <= 0.0f)
        return nullptr;

    // The boss is asked about once the puller is within its room's range plus the walk clear's reach of it: the
    // room's trash then stands about as far from the puller as a walk-clear pick does.
    std::list<Creature*> bosses;
    bot->GetCreatureListWithEntryInGrid(bosses, step.NpcId, roomRange + walkClearRange);
    Creature* boss = nullptr;
    for (Creature* candidate : bosses)
    {
        if (!candidate->IsAlive() || candidate->IsInCombat() || !IsEncounterBoss(candidate) || !IsFightableHostile(bot, candidate))
            continue;
        if (!boss || bot->GetDistance(candidate) < bot->GetDistance(boss))
            boss = candidate;
    }
    if (!boss)
        return nullptr;

    std::vector<ObjectGuid> bossPack;
    CollectPackAround(bot, boss, bossPack);
    return PickBossRoomTrash(bot, run, boss, bossPack, density, outPack, refused);
}

Creature* BotDungeonMgr::PickGuideTarget(Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
    std::vector<ObjectGuid>& outPack, bool* bossRoom, bool* bossRoomHold)
{
    if (bossRoom)
        *bossRoom = false;
    if (bossRoomHold)
        *bossRoomHold = false;

    if (!step.NpcId)
        return nullptr;

    float const range = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    float const anchorX = step.HasWorldCoordinate ? step.WorldX : bot->GetPositionX();
    float const anchorY = step.HasWorldCoordinate ? step.WorldY : bot->GetPositionY();

    struct TargetCheck
    {
        Player* Bot;
        uint32 Entry;
        float X;
        float Y;
        float RadiusSq;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!creature || creature->GetEntry() != Entry)
                return false;
            if (!IsFightableHostile(Bot, creature))
                return false;

            float const dx = creature->GetPositionX() - X;
            float const dy = creature->GetPositionY() - Y;
            return dx * dx + dy * dy <= RadiusSq;
        }
    } check{ bot, step.NpcId, anchorX, anchorY, range * range };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(anchorX, anchorY, bot->GetMap(), searcher, range);

    if (found.empty())
        return nullptr;

    // Nearest to the puller first, so a party that has already killed one spawn of it takes the next one it can
    // reach. Each head is asked the reach test `PickNextPack` asks (`HeadReach`), a bounded number of
    // times (`Bot.Dungeon.PackProbes`); a head the puller cannot walk to is counted as `guide_<key>` and the next
    // spawn is tried, so a guide head behind a door or on a floor the mesh does not join is not opened on.
    std::sort(found.begin(), found.end(), [bot](Unit const* left, Unit const* right)
    {
        return bot->GetDistance(left) < bot->GetDistance(right);
    });

    uint32 const probes = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.PackProbes", BOT_DUNGEON_PACK_PROBES)));
    uint32 probed = 0;
    for (Unit* unit : found)
    {
        Creature* const best = unit->ToCreature();
        if (!best)
            continue;

        std::vector<ObjectGuid> pack;
        if (!CollectPackAround(bot, best, pack))
            continue;

        // The one gate both pull paths ask: a guide target the
        // density gate refuses is passed over and named exactly like a proximity
        // candidate, and the caller falls through to the proximity finder - so a
        // guide step still never stops the run dead.
        if (std::string const why = density.Refusal(bot, best); !why.empty())
        {
            LogPullRefusal(bot, best, why);
            return nullptr;
        }

        if (probes && probed >= probes)
            break;
        ++probed;

        PullReach const reach = HeadReach(bot, best, nullptr, [this, &run, bot](Creature* c) { return PatrolReachable(bot, run, c); });
        if (reach != PullReach::Yes)
        {
            // Nav-link hops stay with the proximity finder's `nopath` commit, except when the guide head itself is
            // across a link: the hop consumes the tick and the caller returns.
            if (TryNavLinkCross(bot, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), "nopath"))
                return nullptr;

            ++run.PullRefused[Trinity::StringFormat("guide_{}", PullReachKey(reach))];
            continue;
        }

        if (IsEncounterBoss(best))
        {
            std::vector<ObjectGuid> roomPack;
            bool refused = false;
            if (Creature* trash = PickBossRoomTrash(bot, run, best, pack, density, roomPack, refused))
            {
                if (bossRoom)
                    *bossRoom = true;
                outPack = std::move(roomPack);
                return trash;
            }
            // The caller holds the boss while its room's pack is refused, bounded; the boss is returned for after.
            if (refused && bossRoomHold)
                *bossRoomHold = true;
        }

        outPack = std::move(pack);
        return best;
    }

    return nullptr;
}

bool BotDungeonMgr::GuideStepZ(Player* bot, Run const& run, BotGuideStep const& step, float& z) const
{
    uint32 const now = getMSTime();
    // A step and its waypoints are asked about on the same tick (the walk's target, the `passed` check),
    // so the cache holds one entry per row; it only ever holds the rows of the orders the run has walked.
    if (run.GuideZCache.size() > 256)
        run.GuideZCache.clear();
    Run::GuideZEntry& e = run.GuideZCache[&step];
    if (!e.Ms || getMSTimeDiff(e.Ms, now) >= BOT_DUNGEON_GUIDE_Z_MS)
    {
        e.Ms = now ? now : 1;
        float x = 0.0f, y = 0.0f, rz = 0.0f;
        char const* rule = "none";
        // ResolveCoordinate reads the bot's own map: only a bot on the step's instance map resolves the step's floor.
        bool const onMap = bot->GetMapId() == step.InstanceMap;
        // A step that names a creature spawned at its point (FindTargetSnap) is on that spawn's floor: of the
        // floors at the point, the one within 3 yd of the spawn's height. ResolveCoordinate's UiMap rule comes first
        // otherwise and can pick another floor the client shows in the same UiMap (Lord Godfrey's kill row: the
        // walkable floor at z 150.3 under his spawn at 155.8).
        bool resolved = false;
        // The kill anchor (a kill order moved onto the named creature's live spawn) is on that spawn's floor: the
        // floor nearest the spawn's height, else the spawn's height itself.
        if (onMap && run.KillAnchor && &step == run.KillAnchor.get())
        {
            float fz;
            rz = sBotGuideMgr->NearestFloorAt(bot, step.WorldX, step.WorldY, run.KillAnchorZ, fz)
                && std::fabs(fz - run.KillAnchorZ) <= 3.0f ? fz : run.KillAnchorZ;
            rule = "anchored-spawn";
            resolved = true;
        }
        if (!resolved && onMap && step.HasWorldCoordinate)
        {
            float tx, ty, tz, fz;
            if (sBotGuideMgr->FindTargetSnap(bot->GetMapId(), step, tx, ty, tz)
                && sBotGuideMgr->NearestFloorAt(bot, step.WorldX, step.WorldY, tz, fz) && std::fabs(fz - tz) <= 3.0f)
            {
                rz = fz;
                rule = "target-floor";
                resolved = true;
            }
        }
        if (!resolved)
            resolved = onMap && step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, rz, &rule)
                && std::isfinite(rz);
        // ResolveCoordinate's last rule (`ground`) is the terrain's top over (x, y) - in a dungeon the
        // ground under the building, not a floor of it. Such a step, and one that does not resolve, takes the floor
        // over the full height range nearest its named target's spawn (judged on that floor), else nearest the bot
        // (judged in 2D).
        bool hasZ = resolved;
        if (resolved && !std::strcmp(rule, "ground"))
            resolved = hasZ = false;
        if (!resolved && onMap && sBotGuideMgr->ResolveDungeonFloor(bot, step, rz, &rule))
        {
            resolved = true;
            hasZ = !std::strcmp(rule, "any-target");
        }
        if (!resolved)
        {
            rz = bot->GetPositionZ();
            rule = "bot";
        }
        e.HasZ = hasZ;
        e.Z = rz;
        e.Rule = rule;

        // One `Guide.step.point_z` row per row walked to, and again when its height moves: the step order,
        // the point, the height and the rule that chose it, beside the terrain's top.
        if (onMap && (!e.Logged || std::fabs(e.LoggedZ - rz) > BOT_DUNGEON_GUIDE_Z_LOG_YD))
        {
            e.Logged = true;
            e.LoggedZ = rz;
            float const top = bot->GetMap()->GetHeight(bot->GetPhaseShift(), step.WorldX, step.WorldY, MAX_HEIGHT);
            std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
            int64 waypoint = -1;
            if (path && &step >= path->data() && &step < path->data() + path->size())
                waypoint = int64(&step - path->data());
            DungeonGuideRow("point_z", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
                .UInt("step_id", step.StepId).Int("waypoint", waypoint).Real("x", step.WorldX).Real("y", step.WorldY)
                .Real("z", rz).Str("rule", rule).Bool("has_z", hasZ).Real("terrain_z", std::isfinite(top) ? top : 0.0f)
                .UInt("uimap", step.LocUiMap).Real("bot_z", bot->GetPositionZ())
                .Real("bot_d2", bot->GetExactDist2d(step.WorldX, step.WorldY)).Emit();
        }
    }
    z = e.Z;
    return e.HasZ;
}

BotGuideStep const& BotDungeonMgr::GuideWalkTarget(Run const& run, BotGuideStep const& step) const
{
    std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
    if (!path)
        return step;
    // An order the cursor has not been moved onto yet starts at its first waypoint.
    uint32 const idx = run.GuidePathOrder == step.Order ? run.GuidePathIdx : 0u;
    return idx < path->size() ? (*path)[idx] : step;
}

void BotDungeonMgr::GuidePathRow(Player* bot, Run const& run, BotGuideStep const& point, uint32 idx, uint32 count, uint32 now,
    char const* skipReason) const
{
    auto const zItr = run.GuideZCache.find(&point);
    Run::GuideZEntry const* const ze = zItr == run.GuideZCache.end() ? nullptr : &zItr->second;
    BotTravelMgr::TargetMeasure const m = BotTravelMgr::Measure(bot, point.WorldX, point.WorldY, ze ? ze->Z : bot->GetPositionZ());
    BotEvent ev("Travel", "steer", skipReason ? "path_waypoint_skipped" : "path_waypoint");
    ev.Bot(bot);
    GroupJoinKey(ev, run.Group, run.InstanceId);
    ev.Str("guide", run.Guide ? run.Guide->Key : std::string()).UInt("step", point.Order).UInt("step_id", point.StepId)
        .UInt("idx", idx).UInt("points", count).UInt("map", point.InstanceMap).Real("x", point.WorldX).Real("y", point.WorldY)
        .Real("z", ze ? ze->Z : 0.0f).Bool("has_z", ze && ze->HasZ).Str("rule", ze ? ze->Rule : "none").UInt("uimap", point.LocUiMap).Real("d2", m.D2)
        .Real("dz", m.Dz).Real("s", run.GuidePathMs ? getMSTimeDiff(run.GuidePathMs, now) / 1000.0 : 0.0);
    if (skipReason)
        ev.Str("reason", skipReason).Real("idle_s", run.GuideProgressMs ? getMSTimeDiff(run.GuideProgressMs, now) / 1000.0 : 0.0)
            .Real("best", run.GuideBestDistance);
    ev.Emit();
}

void BotDungeonMgr::AdvanceGuidePath(Player* bot, Run& run, BotGuideStep const& step, uint32 now, uint32 walkTimeoutMs)
{
    std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
    if (!path)
        return;
    uint32 const count = uint32(path->size());
    auto nextWaypoint = [&]()
    {
        ++run.GuidePathIdx;
        run.GuidePathMs = now ? now : 1;
        // A new target restarts the walk's progress measures (WalkToGuideStep: GuideBestDistance 0).
        run.GuideBestDistance = 0.0f;
        run.GuideProgressMs = now;
    };
    if (run.GuidePathOrder != step.Order)
    {
        run.GuidePathOrder = step.Order;
        run.GuidePathIdx = 0;
        run.GuidePathMs = now ? now : 1;
    }
    // A walk tick ROUTED_WALK_GAP_MS after the previous one (the party hold, a fight, the walk-clear pull took the
    // ticks between) restarts the progress measures from where the puller stands: time the walk did not run is not a
    // waypoint the party cannot get closer to.
    bool const gap = run.GuidePathTickMs && getMSTimeDiff(run.GuidePathTickMs, now) > BotRoutedWalk::ROUTED_WALK_GAP_MS;
    run.GuidePathTickMs = now ? now : 1;
    if (gap)
    {
        run.GuideBestDistance = 0.0f;
        run.GuideProgressMs = now;
    }
    // A puller back on the path further along (a pull chain, a wipe's regroup or the walk itself took it past the
    // next waypoint) skips the waypoints behind it, `passed`: the step's own point, else the furthest later waypoint,
    // it stands in reach of (2D first; the point's floor is resolved only within the radius).
    if (run.GuidePathIdx < count)
    {
        uint32 passedTo = UINT32_MAX;     // count: the step's own point
        float const stepArrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
        if (bot->GetExactDist2d(step.WorldX, step.WorldY) <= stepArrive)
        {
            float sz = 0.0f;
            bool const shz = GuideStepZ(bot, run, step, sz);
            if (BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, sz, stepArrive, shz))
                passedTo = count;
        }
        for (uint32 j = count; passedTo == UINT32_MAX && j-- > run.GuidePathIdx + 1; )
        {
            BotGuideStep const& later = (*path)[j];
            if (later.InstanceMap != run.MapId || bot->GetExactDist2d(later.WorldX, later.WorldY) > BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS)
                continue;
            float lz = 0.0f;
            bool const lhz = GuideStepZ(bot, run, later, lz);
            if (BotTravelMgr::InReach(bot, later.WorldX, later.WorldY, lz, BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS, lhz))
                passedTo = j;
        }
        // A waypoint the walk clear has not cleared round is not skipped: a fight that dragged the puller on past it
        // leaves what stands in sight of it unpulled. The puller walks back to it and the walk clear picks it there;
        // the waypoint's own arrival still advances the path, so a creature the walk clear refuses holds nothing.
        float const walkClearRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkClearRange", BOT_DUNGEON_WALK_CLEAR_RANGE));
        if (passedTo != UINT32_MAX && walkClearRange > 0.0f)
            for (uint32 k = run.GuidePathIdx; k < std::min(passedTo, count); ++k)
            {
                BotGuideStep const& skipped = (*path)[k];
                if (skipped.InstanceMap != run.MapId)
                    continue;
                if (Creature* const left = WaypointWalkClearTrash(bot, run, skipped, walkClearRange))
                {
                    if (run.GuidePathKeptLogged.insert({ step.Order, k }).second)
                        RunRow("lead", "path_kept", bot, run.Group, run.InstanceId).UInt("idx", k).UInt("points", count)
                            .Real("wx", skipped.WorldX).Real("wy", skipped.WorldY).UInt("entry", left->GetEntry())
                            .Str("name", left->GetName()).UInt("spawn_id", uint32(left->GetSpawnId()))
                            .Real("target_x", left->GetPositionX()).Real("target_y", left->GetPositionY())
                            .Real("target_yd", left->GetExactDist2d(skipped.WorldX, skipped.WorldY)).Emit();
                    passedTo = k;
                    break;
                }
            }
        while (passedTo != UINT32_MAX && run.GuidePathIdx < std::min(passedTo, count))
        {
            GuidePathRow(bot, run, (*path)[run.GuidePathIdx], run.GuidePathIdx, count, now, "passed");
            nextWaypoint();
        }
    }
    for (uint32 guard = 0; run.GuidePathIdx < count && guard < count; ++guard)
    {
        BotGuideStep const& point = (*path)[run.GuidePathIdx];
        if (point.InstanceMap != run.MapId)
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, "other_map");
            nextWaypoint();
            continue;
        }
        float z = 0.0f;
        bool const hasZ = GuideStepZ(bot, run, point, z);
        if (BotTravelMgr::InReach(bot, point.WorldX, point.WorldY, z, BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS, hasZ))
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, nullptr);
            nextWaypoint();
            continue;
        }
        // A waypoint the party gets no closer to for half the step's walk timeout is skipped, so the step's own
        // give-up clock never ends the step on a waypoint.
        if (walkTimeoutMs && run.GuideBestDistance > 0.0f && run.GuideProgressMs && now - run.GuideProgressMs >= walkTimeoutMs / 2)
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, "no_progress");
            nextWaypoint();
            continue;
        }
        break;
    }
}

Creature* BotDungeonMgr::WaypointWalkClearTrash(Player* bot, Run& run, BotGuideStep const& point, float range)
{
    float wz = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, point, wz);
    if (!hasZ)
        wz = bot->GetPositionZ();
    struct AroundCheck
    {
        float X;
        float Y;
        float RadiusSq;
        bool operator()(Unit* unit) const
        {
            return unit && unit->ToCreature()
                && (unit->GetPositionX() - X) * (unit->GetPositionX() - X) + (unit->GetPositionY() - Y) * (unit->GetPositionY() - Y) <= RadiusSq;
        }
    } check{ point.WorldX, point.WorldY, range * range };
    std::vector<Unit*> near;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), near, check);
    Cell::VisitAllObjects(point.WorldX, point.WorldY, bot->GetMap(), searcher, range);
    Creature* best = nullptr;
    float bestYd = range;
    for (Unit* unit : near)
    {
        Creature* const creature = unit->ToCreature();
        if (!IsFightableHostile(bot, creature) || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || IsEncounterBoss(creature) || BotAI::HoldsUnreachable(bot, creature->GetGUID())
            || run.RangedPullDone.count(creature->GetGUID()) || run.PullSkip.count(creature->GetGUID()))
            continue;
        float const yd = creature->GetExactDist2d(point.WorldX, point.WorldY);
        if (yd > bestYd || std::fabs(creature->GetPositionZ() - wz) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (NearUnengagedBoss(bot, creature) || !creature->IsWithinLOS(point.WorldX, point.WorldY, wz))
            continue;
        best = creature;
        bestYd = yd;
    }
    return best;
}

bool BotDungeonMgr::GuideStepAhead(Player* bot, Run const& run, BotGuideStep const& step) const
{
    if (!step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return false;

    // A `path` waypoint still to walk is a walk ahead.
    BotGuideStep const& target = GuideWalkTarget(run, step);
    if (&target != &step)
        return true;

    // Arrived = within the radius and on the point's floor (BotTravelMgr::InReach), 2D when the step's
    // floor does not resolve.
    float const arrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
    float z = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, step, z);
    return !BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, z, arrive, hasZ);
}

// The channelled click spell of a gate's creature use, 0 for none. A channelled use is held: every member that
// does not heal keeps a channel up at the same spawn until the world state is reached (a ritual many players feed at
// once), where any other use is spent by one member.
static uint32 GateHeldClickSpell(BotDungeonMgr::GateUse const& use)
{
    if (use.UseType != 2)
        return 0;
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
            if (spell->IsChanneled())
                return info.spellId;
    return 0;
}

bool BotDungeonMgr::GateEval(Player* bot, Run& run, BotGuideStep const& step, uint32 now, GateTarget& out)
{
    if (step.Action != BotGuideAction::Kill || !run.Guided)
        return false;
    std::vector<DungeonGate> const gates = CopyDungeonGates(run.MapId);
    if (gates.empty())
        return false;

    std::vector<uint32> const entries = step.NpcEntries();
    DungeonGate const* gate = nullptr;
    for (DungeonGate const& g : gates)
        if (g.BossEntry == step.NpcId || std::find(entries.begin(), entries.end(), g.BossEntry) != entries.end())
        {
            gate = &g;
            break;
        }
    if (!gate || run.GateGaveUp.count(gate->BossEntry))
        return false;

    Map* const map = bot->GetMap();
    if (!map)
        return false;
    int32 const have = WorldStateMgr::GetValue(int32(gate->WsId), map);
    if (have >= gate->WsValue)
    {
        if (run.GateDoneLogged.insert(gate->BossEntry).second)
            RunRow("gate", "done", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
                .Int("value", have).Int("needed", gate->WsValue).UInt("uses", run.GateUses)
                .Real("s", run.GateStartMs ? getMSTimeDiff(run.GateStartMs, now) / 1000.0 : 0.0).Emit();
        return false;
    }

    auto giveUp = [&](char const* why)
    {
        run.GateGaveUp.insert(gate->BossEntry);
        RunRow("gate", "failed", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
            .Int("value", have).Int("needed", gate->WsValue).UInt("uses", run.GateUses).Str("reason", why).Emit();
        return false;
    };

    if (!run.GateStartMs)
        run.GateStartMs = now ? now : 1;
    if (getMSTimeDiff(run.GateStartMs, now) > BOT_DUNGEON_GATE_MAX_MS)
        return giveUp("timeout");

    if (run.GateBuiltBoss != gate->BossEntry)
    {
        run.GateBuiltBoss = gate->BossEntry;
        run.GateLastWs = have;
        run.GateSpawns.clear();
        for (uint32 i = 0; i < gate->Uses.size(); ++i)
        {
            GateUse const& use = gate->Uses[i];
            if (use.UseType == 2)
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                    if (data.id == use.Entry && data.mapId == run.MapId)
                        run.GateSpawns.push_back({ (uint64(2) << 56) | spawnId, 2, use.Entry, i, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
            else
            {
                for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
                    if (data.id == use.Entry && data.mapId == run.MapId)
                        run.GateSpawns.push_back({ (uint64(1) << 56) | spawnId, 1, use.Entry, i, data.spawnPoint.GetPositionX(), data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
            }
        }
        RunRow("gate", "open", bot, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
            .Int("value", have).Int("needed", gate->WsValue).UInt("spawns", run.GateSpawns.size()).Emit();
    }

    Run::GateSpawn const* pick = nullptr;
    float best = 0.0f;
    for (Run::GateSpawn const& sp : run.GateSpawns)
    {
        if (run.GateUsed.count(sp.Key))
            continue;
        if (sp.Type == 2)
        {
            if (Creature* live = map->GetCreatureBySpawnId(sp.Key & 0xFFFFFFFFFFFFFFull))
                if (!live->IsAlive())
                    continue;
            // A use in a manual spawn group the instance script has not spawned yet (Den of Nalorakk's Food Offering urns
            // appear at Offerings Acquired 6/6) is not a candidate: the gathering uses come first.
            if (SpawnGroupTemplateData const* group = sObjectMgr->GetSpawnGroupData(SPAWN_TYPE_CREATURE, sp.Key & 0xFFFFFFFFFFFFFFull))
                if ((group->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN) && !(group->flags & SPAWNGROUP_FLAG_SYSTEM) && !map->IsSpawnGroupActive(group->groupId))
                    continue;
        }
        float const d = std::hypot(sp.X - bot->GetPositionX(), sp.Y - bot->GetPositionY());
        if (sp.Key == run.GateCur) { pick = &sp; break; }
        if (!pick || d < best) { pick = &sp; best = d; }
    }
    if (!pick)
        return giveUp("no_spawn_left");

    float const toPick = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY());
    // A puller crossing a pyre (or walking to its mouth) makes no yard toward a spawn on the far side: the stall clock
    // is refreshed, not spent, while a use link is being approached or crossed.
    bool pyreWork = IsCrossing(bot);
    if (!pyreWork)
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        pyreWork = _navApproach.find(bot->GetGUID()) != _navApproach.end();
    }
    if (pyreWork && run.GateCur == pick->Key && run.GateBestMs)
        run.GateBestMs = now ? now : 1;
    // A held use stands still at its spawn: the world state's rise is its progress.
    if (have > run.GateLastWs)
    {
        run.GateLastWs = have;
        if (run.GateCur == pick->Key && run.GateBestMs)
            run.GateBestMs = now ? now : 1;
    }
    if (run.GateCur != pick->Key || !run.GateBestMs || toPick < run.GateBest - 1.0f)
    {
        run.GateBest = toPick;
        run.GateBestMs = now ? now : 1;
    }
    else if (getMSTimeDiff(run.GateBestMs, now) >= BOT_DUNGEON_GATE_STALL_MS)
    {
        run.GateUsed.insert(pick->Key);
        run.GateCur = 0;
        run.GateBestMs = 0;
        RunRow("gate", "use", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("reason", "stalled")
            .UInt("boss", gate->BossEntry).UInt("use_entry", pick->Entry).UInt("spawn", pick->Key & 0xFFFFFFFFFFFFFFull)
            .Real("best_yd", run.GateBest).Emit();
        return GateEval(bot, run, step, now, out);
    }
    run.GateCur = pick->Key;
    // The gate holds the guide step: its give-up clocks do not run while the gate works.
    run.GuideProgressMs = now;
    run.GuideStepMs = now;
    out.Gate = *gate;
    out.Spawn = *pick;
    out.Arrived = std::hypot(pick->X - bot->GetPositionX(), pick->Y - bot->GetPositionY()) <= BOT_DUNGEON_GATE_ARRIVE_YARDS;
    return true;
}

bool BotDungeonMgr::GateAct(Player* bot, Run& run, GateTarget const& gate, uint32 now, bool movementOverridden)
{
    if (IsCrossing(bot))
        return true;
    if (now < run.GateSettleMs)
    {
        // The click's cast (Placing Offering) breaks on movement: the user stands until it ends.
        if (!movementOverridden && !bot->IsInCombat() && bot->HasUnitState(UNIT_STATE_CASTING))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }

    Run::GateSpawn const& sp = gate.Spawn;
    if (!gate.Arrived)
    {
        if (movementOverridden)
            return true;
        if (TryNavLinkCross(bot, sp.X, sp.Y, sp.Z, "gate"))
            return true;
        if (TryNavLinkApproach(bot, sp.X, sp.Y, sp.Z, "gate"))
            return true;
        if (DungeonMoveNeedsIssue(bot)
            || !run.GateMoveMs || getMSTimeDiff(run.GateMoveMs, now) >= 2000)
        {
            run.GateMoveMs = now ? now : 1;
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_gate"))
                BotSteer::MoveTo(bot, sp.X, sp.Y, sp.Z, "dungeon_gate");
        }
        return true;
    }

    // Arrived: the puller stands, the member nearest the spawn uses it.
    HoldAnchor(bot, movementOverridden);
    if (run.GateTryMs && getMSTimeDiff(run.GateTryMs, now) < 250)
        return true;
    run.GateTryMs = now ? now : 1;

    Group* const group = bot->GetGroup();
    if (!group)
        return true;
    GateUse const& use = gate.Gate.Uses[sp.UseIdx];
    uint32 const heldSpell = GateHeldClickSpell(use);
    Player* user = nullptr;
    float best = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != bot->GetMapId() || !member->IsAlive() || IsCrossing(member))
            continue;
        if (!BotRunRef::OfBot(member->GetGUID()).Member())
            continue;
        // A held use: the healers heal the channellers, and a member already channelling holds its channel.
        if (heldSpell && (sBotRotationMgr->IsPartyHealer(member) || member->IsInCombat() || member->HasAura(heldSpell)
            || member->GetCurrentSpell(CURRENT_CHANNELED_SPELL)))
            continue;
        if (heldSpell)
        {
            auto const walked = run.GateHeldWalkMs.find(member->GetGUID());
            if (walked != run.GateHeldWalkMs.end() && getMSTimeDiff(walked->second, now) < BOT_DUNGEON_GATE_HELD_WALK_MS)
                continue;
        }
        float const d = std::hypot(sp.X - member->GetPositionX(), sp.Y - member->GetPositionY());
        if (!user || d < best)
        {
            user = member;
            best = d;
        }
    }
    if (!user)
        return true;

    BotTravelMgr::PlanHop plan;
    plan.Kind = use.HasGossip ? 4 : (use.UseType == 1 ? 1 : 2);
    plan.HasSrc = true;
    plan.Src = WorldLocation(run.MapId, sp.X, sp.Y, sp.Z, 0.0f);
    plan.RefType = use.UseType == 1 ? 2 : 1;
    plan.RefId = use.Entry;
    plan.HasGossip = use.HasGossip;
    plan.GossipMenuId = use.GossipMenu;
    plan.GossipOptionId = use.GossipOption;
    plan.Title = "dungeon gate use";
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    Map* const gateMap = user->GetMap();
    int32 const wsBefore = gateMap ? WorldStateMgr::GetValue(int32(gate.Gate.WsId), gateMap) : 0;
    BotTravelMgr::HopOutcome outcome = sBotTravelMgr->ExecutePlanHop(user, plan, walkTo, walkArrive, summary, reason);
    // A use is judged by its effect: the world state rose, or the creature lost its spellclick flag. A refused
    // spellclick whose script still gathered (Barrel of Apples) is a use.
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        return true;
    if (outcome != BotTravelMgr::HopOutcome::Walk && outcome != BotTravelMgr::HopOutcome::Executed && gateMap)
    {
        bool effect = WorldStateMgr::GetValue(int32(gate.Gate.WsId), gateMap) > wsBefore;
        if (!effect && sp.Type == 2)
            if (Creature* live = gateMap->GetCreatureBySpawnId(sp.Key & 0xFFFFFFFFFFFFFFull))
                effect = !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        if (effect)
            outcome = BotTravelMgr::HopOutcome::Executed;
    }
    auto row = [&](char const* result)
    {
        BotEvent ev = RunRow("gate", "use", user, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("boss", gate.Gate.BossEntry).Str("use_type", use.UseType == 1 ? "gameobject" : "creature")
            .UInt("use_entry", use.Entry).UInt("spawn", sp.Key & 0xFFFFFFFFFFFFFFull).Real("x", sp.X).Real("y", sp.Y).Real("z", sp.Z)
            .Str("summary", summary);
        return ev;
    };
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        if (heldSpell && !user->IsInCombat())
        {
            // The member's follow would take it back to its place in the formation: the walk holds its feet.
            run.GateHeldWalkMs[user->GetGUID()] = now ? now : 1;
            if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                ai->ClaimMove(MoveOwner::Run, "dungeon_gate_held_use", getMSTime() + BOT_DUNGEON_GATE_HELD_WALK_MS);
            BotSteer::MoveTo(user, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_gate_use");
        }
        else if (!user->IsInCombat() && (DungeonMoveNeedsIssue(user)))
            BotSteer::MoveTo(user, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), "dungeon_gate_use");
    }
    else if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        ++run.GateUses;
        // A held use stays the gate's spawn: the next member starts its own channel on the next try.
        if (!heldSpell)
        {
            run.GateUsed.insert(sp.Key);
            run.GateCur = 0;
            run.GateSettleMs = now + BOT_DUNGEON_GATE_SETTLE_MS;
        }
        row("used").UInt("held_spell", heldSpell).Emit();
    }
    else
    {
        bool const fatal = BotTravelMgr::IsDeterministic(reason);
        uint32 const fails = reason == BotTravelMgr::HopFailReason::Combat ? run.GateFails[sp.Key] : ++run.GateFails[sp.Key];
        if (fatal || fails >= BOT_DUNGEON_GATE_MAX_FAILS)
        {
            run.GateUsed.insert(sp.Key);
            run.GateCur = 0;
            row("gave_up").Str("reason", BotTravelMgr::HopFailReasonName(reason)).UInt("fails", fails).Emit();
        }
        else if (fails == 1)
            row("refused").Str("reason", BotTravelMgr::HopFailReasonName(reason)).Emit();
    }
    return true;
}

BotGuideStep const& BotDungeonMgr::SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep const& step)
{
    if (step.Action != BotGuideAction::Kill || !step.NpcId || !step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return step;

    Map* const map = bot->GetMap();
    if (!map || map->GetId() != run.MapId)
        return step;

    // A live fightable spawn of the named creature within the pull range of the guide's point keeps the point:
    // the guide's own target search finds it there.
    float const range = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    InstanceMap* const anchorInstanceMap = map->ToInstanceMap();
    InstanceScript* const anchorInstance = anchorInstanceMap ? anchorInstanceMap->GetInstanceScript() : nullptr;
    // A boss of an encounter in progress anchors the step while it stands untargetable between its phases (The
    // Coiled Altar's Intermission): the encounter is still fought where the boss stands, so the walk holds the party
    // there instead of heading for the guide's own point.
    // A boss of an engageable encounter not yet fought anchors the step while it stands out of reach before its pull (a
    // pre-pull scene, a boss the encounter makes attackable when the raid arrives): the walk heads for where the boss
    // stands, never for the guide's own point, which can lie in another part of the instance.
    auto const anchorable = [bot, anchorInstance](Creature* creature)
    {
        if (IsFightableHostile(bot, creature))
            return true;
        if (!creature || !creature->IsAlive() || !anchorInstance || !bot->IsHostileTo(creature))
            return false;
        Optional<uint32> const boss = anchorInstance->GetBossIdOfCreatureEntry(creature->GetEntry());
        if (!boss)
            return false;
        EncounterState const state = anchorInstance->GetBossState(*boss);
        if (state == IN_PROGRESS)
            return creature->IsInCombat();
        return state != DONE && anchorInstance->CheckRequiredBosses(*boss);
    };
    Creature* nearest = nullptr;
    float nearestSq = 0.0f;
    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
    {
        if (spawn.Entry != step.NpcId)
            continue;

        Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
        if (!anchorable(creature))
            continue;

        float const dx = creature->GetPositionX() - step.WorldX;
        float const dy = creature->GetPositionY() - step.WorldY;
        float const distSq = dx * dx + dy * dy;
        if (distSq <= range * range)
            return step;

        if (!nearest || distSq < nearestSq)
        {
            nearest = creature;
            nearestSq = distSq;
        }
    }

    // The named creature has no fightable spawn on the map (a friendly creature of the boss's name): the fightable
    // spawn the instance script maps to the same boss stands in for it, and the anchor's target is that creature.
    uint32 standInEntry = 0;
    if (!nearest)
    {
        InstanceScript* const instance = anchorInstance;
        Optional<uint32> const boss = instance ? instance->GetBossIdOfCreatureEntry(step.NpcId) : Optional<uint32>();
        if (boss)
        {
            for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
            {
                if (spawn.Entry == step.NpcId || instance->GetBossIdOfCreatureEntry(spawn.Entry) != boss)
                    continue;
                Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
                if (!anchorable(creature))
                    continue;
                float const dx = creature->GetPositionX() - step.WorldX;
                float const dy = creature->GetPositionY() - step.WorldY;
                float const distSq = dx * dx + dy * dy;
                if (!nearest || distSq < nearestSq)
                {
                    nearest = creature;
                    nearestSq = distSq;
                }
            }
            if (nearest)
                standInEntry = nearest->GetEntry();
        }
    }

    if (!nearest)
        return step;

    if (!run.KillAnchor)
        run.KillAnchor = std::make_shared<BotGuideStep>();

    bool const changed = run.KillAnchorOrder != step.Order || run.KillAnchorSpawn != nearest->GetSpawnId();
    *run.KillAnchor = step;
    if (standInEntry)
    {
        run.KillAnchor->NpcId = standInEntry;
        run.KillAnchor->TargetIds.clear();
    }
    run.KillAnchor->WorldX = nearest->GetPositionX();
    run.KillAnchor->WorldY = nearest->GetPositionY();
    run.KillAnchorZ = nearest->GetPositionZ();

    if (changed)
    {
        // The copy's address is reused across orders: its cached height and walk target belong to the old one.
        run.GuideZCache.erase(run.KillAnchor.get());
        if (run.GuideMoveTarget == run.KillAnchor.get())
            run.GuideMoveTarget = nullptr;
        run.GuideBestDistance = 0.0f;
        run.KillAnchorOrder = step.Order;
        run.KillAnchorSpawn = nearest->GetSpawnId();
        DungeonGuideRow("anchored", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
            .Real("guide_x", step.WorldX).Real("guide_y", step.WorldY)
            .UInt("spawn_id", nearest->GetSpawnId()).UInt("entry", nearest->GetEntry()).Real("x", nearest->GetPositionX()).Real("y", nearest->GetPositionY())
            .Real("z", nearest->GetPositionZ()).Real("guide_yd", std::sqrt(nearestSq)).Real("pull_range", range).Emit();
    }

    return *run.KillAnchor;
}

bool BotDungeonMgr::WalkToGuideStep(Player* bot, Run& run, BotGuideStep const& step, uint32 now,
    bool movementOverridden)
{
    // A hop in flight owns the tick - the walk must not emit a
    // point move over the hop's spline.
    if (IsCrossing(bot))
        return true;

    if (!step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return false;

    // The step's `path` waypoints are walked first, in idx order (AdvanceGuidePath moves past the ones
    // reached or skipped); the walk below heads for the next one, else for the step's own point.
    uint32 const walkTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS))) * 1000u;
    AdvanceGuidePath(bot, run, step, now, walkTimeoutMs);
    BotGuideStep const& target = GuideWalkTarget(run, step);
    bool const toWaypoint = &target != &step;

    // The step's floor (GuideStepZ) when it resolves on the instance map; arrived = within the radius and on
    // that floor (BotTravelMgr::InReach), 2D otherwise. The walk below goes to that height too.
    float const arrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
    float destZ = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, target, destZ);

    if (!toWaypoint && BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, destZ, arrive, hasZ))
    {
        if (!run.GuideInPlaceMs)
            run.GuideInPlaceMs = now;
        return false;
    }

    run.GuideInPlaceMs = 0;

    // The walk's own progress clock: the give-up watchdog
    // (`Bot.Dungeon.GuideWalkTimeoutSeconds`) ends a point the party cannot get
    // any closer to - a wall, a floor no path crosses - while a party still
    // closing on a far point is not stuck, however long its walk. Its measures are the walk watchdog's (ReadWalkProgress: the
    // 3D distance, the navmesh path left while the puller is off the point's
    // floor), never the flat 2D distance; GuideBestDistance 0 restarts them.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, target.WorldX, target.WorldY, destZ, now, run.GuideGauge);
    float const distance = prog.M.D2;
    if (run.GuideBestDistance <= 0.0f)
    {
        BotTravelMgr::RestartWalkBest(run.GuideGauge, prog);
        run.GuideBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.GuideGauge, prog));
        run.GuideProgressMs = now;
    }
    else if (BotTravelMgr::NoteWalkProgress(run.GuideGauge, prog))
    {
        run.GuideBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.GuideGauge, prog));
        run.GuideProgressMs = now;
    }

    if (run.GuideMoveLogOrder != step.Order || !run.GuideMoveLogMs
        || getMSTimeDiff(run.GuideMoveLogMs, now) >= BOT_DUNGEON_GUIDE_WALK_RELOG_MS)
    {
        bool const stepChanged = run.GuideMoveLogOrder != step.Order;
        run.GuideMoveLogOrder = step.Order;
        run.GuideMoveLogMs = now;

        std::string const name = step.NpcName.empty()
            ? (step.Action == BotGuideAction::Click ? std::string("click target")
                                                    : std::string("objective"))
            : step.NpcName;
        // `Guide.step.open` once per step (the relog clock keeps pacing the walk's own bookkeeping).
        if (stepChanged)
            DungeonGuideRow("open", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
                .Str("objective", name).UInt("step_map", run.MapId).Real("step_x", step.WorldX).Real("step_y", step.WorldY)
                .Int("floor", int64(step.Floor)).Real("distance", distance).UInt("followed", run.GuideKilled.size())
                .UInt("path_points", run.Guide && run.Guide->PathAt(step.Order) ? uint32(run.Guide->PathAt(step.Order)->size()) : 0u).Emit();
    }

    if (movementOverridden)
        return true;

    // A guide point the on-mesh path cannot reach from a link
    // mouth (the SFK courtyard stairs are exactly this) commits the authored
    // traversal hop instead of leaving the party lip-stuck on the step. The probe
    // only ever happens from inside a mouth, and only NOPATH/INCOMPLETE commits -
    // otherwise the walk below is untouched.
    if (TryNavLinkCross(bot, target.WorldX, target.WorldY, destZ, "guide"))
        return true;

    // Outside every mouth, a walk that stops short goes to the near mouth of a link whose far side ends
    // nearer the point (Shadowfang Keep's loft: the walk to Lord Walden stopped 10-12 yd short, 101 legs, 18 yd from
    // the loft ramp's mouth).
    if (TryNavLinkApproach(bot, target.WorldX, target.WorldY, destZ, "guide"))
    {
        run.GuideMoveTarget = nullptr;
        return true;
    }

    bool const samePath = run.GuideMoveLogOrder == step.Order && run.GuideMoveTarget == &target
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;

    if (!samePath)
    {
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_guide"))
            BotSteer::MoveTo(bot, target.WorldX, target.WorldY, destZ, toWaypoint ? "dungeon_guide_path" : "dungeon_guide");
        run.GuideMoveTarget = &target;
    }

    return true;
}

bool BotDungeonMgr::RouteFallbackEnabled()
{
    return sConfigMgr->GetBoolDefault("Bot.Dungeon.Route.Enabled", true);
}

char const* BotDungeonMgr::RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row) const
{
    Map* const map = bot ? bot->GetMap() : nullptr;
    InstanceMap* const instance = map && map->IsLFR() ? map->ToInstanceMap() : nullptr;
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    if (!script)
        return nullptr;
    if (row.Source == "entrance")
        return "wing_entrance";
    if (row.Label.empty())
        return nullptr;
    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(map->GetId()))
    {
        Optional<uint32> const boss = script->GetBossIdOfCreatureEntry(spawn.Entry);
        if (!boss)
            continue;
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(spawn.Entry);
        if (!info || info->Name != row.Label)
            continue;
        if (script->GetBossState(*boss) != DONE && !script->CheckRequiredBosses(*boss))
            return "not_in_wing";
        return nullptr;
    }
    return nullptr;
}

void BotDungeonMgr::RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how)
{
    // One row per route row the leader is done with - `consumed` (it already stood on it when the cursor
    // reached it) or `arrived` (its walk ended there) - with the leader's gap to it: d2 within the radius, dz its height
    // over the row's floor (NULL world_z: has_z false, judged in 2D).
    BotTravelMgr::TargetMeasure const m = BotTravelMgr::Measure(bot, row.WorldX, row.WorldY, row.HasZ ? row.WorldZ : bot->GetPositionZ());
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "route_row_done").Str("how", how)
        .UInt("ordinal", row.Ordinal).Str("anchor", row.Label).Str("source", row.Source).Real("anchor_x", row.WorldX)
        .Real("anchor_y", row.WorldY).Real("anchor_z", row.WorldZ).Bool("has_z", row.HasZ).Real("radius", radius)
        .Real("d2", m.D2).Real("dz", m.Dz).Bool("same_floor", m.SameFloor).Emit();
}

bool BotDungeonMgr::AdvanceRoute(Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun)
{
    // A hop in flight owns the tick - the route must not emit a
    // point move over the hop's spline.
    if (IsCrossing(bot))
        return true;

    // The next anchor: the authored route's next
    // unconsumed row, else the map-wide nearest live attackable spawn.
    float anchorX = 0.0f;
    float anchorY = 0.0f;
    // The floor the anchor lies on - a row's world_z, a spawn's own z; anchorHasZ false (a NULL world_z)
    // judges the anchor in 2D and walks to the terrain's top, as before.
    float anchorZ = 0.0f;
    bool anchorHasZ = false;
    float arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
    std::string label;
    std::string source;
    ObjectGuid::LowType key = 0;
    bool keyIsRow = false;

    // A guided run whose guide has ended with an encounter of this instance still to fight (a kill step given up on
    // the way to its boss) walks to that boss first: the authored route's rows lead through the whole instance, back
    // past the bosses a raid finder wing does not hold.
    if (run.Guided)
        if (Map* const map = bot->GetMap())
            if (InstanceMap* const instance = map->ToInstanceMap())
                if (InstanceScript* const script = instance->GetInstanceScript())
                {
                    Creature* boss = nullptr;
                    float bossDistSq = 0.0f;
                    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
                    {
                        if (run.RouteSkippedSpawns.count(spawn.SpawnId))
                            continue;
                        Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
                        if (!IsFightableHostile(bot, creature))
                            continue;
                        Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                        if (!bossId || script->GetBossState(*bossId) == DONE || !script->CheckRequiredBosses(*bossId))
                            continue;
                        float const distSq = bot->GetExactDist2dSq(creature);
                        if (!boss || distSq < bossDistSq)
                        {
                            boss = creature;
                            bossDistSq = distSq;
                        }
                    }
                    if (boss)
                    {
                        anchorX = boss->GetPositionX();
                        anchorY = boss->GetPositionY();
                        anchorZ = boss->GetPositionZ();
                        anchorHasZ = true;
                        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
                        label = boss->GetName();
                        source = "boss_left";
                        key = boss->GetSpawnId();
                    }
                }

    if (std::vector<BotInstanceRoutePoint> const* rows = key ? nullptr : sBotGuideMgr->GetInstanceRoute(run.MapId))
    {
        for (BotInstanceRoutePoint const& row : *rows)
        {
            if (row.Ordinal < run.RouteOrder)
                continue;

            // A raid finder wing instance holds one wing: the raid enters at the wing's own entrance, so the map
            // entrance row and the rows leading to bosses this instance holds out of reach are not walked.
            if (char const* why = RouteRowOutsideWing(bot, row))
            {
                RouteRowDone(bot, run, row, row.ArriveRadius, why);
                run.RouteOrder = row.Ordinal + 1;
                continue;
            }

            float const rowArrive = std::max(row.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
            // Within the radius and on the row's floor (BotTravelMgr::InReach); 2D for a NULL world_z.
            if (BotTravelMgr::InReach(bot, row.WorldX, row.WorldY, row.WorldZ, rowArrive, row.HasZ))
            {
                // Consumed: the party already stands on it.
                RouteRowDone(bot, run, row, rowArrive, "consumed");
                run.RouteOrder = row.Ordinal + 1;
                continue;
            }

            anchorX = row.WorldX;
            anchorY = row.WorldY;
            anchorZ = row.WorldZ;
            anchorHasZ = row.HasZ;
            arrive = rowArrive;
            label = row.Label.empty() ? std::string("route point") : row.Label;
            source = row.Source;
            key = row.Ordinal;
            keyIsRow = true;
            break;
        }
    }

    if (!keyIsRow && !key)
    {
        // No table row left (or none at all): the runtime spawn-anchor fill -
        // the map-wide nearest live, attackable spawn, an unfinished instance
        // encounter first. `GetCreatureBySpawnId` resolves a spawn only while it
        // is live on this map, so a dead, despawned or off-phase spawn is skipped
        // and the next-nearest is tried.
        Map* const map = bot->GetMap();
        if (!map)
            return false;

        InstanceMap* const instance = map->ToInstanceMap();
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;

        // The party's centre, exactly as `PickNextPack` measures from: a human in
        // the party is the point the pull must not drag the party away from.
        float sx = bot->GetPositionX();
        float sy = bot->GetPositionY();
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
                {
                    sx = member->GetPositionX();
                    sy = member->GetPositionY();
                    break;
                }
            }

        Creature* boss = nullptr;
        float bossDistSq = 0.0f;
        Creature* nearest = nullptr;
        float nearestDistSq = 0.0f;

        for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
        {
            if (run.RouteSkippedSpawns.count(spawn.SpawnId))
                continue;

            Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
            if (!IsFightableHostile(bot, creature))
                continue;

            float const cdx = creature->GetPositionX() - sx;
            float const cdy = creature->GetPositionY() - sy;
            float const distSq = cdx * cdx + cdy * cdy;

            // A boss the instance holds out of reach (a raid finder wing instance's other wings, a gated encounter)
            // is not walked to.
            if (IsUnfinishedEncounterBoss(script, creature))
            {
                if (Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                    bossId && !script->CheckRequiredBosses(*bossId))
                    continue;
                if (!boss || distSq < bossDistSq)
                {
                    boss = creature;
                    bossDistSq = distSq;
                }
            }
            else if (!nearest || distSq < nearestDistSq)
            {
                nearest = creature;
                nearestDistSq = distSq;
            }
        }

        Creature* const chosen = boss ? boss : nearest;
        if (!chosen)
            return false;

        anchorX = chosen->GetPositionX();
        anchorY = chosen->GetPositionY();
        anchorZ = chosen->GetPositionZ();
        anchorHasZ = true;
        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
        label = chosen->GetName();
        source = "spawn";
        key = chosen->GetSpawnId();
        keyIsRow = false;
    }

    // A new anchor resets its own clocks.
    if (!run.RouteKeySet || run.RouteKey != key || run.RouteKeyIsRow != keyIsRow)
    {
        run.RouteKeySet = true;
        run.RouteKey = key;
        run.RouteKeyIsRow = keyIsRow;
        run.RouteProgressMs = now ? now : 1;
        run.RouteBestDistance = 0.0f;
        run.RouteMoveLogMs = 0;
        run.RouteFloorMs = 0;
    }

    // The walk's target height: the anchor's floor. A NULL world_z is the floor at the anchor nearest the
    // leader over the full height range (BotGuideMgr::NearestFloorAt), never the terrain's top (the ground under a
    // building), else the leader's height; re-read every BOT_DUNGEON_GUIDE_Z_MS and when the anchor changes.
    float destZ = anchorZ;
    if (!anchorHasZ)
    {
        if (!run.RouteFloorMs || getMSTimeDiff(run.RouteFloorMs, now) >= BOT_DUNGEON_GUIDE_Z_MS)
        {
            run.RouteFloorMs = now ? now : 1;
            if (!sBotGuideMgr->NearestFloorAt(bot, anchorX, anchorY, bot->GetPositionZ(), run.RouteFloorZ))
                run.RouteFloorZ = bot->GetPositionZ();
        }
        destZ = run.RouteFloorZ;
    }

    // Arrived (within the radius and on the anchor's floor, BotTravelMgr::InReach): consume a table row, and
    // let the next tick pick on.
    if (BotTravelMgr::InReach(bot, anchorX, anchorY, anchorZ, arrive, anchorHasZ))
    {
        if (keyIsRow)
        {
            if (std::vector<BotInstanceRoutePoint> const* rows = sBotGuideMgr->GetInstanceRoute(run.MapId))
                for (BotInstanceRoutePoint const& row : *rows)
                    if (row.Ordinal == uint32(key))
                    {
                        RouteRowDone(bot, run, row, arrive, "arrived");
                        break;
                    }
            run.RouteOrder = uint32(key) + 1;
        }
        run.RouteKeySet = false;
        return true;
    }

    // The same progress clock `WalkToGuideStep` keeps: a point the party cannot
    // get any closer to is given up on rather than walked at for ever. Its measures are the walk watchdog's (BotTravelMgr::ReadWalkProgress: the 3D
    // distance, the navmesh path left while the leader is off the anchor's floor),
    // never the flat 2D distance; a tick ROUTED_WALK_GAP_MS after the previous one
    // (a fight, another layer's walk) restarts them from where the leader stands.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, anchorX, anchorY, destZ, now, run.RouteGauge);
    float const distance = prog.M.D2;
    bool const gap = run.RouteTickMs && getMSTimeDiff(run.RouteTickMs, now) > BotRoutedWalk::ROUTED_WALK_GAP_MS;
    run.RouteTickMs = now ? now : 1;
    if (run.RouteBestDistance <= 0.0f || gap)
    {
        BotTravelMgr::RestartWalkBest(run.RouteGauge, prog);
        run.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.RouteGauge, prog));
        run.RouteProgressMs = now ? now : 1;
    }
    else if (BotTravelMgr::NoteWalkProgress(run.RouteGauge, prog))
    {
        run.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.RouteGauge, prog));
        run.RouteProgressMs = now ? now : 1;
    }

    uint32 const walkTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS))) * 1000u;
    if (walkTimeoutMs && run.RouteProgressMs && now - run.RouteProgressMs >= walkTimeoutMs)
    {
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "anchor_gave_up").Str("anchor", label)
            .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
            .Real("seconds", (now - run.RouteProgressMs) / 1000.0).Real("d3", prog.M.D3).Real("dz", prog.M.Dz)
            .Str("measure", prog.Kind).Real("progress", prog.Value).Real("best", run.RouteBestDistance).Emit();

        if (keyIsRow)
            run.RouteOrder = uint32(key) + 1;
        else
            run.RouteSkippedSpawns.insert(key);
        run.RouteKeySet = false;
        return true;
    }

    // The party's hold, before the walk: a real player who cannot follow stops
    // the march where it stands, exactly as it does before `WalkToGuideStep`.
    switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/true, movementOverridden))
    {
        case PartyHoldDecision::Advance:
            break;
        case PartyHoldDecision::Hold:
            return true;
        case PartyHoldDecision::Left:
            leftRun = true;
            return true;
    }

    if (!run.RouteMoveLogMs || getMSTimeDiff(run.RouteMoveLogMs, now) >= BOT_DUNGEON_GUIDE_WALK_RELOG_MS)
    {
        run.RouteMoveLogMs = now;
        // A row when the anchor changes, not on every relog.
        std::string const anchorKey = Trinity::StringFormat("{}|{}", label, source);
        if (run.DriveAnchorLogged != anchorKey)
        {
            run.DriveAnchorLogged = anchorKey;
            RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "advancing").Str("anchor", label)
                .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
                .Bool("anchor_has_z", anchorHasZ).Int("ordinal", keyIsRow ? int64(key) : -1).Real("distance", distance)
                .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Emit();
        }
    }

    if (movementOverridden)
        return true;

    // The same walk `WalkToGuideStep` uses: a point move to the anchor's floor (destZ above),
    // re-issued only when this anchor is not the one already being walked.
    // `WalkToGuideStep` keys this on the step's own order, and the route must
    // too: the destack sweep installs its own point motions on a parked party,
    // so testing only the motion *type* makes the walk never leave the landing
    // point (the party steps aside for ever instead of advancing).

    // Before walking the anchor, a bot standing in a link mouth
    // whose on-mesh path to it is NOPATH/INCOMPLETE commits the authored hop. The
    // far mouth is the route anchor beyond the split (the SFK stairs), so the
    // route then continues on the far side.
    if (TryNavLinkCross(bot, anchorX, anchorY, destZ, "route"))
        return true;

    // Outside every mouth, an anchor on another navmesh island (the next boss beyond a bridge) is walked over
    // the chain of links that joins the two islands.
    if (TryNavLinkApproach(bot, anchorX, anchorY, destZ, "route"))
    {
        run.RouteMoveKeySet = false;
        return true;
    }

    bool const samePath = run.RouteMoveKeySet && run.RouteMoveKey == key
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;

    if (!samePath)
    {
        run.RouteMoveKey = key;
        run.RouteMoveKeySet = true;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_route"))
            BotSteer::MoveTo(bot, anchorX, anchorY, destZ, "dungeon_route");
    }

    return true;
}

void BotDungeonMgr::GuideChat(Run const& run, Group* group, Player* speaker, BotGuideStep const& step, std::string const& role,
    std::string const& text)
{
    if (!group || !speaker || !speaker->GetSession() || text.empty())
        return;

    // The same broadcast the bots' `state goal` answer uses (`BotMgr::HandleGroupChat`):
    // the packet goes to the group's sessions, a socket-less bot's own copy is
    // dropped by `WorldSession::SendPacket`, and a real player in the party reads
    // it in their chat frame.
    WorldPackets::Chat::Chat packet;
    packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, speaker, nullptr, text);
    group->BroadcastPacket(packet.Write(), false);

    DungeonGuideRow("tip", speaker, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("kind", "party_chat").Str("speaker_role", GuideRoleName(GuideRoleIndex(speaker))).Str("tactic", role)
        .Str("text", text).Emit();
}

void BotDungeonMgr::AnnounceGuideStep(Run& run, BotGuideStep const& step, Player* voice)
{
    uint32 const order = step.Order;
    if (!run.Guided || !run.Guide || run.GuideTippedOrder == order)
        return;

    run.GuideTippedOrder = order;

    Group* const group = voice ? voice->GetGroup() : nullptr;
    if (!group)
        return;

    bool const chat = sConfigMgr->GetBoolDefault("Bot.Dungeon.GuideChat", true);

    // One speaker per role, chosen once per step: the first member of the party
    // holding it (see `PickGuideSpeaker`).
    Player* speakers[GUIDE_ROLE_COUNT] = { nullptr, nullptr, nullptr };
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        uint8 const role = GuideRoleIndex(member);
        if (!speakers[role])
            speakers[role] = member;
    }

    // The step's own line first, in the run's voice: the puller is the party's
    // tank (the march anchor), and this is the line a human reading the guide
    // would go by ("Press _I_ and queue for The Stockade", "kill Randolph
    // Moloch").
    if (chat && !step.GuideText.empty())
        GuideChat(run, group, voice, step, std::string(), step.GuideText);

    // Which tactic line belongs to which role, for this step only: the tips of a
    // dungeon block sit at the same step order as the boss they are about.
    for (BotGuideStep const& tip : run.Guide->Steps)
    {
        if (tip.Order != order || tip.Action != BotGuideAction::Tip || tip.Tip.empty() || run.GuideOnlyFalse.count(tip.StepId))
            continue;

        // The party's chat: once per line, through the role's own speaker.
        if (chat)
            if (Player* const speaker = PickGuideSpeaker(speakers, tip.Role))
                GuideChat(run, group, speaker, step, tip.Role, tip.Tip);

        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
                continue;

            // A general tip (no role) is the party's; a role-tagged one is only
            // the members holding that role.
            std::string const roleUpper = GuideRoleTag(GuideRoleIndex(member));
            bool const addressed = tip.Role.empty()
                || tip.Role.find(roleUpper) != std::string::npos
                || tip.Role.find("EVERYONE") != std::string::npos;
            if (!addressed)
                continue;

            std::string const role = GuideRoleName(GuideRoleIndex(member));
            run.MemberTips[member->GetGUID()] = Trinity::StringFormat("{}: {}", role, tip.Tip);

            DungeonGuideRow("tip", member, run.Guide->Key, step, run.Group, run.InstanceId).Str("kind", "member_tip")
                .Str("role", role).Str("text", tip.Tip).Str("mechanism", GuideTipMechanism(tip.Tip)).Emit();
        }
    }
}

bool BotDungeonMgr::PartyFightingPack(Player* bot, Run& run) const
{
    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        for (ObjectGuid const& guid : run.Pack)
        {
            if (member->GetVictim() && member->GetVictim()->GetGUID() == guid)
                return true;
            if (member->getAttackers().count(ObjectAccessor::GetCreature(*member, guid)))
                return true;
        }
    }

    return false;
}

Creature* BotDungeonMgr::NearestAlivePackMember(Player* bot, Run& run) const
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;

    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!IsFightableHostile(bot, creature))
            continue;
        // A member the puller dropped as unreachable and never engaged is not re-opened on.
        if (BotAI::HoldsUnreachable(bot, guid))
            continue;

        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }

    return best;
}

bool BotDungeonMgr::PartyGathered(Player* bot, Run& run, std::string& outWorstName, float& outWorstDistance,
    uint32& outNear, uint32& outMembers, bool& outRecovering, std::string* outBlind, bool walk, uint32* outCrossing,
    Player** outWorst, float radiusOverride) const
{
    float const radius = radiusOverride > 0.0f ? radiusOverride : GatherRadiusFor(bot);

    float const fullRadius = GatherRadiusFor(bot);

    outRecovering = false;
    if (outCrossing)
        *outCrossing = 0;

    Group* const group = bot->GetGroup();
    if (!group)
        return true;

    outNear = 1;               // the puller itself
    outMembers = 1;
    outWorstDistance = 0.0f;

    uint32 const now = getMSTime();

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        ++outMembers;

        // The walk's question - a living bot member that stands somewhere. A member on the floor, a real
        // player (the human leash's subject) and a member whose navigation-link hop is in flight are not measured.
        if (walk)
        {
            if (!member->IsAlive() || IsRealPlayer(member))
                continue;
            if (IsCrossing(member))
            {
                if (outCrossing)
                    ++*outCrossing;
                continue;
            }
            if (auto const stranded = run.RegroupStranded.find(member->GetGUID());
                stranded != run.RegroupStranded.end() && stranded->second.Stranded)
                continue;
        }

        // A member on the floor is *waited for*: the party does not open the next pack while one of
        // its own is recovering from corpse recovery. Without the wait the puller pulls into
        // a collapsing party and the corpse comes back inside the same pack and dies again. The wait is bounded by the recovery itself
        // (`BOT_DUNGEON_RECOVERY_HOLD_MS`): a corpse that is not coming back (recovery off, or a
        // member that cannot be revived) must not hold the run for good.
        if (!member->IsAlive())
        {
            std::map<ObjectGuid, uint32>::const_iterator const since = run.RecoveringSinceMs.find(member->GetGUID());
            if (since != run.RecoveringSinceMs.end()
                && getMSTimeDiff(since->second, now) < BOT_DUNGEON_RECOVERY_HOLD_MS)
            {
                outRecovering = true;
                outWorstName = member->GetName();
                // The distance goes with the name whoever is waited for: the
                // gather hold's give-up line has to name the straggler *and* say how far
                // back it is, and a corpse waiting to be raised is a straggler
                // too.
                outWorstDistance = std::max(outWorstDistance, bot->GetDistance(member));
                continue;
            }
        }

        float const distance = bot->GetDistance(member);
        // Inside the radius is not enough - a member behind a wall or round a corner cannot heal or
        // help the tank the moment it opens. A dead member past its recovery hold is not waited for at all.
        // The walk and the pull ask one sight question: a member inside the radius counts as gathered only when its
        // eyes and the puller's meet (`BotSteer::UnitsEyesMeet`: two-way, eye height, M2s ignored - the follower's own
        // stop test and spell line of sight). A follower held for sight re-picks a stop that sees the anchor every
        // `BOT_STOP_TEST_MS`, so the hold releases; sight is required both to start and to release the hold. The
        // core's `IsWithinLOSInMap` default is one way and M2-blocked: where the two disagree on a member inside the
        // radius the run says so once per relog (`Group.lead.sight`).
        bool sight = !member->IsAlive();
        if (!sight)
        {
            sight = BotSteer::UnitsEyesMeet(bot, member);
            if (distance <= radius && (!run.SightLogMs || getMSTimeDiff(run.SightLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS))
            {
                bool const core = member->IsWithinLOSInMap(bot);
                if (core != sight)
                {
                    run.SightLogMs = now ? now : 1;
                    RunRow("lead", "sight", bot, run.Group, run.InstanceId).Str("member", member->GetName())
                        .Bool("core_los", core).Bool("eyes_meet", sight).Real("yd", distance)
                        .Real("x", member->GetPositionX()).Real("y", member->GetPositionY()).Real("z", member->GetPositionZ())
                        .Real("tank_x", bot->GetPositionX()).Real("tank_y", bot->GetPositionY()).Real("tank_z", bot->GetPositionZ())
                        .Real("eye_z", BotSteer::EyeZ(member->GetMap(), member->GetPhaseShift(), member->GetPositionX(),
                            member->GetPositionY(), member->GetPositionZ(), member->GetCollisionHeight()))
                        .Real("tank_eye_z", BotSteer::EyeZ(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(),
                            bot->GetPositionY(), bot->GetPositionZ(), bot->GetCollisionHeight()))
                        .Emit();
                }
            }
        }
        bool near = distance <= radius && sight;
        // A member standing on its arrived follow stop is as close as the follow layer puts it: a running walk hold's
        // tighter release radius does not apply to it, the full gather radius does.
        if (!near && radiusOverride > 0.0f && sight && member->IsAlive() && distance <= fullRadius)
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI()))
                near = ai->StandsOnFollowStop(bot->GetGUID(), now);
        if (near)
            ++outNear;
        else if (std::max(distance, 0.1f) > outWorstDistance)
        {
            outWorstDistance = std::max(distance, 0.1f);
            outWorstName = member->GetName();
            if (!sight && outBlind && outBlind->empty())
                *outBlind = member->GetName();
            if (outWorst)
                *outWorst = member;
        }
    }

    return !outRecovering && outWorstDistance <= 0.0f;
}

void BotDungeonMgr::MeasureGather(Player* bot, Run const& run, float& outWorstYd, std::string& outWorstName,
    bool& outAllSight, uint32& outLiving) const
{
    outWorstYd = 0.0f;
    outWorstName.clear();
    outAllSight = true;
    outLiving = 1;

    Group* const group = bot->GetGroup();
    if (!group)
        return;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        ++outLiving;
        float const distance = bot->GetDistance(member);
        if (distance > outWorstYd)
        {
            outWorstYd = distance;
            outWorstName = member->GetName();
        }
        if (!BotSteer::UnitsEyesMeet(bot, member))
            outAllSight = false;
    }
}

bool BotDungeonMgr::ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
    float& outMargin, float extraYd, bool roamFar, float roamExtraYd, std::vector<ObjectGuid> const* exclude) const
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return IsFightableHostile(Bot, creature) && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE);
        }
    } check{ bot };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // `GetAttackDistance` is clamped by the core at 45 yd. The hold spot and the patrol gate look for a
    // patrol or wanderer further out (its path or wander area, not where it stands now, is what reaches the point);
    // a member's move only counts the roamers near enough to walk in while it stands there.
    float const stillSearch = 45.0f + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
    // A boss's aggro radius adds its combat reach to the clamped attack distance (The Twin Fangs scale to 28 yd), so the
    // search reaches that much further for it.
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher,
        (roamFar ? std::max(stillSearch, BOT_DUNGEON_ROAM_SEARCH_YARDS + extraYd + roamExtraYd) : stillSearch)
            + BOT_DUNGEON_BOSS_REACH_SEARCH_YD);

    // The patrol horizon is the expected rest of the fight, counted once per call.
    uint32 livingPack = 0;
    if (!roamFar)
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, guid))
                if (member->IsAlive())
                    ++livingPack;
    uint32 const roamHorizonMs = std::clamp(BOT_DUNGEON_ROAM_HORIZON_PER_PACK_MS * livingPack,
        BOT_DUNGEON_ROAM_HORIZON_MIN_MS, BOT_DUNGEON_ROAM_HORIZON_MAX_MS);

    bool clear = true;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
            continue;
        if (exclude && std::find(exclude->begin(), exclude->end(), creature->GetGUID()) != exclude->end())
            continue;

        float margin = std::numeric_limits<float>::max();
        // An encounter's boss is tested in 3D against its aggro reach (the core's start-of-combat check measures the
        // distance with the height); the 6 yd height filter would drop a boss standing far below the spot's platform.
        bool const boss = IsEncounterBoss(creature);
        float const distance = boss ? creature->GetExactDist(x, y, z) : creature->GetExactDist2d(x, y);
        if (!boss && creature->GetExactDist2d(x, y) > (roamFar ? std::max(stillSearch, BOT_DUNGEON_ROAM_SEARCH_YARDS + extraYd + roamExtraYd) : stillSearch))
            continue;   // beyond the search radius without the boss allowance
        if ((boss || std::fabs(creature->GetPositionZ() - z) <= BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            && distance <= stillSearch + (boss ? creature->GetCombatReach() : 0.0f))
        {
            float const reach = creature->GetAttackDistance(bot) + AggroReachExcess(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
            margin = distance - reach;
            if (margin < 0.0f && !creature->IsWithinLOS(x, y, z + 2.0f))
                margin = std::numeric_limits<float>::max();   // inside the radius but it cannot see the point: no aggro from there
        }

        RoamThreat roam;
        bool roamCounts = RoamThreatOf(bot, creature, x, y, z, extraYd + (roamFar ? roamExtraYd : 0.0f), roam, !roamFar)
            && (roamFar || creature->GetExactDist2d(x, y) <= roam.Reach + BOT_DUNGEON_ROAM_NEAR_YD);
        if (roamCounts && !roamFar && roam.PathId)
        {
            // A member's move: a patrol counts only when its walk reaches the point soon.
            std::vector<RoamSpot> const here{ RoamSpot{ x, y, z, extraYd } };
            PatrolCourse course;
            if (PatrolCourseOf(creature, roam.PathId, creature->GetAttackDistance(bot), here, course)
                && course.ReturnMs > roamHorizonMs)
                roamCounts = false;
        }
        if (roamCounts)
        {
            float const roamMargin = roam.Distance - roam.Reach;
            if (roamMargin >= 0.0f || roam.Reaches)
                margin = std::min(margin, roamMargin);
        }

        if (margin == std::numeric_limits<float>::max())
            continue;

        if (margin < outMargin)
        {
            outMargin = margin;
            outNearest = creature;
        }
        if (margin < 0.0f)
            clear = false;
    }

    return clear;
}

void BotDungeonMgr::PickHoldSpot(Player* bot, Run& run, Creature* head)
{
    run.HoldSpotSet = false;
    run.HoldOpenedMs = 0;
    run.HoldReturnLogged = false;
    run.HoldComeTarget = ObjectGuid::Empty;
    run.HoldComeSinceMs = 0;
    run.HoldComeBestYd = 0.0f;
    run.HoldNotComingTarget = ObjectGuid::Empty;
    run.HoldTarget = ObjectGuid::Empty;
    run.HoldTargetSinceMs = 0;
    run.HoldReleasedTarget = ObjectGuid::Empty;
    run.HoldBossKeptTarget = ObjectGuid::Empty;
    run.HoldGateTarget = ObjectGuid::Empty;
    run.SightTarget = ObjectGuid::Empty;
    run.SightPhase = 0;
    run.SightTestMs = 0;
    run.SightDone.clear();
    run.SightMemberSpot.clear();

    // The candidates: where the tank stands now (the point the party gathered on), then its own trail back,
    // newest first, up to `BOT_DUNGEON_HOLD_SPOT_BACK_YD` from here. Every one of them is a point the tank walked.
    std::vector<std::array<float, 3>> candidates;
    candidates.push_back({ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() });
    for (auto it = run.Trail.rbegin(); it != run.Trail.rend(); ++it)
    {
        if (bot->GetExactDist((*it)[0], (*it)[1], (*it)[2]) > BOT_DUNGEON_HOLD_SPOT_BACK_YD)
            break;
        candidates.push_back(*it);
    }

    uint32 tried = 0;
    Creature* bestNearest = nullptr;
    float bestMargin = -std::numeric_limits<float>::max();
    size_t bestIndex = 0;
    bool found = false;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        ++tried;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        // A patrol's path or a wanderer's area counts with the party's spread round the spot - the members
        // stand off the tank's point, and a patrol walking past aggroes on them.
        bool const clear = ClearOfUnengaged(bot, run, candidates[i][0], candidates[i][1], candidates[i][2], nearest, margin,
            0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (clear)
        {
            bestIndex = i;
            bestNearest = nearest;
            bestMargin = margin;
            found = true;
            break;
        }
        // None clear: the one with the widest margin is the spot.
        if (margin > bestMargin)
        {
            bestMargin = margin;
            bestNearest = nearest;
            bestIndex = i;
        }
    }

    run.HoldSpotSet = true;
    run.HoldX = candidates[bestIndex][0];
    run.HoldY = candidates[bestIndex][1];
    run.HoldZ = candidates[bestIndex][2];

    BotEvent row = RunRow("pull", "hold_spot", bot, run.Group, run.InstanceId);
    row.Str("result", found ? "clear" : "none_clear").UInt("pull_n", run.Pulls).Real("spot_x", run.HoldX)
        .Real("spot_y", run.HoldY).Real("spot_z", run.HoldZ).Real("back_yd", bot->GetExactDist(run.HoldX, run.HoldY, run.HoldZ))
        .UInt("candidates", uint32(candidates.size())).UInt("tried", tried)
        .Real("head_yd", head ? head->GetExactDist(run.HoldX, run.HoldY, run.HoldZ) : 0.0f);
    if (bestNearest)
        row.UInt("nearest_entry", bestNearest->GetEntry()).Str("nearest_name", bestNearest->GetName())
            .UInt("nearest_spawn", uint32(bestNearest->GetSpawnId()))
            .Real("nearest_yd", bestNearest->GetExactDist2d(run.HoldX, run.HoldY))
            .Real("nearest_aggro_yd", bestNearest->GetAttackDistance(bot)).Real("margin_yd", bestMargin);
    row.Emit();
}

bool BotDungeonMgr::TankMoveAllowed(Player* tank, float x, float y, float z, char const* what)
{
    if (!tank)
        return true;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return true;

    return MemberMoveAllowed(tank, x, y, z, what);
}

namespace
{
    /// The member's role on the refusal rows: tank, healer, melee or ranged.
    char const* MemberRole(Player* bot)
    {
        if (sBotLfgMgr->IsPartyTank(bot))
            return "tank";
        switch (BotAI::ResolveCombatPosture(bot))
        {
            case BotAI::CombatPosture::Healer: return "healer";
            case BotAI::CombatPosture::Ranged: return "ranged";
            default: return BotAI::IsMeleeHealer(bot) ? "healer" : "melee";
        }
    }
}

bool BotDungeonMgr::InRunOnMap(Player const* bot) const
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->MapId == bot->GetMapId();
}

Creature* BotDungeonMgr::FollowNextTarget(Player* member) const
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return nullptr;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return nullptr;
    if (!entry || entry->MapId != member->GetMapId() || entry->Pack.empty())
        return nullptr;
    Creature* const head = ObjectAccessor::GetCreature(*member, entry->Pack.front());
    return head && head->IsAlive() && !head->IsInCombat() ? head : nullptr;
}

bool BotDungeonMgr::ReleaseChaseApproach(Player* bot, char const* why)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const held = bot ? _navApproach.find(bot->GetGUID()) : _navApproach.end();
    if (held == _navApproach.end() || held->second.TargetGuid.IsEmpty())
        return false;
    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
        .Str("result", "released").Str("why", why).Str("reason", "chase")
        .Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz))
        .UInt("target_guid", held->second.TargetGuid.GetCounter()).Emit();
    _navApproach.erase(held);
    return true;
}

bool BotDungeonMgr::DropNavApproach(Player* bot, char const* why)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    auto const held = bot ? _navApproach.find(bot->GetGUID()) : _navApproach.end();
    if (held == _navApproach.end())
        return false;
    BotEvent("Travel", "navlink", "approach").Bot(bot).Str("via", "dungeon").UInt("link", held->second.LinkId)
        .Str("result", "released").Str("why", why).Real("to_mouth", bot->GetExactDist(held->second.Nx, held->second.Ny, held->second.Nz))
        .Real("start_z", held->second.StartZ).Emit();
    _navApproach.erase(held);
    return true;
}

BotDungeonMgr::UseLinkHint BotDungeonMgr::FollowUseLink(Player* member, Player* anchor) const
{
    UseLinkHint hint;
    if (!member || !anchor || !member->GetMap() || !member->GetMap()->IsDungeon())
        return hint;
    // Lock order controller -> nav.
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (!entry.Member())
        return hint;
    if (!entry || entry->MapId != member->GetMapId())
        return hint;
    Run const& run = *entry;
    if (auto const held = _navApproach.find(member->GetGUID()); held != _navApproach.end())
    {
        hint.What = UseLinkHint::Approach;
        hint.LinkId = held->second.LinkId;
        hint.Nx = held->second.Nx;
        hint.Ny = held->second.Ny;
        hint.Nz = held->second.Nz;
        hint.Radius = held->second.Radius;
        return hint;
    }
    std::map<uint32, std::vector<NavLink>>::const_iterator const links = _navLinks.find(member->GetMapId());
    if (links == _navLinks.end())
        return hint;
    uint32 const now = getMSTime();
    for (NavLink const& link : links->second)
    {
        if (!link.UseType)
            continue;
        float const toNear = std::hypot(member->GetPositionX() - link.Ax, member->GetPositionY() - link.Ay);
        float const toFar = std::hypot(member->GetPositionX() - link.Bx, member->GetPositionY() - link.By);
        if (anchor->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
            hint.What = UseLinkHint::InMouth;
        else if (run.TankUseLinkId == link.Id && run.TankUseLinkMs && getMSTimeDiff(run.TankUseLinkMs, now) < BOT_DUNGEON_USE_FOLLOW_MS
            && toNear < toFar && member->GetExactDist2d(anchor) > 15.0f)
            hint.What = UseLinkHint::Crossed;
        else
            continue;
        hint.LinkId = link.Id;
        hint.Nx = link.Ax;
        hint.Ny = link.Ay;
        hint.Nz = link.Az;
        hint.Radius = link.Radius;
        return hint;
    }
    return hint;
}

bool BotDungeonMgr::MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd, bool log)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (ClearOfUnengaged(bot, run, x, y, z, nearest, margin, extraYd))
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.MoveRefusedBy[bot->GetGUID()];
    ++throttle.second;
    // The tank's own rows keep the run-wide clock they always had; every other member has its own.
    bool const isTank = run.Tank == bot->GetGUID();
    uint32& lastMs = isTank ? run.MoveRefusedLogMs : throttle.first;
    if (lastMs && getMSTimeDiff(lastMs, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    lastMs = now ? now : 1;

    BotEvent row = RunRow("pull", "move_refused", bot, run.Group, run.InstanceId);
    row.Str("what", kind).Str("kind", kind).Str("role", MemberRole(bot)).UInt("refused", throttle.second)
        .UInt("pull_n", run.Pulls).Real("dest_x", x).Real("dest_y", y).Real("dest_z", z).Real("extra_yd", extraYd)
        .Real("from_yd", bot->GetExactDist(x, y, z));
    throttle.second = 0;
    if (nearest)
        row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
            .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(x, y))
            .Real("nearest_aggro_yd", nearest->GetAttackDistance(bot)).Real("margin_yd", margin);
    row.Emit();
    return false;
}

bool BotDungeonMgr::MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin)
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    return ClearOfUnengaged(bot, *entry, x, y, z, outNearest, outMargin);
}

Creature* BotDungeonMgr::PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target)
{
    if (!bot || !InRunOnMap(bot))
    {
        outMargin = std::numeric_limits<float>::max();
        return nullptr;
    }
    return WalkEntersUnengagedBoss(bot, points, outX, outY, outZ, outMargin, target);
}

Creature* BotDungeonMgr::WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target) const
{
    outMargin = std::numeric_limits<float>::max();
    if (!mover || !mover->GetMap() || !mover->GetMap()->IsDungeon())
        return nullptr;
    Player* const owner = mover->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner)
        return nullptr;

    struct BossCheck
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature)
                && Bot->IsValidAttackTarget(creature);
        }
    } check{ owner };
    std::vector<Unit*> bosses;
    Trinity::UnitListSearcher searcher(mover->GetPhaseShift(), bosses, check);
    Cell::VisitAllObjects(mover->GetPositionX(), mover->GetPositionY(), mover->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    if (bosses.empty())
        return nullptr;

    // The walk is sampled every 2 yd from the mover's own position to the walk's end.
    G3D::Vector3 a(mover->GetPositionX(), mover->GetPositionY(), mover->GetPositionZ());
    std::vector<G3D::Vector3> walk{ a };
    walk.insert(walk.end(), points.begin(), points.end());
    for (size_t i = 0; i < walk.size(); ++i)
    {
        G3D::Vector3 const from = i ? walk[i - 1] : walk[0];
        G3D::Vector3 const& to = walk[i];
        uint32 const steps = i ? std::max<uint32>(1u, uint32((to - from).length() / 2.0f)) : 1u;
        for (uint32 k = 1; k <= steps; ++k)
        {
            G3D::Vector3 const p = from + (to - from) * (float(k) / float(steps));
            for (Unit* unit : bosses)
            {
                Creature* const boss = unit->ToCreature();
                if (boss == target || std::fabs(boss->GetPositionZ() - p.z) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
                    continue;
                float const margin = boss->GetExactDist2d(p.x, p.y) - (AggroRadius(boss, mover) + BOT_DUNGEON_CLEAR_SPOT_MARGIN);
                if (margin < 0.0f)
                {
                    outX = p.x;
                    outY = p.y;
                    outZ = p.z;
                    outMargin = margin;
                    return boss;
                }
            }
        }
    }
    return nullptr;
}

bool BotDungeonMgr::PetMoveAllowed(Unit* pet, Unit* target)
{
    if (!pet || !target || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession() || !InRunOnMap(owner))
        return true;
    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member() || !entry)
        return true;
    Run& run = *entry;

    char const* why = nullptr;
    Creature* boss = nullptr;
    float x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ(), margin = 0.0f;
    Creature* const creature = target->ToCreature();
    // An encounter boss not fighting the party is the tank's to open: a pet or guardian does not attack it.
    if (creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature))
    {
        why = "boss_target";
        boss = creature;
    }
    else
    {
        // The pet's walk to its target (its spline, else the straight line) does not enter an un-engaged boss's aggro radius.
        std::vector<G3D::Vector3> points;
        if (pet->movespline->Initialized() && !pet->movespline->Finalized())
            points.assign(pet->movespline->GetPathPoints().begin(), pet->movespline->GetPathPoints().end());
        points.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        if ((boss = WalkEntersUnengagedBoss(pet, points, x, y, z, margin, target)))
            why = "boss_radius";
        else
        {
            // The pet fights from melee reach round the target, on any side: the target's point counts with that ring.
            float const ring = target->GetCombatReach() + pet->GetCombatReach();
            struct BossCheck
            {
                Player* Bot;
                bool operator()(Unit* unit) const
                {
                    Creature* const c = unit ? unit->ToCreature() : nullptr;
                    return c && c->IsAlive() && !c->IsInCombat() && IsEncounterBoss(c) && Bot->IsValidAttackTarget(c);
                }
            } check{ owner };
            std::vector<Unit*> bosses;
            Trinity::UnitListSearcher searcher(pet->GetPhaseShift(), bosses, check);
            Cell::VisitAllObjects(target->GetPositionX(), target->GetPositionY(), pet->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
            for (Unit* unit : bosses)
            {
                Creature* const b = unit->ToCreature();
                if (b == target || std::fabs(b->GetPositionZ() - target->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
                    continue;
                float const m = b->GetExactDist2d(target) - (AggroRadius(b, pet) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + ring);
                if (m < 0.0f)
                {
                    boss = b;
                    margin = m;
                    why = "boss_radius_melee";
                    break;
                }
            }
        }
    }
    if (!why)
        return true;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.PetRefusedBy[pet->GetGUID()];
    ++throttle.second;
    if (!throttle.first || getMSTimeDiff(throttle.first, now) >= BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
    {
        throttle.first = now ? now : 1;
        RunRow("pull", "pet_refused", owner, run.Group, run.InstanceId).Str("why", why).Str("pet", pet->GetName())
            .UInt("pet_entry", pet->GetEntry()).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Str("boss", boss->GetName()).UInt("boss_entry", boss->GetEntry()).Real("margin_yd", margin)
            .Real("x", x).Real("y", y).Real("z", z).Real("boss_yd", boss->GetExactDist2d(pet)).UInt("refused", throttle.second).Emit();
        throttle.second = 0;
    }
    return false;
}

bool BotDungeonMgr::FightsParty(Unit const* target, Group const* group)
{
    if (!target || !group)
        return false;

    auto const partyUnit = [group](Unit const* unit)
    {
        Player const* const player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && player->GetGroup() == group;
    };

    // The direct tests, shared by the target and (one level) its summoner.
    auto const direct = [&](Unit const* unit)
    {
        if (partyUnit(unit->GetVictim()))
            return true;

        if (ThreatManager::CanHaveThreatList(unit))
            for (ThreatReference const* ref : unit->GetThreatManager().GetUnsortedThreatList())
                if (ref->GetThreat() > 0.0f && partyUnit(ref->GetVictim()))
                    return true;

        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != unit->GetMap())
                continue;
            if (member->getAttackers().count(const_cast<Unit*>(unit)))
                return true;
            if (unit->GetCombatManager().IsInCombatWith(member))
                return true;
            if (Pet const* const pet = member->GetPet())
            {
                if (pet->getAttackers().count(const_cast<Unit*>(unit)))
                    return true;
                if (unit->GetCombatManager().IsInCombatWith(pet))
                    return true;
            }
        }
        return false;
    };

    if (direct(target))
        return true;

    // A summon of a creature that fights the party (a passive add with a combat reference but no victim or threat), and
    // a hostile summon whose summoner is a party member (a prison such as an ice tomb around the member, which the
    // fight already includes).
    if (target->IsSummon())
        if (TempSummon const* const summon = target->ToTempSummon())
            if (Unit const* const summoner = summon->GetSummonerUnit())
                if (summoner != target && (partyUnit(summoner) || (summoner->GetTypeId() == TYPEID_UNIT && direct(summoner))))
                    return true;
    return false;
}

float BotDungeonMgr::EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered)
{
    casterCentered = false;
    if (!spell)
        return 0.0f;
    float radius = 0.0f;
    // A self aura that triggers an area spell on every tick (the Felguard's Felstorm 89751 -> 89753, a
    // periodic trigger on the caster) reaches what its triggered spell reaches: one level of trigger is followed.
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            // An areatrigger the spell puts round the caster (Halo 120644: a ring created where the priest stands, or
            // attached to the priest with Divine Halo) reaches what its shape reaches, the largest the shape grows to.
            bool const atCaster = ((effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER_2))
                    && effect.TargetA.GetTarget() == TARGET_DEST_CASTER)
                || (effect.IsAura(SPELL_AURA_AREA_TRIGGER) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER);
            if (atCaster && effect.MiscValue > 0)
                if (AreaTriggerCreateProperties const* const at = sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ uint32(effect.MiscValue), false }))
                    if (float const r = at->Shape.GetMaxSearchRadius(); r > radius)
                    {
                        radius = r;
                        casterCentered = true;
                    }
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                // A cone (Rushing Wind Kick 468179, a 25 yd cone from the caster) reaches what stands in front of the
                // caster within its radius; it is counted as the full circle round the caster.
                bool const cone = target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE;
                if ((target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA && !cone) || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                float const r = effect.CalcRadius(caster, index).Max;
                if (r > radius)
                {
                    radius = r;
                    casterCentered = cone || effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
                        || effect.TargetA.GetTarget() == TARGET_DEST_CASTER;
                }
            }
        }
    };
    scan(spell, scan, true);
    return radius;
}

namespace
{
// A spell that is never prepared: it loads the spell's scripts and runs their area target filter on a candidate list.
class BotAreaSelectProbe : public Spell
{
public:
    BotAreaSelectProbe(Unit* caster, SpellInfo const* info, Unit* explicitTarget) : Spell(caster, info, TRIGGERED_FULL_MASK)
    {
        SpellCastTargets targets;
        if (explicitTarget)
            targets.SetUnitTarget(explicitTarget);
        InitExplicitTargets(targets);
        LoadScripts();
    }

    bool Keeps(Unit* candidate, SpellEffIndex effIndex, SpellImplicitTargetInfo const& target)
    {
        std::list<WorldObject*> list{ candidate };
        CallScriptObjectAreaTargetSelectHandlers(list, effIndex, target);
        return !list.empty();
    }
};
}

bool BotDungeonMgr::AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate)
{
    if (!caster || !spell || !candidate || !caster->IsInWorld())
        return true;
    bool anyArea = false;
    bool selected = false;
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        std::unique_ptr<BotAreaSelectProbe> probe;
        bool const scripted = [&] { SpellScriptsBounds const b = sObjectMgr->GetSpellScriptsBounds(info->Id); return b.first != b.second; }();
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (selected || !effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (selected || target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                anyArea = true;
                if (!scripted)
                {
                    selected = true;
                    continue;
                }
                if (!probe)
                    probe = std::make_unique<BotAreaSelectProbe>(caster, info, explicitTarget);
                selected = probe->Keeps(candidate, effect.EffectIndex, target);
            }
        }
    };
    scan(spell, scan, true);
    return selected || !anyArea;
}

bool BotDungeonMgr::PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target)
{
    if (!pet || !spell || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession())
        return true;
    bool centred = false;
    float const radius = EnemyAreaRadius(spell, pet, centred);
    if (radius <= 0.0f)
        return true;
    Unit const* const centre = centred || !target ? pet : target;
    return AreaOpenAllowed(owner, centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(), radius, "pet_area", spell->Id, true,
        pet, const_cast<Unit*>(target));
}

void BotDungeonMgr::NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition)
{
    if (!caster || !victim || !spell || victim->GetTypeId() != TYPEID_UNIT || !victim->GetMap() || !victim->GetMap()->IsDungeon())
        return;
    Unit* const casterUnit = caster->ToUnit();
    Player* const owner = casterUnit ? casterUnit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner || !owner->GetSession() || !owner->GetSession()->IsBotSession() || owner->GetMap() != victim->GetMap())
        return;
    Creature* const creature = victim->ToCreature();
    // A dead creature is no opener: a projectile or a splash that lands after the killing blow puts nothing in combat.
    if (!creature->IsAlive() || creature->IsCritter() || creature->IsPet() || creature->IsControlledByPlayer())
        return;
    Group* const group = owner->GetGroup();
    if (!group)
        return;

    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member())
        return;
    if (!entry || entry->MapId != owner->GetMapId())
        return;
    Run& run = *entry;
    if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || FightsParty(creature, group))
        return;
    // One row per creature per run: the hit that opens it (it fights the party from this hit on).
    if (!run.OpenHitSeen.insert(creature->GetGUID()).second)
        return;

    bool centred = false;
    float const radius = EnemyAreaRadius(spell, casterUnit, centred);
    Player* const tank = run.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*owner, run.Tank);
    RunRow("pull", "area_hit", owner, run.Group, run.InstanceId).Str("role", MemberRole(owner))
        .UInt("spell", spell->Id).Bool("area", radius > 0.0f).Real("radius", radius)
        .Str("caster", casterUnit->GetName()).UInt("caster_entry", casterUnit->GetEntry()).Bool("pet", casterUnit != owner)
        .Str("target", creature->GetName()).UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Bool("in_combat", creature->IsInCombat()).UInt("miss", missCondition)
        .Real("caster_yd", casterUnit->GetExactDist(creature)).Real("tank_yd", tank ? tank->GetExactDist(creature) : -1.0f)
        .UInt("pull_n", run.Pulls).UInt("pack", uint32(run.Pack.size())).Emit();
}

bool BotDungeonMgr::AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log,
    Unit* caster, Unit* explicitTarget)
{
    if (!bot || radius <= 0.0f || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    Run& run = *entry;
    // The tank's own area spell is tested too, on the same terms: the pull's committed pack (`run.Pack`,
    // set in `Pull` before the tank engages) and whatever already fights the party are allowed - its opening Thunder
    // Clap on the pack goes - and a creature beside them that neither is refuses.
    if (run.Tank.IsEmpty())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    Group* const group = bot->GetGroup();
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap() || !group)
        return true;

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return IsFightableHostile(Bot, creature) && !creature->IsCritter();
        }
    } check{ bot };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // The search covers the largest combat reach a creature is checked with below (Nek'zali's is 11 yd).
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius + BOT_DUNGEON_AREA_OPEN_MARGIN + 30.0f);

    Creature* hit = nullptr;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        if (creature->GetExactDist(x, y, z) > radius + creature->GetCombatReach() + BOT_DUNGEON_AREA_OPEN_MARGIN)
            continue;
        // During a chained pull's gather a member's area spell takes only what fights the party: the chain's creatures
        // the tank has not reached are in the pack but would come for the member.
        bool const packCounts = !run.ChainGathering || bot->GetGUID() == run.Tank;
        if ((packCounts && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()) || FightsParty(creature, group))
            continue;
        if (PrePullOpenerWindow(run.PrePullBoss, run.PrePullStartMs, run.PrePullLandMs, creature->GetGUID(), getMSTime()))
            continue;
        if (caster && !AreaSelects(caster, sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()), explicitTarget, creature))
            continue;
        hit = creature;
        break;
    }
    if (!hit)
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;
    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).UInt("spell", spellId).Real("radius", radius)
        .Str("target", hit->GetName()).UInt("entry", hit->GetEntry()).UInt("spawn_id", uint32(hit->GetSpawnId()))
        .Str("target_guid", hit->GetGUID().ToString()).Real("target_yd", hit->GetExactDist(x, y, z))
        .Real("tank_yd", tank->GetExactDist(hit)).Bool("in_pack", false).Bool("in_combat", hit->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

bool BotDungeonMgr::OpenAllowed(Player* bot, Unit* target, char const* kind)
{
    if (!bot || !target || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;
    Creature* const creature = target->ToCreature();
    if (!creature || creature->IsPet() || creature->IsControlledByPlayer() || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
        return true;
    if (sBotLfgMgr->IsPartyTank(bot))
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    if (run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap())
        return true;

    // While the tank gathers a chained pull the members wait at its stop point and fight only what already fights the
    // party near it: a member's damage on a creature farther off draws nothing new, but its pet would run there.
    if (run.ChainGathering && !run.Pack.empty())
    {
        Group* const party = bot->GetGroup();
        float const reach = std::strcmp(kind, "pet") == 0 ? BOT_DUNGEON_CHAIN_PET_YD : BOT_DUNGEON_CHAIN_ASSIST_YD;
        return party && FightsParty(creature, party) && creature->GetExactDist2d(run.ChainWait) <= reach;
    }

    Group* const group = bot->GetGroup();
    if (!group || FightsParty(creature, group))
        return true;

    uint32 const now = getMSTime();
    // The pre-pull phase's openers are cast at its boss before the puller's pull lands.
    if (PrePullOpenerWindow(run.PrePullBoss, run.PrePullStartMs, run.PrePullLandMs, creature->GetGUID(), now))
        return true;

    std::pair<uint32, uint32>& throttle = run.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;

    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).Str("target", creature->GetName())
        .UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Real("target_yd", bot->GetExactDist(creature))
        .Real("tank_yd", tank->GetExactDist(creature)).Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
        .Bool("in_combat", creature->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

bool BotDungeonMgr::TankHoldsSpot(Player* tank, Unit* target, bool* gateChase)
{
    if (gateChase)
        *gateChase = false;
    if (!tank || !target)
        return false;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return false;

    return TankHoldsSpotLocked(tank, *entry, target, gateChase);
}

bool BotDungeonMgr::TankHoldsSpotLocked(Player* tank, Run& run, Unit* target, bool* gateChase)
{
    if (!tank->IsAlive() || run.Wipe || run.Ending || IsCrossing(tank))
        return false;
    // The chained pull's gather moves the tank (`ChainGatherStep`).
    if (run.ChainGathering)
        return true;
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED) || tank->GetVehicle())
        return false;

    // While the party shelters from an instance hazard the tank fights from its shelter spot: the pack comes to it.
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        if (ShelterTankSpot(tank, run, sx, sy, sz))
        {
            MotionMaster* const motion = tank->GetMotionMaster();
            MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if (tank->GetExactDist2d(sx, sy) > 1.5f)
            {
                if (active != POINT_MOTION_TYPE || !tank->isMoving())
                    if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_spot"))
                        motion->MovePoint(0, sx, sy, sz, true);
                return true;
            }
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_spot_idle"))
                {
                    motion->MoveIdle();
                    tank->StopMoving();
                }
            }
            BotAI::FaceForAction(tank, target);
            return true;
        }
    }

    uint32 const now = getMSTime();
    Group* const group = tank->GetGroup();

    // The fight is on once a member of the pack (or the target) has a party member as its victim: the opener has
    // landed and the pack is coming. Before that the opener walks in (`OpenOn`).
    auto const fightingParty = [group](Unit const* unit)
    {
        Unit const* const victim = unit ? unit->GetVictim() : nullptr;
        Player const* const player = victim ? victim->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && group && player->GetGroup() == group;
    };

    bool opened = fightingParty(target);
    if (!opened)
        for (ObjectGuid const& guid : run.Pack)
            if (Creature const* const member = ObjectAccessor::GetCreature(*tank, guid))
                if (member->IsAlive() && fightingParty(member))
                {
                    opened = true;
                    break;
                }

    bool const inReach = tank->IsWithinMeleeRange(target);

    // A target the tank cannot reach without walking into an un-engaged creature's aggro radius is not chased,
    // spot or no spot: the tank holds where it is (or at the spot) and the target comes to it or is killed from
    // range.
    bool safeTarget = true;
    Creature* unsafeBy = nullptr;
    float unsafeMargin = 0.0f;
    if (!inReach)
    {
        // The party fights where the tank holds the target - the melee members stand round it - so the
        // point and that spread (`BOT_DUNGEON_PARTY_SPREAD_YD` more) must be out of every un-engaged aggro radius.
        safeTarget = ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), unsafeBy,
            unsafeMargin, BOT_DUNGEON_PARTY_SPREAD_YD);
        if (!safeTarget && opened && run.HoldGateTarget != target->GetGUID() && !(run.SightPhase && run.SightTarget == target->GetGUID()))
            MemberMoveAllowed(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase",
                BOT_DUNGEON_PARTY_SPREAD_YD);
    }

    // The fight opened with the tank away from its spot - it walked the opener in (no ranged pull) and
    // the pack first turned on the party there, with the party walked in behind it. A walk back now turns the
    // tank's back on the pack for the whole wait while the members it does not hold kill whoever they hit
    // (Shadowfang Keep's horse pack: the spot 35 yd back and a ramp away in the courtyard, 8 s walking to the ramp,
    // ~0 threat on the Shadow Chargers, a death or more a run). A spot farther than `BOT_DUNGEON_HOLD_SPOT_BACK_YD` -
    // farther than the picker itself looks back along the trail - is no spot behind this fight: when the tank's own
    // point is as clear of un-engaged aggro radii as a picked spot, the spot is given up for this pull, the tank
    // fights where the fight is, and the unsafe-target hold below still refuses a chase into an aggro radius. A
    // nearer spot keeps the return: the Shadowy Attendant pack under Baron Silverlaine opens 12-20 yd from its spot,
    // and the walk back was meant to draw the casters out of the Baron's radius to the tank (a spot dropped at 15 yd leaves the tank
    // off the Baron while the Attendants kill the casters, `kept_boss`); the melee gate below takes
    // the tank to them through the melee gate once the spot's wait is over.
    if (run.HoldSpotSet && !run.Pack.empty() && opened && !run.HoldOpenedMs)
    {
        run.HoldOpenedMs = now ? now : 1;
        float const fromSpot = tank->GetExactDist(run.HoldX, run.HoldY, run.HoldZ);
        if (fromSpot > BOT_DUNGEON_HOLD_SPOT_BACK_YD)
        {
            Creature* hereNearest = nullptr;
            float hereMargin = 0.0f;
            bool const hereClear = ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(),
                tank->GetPositionZ(), hereNearest, hereMargin, 0.0f, /*roamFar=*/true, BOT_DUNGEON_PARTY_SPREAD_YD);
            BotEvent row = RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId);
            row.Str("result", hereClear ? "dropped" : "kept_far").UInt("pull_n", run.Pulls)
                .Real("spot_x", run.HoldX).Real("spot_y", run.HoldY).Real("spot_yd", fromSpot)
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Bool("in_reach", inReach);
            if (hereNearest)
                row.UInt("nearest_entry", hereNearest->GetEntry()).Str("nearest_name", hereNearest->GetName())
                    .UInt("nearest_spawn", uint32(hereNearest->GetSpawnId()))
                    .Real("nearest_yd", hereNearest->GetExactDist2d(tank)).Real("margin_yd", hereMargin);
            row.Emit();
            if (hereClear)
                run.HoldSpotSet = false;
        }
    }

    // A target held because the radius over its point is an encounter boss's is never released,
    // and a caster pack never walks to the tank (Shadowfang Keep's Shadowy Attendants under Baron Silverlaine cast from
    // their spawn: a tank held on a spot 36 yd off has no threat on the Attendants, the
    // healing threat puts the casters on the healer). The test above is one point plus the party's spread; the
    // melee stand points round the target are tested the way a melee member's are (`BotAI::MeleeGateHolds`: the wanted
    // point, else the nearest allowed angle at melee reach, every chase spline's end, else a stand) - the three rogues
    // fought that pack at its spawn for 60 s without pulling the Baron. Past the spot's wait (the time any pack gets to
    // come to the spot) the tank's chase of such a target runs through that gate instead of the hold, and keeps it
    // while the target stays its target in this pull.
    // A target whose melee points are all inside an un-engaged creature's aggro radius is pulled out of it by line
    // of sight (`TankSightPull`) before the melee gate stands the party out for it (a tank that stands off a Shadowy Attendant 10.5 yd from
    // Baron Silverlaine while it shoots the healer down).
    {
        bool const sightOn = run.SightPhase && run.SightTarget == target->GetGUID();
        bool const bossGate = opened && !safeTarget && unsafeBy && gateChase
            && !(run.HoldSpotSet && !run.Pack.empty() && run.HoldOpenedMs
                && getMSTimeDiff(run.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS
                && target->GetExactDist2d(run.HoldX, run.HoldY) > BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach());
        if ((sightOn || (opened && !inReach && (run.HoldGateTarget == target->GetGUID() || bossGate)))
            && TankSightPull(tank, run, target, inReach))
            return true;
    }

    if (run.HoldGateTarget == target->GetGUID() && opened)
    {
        if (gateChase)
            *gateChase = true;
        return false;
    }
    if (!safeTarget && opened && unsafeBy && IsEncounterBoss(unsafeBy) && gateChase)
    {
        bool const spotWaiting = run.HoldSpotSet && !run.Pack.empty() && run.HoldOpenedMs
            && getMSTimeDiff(run.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS
            && target->GetExactDist2d(run.HoldX, run.HoldY) > BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach();
        if (!spotWaiting)
        {
            run.HoldGateTarget = target->GetGUID();
            if (run.HoldBossKeptTarget != target->GetGUID())
            {
                run.HoldBossKeptTarget = target->GetGUID();
                RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "kept_boss").Str("then", "melee_gate")
                    .UInt("pull_n", run.Pulls).Str("target", target->GetName()).UInt("entry", target->GetEntry())
                    .Str("target_guid", target->GetGUID().ToString()).Real("tank_yd", tank->GetExactDist2d(target))
                    .UInt("boss_entry", unsafeBy->GetEntry()).Str("boss", unsafeBy->GetName())
                    .Real("boss_yd", unsafeBy->GetExactDist2d(target)).Real("margin_yd", unsafeMargin)
                    .UInt("held_ms", run.HoldOpenedMs ? getMSTimeDiff(run.HoldOpenedMs, now) : 0).Emit();
            }
            *gateChase = true;
            return false;
        }
    }

    bool hold = false;
    if (run.HoldSpotSet && !run.Pack.empty() && opened)
    {
        float const targetSpotYd = target->GetExactDist2d(run.HoldX, run.HoldY);
        bool const targetAtSpot = targetSpotYd <= BOT_DUNGEON_HOLD_SPOT_REACH_YD + target->GetCombatReach();
        bool waiting = getMSTimeDiff(run.HoldOpenedMs, now) < BOT_DUNGEON_HOLD_SPOT_WAIT_MS;
        // The wait is for a pack that walks to the spot. A target that does not come closer is fought where it
        // stands: standing on the spot then only keeps the tank out of melee, its threat on the ranged opener alone.
        if (waiting && !targetAtSpot)
        {
            Unit const* const targetVictim = target->GetVictim();
            char const* notComing = nullptr;
            if (run.HoldNotComingTarget == target->GetGUID())
                waiting = false;
            else if (targetVictim && targetVictim != tank && getMSTimeDiff(run.HoldOpenedMs, now) >= BOT_DUNGEON_HOLD_SPOT_ON_OTHER_MS)
                notComing = "on_other";
            else if (run.HoldComeTarget != target->GetGUID())
            {
                run.HoldComeTarget = target->GetGUID();
                run.HoldComeSinceMs = now ? now : 1;
                run.HoldComeBestYd = targetSpotYd;
            }
            else if (targetSpotYd < run.HoldComeBestYd - BOT_DUNGEON_HOLD_SPOT_COME_YD)
            {
                run.HoldComeBestYd = targetSpotYd;
                run.HoldComeSinceMs = now ? now : 1;
            }
            else if (getMSTimeDiff(run.HoldComeSinceMs, now) >= BOT_DUNGEON_HOLD_SPOT_COME_MS)
                notComing = "still";
            if (notComing)
            {
                run.HoldNotComingTarget = target->GetGUID();
                waiting = false;
                RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "not_coming").Str("why", notComing).UInt("pull_n", run.Pulls)
                    .Str("target", target->GetName()).UInt("entry", target->GetEntry())
                    .Real("spot_yd", targetSpotYd).Real("tank_yd", tank->GetExactDist2d(target))
                    .UInt("held_ms", getMSTimeDiff(run.HoldOpenedMs, now)).UInt("still_ms", run.HoldComeTarget == target->GetGUID() ? getMSTimeDiff(run.HoldComeSinceMs, now) : 0)
                    .Str("target_victim", targetVictim ? targetVictim->GetName() : "").Bool("target_moving", target->isMoving())
                    .Bool("target_clear", safeTarget).Emit();
            }
        }
        hold = !targetAtSpot && (waiting || !safeTarget);
    }
    else if (!safeTarget && opened)
        hold = true;

    // The unsafe-target hold is bounded: a target that stays inside an un-engaged creature's aggro radius and
    // does not come closer for `BOT_DUNGEON_UNSAFE_HOLD_MS` is let go (the tank then chases or fights it as
    // before), once per target, with a `hold_spot result=released` row.
    if (hold && !safeTarget)
    {
        float const tankYd = tank->GetExactDist2d(target);
        if (run.HoldReleasedTarget == target->GetGUID())
            hold = false;
        else
        {
            if (run.HoldTarget != target->GetGUID())
            {
                run.HoldTarget = target->GetGUID();
                run.HoldTargetSinceMs = now ? now : 1;
                run.HoldTargetBestYd = tankYd;
            }
            else if (tankYd < run.HoldTargetBestYd - 2.0f)
            {
                run.HoldTargetBestYd = tankYd;
                run.HoldTargetSinceMs = now ? now : 1;
            }
            // The release never walks the tank into an encounter boss's aggro radius (a release after 15 s on a Shadowy
            // Attendant 17 yd from Baron Silverlaine would chase into the Baron). The hold is kept; the party fights the target where it stands.
            Creature* bossNear = nullptr;
            if (hold && getMSTimeDiff(run.HoldTargetSinceMs, now) >= BOT_DUNGEON_UNSAFE_HOLD_MS)
            {
                float bossMargin = 0.0f;
                if (!ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), bossNear,
                        bossMargin, BOT_DUNGEON_PARTY_SPREAD_YD) && bossNear && !IsEncounterBoss(bossNear))
                    bossNear = nullptr;
                if (bossNear && run.HoldBossKeptTarget != target->GetGUID())
                {
                    run.HoldBossKeptTarget = target->GetGUID();
                    RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "kept_boss").UInt("pull_n", run.Pulls)
                        .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("tank_yd", tankYd)
                        .UInt("boss_entry", bossNear->GetEntry()).Str("boss", bossNear->GetName())
                        .Real("boss_yd", bossNear->GetExactDist2d(target)).Real("margin_yd", bossMargin).Emit();
                }
            }
            if (hold && !bossNear && getMSTimeDiff(run.HoldTargetSinceMs, now) >= BOT_DUNGEON_UNSAFE_HOLD_MS)
            {
                run.HoldReleasedTarget = target->GetGUID();
                hold = false;
                Creature* nearest = nullptr;
                float margin = 0.0f;
                ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), nearest, margin,
                    BOT_DUNGEON_PARTY_SPREAD_YD);
                BotEvent row = RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId);
                row.Str("result", "released").UInt("pull_n", run.Pulls).Str("target", target->GetName())
                    .UInt("entry", target->GetEntry()).Real("tank_yd", tankYd)
                    .Real("spot_yd", run.HoldSpotSet ? target->GetExactDist2d(run.HoldX, run.HoldY) : -1.0f)
                    .UInt("held_ms", getMSTimeDiff(run.HoldTargetSinceMs, now));
                if (nearest)
                    row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
                        .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(target))
                        .Real("nearest_aggro_yd", nearest->GetAttackDistance(tank)).Real("margin_yd", margin);
                row.Emit();
            }
        }
    }

    if (!hold)
        return false;

    MotionMaster* const motion = tank->GetMotionMaster();
    float const toSpot = run.HoldSpotSet ? tank->GetExactDist(run.HoldX, run.HoldY, run.HoldZ) : 0.0f;

    if (run.HoldSpotSet && toSpot > BOT_DUNGEON_HOLD_SPOT_AT_YD)
    {
        if (!run.HoldReturnLogged)
        {
            run.HoldReturnLogged = true;
            RunRow("pull", "hold_spot", tank, run.Group, run.InstanceId).Str("result", "returning").UInt("pull_n", run.Pulls)
                .Real("spot_x", run.HoldX).Real("spot_y", run.HoldY).Real("spot_yd", toSpot).Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Bool("target_clear", safeTarget).Emit();
        }

        bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
            && tank->isMoving();
        if (!pointing)
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold"))
                motion->MovePoint(0, run.HoldX, run.HoldY, run.HoldZ, true);
        return true;
    }

    // On the spot (or no spot and nothing safe to chase): stand, facing the target.
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_hold_idle"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
    }
    BotAI::FaceForAction(tank, target);
    return true;
}

namespace
{
    /// Where \a caster, standing where it is and walking its own navmesh path toward a victim standing at
    /// (x, y, z) with eye height \a eye, first has the victim in its spell's reach: within `BOT_DUNGEON_SIGHT_RANGE_YD` and
    /// in line of sight (the core's cast test from the caster's eye, M2s ignored, or the bots' two-way eye test,
    /// `BotSteer::EyesMeetAt`). The walk is sampled every `BOT_DUNGEON_SIGHT_STEP_YD`; \a stop is its own spot
    /// when it already reaches the victim, the path's end when nothing on the way does. False: no path.
    bool CasterStop(Map* map, PhaseShift const& phase, Creature* caster, float x, float y, float z, float eye, G3D::Vector3& stop,
        float& walked)
    {
        float const casterEye = caster->GetCollisionHeight();
        auto const reaches = [&](float px, float py, float pz)
        {
            if (std::hypot(px - x, py - y) > BOT_DUNGEON_SIGHT_RANGE_YD)
                return false;
            return map->isInLineOfSight(phase, px, py, pz + casterEye, x, y, z + eye, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
                || BotSteer::EyesMeetAt(map, phase, x, y, BotSteer::EyeZ(map, phase, x, y, z, eye), px, py,
                    BotSteer::EyeZ(map, phase, px, py, pz, casterEye));
        };
        walked = 0.0f;
        stop = G3D::Vector3(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
        if (reaches(stop.x, stop.y, stop.z))
            return true;
        PathGenerator path(caster);
        if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            float const leg = (to - from).length();
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil(leg / BOT_DUNGEON_SIGHT_STEP_YD)));
            for (uint32 step = 1; step <= steps; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                walked += leg / float(steps);
                if (reaches(p.x, p.y, p.z))
                {
                    stop = p;
                    return true;
                }
            }
        }
        if (!points.empty())
            stop = points.back();
        return true;
    }

    bool SightInTeleportTrigger(Player* bot, float x, float y, float z)
    {
        std::vector<AreaTriggerEntry const*> found;
        sBotMgr->FindAreaTriggersAt(bot, bot->GetMapId(), x, y, z, found);
        for (AreaTriggerEntry const* at : found)
            if (sObjectMgr->GetAreaTrigger(at->ID))
                return true;
        return false;
    }
}

bool BotDungeonMgr::MeleePointsRefused(Player* tank, Run const& run, Unit* target, Creature*& outBoss, Creature*& outBlocker) const
{
    outBoss = nullptr;
    outBlocker = nullptr;
    float blockerMargin = 0.0f;
    Map* const map = tank->GetMap();
    float const reach = std::max(0.5f, target->GetCombatReach() + tank->GetCombatReach() * 0.5f);
    bool tested = false;
    for (uint32 k = 0; k < 12; ++k)
    {
        float const a = target->GetOrientation() + float(k) * float(M_PI) / 6.0f;
        float const x = target->GetPositionX() + std::cos(a) * reach;
        float const y = target->GetPositionY() + std::sin(a) * reach;
        float const z = map->GetHeight(tank->GetPhaseShift(), x, y, target->GetPositionZ() + 4.0f, true, 10.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - target->GetPositionZ()) > 3.0f)
            continue;
        tested = true;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (ClearOfUnengaged(tank, run, x, y, z, nearest, margin))
            return false;
        if (nearest && IsEncounterBoss(nearest))
            outBoss = nearest;
        if (nearest && (!outBlocker || margin < blockerMargin))
        {
            outBlocker = nearest;
            blockerMargin = margin;
        }
    }
    return tested;
}

bool BotDungeonMgr::PickSightPoint(Player* tank, Run const& run, Unit* target, float& outX, float& outY, float& outZ,
    uint32& tested, uint32& candidateCount, uint32& seen, float& outWalk, G3D::Vector3& outStop, float stopSpreadYd) const
{
    tested = 0;
    outWalk = 0.0f;
    Creature* const caster = target->ToCreature();
    if (!caster)
        return false;
    Map* const map = tank->GetMap();
    PhaseShift const& phase = tank->GetPhaseShift();
    float const eye = tank->GetCollisionHeight();

    // The candidates: ground points on rings round the tank, clear of every un-engaged aggro radius with the party's
    // spread, nearest first.
    struct Candidate { float X, Y, Z, Straight; };
    std::vector<Candidate> candidates;
    for (float r = BOT_DUNGEON_SIGHT_RING_MIN_YD; r <= BOT_DUNGEON_SIGHT_RING_MAX_YD; r += BOT_DUNGEON_SIGHT_RING_STEP_YD)
        for (uint32 i = 0; i < BOT_DUNGEON_SIGHT_BEARINGS; ++i)
        {
            float const a = float(i) * 2.0f * float(M_PI) / float(BOT_DUNGEON_SIGHT_BEARINGS);
            float const x = tank->GetPositionX() + std::cos(a) * r;
            float const y = tank->GetPositionY() + std::sin(a) * r;
            float const z = map->GetHeight(phase, x, y, tank->GetPositionZ() + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - tank->GetPositionZ()) > 6.0f)
                continue;
            Creature* nearest = nullptr;
            float margin = 0.0f;
            if (!ClearOfUnengaged(tank, run, x, y, z, nearest, margin, BOT_DUNGEON_SIGHT_SPREAD_YD))
                continue;
            candidates.push_back({ x, y, z, r });
        }
    std::sort(candidates.begin(), candidates.end(), [](Candidate const& a, Candidate const& b) { return a.Straight < b.Straight; });
    candidateCount = uint32(candidates.size());

    uint32 paths = 0;
    seen = 0;
    for (Candidate const& c : candidates)
    {
        if (tested >= BOT_DUNGEON_SIGHT_MAX_STOPS || paths >= BOT_DUNGEON_SIGHT_MAX_PATHS)
            break;
        // (c) where the caster, walking to a victim on the point, first reaches it with its spell is clear of every
        // un-engaged aggro radius: it leaves the boss's radius before it stops to cast. A point it reaches from where it
        // stands costs no path and is not counted against the bound.
        G3D::Vector3 stop;
        float casterWalk = 0.0f;
        bool const walks = CasterStop(map, phase, caster, c.X, c.Y, c.Z, eye, stop, casterWalk);
        if (walks && casterWalk <= 0.0f)
        {
            ++seen;
            continue;
        }
        ++tested;
        if (!walks)
            continue;
        Creature* stopNearest = nullptr;
        float stopMargin = 0.0f;
        if (!ClearOfUnengaged(tank, run, stop.x, stop.y, stop.z, stopNearest, stopMargin,
                std::max(BOT_DUNGEON_SIGHT_SPREAD_YD, stopSpreadYd)))
            continue;
        if (SightInTeleportTrigger(tank, c.X, c.Y, c.Z))
            continue;
        // (b) the tank reaches the point on the navmesh along clear points.
        ++paths;
        PathGenerator path(tank);
        if (!path.CalculatePath(c.X, c.Y, c.Z, false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            continue;
        Movement::PointsArray const& points = path.GetPath();
        if (points.empty())
            continue;
        G3D::Vector3 const end = points.back();
        if (std::hypot(end.x - c.X, end.y - c.Y) > 2.0f || std::fabs(end.z - c.Z) > 3.0f)
            continue;
        float const walk = path.GetPathLength();
        if (walk > c.Straight * 1.8f + 10.0f)
            continue;
        bool blocked = false;
        for (size_t i = 1; i < points.size() && !blocked; ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to - from).length() / 2.0f)));
            for (uint32 step = 1; step <= steps && !blocked; ++step)
            {
                G3D::Vector3 const p = from + (to - from) * (float(step) / float(steps));
                Creature* nearest = nullptr;
                float margin = 0.0f;
                blocked = !ClearOfUnengaged(tank, run, p.x, p.y, p.z, nearest, margin) || SightInTeleportTrigger(tank, p.x, p.y, p.z);
            }
        }
        if (blocked)
            continue;
        outX = end.x;
        outY = end.y;
        outZ = end.z;
        outWalk = walk;
        outStop = stop;
        return true;
    }
    return false;
}

bool BotDungeonMgr::TankSightPull(Player* tank, Run& run, Unit* target, bool inReach)
{
    uint32 const now = getMSTime();
    Creature* const creature = target->ToCreature();
    if (!creature || !creature->IsAlive())
        return false;
    ObjectGuid const guid = target->GetGUID();

    auto const row = [&](char const* result)
    {
        BotEvent ev = RunRow("pull", "sight_pull", tank, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("pull_n", run.Pulls).Str("target", creature->GetName()).UInt("entry", creature->GetEntry())
            .UInt("spawn_id", uint32(creature->GetSpawnId())).Str("target_guid", guid.ToString())
            .Real("target_x", creature->GetPositionX()).Real("target_y", creature->GetPositionY())
            .Real("tank_yd", tank->GetExactDist(creature));
        Unit* const victim = BotAI::ThreatVictimOf(creature);
        ev.Str("victim", victim ? victim->GetName() : std::string("none")).Bool("victim_is_tank", victim == tank);
        return ev;
    };
    auto const bossOf = [&](BotEvent& ev, Creature* boss)
    {
        if (boss)
            ev.UInt("boss_entry", boss->GetEntry()).Str("boss", boss->GetName()).Real("boss_yd", boss->GetExactDist2d(creature))
                .Real("boss_aggro_yd", boss->GetAttackDistance(tank));
    };

    if (run.SightPhase && run.SightTarget != guid)
    {
        // The tank's target is another one now: the pull on the old target ends (it died, or the tank turned to an enemy
        // the threat pick put first).
        Creature* const old = ObjectAccessor::GetCreature(*tank, run.SightTarget);
        RunRow("pull", "sight_pull", tank, run.Group, run.InstanceId).Str("result", "released")
            .Str("why", !old || !old->IsAlive() ? "target_dead" : "target_changed").UInt("pull_n", run.Pulls)
            .Str("target_guid", run.SightTarget.ToString()).UInt("entry", old ? old->GetEntry() : 0)
            .UInt("spawn_id", old ? uint32(old->GetSpawnId()) : 0).UInt("phase", run.SightPhase)
            .UInt("elapsed_ms", getMSTimeDiff(run.SightStartMs, now)).Str("new_target", creature->GetName()).Emit();
        run.SightDone.insert(run.SightTarget);
        run.SightPhase = 0;
        run.SightTarget = ObjectGuid::Empty;
        run.SightMemberSpot.clear();
    }
    if (!run.SightPhase)
    {
        if (inReach || run.SightDone.count(guid))
            return false;
        if (run.SightTestMs && getMSTimeDiff(run.SightTestMs, now) < BOT_DUNGEON_SIGHT_TEST_MS)
            return false;
        run.SightTestMs = now ? now : 1;
        // An encounter boss among the blockers of every melee point: the pull ends once the target's own point is clear and
        // the melee gate takes the party to it. Any other blocker has no melee gate after it: the pull starts and ends on the
        // test the tank's chase makes (the target's point with the party's spread), so it runs whenever that chase is
        // refused and ends where the chase is allowed.
        Creature* boss = nullptr;
        Creature* blocker = nullptr;
        float spreadYd = 0.0f;
        if (!MeleePointsRefused(tank, run, target, boss, blocker) || !boss)
        {
            boss = nullptr;
            float chaseMargin = 0.0f;
            if (ClearOfUnengaged(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), blocker,
                    chaseMargin, BOT_DUNGEON_PARTY_SPREAD_YD) || !blocker || IsEncounterBoss(blocker))
                return false;
            spreadYd = BOT_DUNGEON_PARTY_SPREAD_YD;
        }

        float x = 0.0f, y = 0.0f, z = 0.0f, walk = 0.0f;
        uint32 tested = 0, candidateCount = 0, seen = 0;
        G3D::Vector3 stop;
        bool const found = PickSightPoint(tank, run, target, x, y, z, tested, candidateCount, seen, walk, stop, spreadYd);
        BotEvent ev = row(found ? "started" : "released");
        bossOf(ev, boss);
        if (blocker)
            ev.UInt("nearest_entry", blocker->GetEntry()).Str("nearest_name", blocker->GetName())
                .UInt("nearest_spawn", uint32(blocker->GetSpawnId())).Real("nearest_yd", blocker->GetExactDist2d(creature));
        ev.UInt("tested", tested).UInt("candidates", candidateCount).UInt("seen", seen).Real("spread_yd", spreadYd);
        if (found)
        {
            ev.Real("x", x).Real("y", y).Real("z", z).Real("walk_yd", walk).Real("point_target_yd", creature->GetExactDist(x, y, z))
                .Real("stop_x", stop.x).Real("stop_y", stop.y).Real("stop_target_yd", creature->GetExactDist(stop.x, stop.y, stop.z));
            if (boss)
                ev.Real("stop_boss_yd", boss->GetExactDist2d(stop.x, stop.y));
        }
        else
            ev.Str("why", "no_point");
        ev.Emit();
        if (!found)
        {
            run.SightDone.insert(guid);
            return false;
        }
        run.SightTarget = guid;
        run.SightX = x;
        run.SightY = y;
        run.SightZ = z;
        run.SightStartMs = now ? now : 1;
        run.SightSpreadYd = spreadYd;
        run.SightPhaseMs = run.SightStartMs;
        run.SightMemberSpot.clear();
        run.SightPhase = BotAI::ThreatVictimOf(creature) == tank ? 2 : 1;
    }
    run.SightSeenMs = now ? now : 1;

    // The end: the target's own point (with the pull's spread) is out of every un-engaged aggro radius (the melee gate or
    // the chase then reaches it), or the bound is spent.
    Creature* nearest = nullptr;
    float margin = 0.0f;
    bool const clearNow = ClearOfUnengaged(tank, run, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
        nearest, margin, run.SightSpreadYd);
    bool const spent = getMSTimeDiff(run.SightStartMs, now) >= BOT_DUNGEON_SIGHT_PULL_MS;
    if (clearNow || spent)
    {
        BotEvent ev = row(clearNow ? "arrived" : "released");
        if (!clearNow)
            ev.Str("why", "timeout");
        if (nearest)
            ev.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
                .Real("nearest_yd", nearest->GetExactDist2d(creature)).Real("margin_yd", margin);
        ev.UInt("phase", run.SightPhase).UInt("elapsed_ms", getMSTimeDiff(run.SightStartMs, now))
            .Real("point_tank_yd", tank->GetExactDist(run.SightX, run.SightY, run.SightZ)).Emit();
        run.SightDone.insert(guid);
        run.SightPhase = 0;
        run.SightTarget = ObjectGuid::Empty;
        run.SightMemberSpot.clear();
        return false;
    }

    MotionMaster* const motion = tank->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (run.SightPhase == 1)
    {
        // The taunt (the rotation's `target_loose` taunt rule on its victim) turns the target on the tank; it stands
        // facing it until then.
        bool const turned = BotAI::ThreatVictimOf(creature) == tank;
        bool const tauntReach = tank->IsWithinDistInMap(creature, BOT_DUNGEON_SIGHT_TAUNT_YD) && tank->IsWithinLOSInMap(creature);
        if (!turned && tauntReach && getMSTimeDiff(run.SightPhaseMs, now) < BOT_DUNGEON_SIGHT_TAUNT_WAIT_MS)
        {
            if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
            {
                if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_idle"))
                {
                    motion->MoveIdle();
                    tank->StopMoving();
                }
            }
            BotAI::FaceForAction(tank, creature);
            return true;
        }
        run.SightPhase = 2;
        run.SightPhaseMs = now ? now : 1;
        row("moving").Str("why", turned ? "turned" : (tauntReach ? "taunt_wait" : "taunt_reach")).UInt("waited_ms", getMSTimeDiff(run.SightStartMs, now))
            .Real("x", run.SightX).Real("y", run.SightY).Emit();
    }

    if (tank->GetExactDist(run.SightX, run.SightY, run.SightZ) > 1.0f)
    {
        bool const pointing = active == POINT_MOTION_TYPE && tank->isMoving();
        if (!pointing)
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_pull"))
                motion->MovePoint(0, run.SightX, run.SightY, run.SightZ, true);
    }
    else
    {
        if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            if (BotAI::MayMoveBot(tank, MoveOwner::Run, "tank_sight_idle"))
            {
                motion->MoveIdle();
                tank->StopMoving();
            }
        }
        BotAI::FaceForAction(tank, creature);
    }
    return true;
}

bool BotDungeonMgr::SightPullSpot(Player* member, float& x, float& y, float& z)
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->MapId != member->GetMapId())
        return false;
    Run& run = *entry;
    if (run.SightPhase != 2 || run.Tank == member->GetGUID())
        return false;
    uint32 const now = getMSTime();
    Creature* const target = ObjectAccessor::GetCreature(*member, run.SightTarget);
    if (!target || !target->IsAlive())
    {
        RunRow("pull", "sight_pull", member, run.Group, run.InstanceId).Str("result", "released").Str("why", "target_dead")
            .UInt("pull_n", run.Pulls).Str("target_guid", run.SightTarget.ToString()).UInt("entry", target ? target->GetEntry() : 0)
            .UInt("spawn_id", target ? uint32(target->GetSpawnId()) : 0).UInt("phase", run.SightPhase)
            .UInt("elapsed_ms", getMSTimeDiff(run.SightStartMs, now)).Emit();
        run.SightDone.insert(run.SightTarget);
        run.SightPhase = 0;
        run.SightTarget = ObjectGuid::Empty;
        run.SightMemberSpot.clear();
        return false;
    }
    if (getMSTimeDiff(run.SightSeenMs, now) > BOT_DUNGEON_SIGHT_SEEN_MS)
        return false;

    auto const cached = run.SightMemberSpot.find(member->GetGUID());
    if (cached != run.SightMemberSpot.end())
    {
        x = cached->second[0];
        y = cached->second[1];
        z = cached->second[2];
        return true;
    }

    // The member's own point 2 yd off the point on its own bearing (its slot in the party), when that point is as hidden
    // and as clear as the point; else the point itself.
    x = run.SightX;
    y = run.SightY;
    z = run.SightZ;
    uint32 slot = 0;
    if (Group* const group = member->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            if (reference.GetSource() == member)
                break;
            ++slot;
        }
    Map* const map = member->GetMap();
    float const a = float(slot) * 2.0f * float(M_PI) / 5.0f;
    float const ox = run.SightX + std::cos(a) * 2.0f;
    float const oy = run.SightY + std::sin(a) * 2.0f;
    float const oz = map->GetHeight(member->GetPhaseShift(), ox, oy, run.SightZ + 4.0f, true, 10.0f);
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (std::isfinite(oz) && oz > INVALID_HEIGHT && std::fabs(oz - run.SightZ) <= 2.0f
        && !map->isInLineOfSight(member->GetPhaseShift(), target->GetPositionX(), target->GetPositionY(),
            target->GetPositionZ() + target->GetCollisionHeight(), ox, oy, oz + member->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS,
            VMAP::ModelIgnoreFlags::M2)
        && ClearOfUnengaged(member, run, ox, oy, oz, nearest, margin))
    {
        x = ox;
        y = oy;
        z = oz;
    }
    run.SightMemberSpot[member->GetGUID()] = { x, y, z };
    return true;
}

void BotDungeonMgr::NoteAdds(Player* bot, Run& run, PullDensity const& live)
{
    if (run.Pack.empty())
        return;

    float const assist = sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS);
    for (ObjectGuid const& guid : live.EngagedGuids)
    {
        if (std::find(run.Pack.begin(), run.Pack.end(), guid) != run.Pack.end() || !run.AddsSeen.insert(guid).second)
            continue;

        Creature* const add = ObjectAccessor::GetCreature(*bot, guid);
        if (!add)
            continue;

        // How it may have come: an assist call or a formation of a pack member (the core brings those in), else
        // proximity (it saw a member).
        char const* link = "none";
        float packYd = std::numeric_limits<float>::max();
        for (ObjectGuid const& memberGuid : run.Pack)
            if (Creature* const member = ObjectAccessor::GetCreature(*bot, memberGuid))
            {
                packYd = std::min(packYd, member->GetExactDist2d(add));
                if (member->GetFormation() && member->GetFormation() == add->GetFormation())
                    link = "formation";
                else if (std::string_view(link) == "none" && assist > 0.0f && member->GetFaction() == add->GetFaction()
                    && member->IsWithinDist(add, assist, true, false, false))
                    link = "assist";
            }

        float nearestMemberYd = bot->GetExactDist2d(add);
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMapId() == run.MapId && member->IsAlive())
                        nearestMemberYd = std::min(nearestMemberYd, member->GetExactDist2d(add));

        RunRow("pull", "add", bot, run.Group, run.InstanceId).UInt("pull_n", run.Pulls).UInt("entry", add->GetEntry())
            .Str("name", add->GetName()).UInt("spawn_id", uint32(add->GetSpawnId())).Str("link", link)
            .Real("tank_yd", bot->GetExactDist2d(add)).Real("nearest_member_yd", nearestMemberYd)
            .Real("pack_yd", packYd == std::numeric_limits<float>::max() ? -1.0f : packYd)
            .Real("x", add->GetPositionX()).Real("y", add->GetPositionY())
            .Str("victim", add->GetVictim() ? add->GetVictim()->GetName() : std::string()).Emit();
    }
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::PartyHoldHolds(Player* bot, Run& run, uint32 now,
    bool beforeWalk, bool movementOverridden, bool engaged)
{
    // --- the party's real player, whenever the run has one --
    //
    // A *real player* is her own subject, because she is a person and not a bot
    // with a route: she has to be close enough to *follow* (the user's own 15 yd),
    // the run calls her back in party chat while it waits, and it waits far longer
    // than it would for a bot before it gives up. "In the run" is the same
    // question `PickNextPack` asks for its own search centre - a member of this
    // group, in the world, on this run's map - and the same predicate
    // `BotAI::ResolveFollowTarget` uses to find the person the party walks behind.
    // A *bot* is never measured here: it is the rule at the bottom.
    float const leashYards = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.HumanLeashYards", BOT_DUNGEON_HUMAN_LEASH_YARDS));

    Player* human = nullptr;
    float humanYards = 0.0f;
    if (leashYards > 0.0f)
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId)
                    continue;
                if (!IsRealPlayer(member))
                    continue;

                float const yards = bot->GetDistance(member);
                if (!human || yards > humanYards)
                {
                    human = member;
                    humanYards = yards;
                }
            }

    // --- the entry settle --------------------------------
    //
    // The run has just landed, and the one thing it may *not* do is walk: a party
    // that marches out of the landing pocket while its last members are still
    // loading in pulls a large fight at the door. So the phase holds the walk and the pull -
    // and with them the tank's own engage - until every live member of the run is
    // on the map and awake. A member who is *attacked* still fights back: this
    // gates starting a fight, not defending in one, which is why the assist and
    // the rotation are left alone.
    bool settleEnded = false;
    if (run.Entry)
    {
        EntrySettle settle;
        MeasureEntrySettle(bot, run, settle);

        if (settle.Ready)
        {
            settleEnded = true;
            run.Entry = false;
            run.EntrySeen.clear();
            run.EntryLogMs = 0;

            RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "over").UInt("landed", settle.Landed)
                .UInt("members", settle.Members).Str("human", settle.Human ? settle.Human->GetName() : std::string())
                .Real("human_moved_yd", settle.HumanMovedYards).Emit();
        }
        else if (settle.HumanSleeping && settle.Human)
        {
            // The one member a session cannot vouch for is the person: whether she
            // is *there* is only visible in her position. Her case is the leash's
            // own machinery - the calls, the wait, the announcement, the grace -
            // and never the settle's safety net, which exists for a member that
            // never arrived and would name her as one.
            return HoldHumanLeash(bot, run, now, settle.Human, settle.HumanYards,
                "the run has landed and she has not moved from her landing point yet", movementOverridden);
        }
        else
        {
            // A member that has not landed, or is still on the way in. The settle
            // holds *silently* (there is nothing to say to someone whose client is
            // still loading) and is bounded by its own safety net, so a transfer
            // that never completes cannot hold the run at the door for ever.
            uint32 const settleMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.EntrySettleTimeoutSeconds", BOT_DUNGEON_ENTRY_SETTLE_TIMEOUT_SECONDS))) * 1000u;

            if (settleMs && run.EntrySinceMs && getMSTimeDiff(run.EntrySinceMs, now) >= settleMs)
            {
                settleEnded = true;
                run.Entry = false;
                run.EntrySeen.clear();
                run.EntryLogMs = 0;

                RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "safety_net")
                    .Real("seconds", getMSTimeDiff(run.EntrySinceMs, now) / 1000.0).Str("waiting", settle.Waiting)
                    .UInt("landed", settle.Landed).UInt("members", settle.Members).UInt("timeout_s", settleMs / 1000).Emit();
            }
            else
            {
                HoldAnchor(bot, movementOverridden);

                if (!run.EntryLogMs || getMSTimeDiff(run.EntryLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
                {
                    run.EntryLogMs = now;
                    RunRow("run", "sync", bot, run.Group, run.InstanceId, "framework").Str("result", "holding")
                        .Str("waiting", settle.Waiting).UInt("landed", settle.Landed).UInt("members", settle.Members)
                        .UInt("timeout_s", settleMs / 1000).Emit();
                }

                return PartyHoldDecision::Hold;
            }
        }
    }

    // The settle ended on this tick. The first-gather holds (`ConjureHolds`, `EntryQuestHolds`) stand down while the
    // settle runs and were asked before it ended, so the walk and the pull wait for the next tick, where they are
    // asked: otherwise the puller walks off the gather before the placers put down their objects and the members
    // take from them.
    if (settleEnded && !engaged && !bot->IsInCombat())
    {
        HoldAnchor(bot, movementOverridden);
        return PartyHoldDecision::Hold;
    }

    // --- the human leash by distance ---------------------
    if (human && humanYards > leashYards)
        return HoldHumanLeash(bot, run, now, human, humanYards,
            Trinity::StringFormat("'{}' is {:.0f} yd behind the puller, past Bot.Dungeon.HumanLeashYards = {:.0f}",
                human->GetName(), humanYards, leashYards),
            movementOverridden);

    // Neither shape of the leash holds any more: the run resumes exactly as it was
    // before the leash existed, and an announcement already made is *void*
    // (nothing further is said and nobody leaves).
    if (run.LeashHoldSinceMs)
        // The suspension's other end, and the same one-line-per-transition
        // throttle as its start: the follow layer's anchor is hers again from this
        // tick on, which every member's own `UpdateInstanceParty` line then shows
        // as "following '<name>'". \a human is named when she is still around to
        // be walked behind - a leash that ends because she left the group or the
        // map has nobody to name.
        RunRow("lead", "anchor", bot, run.Group, run.InstanceId).Str("result", "released")
            .Str("human", human ? human->GetName() : std::string())
            .Bool("follow_enabled", sConfigMgr->GetBoolDefault("Bot.Follow.Enabled", true)).Emit();

    ResetHumanLeash(run);

    // Out of combat the walk waits for the party too - every living bot member within
    // `Bot.Dungeon.PartyGatherRadius` of the anchor, a member mid-crossing a navigation link left out (its hop
    // lands it at the far mouth, where the anchor that crossed first stands held). The anchor in a fight (a
    // member escaping a hazard is the fight's, not the walk's) or mid-hop itself (a hold would cut the hop's
    // spline) walks as before.
    if (beforeWalk && (bot->IsInCombat() || IsCrossing(bot)))
        return PartyHoldDecision::Advance;

    // The engaged pick is a fight already on - the creatures are hitting the party - so the gather
    // hold does not keep the tank standing in it.
    if (engaged)
    {
        run.PullGather.SinceMs = 0;
        return PartyHoldDecision::Advance;
    }

    return GatherHold(bot, run, beforeWalk ? run.WalkGather : run.PullGather, now, beforeWalk, beforeWalk ? "walk" : "pull",
        movementOverridden);
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::GatherHold(Player* bot, Run& run, Run::GatherClock& clock, uint32 now, bool beforeWalk,
    char const* holdName, bool movementOverridden)
{
    // A hold the run stopped asking (it walked on, fought, left the question) is over; the next ask is a new one.
    if (clock.SinceMs && clock.AskedMs && getMSTimeDiff(clock.AskedMs, now) > BOT_DUNGEON_GATHER_HOLD_GAP_MS)
    {
        clock.SinceMs = 0;
        clock.TimedOut = false;
    }
    clock.AskedMs = now ? now : 1;

    // --- the gather hold: a *bot* straggler (or nobody at all) ------
    std::string worstName;
    float worstDistance = 0.0f;
    uint32 near = 0, members = 0;
    bool recovering = false;
    std::string blind;
    uint32 crossing = 0;
    Player* worst = nullptr;

    // The walk does not wait for a member that cannot walk to the anchor: a living bot member out of combat, beyond the
    // gather radius, not mid-hop, holding no nav-link approach, whose own path to the anchor does not reach it (probed
    // once per BOT_DUNGEON_REGROUP_PROBE_MS). `PartyGathered` leaves it out of the walk's question; the follow layer's
    // bounded teleport (`BotAI::UpdateFollowStall`, the cut hold) brings it.
    if (beforeWalk && !bot->IsInCombat())
    {
        float const strandRadius = GatherRadiusFor(bot);
        std::set<ObjectGuid> probed;
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMap() != bot->GetMap() || !member->IsAlive()
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || IsCrossing(member)
                    || bot->GetExactDist(member) <= strandRadius)
                    continue;
                probed.insert(member->GetGUID());
                Run::RegroupProbe& probe = run.RegroupStranded[member->GetGUID()];
                if (probe.Ms && getMSTimeDiff(probe.Ms, now) < BOT_DUNGEON_REGROUP_PROBE_MS)
                    continue;
                probe.Ms = now ? now : 1;
                bool approach = false;
                {
                    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
                    approach = _navApproach.count(member->GetGUID()) != 0;
                }
                bool stranded = false;
                if (!approach)
                {
                    PathGenerator own(member);
                    own.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), false);
                    PathType const ownType = own.GetPathType();
                    G3D::Vector3 const ownEnd = own.GetActualEndPosition();
                    stranded = (ownType & PATHFIND_NOPATH) || ((ownType & PATHFIND_INCOMPLETE)
                        && own.GetPolyLength() < MAX_PATH_LENGTH && bot->GetExactDist(ownEnd.x, ownEnd.y, ownEnd.z) > strandRadius);
                    if (stranded && !probe.Stranded)
                        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("state", "walk_past").Str("hold", holdName)
                            .Str("member", member->GetName()).Real("yd", bot->GetExactDist(member))
                            .UInt("path_type", uint32(ownType)).UInt("polys", own.GetPolyLength())
                            .Real("x", member->GetPositionX()).Real("y", member->GetPositionY()).Real("z", member->GetPositionZ())
                            .Emit();
                }
                probe.Stranded = stranded;
            }
        for (auto it = run.RegroupStranded.begin(); it != run.RegroupStranded.end();)
            it = probed.count(it->first) ? std::next(it) : run.RegroupStranded.erase(it);
    }
    else
        run.RegroupStranded.clear();

    // A walk hold already running releases at the tighter radius (BOT_DUNGEON_WALK_RELEASE_FRACTION); a member standing
    // on its arrived follow stop releases at the full gather radius (`PartyGathered`).
    float const releaseRadius = beforeWalk && clock.SinceMs
        ? GatherRadiusFor(bot) * BOT_DUNGEON_WALK_RELEASE_FRACTION
        : 0.0f;
    bool const gathered = PartyGathered(bot, run, worstName, worstDistance, near, members, recovering, &blind, beforeWalk, &crossing,
        &worst,
        releaseRadius);
    // A member whose hop is in flight lands at the link's far mouth: the walk waits there for it (the anchor that
    // crossed first stands at that mouth) instead of walking on while it is in the air - the same hold and bound.
    bool const waitCrossing = beforeWalk && gathered && crossing;
    if (gathered && !waitCrossing)
    {
        clock.SinceMs = 0;
        clock.TimedOut = false;
        run.RegroupGain.clear();
        return PartyHoldDecision::Advance;
    }

    float const gatherRadius = GatherRadiusFor(bot);

    // A member that cannot come is recovered instead of waited for: a living bot member out of combat, beyond the
    // gather radius, not mid-hop, holding no nav-link approach and not being teleported, whose distance to the anchor has
    // not fallen by BOT_DUNGEON_REGROUP_GAIN_YD within BOT_DUNGEON_REGROUP_STUCK_MS and whose own path to the anchor does
    // not reach it gets the follow layer's bounded teleport to the anchor. A member that walks toward the anchor gains
    // every second and is waited for.
    if (!bot->IsInCombat())
        if (Group* const group = bot->GetGroup())
        {
            std::set<ObjectGuid> seen;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMap() != bot->GetMap() || !member->IsAlive()
                    || IsRealPlayer(member) || member->IsInCombat() || member->IsBeingTeleported() || IsCrossing(member))
                    continue;
                float const yd = bot->GetExactDist(member);
                if (yd <= gatherRadius)
                    continue;
                seen.insert(member->GetGUID());
                Run::LinkHoldGain& g = run.RegroupGain[member->GetGUID()];
                if (!g.BestMs || yd < g.BestYd - BOT_DUNGEON_REGROUP_GAIN_YD)
                {
                    g.BestYd = yd;
                    g.BestMs = now ? now : 1;
                    continue;
                }
                if (getMSTimeDiff(g.BestMs, now) < BOT_DUNGEON_REGROUP_STUCK_MS)
                    continue;
                {
                    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
                    if (_navApproach.count(member->GetGUID()))
                        continue;
                }
                PathGenerator own(member);
                own.CalculatePath(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), false);
                PathType const ownType = own.GetPathType();
                G3D::Vector3 const ownEnd = own.GetActualEndPosition();
                bool const noWalk = (ownType & PATHFIND_NOPATH) || ((ownType & PATHFIND_INCOMPLETE)
                    && own.GetPolyLength() < MAX_PATH_LENGTH && bot->GetExactDist(ownEnd.x, ownEnd.y, ownEnd.z) > gatherRadius);
                if (!noWalk)
                {
                    g.BestMs = now ? now : 1;   // asked again after another BOT_DUNGEON_REGROUP_STUCK_MS
                    continue;
                }
                g.BestMs = 0;
                if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                    ai->RegroupUnstick(bot, getMSTimeDiff(clock.SinceMs ? clock.SinceMs : now, now), holdName);
            }
            for (auto it = run.RegroupGain.begin(); it != run.RegroupGain.end();)
                it = seen.count(it->first) ? std::next(it) : run.RegroupGain.erase(it);
        }

    // The hold is *bounded*: an unbounded hold stalls the run for good
    // when a member is frozen by the questing layer. The
    // bound does not make the party gather: when it is spent the pull opens
    // *without* the straggler, and the follower assist re-acquires whoever
    // catches up (a member that closes on the puller is already walked to it
    // by `BotAI::FollowPartyAnchor` and joins the fight like any other).
    uint32 gatherTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GatherTimeoutSeconds", BOT_DUNGEON_GATHER_TIMEOUT_SECONDS))) * 1000u;
    // While an instance hazard with shelters runs, the walk between shelters fits in the calm: each shelter seek ends
    // the hold and the next calm starts a new one, so the walk hold's bound is shorter than the calm.
    constexpr uint32 SHELTER_WALK_GATHER_TIMEOUT_MS = 10000;
    if (beforeWalk && run.ShelterActive && gatherTimeoutMs > SHELTER_WALK_GATHER_TIMEOUT_MS)
        gatherTimeoutMs = SHELTER_WALK_GATHER_TIMEOUT_MS;

    bool const linkHold = &clock == &run.LinkGather;
    if (!clock.SinceMs)
    {
        clock.SinceMs = now ? now : 1;
        if (linkHold)
        {
            run.LinkHoldBest.clear();
            run.LinkHoldExtended = false;
        }
    }

    bool expired = gatherTimeoutMs && getMSTimeDiff(clock.SinceMs, now) >= gatherTimeoutMs;

    // The `use` link hold waits past its bound for a member still walking to the anchor (a nav-link approach
    // to the mouth the anchor stands in, or ground gained recently), up to BOT_DUNGEON_USE_LINK_HOLD_MAX_MS.
    uint32 approaching = 0, gaining = 0;
    std::string walkerName;
    float walkerYd = 0.0f;
    if (linkHold)
    {
        float const radius = GatherRadiusFor(bot);
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive()
                    || IsRealPlayer(member))
                    continue;
                float const yd = bot->GetExactDist(member);
                if (yd <= radius)
                    continue;
                Run::LinkHoldGain& g = run.LinkHoldBest[member->GetGUID()];
                if (!g.BestMs || yd < g.BestYd - BOT_DUNGEON_USE_LINK_GAIN_YD)
                {
                    g.BestYd = yd;
                    g.BestMs = now ? now : 1;
                }
                // A member walking a corridor that winds away from the anchor first (the Den's south valley) moves
                // without gaining: BOT_DUNGEON_USE_LINK_MOVE_YD from where it stood counts as walking too.
                if (!g.MovedMs || member->GetExactDist(g.X, g.Y, g.Z) > BOT_DUNGEON_USE_LINK_MOVE_YD)
                {
                    g.X = member->GetPositionX();
                    g.Y = member->GetPositionY();
                    g.Z = member->GetPositionZ();
                    g.MovedMs = now ? now : 1;
                    g.BestMs = g.MovedMs;
                }
                bool walking = false;
                if (auto const a = _navApproach.find(member->GetGUID()); a != _navApproach.end()
                    && bot->GetExactDist(a->second.Nx, a->second.Ny, a->second.Nz) <= a->second.Radius)
                {
                    ++approaching;
                    walking = true;
                }
                else if (getMSTimeDiff(g.BestMs, now) < BOT_DUNGEON_USE_LINK_GAIN_MS)
                {
                    ++gaining;
                    walking = true;
                }
                if (walking && yd > walkerYd)
                {
                    walkerYd = yd;
                    walkerName = member->GetName();
                }
            }
        if (expired && (approaching || gaining) && getMSTimeDiff(clock.SinceMs, now) < BOT_DUNGEON_USE_LINK_HOLD_MAX_MS)
        {
            expired = false;
            if (!run.LinkHoldExtended)
            {
                run.LinkHoldExtended = true;
                RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "extended").Str("hold", holdName)
                    .UInt("approaching", approaching).UInt("gaining", gaining).Str("walker", walkerName).Real("walker_yd", walkerYd)
                    .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).UInt("max_s", BOT_DUNGEON_USE_LINK_HOLD_MAX_MS / 1000).Emit();
            }
        }
    }

    if (!expired)
    {
        if (beforeWalk)
        {
            // The walk stands where it is while the party closes up: a point move still in flight is stopped, and
            // the walk's give-up clocks (the guide step's, the route anchor's) are the party's regroup, not a
            // stall - the hold's own bound is shorter than either.
            HoldAnchor(bot, movementOverridden);
            run.GuideProgressMs = now;
            if (run.RouteProgressMs)
                run.RouteProgressMs = now ? now : 1;
        }

        if (!run.WaitLogMs || getMSTimeDiff(run.WaitLogMs, now) >= BOT_DUNGEON_HOLD_RELOG_MS)
        {
            run.WaitLogMs = now;
            std::string const why = waitCrossing
                ? Trinity::StringFormat("{} member(s) mid-crossing a navigation link", crossing)
                : recovering
                ? Trinity::StringFormat("'{}' is recovering from corpse recovery, {:.0f} yd back", worstName, worstDistance)
                : blind == worstName
                ? Trinity::StringFormat("'{}' is {:.0f} yd back, out of line of sight", worstName, worstDistance)
                : Trinity::StringFormat("'{}' is {:.0f} yd back", worstName, worstDistance);
            BotEvent row = RunRow("lead", "regroup", bot, run.Group, run.InstanceId);
            row.Str("result", "holding").Str("hold", holdName)
                .UInt("near", near).UInt("members", members).UInt("crossing", crossing).Real("radius", gatherRadius).Str("why", why)
                .UInt("timeout_s", gatherTimeoutMs / 1000);
            if (linkHold)
                row.UInt("approaching", approaching).UInt("gaining", gaining).Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0);
            // What the straggler is doing while it is waited for - its movement generator, whether its
            // spline has ended (standing), its fight - so a hold that does not end says why from its own row.
            if (worst && worst->IsInWorld())
                row.UInt("straggler_motion", uint32(worst->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
                    .Bool("straggler_standing", worst->movespline->Finalized()).Bool("straggler_in_combat", worst->IsInCombat())
                    .Real("straggler_x", worst->GetPositionX()).Real("straggler_y", worst->GetPositionY())
                    .Real("straggler_z", worst->GetPositionZ());
            row.Emit();
        }

        return PartyHoldDecision::Hold;
    }

    // The bound is spent: say so once, naming the straggler and its distance,
    // and let the caller open the pull.
    if (!clock.TimedOut)
    {
        clock.TimedOut = true;
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gave_up").Str("hold", holdName)
            .UInt("near", near).UInt("members", members).Real("radius", gatherRadius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("straggler_sight", blind != worstName)
            .UInt("timeout_s", gatherTimeoutMs / 1000).UInt("approaching", approaching).UInt("gaining", gaining)
            .Real("held_s", getMSTimeDiff(clock.SinceMs, now) / 1000.0).Emit();
    }

    return PartyHoldDecision::Advance;
}

void BotDungeonMgr::ResetHumanLeash(Run& run)
{
    run.LeashHoldSinceMs = 0;
    run.LeashCallMs = 0;
    run.LeashCallToggle = 0;
    run.LeashAnnounced = false;
    run.LeashGraceMs = 0;
    run.LeashGraceX = 0.0f;
    run.LeashGraceY = 0.0f;
}

void BotDungeonMgr::HoldAnchor(Player* bot, bool movementOverridden)
{
    if (movementOverridden || bot->GetVictim())
        return;

    // An anchor walking through a hazard liquid keeps walking to its spline's end: stopped in the liquid it would step
    // back out to the bank it came from (BotAI::UpdateLiquidHazard), and the walk would lead it in again. It holds on
    // the dry ground at the end; a spline that ends in the liquid is the step-out's.
    BotHazard::LiquidContact contact;
    if (!bot->movespline->Finalized() && BotHazard::InHarmfulLiquid(bot, contact))
        return;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }
}

namespace
{
    constexpr uint32 SHELTER_EVAL_MS = 1000;        // the tank's lead and leave gate are re-measured this often
    constexpr uint32 SHELTER_SLACK_MS = 3000;       // a walk into a shelter must end this long before the hazard
    constexpr uint32 SHELTER_MIN_LEAD_MS = 6000;    // the seek starts at least this long before the hazard
    constexpr uint32 SHELTER_RELOG_MS = 5000;       // a held leave decision is written again after this
    constexpr float SHELTER_SEARCH_YD = 120.0f;     // shelters farther than this in a straight line are not path-tested
    constexpr float SHELTER_STACK_YD = 2.5f;        // a non-tank member stands this far from the tank's spot at the centre
    constexpr float SHELTER_INSIDE_MARGIN_YD = 1.0f; // a member this far inside the rim has arrived

    char const* ShelterPhaseName(BotShelterState::Phase phase)
    {
        switch (phase)
        {
            case BotShelterState::Phase::Warning: return "warning";
            case BotShelterState::Phase::Wind: return "wind";
            default: return "calm";
        }
    }

    /// Whether (x, y) lies inside \a e shrunk by \a marginYd on each radius (a negative margin grows it).
    bool InShelterEllipse(BotShelterEllipse const& e, float x, float y, float marginYd)
    {
        float const rx = std::max(0.5f, e.RadiusX - marginYd);
        float const ry = std::max(0.5f, e.RadiusY - marginYd);
        float const dx = (x - e.X) / rx;
        float const dy = (y - e.Y) / ry;
        return dx * dx + dy * dy <= 1.0f;
    }

    int32 ShelterAt(BotShelterState const& state, float x, float y, float marginYd)
    {
        for (size_t i = 0; i < state.shelters.size(); ++i)
            if (InShelterEllipse(state.shelters[i], x, y, marginYd))
                return int32(i);
        return -1;
    }

    /// The instance's shelter state for \a bot's map, false when it reports none.
    bool ReadShelterState(Player* bot, BotShelterState& out)
    {
        InstanceScript* const script = bot ? bot->GetInstanceScript() : nullptr;
        return script && script->GetBotShelterState(out) && !out.shelters.empty();
    }

    /// The ground under (x, y), searched down from above \a refZ; \a refZ when there is none.
    float ShelterGroundZ(Player* bot, float x, float y, float refZ)
    {
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, refZ + 20.0f, true, 60.0f);
        return z > INVALID_HEIGHT ? z : refZ;
    }

    /// The walked length of \a bot's navmesh path to (x, y, z); false when the path does not get there.
    bool ShelterPathYd(Player* bot, float x, float y, float z, float& outYd, float* outEndZ = nullptr)
    {
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false))
            return false;
        if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        float yd = 0.0f;
        for (size_t i = 1; i < points.size(); ++i)
            yd += (points[i] - points[i - 1]).length();
        outYd = yd;
        if (outEndZ && !points.empty())
            *outEndZ = points.back().z;
        return true;
    }

    /// The walk time over \a yd at the bot's run speed, at least the base run speed: a snare of the moment does not
    /// stretch the estimate (the party lead would otherwise cover the whole calm).
    uint32 ShelterWalkMs(Player* bot, float yd)
    {
        float const speed = std::max(baseMoveSpeed[MOVE_RUN], bot->GetSpeed(MOVE_RUN));
        return uint32(yd / speed * 1000.0f);
    }

    /// The nearest shelter of \a state to \a bot by path among those \a accept takes; -1 when none is reachable.
    template <typename Accept>
    int32 NearestShelterByPath(Player* bot, BotShelterState const& state, Accept accept, float& outYd)
    {
        int32 best = -1;
        outYd = 0.0f;
        for (size_t i = 0; i < state.shelters.size(); ++i)
        {
            BotShelterEllipse const& e = state.shelters[i];
            if (!accept(e))
                continue;
            if (bot->GetExactDist2d(e.X, e.Y) > SHELTER_SEARCH_YD)
                continue;
            float const z = ShelterGroundZ(bot, e.X, e.Y, bot->GetPositionZ());
            float yd = 0.0f;
            if (!ShelterPathYd(bot, e.X, e.Y, z, yd))
                continue;
            if (best < 0 || yd < outYd)
            {
                best = int32(i);
                outYd = yd;
            }
        }
        return best;
    }

    /// \a member's slot in its group (0..), for the spread of the spots round a shelter's centre.
    uint32 ShelterSlot(Player* member)
    {
        uint32 slot = 0;
        if (Group* const group = member->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                if (reference.GetSource() == member)
                    return slot;
                ++slot;
            }
        return slot;
    }
}

bool BotDungeonMgr::ShelterSeeking(Player* bot, Run const& run) const
{
    if (!run.ShelterActive || !run.ShelterSeek)
        return false;
    BotShelterState state;
    return ReadShelterState(bot, state) && bot->GetAreaId() == state.areaId;
}

bool BotDungeonMgr::ShelterOwnsMovement(Player* bot) const
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry || entry->Wipe || entry->Ending || entry->MapId != bot->GetMapId())
        return false;
    if (entry->ShelterActive && entry->ShelterSeek)
    {
        auto const it = entry->ShelterMembers.find(bot->GetGUID());
        // A member with no reachable shelter keeps following the tank.
        if (it != entry->ShelterMembers.end() && it->second.Index == -2)
            return false;
    }
    return ShelterSeeking(bot, *entry);
}

bool BotDungeonMgr::ShelterTankSpot(Player* tank, Run const& run, float& x, float& y, float& z) const
{
    if (!ShelterSeeking(tank, run))
        return false;
    auto const it = run.ShelterMembers.find(tank->GetGUID());
    if (it == run.ShelterMembers.end() || it->second.Index < 0)
        return false;
    x = it->second.X;
    y = it->second.Y;
    z = it->second.Z;
    return true;
}

bool BotDungeonMgr::ShelterSpot(Player* member, Unit* target, float& x, float& y, float& z)
{
    if (!member || !member->IsAlive())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return false;
    if (!entry)
        return false;
    Run& run = *entry;
    if (run.Wipe || run.Ending || run.MapId != member->GetMapId() || run.Tank == member->GetGUID())
        return false;
    if (!ShelterSeeking(member, run))
        return false;

    auto const it = run.ShelterMembers.find(member->GetGUID());
    if (it == run.ShelterMembers.end() || it->second.Index < 0)
        return false;

    // A melee member fights a target that stands at least its melee range inside the shelter's rim, so the chase keeps
    // it inside (the tank holds the pack there); a target nearer the rim or outside it is left until the hazard has
    // passed and the member holds its spot.
    if (target && BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee)
    {
        BotShelterState state;
        if (ReadShelterState(member, state) && size_t(it->second.Index) < state.shelters.size()
            && InShelterEllipse(state.shelters[it->second.Index], target->GetPositionX(), target->GetPositionY(),
                member->GetMeleeRange(target)))
            return false;
    }

    x = it->second.X;
    y = it->second.Y;
    z = it->second.Z;
    return true;
}

bool BotDungeonMgr::UpdateShelter(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    BotShelterState state;
    bool const active = bot->GetMapId() == run.MapId && !run.Wipe && ReadShelterState(bot, state);
    bool const isTank = run.Tank == bot->GetGUID();

    if (!active)
    {
        // The hazard's cycle is over (or it has not started): only the member that sees the instance's answer ends
        // the phase, so a member on another map does not end it for the party.
        if (run.ShelterActive && bot->GetMapId() == run.MapId && !run.Wipe)
        {
            BotEvent ev("Dungeon", "shelter", "phase");
            ev.Bot(bot).By("bot");
            GroupJoinKey(ev, run.Group, run.InstanceId);
            ev.Str("result", "off").UInt("cycle", run.ShelterSeekCycle).Emit();
            run.ShelterActive = false;
            run.ShelterSeek = false;
            run.ShelterMembers.clear();
            run.ShelterLastPhase = 0xFF;
        }
        return false;
    }

    run.ShelterActive = true;
    bool const inArea = bot->GetAreaId() == state.areaId;

    // The tank's lead: how long before the hazard the party starts for its shelter, from the tank's walk to the
    // nearest one, re-measured in the calm.
    if (isTank && inArea && state.phase == BotShelterState::Phase::Calm && !run.ShelterSeek
        && (!run.ShelterLeadEvalMs || getMSTimeDiff(run.ShelterLeadEvalMs, now) >= SHELTER_EVAL_MS))
    {
        run.ShelterLeadEvalMs = now ? now : 1;
        uint32 lead = SHELTER_MIN_LEAD_MS;
        if (ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD) < 0)
        {
            float yd = 0.0f;
            if (NearestShelterByPath(bot, state, [](BotShelterEllipse const&) { return true; }, yd) >= 0)
                lead = std::max(lead, ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS);
        }
        run.ShelterLeadMs = lead;
    }

    uint32 const lead = std::max(run.ShelterLeadMs, SHELTER_MIN_LEAD_MS);
    bool const seek = state.phase != BotShelterState::Phase::Calm || state.msUntilWind <= lead;

    auto const Row = [&](char const* type)
    {
        BotEvent ev("Dungeon", "shelter", type);
        ev.Bot(bot).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", ShelterPhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .UInt("ms_until_calm", state.msUntilCalm);
        return ev;
    };

    // The run's phase: the seek starts for a cycle once and ends when that cycle's hazard has passed.
    if (seek && (!run.ShelterSeek || run.ShelterSeekCycle != state.cycle))
    {
        run.ShelterSeek = true;
        run.ShelterSeekCycle = state.cycle;
        run.ShelterSeekSinceMs = now ? now : 1;
        run.ShelterMembers.clear();
        Row("phase").Str("result", "seek").UInt("lead_ms", lead).Emit();
    }
    else if (!seek && run.ShelterSeek)
    {
        run.ShelterSeek = false;
        run.ShelterMembers.clear();
        run.ShelterGateEvalMs = 0;
        Row("phase").Str("result", "calm").UInt("seek_ms", getMSTimeDiff(run.ShelterSeekSinceMs, now)).Emit();
    }
    if (run.ShelterLastPhase != uint32(state.phase))
    {
        run.ShelterLastPhase = uint32(state.phase);
        if (state.phase == BotShelterState::Phase::Warning && !run.ShelterSeek)
            Row("phase").Str("result", "warning_unseen").Emit();
    }

    if (!run.ShelterSeek || !bot->IsAlive())
        return false;

    // A member outside the hazard's area is not moved by the shelter phase and follows as usual.
    if (!inArea)
        return false;

    // This member's shelter for the seek: the one it stands on, else the tank's when the member gets there before the
    // hazard, else its own nearest by path.
    Run::ShelterMember& member = run.ShelterMembers[bot->GetGUID()];
    if (member.Index == -1)
    {
        member.PickedMs = now ? now : 1;
        int32 index = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD);
        float yd = 0.0f;
        member.Via = "inside";
        if (index < 0 && !isTank)
        {
            auto const tankIt = run.ShelterMembers.find(run.Tank);
            if (tankIt != run.ShelterMembers.end() && tankIt->second.Index >= 0)
            {
                BotShelterEllipse const& e = state.shelters[tankIt->second.Index];
                float const z = ShelterGroundZ(bot, e.X, e.Y, bot->GetPositionZ());
                if (ShelterPathYd(bot, e.X, e.Y, z, yd) && ShelterWalkMs(bot, yd) <= state.msUntilWind + 1000)
                {
                    index = tankIt->second.Index;
                    member.Via = "tank";
                }
            }
        }
        if (index < 0)
        {
            index = NearestShelterByPath(bot, state, [](BotShelterEllipse const&) { return true; }, yd);
            member.Via = "own";
        }

        if (index < 0)
        {
            member.Index = -2;
            Row("target").Str("result", "none").Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
        }
        else
        {
            BotShelterEllipse const& e = state.shelters[index];
            float spotX = e.X;
            float spotY = e.Y;
            if (!isTank)
            {
                // The party stacks on the tank at the shelter's centre: the pack, the tank and every member (and any
                // Glacial Tomb summoned on one) stand inside one area spell's radius.
                float const angle = float(ShelterSlot(bot)) * float(2.0 * M_PI / 5.0);
                float const stack = std::min(SHELTER_STACK_YD, 0.5f * std::min(e.RadiusX, e.RadiusY));
                spotX += stack * std::cos(angle);
                spotY += stack * std::sin(angle);
            }
            float spotZ = ShelterGroundZ(bot, spotX, spotY, bot->GetPositionZ());
            float spotYd = 0.0f;
            if (!ShelterPathYd(bot, spotX, spotY, spotZ, spotYd, &spotZ))
            {
                spotX = e.X;
                spotY = e.Y;
                spotZ = ShelterGroundZ(bot, spotX, spotY, bot->GetPositionZ());
                ShelterPathYd(bot, spotX, spotY, spotZ, spotYd, &spotZ);
            }
            member.Index = index;
            member.Order = e.Order;
            member.X = spotX;
            member.Y = spotY;
            member.Z = spotZ;
            member.PathYd = yd;
            member.EtaMs = ShelterWalkMs(bot, yd);
            Row("target").Str("result", "picked").Str("via", member.Via).Int("index", index).UInt("order", e.Order)
                .Real("path_yd", yd).UInt("eta_ms", member.EtaMs).Bool("in_time", member.EtaMs <= state.msUntilWind)
                .Real("spot_x", spotX).Real("spot_y", spotY).Real("spot_z", spotZ).Bool("tank", isTank)
                .Bool("in_combat", bot->IsInCombat()).Emit();
        }
    }

    int32 const standing = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    bool const fighting = bot->GetVictim() != nullptr;

    // The member's state as the hazard starts, once per seek: sheltered, or where it stands and why it is not.
    if (state.phase == BotShelterState::Phase::Wind && !member.HoldLogged)
    {
        member.HoldLogged = true;
        BotEvent row = Row("hold");
        row.Bool("sheltered", standing >= 0).Int("standing", standing).Int("index", member.Index).UInt("order", member.Order)
            .Bool("tank", isTank).Bool("fighting", fighting).Bool("hazard_escape", movementOverridden)
            .Str("victim", fighting ? bot->GetVictim()->GetName() : std::string());
        if (standing < 0)
        {
            float nearestYd = 0.0f;
            int32 nearest = -1;
            for (size_t i = 0; i < state.shelters.size(); ++i)
            {
                float const d = bot->GetExactDist2d(state.shelters[i].X, state.shelters[i].Y);
                if (nearest < 0 || d < nearestYd)
                {
                    nearest = int32(i);
                    nearestYd = d;
                }
            }
            char const* why = member.Index < 0 ? "no_shelter"
                : movementOverridden ? "hazard_escape"
                : fighting ? "fighting"
                : member.EtaMs > getMSTimeDiff(member.PickedMs, now) ? "too_far"
                : "not_arrived";
            row.Str("why", why).Int("nearest", nearest).Real("nearest_centre_yd", nearestYd)
                .Real("spot_yd", member.Index >= 0 ? bot->GetExactDist2d(member.X, member.Y) : -1.0f)
                .UInt("eta_ms", member.EtaMs).UInt("seek_ms", getMSTimeDiff(run.ShelterSeekSinceMs, now))
                .UInt("picked_ms_ago", getMSTimeDiff(member.PickedMs, now));
        }
        row.Emit();
    }

    if (member.Index < 0)
        return false;

    BotShelterEllipse const& target = state.shelters[member.Index];
    bool const inside = InShelterEllipse(target, bot->GetPositionX(), bot->GetPositionY(), SHELTER_INSIDE_MARGIN_YD);
    if (inside && !member.Arrived)
    {
        member.Arrived = true;
        Row("arrive").Int("index", member.Index).UInt("order", member.Order).UInt("walk_ms", getMSTimeDiff(member.PickedMs, now))
            .UInt("eta_ms", member.EtaMs).Bool("tank", isTank).Bool("fighting", fighting).Emit();
    }

    // The tank's fight, and a melee member's on a target inside the shelter, are moved by the posture (`TankHoldsSpot`,
    // the melee chase); every other member walks to its spot whether or not it holds a target (an assist held back
    // for threat keeps the victim and runs no posture). A hazard escape outranks the shelter.
    if (movementOverridden)
        return false;
    if (fighting)
    {
        float sx = 0.0f, sy = 0.0f, sz = 0.0f;
        if (isTank || !ShelterSpot(bot, bot->GetVictim(), sx, sy, sz))
            return false;
    }

    MotionMaster* const motion = bot->GetMotionMaster();
    if (inside && bot->GetExactDist2d(member.X, member.Y) <= 2.0f)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        return true;
    }

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_shelter"))
        BotSteer::MoveTo(bot, member.X, member.Y, member.Z, "dungeon_shelter");
    return true;
}

bool BotDungeonMgr::ShelterLeaveHolds(Player* bot, Run& run, uint32 now, Unit* pullTarget)
{
    BotShelterState state;
    if (!ReadShelterState(bot, state) || bot->GetAreaId() != state.areaId)
        return false;
    if (run.ShelterSeek)
        return true;

    int32 const current = ShelterAt(state, bot->GetPositionX(), bot->GetPositionY(), 0.0f);
    if (current < 0)
    {
        run.ShelterGateLogged = -1;
        return false;
    }

    bool const pull = pullTarget != nullptr;
    ObjectGuid const targetGuid = pull ? pullTarget->GetGUID() : ObjectGuid::Empty;
    if (run.ShelterGateEvalMs && getMSTimeDiff(run.ShelterGateEvalMs, now) < SHELTER_EVAL_MS
        && run.ShelterGatePull == pull && run.ShelterGateTarget == targetGuid)
        return run.ShelterGateHold;

    run.ShelterGateEvalMs = now ? now : 1;
    run.ShelterGatePull = pull;
    run.ShelterGateTarget = targetGuid;

    uint32 const calmMs = state.periodMs > state.windMs + SHELTER_SLACK_MS ? state.periodMs - state.windMs - SHELTER_SLACK_MS : 0;
    uint32 const fromOrder = state.shelters[current].Order;
    float yd = 0.0f;
    int32 to = current;
    uint32 neededMs = 0;
    bool known = true;
    if (pull)
    {
        // The pull's fight is held on the tank's spot, which is this shelter: the time out of it is the walk to the
        // pack and back.
        known = ShelterPathYd(bot, pullTarget->GetPositionX(), pullTarget->GetPositionY(), pullTarget->GetPositionZ(), yd);
        neededMs = 2 * ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS;
    }
    else
    {
        to = NearestShelterByPath(bot, state, [fromOrder](BotShelterEllipse const& e) { return e.Order > fromOrder; }, yd);
        known = to >= 0;
        neededMs = ShelterWalkMs(bot, yd) + SHELTER_SLACK_MS;
    }

    bool hold = false;
    char const* why = "in_time";
    if (!known)
        why = pull ? "no_path" : "none_ahead";
    else if (neededMs > calmMs)
    {
        // A leg no calm can hold starts in the first half of the calm.
        hold = state.msUntilWind < calmMs / 2;
        why = "longer_than_calm";
    }
    else if (neededMs > state.msUntilWind)
    {
        hold = true;
        why = "wind_first";
    }

    if (run.ShelterGateLogged != int32(hold) || (hold && getMSTimeDiff(run.ShelterGateLogMs, now) >= SHELTER_RELOG_MS))
    {
        BotEvent ev("Dungeon", "shelter", "leave");
        ev.Bot(bot).By("bot");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        ev.UInt("cycle", state.cycle).Str("phase", ShelterPhaseName(state.phase)).UInt("ms_until_wind", state.msUntilWind)
            .Str("result", hold ? "hold" : "leave").Str("kind", pull ? "pull" : "walk").Str("why", why)
            .Int("from", current).UInt("from_order", fromOrder).Int("to", to)
            .UInt("to_order", to >= 0 ? state.shelters[to].Order : 0).Real("path_yd", yd).UInt("needed_ms", neededMs)
            .UInt("calm_ms", calmMs);
        if (pull)
            ev.UInt("entry", pullTarget->GetEntry()).Str("name", pullTarget->GetName());
        ev.Emit();
        run.ShelterGateLogMs = now ? now : 1;
        run.ShelterGateLogged = int32(hold);
    }

    run.ShelterGateHold = hold;
    return hold;
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::HoldHumanLeash(Player* bot, Run& run, uint32 now,
    Player* human, float distance, std::string const& reason, bool movementOverridden)
{
    uint32 const waitMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashWaitSeconds", BOT_DUNGEON_HUMAN_LEASH_WAIT_SECONDS))) * 1000u;
    uint32 const graceMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashGraceSeconds", BOT_DUNGEON_HUMAN_LEASH_GRACE_SECONDS))) * 1000u;
    uint32 const callMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashCallSeconds", BOT_DUNGEON_HUMAN_LEASH_CALL_SECONDS))) * 1000u;

    if (!run.LeashHoldSinceMs)
    {
        run.LeashHoldSinceMs = now;
        run.LeashCallMs = now;            // the first line goes out one interval later
        run.LeashCallToggle = 0;          // ... and it is the "Follow me, <name>" one
        run.LeashAnnounced = false;
        run.LeashGraceMs = 0;
        run.LeashGraceX = 0.0f;
        run.LeashGraceY = 0.0f;

        // The hold and the follow layer's suspension are the same moment, so this
        // is where the suspension is said out loud (once per hold, the state's own
        // transition): `BotAI::ResolveFollowTarget` withholds the party's real
        // player as the anchor for exactly as long as `LeashHoldSinceMs` is set.
        // The layer is named with the value the process is actually running, so a
        // log read later says whether there was anything to suspend.
        RunRow("lead", "anchor", bot, run.Group, run.InstanceId).Str("result", "suspended").Str("human", human->GetName())
            .Bool("follow_enabled", sConfigMgr->GetBoolDefault("Bot.Follow.Enabled", true)).Emit();
    }

    // The guide's own clocks are a bound on a walk that gets *nowhere*, and a hold
    // is not a failed walk: while the party stands still for its player the step
    // it is on keeps its whole budget, instead of being given up - and stepped
    // over - by the 60 s watchdog mid-leash. It is the same reset `UpdateWipe`
    // makes for the same reason.
    run.GuideStepMs = now;
    run.GuideProgressMs = now;
    run.GuideBestDistance = 0.0f;
    run.GuideInPlaceMs = 0;

    // The anchor does not advance. `WalkToGuideStep` re-issues the puller's point
    // motion every tick, so returning before it only stops the *next* one - the
    // one already in flight is stopped here.
    HoldAnchor(bot, movementOverridden);

    // The calls, throttled to one line per interval and only until the
    // announcement: after it the run has said its last word, and a further
    // "Follow me" would argue with it. The first line goes out one *interval*
    // after the hold begins (`LeashCallMs` starts at the hold's own clock), so a
    // player who moves promptly - the entry settle's own case, or a step aside to
    // loot - never hears a call at all.
    if (!run.LeashAnnounced && callMs && (!run.LeashCallMs || getMSTimeDiff(run.LeashCallMs, now) >= callMs))
    {
        run.LeashCallMs = now;

        std::string const text = run.LeashCallToggle
            ? Trinity::StringFormat("This way, {}", human->GetName())
            : Trinity::StringFormat("Follow me, {}", human->GetName());
        run.LeashCallToggle ^= 1;

        LeashChat(bot->GetGroup(), bot,
            Trinity::StringFormat("calling her back - {}", reason),
            text);
    }

    // The leash's own end. The wait is *before* the announcement - nothing is
    // given up at this point, the run is still standing there with everything it
    // had - and the announcement buys the player one more interval, the grace, in
    // which a *move* is the whole answer (the user's trigger: one step is
    // enough). 0 waits for ever: no announcement, no departure.
    if (waitMs && getMSTimeDiff(run.LeashHoldSinceMs, now) >= waitMs)
    {
        if (!run.LeashAnnounced)
        {
            run.LeashAnnounced = true;
            run.LeashGraceMs = now;
            run.LeashGraceX = human->GetPositionX();
            run.LeashGraceY = human->GetPositionY();

            // Both facts the user asked for, in the party's own chat: the player
            // is named as away *and* the run as giving up - and it is said before
            // anything is left.
            LeashChat(bot->GetGroup(), bot,
                Trinity::StringFormat("giving up after {:.0f} s of holding ({}) - her grace of Bot.Dungeon.HumanLeashGraceSeconds = {} s starts now",
                    getMSTimeDiff(run.LeashHoldSinceMs, now) / 1000.0f, reason, graceMs / 1000),
                Trinity::StringFormat("{} appears to be away - I am giving up and leaving the dungeon.", human->GetName()));

            return PartyHoldDecision::Hold;
        }

        // The grace, and it is movement-gated: the only question is whether the
        // player has *moved* from where she stood when the announcement was made.
        // One step voids the give-up (a person answering is not an absent one,
        // whatever her distance) and puts the run back into the wait it was in -
        // a fresh, full one, because the run's patience is not a punishment. A
        // grace that passes with her exactly where she was is the absent player
        // the announcement named, and the run leaves.
        float const dx = human->GetPositionX() - run.LeashGraceX;
        float const dy = human->GetPositionY() - run.LeashGraceY;
        if (dx * dx + dy * dy > BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS * BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS)
        {
            RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "void").Str("human", human->GetName())
                .Real("moved_yd", std::sqrt(dx * dx + dy * dy)).UInt("wait_s", waitMs / 1000).Emit();

            run.LeashHoldSinceMs = now;
            run.LeashCallMs = now;            // the calls resume with the hold
            run.LeashCallToggle = 0;
            run.LeashAnnounced = false;
            run.LeashGraceMs = 0;
            run.LeashGraceX = 0.0f;
            run.LeashGraceY = 0.0f;
            return PartyHoldDecision::Hold;
        }

        if (!graceMs || getMSTimeDiff(run.LeashGraceMs, now) >= graceMs)
            return LeaveOnHumanLeash(bot, run, now, human, distance);

        return PartyHoldDecision::Hold;
    }

    return PartyHoldDecision::Hold;
}

BotDungeonMgr::PartyHoldDecision BotDungeonMgr::LeaveOnHumanLeash(Player* bot, Run& run, uint32 now,
    Player* human, float distance)
{
    float const leashYards = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.HumanLeashYards", BOT_DUNGEON_HUMAN_LEASH_YARDS));
    uint32 const waitSeconds = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashWaitSeconds", BOT_DUNGEON_HUMAN_LEASH_WAIT_SECONDS)));
    uint32 const graceSeconds = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.HumanLeashGraceSeconds", BOT_DUNGEON_HUMAN_LEASH_GRACE_SECONDS)));

    Group* const group = bot->GetGroup();
    if (!group)
        return PartyHoldDecision::Advance;

    ObjectGuid const groupGuid = run.Group;
    uint32 const mapId = run.MapId;

    std::vector<ObjectGuid> present;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsInWorld() && member->GetMapId() == mapId)
            present.push_back(member->GetGUID());
    }

    if (present.empty())
        return PartyHoldDecision::Advance;

    std::string const why = Trinity::StringFormat(
        "the run stood down on its human leash: '{}' stayed more than Bot.Dungeon.HumanLeashYards = {:.0f} yd behind the puller (she was {:.0f} yd back when the grace ended) for {:.0f} s and did not move at all during the {:.0f} s grace that followed the announcement (Bot.Dungeon.HumanLeashWaitSeconds = {}, HumanLeashGraceSeconds = {})",
        human->GetName(), leashYards, distance, getMSTimeDiff(run.LeashHoldSinceMs, now) / 1000.0f, float(graceSeconds), waitSeconds, graceSeconds);

    if (!run.EndWritten)
    {
        run.EndedBy = "human_leash";
        RunRow("lead", "leash", bot, run.Group, run.InstanceId).Str("result", "stood_down").Str("human", human->GetName())
            .Str("why", why).UInt("members", present.size()).Emit();
        WriteRunEnd(run, why, bot);
    }

    // The run's *existing* exit, taken exactly as the wipe bound (R8) and the
    // ending phase take it: the core's own roll-out out of the finder group. The
    // human is returned to her `joinPos` and the bots are sent out of the
    // instance and back onto their own routes (`BotLfgMgr::LeaveDungeonRun`).
    // `run` must not be touched after this call - a member's next tick may close
    // the run.
    sBotLfgMgr->QueueLeaveDungeonRun(groupGuid, present, why);
    return PartyHoldDecision::Left;
}

void BotDungeonMgr::LeashChat(Group* group, Player* speaker, std::string const& what, std::string const& text)
{
    if (!group || !speaker || !speaker->GetSession() || text.empty())
        return;

    // The same broadcast `GuideChat` uses: the packet goes to the group's
    // sessions, a socket-less bot's own copy is dropped by
    // `WorldSession::SendPacket`, and the real player in the party reads it in
    // her chat frame. The log form is *deliberately* not the guide's: this is the
    // run calling its human, not a compiled-guide tip, and a log has to be able
    // to tell the two apart.
    WorldPackets::Chat::Chat packet;
    packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, speaker, nullptr, text);
    group->BroadcastPacket(packet.Write(), false);

    RunRow("lead", "leash", speaker, group->GetGUID(), GroupInstanceIdOf(speaker)).Str("result", "chat").Str("what", what)
        .Str("speaker_role", GuideRoleName(GuideRoleIndex(speaker))).Str("text", text).Emit();
}

void BotDungeonMgr::MeasureEntrySettle(Player* bot, Run& run, EntrySettle& out) const
{
    Group* const group = bot->GetGroup();
    if (!group)
    {
        out.Ready = true;
        return;
    }

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();

        // A member with no session is not in the run at all (a character that is
        // offline is not one the party can wait for, and it cannot be moved).
        if (!member || !member->GetSession())
            continue;

        ++out.Members;

        bool const real = IsRealPlayer(member);
        if (real && !out.Human)
            out.Human = member;

        // Landed: in the world, on this run's map, alive, and not still on the way
        // in. For a bot this *is* awake - its AI ticks from the moment its session
        // stands on the map - and no bot is asked to move: the party is supposed to
        // stand still, so a movement rule would trip the safety net on every
        // entry. That is exactly why the bound is a safety net and not the path.
        bool const here = member->IsInWorld() && member->GetMapId() == run.MapId;
        bool const transferring = member->IsBeingTeleported();
        if (!here || transferring || !member->IsAlive())
        {
            if (out.Waiting.empty())
                out.Waiting = Trinity::StringFormat("'{}' to {} on map {}", member->GetName(),
                    !here ? "land" : (transferring ? "finish its teleport" : "stand up (it is down)"),
                    run.MapId);
            continue;
        }

        ++out.Landed;

        if (!real)
            continue;

        // The party's player is *there* only once she has moved: the loading
        // screen is exactly what this waits out, and a client that has finished
        // loading is a client that posts its own position. Where she was first
        // seen on this map is the yardstick - the same movement floor the leash's
        // grace uses, so one predicate serves both.
        std::map<ObjectGuid, std::pair<float, float>>::iterator const seen = run.EntrySeen.find(member->GetGUID());
        float moved = 0.0f;

        if (seen == run.EntrySeen.end())
            run.EntrySeen[member->GetGUID()] = std::make_pair(member->GetPositionX(), member->GetPositionY());
        else
        {
            float const dx = member->GetPositionX() - seen->second.first;
            float const dy = member->GetPositionY() - seen->second.second;
            moved = std::sqrt(dx * dx + dy * dy);
        }

        if (moved <= BOT_DUNGEON_HUMAN_LEASH_MOVE_YARDS)
        {
            out.HumanSleeping = true;
            out.HumanYards = bot->GetDistance(member);

            if (out.Waiting.empty())
                out.Waiting = Trinity::StringFormat("'{}' (the party's player) to move from her landing point", member->GetName());
            continue;
        }

        out.HumanYards = bot->GetDistance(member);
        if (moved > out.HumanMovedYards)
            out.HumanMovedYards = moved;
    }

    out.Ready = out.Waiting.empty();
}

void BotDungeonMgr::LogEntryPocket(Player* bot, Run const& run) const
{
    struct PocketCheck
    {
        Player* Bot;
        float X;
        float Y;
        float Z;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            if (!IsFightableHostile(Bot, creature))
                return false;

            // The creature's *own* aggro radius (`Creature::GetAttackDistance`,
            // the same number `CanStartAttack` compares against, clamped by the
            // core at 45 yd): this is the range in which the party cannot avoid
            // being seen, whatever they do.
            return creature->GetDistance(X, Y, Z) <= creature->GetAttackDistance(Bot);
        }
    } check{ bot, run.EntranceX, run.EntranceY, run.EntranceZ };

    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(run.EntranceX, run.EntranceY, bot->GetMap(), searcher, BOT_DUNGEON_ENTRY_POCKET_YARDS);

    if (found.empty())
    {
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
            .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", 0).Str("aggro_names", std::string()).Emit();
        return;
    }

    std::string names;
    for (Unit* unit : found)
        names += Trinity::StringFormat("{}{} (entry {})", names.empty() ? "" : ", ", unit->GetName(), unit->GetEntry());

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "landing").Real("x", run.EntranceX)
        .Real("y", run.EntranceY).Real("z", run.EntranceZ).UInt("aggro_count", found.size()).Str("aggro_names", names).Emit();
}

void BotDungeonMgr::LogPartyCohesion(Player* bot, Run& run, uint32 now)
{
    if (run.Tank != bot->GetGUID())
        return;

    // The anchor's own hop in flight puts it at the hop's position, not where it stands: the shape is
    // read again when it lands.
    if (IsCrossing(bot))
        return;

    // The shape is the walk's question (`PartyGathered` \a walk: every living bot member not mid-crossing
    // within the radius and in line of sight), so a row reads exactly as the walk hold decides; `in_combat` (the anchor's) tells fight
    // spacing from the walk's, `crossing` the members whose hop is in flight.
    std::string worstName;
    float worstDistance = 0.0f;
    uint32 near = 0, members = 0;
    bool recovering = false;
    uint32 crossing = 0;
    std::string blind;
    bool const gathered = PartyGathered(bot, run, worstName, worstDistance, near, members, recovering, &blind, /*walk=*/true, &crossing);

    float const radius = GatherRadiusFor(bot);

    // A strung-out party changes shape when the anchor's fight starts or ends (2 = strung out in a fight,
    // 0 = out of one), so an out-of-combat strung-out interval starts at a row of its own.
    bool const inCombat = bot->IsInCombat();
    int8 const state = gathered ? 1 : (inCombat ? 2 : 0);
    bool const transition = run.Gathered != state;

    if (!transition && (gathered || now < run.CohesionLogMs))
        return;

    run.Gathered = state;
    run.CohesionLogMs = now + BOT_DUNGEON_COHESION_RELOG_MS;

    // A row on the shape's change only (gathered <-> strung out); the relog clock is the text's.
    if (!transition)
        return;
    if (gathered)
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "gathered").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Bool("pack_engaged", !run.Pack.empty())
            .Bool("in_combat", inCombat).Emit();
    else
        RunRow("lead", "regroup", bot, run.Group, run.InstanceId).Str("result", "strung_out").UInt("near", near)
            .UInt("members", members).UInt("crossing", crossing).Real("radius", radius).Str("straggler", worstName)
            .Real("straggler_yd", worstDistance).Bool("recovering", recovering).Bool("in_combat", inCombat)
            .Str("blind", blind).Emit();
}

void BotDungeonMgr::OpenOn(Player* bot, Unit* target, bool movementOverridden)
{
    if (!target || !target->IsAlive())
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` refuses:
    // "player cannot attack in mount state"), and the travel layer keeps a bot
    // mounted out of combat - the same dismount the assist makes.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    if (bot->GetVictim() != target && !bot->Attack(target, !BotAI::StealthHoldsMelee(bot, target)))
        return;

    // As in the assist: `Attack` alone does not put the attacker *in combat*
    // with its victim, and the rotation's steps are gated on combat - a
    // puller that only auto-attacked would close in silently and cast
    // nothing on the way. Only within the pull range: a pack re-opened from
    // the entrance after a wipe would otherwise be pulled from across the
    // instance, and a boss puts the whole party in its fight at once.
    float const pullRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    if (!bot->IsInCombatWith(target) && bot->IsWithinDistInMap(target, pullRange))
        bot->SetInCombatWith(target);

    BotAI::FaceForAction(bot, target);

    if (movementOverridden || bot->IsWithinMeleeRange(target))
        return;

    // Walk it in. `UpdateCombatPosture` takes this over the tick the assist
    // holds the target (which is the moment the pack starts hitting back or a
    // member joins); this is the approach before that, so the puller is never
    // left standing at range with a victim.
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing
        ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;

    // Once the pack is fighting, the tank holds the fight at its hold spot instead of chasing into the
    // room.
    if (TankHoldsSpot(bot, target))
        return;

    // The approach spends a ready gap closer or leap (Wild Charge, Charge, Infernal Strike) on the way in.
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && BotAI::UsePullWalkAbility(bot, target))
        return;

    if (chase && chase->GetTarget() == target)
        return;

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && !BotSteer::SteerBeyondHorizon(bot, target, "dungeon_chase"))
        motion->MoveChase(target);
}

void BotDungeonMgr::ClearNavState(ObjectGuid guid)
{
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    // One place owns the per-bot nav state, so every path a bot
    // leaves its run by drops all of it. A hop left behind would keep
    // `IsCrossing()` true for good - `BotAI::UpdateInstanceParty` returns early on
    // it, so the bot would never follow again in any later instance, and
    // `TryNavLinkCross` would refuse it "one hop at a time" for ever.
    _navHops.erase(guid);
    _navLinkCooldown.erase(guid);
    _navProbeMs.erase(guid);
    _navApproach.erase(guid);
    _navApproachProbeMs.erase(guid);
    _navStall.erase(guid);
}

void BotDungeonMgr::EmitRunLeave(Player* bot, Run const& run) const
{
    RunBlockRow("leave", bot, run.DungeonId, run.Group, run.InstanceId).Str("result", "left_run").Str("to", "map")
        .UInt("to_map", bot->GetMapId()).Emit();
}

std::string const& BotDungeonMgr::EndedReason(Run const& run)
{
    static std::string const generic = BOT_DUNGEON_ENDED_COMPLETE;
    return run.EndingReason.empty() ? generic : run.EndingReason;
}

void BotDungeonMgr::WriteRunEnd(Run& run, std::string const& why, Player* by)
{
    if (run.EndWritten)
        return;
    run.EndWritten = true;

    // One `run.end` per run, written by the member whose tick ended it (no bot when the sweep closes it). `ended_by`
    // is the decision latched where the end was decided; a run that closed with none latched lost its party.
    uint32 const ranSeconds = run.StartedMs ? getMSTimeDiff(run.StartedMs, getMSTime()) / 1000 : 0;
    RunBlockRow("end", by, run.DungeonId, run.Group, run.InstanceId)
        .Str("ended_by", run.EndedBy.empty() ? (run.Ending ? "finished" : "party_gone") : run.EndedBy)
        .Str("why", why).UInt("pulls", run.Pulls).UInt("deaths", run.Deaths).UInt("seconds", ranSeconds)
        .UInt("killed", run.Kills).UInt("done", run.BossDone).UInt("total", run.BossTotal)
        .UInt("wipes", run.WipeRecoveries).Emit();
}

void BotDungeonMgr::StopBot(ObjectGuid guid)
{
    // A bot that logs out mid-hop drops its nav-link state
    // (the hop, the cooldown, the probe clock, the stall sample) with its run.
    ClearNavState(guid);

    BotInstanceController::LeaveRun(guid, ObjectAccessor::FindConnectedPlayer(guid));
}

std::size_t BotDungeonMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::size_t left = 0;
    left += sBotMgr->GetInstanceRegistry().CountBot(guid);
    if (std::shared_ptr<BotInstanceController> const controller = sBotMgr->GetInstanceRegistry().FindForBot(guid))
    {
        std::size_t chatKept = 0;
        controller->CountBotState(guid, chatKept);
        kept += chatKept;
    }
    {
        std::lock_guard<std::mutex> stagedLock(_stagedStartMutex);
        kept += _stagedStarts.size();
    }
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    left += _navHops.count(guid) + _navLinkCooldown.count(guid) + _navProbeMs.count(guid) + _navApproach.count(guid)
        + _navApproachProbeMs.count(guid) + _navStall.count(guid);
    return left;
}

std::vector<BotDungeonMgr::RunStatus> BotDungeonMgr::GetRuns() const
{
    // Every controller in turn, one lock at a time (world thread: GM status, the stuck watchdog), in group order
    // as the single run map listed them.
    std::vector<RunStatus> status;
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock const controllerLock(*controller);
        if (!controllerLock.Owns())
            continue;
        for (std::pair<ObjectGuid const, Run> const& entry : controller->Runs)
        {
            Run const& run = entry.second;

            RunStatus line;
            line.Group = run.Group;
            line.MapId = run.MapId;
            line.DungeonId = run.DungeonId;
            line.Pulls = run.Pulls;
            line.Kills = run.Kills;
            line.Deaths = run.Deaths;
            line.Members = uint32(run.Alive.size());
            line.Holding = run.HealerHoldSinceMs != 0;

            Player* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
            if (tank)
                line.Puller = tank->GetName();

            uint32 alive = 0;
            for (std::pair<ObjectGuid const, bool> const& member : run.PackAlive)
                if (member.second)
                    ++alive;

            if (!run.Pack.empty())
            {
                Creature* const head = tank ? ObjectAccessor::GetCreature(*tank, run.Pack.front()) : nullptr;
                line.Pack = Trinity::StringFormat("{} (entry {}, {} of {} alive)",
                    head ? head->GetName() : std::string("<gone>"), head ? head->GetEntry() : 0,
                    alive, uint32(run.Pack.size()));
            }

            // The guide the run follows and the step it is on, plus what each member
            // was last told: the run's state, readable without the log.
            if (run.Guided && run.Guide)
            {
                line.Guide = run.Guide->Key;

                if (BotGuideStep const* step = CurrentGuideStep(run))
                    line.GuideStep = Trinity::StringFormat("step {}: {} '{}'{} at ({:.1f}, {:.1f}), floor {}",
                        step->Order, step->Action == BotGuideAction::Kill ? "kill" : "objective",
                        step->NpcName.empty() ? "-" : step->NpcName,
                        step->NpcId ? Trinity::StringFormat(" (entry {})", step->NpcId) : std::string(),
                        step->WorldX, step->WorldY, step->Floor);
            }

            for (std::pair<ObjectGuid const, std::string> const& tip : run.MemberTips)
            {
                Player* const member = ObjectAccessor::FindConnectedPlayer(tip.first);
                line.Tips.push_back(Trinity::StringFormat("{} {}", member ? member->GetName() : tip.first.ToString(), tip.second));
            }

            status.push_back(std::move(line));
        }
    }

    std::sort(status.begin(), status.end(), [](RunStatus const& a, RunStatus const& b) { return a.Group < b.Group; });

    return status;
}

bool BotDungeonMgr::ChainBegin(Player* bot, Run& run, std::vector<ObjectGuid>& pack, uint32 now)
{
    if (run.ChainGathering)
        return false;

    uint32 chain = 0;
    std::vector<uint64> spawns;
    {
        std::lock_guard<std::recursive_mutex> navLock(_navMutex);
        auto const of = _pullChainOf.find(run.MapId);
        if (of == _pullChainOf.end())
            return false;
        for (ObjectGuid const& guid : pack)
            if (Creature const* const member = ObjectAccessor::GetCreature(*bot, guid))
                if (auto const it = of->second.find(member->GetSpawnId()); it != of->second.end() && !run.ChainsDone.count(it->second))
                {
                    chain = it->second;
                    break;
                }
        if (!chain)
            return false;
        spawns = _pullChains[run.MapId][chain];
    }
    run.ChainsDone.insert(chain);

    uint32 added = 0;
    uint32 living = 0;
    Map* const map = bot->GetMap();
    run.ChainOrder.clear();
    for (uint64 const spawn : spawns)
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* const creature = it->second;
            if (!creature || !creature->IsAlive() || !IsFightableHostile(bot, creature) || BotAI::HoldsUnreachable(bot, creature->GetGUID()))
                continue;
            ++living;
            run.ChainOrder.push_back(creature->GetGUID());
            if (std::find(pack.begin(), pack.end(), creature->GetGUID()) != pack.end())
                continue;
            pack.push_back(creature->GetGUID());
            ++added;
        }
    }

    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", added ? "begin" : "nothing_to_gather").UInt("chain", chain)
        .UInt("spawns", spawns.size()).UInt("living", living).UInt("added", added).UInt("pack", pack.size())
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
    if (!added)
        return false;

    run.ChainId = chain;
    run.ChainGathering = true;
    run.ChainFighting = false;
    run.ChainStartMs = now ? now : 1;
    run.ChainStopX = bot->GetPositionX();
    run.ChainStopY = bot->GetPositionY();
    run.ChainStopZ = bot->GetPositionZ();
    run.ChainTarget = ObjectGuid::Empty;
    run.ChainTargetSinceMs = 0;
    run.ChainSkipped.clear();
    run.ChainTrail.clear();
    run.ChainWait.Relocate(run.ChainStopX, run.ChainStopY, run.ChainStopZ);
    run.ChainWaitIdx = 0;
    run.ChainWaitMs = 0;
    return true;
}

bool BotDungeonMgr::ChainPointClear(Player* bot, Run const& run, float x, float y, float z) const
{
    Group* const group = bot->GetGroup();
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group))
            continue;
        if (creature->GetExactDist2d(x, y) <= AggroRadius(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN)
            return false;
    }
    Creature* nearest = nullptr;
    float margin = 0.0f;
    return ClearOfUnengaged(bot, run, x, y, z, nearest, margin);
}

void BotDungeonMgr::ChainTrailStep(Player* bot, Run& run, uint32 now)
{
    if (run.ChainTrail.empty())
    {
        run.ChainTrail.emplace_back(run.ChainStopX, run.ChainStopY, run.ChainStopZ);
        run.ChainWait = run.ChainTrail.front();
        run.ChainWaitIdx = 0;
        run.ChainWaitMs = 0;
    }
    if (bot->GetExactDist2d(run.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());

    if (run.ChainWaitMs && getMSTimeDiff(run.ChainWaitMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    run.ChainWaitMs = now ? now : 1;
    for (size_t i = run.ChainTrail.size(); i-- > run.ChainWaitIdx + 1;)
    {
        Position const& point = run.ChainTrail[i];
        if (bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD)
            continue;
        if (!ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()))
            continue;
        run.ChainWait = point;
        run.ChainWaitIdx = uint32(i);
        break;
    }
}

void BotDungeonMgr::ChainGatherStep(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (getMSTimeDiff(run.ChainStartMs, now) >= BOT_DUNGEON_CHAIN_GATHER_MS)
    {
        ChainEnd(bot, run, now, "timeout");
        return;
    }
    ChainTrailStep(bot, run, now);

    Group* const group = bot->GetGroup();
    bool const low = bot->GetHealthPct() < BOT_DUNGEON_CHAIN_TANK_HP_PCT;

    // The chain creature not fighting the party yet that comes first in the chain's order, then the nearest such creature
    // of the committed pack outside the chain; none once the tank's health runs low.
    Creature* next = nullptr;
    auto const waiting = [&](ObjectGuid const& guid) -> Creature*
    {
        if (run.ChainSkipped.count(guid) || std::find(run.Pack.begin(), run.Pack.end(), guid) == run.Pack.end())
            return nullptr;
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group) || BotAI::HoldsUnreachable(bot, guid))
            return nullptr;
        return creature;
    };
    if (!low)
    {
        for (ObjectGuid const& guid : run.ChainOrder)
            if ((next = waiting(guid)))
                break;
        float best = 0.0f;
        if (!next)
            for (ObjectGuid const& guid : run.Pack)
            {
                Creature* const creature = waiting(guid);
                if (!creature)
                    continue;
                float const d = bot->GetExactDist(creature);
                if (!next || d < best)
                {
                    next = creature;
                    best = d;
                }
            }
    }

    MotionMaster* const motion = bot->GetMotionMaster();
    if (next)
    {
        if (run.ChainTarget != next->GetGUID())
        {
            run.ChainTarget = next->GetGUID();
            run.ChainTargetSinceMs = now ? now : 1;
            auto const at = std::find(run.ChainOrder.begin(), run.ChainOrder.end(), next->GetGUID());
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "target").UInt("chain", run.ChainId)
                .UInt("entry", next->GetEntry()).Str("name", next->GetName()).UInt("spawn_id", uint32(next->GetSpawnId()))
                .Int("order", at == run.ChainOrder.end() ? -1 : int64(at - run.ChainOrder.begin()))
                .Real("distance", bot->GetExactDist(next)).Real("seconds", getMSTimeDiff(run.ChainStartMs, now) / 1000.0).Emit();
        }
        else if (getMSTimeDiff(run.ChainTargetSinceMs, now) >= BOT_DUNGEON_CHAIN_TARGET_MS)
        {
            run.ChainSkipped.insert(next->GetGUID());
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "skip").UInt("chain", run.ChainId)
                .UInt("entry", next->GetEntry()).Str("name", next->GetName()).UInt("spawn_id", uint32(next->GetSpawnId()))
                .Real("distance", bot->GetExactDist(next)).Emit();
            run.ChainTarget = ObjectGuid::Empty;
            return;
        }

        // The tank walks into it: its auto attack and the rotation's opener on the victim draw it, and its pack with it.
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        if (bot->GetVictim() != next)
            bot->Attack(next, true);
        if (movementOverridden)
            return;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_gather") && BotAI::UsePullWalkAbility(bot, next))
            return;
        bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
        AbstractFollower* const chase = chasing ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) : nullptr;
        if (chase && chase->GetTarget() == next)
            return;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_gather"))
            motion->MoveChase(next);
        return;
    }

    // Everything of the chain is on the tank (or skipped): the gather ends and the party engages, the tank's hold spot
    // rules (`TankHoldsSpotLocked`) taking it from where it stands.
    ChainEnd(bot, run, now, low ? "tank_health" : "gathered");
}

void BotDungeonMgr::ChainEnd(Player* bot, Run& run, uint32 now, char const* reason)
{
    run.ChainGathering = false;
    run.ChainFighting = !run.Wipe && !run.Ending && bot->IsAlive();
    Group* const group = bot->GetGroup();

    // The pack is what the party fights now: the chain creatures that never joined leave it (a later pull takes them)
    // and every creature fighting a member joins it.
    std::vector<ObjectGuid> kept;
    uint32 dropped = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (creature && creature->IsAlive() && !FightsParty(creature, group))
        {
            run.PackAlive.erase(guid);
            run.PackHealth.erase(guid);
            ++dropped;
            continue;
        }
        kept.push_back(guid);
    }
    uint32 joined = 0;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || creature->IsControlledByPlayer() || !creature->IsAlive()
                    || std::find(kept.begin(), kept.end(), creature->GetGUID()) != kept.end())
                    continue;
                kept.push_back(creature->GetGUID());
                run.PackAlive[creature->GetGUID()] = true;
                run.PackHealth[creature->GetGUID()] = creature->GetHealth();
                ++joined;
            }
        }
    run.Pack = std::move(kept);
    uint32 alive = 0;
    for (auto const& [guid, a] : run.PackAlive)
        alive += a ? 1 : 0;

    // The hold spot's give-up is judged from here, where the gathered pull first fights the whole party.
    run.HoldOpenedMs = 0;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", reason).UInt("chain", run.ChainId).UInt("pull_n", run.Pulls)
        .Real("seconds", run.ChainStartMs ? getMSTimeDiff(run.ChainStartMs, now) / 1000.0 : 0.0).UInt("pack", run.Pack.size())
        .UInt("alive", alive).UInt("dropped", dropped).UInt("joined", joined).UInt("skipped", run.ChainSkipped.size())
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("stop_yd", bot->GetExactDist2d(run.ChainStopX, run.ChainStopY))
        .Real("wait_yd", run.ChainTrail.empty() ? -1.0f : bot->GetExactDist2d(run.ChainWait)).UInt("trail", uint32(run.ChainTrail.size()))
        .UInt("wait_idx", run.ChainWaitIdx).Emit();
    run.ChainTarget = ObjectGuid::Empty;
    run.ChainSkipped.clear();
    run.ChainOrder.clear();
    run.ChainTrail.clear();
    run.ChainWaitIdx = 0;
    run.ChainWaitMs = 0;
}

bool BotDungeonMgr::ChainPullFocus(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    return (run.ChainGathering || run.ChainFighting) && run.Tank != bot->GetGUID() && !run.Wipe && !run.Ending && !run.Pack.empty();
}

bool BotDungeonMgr::ChainGatherOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run& run = *entry;
    if (!run.ChainGathering || run.Tank == bot->GetGUID() || run.Wipe || run.Ending || run.Pack.empty()
        || getMSTimeDiff(run.ChainStartMs, getMSTime()) > BOT_DUNGEON_CHAIN_GATHER_MS + 5000)
        return false;

    MotionMaster* const motion = bot->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    // Until the tank's trail has its first point the wait point is the stop point.
    Position const wait = run.ChainTrail.empty() ? Position(run.ChainStopX, run.ChainStopY, run.ChainStopZ) : run.ChainWait;
    if (bot->GetExactDist2d(wait) > BOT_DUNGEON_CHAIN_MEMBER_YD)
    {
        // The member walks up the tank's trail, a step at a time from the trail point nearest it, so its walk stays on
        // ground the tank has cleared.
        Position step = wait;
        if (!run.ChainTrail.empty())
        {
            uint32 const last = std::min<uint32>(run.ChainWaitIdx, uint32(run.ChainTrail.size() - 1));
            uint32 nearest = 0;
            float best = std::numeric_limits<float>::max();
            for (uint32 i = 0; i <= last; ++i)
                if (float const d = bot->GetExactDist2d(run.ChainTrail[i]); d < best)
                {
                    best = d;
                    nearest = i;
                }
            uint32 k = nearest;
            while (k < last && bot->GetExactDist2d(run.ChainTrail[k]) < BOT_DUNGEON_CHAIN_WALK_STEP_YD)
                ++k;
            step = run.ChainTrail[k];
        }
        if ((active != POINT_MOTION_TYPE || !bot->isMoving()) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait"))
            motion->MovePoint(0, step.GetPositionX(), step.GetPositionY(), step.GetPositionZ(), true);
    }
    else if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait_idle"))
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
    }
    return true;
}
