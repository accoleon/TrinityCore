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

#include "Define.h"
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
/// most is struck until it is dead or another is worth `HOLD_RATIO` times it. In a large pack the cleave, which reaches the same enemies from beside either
/// of two alike ones, is most of both worths, so those two are levelled by their health (`Level`) and fall together. The one whose death ends the
/// hazard that sends the party into shelter comes before every other, beside a single other enemy too. The constants are fitted
/// to the targets of the damage dealers of stored Mythic Keystone runs at +20 to +25.
///
/// An enemy that the deaths of others enrage (a Territorial Matriarch by each Curious Yearling) costs its damage with the enrage it carries and gets from
/// those that live still (`Rage`): it is struck to its death before them, while the cleave reaches them.
///
/// An enemy the dungeon's guide names (`Focus`, a `focus` line) is struck from the moment it stands in the stack until it is dead, two alike ones in turn
/// (`Level`), beside a single other enemy too: after one that ends the hazard and while no summoner is among them, before one that the deaths of others enrage.
///
/// An enemy that heals the others makes the party deal that damage again: the seconds this takes cost what all of the enemies cost in them (`HealCost`).
/// An enemy that summons kill-first creatures costs what its next summons do until the area damage of the stand has them dead (`SummonCost`): much
/// when a summon outlives its first cast on the whole party (a Spirit of Hunger's Starvation Effigy), next to nothing when it is dead soon after it
/// appears. One that area damage does not reach (`BotAI::AreaReaches`, a Ruthless Totemcaller's Magma Totem) lives until a dealer has struck it down.
namespace BotPriorityEnemy
{
    constexpr double SECOND_COST = 0.08;    // of a member's maximum health
    constexpr double TANK_SHARE = 0.3;      // what the damage on the tank counts, beside the damage on the others
    constexpr double FOCUS_RATIO = 5.0;
    constexpr double HOLD_RATIO = 1.2;
    constexpr double FIRST_HOLD_RATIO = 1.5;    // between two that end the hazard: one of them is to die soon
    constexpr double CLEAVE_YARDS = 8.0;    // between two enemies' centres
    // An enemy with interruptible casts: what they cost although most are interrupted, and while more begin than the party answers.
    constexpr double CASTER_COST = 0.08;
    constexpr double OVERRUN_COST = 0.16;
    // The share of an enemy's heals that finish against a party that interrupts them, in stored runs and in recorded gathers of bots; about twice as
    // many while more casts begin than the party answers.
    constexpr double HEAL_LANDS = 0.13;
    constexpr double OVERRUN_HEAL_LANDS = 0.26;
    // An enemy whose summons cost this much a second is a summoner to the rest of the party's orders: the tank strikes it too, and it is struck on its way
    // to the stack. The summons that need strikes of their own cost several times this, those the area damage kills a tenth of it.
    constexpr double SUMMONER_COST = 0.03;
    // An enemy whose enrages, those it carries and those coming to it, add this share of its damage and more comes before the others in a member's own
    // pick too, and one such enemy after the other.
    constexpr double RAGE_FIRST = 0.5;
    // Of two alike enemies beside each other that outlast the rest, the dealers strike the one with the more health once it leads by this share of
    // the maximum: struck to its death first, one leaves the other to the party's strikes on a single enemy for as long again. The members of the
    // stored runs that share themselves out over the two, or turn between them, have the second dead within a few seconds of the first.
    constexpr double LEVEL_SHARE = 0.06;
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

    /// A creature an enemy summons again and again while it lives.
    struct Summon
    {
        double RepeatSec = 0.0;
        double Health = 0.0;
        double HarmPerSec = 0.0;        // `Harm`
        double AreaPerSec = 0.0;        // what it loses to the area damage in the stack; to one dealer's strikes when that does not reach it
        // The cast it repeats that takes the share `Loss` of every member's maximum health for `LossHoldSec`: the first ends `LossFirstSec` after it
        // appears, and at most `LossStacks` of them are on a member at once.
        double Loss = 0.0;
        double LossFirstSec = 0.0;
        double LossPeriodSec = 0.0;
        double LossHoldSec = 0.0;
        unsigned LossStacks = 1;
    };

    struct Enemy
    {
        double Health = 0.0;
        double HarmPerSec = 0.0;        // `Harm`
        bool Caster = false;            // it has interruptible casts
        bool Overrun = false;           // more casts begin than the party can answer
        double X = 0.0;
        double Y = 0.0;
        double MaxHealth = 0.0;
        double HealPerSec = 0.0;        // the share of its maximum health its repeated heals would give every enemy a second, all of them finished
        bool Ends = false;              // its death ends the hazard that sends the party into shelter
        double Ward = 0.0;              // what is left of a shield on it that strikes the party until it breaks (Rumbling Ward)
        double WardRenewSec = 0.0;      // until it puts the shield up again, whole
        std::vector<Summon> Summons = {};
        int Focus = -1;                 // its place among the creatures the guide names, the first one 0 (-1: not named)
        double Rage = 0.0;              // the share of its damage added by the enrages on it and by those the deaths of the living will give it
        double Enraged = 0.0;           // of that, the enrages on it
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
        return enemy.HarmPerSec * (1.0 + enemy.Rage) + SECOND_COST * share * share + (!enemy.Caster ? 0.0 : enemy.Overrun ? OVERRUN_COST : CASTER_COST);
    }

    /// What a second of \a enemy's life costs by its heals: \a health, the maximum health of all it heals, \a partyPerSec, the damage a second the
    /// party deals to them together, \a costs, what a second of their lives costs together.
    inline double HealCost(Enemy const& enemy, double health, double partyPerSec, double costs)
    {
        return enemy.HealPerSec <= 0.0 || partyPerSec <= 0.0 ? 0.0
            : enemy.HealPerSec * (enemy.Overrun ? OVERRUN_HEAL_LANDS : HEAL_LANDS) * health / partyPerSec * costs;
    }

    /// How many casts a creature finishes, the first \a firstSec after it appears and one every \a periodSec, that dies \a lifeSec after it appears. A life is
    /// counted from the mean damage: it is anywhere between `JOIN_LIFE_SPREAD` times shorter and as many times longer.
    inline double CastsEnded(double lifeSec, double firstSec, double periodSec)
    {
        if (lifeSec <= 0.0 || periodSec <= 0.0)
            return 0.0;
        double const least = lifeSec / JOIN_LIFE_SPREAD, most = lifeSec * JOIN_LIFE_SPREAD;
        double casts = 0.0;
        if (least > firstSec)
            casts = 1.0 + std::floor((least - firstSec) / periodSec);
        for (double endsSec = firstSec + casts * periodSec; endsSec < most; endsSec += periodSec)
            casts += (most - endsSec) / (most - least);
        return casts;
    }

    /// What a second of its summoner's life costs by \a summon, that nobody turns to: the seconds the party, with \a partyPerSec on all enemies together, deals
    /// its health, at what all of them cost in one (\a costs); its own harm while it lives; and the maximum health its casts take, by which the harm of
    /// all the enemies (\a harm) weighs more for as long as it is gone.
    inline double SummonCost(Summon const& summon, double partyPerSec, double costs, double harm)
    {
        if (summon.RepeatSec <= 0.0 || summon.AreaPerSec <= 0.0 || partyPerSec <= 0.0)
            return 0.0;
        // The maximum health its casts take is counted over a few summons: a longer life takes no more of it.
        double const lifeSec = std::min(summon.Health / summon.AreaPerSec, double(std::max(summon.LossStacks, 1u)) * summon.RepeatSec);
        double cost = summon.Health / partyPerSec * costs + summon.HarmPerSec * std::min(lifeSec, summon.RepeatSec);
        if (summon.Loss > 0.0 && summon.Loss < 1.0)
            cost += std::min(CastsEnded(lifeSec, summon.LossFirstSec, summon.LossPeriodSec) * summon.LossHoldSec, double(summon.LossStacks) * summon.RepeatSec)
                * summon.Loss / (1.0 - summon.Loss) * harm;
        return cost / summon.RepeatSec;
    }

    /// `SummonCost` of all that each of \a enemies summons, \a costs being what a second of each one's life costs besides.
    inline std::vector<double> SummonCosts(std::vector<Enemy> const& enemies, std::vector<double> const& costs, double partyPerSec)
    {
        double together = 0.0, harm = 0.0;
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            together += costs[i];
            harm += enemies[i].HarmPerSec;
        }
        std::vector<double> out(enemies.size(), 0.0);
        for (std::size_t i = 0; i < enemies.size(); ++i)
            for (Summon const& summon : enemies[i].Summons)
                out[i] += SummonCost(summon, partyPerSec, together, harm);
        return out;
    }

    /// `Cost` of each of \a enemies.
    inline std::vector<double> Costs(std::vector<Enemy> const& enemies)
    {
        double most = 0.0;
        for (Enemy const& enemy : enemies)
            most = std::max(most, enemy.Health);
        std::vector<double> costs;
        for (Enemy const& enemy : enemies)
            costs.push_back(Cost(enemy, most));
        return costs;
    }

    /// Whether each of \a enemies is a summoner to be struck early (`SUMMONER_COST`).
    inline std::vector<bool> Summoners(std::vector<Enemy> const& enemies, double partyPerSec)
    {
        std::vector<bool> out;
        for (double const cost : SummonCosts(enemies, Costs(enemies), partyPerSec))
            out.push_back(cost >= SUMMONER_COST);
        return out;
    }

    /// What striking each of \a enemies is worth; \a partyPerSec: the party's damage a second on all of them together (0: heals and summons are not counted).
    inline std::vector<double> Worth(std::vector<Enemy> const& enemies, double partyPerSec = 0.0)
    {
        std::vector<double> costs = Costs(enemies);
        std::vector<double> const summons = SummonCosts(enemies, costs, partyPerSec);
        double health = 0.0, together = 0.0;
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            together += costs[i];
            health += enemies[i].MaxHealth;
        }
        for (std::size_t i = 0; i < enemies.size(); ++i)
            costs[i] += HealCost(enemies[i], health, partyPerSec, together) + summons[i];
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

    /// The enemy the deaths of others enrage that is struck now: \a held while it is one, else the one with the least health; -1: none.
    inline int RagingPick(std::vector<Enemy> const& enemies, int held)
    {
        auto const rages = [&](int i) { return enemies[std::size_t(i)].Rage >= RAGE_FIRST; };
        if (held >= 0 && held < int(enemies.size()) && rages(held))
            return held;
        int best = -1;
        for (int i = 0; i < int(enemies.size()); ++i)
            if (rages(i) && (best < 0 || enemies[std::size_t(i)].Health < enemies[std::size_t(best)].Health))
                best = i;
        return best;
    }

    /// The enemy the guide names that is struck now: the first by its place, of alike ones \a held, else the one with the least health; -1: none.
    inline int FocusPick(std::vector<Enemy> const& enemies, int held)
    {
        int best = -1;
        for (int i = 0; i < int(enemies.size()); ++i)
        {
            Enemy const& enemy = enemies[std::size_t(i)];
            if (enemy.Focus < 0)
                continue;
            if (best < 0 || enemy.Focus < enemies[std::size_t(best)].Focus || (enemy.Focus == enemies[std::size_t(best)].Focus && best != held
                && (i == held || enemy.Health < enemies[std::size_t(best)].Health)))
                best = i;
        }
        return best;
    }

    /// Whether one of \a enemies comes before the others whatever each is worth, as `Pick` has it: all the dealers strike it. One that others' deaths
    /// enrage does once it carries the enrage: until then a member with an order of its own (`BotStrikeOrder`) follows that.
    inline bool HasFirst(std::vector<Enemy> const& enemies, double areaPerSec = 0.0)
    {
        return FocusPick(enemies, -1) >= 0 || std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Ends; })
            || (enemies.size() >= MIN_ENEMIES ? std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Enraged >= RAGE_FIRST; })
                : std::any_of(enemies.begin(), enemies.end(), [areaPerSec](Enemy const& enemy) { return WardStays(enemy, areaPerSec); }));
    }

    /// Whether \a a and \a b are of one kind by what decides here, and stand in each other's cleave.
    inline bool Alike(Enemy const& a, Enemy const& b)
    {
        return a.MaxHealth > 0.0 && a.MaxHealth == b.MaxHealth && a.HarmPerSec == b.HarmPerSec && a.Caster == b.Caster
            && std::hypot(a.X - b.X, a.Y - b.Y) <= CLEAVE_YARDS;
    }

    /// \a pick, or the enemy alike it that leads it by `LEVEL_SHARE` of the maximum health and has the most health of all at the stand: it would be left
    /// at the end.
    inline int Level(std::vector<Enemy> const& enemies, int pick)
    {
        if (pick < 0 || enemies.empty())
            return pick;
        int const most = int(std::max_element(enemies.begin(), enemies.end(), [](Enemy const& a, Enemy const& b) { return a.Health < b.Health; }) - enemies.begin());
        Enemy const& struck = enemies[std::size_t(pick)];
        Enemy const& last = enemies[std::size_t(most)];
        return most != pick && Alike(struck, last) && last.Health - struck.Health > LEVEL_SHARE * last.MaxHealth ? most : pick;
    }

    /// The index of the enemy to strike, \a held being the one struck now (-1: none); -1 below `MIN_ENEMIES`, but for two alike ones (`Level`). \a partyPerSec: `Worth`'s. However few
    /// the enemies are, one that `Ends` the hazard comes before the others, and of two one whose ward stays (`WardStays` at \a areaPerSec, the damage
    /// a second each enemy takes; the one soonest renewed). In a pack a ward counts by the damage it deals, as every other enemy does: the dealers of the
    /// stored runs strike the Avatar of Determination while a Rumbling Ward stands. Next comes one the guide names (`FocusPick`), however few the enemies
    /// are, unless a summoner is among them. Of three and more one that the deaths of others enrage comes next
    /// (`RagingPick`), unless a summoner is among them (`Summoners`).
    inline int Pick(std::vector<Enemy> const& enemies, int held, double partyPerSec = 0.0, double areaPerSec = 0.0)
    {
        bool const ends = std::any_of(enemies.begin(), enemies.end(), [](Enemy const& enemy) { return enemy.Ends; });
        auto const summoned = [&]()
        {
            std::vector<bool> const summoners = Summoners(enemies, partyPerSec);
            return std::find(summoners.begin(), summoners.end(), true) != summoners.end();
        };
        if (!ends)
            if (int const named = FocusPick(enemies, held); named >= 0 && !summoned())
                return Level(enemies, named);
        if (areaPerSec > 0.0 && !ends && enemies.size() < MIN_ENEMIES)
        {
            int ward = -1;
            for (std::size_t i = 0; i < enemies.size(); ++i)
                if (WardStays(enemies[i], areaPerSec) && (ward < 0 || enemies[i].WardRenewSec < enemies[std::size_t(ward)].WardRenewSec))
                    ward = int(i);
            if (ward >= 0)
                return ward;
        }
        if (enemies.size() < MIN_ENEMIES && !ends)
        {
            if (enemies.size() != 2 || !Alike(enemies[0], enemies[1]))
                return -1;
            return held == 0 || held == 1 ? Level(enemies, held) : enemies[1].Health > enemies[0].Health ? 1 : 0;
        }
        if (!ends)
            if (int const raging = RagingPick(enemies, held); raging >= 0 && !summoned())
                return raging;
        std::vector<double> worth = Worth(enemies, partyPerSec);
        if (ends)
            for (std::size_t i = 0; i < enemies.size(); ++i)
                if (!enemies[i].Ends)
                    worth[i] = 0.0;
        int const best = int(std::max_element(worth.begin(), worth.end()) - worth.begin());
        int const pick = held >= 0 && held < int(enemies.size()) && worth[best] <= worth[held] * (ends ? FIRST_HOLD_RATIO : HOLD_RATIO) ? held : best;
        return ends ? pick : Level(enemies, pick);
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

    /// The turn in which a damage dealer of \a spec (`ChrSpecialization`) goes to a kill-first creature, 0 first: by who deals the most of a
    /// Starvation Effigy's health in the stored runs. A Feral Druid and an Outlaw Rogue do in every party they are in, a Subtlety Rogue and a
    /// Havoc Demon Hunter where neither is, the others after them. One whose area aura strikes the pack now (\a storms: Bladestorm) goes last.
    constexpr unsigned STORM_TURN = 3;
    constexpr unsigned TurnOf(unsigned spec, bool storms)
    {
        return storms ? STORM_TURN : spec == 103 || spec == 260 ? 0 : spec == 261 || spec == 577 ? 1 : 2;
    }

    /// How many of \a dealers damage dealers turn from the priority enemy to a creature whose casts lower the party's maximum health: the stored
    /// runs have two at most in nearly every case, and one stays on the priority enemy where there is another.
    constexpr std::size_t MostTurning(std::size_t dealers) { return dealers > 2 ? 2 : std::min<std::size_t>(1, dealers); }

    /// With this many of the casts on one member a dealer goes to the creature though the area damage would have it dead in time.
    constexpr unsigned STACKS_URGENT = 2;

    /// Whether a summoner that dies in \a goneSec (negative: not known) takes the creature with it before that one's cast ends in \a castSec: the
    /// only case in which the creature is left alone. The projection counts `GONE_SPREAD` times as long.
    constexpr float GONE_SPREAD = 1.15f;
    constexpr bool GoesWithSummoner(float goneSec, float castSec) { return goneSec >= 0.0f && goneSec * GONE_SPREAD <= castSec; }

    /// Whether a summoner is the priority enemy now: from the moment it stands \a dealerYd from the nearest damage dealer or \a tankYd from the
    /// tank (its body taken off) until it is dead (\a held). While the tank draws a gather (\a drawing) it is one only once the tank has struck it (\a struck):
    /// the first hit of a dealer would turn it.
    constexpr float SUMMONER_COMES_YD = 25.0f;
    /// One this near is on its way to them.
    constexpr float SUMMONER_DUE_YD = 40.0f;
    constexpr bool StruckNow(bool held, bool drawing, bool struck, float dealerYd, float tankYd)
    {
        return (!drawing || struck) && (held || dealerYd <= SUMMONER_COMES_YD || tankYd <= SUMMONER_COMES_YD);
    }

    /// The damage a dealer of \a spec moves from the stack to the enemy it strikes, in shares of its damage over the enemies fought; 0:
    /// the planner's own count. A Feral druid's damage at a stand is its area abilities and bleeds, whatever it strikes.
    constexpr float FocusEnemies(unsigned spec) { return spec == 103 ? 0.5f : 0.0f; }

    /// One dealer that can be sent to a kill-first creature: its damage a second on it.
    struct Striker
    {
        double PerSec = 0.0;
        unsigned Turn = 0;              // `TurnOf`
    };

    /// The fewest of \a strikers that together reach \a need, those of a later turn only when the ones before them do not reach it.
    inline std::vector<std::size_t> Send(std::vector<Striker> const& strikers, double need)
    {
        std::vector<std::size_t> sent;
        for (unsigned turn = 0; turn <= STORM_TURN; ++turn)
        {
            std::vector<double> rates;
            std::vector<std::size_t> of;
            for (std::size_t i = 0; i < strikers.size(); ++i)
                if (strikers[i].Turn == turn && strikers[i].PerSec > 0.0)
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
