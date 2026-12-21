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

#ifndef TRINITYCORE_BOT_DUNGEON_MGR_H
#define TRINITYCORE_BOT_DUNGEON_MGR_H

#include "BotDungeonRoute.h"
#include "BotPullApproach.h"
#include "BotRunTick.h"
#include "BotTravelMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <atomic>
#include <deque>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <string>
#include <vector>

namespace G3D { class Vector3; }

class Creature;
class Group;
class Player;
class Unit;
class SpellInfo;
struct BotGuideRoute;
struct BotGuideStep;
struct DungeonEncounterEntry;
class InstanceScript;
struct BotInstanceRoutePoint;

/// The first slice of `BotGoal::Dungeoning`: a party that is
/// *inside* a dungeon run runs the instance.
///
/// What is already there and deliberately reused, never re-implemented:
/// the queue / fill / proposal / role-check handshake (`BotLfgMgr`), the
/// role-spec conversion, the in-instance hold of the guide route
/// (`BotQuestMgr::HoldsRouteInInstance` - no questing, no route cursor, no
/// travel plans while the hold lasts), the in-instance follow/spread and the
/// assist (`BotAI::UpdateInstanceParty`), the
/// tank's threat/taunt path and the corpse recovery
/// (`BotAI::HandleCorpseRecovery`).
///
/// What this adds is the missing half: until now an in-instance party only
/// *reacted* - the assist answers a fight somebody else started, and a party
/// whose leader is a bot (every LFG fill) held its position, so the party never
/// entered the instance at all. Here the party **advances**:
///
///   * a bot whose LFG state is `dungeon` and that stands on that dungeon's own
///     map (the core's own test, `LFGMgr::inLfgDungeonMap`, the same one the
///     group stuck watchdog asks) is in a *run*; the run is keyed by its group and
///     holds its pack, its counters and its own log lines;
///   * the party's **tank is the march anchor**: every other member follows the
///     puller (not the LFG group's own leader, which is a bot and holds still),
///     and the puller itself follows nobody - it is the one that walks;
///   * the puller **picks the next pack** of the instance's own creatures - the
///     nearest eligible cluster, where "eligible" is the engagement gate's own
///     density rule (a cluster larger than `Bot.Dungeon.MaxPackSize` is left
///     alone) - waits until the party is gathered
///     (`Bot.Dungeon.PartyGatherRadius`), opens on it and walks it in;
///   * the rest is the existing assist: everyone joins the puller's fight, keeps
///     its role's posture and loots what falls. When the pack is down the party
///     loots it and the puller picks the next one - the party keeps moving
///     instead of idling at the entrance;
///   * the run's own book is kept: pulls, kills and deaths. A member that dies is
///     counted, and the existing corpse recovery brings it back where it fell,
///     from where it follows the party again.
///
/// Deliberately *not* here: no
/// boss handling, no loot rules, no completion handshake, and no instance route
/// or waypoint data - "deeper into the instance" is exactly "the nearest pack
/// that is still alive", so a run stops where its search radius stops.
class TC_GAME_API BotDungeonMgr
{
public:
    static BotDungeonMgr* instance();

    BotDungeonMgr(BotDungeonMgr const&) = delete;
    BotDungeonMgr(BotDungeonMgr&&) = delete;
    BotDungeonMgr& operator=(BotDungeonMgr const&) = delete;
    BotDungeonMgr& operator=(BotDungeonMgr&&) = delete;

    /// Called every tick for every in-world bot, from the in-instance branch of
    /// `BotAI::UpdateAI` (after the party layer, so a hazard escape that
    /// consumed the tick is not stomped by the puller's chase).
    /// @param movementOverridden true while the combat-hazard avoidance owns the
    ///        bot's movement this tick (`BotAI::_hazardAvoidActive`): the pull
    ///        still counts and logs, only its chase stands down - a mechanic
    ///        always outranks the march.
    /// @param mayHoldRunPlace the caller's per-bot flag: true while the bot may still hold a place in a run (or the
    ///        nav state that goes with one). A bot outside a run gives its place up once and the flag drops to false
    ///        when the registry holds no place for it; while it stays false the outside-a-run tick touches no lock.
    ///        Taking the run's path sets it again.
    void UpdateBot(Player* bot, uint32 diff, bool movementOverridden, bool& mayHoldRunPlace);

    /// Forget a bot (it logged out): its membership and its alive flag go with
    /// it, so the run stops counting a bot that is gone.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (its place in a run, through the instance controllers'
    /// registry, and the nav tables); \a kept receives the kept-tagged ones (none). The registry, then `_navMutex`,
    /// never nested.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// Whether `bot` is a member of a dungeon run this manager drives:
    /// `Bot.Dungeon.Goal.Enabled`, an LFG state of `dungeon`, a group, and the
    /// map it stands on being that group's own dungeon.
    bool IsDrivingRun(Player* bot) const;

    /// Whether `group` is a run this manager is driving right now - the question
    /// the LFG sweep asks before it calls a party an abandoned, persisted run.
    /// A group this process drives is not abandoned whatever its `lfg_data` row
    /// says: the all-bot self-queue forms its own run, a reused LFG-group guid can
    /// still carry a stale `IsRestoredFromDB` claim, and a party that pauses to
    /// gather stands still for longer than `Bot.Dungeon.StuckSeconds` without
    /// being abandoned at all.
    bool IsDrivingGroup(ObjectGuid group) const;

    /// Whether `bot`'s group holds a live run of this manager's on the map the bot
    /// stands on (the run's own map and the finder's dungeon map for the bot). A bot of such a
    /// run leaves it only through the run's departure (`BotLfgMgr::QueueLeaveDungeonRun`),
    /// never by walking into the instance's exit teleport trigger.
    bool HoldsRunOnMap(Player* bot) const;

    /// The instance id of `group`'s run (0 = no run, or no member seen on its map yet): the join key of
    /// the structured log's Group rows written outside this manager.
    uint32 GetRunInstanceId(ObjectGuid group) const;

    /// The finder sweep ends `group`'s driven run (`no_human`): latch it and write the run's one
    /// `Group.run.end` row now, with this manager's counts, before the members' departure rows. false = no driven run
    /// for the group (the sweep writes the row itself).
    bool LatchRunEnd(ObjectGuid group, char const* endedBy, std::string const& why);

    /// Whether `group`'s driven all-bot run is not ending and `state` is one of the finder's re-queue states
    /// (role check, queued, proposal): the refill of a short run, which the run goes on through.
    bool IsRefillState(Group* group, uint8 state) const;

    /// Whether `group` holds a driven run that is completing or has ended (`run.end` latched).
    bool IsRunEnding(ObjectGuid group) const;

    /// The bot the party's march follows in `bot`'s run: the run's puller (the
    /// party's tank). nullptr when `bot` is not in a driven run, when it *is* the
    /// puller (it follows nobody - it is the one that walks), or when the party
    /// has no tank at all.
    Player* GetMarchAnchor(Player* bot);

    /// Whether `bot` is the puller of the run it is in.
    bool IsMarchAnchor(Player* bot);

    /// Whether `bot`'s run holds it for a recovery (`BotRecoveryOrders`): a wipe latched while an encounter is in
    /// progress (the party disengages: a bot that keeps swinging at a boss that killed three of five only feeds it), or
    /// a run-back or regroup order out of combat. The party layer asks this before it re-acquires a target
    /// (`BotAI::UpdatePartyAssist`) or walks a member back to the puller (`BotAI::UpdateInstanceParty`): the recovery
    /// owns the member's movement.
    bool IsWipeRecovery(Player* bot) const;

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
    bool HumanLeashHolds(Player* bot) const;

    /// The tank's hold spot: whether the run's tank holds the fight it opened at the spot it picked
    /// when the pull opened (`PickHoldSpot`) instead of chasing \a target. True when this call took the tank's
    /// movement for the tick (it walks back to the spot, or stands on it facing \a target): the pack is engaged
    /// and \a target is away from the spot, inside the spot's wait (`BOT_DUNGEON_HOLD_SPOT_WAIT_MS`) or standing
    /// where an un-engaged hostile's aggro radius reaches. False leaves the caller's chase in charge. A
    /// fight that opens with the tank more than `BOT_DUNGEON_HOLD_SPOT_BACK_YD` from the spot, on a point itself
    /// clear, gives the spot up for the pull (`hold_spot result=dropped`) instead of walking the tank back to it.
    /// A target whose unsafe point is an encounter boss's aggro radius is not held past the spot's wait:
    /// the call returns false with \a gateChase set, and the caller's chase runs through the melee gate (a stand point
    /// at melee reach that `MemberMoveAllowed`, kind `melee_chase`, allows - `BotAI::MeleeGateHolds`).
    bool TankHoldsSpot(Player* tank, Unit* target, bool* gateChase = nullptr);
    /// Whether the run's tank may move to (\a x, \a y, \a z): no un-engaged hostile's aggro radius
    /// (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`, in its line of sight) reaches the point.
    /// A refusal writes a throttled `Group.pull.move_refused` row naming \a what. True for any bot that is not a
    /// run's tank.
    bool TankMoveAllowed(Player* tank, float x, float y, float z, char const* what);
    /// Whether \a bot, any member of a dungeon run on the run's map, may move to (\a x, \a y, \a z): no
    /// un-engaged hostile's aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN` + \a extraYd,
    /// in its line of sight) reaches the point. A refusal writes a `Group.pull.move_refused` row naming the member's
    /// role and the move's \a kind, throttled per member (\a log false: a candidate test, no row). True for a bot
    /// outside a run.
    bool MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd = 0.0f, bool log = true);
    /// The test `MemberMoveAllowed` makes, with no row, handing back the un-engaged hostile with the smallest
    /// margin (\a outNearest, nullptr when none is near; \a outMargin its 2D distance minus its aggro radius plus
    /// `BOT_DUNGEON_CLEAR_SPOT_MARGIN`, negative = it reaches the point). True for a bot outside a run.
    bool MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin);
    /// The un-engaged encounter boss whose aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`)
    /// the walk along \a points (a member's chase spline) enters, with the first point inside it, or null. Only for a member
    /// of a dungeon run on the run's map; a boss pulls the whole encounter, so its radius is kept whatever the sight. The
    /// walk's own \a target is not counted.
    Creature* PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr);
    /// The same test for any \a mover (a bot, its pet or guardian) whose owner is a bot, without the run check.
    Creature* WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr) const;
    /// Whether a bot's pet or guardian \a pet in a dungeon run may attack \a target: not an encounter boss that is not
    /// fighting (the tank opens on it), and not along a walk that enters an un-engaged encounter boss's aggro radius
    /// (`AggroRadius` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`). A refusal writes a throttled `Group.pull.pet_refused` row.
    bool PetMoveAllowed(Unit* pet, Unit* target);
    /// The sight pull's point for \a member, a non-tank member of a run whose tank is pulling a target out of
    /// an encounter boss's aggro radius by line of sight (`TankSightPull`, phase moving, asked for by the tank within the
    /// last `BOT_DUNGEON_SIGHT_SEEN_MS`). The point is out of the target's sight (or beyond its spell range) and clear of
    /// every un-engaged aggro radius. False when no sight pull is on.
    bool SightPullSpot(Player* member, float& x, float& y, float& z);
    /// Only the tank opens: false when \a bot is a non-tank member of a dungeon run on the run's map, the
    /// run's tank is alive on that map, and \a target is a hostile creature that is not already fighting the party
    /// (`FightsParty`). A refusal writes a `Group.pull.open_refused` row naming the role and \a kind (assist, engage,
    /// rotation, pet), throttled per member. True everywhere else.
    bool OpenAllowed(Player* bot, Unit* target, char const* kind);
    /// Only the tank opens, for an area spell: false when \a bot is a non-tank member of a dungeon run on the
    /// run's map with its tank alive and a hostile creature that is not already fighting the party and not in the
    /// committed pack stands within \a radius (plus its combat reach and `BOT_DUNGEON_AREA_OPEN_MARGIN`) of (\a x,
    /// \a y, \a z): the spell would open on it. A refusal writes the throttled `Group.pull.open_refused` row (\a kind,
    /// \a spellId) unless \a log is false.
    /// When \a caster is given, a creature the spell's own area target selection would drop (`AreaSelects`) is not counted.
    bool AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log = true,
        Unit* caster = nullptr, Unit* explicitTarget = nullptr);
    /// The largest radius of \a spell's area effects that select enemies (0 when it has none) for
    /// \a caster; \a casterCentered: that area is centred on the caster rather than on its target.
    static float EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered);
    /// Whether one of \a spell's enemy area effects (its own or one level of trigger, as `EnemyAreaRadius`) selects
    /// \a candidate once the spell's scripts have filtered the area's targets: Dark Harvest keeps only the enemies afflicted
    /// by the caster's damaging periodic effects, so an undotted creature in its radius is never hit. True when no
    /// script filters the area.
    static bool AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate);
    /// False when \a pet is the pet (or guardian) of a bot in a dungeon run and \a spell, an area spell that
    /// selects enemies (its own or a periodic trigger's), would reach a creature `AreaOpenAllowed` refuses (kind
    /// `pet_area`), centred on the pet or on \a target. `PetAI::UpdateAI` skips the autocast for that tick and stops a
    /// channel of it; the pet's saved autocast state is never changed. True everywhere else.
    bool PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target);
    /// \a caster (a bot member or a member's pet, guardian or totem) is about to put \a victim in combat with
    /// \a spell (`Spell::TargetInfo::PreprocessTarget`, before `SetInCombatWith`): when \a victim is a non-critter
    /// creature neither in the pull's committed pack nor fighting the party, one throttled `Group.pull.area_hit` row
    /// (spell, area, caster, pet, target entry and spawn id) - once per creature per run.
    void NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition);
    /// \a target fights \a group: its victim is a member or a member's pet or guardian, a member or a
    /// member's pet carries threat on it, it is attacking a member, or it is in combat with a member or a member's pet
    /// (a passive add with a combat reference and no victim or threat). A summon also fights the party when its
    /// summoner, a creature other than itself, fights it by those tests (one level, no recursion).
    static bool FightsParty(Unit const* target, Group const* group);
    /// \a bot is a member of a dungeon run on the run's map (the movement and opener gates apply).
    bool InRunOnMap(Player const* bot) const;
    /// The creature the run of \a member is heading for out of combat - the head of the pack it picked, alive
    /// and not fighting - for the follow stop's sight test; nullptr when none is known (no run, no pack, a fight on).
    Creature* FollowNextTarget(Player* member) const;
    /// A use link (an object the party uses to travel) that owns a follower's movement. `InMouth`: the run's
    /// anchor stands in the link's near mouth, so the follower's stop lies inside that mouth. `Crossed`: the anchor used the
    /// link within `BOT_DUNGEON_USE_FOLLOW_MS` and the follower is still on the near side, so it walks into the mouth and
    /// takes the link (TryNavLinkCross) instead of following the anchor's position. `Approach`: a nav-link approach walk
    /// of this member is held.
    struct UseLinkHint
    {
        enum Kind : uint8 { None, InMouth, Crossed, Approach } What = None;
        uint32 LinkId = 0;
        float Nx = 0.0f, Ny = 0.0f, Nz = 0.0f;
        float Radius = 0.0f;
    };
    UseLinkHint FollowUseLink(Player* member, Player* anchor) const;
    /// Drop \a bot's held nav-link approach (a Travel.navlink.approach result=released row naming \a why);
    /// false when it held none.
    bool DropNavApproach(Player* bot, char const* why);
    /// Ends \a bot's held chase approach without a cooldown; false when it held none.
    bool ReleaseChaseApproach(Player* bot, char const* why);

    /// The rotation gate `first_gather`: `bot` is a member of a
    /// run this manager drives on the run's map, the run has opened no pull yet,
    /// and the run has not recorded a party object (Refreshment Table / Soulwell)
    /// placed by this bot. False everywhere else (questing, no group, a later
    /// gather, a wipe regroup), so the placing rule fires once per run.
    bool IsFirstGather(Player* bot) const;

    /// The rotation gate `pull_gather`: 1 while the tank of `bot`'s run pulls a chained gather (drawing the chain's creatures
    /// or bringing them back to the members' wait point), 2 while it stands there for the pack to close on it, 0 otherwise.
    /// Every member of the run reads it (the healer plans its stand heals on it).
    uint32 PullGatherPhase(Player* bot) const;
    /// The rotation gate `stand_ms`: the milliseconds since the stand of `bot`'s run's chained gather with a guide stand
    /// began (the puller reached it; at least 1), while that chain still gathers or fights; 0 otherwise. Every member reads
    /// it: the rotations hold their major cooldowns while the gather is drawn and spend them from the stand's start.
    uint32 PullStandMs(Player* bot) const;
    /// The rotation gate `pack_stacked(yd, pct)`: the pack of `bot`'s run's chained gather stands stacked on its puller. False
    /// while the puller draws the gather or brings it back (`PullGatherPhase` 1); at the stand (phase 2) true once at least
    /// \a pct percent of the creatures fighting the party stand within \a yd yards of the puller; true otherwise (no chained
    /// gather, or the stand ended: the pack collapsed or the stand's bound passed). The rotations hold their burst cooldowns
    /// on it, as the reference players hold them until the gathered pack is compacted on the tank.
    bool PullPackStacked(Player* bot, float yd, float pct) const;
    /// While \a bot draws a chained gather toward a `Party` stand (`PullGatherPhase` 1): the milliseconds its walk to the
    /// stand spot still takes at its run speed (the creatures chasing it reach it only after it stops); 0 otherwise.
    uint32 PullStandWalkMs(Player* bot) const;

    /// The run's first gather owns `bot`'s movement - it is
    /// walking to a placed party object to take from it, or it is a placer
    /// (knows 190336 / 29893) that has not placed yet and must stand still for
    /// the 3 s cast. The follow layer (`BotAI::UpdateInstanceParty`) and the
    /// spacing step-aside (`BotAI::UpdateSpacing`) yield for as long as this
    /// holds, as they do for a nav-link hop; it ends with the first pull, a wipe
    /// or the spent `Bot.Dungeon.ConjureHoldSeconds`.
    /// A member walking to or standing at an instance-entry quest giver (`UpdateEntryQuests`) is held the same way.
    bool ConjureOwnsMovement(Player* bot) const;
    /// During the countdown of a boss the guide walks into, a member (not the puller) walks to its pre-pull spot at the
    /// edge of the boss's aggro radius and stands there: true while the countdown owns its movement (it moves it).
    bool PrePullOwnsMovement(Player* bot);
    /// While the tank gathers a chained pull (`bot_dungeon_pull_chain`), a member (not the tank) walks up the tank's trail
    /// to the wait point (`ChainTrailStep`) and fights only what already fights the party: true while the gather owns its
    /// movement (it moves it).
    bool ChainGatherOwnsMovement(Player* bot);
    /// Whether \a creature, fighting \a bot's party during its chained gather, stands within the members' fight reach of
    /// the wait point (`BOT_DUNGEON_CHAIN_FIGHT_YD`): a melee member walks to it and fights it there.
    bool ChainFightReach(Player* bot, Unit* creature);
    /// Whether \a bot, a member other than the tank, is in a chained pull (gathering or fighting it): its damage goes to
    /// the lowest-health creature fighting the party first (`BotAI::ChainFocusPick`).
    bool ChainPullFocus(Player* bot);
    /// Once a chained gather reached its stand (`StandAtMs`), while the pack closes on the tank or is fought there: the
    /// tank's position, where the pack stacks. False before the stand, after the fight, or with the tank dead. The
    /// damage dealers' chain focus (`BotAI::ChainFocusPick`) takes a creature in that stack before one outside it.
    bool ChainStackAnchor(Player* bot, Position& anchor) const;
    /// Whether \a bot is the tagger of its run's chained gather (the guide's `stand chain N party ... tag` spawns) and
    /// is away from the stand: it tags its packs and brings them to the stand, and the party assist leaves it alone.
    bool ChainTagging(Player* bot);
    /// Whether \a bot is the tagger of its run's chained gather while that gather is drawn or fought, near the stand or not.
    bool IsChainTagger(Player* bot) const;

    /// The shelter phase of an instance hazard the instance script reports (`InstanceScript::GetBotShelterState`):
    /// whether the run of \a bot is moving its members into shelter or holding them there, and \a bot stands in the
    /// hazard's area. The follow layer (`BotAI::UpdateInstanceParty`) and the spacing step-aside yield while this
    /// holds; the party assist does not.
    bool ShelterOwnsMovement(Player* bot) const;
    /// The shelter spot of \a member, a non-tank member of a run in the shelter phase, while it fights \a target:
    /// true with the spot in \a x / \a y / \a z when the member stands there (every ranged member and healer; a melee
    /// member whose target stands outside the shelter). False leaves the member's posture in charge.
    bool ShelterSpot(Player* member, Unit* target, float& x, float& y, float& z);

    /// One entry per live run, for `.bots dungeon status`.
    struct RunStatus
    {
        ObjectGuid Group;
        uint32 MapId = 0;
        uint32 DungeonId = 0;
        std::string Puller;
        /// The pack the run is on, "<name> (entry N, K alive)", or empty.
        std::string Pack;
        uint32 Members = 0;
        uint32 Pulls = 0;
        uint32 Kills = 0;
        uint32 Deaths = 0;
        /// The compiled dungeon guide the run follows, or empty (a map with no
        /// guide runs the proximity pack finder). `GuideStep` is the step the
        /// party is on ("step 7: kill 'Electrocutioner 6000' (entry 6235) at
        /// (-551.3, 509.5), floor 2").
        std::string Guide;
        std::string GuideStep;
        /// The tactic line each member was last handed, "Bot (role): tip".
        std::vector<std::string> Tips;
        /// The run holds the pull on purpose, bounded: the healers' `ready` hold (`HealerReadyHolds`).
        bool Holding = false;
    };
    std::vector<RunStatus> GetRuns() const;

    /// The fightable creatures already attacking \a bot - the reference's
    /// `fightable_attackers_count()`, counted with the very predicate the pull
    /// density gate's `Engaged` uses (`IsFightableHostile`, which stays
    /// file-local). \a maxDistanceYards bounds it to attackers within that many
    /// yards of the bot (or in melee range); a value <= 0 counts every attacker.
    /// Public for the group stuck watchdog: the classifier asks
    /// whether the tank's combat is a real fight or a false one, and the bounded
    /// count is its "within the party's reach" progress test.
    uint32 CountFightableAttackers(Player* bot, float maxDistanceYards) const;

    /// Load `world.instance_event_summoned` (map, entry, source_script): the bosses
    /// a run's full clear excludes, because the instance script summons them and no
    /// static spawn places them. Called once at world init (`BotMgr::Initialize`,
    /// beside the guide routes, for the same reason - the table is a fact about
    /// instance maps, not about a run), public for that call.
    void LoadEventSummoned();

    /// Load `world.bot_instance_entry_quest` (map, quest, questgiver entry): the quests a bot takes from a creature
    /// standing at an instance's entrance while the run's party gathers for its first pull. Called once at world
    /// init beside `LoadEventSummoned`.
    void LoadEntryQuests();

    /// A staged group that starts past the instance's earlier bosses (a stage block's `cleared`) has not walked past the
    /// entrance's quest givers: while \a member stands at the entrance, it takes and turns in each instance-entry quest
    /// of its map from the giver within reach, through the core's quest calls (no walk). Returns the quests rewarded
    /// now; \a missed names each quest left unrewarded and why.
    uint32 TakeEntryQuestsAtEntrance(Player* member, std::string& missed) const;

    /// A party sent to a dungeon the way players go there, with no finder: the leader \a leader sets the group's
    /// difficulty through the client's own handler (CMSG_SET_DUNGEON_DIFFICULTY / CMSG_SET_RAID_DIFFICULTY), the group
    /// is registered as a staged run on \a instanceMap with travel (`BotLfgMgr::RegisterStagedGroup`), and each member
    /// then travels to the map's entrance and walks in (`UpdateWalkIn`). False with \a reply naming why when the
    /// leader leads no group, the group is a finder group, the router knows no entrance into the map or the handler
    /// left another difficulty. World thread only.
    bool StartWalkIn(Player* leader, uint32 instanceMap, uint8 difficulty, std::string& reply);

    /// The walk-in of a member of a `travel` group not yet on its instance map: the routed trip to the entrance
    /// (`BotQuestMgr::TravelToMap`), held within WALKIN_GATHER_YD of the entrance until every living member stands
    /// there too or is inside (at most WALKIN_GATHER_MAX_MS). True when it owns the bot's tick.
    bool UpdateWalkIn(Player* bot);

    /// One authored traversal link, loaded from
    /// `characters.bot_nav_link`. Only rows the author confirmed in-game
    /// (`verified = 1`) are ever loaded, so no unvalidated row can steer a bot.
    /// `A` is `from_*`, `B` is `to_*`, `Radius` is the 3D reach of a mouth, and
    /// `Kind` is the author's `jump`/`walk`/`drop`/`climb`/`swim` label (`walk`, `drop` and
    /// `swim` shape the hop: `swim` rises from a pool's bed to the surface above mouth A, then crosses to B).
    struct NavLink
    {
        uint32 Id = 0;
        uint32 MapId = 0;
        float Ax = 0.0f;
        float Ay = 0.0f;
        float Az = 0.0f;
        float Bx = 0.0f;
        float By = 0.0f;
        float Bz = 0.0f;
        float Radius = 0.0f;
        bool Bidirectional = false;
        std::string Kind;
        /// Kind `use` - the object the crossing uses near mouth A (`UseType` 1 gameobject, 2 creature, 0 =
        /// a physical link), with the gossip option to choose when `HasGossip`. Kind `drop` with a gameobject - the
        /// object near mouth A whose use grants the slow fall the drop needs (BotSteer's open-world crossing).
        uint8 UseType = 0;
        uint32 UseEntry = 0;
        bool HasGossip = false;
        uint32 GossipMenu = 0;
        uint32 GossipOption = 0;
    };

    /// One `characters.bot_dungeon_gate` boss - the objects the party uses before the boss's guide step
    /// runs, and the world state that says the gate is done (`WsId` >= `WsValue`).
    struct GateUse
    {
        uint8 UseType = 0;          // 1 gameobject, 2 creature
        uint32 Entry = 0;
        bool HasGossip = false;
        uint32 GossipMenu = 0;
        uint32 GossipOption = 0;
    };
    struct DungeonGate
    {
        uint32 MapId = 0;
        uint32 BossEntry = 0;
        uint32 WsId = 0;
        int32 WsValue = 0;
        std::vector<GateUse> Uses;
    };

    /// One `characters.bot_dungeon_boon` row - an object a member uses for a party aura while the boss's guide step is
    /// current: used while a living member lacks `Aura` (or holds it under `RefreshS` seconds when that is set). A
    /// member that meets the use's spellclick conditions uses it; else a member that knows `FormSpell` casts it first.
    struct DungeonBoon
    {
        uint32 MapId = 0;
        uint32 BossEntry = 0;
        uint8 UseType = 0;          // 1 gameobject, 2 creature
        uint32 Entry = 0;
        uint32 Aura = 0;
        uint32 RefreshS = 0;
        uint32 FormSpell = 0;
    };

    /// (Re)load `characters.bot_dungeon_gate` (and `bot_dungeon_boon`); at world init and by `.bots navlinks reload`.
    /// Swapped whole.
    void LoadDungeonGates(bool reload = false);
    std::vector<DungeonBoon> CopyDungeonBoons(uint32 mapId) const;
    /// (Re)load `characters.bot_dungeon_pull_chain` with the gates: the spawns each chained pull of a map gathers.
    void LoadPullChains(bool reload = false);
    /// (Re)load `characters.bot_dungeon_route_pull`: the pull routes by map and difficulty (with the pull chains).
    void LoadRoutes(bool reload = false);
    /// The stand of a chained gather (`bot_dungeon_chain_stand`, the guide's `stand chain` lines). `Party`: the members
    /// wait at `Pos` and the puller brings the pack there; `Tank`: the puller stands where it drew its last pack and the
    /// members come to it. A chain without a line: the puller brings the pack back to the members' wait point on its trail.
    enum class ChainStandKind : uint8 { None = 0, Party = 1, Tank = 2 };
    struct ChainStand
    {
        ChainStandKind Kind = ChainStandKind::None;
        Position Pos;
        /// Spawns a member other than the tank tags and brings to a `Party` stand while the tank draws the rest.
        std::vector<uint64> Tags;
    };
    /// (Re)load `characters.bot_dungeon_chain_stand` (with the pull chains).
    void LoadChainStands(bool reload = false);
    /// The stand line of \a chain on \a mapId; a `None` kind when the guide gives none.
    ChainStand ChainStandOf(uint32 mapId, uint32 chain) const;
    /// The gates of \a mapId (for `.bots navlinks list`).
    std::vector<DungeonGate> CopyDungeonGates(uint32 mapId) const;
    std::vector<uint32> GetGateMaps() const;

    /// (Re)load `characters.bot_nav_link` (`verified = 1` only). Called once at
    /// world init (`BotMgr::Initialize`, beside the other managers' loads) and
    /// again by `.bots navlinks reload`. The load builds a *fresh* table and
    /// swaps it in, so a reload is atomic: a crossing already in flight keeps the
    /// table it started with and no caller ever sees a half-empty one.
    void LoadNavLinks(bool reload = false);

    /// The verified links of \a mapId (empty when the map has none). The crossing
    /// probes these and `.bots navlinks list` prints them.
    std::vector<NavLink> const& GetNavLinks(uint32 mapId) const;

    /// A copy of the verified links of \a mapId taken under the nav lock (empty when the map has none): the
    /// open-world crossing (`BotSteer::MoveTo`) reads it from map update threads.
    std::vector<NavLink> CopyNavLinks(uint32 mapId) const;

    /// A staged group placed at a boss's pull point (a stage group's `cleared`, `BotStageMgr::ClearPathTrash`): the
    /// group's run in \a instanceId starts its guide at \a order with the order's `path` walked up to waypoint
    /// \a pathIdx, applied once on the run's next tick (`ApplyStagedGuideStart`).
    void SetStagedGuideStart(ObjectGuid group, uint32 instanceId, uint32 order, uint32 pathIdx);

    /// Every map id that carries at least one verified link, in ascending order,
    /// for `.bots navlinks list`.
    std::vector<uint32> GetNavLinkMaps() const;

    /// Whether \a bot has a nav-link hop in flight. While it
    /// is true the party follow layer must not re-issue its own `MoveFollow` over
    /// the hop's own spline.
    bool IsCrossing(Player* bot) const;

    /// The crossing. When \a bot stands in a link mouth of its
    /// run's map and the on-mesh path to the march target (\a tx, \a ty, \a tz) is
    /// `NOPATH` (or `BLANK` / `FARFROMPOLY`), or `INCOMPLETE` with no net progress
    /// toward the target, it commits the direct no-pathfind hop to the link's far
    /// mouth, sets the per-(bot, link) cooldown and returns true. False in every
    /// other case - and in particular whenever the bot is *not* inside a mouth, so
    /// the on-mesh march stays byte-identical. Public because both the march
    /// (`PickNextPack` / `WalkToGuideStep` / `AdvanceRoute`) and the follow layer
    /// call it. \a reason names the caller in the hop's log line.
    bool TryNavLinkCross(Player* bot, float tx, float ty, float tz, char const* reason);

    /// The walk to a link's near mouth, for a bot *outside* every mouth whose own navmesh path to
    /// (tx, ty, tz) stops short. A mouth within reach of a NORMAL walk qualifies when the path from the link's far
    /// mouth ends nearer the target than the bot's own path does (BotSteer's PlanNavLink rule, which the open world
    /// alone used). Returns true while the bot walks to the mouth (the caller emits no move of its own); once in the
    /// mouth, `TryNavLinkCross` takes the link. \a reason names the caller in the `Travel.navlink.approach` row.
    bool TryNavLinkApproach(Player* bot, float tx, float ty, float tz, char const* reason, ObjectGuid targetGuid = ObjectGuid::Empty);

    /// The pre-pull phase \a bot's run is in (the `prepull_opener` / `prepull_target` gates): the boss and the moment the
    /// openers are timed to land (getMSTime). False when the run holds no countdown, or the landing is over 2 s past.
    bool PrePullOf(Player* bot, ObjectGuid& boss, uint32& landMs) const;

    /// The next boss of \a bot's guided run (the cooldown reserve, `boss_reserve`): true when a later or current kill
    /// step names an encounter boss that is not defeated, with its distance from \a bot (2D, yards; a step on another
    /// map or without a point reads as 0, the nearest). False when \a bot holds no guided run or every boss is done.
    bool NextBossOf(Player* bot, float& distanceYd, uint32& bossEntry) const;

private:
    BotDungeonMgr() = default;
    ~BotDungeonMgr() = default;

    /// One member's walk-in bookkeeping (`UpdateWalkIn`): when it first held at the entrance for the party, when its
    /// trip last failed (retried after WALKIN_RETRY_MS) and whether the hold was logged.
    struct WalkInState { uint32 GatherSinceMs = 0; uint32 FailMs = 0; bool GatherLogged = false; bool GatherDone = false; bool StartLogged = false; };
    std::mutex _walkInMutex;
    std::map<ObjectGuid, WalkInState> _walkIn;          // guarded by _walkInMutex

    /// A nav-link hop in flight: the far mouth the bot was
    /// sent to, the link it came from, its deadline and its re-emit clock.
    struct NavHop
    {
        float Tx = 0.0f;
        float Ty = 0.0f;
        float Tz = 0.0f;
        uint32 LinkId = 0;
        uint32 UntilMs = 0;
        uint32 ReemitMs = 0;
        // What the Travel.navlink.cross rows of the hop's end repeat.
        std::string Kind;
        std::string Reason;
        float Fx = 0.0f;
        float Fy = 0.0f;
        float Fz = 0.0f;
        // A `walk` or `drop` hop first walks to the near mouth (the lip of a ramp, the edge of a drop), then along
        // the link to the far mouth; ViaMouth holds while the first leg is in flight.
        bool ViaMouth = false;
        // A `swim` hop: the first leg rises to (Nx, Ny, Nz), the surface above the near mouth; StartMs times the exit.
        bool Swim = false;
        uint32 StartMs = 0;
        float Nx = 0.0f;
        float Ny = 0.0f;
        float Nz = 0.0f;
        // A `use` hop (UseType != 0): the bot uses the object near mouth A (Nx, Ny, Nz), then waits (no spline)
        // until the server's script puts it at the far mouth (Tx, Ty, Tz) or UntilMs.
        uint8 UseType = 0;
        uint32 UseEntry = 0;
        bool HasGossip = false;
        uint32 GossipMenu = 0;
        uint32 GossipOption = 0;
        bool Used = false;
        uint32 NextTryMs = 0;
        std::string LastSummary;
        std::string LastFail;
    };

    /// One dungeon run: the group, the puller, the pack being fought and the
    /// run's own counters. Keyed by the group's guid in its `BotInstanceController`.
    struct Run
    {
        ObjectGuid Group;
        uint32 MapId = 0;
        uint32 DungeonId = 0;
        /// The instance the run is in (0 until a member is seen on the run's map), the join key of its
        /// structured-log rows.
        uint32 InstanceId = 0;
        /// The party's puller (its tank, by the finder's role or the
        /// specialization's - `BotLfgMgr::IsPartyTank`).
        ObjectGuid Tank;
        /// The pack the party is on: the living creatures of the cluster the
        /// puller opened on, and which of them are still alive (a death is the
        /// transition, so the kill is logged once).
        std::vector<ObjectGuid> Pack;
        std::map<ObjectGuid, bool> PackAlive;   // bot-state: owner Run
        /// The tank's trail out of combat, newest last, one point every `BOT_DUNGEON_TRAIL_STEP_YD`;
        /// the hold spot's candidates behind the pull point.
        std::deque<std::array<float, 3>> Trail;   // bot-state: owner Run
        uint32 Pulls = 0;
        uint32 Kills = 0;
        uint32 Deaths = 0;
        /// Every member's alive flag at its last observed tick: death is a
        /// transition, and it is observed from whoever is still alive.
        std::map<ObjectGuid, bool> Alive;   // bot-state: owner Run
        /// The *entry settle*: the run has just landed and
        /// waits for its party to arrive and show it is there before the tank
        /// walks or pulls anything. `Entry` is the phase itself (false for good
        /// once it releases); its clocks are `GatherState`'s `Entry*`.
        bool Entry = false;
        uint32 StartedMs = 0;
        /// The wipe latch (the wipe cascade, `WipeState`).
        bool Wipe = false;
        /// The run's own entrance (R5): the position the party was first seen at
        /// on this map, captured once per run. Never the instance script's
        /// `GetEntranceLocation()` - that is a `world_safe_locs` id nothing in this
        /// tree sets (map 34 has no script at all), which is exactly the dead
        /// accessor the reference had to replace with its own `inside_entrance_*`.
        uint32 EntranceMap = 0;
        float EntranceX = 0.0f;
        float EntranceY = 0.0f;
        float EntranceZ = 0.0f;

        // --- the ending phase (the finish half of) ------------
        //
        // The finder *completes* a dungeon by flipping every member to
        // `LFG_STATE_FINISHED_DUNGEON`, and it does so in the same tick as the
        // final encounter's killing blow (`LFGMgr::OnDungeonEncounterDone` ->
        // `FinishDungeon`). Standing the run down on that state - which is what
        // `IsDrivingRun` did - lost the kill that ended the dungeon (never
        // credited, never logged, its corpse never looted) and left the party
        // standing in the instance until the finder janitor tore the claim down.
        // The ending phase is the answer: the run keeps its own book instead, long
        // enough to credit, log and loot the last pack, and then takes every
        // member out of the finder group and out of the instance.
        bool Ending = false;

        // --- the compiled *dungeon* guide of this run's map -------------------------------------------------------
        //
        // A run whose instance map has a compiled dungeon guide (`bot_dungeon_guide`
        // -> `bot_guide_step.instance_map`) is *guide-driven*: the guide's boss
        // order and its `|goto` coordinates (already resolved to world points by
        // the compiler) decide where the puller takes the party, and the current
        // step's role-tagged `|tip` lines go to the members holding that role. A
        // map with no guide keeps the proximity pack finder - that is the control.
        bool Guided = false;
        BotGuideRoute const* Guide = nullptr;

        /// The kill book and the loot pass (BotDungeonMgr.cpp).
        struct KillBookState
        {
            /// The run's *kill book*: what the party actually
            /// killed in this instance, by guid - and not only what the puller
            /// committed to. `CreditKillBook` credits the book, so a boss the *assist*
            /// picked up is counted like one the pull opened on. `BookCounted` is what `run.Kills` has already
            /// credited - a creature that respawns under the party is reaped again but
            /// is still one kill - and `Lootable` is the credited corpses the party has
            /// not looted yet (the loot half of credit → loot → leave, on
            /// the corpses the book saw die rather than on the committed pack alone).
            struct BookEntry
            {
                uint32 Entry = 0;
                std::string Name;
            };
            std::map<ObjectGuid, BookEntry> Book;   // bot-state: owner Run
            std::set<ObjectGuid> BookCounted;   // bot-state: owner Run
            std::set<ObjectGuid> Lootable;   // bot-state: owner Run
            /// When the book last observed the party's surroundings and when the loot
            /// pass last ran (`BOT_DUNGEON_BOOK_SCAN_MS` /
            /// `BOT_DUNGEON_LOOT_INTERVAL_MS`). Both are per *run*, so a five-member
            /// party scans and loots once a second, not five times a tick.
            uint32 BookScanMs = 0;
            uint32 BookCreditTickMs = 0;   // the game time of the world tick the kill book was last credited in
            uint32 LootScanMs = 0;
        };
        KillBookState KillBook;

        /// The world tick each piece of the run's own bookkeeping last ran in (`BotRunTick::Stamp`): the first
        /// member to reach it in a world tick does it for the run (BotDungeonMgr.cpp).
        struct TickStamps
        {
            BotRunTick::Stamp Sync;         // SyncRun
            BotRunTick::Stamp Completion;   // UpdateCompletion
            BotRunTick::Stamp Pack;         // UpdatePack's pack liveness and clear
        };
        TickStamps Tick;

        /// The committed pack's clocks, the pull row's counts and the puller's holds (BotDungeonMgrPuller.cpp).
        struct PullState
        {
            bool PackClearedLogged = false;
            uint32 PackClearedMs = 0;
            /// When the current pack was pulled, for the close-in watchdog.
            uint32 PackStartedMs = 0;
            /// The close-in watchdog's clock. `PackIdleMs` is the time
            /// the party has made no progress on the current pack (reset every tick a member
            /// lost health or died; combat flags are true by construction); `PackLastTickMs` is the last tick that
            /// advanced it (0 after a wipe or the puller's death, so that time is not
            /// counted); `PackEngaged` says a member was ever fought; `PackWalkClear`
            /// says the guided walk's clear-the-way pick chose the pack.
            uint32 PackIdleMs = 0;
            uint32 PackLastTickMs = 0;
            bool PackEngaged = false;
            /// Last tick's health of each pack member: the close-in clock resets only
            /// when one of these drops or a member dies (progress on the pack).
            std::map<ObjectGuid, uint64> PackHealth;   // bot-state: owner Run
            bool PackWalkClear = false;
            /// The pack is a ranged pull (`RangedPullHead`): the tank taunted it from where it stands and holds there; the
            /// pack's idle timeout gives it up.
            bool PackRanged = false;
            /// The controller's walk plan of the pull (`BotPullApproachOrders`): the committed pull asks for it
            /// (`Asked`, the puller holds), the controller plans its legs (`Planned`) and issues the current leg to the
            /// puller as a pull-walk order. Leg 0 opens the pull; on a chained pull each further leg draws one more
            /// creature of the gather. A leg's waypoints keep its walk out of the aggro radius of every creature the pull
            /// does not take.
            enum class WalkPlanState : uint8 { None, Asked, Planned };
            struct WalkLeg
            {
                ObjectGuid Target;
                uint32 Entry = 0;
                uint64 Spawn = 0;
                std::vector<BotPullApproach::WalkPoint> Waypoints;
                bool Replanned = false;     // the leg's way was planned again from where the puller stood
                bool Drawn = false;         // the leg's creature was drawn from range (the puller's taunt)
                std::vector<ObjectGuid> Members;    // the rest of the leg's pack: drawn with it (assistance, a formation)
                bool Deferred = false;      // the leg had no way round while the drawn creatures fought: moved to the end once
                uint32 DrawFailedMs = 0;    // the puller's last refused draw of the leg's creature (the next try waits a second)
                bool StandOwn = false;      // a `Party` stand's own pack: the gather's last legs, never drawn early from range
            };
            WalkPlanState Walk = WalkPlanState::None;
            uint32 WalkAskedMs = 0;
            ObjectGuid WalkHead;
            bool WalkChainAllowed = false;  // the commit allows a chained gather (no member was fighting)
            bool WalkGather = false;        // the plan gathers a chained pull (`Chain.ChainGathering` from the plan on)
            bool WalkRegroup = false;       // every creature is drawn: the puller brings the pack to the members' wait point
            uint32 WalkCollapseMs = 0;      // the puller stands at the wait point for the pack to close on it since then (0: not yet)
            uint32 WalkCollapseTurns = 0;   // the puller's turns to face the pack while it closes (`BotPullApproachOrders::Collapse`)
            std::string WalkStopWhy;        // the gather stopped drawing before its last creature (timeout, tank_health; empty: it drew every one)
            ObjectGuid WalkCarryBoss;       // a carry gather: the boss the regroup brings the pack to, then pulls
            std::vector<WalkLeg> WalkLegs;   // bot-state: owner Run
            uint32 WalkLegIdx = 0;
            uint64 WalkOrder = 0;           // the open pull-walk order of the current leg (0: none)
            uint32 WalkHoldSinceMs = 0;     // the current leg has had no way round since then (0: it has one)
            uint32 WalkCheckMs = 0;         // the controller's last check of the current leg's way
            uint32 WalkSecureSinceMs = 0;   // the puller works the drawn creatures it does not hold yet since then (0: it walks)
            uint32 WalkSecureSpentMs = 0;   // the gather's time spent working drawn creatures
            uint32 WalkSecureLeg = 0;       // the leg (index + 1) `WalkSecureLegSpentMs` belongs to
            uint32 WalkSecureLegSpentMs = 0;
            /// Creatures seen fighting the party during the current pull that are not in `Pack` (one
            /// `Group.pull.add` row each).
            std::set<ObjectGuid> AddsSeen;   // bot-state: owner Run
            /// The pull row's `linked` (the one-hop group over the head's pool, MaxPackSize ignored) and
            /// `linked_puller_pool` (the same rule over the puller-limited candidates).
            uint32 PackLinked = 0;
            uint32 PackLinkedPuller = 0;
            std::set<ObjectGuid> EngagedSeen;   // the creatures that have attacked a member in the current fight (Group.pull.engaged); bot-state: owner Run
            uint32 NoPackLogMs = 0;
            /// The engaged hold: when the run began holding its walk and
            /// its next pull because creatures were still fighting the party and none
            /// of them was one the puller could open on, and whether its bound
            /// (`Bot.Dungeon.PullTimeoutSeconds`) has been spent and said.
            uint32 EngagedHoldSinceMs = 0;
            bool EngagedHoldGaveUp = false;
            // The boss-room hold (`PickBossRoomTrash` refused by the density gate): since when, and whether its bound ran out.
            uint32 BossRoomHoldSinceMs = 0;
            bool BossRoomHoldGaveUp = false;
            /// The guide order whose boss pull `LogBossPullTrash` has written (UINT32_MAX: none).
            uint32 BossPullTrashOrder = UINT32_MAX;
            /// The next boss of the guide (the cooldown reserve's question, `NextBossOf`), refreshed by the puller every
            /// `BOT_DUNGEON_NEXT_BOSS_REFRESH_MS`: whether one is left, its entry and where it stands (the live creature,
            /// else its kill step's point; `NextBossHasPoint` false when neither is on the run's map).
            bool NextBossKnown = false;
            bool NextBossHasPoint = false;
            uint32 NextBossEntry = 0;
            float NextBossX = 0.0f;
            float NextBossY = 0.0f;
            uint32 NextBossRefreshMs = 0;
        };
        PullState Pull;

        /// The pack pick: refusals, the patrol gate, the ranged pull and the reach caches (BotDungeonMgrPackPicker.cpp).
        struct PickState
        {
            /// The pull candidates passed over since the last `Group.pull.pull` row, per reason (the per-tick
            /// `passes over` refusals write no row of their own; their counts go on the next pull row).
            mutable std::map<std::string, uint32> PullRefused;
            /// The patrols and wanderers `PatrolGate` refused to pull first, so each refusal is written once per run.
            std::set<ObjectGuid> PatrolFirstRefused;   // bot-state: owner Run
            /// The patrol the pull waits on (`PatrolGate` case a), since when, its last evaluation, and the
            /// roamers whose wait ended (away or gave up) for the pull about to commit; cleared when a pull commits.
            ObjectGuid PatrolWaitRoamer;
            uint32 PatrolWaitSinceMs = 0;
            uint32 PatrolWaitEvalMs = 0;
            uint32 PatrolWaitTotalSinceMs = 0;
            std::set<ObjectGuid> PatrolWaitDone;   // bot-state: owner Run
            std::set<ObjectGuid> PatrolInPack;   // bot-state: owner Run
            /// The head the current pick chose for a ranged pull, and the creatures a ranged pull was tried on (each once).
            ObjectGuid RangedPullTarget;
            std::set<ObjectGuid> RangedPullDone;   // bot-state: owner Run
            /// The ranged pull's sight point: a creature out of the puller's sight below its floor is taunted from a point on
            /// the puller's floor that sees it (`PickRangedPullPoint`); the tank walks there first (`RangedPullWalking`).
            ObjectGuid RangedPullPointTarget;
            float RangedPullX = 0.0f;
            float RangedPullY = 0.0f;
            float RangedPullZ = 0.0f;
            bool RangedPullWalking = false;
            uint32 RangedPullTryMs = 0;
            std::set<std::pair<ObjectGuid, std::string>> RangedPullRefusedLogged;   // bot-state: owner Run
            /// Creatures of walk-clear packs given up on during the
            /// current guide step; `PickNextPack(onTheWay)` passes over them.
            std::set<ObjectGuid> PullSkip;   // bot-state: owner Run
            /// Boss-room creatures `PickBossRoomTrash` found out of the puller's reach and named.
            std::set<ObjectGuid> BossRoomUnreachable;   // bot-state: owner Run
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
            std::map<ObjectGuid, HeadReachEntry> HeadReachCache;   // bot-state: owner Run
        };
        PickState Pick;

        /// The chained pull (BotDungeonMgrPullChain.cpp).
        struct ChainState
        {
            /// The chained pull being gathered (`bot_dungeon_pull_chain`): the tank walks to each of its spawns that is not
            /// fighting the party yet while the members wait at the stop point (where the pull opened); 0 = none.
            uint32 ChainId = 0;
            bool ChainGathering = false;
            uint32 ChainStartMs = 0;
            float ChainStopX = 0.0f;
            float ChainStopY = 0.0f;
            float ChainStopZ = 0.0f;
            ObjectGuid ChainTarget;
            uint32 ChainTargetSinceMs = 0;
            /// The tank's walk since the gather began (a point every `BOT_DUNGEON_CHAIN_TRAIL_STEP_YD`, the stop point first),
            /// and the point of it the members wait at: the newest one far enough behind the tank and outside every creature
            /// not fighting the party; the members walk the trail up to it.
            std::vector<Position> ChainTrail;   // bot-state: owner Run
            Position ChainWait;
            /// The party fights a gathered chained pull: set at the gather's end, cleared with the pack.
            bool ChainFighting = false;
            uint32 ChainWaitIdx = 0;
            uint32 ChainWaitMs = 0;
            std::set<uint32> ChainsDone;   // bot-state: owner Run
            std::set<ObjectGuid> ChainSkipped;   // bot-state: owner Run
            /// The chain's creatures in the gather's order (`bot_dungeon_pull_chain.ordinal`): the tank walks to the first of
            /// them not fighting the party yet; a creature of the committed pack outside the chain comes after them, nearest first.
            std::vector<ObjectGuid> ChainOrder;   // bot-state: owner Run
            /// The gather's stand (`ChainStandOf`): its kind and, for a `Party` stand, its spot.
            ChainStandKind StandKind = ChainStandKind::None;
            Position StandPos;
            /// A `Party` stand's tags: the creatures the tagger draws (in the guide's order) and the tagger.
            std::vector<ObjectGuid> Tags;   // bot-state: owner Run
            ObjectGuid Tagger;
            ObjectGuid TagTarget;
            uint32 TagSinceMs = 0;
            /// Tag creatures the tagger hands back to the puller (it is attacked before it reached them): the puller's legs.
            std::vector<ObjectGuid> TagsHandback;   // bot-state: owner Run
            /// The stand's start (`BotPullApproachOrders::Collapse`, `getMSTime`; 0: not reached since the chain began): the lust
            /// lane's keystone lust qualifies there when the chain holds a `lust` route pull, and the rotation gate `stand_ms`
            /// counts from it.
            uint32 StandAtMs = 0;
            /// The tank's step out of a pile of ground areas while it holds a gathered pack (`TankHoldsSpotLocked`): the
            /// spot, while the step runs, and the last step's start.
            Position GroundStep;
            bool GroundStepping = false;
            uint32 GroundStepMs = 0;
            /// The gather ring's last refused cast (`GatherRing`): the next try waits `GATHER_RING_RETRY_MS`.
            uint32 RingFailedMs = 0;
        };
        ChainState Chain;

        /// The pull route the run follows (BotDungeonMgrRoute.cpp, `bot_dungeon_route_pull`).
        struct PullRouteState
        {
            /// The run difficulty the route was last resolved for (`BotDungeonRoute::RunDifficulty`; 0 = never) and its
            /// route (null = the map has none for it: every pack is pulled as before).
            uint32 Difficulty = 0;
            std::shared_ptr<BotDungeonRoute::Route const> Route;
            /// The route pull and the head the last `route` pick chose (0 / empty = none yet).
            uint32 LastPull = 0;
            ObjectGuid LastHead;
            /// The creatures a pick walked past because they are off the route, each named once.
            std::set<ObjectGuid> WalkedPast;   // bot-state: owner Run
            /// The keystone level of the run (0: no challenge mode), read with the route.
            uint32 KeyLevel = 0;
        };
        PullRouteState PullRoute;

        /// The carry lane's decisions (`BotCarryOrders`, route pulls carried into a boss's pull: `route ... into BOSS`),
        /// read by the pickers, the pull walk, the target lane and the members.
        struct CarryState
        {
            /// When the lane last decided (getMSTime(); 0 = never).
            uint32 PlanMs = 0;
            /// Per carry boss entry read so far: the boss while it can be pulled (empty: it waits).
            std::map<uint32, ObjectGuid> Ready;   // bot-state: owner Run
            /// The creatures that wait, walked past, until their boss can be pulled: the carried pulls' creatures, the
            /// creatures standing beside them (a pull of one would wake the carried pack), and the pulls deferred because
            /// the walk to them has no way round a waiting creature. Rebuilt on each decision.
            std::map<ObjectGuid, uint32> Waiting;   // bot-state: owner Run (creature -> the carry boss entry it waits for)
            /// The carry bosses that fought the party or died: their carried and deferred pulls wait no more.
            std::set<uint32> Done;   // bot-state: owner Run
            /// The carry bosses the puller does not pull yet (a carried pull of it still lives, not gathered), and since when
            /// each has been ready while held (the hold is bounded).
            std::set<uint32> HeldBosses;               // bot-state: owner Run
            std::map<uint32, uint32> ReadyHeldMs;      // bot-state: owner Run
            /// Route pulls deferred behind a carry: route pull number -> the carry boss entry. They wait until that boss
            /// fights the party or is dead.
            std::map<uint32, uint32> Deferred;   // bot-state: owner Run
            /// The waiting creatures named as woken before their boss could be pulled (one row each), and the neighbours
            /// named as waiting.
            std::set<ObjectGuid> Woken;       // bot-state: owner Run
            std::set<ObjectGuid> Named;       // bot-state: owner Run
            /// The boss a carry gather brings its creatures to and the creatures it drew (the target lane's carried adds
            /// while the boss fight lasts), and the drawn creatures the members do not hit yet (still far from the boss).
            ObjectGuid Boss;
            std::set<ObjectGuid> Carried;     // bot-state: owner Run
            std::set<ObjectGuid> HeldDamage;  // bot-state: owner Run
        };
        CarryState Carry;

        /// The tank's hold spot and the sight pull (BotDungeonMgrTankSpot.cpp).
        struct SpotState
        {
            /// The hold spot the tank picked when the current pack was pulled: where it holds the fight
            /// (no un-engaged hostile's aggro radius reaches it), when the pack was first seen fighting the party
            /// (`HoldOpenedMs`, the wait's start), and the rows' throttles.
            bool HoldSpotSet = false;
            float HoldX = 0.0f;
            float HoldY = 0.0f;
            float HoldZ = 0.0f;
            uint32 HoldOpenedMs = 0;
            bool HoldReturnLogged = false;
            /// The spot wait's approach test: the target it watches, when that target last came
            /// `BOT_DUNGEON_HOLD_SPOT_COME_YD` closer to the spot, its closest distance to the spot so far, and the
            /// target the wait was given up for because it was not coming.
            ObjectGuid HoldComeTarget;
            uint32 HoldComeSinceMs = 0;
            float HoldComeBestYd = 0.0f;
            ObjectGuid HoldNotComingTarget;
            /// The unsafe-target hold's bound: the target held against, when the hold on it began, its
            /// closest distance to the tank so far, and the target the hold was released for.
            ObjectGuid HoldTarget;
            uint32 HoldTargetSinceMs = 0;
            float HoldTargetBestYd = 0.0f;
            ObjectGuid HoldReleasedTarget;
            /// The target whose unsafe hold was kept past `BOT_DUNGEON_UNSAFE_HOLD_MS` because the aggro radius it
            /// stands in is an encounter boss's (one `hold_spot result=kept_boss` row per target).
            ObjectGuid HoldBossKeptTarget;
            /// The target the tank chases through the melee gate because the point it stands on plus the party's
            /// spread is inside an encounter boss's aggro radius (`hold_spot result=kept_boss then=melee_gate`).
            ObjectGuid HoldGateTarget;
            /// The sight pull (`TankSightPull`): the target whose melee points are all inside an encounter boss's
            /// aggro radius, the phase (1 taunt: the tank waits for the target to turn on it; 2 moving: the party stands on
            /// the point out of the target's sight), the point, when the pull started / its phase began / the tank last
            /// asked for it, the targets a pull ended for in this pull (one each), and each member's own point near it.
            ObjectGuid SightTarget;
            uint8 SightPhase = 0;
            float SightX = 0.0f;
            float SightY = 0.0f;
            float SightZ = 0.0f;
            uint32 SightStartMs = 0;
            uint32 SightPhaseMs = 0;
            uint32 SightSeenMs = 0;
            uint32 SightTestMs = 0;
            float SightSpreadYd = 0.0f;   // the spread the pull's start, stop and end test the target's point with
            std::set<ObjectGuid> SightDone;   // bot-state: owner Run
            std::map<ObjectGuid, std::array<float, 3>> SightMemberSpot;   // bot-state: owner Run
        };
        SpotState Spot;

        /// The movement gates and the dungeon gate (BotDungeonMgrMoveGate.cpp).
        struct GateState
        {
            std::map<ObjectGuid, std::pair<uint32, uint32>> PetRefusedBy;   // bot-state: owner Run - pet -> (last row ms, refusals since)
            uint32 MoveRefusedLogMs = 0;
            /// Per member, the last `Group.pull.move_refused` / `Group.pull.open_refused` row's time and the
            /// refusals counted since it (the rows are throttled per member, the count is not lost).
            std::map<ObjectGuid, std::pair<uint32, uint32>> MoveRefusedBy;   // bot-state: owner Run
            std::map<ObjectGuid, std::pair<uint32, uint32>> OpenRefusedBy;   // bot-state: owner Run
            /// Creatures a member's or a member's pet's spell opened on outside the pack (one
            /// `Group.pull.area_hit` row each, for the run).
            std::set<ObjectGuid> OpenHitSeen;   // bot-state: owner Run
            /// The dungeon gate in progress (`bot_dungeon_gate`): the spawns of the gate's entries on the map
            /// (built once), the ones used or given up (key = type << 56 | spawn id), the chosen one, the gate bosses whose
            /// done row is written, and the use in flight.
            struct GateSpawn { uint64 Key = 0; uint8 Type = 0; uint32 Entry = 0; uint32 UseIdx = 0; float X = 0, Y = 0, Z = 0; };
            std::vector<GateSpawn> GateSpawns;
            uint32 GateBuiltBoss = 0;
            std::set<uint64> GateUsed;
            std::map<uint64, uint32> GateFails;
            std::set<uint32> GateDoneLogged;
            std::set<uint32> GateGaveUp;
            uint64 GateCur = 0;
            float GateBest = 0.0f;      // the puller's best 2D distance to the chosen spawn
            uint32 GateBestMs = 0;      // when it last improved by a yard or more
            uint32 GateStartMs = 0;
            uint32 GateSettleMs = 0;
            uint32 GateTryMs = 0;
            uint32 GateMoveMs = 0;
            uint32 GateUses = 0;
            int32 GateLastWs = 0;       // the gate's world state at its last rise: a rise is progress for the stall clock
            std::map<ObjectGuid, uint32> GateHeldWalkMs; // bot-state: owner Run - a held use: when each member was last sent walking to the spawn
            std::map<ObjectGuid, uint32> GateHeldUsers; // bot-state: owner Run - a held use: the member that started it and its click spell
            bool GateHeld = false;
            /// The boons (`bot_dungeon_boon`), decided by the controller (`BotBoonOrders`): the spawns of each boon entry
            /// on the map (built once per entry), the ones given up, the tries per spawn, the chosen one and the puller's
            /// best distance to it; whether the party needs a boon before its next pull, for which guide order, which
            /// boon and spawn, and when the next use may be ordered. The puller writes its walk's clocks.
            std::map<uint64, std::vector<GateSpawn>> BoonSpawns;   // key = type << 56 | entry
            std::set<uint64> BoonGaveUp;
            std::map<uint64, uint32> BoonTries;
            std::set<uint64> BoonLogged;        // boons whose `none_can_use` row is written
            uint64 BoonCur = 0;
            float BoonBest = 0.0f;
            uint32 BoonBestMs = 0;
            bool BoonActive = false;
            uint32 BoonStepOrder = 0;
            DungeonBoon BoonPick;
            GateSpawn BoonSpawn;
            uint32 BoonLacking = 0;
            uint32 BoonRetryMs = 0;
            uint32 BoonMoveMs = 0;
            uint32 BoonActMs = 0;       // the last tick the puller walked to the boon: its stall clock runs only then
            ObjectGuid BoonGuard;       // the route creature the boon last waited for (`BotPullApproachOrders::RouteGuard`)
            /// A chained gather's party stand beside a boon spawn (`BotBoonOrders`): the chain whose stand formed there and
            /// its spot, latched at the collapse; while that chain's gather or fight lasts the boon is used in the fight.
            uint32 BoonStandChain = 0;
            Position BoonStandPos;
            bool BoonAtStand = false;
        };
        GateState Gates;

        /// The tank's use link (BotDungeonMgrNavLink.cpp).
        struct NavState
        {
            /// The use link the run's tank last started to use, and when.
            uint32 TankUseLinkId = 0;
            uint32 TankUseLinkMs = 0;
        };
        NavState Nav;

        /// The party gather and hold, the human leash and the entry settle (BotDungeonMgrHold.cpp).
        struct GatherState
        {
            /// When each member was last seen dead, so the next pull waits its corpse
            /// recovery out - and only that (`BOT_DUNGEON_RECOVERY_HOLD_MS`). Written on the
            /// death transition, erased the tick the member is alive again.
            std::map<ObjectGuid, uint32> RecoveringSinceMs;   // bot-state: owner Run
            /// True/False = what the last cohesion line said, -1 = nothing said yet.
            int8 Gathered = -1;
            uint32 CohesionLogMs = 0;
            uint32 WaitLogMs = 0;
            /// The last `Group.lead.sight` row (the core's one-way, M2-blocked line of sight and the shared
            /// two-way eye test disagreeing on a member), throttled per run.
            uint32 SightLogMs = 0;
            /// The two-way eye test from the run's tank to each member (`PartyGathered`) within one world tick, keyed by
            /// the exact positions and eye heights of both: the cohesion row and the gather hold ask the same question in
            /// the tank's tick, and the second answers from this.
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
            struct GatherClock
            {
                uint32 SinceMs = 0;     // when this hold began; 0 = not holding
                uint32 AskedMs = 0;     // the last tick that asked it (a gap past BOT_DUNGEON_GATHER_HOLD_GAP_MS is a new hold)
                bool TimedOut = false;  // its bound has been spent and said
            };
            GatherClock WalkGather;
            GatherClock PullGather;
            GatherClock LinkGather;
            /// While the `use` link hold runs, each living member's nearest distance to the anchor (3D) and when it
            /// was last cut by BOT_DUNGEON_USE_LINK_GAIN_YD: a member still gaining keeps the hold past its bound.
            struct LinkHoldGain
            {
                float BestYd = 0.0f;
                uint32 BestMs = 0;
                float X = 0.0f, Y = 0.0f, Z = 0.0f;   // where it stood when it last moved BOT_DUNGEON_USE_LINK_MOVE_YD
                uint32 MovedMs = 0;
            };
            std::map<ObjectGuid, LinkHoldGain> LinkHoldBest;   // bot-state: owner Run
            /// A gather hold's members beyond the gather radius: each one's best distance to the holding anchor and when it
            /// last cut it (`GatherHold`'s straggler recovery).
            std::map<ObjectGuid, LinkHoldGain> RegroupGain;   // bot-state: owner Run
            /// The walk hold's members beyond the gather radius, out of combat, with no walk of their own to the anchor and no
            /// nav-link approach, and when each was last probed (`GatherHold`): the walk does not wait for them, the follow
            /// layer's bounded teleport brings them.
            struct RegroupProbe
            {
                uint32 Ms = 0;
                bool Stranded = false;
            };
            std::map<ObjectGuid, RegroupProbe> RegroupStranded;   // bot-state: owner Run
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
            std::map<ObjectGuid, std::pair<float, float>> EntrySeen;   // bot-state: owner Run
        };
        GatherState Gather;

        /// The first gather, the pre-pull and the healers' ready hold (BotDungeonMgrPrep.cpp).
        struct PrepState
        {
            /// The run's first gather: the members walking to an instance-entry questgiver (guid -> when the walk began),
            /// the members whose entry quests are finished or given up, and the bounded first-pull hold.
            std::map<ObjectGuid, uint32> EntryQuestWalks;   // bot-state: owner Run
            std::set<ObjectGuid> EntryQuestDone;   // bot-state: owner Run
            uint32 EntryQuestHoldSinceMs = 0;
            bool EntryQuestTimedOut = false;
            /// When each member last looked for a carried flask to use out of combat (guid -> getMSTime).
            std::map<ObjectGuid, uint32> FlaskCheckMs;   // bot-state: owner Run
            /// The members whose drinks the run has looked at once (`SupplyDrinks` at the run's first tick on the map).
            std::set<ObjectGuid> DrinkChecked;   // bot-state: owner Run
            /// The pre-pull phase of a boss pull (`PrePullHolds`): the boss, when the countdown began and ends (getMSTime),
            /// the moment the members' openers are timed to land (just after the end), and the boss
            /// whose countdown has run (its pull goes ahead; a new boss starts a new countdown).
            ObjectGuid PrePullBoss;
            uint32 PrePullStartMs = 0;
            uint32 PrePullEndMs = 0;
            uint32 PrePullLandMs = 0;
            ObjectGuid PrePullDone;
            /// A countdown on a boss the guide walks into (`PrePullWalkIn`): the members walk to the edge of the un-engaged
            /// creatures' aggro radii toward the kill step's point (`PrePullCentreX/Y`), on the side the puller holds
            /// (`PrePullHoldX/Y/Z`), one spot each (`PrePullSpots`, `PrePullOwnsMovement`).
            bool PrePullWalkIn = false;
            float PrePullCentreX = 0.0f;
            float PrePullCentreY = 0.0f;
            float PrePullHoldX = 0.0f;
            float PrePullHoldY = 0.0f;
            float PrePullHoldZ = 0.0f;
            std::map<ObjectGuid, std::array<float, 3>> PrePullSpots;   // bot-state: owner Run
            /// The boss whose pre-pull waits for the members' combat to end, and since when.
            ObjectGuid PrePullSettleBoss;
            uint32 PrePullSettleMs = 0;
            /// The party's conjured objects at the run's first
            /// gather. `ConjurePlaced` is the object each placer put down for the run
            /// (placer guid -> what it placed), recorded once and only while the run
            /// has opened no pull. `ConjureTaken` is each (member, object) take that
            /// raised the member's count of the object's item; `ConjureWalks` the
            /// takes in progress (the member walks to the object, uses it and waits
            /// for the item); `ConjureRetryMs` when a (member, object) use that gave
            /// nothing may be tried again. `ConjureHoldSinceMs`/`ConjureTimedOut` are
            /// the bounded first-pull hold (`Bot.Dungeon.ConjureHoldSeconds`).
            struct ConjurePlacement
            {
                ObjectGuid Object;
                uint32 Entry = 0;
                uint32 Item = 0;
                std::string PlacerName;
            };
            struct ConjureWalk
            {
                ObjectGuid Object;
                uint32 Entry = 0;
                uint32 Item = 0;
                uint32 Baseline = 0;
                uint32 SinceMs = 0;
                uint32 UsedMs = 0;
                std::string PlacerName;
            };
            std::map<ObjectGuid, ConjurePlacement> ConjurePlaced;   // bot-state: owner Run
            std::set<std::pair<ObjectGuid, ObjectGuid>> ConjureTaken;   // bot-state: owner Run
            std::map<ObjectGuid, ConjureWalk> ConjureWalks;   // bot-state: owner Run
            std::map<std::pair<ObjectGuid, ObjectGuid>, uint32> ConjureRetryMs;   // bot-state: owner Run
            uint32 ConjureHoldSinceMs = 0;
            bool ConjureTimedOut = false;
            /// The bounded between-pulls hold for the healers' `ready` (`HealerReadyHolds`): when it began, and the
            /// pull count it was spent for (a spent hold does not hold again until the next pull opens).
            uint32 HealerHoldSinceMs = 0;
            uint32 HealerHoldSpentPull = std::numeric_limits<uint32>::max();
            /// The pull number the `Waiting:` held line was announced for, and whether its ready/pulling-anyway end was.
            uint32 HealerAnnouncedPull = std::numeric_limits<uint32>::max();
            bool HealerAnnounceEnded = false;
            /// A wipe closed with the pulled pack still committed: the puller's re-open on it waits (bounded) for the
            /// healers like a fresh pull does, once.
            bool HealerHoldReopen = false;
            /// The pull number a healer that regains no mana (no drink carried, none up) was last logged as not held for.
            uint32 HealerDryLoggedPull = std::numeric_limits<uint32>::max();
        };
        PrepState Prep;

        /// The keystone start of a run on Mythic difficulty, decided by the controller (`BotKeystoneOrders`): `KeyPhase` is
        /// a `KeystonePhase`,
        /// `KeyHolder` the member whose Mythic Keystone is for this dungeon, `KeyFont` the instance's Font of Power,
        /// `KeyChallengeMode` / `KeyLevel` the keystone's dungeon and level, `KeyPhaseMs` when the current phase began,
        /// `KeyCountdownEndMs` when the leader's countdown ends, `KeyLogMs` the throttle on the gather line and
        /// `KeyReady` the members that answered the leader's ready check.
        struct KeystoneState
        {
            uint8 KeyPhase = 0;
            ObjectGuid KeyHolder;
            ObjectGuid KeyFont;
            uint32 KeyChallengeMode = 0;
            uint32 KeyLevel = 0;
            uint32 KeyPhaseMs = 0;
            uint32 KeyCountdownEndMs = 0;
            uint32 KeyLogMs = 0;
            /// When the gathered party began waiting for its healers to drink before the ready check (0: not waiting).
            uint32 KeyDrinkSinceMs = 0;
            std::set<ObjectGuid> KeyReady;   // bot-state: owner Run
            /// The members that answered the ready check, ready or not.
            std::set<ObjectGuid> KeyAnswered;   // bot-state: owner Run
            /// The gathered party's preparation (`BotDungeonPrepRules::KeystonePrep`, the lowest member's stage), when it
            /// began, when its current stage began, whether its bound ran out (the ready check then goes on), and how
            /// often a ready check with a member not ready sent the party back to prepare.
            uint8 KeyPrepStage = 0;
            uint32 KeyPrepSinceMs = 0;
            uint32 KeyPrepStageMs = 0;
            bool KeyPrepGaveUp = false;
            uint8 KeyRegathers = 0;
        };
        KeystoneState Keystone;

        /// The wipe latch's book (`BotRecoveryOrders`): the live roster count `SyncRun` keeps, the deaths inside the wipe
        /// window, and the run's wipes. The latch closes the tick the count crosses `Bot.Dungeon.WipeDeaths` and opens
        /// when the party has re-formed and resumes.
        struct WipeState
        {
            uint32 MembersOnMap = 0;
            uint32 DeadOnMap = 0;
            /// The timestamps (ms) of the run's deaths that fall inside the wipe
            /// window (`Bot.Dungeon.WipeWindowSeconds`) - the windowed death rate. Appended on every death transition and
            /// pruned to the window, so its size is the deaths inside it.
            std::deque<uint32> DeathTimes;
            uint32 WipeSinceMs = 0;
            /// How many wipes this run has taken (latch closures), for
            /// `Bot.Dungeon.WipeMaxRecoveries`.
            uint32 WipeRecoveries = 0;
        };
        WipeState WipeWatch;

        /// The death and wipe recovery, decided by the controller (`BotRecoveryOrders`): the cleared route the party
        /// walked (the leader's positions, a point every few yards), the regroup point the party re-forms at, and the
        /// resume test's clocks.
        struct RecoveryState
        {
            std::vector<std::array<float, 3>> Route;   // bot-state: owner Run
            /// A recovery holds the party: a member is down, running back, or the party regroups and tops up.
            bool Active = false;
            bool Wipe = false;              // the recovery is a wipe's
            uint32 SinceMs = 0;
            bool HasPoint = false;          // the regroup point below is set
            float X = 0.0f;
            float Y = 0.0f;
            float Z = 0.0f;
            uint32 RouteGoal = 0;           // the route point of the regroup (the route's size: none)
            uint32 GatheredMs = 0;          // every member stood at the point since then (0: not yet)
            uint32 CombatEndMs = 0;         // the living party left combat then (0: in combat, or never seen)
            uint8 Resume = 0xFF;            // the last resume state written (`BotRecoveryRules::Resume`)
            std::map<ObjectGuid, uint32> DeadSinceMs;   // bot-state: owner Run
            std::map<ObjectGuid, uint8> Call;           // bot-state: owner Run; each dead member's last call
            std::map<ObjectGuid, bool> Released;        // bot-state: owner Run; the members that released and run back
            std::map<ObjectGuid, bool> Holds;           // bot-state: owner Run; the members a run-back or regroup order moves
            std::map<ObjectGuid, std::array<float, 3>> DeathAt;   // bot-state: owner Run; where each member died
            uint32 Recoveries = 0;
            uint32 RunBackArrived = 0;
            /// The creatures of the wiped fight (the pull's pack and chain, the members' attackers at the wipe's call): the
            /// regroup point stays short of their homes, and a run-back waits while they still fight or walk home.
            std::vector<ObjectGuid> WipedPack;          // bot-state: owner Run
        };
        RecoveryState Recovery;

        /// The shelter phase (BotDungeonMgrShelter.cpp).
        struct ShelterState
        {
            /// The shelter phase (`UpdateShelter`): an instance hazard with shelters is running. `ShelterSeek` is on
            /// from the moment the run moves its members into shelter (the hazard's warning, its blowing, or the tank's
            /// lead before the warning) until the hazard has passed; `ShelterSeekCycle` is the hazard cycle that seek
            /// belongs to. `ShelterMembers` is each member's shelter for the current seek. `ShelterLeadMs` is how long
            /// before the hazard the seek starts, from the tank's walk to its nearest shelter. `ShelterGate*` is the
            /// tank's last decision on leaving its shelter in the calm (`ShelterLeaveHolds`).
            struct ShelterMember
            {
                int32 Index = -1;       // the shelter ellipse (-2: none reachable)
                uint32 Order = 0;
                float X = 0.0f;
                float Y = 0.0f;
                float Z = 0.0f;
                float PathYd = 0.0f;
                uint32 EtaMs = 0;
                uint32 PickedMs = 0;
                bool Arrived = false;
                bool HoldLogged = false;
                char const* Via = "";
            };
            bool ShelterActive = false;
            bool ShelterSeek = false;
            uint32 ShelterSeekCycle = 0;
            uint32 ShelterSeekSinceMs = 0;
            uint32 ShelterLeadMs = 0;
            uint32 ShelterLeadEvalMs = 0;
            uint32 ShelterLastPhase = 0xFF;
            std::map<ObjectGuid, ShelterMember> ShelterMembers;   // bot-state: owner Run
            uint32 ShelterGateEvalMs = 0;
            bool ShelterGateHold = false;
            bool ShelterGatePull = false;
            ObjectGuid ShelterGateTarget;
            uint32 ShelterGateLogMs = 0;
            int32 ShelterGateLogged = -1;
        };
        ShelterState Shelter;

        /// The run's start and end rows and the ending phase's clocks (BotDungeonMgr.cpp).
        struct EndState
        {
            /// How the run ended, latched where the end is decided (finished / finder_complete / wipe_policy /
            /// human_leash) and written on the run's one `Group.run.end` row when it closes; the last boss count the run
            /// read (`FullClear`).
            std::string EndedBy;
            uint32 BossDone = 0;
            uint32 BossTotal = 0;
            /// The run's `Group.run.end` row is written (at the departure, or at the close for a run whose party
            /// went without one).
            bool EndWritten = false;
            /// Since when no member of this all-bot run is the party's tank
            /// (`BotLfgMgr::IsPartyTank`, dead or alive); 0 while one is.
            uint32 TanklessSinceMs = 0;
            /// The run's start line is once-only.
            bool StartLogged = false;
            /// When the phase began (the tick the finished state was first seen).
            uint32 EndingMs = 0;
            /// The finder departure (and the return home) has been started for every
            /// member: the run has nothing left to do but close and write its summary.
            bool Departed = false;
            /// *Why* the ending phase started, in its own words - carried into the run's
            /// summary and into the finder departure's reason. A full clear (the run's
            /// own decision) and the finder's own completion (the
            /// fallback, and the bound below) are different facts and the record has to
            /// say which one happened.
            std::string EndingReason;
            /// When the *finder's* own completion signal was first seen: the final
            /// encounter's killing blow flips every member to `FINISHED_DUNGEON`. It is
            /// no longer the trigger - a run whose final encounter died first keeps
            /// clearing - but it is the clock for `Bot.Dungeon.CompletionGraceSeconds`,
            /// the bound on a full clear that never comes.
            uint32 FinderFinishedMs = 0;
            /// The "keeps advancing" line is once per run.
            bool FinderFinishedLogged = false;
        };
        EndState End;

        /// The guide walk's cursor, clocks and caches (BotDungeonMgrGuideWalk.cpp).
        struct WalkState
        {
            /// The route anchor the last `lead.drive result=advancing` row named.
            std::string DriveAnchorLogged;
            std::set<std::pair<uint32, uint32>> GuidePathKeptLogged;   // (order, waypoint) kept from a `passed` skip, logged once

            bool GuideResolved = false;
            /// The `step_order` the party is working on.
            uint32 GuideOrder = 0;
            /// How many of the instance's bosses were DONE when `SeedGuideFromBosses` last ran (UINT32_MAX = never).
            uint32 GuideSeedDone = UINT32_MAX;
            /// The order whose tactic lines have already been handed out.
            uint32 GuideTippedOrder = UINT32_MAX;
            /// The order a "walking to the guide point" line has already named, and
            /// when - so a long walk is stated on a transition and then periodically.
            uint32 GuideMoveLogOrder = UINT32_MAX;
            uint32 GuideMoveLogMs = 0;
            /// When the party first stood at the current step's point, for the steps
            /// whose outcome the run cannot observe (an event, a talk, a click): the
            /// step is given up on after `GUIDE_STEP_ARRIVE_HOLD_MS` so the run keeps
            /// moving instead of holding at a door for ever.
            uint32 GuideInPlaceMs = 0;
            /// Creature entries the run has killed, so a `kill` step the guide names
            /// is recognised as done.
            std::set<uint32> GuideKilled;
            /// The order the three give-up clocks below belong to; they reset when
            /// the run starts acting on a new one. `GuideStepMs` is when the run
            /// began acting on the order's step, `GuideProgressMs` when the walk to
            /// its point last got closer, and `GuideBestDistance` how close the party
            /// has got (0 = not measured yet). They are the bounded give-ups of
            /// A point the party cannot get any closer to, and a
            /// row with no point at all (a target-only `kill`), are both given up on
            /// after `Bot.Dungeon.GuideWalkTimeoutSeconds` - no guide row may hold
            /// the run for ever.
            uint32 GuideClockOrder = UINT32_MAX;
            uint32 GuideStepMs = 0;
            uint32 GuideProgressMs = 0;
            float GuideBestDistance = 0.0f;
            /// The guide walk's progress measures (BotTravelMgr::ReadWalkProgress: the 3D distance, the navmesh
            /// path left while the puller is off the point's floor); `GuideBestDistance` 0 restarts them.
            BotWalkGauge GuideGauge;
            /// The current step's point height (GuideStepZ): the floor sBotGuideMgr->ResolveCoordinate resolves
            /// at the step's point on the instance map, re-read every BOT_DUNGEON_GUIDE_Z_MS. One entry per row
            /// walked to (a step, or one of its `path` waypoints): the height, whether it is a floor to judge arrival on,
            /// the floor rule that chose it, and the height the last `Guide.step.point_z` row said (`Logged`).
            struct GuideZEntry
            {
                uint32 Ms = 0;
                float Z = 0.0f;
                bool HasZ = false;
                char const* Rule = "none";
                bool Logged = false;
                float LoggedZ = 0.0f;
            };
            mutable std::map<BotGuideStep const*, GuideZEntry> GuideZCache;
            /// A kill order whose named creature has no live spawn within `Bot.Dungeon.PullRange` of the guide's point
            /// is walked to and searched from its nearest live spawn (`SpawnAnchoredStep`): the order's row with
            /// that spawn's position, and the order and spawn it was made for (a stable address for the walk's caches).
            std::shared_ptr<BotGuideStep> KillAnchor;
            uint32 KillAnchorOrder = UINT32_MAX;
            ObjectGuid::LowType KillAnchorSpawn = 0;
            float KillAnchorZ = 0.0f;   // the anchored spawn's height: the anchor row's point is on its floor
            /// The `path` waypoint cursor of the step order `GuidePathOrder` (UINT32_MAX = none): the index of
            /// the next waypoint to walk, and when it became the one walked to. `GuideMoveTarget` is the row the walk's
            /// point move was issued for (a waypoint change re-issues it within one order).
            uint32 GuidePathOrder = UINT32_MAX;
            uint32 GuidePathIdx = 0;
            uint32 GuidePathMs = 0;
            uint32 GuidePathTickMs = 0;      // the last walk tick that moved the cursor (a gap restarts the measures)
            BotGuideStep const* GuideMoveTarget = nullptr;
            /// The guide rows (bot_guide_step.id) whose `|only if` the party fails (heroic tips on a normal run,
            /// and the reverse), evaluated once when the guide resolves: never acted on, never announced.
            std::set<uint32> GuideOnlyFalse;
            /// bot guid -> the last tactic line handed to it (inspectable state).
            std::map<ObjectGuid, std::string> MemberTips;   // bot-state: owner Run
        };
        WalkState Walk;

        /// The instance-route fallback (BotDungeonMgrGuideWalk.cpp).
        struct RouteState
        {
            // --- the instance-route fallback --------------------
            //
            // When the compiled guide has no actionable order left (or the map has
            // none at all) and `PickNextPack` finds nothing within
            // `Bot.Dungeon.PullRange`, the run advances along the instance route
            // instead of holding where it stands. The route is the authored
            // `bot_instance_route` rows of this map (a cursor) plus, where they run
            // out, the map-wide nearest live attackable spawn anchor.
            /// The ordinal of the first `bot_instance_route` row not yet consumed.
            uint32 RouteOrder = 0;
            /// The anchor the walk is currently on: a table row's ordinal, or a
            /// spawn's guid low word (`RouteKeyIsRow` says which). The clocks below
            /// belong to it and reset when it changes.
            ObjectGuid::LowType RouteKey = 0;
            bool RouteKeyIsRow = false;
            bool RouteKeySet = false;
            uint32 RouteProgressMs = 0;
            /// A NULL world_z anchor's floor (BotGuideMgr::NearestFloorAt) and when it was read (0 = not yet).
            float RouteFloorZ = 0.0f;
            uint32 RouteFloorMs = 0;
            /// The best of the route walk's progress measure in use (BotTravelMgr::WalkBestInUse; 0 = not measured, which
            /// restarts RouteGauge), never a flat 2D distance.
            float RouteBestDistance = 0.0f;
            BotWalkGauge RouteGauge;
            /// The last AdvanceRoute walk tick: a tick ROUTED_WALK_GAP_MS after it (a fight, a hold) restarts the measures.
            uint32 RouteTickMs = 0;
            /// When the walk to the current anchor last re-stated itself, so a long
            /// walk is neither silent nor one line per tick.
            uint32 RouteMoveLogMs = 0;
            /// The anchor key the last point move was issued for (the walk is
            /// re-issued only when this anchor changes, exactly as
            /// `WalkToGuideStep` keys its `samePath` on the step's own order - a
            /// point motion the destack sweep installed is not ours to keep).
            ObjectGuid::LowType RouteMoveKey = 0;
            bool RouteMoveKeySet = false;
            /// The spawn anchors this run has given up on (unreachable), so the
            /// nearest-live pick does not choose the same one for ever.
            std::set<ObjectGuid::LowType> RouteSkippedSpawns;   // bot-state: owner Run
        };
        RouteState Route;
    };

    /// The party's tank in `bot`'s run: the finder's role for this run, else the
    /// specialization's (`BotLfgMgr::IsPartyTank`). nullptr when `bot` is not in a
    /// driven run, or when the party has no tank at all - which is why a party
    /// with no tank advances nowhere, and says so.
    Player* ResolvePuller(Player* bot);

    /// Keep the run's map/dungeon/puller and its members up to date, count the
    /// deaths the party took, and log the run's start line once.
    void SyncRun(Player* bot, Run& run, uint32 now);

    /// The pack's own book: the "cleared the pack, moving to the next" line and
    /// the loot window that then ends the pack - plus the run's *kill book*
    ///, which is credited whatever pack is open.
    void UpdatePack(Player* bot, Run& run, uint32 now);

    /// Observe what the party is fighting into the run's kill book: every fightable creature of the instance within
    /// `Bot.Dungeon.KillBookRadius` of the run's march anchor is recorded once, by
    /// guid, with the entry and name it was first seen with. Throttled per run.
    void ScanKillBook(Player* bot, Run& run, uint32 now);

    /// Credit the book's dead creatures: `run.Kills`, the `killed '<name>'` line,
    /// the guide's own `GuideKilled` entry, and the loot list. This *is* the kill
    /// book - the committed pack is credited like anything else in the
    /// book, and the assist's own pickups with it.
    void CreditKillBook(Player* bot, Run& run);

    /// The party's own "everyone loots" over the book's credited corpses
    /// (`BotLootMgr::LootCreature`), throttled per run. A corpse the *assist's*
    /// fight left behind is looted like a pulled pack's, which is what makes the
    /// book's credit → loot → leave cover the last kill whatever killed it.
    void LootKillBook(Player* bot, Run& run, uint32 now);

    /// The finder's own completion signal: the `LFG_STATE_FINISHED_DUNGEON` every
    /// member is flipped to on the tick of the final encounter's killing blow. No
    /// longer the trigger of the ending phase (that is `FullClear`) - it is the
    /// fallback for a map whose instance script has no boss list, and the clock for
    /// `Bot.Dungeon.CompletionGraceSeconds`.
    bool IsRunFinished(Player* bot) const;

    /// Whether the run's dungeon is a *full clear*: every
    /// boss encounter the map's instance script knows is DONE, minus the ones the
    /// script summons - the map's `world.instance_event_summoned` rows, bosses
    /// whose creature no static spawn places and which a clientless party can never
    /// trigger. \a outDone, \a outTotal and \a outExcluded carry the numbers the
    /// decision was made on, for the log. False when the map's script has no boss
    /// list at all (the run cannot decide) and false while any required encounter
    /// is unfinished.
    bool FullClear(Player* bot, uint32& outDone, uint32& outTotal, uint32& outExcluded) const;

    /// The run's completion decision: a full clear minus
    /// the script's event-summoned bosses starts the ending phase. The finder's own
    /// completion is the fallback (a map with no boss list) and the clock for the
    /// grace that bounds a full clear that never comes, so a boss the party cannot
    /// reach cannot hold the instance for ever either.
    void UpdateCompletion(Player* bot, Run& run, uint32 now);

    /// One event-summoned boss of a map: the creature entry and the source that
    /// summons it (a script path and class, a `smart_scripts` row, or the reason
    /// the boss cannot be reached at all) - the provenance that makes the row
    /// checkable, the way every `local_sql_fixes` row carries its own.
    struct EventSummonedBoss
    {
        uint32 Entry = 0;
        std::string Source;
    };

    /// The event-summoned bosses of `mapId`, empty for a map with none.
    std::vector<EventSummonedBoss> const& EventSummoned(uint32 mapId) const;

    /// ... and their one-line rendering, for the completion lines: the map's own
    /// set, named, or the fact that the map has no row at all.
    std::string EventSummonedText(uint32 mapId) const;

    /// Start the ending phase: the run stops advancing but keeps its book alive, so
    /// the kill that completed the dungeon is still credited, logged and looted
    /// before the party leaves. \a reason is the completion's own words - it is
    /// what the summary and the finder departure carry.
    void EnterEnding(Player* bot, Run& run, uint32 now, std::string const& reason, char const* endedBy = "finished");

    /// The ending phase's own tick: hold while the last pack's loot window is
    /// open, then have every member leave the finder group and be returned out of
    /// the instance. The departure is started once - by whichever member ticks
    /// first after the wait is over.
    void UpdateEnding(Player* bot, Run& run, uint32 now);

    /// Whether `member` is still *in* `run`: on its map and in the finder's dungeon
    /// state, or - while the run is ending - in the finished state the core flips
    /// it to the moment the dungeon is completed. This is the question `LeaveRun`
    /// and `Update` close a run on.
    bool MemberStillInRun(Player* member, Run const& run) const;

    /// The puller's tick: keep it on a live pack member, or pick the next pack
    /// and open on it once the party is gathered. Returns true when this tick
    /// *left the run* (the human leash's own end): the caller
    /// must not touch \a run again - a member's next tick may close it.
    bool UpdatePuller(Player* bot, Run& run, uint32 now, bool movementOverridden);

    /// The puller's tick in its phases, called by `UpdatePuller` in this order. A phase that returns a
    /// `std::optional<bool>` ends the tick with that value when it holds one.
    struct PullDensity;
    struct PullPick;
    /// The tick's bookkeeping before any pull decision: the chain end, the dead or wiped puller (false: the tick
    /// ends), the engaged rows, the boss-pull trash row, the next boss for the cooldown reserve and the tank's trail.
    bool PullerPrelude(Player* bot, Run& run, uint32 now);
    /// A pack in hand: the close-in watchdog, the gather of a chained pull and the re-open on the pack.
    bool PullerFightPack(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// The holds before a pick: conjured objects, entry quests, the healers' ready line, the shelter and the
    /// pre-pull of a boss the guide walks into (true: the tick ends).
    bool PullerPrePickHolds(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// The pick: the engaged pull, the guided walk (`PullerGuideWalk`), the proximity finder and the route fallback.
    std::optional<bool> PullerPick(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);
    /// The guided run's next step and target from the compiled dungeon guide.
    std::optional<bool> PullerGuideWalk(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);
    /// The commit: the party hold, the shelter and patrol gates, the pre-pull, then the pack, its row and the open.
    bool PullerCommit(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick);
    /// The pick's throttled "held" row.
    void EmitPullHeld(Player* bot, Run& run, uint32 now, PullDensity const& density, char const* why, char const* heldBy,
        float range);
    /// The boss-room hold of a boss pull, bounded by `Bot.Dungeon.PullTimeoutSeconds` (true: the pull waits).
    bool BossRoomHolds(Player* bot, Run& run, uint32 now, bool movementOverridden, PullDensity const& density);

    /// The dead-end probe: where a chase the
    /// pathfinder cannot route freezes the bot (`ChaseMovementGenerator` stops on
    /// NOPATH, with no straight-line fallback, unlike the point move the march
    /// sites issue), no march emit site is ever reached and the crossing is never
    /// asked. This samples how long the bot has stood in place and, past the
    /// stall bound, asks `TryNavLinkCross` against the creature it cannot close on
    /// (or the guide point it is walking to). Returns true when a hop is committed
    /// and owns the tick.
    bool UpdateStallProbe(Player* bot, Run& run, uint32 now, bool movementOverridden);

    /// While \a bot has a hop in flight, own its tick: re-emit the straight
    /// spline on the re-emit cadence, and end the hop on arrival at the far mouth
    /// or on the deadline. A *hazard escape* or a *wipe*
    /// outranks the hop: it is dropped with one log line and the tick is handed
    /// back, so the hop can never overwrite a mechanic's spline or starve the
    /// wipe cascade. Returns true whenever a hop is (or was, this tick) in
    /// flight, so `UpdateBot` returns early and the march cannot stomp it.
    bool UpdateCross(Player* bot, uint32 now, bool movementOverridden, Run const& run);

    /// Drop every piece of \a guid's per-bot nav state: the
    /// hop in flight, the per-(bot, link) cooldown, the re-probe clock and the
    /// stall sample. Called from every path a bot can leave its run by - `LeaveRun`,
    /// `StopBot`, the dead-member tick, and `EndRun`'s own member sweep - so a bot
    /// cannot keep `IsCrossing()` true for good (which would freeze the follow
    /// layer for it in every later instance and refuse it every future hop).
    void ClearNavState(ObjectGuid guid);

    /// The tankless bound. An all-bot run in which no member of the group
    /// is the party's tank (`BotLfgMgr::IsPartyTank`) for `BOT_DUNGEON_TANKLESS_SECONDS`
    /// ends through the run's own departure (`BotLfgMgr::QueueLeaveDungeonRun`): it can
    /// never pull (`ResolvePuller`), and the bots are free to queue again.
    /// @return true when the run was left (`run` must not be touched again).
    bool UpdateTankless(Player* bot, Run& run, uint32 now);

    /// Whether an encounter is in progress on `bot`'s map (`InstanceScript::IsEncounterInProgress`): a wipe in an
    /// encounter disengages (`IsWipeRecovery`).
    bool EncounterInProgress(Player* bot) const;

    /// The *density gate*: the one decision both pull paths
    /// (the compiled guide's own target and the proximity finder) ask before a
    /// candidate is opened on. It replaces the room skip (`MaxPackSize`) as the
    /// reason a candidate is *passed over*, because that was a property of the
    /// room and never became false: at cap 6 a Stockade run passed over 95 693
    /// candidates in 951 s - `passes over 'Randolph Moloch' (entry 46383): its
    /// pack is 7 creature(s), over Bot.Dungeon.MaxPackSize = 6` 289x - and never
    /// reached Hogger.
    ///
    /// What it paces on instead is the party's *live* engagement, which is the
    /// reference mine's own pull segmentation (`Voidspark`'s `State_Idle.cpp`
    /// `pack_clear_0c = fightable_attackers_count() < 3 && near_real_hostiles < 4
    /// && hp_pct() > 35`):
    ///
    ///   * `Engaged` - fightable creatures already fighting the run's party -
    ///     is capped by `Bot.Dungeon.PullMaxEngaged` (the reference's 3): a party
    ///     that is already busy does not open the next pull;
    ///   * the *un-engaged* fightable hostiles around the candidate are capped by
    ///     `Bot.Dungeon.PullMaxNearby` (a bigger cap, the reference's
    ///     `near_real_hostiles`): the count falls as the room's trash dies, so a
    ///     crowded room opens *later* instead of never;
    ///   * the puller's own health floor is `Bot.Dungeon.PullMinHealthPct` (the
    ///     reference's 35 %): a hurt party does not open on a fresh room.
    ///
    /// Both counts and the health are live per tick, so the gate is re-evaluated
    /// as the fight goes on.
    struct PullDensity
    {
        /// Fightable creatures already attacking a member of the run's party on
        /// the run's map (the reference's `fightable_attackers_count()`).
        uint32 Engaged = 0;
        /// The puller's own health percent (the reference's `hp_pct()`).
        float HealthPct = 100.0f;
        uint32 MaxEngaged = 0;
        uint32 MaxNearby = 0;
        float MinHealthPct = 0.0f;
        /// The radius the density is measured in: the pull's own reach
        /// (`Bot.Dungeon.PackRadius`, the cluster the pull drags in).
        float Radius = 0.0f;
        /// The guids counted in `Engaged`, so the nearby scan can leave those out
        /// (they are already in the fight).
        std::set<ObjectGuid> EngagedGuids;   // bot-state: owner PullDensity
        /// How many candidates this measurement's gate has refused so far, so the
        /// caller can say *why* the run holds when the whole pick was passed over
        /// (mutable: the gate is a query, and this is its own tally).
        mutable uint32 Refused = 0;

        /// Why `candidate` may not be opened on right now - empty when it may.
        /// A candidate that is itself one of `EngagedGuids` is never refused: it
        /// is the fight the run is already in, not an addition to it.
        /// The reason names the count, the cap and the key that set it, so the
        /// run's log answers "why is the party not pulling" on its own.
        std::string Refusal(Player* bot, Creature const* candidate) const;
    };

    /// One pull decision of `UpdatePuller`: the density measured for it, and the target, pack and picker the pick chose.
    struct PullPick
    {
        PullDensity Density;
        std::vector<ObjectGuid> Pack;
        Creature* Target = nullptr;
        /// Which pull path chose `Target` (the pull row's `picker`).
        char const* Picker = "";
    };

    /// Measure the run's live engagement (the gate above) - once per pull
    /// decision, not once per candidate: the counts the gate reads are the same
    /// for every candidate of one tick.
    PullDensity MeasurePullDensity(Player* bot, Run const& run) const;

    /// The gate's own line, shared by both pull paths so `passes over` remains
    /// the one counter a run's log is read with: the candidate, its entry, and
    /// the gate's reason.
    void LogPullRefusal(Player* bot, Creature const* creature, std::string const& why) const;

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
    Creature* PickNextPack(Player* bot, Run& run, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, float range, bool onTheWay = false, uint32* densityRefused = nullptr,
        bool engagedOnly = false, std::vector<uint64> const* onlySpawns = nullptr);

    /// The pull route \a run follows now: the map's route of the run's difficulty (Mythic Keystone while the
    /// challenge mode exists), re-resolved when that difficulty changes; null when the map has none.
    BotDungeonRoute::Route const* RunRoute(Player* bot, Run& run);
    /// Whether the run walks past \a creature: it has a route and the creature is a spawn off it, no encounter boss and
    /// not fighting the party. Named once per creature (`Group.pull.route_skip`).
    bool RouteWalksPast(Player* bot, Run& run, Creature* creature);
    /// The next pack of the run's route: the first pending route pull (its guide kill reached, a spawn alive) with a
    /// living creature within `BOT_DUNGEON_ROUTE_RANGE_YD` that `PickNextPack` accepts as a head, its pack limited to
    /// the route. \a densityRefused counts the density gate's refusals (the caller holds instead of walking on).
    Creature* PickRoutePull(Player* bot, Run& run, PullDensity const& density, std::vector<ObjectGuid>& outPack,
        uint32& densityRefused);

    /// Before the pull commits on \a target, a patrol (its waypoint path) or a wanderer (its wander area) that
    /// reaches the planned fight (the tank's spot with `BOT_DUNGEON_PARTY_SPREAD_YD`, or the head) and is un-engaged and
    /// not in \a pack: (b) pulled alone first (`Group.pull.patrol_first`; \a target and \a pack become it and its
    /// formation) when its `LinkedPack` is only its formation, no other un-engaged creature's aggro or assist radius
    /// covers it, the tank's spot or the tank's walk to it, and the tank reaches it; else (a) the pull waits
    /// (`Group.pull.patrol_wait` begin, then end `away` / `gave_up`) until the patrol walks away out of reach with an
    /// estimated walk back of at least `BOT_DUNGEON_PATROL_WAIT_RETURN_MS` plus `..._PER_MEMBER_MS` per pack member,
    /// at most `BOT_DUNGEON_PATROL_WAIT_MAX_MS`. A wanderer (no path to walk away along) that cannot be pulled alone
    /// is added to \a pack (`patrol_wait result=in_pack`). False = hold this tick (the caller anchors the tank).
    bool PatrolGate(Player* bot, Run& run, PullDensity const& density, Creature*& target, std::vector<ObjectGuid>& pack,
        char const* picker, uint32 now);

    /// A creature that walks a waypoint path (its own, or its formation leader's) counts as reachable only
    /// when the puller's path reaches every node of that path: the pull opens combat at any distance the tick it picks,
    /// so a reach test of where a patrol stands at that instant says nothing about where it walks next. True for a
    /// creature that walks no path. The verdict is kept per path id in `run.Pick.PatrolReachCache`.
    bool PatrolReachable(Player* bot, Run& run, Creature* creature) const;

    /// The pack members the pull commits to that the puller cannot reach (`PickNextPack`'s reach test, and
    /// `PatrolReachable`) are left out of \a pack, each counted on the pull row as `refused.member_unreachable`, so
    /// the re-open never opens on one. \a head and the creatures in \a engaged (already fighting the party) are kept.
    void DropUnreachableMembers(Player* bot, Run& run, Creature* head, std::vector<ObjectGuid>& pack,
        std::set<ObjectGuid> const& engaged) const;

    // --- the compiled dungeon guide (guide slice) ---------

    /// Resolve the run's compiled dungeon guide, once, and say what it is: the
    /// guide keyed to the instance map the party is standing on
    /// (`BotGuideMgr::GetDungeonRoute`). Sets `GuideResolved` whatever the
    /// answer, so a map with no guide is asked about once and then keeps the
    /// proximity pack finder.
    void ResolveGuide(Player* bot, Run& run);
    /// Moves `run.Walk.GuideOrder` up to the highest kill order whose boss is DONE with every earlier boss order DONE
    /// too, so a party entering an instance whose first bosses are done (a staged clear, a lock) does not walk back
    /// to the trash steps before them. Runs when the instance's DONE-boss count changes.
    void SeedGuideFromBosses(Player* bot, Run& run);
    /// The staged guide start `SetStagedGuideStart` holds for \a run's group and instance, once the guide resolved.
    void ApplyStagedGuideStart(Player* bot, Run& run);

    /// The step the guide says the party is on: the first step at or after
    /// `run.Walk.GuideOrder` that the run can *act on* - a row with a world
    /// coordinate, or a `kill` row. The guide's own quest interactions
    /// (`talk`/`accept`/`turnin`) and its tactic lines (`tip`) are not steps of
    /// the march and are never returned, whatever else they carry: a `talk` row
    /// names a friendly NPC and has no point, so acting on it walks nowhere and
    /// pulls nothing. Within one order a pointed row beats a
    /// target-only `kill`, and a `kill` that names its creature entry beats one
    /// that does not (the run can observe the former finishing).
    BotGuideStep const* CurrentGuideStep(Run const& run) const;

    /// Walk the puller (and so the party behind it) to the current step's
    /// compiled world point. Returns true while the bot still has to walk, in
    /// which case the tick's pull is skipped.
    bool WalkToGuideStep(Player* bot, Run& run, BotGuideStep const& step, uint32 now, bool movementOverridden);

    /// The dungeon gate holding \a step (a kill step of a gate's boss) while its world state is short. True
    /// while the gate is open: \a gate names the chosen spawn. False (with the done / gave-up row written once) when the
    /// step may proceed.
    struct GateTarget
    {
        DungeonGate Gate;
        Run::GateState::GateSpawn Spawn;
        bool Arrived = false;
    };
    bool GateEval(Player* bot, Run& run, BotGuideStep const& step, uint32 now, GateTarget& out);
    /// One tick of the gate: the puller marches to the chosen spawn (nav links, near-mouth approach), then the member
    /// nearest it uses it through `BotTravelMgr::ExecutePlanHop`. Always true while the gate is open.
    bool GateAct(Player* bot, Run& run, GateTarget const& gate, uint32 now, bool movementOverridden);

    /// The boon of \a step the controller decided the party uses before its next pull (`BotBoonOrders`): true with
    /// \a boon naming the spawn and whether the puller \a bot stands by it.
    struct BoonTarget
    {
        DungeonBoon Boon;
        Run::GateState::GateSpawn Spawn;
        bool Arrived = false;
    };
    bool BoonOf(Player* bot, Run& run, BotGuideStep const& step, uint32 now, BoonTarget& out);
    /// One tick of the puller's walk to a boon: it marches the party to the spawn (nav links, near-mouth approach) and
    /// holds by it while the controller's boon order is carried out.
    bool BoonWalk(Player* bot, Run& run, BoonTarget const& boon, uint32 now, bool movementOverridden);

    /// The step's point is on this instance map and the puller is still beyond
    /// its arrive radius - the walk `WalkToGuideStep` would make this tick
    /// (what the walk's clear-the-way pick is asked for).
    bool GuideStepAhead(Player* bot, Run const& run, BotGuideStep const& step) const;

    /// \a step, or - for a kill order whose named creature has no live fightable spawn within
    /// `Bot.Dungeon.PullRange` of the guide's point while one stands elsewhere on the instance map - the
    /// order's row moved onto the spawn nearest that point (`Run::KillAnchor`, one `Guide.step.anchored` row
    /// per order and spawn). A named creature with no fightable spawn at all (a friendly creature of the boss's
    /// name) is stood in for by the fightable spawn the instance script maps to the same boss, the anchor's
    /// `NpcId` being that spawn's entry. The walk, its clear-the-way pick and the guide target search use it.
    BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep const& step);
    BotGuideStep const& SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep&& step) = delete;

    /// The height of the step's point - the floor sBotGuideMgr->ResolveCoordinate resolves at (WorldX,
    /// WorldY) on the instance map the bot stands on (cached per step in the run). False (\a z the terrain's top, the
    /// walk's old target) when the bot is not on the step's map or the coordinate does not resolve: the step is then
    /// judged in 2D.
    bool GuideStepZ(Player* bot, Run const& run, BotGuideStep const& step, float& z) const;

    /// The row the guide walk heads for on \a step - the order's next `path` waypoint
    /// (`BotGuideRoute::PathAt`) not yet reached or skipped, else \a step itself.
    BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep const& step) const;
    BotGuideStep const& GuideWalkTarget(Run const& run, BotGuideStep&& step) const = delete;
    /// Move the waypoint cursor onto \a step's order (a new order starts at its first waypoint) and past
    /// the waypoints the walk is done with: reached (`Travel.steer.path_waypoint`), or skipped
    /// (`Travel.steer.path_waypoint_skipped`: `other_map`; `passed` - the puller stands in reach of a later waypoint or
    /// of the step's point; `no_progress` for half the walk timeout).
    void AdvanceGuidePath(Player* bot, Run& run, BotGuideStep const& step, uint32 now, uint32 walkTimeoutMs);
    /// The un-engaged hostile the walk clear would pull from guide waypoint \a point (within `Bot.Dungeon.WalkClearRange`
    /// of it and in sight of a party standing there), or null.
    Creature* WaypointWalkClearTrash(Player* bot, Run& run, BotGuideStep const& point, float range);
    /// The `Travel.steer.path_waypoint[_skipped]` row of waypoint \a idx of \a step's order.
    void GuidePathRow(Player* bot, Run const& run, BotGuideStep const& point, uint32 idx, uint32 count, uint32 now,
        char const* skipReason) const;

    // --- the instance-route fallback ----------------

    /// Whether the instance-route fallback is on (`Bot.Dungeon.Route.Enabled`,
    /// default 1). The control arm turns it off, which reproduces the pre-route
    /// hold exactly.
    static bool RouteFallbackEnabled();

    /// The route fallback itself, called where a run would otherwise hold: the
    /// compiled guide has no actionable order (`CurrentGuideStep` is null - the
    /// guide is exhausted, or the map has none) and `PickNextPack` found nothing
    /// within `Bot.Dungeon.PullRange`. Picks the next anchor - the next
    /// unconsumed `bot_instance_route` row, else the map-wide nearest live,
    /// attackable instance spawn (an unfinished instance encounter first) - and
    /// walks the puller to it with the same point-move and `Map::GetHeight`
    /// mechanics `WalkToGuideStep` uses. Returns true when the tick was consumed
    /// (walking, arrived, held for the party, or a stuck anchor given up on);
    /// false only when there is no anchor at all, which is when the caller's old
    /// "holds the run" line runs. \a leftRun is set when the tick's hold was the
    /// human leash *leaving* the run (`PartyHoldDecision::Left`), so the caller
    /// stops before it reads the run again - exactly what the guided path's own
    /// `Left` return does.
    bool AdvanceRoute(Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun);
    /// The `lead.drive route_row_done` row of a route row the leader consumed or arrived at.
    void RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how);
    /// Why a raid finder wing instance does not walk an instance-route row (the map entrance row, a row leading to a
    /// boss whose encounter this instance holds out of reach), nullptr for a row it walks.
    char const* RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row) const;

    /// Announce \a step to the party: hand every tactic line of its order to the
    /// members holding the role it is addressed to - the line is logged *as that
    /// bot*, with the mechanic the framework implements for it named when there
    /// is one (a front arc, a spread, a ground effect) - and kept in
    /// `run.Walk.MemberTips` so the run's state says what each role was told. With
    /// `Bot.Dungeon.GuideChat` on, the step's own guide line is said to the party
    /// by \a voice (the puller, i.e. the tank) and each tactic line by the first
    /// member holding its role, so a human in the group is guided through the
    /// instance in chat. Called once per step order.
    void AnnounceGuideStep(Run& run, BotGuideStep const& step, Player* voice);

    /// Say one guide line to \a group's chat as \a speaker (party, or raid in a
    /// raid group), and log it - the headless stacks have no chat frame to read
    /// it from. \a role is the tactic's own role tag, empty for a step's line.
    void GuideChat(Run const& run, Group* group, Player* speaker, BotGuideStep const& step, std::string const& role, std::string const& text);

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
    Creature* PickGuideTarget(Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, bool* bossRoom = nullptr, bool* bossRoomHold = nullptr);

    /// The first boss-room creature (`PickGuideTarget`'s rule) the puller reaches, with its pack in \a outPack;
    /// nullptr when none is left. \a refused is set when the density gate refused one.
    /// One `boss pull: trash alive` line per fightable non-boss creature alive within `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE`
    /// of (\a x, \a y) and `BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT` of \a z as the guide order's encounter goes in progress,
    /// and one summary line; written once per order.
    void LogBossPullTrash(Player* bot, Run& run, BotGuideStep const& step, float x, float y, float z);
    /// Whether \a creature stands so near an encounter boss that is not fighting (within the boss's aggro distance of the
    /// puller plus `BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD`) that a melee approach to it would pull the boss.
    bool NearUnengagedBoss(Player* bot, Creature* creature) const;
    /// `NearUnengagedBoss` asked against \a bosses: every encounter boss alive and not fighting whose cell lies within
    /// `BOT_DUNGEON_BOSS_PULL_TRASH_RANGE` (plus the reaches) of \a creature, gathered once for many candidates. The
    /// per-boss tests are `NearUnengagedBoss`'s own (the creature's phase, distance, attackability, height, aggro).
    bool NearUnengagedBossAmong(Player* bot, Creature* creature, std::vector<Creature*> const& bosses) const;
    /// Whether the puller can pull \a creature to where it stands with its class taunt instead of walking to it: it
    /// knows a taunt, the creature is within the taunt's range and in its line of sight, and no ranged pull was tried on
    /// it yet.
    bool RangedPullable(Player* bot, Run& run, Creature const* creature, bool fromPoint = false) const;
    /// The ranged pull's sight point for \a tank against \a target: a dry point on the tank's own floor within the
    /// taunt's \a range of the target, from which the tank's eye and the target see each other, clear of every
    /// un-engaged aggro radius and of every un-engaged encounter boss's aggro radius plus
    /// `BOT_DUNGEON_RANGED_PULL_BOSS_MARGIN_YD`, reached on the navmesh along such points. False when none.
    bool PickRangedPullPoint(Player* tank, Run const& run, Creature* target, float range, float& x, float& y, float& z,
        uint32& tested) const;
    /// The ranged pull's taunt on \a target from where \a bot stands (log line and `Group.pull.ranged_pull` row); true
    /// when the cast went off.
    bool RangedPullTaunt(Player* bot, Run& run, Unit* target);
    /// The ranged pull's walk to its sight point: the taunt once the tank stands on it or sees the target in range.
    void RangedPullWalkStep(Player* bot, Run& run);
    /// A ranged pull whose taunt failed: logged (`ranged pull given up (<why>)`) and the pack given up on the next tick.
    void RangedPullGiveUp(Player* bot, Run& run, Unit* target, char const* why);
    /// The state of the instance boss a kill order ends with: its linked encounter's, or the one the instance script
    /// maps its creature to; TO_BE_DECIDED when neither.
    uint32 KillStepBossState(Player* bot, Run const& run, BotGuideStep const& step) const;

    Creature* PickBossRoomTrash(Player* bot, Run& run, Creature* boss, std::vector<ObjectGuid> const& bossPack,
        PullDensity const& density, std::vector<ObjectGuid>& outPack, bool& refused);

    /// The guided walk's boss-room pick: when \a step kills an encounter boss that stands out of combat within
    /// `Bot.Dungeon.BossRoomClearRange` plus `Bot.Dungeon.WalkClearRange` of the puller, its room's first creature
    /// (`PickBossRoomTrash`) with its pack, before the walk reaches the step's point. nullptr when there is none.
    Creature* PickBossRoomTrashAhead(Player* bot, Run& run, BotGuideStep const& step, PullDensity const& density,
        std::vector<ObjectGuid>& outPack, bool& refused);

    /// Fill \a outPack with the fightable creatures within
    /// `Bot.Dungeon.PackRadius` of \a anchor, capped by `Bot.Dungeon.MaxPackSize`
    /// (the same cluster rule `PickNextPack` applies). The cap *bounds the pack*
    /// - the nearest `MaxPackSize` creatures of the cluster, the anchor among
    /// them - instead of refusing the pull (the room skip is
    /// the gate's business). False when \a anchor is not fightable at all.
    bool CollectPackAround(Player* bot, Creature* anchor, std::vector<ObjectGuid>& outPack) const;

    /// Advance `run.Walk.GuideOrder` to the next order that carries a row the run can
    /// act on (a point to walk to, or a `kill`), say so, and name the rows of the
    /// orders the cursor steps over that the run can never satisfy (the guide's
    /// own `talk`/`accept`/`turnin` interactions - it does not take the guide's
    /// quests), so a skipped guide block is visible in the log.
    void AdvanceGuide(Player* bot, Run& run);

    /// One line naming a guide row the run can never satisfy (`talk`, `accept`,
    /// `turnin`) and is therefore skipping as done, rather than waiting on it.
    void LogSkippedGuideRow(Player* bot, Run const& run, BotGuideStep const& step) const;

    /// Whether a guide row's own point lies inside the instance
    /// the run stands in. A row that does not is *not* walked to and does not
    /// become what the party marches to - the run names it and moves on, exactly
    /// like the un-satisfiable rows above.
    ///
    /// Two facts of the row are used, each cheap: the map the compiler filed it
    /// under (`instance_map`, which must be the map the run is on - the guide is
    /// keyed by instance map, so a mismatch is a row from another map's body), and
    /// its distance from the run's own entrance, bounded by
    /// `Bot.Dungeon.GuideStepMaxDistanceYards`. The distance is a squared compare
    /// against an already-captured point (`Run::EntranceX/Y`, the first position
    /// this party was seen at on this map - where the finder put it in, and where
    /// a wipe re-forms); no pathfinder, no `GetHeight`, no DB2 lookup, so it
    /// cannot be confused by an instance whose navmesh is incomplete (Wailing
    /// Caverns' is).
    ///
    /// \a outYards is the measured distance, for the log line.
    bool GuideStepInsideInstance(Run const& run, BotGuideStep const& step, float& outYards) const;

    /// One line naming the step, its target and the distance that put it outside
    /// the instance - the shape of the skip lines above, so a run's log says what
    /// it refused to do and why.
    void LogOutOfInstanceGuideRow(Player* bot, Run const& run, BotGuideStep const& step, float yards) const;

    /// Whether the current step is finished: a `kill` step whose creature entry
    /// the run has killed, or a step whose outcome the run cannot observe (an
    /// event, a talk, a click) once the party has held its point for
    /// `GUIDE_ARRIVE_HOLD_MS`.
    /// `encounter` is set when the order is linked to a boss of the instance's script and that boss is DONE.
    bool GuideStepDone(Player* bot, Run const& run, BotGuideStep const& step, uint32 now,
        DungeonEncounterEntry const*& encounter) const;
    /// The ending phase says the done row of an order whose boss died in the run's last tick.
    void FinishLinkedGuideSteps(Player* bot, Run& run, uint32 now);
    /// The instance boss a `kill` order with no npc id names by name (nullptr = not linked); `bossIndex`
    /// is its index in the InstanceScript. Read-only, nothing cached.
    /// Whether \a step's order kills only bosses this instance holds out of reach: every kill row's creature that the
    /// instance script maps to a boss (`InstanceScript::GetBossIdOfCreatureEntry`) is not DONE and fails
    /// `CheckRequiredBosses` (a raid finder wing instance's bosses of other wings, a gated boss). \a bossId names one.
    bool GuideOrderEncounterLocked(Player* bot, Run const& run, BotGuideStep const& step, uint32& bossId) const;
    DungeonEncounterEntry const* GuideLinkedEncounter(Player* bot, Run const& run, BotGuideStep const& step,
        InstanceScript*& script, uint32& bossIndex) const;

    /// The run's tank has left the first gather for \a bot: it is off the run's map, farther than
    /// `Bot.Dungeon.PartyGatherRadius` from \a bot, in a use link's mouth, walking a nav-link approach or mid-hop. A member's
    /// take walk to a party object then ends and no new one starts (`UpdateConjure`), so the take does not walk a follower
    /// back to the table while the tank uses the hub's Ethereal Pyre.
    bool TankLeftGather(Player const* bot, Run const& run) const;

    /// The first unfinished instance-entry quest row of \a run's map for \a member: the quest is not rewarded and its
    /// questgiver stands within reach. Returns the questgiver, or null when the member owes none.
    Creature* PendingEntryQuest(Player* member, Run const& run, uint32& outQuest) const;
    /// The run's first gather, before the first pull: \a bot walks to the questgiver of each pending instance-entry
    /// quest, accepts it and turns it in. True while the walk or the interaction owns the member's tick.
    bool UpdateEntryQuests(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// Before the first pull the party waits, bounded by `BOT_DUNGEON_ENTRY_QUEST_HOLD_MS`, for the members that
    /// still owe an entry quest.
    bool EntryQuestHolds(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// Whether every other alive member of the run stands within
    /// `Bot.Dungeon.PartyGatherRadius` of `bot` - what the puller waits for
    /// before it opens on the next pack. \a outWorstName / \a outWorstDistance
    /// name the member furthest away (the one being waited for, dead or not), for
    /// the log, and \a outRecovering says the hold is a member's corpse recovery
    /// rather than a straggler. The hold's *policy* - its bound
    /// (`Bot.Dungeon.GatherTimeoutSeconds`) and the stricter human leash
    /// - lives in `PartyHoldHolds`: this predicate stays the
    /// party's honest state, the decision is the caller's.
    ///
    /// \a walk asks the walk's question instead - every *living bot* member that is not mid-crossing a
    /// navigation link (`IsCrossing`) within the radius and in line of sight (the pull's test). A member on the floor, one whose hop is in flight (its
    /// position is the hop's, not where it will stand) and a real player (the human leash's own subject) do not
    /// count; \a outCrossing (optional) is the number of members left out mid-crossing. \a radiusOverride (> 0)
    /// replaces the gather radius: a running walk hold releases at a tighter one.
    /// A member inside the radius without line of sight to \a bot (`BotSteer::UnitsEyesMeet`) is a straggler too, on
    /// the pull and the walk alike; \a outBlind (optional) names the first such member.
    bool PartyGathered(Player* bot, Run& run, std::string& outWorstName, float& outWorstDistance,
        uint32& outNear, uint32& outMembers, bool& outRecovering, std::string* outBlind = nullptr, bool walk = false,
        uint32* outCrossing = nullptr, Player** outWorst = nullptr, float radiusOverride = 0.0f) const;
    /// The gather state the pull row carries - the furthest living member from \a bot (any
    /// distance) and whether every living member has line of sight to it.
    void MeasureGather(Player* bot, Run const& run, float& outWorstYd, std::string& outWorstName, bool& outAllSight,
        uint32& outLiving) const;
    /// No un-engaged hostile (alive, aggressive, not in combat, not in `run.Pack`) reaches the point
    /// with its aggro radius plus `BOT_DUNGEON_CLEAR_SPOT_MARGIN` in its line of sight. \a outNearest /
    /// \a outMargin: the creature with the smallest margin (distance minus that radius; negative = reaches).
    /// A patrol's path or a wanderer's area that reaches the point counts too. \a roamFar: looked for up to
    /// `BOT_DUNGEON_ROAM_SEARCH_YARDS` away with \a roamExtraYd more reach (the hold spot, the patrol gate); otherwise
    /// (a member's move) only a roamer now within its reach plus `BOT_DUNGEON_ROAM_NEAR_YD` of the point, a waypoint
    /// patrol only when its walk reaches the point within `BOT_DUNGEON_ROAM_NEAR_MS`, a wanderer's reach being its aggro
    /// radius plus \a extraYd plus the larger of `BOT_DUNGEON_CLEAR_SPOT_MARGIN` and its wander distance. \a exclude:
    /// creatures not counted (the patrol the gate would pull alone).
    bool ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
        float& outMargin, float extraYd = 0.0f, bool roamFar = false, float roamExtraYd = 0.0f,
        std::vector<ObjectGuid> const* exclude = nullptr) const;
    /// Picks the run's hold spot for the pull opening on \a head (the tank's own point, then its
    /// trail back) and writes the `Group.pull.hold_spot` row.
    void PickHoldSpot(Player* bot, Run& run, Creature* head);
    void ChainEnd(Player* bot, Run& run, uint32 now, char const* reason);
    /// Extends the gather's trail with the tank's position and moves the members' wait point up it.
    void ChainTrailStep(Player* bot, Run& run, uint32 now);
    /// The gather's stand at the puller: the members' wait point moves to the newest trail point at least
    /// `BOT_DUNGEON_CHAIN_STAND_BACK_YD` behind it that stands clear, else to the puller's own spot; returns its distance.
    float ChainStandAt(Player* bot, Run& run);
    /// A `Party` stand's members' wait point, from the puller's walk back to it: their stop point until the stand is clear of every creature not fighting the
    /// party, the stand from then on.
    void ChainPartyWait(Player* bot, Run& run);
    /// A `Party` stand's members while the tank draws: the wait point walks up the tank's trail to its point nearest the
    /// stand that is clear, far enough behind the tank and out of reach of the drawn creatures and the stand's own pack,
    /// and moves to the stand once the tank turns back to draw that pack.
    void ChainPartyApproach(Player* bot, Run& run, uint32 now);
    /// The tank holding a gathered pack (`Chain.ChainFighting`) on a pile of ground areas steps out of it with the pack:
    /// true while the step runs.
    bool TankGroundStep(Player* tank, Run& run);
    /// The tagger's step: walks to the next tag creature not fighting the party yet; false when none is left (it walks to
    /// the stand like the other members).
    bool ChainTagStep(Player* bot, Run& run);
    /// The ranged spell \a bot tags a chain's tag creature with (null: none; the tag is a body pull).
    static SpellInfo const* ChainRangedTag(Player* bot);
    /// The preference of \a bot's ranged tag (0 first; the list's size: none), the stand tagger's choice
    /// (`BotPullApproachOrders`).
    static uint32 ChainRangedTagRank(Player* bot);
    /// Whether a member standing at \a x, \a y, \a z is outside every creature's aggro radius that does not fight the
    /// party (the chain's un-engaged creatures included).
    bool ChainPointClear(Player* bot, Run const& run, float x, float y, float z) const;
    bool TankHoldsSpotLocked(Player* tank, Run& run, Unit* target, bool* gateChase);
    /// Whether at least one melee point round \a target was tested and every one is inside an un-engaged creature's
    /// aggro radius or patrol course; \a outBoss is an encounter boss among the blockers (or null), \a outBlocker the
    /// blocker with the least margin. The points are tested the way the melee gate tests them (ground at melee reach on
    /// 12 bearings, `ClearOfUnengaged`).
    bool MeleePointsRefused(Player* tank, Run const& run, Unit* target, Creature*& outBoss, Creature*& outBlocker) const;
    /// The sight pull's point for \a tank against \a target: clear of every un-engaged aggro radius plus the
    /// party's spread, reached on the navmesh along clear points, and such that the target, walking its own path toward a
    /// victim on it, first has it in line of sight within `BOT_DUNGEON_SIGHT_RANGE_YD` (\a stop) at a point itself clear of
    /// every un-engaged aggro radius plus \a stopSpreadYd (at least `BOT_DUNGEON_SIGHT_SPREAD_YD`). False when none.
    bool PickSightPoint(Player* tank, Run const& run, Unit* target, float& x, float& y, float& z, uint32& tested,
        uint32& candidateCount, uint32& seen, float& walk, G3D::Vector3& stop, float stopSpreadYd) const;
    /// The sight pull's step for \a tank on \a target (called by `TankHoldsSpotLocked`): true while the pull
    /// holds the tank (taunt phase: it stands facing the target; moving phase: it walks to or stands on the point).
    /// Writes `Group.pull.sight_pull` rows (started / arrived / released).
    bool TankSightPull(Player* tank, Run& run, Unit* target, bool inReach);
    /// One `Group.pull.add` row per creature fighting the party that is not in the committed pack.
    void NoteAdds(Player* bot, Run& run, PullDensity const& live);

    /// What the run's party hold decided.
    enum class PartyHoldDecision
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
    /// Per member, before the run's first pull - record the
    /// party objects members placed, and walk this member to each one it has
    /// not taken from yet. True when the take owns the member's movement.
    bool UpdateConjure(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// Per member, while the instance reports a hazard with shelters: moves the member into its shelter for the
    /// hazard's warning and blowing (and the tank's lead before it) and holds it there. True when it owns the member's
    /// movement for the tick (a member fighting a target is left to its posture, which `ShelterSpot` /
    /// `TankHoldsSpot` keep in the shelter).
    bool UpdateShelter(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// The tank's calm-time gate: true while the tank stands on a shelter and leaving it now - the guide walk to the
    /// next shelter along the path, or a pull of \a pullTarget and the walk back - would not end before the next
    /// hazard starts. Writes a throttled `Dungeon.shelter.leave` row with the time budget.
    bool ShelterLeaveHolds(Player* bot, Run& run, uint32 now, Unit* pullTarget);
    /// Whether the run is in its shelter seek and \a bot stands in the hazard's area.
    bool ShelterSeeking(Player* bot, Run const& run) const;
    /// The tank's shelter spot while the run is in its shelter seek (\a x / \a y / \a z), false otherwise.
    bool ShelterTankSpot(Player* tank, Run const& run, float& x, float& y, float& z) const;
    /// The bounded first-pull hold - true while a placer in
    /// the party has not placed or a gathered member has not taken; logs once
    /// when `Bot.Dungeon.ConjureHoldSeconds` is spent and the pull opens.
    bool ConjureHolds(Player* bot, Run& run, uint32 now, bool movementOverridden);
    // Restarts a guided run's step give-up clocks while a between-fights hold holds it.
    static void KeepGuideClocks(Run& run, uint32 now);
    /// The bounded between-pulls hold for the healers: true while no member is in combat and a living
    /// healer on the run's map is not at its rotation row's `ready` condition (drinking back to its mana
    /// line); one hold per pull, bounded by BOT_DUNGEON_HEALER_HOLD_MS.
    bool HealerReadyHolds(Player* bot, Run& run, uint32 now, bool movementOverridden);
    /// A healer below its mana line that carries no drink and is not drinking: no hold gives it its mana back.
    static bool HealerRegainsNoMana(Player const* healer);
    /// The pre-pull phase of a boss pull: true while the countdown before the puller opens on \a boss runs (the puller
    /// holds, the group countdown is shown, the members' openers are timed to land at `PrePullLandMs`). Ends at once
    /// when a member is in combat. One countdown per boss; `Group.pull.prepull` rows (started, pull, aborted).
    bool PrePullHolds(Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden);
    /// The lowest mana percentage among the run's living healers on its map (100 with none), and its name.
    float HealerManaFloor(Player* bot, Run const& run, std::string& outName) const;
    /// The members still owed by the conjure hold ("'X' has not placed ...").
    std::vector<std::string> ConjurePending(Player* bot, Run const& run) const;

    PartyHoldDecision PartyHoldHolds(Player* bot, Run& run, uint32 now, bool beforeWalk,
        bool movementOverridden, bool engaged = false);
    /// The gather hold for a *bot* straggler, bounded by `Bot.Dungeon.GatherTimeoutSeconds`, with its
    /// `Group.lead.regroup` holding / gave_up rows (`hold` = \a holdName). \a beforeWalk asks the walk's question
    /// (`PartyGathered` \a walk) and stands the anchor while it holds. `PartyHoldHolds` asks it for the walk and the
    /// pull; it is also asked before the anchor starts a `use` link's hop (`TryNavLinkCross`, "use_link").
    /// \a clock is the hold's own (`Run::WalkGather` / `PullGather` / `LinkGather`).
    PartyHoldDecision GatherHold(Player* bot, Run& run, Run::GatherState::GatherClock& clock, uint32 now, bool beforeWalk, char const* holdName,
        bool movementOverridden);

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
    PartyHoldDecision HoldHumanLeash(Player* bot, Run& run, uint32 now, Player* human, float distance,
        std::string const& reason, bool movementOverridden);

    /// The leash's end: say why in the run's voice, and take the party out
    /// through the run's existing exit (the same `LeaveDungeonRun` the wipe bound
    /// and the ending phase use - the finder group is left, the human is returned
    /// to her `joinPos`, and every bot is put back on its own route). \a run must
    /// not be touched by the caller after this.
    PartyHoldDecision LeaveOnHumanLeash(Player* bot, Run& run, uint32 now, Player* human, float distance);

    /// Say one line in the run's party chat as the run's own voice (the puller),
    /// actually broadcasting it to the group's sessions so a real player reads it
    /// - and logging it as *the leash's* call to the human, never as a
    /// compiled-guide tip (`GuideChat`'s own form, with the leash's reason in the
    /// parenthetical). \a what is that reason: the call and the distance behind
    /// it, or the give-up.
    void LeashChat(Group* group, Player* speaker, std::string const& what, std::string const& text);
    /// Notes a run announcement ("Table", "Waiting", "Pull", "Wipe") with the instance controller, whose leader posts it
    /// through the chat view (same limits, human gate and `Group.controller.chat` row as an order line).
    void Announce(Run const& run, char const* label, std::string text, uint8 priority, bool latest = false) const;

    /// The human leash's *case* is one question in two shapes - she is beyond the
    /// leash, or she landed and has not moved yet - so the
    /// hold's own state is set up by `HoldHumanLeash` and torn down here, the tick
    /// neither shape applies any more. Calling it is idempotent.
    void ResetHumanLeash(Run& run);

    /// Stop the puller's own walk where it stands. `WalkToGuideStep` re-issues its
    /// point motion every tick, so a hold that only skips the *next* call would
    /// still let the one in flight finish - and "the party stays at the landing
    /// point" and "not move anymore until the player comes
    /// closer" are both about the walk already running. Never while the
    /// puller is fighting (a fight in progress is never abandoned) and never while
    /// this tick's movement belongs to someone else (a hazard escape).
    void HoldAnchor(Player* bot, bool movementOverridden);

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
    void MeasureEntrySettle(Player* bot, Run& run, EntrySettle& out) const;

    /// One line naming the landing point and every fightable creature whose own
    /// aggro radius already contains it (diagnostic): with one
    /// of those, "nobody aggros on entry" cannot be achieved by behaviour at all
    /// and the entrance coordinate is what has to change - the log says so rather
    /// than implying the settle covers it.
    void LogEntryPocket(Player* bot, Run const& run) const;

    /// One line per cohesion transition - "gathered" / "strung out" - with the
    /// distances, so "the party stays together" is readable from the log.
    void LogPartyCohesion(Player* bot, Run& run, uint32 now);

    /// Open on \a target the way the assist does (dismount, attack, take
    /// combat), and walk to it while it is out of melee range.
    void OpenOn(Player* bot, Unit* target, bool movementOverridden);

    /// The nearest still-living member of the current pack to \a bot.
    Creature* NearestAlivePackMember(Player* bot, Run& run) const;

    /// Whether any member of the run's party is fighting a member of its pack.
    bool PartyFightingPack(Player* bot, Run& run) const;

    /// The `Group.run.leave` row of \a bot giving its place in \a run up (`BotInstanceController::LeaveRun`).
    void EmitRunLeave(Player* bot, Run const& run) const;
    /// The run's one `Group.run.end` row, written where the run's departure is started (the ending phase's
    /// end, the wipe policy's or the human leash's stand-down: the kills are final there and the members' `run.leave`
    /// rows follow), or by `EndRun` for a run that closed without one. No-op once written.
    void WriteRunEnd(Run& run, std::string const& why, Player* by);

    /// What a run's summary line and its finder departure carry as the reason it
    /// ended: the ending phase's own words when it has them (a full clear, or the
    /// grace's bound on one), and the generic completion text otherwise.
    static std::string const& EndedReason(Run const& run);

    /// The runs and each bot's place in one live in the per-instance `BotInstanceController`, reached through
    /// `BotRunRef` (the registry, then the controller's recursive mutex, held while the run is used). UpdateBot
    /// holds its run's controller across the per-bot steps, which take the run as `Run&`.
    /// Lock order: controller -> BotCombatMetrics::_mutex -> _navMutex; nothing that holds the
    /// metrics mutex calls back into this manager (BotCombatMetrics takes IsDrivingRun *before* its lock).
    friend class BotInstanceController;
    friend class BotKeystoneOrders;
    friend class BotBoonOrders;
    friend class BotCarryOrders;
    friend class BotPullApproachOrders;
    friend class BotRecoveryOrders;
    /// The event-summoned bosses of every map that has rows in
    /// `world.instance_event_summoned` (map id -> the rows). Loaded once, read by
    /// `FullClear`.
    std::map<uint32, std::vector<EventSummonedBoss>> _eventSummoned;
    /// An instance-entry quest: the quest and the creature entry that gives and takes it.
    struct EntryQuest
    {
        uint32 QuestId = 0;
        uint32 GiverEntry = 0;
    };
    /// `world.bot_instance_entry_quest` by map id. Loaded once at world init, read-only after.
    std::map<uint32, std::vector<EntryQuest>> _entryQuests;
    /// The authored traversal links of every map that has `verified = 1` rows in
    /// `characters.bot_nav_link` (map id -> its links). Swapped whole on reload.
    std::map<uint32, std::vector<NavLink>> _navLinks;
    /// The dungeon gates by map; swapped whole on reload, under `_navMutex`.
    std::map<uint32, std::vector<DungeonGate>> _gates;
    std::map<uint32, std::vector<DungeonBoon>> _boons;
    /// The chained pulls by map: spawn id -> chain, and chain -> its spawns in file order; swapped whole on reload,
    /// under `_navMutex`.
    std::map<uint32, std::map<uint64, uint32>> _pullChainOf;
    std::map<uint32, std::map<uint32, std::vector<uint64>>> _pullChains;
    /// The chained gathers' stands by map and chain; swapped whole on reload, under `_navMutex`.
    std::map<uint32, std::map<uint32, ChainStand>> _chainStands;
    /// The pull routes by (map, difficulty); swapped whole on reload, under `_navMutex`.
    BotDungeonRoute::Routes _routes;
    /// The nav-link hops in flight, by bot guid, and each bot's per-(bot, link)
    /// cooldown (link id -> the ms it may next be used). Both erased in `StopBot`.
    std::map<ObjectGuid, NavHop> _navHops;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// `_navHops.size()`, stored under `_navMutex` after every insert and erase: zero lets IsCrossing and UpdateCross
    /// answer without the lock. A bot's hop is written on its own map thread, so that thread never reads a stale zero for it.
    std::atomic<size_t> _navHopsCount{ 0 };
    std::map<ObjectGuid, std::map<uint32, uint32>> _navLinkCooldown;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// When each bot last asked the pathfinder from a link mouth, so the
    /// re-probe cadence is per bot. Erased with the rest of its state.
    std::map<ObjectGuid, uint32> _navProbeMs;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// A near-mouth approach a bot is walking (`TryNavLinkApproach`), for one target, and when the bot
    /// last probed for one. Erased with the rest of its state.
    struct NavApproach
    {
        uint32 LinkId = 0;
        ObjectGuid TargetGuid;   // the chased creature; empty for every other caller
        float Tx = 0.0f, Ty = 0.0f, Tz = 0.0f;
        float Nx = 0.0f, Ny = 0.0f, Nz = 0.0f;
        /// The member's own point inside the mouth (a random point within the link's radius that is on the
        /// navmesh and away from the other members' spots), walked to instead of the mouth coordinate.
        float Px = 0.0f, Py = 0.0f, Pz = 0.0f;
        float Radius = 0.0f;
        uint32 UntilMs = 0;
        /// A held `use` approach is re-checked (ReleaseHeldApproach): the far mouth, the z the approach began
        /// at, and when it was last checked.
        float Fx = 0.0f, Fy = 0.0f, Fz = 0.0f;
        float StartZ = 0.0f;
        float LastZ = 0.0f;     // the z sample a fall is measured against, taken every BOT_DUNGEON_NAV_APPROACH_RELEASE_Z_MS
        uint32 ZMs = 0;
        uint32 CheckMs = 0;
        bool Use = false;
        /// The link is the first of a chain of links that carries the bot from its navmesh island to the target's
        /// (PlanNavChain): held while the target moves, released when the bot's own walk reaches the target or the bot falls.
        bool Chain = false;
        /// The bot's nearest distance to the near mouth and when it last cut it by BOT_DUNGEON_NAV_APPROACH_GAIN_YARDS.
        float BestMouthYd = 0.0f;
        uint32 MouthGainMs = 0;
    };
    std::map<ObjectGuid, NavApproach> _navApproach;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// `_navApproach.size()`, kept like `_navHopsCount`: zero lets DropNavApproach and ReleaseChaseApproach answer without the lock.
    std::atomic<size_t> _navApproachCount{ 0 };
    std::map<ObjectGuid, uint32> _navApproachProbeMs;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// Per-bot stall sample for the dead-end probe (Phase 2b): where the bot last
    /// stood and when it last moved more than a yard. Erased with the rest.
    struct NavWatch
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 LastMoveMs = 0;
    };
    std::map<ObjectGuid, NavWatch> _navStall;   // bot-state: teardown BotDungeonMgr::ClearNavState
    /// The navmesh islands of a map that hold a nav link mouth or a planned target: each island's polygons
    /// (PathGenerator::FloodIsland), and the island of each polygon. Rebuilt after BOT_DUNGEON_NAV_ISLAND_TTL_MS: a polygon
    /// ref and a flood bounded by an unloaded tile change as the map's navmesh tiles load and unload. Under `_navMutex`.
    struct NavIslands
    {
        uint32 BuiltMs = 0;
        std::vector<bool> Complete;
        std::unordered_map<uint64, uint32> ByPoly;
    };
    std::map<uint32, NavIslands> _navIslands;
    /// One crossing of a planned chain: the link, its near mouth (on the bot's side) and its far mouth.
    struct NavChainHop
    {
        NavLink const* Link = nullptr;
        float Nx = 0.0f, Ny = 0.0f, Nz = 0.0f;
        float Fx = 0.0f, Fy = 0.0f, Fz = 0.0f;
    };
    /// The shortest chain of nav links from the bot's navmesh island to the island of (tx, ty, tz): islands joined by
    /// a link's mouths, the chain's length measured in straight legs from the bot through each near and far mouth to the
    /// target. False when the bot and the target share an island, either has no polygon, or no chain joins them. \a first
    /// is the chain's first crossing (its near mouth on the bot's island); \a trail names the chain's links. A link
    /// in the bot's cooldown is not a first crossing.
    bool PlanNavChain(Player* bot, std::vector<NavLink> const& links, float tx, float ty, float tz, NavChainHop& first,
        uint32& hops, std::string& trail);
    /// Guards the per-bot nav tables above (written from map-update threads).
    mutable std::recursive_mutex _navMutex;

    struct StagedGuideStart
    {
        uint32 InstanceId = 0;
        uint32 Order = 0;
        uint32 PathIdx = 0;
    };
    mutable std::mutex _stagedStartMutex;
    std::unordered_map<ObjectGuid, StagedGuideStart> _stagedStarts;   // bot-state: kept _stagedStartMutex group-keyed start hint, taken by the run it was staged for
    std::atomic<bool> _stagedStartsPending{ false };
};

#define sBotDungeonMgr BotDungeonMgr::instance()

#endif // TRINITYCORE_BOT_DUNGEON_MGR_H
