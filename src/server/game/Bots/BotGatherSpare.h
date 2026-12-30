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

#ifndef TRINITYCORE_BOT_GATHER_SPARE_H
#define TRINITYCORE_BOT_GATHER_SPARE_H

#include "BotGatherProjection.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

/// What a keystone party does with the seconds its key can spare: it buys safety with them. A pull waits for the fight that runs
/// while the seconds that costs fit in the gather's share of the spare ones, or are fewer than the avoided deaths would cost the
/// key: a key with nothing to spare has no seconds for a death either. Plain functions over numbers, free of units.
namespace BotGatherSpare
{
    /// A place on the way of the log a route is taken from: at \a Sec of its key it had \a Forces enemy forces and \a Bosses killed.
    /// \a Pace: our parties' seconds from there to the end over the log's.
    struct Place { double Sec = 0.0; uint32 Forces = 0; uint32 Bosses = 0; double Pace = 1.0; };

    /// The way of one log, in the order of its seconds (the last place is its end).
    struct Way { std::vector<Place> Places; };

    // Seconds kept back for what the pace does not hold: what one death costs a key, for a whole route ahead. The less is left of it the less can happen.
    constexpr double RESERVE_SEC = 60.0;
    // The key's own pace counts against the way's as its seconds do against these, and stays within the bounds: a wipe slows a key once.
    constexpr double PACE_WEIGHT_SEC = 600.0;
    constexpr double PACE_LEAST = 0.8;
    constexpr double PACE_MOST = 1.3;
    // The key level the ways' paces were read at, what a creature's health grows by with each level, and the part of a key spent in fights.
    constexpr uint32 PACE_KEY_LEVEL = 20;
    constexpr double LEVEL_HEALTH = 1.1;
    constexpr double FIGHT_SHARE = 0.88;
    // Fights with a death over the deaths projected: a gather that begins with nothing else fighting, and a pull that joins a fight.
    constexpr double FRESH_SEEN = 0.17;
    constexpr double BESIDE_SEEN = 0.28;
    // What one avoided death may cost: the spare seconds over this, for a whole route ahead. Lower values spend the seconds on the early gathers,
    // which hold little, and leave none for the pulls that join a fight; higher ones give each gather less than any cut costs, and the seconds go unused.
    constexpr double ROUTE_AVOIDED = 0.2;
    // The rest of the route counts as no less than this: the last gathers do not spend all that is left on next to nothing.
    constexpr double ROUTE_LEFT_LEAST = 0.2;
    // A cut or a wait is made for no less than this share of the deaths at stake.
    constexpr double LEAST_SHARE_AVOIDED = 0.25;
    // How far the end of a key scatters around what its spare seconds say, for a whole route ahead.
    constexpr double END_SCATTER_SEC = 80.0;
    // Between two fights, beside the walk: the party gathers and recovers.
    constexpr double BETWEEN_SEC = 4.0;

    /// The second at which the log of \a way had \a forces and \a bosses.
    inline double LogSec(Way const& way, uint32 forces, uint32 bosses)
    {
        double at = 0.0;
        for (Place const& place : way.Places)
        {
            at = place.Sec;
            if (place.Forces >= forces && place.Bosses >= bosses)
                break;
        }
        return forces || bosses ? at : 0.0;
    }

    /// The second of the log of \a way a key with \a forces and \a bosses is at: `LogSec`, but forces beyond those of the log's last boss count no more
    /// than their share of the whole way. One creature more than the log had is not worth its walk to the next gather.
    inline double AtSec(Way const& way, uint32 forces, uint32 bosses)
    {
        double at = LogSec(way, forces, bosses);
        if (way.Places.empty() || !way.Places.back().Forces)
            return at;
        Place boss;
        for (Place const& place : way.Places)
            if (place.Bosses <= bosses && place.Bosses > boss.Bosses)
                boss = place;
        if (boss.Bosses == bosses && bosses && forces >= boss.Forces)
            at = std::min(at, boss.Sec + double(forces - boss.Forces) * way.Places.back().Sec / double(way.Places.back().Forces));
        return at;
    }

    /// The log's draw of one gather: the second of its first blow, and whether this key has begun that gather.
    struct Draw { double Sec = 0.0; bool Begun = false; };

    /// The second of the log a key is at, by its forces and bosses at \a atSec: no later than the log's first blow at the next gather the key has not
    /// begun (\a draws, in the order of their seconds), and as far into the last one it has begun as it fights by now (\a foughtSec, in seconds of the
    /// log): the forces of a gather count only as it dies.
    inline double BeforeNextDraw(double atSec, std::vector<Draw> const& draws, double foughtSec)
    {
        std::size_t next = draws.size();
        while (next && !draws[next - 1].Begun)
            --next;
        if (next && foughtSec > 0.0)
            atSec = std::max(atSec, draws[next - 1].Sec + foughtSec);
        return next < draws.size() ? std::min(atSec, draws[next].Sec) : atSec;
    }

    /// \a pace, read at PACE_KEY_LEVEL, for a key of \a keyLevel: the fights last as much longer as the creatures have more health.
    inline double PaceAt(double pace, uint32 keyLevel)
    {
        return pace * (1.0 + FIGHT_SHARE * (std::pow(LEVEL_HEALTH, double(keyLevel) - double(PACE_KEY_LEVEL)) - 1.0));
    }

    /// The seconds the log still needed from there.
    inline double LeftSec(Way const& way, uint32 forces, uint32 bosses)
    {
        return way.Places.empty() ? 0.0 : way.Places.back().Sec - LogSec(way, forces, bosses);
    }

    /// Our parties' seconds over the log's from \a logSec to the end: those of the last place it has passed.
    inline double PaceFrom(Way const& way, double logSec)
    {
        double pace = way.Places.empty() ? 1.0 : way.Places.front().Pace;
        for (Place const& place : way.Places)
            if (place.Sec <= logSec)
                pace = place.Pace;
        return pace;
    }

    /// Our seconds over the log's for the rest of the key: the way's from there, moved by how this key's \a playedSec (without penalties) stand to what
    /// our parties need to get there.
    inline double PaceOf(Way const& way, double playedSec, double logSec)
    {
        double const rest = PaceFrom(way, logSec);
        if (playedSec <= 0.0 || logSec <= 0.0 || way.Places.empty())
            return rest;
        double const endSec = way.Places.back().Sec, usualSec = endSec * way.Places.front().Pace - (endSec - logSec) * rest;
        double const own = usualSec > 0.0 ? std::clamp(playedSec / usualSec, PACE_LEAST, PACE_MOST) : 1.0;
        return rest * (1.0 + (own - 1.0) * logSec / (logSec + PACE_WEIGHT_SEC));
    }

    /// The seconds the key can spare: its limit less its clock (\a elapsedSec, penalties included), the rest of the way at \a pace and the
    /// reserve for the share \a routeLeft of the route.
    inline double SpareSec(double limitSec, double elapsedSec, double leftSec, double pace, double routeLeft)
    {
        return limitSec - elapsedSec - leftSec * pace - RESERVE_SEC * std::clamp(routeLeft, ROUTE_LEFT_LEAST, 1.0);
    }

    /// The deaths to expect of a fight whose chances add up to \a deaths.
    inline double Expected(double deaths, bool beside) { return deaths * (beside ? BESIDE_SEEN : FRESH_SEEN); }

    /// The part of \a spareSec that \a avoided deaths are worth while the share \a routeLeft of the route is ahead: the seconds are shared out by the
    /// deaths they avoid, so a dangerous gather gets more. Never more than there are.
    inline double ShareSec(double spareSec, double avoided, double routeLeft)
    {
        return spareSec <= 0.0 || avoided <= 0.0 ? 0.0
            : spareSec * std::min(1.0, avoided / (ROUTE_AVOIDED * std::clamp(routeLeft, ROUTE_LEFT_LEAST, 1.0)));
    }

    /// What \a deaths cost the key at the least, \a tank of them the tank's.
    inline double CostSec(double deaths, double tank)
    {
        return deaths * BotGatherProjection::FIRST_DEATH_SEC + std::clamp(tank, 0.0, deaths) * (BotGatherProjection::TANK_DEATH_SEC - BotGatherProjection::FIRST_DEATH_SEC);
    }

    /// The seconds \a avoided deaths are worth, \a tank of them the tank's: their share of the spare ones, and what they would cost the key at the least.
    inline double WorthSec(double spareSec, double avoided, double routeLeft, double tank = 0.0)
    {
        return avoided <= 0.0 ? 0.0 : std::max(ShareSec(spareSec, avoided, routeLeft), CostSec(avoided, tank));
    }

    /// The chance that a key ends past its limit with \a spareSec left (`SpareSec`) and the share \a routeLeft of the route ahead.
    inline double LateChance(double spareSec, double routeLeft)
    {
        double const ahead = std::clamp(routeLeft, ROUTE_LEFT_LEAST, 1.0);
        return 0.5 * std::erfc((spareSec + RESERVE_SEC * ahead) / (END_SCATTER_SEC * std::sqrt(2.0 * ahead)));
    }

    /// Whether a pull waits for the end of the fight that runs: together the two hold \a with deaths, one after the other \a apart, and the one
    /// fight saves \a savedSec. A death fails a key as its limit does: the pull waits as well while that avoids more of the one than it adds to the other.
    inline bool Waits(double with, double apart, double savedSec, double spareSec, double routeLeft)
    {
        double const avoided = with - apart;
        return avoided > 0.0 && avoided >= LEAST_SHARE_AVOIDED * with && (savedSec <= WorthSec(spareSec, avoided, routeLeft)
            || avoided >= LateChance(spareSec - savedSec, routeLeft) - LateChance(spareSec, routeLeft));
    }
}

#endif // TRINITYCORE_BOT_GATHER_SPARE_H
