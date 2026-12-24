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

#include "BotLustSchedule.h"
#include <algorithm>
#include <cmath>

namespace
{
    using namespace BotLustSchedule;

    double Spread(std::size_t alive, double exponent)
    {
        return alive ? std::pow(double(alive), std::clamp(exponent, 0.0, 1.0)) : 0.0;
    }

    /// Steps the kill of \a health with the damage even over the living: calls \a step(living, seconds) per stage.
    template<class Step>
    void EachStage(std::vector<double>& health, Party const& party, Step const& step)
    {
        std::sort(health.begin(), health.end());
        double done = 0.0;
        for (std::size_t i = 0; i < health.size(); ++i)
        {
            double const left = std::max(0.0, health[i] - done);
            std::size_t const alive = health.size() - i;
            if (left > 0.0 && party.Damage > 0.0)
                step(alive, left * double(alive) / (party.Damage * Spread(alive, party.AoeExp)));
            done = std::max(done, health[i]);
        }
    }
}

namespace BotLustSchedule
{
    double KillSec(std::vector<double> health, Party const& party, Config const& config)
    {
        if (health.empty())
            return 0.0;
        if (party.Damage <= 0.0)
            return config.LustSec;
        double sec = 0.0;
        EachStage(health, party, [&sec](std::size_t, double seconds) { sec += seconds; });
        return std::min(sec, config.MaxFightSec);
    }

    double Worth(std::vector<double> health, Party const& party, bool boss, bool forced, bool named, Config const& config)
    {
        if (health.empty())
            return boss ? 1.0 + config.BossWorth : 0.0;
        double const exponent = config.WorthExp > 0.0 ? config.WorthExp : party.AoeExp;
        double sum = 0.0, sec = 0.0;
        if (party.Damage <= 0.0)
        {
            sum = Spread(health.size(), exponent) * config.LustSec;
            sec = config.LustSec;
        }
        else
            EachStage(health, party, [&](std::size_t alive, double seconds)
            {
                double const counted = std::min(seconds, config.LustSec - sec);
                if (counted <= 0.0)
                    return;
                sum += Spread(alive, exponent) * counted;
                sec += counted;
            });
        double worth = sum / config.LustSec;
        if (boss)
            worth += config.BossWorth * sec / config.LustSec;
        if (forced)
            worth *= config.ForcedWeight;
        if (named)
            worth *= config.NamedWeight;
        return worth;
    }

    std::vector<Fight> Fights(std::vector<Pull> const& pulls, Party const& party, double freeInSec, Config const& config)
    {
        std::vector<Fight> fights;
        double at = freeInSec;
        double const pace = std::clamp(party.Pace, 1.0, config.MaxPace);
        auto const add = [&](uint32 pull, std::vector<double> const& health, double walkYd, bool boss, bool forced, bool named)
        {
            Fight fight;
            fight.Pull = pull;
            at += pace * (config.PullGapSec + walkYd / std::max(0.1, config.WalkYdPerSec));
            fight.InSec = at;
            bool const unseen = boss && (health.empty() || health.front() <= 0.0);
            fight.Sec = unseen ? config.BossFightSec : KillSec(health, party, config);
            fight.Creatures = uint32(health.size());
            fight.Boss = boss;
            fight.Named = named;
            fight.Worth = unseen ? 1.0 + config.BossWorth : Worth(health, party, boss, forced, named, config);
            at += pace * fight.Sec;
            fights.push_back(fight);
        };
        for (std::size_t i = 0; i < pulls.size();)
        {
            Pull const& head = pulls[i];
            if (head.Boss || !head.Gather)
            {
                if (head.Joins)
                    at = std::max(0.0, at - freeInSec);
                add(head.Number, head.Health, head.WalkYd, head.Boss, head.Forced, head.Named);
                fights.back().Joins = head.Joins;
                ++i;
                continue;
            }
            // A gather: whole, or in parts of the size the party takes; a pull it cannot outlast alone is fought in full.
            uint32 first = head.Number;
            double walk = 0.0;
            bool forced = false, named = false;
            std::vector<double> health;
            auto const flush = [&]
            {
                if (!health.empty())
                    add(first, health, walk, false, forced, named);
                health.clear();
                walk = 0.0;
                forced = named = false;
            };
            for (; i < pulls.size() && !pulls[i].Boss && pulls[i].Gather == head.Gather; ++i)
            {
                Pull const& pull = pulls[i];
                if (party.Taken && !health.empty() && (pull.Forced || health.size() + pull.Health.size() > party.Taken))
                    flush();
                if (health.empty())
                    first = pull.Number;
                walk += pull.WalkYd;
                forced = forced || pull.Forced;
                named = named || pull.Named;
                if (!party.Taken || pull.Forced)
                    health.insert(health.end(), pull.Health.begin(), pull.Health.end());
                else
                    for (double const one : pull.Health)
                    {
                        if (health.size() >= party.Taken)
                        {
                            flush();
                            first = pull.Number;
                            named = pull.Named;
                        }
                        health.push_back(one);
                    }
            }
            flush();
        }
        return fights;
    }

    double RouteSec(std::vector<Pull> const& pulls, Party party, Config const& config)
    {
        party.Taken = 0;
        party.Pace = 1.0;
        std::vector<Fight> const fights = Fights(pulls, party, 0.0, config);
        return fights.empty() ? 0.0 : fights.back().InSec + fights.back().Sec;
    }

    double PaceOf(double elapsedSec, double startSec, double leftSec, Config const& config)
    {
        double const done = startSec - leftSec;
        if (elapsedSec <= 0.0)
            return 1.0;
        return std::clamp(elapsedSec / std::max(done, config.PaceSettleSec), 1.0, config.MaxPace);
    }

    Decision Decide(Fight const& now, std::vector<Fight> const& later, double readyInSec, Config const& config)
    {
        // Best[i]: the most the fights from i on are worth with the haste ready by the i-th; Take[i]: whether that set holds i.
        std::size_t const n = later.size();
        std::vector<double> best(n + 1, 0.0);
        std::vector<bool> take(n + 1, false);
        auto const readyAt = [&](double atSec)
        {
            std::size_t i = 0;
            while (i < n && later[i].InSec < atSec)
                ++i;
            return i;
        };
        for (std::size_t i = n; i-- > 0;)
        {
            double const worth = later[i].Worth >= config.MinWorth ? later[i].Worth * std::exp(-later[i].InSec / config.HorizonSec) : 0.0;
            double const with = worth + best[std::max(i + 1, readyAt(later[i].InSec + config.SatedSec))];
            take[i] = worth > 0.0 && with >= best[i + 1];
            best[i] = take[i] ? with : best[i + 1];
        }

        Decision decision;
        std::size_t const from = readyAt(readyInSec);
        decision.HoldWorth = best[from];
        for (std::size_t i = from; i < n; ++i)
            if (take[i])
            {
                decision.NextPull = later[i].Pull;
                decision.NextInSec = later[i].InSec;
                decision.NextWorth = later[i].Worth;
                break;
            }
        if (readyInSec > 0.0 || now.Worth < config.MinWorth)
            return decision;
        decision.CastWorth = now.Worth + best[readyAt(config.SatedSec)];
        decision.Cast = decision.HoldWorth <= decision.CastWorth * config.HoldMargin;
        return decision;
    }

    bool PotionWaits(double nowWorth, double dueSec, double dueWorth, Config const& config)
    {
        if (dueSec < 0.0 || dueSec >= config.PotionSec)
            return false;
        return dueWorth * (1.0 + config.LustBonus) > nowWorth * (1.0 + dueSec / config.PotionSec);
    }

    bool PotionKept(double nowWorth, std::vector<Fight> const& later, Config const& config)
    {
        return std::any_of(later.begin(), later.end(), [&](Fight const& fight)
        {
            return fight.InSec <= config.PotionLookSec && fight.Worth > nowWorth * (1.0 + fight.InSec / config.PotionSec);
        });
    }

    bool KeptForNamed(bool nowNamed, std::vector<Fight> const& later, double cooldownSec)
    {
        return !nowNamed && std::any_of(later.begin(), later.end(), [&](Fight const& fight) { return fight.Named && fight.InSec < cooldownSec; });
    }

    bool NamedAhead(uint32 gather, std::vector<Pull> const& pulls)
    {
        return gather && std::any_of(pulls.begin(), pulls.end(), [&](Pull const& pull) { return pull.Named && pull.Gather == gather; });
    }

    Config HasteConfig(Config config)
    {
        config.BossWorth = config.HasteBossWorth;
        config.WorthExp = config.HasteWorthExp;
        // One use in ten minutes: any later fight that is worth more gets it.
        config.HoldMargin = 1.0;
        return config;
    }

    Config BurstConfig(Config config)
    {
        config.LustSec = config.BurstWindowSec;
        return config;
    }

    Fight RestOf(uint32 gather, std::vector<double> health, bool forced, bool named, std::vector<Pull> const& pulls, Party const& party,
        Config const& config)
    {
        Fight rest;
        if (!gather || health.empty())
            return rest;
        double walkYd = 0.0;
        std::size_t const fighting = health.size();
        for (Pull const& pull : pulls)
        {
            if (pull.Boss || pull.Gather != gather)
                break;
            if (!rest.Pull)
                rest.Pull = pull.Number;
            walkYd += pull.WalkYd;
            forced = forced || pull.Forced;
            named = named || pull.Named;
            health.insert(health.end(), pull.Health.begin(), pull.Health.end());
        }
        if (health.size() == fighting)
            return Fight();
        rest.InSec = config.BurstRestSec + walkYd / std::max(0.1, config.WalkYdPerSec);
        rest.Creatures = uint32(health.size());
        rest.Sec = KillSec(health, party, config);
        rest.Worth = Worth(std::move(health), party, false, forced, named, config);
        return rest;
    }

    bool BurstWaits(bool settles, bool closes, double nowWorth, std::vector<Fight> const& later, double cooldownSec, Config const& config)
    {
        if (settles)
            return cooldownSec >= (closes ? config.BurstCloseSec : config.BurstSettleSec);
        return std::any_of(later.begin(), later.end(), [&](Fight const& fight)
        {
            if (fight.Joins)
                return fight.InSec < cooldownSec;
            bool const gather = !fight.Boss && fight.Creatures >= config.BurstGatherCreatures;
            return fight.InSec <= (gather ? config.BurstGatherLookSec : config.BurstLookSec) && fight.InSec < cooldownSec
                && fight.Worth * (1.0 - fight.InSec / cooldownSec) > (gather ? config.BurstGatherMargin : config.BurstMargin) * nowWorth;
        });
    }
}
