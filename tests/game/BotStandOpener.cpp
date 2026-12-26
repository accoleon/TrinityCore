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
#include "BotStandOpener.h"

TEST_CASE("Stand opener: the pack counts as stacked round the puller or the member's target", "[botstandopener]")
{
    using BotStandOpener::Stacked;
    CHECK(Stacked(10, 6, 0, 60.0f));
    CHECK_FALSE(Stacked(10, 5, 5, 60.0f));
    // The cluster the member strikes, away from the puller.
    CHECK(Stacked(10, 2, 7, 70.0f));
    // The two counts are not added: they may be the same creatures.
    CHECK_FALSE(Stacked(10, 4, 4, 70.0f));
    CHECK_FALSE(Stacked(10, 6, 6, 70.0f));
    CHECK(Stacked(0, 0, 0, 70.0f));
}

TEST_CASE("Stand opener: a member away from the pack holds its burst", "[botstandopener]")
{
    using BotStandOpener::OffPack;
    // An escort at one caster while fourteen stand on the tank.
    CHECK(OffPack(14, 1));
    CHECK(OffPack(14, 6));
    CHECK_FALSE(OffPack(14, 7));
    // Few creatures on the tank are no pack to come back to.
    CHECK_FALSE(OffPack(4, 1));
    CHECK_FALSE(OffPack(0, 0));
}

TEST_CASE("Stand opener: a melee member waits for a creature that runs to the puller", "[botstandopener]")
{
    using BotStandOpener::WaitsForCreature;
    CHECK(WaitsForCreature(true, true, 20.0f, 12.0f));
    CHECK_FALSE(WaitsForCreature(true, true, 12.0f, 12.0f));
    // One that stands off (a caster) is walked to, and one that attacks another member is fought where it is.
    CHECK_FALSE(WaitsForCreature(true, false, 20.0f, 12.0f));
    CHECK_FALSE(WaitsForCreature(false, true, 20.0f, 12.0f));
}

TEST_CASE("Stand opener: the healer lets a creature on it come instead of walking out to it", "[botstandopener]")
{
    using BotStandOpener::HealerLetsCome;
    CHECK(HealerLetsCome(true, true, false));
    // In its reach it is struck; one on another member and a damage dealer's own keep their rules.
    CHECK_FALSE(HealerLetsCome(true, true, true));
    CHECK_FALSE(HealerLetsCome(true, false, false));
    CHECK_FALSE(HealerLetsCome(false, true, false));
}

TEST_CASE("Stand opener: a melee member's cooldowns wait until its cleave reaches the stack", "[botstandopener]")
{
    using BotStandOpener::CleaveReaches;
    // Still on its way to the stack.
    CHECK_FALSE(CleaveReaches(true, 15.0f, false, 8.0f));
    CHECK(CleaveReaches(true, 7.0f, false, 8.0f));
    CHECK(CleaveReaches(true, 12.0f, true, 8.0f));
    CHECK(CleaveReaches(false, 30.0f, false, 8.0f));
}

TEST_CASE("Stand opener: a member at the stand goes for the kill-first creature it is ordered on", "[botstandopener]")
{
    using BotStandOpener::TakesOrder;
    CHECK(TakesOrder(true, true, true, false));
    // While the puller still draws, the member keeps what attacks the party.
    CHECK_FALSE(TakesOrder(false, true, true, false));
    // A guard or an escort has its own walk; any other creature comes to the stack.
    CHECK_FALSE(TakesOrder(true, false, true, false));
    CHECK_FALSE(TakesOrder(true, true, false, false));
    // The prison on a member is broken during the draw too.
    CHECK(TakesOrder(false, true, true, true));
    CHECK_FALSE(TakesOrder(false, false, true, true));
    // A summoner is taken before the stand too, by an order to strike it.
    CHECK(TakesOrder(false, true, false, false, true));
    CHECK_FALSE(TakesOrder(true, false, false, false, true));
}

TEST_CASE("Stand opener: a member opens on a pack creature once the tank has it", "[botstandopener]")
{
    using BotStandOpener::WaitsForTank;
    // Flagged for the fight by the puller's choice, not reached yet.
    CHECK(WaitsForTank(false, false, false, 30.0f, 0.0f));
    // Running after a tank that walked past it without a hit.
    CHECK(WaitsForTank(true, true, true, 25.0f, 0.0f));
    // The tank has struck it, or it is in the tank's reach.
    CHECK_FALSE(WaitsForTank(true, true, true, 25.0f, 2.0f));
    CHECK_FALSE(WaitsForTank(true, true, true, 6.0f, 0.0f));
    // A caster standing off, and a creature on another member, are fought where they are.
    CHECK_FALSE(WaitsForTank(true, true, false, 25.0f, 0.0f));
    CHECK_FALSE(WaitsForTank(true, false, true, 25.0f, 0.0f));
}

TEST_CASE("Stand opener: a damage dealer strikes what the puller has struck while it draws", "[botstandopener]")
{
    using BotStandOpener::StrikesWhileDrawn;
    // On the puller: only once the puller has hit it.
    CHECK_FALSE(StrikesWhileDrawn(false, true, 0.0f));
    CHECK_FALSE(StrikesWhileDrawn(false, true, 0.4f));
    CHECK(StrikesWhileDrawn(false, true, 0.5f));
    // The healer leaves it until the stand.
    CHECK_FALSE(StrikesWhileDrawn(true, true, 20.0f));
    // On another member: fought by all.
    CHECK(StrikesWhileDrawn(false, false, 0.0f));
    CHECK(StrikesWhileDrawn(true, false, 0.0f));
}

TEST_CASE("Stand opener: a heavy hitter on the tank is the tank's to strike first", "[botstandopener]")
{
    using BotStandOpener::HEAVY_WAIT_MS;
    using BotStandOpener::LeavesToTank;
    // A Territorial Matriarch that ran to the tank, whose swing kills a damage dealer.
    CHECK(LeavesToTank(true, 0.0f, 1.03f, 0));
    CHECK(LeavesToTank(true, 0.0f, 1.03f, HEAVY_WAIT_MS - 1));
    // The tank does not come to it: the party kills it all the same.
    CHECK_FALSE(LeavesToTank(true, 0.0f, 1.03f, HEAVY_WAIT_MS));
    // Struck, on a member already, or harmless.
    CHECK_FALSE(LeavesToTank(true, 0.5f, 1.03f, 0));
    CHECK_FALSE(LeavesToTank(false, 0.0f, 1.03f, 0));
    CHECK_FALSE(LeavesToTank(true, 0.0f, 0.2f, 0));
}

TEST_CASE("Stand opener: area damage waits for the pack that runs at the tank", "[botstandopener]")
{
    using namespace BotStandOpener;
    // Three creatures, a fifth of the member's health each: none is heavy, together they kill.
    CHECK_FALSE(LeavesToTank(true, 0.0f, 0.2f, 0));
    CHECK(AreaWaits(0.6f, 0));
    CHECK(AreaWaits(0.6f, ARRIVAL_WAIT_MS - 1));
    // The tank does not strike them: the wait ends.
    CHECK_FALSE(AreaWaits(0.6f, ARRIVAL_WAIT_MS));
    // One of them alone is struck at once.
    CHECK_FALSE(AreaWaits(0.2f, 0));
}

TEST_CASE("Stand opener: a hit of a worn effect does not hold a pack creature, any threat holds a boss", "[botstandopener]")
{
    using BotStandOpener::HoldsByStrike;
    CHECK_FALSE(HoldsByStrike(0.0f, 40000000, false));
    CHECK_FALSE(HoldsByStrike(105000.0f, 40000000, false));
    CHECK(HoldsByStrike(400000.0f, 40000000, false));
    CHECK(HoldsByStrike(105000.0f, 900000000, true));
    CHECK_FALSE(HoldsByStrike(0.0f, 900000000, true));
}

TEST_CASE("Stand opener: a boss whose fight has begun is left to the tank's first strike", "[botstandopener]")
{
    using BotStandOpener::TankOpens;
    using BotStandOpener::WaitsForBossStrike;
    CHECK_FALSE(BotStandOpener::BossStruck(0.0f, 1750000));
    CHECK_FALSE(BotStandOpener::BossStruck(9.0f, 1750000));
    CHECK(BotStandOpener::BossStruck(70603.0f, 1750000));
    CHECK(TankOpens(true, false, false));
    CHECK(TankOpens(false, true, true));
    CHECK_FALSE(TankOpens(false, true, false));
    CHECK_FALSE(TankOpens(false, false, true));
    CHECK(WaitsForBossStrike(false, false, 0));
    CHECK(WaitsForBossStrike(false, false, BotStandOpener::BOSS_STRIKE_WAIT_MS - 1));
    // The tank's strike landed, another tank holds it, or the tank does not come.
    CHECK_FALSE(WaitsForBossStrike(true, false, 0));
    CHECK_FALSE(WaitsForBossStrike(false, true, 0));
    CHECK_FALSE(WaitsForBossStrike(false, false, BotStandOpener::BOSS_STRIKE_WAIT_MS));
}

TEST_CASE("Stand opener: a creature on its way to another member turns on the one that strikes it", "[botstandopener]")
{
    using BotStandOpener::TurnsOnStriker;
    CHECK(TurnsOnStriker(true, false, true));
    CHECK(TurnsOnStriker(true, false, false));
    CHECK(TurnsOnStriker(false, true, false));
    // It swings at that member already, or it is on the striker itself.
    CHECK_FALSE(TurnsOnStriker(false, true, true));
    CHECK_FALSE(TurnsOnStriker(false, false, false));
}

TEST_CASE("Stand opener: the healer strikes nothing the tank has not struck", "[botstandopener]")
{
    using namespace BotStandOpener;
    CHECK(HealerLeaves(0.3f, 0));
    CHECK_FALSE(AreaWaits(0.3f, 0));
    CHECK_FALSE(HealerLeaves(0.1f, 0));
    CHECK_FALSE(HealerLeaves(0.3f, ARRIVAL_WAIT_MS));
}

TEST_CASE("Stand opener: a heal that reaches the tank waits for its first strike", "[botstandopener]")
{
    using namespace BotStandOpener;
    // Two Matriarchs and four Yearlings run at the tank, everyone is well.
    CHECK(HealWaits(1.6f, 90.0f, false, 0));
    CHECK(HealWaits(1.6f, HEAL_WAIT_PCT, false, HEAL_WAIT_MS - 1));
    // One light creature, a hurt member, one that dies, a tank that does not strike.
    CHECK_FALSE(HealWaits(0.3f, 90.0f, false, 0));
    CHECK_FALSE(HealWaits(1.6f, 59.0f, false, 0));
    CHECK_FALSE(HealWaits(1.6f, 90.0f, true, 0));
    CHECK_FALSE(HealWaits(1.6f, 90.0f, false, HEAL_WAIT_MS));
}
