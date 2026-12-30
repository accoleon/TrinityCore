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

#include "BotDefensiveValue.h"
#include "BotHealProjectMath.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace BotDefensiveValue
{
    float Effect::TakesOff(Incoming const& hit) const
    {
        if (hit.Flies)
            return hit.Schools & Schools && Share >= 1.0f ? 1.0f : HealthShare;
        float left = hit.Schools & Schools ? 1.0f - Share : 1.0f;
        if (hit.Area)
            left *= 1.0f - AreaShare;
        // A stunned member dodges and parries nothing, whatever raises its chance to.
        if (hit.Melee && !hit.Behind && (hit.Unavoided <= 0.0f || StopsStun))
            left *= 1.0f - MeleeShare;
        if (hit.Unavoided > 0.0f && StopsStun)
            left *= hit.Unavoided;
        return 1.0f - left * (1.0f - HealthShare);
    }

    uint32 WeighedMs(Effect const& effect) { return std::clamp<uint32>(effect.DurationMs, 1000, WEIGHED_MS); }

    namespace
    {
        /// Calls \a take with each hit from \a fromMs on for \a lengthMs; a stream counts as one hit over the part past the horizon.
        template <class Take>
        void Walk(Outlook const& outlook, uint32 fromMs, uint32 lengthMs, Take const& take)
        {
            uint32 const toMs = std::min(fromMs + lengthMs, outlook.EndMs);
            for (Incoming const& hit : outlook.Hits)
                if (hit.Ms >= fromMs && hit.Ms < toMs)
                    take(hit, hit.Pct);
            uint32 const streamsMs = std::max(fromMs, outlook.HorizonMs);
            if (streamsMs < toMs)
                for (Incoming const& stream : outlook.Streams)
                    if (uint32 const endMs = std::min(toMs, stream.EndMs); endMs > streamsMs)
                        take(stream, stream.Pct * float(endMs - streamsMs) / 1000.0f);
        }
    }

    float LossPct(Outlook const& outlook, uint32 fromMs, uint32 lengthMs, Effect const* effect)
    {
        float loss = 0.0f;
        Walk(outlook, fromMs, lengthMs, [&](Incoming const& hit, float pct) { loss += !effect || effect->Answers(hit) ? pct : 0.0f; });
        return loss;
    }

    bool Carries(Outlook const& outlook, uint32 schools)
    {
        float loss = 0.0f, answered = 0.0f;
        Walk(outlook, 0, WEIGHED_MS, [&](Incoming const& hit, float pct)
        {
            loss += pct;
            answered += hit.Schools & schools ? pct : 0.0f;
        });
        return answered * 2.0f >= loss;
    }

    bool Carries(Outlook const& outlook, Effect const& effect)
    {
        return LossPct(outlook, 0, WEIGHED_MS, &effect) * 2.0f >= LossPct(outlook, 0, WEIGHED_MS);
    }

    float WorthPct(Outlook const& outlook, Effect const& effect, uint32 fromMs)
    {
        float shares = 0.0f, absorbable = 0.0f;
        Walk(outlook, fromMs, WeighedMs(effect), [&](Incoming const& hit, float pct)
        {
            float const off = pct * effect.TakesOff(hit);
            shares += off;
            if (hit.Schools & effect.AbsorbSchools)
                absorbable += pct - off;
        });
        return shares + std::min(effect.AbsorbPct, absorbable);
    }

    namespace
    {
        /// What \a option lets through of the damage of \a second. Its avoidance answers nothing of what comes from behind.
        float Lets(Planned const& option, Second const& second)
        {
            float const melee = second.Faces ? option.Takes.MeleeShare : 0.0f;
            return (1.0f - option.Takes.Share) * (1.0f - melee) * (1.0f - option.Takes.HealthShare);
        }
    }

    float ReachesPct(std::vector<Second> const& ahead, std::vector<Planned> const& options, uint32 ms, float deviations)
    {
        // The scatter of a second is that of a loss over this long.
        constexpr float SCATTER_SEC = 5.0f;
        float loss = 0.0f, squares = 0.0f;
        for (std::size_t at = 0; at < ahead.size() && at * 1000 < ms; ++at)
        {
            float const part = std::min(1.0f, float(ms - at * 1000) / 1000.0f);
            float left = 1.0f;
            for (Planned const& option : options)
                if (at < option.StandsSec)
                    left *= Lets(option, ahead[at]);
            loss += ahead[at].Pct * left * part;
            squares += SCATTER_SEC * part * ahead[at].ScatterPct * left * ahead[at].ScatterPct * left;
        }
        return loss + deviations * std::sqrt(squares);
    }

    HeldParts HeldSwings(std::vector<Held> const& held, uint32 at)
    {
        HeldParts out;
        float squares = 1.0f;
        for (Held const& one : held)
        {
            uint32 const end = uint32(std::max(0.0f, one.EndSec)), swing = std::max<uint32>(1, uint32(std::lround(one.SwingSec)));
            float rate = 1.0f;
            if (at < end)
                rate = 0.0f;
            else if (at < end + HELD_ROUNDS * swing)
                rate = (at - end) % swing ? 0.0f : float(swing);
            out.Loss += one.Share * (rate - 1.0f);
            // The blows of a round in one second add up by their squares, as they do spread over it.
            squares += one.SquaresShare * (rate - 1.0f);
        }
        out.Loss = std::max(0.0f, out.Loss);
        out.Scatter = std::sqrt(std::max(0.0f, squares));
        return out;
    }

    float LeastPct(std::vector<Second> const& ahead, std::vector<Planned> const& options, float healthPct, uint32 seconds, float deviations)
    {
        constexpr float SCATTER_SEC = 5.0f;     // the scatter of a second is that of a loss over this long
        constexpr std::size_t LAST_SEC = BLOW_MS / 1000;
        float health = healthPct, least = healthPct;
        std::vector<float> squares;
        for (std::size_t at = 0; at < std::min<std::size_t>(seconds, ahead.size()); ++at)
        {
            float left = 1.0f;
            for (Planned const& option : options)
                if (at < option.StandsSec)
                    left *= Lets(option, ahead[at]);
            health = std::min(100.0f, health + ahead[at].HealedPct - ahead[at].Pct * left);
            squares.push_back(SCATTER_SEC * ahead[at].ScatterPct * left * ahead[at].ScatterPct * left);
            float const last = std::accumulate(squares.end() - std::min(LAST_SEC, squares.size()), squares.end(), 0.0f);
            least = std::min(least, health - deviations * std::sqrt(last));
        }
        return least;
    }

    std::vector<Use> PlanUses(std::vector<Second> const& ahead, std::vector<Planned> const& options)
    {
        std::vector<Use> out(options.size());
        std::vector<float> left(ahead.size(), 1.0f);     // of each second's damage, what the defensives planned so far let through
        std::vector<std::vector<uint32>> uses(options.size());
        auto const secondsOf = [](Planned const& option) { return std::max<uint32>(1, option.Takes.DurationMs / 1000); };
        auto const lets = [&](Planned const& option, uint32 second) { return Lets(option, ahead[second]); };
        auto const stands = [&](Planned const& option, uint32 from, uint32 length)
        {
            for (uint32 at = from; at < std::min<uint32>(from + length, uint32(ahead.size())); ++at)
                left[at] *= lets(option, at);
        };
        std::vector<std::size_t> free;
        for (std::size_t i = 0; i < options.size(); ++i)
        {
            stands(options[i], 0, options[i].StandsSec);
            if (options[i].Free)
                free.push_back(i);
        }
        // The one that takes longest to come back opens the stand; the next goes up over the second half of it.
        std::stable_sort(free.begin(), free.end(), [&](std::size_t a, std::size_t b) { return options[a].RecoverySec > options[b].RecoverySec; });
        std::optional<std::pair<uint32, uint32>> before;
        for (std::size_t const i : free)
        {
            Planned const& option = options[i];
            uint32 at = option.ReadySec;
            while (at < ahead.size() && !ahead[at].Faces)
                ++at;
            if (before && at >= before->first && at < before->second)
                at = before->second;
            before = { at, at + secondsOf(option) / 2 };
            for (; at < ahead.size(); at += std::max(secondsOf(option), option.RecoverySec))
                stands(option, at, secondsOf(option));
        }
        while (true)
        {
            std::size_t best = options.size();
            uint32 bestAt = 0;
            float bestGain = LEAST_DANGER;
            for (std::size_t i = 0; i < options.size(); ++i)
            {
                Planned const& option = options[i];
                if (option.Free)
                    continue;
                uint32 const length = secondsOf(option);
                for (uint32 at = option.ReadySec; at < ahead.size(); ++at)
                {
                    if (std::any_of(uses[i].begin(), uses[i].end(), [&](uint32 use) { return (use > at ? use - at : at - use) < std::max(length, option.RecoverySec); }))
                        continue;
                    float gain = 0.0f;
                    for (uint32 second = at; second < std::min<uint32>(at + length, uint32(ahead.size())); ++second)
                        gain += ahead[second].Danger(left[second]) - ahead[second].Danger(left[second] * lets(option, second));
                    if (gain > bestGain)
                    {
                        best = i;
                        bestAt = at;
                        bestGain = gain;
                    }
                }
            }
            if (best == options.size())
                break;
            uses[best].push_back(bestAt);
            if (!bestAt)
                out[best].Now = true;
            else
                out[best].NextSec = std::min(out[best].NextSec.value_or(bestAt), bestAt);
            stands(options[best], bestAt, secondsOf(options[best]));
        }
        return out;
    }

    void Track::Add(float lossPct, uint32 nowMs)
    {
        if (_blocks.empty())
            _startMs = nowMs;
        std::size_t block = (nowMs - _startMs) / BLOCK_MS;
        if (block >= 2 * MOST_BLOCKS && block > _blocks.size() + MOST_BLOCKS)
        {
            // Nothing for as long as the whole track holds: it begins anew.
            _blocks.clear();
            _startMs = nowMs;
            block = 0;
        }
        if (block >= _blocks.size())
        {
            _blocks.resize(block + 1, 0.0f);
            _usual.clear();
            if (_blocks.size() > 2 * MOST_BLOCKS)
            {
                std::size_t const gone = _blocks.size() - MOST_BLOCKS;
                _blocks.erase(_blocks.begin(), _blocks.begin() + std::ptrdiff_t(gone));
                _startMs += uint32(gone) * BLOCK_MS;
                block -= gone;
            }
        }
        _blocks[block] = std::max(_blocks[block], lossPct);
        ++_count;
    }

    std::optional<float> Track::UsualBest(uint32 recoveryMs) const
    {
        auto const [known, fresh] = _usual.try_emplace(recoveryMs);
        if (!fresh)
            return known->second;
        std::size_t const length = std::max<std::size_t>(1, recoveryMs / BLOCK_MS);
        // The last block still fills.
        std::size_t const seen = _blocks.empty() ? 0 : _blocks.size() - 1;
        float sum = 0.0f;
        uint32 times = 0;
        for (std::size_t from = 0; from + (length + 1) / 2 <= seen; ++from)
            if (_blocks[from] > 0.0f)
            {
                sum += *std::max_element(_blocks.begin() + std::ptrdiff_t(from), _blocks.begin() + std::ptrdiff_t(std::min(seen, from + length)));
                ++times;
            }
        if (times)
            known->second = sum / float(times);
        return known->second;
    }

    float BarPct(Effect const& effect, Track const& track, Ahead const& ahead)
    {
        uint32 const recoveryMs = std::max<uint32>(effect.RecoveryMs, 1000);
        float const least = LEAST_LOSS_PCT * std::min(1.0f, float(recoveryMs) / float(FULL_RECOVERY_MS));
        float bar = FIRST_LOSS_PCT;
        if (std::optional<float> const usual = track.UsualBest(recoveryMs))
        {
            bool const ending = ahead.FightMs && *ahead.FightMs <= 2 * WEIGHED_MS && ahead.NextMs && recoveryMs <= *ahead.NextMs;
            float const best = ending ? std::min(*usual, ahead.RestPct) : *usual;
            bar = best * (!ahead.Tank && recoveryMs >= LONG_RECOVERY_MS ? LONG_WORTH_SHARE : WORTH_SHARE);
        }
        return std::max(bar, least) * float(WeighedMs(effect)) / float(WEIGHED_MS);
    }

    float DiesPct(float heaviestPct) { return std::max(DIES_PCT, heaviestPct * (BotHealProjectMath::HIT_ROLL_SPREAD - 1.0f)); }

    bool InDanger(Facts const& facts, Outlook const& outlook)
    {
        if (facts.Gathers)
            return facts.HealthPct + facts.ShortHealPct <= facts.ReachesPct;
        float const loss = std::max(LossPct(outlook, 0, BLOW_MS), facts.LostPct);
        float heaviest = 0.0f;
        for (Incoming const& hit : outlook.Hits)
            if (hit.Ms < BLOW_MS)
                heaviest = std::max(heaviest, hit.Pct);
        return facts.HealthPct <= HALF_PCT || facts.HealthPct - loss <= DiesPct(heaviest);
    }

    bool HealsFirst(Facts const& facts, float strikePct, float castPct)
    {
        float const healed = facts.HealthPct + facts.ShortHealPct;
        return facts.ShortHealPct > 0.0f && healed > std::max(facts.ReachesPct, facts.LostPct)
            && facts.HealthPct > std::max(strikePct, facts.LostPct * float(LEAST_ANSWER_MS) / float(LOST_MS)) && facts.HealthPct - castPct > DIES_PCT;
    }

    bool Opens(Facts const& facts, bool blowAhead)
    {
        if (facts.Gathers)
            return facts.Deadly;
        return facts.Deadly || (facts.Endangered && (!facts.Covered || facts.HealthPct <= HALF_PCT)) || (blowAhead && !facts.Covered);
    }

    bool BlowAhead(Facts const& facts, Outlook const& outlook)
    {
        float blows = 0.0f, heaviest = 0.0f;
        for (Incoming const& hit : outlook.Hits)
            if (hit.Pct >= HEAVY_PCT && hit.Ms < outlook.EndMs)
            {
                blows += hit.Pct;
                heaviest = std::max(heaviest, hit.Pct);
            }
        return blows > 0.0f && facts.HealthPct - blows <= DiesPct(heaviest);
    }

    float GoingPct(float lostPct, std::vector<Struck> const& struck)
    {
        float known = 0.0f, over = 0.0f;
        for (Struck const& hit : struck)
        {
            known += hit.Pct;
            over += hit.Over ? hit.Pct : 0.0f;
        }
        return known > 0.0f ? lostPct - std::min(lostPct, known) * over / known : lostPct;
    }

    Outlook WithFelt(Outlook outlook, float lostPct)
    {
        float const missing = (lostPct - LossPct(outlook, 0, LOST_MS)) * 1000.0f / float(LOST_MS);
        if (missing <= 0.0f)
            return outlook;
        for (uint32 at = 500; at < outlook.HorizonMs; at += 1000)
            outlook.Hits.push_back({ at, missing, 1, false, false });
        outlook.Streams.push_back({ 0, missing, 1, false, false });
        return outlook;
    }

    bool WearsStance(Outlook const& outlook, Effect const& stance, float healthPct, bool worn, uint32 changeMs)
    {
        constexpr uint32 STEP_MS = 500;
        float const taken = worn ? 1.0f - stance.Share : 1.0f;
        for (uint32 fromMs = 0; fromMs <= (worn ? changeMs : 0); fromMs += STEP_MS)
        {
            float blow = 0.0f, loss = 0.0f;
            Walk(outlook, fromMs, STANCE_LEAD_MS, [&](Incoming const& hit, float pct) { blow += stance.Answers(hit) ? pct / taken : 0.0f; });
            // What a blow leaves behind, a bleed most of all, kills after it: the stance stays on for that too.
            if (blow < STANCE_BLOW_PCT && (!worn || fromMs))
                continue;
            Walk(outlook, fromMs, BLOW_MS, [&](Incoming const& hit, float pct) { loss += stance.Answers(hit) ? pct / taken : pct; });
            if (healthPct - loss <= STANCE_LEAVES_PCT)
                return true;
        }
        return false;
    }

    std::optional<uint32> KeepsHealth(float healthPct, Outlook const& outlook)
    {
        if (healthPct < RETURN_HEALTH_PCT)
            return std::nullopt;
        float blow = 0.0f;
        std::optional<uint32> landsMs;
        for (Incoming const& hit : outlook.Hits)
        {
            if (hit.Melee || hit.Pct < HEAVY_PCT || hit.Ms > RETURN_LEAD_MS || hit.Ms >= outlook.EndMs)
                continue;
            blow += hit.Pct;
            landsMs = std::min(landsMs.value_or(hit.Ms), hit.Ms);
        }
        return blow >= RETURN_BLOW_PCT ? landsMs : std::nullopt;
    }

    bool TakesHealthBack(float healthPct, float savedPct, Outlook const& outlook)
    {
        if (savedPct - healthPct < RETURN_GAIN_PCT)
            return false;
        bool heavy = false;
        for (Incoming const& hit : outlook.Hits)
            heavy = heavy || (!hit.Melee && hit.Pct >= HEAVY_PCT && hit.Ms <= RETURN_CLEAR_MS);
        return !heavy || healthPct - LossPct(outlook, 0, RETURN_CLEAR_MS + 1) <= SAVED_PCT;
    }

    char const* NameOf(Verdict verdict)
    {
        switch (verdict)
        {
            case Verdict::Press: return "press";
            case Verdict::NoneReady: return "none_ready";
            case Verdict::Covered: return "covered";
            case Verdict::Healed: return "healed";
            case Verdict::FullHealth: return "full_health";
            case Verdict::UnderBar: return "under_bar";
            case Verdict::Waits: return "waits";
            case Verdict::Slow: return "slow";
            case Verdict::Planned: return "planned";
        }
        return "";
    }

    namespace
    {
        /// Whether the stretch ahead calls for a defensive of the member at all: `Press`, or why not.
        Verdict Calls(Facts const& facts, Outlook const& outlook)
        {
            if (facts.Deadly || facts.Gathers)
                return Verdict::Press;
            if (facts.Covered)
                return Verdict::Covered;
            if (facts.Endangered)
                return Verdict::Press;
            float const healed = std::clamp(facts.HealPctPerSec, 0.0f, HEAL_MAX_PCT_SEC) * float(WEIGHED_MS) / 1000.0f;
            if (facts.HealthPct - LossPct(outlook, 0, WEIGHED_MS) + healed > (facts.Tank ? LOW_TANK_PCT : LOW_PCT))
                return Verdict::Healed;
            return facts.HealthPct <= FULL_PCT || LossPct(outlook, 0, BLOW_MS) >= (facts.Tank ? BLOW_TANK_PCT : BLOW_PCT) ? Verdict::Press : Verdict::FullHealth;
        }
    }

    std::optional<Choice> Choose(Facts const& facts, Outlook const& outlook, std::vector<Effect> const& options, Track const& track, Verdict* verdict /*= nullptr*/,
        Ahead const& ahead /*= { }*/)
    {
        auto const say = [&](Verdict said) { if (verdict) *verdict = said; };
        if (options.empty())
        {
            say(Verdict::NoneReady);
            return std::nullopt;
        }
        if (Verdict const calls = Calls(facts, outlook); calls != Verdict::Press)
        {
            say(calls);
            return std::nullopt;
        }
        std::optional<Choice> best, later;     // `later`: the plan of the gather keeps it
        bool const slow = !facts.Deadly && !facts.Endangered && !facts.Tank && facts.HealthPct - std::max(LossPct(outlook, 0, BLOW_MS), facts.LostPct) > LEAVES_PCT;
        bool kept = false;
        for (std::size_t i = 0; i < options.size(); ++i)
        {
            // One that takes its bearer's own strikes away answers the danger of the next seconds, not a loss the healing has time for.
            if (options[i].StopsStrikes && !facts.Gathers && !facts.Endangered)
                continue;
            if (slow && options[i].RecoveryMs >= LONG_RECOVERY_MS)
            {
                kept = true;
                continue;
            }
            Choice const choice{ i, WorthPct(outlook, options[i]), LossPct(outlook, 0, WeighedMs(options[i]), &options[i]), BarPct(options[i], track, ahead) };
            if (facts.Gathers)
            {
                bool const absorb = options[i].AbsorbPct > 0.0f;
                bool const goes = i < ahead.Goes.size() && ahead.Goes[i];
                bool const planned = absorb ? choice.LossPct >= options[i].AbsorbPct * (goes ? FREE_SHARE : WORTH_SHARE) : goes;
                bool const keeps = !planned && i < ahead.Kept.size() && ahead.Kept[i];
                bool const falls = facts.Deadly || facts.Falls;
                if (!planned && (keeps ? !falls : !falls && !facts.Endangered))
                    continue;
                if (!planned && (choice.WorthPct < LEAST_WORTH_PCT || (absorb && choice.LossPct < options[i].AbsorbPct * FREE_SHARE)))
                    continue;
                // One after the other: under one that stands the next waits while the tank neither falls nor is at half its health.
                if (!planned && !falls && facts.Covered && facts.HealthPct > HALF_PCT)
                    continue;
                std::optional<Choice>& of = keeps ? later : best;
                if (!of || choice.WorthPct > of->WorthPct)
                    of = choice;
                continue;
            }
            // One that is back soon is not kept for a heavier moment while what comes leaves the member at half its health or less.
            bool const spends = !facts.Tank && options[i].RecoveryMs < LONG_RECOVERY_MS && facts.HealthPct - LossPct(outlook, 0, WEIGHED_MS) <= HALF_PCT;
            float const least = facts.Endangered || spends ? std::min(DANGER_LOSS_PCT, choice.BarPct) : choice.BarPct;
            if (choice.WorthPct >= LEAST_WORTH_PCT && (facts.Deadly || choice.LossPct >= least) && (!best || choice.WorthPct > best->WorthPct))
                best = choice;
        }
        if (later && (!best || best->WorthPct < later->WorthPct * FREE_SHARE))
            best = later;
        if (!best)
        {
            say(kept ? Verdict::Slow : facts.Gathers ? Verdict::Planned : Verdict::UnderBar);
            return std::nullopt;
        }
        if (!facts.Deadly && !facts.Gathers && LossPct(outlook, 0, WAIT_MS, &options[best->Index]) <= 0.0f
            && WorthPct(outlook, options[best->Index], WAIT_MS) > best->WorthPct * WAIT_GAIN)
        {
            say(Verdict::Waits);
            return std::nullopt;
        }
        say(Verdict::Press);
        return best;
    }

    std::optional<std::size_t> LastAnswer(std::vector<float> const& worths, std::optional<uint32> lastPressMs)
    {
        if (worths.empty() || (lastPressMs && *lastPressMs < LAST_AFTER_MS))
            return std::nullopt;
        auto const best = std::max_element(worths.begin(), worths.end());
        return *best >= LEAST_WORTH_PCT ? std::optional<std::size_t>(std::size_t(best - worths.begin())) : std::nullopt;
    }

    std::optional<std::size_t> Fittest(float projectedPct, std::vector<float> const& worths, std::vector<float> const& bars)
    {
        std::optional<std::size_t> best;
        bool bestSaves = false;
        auto const fit = [&](std::size_t i) { return worths[i] / std::max(1.0f, bars[i]); };
        for (std::size_t i = 0; i < worths.size(); ++i)
        {
            if (worths[i] <= 0.0f)
                continue;
            bool const saves = projectedPct + worths[i] >= SAVED_PCT;
            if (!best || (saves && !bestSaves) || (saves == bestSaves && (saves ? fit(i) > fit(*best) : worths[i] > worths[*best])))
            {
                best = i;
                bestSaves = saves;
            }
        }
        return best;
    }
}
