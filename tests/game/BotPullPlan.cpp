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
#include <algorithm>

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
    // Bloodlust at the pull by the shaman.
    REQUIRE(Of(plan, EntryKind::Lust).size() == 1);
    REQUIRE(Of(plan, EntryKind::Lust)[0]->Bot == Guid(7));
    REQUIRE(Of(plan, EntryKind::Lust)[0]->AtMs == 0);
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
