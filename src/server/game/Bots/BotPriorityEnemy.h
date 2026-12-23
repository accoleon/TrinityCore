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
/// most is struck until it is dead or another is worth `HOLD_RATIO` times it, so that alike enemies fall together. An enemy that summons
/// kill-first creatures (a Spirit of Hunger) comes before every other from the moment it stands in the stack until it is dead, and after it the one whose death ends the
/// hazard that sends the party into shelter, beside a single other enemy too. The constants are fitted
/// to the targets of the damage dealers of stored Mythic Keystone runs at +20 to +25.
///
/// An enemy that heals the others makes the party deal that damage again: the seconds this takes cost what all of the enemies cost in them (`HealCost`).
namespace BotPriorityEnemy
{
    constexpr double SECOND_COST = 0.08;    // of a member's maximum health
    constexpr double TANK_SHARE = 0.3;      // what the damage on the tank counts, beside the damage on the others
    constexpr double FOCUS_RATIO = 5.0;
    constexpr double HOLD_RATIO = 1.2;
    constexpr double FIRST_HOLD_RATIO = 1.5;    // between two that summon or end the hazard: one of them is to die soon
    constexpr double CLEAVE_YARDS = 8.0;    // between two enemies' centres
    // An enemy with interruptible casts: what they cost although most are interrupted, and while more begin than the party answers.
    constexpr double CASTER_COST = 0.08;
    constexpr double OVERRUN_COST = 0.16;
    // The share of an enemy's heals that finish against a party that interrupts them, in stored runs and in recorded gathers of bots; about twice as
    // many while more casts begin than the party answers.
    constexpr double HEAL_LANDS = 0.13;
    constexpr double OVERRUN_HEAL_LANDS = 0.26;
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
        double MaxHealth = 0.0;
        double HealPerSec = 0.0;        // the share of its maximum health its repeated heals would give every enemy a second, all of them finished
        bool Ends = false;              // its death ends the hazard that sends the party into shelter
        double Ward = 0.0;              // what is left of a shield on it that strikes the party until it breaks (Rumbling Ward)
        double WardRenewSec = 0.0;      // until it puts the shield up again, whole
    };

    /// Whether the area damage \a areaPerSec leaves the ward of \a enemy standing until the next one takes its place: it would never break, and strike
    /// the party until its bearer dies. A ward the area damage breaks in time asks for no target of its own: the melee dealers of a stored run at
    /// +24 strike its bearer no more often while it stands, and it breaks within 8 to 16 s.
    inline bool WardStays(Enemy const& enemy, double areaPerSec)
    {
        return enemy.Ward > 0.0 && enemy.WardRenewSec > 0.0 && enemy.Ward > areaPerSec * enemy.WardRenewSec;
    }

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

    /// What a second of \a enemy's life costs by its heals: \a health, the maximum health of all it heals, \a partyPerSec, the damage a second the
    /// party deals to them together, \a costs, what a second of their lives costs together.
    inline double HealCost(Enemy const& enemy, double health, double partyPerSec, double costs)
    {
        return enemy.HealPerSec <= 0.0 || partyPerSec <= 0.0 ? 0.0
            : enemy.HealPerSec * (enemy.Overrun ? OVERRUN_HEAL_LANDS : HEAL_LANDS) * health / partyPerSec * costs;
    }

    /// What striking each of \a enemies is worth; \a partyPerSec: the party's damage a second on all of them together (0: heals are not counted).
    inline std::vector<double> Worth(std::vector<Enemy> const& enemies, double partyPerSec = 0.0)
    {
        double most = 0.0;
        for (Enemy const& enemy : enemies)
            most = std::max(most, enemy.Health);
        std::vector<double> costs;
        double health = 0.0, together = 0.0;
        for (Enemy const& enemy : enemies)
        {
            costs.push_back(Cost(enemy, most));
            together += costs.back();
            health += enemy.MaxHealth;
        }
        for (std::size_t i = 0; i < enemies.size(); ++i)
            costs[i] += HealCost(enemies[i], health, partyPerSec, together);
        std::vector<double> worth(enemies.size(), 0.0);
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            worth[i] = FOCUS_RATIO * costs[i];
            for (std::size_t j = 0; j < enemies.size(); ++j)
                if (std::hypot(enemies[j].X - enemies[i].X, enemies[j].Y - enemies[i].Y) <= CLEAVE_YARDS)
                    worth[i] += costs[j];
        }
        return worth;
    }

    /// The index of the enemy to strike, \a held being the one struck now (-1: none); -1 below `MIN_ENEMIES`. \a partyPerSec: `Worth`'s. However few
    /// the enemies are, one that `Ends` the hazard and then one whose ward stays (`WardStays` at \a areaPerSec, the damage a second each enemy
    /// takes; the one soonest renewed) come after an enemy that summons and before the others.
    inline int Pick(std::vector<Enemy> const& enemies, int held, double partyPerSec = 0.0, double areaPerSec = 0.0)
    {
        bool const summons = std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Summons; });
        bool const ends = !summons && std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Ends; });
        if (areaPerSec > 0.0 && !summons && !ends)
        {
            int ward = -1;
            for (std::size_t i = 0; i < enemies.size(); ++i)
                if (WardStays(enemies[i], areaPerSec) && (ward < 0 || enemies[i].WardRenewSec < enemies[std::size_t(ward)].WardRenewSec))
                    ward = int(i);
            if (ward >= 0)
                return ward;
        }
        if (enemies.size() < MIN_ENEMIES && !ends)
            return -1;
        std::vector<double> worth = Worth(enemies, partyPerSec);
        if (summons || ends)
            for (std::size_t i = 0; i < enemies.size(); ++i)
                if (summons ? !enemies[i].Summons : !enemies[i].Ends)
                    worth[i] = 0.0;
        int const best = int(std::max_element(worth.begin(), worth.end()) - worth.begin());
        return held >= 0 && held < int(enemies.size()) && worth[best] <= worth[held] * (summons || ends ? FIRST_HOLD_RATIO : HOLD_RATIO) ? held : best;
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

    /// How far from the nearest member a kill-first creature is still struck: the assist's \a leash, or as far as its repeated cast takes
    /// maximum health (\a castYd, 0: none). Past the leash it still weakens the whole party for as long as it lives.
    constexpr float LeashYd(float leash, float castYd) { return std::max(leash, castYd); }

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
