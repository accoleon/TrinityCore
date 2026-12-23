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

#include "tc_catch2.h"

#include "BotLearnedDamage.h"
#include "BotTakenCurve.h"
#include "BotTimeline.h"
#include <cmath>

namespace
{
    /// A damage taken aura of a member and what it leaves of a hit.
    struct Reduction
    {
        double Left;
        BotTakenRule::Timing Timing;
    };

    /// The core's product over the auras \a stands accepts.
    template <class Stands>
    double Total(std::vector<Reduction> const& auras, Stands const& stands)
    {
        double total = 1.0;
        for (Reduction const& aura : auras)
            if (stands(aura.Timing))
                total *= aura.Left;
        return total;
    }

    BotTakenCurve CurveOf(std::vector<Reduction> const& auras)
    {
        std::vector<BotTakenRule::Timing> timings;
        for (Reduction const& aura : auras)
            timings.push_back(aura.Timing);
        return BotTakenCurve::Build(timings, [&](auto const& stands) { return Total(auras, stands); });
    }

    /// A hit of \a raw as it lands on a member with \a auras now, and what the store keeps of it.
    double Landed(double raw, std::vector<Reduction> const& auras)
    {
        return raw * Total(auras, [](BotTakenRule::Timing const&) { return true; });
    }
    double Stored(double raw, std::vector<Reduction> const& auras)
    {
        return BotTakenRule::Unreduced(Landed(raw, auras), CurveOf(auras).At(0));
    }

    bool Near(double a, double b) { return std::abs(a - b) < 0.5; }

    Reduction const Passive{ 0.9, { true, -1 } };
    Reduction const Stance{ 0.8, { false, -1 } };
    Reduction AstralShift(int32 leftMs) { return { 0.6, { false, leftMs } }; }
}

TEST_CASE("Taken curve: a hit stored under a reduction is asked without one", "[BotTakenCurve]")
{
    double const stored = Stored(1000.0, { Passive, AstralShift(8000) });
    CHECK(Near(stored, 900.0));
    CHECK(Near(stored * CurveOf({ Passive }).At(2000), 900.0));
}

TEST_CASE("Taken curve: a hit stored without a reduction is asked under one", "[BotTakenCurve]")
{
    double const stored = Stored(1000.0, { Passive });
    CHECK(Near(stored * CurveOf({ Passive, AstralShift(8000) }).At(2000), Landed(1000.0, { Passive, AstralShift(8000) })));
    // The same store under two reductions: their product.
    CHECK(Near(stored * CurveOf({ Passive, AstralShift(8000), { 0.8, { false, 3000 } } }).At(2000), 900.0 * 0.6 * 0.8));
}

TEST_CASE("Taken curve: a reduction that ends before the hit does not count", "[BotTakenCurve]")
{
    BotTakenCurve const curve = CurveOf({ Passive, AstralShift(8000), { 0.5, { false, 3000 } } });
    CHECK(Near(1000.0 * curve.At(0), 300.0));
    CHECK(Near(1000.0 * curve.At(2999), 300.0));
    CHECK(Near(1000.0 * curve.At(3000), 600.0));
    CHECK(Near(1000.0 * curve.At(7999), 600.0));
    CHECK(Near(1000.0 * curve.At(8000), 1000.0));
    CHECK(Near(1000.0 * curve.At(60000), 1000.0));
}

TEST_CASE("Taken curve: what the member always has counts once", "[BotTakenCurve]")
{
    // A passive stays in the store and is in no share.
    CHECK(Near(Stored(1000.0, { Passive }), 900.0));
    CHECK(CurveOf({ Passive }).Steps.empty());
    CHECK(CurveOf({ Passive }).At(0) == 1.0f);
    // A stance is out of the store and in the share, at any time asked for.
    CHECK(Near(Stored(1000.0, { Passive, Stance }), 900.0));
    CHECK(Near(Stored(1000.0, { Passive, Stance }) * CurveOf({ Passive, Stance }).At(90000), 720.0));
}

TEST_CASE("Taken curve: an increase follows the same rule, a full reduction teaches nothing", "[BotTakenCurve]")
{
    Reduction const vulnerable{ 1.5, { false, 4000 } };
    CHECK(Near(Stored(1000.0, { vulnerable }), 1000.0));
    CHECK(Near(1000.0 * CurveOf({ vulnerable }).At(1000), 1500.0));
    CHECK(BotTakenRule::Unreduced(0.0, 0.0) == 0.0);
    BotTakenCurve const immune = CurveOf({ { 0.0, { false, 4000 } } });
    CHECK(immune.At(1000) == 0.0f);
    CHECK(immune.At(4000) == 1.0f);
}

TEST_CASE("Taken curve: several hits take the reductions one by one", "[BotTakenCurve]")
{
    BotTakenCurve const curve = CurveOf({ AstralShift(3000) });
    CHECK(std::abs(curve.Mean(1000, 1000, 4.0f) - 0.8f) < 0.001f);         // two under it, two after it
    CHECK(std::abs(curve.Mean(1000, 1000, 2.5f) - (0.6f + 0.6f + 0.5f) / 2.5f) < 0.001f);
    CHECK(std::abs(curve.MeanOver(1000, 5000) - 0.8f) < 0.001f);
    CHECK(std::abs(curve.MeanOver(4000, 5000) - 1.0f) < 0.001f);
    CHECK(std::abs(curve.MeanOver(1000, 1000) - 0.6f) < 0.001f);

    BotTimeline::Target target;
    target.TotalUnreduced = 400.0f;
    target.Hits = 4.0f;
    target.DurationMs = 4000;
    target.TickStartMs = 1000;
    target.Taken = curve;
    target.SumHits();
    CHECK(std::abs(target.HitAt(0) - 60.0f) < 0.01f);
    CHECK(std::abs(target.HitAt(2) - 100.0f) < 0.01f);
    CHECK(std::abs(target.Total - 320.0f) < 0.01f);
    // A strike ahead of the ticks: it takes the reduction that stands as it lands.
    target.StrikeUnreduced = 250.0f;
    target.SumHits();
    CHECK(std::abs(target.HitAt(0) - 150.0f) < 0.01f);
    CHECK(std::abs(target.HitAt(1) - 30.0f) < 0.01f);
    CHECK(std::abs(target.HitAt(3) - 50.0f) < 0.01f);
    CHECK(std::abs(target.Total - 280.0f) < 0.01f);
    // One hit takes them as its cast ends, whatever its flight.
    target.Hits = 1.0f;
    target.LaunchMs = 2900;
    target.ImpactMs = 3400;
    target.SumHits();
    CHECK(std::abs(target.Total - 240.0f) < 0.01f);
}

TEST_CASE("Taken curve: a learned hit keeps the keystone's share and the victim's apart", "[BotTakenCurve]")
{
    // Learned at a factor of 2 under Astral Shift, read at a factor of 7 without it.
    BotLearnedDamage const learned = BotLearnedDamage::FromHit(BotTakenRule::Unreduced(1200.0, 0.6), 2.0, true);
    CHECK(Near(learned.At(7.0), 7000.0));
}
