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
#include <limits>
#include <optional>
#include <tuple>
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

    constexpr float CoverLeapRoomYd = 5.0f;      // from the tank to the far edge of its melee reach, where the cover lands
    constexpr float CoverLedYd = 2.0f;           // the boss this near its place is there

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

    constexpr float CoverPastTankYd = 4.0f;      // a cover that leaps behind the tank lands this far past it

    /// Where the party stands from now on: past each spot of \a rules that places \a bossEntry by its health alone and is not behind it at
    /// \a healthPct, on the \a side the tank holds the boss from.
    inline std::vector<std::pair<float, float>> CoverPlacesAhead(std::vector<BotTankAt::Rule> const& rules, uint32 bossEntry, float healthPct, float side)
    {
        std::vector<std::pair<float, float>> places;
        for (BotTankAt::Rule const& rule : rules)
            if (rule.BossEntry == bossEntry && !rule.CastSpell && rule.ToPct < healthPct)
                places.emplace_back(rule.X + std::cos(side) * CoverPastTankYd, rule.Y + std::sin(side) * CoverPastTankYd);
        return places;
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
        bool Straight = false;      // the boss is led straight to its place from where it stands, whatever the bearing it is then held on
    };

    /// Where the boss stands once its tank, `standYd` from it on the bearing `side`, is at the guide's spot (`tank_at`).
    inline std::pair<float, float> CoverPlace(float spotX, float spotY, float side, float standYd)
    {
        return { spotX - std::cos(side) * standYd, spotY - std::sin(side) * standYd };
    }

    /// The tank's spot while it leads the boss from (\a bossX, \a bossY) straight to its place: `pullYd` past the place.
    inline std::pair<float, float> CoverPullSpot(float placeX, float placeY, float bossX, float bossY, float pullYd)
    {
        float const bearing = std::atan2(placeY - bossY, placeX - bossX);
        return { placeX + std::cos(bearing) * pullYd, placeY + std::sin(bearing) * pullYd };
    }

    /// The same for a tank at (\a tankX, \a tankY) on a floor with \a reaches: the bearing past the place nearest the boss's way whose spot
    /// and the tank's way to it keep off every reach, up to 45 degrees aside. None when the boss cannot be led there past the reaches.
    inline std::optional<std::pair<float, float>> CoverPullSpotClear(float placeX, float placeY, float bossX, float bossY, float pullYd, float tankX, float tankY,
        std::vector<CoverReach> const& reaches)
    {
        constexpr float MarginYd = 1.0f;
        constexpr uint32 Steps = 9;
        constexpr float StepRad = float(M_PI) / 36.0f;
        float const straight = std::atan2(placeY - bossY, placeX - bossX);
        for (uint32 step = 0; step <= Steps; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                float const bearing = straight + sign * StepRad * float(step);
                float const x = placeX + std::cos(bearing) * pullYd;
                float const y = placeY + std::sin(bearing) * pullYd;
                if (LaneClearYd(x, y, 0.0f, 0.0f, reaches) >= MarginYd
                    && LaneClearYd(tankX, tankY, std::atan2(y - tankY, x - tankX), std::hypot(x - tankX, y - tankY), reaches) >= 0.0f)
                    return std::pair{ x, y };
            }
        return std::nullopt;
    }

    /// One walk of a boss to its place, for `CoverLeadSec`.
    struct CoverLead
    {
        float BossYd = 0.0f;        // the boss to its place
        float TankYd = 0.0f;        // the tank to its spot past the place
        float StepInYd = 0.0f;      // from there back into the boss's reach
        float TurnYd = 0.0f;        // from there, or from where it is on a walk under way, to where it holds the boss: round it too
        float TankSpeed = 7.0f;     // yd/s
        float BossSpeed = 7.0f;
        float BossWaitSec = 0.0f;   // the rest of the boss's cast: it walks no sooner
    };

    /// Whether a spot at height \a z is on the floor of the cover, whose ground lies at \a floorZ: the cover itself may hang above it.
    constexpr float CoverFloorStepYd = 3.0f;
    inline bool OnCoverFloor(float z, float floorZ) { return std::fabs(z - floorZ) <= CoverFloorStepYd; }

    /// Until the boss is at its place and the tank where it holds it.
    inline float CoverLeadSec(CoverLead const& lead)
    {
        constexpr float ReactionSec = 0.3f;
        float const tankSpeed = std::max(lead.TankSpeed, 1.0f);
        // The boss follows once the tank has left its reach: as far as the tank steps in again.
        float const bossSec = std::max(lead.BossWaitSec, lead.StepInYd / tankSpeed) + lead.BossYd / std::max(lead.BossSpeed, 1.0f);
        return ReactionSec + std::max(bossSec, lead.TankYd / tankSpeed) + std::max(lead.StepInYd, lead.TurnYd) / tankSpeed;
    }

    /// Whether the tank leads its boss to the guide's place now, \a walks when it did a moment ago. The walk begins with the boss well off
    /// its place and time for all of it before the covered cast starts (\a dueSec), and ends at the place, or while there is still
    /// time to step in to the boss for that cast.
    inline bool CoverWalks(bool walks, bool rooted, CoverLead const& lead, float dueSec)
    {
        constexpr float BeginYd = 4.0f;
        constexpr float SpareSec = 0.3f;
        if (rooted)
            return false;
        if (!walks)
            return lead.BossYd > BeginYd && CoverLeadSec(lead) <= dueSec;
        return lead.BossYd > CoverLedYd && std::max(lead.StepInYd, lead.TurnYd) / std::max(lead.TankSpeed, 1.0f) + SpareSec <= dueSec;
    }

    /// The room beside the lane along `bearing` from the tank, `standYd` from the boss at (x, y), to its end `laneYd` from the boss: what lies
    /// between the boss and its tank is in nobody's way.
    inline float CoverLaneRoom(float x, float y, float bearing, float standYd, float laneYd, std::vector<CoverReach> const& reaches)
    {
        return LaneClearYd(x + std::cos(bearing) * standYd, y + std::sin(bearing) * standYd, bearing, laneYd - standYd, reaches);
    }

    /// The stand at a given place of the boss: the bearing nearest `side`, up to a right angle off it, whose lane ends on the floor and keeps
    /// `needYd` from every reach (`CoverLaneRoom`). False when there is none.
    inline bool CoverStandAt(float placeX, float placeY, float side, float standYd, float laneYd, float centreX, float centreY, float floorYd, float needYd,
        std::vector<CoverReach> const& reaches, CoverStand& stand)
    {
        constexpr uint32 Steps = 9;
        constexpr float StepRad = float(M_PI) / 18.0f;
        for (uint32 step = 0; step <= Steps; ++step)
            for (float const sign : { 1.0f, -1.0f })
            {
                float const bearing = side + sign * StepRad * float(step);
                if (std::hypot(placeX + std::cos(bearing) * laneYd - centreX, placeY + std::sin(bearing) * laneYd - centreY) > floorYd)
                    continue;
                float const clear = CoverLaneRoom(placeX, placeY, bearing, standYd, laneYd, reaches);
                if (clear < needYd)
                    continue;
                stand = { placeX, placeY, bearing, clear };
                return true;
            }
        return false;
    }

    /// The stand with the widest lane among every bearing from the boss, the boss where it is or led on along that bearing by up to `leadYd`,
    /// whose lane ends on the floor: a boss led on that way faces along its lane from the first step. Room past `enoughYd` counts for
    /// nothing; the tank's way there counts against a stand, and more so when it leads through a reach. A stand the tank holds within
    /// `runYd` of its run (a led boss follows, and the tank steps in again) comes before every one it does not. False when no lane ends
    /// on the floor.
    inline bool ChooseCoverStand(float bossX, float bossY, float tankX, float tankY, float standYd, float pullYd, float laneYd, float leadYd,
        float centreX, float centreY, float floorYd, float enoughYd, std::vector<CoverReach> const& reaches, CoverStand& stand,
        float runYd = std::numeric_limits<float>::max())
    {
        constexpr float TooFarCost = 1000.0f;
        constexpr float TooFarYdCost = 5.0f;    // with none in time the nearest one, not the widest
        constexpr uint32 Bearings = 36;
        constexpr float WayCost = 0.1f;
        constexpr float WayThroughCost = 3.0f;
        float const tankBearing = std::atan2(tankY - bossY, tankX - bossX);
        float best = 0.0f;
        bool found = false;
        for (float const share : { 0.0f, 0.5f, 1.0f })
            for (uint32 turn = 0; turn < Bearings; ++turn)
            {
                float const bearing = tankBearing + 2.0f * float(M_PI) * float(turn) / float(Bearings);
                float const x = bossX + std::cos(bearing) * leadYd * share;
                float const y = bossY + std::sin(bearing) * leadYd * share;
                if (std::hypot(x + std::cos(bearing) * laneYd - centreX, y + std::sin(bearing) * laneYd - centreY) > floorYd)
                    continue;
                float const outYd = share > 0.0f ? pullYd : standYd;
                float const wayX = x + std::cos(bearing) * outYd - tankX;
                float const wayY = y + std::sin(bearing) * outYd - tankY;
                float const way = std::hypot(wayX, wayY);
                float const clear = LaneClearYd(x, y, bearing, laneYd, reaches);
                bool const through = LaneClearYd(tankX, tankY, std::atan2(wayY, wayX), way, reaches) < 0.0f;
                float const score = std::min(clear, enoughYd) - WayCost * way - (through ? WayThroughCost : 0.0f)
                    - (way + (share > 0.0f ? leadYd * share + pullYd - standYd : 0.0f) > runYd ? TooFarCost + TooFarYdCost * way : 0.0f);
                if (found && score <= best)
                    continue;
                found = true;
                best = score;
                stand = { x, y, bearing, clear };
            }
        return found;
    }

    /// Where the tank goes for `stand`: `pullYd` past the boss's new place along the lane (a `Straight` one: along the boss's way there) while
    /// the boss is still more than `ledYd` short of it, else `standYd` from the boss.
    inline void CoverStandSpot(CoverStand const& stand, float bossX, float bossY, float standYd, float pullYd, float ledYd, float& x, float& y)
    {
        if (stand.Straight && std::hypot(stand.BossX - bossX, stand.BossY - bossY) > ledYd)
        {
            std::tie(x, y) = CoverPullSpot(stand.BossX, stand.BossY, bossX, bossY, pullYd);
            return;
        }
        float const dirX = std::cos(stand.Bearing);
        float const dirY = std::sin(stand.Bearing);
        bool const lead = !stand.Straight && (stand.BossX - bossX) * dirX + (stand.BossY - bossY) * dirY > ledYd;
        x = (lead ? stand.BossX : bossX) + dirX * (lead ? pullYd : standYd);
        y = (lead ? stand.BossY : bossY) + dirY * (lead ? pullYd : standYd);
    }

    /// Whether the tank leaves now for a spot `wayYd` off while its boss casts on for `castLeftMs`: it is there as the cast ends.
    inline bool CoverLeadStarts(float wayYd, float speedYd, uint32 castLeftMs)
    {
        constexpr float SpareSec = 0.5f;
        return wayYd / std::max(speedYd, 1.0f) + SpareSec >= float(castLeftMs) / 1000.0f;
    }

    /// How far the tank runs before the covered cast starts in \a dueSec: where it stands then, the cover lands behind it.
    inline float CoverRunYd(float dueSec, float speedYd)
    {
        constexpr float SpareSec = 0.3f;
        return std::max(dueSec - SpareSec, 0.0f) * std::max(speedYd, 1.0f);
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
    /// off every reach and which itself lies `standYd` off them: up to `deepYd` from where the protection opens (`frontYd` before the cover)
    /// and `casterYd` from the caster. False when there is none.
    inline bool CoverThrowSpot(float coverX, float coverY, float casterX, float casterY, float frontYd, float deepYd, float halfArc, float casterYd,
        float throwYd, float marginYd, float fromX, float fromY, std::vector<CoverReach> const& reaches, float& x, float& y, float standYd = 0.0f)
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
                    || ThrowClearYd(casterX, casterY, px, py, throwYd, reaches) < marginYd || LaneClearYd(px, py, 0.0f, 0.0f, reaches) < standYd)
                    continue;
                best = walk;
                x = px;
                y = py;
            }
        return best >= 0.0f;
    }

    /// How far a member's throw spot may lie: this deep in the protection and this far from the caster.
    struct CoverThrowLimit
    {
        float DeepYd = 0.0f;
        float CasterYd = 0.0f;
    };

    /// The first of `limits` that has a `CoverThrowSpot`, and that spot: a member that fights in melee reach leaves it for the covered
    /// cast rather than be thrown into a reach. One `standYd` off every reach comes first: nearer than that the member has to leave again.
    inline std::optional<CoverThrowLimit> CoverThrowWithin(std::vector<CoverThrowLimit> const& limits, float coverX, float coverY, float casterX,
        float casterY, float frontYd, float halfArc, float throwYd, float marginYd, float fromX, float fromY, std::vector<CoverReach> const& reaches,
        float& x, float& y, float standYd = 0.0f)
    {
        for (float const offYd : { standYd, 0.0f })
            for (CoverThrowLimit const& limit : limits)
                if (CoverThrowSpot(coverX, coverY, casterX, casterY, frontYd, limit.DeepYd, halfArc, limit.CasterYd, throwYd, marginYd, fromX, fromY,
                    reaches, x, y, offYd))
                    return limit;
        return std::nullopt;
    }

    /// How near its slot a member has arrived: where the throw from the slot is clear and the one from its own place is not, only on the slot.
    inline float CoverArrivedYd(bool flightClear, bool slotClear, float usualYd, float exactYd) { return slotClear && !flightClear ? exactYd : usualYd; }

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
