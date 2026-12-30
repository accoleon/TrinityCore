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

#include "BotWayTypes.h"
#include "BotPackShape.h"
#include "BotGroundTypes.h"
#include "BotThreatCast.h"
#include "BotTurn.h"
#include "BotEncounterCover.h"
#include "ObjectGuid.h"
#include "BotFightMgr.h"
#include <memory>
#include "PlayerAI.h"

namespace BotAssistRules { struct IdleView; }
namespace BotChargePlan { struct Member; }
namespace BotDefensiveValue { enum class Ground : uint8; }
namespace BotGroundWalk { struct Config; struct Step; }
namespace BotHazard { struct CarriedArea; struct EscapeQuery; struct EscapeSpot; struct Hazard; enum class EscapeKind : uint8; }
namespace BotPassageRules { struct Gain; }
class BotInstanceController;
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <deque>
#include <functional>
#include <unordered_map>

namespace BotEncounter
{
    struct Policy;
    struct WalkOutRule;
}

namespace BotOrder
{
    enum class PositionRole : uint8;
    struct Order;
}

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

/// The bot code path a cast was started from, tagged by a `BotCastSiteScope` around
/// each layer's update, so a facing refusal (`BotAI::NoteFacingRefusal`) names its site.
/// Thread-local: the tag lives for the duration of the scoped call.
enum class BotCastSite : uint8
{
    Other     = 0,   // no scope: a core path (an autorepeat shot, a trigger) or an untagged layer
    Rotation  = 1,   // BotRotationMgr::UpdateBot
    Quest     = 2,   // BotQuestMgr::UpdateBot (quest items, spell clicks, emotes)
    Dungeon   = 3,   // BotInstanceController::UpdateBot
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

/// Who moves a bot during a run. One owner holds the bot's feet at a time (`BotAI::ClaimMove`); a caller that
/// installs a movement generator asks `BotAI::MayMove` with its own owner first. The rank is `MoveOwnerRank`.
enum class MoveOwner : uint8
{
    None      = 0,
    Liquid    = 1,   // UpdateLiquidHazard
    Breath    = 2,   // UpdateBreath
    Soak      = 3,   // UpdateEncounterSoak
    Intercept = 4,   // UpdateEncounterIntercept
    Arena     = 5,   // UpdateEncounterArena
    WalkOut   = 6,   // UpdateEncounterWalkOut
    Hazard    = 7,   // UpdateCombatHazardAvoidance (carried area, charge block)
    TankSwap  = 8,   // UpdateEncounterTankSwap's walk back into taunt range
    Kick      = 9,   // the kick step-in, kick engage and way back
    Stand     = 10,  // the combat posture's stands, spacing
    Assist    = 11,  // the party assist's and the rotation's engage chase
    FaceHold  = 12,  // RestoreFaceHoldChase
    Run       = 13,  // the dungeon run's march, holds, pulls, crossings
    Follow    = 14,  // FollowPartyAnchor
    Cover     = 15,  // UpdateEncounterCover
    Boon      = 16,  // BotBoonOrders: the walk to a boon and its use at a gather's stand
    Way       = 17,  // BotWayOrders: a member's walk round a creature nobody has pulled
    Ride      = 18,  // BotPaceOrders: a member stands while it summons its mount
};

/// The precedence of `BotAI::UpdateInstanceParty`: a higher rank takes over a lower one and refuses it while held.
TC_GAME_API uint8 MoveOwnerRank(MoveOwner owner);
TC_GAME_API char const* MoveOwnerName(MoveOwner owner);
/// Whether a live claim of \a owner refuses \a asker: the rank, less the chases that still replace the
/// intercept, arena, hazard and tank swap moves (a soak refuses all but the kick), and the run's moves, which stand down through BotInstanceController::UpdateBot's movementOverridden.
/// \a carriedHold: the hazard owner is a bearer waiting at its drop for its dispel, which those chases do not replace either.
/// \a strikeDue: the hazard owner leaves a place a strike is due on (`BotAI::EscapesStrike`): nothing below its rank replaces that walk.
TC_GAME_API bool MoveOwnerRefuses(MoveOwner owner, MoveOwner asker, bool carriedHold = false, bool strikeDue = false);

/// PlayerAI-driven controller for a server-side bot.
///
/// This is the per-bot AI loop: it runs from the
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
class TC_GAME_API BotAI final : public PlayerAI
{
public:
    explicit BotAI(Player* player);
    ~BotAI() override;

    void UpdateAI(uint32 diff) override;
    /// Whether this bot holds an accepted escort order on \a caster (`UpdateCasterEscort`).
    bool EscortsCaster(ObjectGuid caster) const;
    /// Whether \a creature is a summoner this bot's party strikes early, as the controller's last plan has it (`BotPriorityEnemy::Summoners`).
    bool IsEarlySummoner(Unit const* creature) const;
    /// The living enemy this bot's party strikes with its single-target abilities, as the controller's last plan has it (`BotPriorityEnemy`); else null.
    Creature* PartyPriorityEnemy() const;
    /// Whether the deaths of others enrage \a creature so much that this bot's party strikes it first (`BotPriorityEnemy::RAGE_FIRST`), as the
    /// controller's last plan has it.
    bool IsRaging(Unit const* creature) const;
    /// Whether the last tick's movement was the caster escort's (`UpdateCasterEscort`), not a walk to a wait point.
    bool Escorting() const { return _escorting; }
    /// Whether the last tick's movement was the walk to the creature its target order names (`UpdateOrderedWalk`).
    bool StrikeWalking() const { return _strikeWalking; }
    /// The living kill-first creature that this bot's accepted focus order names; else null.
    Creature* OrderedKillFirst() const;
    /// Whether \a creature has a shield on it that strikes the party until it breaks (Rumbling Ward 1296519).
    static bool HoldsWard(Creature const* creature);
    /// Whether the party's area damage strikes \a creature, or one of the entry \a summoned: false for one immune to it.
    static bool AreaReaches(Creature const* creature);
    static bool AreaReaches(uint32 summoned);
    /// The damage a second \a creature, one the guide has killed first, deals to the members beside the tank together, wherever they stand
    /// (`BotGatherCapacity::TankIncoming`); 0: none is known, or its harm is a cast that lowers maximum health.
    static double BurnsParty(Creature const* creature);
    /// The strike such a creature makes on every member each `PeriodMs`, the next in `NextMs`, by its own periodic aura: the damage on a member beside
    /// the tank and on the tank. None: it strikes by no such aura.
    struct BurnStrike
    {
        SpellInfo const* Aura = nullptr;
        uint32 PeriodMs = 0;
        uint32 NextMs = 0;
        float OnOthers = 0.0f;
        float OnTank = 0.0f;
    };
    static std::optional<BurnStrike> BurnStrikeOf(Creature const* creature);
    /// A strike at a point the bot stands in and found no way out of, looked for last at `SeenMs`.
    struct StuckStrike
    {
        ObjectGuid Caster;
        uint32 SpellId = 0;
        int64 LandsAtMs = 0;
        int64 SeenMs = 0;
    };
    /// That strike of \a player while it is still ahead (none: a SpellId of 0).
    static StuckStrike StuckStrikeOf(Player const* player);
    /// When \a creature is dead, ms from now: at the rate it loses health, else by the damage of \a members whose accepted order names it (their
    /// way to it included); UINT32_MAX: not known.
    static uint32 BurnerDiesInMs(Creature const* creature, std::vector<Player*> const& members);
    /// The living creatures within \a rangeYd that fight \a player and burn the party (`BurnsParty`).
    static std::vector<Creature*> BurnersOf(Player const* player, float rangeYd);
    /// Whether this bot, ordered on a creature that burns the party and striking it, goes on instead of healing itself for \a healPct of its
    /// maximum health (`BotTargetPlan::StrikesOn`).
    bool StrikesBurnerOn(float healPct) const;
    /// The living summoner (`IsEarlySummoner`) that this bot's accepted focus order names; else null.
    Creature* OrderedSummoner() const;
    /// The interval the non-combat layers of `UpdateAI` run on (`Bot.AI.SlowLayerIntervalMs`, 0: every tick).
    static uint32 SlowLayerIntervalMs();
    /// `Unit::Kill` hands the bot's death to `Combat.death.died` - the killer where the core decides
    /// it (a creature/player, or none: environmental/self). Called before the death state is set.
    static void NoteKill(Player* bot, Unit* attacker);
    /// `spell_pri_spirit_of_redemption` hands the absorbed lethal hit's attacker over (no-op for a non-bot).
    static void NoteSpiritOfRedemption(Player* bot, Unit* attacker);
    /// `Player::EnvironmentalDamage` stamps the tick's type and time (a death within 2 s of it with
    /// no killer is `cause=environmental`) and writes the `Combat.death.environmental` row.
    static void NoteEnvironmental(Player* bot, uint32 type, uint32 damage);
    /// One `Combat.heal.done` row per heal a bot (or its pet or totem) lands - a direct heal from
    /// `Unit::HealBySpell` or a periodic tick from `AuraEffect::HandlePeriodicHealAurasTick` - after `Unit::DealHeal`,
    /// with the amount, effective, overheal and absorbed parts. A non-bot healer returns after the owner lookup.
    static void NoteHealDone(HealInfo const& healInfo, bool crit, bool periodic);
    /// One `Combat.damage.done` row per hit a bot (or its pet or guardian) deals (`Unit::DealDamage`): the applied
    /// amount, the figure `BotCombatMetrics::OnDamage` adds to `dealt` for the bot itself. A non-bot attacker returns after the owner lookup.
    static void NoteDamageDone(Unit* attacker, Unit* victim, uint32 amount, uint32 absorbed, uint32 damageType, SpellInfo const* spellInfo, bool killed, bool crit);
    /// What the bot's last casts and its running effects struck, summed for the threat picture (`BotThreatPictures`).
    std::array<BotThreatCast, 2>& ThreatCasts() { return _threatCasts; }
    BotThreatRunning& ThreatRunning() { return _threatRunning; }
    /// A hit the victim's shields ate whole: its `Combat.damage.done` row (amount 0), and nothing else NoteDamageDone counts.
    static void NoteDamageAbsorbed(Unit* attacker, Unit* victim, uint32 absorbed, uint32 damageType, SpellInfo const* spellInfo, bool crit);
    /// A bot's aura listed in `Bot.EventLog.TrackedAuras` applied or removed: one `Combat.metrics.aura` row (`what` apply /
    /// remove), in and out of boss encounters, so a buff's uptime over trash compares with a reference player's.
    static void NoteTrackedAura(Player* player, Aura const* aura, bool applied, uint8 removeMode);
    /// This bot's damage a second in its current fight (0: no damage yet); the target planner sizes add shares by it.
    float FightDamageRate() const;
    /// This bot's damage in its current fight, on every enemy.
    uint64 FightDamage() const { return _fightDamage; }
    /// This bot's effective healing in its current fight, and since when it measures the fight (0: out of combat).
    uint64 FightHealing() const { return _fightHealing; }
    uint32 FightSinceMs() const { return _fightDamageSinceMs ? _fightDamageSinceMs : _fightHealingSinceMs; }
    /// The target lane's plan of one instance (the controller's tick on the instance map's worker): the snapshot of each
    /// run party fighting an engaged encounter, `BotTargetPlan::Plan`, and the board's change rows.
    static void PlanTargetOrders(BotInstanceController& controller, Map* map);

    /// `Combat.damage.taken`, one row per combat log packet the core builds for a hit on a bot, written from
    /// the packet's own fields (`Bot.EventLog.HealAmounts`; a non-bot victim returns after one bool read and the
    /// victim test): `Unit::SendAttackStateUpdate` (a melee swing, the avoided outcomes included),
    /// `Unit::SendSpellNonMeleeDamageLog` (a direct spell hit, a health leech tick, split damage),
    /// `Unit::SendPeriodicAuraLog` (a periodic damage tick) and `Player::EnvironmentalDamage`.
    static void NoteMeleeTaken(CalcDamageInfo const* info);
    static void NoteSpellTaken(SpellNonMeleeDamage const* log);
    /// `Combat.damage.white`, one row per white swing or Auto Shot a bot itself lands (`Bot.EventLog.HealAmounts`): the
    /// hand, the outcome, the packet's original damage, the hand's attack power and the damage multipliers the hit carried
    /// (physical percent done, auto attack, the hand's TOTAL_PCT), with the auras behind them, so unbuffed non-crits can be selected.
    static void NoteWhiteHitDone(Unit* attacker, Unit* victim, WeaponAttackType attType, uint32 spell, char const* outcome, uint32 original, uint32 absorbed);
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
    /// A Stagger pool that shrank other than by a tick (`Combat.damage.stagger_cleared`): `spellId` the
    /// spell that cleared it (0 = the pool's aura expired, was dispelled or the monk died with the pool left).
    static void NoteStaggerCleared(Unit* unit, uint32 spellId, double amount, double poolBefore, double poolAfter);
    static bool IsBotVictim(Unit const* victim);

    /// This bot's rotation state (`BotRotationMgr`'s former per-bot maps).
    /// Only the map-update thread that ticks this bot touches it, so it needs no lock; see
    /// `BotRotationState` for the one field a foreign path writes.
    BotRotationState& RotationState() { return *_rotationState; }
    /// This bot's travel, gear and spec bookkeeping (`BotTravelMgr`'s, `BotGearMgr`'s and
    /// `BotSpecMgr`'s former per-bot maps). Only the map-update thread that ticks this bot touches them, so they
    /// need no lock.
    BotTravelState& TravelState() { return *_travelState; }
    BotGearState& GearState() { return *_gearState; }
    BotSpecState& SpecState() { return *_specState; }

    /// The posture a bot fights in, which its party role
    /// decides - the tank is in melee range of the enemy, a member whose
    /// specialization fights at range (and the healer) holds its distance.
    /// Resolved from the framework's existing role lookups
    /// (`BotLfgMgr::IsPartyTank`, `BotRotationMgr::IsPartyHealer`), never from a
    /// second copy of the role.
    enum class CombatPosture : uint8
    {
        Melee,   // the tank, or a melee damage specialization: the enemy's own melee range
        Ranged,  // a damage specialization that fights from range: a stand-off band
        Healer   // the party's healer: the same band, capped by its heal reach (`BotRotationMgr::HealRange`)
    };

    /// @return the posture \a bot fights in, from its role (`UpdateCombatPosture`,
    ///         the caster retreat and every engage, `EngageTarget`). Below level 10
    ///         (the `Initial` pseudo-spec) the class decides: Mage, Warlock,
    ///         Priest, Evoker and Hunter fight from range, every other class in melee.
    static CombatPosture ResolveCombatPosture(Player* bot);

    /// \a bot is the party's healer (`BotRotationMgr::IsPartyHealer`) and its strategy row says
    /// `posture melee` (`BotRotationMgr::StrategyRangedPosture`): it fights in the melee posture, at a melee
    /// angle on its victim that sees the tank and the party, and keeps the healer's role for heal targeting.
    static bool IsMeleeHealer(Player* bot);

    /// \a bot holds the party healer's role in the posture code - the healer posture, or a melee healer.
    static bool HoldsHealerPosture(Player* bot);

    /// How far from its enemy \a bot opens a fight. Zero for the
    /// melee posture (the bare `MoveChase`, the game's melee range). For any other
    /// posture: the longest `GetMaxRange` among the hostile, enemy-targeted spells
    /// of the bot's rotation that it knows, ignoring melee-range (<= 5 yd)
    /// and utility (> 45 yd) ranges, less a small margin - else
    /// `Bot.Combat.RangedDistance`. Cached per bot on (level, specialization).
    /// @param spellId/spellRange receive the spell the range comes from (0 for
    ///        the melee posture and the config fallback).
    static float ResolveEngageStandOff(Player* bot, uint32* spellId = nullptr, float* spellRange = nullptr);
    /// How far \a bot reaches from its stand in \a posture: a healer its heal reach (`BotRotationMgr::HealRange`), a
    /// ranged damage dealer its rotation's longest spell range (`ResolveEngageStandOff`), else
    /// `Bot.Combat.RangedDistance`. Zero for the melee posture.
    static float PostureReach(Player* bot, CombatPosture posture);

    /// The one engage of a target - dismount if mounted,
    /// `Attack`, and the posture's chase: the bare `MoveChase` for melee, else a
    /// chase that only *approaches* to the stand-off (`ChaseRange(0, standOff)`,
    /// so a mob walking onto the caster does not make it back-pedal). Logs one
    /// `engages` line when the victim changes.
    /// \a asker and \a caller name the engage to the movement owner: a refused chase keeps the `Attack`.
    static void EngageTarget(Player* bot, Unit* target, MoveOwner asker = MoveOwner::Assist, char const* caller = "engage");

    /// A stealthed rogue sets its victim without starting the melee swing, so the first
    /// white hit cannot break Stealth before the opener rule (Ambush, Garrote, Shadowstrike) fires.
    /// True while the hold applies: rogue, MOD_STEALTH aura up, and (once inside melee range of
    /// \a target) for no more than 2.5 s - a failed opener must not leave the bot without melee.
    static bool StealthHoldsMelee(Player* bot, Unit* target);

    /// True while a rogue out of combat, unstealthed, with Stealth known and castable within
    /// the window holds its engage on \a target (no `Attack`, which would put it in combat) so the
    /// rotation's Stealth rule fires first - the case of a rogue that rode up mounted. At most 2.5 s
    /// per target.
    static bool HoldsEngageForStealth(Player* bot, Unit* target);

    /// True while \a bot wears Ghost Wolf (2645), whatever shapeshift form id the aura left on the unit.
    static bool InGhostWolf(Player const* bot);

    /// Drops Ghost Wolf, as the client does when its player casts a spell the form refuses or attacks.
    static void LeaveGhostWolf(Player* bot);

    /// The posture's chase alone (no `Attack`): what the quest controller's
    /// per-tick re-issue uses. \a standOff is `ResolveEngageStandOff`'s answer.
    static void ChaseForEngage(Player* bot, Unit* target, float standOff, MoveOwner asker = MoveOwner::Assist,
        char const* caller = "chase_for_engage");

    /// Whether the engage chase of an open-world fight waits at the edge of harmful ground (`HoldsChaseAtGround`).
    bool IsChaseHeldAtGround() const;
    /// Whether the straight way to (\a x, \a y) leads an open-world bot into lasting harmful ground, or deeper into its edge.
    bool WayEntersGround(float x, float y) const;
    /// Remembers what last set the bot moving (\a name; the spell for a charge or dash) for the `avoid hazard what=ground` row.
    void NoteMover(char const* name, uint32 spell = 0);

    /// The movement owner. `ClaimMove` takes the bot's feet for \a owner until \a untilMs (re-claimed every tick
    /// the mechanic lasts) unless a higher owner holds them; `ReleaseMove` gives them back when \a owner holds them.
    /// `MayMove` is false while a higher owner holds a live claim: the caller skips its move
    /// (`Movement.owner.refused`, throttled per owner and caller).
    bool ClaimMove(MoveOwner owner, char const* caller, uint32 untilMs);
    void ReleaseMove(MoveOwner owner, char const* why = "ended");
    bool MayMove(MoveOwner asker, char const* caller);
    /// A bearer of an encounter's carried aura (a `dispel_min` rule) that waits at its drop until the dispel lands or the aura ends.
    bool CarriedKeepsFeet() const;
    MoveOwner MoveOwnerHeld() const { return _moveOwner; }
    /// Whether \a member (a bot) walks for a mechanic just now (a hazard, a soak, a walk-out, a kick) and comes back.
    static bool MovesForMechanic(Player const* member);
    /// The owner whose claim is live now (None once it expired).
    MoveOwner MoveOwnerLive() const;
    /// `MayMove` for any player: true for a player that is not a bot.
    static bool MayMoveBot(Player* bot, MoveOwner asker, char const* caller);
    /// Whether \a asker's move of \a bot would be let through now (nothing is released or counted).
    static bool WouldMoveBot(Player const* bot, MoveOwner asker);

    /// The facing hold. A bot's generic cast-time spell that needs its unit target in
    /// front (`FacingCasterFlags & SPELL_FACING_FLAG_INFRONT`, the cast-end `CheckRange` arc) keeps
    /// that target in front for the whole cast: the bot holds `UNIT_STATE_FOCUSING` (so
    /// `Unit::UpdateSplinePosition` stops turning it along its path) and is re-faced every AI tick.
    /// A back-off move that heads more than 90 degrees from the target is replaced, for the cast,
    /// by a strafe around the target at run speed. Called from `Spell::prepare` once the cast is
    /// the bot's current generic spell; a non-bot caster returns at once.
    static void NoteFacingCastStart(Spell const* spell);
    /// The cast left the preparing state - \a outcome `landed` (`Spell::_cast` launched
    /// it), `refused` (the cast-end check or another `finish` failure) or `cancelled`
    /// (`Spell::cancel`: interrupt, death, logout, teleport). Releases the hold when it is this
    /// cast's; every other call returns at once.
    static void NoteFacingCastEnd(Spell const* spell, char const* outcome);
    /// `Spell::_cast` is about to run the cast-end checks: a bot holding this cast's
    /// target in front that was teleported since its last AI tick is re-faced first.
    static void NoteFacingCastCheck(Spell const* spell);
    /// `Spell::finish` stopped the caster's attack for a spell with `SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT`
    /// (Spectral Illusion 1250385). A player keeps its target selected through that and casts on at it; a bot's
    /// target is its victim, so the bot remembers \a victim (and whether it was swinging) for
    /// `TakeAttackCancelledVictim`. A non-bot caster returns at once.
    static void NoteAttackCancelled(Spell const* spell, Unit* victim, bool melee);
    /// The victim the bot's own spell cancelled the attack on (`NoteAttackCancelled`), once, while the bot is in
    /// combat with it, it is alive, attackable and the cancel is under `BOT_ATTACK_CANCEL_RETAKE_MS` old; else
    /// nullptr. \a melee is whether the bot was swinging at it.
    static Unit* TakeAttackCancelledVictim(Player* bot, bool& melee, uint32& spellId);

    /// One hand's melee swing check (`Unit::DoMeleeAttackIfReady`) for a player caster;
    /// \a err is the `AttackSwingErr` (-1: the swing was accepted). A `BadFacing` opens a swing
    /// bad-facing episode; the next accepted swing, a victim change or the combat's end closes it
    /// with one `swing_bad_facing` line.
    static void NoteSwingResult(Unit* attacker, uint8 attType, int32 err);
    /// The enemy a melee damage dealer in a dungeon group strikes, with its swings and its rotation, while its victim is out of its
    /// melee reach and no boss encounter runs (`BotReachTarget::Pick`); nullptr when the victim is in reach or nothing else is.
    /// The victim stays the one the bot walks to. nullptr for the escort of a caster (`EscortsCaster`) too.
    static Unit* ReachTarget(Unit* attacker);
    /// A knockback spline was launched on the bot toward \a dest; the AI tick two seconds later
    /// logs where the bot stands (`knockback_landed`).
    static void NoteKnockback(Unit* unit, float destX, float destY, float destZ, uint32 flightMs);
    /// A bot's cast refused with SPELL_FAILED_UNIT_NOT_INFRONT or SPELL_FAILED_NOT_INFRONT.
    /// \a phase is `start` (`Spell::prepare`), `end` (`Spell::_cast`'s cast-end check) or `autorepeat`
    /// (`Unit::_UpdateAutoRepeatSpell`); any other result or a non-bot caster returns at once.
    static void NoteFacingRefusal(Spell const* spell, uint32 result, char const* phase);
    /// A bot's spell that must face its unit target (`SPELL_FACING_FLAG_INFRONT`) turns the bot to it when it is not in
    /// front, unless crowd control holds the bot (`Spell::prepare`, before the cast's checks).
    static void FaceBeforeCast(Spell const* spell);
    /// `Spell::prepare` started a bot's cast: records the cast site the cast-end check and
    /// the autorepeat shots name, then runs `NoteFacingCastStart`.
    static void NoteCastPrepared(Spell const* spell);
    /// Ends the wait of every bot on \a map for its next turn (`WaitsForTurn`): something began that a bot may answer.
    static void WakeBots(Map const* map);
    /// A spell of \a caster hit \a target (an aura applied, or a heal): when \a caster is a bot holding a group cooldown
    /// order and the spell is that cooldown, or was cast by it (\a castId or \a originalCastId is the cooldown's cast),
    /// the order's outcome. A non-bot caster or a bot with no order returns at once.
    static void NoteGroupCooldownHit(WorldObject const* caster, ObjectGuid castId, ObjectGuid originalCastId, uint32 spellId, Unit const* target);
    /// The group cooldown \a spellId this bot's accepted order asks for (0: none); the cast of it the bot prepares next is
    /// the one whose hits are the order's outcome.
    void SetGroupCooldownOrder(uint32 spellId);
    /// Whether the bot stands still for the cooldown its accepted order asks for: one with a cast time or a channel, which a step refuses or ends.
    bool StandsForGroupCooldown() const;
    /// Whether this bot channels the group cooldown it was ordered to cast.
    bool ChannelsGroupCooldown() const;
    /// Whether the healer stands and heals on its way after \a puller (`BotHealerReach::StandsOnTheWay`), or goes back to \a goesTo, a member that dies
    /// out of its reach (`BotHealerReach::GoesOnTheWay`).
    bool StandsToHealOnTheWay(Player* puller, Player** goesTo);
    /// A spell of \a caster applied its aura on \a target: when \a caster is a bot holding an external order of \a spellId,
    /// the order's outcome. A non-bot caster or a bot with no order returns at once.
    static void NoteExternalHit(WorldObject const* caster, uint32 spellId, Unit const* target);
    /// The external \a spellId this bot's accepted or fired order asks for (0: none).
    void SetExternalOrder(uint32 spellId) { _externalOrderSpell = spellId; }
    /// Turns \a bot toward \a target for an action (a cast, the assist's swing): the
    /// `SetInFront` the bot code used, past the combat facing controller's UNIT_STATE_FOCUSING. Still
    /// refused under LOST_CONTROL / ROTATING and, while a facing hold runs, toward any unit but the
    /// held cast's target.
    static void FaceForAction(Player* bot, WorldObject const* target);
    /// On its cleave spot, facing an action at one of the spot's two bosses: the bearing between the two when both lie
    /// inside the frontal cone a cleave and a melee swing need from it; false otherwise.
    bool CleaveFacing(WorldObject const* target, float& orientation) const;
    /// Before a bot's own cone ability (an enemy cone target, Cleave 102 degrees, Ravage 110, Breath of Fire) or the
    /// line a script strikes with an ability (`BotTankTools::LineOf`), with 3 or more enemies in its reach: the bot
    /// turns to the facing that strikes the most of them (`BotPackFacing::Best`; a tank's attackers in front count a
    /// quarter each), a unit target kept inside the front half, and writes `Combat.facing.cone`. It also records the
    /// ability's shape and damage weight for the bot's held facing (`PackShapes`), that of a triggered strike (a proc's cone) too.
    /// True when it turned.
    bool FaceConePack(Spell const* spell);
    /// A party tank in combat facing an action at a hostile target: the bearing inside the target's swing arc (melee) or
    /// front half (out of reach) that scores best over its recent cone and line abilities (each enemy struck by its
    /// damage weight) and its attackers in melee reach in its front half (one each), where it dodges, parries and blocks
    /// them (`BotPackFacing::Best`). The current facing is held while it scores within `PACK_HOLD_SLACK` of the best.
    /// False with fewer than two enemies around it (the target is faced). A damage dealer in melee reach of its target in a dungeon
    /// does the same for its cones and lines alone, with three or more enemies in their reach.
    bool TankPackFacing(WorldObject const* target, float& orientation) const;
    /// The bot's cone and line abilities cast in the last `PACK_SHAPE_MS`, their weights summing to 1.
    std::vector<BotPackFacing::Shape> PackShapes() const;
    /// The party tank's target among the attackers in its melee reach: the one whose facing (`BotTankFacing::PackFacing`)
    /// puts two or more more of them in front than \a target's does; \a target otherwise (out of a dungeon, a boss, a
    /// target not on the tank or out of its reach, fewer than three in reach).
    Unit* TankPackTarget(Unit* target);

public:
    /// This bot's open fight record (owned by its map thread; BotFightMgr).
    std::unique_ptr<BotFightMgr::Fight>& FightSlot() { return _fight; }

    /// The point this bot has chosen to stand on (its follow stop, its fight stand, the healer's spot, a
    /// nav-link mouth point), for the other members' spread test (`SpotCrowded`). False when it has none.
    bool GetClaimedSpot(float& x, float& y) const
    {
        if (!_claim.Has)
            return false;
        x = _claim.X;
        y = _claim.Y;
        return true;
    }
    /// True when the follow layer follows \a anchor and the bot stands still on a follow stop it has arrived at: the
    /// layer ran within `BOT_STOP_RESUME_MS` of \a now, no spline is in flight, the bot is within `BOT_STOP_ARRIVED_YD`
    /// (2D) of the stop.
    bool StandsOnFollowStop(ObjectGuid anchor, uint32 now) const;
    /// True when the follower's walks end where they begin: it dropped its stops as unreached `BOT_STOP_FAILED_UNSTICKS` times in
    /// a row on the same spot (a member sunk into stairs, whose every walk is refused).
    bool FollowWalksFail() const;
    void ClaimSpot(float x, float y) { _claim.Has = true; _claim.X = x; _claim.Y = y; }
    /// (x, y) lies within \a minYd (2D) of another party member on \a me's map, or of the spot another member
    /// claimed (`GetClaimedSpot`). \a ownSpot: (x, y) is where \a me stands now; a member standing there yields only when
    /// its guid is the higher one (one of two stacked bots moves, not both).
    static bool SpotCrowded(Player const* me, float x, float y, float minYd, bool ownSpot = false);
    /// The run's gather hold found this member not coming (`BotPrepOrders::GatherHolds`): the follow layer's teleport to
    /// \a anchor, unless the anchor stands off the navmesh. One `Group.follow.unstick` row (why `regroup`). True when the
    /// bot was teleported.
    bool RegroupUnstick(Player* anchor, uint32 heldMs, char const* hold);

    /// Why a gap closer of the bot that lands at the point is not pressed (`BotGapCloser::Refuses`); \a chased: the creature it goes for.
    char const* RefusedLanding(float landX, float landY, float landZ, Unit const* chased, bool escapes) const;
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

    /// A follower's stop point in an instance (`UpdateStopFollow`), in place of `FollowMovementGenerator` and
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
        uint32 NextReachMs = 0;       ///< the held stop's next reach re-test
        float ReachZ = 0.0f;          ///< the follower's z at the last reach test
    };
    FollowStop _stop;
    /// When the follower's path to the anchor was first seen cut (no stop passed, out of combat); 0 = not cut.
    uint32 _stopCutSinceMs = 0;
    /// The zone the bot's level-dependent skill spells were last learned in (0 = not yet this session).
    uint32 _skillSpellsZone = 0;
    /// The picks the current cut hold ran (one per BOT_STOP_TEST_MS), on the teleport row.
    uint32 _stopCutPicks = 0;
    /// The current cut hold already wrote its `mode=hold` row (the teleport could not help: the follower stands
    /// within BOT_STOP_CUT_NEAR_YD of the anchor, or the anchor stands off the navmesh).
    bool _stopCutHoldLogged = false;
    /// Where the last cut teleport put the follower (the anchor's position then); a follower still within
    /// BOT_STOP_CUT_NEAR_YD of it and of the anchor holds instead of teleporting there again.
    struct { bool Has; uint32 MapId; float X, Y, Z; } _stopCutTele = { false, 0, 0.0f, 0.0f, 0.0f };
    /// The last stop pick that found no stop saw the follower's own path to the anchor cut (the same verdict as
    /// `_stopCutSinceMs`, in or out of combat); cleared by a pick that takes a stop. Opens the nav-link ask at any anchor distance.
    bool _stopPathCut = false;
    /// Stops dropped as unreached in a row (the unstick after `BOT_STOP_UNREACHED_PICKS`), re-plans since the last arrival
    /// and the reason the last held stop failed; the last `none` row.
    uint32 _stopUnreached = 0;
    /// `StopUnstick`s since the follower last arrived or stood elsewhere, and where it stood.
    uint32 _stopUnsticks = 0;
    float _stopUnstickX = 0.0f, _stopUnstickY = 0.0f;
    uint32 _stopReplans = 0;
    char const* _stopLastFail = "";
    uint32 _stopNoneLogMs = 0;
    /// While the anchor stands in a use link's near mouth, a stop lies within this of the mouth (2D).
    struct StopMouth
    {
        bool Has = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, R = 0.0f;
    } _stopMouth;
    /// The anchor's walked positions as this follower saw them, newest last.
    std::deque<std::array<float, 3>> _anchorTrail;   // bot-state: owner BotAI
    ObjectGuid _anchorTrailOf;
    /// The follow in an instance (true: this owns the tick's movement).
    void UpdateStopFollow(Player* anchor, uint32 now);
    void NoteAnchorTrail(Player* anchor);
    /// Why a stop at (x, y, z) fails for \a anchor ("band", "z", "ray", "sight", "aggro"), nullptr when it passes; the
    /// sight test looks from the eye of a follower standing on the ground at (x, y).
    /// \a hi is the band's far edge.
    char const* StopFails(Player* anchor, float x, float y, float z, float hi);
    /// A PathGenerator path from the follower reaches (x, y, z): its type has neither PATHFIND_NOPATH nor
    /// PATHFIND_INCOMPLETE and its end lies within BOT_STOP_REACH_YD (3D). A point the follower stands on is reached
    /// without a pathfind; `paths` counts the pathfinds run.
    bool StopReached(float x, float y, float z, uint32& paths);
    void PickFollowStop(Player* anchor, uint32 now, bool fresh);
    void WalkToStop(Player* anchor, uint32 now);
    void StopUnstick(Player* anchor, uint32 now, char const* why);
    /// A follower far from its goal (the anchor, or the use link's mouth the anchor crossed from) that has not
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
    uint32 _stallStrandProbeMs = 0;   ///< when the stranded test (`UpdateFollowStall`) last asked the pathfinder
    /// A member that nothing fights has no way to \a anchor, which waits far off out of combat, past the creatures nobody has pulled
    /// (\a why: the walk that found none). True when it was put beside it: shut off for `BotWayRules::ShutClock::STRANDED_MS`.
    bool ShutOffFrom(Player* anchor, uint32 now, char const* why);
    BotWayRules::ShutClock _shutOff;
    bool _stallStranded = false;      ///< its answer: the follower's own walk does not reach near its goal

    void StartFollow(Unit* target, char const* why = "start");
    void StopFollow();
    /// In a dungeon run the follow's slot point (and any point the follower walks instead) keeps out of
    /// every un-engaged hostile's aggro radius (`BotWakeGate::MemberMoveAllowed`, kind `follow`). True while the
    /// slot is refused and this call owns the tick's movement (a walk to the nearest allowed point near the anchor,
    /// or a stand).
    bool FollowGateHolds(Player* anchor, float slotAngle);
    /// In a dungeon run a non-tank melee member's chase point keeps out of every un-engaged hostile's
    /// aggro radius (kind `melee_chase`). What is gated is where the bot ends up, not one sampled point:
    /// the wanted point on \a wantRel (relative to the target's facing), the end of every chase spline the bot runs and
    /// the spot it stands on are tested; the first refusal puts the bot in the gate's own mode for this target (it walks
    /// to a tested spot at melee reach that its navmesh path reaches, fixed in world space, nearest the wanted angle; with
    /// none it steps out of the radius, or stands; a walk that ends short of the spot gives it up). One
    /// `Group.pull.melee_gate` row per refusal. True while that mode owns the tick's movement.
    bool MeleeGateHolds(Unit* target, float wantRel);
    /// The gate's spot pick for \a target (`MeleeGateHolds`); \a why is the refusal that asked for it (empty: a
    /// routine re-pick, logged only when it ends in a step out or a stand). \a nearest / \a margin: the refusal's creature.
    void MeleeGatePick(Unit* target, float wantRel, char const* why, Creature* nearest, float margin, float testX, float testY,
        float testZ);
    /// Whether the melee chase of \a target falls short of it: the navmesh path from the bot ends more than melee
    /// range from the target (PATHFIND_INCOMPLETE - the corridor is longer than the core's MAX_PATH_LENGTH polygons, as
    /// from a ledge to the floor under it - or PATHFIND_NOPATH). The chase generator walks such a path to its truncated end
    /// and stands there; the caller steers (`BotSteer::MoveTo`, whose wider search walks the long way) instead. Tested at
    /// most every 2 s per target.
    bool ChaseFallsShort(Unit* target);
    /// Whether a unit of the bot's size swims at the point.
    bool Swims(float x, float y, float z) const;
    /// Notes the last dry place of a dungeon the bot stood at; a bot in water that no walk leads out of swims back to it.
    void NoteDryPlace();
    bool SwimBack();

    /// Which player the bot walks behind, or nullptr when there is none. The
    /// group's leader when it is a real player, else the party's first real
    /// player (the leader bot itself included), else - inside a dungeon run this
    /// manager drives - the run's puller, the party's tank
    /// (nullptr for the puller itself: it is the one that walks), else the leader
    /// even for an all-bot party, else nullptr.
    ///
    /// One state comes before all of them: while the run's
    /// *human leash* holds - the party's real player stands outside
    /// `Bot.Dungeon.HumanLeashYards`, measured by `BotPrepOrders` - nobody is the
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

    /// The **de-stack / caster-kite** pass, a 2 s sweep that keeps out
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

    /// The assist an in-instance party member owes its party.
    /// What it helps with is resolved over the *party*, not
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
    /// While the tank gathers a chained pull: the member fights, from where it stands, a creature that already fights
    /// the party and that `BotWakeGate::OpenAllowed` lets through (near the members' wait point); it never moves for it.
    /// The one with the most health in its reach (melee range for a melee posture), the held one while it stays in reach.
    void UpdateChainGatherAssist();
    /// The creature attacking a party member with the most health that \a usable accepts (null when none), one in the stack on
    /// the tank before one outside it. Area damage lowers the whole pack alike, so a chained pull's damage dealers put their
    /// strikes on its largest creature: the pack dies together and leaves no single creature to finish alone. A creature whose
    /// spike alone takes a member's whole health (`BotGatherCapacity::TakesWholePool`) goes first until it is dead.
    Unit* ChainFocusPick(std::function<bool(Unit*)> const& usable) const;
    /// Which creatures \a group strikes before those with more health: 5 = an early summoner, 4 = one the guide names (a `focus` line), 3 = one the
    /// deaths of others enrage, 2 = its spike alone takes a member's whole health, 1 = a caster
    /// while more casts begin than the party can answer (`BotRotationMgr::OverrunCaster`), 0 = no other.
    uint32 StrikeRank(Unit const* creature, Group const* group) const;
    /// From a chained gather's stand on (`BotPullChainOrders::StackAnchor`): when \a target stands more than
    /// `ChainStackLeaveYards` from the stack on the tank and \a usable accepts a creature within `ChainStackYards` of it,
    /// that creature (the chain focus's pick); null otherwise. The gap between the two keeps a member from switching back
    /// and forth on a creature at the stack's edge.
    Unit* ChainStackSwitch(Unit* target, std::function<bool(Unit*)> const& usable) const;
    /// Whether a damage dealer of a chained pull leaves \a target, held for `ChainFocusHoldMs`, for \a pick, which has more
    /// than `ChainFocusHealthRatio` times its health: so far apart the pack no longer dies together, and the gap keeps the
    /// member from changing its target at every hit. A creature that `TakesWholePool` is left for none and taken from any other.
    bool ChainHealthSwitch(Unit const* target, Unit const* pick) const;
    /// The same focus for a trash pack a party of bots only fights in a running Mythic Keystone outside a chained pull: the
    /// living instance tank the pack stands on, null when the rule does not hold (a chained pull, a boss's encounter, a real
    /// player in the party, whose marks choose the targets, the tank and the healer themselves).
    Player* PackFocusTank() const;
    /// The creature with the most health that attacks a party member, stands within `ChainStackYards` of \a tank and \a usable
    /// accepts (null when none).
    Unit* PackFocusPick(Player const* tank, std::function<bool(Unit*)> const& usable) const;
    static constexpr float ChainFocusHealthRatio = 1.5f;
    static constexpr uint32 ChainFocusHoldMs = 4000;
    /// The stack on the tank: a creature within this of the tank's position (its body excluded) is in it, the reach of a
    /// melee cleave (Cleave's cone and Swipe's radius are 8 yd).
    static constexpr float ChainStackYards = 8.0f;
    static constexpr float ChainStackLeaveYards = 12.0f;
    /// A bearer holding its carried area at its spot keeps fighting from there: when its target died, left the fight or
    /// the controller ordered another, it takes the assist's pick (`ResolvePartyAssistTarget`) and attacks it without the
    /// posture's walk, which the carried spot owns.
    void RefreshCarriedTarget(Player* anchor);
    /// The target of a member whose place a mechanic holds (a soak circle, a stack), as `BotAssistRules::HeldSpotPick` has it: the
    /// assist, and the walk to a target, wait.
    /// \a reachOnly: only an enemy in its reach is taken, with none in reach nothing changes (a walk that goes on whatever it strikes).
    /// \a passOver: an enemy that is not taken.
    /// @return whether it strikes one now (never for the tank, which keeps the enemy it holds).
    bool StrikeFromHeldSpot(Player* anchor, bool reachOnly = false, Unit const* passOver = nullptr);
    /// Puts \a target, which the member cannot strike now (\a why), out of its picks for `BotAssistRules::SET_ASIDE_MS` and takes another
    /// enemy of the party's fight in its reach. False, and nothing changes, for the tank, at a boss and with no such enemy.
    bool SetAsideTarget(Unit* target, char const* why);
    /// Whether this damage dealer stays on \a target, which its focus order names and which it has no place to strike now
    /// (`BotAssistRules::KeepsOrder`): most places are free again within a second.
    bool WaitsForOrdered(Unit const* target);
    /// How long the ordered target has been out of this bot's strikes' reach, \a out telling whether it is now (0: it is not).
    uint32 OrderOutMs(bool out);
    bool IsSetAside(ObjectGuid target) const;
    ObjectGuid _setAsideTarget;
    uint32 _setAsideMs = 0;

    /// The open-world half of the party assist, for a bot on
    /// the `Leveling` goal grouped with a real player outdoors. Its one enemy is
    /// the victim of the real player this bot follows (`ResolveFollowTarget`, a
    /// per-bot anchor) - never its own find, never another member's - so a
    /// follower never pulls. The target is kept in `_assistTarget` and the
    /// engage itself is the shared tail (`AssistEngageTarget`), so the leash,
    /// the wait-for-attack grace and the threat ceiling all apply unchanged.
    /// @return true while it holds a target: the caller must not re-issue the
    ///         follow then, because the chase owns the movement generator.
    bool UpdatePartyAssistOpenWorld();

    /// The Questing half. Takes the `BotQuestMgr` route hold when the followed
    /// real player fights a victim (and the route holds no target of its own, and no travel plan
    /// is in transit), runs the open-world assist while held, and releases the hold when the
    /// fight ends or after `BOT_QUEST_ASSIST_CAP_MS` (a capped victim is not re-taken).
    /// \a enabled = `Bot.Assist.OpenWorld.Questing`; false releases a hold in flight.
    void UpdateQuestingAssist(bool enabled);

    /// The engage the in-instance and the open-world assists share: apply the
    /// threat ceiling (`AssistHoldsForThreat`), dismount if mounted, start the
    /// attack and put the bot into combat with the enemy, face it, and take the
    /// role's posture (`UpdateCombatPosture`). A faithful move out of
    /// `UpdatePartyAssist`, so both callers behave the same.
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
        bool Spread = false;    // the encounter's spread add (`EncounterSpreadPick`)
        bool Ordered = false;   // the target of the instance controller's target order (`RunTargetOrder`)
    };

    /// Non-tanks join the anchor's/tank's fight. The in-instance party tank
    /// picks from its threat view (`ResolveTankThreatPick`) and only falls
    /// through to the ordinary party victim when the view gives nothing. All
    /// targets obey the assist leash.
    /// @param current the target the assist holds now (the tank's stay rule reads it)
    AssistPick ResolvePartyAssistTarget(Player* anchor, Unit* current = nullptr);

    /// How a mob of the party's fight stands towards the tank, read off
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
    /// The tank's switch rule. It stays on \a current until \a current
    /// is held, except that a mob loose on the healer takes it off a target loose on
    /// a non-healer or slipping; otherwise the order is: loose on the healer, loose
    /// on another member, the slipping mob with the smallest margin, \a current if
    /// held, a marked enemy, the nearest attacker. Empty when the view has nothing.
    AssistPick ResolveTankThreatPick(Player* anchor, Unit* current);
    /// The nearest prison holding a party member: a living hostile summon, in the assist's reach, whose summoner is a
    /// rooted member of the party (`BOT_MEMBER_PRISON_SEARCH_YARDS` around the member). The last step of
    /// `ResolvePartyAssistTarget`, so it picks the prison out of combat too.
    AssistPick ResolveMemberPrison();
    /// The living hostile summon that holds this bot in a root (`BotPullApproachOrders::Imprisoned`); null: none.
    Creature* OwnPrison() const;
    /// Writes what the pick of a member whose escape waits for its root made of its own prison (`StrikeFromHeldSpot`), once per change.
    void NotePrisonPick(Creature const* prison, char const* pick);
    std::pair<ObjectGuid, std::string> _prisonPick;
    /// `unit` as the rules for a creature that attacks nobody read it (`BotAssistRules`).
    BotAssistRules::IdleView IdleViewOf(Unit* unit) const;
    /// The threat read the tank's pick line carries: "tank threat X of top Y ('Z', P%)".
    std::string TankThreatRead(TankThreatEntry const& entry) const;

public:
    /// The current victim of \a mob's threat list, else its plain victim.
    static Unit* ThreatVictimOf(Unit* mob);
    /// Whether \a bot can stand at the walk-out spot (x, y): a floor it reaches, outside the fight's ground hazards (the
    /// controller's walk-out plan asks it of its best spots, `BotPositionOrders::Plan`).
    static bool WalkOutSpotUsable(Player* bot, float x, float y);
    /// Whether (x, y) lies where \a bot's hazard escape leaves a creature that strikes at a touch (`TouchArea`).
    static bool InTouchReach(Player* bot, float x, float y);
    /// Whether the bot's running walk leads past a creature that strikes at a touch (\a hazard), out of its reach to the walk's end.
    bool PassesTouch(BotHazard::Hazard const& hazard) const;
    /// The next leg of an escape to (\a x, \a y) whose straight way enters the reach of such a creature; none when it meets none or no way
    /// is clear of them.
    std::optional<BotGroundWalk::Step> EscapeBetweenTouches(float x, float y) const;
    /// Whether (\a x, \a y) is out of reach of the healer of \a bot's party (`BotHealerReach::BeyondHealer`): from the tank's stand at a gather, which
    /// the healer goes to, else from where it is. False in a raid, outside a dungeon and with no living healer.
    static bool BeyondHealer(Player* bot, float x, float y);
    /// Whether this member's walk to \a target outside a boss encounter parts it from its party (`BotHealerReach::PartsFromParty`).
    bool PartsFromParty(Unit const* target) const;
    /// Whether \a bot's straight walk to (x, y) leads through lasting ground.
    static bool WalkMeetsGround(Player const* bot, float x, float y);
    /// Whether (x, y) lies in lasting ground \a bot keeps out of.
    static bool EndsInGround(Player const* bot, float x, float y);
    /// Whether \a bot can take a drop that leaves a creature of \a gatherEntry to (x, y): a floor it reaches, in sight of \a anchor, out
    /// of the ground hazards but those creatures' and the other members' own areas (the drops' plan keeps clear of them).
    static bool DropSpotUsable(Player* bot, Player const* anchor, uint32 gatherEntry, float x, float y);
    /// The spot on the line square to the two bosses' midline, `lateral` yards along their line from the midpoint, that
    /// reaches both from `bot`'s floor, out of every ground hazard, front shape and harmful liquid, nearest `bot`; false
    /// when none.
    static bool ChoosePairSpot(Player* bot, Creature* a, Creature* b, float lateral, float& x, float& y, float& z);
    /// Whether `bot` standing at (x, y, z) reaches both bosses and stands out of every ground hazard, front shape and
    /// harmful liquid.
    static bool PairSpotUsable(Player* bot, Creature* a, Creature* b, float x, float y, float z);
    /// Whether an encounter boss's script holds it where it stands (no combat movement).
    static bool BossHoldsItsGround(Creature* boss);
    /// The party member other than \a bot (and not another party tank) that \a mob's
    /// current victim is, or nullptr: the "loose" test the tank view and the rotation's
    /// `untaunted` target, `target_loose` and `loose_enemies` gates share.
    static Player* LooseVictim(Player* bot, Unit* mob);
    /// The rooted member of \a group that summoned the hostile \a unit round itself (a prison the party breaks); null: none.
    static Player* PrisonerIn(Unit const* unit, Group const* group);
    /// Every alive enemy of \a bot's party fight: the owners of every member's
    /// `GetThreatenedByMeList()` plus every member's attackers, on the bot's map.
    static std::vector<Unit*> PartyFightEnemies(Player* bot);
    /// A creature of the party's fight is hitting a member of \a bot's
    /// party (its threat victim is a party member), other than \a except.
    static bool PartyMemberUnderAttack(Player* bot, Unit const* except = nullptr);
    /// The rotation's fallback victim for an in-instance party tank: its threat
    /// view's pick with no current target, nullptr when there is none.
    static Unit* TankThreatPick(Player* bot);
    /// Whether the in-instance hazard escape is under way (a ground hazard or a held
    /// front arc this bot is leaving and has not reached its spot): the rotation starts no cast that holds it in place.
    /// A bot standing on its escape spot has no move to protect, so it casts even while the episode stays open.
    /// The bot answers an encounter soak (`UpdateEncounterSoak` holds its caster).
    bool IsSoaking() const { return !_encounterSoakCaster.IsEmpty(); }
    static bool IsThrown(Player const* bot);
    bool IsHazardEscaping() const { return (_hazardAvoidActive && !_hazardArrived) || _carriedMoving || _blockMoving; }
    /// Whether the stand's walk to a spot that reaches or sees the victim again is under way (`UpdateStandSpot`): the
    /// rotation starts no cast that holds the bot in place until it gets there.
    bool IsStandWalking() const;
    /// True when a targeting-interference aura on this bot or on \a target refuses this bot's non-melee casts at
    /// \a target (`InterferenceRefusesCasts`, the `Spell::CheckCast` test): a heal or buff target selector skips
    /// such a member, and the rotation's cast site does not start a friendly cast at it.
    bool InterferenceRefuses(Unit const* target) const
    {
        uint32 auraId = 0;
        return InterferenceRefusesCasts(target, auraId);
    }
    /// The aura that bars this bot's casts at \a target, 0 for none; \a source receives its caster.
    uint32 InterferenceBetween(Unit const* target, ObjectGuid& source) const;
    /// Whether this bot can walk towards \a other through the cloud of \a source: nothing holds it, no stronger layer moves it, and no other
    /// effect strikes it where it stands or on its first steps.
    /// \a striker: the creature whose strike round itself lands later than the walk needs.
    bool CanCross(Unit const* other, ObjectGuid source, ObjectGuid striker = ObjectGuid::Empty) const;
    /// The escape is one the bot barely makes out of a cast's front arc: no cast goes out before it is out, an instant would end the
    /// form or take the global cooldown of the spell that carries it.
    bool IsHazardEscapeUrgent() const { return _hazardUrgentMs && IsHazardEscaping(); }
    /// The spot this bot's hazard escape walks to; false with none.
    bool GetHazardSpot(float& x, float& y) const
    {
        if (!_hazardAvoidActive || !_hazardHasMove)
            return false;
        x = _hazardMoveX;
        y = _hazardMoveY;
        return true;
    }
    /// The stand this tank holds \a boss at under an encounter's cover rule; null when it chose none.
    BotEncounter::CoverStand const* CoverStandOf(ObjectGuid const& boss) const
    {
        return _hasCoverStand && _coverStandBoss == boss ? &_coverStand : nullptr;
    }

    /// The spot this bot is taking a carried area (a `bot_hazard_spell_area` aura row) to; false when it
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
    /// Whether \a bot is on its way out of a hazard, or to the place its controller ordered, so that a cast that holds it in place would stop that walk and be cancelled
    /// by it. A held bot walks nowhere yet, and casts.
    static bool LeavesOnFoot(Player const* bot);
    /// Whether \a bot walks over the edge that keeps a heal or a dispel from a member (`UpdateDispelCrossing`).
    static bool WalksToHeal(Player const* bot);
    /// Whether \a bot fights a boss encounter: \a victim is a dungeon or world boss, or the instance has an
    /// encounter in progress.
    static bool InBossEncounter(Player const* bot, Unit const* victim);
    /// The `bot_boss_arena` row of the boss \a bot fights (its victim's, else the party tank's victim's) in a
    /// boss encounter: the centre (the row's, else the boss's home position) and radius.
    static bool ResolveBossArena(Player const* bot, Unit const* victim, float& x, float& y, float& radius);
    /// The whole party's circle \a bot stands in on its soak order (`_partyCircle`); none a second after the order ended.
    static std::optional<BotGroundWalk::Disk> PartyCircleOf(Player const* bot);
private:

    /// The raid target icons the in-instance assist reads. The ordered icon list of this bot's role
    /// (`Bot.Assist.Marks.Tank|Melee|Ranged`), read at use; empty = the role's mark step is off.
    std::vector<uint8> const& AssistMarkList() const;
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

    /// The encounter rules (`BotEncounter`) of the boss this bot's party is fighting. The party's marking tank (the
    /// alive party tank with the lowest guid) puts Skull, then Cross, on the living priority adds.
    void UpdateEncounterMarks();
    /// A party tank taunts the boss off another party tank that carries the tank-swap stacks; true when it taunted.
    bool UpdateEncounterTankSwap();
    /// The engaged boss of `policy` whose threat victim, a party tank, carries the aura of one of its walk-out casts
    /// (that tank in `holderOut`), or nullptr.
    Creature* WalkOutLandedOnTank(BotEncounter::Policy const& policy, Player** holderOut) const;
    /// Whether another party tank within taunt range and sight of `boss` has its taunt ready within `withinMs`.
    bool OtherTankCanTaunt(Creature* boss, uint32 withinMs) const;
    /// A member chosen to soak a cast at a party member stands within the soak radius of that member until the cast
    /// ends; true while the soak owns the bot's movement. On an instance whose controller plans the bot's party the
    /// choice is the controller's soak order (`ExecuteSoakOrder`); elsewhere the bot computes the soakers itself.
    bool UpdateEncounterSoak();
    /// A member of the whole party's circle stands, inside \a radius of \a centre, in the fewest of the lasting ground areas
    /// \a hazards name under it and in one that keeps pushes off (`BotHazard::HoldingGround`), a melee member in reach of its victim
    /// (`BotSoakPlan::CircleStand`); false while no area of either kind reaches into the circle.
    bool StandInSoak(WorldObject const* centre, float radius, std::vector<BotHazard::Hazard> const& hazards);
    /// The lone soaker of a circle a creature that strikes at a touch reaches into (\a hazards) walks to a spot of it, inside \a radius of
    /// \a centre, out of that reach (`BotSoakPlan::ClearOfTouch`), round the creatures on the way unless \a straight; false while none does.
    bool StandOffTouch(WorldObject const* centre, float radius, std::vector<BotHazard::Hazard> const& hazards, bool straight);
    /// The executor of the bot's soak order (`BotSoakPlan`): acknowledges it (accepted, or refused when the bot is dead,
    /// held in place or out of reach before the cast lands, checked on every tick until it stands in the circle), walks
    /// into the circle (the marked member holds still) and marks it fired once it stands there. No value when the
    /// controller does not plan the bot's party.
    Optional<bool> ExecuteSoakOrder();
public:
    /// Whether a cast of \a info by \a bot would still hold it when its soak order's immunity has to go out.
    static bool ShellHoldsCast(Player const* bot, SpellInfo const* info);
    /// The defensive \a bot is ordered to fire for a hit at \a landMs (GameTime; \a spell 0: none), read on every tick the order stands.
    static void KeepFreeForDefensive(Player* bot, uint32 spell, uint32 landMs);
    /// Whether a cast of \a info by \a bot would still hold it at the last moment that defensive can go out (`BotDefensivePlan::HoldsOrder`).
    static bool OrderHoldsCast(Player const* bot, SpellInfo const* info);
    /// What lies at (\a x, \a y) for \a bot now.
    static BotDefensiveValue::Ground GroundAt(Player* bot, float x, float y);
    /// Whether \a bot cannot cast \a info for the global cooldown now: one that runs, or one kept free for its soak order's immunity or its
    /// ordered defensive.
    static bool GlobalCooldownBars(Player const* bot, SpellInfo const* info);
private:
    /// Walks the bot to within the soak circle round \a centre (a yard and a half off it, on the bot's side), at most
    /// every half second; stops it once it stands within \a keepYd.
    /// \a startYd (0: \a keepYd): a bot not walking in already stays while it is this near.
    void MoveIntoSoak(WorldObject const* centre, float offsetYd, float keepYd, float startYd = 0.0f, bool straight = false,
        BotGroundWalk::Disk const& bound = {});
    /// The lasting ground areas in the shared hazard scan (area triggers and dynamic objects that stand still) but \a except, and the
    /// circles of the announced impacts still to land, each as far as it reaches this bot.
    std::vector<BotGroundWalk::Disk> LastingGround(WorldObject const* except, bool walked = false) const;
    /// The area a creature that strikes whoever touches it covers for a walk of the bot, out to where an escape from it starts: one that
    /// wanders within a few yards or stands still. None for any other hazard.
    std::optional<BotGroundWalk::Disk> TouchArea(BotHazard::Hazard const& hazard, bool walked = false) const;
    /// The yards of the best way to melee contact with \a target at \a bearing that lie in the reach of such creatures; 0 while the bot itself
    /// stands in one's reach.
    float TouchYardsTo(Unit const* target, float bearing) const;
public:
    /// The longest a walk waits at the rim of lasting ground for a way round it.
    static constexpr uint32 GROUND_HOLD_MAX_MS = 5000;
    /// The same in a fight, on the way to a creature it strikes or a use: a member that waits there does nothing for the party.
    static constexpr uint32 GROUND_HOLD_FIGHT_MS = 1500;
    /// The yards of \a bot's walk to \a centre round the lasting ground between; the straight line's when none lies there.
    static float WayYards(Player const* bot, WorldObject const* centre);
    /// Whether a walk to (\a x, \a y) ends in lasting ground, or so near it that an escape starts there.
    bool InLastingGround(float x, float y) const;
    /// The place in melee reach of \a target nearest to the bot's side of it that lies in no ground area, on the floor, in the target's sight
    /// and clear of creatures nobody has pulled. False: there is none.
    bool DryStrikePlace(Unit const* target, float& x, float& y, float& z) const;
    /// Moves the end (\a x, \a y, \a z) of a walk out of the lasting ground it lies in, to the nearest place within \a maxYd on the same floor
    /// (`BotGroundWalk::DryPlace`): a walk into it would wait at the rim for as long as the ground lies there.
    void EndOffGround(float& x, float& y, float& z, float maxYd) const;
    /// How a way round lasting ground is planned: on the floor of the boss fight the bot is in (`BotEncounter::ArenaRule`), if it has one.
    BotGroundWalk::Config FloorWay() const;
    /// What a walk to (\a x, \a y, \a z) in a dungeon does about the lasting ground its walked path meets next, in a fight or out of one:
    /// `Round` moves (\a x, \a y, \a z) to the leg's end, `Hold` keeps the member at the rim, `Cross` goes straight through while the
    /// escape lets it (`UpdateCombatHazardAvoidance`): at once where the ground takes nothing on the way (`BotGroundCross::LossPct`), else
    /// after \a holdMaxMs at the rim. Without it the escape and the walk lead the member out and in again every tick.
    BotGroundWalk::GroundLeg WalkPastGround(float& x, float& y, float& z, char const* caller, uint32 holdMaxMs = GROUND_HOLD_MAX_MS);
    /// Whether a walk of the bot waits at the rim of lasting ground at \a now (`WalkPastGround`: `Hold`), and for how long it has.
    bool WaitsAtGround(uint32 now) const { return _groundLeg.HoldMs && getMSTimeDiff(_groundLeg.HoldSeenMs, now) <= GROUND_HOLD_GAP_MS; }
    uint32 HeldAtGroundMs(uint32 now) const { return WaitsAtGround(now) ? getMSTimeDiff(_groundLeg.HoldMs, now) : 0; }
private:
    /// A member sent to step on one of the encounter's intercept adds walks onto it; true while that owns the bot's
    /// movement.
    bool UpdateEncounterIntercept();
    /// A member on the floor of the engaged encounter's arena but outside its disk walks back in; true while that owns
    /// the bot's movement.
    bool UpdateEncounterArena();
    bool _encounterArenaOut = false;
    /// The target of an encounter's walk-out cast (or the carrier of its aura) walks the rule's yards from the other
    /// members until the cast and the aura end; true while that owns the bot's movement. On an instance whose controller
    /// plans the bot's party the spot is the controller's walk-out order (`ExecuteWalkOutOrder`); elsewhere the bot picks
    /// it itself.
    bool UpdateEncounterWalkOut();
    /// The encounter's cover rule (`BotEncounter::CoverRule`): while its caster casts its spell at the covering creature,
    /// and while the cover holds the spell's aura, the member walks to and holds its spot behind the cover; true while
    /// that owns the movement.
    bool UpdateEncounterCover();
    /// The executor of the bot's walk-out order for \a caster's cast of \a rule (`BotPositionPlan`): refuses it while it
    /// is not fired when the bot is held in place or cannot reach the spot before the cast ends, takes the order's spot as
    /// the walk-out's and fires it once the bot stands there. No value when the controller does not plan the bot's party;
    /// false when the order is refused, closed without a spot, or not yet given.
    Optional<bool> ExecuteWalkOutOrder(BotEncounter::WalkOutRule const& rule, Unit* caster, bool landed);
    /// Acknowledges the bot's new walk-out and stand orders (accepted, or refused when it is held in place); the
    /// executors carry them out.
    void AckPositionOrders();
    /// A member of another's stack (`BotPositionPlan`, `Stack` order) walks into the area before it lands and holds there;
    /// it acknowledges (refused dead, stunned or range while it cannot reach the point in time) and fires on arrival.
    /// False when the bot holds no open stack order of a planned party.
    bool UpdateEncounterStack();
    /// The controller's spread or stack order for the area \a carried lands round the bot: the bot's spot (a spread's) or
    /// its own place (a stack's bearer holds still). Empty where no controller places the area (the bearer's own choice
    /// runs); false while the bot has no usable order (none yet, or refused): it takes no spot of its own then.
    Optional<bool> ExecuteCarriedOrder(BotHazard::CarriedArea const& carried);
    /// Whether the bot carries \a auraSpellId as an aura row whose area the controller places for its party.
    bool CarriedPlacedByController(uint32 auraSpellId);
    /// The bot's gather order (`BotPositionPlan::PlanGathers`): it walks to its spot before the cast; true while it walks.
    bool UpdateEncounterGather();
    /// The bot's current stand order (`BotPositionPlan::Lane::StandOf`) when its place is \a role; no value otherwise.
    Optional<BotOrder::Order> StandOrder(BotOrder::PositionRole role);
    /// Fires the bot's stand order \a id: it stands at its place.
    void FireStandOrder(uint64 id);
    /// The tank the encounter's boss is on holds it at the encounter's stand (the rule's distance from the no-go disk's
    /// centre on its bearing); a party tank whose boss is on the other tank stands as melee. True while that owns the
    /// movement.
    bool UpdateEncounterTankStand(Unit* target);
    /// A melee member whose target is near the encounter's no-go disk stands round it outside the disk, or at the
    /// disk's rim when every melee spot is inside; true while that owns the movement.
    bool UpdateEncounterMeleeRim(Unit* target);
    /// A melee member (or the tank of two bosses that hold their ground) given a pair stand by the controller
    /// (`BotPositionOrders`, the encounter's `stand between`) stands at the order's spot, where its melee reaches both
    /// bosses; true while that owns the movement. `_cleaveSpot` holds the order's spot for `CleaveFacing`.
    bool UpdateEncounterPairStand(Unit* target);
    /// The tank lane's orders (`BotTankOrders`): acknowledge the issued ones (the taunt in `RunTankTaunt`).
    void AckTankOrders();
    /// The tank's open taunt order: walks into a boss's melee reach less the order's `close` when the boss holds its
    /// ground, then taunts; true while it owns the tick.
    bool RunTankTaunt(BotEncounter::Policy const& policy);
    /// The tank's open soak order: stands in the announced impact until it lands, and by the last impact for the rest of
    /// its set; true while that owns the movement.
    bool UpdateTankSoakOrder(Unit* target);
    /// The tank's open home order: waits at its spot, in reach of a still boss's home; true while that owns the movement.
    bool UpdateTankHomeOrder();
    /// The tank given a spot for its boss (`tank_at`) stands there; false when it has none, or something outranks the spot.
    bool UpdateTankAtOrder();
    bool UpdateTankCoverHold(Unit* target);
    /// ... with drops on the floor: the boss held where the lane behind its tank is widest. False when none stands or no lane fits the floor.
    bool UpdateTankCoverStand(Creature* boss, BotEncounter::Policy const& policy);
    /// Whether the tank stands in a tank soak set (`BotTankOrders::InSoakSet`): no other effect walks it off.
    bool TankSoakHeld() const;
    /// A hunter's pet whose victim is a boss of the engaged encounter, with another of its bosses standing still within
    /// reach of the same spot, stands where its melee reaches both, so its area attacks (Wild Thrash) land on both.
    void UpdatePetCleaveSpot(Pet* pet);
    /// A ranged damage dealer or a healer takes its slot on the encounter's arc round the no-go disk; true while that
    /// owns the movement (false when the slot does not reach the target and the ordinary stand runs).
    bool UpdateEncounterRoleStand(Unit* target, CombatPosture posture);
    /// A healer or ranged damage dealer in the fight of a boss that casts a wide front arc (its script's timeline) stands just out of
    /// the boss's melee reach, beside or behind it, and goes with it when it leaps: out of the arc, or a short way from its edge.
    /// True while that owns the movement.
    bool UpdateConeBossStand(CombatPosture posture);
    /// While \a target or the encounter's boss casts a knockback around itself, a member whose flight would start or land in lasting
    /// ground moves to the nearest spot whose flight does not (`BotGroundWalk::ThrowSpots`) and stands there until the cast lands.
    bool UpdateThrowStand(Unit* target, CombatPosture posture);
    /// A point move to (x, y, z) that goes round the encounter's no-go disk (re-issued at most every 500 ms or on a
    /// new point).
    void EncounterMoveTo(float x, float y, float z, char const* why, bool hazards = true);
public:
    /// The next leg of a tank's whole way to (\a x, \a y) clear of the lasting ground, of creatures that strike at a touch and of the areas
    /// about to strike a point, written to \a x, \a y. False when nothing lies on the straight way, or no way is clear.
    bool ClearTankWay(float& x, float& y);
    struct TankWay
    {
        float ToX = 0.0f;
        float ToY = 0.0f;
        uint32 Ms = 0;                  // when it was searched, 0: never
        std::optional<std::pair<float, float>> Leg;
    };
    TankWay _tankWay;
    /// What a walk to (x, y) does about the wandering creatures it would meet (`BotHazard::WalkMeetsWanderer`): nothing, a
    /// point beside them first (written to \a x, \a y), or no way past them now.
    enum class WandererWay : uint8 { Clear, Round, Blocked };
    WandererWay WalkPastWanderers(float& x, float& y) const;
    /// How far from the arena's centre the bot may stand at (\a x, \a y): the rim, and past it at its add or its guide spot.
    float ArenaLimitAt(BotEncounter::Policy const& policy, float x, float y) const;
    /// How far \a place lies from the centre of the engaged encounter's arena; 0 without one.
    float ArenaYardsOf(WorldObject const* place) const;
private:
    /// A movement ability the bot knows and has ready, used at the start of a fight walk to (x, y, z) (`WalkAbilities`), or
    /// to \a target on a walk to the victim: 0 none used, 1 a speed ability (the walk goes on), 2 a teleport, charge or leap
    /// (the walk is issued again from where it lands).
    /// Why \a "travel": a walk between two pulls, out of combat, that spends \a only (`BotPaceOrders`); 0 = the first row that applies.
    uint8 UseWalkAbility(float x, float y, float z, char const* why, bool urgent = false, Unit* target = nullptr, uint32 only = 0);
    /// The fight walk the bot is on (`UpdateFightWalk`): from the tick it starts moving in combat to the tick it has stood
    /// still for FIGHT_WALK_STILL_MS. A walk of FIGHT_WALK_MIN_YD or more ends with a Combat.encounter.walk row.
    struct FightWalk
    {
        bool Active = false;
        uint32 StartMs = 0;
        uint32 LastMoveMs = 0;
        float LastX = 0.0f;
        float LastY = 0.0f;
        float Yd = 0.0f;
        std::string Why;
        bool Chase = false;
        bool Urgent = false;
        /// The `WalkAbilities` rows (indices) ready when the walk started, and the gap closers ready once it led to the victim.
        std::vector<uint8> Ready;
        /// The rows cast during the walk (or in the second before it started).
        std::vector<uint8> Used;
        /// Moving ticks on which the walk did not ask the table, by why (`FightWalkNoAsk`), and the movement generator of
        /// the last such tick.
        std::array<uint32, 6> NoAsk{};
        uint8 NoAskGen = 0;
    };
    void UpdateFightWalk(uint32 now);
    void EndFightWalk(uint32 now, char const* how);
    /// A cast the bot prepared: a `WalkAbilities` row's spell is the walk's used ability.
    void NoteWalkCast(uint32 spellId);
    /// The reason of the next walk (`UseWalkAbility`'s why), read when a walk starts within a second and a half.
    void NoteWalkWhy(char const* why);
    FightWalk _fightWalk;
    std::string _walkWhy;
    uint32 _walkWhyMs = 0;
    /// A row cast while no walk was on, credited to a walk that starts within a second.
    uint8 _walkPreCastRow = 0xFF;
    uint32 _walkPreCastMs = 0;
    /// Why `UseWalkAbility` passed over each `WalkAbilities` row (by index) when the most walk was left, why it last returned before the table
    /// (`_walkGate`) and how often it was asked, since the walk started (or within the second and a half before it):
    /// the fight_walk line names each ready row left unused with its reason.
    std::array<char const*, 32> _walkSkip{};
    /// The walk's length left at the call each `_walkSkip` reason was taken from: the call with the most walk left wins.
    std::array<float, 32> _walkSkipYd{};
    char const* _walkGate = nullptr;
    uint32 _walkCalls = 0;
    /// The most walk any call on the walk had left: to the victim's melee edge or the walk's end (`_walkMaxYd`), the same on
    /// calls toward the victim (`_walkMaxChaseYd`), and the spline's walk left when longer (`_walkMaxLeftYd`). A ready row
    /// is owed on the walk when its distance reached the row's minimum.
    float _walkMaxYd = 0.0f;
    float _walkMaxChaseYd = 0.0f;
    float _walkMaxLeftYd = 0.0f;
    void ResetWalkNotes();
    uint32 _walkSkipMs = 0;
    void NoteWalkSkip(uint8 row, char const* reason, float yd);
    void NoteWalkGate(char const* reason);
public:
    /// The party tank's pull approach to \a target (a dungeon pull or a chain gather): a ready gap closer or leap
    /// (`UseWalkAbility`, why `pull`); true when one carried the tank.
    static bool UsePullWalkAbility(Player* bot, Unit* target);
    /// \a bot's walk to the \a caster of a cast that kills a member: a ready gap closer, or a speed ability on the way; true when a gap closer carried it.
    static bool UseKickWalkAbility(Player* bot, Unit* caster);
    /// \a bot spends the movement ability \a spell on its walk to the point between two pulls (`BotPaceOrders`). True when it was cast.
    static bool UsePaceAbility(Player* bot, uint32 spell, float x, float y, float z);
    /// \a bot's walk past creatures its party does not fight (`BotPassageOrders`), toward (\a x, \a y, \a z): it casts a ready speed ability of its
    /// own that lasts \a minSec seconds or without an end, or with \a leap a ready leap. True once one is cast.
    static bool UsePassageAbility(Player* bot, bool leap, float minSec, float x, float y, float z);
    /// What \a bot's ready abilities give it on such a walk.
    static BotPassageRules::Gain PassageGain(Player* bot, uint32 withinMs = 0);
    /// The milliseconds until each of those abilities is ready again, of those on cooldown.
    static std::vector<uint32> PassageWaits(Player* bot);
    /// The speed one of those abilities of \a bot gives its allies too, ready within \a withinMs: its share and seconds, 0 with none.
    static std::pair<float, float> PassageAllySpeed(Player* bot, uint32 withinMs);
    /// Whether \a spell is a movement ability a walk to a point can spend, a \a jump (dash, teleport, leap) or a \a group speed.
    static bool PaceAbilityKind(uint32 spell, bool& jump, bool& group);
    /// The party tank's walk of a chained gather to \a x, \a y, \a z ahead of the creatures it drew: its speed and dash
    /// movement abilities (`UseWalkAbility` "gather"), paced to the drawn creatures, and the party's speed spells at the
    /// gather's start and on the walk back (\a regroup: the walk back to the stand). True when one moved it (the walk is
    /// issued again from where it lands).
    /// \a walkLeftSec: the gather's walk still ahead of the tank, to its stand (`BotGatherKit::SpeedPace`);
    /// \a lastLeg: it turns back at the creature it walks to (`BotGatherKit::LongLegYd`).
    static bool UseGatherWalkAbility(Player* bot, float x, float y, float z, bool regroup, float walkLeftSec, bool lastLeg);
    /// A speed ability of the gather's tagger on its walk to its creature at (\a x, \a y, \a z).
    static void UseTagWalkAbility(Player* bot, float x, float y, float z);
    /// A speed ability of a member that fell behind the puller of a draw, on its walk to (\a x, \a y, \a z).
    static void UseFollowWalkAbility(Player* bot, float x, float y, float z, bool clearWay = false);
private:
public:
    /// True while the bot walks out of an encounter cast aimed at it (`UpdateEncounterWalkOut`).
    bool IsEncounterWalkingOut() const { return _encounterWalkOut; }
private:
    /// Every 5 s in an encounter with a no-go disk: the member's and the boss's distance from its centre.
    void SampleEncounterStand();
    /// While the boss carries the encounter's shield aura, the marked priority add a tank fights instead; nullptr else.
    Unit* EncounterShieldedTankPick(uint8* iconOut);
    /// The encounter's spread add this damage dealer takes (each add, the first expected at the boss's home first, takes
    /// the casters nearest it and the melee and hunters nearest it within their short reach), or the boss when no add
    /// needs it; nullptr while the boss's shield holds and no add needs it.
    Unit* EncounterSpreadPick();
    /// The walking add this damage dealer last took from `EncounterSpreadPick`, and until when it keeps it.
    ObjectGuid _spreadHeld;
    uint32 _spreadHeldUntilMs = 0;
    /// `EncounterSpreadPick` gave this melee or hunter dealer no add while it fights a walking add whose barrier holds:
    /// the boss it returned replaces that add.
    bool _spreadRelease = false;

    /// The target order this dealer holds on the instance controller's board (`BotTargetPlan`), as its last tick read it.
    struct HeldTargetOrder
    {
        uint64 Id = 0;
        ObjectGuid Target;
        uint8 Role = 0;             // BotOrder::TargetRole
        bool Accepted = false;
        uint64 Baseline = 0;        // the damage dealt to the target before the order
    };
    /// The executor of the target lane: reads this bot's open target order, acknowledges it (accepted, or refused with the
    /// reason it cannot), reports the damage dealt to its target and keeps `_targetOrder`. Returns the accepted order's
    /// target to damage (null: no order, a refusal or a hold).
    Unit* RunTargetOrder();
    /// The prison of another member this damage dealer has the accepted order to break; null: it has none.
    Creature* OrderedPrison() const;
    /// The prisons of other members within \a radius of (\a x, \a y), for a damage dealer; empty for the tank and a healer.
    std::vector<Creature*> PrisonsAround(float x, float y, float radius) const;
    HeldTargetOrder _targetOrder;
    /// Carries out an accepted escort order (`BotOrder::TargetRole::Escort`): walks to the caster, stays in its interrupt's reach
    /// until the caster is in the stack, and strikes it once the tank has. It owns the movement; false: no such order.
    bool UpdateCasterEscort();
    Position _escortGoal;           // where the last walk to an ordered target was sent
    bool _escortFollows = false;    // the escort goes after the tank, its caster in reach (`BotCasterEscort::FollowsTank`)
    ObjectGuid _escortNoWay;        // the ordered target (`UpdateCasterEscort`, `UpdateOrderedWalk`) no walk over the floor leads to
    uint32 _strikeCoveredLogMs = 0;     // the last `strike_covered` row
    bool _escorting = false;        // the last tick's answer of `UpdateCasterEscort`
    /// Carries out an accepted focus order on the creature of `OrderedKillFirst`: from the wait point, the stand or anywhere in a fight on trash
    /// the damage dealer walks until it has sight and reach (`BotStrikeWalk::Next`). It owns the movement; false: its other rules move it.
    bool UpdateOrderedWalk();
    /// The walk of an ordered dealer to (\a x, \a y, \a z) beside \a goal, round lasting ground on its path or up to its rim. Asked again
    /// every STRIKE_GROUND_ASK_MS on the way: ground farther along and new ground are seen then. False: no way through for now, its other rules move it.
    bool WalkToStrike(float x, float y, float z, Position const& goal, bool walking, char const* caller);
    static constexpr uint32 STRIKE_GROUND_ASK_MS = 500;
    uint32 _strikeGroundMs = 0;     // when the walk last asked
    bool _strikeWalking = false;    // the last tick's answer of `UpdateOrderedWalk`
    /// While a melee damage dealer's own aura strikes every enemy round it and leaves it no other cast (Bladestorm), it walks to where the
    /// aura reaches the most of the pack (`BotStrikeWalk::StormWalks`): in reach of its victim alone it may stand at the pack's rim. It owns
    /// the movement; false: no such aura, or it stands well.
    bool UpdateStormWalk();
    bool _stormWalking = false;     // the last tick's answer of `UpdateStormWalk`
    /// The damage this bot and its pets dealt in the current fight, since `_fightDamageSinceMs`, and per unit since the
    /// unit's first hit (the target order's outcome).
    uint64 _fightDamage = 0;
    uint32 _fightDamageSinceMs = 0;
    /// The health this bot's heals restored in the current fight (overheal out), since `_fightHealingSinceMs`.
    uint64 _fightHealing = 0;
    uint32 _fightHealingSinceMs = 0;
    std::unordered_map<ObjectGuid, uint64> _damageByUnit;   // keyed by the enemy unit, dies with the bot's AI; bot-state: owner BotAI
    /// Whether `target`, a non-boss unit of the engaged encounter, stands on another floor than the boss's that the
    /// navmesh does not join to it: more than a step above or below the boss, and the path from the boss's spot ends short
    /// of it or detours far around. A tank or melee member leaves such a unit (a walking add on a ledge over the room) to
    /// the ranged and meets it when it comes down. Read once a second per unit.
    bool EncounterUnitOffBossFloor(Unit* target);
    struct OffFloorRead
    {
        uint32 Ms = 0;
        bool Off = false;
    };
    std::unordered_map<ObjectGuid, OffFloorRead> _offBossFloor;   // bot-state: owner BotAI

    /// Whether `target` is an enemy the assist may keep: alive, attackable for
    /// this bot, and within `Bot.Assist.Leash` of *some* member of the party on
    /// this map. The leash is what stops a fleeing mob from dragging the bot out
    /// of the party; measuring it from the nearest member and not from the
    /// follow anchor alone is what stops it from refusing the fight the party is
    /// already in.
    /// \a leashed false: whatever its distance from the party.
    /// A kill-first creature the party fights is kept wherever it stands.
    bool IsAssistTargetInReach(Unit* target, bool leashed = true, bool setAside = false);
    /// The reach of the cast \a creature repeats that lowers the maximum health of the players round it; 0: it has none.
    static float MaxHealthCastYd(Creature const* creature);
    /// Whether this bot holds the ranged healer posture and `target` stands beyond its rotation's damage spell range
    /// while another enemy of the party's fight is within it: the healer keeps its stand and damages that one.
    bool HealerDamageOutOfReach(Unit* target);
    uint32 _healerReachScanMs = 0;            // bot-state: owner BotAI
    bool _healerReachHasEnemy = false;        // bot-state: owner BotAI

    /// Whether the party is still fighting `target` (it is a member's victim, or
    /// it attacks a member - this bot included): the moment nobody is, the
    /// assist drops it and stops attacking.
    bool IsPartyFighting(Unit* target);
    /// Whether this bot takes the creature its target order names (`BotAssistRules::TakesOrdered`).
    bool TakesOrdered(Unit* target);
    /// The target of this bot's accepted order when it takes it, null with no order, a hold order or one it cannot take now.
    Unit* TakenOrderTarget();
    /// Whether this bot keeps \a target as one of the party's fight (`BotAssistRules::KeepsTarget`).
    bool KeepsAssistTarget(Unit* target);

    /// Whether `member` is a member of this bot's party on its own map that it
    /// can help: alive, and not the bot itself.
    bool IsPartyMate(Player const* member) const;

    /// Whether the party has anybody else on this map to help at all.
    bool HasPartyMate() const;
    /// Whether another member of the bot's party on its instance map is the party's tank (`BotLfgMgr::IsPartyTank`).
    bool PartyHasTank() const;

    /// Whether `unit` is this bot or one of its party's members, alive and on
    /// its own map - the leash's and the ceiling's own definition of "the
    /// party" (a mob's current victim, a member's threat read).
    bool IsPartyFighter(Unit const* unit) const;

    /// The member the party's threat discipline on `target` is measured against:
    /// the party's designated tank when it is in this fight (this bot itself
    /// included: a tank that cannot see itself here would be held
    /// against whoever out-threatens it), else the member holding the most threat on it - the tank in fact, which is what a party
    /// of bots has. The follow anchor is never a
    /// reference of its own: while the human still holds the enemy she *is* the
    /// party's top threat and the follower threat rule reads her through this, and once
    /// she has lost it, holding whoever took it would only freeze the party; her
    /// anchor role is the wait-for-attack grace in `AssistHoldsForThreat`.
    /// Nullptr when no member of the party has engaged the enemy at all.
    Player* ResolveThreatReference(Unit* target);

    /// The threat ceiling's reference for a non-tank in an instance - the party's living
    /// tank on this map (with two, the one with more threat on `target`). Nullptr outside an
    /// instance, for a tank, or with no living party tank on the map; `ResolveThreatReference`
    /// is the reference then.
    Player* ResolveInstanceTank(Unit* target) const;

    /// The threat ceiling. A follower may not
    /// out-threaten the member the enemy must keep - the party's tank, which is
    /// what `ResolveThreatReference` resolves - and it does not open on that
    /// enemy before the tank has produced any threat on it.
    ///
    /// It is a hold on top of the target rule, never a target rule of its own:
    /// the enemy stays the assist's enemy (so the bot does not re-decide it
    /// every tick), the bot just stops swinging at it. In an instance with a
    /// living party tank (`ResolveInstanceTank`) the reference is that tank and
    /// a non-tank on top of a mob the tank holds is held as well; elsewhere the
    /// member that holds the enemy's threat is never held itself (it would be told to stop
    /// swinging), an enemy only the
    /// bot fights (its own self-defence) is never held back, and a party with
    /// nobody engaged with the enemy keeps the wait-for-attack grace it had.
    /// @return true while the bot must hold its swing on `target`.
    bool AssistHoldsForThreat(Unit* target, Player* anchor);
    /// Strikes another creature while the lightest strike would turn \a target on this bot (`BotThreatPictures::Instead`); false: none is there, and the
    /// attack stops.
    bool StrikeInstead(Unit* target);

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
    /// not belong to (`BotQuestMgr::HoldsRouteInInstance` froze
    /// the route): be a party member. It follows the party's real player whatever
    /// its goal is, and when there is no member to follow - no group at all, an
    /// all-bot party's own leader, or a target on another map - it holds where
    /// it stands (the run's own puller is the third case: the
    /// dungeon run moves it (`BotPullerOrders`), so it follows nobody and advances instead). All
    /// three are logged once per transition, because "nobody to follow" is the
    /// interesting state when a party is supposed to be running a dungeon.
    void UpdateInstanceParty();

    /// Hold the bot where its role fights, *relative to the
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

    /// The tank's attackers in melee reach of it outside its front arc.
    uint32 CountTankAttackersBehind() const;
    /// A tank with 2+ attackers, one of them behind it, steps
    /// back off its facing (throttled); true when it issued the step.
    bool TankStepBack(Unit* target, bool inReach, uint32 behind, uint32 attackers);

    /// The quest layer's own hazard detector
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
    /// Whether the engage chase of an open-world fight waits: a hazard escape has the bot's feet, or the way into melee reach of a
    /// target that fights the bot leads into lasting harmful ground. The bot stands in melee range outside it, or the target comes out.
    bool HoldsChaseAtGround(Unit* target, float standOff, char const* caller);
    /// Asks the same of a chase already installed: its target walks, and the chase follows it through ground that lay clear of the way.
    void GuardChaseAtGround();
    /// The open world's lasting harmful ground with the escape's trigger margin, for a way that starts at the bot: an area whose
    /// margin the bot already stands in keeps the bot's own distance as its edge. False when there is none or the bot stands in one.
    bool GroundOnTheWay(std::vector<BotGroundWalk::Disk>& ground) const;
    static constexpr uint32 CHASE_GUARD_MS = 100;
    static constexpr uint32 CHASE_HOLD_MAX_MS = 10000;  // a target that does not come is chased all the same
    static constexpr uint32 CHASE_HOLD_GAP_MS = 1000;   // a chase that did not ask for this long waits anew
    /// A bot whose move would carry it into an area at a point as it strikes stands where it is until the strike has landed, whichever
    /// layer moved it. Asked while no hazard threatens the bot.
    bool UpdateStrikeHold(std::vector<BotHazard::Hazard> const& hazards);
    /// The controller's place for a member that no danger moves (`BotPlaceOrders::Standing`): out of the circle another member carries, or back
    /// into the healer's reach. True while the order owns the movement.
    bool UpdatePlaceOrder(BotHazard::EscapeQuery const& query);
    /// The creature on the tank beside (\a x, \a y) that a gap closer takes the bot to on a walk to gather there; null without one.
    Unit* MusterLanding(float x, float y) const;
    /// The controller's place for the bearer of a circle (`BotPlaceOrders::Ask`); empty: the bearer chooses for itself, \a why saying for what.
    Optional<bool> ExecuteCarriedPlace(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& hazardQuery, char const*& why);
    /// Keeps when an enemy root took and left the bot, and writes where the bot stands when a creature's cast area lands near it
    /// (`avoid/hazard` rows root_held, root_ended, strike_landed).
    void NoteRootAndStrikes();
    /// A bot standing in a harmful magma/slime liquid (its LiquidType's spell on it, or the lava tick)
    /// walks to the nearest spot out of it, in and out of combat, whatever its goal; consumes the tick while it does.
    bool UpdateLiquidHazard(uint32 now);
    /// A breathing bot whose breath timer runs down to a third of its maximum swims to the surface (straight up when the
    /// line is clear, else the nearest open surface point in a straight line, else a dry floor point it walks to), holds
    /// there until the timer is full, and hands the tick back; in and out of combat, whatever its goal. Consumes the tick
    /// while it does.
    bool UpdateBreath(uint32 now);
    /// The bot carries an aura that ends in an area spell at itself (`BotHazard::GetCarriedArea`): it takes
    /// the area to a spot more than its radius plus a margin from every other member before the aura expires.
    /// \a query is the tick's hazard query (the effect shapes); @return true while it owns the movement.
    bool UpdateCarriedAreaAvoidance(BotHazard::CarriedArea const& carried, BotHazard::EscapeQuery const& query);
    /// Whether the bearer strikes its target until the walk to its spot is due (a melee damage dealer whose area leaves a creature).
    bool FightsOnWithCarried(BotHazard::CarriedArea const& carried);
    /// Walks to the carried area's spot (`_carriedX`, `_carriedY`); true while the bot is there or on its way.
    bool MoveToCarriedSpot();
    /// While creatures run at a target (a `bot_hazard_creature_charge` row), the bot stands where the party's shared plan
    /// (`BotChargePlan::PlanCharges`) has it: on the path of the one it takes, or out of the paths the others take; @return true
    /// while it owns the movement.
    bool UpdateChargeBlock();
    /// \a member as the charge plan reads it; \a hitSpell is what \a runner hits with.
    static BotChargePlan::Member ChargeMember(Player* member, Player* tank, uint32 hitSpell, Creature* runner);

    /// General, goal-independent corpse recovery. Returns true while the bot is
    /// dead/a ghost (the caller must skip everything else); false once alive.
    bool HandleCorpseRecovery(uint32 diff);

    /// Second half: the server-wide dungeon death rule
    /// (`Death.DungeonReviveAtEntrance`). A bot has no client to release with, so
    /// its recovery performs the release itself: it holds its corpse for the
    /// reference's stall (`Bot.CorpseRecovery.ReleaseStallMs`, or
    /// `GroupRezWaitMs` when a resurrection is *actually possible* - `ResolveRezWait` - plus the deterministic release jitter) and is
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
    /// The alive group member casting a resurrection at \a corpse right now, or nullptr.
    static Player* ResurrectionCastAt(Player* corpse);

    /// Clear the dungeon death rule's clocks: the bot is
    /// alive again, so its next death decides from scratch.
    void ResetDungeonDeath();

    /// What the corpse's own release-vs-wait decision came out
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

    /// Capability test, replacing the reference's
    /// `group_can_rez` class list: is there an alive group member *other than the
    /// corpse*, in the corpse's own map (map identity, the `ResolvePartyAnchor`
    /// test - a map id is equal across two instances of the same map), that carries a resurrection spell at all - either its
    /// class's out-of-combat resurrection or its battle res
    /// (`BotRotationMgr::ResurrectSpellOf`, the same spellbook-by-effect scan the resurrection
    /// assistant casts from) - and stands within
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
    /// The follow gate's state (`FollowGateHolds`): the next test, whether the slot is refused, and the
    /// last `resume` follow row.
    uint32 _followGateNextMs = 0;
    bool _followGateHeld = false;
    uint32 _followResumeLogMs = 0;
    /// The melee chase gate's state (`MeleeGateHolds`): the next test and the target it was made for.
    /// Whether the gate's own mode holds for that target (`_meleeGateOwn`), the spot it picked (`_meleeGateSpot`,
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
    /// The ledge drop the last `ledge_drop` refusal found (its rule, z fall, the way-back path's type, the
    /// spline's point count), for its row.
    char const* _meleeGateDropRule = "";
    float _meleeGateDropDz = 0.0f;
    uint32 _meleeGateDropBackType = 0;
    uint32 _meleeGateDropPoints = 0;
    /// Since when the bot stands short of its spot (or out of melee reach of the target on it), and the spot
    /// it gave up on that way (no candidate within `BOT_MELEE_GATE_FAILED_YD` of it is picked again for this target).
    uint32 _meleeGateShortSinceMs = 0;
    bool _meleeGateFailedSet = false;
    Position _meleeGateFailed;
    /// The pet gate's next test (`BotWakeGate::OpenAllowed`, kind `pet`).
    uint32 _petGateNextMs = 0;
    /// Where the pet stood when its catch-up watch last saw it move, and since when it has not (`UpdatePetCatchUp`).
    Position _petStallPos;
    uint32 _petStallSinceMs = 0;
    // Next test of the starter-pet grant for a hunter bot with no pet
    uint32 _petGrantNextMs = 0;
    void TryGrantStarterPet();
    /// When the follow was last re-issued for a follower standing far behind a still anchor.
    uint32 _followRepathMs = 0;
    /// The follow re-issues that left the bot on one spot, that spot, and the unstick walk's deadline.
    uint32 _followNudges = 0;
    float _followNudgeX = 0.0f;
    float _followNudgeY = 0.0f;
    uint32 _followUnstickUntilMs = 0;
    /// What the last in-instance tick logged: -1 nothing yet, 0 no member to
    /// follow (holding position), 1 following one. Only the *transition*
    /// is logged, so a dungeon session produces one line, not one per tick.
    int8 _instancePartyState = -1;
    /// The (target, state) the last `Group.follow.follow` row was written for, so a re-issue to the same
    /// target (`FollowPartyAnchor`, every tick) writes nothing. Per bot, map thread only.
    std::string _followEventKey;
    /// Write a `Group.follow.follow` row when (target, state) differs from `_followEventKey`.
    void EmitFollow(char const* state, Unit const* target, uint32 slot, uint32 of, char const* why);
    /// The enemy the in-instance assist is fighting. A tank may change it only
    /// to peel an attacker off another party member (healer first).
    ObjectGuid _assistTarget;
    /// When the Questing route hold was taken (0 = none), the victim it was
    /// taken for, and the victim whose 60 s cap expired (never re-held for that one).
    uint32 _questAssistStartMs = 0;
    ObjectGuid _questAssistVictim;
    ObjectGuid _questAssistCapped;
    /// When `_assistTarget` was picked (`Bot.Assist.WaitForAttack` is measured
    /// from here, not from the mob's or the party's combat state, so the count
    /// starts when this follower actually joined the fight).
    uint32 _assistTargetSinceMs = 0;
    uint32 _orderOutMs = 0;         // since when the ordered target it strikes is out of its reach while a layer leads its feet
    uint32 _orderOutSeenMs = 0;     // and when that was last read
    uint32 _gatheredFailMs = 0;             // the held target of a chained gather fails `BotAssistRules::GatheredOf` since then (0: it passes)
    /// When this bot tank last tried to place Skull (at most once per 2 s).
    uint32 _tankMarkTryMs = 0;
    /// When this tank last ran the encounter mark step (at most once per second).
    uint32 _encounterMarkMs = 0;
    /// When this tank last tried an encounter tank-swap taunt (at most once per 1.5 s).
    uint32 _encounterSwapMs = 0;
    /// The caster and the marked member of the soak this bot answers (one event per soak), and its last move order.
    ObjectGuid _encounterSoakCaster;
    ObjectGuid _encounterSoakMarked;
    uint32 _encounterSoakMoveMs = 0;
    uint32 _soakShellMs = 0;            // the last refused cast of a side soak's immunity
    /// The immunity a soak order waits for (0: none), when it goes out, and when that was last read (getMSTime).
    uint32 _shellDue = 0;
    uint32 _shellDueMs = 0;
    uint32 _shellReadMs = 0;
    /// The defensive an order waits to fire (0: none), the landing of its hit, and when that was last read (GameTime).
    uint32 _orderedDefensive = 0;
    uint32 _orderedLandMs = 0;
    uint32 _orderedReadMs = 0;
    uint32 _encounterSoakWalkLogMs = 0;             // the last `soak` row of a walk through ground areas
    bool _encounterSoakWalking = false;
    /// The circle for the whole party the bot stands in (`ExecuteSoakOrder`): what it steps out of there keeps it inside.
    struct SoakCircle { float X = 0.0f; float Y = 0.0f; float Radius = 0.0f; bool StandsGround = false; };
    std::optional<SoakCircle> _soakCircle;
    /// The whole party's circle the bot was last ordered to stand in and stood in, and when (getMSTime): its walks keep to it meanwhile.
    BotGroundWalk::Disk _partyCircle;
    uint32 _partyCircleMs = 0;
    /// The spot in the whole party's circle a member stands on while ground areas lie under it (`BotSoakPlan::CircleStand`).
    std::optional<std::pair<float, float>> _soakStand;
    /// The intercept add this bot is sent to step on, and its last move order.
    ObjectGuid _encounterInterceptAdd;
    uint32 _encounterInterceptMoveMs = 0;
    /// The walk-out under way: its cast, its spot, whether its aura has landed.
    bool _encounterWalkOut = false;
    bool _wayHolds = false;     // `BotWayOrders` walks the bot this tick
    /// The movement owner (`ClaimMove`): who, since when, until when, and the throttled refusals per owner and caller.
    MoveOwner _moveOwner = MoveOwner::None;
    uint32 _moveOwnerSinceMs = 0;
    uint32 _moveOwnerUntilMs = 0;
    std::string _moveOwnerCaller;
    uint32 _moveOwnerRefusals = 0;
    struct MoveRefusal
    {
        uint32 LastEmitMs = 0;
        uint32 Pending = 0;
        MoveOwner Asker = MoveOwner::None;
    };
    std::unordered_map<std::string, MoveRefusal> _moveRefusals;
    void FlushMoveRefusals();
    /// Set by the tank swap's walk this tick, so the tick's claim is TankSwap only while it walks.
    bool _tankSwapWalked = false;
    uint32 _encounterWalkOutSpell = 0;
    float _encounterWalkOutX = 0.0f;
    float _encounterWalkOutY = 0.0f;
    float _encounterWalkOutZ = 0.0f;
    bool _encounterWalkOutLanded = false;
    bool _encounterWalkOutEdge = false;      // the walk-out spot is on the arena edge
    uint32 _encounterWalkOutHoldUntilMs = 0;  // an edge walk keeps its spot until then: the cast's last echo has landed
    uint32 _encounterWalkOutRepickMs = 0;     // the last time the edge spot was re-checked
    bool _encounterWalkOutRefusedLogged = false;
    bool _encounterWalkOutOrdered = false;     // the walk-out's spot is the controller's order: the bot picks none itself
    /// The other tank walks back into taunt range of a boss casting a walk-out cast at the tank that holds it.
    bool _encounterTauntReturn = false;
    /// RunTankTaunt walks into the melee reach of a boss that holds its ground before it taunts it.
    bool _encounterTauntClose = false;
    /// A tank's taunt reaches this far; a tank coming back for a walk-out cast stops this close.
    static constexpr float TauntRangeYards = 30.0f;
    static constexpr float TauntReturnYards = 25.0f;
    /// The last encounter stand move order (`EncounterMoveTo`) and its point.
    uint32 _encounterMoveMs = 0;
    float _encounterMoveX = 0.0f;
    float _encounterMoveY = 0.0f;
    /// The generator the last order installed, the bot's position at the last logged order and that log's time.
    MovementGenerator const* _encounterMoveGen = nullptr;
    /// A walk that did not ask at lasting ground for this long waits anew.
    static constexpr uint32 GROUND_HOLD_GAP_MS = 1000;
    /// The walk's last answer at lasting ground (`WalkPastGround`): kept while the member walks its leg to the same end.
    struct GroundLegState
    {
        uint32 Ms = 0;                  // when the leg was chosen
        float ToX = 0.0f, ToY = 0.0f;   // the walk's end
        float X = 0.0f, Y = 0.0f, Z = 0.0f; // the leg's
        bool Between = false;           // the leg leads between creatures that strike at a touch, inside the edge an escape starts at
        uint32 HoldMs = 0;              // since when the walk waits at a rim
        uint32 HoldSeenMs = 0;          // the last tick it did
        uint32 CrossMs = 0;             // when the walk last began to cross
        float CrossX = 0.0f, CrossY = 0.0f;
        std::vector<std::pair<float, float>> Starts;    // bot-state: owner GroundLegState - where the legs to this end began, cleared with a new end
        BotGroundWalk::GroundLeg Logged = BotGroundWalk::GroundLeg::Clear;
        uint32 LogMs = 0;
    };
    GroundLegState _groundLeg;
    struct Mover
    {
        char const* Name = "";
        uint32 Spell = 0;
        uint32 Ms = 0;
    };
    Mover _mover;                     // `NoteMover`
    uint32 _chaseGuardMs = 0;         // the last `GuardChaseAtGround` scan
    uint32 _hazardCrossLogMs = 0;     // the last `avoid hazard what=cross` line (one a second)
    uint32 _sweepLogMs = 0;           // the last `avoid hazard what=sweep` line (one a second, or when the place changes)
    uint8 _sweepLogPlace = 0xFF;
    float _encounterMoveFromX = 0.0f;
    float _encounterMoveFromY = 0.0f;
    uint32 _encounterMoveLogMs = 0;
    uint32 _wandererWaitMs = 0;
    uint32 _wandererWaitLogMs = 0;
    /// The last stand line per kind (tank, melee rim, role) and the last 5 s sample.
    uint32 _encounterStandLogMs = 0;
    uint32 _encounterTankHeldLogMs = 0;        // the last tank_held_boss stand line
    uint32 _encounterStillHomeLogMs = 0;       // the last home order stand line
    uint8 _encounterStandKind = 0;
    /// The pair stand order's spot `UpdateEncounterPairStand` walks to, for its pair of bosses.
    struct CleaveSpot
    {
        ObjectGuid Target;
        ObjectGuid Other;
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 Ms = 0;
        uint32 InPlaceMs = 0;   // the last update that found the bot standing on the spot
        bool Has = false;
    } _cleaveSpot;
    uint32 _cleaveSpotLogMs = 0;
    /// The soak order the tank last logged walking into (0: none).
    uint64 _tankSoakLogged = 0;
    // The cover window the bot last logged its spot for (the covering creature and the caster's cast).
    ObjectGuid _coverLoggedCover;
    uint32 _coverLoggedMs = 0;
    bool _coverArrivedLogged = false;
    bool _hasCoverStand = false;               // the tank's stand for the cover (`UpdateTankCoverHold`)
    BotEncounter::CoverStand _coverStand;
    bool _coverStandGuided = false;            // ... at the guide's spot (`tank_at`) rather than where the lane is widest
    ObjectGuid _coverStandBoss;
    std::vector<std::pair<float, float>> _coverStandReaches;    // ... the reaches it was chosen for
    uint32 _coverReachLogMs = 0;            // when the last "left an Echo first" line was written
    uint32 _coverWindowEndMs = 0;       // the end of the cover window opened by the caster's announced cast (getMSTime)
    uint32 _cleaveHoldLogMs = 0;
    /// The spot `UpdatePetCleaveSpot` moved the pet to, and when it was picked (re-picked every second).
    struct PetCleaveSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        uint32 Ms = 0;
        uint32 LogMs = 0;
        bool Has = false;
    } _petCleaveSpot;
    /// The ranged or healer encounter stand: whether a walk to the slot is under way, and the fight as the bot last stood
    /// still in it (position, target, rank among its posture, member count, hazard count), read to name what starts a walk.
    bool _roleStandWalking = false;
    /// The boss whose timeline was read for a front arc (`UpdateConeBossStand`), whether it has one, and the spot held at it.
    struct ConeBossStand
    {
        ObjectGuid Boss;
        bool HasCone = false;
        float HalfRad = 0.0f;
        uint32 TestMs = 0;
        uint32 DueAtMs = 0;             // when the boss begins its next cone, as read at `TestMs`
        uint32 StrikesMs = 0;           // until when the cone that is cast may strike (0: none is)
        float Front = 0.0f;             // where the boss faces as it casts it
        uint32 PickMs = 0;
        bool Has = false;
        float X = 0.0f, Y = 0.0f;
        float BossX = 0.0f, BossY = 0.0f;
        float KnockXY = 0.0f, KnockZ = 0.0f;    // the speeds of the throw among the casts it has ahead
        bool Thrown = false;            // from where the bot stands it lands beside a creature nobody fights, and another place is free of that
        uint32 ThrownMs = 0;            // when that was read
    } _coneStand;
    /// The knockback cast the stand was chosen for (`UpdateThrowStand`), and the spot.
    struct ThrowStand
    {
        ObjectGuid Cast;
        bool Has = false;
        float X = 0.0f, Y = 0.0f;
    } _throwStand;
    bool _roleStandReleased = false;
    /// When the role stand last released the bot on a navmesh island (`UpdateEncounterRoleStand`).
    uint32 _roleStandIslandMs = 0;
    /// The spot the bot holds in that stand (where it last stood well enough, or the slot it walks to) and the encounter it
    /// was taken in; whether the walk under way was forced by the bot's own spot failing.
    bool _roleStandHeld = false;
    bool _roleStandWalkForced = false;
    bool _roleStandDeferred = false;
    uint32 _roleStandHeldEncounter = 0;
    float _roleStandHeldX = 0.0f;
    float _roleStandHeldY = 0.0f;
    float _roleStandHeldZ = 0.0f;
    bool _roleStandStood = false;
    float _roleStandStoodX = 0.0f;
    float _roleStandStoodY = 0.0f;
    ObjectGuid _roleStandStoodTarget;
    uint32 _roleStandStoodRank = 0;
    uint32 _roleStandStoodOf = 0;
    uint32 _roleStandStoodHazards = 0;
    /// The bot holds a spot off its slot that a move outside the stand carried it to (a hazard escape, a soak).
    bool _roleStandLoose = false;
    uint32 _walkAbilityMs = 0;
    /// The gather walk of the current `UseWalkAbility` call is the walk back to the stand (`UseGatherWalkAbility`).
    bool _gatherRegroup = false;
    float _gatherWalkLeftSec = 0.0f;
    bool _gatherLastLeg = false;
    /// When the gather walk last dashed for its leg's length (the dash spacing; a creature at the tank's heels does not wait).
    uint32 _gatherDashMs = 0;
    /// When the tank last asked the party's speed spell for its gather walk (one ask a second).
    uint32 _gatherPartySpeedMs = 0;
    uint32 _encounterSampleMs = 0;
    /// What the last threat check decided: true while the bot holds its swing on
    /// `_assistTarget` because of the ceiling. Only the *transition* is logged,
    /// so a held fight is one line, not one per tick - and a hold that lasts
    /// re-states itself every `BOT_ASSIST_HOLD_RELOG_MS` so a long pause is never
    /// silent.
    bool _assistThreatHold = false;
    /// When the hold was last logged (`BOT_ASSIST_HOLD_RELOG_MS`).
    uint32 _assistHoldLogMs = 0;
    /// The last two casts, whose hits are still summed.
    std::array<BotThreatCast, 2> _threatCasts;
    BotThreatRunning _threatRunning;
    /// The posture the last fight-posture line named (0xFF =
    /// nothing logged yet) and when - so a change logs at once and a lasting
    /// posture re-states itself on the `BOT_COMBAT_POSTURE_RELOG_MS` interval.
    uint8 _combatPostureLogged = 0xFF;
    uint32 _combatPostureLogMs = 0;
    /// Next retry after a chase is installed but stationary outside melee reach.
    uint32 _nextMeleeChaseRetryMs = 0;
    /// `ChaseFallsShort`'s last answer, its target and the next test's time; whether its row was written.
    ObjectGuid _chaseShortTarget;
    uint32 _chaseShortTestMs = 0;
    WorldLocation _dryPlace;            // `NoteDryPlace`
    bool _chaseShort = false;
    bool _chaseShortLogged = false;
    /// The chase the melee branch last installed (compared by identity: a chase another
    /// path installed is not this one) and whether it was the angled one behind the target.
    /// `AbstractFollower` does not expose a chase's angle, so the branch remembers it.
    void const* _meleeChaseGenerator = nullptr;
    bool _chaseApproachHeld = false;   // the melee chase holds a nav-link approach
    bool _meleeChaseBehind = false;
    /// The geometry the last posture line reported (the melee bot's side of the
    /// target's flank, or the tank's count of attackers behind it; -1 = not melee).
    int32 _combatPostureGeometry = -1;
    /// The tank's step back - earliest next step, and whether a step's point move is the
    /// active movement (the melee chase leaves it alone until it ends).
    uint32 _nextTankStepMs = 0;
    bool _tankStepActive = false;
    /// The cone and line abilities `FaceConePack` saw the bot cast: their shape, damage weight and last cast.
    struct PackShape
    {
        uint32 Spell = 0;
        BotPackFacing::Shape Shape;
        uint32 SeenMs = 0;
    };
    std::vector<PackShape> _packShapes;
    mutable uint32 _packHoldLogMs = 0;
    // Diagnostic only: the last update's position, for Movement.z.jump.
    struct LiftDiag { bool Has = false; uint32 Map = 0; float X = 0.0f, Y = 0.0f, Z = 0.0f; } _liftDiag;
    void NoteSplineLift();
    /// The member's recent positions (`Trail`, newest last) and its last ledge drop: a z fall of more than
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
    /// The climb back of a member whose path to the anchor is cut after a ledge drop: a jump to a pre-drop
    /// point on the anchor's side. True when the jump was launched.
    bool TryClimbBack(Player* anchor, float ax, float ay, float az, uint32 now);
    /// Next re-issue of a ranged stand-off the enemy has walked inside of (the
    /// active chase never re-reads its own range - `BOT_COMBAT_BAND_RETRY_MS`).
    uint32 _nextBandRetryMs = 0;
    /// The ranged/healer band's line of sight. A band spot with no line of sight to the
    /// target is left for the nearest point on the path towards it that has one (`TakeBandLineOfSight`);
    /// the distance that point stands at then lowers the band's near edge for that target, so the
    /// too-close re-issue does not walk the bot straight back behind the wall.
    ObjectGuid _bandLosTarget;
    float _bandLosMinRange = 0.0f;
    uint32 _nextBandLosMs = 0;
    bool TakeBandLineOfSight(Unit* target, float maxRange);

    /// A targeting-interference cloud (SPELL_AURA_INTERFERE_ENEMY_TARGETING / SPELL_AURA_INTERFERE_ALL_TARGETING):
    /// `Spell::CheckCast` refuses every non-melee spell between a caster and a target that do not carry the same
    /// interference aura from the same caster (SPELL_FAILED_VISION_OBSCURED). A ranged damage dealer or ranged healer whose casts
    /// at its target are refused for it closes on the target, into the cloud, instead of holding its band or
    /// stand spot (`UpdateInterferenceClose`); it keeps closing while either of the two still carries such an
    /// aura, so the band does not pull it back out the moment the auras match, and is released when neither
    /// does or the target changes. The combat hazard escape does not flee an area trigger of that target while
    /// the close holds (`InterferenceCloseKeeps`).
    ObjectGuid _interferenceTarget;
    uint32 _interferenceAuraId = 0;
    uint32 _nextInterferenceMoveMs = 0;
    /// True when the same test as `Spell::CheckCast` refuses this bot's non-melee casts at \a target;
    /// \a auraId receives the aura that refuses them.
    bool InterferenceRefusesCasts(Unit const* target, uint32& auraId) const;
    /// True while this bot or \a target carries an interference aura that can refuse a cast between them.
    bool InterferencePresent(Unit const* target) const;
    /// The ranged and healer postures' close into an interference cloud; true while it owns the bot's movement.
    bool UpdateInterferenceClose(Unit* target);
    void ReleaseInterferenceClose(char const* reason, Unit const* target);
    /// The walk of the dispel lane that brings a healer and the bearer of a deadly aura to one side of an aura that bars targeting
    /// (`BotDispelPlan::Crossing`), and the stand there until the dispel; true while it owns the bot's movement.
    bool UpdateDispelCrossing();
    ObjectGuid _crossingSource;         // the caster of the aura crossed, empty when none lies between
    ObjectGuid _crossingToward;         // the member walked to, empty when no walk is under way
    uint32 _crossingSinceMs = 0;
    /// True when \a source (a hazard's source) is the target the close holds the bot on or the caster of the aura it crosses, or an area
    /// trigger of theirs.
    bool InterferenceCloseKeeps(WorldObject const* source) const;

    /// The party healer's spot, anchored on the party's tank (`UpdateHealerSpot`): a point on a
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

    /// An in-instance damage dealer's line of sight to the party healer, the tank and its victim,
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
    /// A creature the bot is in combat with only through its own `SetInCombatWith` (the pull's and the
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
    /// A victim the bot has not seen for `BOT_SIGHT_BLOCKED_MS` while it stood (moved under `BOT_SIGHT_BLOCKED_MOVE_YD`)
    /// with another fight enemy in its sight: the bot leaves it for that one for `BOT_SIGHT_BLOCKED_FORGET_MS`
    /// (`IsAssistTargetInReach` refuses it), instead of casting into the wall.
    void DropSightBlockedVictim(uint32 now);
    struct SightWatch
    {
        ObjectGuid Victim;
        uint32 SinceMs = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };
    SightWatch _sightWatch;
    std::unordered_map<ObjectGuid, uint32> _sightBlocked;   // bot-state: owner BotAI
    /// A walking add the stand found no spot for, and when (`UpdateStandSpot`; `IsAssistTargetInReach` refuses it for
    /// `BOT_STAND_GIVEN_BACK_MS`).
    std::unordered_map<ObjectGuid, uint32> _standGivenBack;   // bot-state: owner BotAI
    /// @return the party's living tank and healer on this bot's map (either nullptr when none).
    void ResolvePartySightRoles(Player*& healer, Player*& tank) const;

    /// A melee damage dealer's chase angle in an instance with a live party healer (`PickMeleeDpsAngle`):
    /// behind a new victim, re-picked only when the bot at melee reach lost sight of its victim or the healer
    /// and then never more often than `BOT_HEALER_SPOT_REPICK_MS`, never during a cast or a facing hold.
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
        uint32 MissSinceMs = 0;      ///< since when the melee place misses the victim's or healer's sight
        bool KnockJudged = false;    ///< the pick tested where the victim's knockback around itself throws the spot
    };
    DpsSpot _dpsSpot;
    struct PackSpot
    {
        ObjectGuid Target;
        std::optional<float> Angle;  ///< off the target's facing; none: the spot `PickMeleeDpsAngle` gives
        uint32 NextMs = 0;
    };
    PackSpot _packSpot;
    /// The angle of the melee chase this branch last installed (`_meleeChaseGenerator`).
    float _meleeChaseAngle = float(M_PI);
    /// The last `ground_turn` posture line (one a second).
    uint32 _meleeGroundTurnLogMs = 0;
    bool _standsOnTheWay = false;           // a healer behind the puller of a gather stands and heals (`StandsToHealOnTheWay`)
    ObjectGuid _goesOnTheWay;               // the dying member that healer goes back to
    bool _standsToHeal = false;             // a melee healer out of reach heals from where it stands (`StandsToHeal`)
    uint32 _meleeGroundWalkMs = 0;          // when the last leg round the ground areas was issued; 0: none runs
    uint32 _meleeGroundWalkLogMs = 0;
    /// The installed angled chase stands at the edge of melee reach (a ground turn found no spot next to the target).
    bool _meleeChaseFar = false;
    /// The melee spot that replaces an unreached one (`MeleeReachFallback`): its target and where it stood, the angle or
    /// the plain chase, and the next reachability test.
    struct MeleeFallback
    {
        ObjectGuid Target;
        Position TargetPos;
        float Angle = float(M_PI);
        float Tolerance = float(M_PI_4);
        bool Plain = false;
        uint32 TestMs = 0;
        uint32 LogMs = 0;
        bool Detour = false;      ///< every reached spot lies across the no-go disk: walk round it to DetourSpot
        Position DetourSpot;
    };
    MeleeFallback _meleeFallback;
    /// The dry melee spot that replaces a chase whose spot lies in a liquid that hurts the bot: its target and where the
    /// target stood at the pick, the spot, whether it is only the dry edge nearest the target (no dry spot in melee reach),
    /// and the next test.
    struct MeleeDrySpot
    {
        bool Has = false;
        bool Edge = false;
        ObjectGuid Target;
        Position TargetPos;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 TestMs = 0;
        uint32 LogMs = 0;
    };
    MeleeDrySpot _meleeDry;
    /// The target a melee damage dealer left for one that stands dry, and until when the assist does not take it again.
    ObjectGuid _meleeDryLeft;
    uint32 _meleeDryLeftUntilMs = 0;
    uint32 _encounterReachHoldLogMs = 0;
    /// @return true when \a target is held by another party member in an instance with a live healer; \a healerAt
    /// is the healer bot's spot when it has one, else where it stands.
    bool ResolveDpsSight(Unit* target, Player*& healer, Player*& tank, Position& healerAt, float& healerEye) const;
    void NoteDpsSpotContext(Unit* target, Player* tank, Position const& healerAt);

    /// A ranged damage dealer's or the party healer's stand in an instance, in a group (`UpdateStandSpot`):
    /// it stays where it stands while it sees and reaches the units it has to (a damage dealer: its victim at the
    /// rotation's longest spell range and the party healer; the healer: the tank and every member below 90% health,
    /// at its heal reach). A miss lasting `BOT_STAND_MISS_GRACE_MS` walks it to the shortest-walk candidate point
    /// that restores them and is outside every resting creature's aggro radius, else to the nearest point toward the
    /// tank that restores them.
    struct StandSpot
    {
        uint32 NextTestMs = 0;
        uint32 MissSinceMs = 0;
        uint32 NextPickMs = 0;
        void const* Move = nullptr;  ///< the point move this rule last installed (compared by identity)
        uint32 MoveStartMs = 0;      ///< when that walk started
        float MoveX = 0.0f;          ///< its spot
        float MoveY = 0.0f;
        float MoveZ = 0.0f;
        uint8 Legs = 0;              ///< the legs walked after the first (a detour round a no-go disk ends each at a waypoint)
        bool ForVictim = false;      ///< the walk brings the victim back into casting reach or sight, or the bot out of a strike
        bool Launched = false;       ///< the walk's spline ran when it was installed
        bool IslandExit = false;     ///< the walk steps straight, without a path, off a navmesh island
        uint32 IslandTestMs = 0;     ///< when the bot's own stand was last tested for a navmesh island
        float IslandTestX = 0.0f;    ///< where it stood then
        float IslandTestY = 0.0f;
        bool OnIsland = false;       ///< no walk from that stand reaches the target nor the encounter's boss
    };
    StandSpot _stand;
    /// @return true when the stand owns the bot's movement this tick (in an instance, in a group, on a living target).
    bool UpdateStandSpot(Unit* target, CombatPosture posture);
    /// A ranged member or healer with no target in an engaged encounter with a role stand holds that stand (the
    /// encounter's boss stands in for the target): true when the stand moved or held it.
    bool HoldEncounterStandUntargeted();
    /// The melee damage dealer's chase angle and tolerance on \a target (behind when no healer applies). For a melee
    /// healer the angle is the first melee spot that sees the tank and every other party member, else
    /// the first that sees the tank.
    void PickMeleeDpsAngle(Unit* target, float& angle, float& tolerance);
    /// Turns the chase angle of a melee damage dealer round \a target to where its area attacks reach the pack too (`BotMeleeSpot::PackAngle`).
    void TurnToPack(Unit* target, float& angle, float& tolerance);
    /// Whether the chase to \a target at \a angle (its centre when null) has a navmesh path whose end is within melee reach
    /// and which neither enters the engaged encounter's no-go disk nor ends in its ground hazards; the path type, the end's
    /// distance to the target and whether it is unsafe.
    bool MeleeChaseSpotReaches(Unit* target, float const* angle, uint32& pathType, float& endTargetYd, bool& unsafe,
        bool* crossesNoGo = nullptr, Position* spot = nullptr);
    /// The installed angled chase stands out of reach: when its spot is not reached, the first spot round the target that
    /// is (`_meleeFallback`), else the plain chase when that reaches; \a wantAngle, \a wantTolerance and \a wantBehind follow.
    void MeleeReachFallback(Unit* target, float& wantAngle, float& wantTolerance, bool& wantBehind);
    /// A melee walk to \a target whose straight line crosses lasting ground areas is made round them (`BotGroundWalk`), leg by
    /// leg, to the spot at \a bearing from the target. True while a leg moves the bot in place of the chase.
    bool UpdateMeleeGroundWalk(Unit* target, float bearing);
    /// The melee chase of \a target at relative angle \a wantRel ends in a liquid that hurts the bot (the core's harmful
    /// magma/slime test the liquid step-out reads): the bot walks to the nearest dry spot in melee reach of the target, any
    /// angle, the front arc last for a non-tank; with none, to the dry edge nearest the target, and a non-tank takes another
    /// enemy of the fight that stands dry. Re-tested when the target moves or turns and every second.
    /// @return true while the dry spot owns the bot's movement.
    /// Whether this melee healer, out of \a target's reach (a knockback), heals the hurt members from where it stands before it walks
    /// back (`BotHealerReach::StandsToHeal`): walking, it casts instants only.
    bool StandsToHeal(Unit* target, bool inReach);
    bool UpdateMeleeDrySpot(Unit* target, float wantRel, bool isTank);
    /// Whether a unit standing at (x, y, z) is in contact with a liquid that hurts the bot.
    bool SpotInHarmfulLiquid(float x, float y, float z) const;

    /// The facing hold of the cast in progress (`NoteFacingCastStart`).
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
        bool SplitLogged = false;     // this cast's chase_floor_split row is written
        int8 Side = 0;                // +1 left (counter-clockwise around the target), -1 right, 0 none
        bool WarnedBackward = false;  // one `face_hold backward_move` per cast
        float MaxHeadingDeg = 0.0f;   // the widest spline heading off the target bearing seen
        float MaxCentreHeadingDeg = 0.0f;  // ... and off the arc's centre while strafing
        uint32 Segments = 0;          // strafe arcs launched
        float ArcCenterX = 0.0f, ArcCenterY = 0.0f;  // the target's position the arc circles
        bool StrikeNear = false;      // an arc of this hold led into an area about to strike
        bool EscapeKept = false;      // the walk out of a hazard, or to a shelter, went on through this hold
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
    ObjectGuid _attackCancelledVictim;
    uint32 _attackCancelledMs = 0;
    uint32 _attackCancelledSpell = 0;
    bool _attackCancelledMelee = false;

    /// The knockback whose landing the AI tick logs two seconds after its launch.
    struct KnockbackWatch
    {
        bool Active = false;
        bool Landed = false;
        uint32 LandMs = 0;
        uint32 DueMs = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };
    KnockbackWatch _knockback;
    /// Whether a knockback carries the bot through the air now.
    bool Thrown() const;

    /// The last answer of `ReachTarget`, kept for `BOT_REACH_TARGET_MS`, and the victim it stood in for.
    ObjectGuid _reachTarget;
    ObjectGuid _reachVictim;
    uint32 _reachMs = 0;

    /// The swing bad-facing episode open on the bot's melee swing (`NoteSwingResult`).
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
        bool Behind = false;          // the melee-behind chase was the active one
        bool Controller = false;      // the combat facing controller was engaged then
        uint32 UnitState = 0;         // the bot's unit state mask then
        bool CrowdControl = false;    // opened under UNIT_STATE_LOST_CONTROL: outcome crowd_control
    };
    SwingFacing _swingFacing;
    void EndSwingFacing(char const* outcome);
    /// The cast site of the bot's last prepared generic cast, and of its autorepeat spell.
    ObjectGuid _castSiteCastId;
    /// The accepted group cooldown order's spell and the cast of it (`SetGroupCooldownOrder`, `NoteCastPrepared`).
    uint32 _groupOrderSpell = 0;
    ObjectGuid _groupOrderCastId;
    /// The accepted or fired external order's spell (`SetExternalOrder`).
    uint32 _externalOrderSpell = 0;
    BotCastSite _castSite = BotCastSite::Other;
    BotCastSite _autoRepeatSite = BotCastSite::Other;

    /// The combat facing controller (`UpdateCombatFacing`).
    struct CombatFacing
    {
        bool Engaged = false;
        bool Focusing = false;        // the controller (not the facing hold) holds UNIT_STATE_FOCUSING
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
        uint32 HoldTicks = 0;         // ticks the facing hold owned the facing
        uint32 FrontStrikeTicks = 0;  // ticks a channel striking ahead of the bot held the target in front
        uint32 Targets = 0;           // target changes
    };
    CombatFacing _combatFacing;

    /// A move heading more than 90 degrees off the victim while the bot swings at it in
    /// melee reach (or holds a facing cast on it): the path is the move's own, the bot faces the
    /// victim bearing +/- `BOT_SIDE_FACING_DEG`, turned toward the move, so the move runs sideways
    /// to its facing and the victim stays inside the swing arc. One `melee_side_facing` line each.
    struct SideFacing
    {
        bool Active = false;
        char const* Reason = "other";  // chase / tank_step / other: the mover
        char const* For = "swing";     // swing / cast: what needs the victim in front
        bool Behind = false;           // the chase was the melee-behind one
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
    /// The facing of a party's tank that moves with several attackers in melee reach: as sideways to its path as a strafe allows, toward the side that
    /// has the most of them in front, where it dodges and parries. False without such a pack.
    bool PackWalkFacing(float& facing) const;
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
    /// A `Combat.spacing.posture chase_floor_split` row (once per held cast) when the chase floor's 2D and 3D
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
    /// `ResolveEngageStandOff`'s last answer and the (level,
    /// specialization, posture) it was computed for; 0 = nothing computed yet.
    uint64 _engageStandOffKey = 0;
    float _engageStandOff = 0.0f;
    uint32 _engageStandOffSpell = 0;
    float _engageStandOffSpellRange = 0.0f;
    /// The hazard the combat avoidance is currently walking out
    /// of (empty when none), and the point it last ordered - kept so a bot that
    /// stays in the effect does not re-issue the same path every tick. The
    /// hazard's own source is recorded so a *different* hazard makes the bot
    /// log (and re-decide) even while the previous one is still up.
    ObjectGuid _hazardSource;
    uint32 _hazardSpot = 0;         // with _hazardSource: the point of a cast_spots hazard (0 for any other)
    /// The hazard sources the refusal line has already named for
    /// this bot (refused on the previous tick), so a bot that refuses the same
    /// mechanic on every tick logs the refusal once per streak instead of on every tick.
    // keyed by (source, spot)
    std::set<std::pair<ObjectGuid, uint32>> _hazardRefusedLogged;   // bot-state: owner BotAI
    /// The ground effect the last manoeuvre left, and when - it
    /// re-triggers only from inside its own radius for a moment after.
    ObjectGuid _hazardClearedSource;
    uint32 _hazardClearedSpot = 0;
    /// Escape spots the steering refused to walk to (a knee-high obstacle on the way), and when: not picked again
    /// for BOT_HAZARD_BLOCKED_SPOT_MS.
    struct BlockedEscapeSpot { float X = 0.0f; float Y = 0.0f; uint32 Ms = 0; };
    std::vector<BlockedEscapeSpot> _hazardBlockedSpots;
    uint32 _hazardClearedMs = 0;
    char const* _standGroundAnswer = nullptr;   // the stand lane's last answer on ground under the tank (`stand_ground` row)
    /// The victim hold the ordered spot was chosen under.
    float _hazardHoldLimit = 0.0f;
    float _hazardSpotClearance = 0.0f;   // the clearance the ordered escape spot was chosen with (0: COMBAT_SPOT_CLEARANCE)
    bool _hazardAvoidActive = false;
    /// The strike at a point (Hazard::Spot) the bot stands outside of until it lands (`UpdateStrikeHold`); 0: none.
    uint32 _strikeHoldSpot = 0;
    uint32 _strikeHoldUntilMs = 0;
    /// Out of a strike with no walk out: from ground with no way off it (`BotFloor`) the bot jumps down to the first of \a spots on the open floor
    /// that it reaches before the strike lands; from the open floor it jumps down a ledge toward one and walks the rest. True as it jumps.
    bool JumpOutOfStrike(BotHazard::Hazard const& strike, std::vector<BotHazard::EscapeSpot> const& spots, int32 leftMs);
    uint32 _strikeJumpMs = 0;           // as that jump began (0: none under way)
    Optional<Position> _strikeWalkOn;       // where the walk goes on after a jump down a ledge
    StuckStrike _stuckStrike;
    bool StrikeHolds() const { return _strikeHoldSpot && int32(_strikeHoldUntilMs - getMSTime()) > 0 && me->IsAlive(); }
    static constexpr uint32 MUSTER_HOLD_MS = 500;
    uint32 _musterMs = 0;               // when its order to gather for a prison last held it
    uint32 _hazardStrikeMs = 0;         // when the strike the running escape leaves lands; 0: it leaves none
    /// The bot leaves, or has left, a place a strike is due on that has not landed.
    bool EscapesStrike() const { return _hazardAvoidActive && _hazardStrikeMs && int32(_hazardStrikeMs - getMSTime()) > 0 && me->IsAlive(); }
    /// Whether it stands by, or walks to, the place its party gathers on for a prison (`BotPlacePlan::Need::Muster`), as of its last update.
    bool Musters() const { return _musterMs && getMSTimeDiff(_musterMs, getMSTime()) <= MUSTER_HOLD_MS && me->IsAlive(); }
    uint32 _hazardUrgentMs = 0;         // when the running escape became an urgent one (`IsHazardEscapeUrgent`); 0: it is not
    /// A creature's cast area in reach of the bot, kept until its cast has ended (`NoteRootAndStrikes`).
    struct SeenStrike { ObjectGuid Source; uint32 SpellId = 0; int64 LandsAtMs = 0; float X = 0.0f; float Y = 0.0f; float Radius = 0.0f; };
    std::vector<SeenStrike> _seenStrikes;
    int64 _rootHeldMs = 0;              // when the enemy root that holds the bot took it; 0: none holds it
    int64 _rootEndedMs = 0;             // when the last one ended
    uint32 _hazardStayMs = 0;                    // when it last stayed in a cast area to break a member's prison
    /// The bot may still hold a run place in `BotInstanceRegistry` (or nav state with it): `BotInstanceController::UpdateBot`
    /// keeps it; true at login so the first tick outside a run gives up whatever a previous session left.
    bool _dungeonMayHoldRunPlace = true;
    /// The liquid step-out episode (UpdateLiquidHazard).
    bool _liquidActive = false;
    uint32 _liquidStartMs = 0;
    uint32 _liquidOutMs = 0;            // when the bot was first seen out of the liquid in this episode (0: still in)
    uint32 _liquidRefusedMs = 0;        // the last refusal line (no exit), throttled
    uint32 _liquidCrossSpline = 0;      // the spline a liquid crossing was last let through on (its event)
    uint32 _liquidProbeMs = 0;          // the last out-of-water probe
    uint32 _liquidEntry = 0;
    uint32 _liquidSpell = 0;
    float _liquidX = 0.0f, _liquidY = 0.0f, _liquidZ = 0.0f;
    float _liquidStartX = 0.0f, _liquidStartY = 0.0f, _liquidStartZ = 0.0f;
    /// The breath episode (UpdateBreath).
    bool _breathActive = false;
    bool _breathSurfaced = false;       // the bot reached a point with air (not under water) in this episode
    bool _breathStraight = false;
    char const* _breathKind = "none";
    uint32 _breathStartMs = 0;
    uint32 _breathMoveMs = 0;           // the last move order of the episode
    uint32 _breathRefusedMs = 0;        // the last no_point line, throttled
    uint32 _breathHoldOffMs = 0;        // an episode that arrived still under water: the next one waits from here
    float _breathX = 0.0f, _breathY = 0.0f, _breathZ = 0.0f;
    bool _hazardHasMove = false;
    uint32 _placeWalkMs = 0;            // when the walk to an ordered place that no cast delays was last under way, getMSTime()
    uint64 _placeOrderId = 0;           // the place order last taken up: its row is written once
    // The last ground hazard the bot stepped out of (centre, radius, when): a melee damage dealer in reach whose spot
    // behind its target lies in it keeps its spot instead of walking back into it (UpdateCombatPosture).
    struct
    {
        uint32 Ms = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        bool Noted = false;
    } _lastGroundHazard;
    bool _hazardArrived = false;        // the bot stands on the spot of the open hazard episode (no move under way)
    ObjectGuid _hazardCastKey;          // the cast the hazard escape last decided to let finish
    BotHazard::EscapeKind _hazardKind = { };    // `Refused`; how the ordered spot was chosen
    float _hazardMoveX = 0.0f;
    uint32 _hazardAgainMs = 0;          // the escape's walk was last issued again after another mover took its place
    float _hazardMoveY = 0.0f;
    float _hazardMoveZ = 0.0f;          // the ordered spot's own floor
    float _hazardMoveYd = 0.0f;         // the walk to it as it was chosen
    bool _hazardMoveRooted = false;     // the spot was ordered while a root held the bot
    /// The carried-area episode (one per aura cast): its spot, and whether the bot is still walking to it.
    ObjectGuid _carriedAuraCast;
    uint32 _carriedSpellId = 0;
    uint32 _carriedAreaSpellId = 0;
    bool _carriedActive = false;
    bool _carriedHasSpot = false;
    bool _carriedMoving = false;
    bool _carriedRefusedLogged = false;
    bool _carriedWaits = false;         // the bearer fights on until its walk to the spot is due
    bool _carriedDue = false;           // the walk to the spot has become due once: it is not put off again for this aura
    bool _carriedNarrow = false;
    bool _carriedLeastBad = false;      // the spot is a boss encounter's least-bad drop
    uint64 _carriedWaitOrderId = 0;     // the order whose wait for a cast in progress was logged
    uint64 _carriedMoveOrderId = 0;     // the order whose first step was logged
    uint64 _carriedOrderId = 0;         // the controller's spread or stack order the spot is from (0: the bot's own)
    uint32 _stackMoveMs = 0;            // UpdateEncounterStack's last walk order
    /// The charge-block episode (one per charger the plan gives this bot).
    struct ReachSeen
    {
        uint32 LastMs = 0;
        uint32 CastId = 0;
    };
    // bot-state: owner BotAI
    std::unordered_map<ObjectGuid, ReachSeen> _reachSeen;   // the reach_seen lines
    ObjectGuid _bossSampleVictim;                           // boss_stand_sample lines
    uint32 _bossSampleStartMs = 0;
    uint32 _bossSampleStage = 0;
    uint32 _arenaSampleMs = 0;                              // arena_sample lines
    ObjectGuid _hazardLeastBadSource;                       // the least_bad line's last pick
    float _hazardLeastBadX = 0.0f;
    float _hazardLeastBadY = 0.0f;
    uint32 _hazardLeastBadMs = 0;
    bool _blockWaiting = false;                             // at a charge plan's wait or clear spot (block_wait, block_clear)
    float _blockWaitX = 0.0f;
    float _blockWaitY = 0.0f;
    ObjectGuid _blockRunner;
    uint32 _blockEntry = 0;
    uint32 _blockTargetEntry = 0;
    uint32 _blockAuraId = 0;
    uint32 _blockAssignments = 0;
    bool _blockActive = false;
    bool _blockMoving = false;
    bool _blockHolds = false;                               // on its charge plan spot this tick
    bool _blockHasMove = false;
    float _blockMoveX = 0.0f;
    float _blockMoveY = 0.0f;        // the spot was chosen with the members kept out of the area's radius only
    float _carriedX = 0.0f;
    float _carriedY = 0.0f;
    float _carriedZ = 0.0f;          // the height the spot was chosen at
    /// Start of the current death/ghost recovery, 0 when alive.
    uint32 _corpseRecoveryStartMs = 0;
    /// The graveyard, or the point away from its killers, the dead bot is teleported to; the revive waits for the landing.
    Optional<WorldLocation> _reviveAt;
    float _reviveAtYd = 0.0f;
    char const* _reviveHow = "graveyard";

    /// The Combat events' book. `TrackCombat` runs once per update and writes
    /// `Combat.rotation.engage` / `fight_end` and `Combat.death.died` / `revived`.
    struct EvVictim
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        bool Dead = false;
        uint32 LastMs = 0;      // when it was last the bot's victim or attacker
    };
    void TrackCombat(uint32 now);
    /// Stamps the bot's own engage (EngageTarget / ChaseForEngage): the engage row reads it as started_by=bot.
    static void NoteBotEngage(Player* bot, Unit* target);
public:
    /// True while the bot's party assist holds a living target: that target is the bot's victim for the tick.
    static bool PartyAssistHoldsTarget(Player* bot);
    /// True while `bot` leaves `guid` alone as a creature it could neither see nor walk to and that never
    /// engaged (`DropUnreachableUnengaged`): the assist, the pull's re-open and the pull pick pass it over. It lapses
    /// once the creature engages or moves `BOT_UNREACHABLE_MOVED_YD` from where it was dropped (a patrol walking in).
    static bool HoldsUnreachable(Player* bot, ObjectGuid const& guid);
private:
    uint32 _evBotEngageMs = 0;
    ObjectGuid _evLethalGuid;
    ObjectGuid _evBotEngageGuid;
    void WriteRevived(char const* how, float offsetYd, uint32 now, WorldLocation const* at = nullptr);
    void EndStepAsideStint(uint32 now);
    bool _evInCombat = false;
    bool _evEngageOpen = false;
    char const* _evEngageBy = "attacked";
    /// Whether the bot had a talent change still to apply when this fight began (`BotTalentMgr::HasPendingChange`).
    bool _evTalentPending = false;
    /// When the bot began holding out of combat for a talent change to apply (0 = not holding), and whether that hold
    /// ran past its bound and let the bot go on.
    uint32 _talentHoldSinceMs = 0;
    bool _talentHoldReleased = false;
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
        std::string Ready;               // the defensives, read before the death takes the auras that bar one
    };
    EvKill _evKill;
    EvKill _evSpiritKill;                // the hit Spirit of Redemption absorbed; kept while the aura lasts
    float _evSpiritHp = 100.0f;          // bot HP percent before that hit
    uint32 _evSpiritMs = 0;              // getMSTime() of that hit
    bool _evSpiritWritten = false;       // the death row of that hit is out
    void FillKill(EvKill& k, Player* bot, Unit* attacker);
    uint32 _evEnvType = 0;
    uint32 _evEnvMs = 0;                 // getMSTime() of the last environmental damage tick, 0 = none
    bool _evStarted = false;             // TrackCombat has run once (a first update on a dead bot is not a death)
    uint32 _evOffsetTried = 0;           // ReviveAwayFromCamp's counters, written on the next revived row
    uint32 _evOffsetNotClear = 0;
    uint32 _evOffsetNoFloor = 0;
    uint32 _evOffsetNoWalk = 0;
    ObjectGuid _stintOther;
    uint32 _stintOtherEntry = 0;
    uint32 _stintSinceMs = 0;
    uint32 _stintCount = 0;
    float _stintApart = 0.0f;
    uint32 _stepAsideRefusedMs = 0;      // the last Combat.spacing.step_aside "refused" row (one per 10 s)
    /// The dungeon death rule's own clock: when this death was
    /// first seen and how long the policy decided to hold the corpse for.
    uint32 _dungeonDeathSinceMs = 0;
    uint32 _dungeonDeathHoldMs = 0;
    /// Wipe short-circuit: when the run this corpse is in was
    /// seen wiping (0 = it has not), and how long the release holds from there.
    /// It is re-read every tick - a corpse a reachable carrier had already bought
    /// a wait for must not sit out that wait once the party is wiping, because the
    /// wipe's own cascade is going to the entrance anyway.
    uint32 _dungeonDeathWipeMs = 0;
    ObjectGuid _dungeonDeathRezCastLogged;   // the caster the RezCasting hold line last named
    bool _dungeonDeathEncounterLogged = false;   // the EncounterInProgress hold row is written for this death
    /// The non-combat layers' cadence (`Bot.AI.SlowLayerIntervalMs`): `UpdateAI` runs the combat layers every tick
    /// and the rest when `AdvanceSlowLayers` says the bot's interval is due. The phase is set from the guid at the
    /// first tick, so the bots of one map do not all run their slow layers on the same tick.
    bool AdvanceSlowLayers(uint32 diff);
    bool _slowLayerPhased = false;
    uint32 _slowLayerElapsedMs = 0;
    /// The diff summed since a layer last ran: a layer that skips ticks gets the time of all of them.
    struct LayerClock
    {
        uint32 PendingMs = 0;
        void Add(uint32 diff) { PendingMs += diff; }
        uint32 Take() { uint32 const ms = PendingMs; PendingMs = 0; return ms; }
    };
    LayerClock _specLayerClock;
    LayerClock _gearLayerClock;
    LayerClock _questLayerClock;
    LayerClock _dungeonExitLayerClock;
    LayerClock _archaeologyLayerClock;
    /// When the quest controller's next action is due (its own throttle, reported by `BotQuestMgr::UpdateBot`;
    /// 0: none pending), so the quest layer between slow ticks still acts on the controller's cadence.
    uint32 _questNextActionMs = 0;
    BotTurn _turn;                  // the bot's last whole update in a dungeon
    uint32 _turnSkippedMs = 0;      // the time of the updates left out since
    uint32 _turnGcdSpell = 0;       // the last spell the bot began: its global cooldown is the bot's
    /// Whether this map update leaves the bot's layers out: the map updates more often than Bot.AI.IntervalMs, and since the last
    /// whole update no enemy began or landed a cast, no member was struck low, and the bot's cast, global cooldown and rotation
    /// wait did not end.
    bool WaitsForTurn(uint32 diff);
    /// The same for the Prey goal's controller.
    uint32 _preyNextActionMs = 0;
    uint32 _preyQuestCredit = 0;                // questing: the kill credit a Prey hunt is played for, 0 = none
    /// The goal reads (`GetBotGoal`, `ConsumeGoalChange`, `HoldsRouteInInstance`, the assist keys), refreshed on a
    /// slow tick and on any map or instance change.
    struct GoalReads
    {
        bool Valid = false;
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        uint8 Goal = 0;
        bool InInstance = false;
        bool OpenWorldAssist = false;
        bool QuestingAssist = false;
    };
    GoalReads _goalReads;
    /// A fight or a mechanic under way: the bot is in combat, holds a live movement claim or runs a party assist.
    /// The conditional layers run every tick while this holds.
    bool EngagedThisTick(uint32 now) const;
    /// Next scheduled equipment repair check.
    uint32 _nextRepairCheckMs = 0;
    /// Next scheduled "sell what we do not wear" sweep (`Bot.AutoSell.Interval`).
    uint32 _nextSurplusSweepMs = 0;
    /// Next run of the de-stack / caster-kite sweep
    /// (`UpdateSpacing`). The reference's own 2 s cadence.
    uint32 _nextSpacingSweepMs = 0;
    /// The mob a retreat line was last written for, so the caster-kite logs once per mob rather
    /// than once per sweep.
    ObjectGuid _kiteVictim;
};

#endif // TRINITYCORE_BOT_AI_H
