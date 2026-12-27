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

#ifndef TRINITYCORE_BOT_GATHER_PROJECTION_H
#define TRINITYCORE_BOT_GATHER_PROJECTION_H

#include "BotEnrageRules.h"
#include "BotGatherCasts.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <utility>
#include <vector>

/// The arithmetic of `BotGatherCapacity`'s projected fight, free of units so the offline tests and the replays of recorded
/// gathers run the server's own code: how long the party needs for a set of creatures, how likely one of its members dies in
/// that time, and what a fight shows about the healing the party can give.
///
/// One clock: second 0 is the first creature of the gather fighting. A creature is in the fight from its `ArriveSec`, the
/// gathered pack stands at `Fight::DrawSec`, and the party's area damage, haste and major cooldowns start there. `Simulate`
/// and `Step` walk the same fight (`Walk`).
namespace BotGatherProjection
{
    constexpr double FOCUS_SHARE = 0.3;     // the strikes' part of the party's damage, on the creature with the most health
    // A party's first death is a matter of chance: hits that meet on one member before the healing answers them. What the members lose is
    // answered on average (healing beyond the loss is overhealing), so a member's chance a second is DEATHS times the mean square of the share
    // of its health it loses beyond its healing over 5 s (`BeyondSquared`): the loss the healing misses, and the scatter of the blows round
    // their mean, each creature's on its own. A pool below POOL_FLOOR of its maximum counts as POOL_FLOOR of it. Fitted by maximum likelihood
    // to the first deaths of recorded gathers of parties that answer the hits they see with defensives and externals (the tank's: to the first time
    // its health reached nothing, a save such as Purgatory included); a haste, a major or a
    // group cooldown that is ready took nothing more from the chance than the faster kill does.
    constexpr double OTHER_DEATHS = 7.75;
    constexpr double TANK_DEATHS = 1.1;
    constexpr double POOL_FLOOR = 0.5;
    // Of the scatter of a boss's blows, the part that counts for the members beside the tank. A pack's members strike each on its own, so their
    // blows meet on one member; a boss is one creature: what it throws at the members takes a known part of their health and is healed before its
    // next cast. Fitted to the first deaths of recorded boss pulls within their first 90 s: the projection of a boss runs until the pack beside it is
    // dead, and the later deaths of a long boss come of spent mana and cooldowns.
    constexpr double BOSS_SCATTER = 0.35;
    // The projected healing is a mean, so an empty projected pool is not a death; a pool this many maximums below empty is: the members
    // cannot be healed through the fight.
    constexpr double POOL_DEFICIT = 1.0;
    // Casts that strike every member at once and land together leave the healer no one to choose: a member keeps its health and what it is
    // healed meanwhile, together this many maximums.
    constexpr double PARTY_SPIKE_POOLS = 1.5;
    // The party takes a fight while the chance of a death over all of it stays under this. A death costs about twice what a split gather does,
    // and the chance is still called too low for the largest gathers of high keys.
    constexpr double MAX_DEATH_CHANCE = 0.25;
    // A pull brought to a fight has less to gain: it saves the last creatures' seconds, which a wipe costs several times over.
    constexpr double OVERLAP_MAX_DEATH_CHANCE = 0.20;
    // Packs of the route are fought either way. Together they are taken past the limit of one fight while together they add no more than this to
    // the chances of each on its own, and the chance of the whole stays under BESIDE_WHOLE_CHANCE unless one of them passes that alone (`TakesTogether`).
    constexpr double BESIDE_ADDED_CHANCE = 0.05;
    constexpr double BESIDE_WHOLE_CHANCE = 0.35;
    // They are taken together as well when the seconds one fight saves over the fights apart are worth the chance of a death it adds (`WorthTogether`).
    // FIRST_DEATH_SEC: what a first death costs a key, with the share of them that end in a wipe. Past the limit of one fight about half of the
    // deaths the projection expects come (PAST_LIMIT_SEEN). Past WORTH_WHOLE_CHANCE the party does not live through enough of the fights to save
    // anything, and past WORTH_TANK_CHANCE the tank does not. TANK_DEATH_SEC: what a tank's death costs, which is a wipe: the lost fight, the way
    // back and the next gather.
    constexpr double FIRST_DEATH_SEC = 120.0;
    constexpr double TANK_DEATH_SEC = 270.0;
    constexpr double PAST_LIMIT_SEEN = 0.5;
    constexpr double WORTH_WHOLE_CHANCE = 0.6;
    constexpr double WORTH_TANK_CHANCE = 0.35;
    // The share of the whole fight's hits a second a creature deals the tank from its entry in combat to the stand, measured over the draws of
    // recorded gathers: it runs to a tank that comes to meet it, strikes, and falls behind. A tank that defers its damage (Stagger) pays most of
    // that out after the stand.
    constexpr double DRAW_TANK_SHARE = 0.85;
    constexpr double DRAW_DEFERRED_SHARE = 0.35;
    // The own healing (Leech, talents, the healer's spells on itself) of the members beside the tank follows the damage the party deals, not
    // the loss it answers: together it is OWN_OTHER of the damage on one creature times the damage over that to the OWN_OTHER_EXP,
    // overhealing included (at full health it is lost). Until the stand it gives DRAW_OWN_SHARE of the stand's. The tank's is its `TankKit`'s.
    constexpr double OWN_OTHER = 0.135;
    constexpr double OWN_OTHER_EXP = 0.75;
    constexpr double DRAW_OWN_SHARE = 0.35;
    // The party strikes the creatures the tank draws before they stand: this share of what the curve gives on all that fight, beyond what it
    // deals to those in its reach. Measured over the draws of recorded gathers.
    constexpr double DRAW_DAMAGE_SHARE = 0.4;

    constexpr uint32 SPIKE_SEC = 5;
    // A fight is one observation of an entry's rates: it moves them by at most this share of the difference, however many
    // creature-seconds it held, since one fight differs from the next more than its length tells.
    constexpr double FIGHT_SHARE = 0.1;
    constexpr double SIM_STEP_SEC = 0.5;
    constexpr double SIM_HORIZON_SEC = 300.0;
    constexpr double LUST_BONUS = 0.3;
    constexpr double LUST_SEC = 40.0;
    // The damage dealers' major cooldowns: while all of a party's run its damage on the same creature count is 1 + BURST_GAIN
    // times that with none; the fitted curve holds their mean share BURST_MEAN. The ready ones go out at the stand for
    // BURST_SEC; after that each returns on its own time (`BurstPlan`).
    constexpr double BURST_GAIN = 0.5;
    constexpr double BURST_MEAN = 0.34;
    constexpr double BURST_SEC = 20.0;

    /// An entry's rate \a value, behind it \a weight creature-seconds, after a fight that showed \a seen over \a seconds of them.
    inline double LearnRate(double value, double weight, double seen, double seconds)
    {
        return value + (seen - value) * std::min(FIGHT_SHARE, seconds / (weight + seconds));
    }

    inline double AoeFactor(double n, double exp) { return n <= 1.0 ? std::max(n, 0.0) : std::pow(n, exp); }

    /// The seconds the tank needs from one pack to the next, \a yd apart: it draws the next one from \a tagYd, and its creatures run to it.
    inline double WalkSec(double yd, double tagYd, double ydPerSec) { return std::max(0.0, yd - tagYd) / ydPerSec; }

    /// The seconds from the first creature fighting to the gather on the tank: its way of \a walkedSec between the packs and \a stackSec for the last one.
    /// One pack stands then; with several the tank turns, waits and takes creatures back on the way, which \a learnedSec holds (the party's draws of several).
    inline double DrawSecOf(std::size_t packs, double walkedSec, double stackSec, double learnedSec)
    {
        return packs > 1 ? std::max(learnedSec, walkedSec + stackSec) : walkedSec + stackSec;
    }

    /// The part of the party's damage on a gather that is left while \a away damage dealers are out of it: each deals about a quarter of
    /// a five-player party's.
    inline constexpr double DEALER_SHARE = 0.25;
    constexpr double PresentDamage(unsigned away) { return away >= 3 ? 1.0 - 3.0 * DEALER_SHARE : 1.0 - away * DEALER_SHARE; }

    constexpr double RUN_YD_PER_SEC = 7.0;

    /// The seconds until a member out on an errand, \a yd from the tank, strikes with the party again: its run back, and while the errand is still
    /// open (\a fetching) the farthest walk there and back an errand may have (\a errandYd one way). Never more than \a mostSec.
    constexpr double ReturnSec(double yd, bool fetching, double errandYd, double mostSec)
    {
        double const sec = (yd + (fetching ? 2.0 * errandYd : 0.0)) / RUN_YD_PER_SEC;
        return sec < mostSec ? sec : mostSec;
    }

    /// How many of creatures with \a health are alive in \a sec, struck evenly by a party of \a d1 damage a second on one and \a exp over their count.
    inline std::size_t LivingAt(std::vector<double> health, double d1, double exp, double sec)
    {
        std::sort(health.begin(), health.end());
        double taken = 0.0;
        for (std::size_t dead = 0; dead < health.size(); ++dead)
        {
            double const n = double(health.size() - dead), perCreature = d1 * AoeFactor(n, exp) / n;
            if (perCreature <= 0.0 || (sec -= (health[dead] - taken) / perCreature) < 0.0)
                return health.size() - dead;
            taken = health[dead];
        }
        return 0;
    }

    /// Creatures one summons while it lives and fights: \a Count of them \a FirstSec after it is in the fight, then as many every
    /// \a RepeatSec (a prison comes on every member at once).
    struct Summon { uint32 Entry = 0; double FirstSec = 0.0; double RepeatSec = 0.0; double Health = 0.0; uint32 Count = 1; };

    /// A shield a creature puts on itself again and again: it absorbs \a Amount before the creature loses health, for at most \a HoldSec, and the
    /// next one takes the place of what is left of it.
    struct Shield { double FirstSec = 0.0; double RepeatSec = 0.0; double HoldSec = 0.0; double Amount = 0.0; };

    /// One creature of a projected fight: its health, its raw damage a second on the tank and on the other members, the
    /// spike it takes from one member alone (unhealed: what decides whom the party strikes first), the second after the first creature fights at which it is in the fight (0 = drawn first), and whether the tank draws it. A drawn creature hits the tank at `TankKit::DrawShare` and the
    /// party strikes it at DRAW_DAMAGE_SHARE until the stand; one the party already fights is in reach from its arrival at its full rates. Its rates hold no
    /// damage of its interruptible casts: \a Casts are walked one by one (`CastClock`). \a MaxHealth bounds what a heal gives back. \a Summons: the health the party has to
    /// deal with besides its own (what a summoned creature hits for is in its summoner's rates). \a PartySpike: its spike when one of its casts
    /// takes it from every member at once, else 0.
    struct Target { double Health = 0.0; uint32 Entry = 0; double Tank = 0.0; double Other = 0.0; double Spike = 0.0; double ArriveSec = 0.0; bool Drawn = true; double MaxHealth = 0.0; std::vector<EnemyCast> Casts; std::vector<Summon> Summons;
        std::vector<BotEnrageRules::DeathEnrage> Enrages;   // what its death gives the others
        double Stacks = 0.0;                                // the enrage it carries
        double StackBonus = 0.0;                            // of its damage, a stack
        double PartySpike = 0.0;
        bool Boss = false;                                  // its blows scatter by BOSS_SCATTER on the members beside the tank
        double Scatter = 1.0;                               // of the scatter of any other creature's blows on those members, its own (its row's)
        uint32 Pack = 0;                                    // the creatures of one pack stand together and are pulled together (0: on its own)
        std::vector<Shield> Shields;                        // what it puts on itself while it fights
        double Absorb = 0.0;                                // what the shield on it still absorbs,
        double AbsorbSec = std::numeric_limits<double>::max();  // and the second it ends
        bool Stays = false;                                 // the projected fight ends without it: a boss fought on after the creatures beside it are dead

        double Enraged() const { return 1.0 + Stacks * StackBonus; }

        /// Takes \a damage from the shield first. Returns what the shield absorbed.
        double Strike(double damage)
        {
            double const absorbed = std::min(Absorb, damage);
            Absorb -= absorbed;
            Health -= damage - absorbed;
            return absorbed;
        }

        /// The shields that stand at second \a t.
        void RaiseShields(double t)
        {
            if (t >= AbsorbSec)
                Absorb = 0.0;
            for (Shield& shield : Shields)
                if (shield.Amount > 0.0 && t >= ArriveSec + shield.FirstSec)
                {
                    Absorb = shield.Amount;
                    AbsorbSec = t + shield.HoldSec;
                    shield.FirstSec = shield.RepeatSec > 0.0 ? shield.FirstSec + shield.RepeatSec : std::numeric_limits<double>::max();
                }
        }
    };

    /// The party's major cooldowns in a projected fight: the ready ones run through the first BURST_SEC of the stand, the others
    /// count nothing there; after it all of them count at their mean share, since they return at different times. Before the
    /// stand the fitted curve holds. Those that run already as a pull is brought to a fight count until they end. A pack brought to its
    /// boss is fought without the ready ones until he joins (HeldSec).
    struct BurstPlan
    {
        double Gain = 0.0;      // BURST_GAIN times the share of three damage dealers that know one
        double Ready = 0.0;     // of those, the share ready at the stand
        std::vector<double> RunsSec = {};   // of those that run already at second 0, the seconds each has left
        std::size_t Known = 0;              // the dealers that know one (read with RunsSec only)
        double HeldSec = 0.0;               // the ready ones are kept this long after the stand, for the boss the pack is brought to

        /// The share that has run since before second 0 and still does at \a t.
        double Runs(double t) const
        {
            return Known ? double(std::count_if(RunsSec.begin(), RunsSec.end(), [t](double left) { return left > t; })) / double(Known) : 0.0;
        }

        /// The damage while the share \a running of them runs over the fitted curve's.
        double Over(double running) const { return (1.0 + Gain * running) / (1.0 + Gain * BURST_MEAN); }

        /// The damage \a sec after the stand (negative: before it), at second \a t of the fight, over the fitted curve's.
        double At(double sec, double t = std::numeric_limits<double>::max()) const
        {
            double const runs = Runs(t);
            if (sec >= 0.0 && sec < HeldSec)
                return Over(runs);
            return Over(sec >= HeldSec && sec < HeldSec + BURST_SEC ? std::min(1.0, Ready + runs) : std::max(BURST_MEAN, runs));
        }
    };

    /// The damage of a second in which the share \a hasted of the members has the haste and the share \a running of the major
    /// cooldowns runs, over the fitted curve's. A measured second is divided by it before it teaches the curve: `Pace` counts
    /// the haste and the cooldowns on top of the curve.
    inline double OverCurve(BurstPlan const& plan, double hasted, double running) { return (1.0 + LUST_BONUS * hasted) * plan.Over(running); }

    // A pack's creature that deals this share of a member's maximum health a second to the members beside the tank costs the party more than any
    // other of its fight: the damage dealers strike it first (`BotPriorityEnemy::Cost`).
    constexpr double DRAIN_FIRST_SHARE = 0.25;

    /// Whether \a target is struck until it is dead before the rest: its spike alone takes \a lethal health (a member's whole pool), or it
    /// deals DRAIN_FIRST_SHARE of that a second.
    inline bool StruckFirst(Target const& target, double lethal)
    {
        return lethal > 0.0 && (target.Spike >= lethal || (!target.Boss && target.Other >= DRAIN_FIRST_SHARE * lethal));
    }

    /// Whether \a target is struck before \a other: a creature that is `StruckFirst` at \a lethal health
    /// first, then, while \a casters (more cast than the party can answer), one with interruptible casts, then the one with
    /// the most health.
    inline bool StruckBefore(Target const& target, Target const& other, double lethal, bool casters = false)
    {
        bool const a = StruckFirst(target, lethal), b = StruckFirst(other, lethal);
        if (a != b)
            return a;
        if (casters && target.Casts.empty() != other.Casts.empty())
            return !target.Casts.empty();
        return target.Health > other.Health;
    }

    /// Of the damage the party deals where it stands, what it deals once its tank left a fight for the next pack: on the first half of the tank's walk
    /// (the damage dealers still strike what they stand at), on the second, and from there to the stand, while the dealers and the creatures of the
    /// fight are on their way to a tank that draws. Measured over the fitted curve on the creatures left; the reference parties' falls alike.
    constexpr double BESIDE_LEAVE_PACE = 0.8;
    constexpr double BESIDE_WALK_PACE = 0.6;
    constexpr double BESIDE_DRAW_PACE = 0.3;
    /// Of the healing the members can give one another, what they give on that walk: a healer that walks casts its instants. Measured over the seconds
    /// a member in reach was hurt.
    constexpr double BESIDE_WALK_HEAL = 0.85;

    struct Fight
    {
        double DrawSec = 0.0;       // from the first creature fighting to the gathered pack's stand
        double D1 = 0.0;            // the party's damage a second on one creature
        double AoeExp = 0.0;        // on n of them it is n^AoeExp times that
        bool Lust = false;          // the haste comes at the stand
        double LustLeftSec = 0.0;   // it runs already at second 0 for this long
        BurstPlan Burst;
        unsigned Away = 0;          // damage dealers out of the fight until AwaySec
        double AwaySec = 0.0;
        double Heal = 0.0;          // what the members can give one another a second, until OomSec (-1: it holds), then AfterOom
        double OomSec = -1.0;
        double AfterOom = 0.0;
        double MaxChance = MAX_DEATH_CHANCE;    // the chance of a death `Step` lets the party live with
        bool Follows = false;       // the party leaves this fight with its tank for the packs it draws (`BesidePace`),
        double WalkSec = 0.0;       // is at the first of them at this second, and gives BESIDE_WALK_HEAL of its healing until then
        double UntilSec = 0.0;      // the fight is looked at until this second only (0: to the kill)
        CastAnswer Answer;          // the party's interrupts and stops
        std::vector<BotEnrageRules::Remover> Removers;  // what takes an enrage off (`Remover::Reach` is not read: every bearer is in reach)
    };

    struct SimResult
    {
        double KillSec = SIM_HORIZON_SEC;   // from the first creature fighting: the draw is part of it
        bool Killed = false;
        double DamageStart = 0.0;           // the damage a second when the most creatures first stand in the party's reach
        CastCount Casts;                    // what became of the interruptible casts
        std::size_t Summoned = 0;           // the creatures summoned in it
        double Stacks = 0.0;                // the most enrage stacks one creature carried
        double Absorbed = 0.0;              // the damage the creatures' shields took
        double StaysDamage = 0.0;           // the party's damage on a `Target::Stays` until then
        std::vector<double> DeadSec;        // the second each target it began with is dead (infinite: it is not)
    };

    /// The party's damage at second \a t over what it deals where it stands.
    inline double BesidePace(Fight const& fight, double t)
    {
        return !fight.Follows || t >= fight.DrawSec ? 1.0 : t >= fight.WalkSec ? BESIDE_DRAW_PACE : t >= fight.WalkSec / 2.0 ? BESIDE_WALK_PACE : BESIDE_LEAVE_PACE;
    }

    /// The party's damage on \a n creatures in reach over its damage on one, \a sinceStand seconds of the party's own pace after
    /// the stand (negative: before it, with only the haste and the major cooldowns that run since before second 0).
    inline double Pace(Fight const& fight, std::size_t n, double sinceStand)
    {
        double const t = sinceStand + fight.DrawSec;
        bool const hasted = (fight.Lust && sinceStand >= 0.0 && sinceStand < LUST_SEC) || t < fight.LustLeftSec;
        return AoeFactor(double(n), fight.AoeExp) * (hasted ? 1.0 + LUST_BONUS : 1.0) * fight.Burst.At(sinceStand, t)
            * (t < fight.AwaySec ? PresentDamage(fight.Away) : 1.0);
    }

    /// The party's damage on the creatures the tank draws before they stand, over its damage on one: \a alive fight, \a reach of them in its reach.
    inline double DrawPace(Fight const& fight, std::size_t alive, std::size_t reach)
    {
        return DRAW_DAMAGE_SHARE * (AoeFactor(double(alive), fight.AoeExp) - AoeFactor(double(reach), fight.AoeExp));
    }

    /// What the death of \a targets [\a dead] gives the others in the fight at \a t; it gives it once. Returns the most stacks one of them carries.
    inline double GiveEnrages(std::vector<Target>& targets, std::size_t dead, double t)
    {
        double most = 0.0;
        std::vector<BotEnrageRules::DeathEnrage> const given = std::move(targets[dead].Enrages);
        targets[dead].Enrages.clear();
        for (BotEnrageRules::DeathEnrage const& enrage : given)
            for (Target& target : targets)
                if (target.Health > 0.0 && target.ArriveSec <= t && enrage.Strengthens(target.Entry))
                {
                    target.Stacks *= target.StackBonus / enrage.Bonus;
                    target.StackBonus = enrage.Bonus;
                    most = std::max(most, ++target.Stacks);
                }
        return most;
    }

    /// The party's \a removers take the enrages off at \a t; \a ready: the second at which each is ready; \a perCreature: the damage a second every
    /// creature takes.
    inline void TakeOffEnrages(std::vector<Target>& targets, std::vector<BotEnrageRules::Remover>& removers, std::vector<double>& ready, double t, double perCreature)
    {
        // An enrage is taken off by a remover that is ready.
        if (std::none_of(ready.begin(), ready.end(), [t](double at) { return at <= t; }) || std::none_of(targets.begin(), targets.end(), [](Target const& target) { return target.Health > 0.0 && target.Stacks > 0.0; }))
            return;
        auto const life = [&](Target const& target) { return perCreature > 0.0 ? target.Health / perCreature : SIM_HORIZON_SEC; };
        std::vector<BotEnrageRules::Bearer> bearers;
        std::vector<std::size_t> of;
        for (std::size_t i = 0; i < targets.size(); ++i)
        {
            if (targets[i].Health <= 0.0 || targets[i].ArriveSec > t)
                continue;
            BotEnrageRules::Bearer bearer;
            bearer.Stacks = targets[i].Stacks;
            bearer.LifeSec = life(targets[i]);
            bearer.Worth = targets[i].Tank + targets[i].Other;
            for (std::size_t j = 0; j < targets.size(); ++j)
                if (j != i && targets[j].Health > 0.0)
                    for (BotEnrageRules::DeathEnrage const& enrage : targets[j].Enrages)
                        if (enrage.Strengthens(targets[i].Entry))
                            bearer.ComingSec.push_back(std::max(0.0, targets[j].ArriveSec - t) + life(targets[j]));
            if (bearer.Stacks <= 0.0 && bearer.ComingSec.empty())
                continue;
            bearers.push_back(std::move(bearer));
            of.push_back(i);
        }
        for (std::size_t r = 0; r < removers.size(); ++r)
        {
            removers[r].ReadySec = std::max(0.0, ready[r] - t);
            removers[r].Reach.resize(bearers.size());
            for (std::size_t b = 0; b < bearers.size(); ++b)
                removers[r].Reach[b] = b;
        }
        std::vector<std::size_t> const taken = BotEnrageRules::Assign(bearers, removers);
        for (std::size_t r = 0; r < removers.size(); ++r)
            if (taken[r] != BotEnrageRules::NOBODY)
            {
                targets[of[taken[r]]].Stacks = 0.0;
                ready[r] = t + removers[r].CooldownSec;
            }
    }

    /// Walks \a fight. Each step \a members(second, creatures,
    /// how many are in the fight, how many of them in the party's reach, the damage over the one creature's, the casts) is asked while a
    /// creature is in the fight, then `DrawPace` falls evenly on the drawn ones and the party's damage on those in reach: FOCUS_SHARE on the one `StruckBefore` names
    /// (one that is `StruckFirst` at \a lethal health is held until it is dead, as the damage dealers do),
    /// the rest spread evenly, each creature's `Shield` first. The fight is not killed while a creature has yet to arrive, and it is once only a `Target::Stays` is left.
    /// A living creature's `Summon`s join \a targets as they come. One that dies gives its `Target::Enrages` to the others in the fight, and the
    /// party's removers take them off as `BotEnrageRules::Assign` says.
    template <class Members>
    SimResult Walk(Fight const& fight, std::vector<Target> targets, double lethal, Members&& members)
    {
        SimResult r;
        std::size_t most = 0;
        CastClock casts(fight.Answer, fight.DrawSec);
        std::vector<BotEnrageRules::Remover> removers = fight.Removers;
        std::vector<double> removerReady;
        for (BotEnrageRules::Remover const& remover : removers)
            removerReady.push_back(remover.ReadySec);
        auto const giveEnrages = [&](double t)
        {
            for (std::size_t i = 0; i < targets.size(); ++i)
                if (targets[i].Health <= 0.0 && !targets[i].Enrages.empty())
                    r.Stacks = std::max(r.Stacks, GiveEnrages(targets, i, t));
        };
        auto const strike = [&r](Target& target, double damage)
        {
            r.Absorbed += target.Strike(damage);
            r.StaysDamage += target.Stays ? damage : 0.0;
        };
        double perCreature = 0.0;   // the damage a second each creature in reach took last
        std::size_t held = std::numeric_limits<std::size_t>::max();     // the `StruckFirst` target that is struck until it is dead
        r.DeadSec.assign(targets.size(), std::numeric_limits<double>::infinity());
        for (double t = 0.0; t < fight.DrawSec + SIM_HORIZON_SEC; t += SIM_STEP_SEC)
        {
            for (std::size_t i = 0; i < r.DeadSec.size(); ++i)
                if (targets[i].Health <= 0.0)
                    r.DeadSec[i] = std::min(r.DeadSec[i], t);
            for (std::size_t i = 0, before = targets.size(); i < before; ++i)
                for (std::size_t k = 0; k < targets[i].Summons.size(); ++k)
                {
                    Summon& summon = targets[i].Summons[k];
                    if (targets[i].Health <= 0.0 || summon.Health <= 0.0 || t < targets[i].ArriveSec + summon.FirstSec)
                        continue;
                    Target called;
                    called.Entry = summon.Entry;
                    called.Health = called.MaxHealth = summon.Health;
                    called.ArriveSec = t;
                    called.Drawn = targets[i].Drawn;
                    summon.FirstSec = summon.RepeatSec > 0.0 ? summon.FirstSec + summon.RepeatSec : std::numeric_limits<double>::max();
                    uint32 const count = summon.Count;
                    r.Summoned += count;
                    targets.insert(targets.end(), count, called);   // `summon` is not read after this: the vector moves
                }
            for (Target& target : targets)
                if (target.Health > 0.0 && target.ArriveSec <= t)
                    target.RaiseShields(t);
            TakeOffEnrages(targets, removers, removerReady, t, perCreature);
            casts.Step(t, SIM_STEP_SEC, targets);
            r.Casts = casts.Count();
            bool const castersFirst = casts.Overrun();
            auto const inReach = [&](Target const& target)
            {
                return target.Health > 0.0 && target.ArriveSec <= t && (!target.Drawn || t >= fight.DrawSec);
            };
            std::size_t left = 0, alive = 0, reach = 0;
            std::size_t struck = targets.size();
            for (std::size_t i = 0; i < targets.size(); ++i)
            {
                Target const& target = targets[i];
                if (target.Health <= 0.0)
                    continue;
                left += target.Stays ? 0 : 1;
                if (target.ArriveSec <= t)
                    ++alive;
                if (!inReach(target))
                    continue;
                ++reach;
                if (struck == targets.size() || StruckBefore(target, targets[struck], lethal, castersFirst))
                    struck = i;
            }
            if (held < targets.size() && inReach(targets[held]))
                struck = held;
            else if (reach)
                held = StruckFirst(targets[struck], lethal) ? struck : targets.size();
            if (!left || (fight.UntilSec > 0.0 && t >= fight.UntilSec))
            {
                r.Killed = true;
                r.KillSec = t;
                break;
            }
            if (!alive)
                continue;
            double const pace = Pace(fight, reach, t - fight.DrawSec) * (1.0 - casts.Controlled()) * BesidePace(fight, t);
            members(t, targets, alive, reach, pace, casts);
            if (alive > reach)
            {
                double const each = fight.D1 * DrawPace(fight, alive, reach) * (1.0 - casts.Controlled()) / double(alive - reach) * SIM_STEP_SEC;
                for (Target& target : targets)
                    if (target.Health > 0.0 && target.ArriveSec <= t && !inReach(target))
                        strike(target, each);
            }
            if (!reach)
            {
                giveEnrages(t);
                continue;
            }
            if (reach > most)
            {
                most = reach;
                r.DamageStart = fight.D1 * pace;
            }
            double const damage = fight.D1 * pace;
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(reach) * SIM_STEP_SEC;
            perCreature = spread / SIM_STEP_SEC;
            for (Target& target : targets)
                if (inReach(target))
                    strike(target, spread);
            if (targets[struck].Health > 0.0)
                strike(targets[struck], damage * FOCUS_SHARE * SIM_STEP_SEC);
            giveEnrages(t);
        }
        return r;
    }

    /// The kill time of \a fight at the party's own pace; \a lethal: the health a spike must take to be struck first.
    inline SimResult Simulate(Fight const& fight, std::vector<Target> targets, double lethal = 0.0)
    {
        return Walk(fight, std::move(targets), lethal, [](double, std::vector<Target> const&, std::size_t, std::size_t, double, CastClock const&) { });
    }

    /// The own healing a second of the members beside the tank together, while the party deals \a damage a second and would deal \a d1 on
    /// one creature.
    inline double OwnHealing(double damage, double d1)
    {
        return damage <= 0.0 || d1 <= 0.0 ? 0.0 : OWN_OTHER * d1 * std::pow(damage / d1, OWN_OTHER_EXP);
    }

    // The least and the most `TankKit::ReachAt` makes of a tank's reach.
    constexpr double REACH_FLOOR = 0.45;
    constexpr double REACH_TOP = 1.25;

    /// What a tank of one specialization makes of the damage its creatures' rows give, one row of `bot_gather_tank`. The entry rows are every
    /// tank's: what armor, avoidance, shields and deferral do to them is here and nowhere else.
    struct TankKit
    {
        double Raw = 1.0;           // its damage after armor and avoidance, before its absorbs, over the rows'
        double Reach = 0.0;         // its health lost over the rows' damage
        double HealTaken = 0.0;     // its own healing, overhealing included: of the rows' damage (Death Strike),
        double HealDealt = 0.0;     // of the party's damage (Leech),
        double HealHealth = 0.0;    // and of its maximum health a second (a heal on a cooldown)
        double Spread = 0.0;        // the deviation over 5 s of one creature's part of its loss less the healing, over that part's mean
        double ReachSlope = 0.0;    // `ReachAt`'s growth over the damage a second (after armor) in units of its maximum health; 0: none
        double DrawShare = DRAW_TANK_SHARE;     // of the rows' damage, what the creatures it draws deal it until the stand (no part of the row)

        /// The factor on Reach while \a rows damage a second comes to a tank of \a maxHealth: its shields and its deferral take a part that grows
        /// less than the damage does, so more of a heavy fight reaches its health than of a light one. Reach is that of the mean fight.
        double ReachAt(double rows, double maxHealth) const
        {
            return maxHealth <= 0.0 || ReachSlope <= 0.0 ? 1.0 : std::clamp(REACH_FLOOR + ReachSlope * Raw * rows / maxHealth, REACH_FLOOR, REACH_TOP);
        }

        double Healing(double rows, double damage, double maxHealth) const { return HealTaken * rows + HealDealt * damage + HealHealth * maxHealth; }
    };

    /// The mean of the square of what a value of mean \a mean and deviation \a deviation (normally distributed) is above 0.
    inline double BeyondSquared(double mean, double deviation)
    {
        if (deviation <= 0.0)
            return mean > 0.0 ? mean * mean : 0.0;
        double const z = mean / deviation;
        return (mean * mean + deviation * deviation) * 0.5 * std::erfc(-z / std::sqrt(2.0))
            + mean * deviation * std::exp(-0.5 * z * z) / std::sqrt(2.0 * std::acos(-1.0));
    }

    /// Maximum health an aura gives a member (Vampiric Blood) until \a EndSec: \a Health of the maximum it has now. At its end the health goes with the
    /// maximum: by the same amount when it was a flat one, else in proportion (\a Scales).
    struct HealthRaise { double EndSec = 0.0; double Health = 0.0; bool Scales = false; };

    /// One living member: its health now and at most, the part of the raw incoming that reaches it (of the tank's, or of what
    /// all others take), its own healing over `OwnHealing`'s or its kit's, the kit of a tank (`Reach` stands for the kit's; of another member only `Spread` counts), its part of the
    /// party's chances of a death (their sum over the fight), and the second at which the party's pass `Fight::MaxChance` when its own part is
    /// the largest (else -1). \a Raises: what auras that end add to its maximum now.
    struct Body { bool Tank = false; double Pool = 0.0; double MaxPool = 0.0; double Reach = 0.0; double Own = 1.0; TankKit Kit; double Deaths = 0.0; double Survival = -1.0;
        std::vector<HealthRaise> Raises; };

    /// Takes the raises that ended by \a t from \a body: its maximum is the one it has without them from then on.
    inline void EndRaises(Body& body, double t)
    {
        for (HealthRaise& raise : body.Raises)
        {
            if (raise.Health <= 0.0 || t < raise.EndSec || raise.Health >= body.MaxPool)
                continue;
            double const left = body.MaxPool - raise.Health;
            if (raise.Scales)
                body.Pool *= left / body.MaxPool;
            else if (body.Pool > 0.0)
                body.Pool = std::max(1.0, body.Pool - raise.Health);
            body.MaxPool = left;
            body.Pool = std::min(body.Pool, body.MaxPool);
            raise.Health = 0.0;
        }
    }

    /// The chance of a death over a time whose chances a second add up to \a deaths.
    inline double DeathChance(double deaths) { return 1.0 - std::exp(-deaths); }

    /// Whether a pack is fought on beside a boss: \a with, the chances of a death added up from the boss's arrival or before until the pack is dead,
    /// \a tank the tank's part of them, and \a without, those of the boss alone over the same seconds. The boss is fought either way, and its rows
    /// hold all it deals to a party that does not answer its casts: what counts against \a limit is what the pack adds, and the tank's whole part.
    inline double AddedChance(double with, double without) { return with <= without ? 0.0 : DeathChance(with - without); }
    inline bool BossTakesPack(double with, double tank, double without, double limit)
    {
        return std::isfinite(without) && AddedChance(with, without) <= limit && DeathChance(tank) <= limit;
    }

    /// The seconds the deaths cost that one fight adds (\a with, \a tank the tank's part) over the fights it stands for (\a without, \a tankWithout).
    inline double AddedCostSec(double with, double tank, double without, double tankWithout)
    {
        return PAST_LIMIT_SEEN * (AddedChance(with, without) * FIRST_DEATH_SEC + AddedChance(tank, tankWithout) * (TANK_DEATH_SEC - FIRST_DEATH_SEC));
    }

    /// Whether a pack is worth its danger beside a boss that `BossTakesPack` refuses: \a savedSec, what the one fight saves over the pack's own and the boss
    /// after it, against what the pack adds (`AddedCostSec`). \a tankWithout: the tank's part of \a without; what the pack adds to it stays under
    /// WORTH_TANK_CHANCE.
    inline bool WorthBesideBoss(double with, double tank, double without, double tankWithout, double savedSec)
    {
        return std::isfinite(with) && std::isfinite(without) && AddedChance(tank, tankWithout) <= WORTH_TANK_CHANCE
            && AddedCostSec(with, tank, without, tankWithout) <= savedSec;
    }

    /// The chances added up behind the chance of a death \a chance.
    inline double DeathsOf(double chance) { return chance < 1.0 ? -std::log1p(-chance) : std::numeric_limits<double>::infinity(); }

    /// Whether packs of the route are fought as one fight that \a limit alone refuses: \a with, the chances of a death added up over that fight,
    /// \a tank the tank's part of them, \a apart, those of each pack's own fight added up, and \a worst, those of the most dangerous of these. What
    /// counts is what the one fight adds. The bound on the whole keeps two fights the party comes through from becoming one it may not: a pack that
    /// passes the bound alone is fought past it either way, and to leave the others for later only makes the way longer. \a scale: of the bounds,
    /// what a wipe left of them; it is in \a limit already.
    inline bool TakesTogether(double with, double tank, double apart, double worst, double limit, double scale)
    {
        double const whole = BESIDE_WHOLE_CHANCE * scale;
        return std::isfinite(with) && AddedChance(with, apart) <= BESIDE_ADDED_CHANCE * scale && DeathChance(tank) <= limit
            && (DeathChance(with) <= whole || DeathChance(worst) > whole);
    }

    /// Whether a gather past the \a limit is taken all the same: one of its packs passes the limit alone (\a worst), so the party fights past it
    /// whichever way the route is cut, and the gather adds next to nothing (`TakesTogether`). A gather of packs that each hold the limit is cut.
    inline bool GathersPastLimit(double with, double tank, double apart, double worst, double limit, double scale)
    {
        return DeathChance(worst) > limit && TakesTogether(with, tank, apart, worst, limit, scale);
    }

    /// Whether one fight of packs the route takes either way is worth its danger: \a withSec, its seconds to the kill, against \a apartSec, those of the
    /// packs' own fights and the walks between them. The other arguments are `TakesTogether`'s, \a tankApart the tank's part of \a apart: the tank's own
    /// part stays under WORTH_TANK_CHANCE, since its death is seldom the only one.
    inline bool WorthTogether(double with, double tank, double apart, double tankApart, double withSec, double apartSec, double scale)
    {
        return std::isfinite(with) && DeathChance(tank) <= WORTH_TANK_CHANCE * scale && DeathChance(with) <= WORTH_WHOLE_CHANCE * scale
            && AddedCostSec(with, tank, apart, tankApart) <= (apartSec - withSec) * scale;
    }

    /// Whether a second of a fight shows what the party deals to \a fighting creatures: from the first in which they stand on the tank (\a stacked)
    /// until another joins (\a before: how many fought a second ago). The seconds in between count wherever the creatures are: casters that stay
    /// behind and members on their way to them are part of what a stand of so many gives. \a stood: the second before showed it.
    constexpr bool ShowsStand(bool stood, bool stacked, std::size_t fighting, std::size_t before)
    {
        return fighting && (stacked || (stood && fighting <= before));
    }

    /// The chance a second that \a body, one of \a others members beside the tank or the tank, dies while it loses \a loss health a second with
    /// \a deviation over 5 s and \a healing answers it (its own and the others').
    inline double DeathsPerSec(Body const& body, double loss, double healing, double deviation, std::size_t others)
    {
        if (body.Pool < -POOL_DEFICIT * body.MaxPool)
            return std::numeric_limits<double>::infinity();
        double const pool = std::max(body.Pool, POOL_FLOOR * body.MaxPool);
        return (body.Tank ? TANK_DEATHS : OTHER_DEATHS / double(std::max<std::size_t>(others, 1))) * BeyondSquared(std::max(0.0, loss - healing), deviation) / (pool * pool);
    }

    /// The least health of a member other than the tank: a spike of that size alone takes a whole pool.
    inline double LethalSpike(std::vector<Body> const& bodies)
    {
        double least = 0.0;
        for (Body const& body : bodies)
            if (!body.Tank && (least <= 0.0 || body.MaxPool < least))
                least = body.MaxPool;
        return least;
    }

    /// Whether two of \a targets whose casts strike every member at once stand in the fight together, and their two spikes take
    /// PARTY_SPIKE_POOLS times \a pool (the least maximum health of a member other than the tank). The one there first is gone when the party,
    /// with \a d1 damage a second on it alone, has it dead before the other arrives. Two of one `Target::Pack` meet in every pull that takes them,
    /// so no choice of the gather parts them: the projection of the healing decides about their pack.
    inline bool PartySpikesMeet(std::vector<Target> const& targets, double pool, double d1)
    {
        for (std::size_t i = 0; i < targets.size(); ++i)
            for (std::size_t j = i + 1; j < targets.size(); ++j)
            {
                if (targets[i].Pack && targets[i].Pack == targets[j].Pack)
                    continue;
                if (targets[i].PartySpike <= 0.0 || targets[j].PartySpike <= 0.0 || targets[i].PartySpike + targets[j].PartySpike < PARTY_SPIKE_POOLS * pool)
                    continue;
                bool const inOrder = targets[i].ArriveSec <= targets[j].ArriveSec;
                Target const& there = targets[inOrder ? i : j];
                Target const& comes = targets[inOrder ? j : i];
                if (d1 <= 0.0 || there.ArriveSec + there.Health / d1 > comes.ArriveSec)
                    return true;
            }
        return false;
    }

    /// One second of a projected fight as one member meets it, in health: what reaches it, what of that the healing answers, and the deviation of its loss over 5 s.
    struct MemberSecond { double Loss = 0.0; double Healed = 0.0; double Deviation = 0.0; };

    /// ... and as its tank does. \a Spare: the healing a second that no member's loss needs (negative: what is missing). \a Members: every living member's, in
    /// the order of the bodies.
    struct TankSecond : MemberSecond { double Spare = 0.0; std::vector<MemberSecond> Members; };

    /// The least health, % of its maximum, that the member \a body has while a redirect hands it \a share of what reaches the tank for \a seconds of
    /// \a ahead, from \a health of \a maxHealth on: its own loss as the healing answers it, of the handed damage what the healing has to spare, and the
    /// deviation of both once. It loses nothing in its first \a immuneSec. Of the spare healing it gets SPARE_SHARE: the others' losses come at the same
    /// moments. \a aimed: what is known to come at the member itself beyond its part of \a ahead (casts at it, the ground it stands on).
    inline constexpr double SPARE_SHARE = 0.5;
    inline double RedirectLeavesPct(std::vector<TankSecond> const& ahead, std::size_t body, double share, std::size_t seconds, std::size_t immuneSec, double health, double maxHealth,
        double aimed = 0.0)
    {
        if (maxHealth <= 0.0)
            return 0.0;
        double lost = std::max(0.0, aimed), squares = 0.0, least = health - lost;
        for (std::size_t second = immuneSec; second < std::min(seconds, ahead.size()); ++second)
        {
            TankSecond const& at = ahead[second];
            if (body >= at.Members.size())
                break;
            MemberSecond const& own = at.Members[body];
            double const handed = at.Loss * share, scatter = at.Deviation * share;
            lost += std::max(0.0, own.Loss - own.Healed) + handed - std::clamp(handed + (at.Spare > 0.0 ? at.Spare * SPARE_SHARE : at.Spare), 0.0, handed);
            // A deviation over SPIKE_SEC as the blows of one second make it: they add up by their squares.
            squares += double(SPIKE_SEC) * (own.Deviation * own.Deviation + scatter * scatter);
            least = std::min(least, health - lost - std::sqrt(squares));
        }
        return least * 100.0 / maxHealth;
    }

    /// Steps \a fight for its members: each creature alive
    /// and arrived hits the members at its rates (`Target::Drawn`: the tank at its kit's `DrawShare` of them until the stand). A member's
    /// own healing answers its loss first: `OwnHealing` of the damage on the creatures in reach, and DRAW_OWN_SHARE of what the
    /// drawn ones add to it at the stand. The rest is the need the healing answers, and what it misses empties the members' pools in
    /// proportion to their need; capacity to spare fills them in proportion to the health they miss. The members' `DeathsPerSec` add up over
    /// the fight. Returns the member with the largest part of them at the second their chance passes `Fight::MaxChance`, -1 when it stays
    /// under it; \a walked: the kill as `Simulate` gives it; \a tankSeconds: the fight second by second at the tank.
    inline int Step(Fight const& fight, std::vector<Target> targets, std::vector<Body>& bodies, SimResult* walked = nullptr, std::vector<TankSecond>* tankSeconds = nullptr)
    {
        int first = -1;
        double deaths = 0.0;
        std::size_t const others = std::max<std::size_t>(1, std::count_if(bodies.begin(), bodies.end(), [](Body const& b) { return !b.Tank; }));
        auto const drawer = std::find_if(bodies.begin(), bodies.end(), [](Body const& b) { return b.Tank; });
        double const drawShare = drawer != bodies.end() ? drawer->Kit.DrawShare : DRAW_TANK_SHARE;
        std::vector<double> need(bodies.size()), loss(bodies.size()), own(bodies.size()), reached(bodies.size());
        SimResult const result = Walk(fight, std::move(targets), LethalSpike(bodies),
            [&](double t, std::vector<Target> const& creatures, std::size_t alive, std::size_t reach, double pace, CastClock const& casts)
        {
            bool const draws = t < fight.DrawSec;
            double tankRate = 0.0, otherRate = 0.0, tankSquares = 0.0, otherSquares = 0.0;
            for (Target const& target : creatures)
            {
                if (target.Health <= 0.0 || target.ArriveSec > t)
                    continue;
                double const tank = target.Tank * target.Enraged() * (draws && target.Drawn ? drawShare : 1.0), other = target.Other * target.Enraged();
                tankRate += tank;
                otherRate += other;
                tankSquares += tank * tank;
                double const scatter = other * (target.Boss ? BOSS_SCATTER : target.Scatter);
                otherSquares += scatter * scatter;
            }

            double const damage = fight.D1 * pace;
            double ownOthers = OwnHealing(damage, fight.D1) / double(others);
            if (alive != reach)
                ownOthers += DRAW_OWN_SHARE * (OwnHealing(fight.D1 * Pace(fight, alive, 0.0), fight.D1)
                    - OwnHealing(fight.D1 * Pace(fight, reach, 0.0), fight.D1)) / double(others);
            double needSum = 0.0, missing = 0.0;
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                EndRaises(bodies[i], t);
                reached[i] = bodies[i].Reach * (bodies[i].Tank ? bodies[i].Kit.ReachAt(tankRate, bodies[i].MaxPool) : 1.0);
                loss[i] = (bodies[i].Tank ? tankRate : otherRate) * reached[i] + (bodies[i].Tank ? casts.TankLoss() : casts.OtherLoss());
                own[i] = (bodies[i].Tank ? bodies[i].Kit.Healing(tankRate, reach ? damage : 0.0, bodies[i].MaxPool) : ownOthers) * bodies[i].Own;
                need[i] = std::max(0.0, loss[i] - own[i]);
                missing += bodies[i].MaxPool - bodies[i].Pool;
                needSum += need[i];
            }
            double const heal = (fight.OomSec >= 0.0 && t > fight.OomSec ? fight.AfterOom : fight.Heal) * (1.0 - casts.Controlled())
                * (t < fight.WalkSec ? BESIDE_WALK_HEAL : 1.0);
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                Body& body = bodies[i];
                double const given = heal < needSum ? heal * need[i] / needSum
                    : need[i] + (missing > 0.0 ? (heal - needSum) * (body.MaxPool - body.Pool) / missing : 0.0);
                body.Pool = std::min(body.MaxPool, body.Pool + (own[i] + given - loss[i]) * SIM_STEP_SEC);
                double const answered = own[i] + (heal < needSum ? given : need[i]);
                double const cast = body.Tank ? casts.TankLoss() : casts.OtherLoss();
                double const deviation = body.Kit.Spread * std::sqrt((body.Tank ? tankSquares : otherSquares) * reached[i] * reached[i] + cast * cast);
                if (tankSeconds)
                {
                    std::size_t const second = std::size_t(t);
                    if (tankSeconds->size() <= second)
                        tankSeconds->resize(second + 1);
                    TankSecond& at = (*tankSeconds)[second];
                    at.Members.resize(bodies.size());
                    if (!i)
                        at.Spare += (heal - needSum) * SIM_STEP_SEC;
                    auto const add = [&](MemberSecond& to)
                    {
                        to.Loss += loss[i] * SIM_STEP_SEC;
                        to.Healed += std::min(answered, loss[i]) * SIM_STEP_SEC;
                        to.Deviation += deviation * SIM_STEP_SEC;
                    };
                    add(at.Members[i]);
                    if (body.Tank)
                        add(at);
                }
                double const now = DeathsPerSec(body, loss[i], answered, deviation, others) * SIM_STEP_SEC;
                body.Deaths += now;
                deaths += now;
            }
            if (first < 0 && DeathChance(deaths) > fight.MaxChance)
            {
                first = int(std::max_element(bodies.begin(), bodies.end(), [](Body const& a, Body const& b) { return a.Deaths < b.Deaths; }) - bodies.begin());
                bodies[std::size_t(first)].Survival = t;
            }
        });
        if (walked)
            *walked = result;
        return first;
    }

    /// What a fight shows about the healing the members can give one another. That healing never exceeds what they lost, so a
    /// fight they came through at full health shows only what it asked for: a lower bound. A limit shows in a window of
    /// HEAL_WINDOW seconds in which it answered less than SHORT_SHARE of the need while the members were hurt.
    class HealingSeen
    {
    public:
        static constexpr std::size_t HEAL_WINDOW = 20;
        static constexpr double SHORT_SHARE = 0.9;
        static constexpr double HURT_PCT = 80.0;

        /// One second: the healing the members got from one another, their loss less their own healing, their mean health.
        void Add(double healing, double need, double meanPct)
        {
            _window.push_back({ healing, need, meanPct });
            _sum.Healing += healing;
            _sum.Need += need;
            _sum.MeanPct += meanPct;
            if (_window.size() > HEAL_WINDOW)
            {
                _sum.Healing -= _window.front().Healing;
                _sum.Need -= _window.front().Need;
                _sum.MeanPct -= _window.front().MeanPct;
                _window.pop_front();
            }
            if (_window.size() < HEAL_WINDOW)
                return;
            double const n = double(HEAL_WINDOW);
            _peak = std::max(_peak, _sum.Healing / n);
            if (_sum.Healing < SHORT_SHARE * _sum.Need && _sum.MeanPct / n < HURT_PCT)
                _limit = std::max(_limit, _sum.Healing / n);
        }

        double Peak() const { return _peak; }      // the most healing a second over a window: at least this much is possible
        double Limit() const { return _limit; }    // the most over a window that fell short of the need; negative when none did

        /// The healing a second the fight teaches a model that holds \a capacity: negative when it teaches nothing.
        double Teaches(double capacity) const
        {
            if (_peak > capacity)
                return _peak;
            return _limit;
        }

    private:
        struct Second { double Healing = 0.0; double Need = 0.0; double MeanPct = 0.0; };
        std::deque<Second> _window;
        Second _sum;
        double _peak = 0.0;
        double _limit = -1.0;
    };

    /// Where a fight of \a fighting joined by \a next is projected (`BotGatherCapacity::FitsBeside`): where the creatures
    /// already fought are, else at \a place, else where \a next stands. Empty when \a next holds nothing to ask about.
    template <class Spot, class Unit>
    std::optional<Spot> FightPlace(std::vector<Unit*> const& fighting, std::vector<Unit*> const& next, Spot const* place)
    {
        if (next.empty())
            return std::nullopt;
        if (!fighting.empty())
            return Spot(fighting.front()->GetPosition());
        return place ? *place : Spot(next.back()->GetPosition());
    }

    /// The creatures of a gather in the order its plan has them (`BotPatrolOrders::PlacesOf` reads the last place first): those the party fights
    /// already, then the ones brought to them. The fight is where the last pack is, or back where the running fight is when a patrol comes there.
    template <class Unit>
    std::vector<Unit*> PlanOrder(std::vector<Unit*> const& fighting, std::vector<Unit*> const& next)
    {
        std::vector<Unit*> out(fighting);
        for (Unit* const unit : next)
            if (std::find(out.begin(), out.end(), unit) == out.end())
                out.push_back(unit);
        return out;
    }

    /// Creatures that come together or not at all, with their chance and their number among the groups.
    struct Joining
    {
        double Chance = 0.0;
        std::size_t Number = 0;
    };

    /// The mean of \a chance(who comes: one flag per group's number) over who comes. A group nearly certain either way is taken as
    /// that, and only the JOIN_BRANCHES least certain ones are weighed both ways: the others come when that is the likelier.
    constexpr double JOIN_CERTAIN = 0.95;
    constexpr std::size_t JOIN_BRANCHES = 3;
    template <class Chance>
    double ExpectedChance(std::vector<Joining> const& groups, Chance&& chance)
    {
        std::vector<bool> comes(groups.size(), false);
        std::vector<Joining> open;
        for (Joining const& group : groups)
            if (group.Chance >= JOIN_CERTAIN)
                comes[group.Number] = true;
            else if (group.Chance > 1.0 - JOIN_CERTAIN)
                open.push_back(group);
        std::stable_sort(open.begin(), open.end(), [](Joining const& a, Joining const& b) { return std::fabs(a.Chance - 0.5) < std::fabs(b.Chance - 0.5); });
        for (std::size_t i = JOIN_BRANCHES; i < open.size(); ++i)
            comes[open[i].Number] = open[i].Chance >= 0.5;
        open.resize(std::min(open.size(), JOIN_BRANCHES));
        double mean = 0.0;
        for (std::size_t mask = 0; mask < (std::size_t(1) << open.size()); ++mask)
        {
            double weight = 1.0;
            for (std::size_t i = 0; i < open.size(); ++i)
            {
                bool const in = (mask >> i) & 1;
                comes[open[i].Number] = in;
                weight *= in ? open[i].Chance : 1.0 - open[i].Chance;
            }
            mean += weight * chance(comes);
        }
        return mean;
    }
}

#endif // TRINITYCORE_BOT_GATHER_PROJECTION_H
