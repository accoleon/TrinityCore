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

#include "BotDefensiveValue.h"

using namespace BotDefensiveValue;

namespace
{
    Effect const Bark{ .Share = 0.2f, .DurationMs = 8000, .RecoveryMs = 45000 };
    Effect const Wall{ .Share = 0.4f, .DurationMs = 8000, .RecoveryMs = 180000 };
    Effect const Pact{ .AbsorbPct = 40.0f, .DurationMs = 20000, .RecoveryMs = 60000 };
    Effect const Feint{ .AreaShare = 0.4f, .DurationMs = 6000, .RecoveryMs = 15000 };

    /// A pack's swings: \a pctPerSec percent of the health a second, now and past the horizon.
    Outlook Pack(float pctPerSec)
    {
        Outlook out;
        for (uint32 at = 500; at < out.HorizonMs; at += 1000)
            out.Hits.push_back({ at, pctPerSec, 1, true, false });
        out.Streams.push_back({ 0, pctPerSec, 1, true, false });
        return out;
    }

    /// A fight in which one stretch in five held \a heavy percent, the others \a light.
    Track Fight(float light, float heavy)
    {
        Track track;
        for (uint32 i = 0; i < 100; ++i)
            track.Add(i % 5 ? light : heavy);
        return track;
    }
}

TEST_CASE("Defensive value: what a defensive takes off all that lands while it stands", "[botdefensivevalue]")
{
    // The pack's swings go on past the horizon.
    CHECK(LossPct(Pack(10.0f), 0, 8000) == Catch::Approx(80.0f));
    CHECK(WorthPct(Pack(10.0f), Bark) == Catch::Approx(16.0f));
    // The fight ends before the effect does.
    Outlook ending = Pack(10.0f);
    ending.EndMs = 6000;
    CHECK(WorthPct(ending, Bark) == Catch::Approx(12.0f));
    // The blow and the ability that follows it are both under one that goes up now.
    Outlook wave;
    wave.Hits = { { 1000, 30.0f, 4, false, true }, { 5000, 30.0f, 4, false, true }, { 5500, 10.0f, 1, false, false } };
    CHECK(WorthPct(wave, Bark) == Catch::Approx(14.0f));
    CHECK(WorthPct(wave, Bark, 1500) == Catch::Approx(8.0f));
    // Each by its nature: area hits alone, an absorb until it is gone, more health on every hit, a parry of the swings.
    CHECK(WorthPct(wave, Feint) == Catch::Approx(24.0f));
    CHECK(WorthPct(wave, Pact) == Catch::Approx(40.0f));
    CHECK(WorthPct(wave, Effect{ .AbsorbPct = 40.0f, .AbsorbSchools = 1, .DurationMs = 8000 }) == Catch::Approx(10.0f));
    CHECK(WorthPct(wave, Effect{ .HealthShare = 0.25f, .DurationMs = 8000 }) == Catch::Approx(17.5f));
    CHECK(WorthPct(Pack(10.0f), Feint) == 0.0f);
    CHECK(WorthPct(Pack(10.0f), Effect{ .Share = 0.3f, .MeleeShare = 1.0f, .DurationMs = 8000 }) == Catch::Approx(80.0f));
    CHECK(WorthPct(Pack(10.0f), Effect{ .Share = 0.3f, .Schools = MAGIC_SCHOOLS, .DurationMs = 8000 }) == 0.0f);
}

TEST_CASE("Defensive value: one that is long in coming back waits for the heaviest stretches of the fight", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 120.0f);
    CHECK(track.Heaviest(0.2f) == Catch::Approx(120.0f));
    CHECK(track.Heaviest(0.5f) == Catch::Approx(50.0f));
    CHECK(BarPct(Wall, track, false) > BarPct(Bark, track, false));
    // Nothing is known of the fight yet.
    CHECK(BarPct(Wall, Track(), false) == Catch::Approx(FIRST_LOSS_PCT));
    // A light fight leaves a floor, lower for one that is back soon.
    Track const light = Fight(5.0f, 10.0f);
    CHECK(BarPct(Wall, light, false) == Catch::Approx(LEAST_LOSS_PCT));
    CHECK(BarPct(Bark, light, false) == Catch::Approx(LEAST_LOSS_PCT / 2.0f));
}

TEST_CASE("Defensive value: pressed for a stretch that leaves the member low, not for what the healing answers", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 120.0f);
    Facts const hurt{ .HealthPct = 70.0f };
    REQUIRE(Choose(hurt, Pack(10.0f), { Bark }, track).has_value());
    // Too little lands.
    CHECK_FALSE(Choose(hurt, Pack(3.0f), { Bark }, track).has_value());
    // At full health the pack's swings call for none, a heavy blow within the next seconds does.
    CHECK_FALSE(Choose({ .HealthPct = 100.0f, .Tank = true }, Pack(10.0f), { Bark }, track).has_value());
    Outlook blow = Pack(10.0f);
    blow.Hits.push_back({ 1500, 60.0f, 1, false, false });
    CHECK(Choose({ .HealthPct = 100.0f, .Tank = true }, blow, { Bark }, track).has_value());
    // The healing answers it.
    CHECK_FALSE(Choose({ .HealthPct = 85.0f, .HealPctPerSec = 12.0f }, Pack(9.0f), { Bark }, track).has_value());
    // Another stands: no second beside it, unless the member dies.
    CHECK_FALSE(Choose({ .HealthPct = 70.0f, .Covered = true }, Pack(10.0f), { Bark }, track).has_value());
    CHECK(Choose({ .HealthPct = 70.0f, .Deadly = true, .Covered = true }, Pack(3.0f), { Bark }, track).has_value());
}

TEST_CASE("Defensive value: the length and kind that fit, begun so that what follows is under it", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 120.0f);
    Facts const hurt{ .HealthPct = 70.0f };
    // An ordinary stretch gets the one that is back soon, the heaviest the long one.
    std::optional<Choice> choice = Choose(hurt, Pack(10.0f), { Wall, Bark }, track);
    REQUIRE(choice.has_value());
    CHECK(choice->Index == 1);
    choice = Choose(hurt, Pack(16.0f), { Wall, Bark }, track);
    REQUIRE(choice.has_value());
    CHECK(choice->Index == 0);
    // Nothing lands for now and more of what comes is under it a little later.
    Outlook later;
    later.Hits = { { 4000, 60.0f, 4, false, true }, { 7000, 60.0f, 4, false, true } };
    CHECK_FALSE(Choose({ .HealthPct = 70.0f }, later, { Feint }, track).has_value());
    later.Hits = { { 1000, 60.0f, 4, false, true }, { 5000, 60.0f, 4, false, true } };
    CHECK(Choose({ .HealthPct = 70.0f }, later, { Feint }, track).has_value());
}

TEST_CASE("Defensive value: a hit that kills takes the one that fits among those that save", "[botdefensivevalue]")
{
    CHECK_FALSE(Fittest(-10.0f, { 0.0f, 0.0f }, { 0.0f, 0.0f }).has_value());
    CHECK(Fittest(-10.0f, { 20.0f, 40.0f }, { 25.0f, 120.0f }) == 0);   // both save: the smaller is worth more of its bar
    CHECK(Fittest(-30.0f, { 20.0f, 40.0f }, { 25.0f, 120.0f }) == 1);   // only the larger saves
    CHECK(Fittest(-90.0f, { 20.0f, 40.0f }, { 25.0f, 120.0f }) == 1);   // none does: the most
}

TEST_CASE("Defensive value: nothing is kept from a member in danger", "[botdefensivevalue]")
{
    CHECK_FALSE(InDanger({ .HealthPct = 100.0f }, Pack(10.0f)));
    CHECK(InDanger({ .HealthPct = 60.0f }, Pack(10.0f)));
    CHECK_FALSE(InDanger({ .HealthPct = 60.0f }, Pack(5.0f)));
    // Half its health is gone already, whatever is known to come.
    CHECK(InDanger({ .HealthPct = 50.0f }, Outlook()));
    CHECK_FALSE(InDanger({ .HealthPct = 60.0f }, Outlook()));
    // It loses health faster than predicted.
    CHECK(InDanger({ .HealthPct = 64.0f, .LostPct = 32.0f }, Outlook()));
    CHECK_FALSE(InDanger({ .HealthPct = 90.0f, .LostPct = 32.0f }, Outlook()));

    // A heavy blow at the horizon's end lets go of what is kept; the pack's swings up to there do not.
    Outlook blow;
    blow.Hits = { { 5500, 70.0f, 4, false, true } };
    CHECK(BlowAhead({ .HealthPct = 100.0f }, blow));
    CHECK_FALSE(InDanger({ .HealthPct = 100.0f }, blow));
    CHECK_FALSE(BlowAhead({ .HealthPct = 100.0f }, Pack(12.0f)));
    blow.EndMs = 5000;
    CHECK_FALSE(BlowAhead({ .HealthPct = 100.0f }, blow));
}

TEST_CASE("Defensive value: a member in danger presses without the bar, and the next when one ends", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 200.0f);
    Verdict why = Verdict::Press;
    Facts facts{ .HealthPct = 60.0f, .Tank = true };
    CHECK_FALSE(Choose(facts, Pack(6.0f), { Wall }, track, &why).has_value());
    CHECK(why == Verdict::UnderBar);
    facts.Endangered = true;
    CHECK(Choose(facts, Pack(6.0f), { Wall }, track, &why).has_value());
    CHECK(why == Verdict::Press);
    // Not beside one that stands.
    facts.Covered = true;
    CHECK_FALSE(Choose(facts, Pack(6.0f), { Wall }, track, &why).has_value());
    CHECK(why == Verdict::Covered);
    facts.Covered = false;
    // Hardly anything lands any more.
    CHECK_FALSE(Choose(facts, Pack(2.0f), { Wall }, track).has_value());
    // Nothing is known to come, but the loss of the last seconds goes on.
    CHECK_FALSE(Choose(facts, Outlook(), { Wall }, track).has_value());
    CHECK(Choose(facts, WithFelt(Outlook(), 30.0f), { Wall }, track).has_value());
    CHECK(LossPct(WithFelt(Outlook(), 30.0f), 0, 8000) == Catch::Approx(80.0f));
    CHECK(LossPct(WithFelt(Pack(12.0f), 30.0f), 0, 8000) == Catch::Approx(96.0f));
}

TEST_CASE("Defensive value: a stream ends with its creature", "[botdefensivevalue]")
{
    Outlook outlook;
    outlook.HorizonMs = 6000;
    outlook.Streams = { { 0, 10.0f, 1, true, false }, { 0, 10.0f, 1, true, false, 7000 }, { 0, 10.0f, 1, true, false, 4000 } };
    CHECK(LossPct(outlook, 0, 8000) == Catch::Approx(30.0f));
}

TEST_CASE("Defensive value: under one that stands the next is kept until half health", "[botdefensivevalue]")
{
    CHECK(Opens({ .HealthPct = 90.0f, .Endangered = true }, false));
    CHECK_FALSE(Opens({ .HealthPct = 90.0f, .Endangered = true, .Covered = true }, true));
    CHECK(Opens({ .HealthPct = 50.0f, .Endangered = true, .Covered = true }, false));
    CHECK(Opens({ .HealthPct = 90.0f, .Deadly = true, .Covered = true }, false));
    CHECK(Opens({ .HealthPct = 100.0f }, true));
    CHECK_FALSE(Opens({ .HealthPct = 100.0f }, false));
}

TEST_CASE("Defensive value: a kept health goes up right before a heavy blow and is taken back after it", "[botdefensivevalue]")
{
    // The blow, and the damage that ticks on after it.
    auto const blowIn = [](uint32 ms)
    {
        Outlook out;
        out.Hits.push_back({ ms, 75.0f, 1, false, true });
        for (uint32 at = ms + 1000; at < out.HorizonMs; at += 1000)
            out.Hits.push_back({ at, 13.0f, 1, false, false });
        return out;
    };
    CHECK_FALSE(KeepsHealth(100.0f, blowIn(RETURN_LEAD_MS + 1)).has_value());
    CHECK(KeepsHealth(100.0f, blowIn(1000)) == std::optional<uint32>(1000));
    CHECK_FALSE(KeepsHealth(60.0f, blowIn(1000)).has_value());
    // Ticks and swings alone are none.
    Outlook ticks;
    for (uint32 at = 100; at < ticks.HorizonMs; at += 200)
        ticks.Hits.push_back({ at, 15.0f, 1, false, false });
    CHECK_FALSE(KeepsHealth(100.0f, ticks).has_value());
    Outlook swing;
    swing.Hits.push_back({ 500, 60.0f, 1, true, false });
    CHECK_FALSE(KeepsHealth(100.0f, swing).has_value());
    // Two heavy hits that land together are one blow.
    Outlook pair;
    pair.Hits = { { 900, 25.0f, 1, false, true }, { 600, 25.0f, 1, false, true } };
    CHECK(KeepsHealth(100.0f, pair) == std::optional<uint32>(600));

    // Before the blow lands there is nothing to take back, after it the ticks do not delay it.
    CHECK_FALSE(TakesHealthBack(97.0f, 100.0f, blowIn(400)));
    CHECK(TakesHealthBack(25.0f, 100.0f, ticks));
    // Another blow that the member outlives is waited for, one that kills it is not.
    Outlook next;
    next.Hits.push_back({ 600, 40.0f, 1, false, true });
    CHECK_FALSE(TakesHealthBack(60.0f, 100.0f, next));
    CHECK(TakesHealthBack(40.0f, 100.0f, next));
    // The place of the first press bars the way back while an area lies there, from half health down only one that strikes.
    CHECK(ReturnsTo(90.0f, Ground::Clear));
    CHECK_FALSE(ReturnsTo(60.0f, Ground::Area));
    CHECK(ReturnsTo(28.0f, Ground::Area));
    CHECK_FALSE(ReturnsTo(28.0f, Ground::Strike));
    // Little lost, nothing taken back.
    CHECK_FALSE(TakesHealthBack(90.0f, 100.0f, Outlook()));
}

TEST_CASE("Defensive value: two hits of different casters close together count as one", "[botdefensivevalue]")
{
    Facts facts;
    facts.HealthPct = 95.0f;
    Outlook one;
    one.Hits = { { 1000, 30.0f, 4, false, true } };
    CHECK_FALSE(Choose(facts, one, { Wall }, { }).has_value());
    Outlook pair = one;
    pair.Hits.push_back({ 1900, 35.0f, 8, false, false });
    CHECK(InDanger(facts, pair));
    CHECK(BlowAhead(facts, pair));
    CHECK(KeepsHealth(95.0f, { .Hits = { { 200, 30.0f, 4, false, true }, { 1100, 35.0f, 8, false, false } } }) == 200);
    facts.Endangered = InDanger(facts, pair);
    CHECK(Choose(facts, pair, { Wall }, { }).has_value());
}

TEST_CASE("BotDefensiveValue: the last answer of a dying member", "[BotDefensiveValue]")
{
    CHECK(LastAnswer({ 12.0f, 60.0f, 0.0f }, std::nullopt) == 1);               // the one that takes the most off
    CHECK_FALSE(LastAnswer({ 12.0f, 60.0f }, LAST_AFTER_MS - 1));               // one was pressed a moment ago
    CHECK(LastAnswer({ 12.0f, 60.0f }, LAST_AFTER_MS) == 1);                    // it did not hold
    CHECK_FALSE(LastAnswer({ 0.0f, LEAST_WORTH_PCT - 0.5f }, std::nullopt));    // none bears on what strikes
    CHECK_FALSE(LastAnswer({}, std::nullopt));
}

TEST_CASE("Defensive value: a long reduction is worth every strike of the creatures that burn the party", "[botdefensivevalue]")
{
    // Three creatures strike in 2.5 s, two of them again in 5 s and one lives past the horizon.
    Outlook outlook;
    outlook.HorizonMs = 6000;
    for (uint32 const at : { 2500u, 2500u, 2500u, 5000u, 5000u })
        outlook.Hits.push_back({ at, 20.0f, 4, false, true });
    outlook.Streams.push_back({ 0, 8.0f, 4, false, true });
    Effect shift;
    shift.Share = 0.4f;
    shift.DurationMs = 12000;
    shift.RecoveryMs = 90000;
    CHECK(WorthPct(outlook, shift) == Catch::Approx(0.4f * (100.0f + 16.0f)));

    Facts facts;
    facts.HealPctPerSec = 3.0f;
    CHECK(Choose(facts, outlook, { shift }, Track()).has_value());
    // The creatures are dead after one strike of one of them: the healing answers it.
    outlook.Hits.resize(1);
    outlook.Streams.clear();
    CHECK_FALSE(Choose(facts, outlook, { shift }, Track()).has_value());
}

TEST_CASE("Defensive value: a stance is worn for the blow ahead and left with nothing to come", "[botdefensivevalue]")
{
    Effect const Stance{ .Share = 0.15f };
    constexpr uint32 CHANGE_MS = 3000;
    auto const blow = [](uint32 ms, float pct) { Outlook out; out.Hits.push_back({ ms, pct, 8, false, true }); return out; };
    CHECK_FALSE(WearsStance(Outlook(), Stance, false, false, CHANGE_MS));
    CHECK_FALSE(WearsStance(Outlook(), Stance, true, true, CHANGE_MS));
    CHECK(WearsStance(blow(2500, 45.0f), Stance, false, false, CHANGE_MS));
    // Too early to put it on, too late to come back to it after leaving it.
    CHECK_FALSE(WearsStance(blow(5000, 45.0f), Stance, false, false, CHANGE_MS));
    CHECK(WearsStance(blow(5000, 45.0f), Stance, true, false, CHANGE_MS));
    // The worn stance has taken its share off the same blow.
    CHECK(WearsStance(blow(2500, 45.0f * 0.85f), Stance, true, false, CHANGE_MS));
    // A lighter one is worth it in danger only.
    CHECK_FALSE(WearsStance(blow(2500, 20.0f), Stance, false, false, CHANGE_MS));
    CHECK(WearsStance(blow(2500, 20.0f), Stance, false, true, CHANGE_MS));
    CHECK_FALSE(WearsStance(blow(2500, 5.0f), Stance, false, true, CHANGE_MS));
}
