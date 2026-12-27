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
