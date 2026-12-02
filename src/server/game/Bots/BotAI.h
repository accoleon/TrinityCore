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

#ifndef TRINITYCORE_BOT_AI_H
#define TRINITYCORE_BOT_AI_H

#include "ObjectGuid.h"
#include "BotFightMgr.h"
#include "BotHazardMgr.h"
#include <memory>
#include "PlayerAI.h"
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <deque>
#include <unordered_map>

class Player;
class Spell;
class HealInfo;
class AuraEffect;
struct CalcDamageInfo;
struct SpellNonMeleeDamage;
struct SpellPeriodicAuraLogInfo;
class SpellInfo;
class Unit;
class WorldObject;
struct BotRotationState;
struct BotTravelState;
struct BotGearState;
struct BotSpecState;

/// Item 1058: the bot code path a cast was started from, tagged by a `BotCastSiteScope` around
/// each layer's update, so a facing refusal (`BotAI::NoteFacingRefusal`) names its site.
/// Thread-local: the tag lives for the duration of the scoped call.
enum class BotCastSite : uint8
{
    Other     = 0,   // no scope: a core path (an autorepeat shot, a trigger) or an untagged layer
    Rotation  = 1,   // BotRotationMgr::UpdateBot
    Quest     = 2,   // BotQuestMgr::UpdateBot (quest items, spell clicks, emotes)
    Dungeon   = 3,   // BotDungeonMgr::UpdateBot
    Resurrect = 4,   // the rotation's resurrection of a dead party member
    Assist    = 5,   // BotAI's party assist / combat posture
};

struct TC_GAME_API BotCastSiteScope
{
    explicit BotCastSiteScope(BotCastSite site);
    ~BotCastSiteScope();
    BotCastSiteScope(BotCastSiteScope const&) = delete;
    BotCastSiteScope& operator=(BotCastSiteScope const&) = delete;
    static BotCastSite Current();
private:
    BotCastSite _prev;
};

/// PlayerAI-driven controller for a server-side bot.
///
/// This is the per-bot AI loop referenced in the roadmap: it runs from the
/// regular `Player::Update()` -> `Unit::AIUpdateTick()` path, so a bot is
/// ticked exactly like any other in-world player.
///
/// The current behaviour is deliberately minimal:
///   * a bot that is a member of a group follows the group's *real* player -
///     the group leader when it is one, otherwise the first member whose
///     session is not a bot (an LFG fill is led by one of its bots, and
///     following that bot would freeze the whole party);
///   * a bot that is not grouped, is dead, is off-world, or is a bot-led
///     group's own leader with no real player in the party stays idle;
///   * a bot that stands inside an instance its own guide route does not belong
///     to follows that same target *whatever its goal* (see
///     `BotQuestMgr::HoldsRouteInInstance`: the quest controller freezes the
///     route there, so following the party is what is left to do).
///
/// The follow target is re-evaluated every tick, so the bot reacts to being
/// invited/removed from a group, a leader change, the leader logging out, and
/// the target moving to another map.
class TC_GAME_API BotAI : public PlayerAI
{
public:
    explicit BotAI(Player* player);
    ~BotAI() override;

    void UpdateAI(uint32 diff) override;
    /// Item 832: `Unit::Kill` hands the bot's death to `Combat.death.died` - the killer where the core decides
    /// it (a creature/player, or none: environmental/self). Called before the death state is set.
    static void NoteKill(Player* bot, Unit* attacker);
    /// Item 1284: `spell_pri_spirit_of_redemption` hands the absorbed lethal hit's attacker over (no-op for a non-bot).
    static void NoteSpiritOfRedemption(Player* bot, Unit* attacker);
    /// Item 832: `Player::EnvironmentalDamage` stamps the tick's type and time (a death within 2 s of it with
    /// no killer is `cause=environmental`) and writes the `Combat.death.environmental` row.
    static void NoteEnvironmental(Player* bot, uint32 type, uint32 damage);
    /// Item 1130: one `Combat.heal.done` row per heal a bot (or its pet or totem) lands - a direct heal from
    /// `Unit::HealBySpell` or a periodic tick from `AuraEffect::HandlePeriodicHealAurasTick` - after `Unit::DealHeal`,
    /// with the amount, effective, overheal and absorbed parts. A non-bot healer returns after the owner lookup.
    static void NoteHealDone(HealInfo const& healInfo, bool crit, bool periodic);
    /// Item 1130: one `Combat.damage.done` row per hit a bot (or its pet or guardian) deals (`Unit::DealDamage`): the applied
    /// amount, the figure `BotCombatMetrics::OnDamage` adds to `dealt` for the bot itself. A non-bot attacker returns after the owner lookup.
    static void NoteDamageDone(Unit* attacker, Unit* victim, uint32 amount, uint32 damageType, SpellInfo const* spellInfo, bool killed);

    /// Item 1142: `Combat.damage.taken`, one row per combat log packet the core builds for a hit on a bot, written from
    /// the packet's own fields (`Bot.EventLog.HealAmounts`; a non-bot victim returns after one bool read and the
    /// victim test): `Unit::SendAttackStateUpdate` (a melee swing, the avoided outcomes included),
    /// `Unit::SendSpellNonMeleeDamageLog` (a direct spell hit, a health leech tick, split damage),
    /// `Unit::SendPeriodicAuraLog` (a periodic damage tick) and `Player::EnvironmentalDamage`.
    static void NoteMeleeTaken(CalcDamageInfo const* info);
    static void NoteSpellTaken(SpellNonMeleeDamage const* log);
    static void NotePeriodicTaken(Unit* victim, SpellPeriodicAuraLogInfo const* info);
    /// A melee attacker's hit back from the victim's damage shield (`Unit::DealMeleeDamage`'s `SpellDamageShield` packet), sent
    /// after the hit, so the row is written before `DealDamage` with the pre-hit health.
    static void NoteDamageShieldTaken(Unit* attacker, Unit* victim, SpellInfo const* spell, uint32 damage, uint32 original, uint32 absorbed, uint32 resisted);
    static void NoteEnvironmentalTaken(Player* victim, uint32 damage, uint32 absorbed, uint32 resisted, uint32 healthRemoved);
    /// A swing or spell that never lands (`Spell::TargetInfo::PreprocessTarget`'s miss / dodge / parry / resist /
    /// immune / evade / reflect, `Unit::SendSpellDamageImmune`): the row with its outcome and zero amounts.
    static void NoteDamageAvoided(Unit* attacker, Unit* victim, SpellInfo const* spell, char const* kind, char const* outcome);
    /// One absorbing aura's part of the hit being resolved on `victim` (a `SpellAbsorbLog` send, or the Stagger 115069
    /// script, whose pool share the log does not carry); the next `NoteXTaken` for that victim lists them in `absorbs`.
    static void NoteAbsorbPart(Unit const* victim, uint32 spellId, uint32 amount);
    /// Item 1142: a Stagger pool that shrank other than by a tick (`Combat.damage.stagger_cleared`): `spellId` the
    /// spell that cleared it (0 = the pool's aura expired, was dispelled or the monk died with the pool left).
    static void NoteStaggerCleared(Unit* unit, uint32 spellId, double amount, double poolBefore, double poolAfter);
    static bool IsBotVictim(Unit const* victim);

    /// Roadmap item 438: this bot's rotation state (`BotRotationMgr`'s former per-bot maps).
    /// Only the map-update thread that ticks this bot touches it, so it needs no lock; see
    /// `BotRotationState` for the one field a foreign path writes.
    BotRotationState& RotationState() { return *_rotationState; }
    /// Roadmap item 1216: this bot's travel, gear and spec bookkeeping (`BotTravelMgr`'s, `BotGearMgr`'s and
    /// `BotSpecMgr`'s former per-bot maps). Only the map-update thread that ticks this bot touches them, so they
    /// need no lock.
    BotTravelState& TravelState() { return *_travelState; }
    BotGearState& GearState() { return *_gearState; }
    BotSpecState& SpecState() { return *_specState; }

    /// Roadmap item 152: the posture a bot fights in, which its party role
    /// decides - the tank is in melee range of the enemy, a member whose
    /// specialization fights at range (and the healer) holds its distance.
    /// Resolved from the framework's existing role lookups
    /// (`BotLfgMgr::IsPartyTank`, `BotRotationMgr::IsPartyHealer`), never from a
    /// second copy of the role.
    enum class CombatPosture : uint8
    {
        Melee,   // the tank, or a melee damage specialization: the enemy's own melee range
        Ranged,  // a damage specialization that fights from range: a stand-off band
        Healer   // the party's healer: the same band, capped by `Bot.Heal.Range`
    };

    /// @return the posture \a bot fights in, from its role (`UpdateCombatPosture`,
    ///         the caster retreat and every engage, `EngageTarget`). Below level 10
    ///         (the `Initial` pseudo-spec) the class decides: Mage, Warlock,
    ///         Priest, Evoker and Hunter fight from range, every other class in melee.
    static CombatPosture ResolveCombatPosture(Player* bot);

    /// Item 1073: \a bot is the party's healer (`BotRotationMgr::IsPartyHealer`) and its strategy row says
    /// `posture melee` (`BotRotationMgr::StrategyRangedPosture`): it fights in the melee posture, at a melee
    /// angle on its victim that sees the tank and the party, and keeps the healer's role for heal targeting.
    static bool IsMeleeHealer(Player* bot);

    /// Item 1073: \a bot holds the party healer's role in the posture code - the healer posture, or a melee healer.
    static bool HoldsHealerPosture(Player* bot);

    /// Roadmap item 795: how far from its enemy \a bot opens a fight. Zero for the
    /// melee posture (the bare `MoveChase`, the game's melee range). For any other
    /// posture: the longest `GetMaxRange` among the hostile, enemy-targeted spells
    /// of the bot's rotation that it knows, ignoring melee-range (<= 5 yd)
    /// and utility (> 45 yd) ranges, less a small margin - else
    /// `Bot.Combat.RangedDistance`. Cached per bot on (level, specialization).
    /// @param spellId/spellRange receive the spell the range comes from (0 for
    ///        the melee posture and the config fallback).
    static float ResolveEngageStandOff(Player* bot, uint32* spellId = nullptr, float* spellRange = nullptr);

    /// Roadmap item 795: the one engage of a target - dismount if mounted,
    /// `Attack`, and the posture's chase: the bare `MoveChase` for melee, else a
    /// chase that only *approaches* to the stand-off (`ChaseRange(0, standOff)`,
    /// so a mob walking onto the caster does not make it back-pedal). Logs one
    /// `engages` line when the victim changes.
    static void EngageTarget(Player* bot, Unit* target);

    /// Item 809: a stealthed rogue sets its victim without starting the melee swing, so the first
    /// white hit cannot break Stealth before the opener rule (Ambush, Garrote, Shadowstrike) fires.
    /// True while the hold applies: rogue, MOD_STEALTH aura up, and (once inside melee range of
    /// \a target) for no more than 2.5 s - a failed opener must not leave the bot without melee.
    static bool StealthHoldsMelee(Player* bot, Unit* target);

    /// Item 809: true while a rogue out of combat, unstealthed, with Stealth known and castable within
    /// the window holds its engage on \a target (no `Attack`, which would put it in combat) so the
    /// rotation's Stealth rule fires first - the case of a rogue that rode up mounted. At most 2.5 s
    /// per target.
    static bool HoldsEngageForStealth(Player* bot, Unit* target);

    /// The posture's chase alone (no `Attack`): what the quest controller's
    /// per-tick re-issue uses. \a standOff is `ResolveEngageStandOff`'s answer.
    static void ChaseForEngage(Player* bot, Unit* target, float standOff);

    /// Item 1020: the facing hold. A bot's generic cast-time spell that needs its unit target in
    /// front (`FacingCasterFlags & SPELL_FACING_FLAG_INFRONT`, the cast-end `CheckRange` arc) keeps
    /// that target in front for the whole cast: the bot holds `UNIT_STATE_FOCUSING` (so
    /// `Unit::UpdateSplinePosition` stops turning it along its path) and is re-faced every AI tick.
    /// A back-off move that heads more than 90 degrees from the target is replaced, for the cast,
    /// by a strafe around the target at run speed. Called from `Spell::prepare` once the cast is
    /// the bot's current generic spell; a non-bot caster returns at once.
    static void NoteFacingCastStart(Spell const* spell);
    /// Item 1020: the cast left the preparing state - \a outcome `landed` (`Spell::_cast` launched
    /// it), `refused` (the cast-end check or another `finish` failure) or `cancelled`
    /// (`Spell::cancel`: interrupt, death, logout, teleport). Releases the hold when it is this
    /// cast's; every other call returns at once.
    static void NoteFacingCastEnd(Spell const* spell, char const* outcome);
    /// Item 1020: `Spell::_cast` is about to run the cast-end checks: a bot holding this cast's
    /// target in front that was teleported since its last AI tick is re-faced first.
    static void NoteFacingCastCheck(Spell const* spell);

    /// Item 1058: one hand's melee swing check (`Unit::DoMeleeAttackIfReady`) for a player caster;
    /// \a err is the `AttackSwingErr` (-1: the swing was accepted). A `BadFacing` opens a swing
    /// bad-facing episode; the next accepted swing, a victim change or the combat's end closes it
    /// with one `swing_bad_facing` line.
    static void NoteSwingResult(Unit* attacker, uint8 attType, int32 err);
    /// Item 1219: a knockback spline was launched on the bot toward \a dest; the AI tick two seconds later
    /// logs where the bot stands (`knockback_landed`).
    static void NoteKnockback(Unit* unit, float destX, float destY, float destZ, uint32 flightMs);
    /// Item 1058: a bot's cast refused with SPELL_FAILED_UNIT_NOT_INFRONT or SPELL_FAILED_NOT_INFRONT.
    /// \a phase is `start` (`Spell::prepare`), `end` (`Spell::_cast`'s cast-end check) or `autorepeat`
    /// (`Unit::_UpdateAutoRepeatSpell`); any other result or a non-bot caster returns at once.
    static void NoteFacingRefusal(Spell const* spell, uint32 result, char const* phase);
    /// Item 1058: `Spell::prepare` started a bot's cast: records the cast site the cast-end check and
    /// the autorepeat shots name, then runs item 1020's `NoteFacingCastStart`.
    static void NoteCastPrepared(Spell const* spell);
    /// Item 1058: turns \a bot toward \a target for an action (a cast, the assist's swing): the
    /// `SetInFront` the bot code used, past the combat facing controller's UNIT_STATE_FOCUSING. Still
    /// refused under LOST_CONTROL / ROTATING and, while item 1020's hold runs, toward any unit but the
    /// held cast's target.
    static void FaceForAction(Player* bot, WorldObject const* target);

public:
    /// Item 512: this bot's open fight record (owned by its map thread; BotFightMgr).
    std::unique_ptr<BotFightMgr::Fight>& FightSlot() { return _fight; }

    /// Item 1234: the point this bot has chosen to stand on (its follow stop, its fight stand, the healer's spot, a
    /// nav-link mouth point), for the other members' spread test (`SpotCrowded`). False when it has none.
    bool GetClaimedSpot(float& x, float& y) const
    {
        if (!_claim.Has)
            return false;
        x = _claim.X;
        y = _claim.Y;
        return true;
    }
    void ClaimSpot(float x, float y) { _claim.Has = true; _claim.X = x; _claim.Y = y; }
    /// Item 1234: (x, y) lies within \a minYd (2D) of another party member on \a me's map, or of the spot another member
    /// claimed (`GetClaimedSpot`). \a ownSpot: (x, y) is where \a me stands now; a member standing there yields only when
    /// its guid is the higher one (one of two stacked bots moves, not both).
    static bool SpotCrowded(Player const* me, float x, float y, float minYd, bool ownSpot = false);

private:
    std::unique_ptr<BotFightMgr::Fight> _fight;
    std::unique_ptr<BotRotationState> _rotationState;
    std::unique_ptr<BotTravelState> _travelState;
    std::unique_ptr<BotGearState> _gearState;
    std::unique_ptr<BotSpecState> _specState;

    struct ClaimedSpot
    {
        bool Has = false;
        float X = 0.0f, Y = 0.0f;
    };
    ClaimedSpot _claim;

    /// Item 1234: a follower's stop point in an instance (`UpdateStopFollow`), in place of `FollowMovementGenerator` and
    /// the slot arc. The follower stands while its stop passes the tests (`StopFails`); when it fails it walks to the
    /// first point along the anchor's walked trail that passes (`PickFollowStop`). The random bearing and offset of a
    /// stop are drawn once, when it is picked.
    struct FollowStop
    {
        bool Has = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        char const* From = "";
        uint32 Tier = 0;
        uint32 Tested = 0;
        uint32 NextTestMs = 0;
        uint32 LastMs = 0;            ///< the last update the follow layer ran this (a gap is a resume)
        bool Issued = false;          ///< a walk to it was issued
        float IssueX = 0.0f, IssueY = 0.0f;
        uint32 Short = 0;             ///< walks that ended (or were refused) short of it without moving the bot
        bool Arrived = false;
        void const* Move = nullptr;   ///< the point move the walk installed (compared by identity)
        uint32 Paths = 0;             ///< reach pathfinds the pick that took it ran
        uint32 NextReachMs = 0;       ///< item 1258: the held stop's next reach re-test
        float ReachZ = 0.0f;          ///< the follower's z at the last reach test
    };
    FollowStop _stop;
    /// Item 1258: when the follower's path to the anchor was first seen cut (no stop passed, out of combat); 0 = not cut.
    uint32 _stopCutSinceMs = 0;
    /// Item 1258: the picks the current cut hold ran (one per BOT_STOP_TEST_MS), on the teleport row.
    uint32 _stopCutPicks = 0;
    /// Item 1301: the current cut hold already wrote its `mode=hold` row (the teleport could not help: the follower stands
    /// within BOT_STOP_CUT_NEAR_YD of the anchor, or the anchor stands off the navmesh).
    bool _stopCutHoldLogged = false;
    /// Item 1301: where the last cut teleport put the follower (the anchor's position then); a follower still within
    /// BOT_STOP_CUT_NEAR_YD of it and of the anchor holds instead of teleporting there again.
    struct { bool Has; uint32 MapId; float X, Y, Z; } _stopCutTele = { false, 0, 0.0f, 0.0f, 0.0f };
    /// Item 1293: the last stop pick that found no stop saw the follower's own path to the anchor cut (the same verdict as
    /// `_stopCutSinceMs`, in or out of combat); cleared by a pick that takes a stop. Opens the nav-link ask at any anchor distance.
    bool _stopPathCut = false;
    /// Stops dropped as unreached in a row (the unstick after `BOT_STOP_UNREACHED_PICKS`), re-plans since the last arrival
    /// and the reason the last held stop failed; the last `none` row.
    uint32 _stopUnreached = 0;
    uint32 _stopReplans = 0;
    char const* _stopLastFail = "";
    uint32 _stopNoneLogMs = 0;
    /// Item 1234: while the anchor stands in a use link's near mouth, a stop lies within this of the mouth (2D).
    struct StopMouth
    {
        bool Has = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, R = 0.0f;
    } _stopMouth;
    /// Item 1234: the anchor's walked positions as this follower saw them, newest last.
    std::deque<std::array<float, 3>> _anchorTrail;   // bot-state: owner BotAI
    ObjectGuid _anchorTrailOf;
    /// Item 1234: the follow in an instance (true: this owns the tick's movement).
    void UpdateStopFollow(Player* anchor, uint32 now);
    void NoteAnchorTrail(Player* anchor);
    /// Why a stop at (x, y, z) fails for \a anchor ("band", "z", "ray", "sight", "aggro"), nullptr when it passes.
    /// \a hi is the band's far edge.
    char const* StopFails(Player* anchor, float x, float y, float z, float hi);
    /// Item 1258: a PathGenerator path from the follower reaches (x, y, z): its type has neither PATHFIND_NOPATH nor
    /// PATHFIND_INCOMPLETE and its end lies within BOT_STOP_REACH_YD (3D). A point the follower stands on is reached
    /// without a pathfind; `paths` counts the pathfinds run.
    bool StopReached(float x, float y, float z, uint32& paths);
    void PickFollowStop(Player* anchor, uint32 now, bool fresh);
    void WalkToStop(Player* anchor, uint32 now);
    void StopUnstick(Player* anchor, uint32 now, char const* why);
    /// Item 1285: a follower far from its goal (the anchor, or the use link's mouth the anchor crossed from) that has not
    /// cut its distance to it by BOT_STALL_GAIN_YD in BOT_STALL_MS out of combat is stuck: it asks for a nav-link approach
    /// (`stalled`), else after BOT_STALL_LINK_ASK_MS more it is teleported to the anchor. True when this owns the tick.
    /// \a goal: what (gx, gy, gz) is; a new goal restarts the clock. A held approach's mouth (STALL_GOAL_APPROACH_MOUTH)
    /// that makes no progress drops the approach and teleports at once.
    enum : uint8 { STALL_GOAL_ANCHOR = 0, STALL_GOAL_CROSSED_MOUTH = 1, STALL_GOAL_APPROACH_MOUTH = 2 };
    bool UpdateFollowStall(Player* anchor, uint32 now, float gx, float gy, float gz, uint8 goal);
    uint8 _stallGoal = STALL_GOAL_ANCHOR;
    uint32 _stallBestMs = 0;      ///< when the distance to the goal last fell by BOT_STALL_GAIN_YD (0 = not tracking)
    float _stallBestYd = 0.0f;
    float _stallX = 0.0f, _stallY = 0.0f, _stallZ = 0.0f;   ///< where the follower stood when the window began
    float _stallAnchorX = 0.0f, _stallAnchorY = 0.0f, _stallAnchorZ = 0.0f;   ///< the anchor at the last sample

    void StartFollow(Unit* target, char const* why = "start");
    void StopFollow();
    /// Item 1179: in a dungeon run the follow's slot point (and any point the follower walks instead) keeps out of
    /// every un-engaged hostile's aggro radius (`BotDungeonMgr::MemberMoveAllowed`, kind `follow`). True while the
    /// slot is refused and this call owns the tick's movement (a walk to the nearest allowed point near the anchor,
    /// or a stand).
    bool FollowGateHolds(Player* anchor, float slotAngle);
    /// Item 1179: in a dungeon run a non-tank melee member's chase point keeps out of every un-engaged hostile's
    /// aggro radius (kind `melee_chase`). Item 1256: what is gated is where the bot ends up, not one sampled point:
    /// the wanted point on \a wantRel (relative to the target's facing), the end of every chase spline the bot runs and
    /// the spot it stands on are tested; the first refusal puts the bot in the gate's own mode for this target (it walks
    /// to a tested spot at melee reach that its navmesh path reaches, fixed in world space, nearest the wanted angle; with
    /// none it steps out of the radius, or stands; a walk that ends short of the spot gives it up). One
    /// `Group.pull.melee_gate` row per refusal. True while that mode owns the tick's movement.
    bool MeleeGateHolds(Unit* target, float wantRel);
    /// Item 1256: the gate's spot pick for \a target (`MeleeGateHolds`); \a why is the refusal that asked for it (empty: a
    /// routine re-pick, logged only when it ends in a step out or a stand). \a nearest / \a margin: the refusal's creature.
    void MeleeGatePick(Unit* target, float wantRel, char const* why, Creature* nearest, float margin, float testX, float testY,
        float testZ);
    /// Item 1233: whether the melee chase of \a target falls short of it: the navmesh path from the bot ends more than melee
    /// range from the target (PATHFIND_INCOMPLETE - the corridor is longer than the core's MAX_PATH_LENGTH polygons, as
    /// from a ledge to the floor under it - or PATHFIND_NOPATH). The chase generator walks such a path to its truncated end
    /// and stands there; the caller steers (`BotSteer::MoveTo`, whose wider search walks the long way) instead. Tested at
    /// most every 2 s per target.
    bool ChaseFallsShort(Unit* target);

    /// Which player the bot walks behind, or nullptr when there is none. The
    /// group's leader when it is a real player, else the party's first real
    /// player (the leader bot itself included), else - inside a dungeon run this
    /// manager drives (roadmap item 49) - the run's puller, the party's tank
    /// (nullptr for the puller itself: it is the one that walks), else the leader
    /// even for an all-bot party, else nullptr.
    ///
    /// One state comes before all of them (roadmap item 261): while the run's
    /// *human leash* holds - the party's real player stands outside
    /// `Bot.Dungeon.HumanLeashYards`, measured by `BotDungeonMgr` - nobody is the
    /// anchor at all. The leash exists to stop the party for someone who cannot
    /// follow, and with the shipped `Bot.Follow.Enabled = 1` the branch below
    /// would walk everyone (the puller included) back onto her and reset the very
    /// wait it is keeping. See that branch's own comment.
    Player* ResolveFollowTarget();

    /// Follow `ResolveFollowTarget()` when it is online and on the bot's own
    /// map. Shared by the `Leveling` goal and by the in-instance party
    /// behaviour, so both paths keep one definition of "who we follow"; stops
    /// following in every other case.
    /// @return the player it follows, or nullptr when there is none on this map.
    Player* FollowPartyAnchor();

    /// Roadmap item 323, part 2 - the **de-stack / caster-kite** pass, a 2 s sweep that keeps out
    /// of the route's way:
    ///   (a) when this bot and another parked bot stand on essentially one spot, the higher guid
    ///       steps aside to a deterministic per-guid offset (the reference's
    ///       `SpacingAngleForGuid` + 2 s sweep, `MidnightBotMgr.cpp:1064,5389-5425`);
    ///   (b) a ranged-posture bot whose victim has walked into melee on it backs off to its own
    ///       band instead of trading hits.
    /// Both halves are gated on the bot being *parked* (idle/following, no victim) or already
    /// chasing, so a bot walking its quest route is never pulled off it. `Bot.Spacing.Unstack`
    /// (default on) turns the pass off.
    void UpdateSpacing(uint32 now);

    /// The in-instance party's anchor: `ResolveFollowTarget()` validated (the
    /// follow layer is enabled, the anchor is online and on the bot's own map),
    /// **without** touching the movement generator. `FollowPartyAnchor()` and the
    /// assist both start from this, so "who we follow" stays one definition.
    /// @return the anchor, or nullptr when there is nobody to follow here.
    Player* ResolvePartyAnchor();

    /// Roadmap item 87: the assist an in-instance party member owes its party.
    /// Roadmap item 131: what it helps with is resolved over the *party*, not
    /// over the single member the bot follows - every member's fight, and every
    /// member under attack, whatever the group's leader is - and the anchor is
    /// only a preference inside that resolution. It still never looks for an
    /// enemy of its own, so an out-of-combat follower stays out of combat and
    /// cannot pull, and the target it picks is kept across ticks (`_assistTarget`)
    /// instead of being re-decided every tick.
    /// @param anchor the player this bot follows (may be null: the group's own
    ///        leader bot follows nobody)
    /// @return true while it holds a target: the caller must not re-issue the
    ///         follow then, because the chase owns the movement generator.
    bool UpdatePartyAssist(Player* anchor);

    /// Roadmap item 324: the open-world half of the party assist, for a bot on
    /// the `Leveling` goal grouped with a real player outdoors. Its one enemy is
    /// the victim of the real player this bot follows (`ResolveFollowTarget`, a
    /// per-bot anchor) - never its own find, never another member's - so a
    /// follower never pulls. The target is kept in `_assistTarget` and the
    /// engage itself is the shared tail (`AssistEngageTarget`), so the leash,
    /// the wait-for-attack grace and the threat ceiling all apply unchanged.
    /// @return true while it holds a target: the caller must not re-issue the
    ///         follow then, because the chase owns the movement generator.
    bool UpdatePartyAssistOpenWorld();

    /// Roadmap item 356: the Questing half. Takes the `BotQuestMgr` route hold when the followed
    /// real player fights a victim (and the route holds no target of its own, and no travel plan
    /// is in transit), runs the open-world assist while held, and releases the hold when the
    /// fight ends or after `BOT_QUEST_ASSIST_CAP_MS` (a capped victim is not re-taken).
    /// \a enabled = `Bot.Assist.OpenWorld.Questing`; false releases a hold in flight.
    void UpdateQuestingAssist(bool enabled);

    /// The engage the in-instance and the open-world assists share: apply the
    /// threat ceiling (`AssistHoldsForThreat`), dismount if mounted, start the
    /// attack and put the bot into combat with the enemy, face it, and take the
    /// role's posture (`UpdateCombatPosture`). A faithful move out of
    /// `UpdatePartyAssist` (roadmap item 324), so both callers behave the same.
    /// @param target the enemy to engage
    /// @param anchor the followed player, the threat ceiling's wait-for-attack
    ///        reference
    /// @return true while the bot is on the target; false when it must hold and
    ///         the caller must re-issue the follow
    bool AssistEngageTarget(Unit* target, Player* anchor);

    /// What `ResolvePartyAssistTarget` decided: the enemy, the member whose
    /// fight it is (the assist's log line names it, and it is the member the
    /// enemy was picked for), and why that enemy was picked.
    struct AssistPick
    {
        Unit* Target = nullptr;
        Player* Aided = nullptr;
        std::string Reason;
    };

    /// Non-tanks join the anchor's/tank's fight. The in-instance party tank
    /// picks from its threat view (`ResolveTankThreatPick`) and only falls
    /// through to the ordinary party victim when the view gives nothing. All
    /// targets obey the assist leash.
    /// @param current the target the assist holds now (the tank's stay rule reads it)
    AssistPick ResolvePartyAssistTarget(Player* anchor, Unit* current = nullptr);

    /// How a mob of the party's fight stands towards the tank (item 998), read off
    /// the mob's own threat list: `Loose` - its current victim is a party member
    /// other than this bot and not another party tank; `Slipping` - its victim is
    /// this bot and another member holds at least 90% of the bot's threat;
    /// `Held` - otherwise.
    enum class TankHold : uint8 { Held, Slipping, Loose };

    /// One mob of the tank's threat view.
    struct TankThreatEntry
    {
        Unit* Mob = nullptr;
        TankHold Hold = TankHold::Held;
        Player* LooseOn = nullptr;      ///< the member it is hitting (Loose only)
        bool OnHealer = false;          ///< LooseOn is the party healer
        float MyThreat = 0.0f;          ///< this bot's threat on it
        float TopThreat = 0.0f;         ///< the highest threat on its list
        Unit* TopHolder = nullptr;      ///< who holds TopThreat
        float OtherTop = 0.0f;          ///< the highest threat of another party member
        float Distance = 0.0f;          ///< from this bot
    };

    /// The tank's threat view: the party's fight (`PartyFightEnemies` filtered to
    /// the mobs on some member's threat list that are alive, in the assist's reach
    /// and carry no no-damage mark), each mob classified by `ClassifyForTank`.
    std::vector<TankThreatEntry> BuildTankThreatView();
    /// One mob's entry of the view (also used for a current target outside the view).
    TankThreatEntry ClassifyForTank(Unit* mob);
    /// The tank's switch rule (item 998). It stays on \a current until \a current
    /// is held, except that a mob loose on the healer takes it off a target loose on
    /// a non-healer or slipping; otherwise the order is: loose on the healer, loose
    /// on another member, the slipping mob with the smallest margin, \a current if
    /// held, a marked enemy, the nearest attacker. Empty when the view has nothing.
    AssistPick ResolveTankThreatPick(Player* anchor, Unit* current);
    /// The threat read the tank's pick line carries: "tank threat X of top Y ('Z', P%)".
    std::string TankThreatRead(TankThreatEntry const& entry) const;

public:
    /// The current victim of \a mob's threat list, else its plain victim.
    static Unit* ThreatVictimOf(Unit* mob);
    /// The party member other than \a bot (and not another party tank) that \a mob's
    /// current victim is, or nullptr: the "loose" test the tank view and the rotation's
    /// `untaunted` target, `target_loose` and `loose_enemies` gates share.
    static Player* LooseVictim(Player* bot, Unit* mob);
    /// Every alive enemy of \a bot's party fight: the owners of every member's
    /// `GetThreatenedByMeList()` plus every member's attackers, on the bot's map.
    static std::vector<Unit*> PartyFightEnemies(Player* bot);
    /// Item 1078: a creature of the party's fight is hitting a member of \a bot's
    /// party (its threat victim is a party member), other than \a except.
    static bool PartyMemberUnderAttack(Player* bot, Unit const* except = nullptr);
    /// The rotation's fallback victim for an in-instance party tank: its threat
    /// view's pick with no current target (item 998), nullptr when there is none.
    static Unit* TankThreatPick(Player* bot);
    /// Whether the in-instance hazard escape is under way (a ground hazard or a held
    /// front arc this bot is leaving): the rotation starts no cast that holds it in place.
    bool IsHazardEscaping() const { return _hazardAvoidActive || _carriedMoving || _blockMoving; }
    /// Item 1266: the spot this bot's hazard escape walks to; false with none.
    bool GetHazardSpot(float& x, float& y) const
    {
        if (!_hazardAvoidActive || !_hazardHasMove)
            return false;
        x = _hazardMoveX;
        y = _hazardMoveY;
        return true;
    }
    /// Item 1266: the spot this bot is taking a carried area (a `bot_hazard_spell_area` aura row) to; false when it
    /// carries none - another bearer keeps its own drop clear of it.
    bool GetCarriedSpot(float& x, float& y) const
    {
        if (!_carriedActive || !_carriedHasSpot)
            return false;
        x = _carriedX;
        y = _carriedY;
        return true;
    }
    /// Whether \a spell, cast now, holds \a bot in place (the test
    /// `Unit::IsMovementPreventedByCasting` applies to a running cast).
    static bool CastHoldsInPlace(Player const* bot, SpellInfo const* spell);
    /// Item 1266: whether \a bot fights a boss encounter: \a victim is a dungeon or world boss, or the instance has an
    /// encounter in progress.
    static bool InBossEncounter(Player const* bot, Unit const* victim);
    /// Item 1266: the `bot_boss_arena` row of the boss \a bot fights (its victim's, else the party tank's victim's) in a
    /// boss encounter: the centre (the row's, else the boss's home position) and radius.
    static bool ResolveBossArena(Player const* bot, Unit const* victim, float& x, float& y, float& radius);
private:

    /// Item 768: the raid target icons the in-instance assist reads. The ordered icon list of this bot's role
    /// (`Bot.Assist.Marks.Tank|Melee|Ranged`), read at use; empty = the role's mark step is off.
    std::vector<uint8> AssistMarkList() const;
    /// The icon slot (0-7) the party's group has on `unit`, or -1.
    int AssistIconOn(Unit const* unit) const;
    /// Rank of `unit`'s icon in this bot's list (0 = first); INT_MAX when unmarked or not in the list.
    int AssistMarkRank(Unit const* unit) const;
    /// Whether `unit` carries a `Bot.Assist.Marks.NoDamage` icon (a crowd-controlled mob).
    bool CarriesNoDamageMark(Unit const* unit) const;
    /// The first unit of this bot's icon list that is a candidate (`IsAssistTargetInReach` and `IsPartyFighting`).
    Unit* PickMarkedTarget(uint8* iconOut);
    /// The bot tank places Skull on `target` when the Skull slot is free (`Bot.Assist.Marks.TankPlaces`).
    void TankPlaceSkull(Unit* target);

    /// Whether `target` is an enemy the assist may keep: alive, attackable for
    /// this bot, and within `Bot.Assist.Leash` of *some* member of the party on
    /// this map. The leash is what stops a fleeing mob from dragging the bot out
    /// of the party; measuring it from the nearest member and not from the
    /// follow anchor alone is what stops it from refusing the fight the party is
    /// already in (roadmap item 131).
    bool IsAssistTargetInReach(Unit* target);

    /// Whether the party is still fighting `target` (it is a member's victim, or
    /// it attacks a member - this bot included): the moment nobody is, the
    /// assist drops it and stops attacking.
    bool IsPartyFighting(Unit* target);

    /// Whether `member` is a member of this bot's party on its own map that it
    /// can help: alive, and not the bot itself.
    bool IsPartyMate(Player const* member) const;

    /// Whether the party has anybody else on this map to help at all.
    bool HasPartyMate() const;

    /// Whether `unit` is this bot or one of its party's members, alive and on
    /// its own map - the leash's and the ceiling's own definition of "the
    /// party" (a mob's current victim, a member's threat read).
    bool IsPartyFighter(Unit const* unit) const;

    /// The member the party's threat discipline on `target` is measured against:
    /// the party's designated tank when it is in this fight (this bot itself
    /// included - roadmap item 152: a tank that cannot see itself here is held
    /// against whoever out-threatens it, which is exactly the bug the item
    /// fixes), else the member holding the most threat on it - the tank in fact, which is what a party
    /// of bots (and the live run's bot tank) has. The follow anchor is never a
    /// reference of its own: while the human still holds the enemy she *is* the
    /// party's top threat and item 96's rule reads her through this, and once
    /// she has lost it, holding whoever took it would only freeze the party; her
    /// anchor role is the wait-for-attack grace in `AssistHoldsForThreat`.
    /// Nullptr when no member of the party has engaged the enemy at all.
    Player* ResolveThreatReference(Unit* target);

    /// Item 998: the threat ceiling's reference for a non-tank in an instance - the party's living
    /// tank on this map (with two, the one with more threat on `target`). Nullptr outside an
    /// instance, for a tank, or with no living party tank on the map; `ResolveThreatReference`
    /// is the reference then.
    Player* ResolveInstanceTank(Unit* target) const;

    /// Roadmap item 96 rank 2: the threat ceiling. A follower may not
    /// out-threaten the member the enemy must keep - the party's tank, which is
    /// what `ResolveThreatReference` resolves - and it does not open on that
    /// enemy before the tank has produced any threat on it.
    ///
    /// It is a hold on top of the target rule, never a target rule of its own:
    /// the enemy stays the assist's enemy (so the bot does not re-decide it
    /// every tick), the bot just stops swinging at it. In an instance with a
    /// living party tank (`ResolveInstanceTank`) the reference is that tank and
    /// a non-tank on top of a mob the tank holds is held as well; elsewhere the
    /// member that holds the enemy's threat is never held itself (roadmap item
    /// 131: the live run had the enemy's own threat holder told to stop
    /// swinging), an enemy only the
    /// bot fights (its own self-defence) is never held back, and a party with
    /// nobody engaged with the enemy keeps the wait-for-attack grace it had.
    /// @return true while the bot must hold its swing on `target`.
    bool AssistHoldsForThreat(Unit* target, Player* anchor);

    /// Stop the swing the assist itself started, without letting go of the
    /// target it picked (`UpdatePartyAssist`'s ceiling does exactly this and
    /// then re-checks the next tick).
    void StopAssistAttack();

    /// Drop the assist target, and stop the attack only when the victim is the
    /// one the assist itself started - never the quest controller's or the
    /// rotation's own self-defence victim. \a why is the caller's reason: when a
    /// target was held the drop is logged as
    /// `Bot 'X' drops its assist target 'N' (entry E): <why>`.
    void StopPartyAssist(char const* why);

    /// Behaviour for a bot that stands inside an instance its guide route does
    /// not belong to (roadmap item 49; `BotQuestMgr::HoldsRouteInInstance` froze
    /// the route): be a party member. It follows the party's real player whatever
    /// its goal is, and when there is no member to follow - no group at all, an
    /// all-bot party's own leader, or a target on another map - it holds where
    /// it stands (the run's own puller is the third case: roadmap item 49's
    /// `BotDungeonMgr` moves it, so it follows nobody and advances instead). All
    /// three are logged once per transition, because "nobody to follow" is the
    /// interesting state when a party is supposed to be running a dungeon.
    void UpdateInstanceParty();

    /// Roadmap item 152: hold the bot where its role fights, *relative to the
    /// enemy the assist is killing* - not relative to the player it follows. The
    /// tank walks into the game's own melee range of its victim; a ranged member
    /// and the healer keep their distance from it, at their own bearing on the
    /// party's arc, so the party spreads around the fight instead of stacking in
    /// melee. This is the fight's posture only: out of combat the party keeps the
    /// behind-only travel arc (`ResolveFollowSlot`), which is what stops a
    /// follower overtaking the human in a corridor. One line per posture change
    /// (and every `BOT_COMBAT_POSTURE_RELOG_MS` after that) names the posture, the
    /// actual distance and the bot's threat on the enemy.
    /// @param target the enemy the assist holds
    /// @param anchor the player this bot follows (its arc slot keys the bearing;
    ///        may be null - an all-bot party's own leader follows nobody)
    void UpdateCombatPosture(Unit* target, Player* anchor);

    /// Item 767: the tank's attackers in melee reach of it outside its front arc.
    uint32 CountTankAttackersBehind() const;
    /// Item 767 (`Bot.Combat.TankFrontArc`): a tank with 2+ attackers, one of them behind it, steps
    /// back off its facing (throttled); true when it issued the step.
    bool TankStepBack(Unit* target, bool inReach, uint32 behind, uint32 attackers);

    /// Roadmap item 139: the quest layer's own hazard detector
    /// (`BotHazardMgr`), applied to the *fight*. Ground effects and hostile
    /// front-arc spells being cast at the bot are what the user's report is
    /// about: an in-instance follower stood in whatever was cast at it while it
    /// assisted and died. A hazard pre-empts the assist for as long as it is
    /// present (the reference's rule: a mechanic's decision overrides the
    /// generic layer) and hands the movement slot back the tick it is gone - the
    /// assist's own target is deliberately left untouched, so the bot walks back
    /// into the fight it never dropped. A front arc is left *sideways*, not by
    /// running, so this cannot degenerate into kiting.
    /// @return true while the avoidance owns the movement generator.
    bool UpdateCombatHazardAvoidance();
    /// Item 1324: a bot standing in a harmful magma/slime liquid (its LiquidType's spell on it, or the lava tick)
    /// walks to the nearest spot out of it, in and out of combat, whatever its goal; consumes the tick while it does.
    bool UpdateLiquidHazard(uint32 now);
    /// Item 1266: the bot carries an aura that ends in an area spell at itself (`BotHazard::GetCarriedArea`): it takes
    /// the area to a spot more than its radius plus a margin from every other member before the aura expires.
    /// \a query is the tick's hazard query (the effect shapes); @return true while it owns the movement.
    bool UpdateCarriedAreaAvoidance(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& query);
    /// Item 1266: a non-tank bot stands on the path of a creature charging a target (a `bot_hazard_creature_charge`
    /// row), one bot per charger from the party's shared plan (`BotHazard::PlanChargeBlocks`); @return true while it
    /// owns the movement.
    bool UpdateChargeBlock();

    /// General, goal-independent corpse recovery. Returns true while the bot is
    /// dead/a ghost (the caller must skip everything else); false once alive.
    bool HandleCorpseRecovery(uint32 diff);

    /// Roadmap item 218's second half: the server-wide dungeon death rule
    /// (`Death.DungeonReviveAtEntrance`). A bot has no client to release with, so
    /// its recovery performs the release itself: it holds its corpse for the
    /// reference's stall (`Bot.CorpseRecovery.ReleaseStallMs`, or
    /// `GroupRezWaitMs` when a resurrection is *actually possible* - roadmap item
    /// 251's `ResolveRezWait` - plus the deterministic release jitter) and is
    /// then put back at the dungeon's entrance - `Player::GetDungeonEntrance`,
    /// the same resolve a human's release uses - instead of at the map's
    /// graveyard. It is not a bug-questing strategy and so is not under
    /// `Bot.CorpseRecovery.Enabled`: the rule is about *where a dungeon death puts
    /// a player back*, for a human exactly as for a bot. Returns true while the bot
    /// is still down; false when it has been revived or the rule does not apply
    /// (no entrance resolvable for the map - the caller then keeps the old
    /// behaviour).
    bool HandleDungeonDeath(uint32 now);

    /// The revive the rule above performs: put the bot at the dungeon's entrance
    /// (`Player::GetDungeonEntrance`) at full health and clear the corpse, the ghost
    /// flag and movement - the same near teleport plus `ResurrectPlayer` shape the
    /// framework revive uses. Returns false when no entrance resolves for this map
    /// (the caller then keeps the old behaviour).
    bool ReviveAtDungeonEntrance(uint32 now);

    /// Clear the dungeon death rule's clocks (roadmap items 218/251): the bot is
    /// alive again, so its next death decides from scratch.
    void ResetDungeonDeath();

    /// Roadmap item 251: what the corpse's own release-vs-wait decision came out
    /// as - whether a resurrection is *actually possible*, not whether some healer
    /// class happens to be alive.
    struct RezWait
    {
        enum class Shape
        {
            Carrier,        ///< an alive party member in reach carries a resurrection
            NoCarrier,      ///< no alive party member carries one at all
            CarrierTooFar,  ///< a carrier is alive, but the corpse is past the reach bound
            OtherInstance,  ///< the only carrier stands in another instance of the corpse's map
        };

        Shape Reason = Shape::NoCarrier;
        /// The nearest alive carrier in the corpse's *own* map (map identity, not the
        /// map id: a second instance of the same map shares the id) - the member the
        /// decision's log line names. Only set when somebody carries a resurrection.
        Player* Carrier = nullptr;
        /// The carrier's resurrection spell (its out-of-combat one, else its battle
        /// res); 0 when there is no carrier.
        uint32 SpellId = 0;
        /// How far the carrier stands from the corpse, in yards.
        float Distance = 0.0f;
        /// `Bot.CorpseRecovery.RezReachYards` - the bound the decision was taken
        /// against, echoed for the caller's log line.
        float ReachYards = 0.0f;

        /// Whether a resurrection is actually possible: the corpse waits.
        bool Waits() const { return Reason == Shape::Carrier; }
    };

    /// Roadmap item 251's capability test, replacing the reference's
    /// `group_can_rez` class list: is there an alive group member *other than the
    /// corpse*, in the corpse's own map (map identity, the `ResolvePartyAnchor`
    /// test - a map id is equal across two instances of the same map, roadmap item
    /// 265), that carries a resurrection spell at all - either its
    /// class's out-of-combat resurrection or its battle res
    /// (`BotRotationMgr::ResurrectSpellOf`, the same spellbook-by-effect scan item
    /// 247's assistant casts from) - and stands within
    /// `Bot.CorpseRecovery.RezReachYards` of it? The nearest carrier is returned so
    /// the caller can name it. Anything else - nobody carries one, or the carrier
    /// cannot reach the corpse - is a *release*, never a wait; a bare distance to a
    /// carrier that can walk over, and a spent battle-res charge, are not.
    RezWait ResolveRezWait(Player* corpse) const;

    ObjectGuid _followTarget;
    bool _following = false;
    /// The chase angle the running follow was started with (`StartFollow`). The
    /// party's arc has one slot per follower, so a follower whose slot moved -
    /// a member joined or left the group - is re-issued its chase angle.
    float _followSlotAngle = 0.0f;
    /// Item 1179: the follow gate's state (`FollowGateHolds`): the next test, whether the slot is refused, and the
    /// last `resume` follow row.
    uint32 _followGateNextMs = 0;
    bool _followGateHeld = false;
    uint32 _followResumeLogMs = 0;
    /// Item 1179: the melee chase gate's state (`MeleeGateHolds`): the next test and the target it was made for.
    /// Item 1256: whether the gate's own mode holds for that target (`_meleeGateOwn`), the spot it picked (`_meleeGateSpot`,
    /// valid with `_meleeGateSpotSet`; `_meleeGateHeld`: no spot, the bot stepped out or stands), the target's position at
    /// the pick, the last pick's time and the chase spline whose end was last tested.
    uint32 _meleeGateNextMs = 0;
    ObjectGuid _meleeGateTarget;
    bool _meleeGateOwn = false;
    bool _meleeGateHeld = false;
    bool _meleeGateSpotSet = false;
    Position _meleeGateSpot;
    Position _meleeGateTargetAt;
    uint32 _meleeGatePickMs = 0;
    uint32 _meleeGateSplineId = 0;
    /// Item 1297: the ledge drop the last `ledge_drop` refusal found (its rule, z fall, the way-back path's type, the
    /// spline's point count), for its row.
    char const* _meleeGateDropRule = "";
    float _meleeGateDropDz = 0.0f;
    uint32 _meleeGateDropBackType = 0;
    uint32 _meleeGateDropPoints = 0;
    /// Item 1256: since when the bot stands short of its spot (or out of melee reach of the target on it), and the spot
    /// it gave up on that way (no candidate within `BOT_MELEE_GATE_FAILED_YD` of it is picked again for this target).
    uint32 _meleeGateShortSinceMs = 0;
    bool _meleeGateFailedSet = false;
    Position _meleeGateFailed;
    /// Item 1179: the pet gate's next test (`BotDungeonMgr::OpenAllowed`, kind `pet`).
    uint32 _petGateNextMs = 0;
    // Item 1265: next test of the starter-pet grant for a hunter bot with no pet
    uint32 _petGrantNextMs = 0;
    void TryGrantStarterPet();
    /// Item 1219: when the follow was last re-issued for a follower standing far behind a still anchor.
    uint32 _followRepathMs = 0;
    /// Item 1219: the follow re-issues that left the bot on one spot, that spot, and the unstick walk's deadline.
    uint32 _followNudges = 0;
    float _followNudgeX = 0.0f;
    float _followNudgeY = 0.0f;
    uint32 _followUnstickUntilMs = 0;
    /// What the last in-instance tick logged: -1 nothing yet, 0 no member to
    /// follow (holding position), 1 following one. Only the *transition*
    /// is logged, so a dungeon session produces one line, not one per tick.
    int8 _instancePartyState = -1;
    /// Item 833: the (target, state) the last `Group.follow.follow` row was written for, so a re-issue to the same
    /// target (`FollowPartyAnchor`, every tick) writes nothing. Per bot, map thread only.
    std::string _followEventKey;
    /// Write a `Group.follow.follow` row when (target, state) differs from `_followEventKey`.
    void EmitFollow(char const* state, Unit const* target, uint32 slot, uint32 of, char const* why);
    /// The enemy the in-instance assist is fighting. A tank may change it only
    /// to peel an attacker off another party member (healer first).
    ObjectGuid _assistTarget;
    /// Roadmap item 356: when the Questing route hold was taken (0 = none), the victim it was
    /// taken for, and the victim whose 60 s cap expired (never re-held for that one).
    uint32 _questAssistStartMs = 0;
    ObjectGuid _questAssistVictim;
    ObjectGuid _questAssistCapped;
    /// When `_assistTarget` was picked (`Bot.Assist.WaitForAttack` is measured
    /// from here, not from the mob's or the party's combat state, so the count
    /// starts when this follower actually joined the fight).
    uint32 _assistTargetSinceMs = 0;
    /// Item 768: when this bot tank last tried to place Skull (at most once per 2 s).
    uint32 _tankMarkTryMs = 0;
    /// What the last threat check decided: true while the bot holds its swing on
    /// `_assistTarget` because of the ceiling. Only the *transition* is logged,
    /// so a held fight is one line, not one per tick - and a hold that lasts
    /// re-states itself every `BOT_ASSIST_HOLD_RELOG_MS` so a long pause is never
    /// silent.
    bool _assistThreatHold = false;
    /// When the hold was last logged (`BOT_ASSIST_HOLD_RELOG_MS`).
    uint32 _assistHoldLogMs = 0;
    /// Roadmap item 152: the posture the last fight-posture line named (0xFF =
    /// nothing logged yet) and when - so a change logs at once and a lasting
    /// posture re-states itself on the `BOT_COMBAT_POSTURE_RELOG_MS` interval.
    uint8 _combatPostureLogged = 0xFF;
    uint32 _combatPostureLogMs = 0;
    /// Next retry after a chase is installed but stationary outside melee reach.
    uint32 _nextMeleeChaseRetryMs = 0;
    /// Item 1233: `ChaseFallsShort`'s last answer, its target and the next test's time; whether its row was written.
    ObjectGuid _chaseShortTarget;
    uint32 _chaseShortTestMs = 0;
    bool _chaseShort = false;
    bool _chaseShortLogged = false;
    /// Item 767: the chase the melee branch last installed (compared by identity: a chase another
    /// path installed is not this one) and whether it was the angled one behind the target.
    /// `AbstractFollower` does not expose a chase's angle, so the branch remembers it.
    void const* _meleeChaseGenerator = nullptr;
    /// Item 1298: the melee chase holds a nav-link approach for its target (released when the chase stops needing it).
    bool _chaseApproachHeld = false;
    bool _meleeChaseBehind = false;
    /// Item 767: the geometry the last posture line reported (the melee bot's side of the
    /// target's flank, or the tank's count of attackers behind it; -1 = not melee).
    int32 _combatPostureGeometry = -1;
    /// Item 767: the tank's step back - earliest next step, and whether a step's point move is the
    /// active movement (the melee chase leaves it alone until it ends).
    uint32 _nextTankStepMs = 0;
    bool _tankStepActive = false;
    // Item 1160 (diagnostic): the last update's position, for Movement.z.jump.
    struct LiftDiag { bool Has = false; uint32 Map = 0; float X = 0.0f, Y = 0.0f, Z = 0.0f; } _liftDiag;
    void NoteSplineLift();
    /// Item 1297: the member's recent positions (`Trail`, newest last) and its last ledge drop: a z fall of more than
    /// `BOT_CLIMB_DROP_Z_YD` (Shadowfang Keep's hall floor z 94 into the z 92 pocket under it). `Before` is the trail as it
    /// stood before the drop, `Used` the climb back taken (or refused) for it, `UntilMs` the climb's jump in flight.
    struct DropPoint { float X = 0.0f, Y = 0.0f, Z = 0.0f; uint32 Ms = 0; };
    struct DropTrack
    {
        std::vector<DropPoint> Trail;
        uint32 TrailMap = 0;
        bool Has = false;
        bool Used = false;
        uint32 Map = 0;
        uint32 Ms = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, FromZ = 0.0f;
        std::vector<DropPoint> Before;
        uint32 UntilMs = 0;
        float ToX = 0.0f, ToY = 0.0f, ToZ = 0.0f;
        /// The last update's position.
        bool LastSet = false;
        uint32 LastMap = 0;
        float LastX = 0.0f, LastY = 0.0f, LastZ = 0.0f;
    } _drop;
    void NoteLedgeDrop(uint32 now);
    /// Item 1297: the climb back of a member whose path to the anchor is cut after a ledge drop: a jump to a pre-drop
    /// point on the anchor's side. True when the jump was launched.
    bool TryClimbBack(Player* anchor, float ax, float ay, float az, uint32 now);
    /// Next re-issue of a ranged stand-off the enemy has walked inside of (the
    /// active chase never re-reads its own range - `BOT_COMBAT_BAND_RETRY_MS`).
    uint32 _nextBandRetryMs = 0;
    /// Item 1032: the ranged/healer band's line of sight. A band spot with no line of sight to the
    /// target is left for the nearest point on the path towards it that has one (`TakeBandLineOfSight`);
    /// the distance that point stands at then lowers the band's near edge for that target, so the
    /// too-close re-issue does not walk the bot straight back behind the wall.
    ObjectGuid _bandLosTarget;
    float _bandLosMinRange = 0.0f;
    uint32 _nextBandLosMs = 0;
    bool TakeBandLineOfSight(Unit* target, float maxRange);

    /// Item 1032: the party healer's spot, anchored on the party's tank (`UpdateHealerSpot`): a point on a
    /// ring `Bot.Heal.SpotDistance` around the anchor that sees it, picked once and then held - re-picked
    /// only when the anchor moved, the spot lost sight of it or a mob reached the healer in melee.
    ObjectGuid _healerSpotAnchor;
    Position _healerSpotAnchorPos;
    Position _healerSpot;
    bool _healerSpotValid = false;
    uint32 _nextHealerSpotMs = 0;
    /// The point move this branch last installed (compared by identity, like `_meleeChaseGenerator`).
    void const* _healerSpotMove = nullptr;
    /// @return true when the healer's position is the tank-anchored spot's business this tick (the band is
    /// not run); false when no anchor or no spot exists, which leaves the enemy band in charge.
    bool UpdateHealerSpot(Unit* target);
    /// @return the anchor of the healer's spot: the party's living tank on this map, else the party member
    /// \a target attacks; nullptr when neither exists. \a role names which one it is.
    Player* ResolveHealerSpotAnchor(Unit* target, char const*& role) const;
    bool PickHealerSpot(Player* anchor, char const* role, Unit* target, char const* reason);

    /// Item 1072: an in-instance damage dealer's line of sight to the party healer, the tank and its victim,
    /// tested every `BOT_PARTY_SIGHT_MS` in combat with the healer spot's two-way eye-height test; a
    /// `Combat.spacing.party_sight` row at combat start, on each change and at combat end.
    struct PartySight
    {
        bool Active = false;
        uint32 NextMs = 0;
        int32 HealerLos = -1;
        int32 TankLos = -1;
        int32 VictimLos = -1;
    };
    PartySight _partySight;
    void TrackPartySight(uint32 now);
    /// Item 1160: a creature the bot is in combat with only through its own `SetInCombatWith` (the pull's and the
    /// assist's open: the creature never engaged, nobody is on its threat list, so its chase and the core's no-path
    /// evade never run) that the bot can neither see nor walk to for `BOT_UNREACHABLE_UNENGAGED_MS`: the bot ends
    /// that combat, stops attacking it and leaves it alone for `BOT_UNREACHABLE_FORGET_MS`.
    void DropUnreachableUnengaged(uint32 now);
    struct UnreachableWatch
    {
        uint32 SinceMs = 0;
        float BestDist = 0.0f;
    };
    std::unordered_map<ObjectGuid, UnreachableWatch> _unreachableWatch;   // bot-state: owner BotAI
    /// When and where the bot dropped each creature it leaves alone.
    struct UnreachableDrop
    {
        uint32 Ms = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };
    std::unordered_map<ObjectGuid, UnreachableDrop> _unreachableDropped;   // bot-state: owner BotAI
    uint32 _unreachableCheckMs = 0;
    /// @return the party's living tank and healer on this bot's map (either nullptr when none).
    void ResolvePartySightRoles(Player*& healer, Player*& tank) const;

    /// Item 1072: a melee damage dealer's chase angle in an instance with a live party healer (`PickMeleeDpsAngle`):
    /// behind a new victim, re-picked only when the bot at melee reach lost sight of its victim or the healer
    /// (item 1078); never more often than `BOT_HEALER_SPOT_REPICK_MS`, never during a cast or a facing hold.
    struct DpsSpot
    {
        bool Has = false;       ///< a pick was made (a spot or none) on this geometry
        bool Valid = false;     ///< ... and found a spot
        bool HealerSeen = false;
        ObjectGuid Victim;
        Position VictimPos;
        Position HealerPos;
        Position TankPos;
        Position Spot;
        float Angle = float(M_PI);
        float Tolerance = float(M_PI_4);
        uint32 NextMs = 0;
        uint32 MissSinceMs = 0;      ///< item 1078: since when the melee place misses the victim's or healer's sight
    };
    DpsSpot _dpsSpot;
    /// The angle of the melee chase this branch last installed (`_meleeChaseGenerator`).
    float _meleeChaseAngle = float(M_PI);
    /// @return true when \a target is held by another party member in an instance with a live healer; \a healerAt
    /// is the healer bot's spot when it has one, else where it stands.
    bool ResolveDpsSight(Unit* target, Player*& healer, Player*& tank, Position& healerAt, float& healerEye) const;
    void NoteDpsSpotContext(Unit* target, Player* tank, Position const& healerAt);

    /// Item 1078: a ranged damage dealer's or the party healer's stand in an instance, in a group (`UpdateStandSpot`):
    /// it stays where it stands while it sees and reaches the units it has to (a damage dealer: its victim at the
    /// rotation's longest spell range and the party healer; the healer: the tank and every member below 90% health,
    /// at `Bot.Heal.Range`). A miss lasting `BOT_STAND_MISS_GRACE_MS` walks it to the shortest-walk candidate point
    /// that restores them and is outside every resting creature's aggro radius, else to the nearest point toward the
    /// tank that restores them.
    struct StandSpot
    {
        uint32 NextTestMs = 0;
        uint32 MissSinceMs = 0;
        uint32 NextPickMs = 0;
        void const* Move = nullptr;  ///< the point move this rule last installed (compared by identity)
    };
    StandSpot _stand;
    /// @return true when the stand owns the bot's movement this tick (in an instance, in a group, on a living target).
    bool UpdateStandSpot(Unit* target, CombatPosture posture);
    /// The melee damage dealer's chase angle and tolerance on \a target (behind when no healer applies). For a melee
    /// healer (item 1073) the angle is the first melee spot that sees the tank and every other party member, else
    /// the first that sees the tank.
    void PickMeleeDpsAngle(Unit* target, float& angle, float& tolerance);

    /// Item 1020: the facing hold of the cast in progress (`NoteFacingCastStart`).
    struct FaceHold
    {
        bool Active = false;
        ObjectGuid CastId;
        uint32 SpellId = 0;
        ObjectGuid Target;
        uint32 StartMs = 0;
        int32 CastMs = 0;
        float StartDistance = 0.0f;
        float Radius = 0.0f;          // the strafe circle around the target
        bool Strafe = false;          // the hold replaced an away move with a strafe
        bool MovingCast = true;       // the spell can be cast while moving (the strafe cannot cancel it)
        bool StandStill = false;      // ... or, with neither side clear, stopped the bot
        bool SplitLogged = false;     // item 1105: this cast's chase_floor_split row is written
        int8 Side = 0;                // +1 left (counter-clockwise around the target), -1 right, 0 none
        bool WarnedBackward = false;  // one `face_hold backward_move` per cast
        float MaxHeadingDeg = 0.0f;   // the widest spline heading off the target bearing seen
        float MaxCentreHeadingDeg = 0.0f;  // ... and off the arc's centre while strafing
        uint32 Segments = 0;          // strafe arcs launched
        float ArcCenterX = 0.0f, ArcCenterY = 0.0f;  // the target's position the arc circles
        bool ArcClipped = false;      // a collision cut the last arc short
        bool Jumped = false;          // the bot was teleported mid-cast: the strafe ended there
        uint32 Probes = 0;            // collision probes over the cast's arc builds
        uint32 MaxLaunchProbes = 0;   // ... the most one launch used
        float BotStartX = 0.0f, BotStartY = 0.0f;        // the bot's and the target's positions at cast start:
        float LastX = 0.0f, LastY = 0.0f;                // the bot's position at the last facing sample
        float SelfApproachYd = 0.0f;                     // its own movement along its facing (toward the target)
        float TargetStartX = 0.0f, TargetStartY = 0.0f;  // the bot's own radial move against the target's start
        // The chase the strafe replaced, re-installed once the cast ends.
        bool RestorePending = false;  // a cancelled cast's restore waits for the AI tick
        ObjectGuid RestoreTarget;
        bool RestoreHasRange = false;
        float RestoreMin = 0.0f, RestoreMinTol = 0.0f, RestoreMaxTol = 0.0f, RestoreMax = 0.0f;
        bool RestoreHasAngle = false;
        float RestoreAngle = 0.0f, RestoreAngleTol = 0.0f;
    };
    FaceHold _faceHold;

    /// Item 1219: the knockback whose landing the AI tick logs two seconds after its launch.
    struct KnockbackWatch
    {
        bool Active = false;
        bool Landed = false;
        uint32 LandMs = 0;
        uint32 DueMs = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };
    KnockbackWatch _knockback;

    /// Item 1058: the swing bad-facing episode open on the bot's melee swing (`NoteSwingResult`).
    struct SwingFacing
    {
        bool Active = false;
        ObjectGuid Victim;
        std::string VictimName;
        uint32 Entry = 0;
        uint32 StartMs = 0;
        uint32 Refused = 0;           // refused swing checks, both hands
        uint32 OffHand = 0;           // ... of them the off hand's
        float AngleDeg = 0.0f;        // the victim off the bot's facing at the first refusal
        float MaxAngleDeg = 0.0f;
        bool Moving = false;          // the bot was moving at the first refusal
        uint32 Motion = 0;            // the active movement generator type then
        bool Behind = false;          // item 767's melee-behind chase was the active one
        bool Controller = false;      // the combat facing controller was engaged then
        uint32 UnitState = 0;         // the bot's unit state mask then
        bool CrowdControl = false;    // opened under UNIT_STATE_LOST_CONTROL: outcome crowd_control
    };
    SwingFacing _swingFacing;
    void EndSwingFacing(char const* outcome);
    /// Item 1058: the cast site of the bot's last prepared generic cast, and of its autorepeat spell.
    ObjectGuid _castSiteCastId;
    BotCastSite _castSite = BotCastSite::Other;
    BotCastSite _autoRepeatSite = BotCastSite::Other;

    /// Item 1058: the combat facing controller (`UpdateCombatFacing`).
    struct CombatFacing
    {
        bool Engaged = false;
        bool Focusing = false;        // the controller (not item 1020's hold) holds UNIT_STATE_FOCUSING
        bool Yielding = false;        // a backward move is under way: the bot faces its path
        ObjectGuid Target;
        uint32 StartMs = 0;
        float SentAngle = -100.0f;    // the facing the last observer packet sent; -100 = unknown (a move since)
        uint32 Packets = 0;           // observer facing packets sent (stationary re-faces)
        uint32 SkippedCasting = 0;    // re-faces the packet waited on a cast for
        uint32 StationaryTicks = 0;
        uint32 ForwardTicks = 0;      // moving with the target within 90 degrees of the heading: held in front
        uint32 Yields = 0;            // backward moves yielded to (faced the path)
        uint32 SideFacings = 0;       // backward moves faced sideways (`melee_side_facing`)
        uint32 HoldTicks = 0;         // ticks item 1020's hold owned the facing
        uint32 Targets = 0;           // target changes
    };
    CombatFacing _combatFacing;

    /// Item 1058: a move heading more than 90 degrees off the victim while the bot swings at it in
    /// melee reach (or holds a facing cast on it): the path is the move's own, the bot faces the
    /// victim bearing +/- `BOT_SIDE_FACING_DEG`, turned toward the move, so the move runs sideways
    /// to its facing and the victim stays inside the swing arc. One `melee_side_facing` line each.
    struct SideFacing
    {
        bool Active = false;
        char const* Reason = "other";  // chase / tank_step / other: the mover
        char const* For = "swing";     // swing / cast: what needs the victim in front
        bool Behind = false;           // the chase was item 767's melee-behind one
        ObjectGuid Target;
        uint32 StartMs = 0;
        float VictimOffDeg = 0.0f;     // the victim off the facing set, at the start
        float MoveOffDeg = 0.0f;       // the move off the facing set, at the start
        float MaxVictimOffDeg = 0.0f;
        float MinMoveOffDeg = 360.0f;
        float MaxMoveOffDeg = 0.0f;
        uint32 Ticks = 0;
        uint32 Relaunches = 0;         // the running spline re-launched on its own path with the facing angle
        uint32 SplineId = 0;           // the spline the last re-launch made (0: none yet)
        float SentAngle = -100.0f;     // the facing that re-launch carried
        uint32 UnitState = 0;
    };
    SideFacing _sideFacing;
    void EndSideFacing(char const* why);
    /// Re-launches the running spline over its own remaining points with a fixed facing \a angle.
    bool RelaunchSplineWithFacing(float angle);
    /// Runs at the end of every `UpdateAI` (all its return paths).
    void UpdateCombatFacing();
    void ReleaseCombatFacing(char const* why);
    /// One facing-only spline at the bot's position (SMSG_ON_MONSTER_MOVE with a facing angle).
    void SendFacingToObservers(float angle);
    void StartFaceHold(Spell const* spell, Unit* target);
    void ReleaseFaceHold(char const* outcome);
    /// Adds the bot's move since the last sample, projected on its facing (the target bearing the hold
    /// last set), to `SelfApproachYd`: how far the bot itself walked toward its target.
    /// @return true when the bot jumped (a teleport) since the last sample.
    bool SampleFaceHoldApproach();
    /// Replaces the bot's away move with the strafe (or, neither side clear, a stop) for the cast.
    void BeginFaceHoldStrafe(Unit* target, char const* why);
    /// True while the active chase is on \a target and the target stands inside its floor (plus
    /// \a margin yd): the chase backs the bot off on its next update.
    bool FaceHoldChaseAway(Unit const* target, float margin) const;
    /// Item 1105: a `Combat.spacing.posture chase_floor_split` row (once per held cast) when the chase floor's 2D and 3D
    /// answers differ - the target inside the floor horizontally but not in the core's 3D measure, a hold the 2D test made.
    void NoteChaseFloorSplit(Unit const* target, float floor, float margin, char const* where);
    /// NoteChaseFloorSplit against the active chase on \a target (FaceHoldChaseAway's floor and margin).
    void NoteActiveChaseSplit(Unit const* target, char const* where);
    /// Records the active chase (target, band, bearing) for `RestoreFaceHoldChase`.
    void SaveFaceHoldChase();
    /// Re-installs the chase a strafe replaced (`ReleaseFaceHold`), when the bot can still fight.
    void RestoreFaceHoldChase();
    void UpdateFaceHold();
    /// The spline the bot moves along, in degrees off the bearing to \a target (0 = straight at it,
    /// 180 = straight away); negative while the bot is not moving along a spline.
    float FaceHoldHeadingDeg(Unit const* target) const;
    /// One strafe point move on the hold's circle around \a target; false when neither side is clear.
    bool IssueFaceHoldStrafe(Unit* target);
    /// Roadmap item 795: `ResolveEngageStandOff`'s last answer and the (level,
    /// specialization, posture) it was computed for; 0 = nothing computed yet.
    uint64 _engageStandOffKey = 0;
    float _engageStandOff = 0.0f;
    uint32 _engageStandOffSpell = 0;
    float _engageStandOffSpellRange = 0.0f;
    /// Roadmap item 139: the hazard the combat avoidance is currently walking out
    /// of (empty when none), and the point it last ordered - kept so a bot that
    /// stays in the effect does not re-issue the same path every tick. The
    /// hazard's own source is recorded so a *different* hazard makes the bot
    /// log (and re-decide) even while the previous one is still up.
    ObjectGuid _hazardSource;
    /// Roadmap item 195: the hazard sources the refusal line has already named for
    /// this bot (refused on the previous tick), so a bot that refuses the same
    /// mechanic on every tick logs the refusal once per streak instead of on every tick.
    GuidSet _hazardRefusedLogged;   // bot-state: owner BotAI
    /// Roadmap item 770: the ground effect the last manoeuvre left, and when - it
    /// re-triggers only from inside its own radius for a moment after.
    ObjectGuid _hazardClearedSource;
    uint32 _hazardClearedMs = 0;
    /// Roadmap item 770: the victim hold the ordered spot was chosen under.
    float _hazardHoldLimit = 0.0f;
    bool _hazardAvoidActive = false;
    /// Item 1324: the liquid step-out episode (UpdateLiquidHazard).
    bool _liquidActive = false;
    uint32 _liquidStartMs = 0;
    uint32 _liquidOutMs = 0;            // when the bot was first seen out of the liquid in this episode (0: still in)
    uint32 _liquidRefusedMs = 0;        // the last refusal line (no exit), throttled
    uint32 _liquidCrossSpline = 0;      // item 1324: the spline a liquid crossing was last let through on (its event)
    uint32 _liquidProbeMs = 0;          // the last out-of-water probe
    uint32 _liquidEntry = 0;
    uint32 _liquidSpell = 0;
    float _liquidX = 0.0f, _liquidY = 0.0f, _liquidZ = 0.0f;
    float _liquidStartX = 0.0f, _liquidStartY = 0.0f, _liquidStartZ = 0.0f;
    bool _hazardHasMove = false;
    ObjectGuid _hazardCastKey;          // the cast the hazard escape last decided to let finish
    BotHazard::EscapeKind _hazardKind = BotHazard::EscapeKind::Refused;  // item 770: how the ordered spot was chosen
    float _hazardMoveX = 0.0f;
    float _hazardMoveY = 0.0f;
    /// Item 1266: the carried-area episode (one per aura cast): its spot, and whether the bot is still walking to it.
    ObjectGuid _carriedAuraCast;
    uint32 _carriedSpellId = 0;
    uint32 _carriedAreaSpellId = 0;
    bool _carriedActive = false;
    bool _carriedHasSpot = false;
    bool _carriedMoving = false;
    bool _carriedRefusedLogged = false;
    bool _carriedNarrow = false;
    bool _carriedLeastBad = false;      // item 1266: the spot is a boss encounter's least-bad drop
    /// Item 1266: the charge-block episode (one per charger the plan gives this bot).
    struct ReachSeen
    {
        uint32 LastMs = 0;
        uint32 CastId = 0;
    };
    // bot-state: owner BotAI
    std::unordered_map<ObjectGuid, ReachSeen> _reachSeen;   // item 1266: the reach_seen lines
    ObjectGuid _bossSampleVictim;                           // item 1266: boss_stand_sample lines
    uint32 _bossSampleStartMs = 0;
    uint32 _bossSampleStage = 0;
    uint32 _arenaSampleMs = 0;                              // item 1266: arena_sample lines
    ObjectGuid _hazardLeastBadSource;                       // item 1266: the least_bad line's last pick
    float _hazardLeastBadX = 0.0f;
    float _hazardLeastBadY = 0.0f;
    uint32 _hazardLeastBadMs = 0;
    bool _blockWaiting = false;                             // item 1266: at a charge-block wait spot (block_wait)
    float _blockWaitX = 0.0f;
    float _blockWaitY = 0.0f;
    ObjectGuid _blockRunner;
    uint32 _blockEntry = 0;
    uint32 _blockTargetEntry = 0;
    uint32 _blockAuraId = 0;
    uint32 _blockAssignments = 0;
    bool _blockActive = false;
    bool _blockMoving = false;
    bool _blockHasMove = false;
    float _blockMoveX = 0.0f;
    float _blockMoveY = 0.0f;        // the spot was chosen with the members kept out of the area's radius only
    float _carriedX = 0.0f;
    float _carriedY = 0.0f;
    /// Start of the current death/ghost recovery, 0 when alive.
    uint32 _corpseRecoveryStartMs = 0;

    /// Item 832: the Combat events' book. `TrackCombat` runs once per update and writes
    /// `Combat.rotation.engage` / `fight_end` and `Combat.death.died` / `revived`.
    struct EvVictim
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        bool Dead = false;
    };
    void TrackCombat(uint32 now);
    /// Stamps the bot's own engage (EngageTarget / ChaseForEngage): the engage row reads it as started_by=bot.
    static void NoteBotEngage(Player* bot, Unit* target);
public:
    /// True while the bot's party assist holds a living target: that target is the bot's victim for the tick.
    static bool PartyAssistHoldsTarget(Player* bot);
    /// Item 1160: true while `bot` leaves `guid` alone as a creature it could neither see nor walk to and that never
    /// engaged (`DropUnreachableUnengaged`): the assist, the pull's re-open and the pull pick pass it over. It lapses
    /// once the creature engages or moves `BOT_UNREACHABLE_MOVED_YD` from where it was dropped (a patrol walking in).
    static bool HoldsUnreachable(Player* bot, ObjectGuid const& guid);
private:
    uint32 _evBotEngageMs = 0;
    ObjectGuid _evLethalGuid;
    ObjectGuid _evBotEngageGuid;
    void WriteRevived(char const* how, float offsetYd, uint32 now);
    void EndStepAsideStint(uint32 now);
    bool _evInCombat = false;
    bool _evEngageOpen = false;
    char const* _evEngageBy = "attacked";
    ObjectGuid _evFirst;
    uint32 _evFightStartMs = 0;
    float _evHpFrom = 0.0f;
    uint32 _evKills = 0;
    uint32 _evLastEntry = 0;
    bool _evRetreatSeen = false;
    std::vector<EvVictim> _evVictims;
    bool _evWasDead = false;
    uint32 _evDeadSinceMs = 0;
    float _evHpLast = 100.0f;
    float _evManaLast = 0.0f;
    uint32 _evAttackersLast = 0;
    /// What `NoteKill` read at the death; `Valid` until the bot is next seen alive.
    struct EvKill
    {
        bool Valid = false;
        char const* Cause = "unknown";   // creature | player | environmental | self | unknown (no Unit::Kill seen)
        uint32 EnvType = 0;
        uint32 KillerEntry = 0;
        std::string KillerGuid;
        std::string KillerName;
        uint32 KillerLevel = 0;          // GetLevelForTarget(bot): the level the bot fights
        uint32 KillerRawLevel = 0;       // GetLevel()
        uint32 KillerMaxHp = 0;
        uint32 BotMaxHp = 0;
        uint32 Map = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        bool Instance = false;
    };
    EvKill _evKill;
    EvKill _evSpiritKill;                // item 1284: the hit Spirit of Redemption absorbed; kept while the aura lasts
    float _evSpiritHp = 100.0f;          // bot HP percent before that hit
    uint32 _evSpiritMs = 0;              // getMSTime() of that hit
    void FillKill(EvKill& k, Player* bot, Unit* attacker);
    uint32 _evEnvType = 0;
    uint32 _evEnvMs = 0;                 // getMSTime() of the last environmental damage tick, 0 = none
    bool _evStarted = false;             // TrackCombat has run once (a first update on a dead bot is not a death)
    uint32 _evOffsetTried = 0;           // ReviveAwayFromCamp's counters of a failed search, written on the next revived row
    uint32 _evOffsetNotClear = 0;
    uint32 _evOffsetNoFloor = 0;
    uint32 _evOffsetNoWalk = 0;
    ObjectGuid _stintOther;
    uint32 _stintOtherEntry = 0;
    uint32 _stintSinceMs = 0;
    uint32 _stintCount = 0;
    float _stintApart = 0.0f;
    uint32 _stepAsideRefusedMs = 0;      // item 1160: the last Combat.spacing.step_aside "refused" row (one per 10 s)
    /// The dungeon death rule's own clock (roadmap item 218): when this death was
    /// first seen and how long the policy decided to hold the corpse for.
    uint32 _dungeonDeathSinceMs = 0;
    uint32 _dungeonDeathHoldMs = 0;
    /// Roadmap item 251's wipe short-circuit: when the run this corpse is in was
    /// seen wiping (0 = it has not), and how long the release holds from there.
    /// It is re-read every tick - a corpse a reachable carrier had already bought
    /// a wait for must not sit out that wait once the party is wiping, because the
    /// wipe's own cascade is going to the entrance anyway.
    uint32 _dungeonDeathWipeMs = 0;
    uint32 _dungeonDeathWipeHoldMs = 0;
    /// Next scheduled equipment repair check.
    uint32 _nextRepairCheckMs = 0;
    /// Next scheduled "sell what we do not wear" sweep (`Bot.AutoSell.Interval`).
    uint32 _nextSurplusSweepMs = 0;
    /// Roadmap item 323, part 2: next run of the de-stack / caster-kite sweep
    /// (`UpdateSpacing`). The reference's own 2 s cadence.
    uint32 _nextSpacingSweepMs = 0;
    /// The mob a retreat line was last written for, so the caster-kite logs once per mob rather
    /// than once per sweep.
    ObjectGuid _kiteVictim;
};

#endif // TRINITYCORE_BOT_AI_H
