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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_HEAL_PROJECT_MATH_H
#define TRINITYCORE_BOT_HEAL_PROJECT_MATH_H

#include "BotTurn.h"
#include "Define.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

/// The arithmetic of a healer's projection of one member's health (`BotRotationMgr::ProjectedHealthPct`), kept free of
/// units so the offline tests read it: when a creature walking in reaches its victim, how many swings and periodic ticks
/// land inside a look-ahead, the share of the member's incoming damage that reaches its health, and the projected loss.
namespace BotHealProjectMath
{
    /// A creature that never reaches its victim inside any look-ahead.
    constexpr uint32 NEVER_MS = std::numeric_limits<uint32>::max();

    /// Milliseconds until a creature \a distYd from its victim stands inside its melee reach \a reachYd, running at
    /// \a speedYdPerS, plus \a victimWalkMs: the victim's own remaining walk to where it stops (a tank bringing a chained
    /// gather to its stand). 0 inside reach; `NEVER_MS` for a creature that cannot move.
    inline uint32 ArrivalMs(float distYd, float reachYd, float speedYdPerS, uint32 victimWalkMs)
    {
        if (distYd <= reachYd)
            return 0;
        if (speedYdPerS <= 0.1f)
            return NEVER_MS;
        float const ms = (distYd - reachYd) / speedYdPerS * 1000.0f + float(victimWalkMs);
        return ms >= float(NEVER_MS) ? NEVER_MS : uint32(ms);
    }

    /// The swings one melee stream lands inside \a lookAheadMs. A creature inside reach whose next swing is due within the
    /// look-ahead counts its swing rate, at least one swing (`max(1, look-ahead / attack time)`): the attack timer of a
    /// creature in reach is not a reliable swing time (it reads 0 while the creature turns or steps), and the rate holds a
    /// look-ahead that straddles two swings to the stream's rate. A creature still walking in counts the part of the
    /// look-ahead left after it arrives, `(look-ahead - arrival) / attack time`.
    inline float SwingsWithin(uint32 lookAheadMs, uint32 firstMs, uint32 intervalMs, bool arriving)
    {
        float const interval = float(std::max<uint32>(1, intervalMs));
        if (firstMs > lookAheadMs)
            return 0.0f;
        if (arriving)
            return float(lookAheadMs - firstMs) / interval;
        return std::max(1.0f, float(lookAheadMs) / interval);
    }

    /// The ticks of a periodic aura effect inside \a lookAheadMs: the next one at \a timerMs (at least 1 ms), then one per
    /// \a periodMs, none past the aura's remaining \a durationMs (negative: permanent). \a groundHeld: an enemy's aura with no
    /// duration of its own (a ground effect such as Rotten Ground holds it while the member stands inside, and the member
    /// walks out of it) counts its next tick only.
    inline uint32 PeriodicTicksWithin(int32 timerMs, int32 periodMs, int32 durationMs, uint32 lookAheadMs, bool groundHeld = false)
    {
        if (periodMs <= 0)
            return 0;
        uint32 ticks = 0;
        for (int64 at = std::max<int32>(1, timerMs); at <= int64(lookAheadMs) && (durationMs < 0 || at <= durationMs); at += periodMs)
            ++ticks;
        return groundHeld ? std::min<uint32>(ticks, 1) : ticks;
    }

    /// The ticks of a periodic aura effect inside \a lookAheadMs as `PeriodicTicksWithin`, each tick from \a changeAtMs on
    /// weighted \a scaleAfter: a Brewmaster's Stagger ticks after the Purifying Brew it has ready shrink with the pool it clears.
    inline float PeriodicTicksScaled(int32 timerMs, int32 periodMs, int32 durationMs, uint32 lookAheadMs, uint32 changeAtMs, float scaleAfter)
    {
        if (periodMs <= 0)
            return 0.0f;
        float ticks = 0.0f;
        for (int64 at = std::max<int32>(1, timerMs); at <= int64(lookAheadMs) && (durationMs < 0 || at <= durationMs); at += periodMs)
            ticks += at >= int64(changeAtMs) ? scaleAfter : 1.0f;
        return ticks;
    }

    /// The share of the Stagger pool \a pool that Purifying Brew leaves: it clears \a clearPct percent of the pool, at least
    /// \a minPctOfMax percent of the maximum health \a maxHealth, never more than the pool (`spell_monk_purifying_brew`).
    inline float PurifyLeft(double pool, double clearPct, double minPctOfMax, double maxHealth)
    {
        if (pool <= 0.0)
            return 1.0f;
        double const cleared = std::min(pool, std::max(pool * clearPct / 100.0, maxHealth * minPctOfMax / 100.0));
        return float((pool - cleared) / pool);
    }

    /// The first health share of \a sums (applied, absorbed pairs, most specific first) whose total holds \a minTotal; 1 when
    /// none does. The projection reads the hit's school kind over the window, then over the member's longer history, then
    /// both kinds together.
    template <std::size_t N>
    inline float FirstShare(std::pair<double, double> const (&sums)[N], double minTotal)
    {
        for (auto const& [applied, absorbed] : sums)
            if (applied + absorbed > 0.0 && applied + absorbed >= minTotal)
                return float(applied / (applied + absorbed));
        return 1.0f;
    }

    /// The share of a cast at \a targets different random members out of \a inRange that one of them expects to take.
    inline float RandomTargetShare(uint32 targets, uint32 inRange)
    {
        return inRange ? std::min(1.0f, float(std::max<uint32>(targets, 1)) / float(inRange)) : 0.0f;
    }

    /// A unit a chained cast may jump from or to: its middle and its combat reach.
    struct ChainUnit
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        float Reach = 0.0f;
    };

    /// Whether a jump of \a jumpYd goes from \a from to \a to: it is measured between their edges (`WorldObject::IsWithinDist`).
    inline bool JumpReaches(ChainUnit const& from, ChainUnit const& to, float jumpYd)
    {
        return std::hypot(to.X - from.X, to.Y - from.Y, to.Z - from.Z) < jumpYd + from.Reach + to.Reach;
    }

    /// The share of a chained cast at \a first that the member \a self of \a others takes: every member the jumps reach, each
    /// at most \a jumpYd from the unit before (\a fromFirst: from the first one), when there are \a jumps for all of them, and an even
    /// part when there are fewer.
    inline float ChainJumpShare(ChainUnit const& first, std::vector<ChainUnit> const& others, std::size_t self, uint32 jumps, float jumpYd,
        bool fromFirst = false)
    {
        std::vector<bool> reached(others.size(), false);
        std::vector<ChainUnit> from{ first };
        for (std::size_t at = 0; at < (fromFirst ? 1 : from.size()); ++at)
            for (std::size_t i = 0; i < others.size(); ++i)
                if (!reached[i] && JumpReaches(from[at], others[i], jumpYd))
                {
                    reached[i] = true;
                    from.push_back(others[i]);
                }
        return self < reached.size() && reached[self] ? RandomTargetShare(jumps, uint32(from.size() - 1)) : 0.0f;
    }

    /// The share of a cast's hit that a member its jumps may strike (\a share) is counted on to take: all of it when no interrupt holds the cast
    /// (\a goesThrough) and the hit costs the member \a hitHealths of its maximum health, which it hardly outlives.
    inline float StruckShare(float share, bool goesThrough, float hitHealths)
    {
        constexpr float GRAVE_HIT = 0.8f;
        return goesThrough && share > 0.0f && hitHealths >= GRAVE_HIT ? std::max(share, 1.0f) : share;
    }

    /// Whether a cone \a coneRad wide from the caster strikes a unit whose bearing is \a offRad from the cone's middle line. A cone
    /// of no width is not narrowed.
    inline bool InCone(float coneRad, float offRad)
    {
        if (coneRad <= 0.0f)
            return true;
        float const off = std::fabs(std::remainder(offRad, 6.28318531f));
        return off <= coneRad / 2.0f;
    }

    /// The least share of its maximum health a hurt member is healed a second by a healer that reaches it.
    constexpr float HURT_HEAL_SHARE = 0.08f;
    /// Hits of one cast at most this far apart leave the healer's rotation no choice but the members they hurt.
    constexpr uint32 HITS_TOGETHER_MS = 2000;

    /// The healing a member receives in the \a gapMs between two hits of one cast, beside the \a measuredPerMs it was healed for before the
    /// first: a member at full health was healed for nothing, which says nothing of the healing once the first hit landed.
    inline float HealBetweenHits(float maxHealth, uint32 gapMs, float measuredPerMs)
    {
        return gapMs > HITS_TOGETHER_MS ? 0.0f : std::max(0.0f, maxHealth * HURT_HEAL_SHARE / 1000.0f - measuredPerMs) * float(gapMs);
    }

    /// The healing a member receives while a window of \a damage lands its hits over \a hitsMs: that between two hits of one cast, and past those what a hurt
    /// member gets, at most half of the window's damage, for its first strike comes ahead of every heal.
    inline float HealOverWindow(float maxHealth, uint32 hitsMs, float damage)
    {
        return hitsMs > HITS_TOGETHER_MS ? std::min(damage * 0.5f, maxHealth * HURT_HEAL_SHARE * float(hitsMs) / 1000.0f) : HealBetweenHits(maxHealth, hitsMs, 0.0f);
    }

    /// The health a member at \a health of \a maxHealth keeps after a window of \a damage that begins in \a inMs and lands its hits over \a hitsMs:
    /// healed \a healPerSec until then, its \a absorb taken off the damage, and healed between the hits.
    inline float AfterWindow(float health, float maxHealth, float healPerSec, uint32 inMs, float absorb, float damage, uint32 hitsMs)
    {
        return std::min(maxHealth, health + healPerSec * float(inMs) / 1000.0f) - std::max(0.0f, damage - absorb) + HealBetweenHits(maxHealth, hitsMs, 0.0f);
    }

    /// How far past the edge of a cast a member that leaves it goes.
    constexpr float LEAVE_CLEAR_YD = 1.0f;

    /// The milliseconds a unit running \a speed yards a second needs to stand out of a cone \a coneRad wide and \a radius long from
    /// the caster, \a distance from it and \a offRad off its middle line: square to the nearer side edge or past the end.
    inline uint32 ConeLeaveMs(float coneRad, float offRad, float distance, float radius, float speed)
    {
        if (!InCone(coneRad, offRad) || distance > radius || speed <= 0.0f)
            return 0;
        float const toEdge = coneRad / 2.0f - std::fabs(std::remainder(offRad, 6.28318531f));
        float const side = toEdge >= 1.57079633f ? distance : distance * std::sin(toEdge);
        return BotTurn::LengthMs() + uint32((std::min(side, radius - distance) + LEAVE_CLEAR_YD) / speed * 1000.0f);
    }

    /// The same for a circle \a radius wide, \a distance from its centre: straight out.
    /// Whether a unit \a distance from the centre of a circle of \a radius is hit: the circle reaches the edge of its body.
    inline bool InCircle(float distance, float radius, float combatReach) { return distance <= radius + combatReach; }

    /// When an aura with \a remainingMs left lands its area, up to \a horizonMs: at each tick from \a nextMs on, or without a period as it ends.
    inline std::vector<uint32> LandingsWithin(uint32 remainingMs, uint32 periodMs, uint32 nextMs, uint32 horizonMs)
    {
        std::vector<uint32> out;
        if (!periodMs && remainingMs <= horizonMs)
            out.push_back(remainingMs);
        for (uint32 at = nextMs; periodMs && at <= std::min(remainingMs, horizonMs); at += periodMs)
            out.push_back(at);
        return out;
    }

    /// When a creature with \a health left that lost \a drained over the last \a coveredMs is dead, in ms; never while too little is known.
    inline uint32 LifetimeMs(float health, float drained, uint32 coveredMs)
    {
        constexpr uint32 LEAST_COVERED_MS = 1500;
        if (coveredMs < LEAST_COVERED_MS || drained <= 0.0f)
            return UINT32_MAX;
        double const ms = double(health) / double(drained) * double(coveredMs);
        return ms >= double(NEVER_MS) ? UINT32_MAX : uint32(ms);
    }

    /// When a creature of \a health is dead by the damage ordered on it: \a perSec together, begun \a startMs from now; UINT32_MAX with none.
    inline uint32 OrderedDeathMs(float health, float perSec, uint32 startMs)
    {
        if (perSec <= 0.0f)
            return UINT32_MAX;
        double const ms = double(startMs) + double(health) / double(perSec) * 1000.0;
        return ms >= double(NEVER_MS) ? UINT32_MAX : uint32(ms);
    }

    /// The strikes a creature that lives until \a endMs makes within \a horizonMs: every \a periodMs, the first in \a firstMs.
    inline uint32 StrikesWithin(uint32 firstMs, uint32 periodMs, uint32 endMs, uint32 horizonMs)
    {
        if (!periodMs || firstMs > horizonMs || firstMs >= endMs)
            return 0;
        return 1 + (std::min(horizonMs, endMs - 1) - firstMs) / periodMs;
    }

    /// The time between two swings of a creature that strikes every \a mainMs and, with a second weapon, every \a offMs (0: none).
    inline uint32 SwingEveryMs(uint32 mainMs, uint32 offMs)
    {
        mainMs = std::max<uint32>(1, mainMs);
        return offMs ? std::max<uint32>(1, uint32(uint64(mainMs) * offMs / (uint64(mainMs) + offMs))) : mainMs;
    }

    inline uint32 CircleLeaveMs(float distance, float radius, float speed)
    {
        return distance > radius || speed <= 0.0f ? 0 : BotTurn::LengthMs() + uint32((radius - distance + LEAVE_CLEAR_YD) / speed * 1000.0f);
    }

    /// What a swing due in \a ms takes of the average one of a stream whose average counts the avoided ones (\a landedShare of them land): a
    /// victim that cannot dodge, parry or block from \a fromMs until \a helplessMs takes every swing of that time whole.
    inline float SwingShare(float landedShare, uint32 fromMs, uint32 helplessMs, uint32 ms)
    {
        return ms >= fromMs && ms < helplessMs && landedShare > 0.0f ? 1.0f / landedShare : 1.0f;
    }

    /// The part of \a handed damage a redirect still hands its caster, which has taken \a taken of it: the redirect ends before it takes
    /// the caster from \a health below \a endPct percent of \a maxHealth.
    inline float HandedLeft(float health, float maxHealth, float endPct, float taken, float handed)
    {
        return health - taken - handed < maxHealth * endPct / 100.0f ? 0.0f : handed;
    }

    /// The \a k-th of a cast's \a hits, which deal \a total together: a first hit of \a strike (0: every hit is the same), then
    /// equal shares of what is left.
    inline float HitOfCast(float total, float strike, uint32 hits, uint32 k)
    {
        if (hits < 2 || strike <= 0.0f)
            return total / float(std::max<uint32>(1, hits));
        float const first = std::min(strike, total);
        return k ? (total - first) / float(hits - 1) : first;
    }

    /// The points of missing health a tank, a real player and a healer count above a damage dealer in a healer's choice: a bot's own losses
    /// are in its projection, so its role only settles a near tie. A real player comes clearly before the bots beside it.
    constexpr float HEAL_TANK_POINTS = 5.0f;
    constexpr float HEAL_PLAYER_POINTS = 40.0f;
    constexpr float HEAL_HEALER_POINTS = 5.0f;
    /// The share of the health missing now beside the projected one: of two members projected dead, the lower one is healed first.
    constexpr float HEAL_NOW_SHARE = 0.5f;

    /// How urgent a heal on a member is, higher first: its projected missing health, a share of what it misses now and \a rolePoints.
    inline float HealUrgency(float projectedPct, float nowPct, float rolePoints)
    {
        return 100.0f - projectedPct + (100.0f - nowPct) * HEAL_NOW_SHARE + rolePoints;
    }

    /// A member projected or standing under this health is in danger: it gets the heal, whoever the healer's spell heals for more.
    constexpr float HEAL_DANGER_PCT = 50.0f;
    /// The urgency a member the spell heals for half as much again may lie behind the most urgent one: about what the extra healing restores.
    constexpr float HEAL_BONUS_POINTS = 20.0f;

    /// Whether a heal goes to the most urgent member the spell heals for more (\a bonusUrgency) instead of the most urgent of all (\a urgency,
    /// projected at \a projectedPct and now at \a nowPct).
    inline bool TakesBonusMember(float urgency, float projectedPct, float nowPct, float bonusUrgency)
    {
        return std::min(projectedPct, nowPct) >= HEAL_DANGER_PCT && urgency - bonusUrgency <= HEAL_BONUS_POINTS;
    }

    /// A member at this health or above takes no single heal now, whatever is projected: what lands on it is lost.
    constexpr float HEAL_FULL_PCT = 98.0f;
    /// A single heal lands with room on a member at or below this health; between it and full only a member in danger gets one.
    constexpr float HEAL_ROOM_PCT = 90.0f;

    /// Whether a heal of \a castMs begun now finds missing health when it lands: the member's health now, \a nowPct, less the part of its
    /// projected loss (\a projectedPct, \a lookAheadMs ahead) that falls within the cast. Health cannot be stored: the projection says whom to
    /// heal first, not that an instant heal at full health is worth its global cooldown.
    inline bool HealLandsWithRoom(float nowPct, float projectedPct, uint32 castMs, uint32 lookAheadMs)
    {
        if (nowPct >= HEAL_FULL_PCT)
            return false;
        if (projectedPct < HEAL_DANGER_PCT)
            return true;
        float const part = lookAheadMs ? std::min(1.0f, float(castMs) / float(lookAheadMs)) : 0.0f;
        return nowPct - std::max(0.0f, nowPct - projectedPct) * part <= HEAL_ROOM_PCT;
    }

    /// A hit rolls this much above its mean at most, nearly always.
    constexpr float HIT_ROLL_SPREAD = 1.15f;
    /// The hits of the shared mean a member's own few are weighed against.
    constexpr float HIT_SHARED_WEIGHT = 2.0f;

    /// What a hit is expected to deal one member: \a shared is its mean over everybody it struck, \a own what it last dealt this member (its
    /// armor and Versatility are in them).
    inline float MemberMean(float shared, std::vector<float> const& own)
    {
        float sum = shared * HIT_SHARED_WEIGHT;
        for (float const hit : own)
            sum += hit;
        return sum / (HIT_SHARED_WEIGHT + float(own.size()));
    }

    /// The hardest a hit is expected to land on one member (`MemberMean`).
    inline float HardestRoll(float shared, std::vector<float> const& own)
    {
        float largest = 0.0f;
        for (float const hit : own)
            largest = std::max(largest, hit);
        return std::max(largest, MemberMean(shared, own) * HIT_ROLL_SPREAD);
    }

    /// Whether the next hit of \a hitPct (% of maximum health, on the health scale), if it falls on a member at \a nowPct, kills it.
    inline bool NextHitKills(float nowPct, float hitPct)
    {
        return hitPct > 0.0f && hitPct >= nowPct;
    }

    /// A hit that kills a member from less than its full health is healed up to for this long before it lands.
    constexpr uint32 OPEN_HIT_HEAL_MS = 8000;
    /// The health at which a member meets such a hit.
    constexpr float OPEN_HIT_HEALTH_PCT = 95.0f;

    /// The health a heal choice ranks a member at \a nowPct by when a hit that nothing answers and that it only outlives near full
    /// health lands on it in \a inMs: 40 at the most, the lower the less it has, unless \a projectedPct is lower.
    inline float RankedBeforeOpenHit(float nowPct, float projectedPct, int64 inMs)
    {
        if (inMs <= 0 || inMs > int64(OPEN_HIT_HEAL_MS) || nowPct >= OPEN_HIT_HEALTH_PCT)
            return projectedPct;
        return std::min(projectedPct, 36.0f + 0.04f * nowPct);
    }

    /// The projected loss over the look-ahead, % of the member's maximum health: the larger of the window's damage rate
    /// (already health applied) and the events due on the health scale - the physical events (\a physicalRawPct before
    /// absorbs: swings, bleeds) times their share, the others (casts, magic ticks) times theirs, plus the Stagger ticks
    /// \a deferredPct the member will take from its own pool. The two are never added: the rate holds the past hits of the
    /// same sources.
    inline float ProjectedLossPct(float rateLossPct, float physicalRawPct, float physicalShare, float otherRawPct, float otherShare, float deferredPct)
    {
        return std::max(rateLossPct, physicalRawPct * std::clamp(physicalShare, 0.0f, 1.0f) + otherRawPct * std::clamp(otherShare, 0.0f, 1.0f)
            + deferredPct);
    }

    /// The loss to the hits due (\a hitsPct, on the health scale) with \a scale, how such forecasts of the member scored against what landed.
    /// The score holds the hits that do not come (a creature that turns away, a kick, a throw at someone else): the part certain to
    /// land on the member (\a surePct, an area cast of a boss that nothing stops) counts whole.
    inline float ScaledHitsPct(float hitsPct, float surePct, float scale)
    {
        float const sure = std::clamp(surePct, 0.0f, std::max(0.0f, hitsPct));
        return sure + (hitsPct - sure) * scale;
    }
}

#endif
