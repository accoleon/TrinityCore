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

#ifndef TRINITYCORE_BOT_ENCOUNTER_H
#define TRINITYCORE_BOT_ENCOUNTER_H

#include "BotTankAt.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

class Aura;
class Creature;
class Map;
class Player;
class SpellInfo;
class Unit;
class WorldObject;

/// Per-encounter rules for a bot raid or party: one policy per encounter, keyed by its DungeonEncounter and the boss
/// creature entries (an encounter of several bosses lists each). The policies are the `encounter` blocks of the guide
/// files, compiled into `bot_encounter` and its rule tables and loaded at startup (`LoadPolicies`); the tactic verbs and
/// target selectors a block names are the C++ below. The rules feed the existing party layers instead of a parallel path:
///   * priority adds: the party's marking tank puts Skull, then Cross, on the living adds of the listed entries
///     (in list order), and the assist's raid-marker step (`BotAI::PickMarkedTarget`) sends the damage there. An
///     add of the list is the party's fight while it is in combat, also when it is passive and targets nobody;
///   * shield aura: while the boss carries it, the tanks fight the marked adds too (the boss takes no damage);
///   * soak: a creature of `CasterEntry` casting `CastSpell` at a party member is answered by the `Soakers` alive
///     non-tank members nearest that member, who stand within `Radius` of it until the cast ends; an `AtCaster` rule
///     is a circle around the casting creature itself (a marker on the floor), answered by the `Soakers` alive
///     non-tank members nearest it; an `AtAreaTrigger` rule is a circle around each areatrigger the caster's
///     `CastSpell` created, answered while it lasts; `PreferLowAura` takes the soakers with the fewest stacks of
///     that aura first;
///   * intercept adds: each living creature of the listed entries is stepped on by the nearest alive member that is
///     neither a tank nor a healer and is not already sent to another one (a fragment that must not reach its boss);
///   * spread adds: while the boss carries no shield aura, the damage dealers split over the living adds of these
///     entries, the add first expected at the boss's home first (walking adds that must not reach it).
///   * tanks each boss: the controller's tank lane (`BotTankOrders`) holds one party tank on each engaged boss, taunts
///     the swaps and the taunt back, orders the tank under a tank soak's impacts into them and a still boss's tank to
///     its home while the script moves it away;
///   * stand pair: the melee spot that reaches two bosses at once (`BotPositionOrders`);
///   * tank swap: a party tank taunts a boss off another party tank that carries `Stacks` or more of `Aura`
///     while its own stacks are below half of that (each engaged boss of the encounter is looked at), never while a
///     boss casts one of `HoldCasts` or a member carries its aura (the swap waits until that cast resolves).
///   * no-go disk: a disk of `NoGoRadius` around the boss's home (a well that hurts whoever stands in it) that no
///     stand, chase, spread, soak or escape spot is inside and no walk the encounter orders crosses;
///   * stand: the boss's tank holds it `BossYd` from the disk's centre on the `Bearing` side; the melee stand round
///     it outside the disk; the ranged damage dealers and the healers stand `RangedYd` / `HealerYd` from the centre
///     on the boss's side, spread over an arc;
///   * carried aura: a member carrying `Aura` (an aura that ends in an area at the bearer) drops it at least
///     `MinYd` from the disk's centre; a dispel of it waits until the bearer is `DispelMinYd` from the centre and no
///     other member stands within `DispelClearYd` of it, or until the aura has `DispelWaitLeftMs` left; when it ends, its `BurstSpell` lands at the bearer's spot
///     `BurstDelayMs` later, and the spot is a ground hazard until then;
///   * walk out: the target of a creature's `CastSpell` (and the carrier of its aura) walks `Yards` from the other
///     members for the cast and its aura; the others do not follow. When the cast lands on the tank the boss is on, the
///     other tank taunts the boss, so it stays at its stand; without a taunt ready the target steps only a few yards out;
///   * cover: while a creature casts `CastSpell` at a covering creature (a barrier) and while the cover holds the spell's
///     aura, every member stands behind the cover, away from the caster (`BotAI::UpdateEncounterCover`);
///   * arena: the round floor the fight stays on (an island once its bridges withdraw): a walk of a member on the arena's
///     floor that would end outside the disk of `Radius` round (`X`, `Y`) ends at its rim, and a member outside it
///     walks back in;
///   * raid cooldowns: the healers' raid cooldowns (`raid_cooldown_window`) answer a boss's raid damage event
///     `FromMs` to `ToMs` after the boss completes its `CastSpell`;
///   * tactics: what the raid does to a target (slow it, root it, stun it, knock it back, grip it), each rule a verb, a
///     target selector and the roles asked for it. Each bot answers with the first ready ability of its class and spec
///     for the verb (`TacticAbilities`); a bot with none skips the rule. The executor (`BotRotationMgr::RunEncounterTactics`)
///     runs before the spec rotation.
namespace BotEncounter
{
    /// What a tactic does to its target. An ability belongs to a verb by its spell data (`SpellDoesTactic`).
    enum class Tactic : uint8
    {
        Slow,
        Root,
        Stun,
        Knockback,
        Grip,
        Max
    };

    /// The unit a tactic rule acts on.
    enum class TacticTarget : uint8
    {
        // The policy's walking spread add: the bot's victim when it is one, else the one within the ability's reach first
        // expected at the boss's home.
        WalkingAdd,
        // The walking add a grip pulls away from the boss's home (`WalkingAddGripTarget`).
        WalkingAddGrip
    };

    enum TacticRole : uint8
    {
        TACTIC_ROLE_TANK   = 0x1,
        TACTIC_ROLE_HEALER = 0x2,
        TACTIC_ROLE_MELEE  = 0x4,     // a melee damage dealer
        TACTIC_ROLE_RANGED = 0x8,     // a ranged damage dealer
        TACTIC_ROLE_DAMAGE = TACTIC_ROLE_MELEE | TACTIC_ROLE_RANGED
    };

    enum TacticCondition : uint8
    {
        TACTIC_IF_NOT_SLOWED = 0x1      // the target carries no movement slow from anyone
    };

    struct TacticRule
    {
        Tactic Verb = Tactic::Slow;
        TacticTarget Target = TacticTarget::WalkingAdd;
        uint8 Roles = TACTIC_ROLE_DAMAGE;
        uint8 Conditions = 0;
        // One bot answers the rule at most once in this many ms, so the verb spreads over the members that have it and
        // no member spends its rotation on it (0: no limit).
        uint32 BotGapMs = 0;
    };

    struct SoakRule
    {
        uint32 CasterEntry = 0;
        uint32 CastSpell = 0;
        float Radius = 0.0f;
        uint8 Soakers = 0;
        bool AtCaster = false;
        /// The circles are the areatriggers `CastSpell` of a `CasterEntry` creature created, each answered until it is gone.
        bool AtAreaTrigger = false;
        /// The soakers with the fewest stacks of this aura are taken first (0: the nearest first).
        uint32 PreferLowAura = 0;
    };

    struct TankSwapRule
    {
        uint32 Aura = 0;
        uint8 Stacks = 0;
        std::vector<uint32> HoldCasts;
        // The stacks count per boss that applied them: a swap takes only the boss whose stacks the tank carries.
        bool PerBoss = false;
        // A boss that holds its ground is taunted from inside its melee reach less this (0: from where the tank stands).
        float CloseYd = 0.0f;
    };

    /// The tank of `CasterEntry` stands in each impact of `CastSpell` the script announces for it, within `Share` of the
    /// impact's radius from its centre; between two impacts of one set (`GapMs` apart at most) it stays by the last.
    struct TankSoakRule
    {
        uint32 CasterEntry = 0;
        uint32 CastSpell = 0;
        float Share = 0.5f;
        uint32 GapMs = 2500;
    };

    /// Two bosses one melee spot reaches: the melee members (and the tanks of two bosses that hold their ground) stand
    /// where they reach both while the bosses' bodies lie within `GapYd` of each other.
    struct StandPairRule
    {
        uint32 BossA = 0;
        uint32 BossB = 0;
        float GapYd = 0.0f;
    };

    struct StandRule
    {
        float BossYd = 0.0f;
        float Bearing = 0.0f;
        float RangedYd = 0.0f;
        float HealerYd = 0.0f;
        float RangedArc = 0.0f;     // half arc, radians
        float HealerArc = 0.0f;
    };

    struct CarriedRule
    {
        uint32 Aura = 0;
        float MinYd = 0.0f;
        float DispelMinYd = 0.0f;
        float DispelClearYd = 0.0f;
        // The burst the aura's end leaves at the bearer's spot and the time it takes to land: a ground hazard there
        // from the aura's end until it lands (0: none).
        uint32 BurstSpell = 0;
        uint32 BurstDelayMs = 0;
        // The dispel stops waiting once the aura has this much left.
        uint32 DispelWaitLeftMs = 0;
    };

    struct WalkOutRule
    {
        uint32 CasterEntry = 0;
        uint32 CastSpell = 0;
        float Yards = 0.0f;
    };

    struct ArenaRule
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;    // 0: none
        uint32 HarmSpell = 0;   // the periodic damage every player outside it takes from the pull on (`bot_encounter_arena_harm`; 0: it hurts nobody)
    };

    /// While a creature of `CasterEntry` casts `CastSpell` at a creature of `CoverEntry`, and while that creature holds
    /// the spell's aura, every member of the party stands behind the covering creature on the side away from the caster:
    /// the tank on that line `TankYd` behind it, the other members `StandYd` behind it on an arc of `HalfArc` each side
    /// of the line (`CoverSpot`).
    struct CoverRule
    {
        uint32 CoverEntry = 0;
        uint32 CasterEntry = 0;
        uint32 CastSpell = 0;
        float StandYd = 0.0f;       // past the cover, away from the caster; negative: before it
        float TankYd = 0.0f;        // the same for the tanks
        float HalfArc = 0.0f;       // radians
    };

    struct RaidCooldownRule
    {
        uint32 CastSpell = 0;
        uint32 FromMs = 0;
        uint32 ToMs = 0;
    };

    struct Policy
    {
        uint32 MapId = 0;
        uint32 DungeonEncounterId = 0;
        std::vector<uint32> BossEntries;
        std::vector<uint32> PriorityAdds;
        uint32 BossShieldAura = 0;
        std::vector<SoakRule> Soaks;
        TankSwapRule TankSwap;
        /// The controller's tank lane runs the encounter's tanks: one party tank holds each engaged boss, the swaps and
        /// the taunt back are its taunt orders, and the tank soaks and still-boss homes below are its orders.
        bool TankEachBoss = false;
        std::vector<TankSoakRule> TankSoaks;
        /// Bosses whose script moves them away from their home and back: their tank waits within reach of the home.
        std::vector<uint32> StillHomes;
        /// Where the tank holds a boss (`tank_at`), in the guide's order.
        std::vector<BotTankAt::Rule> TankAts;
        StandPairRule StandPair;
        std::vector<uint32> InterceptAdds;
        std::vector<uint32> SpreadAdds;
        float NoGoRadius = 0.0f;
        StandRule Stand;
        CarriedRule Carried;
        ArenaRule Arena;
        std::vector<WalkOutRule> WalkOuts;
        std::vector<CoverRule> Covers;
        std::vector<RaidCooldownRule> RaidCooldowns;
        std::vector<TacticRule> Tactics;
    };

    /// Every loaded policy, in load order (`ActivePolicy` answers the first whose boss is engaged).
    std::vector<Policy> const& Policies();
    /// Read the encounter policies of the guides (`bot_encounter` and its rule tables) and publish them; the count loaded.
    uint32 LoadPolicies(bool reload = false);
    /// The policy as text, one line per rule, every field and float at full precision (`.bots encounter dump`).
    std::vector<std::string> DumpPolicy(Policy const& policy);

    /// The no-go disk of the encounter engaged near `bot`: its centre (the boss's home) and radius. False when none.
    struct NoGo
    {
        Policy const* Rule = nullptr;
        Creature* Boss = nullptr;
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };
    bool ActiveNoGo(Player const* bot, NoGo& noGo);
    /// Whether (x, y) is inside the disk grown by `clearance`.
    bool InsideNoGo(NoGo const& noGo, float x, float y, float clearance);
    /// A walk from (fromX, fromY) to (toX, toY) whose straight line crosses the disk grown by `clearance` goes round
    /// it: true and the next waypoint on the disk's rim, on the shorter side. False when the line stays outside.
    bool NoGoDetour(NoGo const& noGo, float clearance, float fromX, float fromY, float toX, float toY, float& wx, float& wy);
    /// The arena of the encounter engaged near `bot` while the bot stands on its floor (within the boss's height and
    /// near the disk): the policy, or nullptr.
    Policy const* ActiveArena(Player const* bot);
    /// The floor of \a boss, engaged or not, when its fight hurts every player outside it, else null.
    ArenaRule const* HurtingArena(Creature const* boss);
    /// The same round a disk of `radius` at (cx, cy).
    bool CircleDetour(float cx, float cy, float radius, float fromX, float fromY, float toX, float toY, float& wx, float& wy);
    /// A walk of `bot` that would end outside the engaged arena ends at its rim on the walk's bearing from the arena's
    /// centre. A walk of `bot` to (x, y, z) that crosses the no-go disk of its engaged encounter is rewritten to the next waypoint
    /// round it, a walk from outside to a point inside it stops at the rim, and a walk that starts inside the disk grown
    /// by the bot's clearance and would go deeper leaves by the nearest rim point. A walk that crosses a ground hazard
    /// of the fight goes round it, and one that ends inside it stops at its edge on the bot's side. True when rewritten.
    /// \a placeYd: how far from the arena's centre the place lies the bot is ordered to, the walk's bound there past the rim (`KeepOnFloor`).
    bool DetourFor(Player* bot, float& x, float& y, float& z, bool hazards = true, float placeYd = 0.0f);
    /// Moves (\a x, \a y) onto the floor round (\a centreX, \a centreY) on its own bearing when it lies past \a radius and past \a placeYd.
    /// The floor is wider than its circle on some sides, and a circle to soak lies on it: its soaker walks as far out as that. True when moved.
    inline bool KeepOnFloor(float centreX, float centreY, float radius, float placeYd, float& x, float& y)
    {
        float const dx = x - centreX;
        float const dy = y - centreY;
        float const yd = std::hypot(dx, dy);
        float const limit = std::max(radius, placeYd);
        if (yd <= limit)
            return false;
        x = centreX + dx / yd * limit;
        y = centreY + dy / yd * limit;
        return true;
    }
    /// Whether the straight way from `bot` to (x, y) enters an announced line or cone the bot does not stand in.
    bool WalkEntersFrontShape(Player* bot, float x, float y);
    /// Whether the last walk of `bot` waits where it stands for an announced line or cone it has no way round (a detour
    /// of the last 600 ms).
    bool FrontShapeHeld(Player const* bot);
    /// Whether `target` stands inside the engaged no-go disk where `bot` cannot hit it in melee from outside the disk
    /// (too deep in it, or on another floor: the well's pit). The encounter's bosses never count (the tank's stand
    /// takes them out of the disk).
    bool MeleeUnreachableInNoGo(Player const* bot, Unit const* target);
    /// Whether `auraId` is a policy's carried aura with a burst.
    bool IsCarriedAura(uint32 auraId);
    /// Whether `spellId` is the cast of a policy's raid cooldown rule (`bot_encounter_raid_cooldown`).
    bool IsRaidCooldownCast(uint32 spellId);
    /// The policy's carried aura expired or was dispelled on a living `bearer` (`Unit::_UnapplyAura`): its burst spot is a
    /// ground hazard until the burst lands.
    void NoteCarriedEnd(Player* bearer, uint32 auraId);
    /// Whether a dispel of `auraId` on `unit` waits (the policy's carried aura while the bearer is too near the disk
    /// or another member).
    bool DispelHeld(Unit const* unit, uint32 auraId);

    /// Whether `creature` casting `spellId` is a walk-out cast of `policy`.
    bool IsWalkOutCast(Policy const& policy, uint32 creatureEntry, uint32 spellId);
    /// Whether an engaged boss of the policy active near `bot` completed one of its raid cooldown casts within that
    /// rule's window.
    /// Also true from \a leadMs before the window of a cast in progress opens.
    bool RaidCooldownWindow(Player const* bot, uint32 leadMs = 0);
    /// One open raid cooldown window: the boss, its cast and when (GameTime ms), and the window it opens.
    struct OpenRaidCooldown
    {
        ObjectGuid Boss;
        uint32 CastSpell = 0;
        uint32 CastMs = 0;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
    };
    /// Every window `RaidCooldownWindow` answers true for, open now.
    std::vector<OpenRaidCooldown> RaidCooldownWindows(Player const* bot);

    /// The policy whose boss is engaged (alive and in combat) near `bot` on its map, and the nearest such boss;
    /// nullptr when none.
    Policy const* ActivePolicy(Player const* bot, Creature** bossOut = nullptr);
    /// A creature entered or left \a map or changed its entry: the boss creatures found there are searched again.
    void NoteCreaturesChanged(Map const* map);
    /// A number that differs once a creature entered or left \a map or changed its entry.
    uint32 CreatureChangesOn(Map const* map);
    /// Every engaged boss of `policy` near `bot`.
    std::vector<Creature*> EngagedBosses(Player const* bot, Policy const& policy);
    /// The rank of `entry` in a policy's priority adds on `mapId` (0 = first), -1 when it is no priority add.
    int PriorityRank(uint32 mapId, uint32 entry);
    /// Whether `unit` is a priority add of a policy of its map and is in combat (the party's fight while it lives).
    bool IsPriorityAddInCombat(Unit const* unit);
    /// Whether `unit` is an encounter's walking add (a spread add of a policy of its map), alive and on the move.
    bool IsWalkingSpreadAdd(Unit const* unit);
    /// Whether a spread add of an encounter that has an arena stands on the arena's floor (inside its disc); true for
    /// every other unit. A walking add outside the disc (a Restless Amani on a ledge round the Soulcoil Well) is not
    /// the party's fight yet: nobody leaves the boss or the floor for it.
    bool OnArenaFloor(Unit const* unit);
    /// How far from an arena's centre a member fighting a priority add may stand, all in yards. An add inside the rim: as far as
    /// its spot round the add lies, a few yards past the rim. An add up to AddPastRimMaxYd past the rim (a floor wider than its
    /// circle on one side): the add's near side, since the floor holds the way from the centre to the add. Else the rim.
    inline constexpr float AddPastRimMaxYd = 10.0f;
    inline float AddArenaLimit(float radius, float addYd, float addReach, float ownReach)
    {
        constexpr float SlackYd = 2.0f;
        constexpr float PastRimYd = 6.0f;
        if (addYd <= radius)
            return std::min(std::max(radius, addYd + addReach + ownReach + SlackYd), radius + PastRimYd);
        return addYd <= radius + AddPastRimMaxYd ? std::max(radius, addYd - addReach) : radius;
    }
    /// Whether a leg from `fromYd` to `toYd` off the arena's centre ends inside `limitYd`, or at least nearer the centre than it began.
    inline bool LegStaysInArena(float limitYd, float fromYd, float toYd) { return toYd <= limitYd || toYd < fromYd; }
    /// Whether an add \a addYd from an arena's centre is fought from the centre's side: it stands past the rim, or so near it that a member
    /// behind it (both reaches off it) would. An add farther out than AddPastRimMaxYd is not followed.
    inline bool FoughtFromInside(float radius, float addYd, float reachesYd) { return addYd + reachesYd > radius && addYd <= radius + AddPastRimMaxYd; }
    /// Whether `unit` is a priority add at or past the rim of `bot`'s arena (`FoughtFromInside`); `inward` is the
    /// bearing from it to the arena's centre.
    bool PriorityAddPastRim(Player const* bot, Unit const* unit, float& inward);

    /// The walking add of the encounter engaged near `bot` (its barrier up, still walking) that a grip (30 yd) pulls at
    /// least 5 yd further from the boss's home: the one nearest the home among those arriving within 8 s. None while a
    /// ranged or healer member stands within 10 yd of the bot (the grip lands the add at the bot).
    Unit* WalkingAddGripTarget(Player* bot);

    /// Whether a knockback `bot` casts pushes `unit` out, away from the boss's home (`bot` stands nearer the home than
    /// the unit, on its way in): a knockback never pushes a walking add toward the home.
    bool KnockbackPushesOut(Player const* bot, Unit const* unit, Creature const* boss);

    /// The verb's name in the `tactic` field of a cast event.
    char const* TacticName(Tactic verb);
    /// The selector's name.
    char const* TacticTargetName(TacticTarget target);
    /// The bot's role bit (`TacticRole`).
    uint8 TacticRoleOf(Player* bot);
    /// The spells `bot`'s class and spec answer `verb` with, in the order they are tried (the bot may not know them).
    std::vector<uint32> TacticAbilities(Player const* bot, Tactic verb);
    /// The unit `bot` acts on for `rule` with an ability that reaches `reachYd` (from the bot to the unit's edge), one
    /// that still needs the verb and no member has just been answered on; nullptr when none.
    Unit* TacticTargetFor(Player* bot, Policy const& policy, Creature* boss, TacticRule const& rule, float reachYd);
    /// Record that `bot` cast `verb` at `target`: no member answers the verb on it again until the claim expires.
    void ClaimTactic(Player const* bot, Unit const* target, Tactic verb);
    /// Whether `bot` cast `verb` within the last `gapMs`.
    bool TacticGapHeld(Player const* bot, Tactic verb, uint32 gapMs);
    /// Whether the tactic kit of `bot` for the engaged `boss` is still to be logged (true once per bot and boss).
    bool TacticKitDue(Player const* bot, Creature const* boss);
    /// The unit the tactic step is casting at (the `tactic_target` gate); nullptr outside it.
    Unit* TacticTargetOf(Player const* bot);
    void SetTacticTarget(Player const* bot, Unit const* target);

    /// Whether `unit` is a creature whose entry is a spread add of a policy of its map (walking or not).
    bool IsSpreadAddEntry(Unit const* unit);
    /// Why a spec rotation's cast of `info` at `target` is not made on a map with an instance controller: the spell
    /// stuns or roots (by its spell data or the hold its script applies), `target` is a spread add, and a stun or root
    /// already holds it past the cast ("held", `leftMs` the hold's time left) or another bot holds an open stun or root
    /// tactic order on it ("ordered"). nullptr: no reason (no controller, another spell or unit, the tactic step's own
    /// cast).
    char const* RotationHoldRefusal(Player const* bot, Unit const* target, SpellInfo const* info, uint32& leftMs);
    /// The stun or root aura the script of `spell` casts (Storm Bolt's 132169, Intimidation's 24394), or 0.
    uint32 ScriptedHoldAura(uint32 spell);
    /// A stun, root or slow aura of a player (or a player's pet) applied to or removed from a spread add: one
    /// `Combat.encounter.control` row (`what` apply / remove).
    void NoteControlAura(Unit* target, Aura const* aura, bool applied, uint8 removeMode);
    /// A player's (or a player's pet's) spell that stuns, roots, slows, knocks back or grips, resolved on a spread
    /// add: one `Combat.encounter.control` row (`what` hit, or miss with the core's result).
    void NoteControlHit(WorldObject const* caster, Unit* target, SpellInfo const* info, uint8 miss);
}

#endif
