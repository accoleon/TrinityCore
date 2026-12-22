// The projection of the merged tree before this branch (719aa1568cb + cf973aa8d3c), for the replays: Body.Self is a share of the loss.
#ifndef MERGED_RULES_H
#define MERGED_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <vector>

/// The arithmetic of `BotGatherCapacity`'s projected fight, free of units so the offline tests and the replays of recorded
/// gathers run the server's own code: how long the party needs for a set of creatures, which member's pool ends first, and
/// what a fight shows about the healing the party can give.
namespace BotGatherProjection
{
    constexpr double FOCUS_SHARE = 0.3;     // the strikes' part of the party's damage, on the creature with the most health
    // The fight is projected KILL_MARGIN times as long as the party's damage makes it; past SIM_HORIZON_SEC it counts as not
    // killed. The tank's pool must hold TANK_BURST_SEC of its mean loss.
    constexpr double KILL_MARGIN = 1.5;
    constexpr double TANK_BURST_SEC = 2.4;
    constexpr uint32 SPIKE_SEC = 5;
    constexpr double SIM_STEP_SEC = 0.5;
    constexpr double SIM_HORIZON_SEC = 300.0;
    constexpr double LUST_BONUS = 0.3;
    constexpr double LUST_SEC = 40.0;
    // The damage dealers' major cooldowns: while all of a party's run its damage on the same creature count is 1 + BURST_GAIN
    // times that with none; the fitted curve holds their mean share BURST_MEAN. They go out at the stand for BURST_SEC and
    // return BURST_SEC / BURST_MEAN after it (`BurstPlan`).
    constexpr double BURST_GAIN = 1.0;
    constexpr double BURST_MEAN = 0.34;
    constexpr double BURST_SEC = 20.0;

    inline double AoeFactor(double n, double exp) { return n <= 1.0 ? std::max(n, 0.0) : std::pow(n, exp); }

    /// One creature of a projected fight: its health, its raw damage a second on the tank and on the other members, its entry's
    /// spike, and the second after the first creature fights at which it is in the fight (0 = drawn first).
    struct Target { double Health = 0.0; uint32 Entry = 0; double Tank = 0.0; double Other = 0.0; double Spike = 0.0; double ArriveSec = 0.0; };

    /// The party's major cooldowns in a projected fight: the ready ones run from the stand on and again at every return, the
    /// others count nothing in the first BURST_SEC and at their mean share after it.
    struct BurstPlan
    {
        double Gain = 0.0;      // BURST_GAIN times the share of three damage dealers that know one
        double Ready = 0.0;     // of those, the share ready at the stand

        /// The damage \a sec after the stand over the fitted curve's.
        double At(double sec) const
        {
            double const running = std::fmod(sec, BURST_SEC / BURST_MEAN) < BURST_SEC ? Ready : 0.0;
            double const others = sec < BURST_SEC ? 0.0 : (1.0 - Ready) * BURST_MEAN;
            return (1.0 + Gain * (running + others)) / (1.0 + Gain * BURST_MEAN);
        }
    };

    struct SimResult
    {
        double KillSec = SIM_HORIZON_SEC;
        bool Killed = false;
        double DamageStart = 0.0;
    };

    /// The kill time from the stand: \a targets stacked from t = 0, the party's damage \a d1 on one creature times
    /// n^\a exp on n (lust while \a lust, the major cooldowns by \a burst).
    inline SimResult Simulate(std::vector<Target> targets, double d1, double exp, bool lust, BurstPlan const& burst)
    {
        SimResult r;
        double t = 0.0;
        bool first = true;
        while (t < SIM_HORIZON_SEC)
        {
            std::size_t alive = 0;
            std::size_t largest = targets.size();
            for (std::size_t i = 0; i < targets.size(); ++i)
                if (targets[i].Health > 0.0)
                {
                    ++alive;
                    if (largest == targets.size() || targets[i].Health > targets[largest].Health)
                        largest = i;
                }
            if (!alive)
            {
                r.Killed = true;
                r.KillSec = t;
                break;
            }
            double const damage = d1 * AoeFactor(double(alive), exp) * (lust && t < LUST_SEC ? 1.0 + LUST_BONUS : 1.0)
                * burst.At(t);
            if (first)
            {
                r.DamageStart = damage;
                first = false;
            }
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(alive) * SIM_STEP_SEC;
            for (Target& target : targets)
                if (target.Health > 0.0)
                    target.Health -= spread;
            if (targets[largest].Health > 0.0)
                targets[largest].Health -= damage * FOCUS_SHARE * SIM_STEP_SEC;
            t += SIM_STEP_SEC;
        }
        return r;
    }

    /// One living member: its health now and at most, the part of the raw incoming that reaches it (of the tank's, or of what
    /// all others take), the share of its loss it heals back itself, and the second its pool ends (-1: it lives).
    struct Body { bool Tank = false; double Pool = 0.0; double MaxPool = 0.0; double Reach = 0.0; double Self = 0.0; double Survival = -1.0; };

    struct Fight
    {
        double DrawSec = 0.0;       // from the first creature fighting to the stand
        double D1 = 0.0;
        double AoeExp = 0.0;
        bool Lust = false;
        BurstPlan Burst;
        double Heal = 0.0;          // what the members can give one another a second, until OomSec (-1: it holds), then AfterOom
        double OomSec = -1.0;
        double AfterOom = 0.0;
    };

    /// The health a member other than the tank must have for the next SPIKE_SEC: the largest spike of a creature alive, which
    /// holds the member's loss to that entry, and its \a restLoss a second to the others, less what it heals back itself and its
    /// \a healShare a second of the healing from the others. A spike reaches every member at once (the share is what is left of
    /// the healing when all of them need it).
    inline double SpikeLine(double spike, double restLoss, double self, double healShare)
    {
        return std::max(0.0, spike + SPIKE_SEC * restLoss);
    }

    /// Steps the fight KILL_MARGIN times as long as the party's damage makes it: the draw, then the creatures' health falls as
    /// in `Simulate`, and each creature alive and arrived hits the members at its rates. A member heals its own share of its loss
    /// back; the rest is the need the healing answers, and what it misses empties the members' pools in proportion to their need;
    /// capacity to spare fills them. A member ends when its pool no longer holds a burst (the tank TANK_BURST_SEC of its loss,
    /// another member `SpikeLine`). Returns the first member whose pool ends (its `Survival` holds the second), -1 when all live.
    inline int Step(Fight const& fight, std::vector<Target> targets, std::vector<Body>& bodies)
    {
        int first = -1;
        double const drawSec = fight.DrawSec * KILL_MARGIN;
        double const damageOne = fight.D1 / KILL_MARGIN;
        std::size_t const others = std::max<std::size_t>(1, std::count_if(bodies.begin(), bodies.end(), [](Body const& b) { return !b.Tank; }));
        std::vector<double> need(bodies.size()), loss(bodies.size());
        for (double t = 0.0; t < SIM_HORIZON_SEC * KILL_MARGIN; t += SIM_STEP_SEC)
        {
            std::size_t alive = 0, left = 0;
            std::size_t largest = targets.size();
            double tankRate = 0.0, otherRate = 0.0;
            Target const* spike = nullptr;
            for (std::size_t i = 0; i < targets.size(); ++i)
            {
                Target const& target = targets[i];
                if (target.Health <= 0.0)
                    continue;
                ++left;
                if (target.ArriveSec > t)
                    continue;
                ++alive;
                tankRate += target.Tank;
                otherRate += target.Other;
                if (largest == targets.size() || target.Health > targets[largest].Health)
                    largest = i;
                if (!spike || target.Spike > spike->Spike)
                    spike = &target;
            }
            if (!left)
                break;
            if (!alive)
                continue;
            double spikeRate = 0.0;
            for (Target const& target : targets)
                if (target.Health > 0.0 && target.ArriveSec <= t && target.Entry == spike->Entry)
                    spikeRate += target.Other;

            double needSum = 0.0, tankNeed = 0.0;
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                loss[i] = (bodies[i].Tank ? tankRate : otherRate) * bodies[i].Reach;
                need[i] = loss[i] * (1.0 - bodies[i].Self);
                needSum += need[i];
                if (bodies[i].Tank)
                    tankNeed += need[i];
            }
            double const heal = fight.OomSec >= 0.0 && t > fight.OomSec ? fight.AfterOom : fight.Heal;
            // Through a spike the tank keeps the healing its need asks for; the other members share the rest.
            double const spikeHeal = std::max(0.0, heal - tankNeed) / double(others);
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                Body& body = bodies[i];
                if (needSum > 0.0)
                    body.Pool = std::min(body.MaxPool, body.Pool + (heal - needSum) * need[i] / needSum * SIM_STEP_SEC);
                double const line = body.Tank ? TANK_BURST_SEC * loss[i]
                    : SpikeLine(spike->Spike, loss[i] - spikeRate * body.Reach, body.Self, spikeHeal);
                if (body.Pool > line || body.Survival >= 0.0)
                    continue;
                body.Survival = t;
                if (first < 0)
                    first = int(i);
            }

            if (t < drawSec)
                continue;
            double const damage = damageOne * AoeFactor(double(alive), fight.AoeExp)
                * (fight.Lust && t - drawSec < LUST_SEC * KILL_MARGIN ? 1.0 + LUST_BONUS : 1.0) * fight.Burst.At((t - drawSec) / KILL_MARGIN);
            double const spread = damage * (1.0 - FOCUS_SHARE) / double(alive) * SIM_STEP_SEC;
            for (Target& target : targets)
                if (target.Health > 0.0 && target.ArriveSec <= t)
                    target.Health -= spread;
            if (targets[largest].Health > 0.0)
                targets[largest].Health -= damage * FOCUS_SHARE * SIM_STEP_SEC;
        }
        return first;
    }
}

#endif // MERGED_RULES_H
