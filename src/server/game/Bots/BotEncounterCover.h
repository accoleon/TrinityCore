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

#ifndef TRINITYCORE_BOT_ENCOUNTER_COVER_H
#define TRINITYCORE_BOT_ENCOUNTER_COVER_H

#include "BotTankAt.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

/// The geometry of an encounter's cover rule (`BotEncounter::CoverRule`, `BotAI::UpdateEncounterCover`): where a member
/// stands behind a covering unit against a caster, and whether a point is behind it.
namespace BotEncounter
{
    /// How far before the cover its protection is taken to open for a stand of `standYd`: a stand past the cover opens it at the
    /// cover, one before it (a negative stand) a yard before that stand.
    inline float CoverFront(float standYd) { return standYd < 0.0f ? 1.0f - standYd : 0.0f; }

    /// How far a tank stands from a boss whose cover lands past the tank: `roomYd` inside its melee reach, so the members on
    /// the cover still reach the boss.
    inline float CoverTankYd(float meleeYd, float roomYd) { return std::max(meleeYd - roomYd, 2.0f); }

    constexpr float CoverCentreNearYd = 6.0f;    // the boss this near the centre has no side to hold it from

    /// The bearing from a boss to the side its tank holds it from: the way the guide's spots (\a walk, `tank_at` in the guide's order)
    /// lead over the floor, so what the fight leaves behind stays behind it; with fewer than two, the floor's centre's side; near the
    /// centre, which has no side, the tank's.
    inline float CoverSide(float bossX, float bossY, float centreX, float centreY, float tankX, float tankY,
        std::vector<std::pair<float, float>> const& walk = {})
    {
        constexpr float WalkYd = 10.0f;
        if (walk.size() > 1 && std::hypot(walk.back().first - walk.front().first, walk.back().second - walk.front().second) >= WalkYd)
            return std::atan2(walk.back().second - walk.front().second, walk.back().first - walk.front().first);
        return std::hypot(centreX - bossX, centreY - bossY) < CoverCentreNearYd ? std::atan2(tankY - bossY, tankX - bossX)
            : std::atan2(centreY - bossY, centreX - bossX);
    }

    /// The spots of \a rules that place \a bossEntry by its health alone, in the guide's order.
    inline std::vector<std::pair<float, float>> CoverWalk(std::vector<BotTankAt::Rule> const& rules, uint32 bossEntry)
    {
        std::vector<std::pair<float, float>> walk;
        for (BotTankAt::Rule const& rule : rules)
            if (rule.BossEntry == bossEntry && !rule.CastSpell)
                walk.emplace_back(rule.X, rule.Y);
        return walk;
    }

    /// How far past the boss, against its tank's `side`, a drop lies at least: beside the boss, or where the boss will stand once its tank is
    /// at the guide's `spot`, `standYd` from it.
    inline float DropBeyondYd(float bossX, float bossY, float side, BotTankAt::Rule const* spot, float standYd)
    {
        return spot ? std::max(0.0f, standYd - (spot->X - bossX) * std::cos(side) - (spot->Y - bossY) * std::sin(side)) : 0.0f;
    }

    /// A creature that hurts what comes within `Radius` of it.
    struct CoverReach
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };

    /// Whether the lane from (x, y) along `bearing`, between `fromYd` and `toYd` out, keeps clear of every reach.
    inline bool LaneClear(float x, float y, float bearing, float fromYd, float toYd, std::vector<CoverReach> const& reaches)
    {
        for (CoverReach const& reach : reaches)
        {
            float const along = std::clamp((reach.X - x) * std::cos(bearing) + (reach.Y - y) * std::sin(bearing), fromYd, toYd);
            if (std::hypot(x + std::cos(bearing) * along - reach.X, y + std::sin(bearing) * along - reach.Y) < reach.Radius)
                return false;
        }
        return true;
    }

    /// The yards between the lane from (x, y) along `bearing`, `laneYd` long, and the nearest reach's edge; negative inside one.
    inline float LaneClearYd(float x, float y, float bearing, float laneYd, std::vector<CoverReach> const& reaches)
    {
        float clear = 1000.0f;
        for (CoverReach const& reach : reaches)
        {
            float const along = std::clamp((reach.X - x) * std::cos(bearing) + (reach.Y - y) * std::sin(bearing), 0.0f, laneYd);
            clear = std::min(clear, std::hypot(x + std::cos(bearing) * along - reach.X, y + std::sin(bearing) * along - reach.Y) - reach.Radius);
        }
        return clear;
    }

    /// The yards between the flight of `throwYd` straight away from the caster, begun at (x, y), and the nearest reach's edge.
    inline float ThrowClearYd(float casterX, float casterY, float x, float y, float throwYd, std::vector<CoverReach> const& reaches)
    {
        return LaneClearYd(x, y, std::atan2(y - casterY, x - casterX), throwYd, reaches);
    }

    /// Where a tank holds a boss whose cover lands past it: the boss's place, the bearing from it to the tank, and how far the lane there
    /// keeps from the nearest reach.
    struct CoverStand
    {
        float BossX = 0.0f;
        float BossY = 0.0f;
        float Bearing = 0.0f;
        float ClearYd = 0.0f;
    };

    /// The stand with the widest lane among the boss's own place and those the tank can lead it to within `leadYd` by standing `pullYd` past
    /// them, every bearing, whose lane ends on the floor. Room past `enoughYd` counts for nothing; the tank's way there counts against a
    /// stand, and more so when it leads through a reach. False when no lane ends on the floor.
    inline bool ChooseCoverStand(float bossX, float bossY, float tankBearing, float standYd, float laneYd, float leadYd, float pullYd, float centreX,
        float centreY, float floorYd, float enoughYd, std::vector<CoverReach> const& reaches, CoverStand& stand)
    {
        constexpr uint32 Bearings = 36;
        constexpr float WayCost = 0.1f;
        constexpr float WayThroughCost = 3.0f;
        float const tankX = bossX + std::cos(tankBearing) * standYd;
        float const tankY = bossY + std::sin(tankBearing) * standYd;
        float best = 0.0f;
        bool found = false;
        for (float const share : { 0.0f, 0.5f, 1.0f })
            for (uint32 lead = 0; lead < (share > 0.0f ? Bearings : 1); ++lead)
            {
                float const toward = tankBearing + 2.0f * float(M_PI) * float(lead) / float(Bearings);
                float const x = bossX + std::cos(toward) * leadYd * share;
                float const y = bossY + std::sin(toward) * leadYd * share;
                float wayX = x + std::cos(toward) * pullYd;
                float wayY = y + std::sin(toward) * pullYd;
                if (share > 0.0f && std::hypot(wayX - centreX, wayY - centreY) > floorYd)
                    continue;
                for (uint32 turn = 0; turn < Bearings; ++turn)
                {
                    float const bearing = tankBearing + 2.0f * float(M_PI) * float(turn) / float(Bearings);
                    if (std::hypot(x + std::cos(bearing) * laneYd - centreX, y + std::sin(bearing) * laneYd - centreY) > floorYd)
                        continue;
                    float const clear = LaneClearYd(x, y, bearing, laneYd, reaches);
                    float const spotX = x + std::cos(bearing) * standYd;
                    float const spotY = y + std::sin(bearing) * standYd;
                    if (share == 0.0f)
                    {
                        wayX = spotX;
                        wayY = spotY;
                    }
                    float const way = std::hypot(spotX - tankX, spotY - tankY);
                    bool const through = LaneClearYd(tankX, tankY, std::atan2(wayY - tankY, wayX - tankX), std::hypot(wayX - tankX, wayY - tankY), reaches) < 0.0f;
                    float const score = std::min(clear, enoughYd) - WayCost * way - (through ? WayThroughCost : 0.0f);
                    if (found && score <= best)
                        continue;
                    found = true;
                    best = score;
                    stand = { x, y, bearing, clear };
                }
            }
        return found;
    }

    /// Where the tank goes for `stand`: past the boss's new place on its way there while the boss is still to be led, `pullYd` on, else to
    /// its place round the boss.
    inline void CoverStandSpot(CoverStand const& stand, float bossX, float bossY, float standYd, float pullYd, float ledYd, float& x, float& y)
    {
        if (float const way = std::hypot(stand.BossX - bossX, stand.BossY - bossY); way > ledYd)
        {
            x = stand.BossX + (stand.BossX - bossX) / way * pullYd;
            y = stand.BossY + (stand.BossY - bossY) / way * pullYd;
            return;
        }
        x = bossX + std::cos(stand.Bearing) * standYd;
        y = bossY + std::sin(stand.Bearing) * standYd;
    }

    /// The bearing nearest `from` within `tolerance` of `centre` whose lane is clear (`clear(bearing)`), looked for in steps of a
    /// tenth of a radian; `from` itself, brought inside the tolerance, when none is.
    template <typename Clear>
    float CoverBearing(float from, float centre, float tolerance, Clear const& clear)
    {
        float const off = std::remainder(from - centre, 2.0f * float(M_PI));
        float const start = centre + std::clamp(off, -tolerance, tolerance);
        for (uint32 step = 0; step <= 63; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                float const bearing = start + sign * 0.1f * float(step);
                if (std::fabs(std::remainder(bearing - centre, 2.0f * float(M_PI))) > tolerance + 0.001f)
                    continue;
                if (clear(bearing))
                    return bearing;
            }
        return start;
    }

    /// The bearing the tank holds the boss from: its own (`from`) while that lies inside `tolerance` of `centre` with a clear lane
    /// (`clear(bearing, marginYd)`), else the nearest clear one with `marginYd` to spare, then without, then the same within `wide`.
    template <typename Clear>
    float CoverHoldBearing(float from, float centre, float tolerance, float wide, float marginYd, Clear const& clear)
    {
        if (std::fabs(std::remainder(from - centre, 2.0f * float(M_PI))) <= tolerance && clear(from, 0.0f))
            return from;
        for (float const within : { tolerance, wide })
            for (float const margin : { marginYd, 0.0f })
                if (float const bearing = CoverBearing(from, centre, within, [&](float at) { return clear(at, margin); }); clear(bearing, margin))
                    return bearing;
        return CoverBearing(from, centre, tolerance, [&](float at) { return clear(at, 0.0f); });
    }

    /// A member's spot behind a covering unit at (coverX, coverY) against the caster at (casterX, casterY): `yd` from the
    /// cover on the bearing pointing away from the caster, turned by an even share of `halfArc` each side of it for member
    /// `index` of `count` (one member stands on the line; an index past the count takes the last slot). A negative `yd` is a
    /// spot on the line before the cover, nearer the caster, the same for every member.
    inline void CoverSpot(float coverX, float coverY, float casterX, float casterY, float yd, float halfArc, uint32 index, uint32 count,
        float& x, float& y)
    {
        float bearing = std::atan2(coverY - casterY, coverX - casterX);
        if (count > 1 && yd > 0.0f)
            bearing += -halfArc + 2.0f * halfArc * float(std::min(index, count - 1)) / float(count - 1);
        x = coverX + std::cos(bearing) * yd;
        y = coverY + std::sin(bearing) * yd;
    }

    /// Whether (x, y) stands behind the cover: within `maxYd` and at least `minYd` of it, inside `halfArc` of the bearing
    /// pointing away from the caster. With `frontYd` the protection opens that far before the cover, and the yards count from there.
    inline bool InCover(float coverX, float coverY, float casterX, float casterY, float x, float y, float minYd, float maxYd, float halfArc,
        float frontYd = 0.0f)
    {
        if (frontYd > 0.0f)
        {
            float const line = std::hypot(coverX - casterX, coverY - casterY);
            if (line <= frontYd)
                return false;
            coverX -= (coverX - casterX) / line * frontYd;
            coverY -= (coverY - casterY) / line * frontYd;
        }
        float const yd = std::hypot(x - coverX, y - coverY);
        if (yd < minYd || yd > maxYd)
            return false;
        float const away = std::atan2(coverY - casterY, coverX - casterX);
        float const off = std::remainder(std::atan2(y - coverY, x - coverX) - away, 2.0f * float(M_PI));
        return std::fabs(off) <= halfArc;
    }

    /// The covered spot nearest the member at (fromX, fromY) from which the throw of `throwYd` straight away from the caster keeps `marginYd`
    /// off every reach: up to `deepYd` from where the protection opens (`frontYd` before the cover) and `casterYd` from the caster. False
    /// when there is none.
    inline bool CoverThrowSpot(float coverX, float coverY, float casterX, float casterY, float frontYd, float deepYd, float halfArc, float casterYd,
        float throwYd, float marginYd, float fromX, float fromY, std::vector<CoverReach> const& reaches, float& x, float& y)
    {
        constexpr float StepYd = 0.5f;
        constexpr float FrontMinYd = 1.0f;
        float const line = std::atan2(coverY - casterY, coverX - casterX);
        float best = -1.0f;
        for (float along = -frontYd; along <= deepYd - frontYd; along += StepYd)
            for (float aside = -deepYd; aside <= deepYd; aside += StepYd)
            {
                float const px = coverX + std::cos(line) * along - std::sin(line) * aside;
                float const py = coverY + std::sin(line) * along + std::cos(line) * aside;
                float const walk = std::hypot(px - fromX, py - fromY);
                if ((best >= 0.0f && walk >= best) || std::hypot(px - casterX, py - casterY) > casterYd
                    || !InCover(coverX, coverY, casterX, casterY, px, py, FrontMinYd, deepYd, halfArc, frontYd)
                    || ThrowClearYd(casterX, casterY, px, py, throwYd, reaches) < marginYd)
                    continue;
                best = walk;
                x = px;
                y = py;
            }
        return best >= 0.0f;
    }

    /// Whether an announced timeline (`ScriptedCastTimeline::UpcomingCast` rows) lists `spellId` with a cover that already stands
    /// in its place, and the ms until the first one starts. A cover that comes with the cast (`CoverComesWithCast`) opens no
    /// window ahead of it: the party would walk to where the covering creature stands now, the tank with the boss after it.
    template <typename Casts>
    bool AnnouncedCover(Casts const& upcoming, uint32 spellId, uint32& dueMs)
    {
        bool found = false;
        for (auto const& next : upcoming)
            if (next.SpellId == spellId && !next.CoverComesWithCast && (!found || uint32(next.Due.count()) < dueMs))
            {
                dueMs = next.Due.count() > 0 ? uint32(next.Due.count()) : 0;
                found = true;
            }
        return found;
    }

    /// Whether an announced cast due in `dueMs` opens the window: within the lead time `leadMs`.
    inline bool CoverWindowOpens(uint32 dueMs, uint32 leadMs) { return dueMs <= leadMs; }

    /// The ms until the covered cast's first hit while it is under way: the rest of its cast bar, 0 once it channels (the timer
    /// then counts the channel, whose hits have begun).
    inline uint32 CoverHitIn(bool preparing, int32 timerMs) { return preparing && timerMs > 0 ? uint32(timerMs) : 0; }

    /// How long after a covered cast starts the covering creature's place is read: a cover that comes with the cast is still where it
    /// stood in the tick the cast starts, its leap launched by its own next update.
    constexpr uint32 COVER_SETTLE_MS = 300;

    /// Whether the cover's place can be read, `leftMs` of the cast bar of `castMs` still to go (`preparing`; a channel is past it).
    inline bool CoverSettled(bool preparing, int32 leftMs, int32 castMs)
    {
        return !preparing || castMs <= int32(COVER_SETTLE_MS) || castMs - leftMs >= int32(COVER_SETTLE_MS);
    }

    /// When the window an announcement opens at `nowMs` ends: the cast starts `dueMs` later, runs `castMs`, and the window
    /// holds `slackMs` past it.
    inline uint32 CoverWindowEnd(uint32 nowMs, uint32 dueMs, uint32 castMs, uint32 slackMs) { return nowMs + dueMs + castMs + slackMs; }

    /// Whether the window ending at `endMs` still holds at `nowMs` (a wrapping millisecond clock).
    inline bool CoverWindowHolds(uint32 nowMs, uint32 endMs) { return endMs != 0 && int32(endMs - nowMs) > 0; }
}

#endif
