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
#include "tc_catch2.h"

#include "BotBattleResRules.h"

using namespace BotBattleResRules;

namespace
{
    Death DamageDealer()
    {
        return { .Who = Role::Damage, .Charges = 1, .NextChargeMs = 500000, .DeadMs = 3000, .Members = 5, .Living = 4, .TankLives = true };
    }
}

TEST_CASE("Battle res rules: tank and healer at once, a lost fight none", "[botbattleres]")
{
    CHECK(CallOf({ .Who = Role::Tank, .Charges = 1, .Members = 5, .Living = 4 }) == Call::Raise);
    CHECK(CallOf({ .Who = Role::Healer, .Charges = 1, .Members = 5, .Living = 4, .TankLives = true }) == Call::Raise);
    CHECK(CallOf({ .Who = Role::Tank, .Charges = 1, .Members = 5, .Living = 3 }) == Call::Raise);
    CHECK(CallOf({ .Who = Role::Tank, .Charges = 1, .Members = 5, .Living = 2 }) == Call::Lost);
    CHECK(CallOf({ .Who = Role::Healer, .Charges = 1, .Members = 5, .Living = 2, .TankLives = true }) == Call::Raise);
}

TEST_CASE("Battle res rules: a damage dealer waits, and leaves the last charge when it is soon back", "[botbattleres]")
{
    Death death = DamageDealer();
    CHECK(CallOf(death) == Call::Raise);
    death.DeadMs = 500;
    CHECK(CallOf(death) == Call::Wait);
    death.DeadMs = 3000;
    death.KeyMemberLow = true;
    CHECK(CallOf(death) == Call::Wait);
    death.Charges = 2;
    CHECK(CallOf(death) == Call::Raise);
    // the healer lies in a hazard: the last charge stays for it, a second one does not wait
    death = DamageDealer();
    death.Encounter = true;
    CHECK(CallOf(death) == Call::Raise);
    death.KeyMemberDead = true;
    CHECK(CallOf(death) == Call::Keep);
    death.Charges = 2;
    CHECK(CallOf(death) == Call::Raise);
    death = DamageDealer();
    death.RunBackSec = 20.0f;
    CHECK(CallOf(death) == Call::Keep);
    death.NextChargeMs = 60000;
    CHECK(CallOf(death) == Call::Raise);
    death.NextChargeMs = 500000;
    death.Encounter = true;
    CHECK(CallOf(death) == Call::Raise);
    death = DamageDealer();
    death.RunBackSec = 45.0f;
    CHECK(CallOf(death) == Call::Raise);
    death.FightLeftSec = 8.0f;
    CHECK(CallOf(death) == Call::Keep);
}

TEST_CASE("Battle res rules: the raiser whose spell is cast at once comes first", "[botbattleres]")
{
    CHECK(RaiserRank(Role::Tank, 0) < RaiserRank(Role::Damage, 2000));
    CHECK(RaiserRank(Role::Damage, 0) < RaiserRank(Role::Tank, 0));
    CHECK(RaiserRank(Role::Healer, 2000) < RaiserRank(Role::Tank, 2000));
}

TEST_CASE("Battle res rules: a tank with creatures on it stays in the form that refuses the spell", "[botbattleres]")
{
    CHECK(KeepsForm(Role::Tank, true, 1));
    CHECK_FALSE(KeepsForm(Role::Tank, true, 0));
    CHECK_FALSE(KeepsForm(Role::Tank, false, 5));
    CHECK_FALSE(KeepsForm(Role::Damage, true, 2));
}

TEST_CASE("Battle res rules: a cast cut short is seen, one with its request open is not", "[botbattleres]")
{
    CHECK(Interrupted(false, false, false, 800));
    CHECK_FALSE(Interrupted(false, false, false, 300));
    CHECK_FALSE(Interrupted(true, false, false, 1500));
    CHECK_FALSE(Interrupted(false, true, false, 1500));
    CHECK_FALSE(Interrupted(false, false, true, 1500));
}

TEST_CASE("Battle res rules: the raised member stands up once nobody loose fights at its corpse", "[botbattleres]")
{
    CHECK(Accepts(Role::Tank, 5, false, 0));
    CHECK(Accepts(Role::Healer, 0, false, 0));
    CHECK(Accepts(Role::Healer, 3, true, 0));
    CHECK_FALSE(Accepts(Role::Healer, 3, false, 1000));
    CHECK(Accepts(Role::Healer, 3, false, ACCEPT_WAIT_MS));
}

TEST_CASE("Battle res rules: a raised member waits while the strikes on the party outweigh its health", "[botbattleres]")
{
    CHECK_FALSE(OutlivesStrikes(20.0f, 16.0f));
    CHECK(OutlivesStrikes(60.0f, 16.0f));
    CHECK(OutlivesStrikes(20.0f, 0.0f));
    CHECK_FALSE(Accepts(Role::Damage, 0, true, 0, false));
    CHECK_FALSE(Accepts(Role::Tank, 0, false, 10000, false));
    CHECK(Accepts(Role::Damage, 0, true, STRUCK_WAIT_MS, false));
    CHECK(Accepts(Role::Damage, 0, true, 0, true));
}

TEST_CASE("Battle res rules: a raised member of any role stays down under an announced strike, and a while on harmful ground", "[botbattleres]")
{
    for (Role const role : { Role::Tank, Role::Healer, Role::Damage })
    {
        CHECK(Accepts(role, 0, true, 0, true, Over::Nothing));
        CHECK_FALSE(Accepts(role, 0, true, 0, true, Over::Strike));
        CHECK_FALSE(Accepts(role, 0, true, ACCEPT_WAIT_MS, true, Over::Strike));
        CHECK(Accepts(role, 0, true, STRUCK_WAIT_MS, true, Over::Strike));
        CHECK_FALSE(Accepts(role, 0, true, ACCEPT_WAIT_MS - 1, true, Over::Ground));
        CHECK(Accepts(role, 0, true, ACCEPT_WAIT_MS, true, Over::Ground));
    }
}
