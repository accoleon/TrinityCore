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

#ifndef TRINITYCORE_BOT_TARGET_PLANNER_H
#define TRINITYCORE_BOT_TARGET_PLANNER_H

#include "BotOrderBoard.h"
#include "BotStrikeOrder.h"
#include "BotTurn.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/// The target lane of the instance's order board (`BotOrder::Board`): which enemy each damage dealer of a run party
/// damages during an encounter.
///
/// Per party and plan, from the engaged encounter's units (`bot_encounter_unit`):
///   * the focus is the first living priority add that is not a walking add (the lowest `idx`, then the one summoned
///     first: they die one at a time), else the boss; a unit that takes no damage now (the boss under its shield aura)
///     is never the focus;
///   * each walking add (`spread`) is a split: in order of its arrival at the boss's home, it is given the dealers whose
///     damage rate together kills it before it arrives (its health over the time left, times a margin; at least one
///     dealer, at most `MaxPerAdd`). Dealers already on it are kept first, then ranged dealers that reach it from where
///     they stand, nearest first, then the nearest others. While the focus is a priority add (the unit whose death ends
///     the phase and stops the adds that rise while it lives), a walking add gets at most `MaxPerAddWhileFocusAdd`;
///   * a priority add standing away from the bosses (more than `MeleeAddGapYd` between its body and every damageable boss's
///     body) while a boss takes damage and the adds are no shield of it is the focus of the ranged dealers only: the melee
///     dealers stay on the bosses, split as below. With no living ranged dealer that reaches it, it is every dealer's focus;
///   * every other dealer stays on the focus; while the focus is a boss and other bosses of the encounter stand within
///     `BossSplitGapYd` of it (their bodies, so one melee spot and one area spell reach them all), the dealers are split
///     between those bosses by damage rate in proportion to each boss's health left, so they die together and every
///     area spell lands on all of them. A dealer keeps its boss while its boss's rate stays within `BossSplitTolerance`
///     of its share; the healers take the one with the most health left;
///   * a creature carried into the boss's pull (`Carried`, a guide's `route ... into BOSS`) dies to the cleave of the dealers that
///     strike the boss: at +21 to +25 the dealers name the boss in nearly every cast but their interrupts, and the pack dies in the
///     order of its health. A dealer that does not reach the boss strikes the first carried creature it reaches (the guide's
///     `carry_kill` order), every dealer does while no boss takes damage and no priority add lives. A carried caster that
///     stands more than `CarriedGuardGapYd` from the bosses, out of that cleave, is a guard caster while no priority add lives;
///   * a unit that takes no damage now has a hold order for the dealers with no other target.
/// A trash fight (`Party::Trash`, no encounter engaged) has only the guide's kill-first creatures that fight the party, as
/// priority adds: the tank strikes one only from its place and while it tanks nothing else, the healers keep healing.
/// A kill-first creature (`Enemy::KillFirst`), on trash or in an encounter, has every dealer that reaches it from its appearance until it is dead, wherever it
/// stands: the first of the guide's list, of alike ones the nearest, before the priority enemy, the guards, the escorts, the walking adds and the bosses. A dealer that
/// reaches a summoner of such creatures is neither a guard nor a kicker of a caster that stands off.
/// Beside a priority enemy at most `MaxGuardShare` of the dealers are guards. And
/// the casters whose casts heal or crowd-control (`Guard`): each is given the nearest melee dealer with an interrupt (the one
/// on it keeps it; a guard with a `Handler` goes only to that member), before the walking adds and the focus. One that stands off
/// from the tank (`Enemy::Escorts`) is given that many kickers, melee or ranged, before the other guards and out of their count: those whose way
/// costs the stack the least area damage, and none when the fight left is shorter than the caster's place in the stack is worth.
/// A dealer with marks of its own on a creature (`BotTargetMarks`) stays on it instead of the stand's priority enemy while that one is no more urgent and stands in the
/// same cleave, and is the last of alike dealers to be sent to a caster or to end a creature.
/// A dealer holds at most one open order. It acknowledges on its next tick (`Accepted`, or `Refused` with the reason the
/// executor found: dead, stunned, out of range, the target dead); a dealer that refused a target is not ordered to it again
/// for `RetryHoldMs`, and its slot on an add goes to the next candidate as a reassignment. On trash a dealer whose place is taken
/// (`Dealer::Held`) is ordered only to what it strikes from there, and an order that brought no damage in the time its walk and
/// `NoHitMs` take, while the dealer's damage went elsewhere, ends as refused{no_outcome} for `NoHitHoldMs`. The order's outcome is the
/// damage its bot dealt to the target while it held it: `Fired` at the first damage, `Landed` when it closes with damage,
/// `Missed` when it closes with none.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker
/// (`BotTargetOrders::Plan`), the executor (`BotAI::RunTargetOrder`) acknowledges and reports its damage, and
/// `ResolvePartyAssistTarget` damages the accepted order's target. Times are `getMSTime()` milliseconds.
namespace BotTargetPlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::TargetRole;

    enum class UnitKind : uint8 { Boss, Priority, Walking, Guard, Carried };

    /// A member's role for the target lane: dealers take the focus and the add split; a healer's damage goes only on the
    /// focus; a tank takes the focus only while the focus is a priority add and it tanks no other enemy.
    enum class MemberRole : uint8 { Dealer, Healer, Tank };

    /// One enemy of the engaged encounter.
    struct Enemy
    {
        ObjectGuid Guid;
        uint32 Entry = 0;
        std::string Name;
        UnitKind Kind = UnitKind::Boss;
        int32 Rank = 0;                 // the priority add's `idx`, the carried creature's place in the kill order (the boss: 0)
        uint64 SpawnOrder = 0;          // its guid counter: the one summoned first is lower
        uint64 Health = 0;
        uint64 MaxHealth = 0;
        bool NoDamage = false;          // it takes no damage now (the boss under the encounter's shield aura)
        float EtaSec = 0.0f;            // Walking: seconds before it reaches the boss's home (0: there, or not moving)
        float X = 0.0f;
        float Y = 0.0f;
        float CombatReach = 0.0f;
        bool KillFirst = false;         // Priority: the guide has it killed first, or a shield on it strikes the party: every dealer strikes it until it is dead
        int32 Among = 0;                // its place among the kill-first creatures of its rank (`PrisonRank`)
        bool Prison = false;            // it holds a member until it is dead
        MemberRole Holds = MemberRole::Dealer;  // Prison: the role of that member
        float DueSec = 0.0f;            // Prison: broken within this time its member still leaves its jailer's next strike (0: none comes, or not known)
        float AreaPerSec = 0.0f;        // Prison: the health it loses a second with no strike aimed at it (0: the area damage of the party does not reach it, or its member cannot wait)
        float FreeInSec = 0.0f;         // Prison: the party's area damage may take this long
        float OwnPerSec = -1.0f;        // the health this one loses a second, the dealers on it included (Carried; negative: not measured yet)
        float WatchedSec = 0.0f;        // how long that has been measured
        uint64 Shield = 0;              // Carried, HurtsParty: what its shields still absorb, lost before its health
        bool HurtsParty = false;        // Carried: a cast it repeats damages the whole party
        bool GuardCaster = false;       // Carried: it stands and has casts that heal or crowd-control; Guard: it has such casts
        uint32 Cleave = 0;              // Guard: how many of the enemies fighting the party a dealer striking it reaches with its area damage
        uint8 Escorts = 0;              // Guard: it stands off from the tank, and this many kickers bring it in (`BotCasterEscort`)
        bool Comes = false;             // Guard: it walks to the tank, so it casts nothing and the pack has it soon
        ObjectGuid Handler;             // Guard: the only member given it (a stand's tagger for a caster outside the
                                        // stand's pack); empty: the nearest melee member with an interrupt
    };

    /// The rank of an enemy that only a member's strike order names (`Dealer::Strikes`): after every other priority creature.
    constexpr int32 STRIKE_ORDER_RANK = 10000;

    /// The place of the prison round a member among the prisons (`Enemy::Among`), \a shared the one of a dealer: the tank's before every
    /// other, since a held tank avoids no hit of the pack, then the healer's, which it cannot break itself; whatever the jailer
    /// casts next lands on the members still held. A member that stands in the area of a creature's cast under way (\a inStrike) comes
    /// before every member that does not, then one in the area of its jailer's next strike (\a coming). The tank in either is before them all: it
    /// avoids nothing in its prison, and the party does not outlive it. A member whose armor, defensives and health take the strike (\a outlives) is ranked
    /// as if none came: the strike kills the others, and what breaks its prison first is missing at theirs. Of the members in a strike the one whose prison has the least
    /// health left (\a leftPct) goes first: as many as possible are out before it lands. The healer's counts as `HEALER_STEPS` tenths nearer to broken: few
    /// healers have a cast of their own that ends it, and the others live on its heals. After them comes a member the instance's hazard finds outside a shelter
    /// (\a exposed), which has the walk there still before it.
    constexpr int32 STRIKE_PRISON_RANK = -3000;
    constexpr int32 COMING_PRISON_RANK = -1500;
    constexpr int32 EXPOSED_PRISON_RANK = -500;
    constexpr int32 TANK_PRISON_RANK = -4000;
    /// Prisons whose health left lies within the same tenth are alike.
    constexpr float PRISON_LEFT_STEP_PCT = 10.0f;
    constexpr int32 HEALER_STEPS = 3;
    constexpr int32 PrisonRank(bool tank, bool healer, int32 shared, bool inStrike, bool exposed, bool coming, bool outlives, float leftPct)
    {
        bool const struck = (inStrike || coming) && !outlives;
        if (tank && struck)
            return TANK_PRISON_RANK;
        // Two places a step: the healer goes before a dealer whose prison is as far gone.
        return (tank ? -2 : healer ? -1 : shared) + (struck ? (inStrike ? STRIKE_PRISON_RANK : COMING_PRISON_RANK) + 2 * (int32(leftPct / PRISON_LEFT_STEP_PCT) - (healer ? HEALER_STEPS : 0)) : 0)
            + (exposed ? EXPOSED_PRISON_RANK : 0);
    }

    /// Whether \a among (`PrisonRank`) is the place of a prison whose member a strike reaches and does not leave alive.
    constexpr bool StruckPrison(int32 among) { return among < EXPOSED_PRISON_RANK * 2; }

    /// A dealer ordered on a prison lands its first strike this long after: the area damage has to break it this much before its member is late.
    constexpr float PRISON_SPARE_SEC = 1.0f;
    /// A member the strike kills waits for the area damage no longer than this share of its time: what is left is enough to break its prison by aimed strikes.
    constexpr float STRUCK_AREA_SHARE = 0.5f;
    /// Without a strike or low health ahead of its member a prison may stand for as long as the area damage takes.
    constexpr float PRISON_WAITS_SEC = 3600.0f;

    /// The health a prison loses a second without the strikes aimed at it: \a areaPerSec, what the party's area damage is expected to do, weighs one second against
    /// the \a lost health of the \a stoodSec it has stood, of which the dealers ordered on it dealt \a aimed.
    constexpr float AreaRate(float areaPerSec, float lost, float aimed, float stoodSec)
    {
        return (areaPerSec + std::max(0.0f, lost - aimed)) / (1.0f + stoodSec);
    }

    /// The seconds until a member of \a healthPct that has \a aheadPct left after \a aheadSec is down to \a lowPct.
    constexpr float LowInSec(float healthPct, float aheadPct, float aheadSec, float lowPct)
    {
        if (healthPct <= lowPct)
            return 0.0f;
        return aheadPct >= healthPct ? PRISON_WAITS_SEC : (healthPct - lowPct) * aheadSec / (healthPct - aheadPct);
    }

    /// Whether the damage that hits the pack breaks \a prison in time, with dealers on it that add \a aimedPerSec: no other dealer turns from the pack to it.
    constexpr bool LeftToArea(Enemy const& prison, float aimedPerSec)
    {
        return prison.Prison && prison.AreaPerSec > 0.0f && float(prison.Health) <= (prison.AreaPerSec + aimedPerSec) * prison.FreeInSec;
    }

    /// The seconds a member \a atYd from the centre of a strike \a strikeYd wide needs from the moment it is free until it stands outside: 0 for one
    /// outside, or a strike with no area.
    inline float LeaveStrikeSec(float strikeYd, float atYd, float speed)
    {
        return strikeYd <= atYd ? 0.0f : BotTurn::LengthSec() + (strikeYd - atYd) / std::max(speed, 1.0f);
    }

    /// One enemy a dealer reaches, and how.
    struct Reach
    {
        ObjectGuid Enemy;
        float DistanceYd = 0.0f;
        bool FromSpot = false;          // within its attack reach and sight from where it stands (a caster's cast range, a melee's swing)
        float KickWalkYd = -1.0f;       // the walk until its interrupt reaches it (negative: the whole distance)
        float StrikeWalkYd = -1.0f;     // the walk until its strikes reach it and it sees it (negative: the whole distance)
        bool Frees = false;             // a prison a Held dealer breaks before it goes into shelter (`BotShelterOrders::TimeToFree`)
        bool BeyondHealer = false;      // the place it strikes or interrupts it from is out of the healer's reach (`BotHealerReach::BeyondHealer`)

        float WalkToKickYd() const { return KickWalkYd < 0.0f ? DistanceYd : KickWalkYd; }
        float WalkToStrikeYd() const { return FromSpot ? 0.0f : StrikeWalkYd < 0.0f ? DistanceYd : StrikeWalkYd; }
    };

    /// Whether an enemy is none for a dealer while the pack at the tank goes first (\a packFirst, `BotBurstOrders::PackFirst`): it stands off from that pack,
    /// and the dealer does not strike it from a ranged place of its own that the pack is out of reach of (\a packInReach: its area strikes take the pack
    /// from there, and the one creature that stands off alone). A kill-first creature (\a killFirst) is always one, and so is the caster an \a escort is already on its way
    /// to: turned back half way it has struck neither, and the caster stands off until the tank has left.
    constexpr bool LeavesPack(bool packFirst, bool offPack, bool ranged, bool fromSpot, bool killFirst, bool escort = false, bool packInReach = false)
    {
        return packFirst && offPack && !killFirst && !escort && !(ranged && fromSpot && !packInReach);
    }

    /// Whether a summoned creature that stands off alone while the pack stands at the tank is left alone: nobody has more than one target there. A
    /// kill-first creature (\a killFirst) never is.
    constexpr bool LeftAlone(bool packStands, bool summoned, bool killFirst)
    {
        return packStands && summoned && !killFirst;
    }

    /// One member that may be ordered.
    struct Dealer
    {
        ObjectGuid Bot;
        std::string Name;
        MemberRole Role = MemberRole::Dealer;
        ObjectGuid Tanking;                 // a tank: the enemy whose victim it is (kept: no order moves it off)
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or pacified
        bool Ranged = false;
        bool Rooted = false;            // it cannot walk: it strikes what it reaches from where it stands
        bool Held = false;              // Trash: its feet belong to a root or a mechanic: only an enemy with `Reach::FromSpot` is one for it
        uint64 FightDamage = 0;         // its damage in this fight, on every enemy
        bool Kicks = false;             // it has an interrupt
        uint32 KickLeftMs = 0;          // its cooldown left
        float RatePerSec = 0.0f;        // its measured damage a second in this fight (0: not measured yet)
        float AimPerSec = 0.0f;         // what a prison loses a second more while it strikes that one than while it strikes the pack
        bool PackBarred = false;        // Held: it reaches nothing of the pack from its place
        float FocusEnemies = 0.0f;      // what its target takes of that, in enemies' worth (0: `Config::FocusEnemies`)
        ObjectGuid Strikes;             // Trash: the enemy its strike order has it on (`BotStrikeOrder`), before the stand's priority enemy; empty: none
        ObjectGuid Marked;              // Trash: the creature that carries its marks (`BotTargetMarks`), which it leaves only at a cost; empty: none
        std::vector<Reach> Reaches;     // every enemy of the encounter, with its distance
    };

    struct Party
    {
        ObjectGuid Guid;
        uint32 Encounter = 0;
        bool BossThrough = false;       // the strategy: no dealer is given a walking add, every dealer stays on the focus
        bool AddShield = false;         // the encounter's priority adds shield its boss (`shield` aura): every dealer takes them
        bool Trash = false;             // no encounter: the enemies are the guide's kill-first creatures fighting the party
                                        // (priority adds by their place in the guide); the healers are not ordered
        bool HasPriority = false;       // Trash: the stand's priority enemy is among Enemies
        ObjectGuid Priority;            // Trash: the stand's priority enemy
        bool Summoner = false;          // Trash: that enemy summons kill-first creatures that cost the party much (`BotPriorityEnemy::Summoners`)
        uint32 Fighting = 0;            // Trash: every enemy fighting the party, the ones not in Enemies too
        uint64 FightingHealth = 0;      // Trash: their health together (0: not known, an escort's worth is not weighed)
        uint32 MostCleave = 0;          // Trash: the most of them a dealer reaches with its area damage from beside one
        std::vector<Enemy> Enemies;
        std::vector<Dealer> Dealers;

        Enemy const* FindEnemy(ObjectGuid guid) const;
        Dealer const* FindDealer(ObjectGuid bot) const;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Party> Parties;     // the parties fighting an encounter this tick

        Party const* FindParty(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 1500;     // an order not acknowledged within this: refused{unknown}
        uint32 RetryHoldMs = 4000;      // a dealer that refused a target is not ordered to it again this long
        uint32 NoHitMs = 6000;          // Trash: an accepted order without a hit ends after this and its walk, while the dealer deals damage
        uint32 NoHitHoldMs = 12000;     // and the dealer is not ordered to that enemy again this long
        float MinSec = 4.0f;            // the least time an add is sized for
        float Margin = 1.0f;            // the add's need counts this much over its health a second
        uint32 MaxPerAdd = 5;
        uint32 MaxPerAddWhileFocusAdd = 1;  // while the focus is a priority add (it ends the phase), a walking add gets this many
        float DefaultRatePerSec = 0.0f; // a dealer with no measured rate counts the party's median, else this
        float BossSplitGapYd = 10.0f;   // bosses whose bodies (centres less both combat reaches) lie this close share the dealers
        float BossSplitTolerance = 0.1f; // a boss's dealers move only while its damage rate is off its share by this much of the whole
        float MeleeAddGapYd = 10.0f;    // a priority add whose body lies farther than this from every boss's body that takes damage
                                        // is the ranged dealers' focus; the melee dealers stay on those bosses (no `AddShield`)
        float CarriedGuardGapYd = 10.0f; // a carried caster's body this far from every boss's body is out of the boss's cleave
        uint32 KeepMs = 60000;          // a closed record stays this long
        /// A dealer's run speed; the dealers' damage their target takes is this many
        /// enemies' worth (cleave takes the rest: the share is this over the enemies fought, 1 at most).
        float RunYdPerSec = 7.0f;
        float FocusEnemies = 1.4f;
        float CarriedLongSec = 90.0f;   // a carried creature that hurts the whole party and lives longer than this at its loss of health and
                                        // shields is struck before the boss: a shorter life ends in the cleave while the cooldowns go to the boss
        float CarriedWatchSec = 8.0f;   // its loss of health is measured this long before that is judged
        float MaxGuardShare = 0.5f;     // of the living dealers, guards beside a priority enemy (one at least)
        float GuardMarkedYd = 8.0f;     // a dealer whose marks are on another creature than the caster counts as this much farther from it as its guard
        float GuardOffPackShare = 0.25f;    // a guard whose area damage would miss this share of the enemies fought stays with them while the
                                        // caster comes by itself or a ranged dealer's interrupt reaches it
    };

    /// How many auras of a cast that comes each \a periodSec a member holds at once: an application renews the ones before it, so they
    /// stack to \a limit when the cast comes again within \a auraSec.
    constexpr uint32 StacksHeld(float auraSec, float periodSec, uint32 limit)
    {
        return auraSec >= periodSec ? std::max<uint32>(limit, 1) : 1;
    }

    /// Whether a member that strikes a creature which burns the party goes on striking it instead of healing itself for \a healPct of its
    /// health: every second that creature lives costs each member. It heals only when that alone has it outlive what is about to land on it: the
    /// next strike (\a strikePct in \a strikeSec) where the creature lives to make it (\a killSec), and \a otherPct of anything else, which
    /// its death does not stop, with `STRIKES_ON_SPARE_PCT` left for what follows.
    constexpr float STRIKES_ON_SPARE_PCT = 20.0f;
    constexpr bool StrikesOn(float healthPct, float healPct, float strikePct, float strikeSec, float killSec, float otherPct)
    {
        float const landsPct = otherPct + (killSec <= strikeSec ? 0.0f : strikePct);
        return healthPct > landsPct + STRIKES_ON_SPARE_PCT || healthPct + healPct <= landsPct;
    }
    /// What the strategy choice reads (see `ChooseStrategy`). Percentages are of a member's maximum health.
    /// The raid's health over a projected fight, every quantity a share of a member's maximum health (the raid's mean
    /// member): a damage over time and a direct hit for every add event (a rite under boss-through, a death's blight under
    /// the split), the damage taken besides, and the healing.
    struct HealthCurveInput
    {
        float HorizonSec = 0.0f;            // the projection's end (the projected kill or the phase's end)
        float RaidHealthPct = 100.0f;       // the living members' mean health now
        float SpreadPct = 0.0f;             // that mean minus the lowest living member's health now
        float BaseTakenPctPerSec = 0.0f;    // the damage taken a second besides the add events (measured on this pull)
        float HealPctPerSec = 0.0f;         // the healers' capacity a second (their highest measured rate on this pull)
        float ManaSec = 1e9f;               // when the healers run out of mana at their measured spend
        float ManaOutShare = 0.3f;          // the share of the capacity left without mana (regeneration)
        std::vector<float> EventSec;        // the add events, seconds from now
        float BurstPct = 0.0f;              // each event's direct hit
        float DotPctPerTick = 0.0f;         // its damage over time: per stack and tick, the tick, the duration (refreshed by
        float DotTickSec = 1.0f;            // every new stack) and the stack cap
        float DotSec = 0.0f;
        uint32 DotMaxStacks = 1;
        std::vector<std::pair<float, float>> CooldownSec;   // the planned raid cooldowns' effects (start, end), seconds from now
        float CooldownBoost = 0.5f;         // the capacity a raid cooldown adds while it lasts, a share of the healers' rate
    };

    struct HealthCurve
    {
        float PeakTakenPctPerSec = 0.0f;    // the highest damage taken a second, over a 5 s window
        float PeakAtSec = 0.0f;
        float CapacityAtPeakPctPerSec = 0.0f;
        float SustainedAtPeakPctPerSec = 0.0f;  // the peak window's damage taken a second without the direct hits
        float LowestHealthPct = 100.0f;     // the projected lowest mean health, and its lowest member (minus the spread now)
        float LowestAtSec = 0.0f;
        float LowestMemberPct = 100.0f;
        float ManaOutSec = 0.0f;            // when the healers run out of mana, 0 when not before the horizon
        uint32 MaxStacks = 0;
        bool SustainOk = true;              // the capacity covers the damage over time and the rest, by SustainMargin, all along
        bool FloorOk = true;                // the lowest member stays above the floor
    };

    struct HealthCurveConfig
    {
        float SustainMargin = 1.1f;
        float FloorPct = 30.0f;
        float WindowSec = 5.0f;
    };

    /// The raid's projected health from now to `HorizonSec` in 1 s steps: each second takes the base damage, the direct hits
    /// of the events in it and the stacks of their damage over time, and heals at the capacity (cut to `ManaOutShare` once
    /// the mana runs out, raised by a raid cooldown while it lasts), the mean health capped at 100.
    HealthCurve ProjectHealth(HealthCurveInput const& input, HealthCurveConfig const& config);

    struct StrategyInput
    {
        float PriorRatePerSec = 0.0f;   // the party's damage a second expected before the pull (`BotTargetPrior`)
        float MeasuredRatePerSec = 0.0f;    // and measured on this pull so far
        float MeasuredWeight = 0.0f;    // 0..1: how far the measured rate replaces the prior
        float RaidRatePerSec = 0.0f;    // the projected rate: set by `ChooseStrategy` from the two above when 0
        double WorkLeft = 0.0;          // the health the party still has to take off before the kill
        float Energy = 0.0f;            // the boss's energy now, and its maximum (full energy: its enrage)
        float MaxEnergy = 0.0f;
        float EnergyPerSec = 0.0f;      // its energy gain a second with no add arriving
        float EnergyPerAdd = 0.0f;      // the energy an arriving walking add gives it
        uint32 AddsWalking = 0;         // the walking adds alive now
        uint32 AddsPerWave = 0;         // a wave of walking adds, and how often one comes
        float WaveEverySec = 0.0f;
        /// The health curves: the walking adds arriving (`ChooseStrategy` sets `HorizonSec`; its events are the arrivals
        /// before it) and killed on the way (its events the deaths). Boss-through needs its curve's both tests.
        HealthCurveInput BossCurve;
        HealthCurveInput SplitCurve;
        /// The healing test of boss-through over the projected kill (0: not projected): the healers' projected healing a
        /// second (gross, their mana included) against the raid's projected damage taken a second with the walking adds'
        /// rites (the damage besides them, each active rite stack's rate, each rite's direct hit spread over the kill).
        float HealPerSec = 0.0f;
        float TakenPerSec = 0.0f;
    };

    struct StrategyVerdict
    {
        bool BossThrough = false;
        float KillSec = 0.0f;
        float Arrivals = 0.0f;          // walking adds projected to reach the boss's home by the kill
        float EnergyAtKill = 0.0f;
        float RiteRatePerSec = 0.0f;    // the projected arrivals a second (each a rite and its energy)
        float RageSec = 0.0f;           // the projected time to full energy (the boss's enrage)
        float MarginSec = 0.0f;         // RageSec - KillSec * (1 + KillMargin)
        char const* Why = "";
        bool HealOk = true;             // HealPerSec >= TakenPerSec * HealMargin, or nothing projected
        bool CurveGates = true;         // the health curve's tests decide too (StrategyConfig::GateOnHealing)
        HealthCurve BossCurve;
        HealthCurve SplitCurve;
    };

    struct StrategyConfig
    {
        float KillMargin = 0.2f;        // the projected kill counts this much longer against the time to full energy: the
                                        // raid's rate varies about 20% between the pulls of one build
        float MaxKillSec = 300.0f;      // a projection longer than this is no projection
        bool GateOnHealing = true;      // the health curve's tests decide boss-through too (off: only reported)
        /// Boss-through needs the projected healing this much over the projected damage taken. The healing model's
        /// leave-one-pull-out check (tools/dps-model check --metric healing, raid finder Nek'zali) puts 78% of the raid's
        /// pulls within 15% of the projection (mean absolute error 9.9%, about 0.8 of a 12% standard deviation): 1.15
        /// keeps a raid whose healing falls one such error short of its projection off boss-through.
        float HealMargin = 1.15f;
        HealthCurveConfig Curve;
    };

    /// Boss-through (leave the walking adds to reach the boss's home, every dealer on the focus) when the projected kill
    /// (the health left to take off over the projected rate) times (1 + KillMargin) comes before the boss's full energy at
    /// the projected rite rate (the walking adds alive arrive, then a wave every WaveEverySec), and its health curve's
    /// healing and floor tests pass (when `GateOnHealing`), and the projected healing covers the projected damage taken by
    /// `HealMargin` (when projected); otherwise the add split. A pull with no damage rate splits.
    StrategyVerdict ChooseStrategy(StrategyInput const& input, StrategyConfig const& config);

    struct HysteresisConfig
    {
        float SwitchMarginSec = 5.0f;   // a known strategy changes only once the margin is this far past 0
        float SettleSec = 20.0f;        // and, this early in the fight, only with this much of the rate measured
        float SettleWeight = 0.5f;
    };

    /// The strategy kept after \a verdict: the verdict when none is known; else the current one until the margin crosses
    /// `SwitchMarginSec` the other way or (to the split) a health test fails, and never in the first `SettleSec` of the fight
    /// while the measured weight is under `SettleWeight`. \a why names the reason of a hold.
    bool KeepStrategy(bool known, bool current, StrategyVerdict const& verdict, float fightSec, float measuredWeight,
        HysteresisConfig const& config, char const*& why);

    /// A dealer that refused a target: not ordered to it again until `UntilMs`; `OrderId` waits for its reassignment.
    struct Refusal
    {
        ObjectGuid Bot;
        ObjectGuid Target;
        uint32 UntilMs = 0;
        uint64 OrderId = 0;
        uint8 Attempt = 0;
        bool Replaced = false;
    };

    /// The health one enemy of a trash fight loses.
    struct Watched
    {
        uint32 SinceMs = 0;             // first seen
        uint32 AtMs = 0;                // the last sample
        uint64 Health = 0;
        float LossPerSec = 0.0f;        // over the last seconds
    };

    /// An accepted order without a hit.
    struct Unhit
    {
        uint32 SinceMs = 0;             // its acceptance, or its dealer's new fight
        uint32 WalkMs = 0;              // the dealer's walk to the enemy then
        uint64 FightDamage = 0;         // the dealer's damage then
    };

    struct State
    {
        std::vector<Refusal> Refusals;                  // bot-state: owner State
        std::vector<ObjectGuid> Parties;                // bot-state: owner State
        std::map<ObjectGuid, Watched> Enemies;          // bot-state: owner State
        std::map<uint64, Unhit> UnhitOrders;            // the accepted orders without a hit, by order id
        std::map<ObjectGuid, ObjectGuid> Priority;      // bot-state: owner State - party -> its stand's priority enemy
        std::map<ObjectGuid, std::vector<ObjectGuid>> Summoners;    // bot-state: owner State - party -> the summoners it strikes early
        std::map<ObjectGuid, std::vector<ObjectGuid>> Raging;       // bot-state: owner State - party -> the enemies the deaths of others enrage
        std::map<ObjectGuid, BotStrikeOrder::Progress> Strikes;     // bot-state: owner State - member -> where it is in its strike order
        std::map<ObjectGuid, ObjectGuid> Finishers;     // bot-state: owner State - member -> the creature of the last fight it ends (`BotFinish`)
        std::map<ObjectGuid, ObjectGuid> Marked;        // bot-state: owner State - member -> the creature it stays on for its marks, not the priority enemy
        std::map<ObjectGuid, std::string> KeptOff;      // bot-state: owner State - a dealer not on the living creature that `Weakens` -> why, as last written
        std::map<ObjectGuid, std::string> NoEscort;     // bot-state: owner State - a caster off the stack no member can go to -> why, as last written
    };

    /// The target records of a board.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Target); }
        State const& Lanes() const { return _state; }

        /// The open order \a bot holds (null: none).
        Order const* OpenOrderOf(ObjectGuid bot) const;
        /// Whether a member holds an open order of \a role on \a target.
        bool HasOpen(ObjectGuid target, TargetRole role) const;
        /// The executor's report: \a bot's open order \a id has \a damage dealt to its target so far.
        void ReportDamage(uint64 id, uint64 damage, uint32 nowMs);
        /// The executor's answer (`Reason::None`: accepted).
        void Ack(uint64 id, Reason refusal, uint32 nowMs);

        /// The controller's sweep before a plan: ack timeouts, fired at the first damage, orders whose bot or target is
        /// gone close with their outcome, orders nothing comes of end, refusals noted for the planner.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Applies a plan: orders kept as they are, closes the ones the plan no longer has (their outcome from the
        /// damage), issues the new ones. A party not in \a snapshot has its orders closed.
        void Commit(Snapshot const& snapshot, std::vector<Order> const& plan, Config const& config);
        /// A sample of \a enemy's \a health; what is known of it. An enemy without a sample for ten seconds is forgotten.
        Watched Watch(ObjectGuid enemy, uint64 health, uint32 nowMs);
        /// The priority enemy \a party strikes since the last plan (empty: none), and the one it strikes from this one on.
        ObjectGuid PriorityOf(ObjectGuid party) const;
        void SetPriority(ObjectGuid party, ObjectGuid enemy);
        /// Whether \a enemy is one of the summoners \a party strikes early (`BotPriorityEnemy::Summoners`) since the last plan, and those from this one on.
        bool IsSummoner(ObjectGuid party, ObjectGuid enemy) const;
        void SetSummoners(ObjectGuid party, std::vector<ObjectGuid> enemies);
        /// Whether \a enemy is one of those \a party strikes first for the enrages it carries or gets (`BotPriorityEnemy::RAGE_FIRST`), and those from this plan on.
        bool IsRaging(ObjectGuid party, ObjectGuid enemy) const;
        void SetRaging(ObjectGuid party, std::vector<ObjectGuid> enemies);
        /// Where the members are in their strike orders (`BotStrikeOrder`), and the entries \a member has ahead in its own.
        std::map<ObjectGuid, BotStrikeOrder::Progress>& Strikes();
        /// The creature of the last fight each member ends now (`BotFinish::Plan`).
        std::map<ObjectGuid, ObjectGuid>& Finishers();
        /// The creature each member stays on for its own marks while the others strike the priority enemy (`BotTargetMarks::Keeps`).
        std::map<ObjectGuid, ObjectGuid>& Marked();
        std::vector<uint32> StrikesAhead(ObjectGuid member) const;
        /// Whether the last plan had \a member on a creature by its strike order.
        bool StrikesByOrder(ObjectGuid member) const;
        std::map<ObjectGuid, std::string>& NoEscort();
        std::map<ObjectGuid, std::string>& KeptOff();
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;

        /// The terminal state an open order closes with: `Landed` when its bot dealt damage on the target, else `Missed`.
        void Close(Order& order, Reason why, uint32 nowMs);

    private:
        /// Whether \a dealer's accepted \a order on trash has gone without a hit for longer than its walk and `NoHitMs`.
        bool NothingComes(Order const& order, Dealer const& dealer, Config const& config, uint32 nowMs);

        BotOrder::Board& _board;
        State& _state;
    };

    /// The plan: per dealer of each party in \a snapshot, the order it should hold (see the namespace). An order whose
    /// bot already holds the same target and role is returned with that order's id; a new one has id 0 and, when it takes
    /// a refused dealer's place, `Replaces` and `Attempt` set.
    std::vector<Order> Plan(Snapshot const& snapshot, Lane const& lane, Config const& config);

    /// The carried creatures of \a party that take damage, in the order they are struck.
    std::vector<Enemy const*> CarriedOf(Party const& party);
    /// Whether carried \a enemy, which hurts the whole party, outlives \a longSec in the cleave on the boss by its loss of health over the
    /// \a watchSec it was measured at least.
    bool OutlivesCleave(Enemy const& enemy, float longSec, float watchSec);
    /// Whether a dealer leaves a kill-first creature to those on it, who kill it in \a killSec, and walks \a apartYd to an alike one nobody strikes: the
    /// walk there takes longer than they need, so waiting for the kill (\a hereYd is the dealer's own way to it) only lengthens that one's life.
    constexpr bool LeavesToOthers(float killSec, float hereYd, float apartYd, float runYdPerSec)
    {
        return apartYd > hereYd && apartYd > killSec * runYdPerSec;
    }

    /// Whether carried \a enemy needs a guard: a caster out of the cleave on the bosses, and no priority add to kill first.
    bool NeedsGuard(Party const& party, Enemy const& enemy, float gapYd);
    /// The focus of \a party (null: none takes damage).
    Enemy const* FocusOf(Party const& party);
    /// The bosses that share the dealers with the focus boss (`BossSplitGapYd`), the focus among them; empty when fewer than two.
    std::vector<Enemy const*> SplitBosses(Party const& party, Enemy const& focus, float gapYd);
}

#endif // TRINITYCORE_BOT_TARGET_PLANNER_H
