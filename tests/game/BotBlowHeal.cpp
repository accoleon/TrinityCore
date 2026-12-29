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

#include "tc_catch2.h"

#include "BotBlowHeal.h"
#include "BotHealProjectMath.h"

using namespace BotBlowHeal;

namespace
{
    Config const CONFIG;
}

TEST_CASE("BotBlowHeal: what a member misses before a blow", "[BotBlowHeal]")
{
    // 716k of 1100k with poison under way, a blow of 848k.
    Standing standing = StandingOf({ 716.0f, 1100.0f, 0.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 616.0f);
    REQUIRE(standing.Short == Catch::Approx(881.0f - 616.0f));
    REQUIRE(!standing.Beyond);

    // Absorbs take the poison first, then the blow.
    standing = StandingOf({ 716.0f, 1100.0f, 300.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 716.0f);
    REQUIRE(standing.Need == Catch::Approx(681.0f));
    REQUIRE(standing.Short == 0.0f);

    // Healing fills no more than the maximum health.
    standing = StandingOf({ 1000.0f, 1100.0f, 0.0f, 1200.0f, 0.0f, 500.0f }, CONFIG);
    REQUIRE(standing.Beyond);
    REQUIRE(standing.Before == 1100.0f);
    REQUIRE(standing.Short == 0.0f);
}

TEST_CASE("BotBlowHeal: the cheaper of the heals that leave nobody short", "[BotBlowHeal]")
{
    std::vector<float> const shorts = { 100.0f };
    Heal const large{ 1, 0, 1000, { 100.0f }, false, 0.0f, 23625.0f };
    Heal const small{ 2, 0, 1500, { 100.0f }, false, 0.0f, 1500.0f };
    REQUIRE(Pick(shorts, { large, small }, 4000, CONFIG) == 1u);

    // A cheap heal that leaves the member short does not keep it alive.
    Heal const partial{ 3, 0, 0, { 90.0f }, false, 0.0f, 500.0f };
    REQUIRE(Pick(shorts, { partial, large }, 4000, CONFIG) == 1u);

    // One that would land after the blow is no choice at any price.
    REQUIRE(Pick(shorts, { small, large }, 1200, CONFIG) == 1u);

    // On a member that stands low the heal that fills the most goes first.
    Heal const largeOnLow{ 1, 0, 1000, { 100.0f }, false, 500.0f, 23625.0f };
    Heal const smallOnLow{ 2, 0, 1500, { 100.0f }, false, 200.0f, 1500.0f };
    REQUIRE(Pick(shorts, { smallOnLow, largeOnLow }, 4000, CONFIG) == 1u);
}

TEST_CASE("BotBlowHeal: of the heals that are enough in time the one that restores the most without overhealing goes", "[BotBlowHeal]")
{
    // A member misses 170: a cast of 300 overheals, an instant of 160 does not.
    std::vector<float> const shorts = { 100.0f };
    Heal const large{ 1, 0, 1330, { 300.0f }, false, 0.0f, 17500.0f, 170.0f, 170.0f / 300.0f };
    Heal const instant{ 2, 0, 0, { 160.0f }, false, 0.0f, 1500.0f, 160.0f, 1.0f };
    CHECK(Pick(shorts, { large, instant }, 4000, CONFIG) == 1u);

    // It misses 600: the large one goes in whole.
    Heal const largeFits{ 1, 0, 1330, { 300.0f }, false, 0.0f, 17500.0f, 300.0f, 1.0f };
    CHECK(Pick(shorts, { instant, largeFits }, 4000, CONFIG) == 1u);

    // No time is left for the cast.
    CHECK(Pick(shorts, { instant, largeFits }, 1000, CONFIG) == 0u);

    // Two that do about as well go by the rotation's order.
    Heal const close{ 3, 0, 0, { 165.0f }, false, 0.0f, 3000.0f, 165.0f, 1.0f };
    CHECK(Pick(shorts, { instant, close }, 4000, CONFIG) == 0u);
    CHECK(Pick(shorts, { close, instant }, 4000, CONFIG) == 0u);
}

TEST_CASE("BotBlowHeal: the member the strike itself kills is healed before one short of what follows it", "[BotBlowHeal]")
{
    // The tank misses more than a dealer whose last health the strike takes; one heal each, two seconds before it.
    std::vector<Heal> const heals = { { 1, 0, 1400, { 250.0f, 0.0f } }, { 1, 1, 1400, { 0.0f, 250.0f } } };
    std::vector<uint32> const lands = { 2000, 2000 };
    std::vector<float> shorts = { 600.0f, 150.0f };
    KeepFalling(shorts, { false, true }, lands, heals, CONFIG);
    std::optional<std::size_t> const next = Pick(shorts, heals, 2000, CONFIG);
    REQUIRE(next);
    CHECK(heals[*next].Target == 1u);

    // Too late for the one that falls, the heal is the other's.
    std::vector<uint32> const late = { 2000, 1000 };
    shorts = { 600.0f, 150.0f };
    KeepFalling(shorts, { false, true }, late, heals, CONFIG);
    CHECK(shorts[0] == 600.0f);
}

TEST_CASE("BotBlowHeal: whether the healer gives the members what they miss in time", "[BotBlowHeal]")
{
    // One heal of 110 a second: 150 are missing in 1.7 s, 220 in 2.7 s.
    CHECK_FALSE(FillsAll(0, { { 1700, 150.0f, 1000, 110.0f } }, CONFIG));
    CHECK(FillsAll(0, { { 2700, 220.0f, 1000, 110.0f } }, CONFIG));
    // The heals of the first are lost to the second.
    CHECK_FALSE(FillsAll(0, { { 3000, 100.0f, 1000, 110.0f }, { 2700, 220.0f, 1000, 110.0f } }, CONFIG));
    // Without a healer everything missing is.
    CHECK_FALSE(FillsAll(0, { { 9000, 100.0f, 0, 0.0f } }, CONFIG));
}

TEST_CASE("BotBlowHeal: whether the healer brings all members through what runs on them together", "[BotBlowHeal]")
{
    auto const ticks = [](uint32 count, float amount)
    {
        std::vector<Beat> beats;
        for (uint32 k = 1; k <= count; ++k)
            beats.push_back({ k * 1000, amount });
        return beats;
    };
    std::vector<Cure> const single = { { 1, 0, 1000, 12, { 25.0f, 0.0f } }, { 1, 1, 1000, 12, { 0.0f, 25.0f } } };
    // One effect alone is outhealed; two at once on the same member are not, long before its next tick kills it.
    CHECK(OutlivesAll(0, { { 100.0f, 100.0f, 0.0f, ticks(6, 20.0f) } }, { { 1, 0, 1000, 12, { 25.0f } } }, CONFIG));
    CHECK_FALSE(OutlivesAll(0, { { 100.0f, 100.0f, 0.0f, ticks(6, 45.0f) } }, { { 1, 0, 1000, 12, { 25.0f } } }, CONFIG));
    // The time given to one member is lost to the other, unless one heal gives both.
    std::vector<Patient> const both = { { 100.0f, 100.0f, 0.0f, ticks(7, 28.0f) }, { 100.0f, 100.0f, 0.0f, ticks(7, 28.0f) } };
    CHECK_FALSE(OutlivesAll(0, both, single, CONFIG));
    CHECK(OutlivesAll(0, both, { { 2, 0, 1000, 12, { 25.0f, 25.0f } }, { 2, 1, 1000, 12, { 25.0f, 25.0f } } }, CONFIG));
    // A heal is cast no more often than it is ready.
    CHECK_FALSE(OutlivesAll(0, both, { { 2, 0, 1000, 1, { 25.0f, 25.0f } }, { 2, 1, 1000, 1, { 25.0f, 25.0f } } }, CONFIG));
    // Without a healer a member lives by what it has.
    CHECK(OutlivesAll(0, { { 100.0f, 100.0f, 0.0f, ticks(4, 20.0f) } }, {}, CONFIG));
    CHECK_FALSE(OutlivesAll(0, { { 100.0f, 100.0f, 0.0f, ticks(5, 20.0f) } }, {}, CONFIG));
}

TEST_CASE("BotBlowHeal: the healer's global cooldown is free as a strike lands", "[BotBlowHeal]")
{
    // No strike: every cast goes.
    REQUIRE(!BusyAtStrike(0, 1700, 1400));
    // A strike in 2 s leaves time for an instant heal, one in 1 s does not.
    REQUIRE(!BusyAtStrike(2000, 0, 1400));
    REQUIRE(BusyAtStrike(1000, 0, 1400));
    // A heal that ends just after the strike is the prepared one, one that ends later is not.
    REQUIRE(LandsAfterStrike(1000, 1300));
    REQUIRE(!BusyAtStrike(1000, 1300, 1400));
    REQUIRE(BusyAtStrike(1000, 1700, 1400));
    REQUIRE(!LandsAfterStrike(1000, 900));

    // The last charge of an instant heal waits for a strike it is not back for.
    REQUIRE(KeepsInstant(2500, 0, 5000, 5000));
    REQUIRE(!KeepsInstant(2500, 1, 5000, 5000));
    REQUIRE(!KeepsInstant(2500, 0, 2000, 5000));
    REQUIRE(!KeepsInstant(6000, 0, 8000, 8000));

    REQUIRE(PreparedFor({ { 30.0f, true }, { 45.0f, false }, { 40.0f, false } }) == 2u);
    REQUIRE(PreparedFor({ { 30.0f, true }, { 90.0f, false } }) == 0u);
    REQUIRE(!PreparedFor({ { 95.0f, true }, { 90.0f, false } }));
}

TEST_CASE("BotBlowHeal: the healer's own heal comes before another member's", "[BotBlowHeal]")
{
    Config const config;
    uint32 const slack = config.LandSlackMs;
    // Its own heal lands in time now, and no longer after the next cast.
    REQUIRE(SelfFirst(1400 + slack, 1400, 1700, config));
    // It lands in time after the next cast too: the other member comes first.
    REQUIRE(!SelfFirst(1700 + 1400 + slack, 1400, 1700, config));
    // No own heal lands in time any more: the cast is another member's.
    REQUIRE(!SelfFirst(1399 + slack, 1400, 1700, config));
}
