/*
 * Player bots (local/out-of-tree): the target layer.
 *
 * The one owner of what an open-world questing bot attacks. Each quest-controller tick the layer
 * classifies the bot's SITUATION (travelling, objective_area, grinding), resolves the TARGET BLOCK the
 * bot's strategy maps that situation to (`characters.bot_target_strategies`, compiled from
 * `contrib/bots/rotations/`), and plays it: a first-match list of DSL rules whose verbs are `engage`,
 * `rest` and `noop`. A block that matches nothing YIELDS - the guide step then walks, waits or
 * interacts as it always did. The quest controller only supplies hints (the step's objective
 * entries, its hunt point, the grind area) and executes the decision; the rotation's own
 * self-defence stands down while the layer runs, so a victim has exactly one owner.
 *
 * The candidate sets a block ranks (`attackers`, `party_fights`, `in_the_way`, `objectives`) and
 * their element facts (`distance`, `pack`, ...) are built here, per decision, by the
 * `TargetSource` the DSL evaluator reads. The layer also keeps the fight's damage samples the
 * retreat projects from (time to die against time to kill).
 */
#ifndef BOT_TARGET_MGR_H
#define BOT_TARGET_MGR_H

#include "BotRotationDsl.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "G3D/Vector3.h"
#include <deque>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <vector>

class Creature;
class Player;
class Unit;

enum class BotSituation : uint8
{
    Travelling,
    ObjectiveArea,
    Grinding,
    GrabAndGo,      // a step that takes one thing and leaves
    Approach,       // the way in to an action point among hostiles (a click, a use, a vehicle)
    Count
};

char const* BotSituationName(BotSituation situation);

/// What the quest controller tells the layer about the bot's step: hints, never a target.
struct BotTargetHints
{
    uint32 Step = UINT32_MAX;               // the cursor these hints belong to
    uint32 Order = 0;                       // the step's guide step_order (events only)
    bool ObjectiveLeg = false;              // the step's action works an objective in the world
    std::vector<uint32> Entries;            // objective creatures (kill targets, item droppers)
    std::vector<ObjectGuid> EntryGuids;     // when set, only these creatures of Entries are objectives (a creature's guards)
    std::vector<uint32> StickyEntries;      // Zygor sticky kills on the way (`Bot.Questing.StickyKillRadius`)
    uint32 QuestId = 0;
    uint32 ItemId = 0;                      // an item objective's id (droppers), 0 for a kill
    bool HasPoint = false;                  // the hunt point: the guide's coordinate, else a spawn
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    bool PointTried = false;                // the guide's coordinate was resolved (once per step)
    bool SpawnTried = false;                // ... and, without one, the entries' nearest spawn
    uint32 StickyMs = 0;                    // when the sticky kill list was last collected
    std::map<uint32, std::vector<uint32>> RowEntries;   // a bound group's rows, each its own entries
    std::vector<uint32> Protected;          // creatures the step itself works on (use/cast/click/talk)
    ObjectGuid ItemFight;                   // the objective creature the step's item pulled: the bot's fight whoever it attacks
    bool HoldPosition = false;              // a scripted event or an escort holds the bot: answer attackers only
    std::vector<uint32> EventActors;        // a scripted event's actors in its act phase: fair game in another player's fight
    std::vector<uint32> GroupNpcs;          // every creature the step's group (its rows of one step_order) names
    std::vector<uint32> GroupKills;         // ... and the kill targets among them
    bool HasHeading = false;                // where the bot is walking (the approach corridor)
    float HeadingX = 0.0f;
    float HeadingY = 0.0f;
    bool Approach = false;                  // the step acts at its point (click/use/cast/ride): the lane planner owns the way in
    /// The step's alternative action points - the spellclick vehicles of an `|invehicle` leg, the spawns of a
    /// click step's gameobject around its point. Empty: the point (X, Y, Z) is the only one.
    struct ApproachTarget
    {
        ObjectGuid Guid;
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };
    std::vector<ApproachTarget> ApproachTargets;
    bool ApproachVehicle = false;           // ... they are vehicles (the bot boards one: run for it when caught short of it)
    uint32 ApproachTargetsMs = 0;           // when they were last collected
    bool HasExit = false;                   // the guide's next point (the lane's exit leg)
    float ExitX = 0.0f;
    float ExitY = 0.0f;
    bool GrabAndGo = false;                 // the step takes one thing (a click, a single drop or kill, a one-use)
    bool GrabChecked = false;               // ... worked out (once per step)
    bool Hunt = false;                      // the open-world hunt owns the pulls (BotQuestMgr::AdvanceHunt)
    ObjectGuid HuntTarget;                  // ... and the creature it stands ready to pull (empty: pull nothing yet)
    ObjectGuid HuntPrey;                    // ... and the one it walks to: the lane planner does not go around it
    bool Grinding = false;                  // a level grind owns the step
    float GrindX = 0.0f;
    float GrindY = 0.0f;
    float GrindRadius = 0.0f;
    uint64 EvAttemptId = 0;                 // the guide-step attempt and routed trip open now (event spans)
    uint64 EvTripId = 0;
};

/// The layer's per-bot memory, kept in the quest controller's state.
struct BotTargetState
{
    BotSituation Situation = BotSituation::Travelling;
    uint32 SituationSinceMs = 0;
    uint32 SituationStep = UINT32_MAX;
    float Score = 0.0f;
    uint32 LastRunMs = 0;                   // the rotation's self-defence stands down while recent

    ObjectGuid Target;                      // the creature the layer engaged
    uint32 TargetRule = 0;                  // the line of the rule that picked it
    std::string Block;                      // the block that is playing
    std::string LastDecision;               // for `.bots target`
    std::string LastDecisionKey;            // what changed decides whether it is logged
    bool LastDecisionYield = false;         // the last full decision yielded (the idle shortcut's test)
    uint32 Candidates[4] = { 0, 0, 0, 0 };  // in_the_way / objectives / party_fights / in_range sizes, last decision

    // The odometer of a stint in a fighting situation (objective_area, grinding) on one step -
    // the yards the bot walked and the layer's picks it killed, written as `Combat.target.area`.
    uint32 AreaSinceMs = 0;
    uint32 AreaStep = UINT32_MAX;
    BotSituation AreaSituation = BotSituation::Travelling;
    float AreaYards = 0.0f;
    uint32 AreaKills = 0;
    bool HasLastPos = false;
    uint32 LastPosMap = 0;
    float LastPosX = 0.0f;
    float LastPosY = 0.0f;

    // `caught` (travelling): since when the bot has stood still; 0 while it moves.
    uint32 StandingSinceMs = 0;
    // `caught` (travelling): the first moment each attacker was seen on the bot.
    std::map<ObjectGuid, uint32> AttackerSinceMs;   // bot-state: owner BotTargetState
    float TargetPickDistance = 0.0f;        // how far the pick stood when it was made (straight line, events only)
    uint32 TargetPickMs = 0;
    bool TargetIsObjective = false;
    uint32 LastFullDecisionMs = 0;

    // A creature the layer engaged that the bot neither hit nor closed on (its walk distance did not
    // shrink) is excluded until the step changes (Bot.Target.UnreachableMs). The tracker follows
    // the creature, not the decision - a yield keeps it; a new pick or the creature's death ends it.
    std::set<ObjectGuid> Excluded;   // bot-state: owner BotTargetState
    uint32 ExcludedStep = UINT32_MAX;
    ObjectGuid UnhitTarget;
    uint32 UnhitSinceMs = 0;
    float UnhitBestDistance = 0.0f;         // the best walk distance seen (negative: none measured yet)
    // A creature whose chase has no path to the bot evades before the tracker above runs out and is picked
    // again. The time it was the bot's attacker with no path adds up per creature across those fights, and
    // at Bot.Target.UnreachableMs the creature is excluded; standing in melee with a path, without a break, starts it over.
    struct NoPathEntry
    {
        uint32 NoPathMs = 0;                // the total as the bot's attacker with no path
        uint32 ClearMs = 0;                 // the unbroken time as the bot's attacker in melee with a path
    };
    std::map<ObjectGuid, NoPathEntry> NoPath;   // bot-state: owner BotTargetState
    ObjectGuid NoPathTickTarget;            // the creature the previous tick engaged
    uint32 NoPathTickMs = 0;
    // A creature the bot hits that is not fighting back and whose health does not fall below its lowest
    // seen for 10 s (it drops the fight and heals back, it is immune) is excluded with every
    // creature of its entry until the step changes - unless the entry is one of the step's objectives.
    std::set<uint32> ExcludedEntries;   // bot-state: owner BotTargetState
    uint64 UnharmedLowHealth = 0;
    uint32 UnharmedSinceMs = 0;

    // The navmesh walk distance from the bot to a creature, per creature. An entry is reused while
    // neither the bot nor the creature moved `WALK_CACHE_MOVE_YD` and it is younger than `WALK_CACHE_MS`.
    // `Yd` is infinite when no complete path reaches the creature.
    struct WalkEntry
    {
        float Yd = 0.0f;
        uint32 Ms = 0;
        uint32 Map = 0;
        float BotX = 0.0f, BotY = 0.0f, BotZ = 0.0f;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };
    std::map<ObjectGuid, WalkEntry> WalkCache;   // bot-state: owner BotTargetState
    uint32 WalkQueries = 0;                 // path queries since `WalkStatSinceMs` (`Combat.target.walk_cost`)
    uint32 WalkHits = 0;                    // cache answers since then
    uint32 WalkStatSinceMs = 0;

    // The approach lane planner. `Lane` is the chosen lane (a navmesh path from the bot to the chosen action
    // point, through a detour point when it goes around a block); `LaneBlockers` its pullable creatures (the in_the_way
    // set while the situation is `approach`); `LaneHold` the wait at the last point before a block no lane avoids.
    std::vector<G3D::Vector3> Lane;
    uint32 LaneMs = 0;                      // the last full plan (Bot.Approach.LaneRefreshMs)
    uint32 LaneStep = UINT32_MAX;
    std::vector<ObjectGuid> LaneBlockers;
    bool LanePlanned = false;               // a plan exists for this step (within Bot.Approach.PlanRangeYd of the point)
    float LaneEntryYd = -1.0f;              // the walk from the bot to the first creature's reach on the lane (-1: none)
    bool LaneHasPick = false;               // the chosen action point
    ObjectGuid LanePick;                    // ... its vehicle or gameobject (empty: the step's point)
    G3D::Vector3 LanePickPos;
    bool LaneDetour = false;                // the lane goes through a detour point the bot has not reached yet
    G3D::Vector3 LaneDetourPos;
    std::string LaneKind;                   // direct / left / right / around_left / around_right / kept
    float LaneCost = 0.0f;
    bool LaneBlocked = false;               // no unblocked lane: the cheapest one is blocked
    ObjectGuid LaneBlockBy;
    std::string LaneBlockWhy;               // pack / elite / level / boss
    float LaneBlockAlongYd = 0.0f;          // the walk from the bot to the block on that lane
    float LaneBlockLineYd = 0.0f;
    uint32 LaneBlockedSinceMs = 0;
    bool LanePackPull = false;              // Bot.Approach.PackWaitMs held at a pack: its creatures are pulled now
    bool LaneHold = false;
    uint32 LaneHoldSinceMs = 0;
    bool LaneHoldSpent = false;             // Bot.Approach.HoldMaxMs ran out on this step: the bot goes
    ObjectGuid LaneHoldBy;
    std::string LaneHoldWhy;
    bool LaneEntered = false;               // the approach started on this step (LaneStartX/Y: where)
    float LaneStartX = 0.0f, LaneStartY = 0.0f;
    bool LaneActed = false;                 // `Combat.approach.act` was written for this step
    bool LaneRunForVehicle = false;         // caught short of the vehicle, nearer to it than the way back: the bot boards
    std::string LaneKey;                    // what was last logged as `Combat.approach.lane`
    bool LaneAtPoint = false;               // the bot stands at the action point (along the lane and in 3D interaction reach)
    float LaneLeftYd = -1.0f;               // ... the navmesh walk from the bot to it, measured when within reach of it in 3D
    bool LaneRunRefused = false;            // `Combat.approach.run_refused` was written for this fight
    ObjectGuid LaneBoardWaitBy;             // the avoid creature the boarding last waited out (`ride board_wait`)
    ObjectGuid LaneBackOffBy;               // the hold creature the bot last backed off from (`Combat.approach.back_off`)
    bool LaneBackOffCombat = false;         // held and in a fight, the bot walks out of the hold creature's reach
    ObjectGuid LanePullRefusedBy;           // the creature whose pull was last refused beside a strike hazard (`Combat.approach.pull_refused`)
    /// The lane as walked on this step (the bot's positions every few yards since the approach started): the
    /// cleared way in, which is the way out.
    std::vector<G3D::Vector3> LaneTrail;
    // Leaving by the same lane - after the step's action (the object clicked, the vehicle boarded), the walk
    // (or the ride) goes back along LaneLeaveTrail until the bot (its vehicle) is outside every threat's reach.
    bool LaneLeaveActive = false;
    std::vector<G3D::Vector3> LaneLeaveTrail;
    size_t LaneLeaveIdx = 0;
    uint32 LaneLeaveSinceMs = 0;
    uint32 LaneLeaveFromStep = UINT32_MAX;

    // Grab_and_go's leaving phase. `GrabHeld` keeps the situation grab_and_go past its step (after the
    // grab with an attacker still on the bot) or past the break-off's walk, until the bot is out of combat;
    // `Leaving` is the `leaving` gate - true while the bot walks away, false once the phase ended
    // (`clear`, `fight_back`).
    bool GrabHeld = false;
    bool Leaving = false;
    bool FoughtBack = false;                // the held phase's leaving ended in `fight_back`: the block fights
    std::string LeaveReason;                // after_grab / break_off / travel_break_off
    uint32 LeaveStep = UINT32_MAX;
    uint32 LeaveSinceMs = 0;
    uint32 LeaveMap = 0;
    float LeaveX = 0.0f;                    // the grab point (where the leaving started)
    float LeaveY = 0.0f;
    uint32 LeaveAttackers = 0;
    int32 LeaveMaxLevelDiff = 0;
    uint32 LeaveMeleeSinceMs = 0;           // an attacker has been in melee of the bot since (0: none)
    uint32 LeaveOutrunSinceMs = 0;          // ... and one in melee has been faster than the bot since
    uint32 LeaveMoveMs = 0;                 // a break-off's walk away is re-aimed on this clock
    uint32 BreakOffs = 0;                   // break-offs on `BreakOffStep`
    uint32 BreakOffStep = UINT32_MAX;
    bool BreakOffsSpent = false;            // the `Bot.Target.Grab.MaxBreakOffs`-th break-off ended: the step fails
    uint32 BreakOffAttackersStep = UINT32_MAX;
    /// The elites and over-level attackers the bot broke off from on `BreakOffAttackersStep`: entry -> "name Lxx elite".
    std::map<uint32, std::string> BreakOffAttackers;

    // The retreat projection's samples: cumulative damage dealt to / taken from the fight.
    struct Sample
    {
        uint32 Ms = 0;
        double Dealt = 0.0;
        double Taken = 0.0;
    };
    std::deque<Sample> Samples;
    // bot-state: owner BotTargetState
    std::map<ObjectGuid, uint64> EnemyHp;   // last seen health of every attacker
    std::set<ObjectGuid> NoDamage;          // the attackers no damage got through to at the last sample; bot-state: owner BotTargetState
    double Dealt = 0.0;
    double Taken = 0.0;
    uint32 DealtSinceMs = 0;                // the kill rate's clock: the last sample before the fight's first damage dealt
    uint64 LastBotHp = 0;
    uint32 LastSampleMs = 0;
};

/// The layer's answer for one tick.
struct BotTargetDecision
{
    enum class Kind : uint8 { Yield, Engage, Rest, Hold, Walk };   // Walk - the approach lane's detour point

    Kind Verb = Kind::Yield;
    float WalkX = 0.0f;
    float WalkY = 0.0f;
    float WalkZ = 0.0f;
    Creature* Target = nullptr;
    uint8 RestPct = 0;
    bool RestMana = false;   // `rest mana <pct>` - RestPct is a mana percentage
    bool RestReady = false;  // `rest ready` - the rest holds until ready_for_combat
    uint32 RuleLine = 0;
    bool IsObjective = false;
    bool StopAttack = false; // a Hold that also drops the bot's attack (its victim stands in a hold creature's reach)
};

class TC_GAME_API BotTargetMgr
{
public:
    static BotTargetMgr* instance();

    /// `characters.bot_target_strategies`: every (strategy, spec, situation) block, parsed. A block
    /// that does not parse is refused and logged; a strategy without a mapping falls back to the
    /// default strategy's, then to the built-in block.
    void Load();

    /// Classify, resolve the block and play it. The quest controller executes the answer.
    BotTargetDecision Decide(Player* bot, BotTargetState& state, BotTargetHints const& hints);

    /// The odometer - fold the bot's movement since the last tick into the stint (\a own: the
    /// bot moved under its own power, not on a vehicle or a flight path), and a pick's death.
    void Odometer(Player* bot, BotTargetState& state, bool own) const;
    void NoteKill(BotTargetState& state) const;

    /// Fold this tick's health into the fight's samples (cheap; throttled internally).
    void Sample(Player* bot, BotTargetState& state);

    /// No damage gets through to \a unit now, whatever its school: it is immune to every school, or a creature whose aura
    /// absorbs without a limit (an absorb of every school with a negative amount).
    static bool TakesNoDamage(Unit const* unit);

    /// The retreat's projection: true when the fight is lost on the current rates, with the
    /// numbers it decided on. False until enough samples exist.
    bool ProjectsLoss(Player* bot, BotTargetState const& state, float& timeToDie, float& timeToKill) const;

    /// The `.bots target` read-out.
    std::string Describe(Player* bot, BotTargetState const& state, BotTargetHints const& hints) const;

    /// The `leaving` gate - grab_and_go's leaving phase holds (both evaluators read it).
    static bool IsLeaving(BotTargetState const& state) { return state.Leaving; }
    /// The bot is on an approach lane (the situation `approach`): it walks, it does not mount.
    static bool IsApproaching(BotTargetState const& state) { return state.Situation == BotSituation::Approach && state.LaneEntered; }
    /// The planner's chosen vehicle for an `|invehicle` leg (empty when it has none for this step).
    /// The next point of the way out by the cleared lane for \a mover (the bot, or the vehicle it drives), while
    /// it still stands in a threat's reach after the step's action; false once outside every reach (the leave ends).
    /// Starts the leave when the bot is seated on the vehicle the lane went to.
    static bool LeaveWaypoint(Player* bot, Unit* mover, BotTargetState& state, G3D::Vector3& out);
    /// The avoid creature (an elite while solo, above the bot's level, a boss) whose current reach, with
    /// Bot.Approach.HoldMarginYd (and Bot.Approach.PatrolMarginYd for a patrol), covers the walk from \a from to \a to.
    static Creature* AvoidCovering(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, float* lineYd = nullptr);
    static ObjectGuid ApproachPick(BotTargetState const& state, uint32 step)
    {
        return state.LaneStep == step && state.LanePlanned && state.LaneHasPick ? state.LanePick : ObjectGuid::Empty;
    }

    /// The console hook `.bots target <name> leave` - start an `after_grab` leaving now, on the bot's
    /// current step, as a step advance off a grab_and_go step with an attacker on would. False (and \a error)
    /// when nothing is on the bot.
    bool ForceLeave(Player* bot, BotTargetState& state, BotTargetHints const& hints, std::string& error) const;

    /// A creature a bot may take on: alive, a fighting creature (or a critter among \a objectiveEntries),
    /// attackable, and not in another player's fight.
    static bool IsFightable(Player* bot, Creature* creature, std::vector<uint32> const* eventActors = nullptr,
        std::vector<uint32> const* objectiveEntries = nullptr);
    /// The nearest enemy a grind would fight, by the walk to it, among the loaded creatures within \a radius of \a center.
    static Creature* NearestGrindEnemy(Player* bot, BotTargetState& state, Position const& center, float radius);
    /// A summon of the step's own event: a TempSummon whose summoner is a creature the step's group names
    /// (\a groupNpcs: the npc it talks to, uses or kills), or whose entry is the group's kill target (\a groupKills).
    static bool IsStepEventSummon(Unit const* unit, std::vector<uint32> const& groupNpcs, std::vector<uint32> const& groupKills);

private:
    BotTargetMgr() = default;

    struct Block
    {
        std::string Name;
        std::shared_ptr<BotRotationDsl::Program> Program;
    };

    void UpdateSituation(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const;
    bool IsCaught(Player* bot, BotTargetState& state, uint32 now) const;
    void CloseArea(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const;
    /// Grab_and_go's held phase - the break-off before the grab, the leaving after it, and their ends.
    /// True when the situation is held (the classification below is skipped).
    bool UpdateGrab(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const;
    /// The travelling situation's break-off: a solo bot walks away from an attacker it must not fight until it
    /// sheds it. True while the bot is leaving (the classification below is skipped).
    bool UpdateTravelBreakOff(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const;
    void StartLeaving(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* reason, uint32 now) const;
    void EndLeaving(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const;
    Block ResolveBlock(Player* bot, BotSituation situation) const;

    mutable std::mutex _blocksMutex;
    // (strategy, spec, situation) -> block
    std::map<std::tuple<std::string, uint32, uint8>, Block> _blocks;
    Block _builtin[uint8(BotSituation::Count)];
};

#define sBotTargetMgr BotTargetMgr::instance()

#endif
