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

#ifndef TRINITYCORE_BOT_PULLER_ORDERS_H
#define TRINITYCORE_BOT_PULLER_ORDERS_H

#include "BotDungeonRoute.h"
#include "BotOrderBoard.h"
#include "BotPullDensity.h"
#include "BotPullerRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace BotCorridorRules { struct Corridor; }

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;
class Unit;
struct BotGuideStep;
struct BotDungeonRun;

/// The puller lane of the instance's order board: which pack the party pulls next, and when. It decides on the puller's own
/// tick, with the controller held, for every dungeon and raid run, with or without a pull route.
///
/// In order: a creature already fighting the party while it fights at its cap; the run's route pull; what stands on the
/// guide walk's way; the room of the step's boss; the step's own target; the nearest pack in reach. The density gate
/// (`BotPullDensity`) refuses a candidate, the lane's holds wait for a refusal that ends by itself, and the commit asks the
/// party, shelter, patrol and pre-pull lanes before the pull is on. The pull is one order to the puller
/// (`BotOrder::PullFields`), open until its pack is cleared or let go; how the puller walks to it is `BotPullApproachOrders`'.
///
/// The committed pack (`Run::Pack`, `Run::Pull`) and the resolved route (`Run::PullRoute`) are the run's, as every lane reads
/// them; the pick's own state is `Party`.
class TC_GAME_API BotPullerOrders
{
public:
    using Run = BotDungeonRun;
    using PullDensity = BotPullDensity;

    /// One run's pick; it moves with its run to another instance's controller and ends with it.
    struct Party
    {
        /// The pull candidates passed over since the last `Group.pull.pull` row, per reason (the per-tick
        /// `passes over` refusals write no row of their own; their counts go on the next pull row).
        mutable std::map<std::string, uint32> PullRefused;
        /// The patrols and wanderers `PatrolGate` refused to pull first, so each refusal is written once per run.
        std::set<ObjectGuid> PatrolFirstRefused;   // bot-state: owner Party
        /// The patrol the pull waits on (`PatrolGate` case a), since when, its last evaluation, and the
        /// roamers whose wait ended (away or gave up) for the pull about to commit; cleared when a pull commits.
        ObjectGuid PatrolWaitRoamer;
        uint32 PatrolWaitSinceMs = 0;
        uint32 PatrolWaitEvalMs = 0;
        uint32 PatrolWaitTotalSinceMs = 0;
        std::set<ObjectGuid> PatrolWaitDone;   // bot-state: owner Party
        std::set<ObjectGuid> PatrolInPack;   // bot-state: owner Party
        /// The head the current pick chose for a ranged pull, and the creatures a ranged pull was tried on (each once).
        ObjectGuid RangedPullTarget;
        std::set<ObjectGuid> RangedPullDone;   // bot-state: owner Party
        /// The ranged pull's sight point: a creature out of the puller's sight below its floor is taunted from a point on
        /// the puller's floor that sees it (`PickRangedPullPoint`); the tank walks there first (`RangedPullWalking`).
        ObjectGuid RangedPullPointTarget;
        float RangedPullX = 0.0f;
        float RangedPullY = 0.0f;
        float RangedPullZ = 0.0f;
        bool RangedPullWalking = false;
        uint32 RangedPullTryMs = 0;
        std::set<std::pair<ObjectGuid, std::string>> RangedPullRefusedLogged;   // bot-state: owner Party
        /// Creatures of walk-clear packs given up on during the
        /// current guide step; `PickNextPack(onTheWay)` passes over them.
        std::set<ObjectGuid> PullSkip;   // bot-state: owner Party
        uint32 SkipOrder = UINT32_MAX;     // the guide order `PullSkip` belongs to
        /// Boss-room creatures `PickBossRoomTrash` found out of the puller's reach and named.
        std::set<ObjectGuid> BossRoomUnreachable;   // bot-state: owner Party
        /// Per waypoint path id, whether every node of the path was reached from the puller
        /// (`PatrolReachable`), when that was asked and where the puller stood.
        struct PatrolReachEntry
        {
            uint32 Ms = 0;
            float X = 0.0f;
            float Y = 0.0f;
            float Z = 0.0f;
            bool Reached = false;
        };
        std::map<uint32, PatrolReachEntry> PatrolReachCache;
        /// Per pull head, the last answer of `PickNextPack`'s path test (`PullPointReach`): where the puller and the
        /// head stood, the reach it was asked with, the answer and the path's points. Reused for
        /// `BOT_DUNGEON_HEAD_REACH_MS` while the puller has not moved and the head has moved at most a walk's distance.
        struct HeadReachEntry
        {
            uint32 Ms = 0;
            float BotX = 0.0f;
            float BotY = 0.0f;
            float BotZ = 0.0f;
            float HeadX = 0.0f;
            float HeadY = 0.0f;
            float HeadZ = 0.0f;
            float ReachYards = 0.0f;
            uint8 Reach = 0;
            std::vector<float> Points;   // x, y, z per point
        };
        std::map<ObjectGuid, HeadReachEntry> HeadReachCache;   // bot-state: owner Party
        /// The pull row's `linked` (the one-hop group over the head's pool, MaxPackSize ignored) and
        /// `linked_puller_pool` (the same rule over the puller-limited candidates).
        uint32 PackLinked = 0;
        uint32 PackLinkedPuller = 0;
        std::set<ObjectGuid> EngagedSeen;   // the creatures that have attacked a member in the current fight (Group.pull.engaged); bot-state: owner Party
        /// The creatures in combat with a bot of the party that do not answer and that no member has as its victim, since when, and the last look.
        std::map<ObjectGuid, uint32> FlaggedMs;   // bot-state: owner Party
        uint32 FlaggedLookMs = 0;
        uint32 NoPackLogMs = 0;
        /// The engaged hold: when the run began holding its walk and
        /// its next pull because creatures were still fighting the party and none
        /// of them was one the puller could open on, and whether its bound
        /// (`Bot.Dungeon.PullTimeoutSeconds`) has been spent and said.
        BotPullerRules::HoldClock EngagedHold;
        /// The boss-room hold (`PickBossRoomTrash` refused by the density gate): since when, and whether its bound ran out.
        BotPullerRules::HoldClock BossRoomHold;
        /// The guide order whose boss pull `LogBossPullTrash` has written (UINT32_MAX: none).
        uint32 BossPullTrashOrder = UINT32_MAX;
    };

    /// The lane's state on a controller, by the run's group.
    struct State
    {
        std::map<ObjectGuid, Party> Parties;   // bot-state: owner State
    };

    /// End the party's combat with the creatures it only flagged for a fight and strikes at no more (`BotAssistRules::EndsFlagged`): a pull let
    /// go on the way to its pack leaves such ones. Each is a creature of its pack again, for the route, the forces count and the next pull.
    /// One `Group.pull.flag_ended` row a creature.
    static void EndFlagged(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now);

    /// Whether \a puller is on its way to a creature of its pull that does not fight yet: the pull is opened and nothing else leads the puller.
    static bool Opens(Player const* puller, Run const& run);
    /// A pull given up on the way to its pack is given up as a whole: the puller drops its attack on the creature it did not draw and its walk
    /// there, so nothing keeps the combat it flagged (`EndFlagged`).
    static void DropOpening(Player* puller, Run const& run);

    /// The puller's tick: keep it on a live pack member, or pick the next pack
    /// and open on it once the party is gathered. Returns true when this tick
    /// *left the run* (the human leash's own end): the caller
    /// must not touch \a run again - a member's next tick may close it.
    static bool UpdatePuller(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden);

    /// The nearest creature of the instance the party can fight: alive,
    /// attackable for `bot`, not a critter/totem/non-combat pet, within
    /// \a range of the run's search point, the head of a cluster whose
    /// *un-engaged* density the gate allows, and one the pathfinder reaches.
    /// The cluster's living members - the nearest `Bot.Dungeon.MaxPackSize` of
    /// them - are returned in \a outPack.
    ///
    /// \a onTheWay is the guided walk's own question (`Bot.Dungeon.WalkClearRange`):
    /// the search point is the puller itself (never the human - it is the puller
    /// that walks into what stands on the way), and only a creature in the
    /// puller's line of sight counts, the pack's members included - a creature
    /// behind a cell wall is not on the way and would not aggro on the walk.
    /// \a densityRefused, when given, is raised once per candidate the density
    /// gate refused on the puller's health or on the creatures already fighting
    /// the party (not on `max_nearby`, which does not end by itself), so the
    /// caller can tell "nothing on the way" from "wait, then pull". A null return with `IsCrossing(bot)` true means a
    /// navigation-link hop took the tick.
    ///
    /// A candidate counts as reachable only when the path ends within
    /// reach of it (a partial path that stops short of a creature on a wall is
    /// not), and when the path passes another un-engaged group's aggro radius
    /// before it reaches the candidate's, that group is the pull instead. With
    /// \a engagedOnly only the creatures already fighting the party are candidates.
    static Creature* PickNextPack(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, float range, bool onTheWay = false, uint32* densityRefused = nullptr,
        bool engagedOnly = false, std::vector<uint64> const* onlySpawns = nullptr);

    /// The pull route \a run follows now: the map's route of the run's difficulty (Mythic Keystone while the
    /// challenge mode exists), re-resolved when that difficulty changes; null when the map has none.
    static BotDungeonRoute::Route const* RunRoute(Player* bot, Run& run);

    /// Whether the run walks past \a creature: it has a route and the creature is a spawn off it, no encounter boss and
    /// not fighting the party. Named once per creature (`Group.pull.route_skip`).
    static bool RouteWalksPast(Player* bot, Run& run, Creature* creature);

    /// The next pack of the run's route: the first pending route pull (its guide kill reached, a spawn alive) with a
    /// living creature within `BOT_DUNGEON_ROUTE_RANGE_YD` that `PickNextPack` accepts as a head, its pack limited to
    /// the route. \a densityRefused counts the density gate's refusals (the caller holds instead of walking on).
    /// The route pulls the puller may pull now (indexes into \a route.Pulls, in route order, `Run::PullState::OverlapPull`
    /// first) and the \a creatures of each it may still pull. \a waiting: only creatures out of combat count, so a pull the party
    /// already fights whole is none of them and takes no place among the pulls looked at.
    static std::vector<std::size_t> PendingRoutePulls(BotInstanceController& controller, Player* bot, Run& run, BotDungeonRoute::Route const& route,
        std::vector<std::vector<Creature*>>& creatures, bool waiting = false);

    /// Whether \a creature stands so near an encounter boss that is not fighting (within the boss's aggro distance of the
    /// puller plus `BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD`) that a melee approach to it would pull the boss.
    static bool NearUnengagedBoss(Player* bot, Creature* creature);
    /// `NearUnengagedBoss` asked against \a bosses: every encounter boss alive and not fighting whose cell lies within
    /// `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE` (plus the reaches) of \a creature, gathered once for many candidates. The
    /// per-boss tests are `NearUnengagedBoss`'s own (the creature's phase, distance, attackability, height, aggro).
    static bool NearUnengagedBossAmong(Player* bot, Creature* creature, std::vector<Creature*> const& bosses);

    /// The committed pack's liveness, its clear and the loot window after it (`BotInstanceController::UpdateBot`, once per world tick).
    static void UpdateCommitted(BotInstanceController& controller, Player* bot, Run& run, uint32 now);
    /// The controller's tick: cancels the pull orders of runs that are gone or let their pack go, and drops the closed ones.
    static void Plan(BotInstanceController& controller, InstanceMap* map);
    /// After a wipe: the pick starts afresh. What a wipe does not change stays: the creatures given up on in this guide step
    /// and those out of the puller's reach.
    static void NoteResume(BotInstanceController& controller, Run const& run);
    /// Whether the run of \a bot does not pull \a creature now: given up on in this guide step, or its ranged pull was tried.
    static bool PassesOver(Player* bot, ObjectGuid creature);

    /// Lets the committed pack go and closes its order.
    static void LetGo(BotInstanceController& controller, Run& run, BotOrder::OrderState state, BotOrder::Reason why, uint32 now);

    /// The state of the instance boss a kill order ends with: its linked encounter's, or the one the instance script
    /// maps its creature to; TO_BE_DECIDED when neither.
    static uint32 KillStepBossState(Player* bot, Run const& run, BotGuideStep const& step);

    /// The pack's own book: the "cleared the pack, moving to the next" line and
    /// the loot window that then ends the pack - plus the run's *kill book*
    ///, which is credited whatever pack is open.
    static void UpdatePack(Player* bot, Run& run, uint32 now);
    /// Sets `Run::GatherMax` on the run of \a group (world thread). False without such a run.
    static bool SetGatherMax(ObjectGuid group, uint32 maxCreatures);
    /// Sets `Run::CarryAllowed` on the run of \a group and reads its route again (world thread; before the run's first pull).
    /// False without such a run.
    static bool SetCarry(ObjectGuid group, bool allowed);
    /// Stop the puller's own walk where it stands. `WalkToGuideStep` re-issues its
    /// point motion every tick, so a hold that only skips the *next* call would
    /// still let the one in flight finish - and "the party stays at the landing
    /// point" and "not move anymore until the player comes
    /// closer" are both about the walk already running. Never while the
    /// puller is fighting (a fight in progress is never abandoned) and never while
    /// this tick's movement belongs to someone else (a hazard escape).
    static void HoldAnchor(Player* bot, bool movementOverridden);
    /// Notes a run announcement ("Table", "Waiting", "Pull", "Wipe") with the instance controller, whose leader posts it
    /// through the chat view (same limits, human gate and `Group.controller.chat` row as an order line).
    static void Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest = false);
    /// The creature the run of \a member is heading for out of combat - the head of the pack it picked, alive
    /// and not fighting - for the follow stop's sight test; nullptr when none is known (no run, no pack, a fight on).
    static Creature* FollowNextTarget(Player* member);
    /// Open on \a target the way the assist does (dismount, attack, take
    /// combat), and walk to it while it is out of melee range.
    static void OpenOn(Player* bot, Unit* target, bool movementOverridden);
    /// (Re)load `characters.bot_dungeon_route_pull`: the pull routes by map and difficulty.
    static void LoadRoutes(bool reload = false);
    /// (Re)load `characters.bot_dungeon_corridor` and `bot_dungeon_avoid`.
    static void LoadCorridors(bool reload = false);
    /// The corridor of a route, null when it has none.
    static std::shared_ptr<BotCorridorRules::Corridor const> CorridorOf(uint32 mapId, uint32 route);
    /// The pull route of id \a route of \a mapId at \a difficulty (null: none).
    static std::shared_ptr<BotDungeonRoute::Route const> RouteOf(uint32 mapId, uint32 difficulty, uint32 route);
    /// The spawn ids of every pull of that route that precedes the guide kill \a bossEntry.
    static std::vector<uint64> RoutePullSpawnsOfBoss(uint32 mapId, uint32 difficulty, uint32 route, uint32 bossEntry);

private:
    /// Whether any member of the run's party is fighting a member of its pack.
    static bool PartyFightingPack(Player* bot, Run& run);
    /// The nearest still-living member of the current pack to \a bot.
    static Creature* NearestAlivePackMember(Player* bot, Run& run);
    /// One `Group.pull.add` row per creature fighting the party that is not in the committed pack.
    static void NoteAdds(Player* bot, Run& run, PullDensity const& live);
    struct PullPick;
    /// The boss the party's fight waits for (`Run::PullState::OverlapBoss`): picked where it stands, however far the guide's walk to it is.
    /// False, with what holds it in `OverlapHeld`, when the puller cannot open on it now.
    static bool PickOverlapBoss(BotInstanceController& controller, Player* bot, BotDungeonRun& run, PullPick& pick);
    /// One pull decision of `UpdatePuller`: the density measured for it, and the target, pack and picker the pick chose.
    struct PullPick
    {
        PullDensity Density;
        std::vector<ObjectGuid> Pack;
        Creature* Target = nullptr;
        /// Which pull path chose `Target` (the pull row's `picker`).
        BotPullerRules::Picker Picker = BotPullerRules::Picker::None;
    };

    static Party& PartyOf(BotInstanceController& controller, Run const& run);
    static void CloseOrder(BotInstanceController& controller, ObjectGuid party, BotOrder::OrderState state, BotOrder::Reason why, uint32 now);

    /// Stops the puller's walk for a target it picked, but not its walk on to a shelter: the commit decides that one each tick.
    static void AnchorForPick(Player* tank, bool movementOverridden);

    /// The tick's bookkeeping before any pull decision: the chain end, the dead or wiped puller (false: the tick
    /// ends), the engaged rows, the boss-pull trash row, the next boss for the cooldown reserve and the tank's trail.
    static bool PullerPrelude(BotInstanceController& controller, Player* bot, Run& run, uint32 now);

    /// A pack in hand: the close-in watchdog, the gather of a chained pull and the re-open on the pack.
    static bool PullerFightPack(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden);

    /// The holds before a pick: conjured objects, entry quests, the healers' ready line, the shelter and the
    /// pre-pull of a boss the guide walks into (true: the tick ends).
    static bool PullerPrePickHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden);

    /// The pick's throttled "held" row.
    static void EmitPullHeld(BotInstanceController& controller, Player* bot, Run& run, uint32 now, PullDensity const& density, char const* why, char const* heldBy,
        float range);

    /// The boss-room hold of a boss pull, bounded by `Bot.Dungeon.PullTimeoutSeconds` (true: the pull waits).
    static bool BossRoomHolds(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullDensity const& density);

    /// The pick: the engaged pull, the guided walk (`PullerGuideWalk`), the proximity finder and the route fallback.
    static std::optional<bool> PullerPick(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);

    /// The guided run's next step and target from the compiled dungeon guide.
    static std::optional<bool> PullerGuideWalk(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);

    /// The commit: the party hold, the shelter and patrol gates, the pre-pull, then the pack, its row and the open.
    static bool PullerCommit(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);

    /// Measure the run's live engagement (the gate above) - once per pull
    /// decision, not once per candidate: the counts the gate reads are the same
    /// for every candidate of one tick.
    static PullDensity MeasurePullDensity(Player* bot, Run const& run);

    /// The gate's own line, shared by both pull paths so `passes over` remains
    /// the one counter a run's log is read with: the candidate, its entry, and
    /// the gate's reason.
    static void LogPullRefusal(Player* bot, Creature const* creature, std::string const& why);

    /// A creature that walks a waypoint path (its own, or its formation leader's) counts as reachable only
    /// when the puller's path reaches every node of that path: the pull opens combat at any distance the tick it picks,
    /// so a reach test of where a patrol stands at that instant says nothing about where it walks next. True for a
    /// creature that walks no path. The verdict is kept per path id in `Party::PatrolReachCache`.
    static bool PatrolReachable(BotInstanceController& controller, Player* bot, Run& run, Creature* creature);

    /// Before the pull commits on \a target, a patrol (its waypoint path) or a wanderer (its wander area) that
    /// reaches the planned fight (the tank's spot with `BOT_DUNGEON_PARTY_SPREAD_YD`, or the head) and is un-engaged and
    /// not in \a pack: (b) pulled alone first (`Group.pull.patrol_first`; \a target and \a pack become it and its
    /// formation) when its `LinkedPack` is only its formation, no other un-engaged creature's aggro or assist radius
    /// covers it, the tank's spot or the tank's walk to it, and the tank reaches it; else (a) the pull waits
    /// (`Group.pull.patrol_wait` begin, then end `away` / `gave_up`) until the patrol walks away out of reach with an
    /// estimated walk back of at least `BOT_DUNGEON_PATROL_WAIT_RETURN_MS` plus `..._PER_MEMBER_MS` per pack member,
    /// at most `BOT_DUNGEON_PATROL_WAIT_MAX_MS`. On a keystone clock one the party lives through beside the pack is not waited for (`fits`). A wanderer (no path to walk away along) that cannot be pulled alone
    /// is added to \a pack (`patrol_wait result=in_pack`). False = hold this tick (the caller anchors the tank).
    static bool PatrolGate(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density, Creature*& target, std::vector<ObjectGuid>& pack,
        char const* picker, uint32 now);

    /// The pack members the pull commits to that the puller cannot reach (`PickNextPack`'s reach test, and
    /// `PatrolReachable`) are left out of \a pack, each counted on the pull row as `refused.member_unreachable`, so
    /// the re-open never opens on one. \a head and the creatures in \a engaged (already fighting the party) are kept.
    static void DropUnreachableMembers(BotInstanceController& controller, Player* bot, Run& run, Creature* head, std::vector<ObjectGuid>& pack,
        std::set<ObjectGuid> const& engaged);

    /// Fill \a outPack with the fightable creatures within
    /// `Bot.Dungeon.PackRadius` of \a anchor, capped by `Bot.Dungeon.MaxPackSize`
    /// (the same cluster rule `PickNextPack` applies). The cap *bounds the pack*
    /// - the nearest `MaxPackSize` creatures of the cluster, the anchor among
    /// them - instead of refusing the pull (the room skip is
    /// the gate's business). False when \a anchor is not fightable at all.
    static bool CollectPackAround(Player* bot, Creature* anchor, std::vector<ObjectGuid>& outPack);


    /// Whether the puller can pull \a creature to where it stands with its class taunt instead of walking to it: it
    /// knows a taunt, the creature is within the taunt's range and in its line of sight, and no ranged pull was tried on
    /// it yet.
    static bool RangedPullable(BotInstanceController& controller, Player* bot, Run& run, Creature const* creature, bool fromPoint = false);

    /// The ranged pull's taunt on \a target from where \a bot stands (log line and `Group.pull.ranged_pull` row); true
    /// when the cast went off.
    static bool RangedPullTaunt(Player* bot, Run& run, Unit* target);

    /// A ranged pull whose taunt failed: logged (`ranged pull given up (<why>)`) and the pack given up on the next tick.
    static void RangedPullGiveUp(Player* bot, Run& run, Unit* target, char const* why);

    /// The ranged pull's walk to its sight point: the taunt once the tank stands on it or sees the target in range.
    static void RangedPullWalkStep(BotInstanceController& controller, Player* bot, Run& run);

    /// The ranged pull's sight point for \a tank against \a target: a dry point on the tank's own floor within the
    /// taunt's \a range of the target, from which the tank's eye and the target see each other, clear of every
    /// un-engaged aggro radius and of every un-engaged encounter boss's aggro radius plus
    /// `BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD`, reached on the navmesh along such points. False when none.
    static bool PickRangedPullPoint(Player* tank, Run const& run, Creature* target, float range, float& x, float& y, float& z,
        uint32& tested);

    /// The first boss-room creature (`PickGuideTarget`'s rule) the puller reaches, with its pack in \a outPack;
    /// nullptr when none is left. \a refused is set when the density gate refused one.
    /// One `boss pull: trash alive` line per fightable non-boss creature alive within `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE`
    /// of (\a x, \a y) and `BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT` of \a z as the guide order's encounter goes in progress,
    /// and one summary line; written once per order.
    static void LogBossPullTrash(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, float x, float y, float z);

    static Creature* PickBossRoomTrash(BotInstanceController& controller, Player* bot, Run& run, Creature* boss, std::vector<ObjectGuid> const& bossPack,
        PullDensity const& density, std::vector<ObjectGuid>& outPack, bool& refused);

    /// The guided walk's boss-room pick: when \a step kills an encounter boss that stands out of combat within
    /// `Bot.Dungeon.BossRoomClearRange` plus `Bot.Dungeon.WalkClearRange` of the puller, its room's first creature
    /// (`PickBossRoomTrash`) with its pack, before the walk reaches the step's point. nullptr when there is none.
    static Creature* PickBossRoomTrashAhead(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, bool& refused);

    /// The pack of the step's own target: the nearest living creature of the
    /// entry the step names, plus the cluster around it. Returns nullptr when the
    /// step names no entry, none is in range, or the density gate
    /// refuses it as too dense - the caller then falls back to
    /// `PickNextPack`, so a guide step never stops the run dead.
    ///
    /// A boss head is pulled only once its room is clear: a fightable un-engaged creature within
    /// `Bot.Dungeon.BossRoomClearRange` of the boss or of another living boss of its encounter, within `BOT_DUNGEON_PATH_AGGRO_HEIGHT` of its height and in its
    /// line of sight, that is no encounter boss and no guide kill target, is returned instead with its pack (\a bossRoom set).
    /// When the density gate refuses that pack, the boss is returned with \a bossRoomHold set: the caller holds it for at
    /// most `Bot.Dungeon.PullTimeoutSeconds`, then pulls it.
    static Creature* PickGuideTarget(BotInstanceController& controller, Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, bool* bossRoom = nullptr, bool* bossRoomHold = nullptr);

    static Creature* PickRoutePull(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density, std::vector<ObjectGuid>& outPack,
        uint32& densityRefused);
};

// The state under a name a header declares without this one.
struct BotPullerState : BotPullerOrders::State { };

#endif // TRINITYCORE_BOT_PULLER_ORDERS_H
