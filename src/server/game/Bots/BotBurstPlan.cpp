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
        }
        return "unknown";
    }

    char const* EventName(Event event)
    {
        switch (event)
        {
            case Event::Opened:     return "opened";
            case Event::Passed:     return "passed";
            case Event::FightOver:  return "fight_over";
            case Event::BossDead:   return "boss_dead";
            case Event::Again:      return "again";
        }
        return "unknown";
    }

    bool Plan::HasAction(Action what) const
    {
        return std::any_of(Windows.begin(), Windows.end(), [&](Window const& window)
            { return std::any_of(window.Steps.begin(), window.Steps.end(), [&](Step const& step) { return step.What == what; }); });
    }

    std::vector<Change> Advance(Plan const& plan, std::vector<Progress>& progress, Facts const& facts, Config const& config)
    {
        std::vector<Change> changes;
        progress.resize(plan.Windows.size());
        auto const change = [&](std::size_t index, Phase to, Event event)
        {
            progress[index].At = to;
            changes.push_back({ index, event });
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

        // Whether a stand's window before \a index, of another pull, starts no more than `MergeMs` before \a startMs, or after it.
        auto const sameStand = [&](std::size_t index, uint32 startMs)
        {
            for (std::size_t i = 0; i < index; ++i)
                if (plan.Windows[i].At == Anchor::Stand && plan.Windows[i].AnchorId != plan.Windows[index].AnchorId
                    && (progress[i].At == Phase::Anchored || progress[i].At == Phase::Open)
                    && !Reached(progress[i].AnchoredMs + plan.Windows[i].AnchorMs + config.MergeMs, startMs))
                    return true;
            return false;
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
                    state.At = Phase::Anchored;
                    state.AnchoredMs = it->second;
                    state.Again = false;
                    anchored = i;
                }
            }
            else if (state.At != Phase::Over && !facts.Fighting)
                change(i, Phase::Over, Event::FightOver);
        }
        if (anchored < plan.Windows.size())
        {
            for (std::size_t i = 0; i < anchored; ++i)
                if (progress[i].At == Phase::Ahead)
                    change(i, Phase::Over, Event::Passed);
        }
        else if (!facts.Stands.empty() && facts.Bosses.empty())
            for (std::size_t i = 0; i < plan.Windows.size(); ++i)
                if (progress[i].At == Phase::Ahead && progress[i].Again)
                {
                    progress[i].At = Phase::Anchored;
                    progress[i].Again = false;
                    progress[i].AnchoredMs = std::max_element(facts.Stands.begin(), facts.Stands.end(),
                        [](auto const& a, auto const& b) { return int32(b.second - a.second) > 0; })->second;
                }

        for (std::size_t i = 0; i < plan.Windows.size(); ++i)
        {
            Progress& state = progress[i];
            if (state.At != Phase::Anchored || !Reached(state.AnchoredMs + plan.Windows[i].AnchorMs, facts.NowMs))
                continue;
            state.StartMs = state.AnchoredMs + plan.Windows[i].AnchorMs;
            ++state.Openings;
            change(i, Phase::Open, Event::Opened);
        }
        return changes;
    }

    std::set<uint32> StandingPulls(Standing const& standing)
    {
        if (standing.Fighting.empty() || (!standing.Held && !standing.Stands && !standing.Summoner))
            return {};
        std::set<uint32> pulls = standing.Fighting;
        if (standing.Summoner || (standing.Stands && (!standing.RestMs || standing.RestMs >= standing.RestMaxMs)))
            pulls.insert(standing.Gather.begin(), standing.Gather.end());
        return pulls;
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

    double StartsInSec(Window const& window, Progress const& progress, double anchorInSec, uint32 nowMs)
    {
        if (progress.At == Phase::Anchored)
            return std::max(0.0, double(int32(progress.AnchoredMs + window.AnchorMs - nowMs)) / 1000.0);
        if (anchorInSec < 0.0 || progress.Again)
            return 0.0;
        return anchorInSec + double(window.AnchorMs) / 1000.0;
    }

    bool Keeps(Step const& step, double startsInSec, Cooldown const& cooldown, Config const& config)
    {
        return !BackAfterUse(cooldown, startsInSec + double(step.OffsetMs) / 1000.0, config);
    }

    std::vector<Pending const*> Due(std::vector<Pending> const& pending, uint32 nowMs, Config const& config)
    {
        std::vector<Pending const*> due;
        for (Pending const& step : pending)
        {
            bool const away = step.ReadyInMs > config.SoonMs;
            if (Reached(step.FireAtMs, nowMs) && !away)
                due.push_back(&step);
            if (step.What == Action::Spell && !away)
                break;
        }
        return due;
    }

    uint32 DeadlineOf(uint32 fireAtMs, uint32 freeMs, Config const& config)
    {
        uint32 const own = fireAtMs + config.TryMs;
        uint32 const after = freeMs + config.AfterMs;
        return freeMs && int32(after - own) > 0 ? after : own;
    }
}
