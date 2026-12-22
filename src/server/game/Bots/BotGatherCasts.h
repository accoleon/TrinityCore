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

#ifndef TRINITYCORE_BOT_GATHER_CASTS_H
#define TRINITYCORE_BOT_GATHER_CASTS_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

/// The casts of a projected fight, free of units: which of the casts its creatures begin the party's interrupts and stops take, and
/// what the ones that finish do. A few casters lose nearly every cast; with more of them than the interrupts come back for, the
/// casts that finish grow much faster than the number of casters. `CastClock` steps the casters and the party's cooldowns
/// together, so the count follows the casters as they die.
namespace BotGatherProjection
{
    // The share of the casts that finish although an interrupt or a stop was free for them: its member out of reach, without line
    // of sight or dead.
    constexpr double CAST_MISS = 0.1;
    // The share of an interrupt's cooldowns that meets a cast (the others come back between two casts).
    constexpr double KICK_USED = 0.8;
    // An interrupt comes this long after the cast's start (`BotKickPlan::KickHoldMs`), the healer's only this long before its end.
    constexpr double KICK_HOLD_SEC = 1.2;
    constexpr double HEALER_KICK_LEFT_SEC = 1.4;
    // A stop comes this long before the cast's end, when no interrupt took it.
    constexpr double STOP_LEFT_SEC = 1.0;
    // From an interrupt to the caster's next cast: the lockout and the script's retry.
    constexpr double RECAST_SEC = 5.0;
    // Diminishing returns: each control of a category on a creature within this of the last one's end lasts half as long, the
    // fourth none.
    constexpr double DR_RESET_SEC = 18.0;
    constexpr unsigned DR_IMMUNE = 3;
    // The damage of a finished cast counts as a rate over this time, the need the healing answers and the spike line read.
    constexpr double CAST_LOSS_SEC = 5.0;

    // The part of a finished heal that lands on the creatures in the fight: the others are out of its radius or die before its last tick.
    constexpr double HEAL_LANDS = 0.55;

    /// One interruptible cast a creature repeats.
    struct EnemyCast
    {
        double FirstSec = 0.0;      // from the creature's first second in the fight to the cast's start
        double RepeatSec = 0.0;     // from one start to the next
        double CastSec = 0.0;
        double TankDamage = 0.0;    // the health a finished one is expected to take from the tank
        double OtherDamage = 0.0;   // and from each other member
        double HealShare = 0.0;     // the share of its maximum health it gives back to each creature in the fight
        double ControlSec = 0.0;    // the seconds it is expected to take from each member

        double Worth() const { return HealShare > 0.0 ? 2.0 + HealShare : ControlSec > 0.0 ? 1.0 : 0.0; }
    };

    struct Interrupt { double CooldownSec = 15.0; double ReadySec = 0.0; bool Healer = false; };

    /// A stun, incapacitate or fear. \a FromStand: its member draws the pack and uses it only from the stand on.
    struct CastStop { double CooldownSec = 60.0; double ReadySec = 0.0; double HoldSec = 3.0; bool Area = false; bool Stun = true; bool FromStand = false; };

    /// What a party answers casts with.
    struct CastAnswer
    {
        std::vector<Interrupt> Interrupts;
        std::vector<CastStop> Stops;
    };

    struct CastCount { double Begun = 0.0; double Interrupted = 0.0; double Stopped = 0.0; double Finished = 0.0; double Healed = 0.0; };

    /// Whether \a casters living casters start casts faster than the interrupts and stops of \a answer come back.
    inline bool Overruns(std::size_t casters, CastAnswer const& answer)
    {
        double supply = 0.0;
        for (Interrupt const& interrupt : answer.Interrupts)
            supply += KICK_USED / std::max(1.0, interrupt.CooldownSec);
        for (CastStop const& stop : answer.Stops)
            supply += 1.0 / std::max(1.0, stop.CooldownSec);
        return casters >= 2 && double(casters) > supply * (KICK_HOLD_SEC + RECAST_SEC);
    }

    class CastClock
    {
    public:
        CastClock(CastAnswer answer, double standSec) : _answer(std::move(answer)), _standSec(standSec) { }

        /// One step to \a t. \a Creatures: Health, MaxHealth, ArriveSec, Casts. Finished heals go to the creatures' health.
        template <class Creatures>
        void Step(double t, double dt, Creatures& creatures)
        {
            if (_casters.size() < creatures.size())
                _casters.resize(creatures.size());
            double const fade = std::exp(-dt / CAST_LOSS_SEC);
            _tankLoss *= fade;
            _otherLoss *= fade;
            _controlLeft = std::max(0.0, _controlLeft - dt);
            std::vector<std::size_t> open;
            _living = 0;
            for (std::size_t i = 0; i < creatures.size(); ++i)
            {
                auto const& creature = creatures[i];
                if (creature.Casts.empty() || creature.Health <= 0.0 || creature.ArriveSec > t)
                    continue;
                ++_living;
                Caster& caster = _casters[i];
                if (caster.Due.empty())
                    for (EnemyCast const& cast : creature.Casts)
                        caster.Due.push_back(creature.ArriveSec + cast.FirstSec);
                if (caster.Spell < 0 && caster.FreeSec <= t)
                {
                    std::size_t const next = std::size_t(std::min_element(caster.Due.begin(), caster.Due.end()) - caster.Due.begin());
                    if (caster.Due[next] <= t)
                    {
                        caster.Spell = int(next);
                        caster.StartSec = t;
                        caster.Due[next] = t + creature.Casts[next].RepeatSec;
                        ++_count.Begun;
                    }
                }
                if (caster.Spell >= 0)
                    open.push_back(i);
            }
            auto const castOf = [&](std::size_t i) -> EnemyCast const& { return creatures[i].Casts[std::size_t(_casters[i].Spell)]; };
            auto const left = [&](std::size_t i) { return _casters[i].StartSec + castOf(i).CastSec - t; };
            std::stable_sort(open.begin(), open.end(), [&](std::size_t a, std::size_t b)
            {
                return castOf(a).Worth() != castOf(b).Worth() ? castOf(a).Worth() > castOf(b).Worth() : left(a) < left(b);
            });
            for (std::size_t const i : open)
            {
                if (left(i) <= 0.0)
                    Finish(castOf(i), 1.0, creatures, t);
                else if (t - _casters[i].StartSec >= std::min(KICK_HOLD_SEC, castOf(i).CastSec / 2.0) && Kick(t, left(i)))
                {
                    ++_count.Interrupted;
                    Finish(castOf(i), CAST_MISS, creatures, t);
                    _casters[i].FreeSec = t + RECAST_SEC;
                }
                else
                    continue;
                _casters[i].Spell = -1;
            }
            std::erase_if(open, [&](std::size_t i) { return _casters[i].Spell < 0; });
            while (std::any_of(open.begin(), open.end(), [&](std::size_t i) { return left(i) <= STOP_LEFT_SEC; }))
                if (!Stop(t, open, left, castOf, creatures))
                    break;
        }

        double TankLoss() const { return _tankLoss; }           // the health a second the finished casts take from the tank
        double OtherLoss() const { return _otherLoss; }         // and from each other member
        double Controlled() const { return std::min(1.0, _controlLeft); }   // the share of the party's actions a cast takes now
        std::size_t Living() const { return _living; }
        CastCount const& Count() const { return _count; }

        /// Whether the living casters start casts faster than all the party's interrupts and stops come back: they are then struck first.
        bool Overrun() const { return Overruns(_living, _answer); }

    private:
        struct Caster
        {
            std::vector<double> Due;
            double FreeSec = 0.0;
            double StartSec = 0.0;
            int Spell = -1;
            unsigned Controls[2] = { 0, 0 };        // by category: stun, the others
            double ControlEnd[2] = { -DR_RESET_SEC, -DR_RESET_SEC };
        };

        template <class Creatures>
        void Finish(EnemyCast const& cast, double weight, Creatures& creatures, double t)
        {
            _count.Finished += weight;
            _tankLoss += weight * cast.TankDamage / CAST_LOSS_SEC;
            _otherLoss += weight * cast.OtherDamage / CAST_LOSS_SEC;
            _controlLeft += weight * cast.ControlSec;
            if (cast.HealShare > 0.0)
                for (auto& creature : creatures)
                    if (creature.Health > 0.0 && creature.ArriveSec <= t && creature.MaxHealth > creature.Health)
                    {
                        double const gain = std::min(creature.MaxHealth - creature.Health, weight * HEAL_LANDS * cast.HealShare * creature.MaxHealth);
                        creature.Health += gain;
                        _count.Healed += gain;
                    }
        }

        bool Kick(double t, double left)
        {
            Interrupt* best = nullptr;
            for (Interrupt& interrupt : _answer.Interrupts)
                if (interrupt.ReadySec <= t && (!interrupt.Healer || left <= HEALER_KICK_LEFT_SEC) && (!best || (best->Healer && !interrupt.Healer)))
                    best = &interrupt;
            if (best)
                best->ReadySec = t + best->CooldownSec / KICK_USED;
            return best != nullptr;
        }

        /// The seconds a control of \a stop's category still holds caster \a i, 0 when it is immune.
        double Hold(CastStop const& stop, std::size_t i, double t) const
        {
            Caster const& caster = _casters[i];
            unsigned const level = t - caster.ControlEnd[!stop.Stun] >= DR_RESET_SEC ? 0 : caster.Controls[!stop.Stun];
            return level >= DR_IMMUNE ? 0.0 : stop.HoldSec / double(1u << level);
        }

        /// Spends the stop that ends the most open casts, a single-target one before an area one for a single cast. False when none can.
        template <class Left, class CastOf, class Creatures>
        bool Stop(double t, std::vector<std::size_t>& open, Left&& left, CastOf&& castOf, Creatures& creatures)
        {
            CastStop* best = nullptr;
            std::size_t bestCovers = 0;
            for (CastStop& stop : _answer.Stops)
            {
                if (stop.ReadySec > t || (stop.FromStand && t < _standSec))
                    continue;
                std::size_t covers = 0;
                bool due = false;
                for (std::size_t const i : open)
                    if (Hold(stop, i, t) > 0.0 && (stop.Area || (!covers && left(i) <= STOP_LEFT_SEC)))
                    {
                        ++covers;
                        due = due || left(i) <= STOP_LEFT_SEC;
                    }
                if (due && (covers > bestCovers || (covers == bestCovers && best->Area && !stop.Area)))
                {
                    best = &stop;
                    bestCovers = covers;
                }
            }
            if (!best)
                return false;
            best->ReadySec = t + best->CooldownSec;
            bool taken = false;
            for (std::size_t i = 0; i < _casters.size(); ++i)
            {
                Caster& caster = _casters[i];
                bool const casting = std::find(open.begin(), open.end(), i) != open.end();
                if (caster.Due.empty() || (!best->Area && (taken || !casting || left(i) > STOP_LEFT_SEC)))
                    continue;
                double const hold = Hold(*best, i, t);
                if (hold <= 0.0)
                    continue;
                taken = true;
                bool const category = !best->Stun;
                caster.Controls[category] = t - caster.ControlEnd[category] >= DR_RESET_SEC ? 1 : caster.Controls[category] + 1;
                caster.ControlEnd[category] = t + hold;
                caster.FreeSec = std::max(caster.FreeSec, t + hold);
                if (!casting)
                    continue;
                ++_count.Stopped;
                Finish(castOf(i), CAST_MISS, creatures, t);
                caster.Spell = -1;
            }
            std::erase_if(open, [&](std::size_t i) { return _casters[i].Spell < 0; });
            return true;
        }

        CastAnswer _answer;
        double _standSec;
        std::vector<Caster> _casters;
        CastCount _count;
        double _tankLoss = 0.0;
        double _otherLoss = 0.0;
        double _controlLeft = 0.0;
        std::size_t _living = 0;
    };
}

#endif // TRINITYCORE_BOT_GATHER_CASTS_H
