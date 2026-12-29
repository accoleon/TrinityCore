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

#ifndef TRINITYCORE_BOT_WAKE_GATE_H
#define TRINITYCORE_BOT_WAKE_GATE_H

#include "BotAreaReach.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <limits>
#include <vector>

namespace G3D { class Vector3; }

class Creature;
class Group;
class Player;
class SpellInfo;
class Unit;
class WorldObject;
struct BotDungeonRun;

/// Whether a walk, a pet, a first hit, a heal, a proc or an area wakes a creature: the questions the lanes, the party layer and the core ask before a
/// member or its pet moves or acts near creatures nobody has pulled.
class TC_GAME_API BotWakeGate
{
public:
    using Run = BotDungeonRun;

    /// No un-engaged hostile (alive, aggressive, not in combat, not in `run.Pack`) reaches the point
    /// with its aggro radius plus `BOT_DUNGEON_CLEAR_SPOT_MARGIN` in its line of sight. \a outNearest /
    /// \a outMargin: the creature with the smallest margin (distance minus that radius; negative = reaches).
    /// A patrol's path or a wanderer's area that reaches the point counts too. \a roamFar: looked for up to
    /// `BOT_DUNGEON_ROAM_SEARCH_YARDS` away with \a roamExtraYd more reach (the hold spot, the patrol gate); otherwise
    /// (a member's move) only a roamer now within its reach plus `BOT_DUNGEON_ROAM_NEAR_YD` of the point, a waypoint
    /// patrol only when its walk reaches the point within `BOT_DUNGEON_ROAM_NEAR_MS`, a wanderer's reach being its aggro
    /// radius plus \a extraYd plus the larger of `BOT_DUNGEON_CLEAR_SPOT_MARGIN` and its wander distance. \a exclude:
    /// creatures not counted (the patrol the gate would pull alone).
    static bool ClearOfUnengaged(Player* bot, Run const& run, float x, float y, float z, Creature*& outNearest,
        float& outMargin, float extraYd = 0.0f, bool roamFar = false, float roamExtraYd = 0.0f,
        std::vector<ObjectGuid> const* exclude = nullptr);
    /// \a bot is a member of a dungeon run on the run's map (the movement and opener gates apply).
    static bool InRunOnMap(Player const* bot);
    /// Whether \a bot, any member of a dungeon run on the run's map, may move to (\a x, \a y, \a z): no
    /// un-engaged hostile's aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN` + \a extraYd,
    /// in its line of sight) reaches the point. A refusal writes a `Group.pull.move_refused` row naming the member's
    /// role and the move's \a kind, throttled per member (\a log false: a candidate test, no row). True for a bot
    /// outside a run.
    static bool MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd = 0.0f, bool log = true);
    /// The test `MemberMoveAllowed` makes, with no row, handing back the un-engaged hostile with the smallest
    /// margin (\a outNearest, nullptr when none is near; \a outMargin its 2D distance minus its aggro radius plus
    /// `BOT_DUNGEON_CLEAR_SPOT_MARGIN`, negative = it reaches the point). True for a bot outside a run.
    static bool MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin);
    /// Whether one of the places at melee reach round \a target that a melee \a bot takes (`BotAI::MeleeGatePick`) is clear by
    /// `MemberSpotClear`: with none it stands out, and an order to strike \a target cannot be carried out.
    static bool MeleeSpotOpen(Player* bot, Unit const* target);
    /// The un-engaged encounter boss whose aggro radius (`Creature::GetAttackDistance` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`)
    /// the walk along \a points (a member's chase spline) enters, with the first point inside it, or null. Only for a member
    /// of a dungeon run on the run's map; a boss pulls the whole encounter, so its radius is kept whatever the sight. The
    /// walk's own \a target is not counted.
    static Creature* PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr);
    /// The same test for any \a mover (a bot, its pet or guardian) whose owner is a bot, without the run check.
    static Creature* WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY, float& outZ,
        float& outMargin, Unit const* target = nullptr);
    /// Whether a bot's pet or guardian \a pet in a dungeon run may attack \a target: not an encounter boss that is not
    /// fighting (the tank opens on it), and not along a walk that enters an un-engaged encounter boss's aggro radius
    /// (`AggroRadius` + `BOT_DUNGEON_CLEAR_SPOT_MARGIN`). A refusal writes a throttled `Group.pull.pet_refused` row.
    static bool PetMoveAllowed(Unit* pet, Unit* target);
    /// Whether \a creature answers the fight it is in (`BotAssistRules::AnswersFight`).
    static bool AnswersFight(Creature const* creature);
    /// \a target fights \a group: its victim is a member or a member's pet or guardian, a member or a
    /// member's pet carries threat on it, it is attacking a member, or it is in combat with a member or a member's pet
    /// (a passive add with a combat reference and no victim or threat). A summon also fights the party when its
    /// summoner, a creature other than itself, fights it by those tests (one level, no recursion).
    static bool FightsParty(Unit const* target, Group const* group);
    /// `bot_spell_strike_area`: the area strike a spell's script casts round the caster, which no effect of the spell names. Read once at boot.
    static void LoadStrikeAreas();
    /// The largest radius of \a spell's area effects that select enemies (0 when it has none) for
    /// \a caster; \a casterCentered: that area is centred on the caster rather than on its target.
    static float EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered);
    /// Whether \a spell's enemy areas all strike in the tick it is cast (instant, no projectile, area trigger, periodic trigger or script
    /// that takes their targets): `BotAreaReach::MarginYd`.
    static bool AreaStrikesAtOnce(SpellInfo const* spell);
    /// Whether one of \a spell's enemy area effects (its own or one level of trigger, as `EnemyAreaRadius`) selects
    /// \a candidate once the spell's scripts have filtered the area's targets: Dark Harvest keeps only the enemies afflicted
    /// by the caster's damaging periodic effects, so an undotted creature in its radius is never hit. True when no
    /// script filters the area.
    static bool AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate);
    /// False when \a pet is the pet (or guardian) of a bot in a dungeon run and \a spell, an area spell that
    /// selects enemies (its own or a periodic trigger's), would reach a creature `AreaOpenAllowed` refuses (kind
    /// `pet_area`), centred on the pet or on \a target. `PetAI::UpdateAI` skips the autocast for that tick and stops a
    /// channel of it; the pet's saved autocast state is never changed. True everywhere else.
    static bool PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target);
    /// \a caster (a bot member or a member's pet, guardian or totem) is about to put \a victim in combat with
    /// \a spell (`Spell::PreprocessSpellLaunch`, before `SetInCombatWith`): when \a victim is a non-critter
    /// creature neither in the pull's committed pack nor fighting the party, one throttled `Group.pull.area_hit` row
    /// (spell, area, caster, pet, target entry and spawn id) - once per creature per run.
    static void NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition);
    /// Whether \a healer keeps the heal \a spell on \a on back for the tank's first strike (`BotStandOpener::HealWaits`): the
    /// heal reaches the tank of a keystone, itself or by the healer's beacon.
    static bool HealWaitsForTank(Player* healer, Player* on, SpellInfo const* spell);
    /// Only the tank opens, for an area spell: false when \a bot is a non-tank member of a dungeon run on the
    /// run's map with its tank alive and a hostile creature that is not already fighting the party and not in the
    /// committed pack stands within \a radius (plus its combat reach and \a margin) of (\a x,
    /// \a y, \a z): the spell would open on it. A refusal writes the throttled `Group.pull.open_refused` row (\a kind,
    /// \a spellId) unless \a log is false.
    /// When \a caster is given, a creature the spell's own area target selection would drop (`AreaSelects`) or its cone cannot reach
    /// (`BotAreaReach::ConeReaches`) is not counted. \a walkYd: how far the area may move with its caster. A melee member of a party
    /// stays at its victim and by the tank while its area moves, so a creature only the walk brings into the area counts when the
    /// area round either reaches it.
    /// A member with an area spell also leaves alone, for a time, a heavy hitter on the tank that the tank has not struck.
    static bool AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log = true,
        Unit* caster = nullptr, Unit* explicitTarget = nullptr, float margin = BotAreaReach::LASTING_MARGIN_YD, float walkYd = 0.0f);
    /// The largest radius of a worn proc's strike round its target among the members of \a member's party on its map; 0 without one.
    static float WornProcYd(Player const* member);
    /// The radius in which the healing area \a healer lays on the ground also strikes enemies, 0 for none: Healing Rain with Acid Rain 378443.
    static float HealingAreaStrikeYd(Player const* healer);
    /// Whether the strikes \a bot's worn procs set off round \a target reach no creature nobody has pulled.
    static bool ProcSpares(Player* bot, Unit const* target);
    /// Whether \a bot may attack \a target with a worn proc that strikes round whatever it strikes (`bot_spell_strike_area` rows whose
    /// spell is the aura itself): false while the strike would reach a creature nobody has pulled, `BotAreaReach::PROC_HOLD_MS` at most
    /// (one that stands is let go, else the member never attacks), `BotAreaReach::PATROL_HOLD_MS` for a patrol that walks by. \a strikes: the attack deals damage. The tank is held only
    /// for an attack from afar (`BotAreaReach::HoldsTank`).
    static bool ProcOpenAllowed(Player* bot, Unit* target, bool strikes = true);
    /// Whether a patrol nobody fights walks within \a radius of the place in the next \a sec seconds (`BotPatrolOrders::ComesBy`).
    static bool PatrolComesBy(Player* bot, float x, float y, float z, float radius, float sec);
    /// Whether an area strike of \a bot, no tank, sets off no worn proc round a struck creature that a patrol nobody fights walks by: the proc
    /// strikes round every creature the area strikes, not only round the one the spell is cast at.
    static bool AreaProcsSpare(Player* bot, Unit const* centre, float radius, float lookSec);
    /// Only the tank opens: false when \a bot is a non-tank member of a dungeon run on the run's map, the
    /// run's tank is alive on that map, and \a target is a hostile creature that is not already fighting the party
    /// (`FightsParty`). A refusal writes a `Group.pull.open_refused` row naming the role and \a kind (assist, engage,
    /// rotation, pet), throttled per member. True everywhere else.
    static bool OpenAllowed(Player* bot, Unit* target, char const* kind);
};

#endif // TRINITYCORE_BOT_WAKE_GATE_H
