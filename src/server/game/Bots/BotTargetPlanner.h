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
/// priority adds: every dealer takes the first it reaches, the tank only while it tanks nothing else, the healers keep healing. A
/// creature away from the tank's stack (`Enemy::Away`) ranks after the ones in it, unless the health its casts take from the party
/// is worth the dealer's walk (`WorthWalk`). Beside a stand's priority enemy (`BotPriorityEnemy`) a kill-first creature
/// whose repeated cast takes health (`Weakens`) gets as many dealers as the area damage that reaches it is short of having it dead before its next
/// cast ends (`Enemy::DueSec`), or the first cast after it that can be beaten: at most `BotPriorityEnemy::MostTurning`, by `Dealer::Turn`, before any
/// guard is given. A kill-first creature that strikes the whole party for as long as it lives (`Burns`), a stand or none, is a dealer's by
/// `ShareBurners`: several at once are shared out, the dealers no burner is worth stay on the other enemies; a tank that holds one other enemy
/// at most is a hand for one beside it (`TankBurns`). Of those that weaken one goes in any case, wherever it stands and whatever the walk costs, when that damage does not have it dead before its next
/// cast, or `BotPriorityEnemy::STACKS_URGENT` casts are on a member. Nobody is sent only while its summoner is about to die and take it along before
/// that cast ends (`Enemy::GoneSec`), judged anew at every plan. A dealer sent to one strikes it until it is dead or out of its reach. A dealer that
/// reaches a summoner of such creatures is neither a guard nor a kicker of a caster that stands off.
/// Beside a priority enemy at most `MaxGuardShare` of the dealers are guards. And
/// the casters whose casts heal or crowd-control (`Guard`): each is given the nearest melee dealer with an interrupt (the one
/// on it keeps it; a guard with a `Handler` goes only to that member), before the walking adds and the focus. One that stands off
/// from the tank (`Enemy::Escorts`) is given that many kickers, melee or ranged, before the other guards and out of their count: those whose way
/// costs the stack the least area damage, and none when the fight left is shorter than the caster's place in the stack is worth.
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
        bool Away = false;              // Priority on trash: outside the cleave of the tank's stack
        bool Prison = false;            // it holds a member until it is dead: worth the walk wherever it stands, never Away
        float StackArrivalSec = -1.0f;  // Away: seconds until the tank has the stack at it (negative: it does not go there)
        // The enemy's repeated cast that lowers every member's health while the caster lives (none: 0).
        float CastLossPct = 0.0f;       // the share of a member's maximum health one finished cast takes
        float CastPeriodSec = 0.0f;     // the time from one finished cast to the next
        float NextCastSec = 0.0f;       // until the next one finishes
        uint32 CastMaxStacks = 1;       // how many finished casts are on a member at once
        float DueSec = 0.0f;            // beside a priority enemy: until its next cast ends; a prison: `PrisonDueSec` (0: every
                                        // dealer strikes it, or away from the stack goes by `WorthWalk` alone)
        float GoneSec = -1.0f;          // until its summoner dies, which takes it along, by the health that one loses (negative: not known)
        uint32 MemberStacks = 0;        // the most of its finished casts on one member now
        float AreaPerSec = 0.0f;        // the health a creature of the stack loses a second to the party's area damage
        float OwnPerSec = -1.0f;        // the health this one loses a second, the dealers on it included (negative: not measured yet)
        float WatchedSec = 0.0f;        // how long that has been measured
        float BurnPctPerSec = 0.0f;     // Priority on trash: what its strikes on the whole party take of a member's maximum health a second,
                                        // percent, while it lives and wherever the members stand (0: it has none)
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

    /// Whether \a enemy is a kill-first creature beside a priority enemy whose repeated cast lowers the party's maximum health.
    inline bool Weakens(Enemy const& enemy)
    {
        return enemy.Kind == UnitKind::Priority && !enemy.Prison && enemy.DueSec > 0.0f && enemy.CastLossPct > 0.0f;
    }

    /// Whether \a enemy is a kill-first creature that strikes the whole party for as long as it lives: `ShareBurners` has the dealers it gets.
    inline bool Burns(Enemy const& enemy)
    {
        return enemy.Kind == UnitKind::Priority && !enemy.Prison && enemy.BurnPctPerSec > 0.0f && enemy.CastLossPct <= 0.0f;
    }

    /// The rank of the prison round a member among the priority creatures, whose own rank is \a shared: the tank's before every
    /// other, since a held tank avoids no hit of the pack, then the healer's, which it cannot break itself; whatever the jailer
    /// casts next lands on the members still held. A member that stands in the area of a creature's cast under way (\a inStrike) comes
    /// before every member that does not, then one in the area of its jailer's next strike (\a coming); among those the tank is first too: it
    /// avoids nothing in its prison, and the party does not outlive it. After them comes a member the instance's hazard finds outside a shelter (\a exposed), which has the
    /// walk there still before it.
    constexpr int32 STRIKE_PRISON_RANK = -3000;
    constexpr int32 COMING_PRISON_RANK = -1500;
    constexpr int32 EXPOSED_PRISON_RANK = -500;
    constexpr int32 PrisonRank(bool tank, bool healer, int32 shared, bool inStrike = false, bool exposed = false, bool coming = false)
    {
        return (tank ? -2 : healer ? -1 : shared) + (inStrike ? STRIKE_PRISON_RANK : coming ? COMING_PRISON_RANK : 0)
            + (exposed ? EXPOSED_PRISON_RANK : 0);
    }

    /// The seconds a member \a atYd from the centre of a strike \a strikeYd wide needs from the moment it is free until it stands outside: 0 for one
    /// outside, or a strike with no area.
    constexpr float LEAVE_REACT_SEC = 1.0f;
    constexpr float LeaveStrikeSec(float strikeYd, float atYd, float speed)
    {
        return strikeYd <= atYd ? 0.0f : LEAVE_REACT_SEC + (strikeYd - atYd) / std::max(speed, 1.0f);
    }

    /// The seconds within which the party's damage is to break a prison \a heldSec after it came, whose member neither stands in a strike under way nor
    /// outside a shelter: \a leaveSec, what the member needs to walk out of that strike, before \a strikeSec, when its caster's next one lands (negative: not known), and by `PRISON_HOLD_SEC`, for the tank and
    /// the healer (\a needed) by `NEEDED_PRISON_HOLD_SEC`. The area damage of the stack counts, and only the dealers it is short of turn to the
    /// prison (`Enemy::DueSec`). In stored runs at +19 to +25 the dealers strike the caster whoever is held, half of the prisons stand 5 to
    /// 6.3 s and nine of ten 9.3 s or less.
    constexpr float PRISON_HOLD_SEC = 8.0f;
    constexpr float NEEDED_PRISON_HOLD_SEC = 6.0f;
    constexpr float PrisonDueSec(float heldSec, float strikeSec, bool needed, float leaveSec = 0.0f)
    {
        float const holdSec = (needed ? NEEDED_PRISON_HOLD_SEC : PRISON_HOLD_SEC) - heldSec;
        return std::max(0.1f, strikeSec >= 0.0f ? std::min(strikeSec - leaveSec, holdSec) : holdSec);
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
    /// from there, and the one creature that stands off alone). A prison is always one, and so is the caster an \a escort is already on its way
    /// to: turned back half way it has struck neither, and the caster stands off until the tank has left. One whose repeated cast lowers the
    /// party's maximum health (\a weakens) stays one for a ranged dealer that strikes it from its place, with the pack in its reach too.
    constexpr bool LeavesPack(bool packFirst, bool offPack, bool ranged, bool fromSpot, bool prison, bool escort = false, bool packInReach = false,
        bool weakens = false)
    {
        return packFirst && offPack && !prison && !escort && !(ranged && fromSpot && (weakens || !packInReach));
    }

    /// Whether a summoned creature that stands off alone while the pack stands at the tank is left alone: nobody has more than one target there. One whose
    /// repeated cast lowers the party's maximum health wherever it stands (\a weakens) is ended all the same once it was struck or a member carries that.
    constexpr bool LeftAlone(bool packStands, bool summoned, bool weakens, float healthPct, uint32 memberStacks)
    {
        return packStands && summoned && !(weakens && (healthPct < 100.0f || memberStacks > 0));
    }

    /// A member's role for the target lane: dealers take the focus and the add split; a healer's damage goes only on the
    /// focus; a tank takes the focus only while the focus is a priority add and it tanks no other enemy.
    enum class MemberRole : uint8 { Dealer, Healer, Tank };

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
        uint32 Turn = 0;                // when it leaves the priority enemy for a kill-first creature, 0 first (`BotPriorityEnemy::TurnOf`)
        bool Rooted = false;            // it cannot walk: it strikes what it reaches from where it stands
        bool Held = false;              // Trash: its feet belong to a root or a mechanic: only an enemy with `Reach::FromSpot` is one for it
        uint64 FightDamage = 0;         // its damage in this fight, on every enemy
        bool Kicks = false;             // it has an interrupt
        uint32 KickLeftMs = 0;          // its cooldown left
        float RatePerSec = 0.0f;        // its measured damage a second in this fight (0: not measured yet)
        float FocusEnemies = 0.0f;      // what its target takes of that, in enemies' worth (0: `Config::FocusEnemies`)
        ObjectGuid Strikes;             // Trash: the enemy its strike order has it on (`BotStrikeOrder`), before the stand's priority enemy; empty: none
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
        bool Burst = false;             // Trash: a gather stands and is struck with the major cooldowns (`BotLustOrders::BurstOn`): a
                                        // kill-first creature away from it is a ranged dealer's, no melee dealer leaves the stack for it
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
        float ReactionSec = 2.0f;       // the time a dealer needs to turn, walk and cast at a new add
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
        /// `WorthWalk`: a dealer's run speed and its walk inside the stack; the dealers' damage their target takes is this many
        /// enemies' worth (cleave takes the rest: the share is this over the enemies fought, 1 at most); the health a fight a second
        /// longer costs a member for each enemy fought, percent of its maximum. Both from the +24 Den of Nalorakk parties.
        float RunYdPerSec = 7.0f;
        float StackWalkSec = 1.0f;
        float FocusEnemies = 1.4f;
        float FightLossPctPerEnemySec = 0.3f;
        float CarriedLongSec = 30.0f;   // a carried creature that hurts the whole party and lives longer than this at its loss of health is
                                        // struck before the boss
        float CarriedWatchSec = 4.0f;   // its loss of health is measured this long before that is judged
        float FarWalkSec = 2.0f;        // a dealer that walks longer than this to a kill-first creature away from the stack goes only while
        uint32 FarStrikers = 2;         // fewer than this many are on it: one more kills it little sooner and leaves the stack without its area damage
        float AwayWaitSec = 30.0f;      // a kill-first creature the tank does not bring the stack to is struck no sooner than this
        float BurnerKillSec = 3.0f;     // one dealer has a creature that `Burns` dead in this time while no dealer's damage is measured
        float ShareReactSec = 1.0f;     // a dealer's turn and first strike at a kill-first creature it shares
        float TankBurnWalkYd = 12.0f;   // a tank with one other enemy at most, which comes along, walks this far to a creature that `Burns`
        float MaxGuardShare = 0.5f;     // of the living dealers, guards beside a priority enemy (one at least)
        float GuardOffPackShare = 0.25f;    // a guard whose area damage would miss this share of the enemies fought stays with them while the
                                        // caster comes by itself or a ranged dealer's interrupt reaches it
    };

    /// The health (percent of a member's maximum) the finished casts of \a enemy hold off a member when it lives \a liveSec more: the
    /// mean over lives of 0.7 to 1.3 times that (a kill's time is known no better).
    float CastHarmPct(Enemy const& enemy, float liveSec);

    /// How many auras of a cast that comes each \a periodSec a member holds at once: an application renews the ones before it, so they
    /// stack to \a limit when the cast comes again within \a auraSec.
    constexpr uint32 StacksHeld(float auraSec, float periodSec, uint32 limit)
    {
        return auraSec >= periodSec ? std::max<uint32>(limit, 1) : 1;
    }
    /// Whether a dealer walks \a walkSec to \a enemy, away from the stack, now, to have it dead \a killSec later: the health its casts
    /// take until then, and what the damage missing from the stack costs by lengthening the fight with \a fighting enemies (the walk's, and
    /// while the party bursts (\a burst) the area damage of the seconds it strikes there), against
    /// its casts when it is killed after \a waitSec. \a arrivalSec: until the tank brings the stack to it (negative: never), the
    /// walk back is saved then. \a partyShare: the share of the party's damage that walks, 1 when every dealer goes.
    bool WorthWalk(Enemy const& enemy, float walkSec, float killSec, float waitSec, float arrivalSec, uint32 fighting, float partyShare,
        bool burst, Config const& config);

    /// A creature that strikes the whole party for as long as it lives (`Burns`), and a damage dealer that may go to it.
    struct Burner
    {
        double Health = 0.0;
        double AreaPerSec = 0.0;        // what the party's area damage takes from it a second without a dealer on it
        double BurnPctPerSec = 0.0;     // `Enemy::BurnPctPerSec`
        float X = 0.0f;
        float Y = 0.0f;
    };
    struct BurnHand
    {
        double PerSec = 0.0;                // its damage a second on one enemy
        double LossPctPerSec = 0.0;         // what a second without its damage on the rest costs a member, percent of its maximum health
        std::vector<float> WalkSec;         // to each burner, until its strikes reach it (negative: it does not go there)
        int On = -1;                        // the burner it strikes already: it stays until that one is dead
    };
    /// The burner each of \a hands goes to, -1: none. Every second a burner lives costs each member its strikes, every second a dealer is away the
    /// damage it deals on the rest: the plan with the lowest cost of the two together has the dealers. A burner nobody is sent to is struck by the
    /// first dealer done with its own, so that few dealers take one each, the nearest one first, and more than one goes where that saves the
    /// party more than it costs.
    std::vector<int> ShareBurners(std::vector<Burner> const& burners, std::vector<BurnHand> const& hands, Config const& config);
    /// Whether the tank takes a share of the creatures that `Burns`: beside them it holds \a others enemies, and the way to one is \a walkYd.
    constexpr bool TankBurns(std::size_t others, float walkYd, Config const& config)
    {
        return others <= 1 && walkYd <= config.TankBurnWalkYd;
    }
    /// Whether a member that strikes a creature which burns the party goes on striking it instead of healing itself for \a healPct of its
    /// health: every second that creature lives costs each member. It heals only when that alone has it outlive what is about to land on it: the
    /// next strike (\a strikePct in \a strikeSec) where the creature lives to make it (\a killSec), and \a otherPct of anything else, which
    /// its death does not stop.
    constexpr bool StrikesOn(float healthPct, float healPct, float strikePct, float strikeSec, float killSec, float otherPct)
    {
        float const landsPct = otherPct + (killSec <= strikeSec ? 0.0f : strikePct);
        return healthPct > landsPct || healthPct + healPct <= landsPct;
    }
    /// The cost of the plan \a on (`ShareBurners`), percent of a member's maximum health.
    double BurnCost(std::vector<Burner> const& burners, std::vector<BurnHand> const& hands, std::vector<int> const& on, Config const& config);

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
        std::vector<uint32> StrikesAhead(ObjectGuid member) const;
        /// Whether the last plan had \a member on a creature by its strike order.
        bool StrikesByOrder(ObjectGuid member) const;
        std::map<ObjectGuid, std::string>& NoEscort();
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
    /// Whether carried \a enemy needs a guard: a caster out of the cleave on the bosses, and no priority add to kill first.
    bool NeedsGuard(Party const& party, Enemy const& enemy, float gapYd);
    /// The focus of \a party (null: none takes damage).
    Enemy const* FocusOf(Party const& party);
    /// The bosses that share the dealers with the focus boss (`BossSplitGapYd`), the focus among them; empty when fewer than two.
    std::vector<Enemy const*> SplitBosses(Party const& party, Enemy const& focus, float gapYd);
}

#endif // TRINITYCORE_BOT_TARGET_PLANNER_H
