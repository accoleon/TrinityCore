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

#include "BotBurstPlan.h"
#include <algorithm>

namespace BotBurstPlan
{
    namespace
    {
        bool Reached(uint32 atMs, uint32 nowMs) { return int32(nowMs - atMs) >= 0; }

        /// The start of a window that waits for its pack, from the gathered pack: negative when its first steps lie before that.
        int32 FromPackMs(Window const& window) { return window.AnchorMs - int32(window.LeadMs); }
    }

    char const* KindName(Kind kind)
    {
        return kind == Kind::Guard ? "guard" : "burst";
    }

    char const* CoverName(Cover cover)
    {
        return cover == Cover::Member ? "member" : cover == Cover::Party ? "party" : "self";
    }

    char const* AnchorName(Anchor anchor)
    {
        return anchor == Anchor::Boss ? "boss" : "stand";
    }

    char const* ActionName(Action action)
    {
        switch (action)
        {
            case Action::Spell:         return "spell";
            case Action::DamagePotion:  return "potion";
            case Action::Trinket:       return "trinket";
            case Action::RaidHaste:     return "haste";
            case Action::HealthPotion:  return "health_potion";
            case Action::Healthstone:   return "healthstone";
        }
        return "unknown";
    }

    char const* EventName(Event event)
    {
        switch (event)
        {
            case Event::Stood:      return "stood";
            case Event::Opened:     return "opened";
            case Event::NotGathered: return "not_gathered";
            case Event::Passed:     return "passed";
            case Event::FightOver:  return "fight_over";
            case Event::BossDead:   return "boss_dead";
            case Event::Again:      return "again";
            case Event::Reached:    return "reached";
            case Event::Moved:      return "moved";
        }
        return "unknown";
    }

    bool Plan::HasAction(Action what) const
    {
        return std::any_of(Windows.begin(), Windows.end(), [&](Window const& window)
            { return std::any_of(window.Steps.begin(), window.Steps.end(), [&](Step const& step) { return step.What == what; }); });
    }

    void SetLeads(Plan& plan, std::function<bool(Step const&)> const& waits, Config const& config)
    {
        std::map<std::pair<Anchor, uint32>, int64> first;
        for (Window const& window : plan.Windows)
            if (window.OpensOnPack())
                for (Step const& step : window.Steps)
                    if ((step.What == Action::Spell || step.What == Action::Trinket) && waits(step))
                    {
                        int64 const atMs = int64(window.AnchorMs) + step.OffsetMs;
                        auto const [it, added] = first.try_emplace({ window.At, window.AnchorId }, atMs);
                        if (!added)
                            it->second = std::min(it->second, atMs);
                    }
        for (Window& window : plan.Windows)
        {
            auto const it = window.OpensOnPack() ? first.find({ window.At, window.AnchorId }) : first.end();
            window.LeadMs = it != first.end() && it->second > 0 && it->second <= int64(config.MergeMs) ? uint32(it->second) : 0;
        }
    }

    std::map<uint32, uint32> PackMoments(Window const& window, uint32 spec, uint32 startMs, Config const& config)
    {
        std::vector<Step const*> steps;
        for (Step const& step : window.Steps)
            if (step.Spec == spec && step.What != Action::RaidHaste)
                steps.push_back(&step);
        std::stable_sort(steps.begin(), steps.end(), [](Step const* a, Step const* b) { return a->OffsetMs < b->OffsetMs; });
        std::map<uint32, uint32> moments;
        std::map<std::pair<Action, uint32>, std::pair<uint32, uint32>> used;    // a press -> its last moment in the plan and at the pack
        uint32 planned = 0, moment = startMs;
        for (Step const* const step : steps)
        {
            uint32 at = step->OffsetMs;
            if (auto const before = used.find({ step->What, step->Spell }); before != used.end())
                at = std::max(moment, before->second.second + (step->OffsetMs - before->second.first));
            else if (step->OffsetMs > startMs)
                at = moments.empty() ? startMs : moment + std::min(step->OffsetMs - planned, config.StepGapMs);
            at = std::min(at, step->OffsetMs);
            planned = step->OffsetMs;
            moment = std::max(moment, at);
            used[{ step->What, step->Spell }] = { planned, at };
            moments[step->Number] = at;
        }
        return moments;
    }

    void LayOpenings(Plan& plan, std::function<bool(Step const&)> const& waits, Config const& config)
    {
        for (std::size_t i = 0; i < plan.Windows.size(); ++i)
        {
            Window& opening = plan.Windows[i];
            if (!opening.OpensBoss())
                continue;
            for (std::size_t j = i + 1; j < plan.Windows.size(); ++j)
            {
                Window& later = plan.Windows[j];
                if (later.At != Anchor::Boss || later.AnchorId != opening.AnchorId || later.AnchorMs < opening.AnchorMs)
                    continue;
                std::erase_if(later.Steps, [&](Step const& step)
                {
                    if (!waits(step) || int64(later.AnchorMs) + step.OffsetMs > int64(config.BossOpenMs)
                        || std::any_of(opening.Steps.begin(), opening.Steps.end(), [&](Step const& has)
                            { return has.Spec == step.Spec && has.What == step.What && has.Spell == step.Spell; }))
                        return false;
                    Step moved = step;
                    moved.OffsetMs += uint32(later.AnchorMs - opening.AnchorMs);
                    moved.Number = 1;
                    for (Step const& has : opening.Steps)
                        if (has.Spec == step.Spec)
                            moved.Number = std::max(moved.Number, has.Number + 1);
                    opening.Steps.push_back(moved);
                    return true;
                });
            }
            std::map<uint32, std::map<uint32, uint32>> moments;
            for (Step const& step : opening.Steps)
                if (waits(step))
                    moments.try_emplace(step.Spec);
            for (auto& [spec, own] : moments)
                own = PackMoments(opening, spec, 0, config);
            for (Step& step : opening.Steps)
                if (waits(step))
                    step.OffsetMs = moments[step.Spec][step.Number];
        }
    }

    std::vector<Change> Advance(Plan const& plan, std::vector<Progress>& progress, Facts const& facts, Config const& config)
    {
        std::vector<Change> changes;
        progress.resize(plan.Windows.size());
        auto const change = [&](std::size_t index, Phase to, Event event)
        {
            progress[index].At = to;
            changes.push_back({ index, event, progress[index].StartMs });
        };

        if (facts.Wiped)
        {
            // The window the party wiped in is played again: a boss's with his next first blow, a stand's with the next stand.
            std::size_t last = plan.Windows.size();
            for (std::size_t i = 0; i < plan.Windows.size(); ++i)
            {
                Window const& window = plan.Windows[i];
                if (progress[i].At == Phase::Ahead)
                    continue;
                progress[i].Early = false;
                if (window.At == Anchor::Boss && !facts.Killed.count(window.AnchorId))
                    change(i, Phase::Ahead, Event::Again);
                else if (progress[i].At == Phase::Anchored || progress[i].At == Phase::Open)
                    last = i;
            }
            if (last < plan.Windows.size())
            {
                progress[last].Again = true;
                change(last, Phase::Ahead, Event::Again);
            }
            return changes;
        }

        // Whether a stand's window before \a index, of another pull, starts no more than `MergeMs` before \a startMs, or after it. A window with a longer
        // distance to its stand than that one is a later part of the same burst and holds other presses.
        auto const sameStand = [&](std::size_t index, uint32 startMs)
        {
            for (std::size_t i = 0; i < index; ++i)
                if (plan.Windows[i].At == Anchor::Stand && plan.Windows[i].AnchorId != plan.Windows[index].AnchorId
                    && plan.Windows[index].AnchorMs <= plan.Windows[i].AnchorMs
                    && (progress[i].At == Phase::Anchored || progress[i].At == Phase::Open)
                    && !Reached(progress[i].AnchoredMs + plan.Windows[i].AnchorMs + config.MergeMs, startMs))
                    return true;
            return false;
        };
        auto const waits = [&](std::size_t index) { return facts.WaitsForPack && plan.Windows[index].At == Anchor::Stand; };
        auto const anchor = [&](std::size_t index, uint32 atMs)
        {
            Progress& state = progress[index];
            state.At = Phase::Anchored;
            state.AnchoredMs = atMs;
            state.PackMs = 0;
            state.Stood = false;
            state.Again = false;
        };
        std::size_t anchored = plan.Windows.size();
        for (std::size_t i = 0; i < plan.Windows.size(); ++i)
        {
            Window const& window = plan.Windows[i];
            Progress& state = progress[i];
            if (window.At == Anchor::Boss && state.At != Phase::Over && facts.Killed.count(window.AnchorId))
            {
                change(i, Phase::Over, Event::BossDead);
                continue;
            }
            if (state.At == Phase::Ahead)
            {
                std::map<uint32, uint32> const& anchors = window.At == Anchor::Boss ? facts.Bosses : facts.Stands;
                auto it = anchors.find(window.AnchorId);
                bool const part = window.At == Anchor::Stand && it == anchors.end();
                if (part)
                    it = facts.Parts.find(window.AnchorId);
                if (it != (part ? facts.Parts : anchors).end())
                {
                    if (window.At == Anchor::Stand && sameStand(i, it->second + window.AnchorMs))
                    {
                        if (!part)
                            change(i, Phase::Over, Event::Passed);
                        continue;
                    }
                    anchor(i, it->second);
                    anchored = i;
                }
            }
            else if (state.At == Phase::Open && state.Early)
            {
                // It waits for its anchor: that is its fight, and one that never comes ends it.
                std::map<uint32, uint32> const& anchors = window.At == Anchor::Boss ? facts.Bosses : facts.Stands;
                if (auto const anchor = anchors.find(window.AnchorId); anchor != anchors.end())
                {
                    state.Early = false;
                    state.AnchoredMs = anchor->second;
                    state.StartMs = anchor->second + window.AnchorMs;
                    change(i, Phase::Open, Event::Reached);
                }
                else if (auto const coming = facts.Coming.find(i); coming != facts.Coming.end())
                {
                    // The anchor's projected time moves, and the steps still to come move with it.
                    state.AnchoredMs = coming->second;
                    if (uint32 const startMs = coming->second + window.AnchorMs; startMs != state.StartMs)
                    {
                        state.StartMs = startMs;
                        change(i, Phase::Open, Event::Moved);
                    }
                }
                else if (!facts.Fighting && Reached(state.AnchoredMs + config.EarlyOpenMs, facts.NowMs))
                    change(i, Phase::Over, Event::FightOver);
            }
            else if (state.At == Phase::Anchored && waits(i) && !facts.Fighting)
                change(i, Phase::Ahead, Event::NotGathered);
            else if (state.At != Phase::Over && !facts.Fighting)
                change(i, Phase::Over, Event::FightOver);
        }
        if (anchored < plan.Windows.size())
        {
            for (std::size_t i = 0; i < anchored; ++i)
                if (progress[i].At == Phase::Ahead || (progress[i].At == Phase::Anchored && waits(i) && !progress[i].PackMs
                    && int32(progress[anchored].AnchoredMs - progress[i].AnchoredMs) > int32(config.MergeMs)))
                    change(i, Phase::Over, Event::Passed);
        }
        else if (!facts.Stands.empty() && facts.Bosses.empty())
            for (std::size_t i = 0; i < plan.Windows.size(); ++i)
                if (progress[i].At == Phase::Ahead && progress[i].Again)
                {
                    anchor(i, std::max_element(facts.Stands.begin(), facts.Stands.end(),
                        [](auto const& a, auto const& b) { return int32(b.second - a.second) > 0; })->second);
                }

        for (auto const& [index, atMs] : facts.Coming)
            if (index < plan.Windows.size() && progress[index].At == Phase::Ahead && plan.Windows[index].AnchorMs < 0
                && Reached(atMs + plan.Windows[index].AnchorMs, facts.NowMs))
            {
                Progress& state = progress[index];
                state.AnchoredMs = atMs;
                state.StartMs = atMs + plan.Windows[index].AnchorMs;
                state.Early = true;
                state.Again = false;
                ++state.Openings;
                change(index, Phase::Open, Event::Opened);
            }
        // Whether a window before \a index hangs on the same stand, by the same pull or another one of the gather, and was played in this fight.
        auto const later = [&](std::size_t index)
        {
            for (std::size_t i = 0; i < index; ++i)
                if (plan.Windows[i].At == Anchor::Stand && progress[i].At == Phase::Open && progress[i].AnchoredMs == progress[index].AnchoredMs
                    && (plan.Windows[i].AnchorId == plan.Windows[index].AnchorId || plan.Windows[i].AnchorMs < plan.Windows[index].AnchorMs))
                    return true;
            return false;
        };
        for (std::size_t i = 0; i < plan.Windows.size(); ++i)
        {
            Progress& state = progress[i];
            if (state.At != Phase::Anchored)
                continue;
            if (waits(i))
            {
                bool const again = later(i);
                if (again && !facts.Gathered && facts.Remains == PackIs::Few)
                {
                    change(i, Phase::Over, Event::Passed);
                    continue;
                }
                bool const gathered = facts.Gathered || (again && facts.Remains == PackIs::Gathered);
                if (gathered && !state.PackMs)
                    state.PackMs = std::max(facts.NowMs, 1u);
                // The first window of a stand opens with the gathered pack. A later one holds the cooldowns that come back after it: it opens at its distance to
                // the stand, counted from the gathered pack, which must still be there.
                int32 const fromPackMs = again ? FromPackMs(plan.Windows[i]) : std::min(FromPackMs(plan.Windows[i]), 0);
                bool const opens = gathered && Reached(state.PackMs + std::max(fromPackMs, 0), facts.NowMs)
                    && (!again || state.Stood || plan.Windows[i].LeadMs || Reached(state.AnchoredMs + plan.Windows[i].AnchorMs, facts.NowMs));
                // A pack gathered faster than the logged one opens the window first: what does not wait for it keeps its own time.
                if (!state.Stood && (opens || Reached(state.AnchoredMs + plan.Windows[i].AnchorMs, facts.NowMs)))
                {
                    state.Stood = true;
                    state.StartMs = opens && !again && !plan.Windows[i].LeadMs ? facts.NowMs : state.AnchoredMs + plan.Windows[i].AnchorMs;
                    changes.push_back({ i, Event::Stood, state.StartMs });
                }
                if (!opens)
                    continue;
                state.StartMs = facts.NowMs + std::min(fromPackMs, 0);
                ++state.Openings;
                change(i, Phase::Open, Event::Opened);
                continue;
            }
            if (!Reached(state.AnchoredMs + plan.Windows[i].AnchorMs, facts.NowMs))
                continue;
            state.StartMs = state.AnchoredMs + plan.Windows[i].AnchorMs;
            if (facts.WaitsForPack && plan.Windows[i].OpensBoss())
            {
                if (facts.BossPackAway && !Reached(state.AnchoredMs + config.BossPackMs, facts.NowMs))
                {
                    state.PackMs = std::max(facts.NowMs, 1u);
                    continue;
                }
                // It waited: the first steps go out with the pack, the others at their distance to them.
                if (state.PackMs)
                    if (uint32 const packMs = facts.NowMs + uint32(std::min(FromPackMs(plan.Windows[i]), 0)); int32(packMs - state.StartMs) > 0)
                        state.StartMs = packMs;
            }
            ++state.Openings;
            change(i, Phase::Open, Event::Opened);
        }
        return changes;
    }

    std::set<uint32> StandingPulls(Standing const& standing)
    {
        if (standing.Fighting.empty() || (!standing.Held && !standing.Stands))
            return {};
        std::set<uint32> pulls = standing.Fighting;
        if (standing.Stands && (!standing.RestMs || standing.RestMs >= standing.RestMaxMs))
            pulls.insert(standing.Gather.begin(), standing.Gather.end());
        return pulls;
    }

    char const* PackName(PackIs pack)
    {
        switch (pack)
        {
            case PackIs::Gathered:  return "gathered";
            case PackIs::Away:      return "away";
            case PackIs::Few:       return "few";
            case PackIs::Worn:      return "worn";
        }
        return "unknown";
    }

    double BurstWaitSec(std::vector<Struck> const& pack, Config const& config)
    {
        auto const worth = [&](double begin)
        {
            double struck = 0.0;
            for (Struck const& creature : pack)
            {
                double const end = creature.LifeSec > 0.0 ? std::min(begin + config.BurstSec, creature.LifeSec) : begin + config.BurstSec;
                struck += std::max(0.0, end - std::max(begin, creature.InSec));
            }
            return struck * std::max(0.0, 1.0 - begin / config.BurstBackSec);
        };
        double best = 0.0, most = worth(0.0);
        for (Struck const& creature : pack)
            if (double const now = worth(creature.InSec); now > most || (now == most && creature.InSec < best))
            {
                most = now;
                best = creature.InSec;
            }
        return best;
    }

    bool Follows(uint32 cameMs, uint32 stoodMs, Config const& config)
    {
        return stoodMs && cameMs && Reached(stoodMs + config.GapMs, cameMs);
    }

    PackIs Gathers(Pack const& pack, Config const& config)
    {
        if (!pack.Stands || !pack.At || pack.WaitSec > 0.0)
            return PackIs::Away;
        if (!pack.Boss && double(pack.At) < config.PackLeft * double(pack.Most))
            return PackIs::Few;
        return pack.Health < config.PackHealth ? PackIs::Worn : PackIs::Gathered;
    }

    PackIs Remains(Pack const& pack, Config const& config)
    {
        double const least = pack.Boss ? 0.0 : config.PackLeft * double(pack.Most);
        if (double(pack.Fighting + pack.Undrawn) < least)
            return PackIs::Few;
        return pack.Stands && pack.At && double(pack.At) >= least ? PackIs::Gathered : PackIs::Away;
    }

    bool BossPackAway(Pack const& pack, Config const& config)
    {
        return pack.Bosses && pack.Fighting > pack.Bosses && Gathers(pack, config) == PackIs::Away;
    }

    double BossInSec(double projectedSec, double carriedInSec)
    {
        if (carriedInSec < 0.0 || projectedSec < 0.0)
            return std::max(projectedSec, carriedInSec);
        return std::min(projectedSec, carriedInSec);
    }

    Cooldown BeforeUse(Cooldown cooldown)
    {
        cooldown.Ready = std::min(cooldown.Ready + 1, cooldown.Charges);
        if (cooldown.Ready == cooldown.Charges)
            cooldown.NextSec = 0.0;
        return cooldown;
    }

    bool BackAfterUse(Cooldown const& cooldown, double inSec, Config const& config)
    {
        if (!cooldown.Ready)
            return cooldown.NextSec <= inSec + config.LateSec;
        if (cooldown.Ready > 1)
            return true;
        // The last use goes now: the next one is the charge already on its way, or one that starts to come back with the use.
        double const back = cooldown.Charges > 1 && cooldown.NextSec > 0.0 ? cooldown.NextSec : cooldown.Sec;
        return back <= inSec + config.LateSec;
    }

    bool FullAfterUse(Cooldown const& cooldown, double inSec, Config const& config)
    {
        if (cooldown.Charges <= 1 || !cooldown.Ready)
            return BackAfterUse(cooldown, inSec, config);
        uint32 const away = cooldown.Charges - std::min(cooldown.Ready, cooldown.Charges);
        double const nextSec = away && cooldown.NextSec > 0.0 ? cooldown.NextSec : cooldown.Sec;
        return nextSec + double(away) * cooldown.Sec <= inSec + config.LateSec;
    }

    double StartsInSec(Window const& window, Progress const& progress, double anchorInSec, uint32 nowMs)
    {
        if (progress.At == Phase::Anchored)
            return std::max(0.0, double(int32((progress.PackMs && window.At == Anchor::Stand ? progress.PackMs + FromPackMs(window) : progress.AnchoredMs + window.AnchorMs) - nowMs)) / 1000.0);
        if (anchorInSec < 0.0 || progress.Again)
            return 0.0;
        return std::max(0.0, anchorInSec + double(window.AnchorMs) / 1000.0);
    }

    bool BreaksCast(uint32 lateMs, uint32 castLeftMs, bool saves, uint32 boundMs)
    {
        return castLeftMs && !saves && lateMs + castLeftMs > boundMs;
    }

    std::optional<std::size_t> StandInOf(Cover cover, std::vector<StandIn> const& others, uint32 leftMs)
    {
        std::optional<std::size_t> best;
        if (cover == Cover::Self)
            return best;
        for (std::size_t i = 0; i < others.size(); ++i)
        {
            StandIn const& one = others[i];
            if (!one.Able || one.ReadyInMs > leftMs)
                continue;
            if (!best || std::pair(one.Kept, one.RecoveryMs) < std::pair(others[*best].Kept, others[*best].RecoveryMs))
                best = i;
        }
        return best;
    }

    bool Keeps(Step const& step, double startsInSec, Cooldown const& cooldown, Config const& config, bool whole)
    {
        double const inSec = startsInSec + double(step.OffsetMs) / 1000.0;
        return whole ? !FullAfterUse(cooldown, inSec, config) : !BackAfterUse(cooldown, inSec, config);
    }

    bool GoesBeforeBoss(Window const& window, double startsInSec, Cooldown const& cooldown)
    {
        if (window.At != Anchor::Boss || !cooldown.Ready || startsInSec <= cooldown.Sec / 2.0)
            return false;
        return std::none_of(window.Steps.begin(), window.Steps.end(), [](Step const& step) { return step.What == Action::RaidHaste; });
    }

    std::vector<Pending const*> Due(std::vector<Pending> const& pending, uint32 nowMs, Config const& config)
    {
        std::vector<Pending const*> due;
        for (Pending const& step : pending)
        {
            if (step.Alone)
                continue;
            bool const away = step.ReadyInMs > config.SoonMs;
            if (Reached(step.FireAtMs, nowMs) && !away)
                due.push_back(&step);
            if (step.What == Action::Spell && !away)
                break;
        }
        return due;
    }

    uint32 DeadlineOf(Action what, uint32 fireAtMs, uint32 freeMs, Config const& config)
    {
        if (what == Action::RaidHaste)
            return fireAtMs + config.HasteTryMs;
        uint32 const own = fireAtMs + config.TryMs;
        uint32 const after = freeMs + config.AfterMs;
        return freeMs && int32(after - own) > 0 ? after : own;
    }

    bool PackFirst(Window const& window, Progress const& progress, uint32 nowMs, Config const& config)
    {
        if (window.At != Anchor::Stand)
            return false;
        if (progress.At == Phase::Anchored)
            return (progress.Stood || (window.LeadMs && FromPackMs(window) <= 0)) && !Reached(progress.AnchoredMs + window.AnchorMs + config.ComeMs, nowMs);
        uint32 lastMs = 0;
        for (Step const& step : window.Steps)
            lastMs = std::max(lastMs, step.OffsetMs);
        return progress.At == Phase::Open && !progress.Early && !Reached(progress.StartMs + lastMs + config.TryMs, nowMs);
    }
}
