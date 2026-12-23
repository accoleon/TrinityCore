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


#ifndef TRINITYCORE_BOT_PRIORITY_ENEMY_H
#define TRINITYCORE_BOT_PRIORITY_ENEMY_H

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

/// The one enemy of a stand that all damage dealers of a party strike with their single-target abilities, while their cleave and
/// area abilities reach the rest. Free of units, so the offline tests run the server's own arithmetic.
///
/// Every second an enemy lives costs the party its damage (`HarmPerSec`), and the enemy that dies last also holds the party at the
/// stand: `SECOND_COST` for the one with the most health, falling with the square of the health share. A strike on an enemy is worth
/// that cost `FOCUS_RATIO` times, and the cleave from beside it is worth the cost of each enemy it reaches once. The enemy worth
/// most is struck until it is dead or another is worth `HOLD_RATIO` times it. An enemy that summons kill-first creatures (a Spirit of
/// Hunger) comes before every other from the moment it stands in the stack until it is dead. The constants are fitted
/// to the targets of the damage dealers of stored Mythic Keystone runs at +20 to +25.
namespace BotPriorityEnemy
{
    constexpr double SECOND_COST = 0.08;    // of a member's maximum health
    constexpr double TANK_SHARE = 0.3;      // what the damage on the tank counts, beside the damage on the others
    constexpr double FOCUS_RATIO = 5.0;
    constexpr double HOLD_RATIO = 1.5;
    constexpr double CLEAVE_YARDS = 8.0;    // between two enemies' centres
    // An enemy with interruptible casts: what they cost although most are interrupted, and while more begin than the party answers.
    constexpr double CASTER_COST = 0.08;
    constexpr double OVERRUN_COST = 0.16;
    // Fewer enemies than this have no cleave to leave the rest to.
    constexpr std::size_t MIN_ENEMIES = 3;
    // A kill-first creature is to be dead before a cast ends although it lives `CAST_LIFE_SPREAD` times as long as counted, and the dealers'
    // turn to it is off that time, down to the life `JOIN_LIFE_SPREAD` times as long. When the cast is out of reach, before one of the
    // casts after it. Who joined stays until it is dead: the dealers of the references strike such a creature once, to its death.
    constexpr float CAST_LIFE_SPREAD = 1.1f;
    constexpr float JOIN_LIFE_SPREAD = 1.3f;
    // The least time a dealer strikes a kill-first creature others are on already, for its turn to be worth it: about two casts.
    constexpr double VISIT_SEC = 2.0;
    constexpr unsigned CASTS_AHEAD = 3;

    struct Enemy
    {
        double Health = 0.0;
        double HarmPerSec = 0.0;        // `Harm`
        bool Caster = false;            // it has interruptible casts
        bool Overrun = false;           // more casts begin than the party can answer
        double X = 0.0;
        double Y = 0.0;
        bool Summons = false;           // it summons kill-first creatures
    };

    /// The damage a second on the \a tank and on the \a others over a member's maximum health.
    inline double Harm(double tank, double others, double memberHealth)
    {
        return memberHealth > 0.0 ? (others + TANK_SHARE * tank) / memberHealth : 0.0;
    }

    /// What a second of \a enemy's life costs, \a mostHealth being the largest health of an enemy at the stand.
    inline double Cost(Enemy const& enemy, double mostHealth)
    {
        double const share = mostHealth > 0.0 ? enemy.Health / mostHealth : 0.0;
        return enemy.HarmPerSec + SECOND_COST * share * share + (!enemy.Caster ? 0.0 : enemy.Overrun ? OVERRUN_COST : CASTER_COST);
    }

    /// What striking each of \a enemies is worth.
    inline std::vector<double> Worth(std::vector<Enemy> const& enemies)
    {
        double most = 0.0;
        for (Enemy const& enemy : enemies)
            most = std::max(most, enemy.Health);
        std::vector<double> worth(enemies.size(), 0.0);
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            worth[i] = FOCUS_RATIO * Cost(enemies[i], most);
            for (Enemy const& other : enemies)
                if (std::hypot(other.X - enemies[i].X, other.Y - enemies[i].Y) <= CLEAVE_YARDS)
                    worth[i] += Cost(other, most);
        }
        return worth;
    }

    /// The index of the enemy to strike, \a held being the one struck now (-1: none); -1 below `MIN_ENEMIES`.
    inline int Pick(std::vector<Enemy> const& enemies, int held)
    {
        if (enemies.size() < MIN_ENEMIES)
            return -1;
        std::vector<double> worth = Worth(enemies);
        if (std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Summons; }))
            for (std::size_t i = 0; i < enemies.size(); ++i)
                if (!enemies[i].Summons)
                    worth[i] = 0.0;
        int const best = int(std::max_element(worth.begin(), worth.end()) - worth.begin());
        return held >= 0 && held < int(enemies.size()) && worth[best] <= worth[held] * HOLD_RATIO ? held : best;
    }

    /// A caster this close to the priority enemy (yards beyond its body) is in interrupt reach of the dealers striking that one and needs no
    /// guard of its own. One is given farther out than it is taken back: the stack shifts by a step all the time.
    constexpr float GUARD_LEAVES_YD = 5.0f;
    constexpr float GUARD_COMES_YD = 8.0f;
    constexpr bool NeedsOwnGuard(float yd, bool guarded) { return yd > (guarded ? GUARD_LEAVES_YD : GUARD_COMES_YD); }

    /// The damage a second the party must add to \a area, what its area damage already takes from an enemy with \a health, to have
    /// it dead in \a seconds.
    inline double Missing(double health, double area, double seconds)
    {
        return seconds > 0.0 ? std::max(0.0, health / seconds - area) : health;
    }

    /// The area damage a second on an enemy: what it loses itself (\a own; negative: not measured, then \a stack, what a creature of
    /// the stack loses) without the \a ordered damage of the dealers sent to it. \a trust is the weight of its own loss.
    inline double AreaOn(double stack, double own, double ordered, double trust = 1.0)
    {
        return own < 0.0 ? stack : stack + (std::max(0.0, own - ordered) - stack) * trust;
    }

    /// The weight of a creature's own measured loss after \a watchedSec: the strikes on one that was just summoned are still on their
    /// way, so its first samples say little of the area damage it takes.
    constexpr double OWN_LOSS_FROM_SEC = 2.0;
    constexpr double OWN_LOSS_FULL_SEC = 6.0;
    constexpr double OwnTrust(double watchedSec)
    {
        return std::clamp((watchedSec - OWN_LOSS_FROM_SEC) / (OWN_LOSS_FULL_SEC - OWN_LOSS_FROM_SEC), 0.0, 1.0);
    }

    /// The share of a dealer's damage that its target's smoothed loss shows \a heldSec after its first strike there.
    inline double Seen(double heldSec) { return 1.0 - std::pow(0.6, std::max(0.0, heldSec)); }
    /// The share of it still in that loss \a goneSec after its last strike.
    inline double Fades(double goneSec) { return std::pow(0.6, std::max(0.0, goneSec)); }

    /// The fewest of \a rates that together reach \a need: the smallest that is enough alone, else the largest and again. All of
    /// them when they do not reach it.
    inline std::vector<std::size_t> Fewest(std::vector<double> const& rates, double need)
    {
        std::vector<std::size_t> taken;
        std::vector<std::size_t> left(rates.size());
        for (std::size_t i = 0; i < left.size(); ++i)
            left[i] = i;
        std::stable_sort(left.begin(), left.end(), [&](std::size_t a, std::size_t b) { return rates[a] < rates[b]; });
        while (need > 0.0 && !left.empty())
        {
            auto enough = std::find_if(left.begin(), left.end(), [&](std::size_t i) { return rates[i] >= need; });
            if (enough == left.end())
                enough = std::prev(left.end());
            need -= rates[*enough];
            taken.push_back(*enough);
            left.erase(enough);
        }
        return taken;
    }

    /// Whether a damage dealer of \a spec (`ChrSpecialization`) turns from the priority enemy to a kill-first creature beside it after the
    /// others: the specializations whose dealers name such a creature in fewer than a quarter of their single-target casts at +20 to +25
    /// (Arms, Subtlety, Havoc; Outlaw, Feral and Frost in more than a third).
    constexpr bool TurnsLast(unsigned spec) { return spec == 71 || spec == 261 || spec == 577; }

    /// The damage a dealer of \a spec moves from the stack to the enemy it strikes, in shares of its damage over the enemies fought; 0:
    /// the planner's own count. A Feral druid's damage at a stand is its area abilities and bleeds, whatever it strikes.
    constexpr float FocusEnemies(unsigned spec) { return spec == 103 ? 0.5f : 0.0f; }

    /// One dealer that can be sent to a kill-first creature: its damage a second on it.
    struct Striker
    {
        double PerSec = 0.0;
        bool Last = false;              // `TurnsLast`
    };

    /// The fewest of \a strikers that together reach \a need, those that turn last only when the others do not reach it.
    inline std::vector<std::size_t> Send(std::vector<Striker> const& strikers, double need)
    {
        std::vector<std::size_t> sent;
        for (bool const last : { false, true })
        {
            std::vector<double> rates;
            std::vector<std::size_t> of;
            for (std::size_t i = 0; i < strikers.size(); ++i)
                if (strikers[i].Last == last && strikers[i].PerSec > 0.0)
                {
                    rates.push_back(strikers[i].PerSec);
                    of.push_back(i);
                }
            for (std::size_t const i : Fewest(rates, need))
            {
                sent.push_back(of[i]);
                need -= rates[i];
            }
        }
        return sent;
    }
}

#endif // TRINITYCORE_BOT_PRIORITY_ENEMY_H
