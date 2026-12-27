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
#include "BotHealProjectMath.h"
#include "BotTimeline.h"
#include "SharedDefines.h"

namespace
{
    constexpr uint32 Now = 100000;
    constexpr uint32 Feast = 1238687;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    /// A member at full health with five ticks of a quarter of it from 2.5 s on, by a magic leech cast at each member (or a
    /// melee stream of the same amounts).
    BotTimeline::List FiveTicks(bool melee)
    {
        BotTimeline::List list;
        list.BuiltMs = Now;
        BotTimeline::Entry entry;
        entry.Caster = Guid(500);
        entry.SpellId = melee ? 0 : Feast;
        entry.SchoolMask = melee ? SPELL_SCHOOL_MASK_NORMAL : SPELL_SCHOOL_MASK_SHADOW;
        BotTimeline::Target target;
        target.Member = Guid(1);
        target.Hits = 5.0f;
        entry.Targets.push_back(target);
        list.Entries.push_back(entry);
        BotTimeline::Member member;
        member.Guid = Guid(1);
        member.Health = member.MaxHealth = 1000;
        for (uint32 tick = 0; tick < 5; ++tick)
            member.Events.push_back({ 2500 + tick * 1000, 0, 250.0f, 0, 0 });
        list.Members.push_back(member);
        return list;
    }

    BotTimeline::ExternalClaim Claim(uint32 lastsMs)
    {
        BotTimeline::ExternalClaim claim;
        claim.EffectEndMs = Now + lastsMs;
        return claim;
    }

    bool Deadly(BotTimeline::List const& list, std::vector<BotTimeline::ExternalClaim> const& claims)
    {
        return sBotTimeline->Evaluate(list, 0, Now, nullptr, claims).DeadlyClaimed;
    }
}

TEST_CASE("Timeline claims: a protection counts for the hits it works on", "[bottimeline]")
{
    BotTimeline::List const leech = FiveTicks(false);
    BotTimeline::List const melee = FiveTicks(true);
    REQUIRE(Deadly(leech, {}));
    REQUIRE(Deadly(melee, {}));

    BotTimeline::ExternalClaim resist = Claim(10000);
    resist.ReduceMagicPct = 1.0f;
    CHECK_FALSE(Deadly(leech, { resist }));
    CHECK(Deadly(melee, { resist }));

    BotTimeline::ExternalClaim chance = Claim(10000);
    chance.ResistMagicPct = 1.0f;
    CHECK_FALSE(Deadly(leech, { chance }));
    CHECK(Deadly(melee, { chance }));

    BotTimeline::ExternalClaim dodge = Claim(10000);
    dodge.AvoidMeleePct = 1.0f;
    CHECK(Deadly(leech, { dodge }));
    CHECK_FALSE(Deadly(melee, { dodge }));

    // Area avoidance does not lower a leech cast at each member.
    BotTimeline::ExternalClaim area = Claim(10000);
    area.ReduceAreaPct = 0.4f;
    CHECK(area.ReductionOf(&leech.Entries[0]) == 0.0f);
}

TEST_CASE("Timeline claims: a hit in flight has taken its reductions, an immunity still stops it", "[bottimeline]")
{
    BotTimeline::Entry flying;
    flying.SpellId = 1;
    flying.SchoolMask = 8;
    flying.Source = BotTimeline::FLYING_SOURCE;
    BotTimeline::ExternalClaim wall = Claim(10000);
    wall.ReducePct = 0.4f;
    wall.SplitPct = 0.3f;
    CHECK(wall.ReductionOf(&flying) == Catch::Approx(0.3f));
    BotTimeline::ExternalClaim shield = Claim(10000);
    shield.ReducePct = 1.0f;
    shield.Immunity = true;
    CHECK(shield.ReductionOf(&flying) == Catch::Approx(1.0f));
    flying.Source = "cast_bar";
    CHECK(wall.ReductionOf(&flying) == Catch::Approx(0.7f));
}

TEST_CASE("Timeline claims: two own defensives multiply and end with their auras", "[bottimeline]")
{
    BotTimeline::List const leech = FiveTicks(false);
    BotTimeline::ExternalClaim feint = Claim(10000);
    feint.ReducePct = 0.2f;
    BotTimeline::ExternalClaim reflection = Claim(10000);
    reflection.ReduceMagicPct = 0.2f;
    CHECK(Deadly(leech, { feint }));                                        // 1250 x 0.8 = the whole health
    CHECK_FALSE(Deadly(leech, { feint, reflection }));                      // 1250 x 0.64 = 800
    reflection.EffectEndMs = Now + 3000;                                    // one tick only
    CHECK(Deadly(leech, { feint, reflection }));
}

TEST_CASE("Timeline claims: a protection whose aura stood as the list was built is counted once", "[bottimeline]")
{
    BotTimeline::List leech = FiveTicks(false);
    BotTimeline::ExternalClaim shift = Claim(10000);
    shift.ReducePct = 0.4f;
    shift.Auras = { 108271 };
    CHECK_FALSE(Deadly(leech, { shift }));                                  // cast after the build: 1250 x 0.6
    leech.Members[0].Passing = { 108271 };                                  // the 1250 have it off already
    CHECK(Deadly(leech, { shift }));
    // What no damage taken aura gives is still taken off.
    shift.SplitPct = 0.4f;
    CHECK_FALSE(Deadly(leech, { shift }));                                  // 1250 x 0.6
}

TEST_CASE("Timeline claims: a member's own defensives stand beside each other on one hit", "[bottimeline]")
{
    BotTimeline::ExternalClaim claim = Claim(10000);
    claim.Party = Guid(900);
    claim.Caster = Guid(500);
    claim.Spell = Feast;
    claim.Target = claim.Healer = Guid(1);
    claim.ExternalSpell = 1966;
    claim.TakenMs = Now;
    claim.ReleaseMs = Now + 7000;
    CHECK(sBotTimeline->TakeExternal(claim));
    CHECK_FALSE(sBotTimeline->TakeExternal(claim));
    claim.ExternalSpell = 31224;
    CHECK(sBotTimeline->TakeExternal(claim));
    CHECK(sBotTimeline->ClaimsFor(claim.Party, 0, claim.Target, Now + 6500).size() == 2);
    // A second healer's external on a hit that already has one is refused.
    claim.Healer = Guid(2);
    claim.ExternalSpell = 33206;
    CHECK_FALSE(sBotTimeline->TakeExternal(claim));
}

TEST_CASE("Timeline: the next hit on the whole party", "[bottimeline]")
{
    // Three members, the first one the tank; a cast that lands in 1.5 s and ticks from 2.5 s on for 150 percent of each member's health.
    std::vector<ObjectGuid> const tanks = { Guid(1) };
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry cast;
    cast.Caster = Guid(500);
    cast.SpellId = Feast;
    for (uint64 low = 1; low <= 3; ++low)
    {
        BotTimeline::Member member;
        member.Guid = Guid(low);
        member.Health = member.MaxHealth = 1000;
        list.Members.push_back(member);
        BotTimeline::Target target;
        target.Member = member.Guid;
        target.ImpactMs = 1500;
        target.TickStartMs = 2500;
        // The hit counts before a member's passing reductions: what each has left of it is below the thresholds asked.
        target.Total = 100.0f;
        target.TotalUnreduced = 1500.0f;
        cast.Targets.push_back(target);
    }
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == -1);
    list.Entries.push_back(cast);

    // The first tick is the first damage of a cast with no direct hit; the list's age counts.
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == 2500);
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now + 200) == 2300);
    CHECK(BotTimeline::PartyHitMs(list, 200.0f, tanks, Now) == -1);

    // A direct hit lands at the impact; a hit already late, and ticks that are the members' aura, are now.
    for (BotTimeline::Target& target : list.Entries[0].Targets)
        target.HitDamage = 500.0f;
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == 1500);
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now + 1600) == 0);
    for (BotTimeline::Target& target : list.Entries[0].Targets)
        target.OnAura = true;
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == 0);

    // One member besides the tank, a random pick and a melee stream are no hit on the party.
    list.Entries[0] = cast;
    list.Entries[0].Targets.pop_back();
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == -1);
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, {}, Now) == 2500);
    list.Entries[0] = cast;
    for (BotTimeline::Target& target : list.Entries[0].Targets)
        target.SplitOver = 3;
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == -1);
    list.Entries[0] = cast;
    list.Entries[0].SpellId = 0;
    CHECK(BotTimeline::PartyHitMs(list, 25.0f, tanks, Now) == -1);
}

TEST_CASE("Timeline: a hit on the whole party names its caster, its span and whether it is being cast", "[bottimeline]")
{
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry cast;
    cast.Caster = Guid(500);
    cast.SpellId = Feast;
    cast.Source = "cast_bar";
    for (uint64 low = 1; low <= 3; ++low)
    {
        BotTimeline::Member member;
        member.Guid = Guid(low);
        member.Health = member.MaxHealth = 1000;
        list.Members.push_back(member);
        BotTimeline::Target target;
        target.Member = member.Guid;
        target.TickStartMs = 2500;
        target.DurationMs = 5000;
        target.TotalUnreduced = 1150.0f;
        cast.Targets.push_back(target);
    }
    list.Entries.push_back(cast);
    std::vector<BotTimeline::PartyHit> hits = BotTimeline::PartyHits(list, 80.0f, { Guid(1) }, Now + 500);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].Caster == Guid(500));
    CHECK(hits[0].SpellId == Feast);
    CHECK(hits[0].InMs == 2000);
    CHECK(hits[0].EndInMs == 7000);
    CHECK(hits[0].Casting);
    // A cast its caster has still to begin may slide.
    list.Entries[0].Source = "update_ic";
    CHECK_FALSE(BotTimeline::PartyHits(list, 80.0f, { Guid(1) }, Now)[0].Casting);
    CHECK(BotTimeline::PartyHits(list, 120.0f, { Guid(1) }, Now).empty());
}

TEST_CASE("Timeline: a cone the member still has the time to leave is no party-wide loss", "[bottimeline]")
{
    // A 120 degree, 40 yd cone of twice the member's health, 4 s long, from 2 s on; the member needs 2.5 s to leave it.
    BotTimeline::List list;
    list.BuiltMs = Now;
    BotTimeline::Entry entry;
    entry.Caster = Guid(500);
    entry.SpellId = 1;
    entry.DueMs = 2000;
    entry.LandMs = 6000;
    BotTimeline::Target target;
    target.Member = Guid(1);
    target.LeaveMs = 2500;
    entry.Targets.push_back(target);
    list.Entries.push_back(entry);
    BotTimeline::Member member;
    member.Guid = Guid(1);
    member.Health = member.MaxHealth = 1000;
    member.Events.push_back({ 6000, 0, 2000.0f, 0, 0 });
    list.Members.push_back(member);
    auto const at = [&](uint32 ms) { return sBotTimeline->Evaluate(list, 0, Now + ms, nullptr, {}); };

    CHECK(at(0).DeadlyClaimed);
    CHECK_FALSE(at(0).DeadlyStaying);
    CHECK(at(0).StayingDriver == -1);
    CHECK(at(0).StayingLowestPct == 100.0f);
    CHECK_FALSE(at(3500).DeadlyStaying);
    CHECK(at(3600).DeadlyStaying);

    // No time to leave a cast shorter than the walk, before it begins either.
    list.Entries[0].DueMs = 3600;
    CHECK(at(0).DeadlyStaying);
    list.Entries[0].DueMs = 2000;

    // The damage beside the cone still counts, and the cone is not what kills.
    list.Members[0].Events.insert(list.Members[0].Events.begin(), { 1000, 0, 950.0f, -1, 0 });
    CHECK(at(0).DeadlyStaying);
    CHECK(at(0).StayingDriver == -1);
    CHECK_FALSE(at(0).StayingByAbility);

    list.Members[0].Events.erase(list.Members[0].Events.begin());
    list.Entries[0].Targets[0].LeaveMs = 0;
    CHECK(at(0).DeadlyStaying);
}

TEST_CASE("Timeline: the walk out of a cone goes square to its nearer edge or past its end", "[bottimeline]")
{
    using BotHealProjectMath::ConeLeaveMs;
    float const cone = 2.0943951f;
    // On the middle line 14 yd out: 12.1 yd to the edge and one past it, at 7 yd a second.
    CHECK(ConeLeaveMs(cone, 0.0f, 14.0f, 40.0f, 7.0f) == Catch::Approx(1874.0 + BotTurn::LengthMs()).margin(5.0));
    CHECK(ConeLeaveMs(cone, 0.9f, 14.0f, 40.0f, 7.0f) < 1000);
    CHECK(ConeLeaveMs(cone, 0.0f, 38.0f, 40.0f, 7.0f) == Catch::Approx(428.0 + BotTurn::LengthMs()).margin(5.0));
    CHECK(ConeLeaveMs(cone, 1.2f, 14.0f, 40.0f, 7.0f) == 0);
    CHECK(ConeLeaveMs(cone, 0.0f, 41.0f, 40.0f, 7.0f) == 0);
}

TEST_CASE("Timeline: an aura's ticks that kill alone are answered, by the protections of their school", "[bottimeline]")
{
    // Two stacks of a magic effect on a member at two thirds of its health: the second tick kills.
    BotTimeline::List list = FiveTicks(false);
    list.Entries.clear();
    BotTimeline::Member& member = list.Members[0];
    member.Health = 650;
    member.Events = { { 1000, 0, 400.0f, -1, 0, SPELL_SCHOOL_MASK_ARCANE }, { 3000, 0, 400.0f, -1, 0, SPELL_SCHOOL_MASK_ARCANE } };
    auto const view = [&](std::vector<BotTimeline::ExternalClaim> const& claims) { return sBotTimeline->Evaluate(list, 0, Now, nullptr, claims); };
    CHECK(view({}).DeadlyStaying);
    CHECK(view({}).StayingDriver == -1);
    CHECK(view({}).StayingByAbility);

    // A physical immunity changes nothing, a magic reduction and a shared part do.
    BotTimeline::ExternalClaim physical = Claim(10000);
    physical.ReducePhysicalPct = 1.0f;
    CHECK(view({ physical }).DeadlyClaimed);
    BotTimeline::ExternalClaim magic = Claim(10000);
    magic.ReduceMagicPct = 0.5f;
    CHECK_FALSE(view({ magic }).DeadlyClaimed);
    BotTimeline::ExternalClaim shared = Claim(10000);
    shared.SplitPct = 0.5f;
    CHECK_FALSE(view({ shared }).DeadlyClaimed);

    // A bleed is stopped by the physical one; a tick of a school that is not known by neither.
    for (BotTimeline::PathEvent& tick : member.Events)
        tick.Schools = SPELL_SCHOOL_MASK_NORMAL;
    CHECK_FALSE(view({ physical }).DeadlyClaimed);
    CHECK(view({ magic }).DeadlyClaimed);

    // Ticks the member lives through, beside swings that kill it with them, are not what kills.
    member.Events = { { 1000, 0, 200.0f, -1, 0, SPELL_SCHOOL_MASK_ARCANE }, { 1500, 0, 500.0f, -1, 0 } };
    CHECK(view({}).DeadlyStaying);
    CHECK_FALSE(view({}).StayingByAbility);
}

TEST_CASE("Timeline driver: a boss's spell is a boss ability even when it is not deadly alone", "[bottimeline]")
{
    // Swings of 800 in a second, then one spell hit of 250 that crosses the floor.
    BotTimeline::List list = FiveTicks(true);
    BotTimeline::Entry spell = list.Entries[0];
    spell.SpellId = Feast;
    spell.SchoolMask = SPELL_SCHOOL_MASK_SHADOW;
    list.Entries.push_back(spell);
    list.Members[0].Events = { { 1000, 0, 800.0f, 0, 0 }, { 2000, 0, 250.0f, 1, 0 } };
    auto const view = [&] { return sBotTimeline->Evaluate(list, 0, Now, nullptr, {}); };
    REQUIRE(view().Deadly);
    REQUIRE(view().Driver == 1);
    CHECK_FALSE(view().ByAbility);
    list.Entries[1].Boss = true;
    CHECK(view().ByAbility);
    // The boss's swings are no ability.
    list.Entries[0].Boss = true;
    list.Members[0].Events = { { 1000, 0, 800.0f, 0, 0 }, { 2000, 0, 250.0f, 0, 0 } };
    REQUIRE(view().Driver == 0);
    CHECK_FALSE(view().ByAbility);
}

TEST_CASE("BotHealProjectMath: the time to leave an announced impact", "[BotTimeline]")
{
    // 7.5 yd wide, 3 yd from its centre at 7 yd a second: one turn and 5.5 yd.
    CHECK(BotHealProjectMath::CircleLeaveMs(3.0f, 7.5f, 7.0f) == Catch::Approx(785.0 + BotTurn::LengthMs()).margin(2.0));
    CHECK(BotHealProjectMath::CircleLeaveMs(8.0f, 7.5f, 7.0f) == 0);
    CHECK(BotHealProjectMath::CircleLeaveMs(3.0f, 7.5f, 0.0f) == 0);
}

TEST_CASE("Timeline: the share of the party's coming damage that is not physical", "[bottimeline]")
{
    constexpr uint32 Now = 50000;
    BotTimeline::List list;
    list.BuiltMs = Now;
    auto const hit = [&](uint64 member, uint32 spell, uint32 school, uint32 atMs, float damage)
    {
        BotTimeline::Entry entry;
        entry.SpellId = spell;
        entry.SchoolMask = school;
        BotTimeline::Target target;
        target.Member = Guid(member);
        target.HitDamage = target.TotalUnreduced = damage;
        target.ImpactMs = atMs;
        entry.Targets.push_back(target);
        list.Entries.push_back(entry);
    };
    CHECK(BotTimeline::MagicShare(list, {}, 6000, Now) == 1.0f);
    hit(2, 1297793, 1, 1000, 300.0f);
    CHECK(BotTimeline::MagicShare(list, {}, 6000, Now) == 0.0f);
    hit(2, 1242887, 8, 2000, 700.0f);
    CHECK(std::fabs(BotTimeline::MagicShare(list, {}, 6000, Now) - 0.7f) < 0.001f);
    // The tank's own damage and what lands later do not count; a swing is physical whatever its mask says.
    hit(1, 1242887, 8, 1000, 9000.0f);
    hit(2, 1242887, 8, 9000, 9000.0f);
    hit(2, 0, 127, 1000, 400.0f);
    CHECK(std::fabs(BotTimeline::MagicShare(list, { Guid(1) }, 6000, Now) - 0.5f) < 0.001f);
}
