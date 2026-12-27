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

    /// A fight of 150 blocks of five seconds: every fifth holds \a heavy percent, every thirtieth \a heaviest, the others \a light.
    Track Fight(float light, float heavy, float heaviest)
    {
        Track track;
        for (uint32 i = 0; i < 150; ++i)
            track.Add(i % 30 == 29 ? heaviest : i % 5 == 4 ? heavy : light, 1000 + i * 5000);
        return track;
    }
}

TEST_CASE("Defensive value: a hit in flight has taken its reductions", "[botdefensivevalue]")
{
    Outlook flight;
    flight.Hits = { { 800, 50.0f, 8, false, true } };
    flight.Hits[0].Flies = true;
    CHECK(WorthPct(flight, Bark) == 0.0f);
    CHECK(WorthPct(flight, Feint) == 0.0f);
    CHECK(WorthPct(flight, Pact) == Catch::Approx(40.0f));
    CHECK(WorthPct(flight, Effect{ .Share = 1.0f, .DurationMs = 8000 }) == Catch::Approx(50.0f));
    CHECK(WorthPct(flight, Effect{ .Share = 1.0f, .Schools = 1, .DurationMs = 8000 }) == 0.0f);
    CHECK(WorthPct(flight, Effect{ .HealthShare = 0.2f, .DurationMs = 8000 }) == Catch::Approx(10.0f));
}

TEST_CASE("Defensive value: a protection against other schools than those that hurt carries nobody", "[botdefensivevalue]")
{
    constexpr uint32 PHYSICAL = 1, ARCANE = 64;
    Outlook ticks;
    ticks.Hits = { { 1000, 90.0f, ARCANE, false, false }, { 3000, 90.0f, ARCANE, false, false } };
    CHECK_FALSE(Carries(ticks, PHYSICAL));
    CHECK(Carries(ticks, ARCANE));
    CHECK(Carries(ticks, ALL_SCHOOLS));
    CHECK(Carries(Pack(10.0f), PHYSICAL));
    CHECK(Carries(Outlook{}, PHYSICAL));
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

TEST_CASE("Defensive value: a strike the member still has the time to walk out of is no loss", "[botdefensivevalue]")
{
    STATIC_REQUIRE(Leaves(4000, 0, 0, 1500));
    STATIC_REQUIRE(Leaves(4000, 0, 2500, 1500));
    STATIC_REQUIRE_FALSE(Leaves(4000, 0, 2600, 1500));
    // Nobody walks before the cast begins.
    STATIC_REQUIRE_FALSE(Leaves(6000, 5000, 0, 1500));
    // Held in place, or no edge to walk to.
    STATIC_REQUIRE_FALSE(Leaves(4000, 0, 0, 0));
}

TEST_CASE("Defensive value: a press must be worth the best use its recovery would else find", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 90.0f, 160.0f);
    CHECK(track.UsualBest(180000) == Catch::Approx(160.0f).margin(10.0f));
    CHECK(*track.UsualBest(45000) < *track.UsualBest(180000));
    CHECK(*track.UsualBest(45000) >= 90.0f);
    CHECK_FALSE(Track().UsualBest(45000).has_value());
    CHECK(BarPct(Wall, track) == Catch::Approx(LONG_WORTH_SHARE * *track.UsualBest(Wall.RecoveryMs)));
    CHECK(BarPct(Wall, track) > BarPct(Bark, track));
    // Nothing is known of the fight yet.
    CHECK(BarPct(Wall, Track()) == Catch::Approx(FIRST_LOSS_PCT));
    // A light fight leaves a floor, lower for one that is back soon.
    Track const light = Fight(5.0f, 10.0f, 10.0f);
    CHECK(BarPct(Wall, light) == Catch::Approx(LEAST_LOSS_PCT));
    CHECK(BarPct(Bark, light) == Catch::Approx(LEAST_LOSS_PCT / 2.0f));
}

TEST_CASE("Defensive value: what lies ahead within the recovery sets the bar", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 90.0f, 160.0f);
    // Back before the next pull: only what this fight still holds counts.
    CHECK(BarPct(Bark, track, { .FightMs = 10000, .NextMs = 60000, .RestPct = 10.0f }) == Catch::Approx(LEAST_LOSS_PCT / 2.0f));
    CHECK(BarPct(Bark, track, { .FightMs = 10000, .NextMs = 60000, .RestPct = 60.0f }) == Catch::Approx(LONG_WORTH_SHARE * 60.0f));
    CHECK(BarPct(Bark, track, { .FightMs = 10000, .NextMs = 60000, .RestPct = 500.0f }) == Catch::Approx(BarPct(Bark, track)));
    // A fight that goes on holds heavier ones than the stretch after this one, and one whose end is not known may.
    CHECK(BarPct(Bark, track, { .FightMs = 90000, .NextMs = 110000, .RestPct = 10.0f }) == Catch::Approx(BarPct(Bark, track)));
    CHECK(BarPct(Bark, track, { .NextMs = 60000, .RestPct = 10.0f }) == Catch::Approx(BarPct(Bark, track)));
    CHECK(BarPct(Wall, track, { .FightMs = 10000, .NextMs = 60000, .RestPct = 10.0f }) == Catch::Approx(BarPct(Wall, track)));
}

TEST_CASE("Defensive value: pressed for a stretch that leaves the member low, not for what the healing answers", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 90.0f, 160.0f);
    Facts const hurt{ .HealthPct = 70.0f };
    REQUIRE(Choose(hurt, Pack(13.0f), { Bark }, track).has_value());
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
    Track const track = Fight(50.0f, 90.0f, 160.0f);
    Facts const hurt{ .HealthPct = 70.0f };
    // An ordinary stretch gets the one that is back soon, the heaviest the long one.
    std::optional<Choice> choice = Choose(hurt, Pack(13.0f), { Wall, Bark }, track);
    REQUIRE(choice.has_value());
    CHECK(choice->Index == 1);
    choice = Choose(hurt, Pack(19.0f), { Wall, Bark }, track);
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
    CHECK(InDanger({ .HealthPct = 60.0f }, Pack(20.0f)));
    // Left low is not dead.
    CHECK_FALSE(InDanger({ .HealthPct = 60.0f }, Pack(10.0f)));
    // Half its health is gone already, whatever is known to come.
    CHECK(InDanger({ .HealthPct = 50.0f }, Outlook()));
    CHECK_FALSE(InDanger({ .HealthPct = 60.0f }, Outlook()));
    // It loses health faster than predicted.
    CHECK(InDanger({ .HealthPct = 64.0f, .LostPct = 56.0f }, Outlook()));
    CHECK_FALSE(InDanger({ .HealthPct = 90.0f, .LostPct = 32.0f }, Outlook()));

    // A heavy blow at the horizon's end lets go of what is kept; the pack's swings up to there do not.
    Outlook blow;
    blow.Hits = { { 5500, 92.0f, 4, false, true } };
    CHECK(BlowAhead({ .HealthPct = 100.0f }, blow));
    CHECK_FALSE(InDanger({ .HealthPct = 100.0f }, blow));
    CHECK_FALSE(BlowAhead({ .HealthPct = 100.0f }, Pack(12.0f)));
    blow.EndMs = 5000;
    CHECK_FALSE(BlowAhead({ .HealthPct = 100.0f }, blow));
}

TEST_CASE("Defensive value: a member in danger presses without the bar, and the next when one ends", "[botdefensivevalue]")
{
    Track const track = Fight(50.0f, 200.0f, 200.0f);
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
    one.Hits = { { 1000, 40.0f, 4, false, true } };
    CHECK_FALSE(Choose(facts, one, { Wall }, { }).has_value());
    Outlook pair = one;
    pair.Hits.push_back({ 1900, 50.0f, 8, false, false });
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

TEST_CASE("Defensive value: a long defensive waits for a stretch that begins heavily", "[botdefensivevalue]")
{
    Effect const Long{ .Share = 0.3f, .DurationMs = 8000, .RecoveryMs = 90000 };
    Effect const Short{ .Share = 0.3f, .DurationMs = 6000, .RecoveryMs = 15000 };
    Track const track;
    Facts facts;
    facts.HealthPct = 85.0f;
    // Heavy over eight seconds, light over the first three.
    Outlook slow;
    slow.Hits = { { 1000, 10.0f }, { 4000, 40.0f }, { 5500, 40.0f } };
    Verdict verdict = Verdict::Press;
    CHECK_FALSE(Choose(facts, slow, { Long }, track, &verdict).has_value());
    CHECK(verdict == Verdict::Slow);
    CHECK(Choose(facts, slow, { Short }, track).has_value());
    // The same in the first three seconds, for a tank, and for a member in danger.
    Outlook sudden;
    sudden.Hits = { { 1000, 30.0f }, { 4000, 30.0f }, { 5500, 30.0f } };
    CHECK(Choose(facts, sudden, { Long }, track).has_value());
    facts.Tank = true;
    CHECK(Choose(facts, slow, { Long }, track).has_value());
    facts.Tank = false;
    facts.Endangered = true;
    CHECK(Choose(facts, slow, { Long }, track).has_value());

    // It is kept for nearly the best its recovery usually holds, a tank's and a short one's are not.
    Track const fight = Fight(20.0f, 60.0f, 100.0f);
    Ahead tank;
    tank.Tank = true;
    CHECK(BarPct(Long, fight) > BarPct(Long, fight, tank));
    CHECK(BarPct(Short, fight) == Catch::Approx(BarPct(Short, fight, tank)));
}

TEST_CASE("Defensive value: a forecast built after the press counts the defensive that was pressed", "[botdefensivevalue]")
{
    CHECK_FALSE(Shows(5000, 4800));
    CHECK_FALSE(Shows(5000, 5000));
    CHECK(Shows(5000, 5100));
    CHECK(Shows(0xFFFFFF00u, 100));     // the clock wraps
}

TEST_CASE("Defensive value: above half health only what stops every hit is a last answer", "[botdefensivevalue]")
{
    CHECK(AnswersAt(40.0f, 50.0f, false, 2000));
    CHECK_FALSE(AnswersAt(80.0f, 50.0f, false, 500));
    CHECK(AnswersAt(80.0f, 50.0f, true, STOPS_LEAD_MS));
    CHECK_FALSE(AnswersAt(80.0f, 50.0f, true, STOPS_LEAD_MS + 1));
}

TEST_CASE("Defensive value: a loss whose source is over does not go on", "[botdefensivevalue]")
{
    // The last tick of a bleed: 68 % lost over three seconds, and nothing left that ticks.
    CHECK(GoingPct(68.0f, { { 22.0f, true }, { 23.0f, true }, { 23.0f, true } }) == Catch::Approx(0.0f));
    // The bleed still ticks.
    CHECK(GoingPct(68.0f, { { 22.0f, false }, { 23.0f, false }, { 23.0f, false } }) == Catch::Approx(68.0f));
    // Half of it came from a creature that still swings.
    CHECK(GoingPct(60.0f, { { 30.0f, true }, { 30.0f, false } }) == Catch::Approx(30.0f));
    // Part of what struck was absorbed: the shares hold.
    CHECK(GoingPct(20.0f, { { 30.0f, true }, { 30.0f, false } }) == Catch::Approx(10.0f));
    // What no known hit explains goes on.
    CHECK(GoingPct(50.0f, { { 20.0f, true } }) == Catch::Approx(30.0f));
    CHECK(GoingPct(50.0f, { }) == Catch::Approx(50.0f));
}

TEST_CASE("Defensive value: no defensive goes up at the last tick of a bleed", "[botdefensivevalue]")
{
    Outlook outlook;
    outlook.HorizonMs = 6000;
    Effect effect;
    effect.Share = 0.4f;
    effect.DurationMs = 12000;
    effect.RecoveryMs = 90000;
    Facts facts;
    facts.HealthPct = 55.4f;
    for (bool const over : { false, true })
    {
        facts.LostPct = GoingPct(67.9f, { { 67.9f, over } });
        facts.Endangered = InDanger(facts, outlook);
        CHECK(Choose(facts, WithFelt(outlook, facts.LostPct), { effect }, Track()).has_value() == !over);
    }
}
