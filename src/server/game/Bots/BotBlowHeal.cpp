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

#include "BotBlowHeal.h"
#include <algorithm>
#include <limits>
#include <numeric>
#include <tuple>

namespace BotBlowHeal
{
    Standing StandingOf(Member const& member, Config const& config)
    {
        Standing standing;
        float const absorbLeft = std::max(0.0f, member.Absorb - member.Loss);
        float const loss = std::max(0.0f, member.Loss - member.Absorb);
        standing.Before = std::min(member.Max, member.Health - loss + member.Heals);
        standing.Need = std::max(0.0f, member.Blow - absorbLeft) + member.Max * config.SparePct / 100.0f;
        standing.Beyond = member.Blow - absorbLeft >= member.Max;
        standing.Short = std::max(0.0f, std::min(standing.Need, member.Max) - standing.Before);
        // Less than the health it keeps to spare costs no heal.
        if (standing.Short < member.Max * config.SparePct / 100.0f)
            standing.Short = 0.0f;
        return standing;
    }

    std::optional<std::size_t> DrainedBy(float health, float max, float absorb, std::vector<Beat> const& beats, Config const& config)
    {
        for (std::size_t i = 0; i < beats.size() && beats[i].Ms <= config.DrainMs; ++i)
        {
            float const amount = beats[i].Amount;
            float const absorbed = amount > 0.0f ? std::min(absorb, amount) : 0.0f;
            absorb -= absorbed;
            health = std::min(max, health - amount + absorbed);
            if (health <= 0.0f)
                return i;
        }
        return std::nullopt;
    }

    void CountBefore(Member& member, std::vector<Beat> const& beats, std::size_t count)
    {
        float health = member.Health;
        float absorb = member.Absorb;
        for (std::size_t i = 0; i < count && i < beats.size(); ++i)
        {
            if (float const amount = beats[i].Amount; amount < 0.0f)
            {
                float const filled = std::clamp(-amount, 0.0f, std::max(0.0f, member.Max - health));
                member.Heals += filled;
                health += filled;
            }
            else
            {
                float const absorbed = std::min(absorb, amount);
                member.Loss += amount;
                absorb -= absorbed;
                health -= amount - absorbed;
            }
        }
    }

    float TakenIn(float amount, float health, float max, float perSec, uint32 castMs)
    {
        return std::clamp(max - health + perSec * float(castMs) / 1000.0f, 0.0f, amount);
    }

    bool Wasted(float taken, float amount, uint32 landMs, Config const& config)
    {
        return taken <= 0.0f || (landMs > config.TogetherMs && taken < amount * config.TakenShare);
    }

    bool WaitsForLoss(float health, float max, uint32 castMs, uint32 landMs, Config const& config)
    {
        return health >= max && castMs && landMs > castMs + config.LandSlackMs + config.GcdMs;
    }

    std::vector<bool> FirstOf(std::vector<uint32> const& landMs, Config const& config)
    {
        std::vector<bool> first(landMs.size(), false);
        if (landMs.empty())
            return first;
        uint32 const until = *std::min_element(landMs.begin(), landMs.end()) + config.TogetherMs;
        for (std::size_t i = 0; i < landMs.size(); ++i)
            first[i] = landMs[i] <= until;
        return first;
    }

    float TrainOf(float strike, std::vector<Beat> const& after, Flow const& flow)
    {
        float taken = strike;
        float most = strike;
        for (Beat const& beat : after)
        {
            taken += beat.Amount;
            float const healed = beat.Ms > flow.FirstMs ? flow.PerSec * float(beat.Ms - flow.FirstMs) / 1000.0f : 0.0f;
            most = std::max(most, taken - healed);
        }
        return most;
    }

    bool DiesSoon(float health, float max, float absorb, std::vector<Beat> certain, std::optional<Beat> next, Config const& config)
    {
        return DiesInMs(health, max, absorb, std::move(certain), next, config).has_value();
    }

    std::optional<uint32> DiesInMs(float health, float max, float absorb, std::vector<Beat> certain, std::optional<Beat> next, Config const& config)
    {
        if (next)
            certain.push_back({ next->Ms, -next->Amount });
        std::stable_sort(certain.begin(), certain.end(), [](Beat const& a, Beat const& b) { return a.Ms < b.Ms; });
        std::optional<std::size_t> const last = DrainedBy(health, max, absorb, certain, config);
        return last && certain[*last].Ms <= config.NearMs ? std::optional<uint32>(certain[*last].Ms) : std::nullopt;
    }

    void KeepUrgent(std::vector<float>& shorts, std::vector<uint32> const& landMs, std::vector<Heal> const& heals, uint32 afterNextMs, Config const& config)
    {
        std::vector<float> urgent = shorts;
        bool any = false;
        for (std::size_t i = 0; i < shorts.size(); ++i)
        {
            if (shorts[i] > 0.0f && landMs[i] <= afterNextMs)
                any = any || std::ranges::any_of(heals, [&](Heal const& heal)
                    { return heal.Target == i && heal.Amounts[i] > 0.0f && heal.CastMs + config.LandSlackMs <= landMs[i]; });
            else
                urgent[i] = 0.0f;
        }
        if (any)
            shorts = std::move(urgent);
    }

    void KeepFalling(std::vector<float>& shorts, std::vector<bool> const& falls, std::vector<uint32> const& landMs, std::vector<Heal> const& heals,
        Config const& config)
    {
        bool const helped = std::ranges::any_of(heals, [&](Heal const& heal)
        {
            return shorts[heal.Target] > 0.0f && falls[heal.Target] && heal.Amounts[heal.Target] > 0.0f && heal.CastMs + config.LandSlackMs <= landMs[heal.Target];
        });
        if (helped)
            for (std::size_t i = 0; i < shorts.size(); ++i)
                if (!falls[i])
                    shorts[i] = 0.0f;
    }

    bool KeepsForStrike(uint32 strikeInMs, uint32 chargesLeft, uint32 backInMs, uint32 recoveryMs, Config const& config)
    {
        return strikeInMs && strikeInMs <= config.KeepMs && !chargesLeft && recoveryMs > config.LongMs && backInMs > strikeInMs;
    }

    std::optional<std::size_t> PreparedFor(std::vector<Struck> const& members)
    {
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < members.size(); ++i)
            if (members[i].AfterPct < PREPARED_BELOW_PCT && (!best || (members[i].Tank != members[*best].Tank ? members[*best].Tank : members[i].AfterPct < members[*best].AfterPct)))
                best = i;
        return best;
    }

    bool FallsTo(Member const& member, float strike)
    {
        float const absorbLeft = std::max(0.0f, member.Absorb - member.Loss);
        float const loss = std::max(0.0f, member.Loss - member.Absorb);
        return std::min(member.Max, member.Health - loss + member.Heals) + absorbLeft <= strike;
    }

    bool SpendsOnTank(std::vector<std::pair<uint32, float>> const& others, float lossPerSec, uint32 deadMs, Config const& config)
    {
        return std::none_of(others.begin(), others.end(), [&](std::pair<uint32, float> const& heal)
        {
            return heal.first + config.LandSlackMs <= deadMs && heal.second >= lossPerSec * float(std::max(heal.first, config.GcdMs)) / 1000.0f;
        });
    }

    std::optional<std::size_t> Pick(std::vector<float> const& shorts, std::vector<Heal> const& heals, uint32 landMs, Config const& config, std::size_t self)
    {
        using Worth = std::tuple<uint32, bool, bool, float, float, float>;
        std::vector<std::optional<Worth>> worths(heals.size());
        std::optional<std::size_t> best;
        Worth top;
        for (std::size_t i = 0; i < heals.size(); ++i)
        {
            Heal const& heal = heals[i];
            if (heal.CastMs + config.LandSlackMs > landMs)
                continue;
            uint32 saved = 0;
            float given = 0.0f;
            bool all = true;
            for (std::size_t m = 0; m < shorts.size() && m < heal.Amounts.size(); ++m)
            {
                uint32 const weight = m == self ? 2 : 1;
                all = all && heal.Amounts[m] >= shorts[m];
                given += float(weight) * std::min(shorts[m], heal.Amounts[m]);
                if (shorts[m] > 0.0f && heal.Amounts[m] >= shorts[m])
                    saved += weight;
            }
            if (given <= 0.0f || (heal.Kept && !saved))
                continue;
            if (heal.Target < shorts.size() && shorts[heal.Target] > 0.0f)
                given = std::max(given, float(heal.Target == self ? 2 : 1) * heal.Restores);
            bool const low = heal.Restores > 0.0f;
            float const timeMs = float(std::max(heal.CastMs, config.GcdMs));
            Worth const worth{ saved, !heal.Kept, all && low, all ? heal.Fills * heal.Share / timeMs : 0.0f, all && !low ? -heal.Mana : 0.0f, given / timeMs };
            worths[i] = worth;
            if (!best || worth > top)
            {
                best = i;
                top = worth;
            }
        }
        if (!best)
            return best;
        // The first in the rotation's order that does about as well.
        auto const& [saved, unkept, low, fills, mana, given] = top;
        for (std::size_t i = 0; i < *best; ++i)
            if (std::optional<Worth> const& worth = worths[i])
            {
                auto const& [ofSaved, ofUnkept, ofLow, ofFills, ofMana, ofGiven] = *worth;
                if (ofSaved == saved && ofUnkept == unkept && ofLow == low
                    && (fills > 0.0f ? ofFills >= SAME_WORTH * fills : ofFills == fills && ofMana == mana && ofGiven >= SAME_WORTH * given))
                    return i;
            }
        return best;
    }

    bool DispelFirst(float lossPoints, Heal const& heal, std::vector<float> const& shorts, std::vector<uint32> const& landMs, std::vector<float> const& removed,
        Config const& config)
    {
        float gives = 0.0f;
        for (std::size_t i = 0; i < shorts.size() && i < heal.Amounts.size(); ++i)
        {
            float const left = shorts[i] - (i < removed.size() ? removed[i] : 0.0f);    // what the dispel leaves short
            if (left <= 0.0f || heal.Amounts[i] <= 0.0f)
                continue;
            gives += std::min(left, heal.Amounts[i]);
            if (heal.Amounts[i] >= shorts[i] && landMs[i] >= heal.CastMs + config.LandSlackMs && landMs[i] < config.GcdMs + heal.CastMs + config.LandSlackMs)
                return false;
        }
        return lossPoints > gives;
    }

    bool DeadlyDispelFirst(float lossPoints, float health, Dying const& tank, Config const& config)
    {
        return lossPoints > 0.0f && lossPoints >= health && HealsAll(config.GcdMs, { tank }, config);
    }

    std::optional<std::size_t> FullHealOn(std::vector<Falling> const& members)
    {
        bool const threatened = std::any_of(members.begin(), members.end(), [](Falling const& one) { return one.Tank && one.Threatened; });
        std::optional<std::size_t> best;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Falling const& one = members[i];
            if (!one.Dies || (threatened && !one.Tank && !one.Self) || (one.Answers && !one.Tank && one.DeadMs > OWN_ANSWER_MS))
                continue;
            if (one.HealthPct > FULL_HEAL_PCT)
            {
                bool othersFall = false;
                for (std::size_t k = 0; k < members.size(); ++k)
                    othersFall = othersFall || (k != i && (members[k].Dies || members[k].HealthPct <= FALLS_PCT));
                if (!one.LivesFull || one.Saved || one.HealthPct > BLOW_HEAL_PCT || one.DeadMs > LAST_MOMENT_MS || othersFall)
                    continue;
            }
            auto const order = [](Falling const& member) { return std::make_tuple(!member.Tank, member.Saved, !member.Self || member.Saved, member.DeadMs, member.HealthPct); };
            if (!best || order(one) < order(members[*best]))
                best = i;
        }
        return best;
    }

    char const* NoFullHeal(FullHealFacts const& facts)
    {
        return !facts.Ready ? "recovers" : facts.Bars ? "barred" : !facts.Acts ? "cannot_act" : !facts.Reach ? "out_of_reach" : !facts.Sight ? "no_sight"
            : !facts.Targets ? "parted" : !facts.Free ? "held" : facts.TankFirst ? "tank_threatened" : !facts.Dies ? "lives" : nullptr;
    }

    uint32 RunsOutMs(float nowPct, float lossPctPerSec, float healPctPerSec)
    {
        float const net = lossPctPerSec - healPctPerSec;
        float const ms = net > 0.0f ? std::max(0.0f, nowPct) / net * 1000.0f : 0.0f;
        return net <= 0.0f || ms >= 3600000.0f ? std::numeric_limits<uint32>::max() : uint32(ms);
    }

    bool FallsByLoss(float healthPct, float lostPct, uint32 overMs)
    {
        return healthPct <= FALLS_PCT && lostPct > 0.0f && overMs && RunsOutMs(healthPct, lostPct * 1000.0f / float(overMs), 0.0f) <= FALLS_MS;
    }

    bool HealsAll(uint32 startMs, std::vector<Dying> members, Config const& config)
    {
        std::sort(members.begin(), members.end(), [](Dying const& a, Dying const& b) { return a.DeadMs < b.DeadMs; });
        uint32 atMs = startMs;
        for (Dying const& one : members)
        {
            if (atMs + one.HealMs + config.LandSlackMs > one.DeadMs)
                return false;
            atMs += std::max(one.HealMs, config.GcdMs);
        }
        return true;
    }

    bool FillsAll(uint32 startMs, std::vector<Missing> members, Config const& config)
    {
        std::sort(members.begin(), members.end(), [](Missing const& a, Missing const& b) { return a.LandMs < b.LandMs; });
        uint32 atMs = startMs;
        for (Missing const& one : members)
        {
            if (one.Short <= 0.0f)
                continue;
            if (one.Amount <= 0.0f)
                return false;
            uint32 const stepMs = std::max(one.HealMs, config.GcdMs);
            for (float left = one.Short; left > 0.0f; left -= one.Amount)
            {
                if (atMs + one.HealMs + config.LandSlackMs > one.LandMs)
                    return false;
                atMs += stepMs;
            }
        }
        return true;
    }

    bool OutlivesAll(uint32 startMs, std::vector<Patient> members, std::vector<Cure> cures, Config const& config)
    {
        for (uint32 atMs = startMs;;)
        {
            constexpr uint32 LIVES = std::numeric_limits<uint32>::max();
            std::vector<uint32> deadMs(members.size(), LIVES);
            for (std::size_t i = 0; i < members.size(); ++i)
                if (std::optional<std::size_t> const last = DrainedBy(members[i].Health, members[i].Max, members[i].Absorb, members[i].Beats, config))
                    deadMs[i] = members[i].Beats[*last].Ms;
            auto const first = std::ranges::min_element(deadMs);
            if (first == deadMs.end() || *first == LIVES)
                return true;
            std::size_t const target = std::size_t(first - deadMs.begin());
            Cure* best = nullptr;
            float most = 0.0f;
            for (Cure& cure : cures)
            {
                if (cure.Target != target || !cure.Uses || cure.Amounts[target] <= 0.0f || atMs + cure.HealMs + config.LandSlackMs > *first)
                    continue;
                float gives = 0.0f;
                for (std::size_t i = 0; i < members.size(); ++i)
                    if (deadMs[i] != LIVES)
                        gives += cure.Amounts[i];
                if (float const perMs = gives / float(std::max(cure.HealMs, config.GcdMs)); perMs > most)
                {
                    most = perMs;
                    best = &cure;
                }
            }
            if (!best)
                return false;
            Beat landed{ atMs + best->HealMs, 0.0f };
            for (std::size_t i = 0; i < members.size(); ++i)
                if (best->Amounts[i] > 0.0f)
                {
                    landed.Amount = -best->Amounts[i];
                    std::vector<Beat>& beats = members[i].Beats;
                    beats.insert(std::ranges::upper_bound(beats, landed.Ms, {}, &Beat::Ms), landed);
                }
            atMs += std::max(best->HealMs, config.GcdMs);
            uint32 const spell = best->Spell;
            for (Cure& cure : cures)
                if (cure.Spell == spell)
                    --cure.Uses;
        }
    }

    bool LinkSaves(std::vector<float> const& heldPct, uint32 firstMs, Config const& config)
    {
        if (heldPct.size() < 2 || firstMs < LINK_BEAT_MS + config.LandSlackMs)
            return false;
        float const mean = std::accumulate(heldPct.begin(), heldPct.end(), 0.0f) / float(heldPct.size());
        return mean - std::ranges::min(heldPct) >= LINK_GAIN_PCT;
    }

    bool TankFirst(Dying const& tank, std::vector<Dying> const& others, Config const& config)
    {
        if (!HealsAll(0, { tank }, config))
            return false;
        // The heals go in the order in which the members fall, as long as they reach the tank too.
        uint32 othersMs = 0;
        for (Dying const& one : others)
            othersMs += std::max(one.HealMs, config.GcdMs);
        if (!others.empty() && std::ranges::all_of(others, [&](Dying const& one) { return one.DeadMs < tank.DeadMs; })
            && HealsAll(0, others, config) && HealsAll(othersMs, { tank }, config))
            return false;
        if (HealsAll(std::max(tank.HealMs, config.GcdMs), others, config))
            return true;
        Dying const& first = *std::min_element(others.begin(), others.end(), [](Dying const& a, Dying const& b) { return a.DeadMs < b.DeadMs; });
        return !HealsAll(std::max(first.HealMs, config.GcdMs), { tank }, config);
    }

    bool DropsCast(std::vector<float> const& shorts, std::vector<float> const& amounts, uint32 castLeftMs, uint32 fastestMs, uint32 landMs,
        Config const& config)
    {
        bool any = false;
        for (std::size_t m = 0; m < shorts.size(); ++m)
        {
            any = any || shorts[m] > 0.0f;
            if (shorts[m] > 0.0f && m < amounts.size() && amounts[m] > 0.0f)
                return false;
        }
        return any && fastestMs + config.LandSlackMs <= landMs && castLeftMs + fastestMs + config.LandSlackMs > landMs;
    }
}
