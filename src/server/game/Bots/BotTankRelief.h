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

#ifndef TRINITYCORE_BOT_TANK_RELIEF_H
#define TRINITYCORE_BOT_TANK_RELIEF_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

/// When a tank in a standing pack fight is relieved of its swings, and how: a member's area stun, or the tank's run out of the pack
/// to a place near by. A tank that runs takes about half the swings damage a second of one that stands, in logged dungeons and here,
/// and a stunned pack takes none; damage it deferred (Stagger) runs on meanwhile, so the answer comes ahead of the loss. Decided
/// from the loss projected on the tank alone: its own defensives, an external and a stun answer any tank's, a run only that of one that defers it.
namespace BotTankRelief
{
    /// The projection looks this far ahead: a deferred pool needs seconds to run down.
    constexpr uint32 AHEAD_MS = 4000;
    /// The healing of the last seconds counts for at most this a second (percent of maximum health): one large heal is no rate, and a tank
    /// healed up from low health is not healed so again. The loss is counted before that healing: a lower bound here puts a tank whose brews and
    /// healer keep up with its pack in need at full health.
    constexpr float HEAL_MAX_PCT_SEC = 20.0f;
    /// The tank is relieved when that leaves it less than this: its health swings by a third of its maximum round the projection.
    constexpr float UNDER_PCT = 50.0f;
    /// Fewer swinging creatures are no pack: their swings are not what kills it.
    constexpr uint32 MIN_ATTACKERS = 5;
    /// An area stun is asked when it takes this share of the creatures that swing at the tank.
    constexpr float STUN_SHARE = 0.5f;
    /// The next run waits this long from the last one's start, a run after a stun this long from its order.
    constexpr uint32 RUN_GAP_MS = 15000;
    constexpr uint32 AFTER_STUN_MS = 4000;
    /// A run's length, and what it ends at.
    constexpr float RUN_YDS[] = { 22.0f, 18.0f, 26.0f, 14.0f };
    constexpr uint32 RUN_BEARINGS = 16;
    constexpr float RUN_THERE_YD = 1.5f;
    constexpr uint32 RUN_MAX_MS = 6000;
    /// The pack follows in a bunch this wide on each side of the way: no member that fights at range stands in it.
    constexpr float WAY_CLEAR_YD = 7.0f;

    struct Facts
    {
        float NowPct = 100.0f;
        float RateLossPct = 0.0f;       // what the last seconds took from its health, over the look-ahead
        float DueLossPct = 0.0f;        // the hits due, over the look-ahead, on the scale of its health
        float DeferredPct = 0.0f;       // the ticks of its own deferred pool due by then (part of DueLossPct)
        float HealPctPerSec = 0.0f;
        uint32 Attackers = 0;           // the creatures that swing at it in reach
    };

    /// The loss the relief counts on. The rate and the hits due are two estimates of one loss, and each errs upward alone: the rate
    /// after a burst, the hits due when a shield has just ended or the swings are dodged. A tank that loses that much shows it in both. The pool's
    /// ticks are owed whatever the rate says.
    inline float LossPct(Facts const& facts) { return std::max(facts.DeferredPct, std::min(facts.RateLossPct, facts.DueLossPct)); }

    /// The health the tank is projected at after the look-ahead (percent; below 0: more is lost than it has).
    inline float AheadPct(Facts const& facts)
    {
        return facts.NowPct - LossPct(facts) + std::clamp(facts.HealPctPerSec, 0.0f, HEAL_MAX_PCT_SEC) * float(AHEAD_MS) / 1000.0f;
    }

    inline bool Needs(Facts const& facts) { return facts.Attackers >= MIN_ATTACKERS && AheadPct(facts) < UNDER_PCT; }

    /// Whether the need takes the longest defensive of a tank that defers its damage too: it is low, or the loss ahead leaves it next to nothing.
    /// At a need of less the healing outlasts the loss, and the defensive is away when the pool is at its largest. The loss ahead counts from
    /// `GRAVE_AHEAD_NOW_PCT` down: above it a tank that heals itself by its blows keeps a third of its health or more through the look-ahead.
    constexpr float GRAVE_NOW_PCT = 40.0f;
    constexpr float GRAVE_AHEAD_PCT = 20.0f;
    constexpr float GRAVE_AHEAD_NOW_PCT = 50.0f;
    constexpr bool Grave(bool defers, float nowPct, float aheadPct)
    {
        return !defers || nowPct <= GRAVE_NOW_PCT || (nowPct <= GRAVE_AHEAD_NOW_PCT && aheadPct < GRAVE_AHEAD_PCT);
    }

    /// Whether the swings of a pack count toward the death the longest defensive waits for by what reaches the tank's health alone (\a defers): the
    /// rest goes into its pool, whose ticks are counted themselves. At `GRAVE_NOW_PCT` or less they count whole.
    constexpr bool CountsDeferred(bool defers, float nowPct) { return defers && nowPct > GRAVE_NOW_PCT; }

    /// Whether the relief takes the stun \a spell. A pack that comes out of a stun swings all at once. Logged Brewmasters and Warlocks stop casts with
    /// Leg Sweep and Shadowfury: they are kept for that while the tank can run out of its pack (\a runs).
    constexpr uint32 SPELL_LEG_SWEEP = 119381, SPELL_SHADOWFURY = 30283;
    constexpr bool TakesStun(uint32 spell, bool runs) { return !runs || (spell != SPELL_LEG_SWEEP && spell != SPELL_SHADOWFURY); }

    /// Whether a tank at \a nowPct is relieved by a stun. The creatures' swings that come ready under it land together at its end, which costs a tank
    /// that takes them whole more than the stun spares it, unless it is so low that the seconds without swings are what it is healed in. One that
    /// defers its damage (\a defers) takes the release over time.
    constexpr float STUN_NOW_PCT = 35.0f;
    constexpr bool StunDue(bool defers, float nowPct) { return defers || nowPct <= STUN_NOW_PCT; }

    /// Whether an area stun that takes \a covers of \a attackers relieves the tank.
    constexpr bool StunRelieves(uint32 covers, uint32 attackers) { return covers > 0 && float(covers) >= STUN_SHARE * float(attackers); }

    /// The tank's own defensives and a member's external go first: a need younger than the first leaves both their moment, and an external is asked
    /// for once the tank's own had theirs.
    constexpr uint32 ANSWERS_MS = 1500;
    constexpr uint32 EXTERNAL_AFTER_MS = 700;
    /// A need not seen for this long is over; the next one begins anew.
    constexpr uint32 NEED_HOLD_MS = 1000;

    /// Whether the tank runs: it defers its damage (another tank's loss ends with the swings it mitigates, and it holds its pack where it stands), no own defensive nor external is still to go out for it (\a answersLeft, for the need's first
    /// `ANSWERS_MS`: \a needMs), no stun is on its way or holds, and the last run is long enough ago (\a sinceRunMs, \a sinceStunMs: the
    /// largest value when there was none).
    constexpr bool Runs(bool defers, bool answersLeft, uint32 needMs, bool stunOrdered, uint32 sinceStunMs, uint32 sinceRunMs)
    {
        return defers && (!answersLeft || needMs >= ANSWERS_MS) && !stunOrdered && sinceStunMs >= AFTER_STUN_MS && sinceRunMs >= RUN_GAP_MS;
    }

    /// Whether a healer gives its cast to a stun that takes hold \a delayMs after it: no other member of the party is below this health, and the tank
    /// without a heal lives until the stun holds and the heal after it lands. A tank that falls sooner lives by the heal alone.
    constexpr float HEALER_STUN_PCT = 70.0f;
    constexpr uint32 HEALER_GCD_MS = 1000, HEALER_HEAL_MS = 1300;
    inline bool HealerStuns(float lowestOtherPct, Facts const& facts, uint32 delayMs)
    {
        float const lossPct = LossPct(facts);
        return lowestOtherPct >= HEALER_STUN_PCT
            && facts.NowPct * float(AHEAD_MS) > lossPct * float(std::max(delayMs, HEALER_GCD_MS) + HEALER_HEAL_MS);
    }
    /// Whether a member's heal under way ends before the stun goes out: it has no more than this left.
    constexpr uint32 HEAL_ENDS_MS = 500;
    constexpr bool HealEndsFirst(uint32 castLeftMs) { return castLeftMs && castLeftMs <= HEAL_ENDS_MS; }

    /// Whether a spell is held back while the relief is due. Only what a plan keeps (\a kept: an own defensive, an external or group cooldown, a
    /// spell the guard plan names) waits its turn: for the longest defensive's moment (\a wallWaits), or while another answer of the member it
    /// covers stands or is ready (\a covered). An attack or a heal is never held: a tank that stops striking loses its mitigation and its pack.
    /// At the last moment (\a last: it dies within seconds at `LAST_PCT` or less) nothing is held.
    constexpr float LAST_PCT = 35.0f;
    constexpr bool Holds(bool kept, bool wallWaits, bool covered, bool last = false) { return kept && !last && (wallWaits || covered); }

    /// Whether a tank's own defensive is its mitigation, which no plan keeps back: a shield its rotation answers hits with (\a answersHits) whatever its
    /// recovery, and a defensive (\a wall) that is back within `SHORT_DEFENSIVE_MS`.
    constexpr uint32 SHORT_DEFENSIVE_MS = 60000;
    constexpr bool Mitigates(bool wall, bool answersHits, uint32 recoveryMs) { return answersHits || (wall && recoveryMs && recoveryMs <= SHORT_DEFENSIVE_MS); }

    /// How often a run that something else stopped is taken up again.
    constexpr uint32 RUN_RELAUNCHES = 3;

    /// Whether the tank draws its gather (\a gather, \a gathering: its chain's walk is under way; \a collapses: the pack closes at the stand): its walk or a
    /// wait of it (`BotPullLead`, `BotPullJail`) has its feet, so it is neither relieved nor on a relief run.
    constexpr bool Draws(bool gather, bool gathering, bool collapses) { return gather && gathering && !collapses; }

    using Point = std::pair<float, float>;

    /// The distance of \a p from the segment \a from to \a to.
    inline float WayYd(Point p, Point from, Point to)
    {
        float const dx = to.first - from.first, dy = to.second - from.second, len = dx * dx + dy * dy;
        float const t = len > 0.0f ? std::clamp(((p.first - from.first) * dx + (p.second - from.second) * dy) / len, 0.0f, 1.0f) : 0.0f;
        return std::hypot(p.first - from.first - t * dx, p.second - from.second - t * dy);
    }

    /// Whether the pack that follows the tank from \a from to \a to runs through one of \a members.
    inline bool ThroughMembers(Point from, Point to, std::vector<Point> const& members)
    {
        return std::any_of(members.begin(), members.end(), [&](Point const& member) { return WayYd(member, from, to) < WAY_CLEAR_YD; });
    }

    /// The ends of a run of a tank at \a from that holds a pack round \a pack, the best first: away from the pack before through it, a
    /// length earlier in RUN_YDS before a later one, and nearer the healer at \a healer.
    inline std::vector<Point> RunEnds(Point from, Point pack, Point healer)
    {
        std::vector<std::pair<float, Point>> ends;
        float const away = std::atan2(from.second - pack.second, from.first - pack.first);
        for (std::size_t length = 0; length < std::size(RUN_YDS); ++length)
            for (uint32 b = 0; b < RUN_BEARINGS; ++b)
            {
                float const angle = float(b) * 2.0f * float(M_PI) / float(RUN_BEARINGS);
                Point const end{ from.first + std::cos(angle) * RUN_YDS[length], from.second + std::sin(angle) * RUN_YDS[length] };
                float const turned = 1.0f - std::cos(angle - away);
                ends.push_back({ turned * 8.0f + float(length) * 3.0f + 0.3f * std::hypot(end.first - healer.first, end.second - healer.second), end });
            }
        std::stable_sort(ends.begin(), ends.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
        std::vector<Point> out;
        for (auto const& [cost, end] : ends)
            out.push_back(end);
        return out;
    }
}

#endif // TRINITYCORE_BOT_TANK_RELIEF_H
