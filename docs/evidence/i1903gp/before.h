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

#include "BotGatherCasts.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <utility>
#include <vector>

/// The arithmetic of `BotGatherCapacity`'s projected fight, free of units so the offline tests and the replays of recorded
/// gathers run the server's own code: how long the party needs for a set of creatures, which member's pool ends first, and
/// what a fight shows about the healing the party can give.
///
/// One clock: second 0 is the first creature of the gather fighting. A creature is in the fight from its `ArriveSec`, the
/// gathered pack stands at `Fight::DrawSec`, and the party's area damage, haste and major cooldowns start there. `Simulate`
/// and `Step` walk the same fight (`Walk`), so their kill times differ by the margin alone.
namespace BotGatherProjection
{
    constexpr double FOCUS_SHARE = 0.3;     // the strikes' part of the party's damage, on the creature with the most health
    // The fight is projected KILL_MARGIN times as long as the party's damage makes it; past SIM_HORIZON_SEC of the party's own
    // pace after the stand it counts as not killed. The tank's pool must hold TANK_BURST_SEC of its mean loss.
    constexpr double KILL_MARGIN = 1.5;
    constexpr double TANK_BURST_SEC = 2.4;
    // The share of the stand's loss the tank takes from the creatures it draws until the stand: they run after it, and its
    // Stagger pays out later.
    constexpr double DRAW_TANK_SHARE = 0.35;
    // The members' own healing (Leech, talents, brews, the healer's spells on itself) follows the damage the party deals, not the
    // loss it answers: the tank's is OWN_TANK of that damage, the others' together OWN_OTHER of the damage on one creature times
    // the damage over that to the OWN_OTHER_EXP, overhealing included (at full health it is lost). Until the stand it gives
    // DRAW_OWN_SHARE of the stand's.
    constexpr double OWN_TANK = 0.095;
    constexpr double OWN_OTHER = 0.135;
    constexpr double OWN_OTHER_EXP = 0.75;
    constexpr double DRAW_OWN_SHARE = 0.35;

    constexpr uint32 SPIKE_SEC = 5;
    // Several creatures of one entry seldom land their spikes on the same member within one SPIKE_SEC: each further one adds this
    // part of a spike to the worst window of a fight, where the entry's row holds none of its own.
    constexpr double SPIKE_STACK = 0.18;
    constexpr double SIM_STEP_SEC = 0.5;
    constexpr double SIM_HORIZON_SEC = 300.0;
    constexpr double LUST_BONUS = 0.3;
    constexpr double LUST_SEC = 40.0;
    // The damage dealers' major cooldowns: while all of a party's run its damage on the same creature count is 1 + BURST_GAIN
    // times that with none; the fitted curve holds their mean share BURST_MEAN. The ready ones go out at the stand for
    // BURST_SEC; after that each returns on its own time (`BurstPlan`).
    constexpr double BURST_GAIN = 1.0;
    constexpr double BURST_MEAN = 0.34;
    constexpr double BURST_SEC = 20.0;

    /// The most a member loses within SPIKE_SEC to \a n creatures of one entry, one of which takes \a spike alone and each further
    /// one adds the part \a stack of it.
    inline double WindowSpike(double spike, std::size_t n, double stack = SPIKE_STACK) { return n ? spike * (1.0 + stack * double(n - 1)) : 0.0; }

    inline double AoeFactor(double n, double exp) { return n <= 1.0 ? std::max(n, 0.0) : std::pow(n, exp); }

    /// One creature of a projected fight: its health, its raw damage a second on the tank and on the other members, the
    /// spike it takes from one member alone, the second after the first creature fights at which it is in the fight (0 = drawn first), the seconds it then
    /// fights before its first spike, and whether the tank draws it. A drawn creature hits the tank at DRAW_TANK_SHARE and is
    /// out of the party's reach until the stand; one the party already fights is in reach from its arrival at its full rates. Its rates hold no
    /// damage of its interruptible casts: \a Casts are walked one by one (`CastClock`). \a MaxHealth bounds what a heal gives back. \a SpikeStack: `WindowSpike`'s.
    struct Target { double Health = 0.0; uint32 Entry = 0; double Tank = 0.0; double Other = 0.0; double Spike = 0.0; double ArriveSec = 0.0; double SpikeFromSec = 0.0; bool Drawn = true; double MaxHealth = 0.0; std::vector<EnemyCast> Casts; double SpikeStack = SPIKE_STACK; };

    /// The party's major cooldowns in a projected fight: the ready ones run through the first BURST_SEC of the stand, the others
    /// count nothing there; after it all of them count at their mean share, since they return at different times. Before the
    /// stand the fitted curve holds.
    struct BurstPlan
    {
        double Gain = 0.0;      // BURST_GAIN times the share of three damage dealers that know one
        double Ready = 0.0;     // of those, the share ready at the stand

        /// The damage \a sec after the stand (negative: before it) over the fitted curve's.
        double At(double sec) const
        {
            return sec < 0.0 ? 1.0 : (1.0 + Gain * (sec < BURST_SEC ? Ready : BURST_MEAN)) / (1.0 + Gain * BURST_MEAN);
        }
    };

    /// Whether \a target is struck before \a other: a creature whose spike alone takes \a lethal health (a member's whole pool)
    /// first, then, while \a casters (more cast than the party can answer), one with interruptible casts, then the one with
    /// the most health.
    inline bool StruckBefore(Target const& target, Target const& other, double lethal, bool casters = false)
    {
        bool const a = lethal > 0.0 && target.Spike >= lethal, b = lethal > 0.0 && other.Spike >= lethal;
        if (a != b)
            return a;
        if (casters && target.Casts.empty() != other.Casts.empty())
            return !target.Casts.empty();
        return target.Health > other.Health;
    }

    struct Fight
    {
        double DrawSec = 0.0;       // from the first creature fighting to the gathered pack's stand
        double D1 = 0.0;            // the party's damage a second on one creature
        double AoeExp = 0.0;        // on n of them it is n^AoeExp times that
        bool Lust = false;
        BurstPlan Burst;
        double Heal = 0.0;          // what the members can give one another a second, until OomSec (-1: it holds), then AfterOom
        double OomSec = -1.0;
        double AfterOom = 0.0;
        double Margin = KILL_MARGIN;    // the times longer `Step` projects the kill to take
        CastAnswer Answer;          // the party's interrupts and stops
    };

    struct SimResult
    {
        double KillSec = SIM_HORIZON_SEC;   // from the first creature fighting: the draw is part of it
        bool Killed = false;
        double DamageStart = 0.0;           // the damage a second when the most creatures first stand in the party's reach
        CastCount Casts;                    // what became of the interruptible casts
    };

    /// The party's damage on \a n creatures in reach over its damage on one, \a sinceStand seconds of the party's own pace after
    /// the stand (negative: before it, without the haste and the major cooldowns).
    inline double Pace(Fight const& fight, std::size_t n, double sinceStand)
    {
        return AoeFactor(double(n), fight.AoeExp) * (fight.Lust && sinceStand >= 0.0 && sinceStand < LUST_SEC ? 1.0 + LUST_BONUS : 1.0)
            * fight.Burst.At(sinceStand);
    }

    /// Walks \a fight, its kill \a margin times as long as the party's damage makes it. Each step \a members(second, creatures,
    /// how many are in the fight, how many of them in the party's reach, the damage over the one creature's, the casts) is asked while a
    /// creature is in the fight, then the party's damage falls on those in reach: FOCUS_SHARE on the one `StruckBefore` names,
    /// the rest spread evenly. The fight is not killed while a creature has yet to arrive.
    template <class Members>
    SimResult Walk(Fight const& fight, std::vector<Target> targets, double lethal, double margin, Members&& members)
    {
        SimResult r;
        std::size_t most = 0;
        CastClock casts(fight.Answer, fight.DrawSec);
        for (double t = 0.0; t < fight.DrawSec + SIM_HORIZON_SEC * margin; t += SIM_STEP_SEC)
        {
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
                ++left;
                if (target.ArriveSec <= t)
                    ++alive;
                if (!inReach(target))
                    continue;
                ++reach;
                if (struck == targets.size() || StruckBefore(target, targets[struck], lethal, castersFirst))
                    struck = i;
            }
            if (!left)
            {
                r.Killed = true;
                r.KillSec = t;
                break;
            }
            if (!alive)
                continue;
            double const pace = Pace(fight, reach, (t - fight.DrawSec) / margin) * (1.0 - casts.Controlled());
            members(t, targets, alive, reach, pace, casts);
            if (!reach)
                continue;
            if (reach > most)
            {
                most = reach;
                r.DamageStart = fight.D1 * pace;
            }
            double const damage = fight.D1 / margin * pace;
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(reach) * SIM_STEP_SEC;
            for (Target& target : targets)
                if (inReach(target))
                    target.Health -= spread;
            if (targets[struck].Health > 0.0)
                targets[struck].Health -= damage * FOCUS_SHARE * SIM_STEP_SEC;
        }
        return r;
    }

    /// The kill time of \a fight at the party's own pace; \a lethal: the health a spike must take to be struck first.
    inline SimResult Simulate(Fight const& fight, std::vector<Target> targets, double lethal = 0.0)
    {
        return Walk(fight, std::move(targets), lethal, 1.0, [](double, std::vector<Target> const&, std::size_t, std::size_t, double, CastClock const&) { });
    }

    /// The own healing a second of the tank, or of the other members together, while the party deals \a damage a second and
    /// would deal \a d1 on one creature.
    inline double OwnHealing(bool tank, double damage, double d1)
    {
        if (damage <= 0.0 || d1 <= 0.0)
            return 0.0;
        return tank ? OWN_TANK * damage : OWN_OTHER * d1 * std::pow(damage / d1, OWN_OTHER_EXP);
    }

    /// One living member: its health now and at most, the part of the raw incoming that reaches it (of the tank's, or of what
    /// all others take), its own healing over `OwnHealing`'s, and the second its pool ends (-1: it lives).
    struct Body { bool Tank = false; double Pool = 0.0; double MaxPool = 0.0; double Reach = 0.0; double Own = 1.0; double Survival = -1.0; };

    /// The least health of a member other than the tank: a spike of that size alone takes a whole pool.
    inline double LethalSpike(std::vector<Body> const& bodies)
    {
        double least = 0.0;
        for (Body const& body : bodies)
            if (!body.Tank && (least <= 0.0 || body.MaxPool < least))
                least = body.MaxPool;
        return least;
    }

    /// The health a member other than the tank must have for the next SPIKE_SEC: the largest `WindowSpike` of an entry alive, which
    /// holds the member's loss to that entry, and its \a restLoss a second to the others, less its \a own healing a second and
    /// its \a healShare a second of the healing from the others. A spike reaches every member at once: the share is what is left
    /// of that healing when all of them need it.
    inline double SpikeLine(double spike, double restLoss, double own, double healShare)
    {
        return std::max(0.0, spike + SPIKE_SEC * (restLoss - own - healShare));
    }

    /// Steps \a fight for its members, the kill `Fight::Margin` times as long as the party's damage makes it: each creature alive
    /// and arrived hits the members at its rates (`Target::Drawn`: the tank at DRAW_TANK_SHARE of them until the stand). A member's
    /// own healing answers its loss first: `OwnHealing` of the damage on the creatures in reach, and DRAW_OWN_SHARE of what the
    /// drawn ones add to it at the stand. The rest is the need the healing answers, and what it misses empties the members' pools in
    /// proportion to their need; capacity to spare fills them in proportion to the health they miss. A member ends when its pool no
    /// longer holds a burst (the tank TANK_BURST_SEC of its loss, another member `SpikeLine`). Returns the first member whose pool
    /// ends (its `Survival` holds the second), -1 when all live; \a walked: the kill as `Simulate` gives it, at the margin.
    inline int Step(Fight const& fight, std::vector<Target> targets, std::vector<Body>& bodies, SimResult* walked = nullptr)
    {
        int first = -1;
        std::size_t const others = std::max<std::size_t>(1, std::count_if(bodies.begin(), bodies.end(), [](Body const& b) { return !b.Tank; }));
        std::vector<double> need(bodies.size()), loss(bodies.size()), own(bodies.size());
        SimResult const result = Walk(fight, std::move(targets), LethalSpike(bodies), fight.Margin,
            [&](double t, std::vector<Target> const& creatures, std::size_t alive, std::size_t reach, double pace, CastClock const& casts)
        {
            bool const draws = t < fight.DrawSec;
            double tankRate = 0.0, otherRate = 0.0;
            // Per entry its creatures that can land their spike within the window.
            std::vector<std::pair<Target const*, std::size_t>> spikes;
            for (Target const& target : creatures)
            {
                if (target.Health <= 0.0 || target.ArriveSec > t)
                    continue;
                tankRate += target.Tank * (draws && target.Drawn ? DRAW_TANK_SHARE : 1.0);
                otherRate += target.Other;
                if (target.ArriveSec + target.SpikeFromSec >= t + SPIKE_SEC)
                    continue;
                auto const known = std::find_if(spikes.begin(), spikes.end(), [&](auto const& s) { return s.first->Entry == target.Entry; });
                if (known == spikes.end())
                    spikes.push_back({ &target, 1 });
                else
                {
                    ++known->second;
                    if (target.Spike > known->first->Spike)
                        known->first = &target;
                }
            }
            double spike = 0.0, spikeRate = 0.0;
            uint32 spikeEntry = 0;
            for (auto const& [target, count] : spikes)
                if (double const window = WindowSpike(target->Spike, count, target->SpikeStack); window > spike)
                {
                    spike = window;
                    spikeEntry = target->Entry;
                }
            for (Target const& target : creatures)
                if (spike > 0.0 && target.Health > 0.0 && target.ArriveSec <= t && target.Entry == spikeEntry)
                    spikeRate += target.Other;

            // The party's damage at the margin's pace is what the kill takes; the members heal from what they really deal.
            auto const ownHealing = [&](bool tank)
            {
                double const now = OwnHealing(tank, fight.D1 * pace, fight.D1);
                if (alive == reach)
                    return now;
                return now + DRAW_OWN_SHARE * (OwnHealing(tank, fight.D1 * Pace(fight, alive, 0.0), fight.D1)
                    - OwnHealing(tank, fight.D1 * Pace(fight, reach, 0.0), fight.D1));
            };
            double const ownTank = ownHealing(true), ownOthers = ownHealing(false) / double(others);
            double needSum = 0.0, tankNeed = 0.0, missing = 0.0;
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                loss[i] = (bodies[i].Tank ? tankRate : otherRate) * bodies[i].Reach + (bodies[i].Tank ? casts.TankLoss() : casts.OtherLoss());
                own[i] = (bodies[i].Tank ? ownTank : ownOthers) * bodies[i].Own;
                need[i] = std::max(0.0, loss[i] - own[i]);
                missing += bodies[i].MaxPool - bodies[i].Pool;
                needSum += need[i];
                if (bodies[i].Tank)
                    tankNeed += need[i];
            }
            double const heal = (fight.OomSec >= 0.0 && t > fight.OomSec ? fight.AfterOom : fight.Heal) * (1.0 - casts.Controlled());
            // Through a spike the tank keeps the healing its need asks for; the other members share the rest.
            double const spikeHeal = std::max(0.0, heal - tankNeed) / double(others);
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                Body& body = bodies[i];
                double const given = heal < needSum ? heal * need[i] / needSum
                    : need[i] + (missing > 0.0 ? (heal - needSum) * (body.MaxPool - body.Pool) / missing : 0.0);
                body.Pool = std::min(body.MaxPool, body.Pool + (own[i] + given - loss[i]) * SIM_STEP_SEC);
                double const line = body.Tank ? TANK_BURST_SEC * loss[i]
                    : SpikeLine(spike, loss[i] - spikeRate * body.Reach, own[i], spikeHeal);
                if (body.Pool > line || body.Survival >= 0.0)
                    continue;
                body.Survival = t;
                if (first < 0)
                    first = int(i);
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
}

#endif // TRINITYCORE_BOT_GATHER_PROJECTION_H
