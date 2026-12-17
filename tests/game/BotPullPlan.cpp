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
#include "BotPullPlan.h"
#include "BotCooldownPlanner.h"
#include "BotExternalPlanner.h"
#include "BotKickPlanner.h"
#include "BotSoakPlanner.h"
#include <algorithm>
#include <set>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    using namespace BotPullPlan;

    constexpr uint32 Boss = 259927;
    constexpr uint32 Echo = 263050;
    constexpr uint32 Ignition = 1285681;
    constexpr uint32 Barrage = 1284103;
    constexpr uint32 Pyre = 1289855;
    constexpr uint32 Bolt = 9000;          // an interruptible cast

    MemberDef Member(uint64 low, Role role)
    {
        MemberDef member;
        member.Guid = Guid(low);
        member.Name = "M" + std::to_string(low);
        member.RoleOf = role;
        return member;
    }

    /// Two phases, a raid cooldown cast, a walk-out cast, a soak, an interruptible cast; two tanks, two healers (raid
    /// cooldowns and externals), two kickers, a shaman with Bloodlust.
    Input Fixture()
    {
        Input in;
        in.Party = Guid(900);
        in.Encounter = 3470;
        in.Boss = Boss;
        in.Reason = "pull";
        in.Phases = { PhaseDef{ 1, "Stage One", 0, 45000, true, { Boss } }, PhaseDef{ 2, "Intermission", 45000, 60000, false, { Echo, Boss } } };

        CastDef ignition;
        ignition.Phase = 1; ignition.Spell = Ignition; ignition.CasterEntry = Boss; ignition.PhaseMs = 3000; ignition.RaidCooldown = true;
        ignition.WindowFromMs = 0; ignition.WindowToMs = 9000; ignition.Damaging = true;
        CastDef barrage;
        barrage.Phase = 1; barrage.Spell = Barrage; barrage.CasterEntry = Boss; barrage.PhaseMs = 28000; barrage.CastMs = 6000; barrage.WalkOut = true;
        CastDef pyre;
        pyre.Phase = 2; pyre.Spell = Pyre; pyre.CasterEntry = Echo; pyre.PhaseMs = 30000; pyre.CastMs = 7500; pyre.Soak = true; pyre.Soakers = 15;
        in.Casts = { ignition, barrage, pyre };
        for (uint32 at : { 5000u, 10000u, 15000u })
        {
            CastDef bolt;
            bolt.Phase = 1; bolt.Spell = Bolt; bolt.CasterEntry = Boss; bolt.PhaseMs = at; bolt.CastMs = 2000; bolt.Interruptible = true;
            in.Casts.push_back(bolt);
        }

        in.Members = { Member(1, Role::Tank), Member(2, Role::Tank), Member(3, Role::Healer), Member(4, Role::Healer),
            Member(5, Role::Melee), Member(6, Role::Melee), Member(7, Role::Ranged) };
        in.Members[2].RaidCooldowns = { Ability{ 740, 180000, 0 } };
        in.Members[3].RaidCooldowns = { Ability{ 64843, 180000, 0 } };
        in.Members[2].Externals = { Ability{ 102342, 90000, 0 } };
        in.Members[3].Externals = { Ability{ 33206, 180000, 0 } };
        in.Members[4].KickRank = 0; in.Members[4].Kick = Ability{ 1766, 15000, 0 };
        in.Members[5].KickRank = 1; in.Members[5].Kick = Ability{ 6552, 15000, 0 };
        in.Members[6].Lust = 2825;
        return in;
    }

    std::vector<Entry const*> Of(Plan const& plan, EntryKind kind)
    {
        std::vector<Entry const*> out;
        for (Entry const& entry : plan.Entries)
            if (entry.Kind == kind)
                out.push_back(&entry);
        return out;
    }
}

TEST_CASE("Pull plan: Expand cycles the repeats to the phase's end", "[botpullplan]")
{
    REQUIRE(Expand(13000, { 48000, 32000 }, 150000) == std::vector<uint32>{ 13000, 61000, 93000, 141000 });
    REQUIRE(Expand(0, {}, 50000) == std::vector<uint32>{ 0 });
    REQUIRE(Expand(60000, { 10000 }, 50000).empty());
}

TEST_CASE("Pull plan: every cast gets its entries before the pull", "[botpullplan]")
{
    Plan const plan = Build(Fixture());
    REQUIRE(plan.Version == 1);
    REQUIRE(Of(plan, EntryKind::Cast).size() == 6);
    REQUIRE(Of(plan, EntryKind::GroupCooldown).size() == 1);
    REQUIRE(Of(plan, EntryKind::WalkOut).size() == 1);
    REQUIRE(Of(plan, EntryKind::Soak).size() == 1);
    REQUIRE(Of(plan, EntryKind::Soak)[0]->Count == 15);
    // The soak is in the Intermission: its time is the phase's projected start plus its offset.
    REQUIRE(Of(plan, EntryKind::Soak)[0]->AtMs == 75000);
    REQUIRE(Of(plan, EntryKind::Soak)[0]->PhaseMs == 30000);
    // An external window on the damaging raid cooldown cast.
    REQUIRE(Of(plan, EntryKind::External).size() == 1);
    // Stands: 7 members in each of the 2 phases; targets: 1 + 2.
    REQUIRE(Of(plan, EntryKind::Stand).size() == 14);
    REQUIRE(Of(plan, EntryKind::Target).size() == 3);
    // Bloodlust at its moment from the pull by the shaman.
    REQUIRE(Of(plan, EntryKind::Lust).size() == 1);
    REQUIRE(Of(plan, EntryKind::Lust)[0]->Bot == Guid(7));
    REQUIRE(Of(plan, EntryKind::Lust)[0]->AtMs == LustMomentMs);
    REQUIRE(Of(plan, EntryKind::Lust)[0]->EndMs == LustMomentMs + LustWindowMs);
}

TEST_CASE("Pull plan: the lust caster is a healer before a damage dealer before a tank, ready and not sated", "[botpullplan][botlust]")
{
    Input in = Fixture();
    in.Members[0].Lust = 2825;      // tank
    in.Members[4].Lust = 80353;     // melee
    in.Members[6].Lust = 32182;     // ranged
    in.Members[3].Lust = 390386;    // healer
    REQUIRE(Of(Build(in), EntryKind::Lust)[0]->Bot == Guid(4));
    // A sated healer, then a melee whose spell is not back by the moment, are passed over.
    in.Members[3].Sated = true;
    REQUIRE(Of(Build(in), EntryKind::Lust)[0]->Bot == Guid(7));
    in.Members[6].LustReadyInMs = LustMomentMs + 1;
    REQUIRE(Of(Build(in), EntryKind::Lust)[0]->Bot == Guid(5));
    in.Members[4].Alive = false;
    REQUIRE(Of(Build(in), EntryKind::Lust)[0]->Bot == Guid(1));
    in.Members[0].Sated = true;
    REQUIRE(Of(Build(in), EntryKind::Lust).empty());
}

TEST_CASE("Pull plan: a refused or dead lust member is planned again for another, inside the window", "[botpullplan][botlust]")
{
    Input in = Fixture();
    in.Members[3].Lust = 390386;
    Plan const first = Build(in);
    REQUIRE(Of(first, EntryKind::Lust)[0]->Bot == Guid(4));

    // Refused at 3.2 s (after the moment: the entry is kept as it began): another member's entry from now.
    in.Version = 2;
    in.NowMs = 3200;
    in.Phase = 1;
    in.Excluded.push_back({ Guid(4), EntryKind::Lust, 3200 + 15000 });
    Plan const second = Build(in, &first);
    std::vector<Entry const*> lust = Of(second, EntryKind::Lust);
    REQUIRE(lust.size() == 2);
    REQUIRE(lust[0]->Bot == Guid(4));
    REQUIRE(lust[1]->Bot == Guid(7));
    REQUIRE(lust[1]->AtMs == 3200);

    // A re-plan for another reason keeps the new entry.
    in.Version = 3;
    in.NowMs = 4000;
    REQUIRE(Of(Build(in, &second), EntryKind::Lust).size() == 2);

    // Past the window: no new entry.
    in.Version = 4;
    in.NowMs = LustMomentMs + LustWindowMs + 1;
    in.Excluded.push_back({ Guid(7), EntryKind::Lust, in.NowMs + 15000 });
    REQUIRE(Of(Build(in, &second), EntryKind::Lust).size() == 2);

    // A lust seen on the raid: nothing more.
    in = Fixture();
    in.LustSpent = true;
    REQUIRE(Of(Build(in), EntryKind::Lust).empty());
}

TEST_CASE("Pull plan: the kick rotation takes the ranked kickers in turn, each once its interrupt is back", "[botpullplan]")
{
    Plan const plan = Build(Fixture());
    std::vector<Entry const*> const kicks = Of(plan, EntryKind::Kick);
    REQUIRE(kicks.size() == 3);
    REQUIRE(kicks[0]->Bot == Guid(5));      // rank 0 at 5 s
    REQUIRE(kicks[1]->Bot == Guid(6));      // rank 1 at 10 s
    // At 15 s the first kicker's 15 s interrupt is ready again (5 s + 15 s = 20 s: not yet), the second's neither: none.
    REQUIRE(kicks[2]->Bot.IsEmpty());
    REQUIRE(kicks[0]->Slot == 1);
    REQUIRE(kicks[2]->Slot == 3);
}

TEST_CASE("Pull plan: raid cooldown windows go to the healers in turn", "[botpullplan]")
{
    Input in = Fixture();
    CastDef second = in.Casts[0];
    second.PhaseMs = 40000;
    in.Casts.push_back(second);
    Plan const plan = Build(in);
    std::vector<Entry const*> const windows = Of(plan, EntryKind::GroupCooldown);
    REQUIRE(windows.size() == 2);
    REQUIRE(windows[0]->Bot != windows[1]->Bot);
    REQUIRE(windows[0]->AtMs == 3000);
    REQUIRE(windows[0]->EndMs == 12000);
}

TEST_CASE("Pull plan: orders match their entries by cast and time, or are unplanned", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    OrderRef walk;
    walk.Kind = BotOrder::OrderKind::WalkOut;
    walk.Spell = Barrage;
    walk.AtMs = 29000;
    walk.Phase = 1;
    uint32 const id = Match(plan, walk);
    REQUIRE(id != 0);
    REQUIRE(std::find_if(plan.Entries.begin(), plan.Entries.end(), [id](Entry const& e) { return e.Id == id; })->Kind == EntryKind::WalkOut);

    // Too far from the planned cast.
    walk.AtMs = 90000;
    REQUIRE(Match(plan, walk) == 0);

    // A stand of the planned role in its phase; a stand of another role is unplanned.
    OrderRef stand;
    stand.Kind = BotOrder::OrderKind::Stand;
    stand.Bot = Guid(5);
    stand.Role = BotOrder::PositionRole::Melee;
    stand.Phase = 1;
    REQUIRE(Match(plan, stand) != 0);
    stand.Role = BotOrder::PositionRole::Ranged;
    REQUIRE(Match(plan, stand) == 0);

    // A group-deadly cooldown window (no driver) inside a planned window.
    OrderRef cooldown;
    cooldown.Kind = BotOrder::OrderKind::GroupCooldown;
    cooldown.AtMs = 6000;
    REQUIRE(Match(plan, cooldown) != 0);

    // A tactic order has no entry kind.
    OrderRef tactic;
    tactic.Kind = BotOrder::OrderKind::Tactic;
    REQUIRE(Match(plan, tactic) == 0);
}

TEST_CASE("Pull plan: a cast seen takes the nearest planned cast entry once", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    uint32 const first = NoteCast(plan, Bolt, Boss, 5400);
    REQUIRE(first != 0);
    uint32 const second = NoteCast(plan, Bolt, Boss, 5600);
    REQUIRE(second != 0);
    REQUIRE(second != first);
    REQUIRE(NoteCast(plan, Bolt, Echo, 15000) == 0);
}

TEST_CASE("Pull plan: a re-plan after a death keeps the past and leaves the dead member out", "[botpullplan]")
{
    Input in = Fixture();
    Plan const before = Build(in);
    in.Members[4].Alive = false;            // the first kicker dies
    in.Version = 2;
    in.Reason = "death:M5";
    in.NowMs = 7000;
    in.Phase = 1;
    Plan const after = Build(in, &before);
    REQUIRE(after.Version == 2);
    // The kick at 5 s happened: kept with its id; the later ones re-planned without the dead kicker.
    std::vector<Entry const*> const kicks = Of(after, EntryKind::Kick);
    REQUIRE(kicks.size() == 3);
    REQUIRE(kicks[0]->Id == Of(before, EntryKind::Kick)[0]->Id);
    for (std::size_t i = 1; i < kicks.size(); ++i)
        REQUIRE(kicks[i]->Bot != Guid(5));
    REQUIRE(kicks[1]->Bot == Guid(6));
    // New ids continue the sequence.
    REQUIRE(kicks[1]->Id > Of(before, EntryKind::Kick).back()->Id);
    // The dead member stands nowhere in the re-planned phases.
    for (Entry const* stand : Of(after, EntryKind::Stand))
        if (stand->Phase >= 1)
            REQUIRE(stand->Bot != Guid(5));
}

TEST_CASE("Pull plan: a refusal keeps its bot out of its kind's entries until the exclusion ends", "[botpullplan]")
{
    Input in = Fixture();
    in.Excluded.push_back({ Guid(5), EntryKind::Kick, 12000 });
    Plan const plan = Build(in);
    std::vector<Entry const*> const kicks = Of(plan, EntryKind::Kick);
    REQUIRE(kicks[0]->Bot == Guid(6));      // 5 s: the refusing kicker is left out
    REQUIRE(kicks[1]->Bot.IsEmpty());       // 10 s: the other one's interrupt is not back
    REQUIRE(kicks[2]->Bot == Guid(5));      // 15 s: the exclusion ended
}

TEST_CASE("Pull plan: the plan row's JSON names each entry", "[botpullplan]")
{
    Plan const plan = Build(Fixture());
    std::string const json = EntriesJson(plan);
    REQUIRE(json.front() == '[');
    REQUIRE(json.back() == ']');
    REQUIRE(json.find("\"kind\":\"soak\"") != std::string::npos);
    REQUIRE(json.find("\"kind\":\"lust\"") != std::string::npos);
    REQUIRE(PhasesJson(plan).find("\"name\":\"Intermission\"") != std::string::npos);
}

TEST_CASE("Pull plan: a tank's melee rim stand is its planned stand", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    OrderRef stand;
    stand.Kind = BotOrder::OrderKind::Stand;
    stand.Bot = Guid(2);
    stand.Role = BotOrder::PositionRole::Melee;
    stand.Phase = 1;
    bool same = false;
    REQUIRE(Match(plan, stand, same) != 0);
    REQUIRE(same);
}

TEST_CASE("Pull plan: an order's assignee is the entry's member around its time, of its cast", "[botpullplan]")
{
    Plan const plan = Build(Fixture());
    Entry const* const window = Of(plan, EntryKind::GroupCooldown)[0];
    REQUIRE(!window->Bot.IsEmpty());
    // Inside the window, of the window's cast or of any cast.
    REQUIRE(Assignee(plan, EntryKind::GroupCooldown, Ignition, 0, 4000) == window);
    REQUIRE(Assignee(plan, EntryKind::GroupCooldown, 0, 0, 4000) == window);
    // Another cast, or far from the window: none.
    REQUIRE(Assignee(plan, EntryKind::GroupCooldown, Barrage, 0, 4000) == nullptr);
    REQUIRE(Assignee(plan, EntryKind::GroupCooldown, Ignition, 0, 40000) == nullptr);
    // The kick of the bolt at 10 s is the second kicker's.
    Entry const* const kick = Assignee(plan, EntryKind::Kick, Bolt, Boss, 10200);
    REQUIRE(kick);
    REQUIRE(kick->Bot == Guid(6));
    // A soak with no member assigned yet has no assignee.
    REQUIRE(Assignee(plan, EntryKind::Soak, Pyre, Echo, 75000) == nullptr);
}

TEST_CASE("Pull plan: a stand pair's spot is the member's planned stand, whatever its role", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    OrderRef stand;
    stand.Kind = BotOrder::OrderKind::Stand;
    stand.Role = BotOrder::PositionRole::Pair;
    stand.Phase = 1;
    for (uint64 low : { 1, 2, 5 })
    {
        stand.Bot = Guid(low);
        bool same = false;
        REQUIRE(Match(plan, stand, same) != 0);
        REQUIRE(same);
    }
}

TEST_CASE("Pull plan: a healer standing with the melee matches its planned stand and stays a healer", "[botpullplan]")
{
    Input in = Fixture();
    in.Members[3].RaidCooldowns.clear();
    Plan plan = Build(in);
    OrderRef stand;
    stand.Kind = BotOrder::OrderKind::Stand;
    stand.Bot = in.Members[2].Guid;
    stand.Phase = 1;
    for (BotOrder::PositionRole const role : { BotOrder::PositionRole::Healer, BotOrder::PositionRole::Melee })
    {
        stand.Role = role;
        bool same = false;
        REQUIRE(Match(plan, stand, same) != 0);
        REQUIRE(same);
    }
    stand.Role = BotOrder::PositionRole::Ranged;
    bool same = false;
    REQUIRE(Match(plan, stand, same) == 0);
    // It is still the healer the group cooldown windows go to (the other healer has none).
    REQUIRE(!Of(plan, EntryKind::GroupCooldown).empty());
    for (Entry const* window : Of(plan, EntryKind::GroupCooldown))
        REQUIRE(window->Bot == in.Members[2].Guid);
}

TEST_CASE("Pull plan: group cooldown windows go to healers only", "[botpullplan]")
{
    Input in = Fixture();
    // A damage dealer with a raid cooldown, first in the members: never the window's healer.
    in.Members[4].RaidCooldowns = { Ability{ 97462, 180000, 0 } };
    std::rotate(in.Members.begin(), in.Members.begin() + 4, in.Members.begin() + 5);
    Plan const plan = Build(in);
    for (Entry const* window : Of(plan, EntryKind::GroupCooldown))
        REQUIRE((window->Bot == Guid(3) || window->Bot == Guid(4)));
}

TEST_CASE("Pull plan: the sequence plan takes the pull plan's healer when it can act, the usual choice otherwise", "[botpullplan]")
{
    ObjectGuid const raid = Guid(900);
    auto healer = [&](uint64 low, char const* name, uint32 spell, uint32 readyIn)
    {
        BotCooldownPlan::Agent agent;
        agent.Bot = Guid(low);
        agent.Name = name;
        agent.Party = raid;
        agent.Healer = true;
        BotCooldownPlan::Cooldown cooldown;
        cooldown.Spell = spell;
        cooldown.RecoveryMs = 180000;
        cooldown.ReadyInMs = readyIn;
        cooldown.EffectMs = 8000;
        cooldown.Raid = true;
        agent.Cooldowns.push_back(cooldown);
        return agent;
    };
    BotCooldownPlan::UpcomingWindow window;
    window.Key = 1;
    window.Party = raid;
    window.DriverSpell = Ignition;
    window.StartMs = 110000;
    window.EndMs = 118000;
    // Without a plan the name decides (Aria before Zed); the plan names Zed.
    std::vector<BotCooldownPlan::Agent> agents = { healer(1, "Aria", 740, 0), healer(2, "Zed", 64843, 0) };
    REQUIRE(BotCooldownPlan::PlanSequence({ window }, agents, 100000, 2000)[0].Bot == Guid(1));
    window.Planned = Guid(2);
    window.PlannedSpell = 64843;
    REQUIRE(BotCooldownPlan::PlanSequence({ window }, agents, 100000, 2000)[0].Bot == Guid(2));
    // The planned healer's cooldown is not back by the window: the usual choice.
    agents[1].Cooldowns[0].ReadyInMs = 60000;
    REQUIRE(BotCooldownPlan::PlanSequence({ window }, agents, 100000, 2000)[0].Bot == Guid(1));
    // Dead: the usual choice.
    agents[1].Cooldowns[0].ReadyInMs = 0;
    agents[1].Alive = false;
    REQUIRE(BotCooldownPlan::PlanSequence({ window }, agents, 100000, 2000)[0].Bot == Guid(1));
}

TEST_CASE("Pull plan: the kick planner asks the planned kicker before the ranked ones", "[botpullplan]")
{
    ObjectGuid const raid = Guid(900);
    ObjectGuid const caster = Guid(500);
    BotKickPlan::Snapshot snapshot;
    snapshot.NowMs = 100000;
    for (uint64 low : { 1, 2 })
    {
        BotKickPlan::Kicker kicker;
        kicker.Group = raid;
        kicker.Bot = Guid(low);
        kicker.Name = "k" + std::to_string(low);
        kicker.Rank = uint8(low - 1);
        kicker.KickSpell = 47528;
        kicker.CooldownMs = 15000;
        snapshot.Kickers.push_back(kicker);
        BotKickPlan::Reach reach;
        reach.Bot = Guid(low);
        reach.Caster = caster;
        reach.InRange = true;
        snapshot.Reaches.push_back(reach);
    }
    BotKickPlan::Need need;
    need.Group = raid;
    need.Caster = caster;
    need.CasterEntry = Boss;
    need.Spell = Bolt;
    need.CastId = Guid(7001);
    need.StartMs = 100000;
    need.EndMs = 104000;
    snapshot.Needs.push_back(need);
    snapshot.AliveCasters.push_back(caster);
    snapshot.OpenCasts.push_back(need.CastId);

    BotOrder::Board orders;
    BotKickPlan::State state;
    BotKickPlan::Lane lane(orders, state);
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, BotKickPlan::Config())[0].Bot == Guid(1));
    snapshot.Needs[0].Planned = Guid(2);
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, BotKickPlan::Config())[0].Bot == Guid(2));
    // The planned kicker's interrupt is not back before the cast's end: the rank order.
    snapshot.Kickers[1].CooldownLeftMs = 10000;
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, BotKickPlan::Config())[0].Bot == Guid(1));
}

TEST_CASE("Pull plan: the kick planner waits for a planned kicker out of reach while the cast leaves time, then the rank order", "[botpullplan]")
{
    ObjectGuid const raid = Guid(900);
    ObjectGuid const caster = Guid(500);
    BotKickPlan::Snapshot snapshot;
    snapshot.NowMs = 100000;
    for (uint64 low : { 1, 2 })
    {
        BotKickPlan::Kicker kicker;
        kicker.Group = raid;
        kicker.Bot = Guid(low);
        kicker.Name = "k" + std::to_string(low);
        kicker.Rank = uint8(low - 1);
        kicker.KickSpell = 96231;
        kicker.CooldownMs = 15000;
        snapshot.Kickers.push_back(kicker);
        BotKickPlan::Reach reach;
        reach.Bot = Guid(low);
        reach.Caster = caster;
        reach.InRange = low == 1;
        snapshot.Reaches.push_back(reach);
    }
    BotKickPlan::Need need;
    need.Group = raid;
    need.Caster = caster;
    need.CasterEntry = Boss;
    need.Spell = Bolt;
    need.CastId = Guid(7001);
    need.StartMs = 100000;
    need.EndMs = 104000;
    need.Planned = Guid(2);
    snapshot.Needs.push_back(need);
    snapshot.AliveCasters.push_back(caster);
    snapshot.OpenCasts.push_back(need.CastId);

    BotOrder::Board orders;
    BotKickPlan::State state;
    BotKickPlan::Lane lane(orders, state);
    BotKickPlan::Config const config;
    // The planned kicker is thrown out of reach as the cast begins: no order to the in-range one yet.
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, config).empty());
    // Back in reach a moment later: the order goes to it.
    snapshot.NowMs = 100800;
    snapshot.Reaches[1].InRange = true;
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, config)[0].Bot == Guid(2));
    // Still out of reach with less than the wait left before the cast's last window: the rank order.
    snapshot.Reaches[1].InRange = false;
    snapshot.NowMs = 104000 - config.MinRemainingMs - config.PlannedWaitMs;
    REQUIRE(BotKickPlan::PlanKicks(snapshot, lane, config)[0].Bot == Guid(1));
    // A planned melee kicker that can step in steps in, ahead of an in-range one.
    snapshot.NowMs = 100000;
    snapshot.Reaches[1].StepIn = true;
    snapshot.Reaches[1].TravelMs = 400;
    std::vector<BotKickPlan::Order> const stepIn = BotKickPlan::PlanKicks(snapshot, lane, config);
    REQUIRE(stepIn[0].Bot == Guid(2));
    REQUIRE(stepIn[0].Kick.StepIn);
}

TEST_CASE("Pull plan: the external planner asks the planned healer first", "[botpullplan]")
{
    ObjectGuid const raid = Guid(900);
    BotExternalPlan::Snapshot snapshot;
    snapshot.NowMs = 100000;
    snapshot.Parties = { raid };
    for (uint64 low : { 1, 2 })
    {
        BotExternalPlan::Agent agent;
        agent.Bot = Guid(low);
        agent.Name = "h" + std::to_string(low);
        agent.Party = raid;
        agent.Externals = { BotExternalPlan::External{ low == 1 ? 102342u : 33206u, 0, low == 1 ? 90000u : 180000u, true } };
        agent.InReach = { Guid(10) };
        snapshot.Agents.push_back(agent);
    }
    BotExternalPlan::Member tank;
    tank.Guid = Guid(10);
    tank.Name = "t";
    tank.Party = raid;
    tank.Tank = true;
    tank.Deadly = true;
    tank.DeadlyAny = true;
    tank.ProjectedPct = 20.0f;
    snapshot.Members.push_back(tank);

    BotOrder::Board orders;
    BotExternalPlan::State state;
    BotExternalPlan::Lane lane(orders, state);
    BotExternalPlan::Config const config;
    std::vector<BotExternalPlan::Need> needs = BotExternalPlan::FindNeeds(snapshot, lane, config);
    REQUIRE(needs.size() == 1);
    // The shorter recovery first without a plan.
    REQUIRE(BotExternalPlan::PlanExternals(snapshot, lane, config, needs)[0].Bot == Guid(1));
    needs[0].Planned = Guid(2);
    REQUIRE(BotExternalPlan::PlanExternals(snapshot, lane, config, needs)[0].Bot == Guid(2));
}

namespace
{
    /// Member 1 a tank at the circle's centre, members 2..13 damage dealers 2, 4, ... 24 yd east of it.
    std::vector<SoakMember> SoakRaid()
    {
        std::vector<SoakMember> out;
        SoakMember tank;
        tank.Guid = Guid(1);
        tank.Name = "M1";
        tank.Tank = true;
        out.push_back(tank);
        for (uint64 n = 2; n <= 13; ++n)
        {
            SoakMember member;
            member.Guid = Guid(n);
            member.Name = "M" + std::to_string(n);
            member.X = 2.0f * float(n - 1);
            out.push_back(member);
        }
        return out;
    }
}

TEST_CASE("Pull plan: a soak is assigned ahead from where the members stand, the soak planner's choice", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    uint32 const id = Of(plan, EntryKind::Soak)[0]->Id;
    SoakProjection projection;
    projection.Marked = Guid(1);
    projection.Radius = 10.0f;
    projection.RuleSoakers = 15;
    projection.LandInMs = 12000;
    REQUIRE(AssignSoak(plan, id, SoakRaid(), projection, false));
    Entry const* soak = Of(plan, EntryKind::Soak)[0];
    // 13 alive: half rounded up is 7, at least 8 hits: the marked tank and the 7 nearest soakers.
    REQUIRE(soak->Bot == Guid(1));
    REQUIRE(soak->Bots.size() == 7);
    for (uint64 n = 2; n <= 8; ++n)
        REQUIRE(Assigns(*soak, Guid(n)));
    REQUIRE(!Assigns(*soak, Guid(9)));
    REQUIRE(!soak->Assigned);
    // Again with nothing moved: unchanged; frozen once final, and no later assignment moves it.
    REQUIRE(!AssignSoak(plan, id, SoakRaid(), projection, true));
    REQUIRE(Of(plan, EntryKind::Soak)[0]->Assigned);
    std::vector<SoakMember> moved = SoakRaid();
    std::swap(moved[1].X, moved[12].X);
    REQUIRE(!AssignSoak(plan, id, moved, projection, false));
    REQUIRE(Assigns(*Of(plan, EntryKind::Soak)[0], Guid(2)));

    // A soak order to an assigned soaker is the plan's own bot.
    OrderRef order;
    order.Kind = BotOrder::OrderKind::Soak;
    order.Bot = Guid(5);
    order.Spell = Pyre;
    order.AtMs = 75500;
    bool same = false;
    REQUIRE(Match(plan, order, same) == id);
    REQUIRE(same);
    order.Bot = Guid(12);
    REQUIRE(Match(plan, order, same) == id);
    REQUIRE(!same);
}

TEST_CASE("Pull plan: the soak planner takes the assigned soakers first, another only for one out of reach", "[botpullplan]")
{
    ObjectGuid const raid = Guid(900);
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = 100000;
    snapshot.Parties = { raid };
    for (SoakMember const& m : SoakRaid())
    {
        BotSoakPlan::Member member;
        member.Guid = m.Guid;
        member.Name = m.Name;
        member.Party = raid;
        member.Tank = m.Tank;
        member.X = m.X;
        snapshot.Members.push_back(member);
    }
    BotSoakPlan::Cast cast;
    cast.Party = raid;
    cast.Caster = Guid(600);
    cast.CasterEntry = Echo;
    cast.CastId = Guid(7002);
    cast.Spell = Pyre;
    cast.Marked = Guid(1);
    cast.Radius = 10.0f;
    cast.RuleSoakers = 15;
    cast.RemainingMs = 7000;
    // The plan assigned the far ones (members 7..13) instead of the nearest.
    for (uint64 n = 7; n <= 13; ++n)
        cast.Planned.push_back(Guid(n));
    snapshot.Casts.push_back(cast);

    BotOrder::Board orders;
    BotSoakPlan::State state;
    BotSoakPlan::Lane lane(orders, state);
    std::set<ObjectGuid> soakers;
    for (BotSoakPlan::Order const& order : BotSoakPlan::PlanSoaks(snapshot, lane, BotSoakPlan::Config()))
        if (!order.Soak.Marked)
            soakers.insert(order.Bot);
    REQUIRE(soakers.size() == 7);
    for (uint64 n = 7; n <= 13; ++n)
        REQUIRE(soakers.count(Guid(n)) == 1);

    // Member 13 cannot move and stands out of the circle: the nearest other member takes its place.
    snapshot.Members[12].CanMove = false;
    soakers.clear();
    for (BotSoakPlan::Order const& order : BotSoakPlan::PlanSoaks(snapshot, lane, BotSoakPlan::Config()))
        if (!order.Soak.Marked)
            soakers.insert(order.Bot);
    REQUIRE(soakers.count(Guid(13)) == 0);
    REQUIRE(soakers.count(Guid(2)) == 1);
}

TEST_CASE("Pull plan: a walk-out entry names the cast's target as the cast begins", "[botpullplan]")
{
    Plan plan = Build(Fixture());
    REQUIRE(Of(plan, EntryKind::WalkOut)[0]->Bot.IsEmpty());
    uint32 const id = AssignWalkOut(plan, Barrage, Boss, 28300, Guid(7), "M7");
    REQUIRE(id == Of(plan, EntryKind::WalkOut)[0]->Id);
    REQUIRE(Of(plan, EntryKind::WalkOut)[0]->Assigned);
    // Named once.
    REQUIRE(AssignWalkOut(plan, Barrage, Boss, 28400, Guid(6), "M6") == 0);
    OrderRef order;
    order.Kind = BotOrder::OrderKind::WalkOut;
    order.Bot = Guid(7);
    order.Spell = Barrage;
    order.AtMs = 28400;
    bool same = false;
    REQUIRE(Match(plan, order, same) == id);
    REQUIRE(same);
}

namespace
{
    constexpr uint32 Iku = 261843;
    constexpr uint32 Nama = 261835;
    constexpr uint32 IceboundFlames = 1286922;
    constexpr uint32 ShellSpin = 1296062;

    /// The Lost Explorers as `boss_lost_explorer` declares them: Icebound Flames (interruptible, 4 s) at 0 s, 36 s, then
    /// every 24 s; Shell Spin at 18 s then every 15.5 s; one stage to 180 s. Three kickers, two healers.
    Input LostExplorers()
    {
        Input in;
        in.Party = Guid(901);
        in.Encounter = 3497;
        in.Boss = Iku;
        in.Reason = "pull";
        in.Phases = { PhaseDef{ 1, "Stage One", 0, 180000, true, {} } };
        std::vector<uint32> flamesAt = { 0 };
        for (uint32 at : Expand(36000, { 24000 }, 180000))
            flamesAt.push_back(at);
        for (uint32 at : flamesAt)
        {
            CastDef flames;
            flames.Phase = 1; flames.Spell = IceboundFlames; flames.CasterEntry = Iku; flames.PhaseMs = at; flames.CastMs = 4000;
            flames.Interruptible = true; flames.Damaging = true;
            in.Casts.push_back(flames);
        }
        for (uint32 at : Expand(18000, { 15500 }, 180000))
        {
            CastDef spin;
            spin.Phase = 1; spin.Spell = ShellSpin; spin.CasterEntry = Nama; spin.PhaseMs = at; spin.CastMs = 4000;
            in.Casts.push_back(spin);
        }
        in.Members = { Member(1, Role::Tank), Member(2, Role::Healer), Member(3, Role::Healer), Member(4, Role::Melee),
            Member(5, Role::Melee), Member(6, Role::Ranged) };
        in.Members[3].KickRank = 0; in.Members[3].Kick = Ability{ 1766, 15000, 0 };
        in.Members[4].KickRank = 1; in.Members[4].Kick = Ability{ 6552, 15000, 0 };
        in.Members[5].KickRank = 2; in.Members[5].Kick = Ability{ 2139, 24000, 0 };
        return in;
    }
}

TEST_CASE("Pull plan: The Lost Explorers - a kick rotation on Icebound Flames, each cast its own kicker", "[botpullplan]")
{
    Plan const plan = Build(LostExplorers());
    std::vector<Entry const*> const kicks = Of(plan, EntryKind::Kick);
    // 0, 36, 60, ... 180 s: 8 casts, 8 kicks, every one assigned, in turn.
    REQUIRE(kicks.size() == 8);
    for (std::size_t i = 0; i < kicks.size(); ++i)
    {
        REQUIRE(kicks[i]->Spell == IceboundFlames);
        REQUIRE(kicks[i]->CasterEntry == Iku);
        REQUIRE(kicks[i]->Slot == i + 1);
        REQUIRE(!kicks[i]->Bot.IsEmpty());
    }
    REQUIRE(kicks[0]->Bot == Guid(4));
    REQUIRE(kicks[1]->Bot == Guid(5));
    REQUIRE(kicks[2]->Bot == Guid(6));
    REQUIRE(kicks[3]->Bot == Guid(4));
    // Shell Spin is not interruptible here: no kick of it.
    for (Entry const* kick : kicks)
        REQUIRE(kick->Spell != ShellSpin);
}

TEST_CASE("Pull plan: a late cast moves the caster's later entries of it, and a re-plan keeps the move", "[botpullplan]")
{
    Plan plan = Build(LostExplorers());
    REQUIRE(NoteCast(plan, IceboundFlames, Iku, 100) != 0);
    // The second Icebound Flames comes 5 s late (an empowered explorer stood still): it still takes the 36 s entry ...
    uint32 const second = NoteCast(plan, IceboundFlames, Iku, 41000);
    REQUIRE(second != 0);
    // ... and the later ones (cast and kick) move by 5 s.
    std::vector<Entry const*> kicks = Of(plan, EntryKind::Kick);
    REQUIRE(kicks[2]->AtMs == 65000);
    REQUIRE(kicks[2]->ShiftMs == 5000);
    REQUIRE(Assignee(plan, EntryKind::Kick, IceboundFlames, Iku, 65100)->Id == kicks[2]->Id);
    // Shell Spin does not move.
    REQUIRE(Of(plan, EntryKind::Cast)[1]->Spell == ShellSpin);
    REQUIRE(Of(plan, EntryKind::Cast)[1]->AtMs == 18000);
    // A cast later than the match slack still takes its own entry, not the next one.
    REQUIRE(NoteCast(plan, IceboundFlames, Iku, 65000 + 12000) != 0);
    Entry const* third = nullptr;
    for (Entry const& entry : plan.Entries)
        if (entry.Kind == EntryKind::Cast && entry.Spell == IceboundFlames && entry.ActualMs == 77000)
            third = &entry;
    REQUIRE(third);
    REQUIRE(third->AtMs == 65000);

    // A re-plan (a death) keeps the move.
    Input in = LostExplorers();
    in.Version = 2;
    in.Reason = "death:M4";
    in.NowMs = 80000;
    in.Phase = 1;
    in.Members[3].Alive = false;
    Plan const after = Build(in, &plan);
    std::vector<Entry const*> later;
    for (Entry const& entry : after.Entries)
        if (entry.Kind == EntryKind::Kick && entry.AtMs >= 80000)
            later.push_back(&entry);
    REQUIRE(!later.empty());
    // The fourth cast (declared 84 s) is planned at 84 + 17 s, and no kick goes to the dead member.
    REQUIRE(later[0]->AtMs == 101000);
    for (Entry const* kick : later)
        REQUIRE(kick->Bot != Guid(4));
}

TEST_CASE("Pull plan: a kick goes to its planned kicker while it reaches the caster, else the best-ranked one that does", "[botpullplan]")
{
    Plan plan = Build(LostExplorers());
    Entry const* const second = Of(plan, EntryKind::Kick)[1];     // 36 s, planned for member 5
    uint32 const id = second->Id;
    REQUIRE(second->Bot == Guid(5));
    auto candidate = [](uint64 low, uint8 rank, bool inRange, uint32 readyAt = 0)
    {
        KickCandidate c;
        c.Guid = Guid(low);
        c.Name = "M" + std::to_string(low);
        c.Spell = 1766;
        c.Rank = rank;
        c.InRange = inRange;
        c.ReadyAtMs = readyAt;
        c.RecoveryMs = 15000;
        return c;
    };
    // The planned kicker reaches: kept.
    REQUIRE(!AssignKick(plan, id, { candidate(4, 0, true), candidate(5, 1, true), candidate(6, 2, true) }, false));
    REQUIRE(Of(plan, EntryKind::Kick)[1]->Bot == Guid(5));
    // It stands out of range: the best-ranked kicker in range whose interrupt is back and that holds no kick within its
    // recovery (member 4 kicks at 0 s and 84 s: free).
    REQUIRE(AssignKick(plan, id, { candidate(4, 0, true), candidate(5, 1, false), candidate(6, 2, true) }, false));
    REQUIRE(Of(plan, EntryKind::Kick)[1]->Bot == Guid(4));
    // Its interrupt is not back before the cast's last 350 ms: the next one.
    REQUIRE(AssignKick(plan, id, { candidate(4, 0, true, 39800), candidate(6, 2, true) }, true));
    REQUIRE(Of(plan, EntryKind::Kick)[1]->Bot == Guid(6));
    REQUIRE(Of(plan, EntryKind::Kick)[1]->Assigned);
    // Final: no later assignment moves it.
    REQUIRE(!AssignKick(plan, id, { candidate(4, 0, true) }, false));
    REQUIRE(Of(plan, EntryKind::Kick)[1]->Bot == Guid(6));
    // A kick order from the assigned kicker is the plan's own.
    OrderRef order;
    order.Kind = BotOrder::OrderKind::Kick;
    order.Bot = Guid(6);
    order.Spell = IceboundFlames;
    order.TargetEntry = Iku;
    order.AtMs = 36200;
    bool same = false;
    REQUIRE(Match(plan, order, same) == id);
    REQUIRE(same);
}

TEST_CASE("Pull plan: a re-plan after a raid cooldown cast began keeps the window it opens later", "[botpullplan]")
{
    Input in = Fixture();
    // The Ritual-like cast opens its phase; its raid cooldown window comes 28-40 s later.
    CastDef ritual;
    ritual.Phase = 2; ritual.Spell = 1295124; ritual.CasterEntry = Boss; ritual.PhaseMs = 0; ritual.CastMs = 1500; ritual.RaidCooldown = true;
    ritual.WindowFromMs = 28000; ritual.WindowToMs = 40000;
    in.Casts.push_back(ritual);
    in.Phases[1].StartMs = 33000;
    in.Phases[1].Seen = true;
    in.Phase = 2;
    Plan const first = Build(in);
    auto windowOf = [](Plan const& plan) -> Entry const*
    {
        for (Entry const& entry : plan.Entries)
            if (entry.Kind == EntryKind::GroupCooldown && entry.Spell == 1295124)
                return &entry;
        return nullptr;
    };
    REQUIRE(windowOf(first));
    REQUIRE(windowOf(first)->AtMs == 61000);
    // A re-plan 2 s after the cast began (a cooldown spent off the plan): the cast is past, its window is still planned once.
    in.Version = 2;
    in.Reason = "spent:M3:group_cooldown";
    in.NowMs = 35000;
    Plan const second = Build(in, &first);
    REQUIRE(windowOf(second));
    REQUIRE(windowOf(second)->AtMs == 61000);
    REQUIRE(!windowOf(second)->Bot.IsEmpty());
    std::size_t windows = 0, casts = 0;
    for (Entry const& entry : second.Entries)
        if (entry.Spell == 1295124)
        {
            windows += entry.Kind == EntryKind::GroupCooldown;
            casts += entry.Kind == EntryKind::Cast;
        }
    REQUIRE(windows == 1);
    REQUIRE(casts == 1);    // the cast entry kept from the first plan, not planned again
}
