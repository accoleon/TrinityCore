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

#ifndef TRINITYCORE_BOT_TAKEN_CURVE_H
#define TRINITYCORE_BOT_TAKEN_CURVE_H

#include "Define.h"
#include <algorithm>
#include <limits>
#include <vector>

/// The one rule for a member's damage reductions in every estimate of a hit, kept free of units so the offline tests read it.
/// An amount is kept as it is before the victim's passing damage taken auras (`Unreduced`), and a reader multiplies it by the
/// share the auras leave that still stand when the hit is taken (`BotTakenCurve::At`). What the member always has (`Innate`)
/// stays in the amount and is in no share.
namespace BotTakenRule
{
    /// How long one damage taken aura of a member holds.
    struct Timing
    {
        bool Innate = false;    // a passive of the member: part of the kept amount
        int32 LeftMs = -1;      // what is left of it; negative: no end known (a stance, an area's aura)
    };

    /// Whether the aura still stands \a inMs from now.
    inline bool Stands(Timing const& aura, uint32 inMs)
    {
        return aura.Innate || aura.LeftMs < 0 || int64(aura.LeftMs) > int64(inMs);
    }

    /// A hit that landed as \a landed while the victim's passing auras left \a share of it, as it is without them. 0 (nothing
    /// to learn) when they left nothing.
    inline double Unreduced(double landed, double share)
    {
        return share > 0.0 ? landed / share : 0.0;
    }
}

/// The share of a hit a member's passing damage taken auras leave, over the time from now: constant between their ends.
struct BotTakenCurve
{
    struct Step
    {
        uint32 UntilMs = 0;     // exclusive
        float Share = 1.0f;
    };
    std::vector<Step> Steps;    // by time
    float Rest = 1.0f;          // after the last step

    /// \a auras: the passing auras that bear on the hit. \a total(stands) is the core's product of the member's damage taken
    /// auras over those \a stands(timing) accepts, the innate ones among them. The curve is read from \a fromMs to \a toMs alone: what it is
    /// outside of them is not worked out.
    template <class Total>
    static BotTakenCurve Build(std::vector<BotTakenRule::Timing> const& auras, Total const& total, uint32 fromMs = 0,
        uint32 toMs = std::numeric_limits<uint32>::max())
    {
        BotTakenCurve curve;
        std::vector<uint32> ends;
        bool passing = false;
        for (BotTakenRule::Timing const& aura : auras)
        {
            if (aura.Innate)
                continue;
            passing = true;
            if (aura.LeftMs > 0)
                ends.push_back(uint32(aura.LeftMs));
        }
        if (!passing)
            return curve;
        std::sort(ends.begin(), ends.end());
        ends.erase(std::unique(ends.begin(), ends.end()), ends.end());
        double const innate = total([](BotTakenRule::Timing const& aura) { return aura.Innate; });
        auto const shareAt = [&](uint32 inMs) -> float
        {
            double const standing = total([inMs](BotTakenRule::Timing const& aura) { return BotTakenRule::Stands(aura, inMs); });
            return innate > 0.0 ? float(std::max(0.0, standing / innate)) : 1.0f;
        };
        uint32 from = 0;
        for (uint32 const end : ends)
        {
            if (from > fromMs && from >= toMs)
                return curve;
            if (end > fromMs)
                curve.Steps.push_back({ end, shareAt(from) });
            from = end;
        }
        if (from > fromMs && from >= toMs)
            return curve;
        curve.Rest = shareAt(from);
        return curve;
    }

    /// The share left of a hit taken \a inMs from the curve's time.
    float At(uint32 inMs) const
    {
        for (Step const& step : Steps)
            if (inMs < step.UntilMs)
                return step.Share;
        return Rest;
    }

    /// The mean share over \a count hits, the first \a firstMs from the curve's time and one each \a intervalMs after it; a
    /// broken count weighs its last hit by the part.
    float Mean(uint32 firstMs, uint32 intervalMs, float count) const
    {
        if (Steps.empty() || count <= 1.0f)
            return At(firstMs);
        float sum = 0.0f;
        float left = count;
        for (uint32 at = firstMs; left > 0.0f; at += intervalMs, left -= 1.0f)
            sum += At(at) * std::min(1.0f, left);
        return sum / count;
    }

    /// The mean share over the time from \a fromMs to \a toMs: damage spread evenly over it.
    float MeanOver(uint32 fromMs, uint32 toMs) const
    {
        if (Steps.empty() || toMs <= fromMs)
            return At(fromMs);
        double sum = 0.0;
        uint32 at = fromMs;
        for (Step const& step : Steps)
        {
            if (step.UntilMs <= at)
                continue;
            uint32 const end = std::min(step.UntilMs, toMs);
            sum += double(step.Share) * double(end - at);
            at = end;
            if (at >= toMs)
                break;
        }
        sum += double(Rest) * double(toMs - at);
        return float(sum / double(toMs - fromMs));
    }
};

#endif
