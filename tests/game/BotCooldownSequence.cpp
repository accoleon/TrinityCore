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
#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    constexpr uint32 Now = 100000;
    constexpr uint32 Lead = 2000;
    constexpr uint32 Tranquility = 740;
    constexpr uint32 Barrier = 62618;

    BotCooldownPlan::Agent Healer(uint64 low, char const* name, uint32 spell, uint32 recoveryMs, uint32 readyInMs = 0)
    {
        BotCooldownPlan::Agent agent;
        agent.Bot = Guid(low);
        agent.Name = name;
        agent.Party = Raid;
        agent.Healer = true;
        BotCooldownPlan::Cooldown cooldown;
        cooldown.Spell = spell;
        cooldown.RecoveryMs = recoveryMs;
        cooldown.ReadyInMs = readyInMs;
        cooldown.EffectMs = 8000;
        cooldown.Raid = true;
        agent.Cooldowns.push_back(cooldown);
        return agent;
    }

    BotCooldownPlan::UpcomingWindow Window(uint64 key, uint32 startInMs, float weight = 1.0f)
    {
        BotCooldownPlan::UpcomingWindow window;
        window.Key = key;
        window.Party = Raid;
        window.DriverSpell = 1288772;
        window.StartMs = Now + startInMs;
        window.EndMs = Now + startInMs + 8000;
        window.Weight = weight;
        return window;
    }

    std::map<uint64, BotCooldownPlan::PlanRow> ByWindow(std::vector<BotCooldownPlan::PlanRow> const& rows)
    {
        std::map<uint64, BotCooldownPlan::PlanRow> out;
        for (BotCooldownPlan::PlanRow const& row : rows)
        {
            REQUIRE(out.count(row.WindowKey) == 0);
            out[row.WindowKey] = row;
        }
        return out;
    }
}

TEST_CASE("Window weight: the expected damage on one member inside the window", "[botcooldownplan]")
{
    using Spell = BotCooldownPlan::WindowSpell;
    auto const cast = [](float total, float durationMs) { Spell spell; spell.HasCast = true; spell.Total = total; spell.DurationMs = durationMs; return spell; };
    auto const hit = [](float average) { Spell spell; spell.HasHit = true; spell.Average = average; return spell; };

    // A stacking damage over time whose learned cast lasts 45 s counts only its share inside an 8 s window: Soulcoil Rite's
    // 156031 over 45277 ms is about 27569, not the cast's damage times its hits per cast.
    Spell rite = cast(156031.0f, 45277.0f);
    Spell invoke;
    invoke.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ invoke, rite }, 8000) == Catch::Approx(156031.0f * 8000.0f / 45277.0f));

    // A cast that ends inside the window counts whole; a hit with no learned cast counts one hit.
    Spell barrageCast;
    barrageCast.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast, cast(53654.0f, 0.0f) }, 6000) == Catch::Approx(53654.0f));
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast, hit(37389.0f) }, 8000) == Catch::Approx(37389.0f));

    // The cast's learned cast holds the hits it triggers: Stir the Depths (1290956, its 1292806 hits credited to it) counts
    // once, not once more for the hit spell's per-hit average.
    Spell stir = cast(120649.0f, 4180.0f);
    stir.Cast = true;
    CHECK(BotCooldownPlan::WindowDamage({ stir, hit(37389.0f) }, 8000) == Catch::Approx(120649.0f));
    // A hit spell cast on its own (its own learned cast) still counts beside it.
    CHECK(BotCooldownPlan::WindowDamage({ stir, cast(2666.0f, 0.0f) }, 8000) == Catch::Approx(120649.0f + 2666.0f));

    // Nothing learned: no weight (the caller's floor of 1).
    CHECK(BotCooldownPlan::WindowDamage({ barrageCast }, 8000) == 0.0f);
}

TEST_CASE("Sequence plan: a heavier window later in the pull keeps a cooldown from the lighter ones", "[botcooldownplan]")
{
    // The Twin Fangs: Venomous Emergence (light) at 43 s, Stir the Depths at 58.5 s and Vile Flood at 170 s planned at the
    // pull with four 180 s cooldowns; at 76 s the second set's Emergence and Stir appear with the first two rows fired.
    std::vector<BotCooldownPlan::Agent> agents = {
        Healer(1, "DruidA", Tranquility, 180000),
        Healer(2, "DruidB", Tranquility, 180000),
        Healer(3, "Disc", Barrier, 180000),
        Healer(4, "Paladin", 31821, 180000),
    };
    auto const pull = ByWindow(BotCooldownPlan::PlanSequence({ Window(1, 43000, 38600.0f), Window(2, 58500, 120649.0f),
        Window(3, 170000, 161925.0f) }, agents, Now, Lead));
    REQUIRE(pull.size() == 3);

    // At 76 s: the first two rows fired; their cooldowns are on recovery.
    uint32 const later = Now + 76000;
    std::vector<BotCooldownPlan::PlanRow> fixed = { pull.at(1), pull.at(2) };
    for (BotCooldownPlan::Agent& agent : agents)
        for (BotCooldownPlan::PlanRow const& row : fixed)
            if (agent.Bot == row.Bot)
                agent.Cooldowns[0].ReadyInMs = 180000 - (76000 - (row.StartMs - Now - Lead));
    BotCooldownPlan::UpcomingWindow emergence = Window(4, 119000, 38600.0f), stir = Window(5, 134500, 120649.0f), flood = Window(3, 170000, 161925.0f);
    auto const replan = ByWindow(BotCooldownPlan::PlanSequence({ emergence, stir, flood }, agents, later, Lead, fixed));
    // Two cooldowns are left: Vile Flood and Stir the Depths take them, the light Emergence gets none.
    CHECK(replan.count(3) == 1);
    CHECK(replan.count(5) == 1);
    CHECK(replan.count(4) == 0);
}

TEST_CASE("Healing counts against a window's damage only while the hits land", "[botcooldownplan]")
{
    // Overwhelming Onslaught at +24: 1445k in three hits within 2 s of a 4 s window, on 1152k mean health.
    auto const project = [](int32 damageMs, float healPerSec)
    {
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 9000, 1445000.0f) };
        windows[0].EndMs = windows[0].StartMs + 4000;
        windows[0].DamageMs = damageMs;
        BotCooldownPlan::ProjectWindows(windows, 1152000.0f, 1152000.0f, healPerSec, Now, false, 0.95f, 0.6f);
        return windows.front();
    };
    CHECK(project(-1, 89000.0f).Fresh);
    CHECK_FALSE(project(2000, 89000.0f).Fresh);
    CHECK_FALSE(project(2000, 130000.0f).Fresh);
    CHECK_FALSE(project(0, 1000000.0f).Fresh);
    // The replanned window keeps it.
    std::vector<BotCooldownPlan::UpcomingWindow> const windows = { project(2000, 89000.0f) };
    std::vector<BotCooldownPlan::PlanRow> const rows = BotCooldownPlan::PlanSequence(windows, { Healer(1, "A", Tranquility, 180000) }, Now, Lead, {});
    REQUIRE(rows.size() == 1);
    CHECK(rows[0].DamageMs == 2000);
}

TEST_CASE("The declared damage of a cast counts its hits and what its protection leaves", "[BotCooldownSequence]")
{
    // Overwhelming Onslaught at +24: three hits of 2409k, 20% left behind the barrier.
    REQUIRE(std::abs(BotCooldownPlan::DeclaredDamage(2409000.0f, 0.2f, 3) - 1445400.0f) < 10.0f);
    REQUIRE(BotCooldownPlan::DeclaredDamage(0.0f, 1.0f, 1) == 1.0f);
}

TEST_CASE("Sequence plan: a party's three raid cooldowns over the whole fight", "[botcooldownplan]")
{
    // The Hoardmonger's bellows 40 s apart, planned as the second is scheduled; Healing Tide Totem, Spirit Link Totem and Rallying Cry.
    BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000);
    shaman.Cooldowns.push_back(shaman.Cooldowns.front());
    shaman.Cooldowns.back().Spell = 98008;
    shaman.Cooldowns.back().RecoveryMs = 180000;
    BotCooldownPlan::Agent warrior = Healer(2, "Warrior", 97462, 180000);
    warrior.Healer = false;
    auto const plan = [&](uint32 leftMs, float health)
    {
        BotCooldownPlan::UpcomingWindow const next = Window(2, 16000, 900.0f);
        std::vector<BotCooldownPlan::UpcomingWindow> windows = { next };
        uint64 key = 3;
        for (BotCooldownPlan::UpcomingWindow& turn : BotCooldownPlan::ExpectedRepeats(next, 40000, leftMs, Now))
        {
            turn.Key = key++;
            windows.push_back(turn);
        }
        BotCooldownPlan::ProjectWindows(windows, health, 1000.0f, 150.0f, Now, true, 0.95f, 0.6f);
        return BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, Now, Lead);
    };
    // Five windows left: the totem back after 120 s serves two of them, so only the last one has none.
    auto const five = ByWindow(plan(190000, 1000.0f));
    REQUIRE(five.size() == 4);
    CHECK(five.count(6) == 0);
    CHECK(five.at(2).Spell == 108280);
    CHECK(five.at(5).Spell == 108280);
    // The boss dies after two more: the next window takes one now.
    auto const three = ByWindow(plan(110000, 1000.0f));
    REQUIRE(three.size() == 3);
    CHECK(three.count(2) == 1);
    // Seven windows left: the totem serves three, the two others one of the next two each, and one of them stacks on the last.
    auto const seven = plan(270000, 1000.0f);
    CHECK(seven.size() == 6);
    CHECK(std::count_if(seven.begin(), seven.end(), [](BotCooldownPlan::PlanRow const& row) { return row.Spell == 108280; }) == 3);
    CHECK(std::count_if(seven.begin(), seven.end(), [](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == 8; }) == 2);
    for (uint64 key : { 2, 3, 4, 5 })
        CHECK(std::any_of(seven.begin(), seven.end(), [&](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == key; }));
}

namespace
{
    /// The bellows without a raid cooldown or the own defensives of most members, in a pull whose bellows land at \a landMs (after the
    /// pull) and whose plan is made as the boss schedules a turn and as one lands. \a inFlight: the own defensives' plan knows the
    /// turn being cast.
    std::vector<uint32> UncoveredTurns(std::vector<uint32> const& landMs, bool inFlight)
    {
        constexpr uint32 Pull = 1000000, CastMs = 3000, FireLeadMs = 1500, SameEventMs = 5000;
        struct Raid { uint32 Spell; uint32 RecoveryMs; uint64 Holder; uint32 ReadyMs = 0; };
        std::vector<Raid> raid = { { 108280, 120000, 1 }, { 98008, 180000, 1 }, { 97462, 180000, 2 } };
        // Restoration, Arms, Feral, Outlaw: a two minute defensive each for the first two, the Feral's two, Feint every time.
        struct Own { uint32 Spell; uint32 RecoveryMs; float Share; uint32 ReadyMs = 0; };
        std::vector<std::vector<Own>> members = { { { 108271, 120000, 0.4f } }, { { 118038, 120000, 0.3f } },
            { { 61336, 180000, 0.5f }, { 22812, 60000, 0.2f } }, { { 1966, 15000, 0.4f } } };
        std::vector<uint32> land;
        for (uint32 const at : landMs)
            land.push_back(Pull + at);
        std::vector<uint32> raidAt(land.size(), 0), ownAt(land.size(), 0);
        std::map<std::size_t, uint32> rows;                 // turn -> the planned raid cooldown
        auto const fightOf = [&](std::vector<Own> const& own, uint32 now)
        {
            std::vector<BotDefensivePlan::Defensive> defensives;
            for (Own const& mine : own)
                defensives.push_back({ .Spell = mine.Spell, .ReadyInMs = mine.ReadyMs > now ? mine.ReadyMs - now : 0, .DurationMs = 8000, .RecoveryMs = mine.RecoveryMs, .AgainInMs = mine.RecoveryMs, .Share = mine.Share });
            std::vector<BotDefensivePlan::BurstWindow> turns;
            for (uint32 const at : land)
                if (at - CastMs > now || (inFlight && BotCooldownPlan::StillLanding(at - CastMs, at, {}, now, SameEventMs)))
                    turns.push_back({ at, at + 10000 });
            return BotDefensivePlan::PlanFight({}, defensives, now, 500, turns);
        };
        for (uint32 now = Pull; now < land.back() + 4000; now += 100)
        {
            bool replan = now == Pull;
            for (uint32 const at : land)
                replan |= now == (at - CastMs) / 100 * 100 || now == at / 100 * 100 + 200;
            if (replan)
            {
                std::vector<BotCooldownPlan::UpcomingWindow> windows;
                for (std::size_t turn = 1; turn < land.size(); ++turn)
                {
                    if (land[turn] - CastMs <= now && !rows.count(turn))
                        continue;       // being cast with no row: the plan cannot give it one
                    if (raidAt[turn] || land[turn] + BotCooldownPlan::ServeLateMs <= now)
                        continue;
                    BotCooldownPlan::UpcomingWindow window = Window(turn, 0, 2500.0f);
                    window.StartMs = land[turn];
                    window.EndMs = land[turn] + 10000;
                    window.Projected = 1100.0f;
                    window.Expected = windows.size() > 0;
                    for (std::vector<Own> const& own : members)
                        for (BotDefensivePlan::FightUse const& use : fightOf(own, now))
                            if (use.StartMs == land[turn])
                                for (Own const& mine : own)
                                    if (mine.Spell == use.Spell)
                                        window.Cover += mine.Share / float(members.size());
                    windows.push_back(window);
                }
                BotCooldownPlan::Agent shaman = Healer(1, "Shaman", 108280, 120000), warrior = Healer(2, "Warrior", 97462, 180000);
                shaman.Cooldowns.push_back(shaman.Cooldowns.front());
                warrior.Healer = false;
                auto const ready = [&](Raid const& of) { return of.ReadyMs > now ? of.ReadyMs - now : 0; };
                shaman.Cooldowns[0].ReadyInMs = ready(raid[0]);
                shaman.Cooldowns[1].Spell = 98008;
                shaman.Cooldowns[1].RecoveryMs = 180000;
                shaman.Cooldowns[1].ReadyInMs = ready(raid[1]);
                warrior.Cooldowns[0].ReadyInMs = ready(raid[2]);
                rows.clear();
                for (BotCooldownPlan::PlanRow const& row : BotCooldownPlan::PlanSequence(windows, { shaman, warrior }, now, Lead))
                    rows.emplace(std::size_t(row.WindowKey), row.Spell);
            }
            for (std::size_t turn = 0; turn < land.size(); ++turn)
            {
                if (now + FireLeadMs >= land[turn] && now < land[turn] && !ownAt[turn])
                {
                    ownAt[turn] = 1;
                    uint32 used = 0;
                    for (std::vector<Own>& own : members)
                        for (BotDefensivePlan::FightUse const& use : fightOf(own, now - 100))
                            if (use.StartMs == land[turn])
                                for (Own& mine : own)
                                    if (mine.Spell == use.Spell && mine.ReadyMs <= now)
                                    {
                                        mine.ReadyMs = now + mine.RecoveryMs;
                                        ++used;
                                    }
                    ownAt[turn] = used * 2 > members.size() ? 2 : 1;
                }
                if (auto const row = rows.find(turn); row != rows.end() && !raidAt[turn] && now + Lead >= land[turn]
                    && now < land[turn] + BotCooldownPlan::ServeLateMs)
                    for (Raid& of : raid)
                        if (of.Spell == row->second && of.ReadyMs <= now)
                        {
                            raidAt[turn] = of.Spell;
                            of.ReadyMs = now + of.RecoveryMs;
                        }
            }
        }
        std::vector<uint32> none;
        for (std::size_t turn = 1; turn < land.size(); ++turn)
            if (!raidAt[turn] && ownAt[turn] != 2)
                none.push_back(uint32(turn) + 1);
        return none;
    }
}

TEST_CASE("Replay: every bellow after the first has a raid cooldown or the members' own defensives", "[botcooldownplan]")
{
    std::vector<uint32> const recorded[] = {
        { 9000, 49100, 89200, 129300, 169400, 209500, 249600 },
        { 9000, 51400, 91500, 131600, 171700, 211800, 252100 },
        { 9000, 49100, 92500, 132600, 175900, 216000, 256100 },
        { 9000, 52900, 93000, 133100, 173200, 213400, 253500 } };
    for (std::vector<uint32> const& pull : recorded)
    {
        CHECK(UncoveredTurns(pull, true) == std::vector<uint32>{});
        CHECK(UncoveredTurns(pull, false) != std::vector<uint32>{});
    }
}

namespace
{
    /// Which raid cooldown each window of a Nalorakk pull gets: the plan is made at the pull and as each cast begins, over the casts
    /// of the next cycle and, with \a every, over the later turns until the boss dies \a killMs after the pull.
    struct NalorakkPull
    {
        uint32 KillMs = 0;
        bool Mauls = false;         // Echoing Maul has a `raid_cooldown` line
        bool Struck = true;         // a Maul counts on three of the five members, else on all
        bool Every = false;         // the script declares its cycle
        float Maul = 670000.0f;     // one hit on a marked member
        float Onslaught = 750000.0f;
        float MeanMax = 1245000.0f;
        float HealPerSec = 75000.0f;
        uint32 AuraMasteryMs = 0;   // each cooldown is ready so long after the pull
        uint32 RallyingCryMs = 0;
    };

    /// The window's landing after the pull, in seconds -> the cooldowns cast for it.
    std::map<uint32, std::vector<uint32>> DealNalorakk(NalorakkPull const& pull)
    {
        constexpr uint32 Pull = 1000000, Cycle = 65000, AuraMastery = 31821, RallyingCry = 97462;
        struct Cast { uint32 DueMs; uint32 StartMs; uint32 EndMs; bool Maul; };
        std::vector<Cast> casts;
        for (uint32 cycle = 0; cycle < 6; ++cycle)
            for (Cast const& cast : { Cast{ 5000, 9000, 10000, true }, Cast{ 13000, 20000, 24000, false }, Cast{ 30000, 34000, 35000, true }, Cast{ 38000, 45000, 49000, false } })
                if (!cast.Maul || pull.Mauls)
                    casts.push_back({ Pull + cycle * Cycle + cast.DueMs, Pull + cycle * Cycle + cast.StartMs, Pull + cycle * Cycle + cast.EndMs, cast.Maul });
        std::map<uint32, uint32> readyMs = { { AuraMastery, Pull + pull.AuraMasteryMs }, { RallyingCry, Pull + pull.RallyingCryMs } };
        std::map<uint32, std::vector<uint32>> dealt;
        std::vector<BotCooldownPlan::PlanRow> rows;
        uint32 const firstMs = casts.front().StartMs;
        for (uint32 now = Pull + 100; now < Pull + pull.KillMs; now += 100)
        {
            if (now == Pull + 100 || std::any_of(casts.begin(), casts.end(), [&](Cast const& cast) { return cast.DueMs + 100 == now; }))
            {
                // The boss loses its health evenly; its death is projected once 15 s are watched.
                uint32 const leftMs = now < Pull + 15000 ? 3 * Cycle : Pull + pull.KillMs - now;
                std::vector<BotCooldownPlan::UpcomingWindow> windows;
                for (Cast const& cast : casts)
                {
                    bool const pending = cast.DueMs > now && cast.DueMs <= now + Cycle;
                    bool const running = cast.DueMs <= now && cast.StartMs > now && (cast.StartMs >= now + Lead
                        || std::any_of(rows.begin(), rows.end(), [&](BotCooldownPlan::PlanRow const& row) { return row.WindowKey == cast.StartMs; }));
                    if (dealt.count((cast.StartMs - Pull) / 1000) || (!pending && !running && (!pull.Every || cast.DueMs <= now + Cycle)))
                        continue;
                    BotCooldownPlan::UpcomingWindow window;
                    window.Key = cast.StartMs;
                    window.Party = Raid;
                    window.Caster = Guid(500);
                    window.StartMs = cast.StartMs;
                    window.EndMs = cast.EndMs;
                    window.Weight = cast.Maul ? pull.Maul : pull.Onslaught;
                    window.Struck = cast.Maul && pull.Struck ? 0.6f : 1.0f;
                    window.DamageMs = cast.Maul ? 0 : 2000;
                    window.Expected = !pending && !running;
                    window.PastEnd = window.Expected && cast.EndMs > now + leftMs;
                    if (window.PastEnd && BotCooldownPlan::TurnChance(cast.EndMs - now, leftMs) <= 0.0f)
                        continue;
                    windows.push_back(window);
                }
                bool const met = firstMs <= now || std::none_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& window) { return window.StartMs == firstMs; });
                BotCooldownPlan::OwnGuard guard;
                guard.Cover = 0.2f;
                guard.HealPerSec = 0.1f * pull.MeanMax;
                BotCooldownPlan::ProjectWindows(windows, now < Pull + 9000 ? 0.92f * pull.MeanMax : 0.8f * pull.MeanMax, pull.MeanMax, pull.HealPerSec, now, met, 0.95f, 0.6f, guard);
                auto const ready = [&](uint32 spell) { return readyMs[spell] > now ? readyMs[spell] - now : 0; };
                BotCooldownPlan::Agent paladin = Healer(1, "Paladin", AuraMastery, 180000, ready(AuraMastery));
                BotCooldownPlan::Agent warrior = Healer(2, "Warrior", RallyingCry, 180000, ready(RallyingCry));
                warrior.Healer = false;
                warrior.Cooldowns.front().EffectMs = 10000;
                rows = BotCooldownPlan::PlanSequence(windows, { paladin, warrior }, now, Lead);
            }
            for (BotCooldownPlan::PlanRow const& row : rows)
                if (row.StartMs <= now + Lead && BotCooldownPlan::After(BotCooldownPlan::ServedUntil(row.StartMs, row.EndMs), now) && readyMs[row.Spell] <= now)
                {
                    dealt[(row.StartMs - Pull) / 1000].push_back(row.Spell);
                    readyMs[row.Spell] = now + 180000;
                }
        }
        return dealt;
    }

    uint32 MaulsServed(std::map<uint32, std::vector<uint32>> const& dealt)
    {
        return uint32(std::count_if(dealt.begin(), dealt.end(), [](auto const& window) { return window.first % 65 == 9 || window.first % 65 == 34; }));
    }
}

TEST_CASE("Replay: Nalorakk's Echoing Mauls and Overwhelming Onslaughts share a party's raid cooldowns by projected danger", "[botcooldownplan]")
{
    for (uint32 const killMs : { 175000u, 190700u, 174900u, 243000u, 300000u })
        for (float const key : { 1.0f, 1.46f })
        {
            NalorakkPull pull{ .KillMs = killMs, .Mauls = true, .Every = true };
            pull.Maul *= key;
            pull.Onslaught *= key;
            auto const dealt = DealNalorakk(pull);
            CAPTURE(killMs, key);
            // The first Onslaught meets a party a Maul has just struck. Every cooldown falls on an Onslaught.
            CHECK(dealt.count(20) == 1);
            CHECK(MaulsServed(dealt) == 0);
            CHECK(dealt.size() >= 2);
        }
}

TEST_CASE("Replay: Nalorakk's first Onslaught gets the one raid cooldown that is ready", "[botcooldownplan]")
{
    constexpr uint32 AuraMastery = 31821, RallyingCry = 97462;
    for (uint32 const killMs : { 175000u, 243000u, 300000u })
        for (float const key : { 1.0f, 1.46f })
            for (uint32 const backMs : { 30000u, 60000u, 120000u, 170000u })
            {
                NalorakkPull pull{ .KillMs = killMs, .Mauls = true, .Every = true };
                pull.Maul *= key;
                pull.Onslaught *= key;
                CAPTURE(killMs, key, backMs);
                // Spent on the way to the boss, the other one takes it: neither a Maul nor the next Onslaught.
                pull.RallyingCryMs = backMs;
                auto const aura = DealNalorakk(pull);
                REQUIRE(aura.count(20) == 1);
                CHECK(aura.at(20) == std::vector<uint32>{ AuraMastery });
                pull.RallyingCryMs = 0;
                pull.AuraMasteryMs = backMs;
                auto const cry = DealNalorakk(pull);
                REQUIRE(cry.count(20) == 1);
                CHECK(cry.at(20) == std::vector<uint32>{ RallyingCry });
                // Both spent: the first Onslaught is left to the members' own defensives, the barrier and the healer; back in time for
                // another cycle, both meet a later window.
                pull.RallyingCryMs = backMs;
                auto const none = DealNalorakk(pull);
                CHECK(none.count(20) == 0);
                if (backMs <= 60000)
                    CHECK(none.size() >= 2);
            }
}

TEST_CASE("Raid damage windows within a tenth of each other, counted from the worst, take the earliest", "[botcooldownplan]")
{
    // One cooldown for three windows: 795,000 and 871,000 of damage, met by a party projected at 1,212,000 to 1,216,000.
    constexpr float Hit = 795000.0f;
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 11000, Hit), Window(2, 36000, Hit), Window(3, 76000, Hit) };
    windows[2].Expected = true;
    windows[2].Projected = Hit + 900000.0f;
    BotCooldownPlan::Agent const paladin = Healer(1, "Paladin", Tranquility, 180000);
    // What the worse window leaves moves over every border of a tenth of the fullest health; the pair stays 60,000 apart.
    for (float left = 100000.0f; left < 500000.0f; left += 10000.0f)
    {
        CAPTURE(left);
        windows[0].Projected = Hit + left + 60000.0f;
        windows[1].Projected = Hit + left;
        std::map<uint64, BotCooldownPlan::PlanRow> const rows = ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead));
        CHECK(rows.count(1) == 1);
        CHECK(rows.count(2) == 0);
    }
    // One clearly worse still goes first.
    windows[0].Projected = Hit + 500000.0f;
    windows[1].Projected = Hit + 200000.0f;
    CHECK(ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead)).count(2) == 1);
}

TEST_CASE("Among raid damage windows as dangerous as each other a hit on every member goes before one on a part of them", "[botcooldownplan]")
{
    // An Onslaught, a Maul on three of five and the next Onslaught, as a party with one cooldown ready met them.
    std::vector<BotCooldownPlan::UpcomingWindow> windows = { Window(1, 15000, 795000.0f), Window(2, 29000, 871000.0f), Window(3, 40000, 795000.0f), Window(4, 80000, 795000.0f) };
    windows[0].Projected = 1216000.0f;
    windows[1].Projected = 1216000.0f;
    windows[1].Struck = 0.6f;
    windows[2].Projected = 1212000.0f;
    windows[3].Projected = 1245000.0f;
    windows[3].Expected = true;
    BotCooldownPlan::Agent const paladin = Healer(1, "Paladin", Tranquility, 180000);
    auto const served = [&](std::vector<BotCooldownPlan::UpcomingWindow> const& ahead)
    {
        std::map<uint64, BotCooldownPlan::PlanRow> const rows = ByWindow(BotCooldownPlan::PlanSequence(ahead, { paladin }, Now, Lead));
        CHECK(rows.size() == 1);
        return rows.empty() ? uint64(0) : rows.begin()->first;
    };
    CHECK(served(windows) == 1);
    // Of the two hits on every member the earlier goes first, a tenth of it taken by the members' own defensives too.
    windows[0].Cover = 0.1f;
    CHECK(served({ windows[0], windows[2], windows[3] }) == 1);
    // Clearly deadlier, the hit on three goes first.
    windows[1].Weight = 1150000.0f;
    CHECK(ByWindow(BotCooldownPlan::PlanSequence(windows, { paladin }, Now, Lead)).count(2) == 1);
}
