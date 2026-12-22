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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "tc_catch2.h"

#include "BotLearnedDamage.h"
#include "ChallengeModeRun.h"
#include "KeystoneAffixScaling.h"

using Catch::Approx;
using namespace KeystoneAffixScaling;

namespace
{
    double Factor(uint32 level, EnemyKind kind)
    {
        return ChallengeModeRun::GetLevelMultiplier(level) * Get(kind, level >= 10, level >= 10).Damage;
    }
}

TEST_CASE("Learned damage converts between keystone levels", "[BotLearnedDamage]")
{
    double const low = Factor(2, EnemyKind::Boss);
    double const high = Factor(24, EnemyKind::Boss);
    CHECK(high / low == Approx(7.5).margin(0.1));

    double const base = 100000.0;
    BotLearnedDamage const atLow = BotLearnedDamage::FromHit(base * low, low, true);
    BotLearnedDamage const atHigh = BotLearnedDamage::FromHit(base * high, high, true);

    CHECK(atLow.At(high) == Approx(base * high));
    CHECK(atHigh.At(low) == Approx(base * low));
    CHECK(atLow.Total == Approx(atHigh.Total));

    // outside a keystone the stored amount is the hit
    BotLearnedDamage const outside = BotLearnedDamage::FromHit(base, 1.0, true);
    CHECK(outside.Total == base);
    CHECK(outside.At(1.0) == base);
}

TEST_CASE("Learned damage outside the keystone's factor stays as it was dealt", "[BotLearnedDamage]")
{
    BotLearnedDamage const share = BotLearnedDamage::FromHit(300000.0, Factor(24, EnemyKind::Other), false);
    CHECK(share.At(Factor(24, EnemyKind::Other)) == 300000.0);
    CHECK(share.At(Factor(2, EnemyKind::Other)) == 300000.0);
    CHECK(share.At(1.0) == 300000.0);
}

TEST_CASE("A learned cast keeps its scaled and its unscaled hits apart", "[BotLearnedDamage]")
{
    BotLearnedDamage cast;
    cast += BotLearnedDamage::FromHit(800.0, 8.0, true);
    cast += BotLearnedDamage::FromHit(50.0, 8.0, false);
    CHECK(cast.At(8.0) == Approx(850.0));
    CHECK(cast.At(1.0) == Approx(150.0));
    CHECK(cast.At(2.0) == Approx(250.0));
}

TEST_CASE("An average over hits of several levels is the average at one level", "[BotLearnedDamage]")
{
    BotLearnedDamage average;
    uint32 hits = 0;
    for (double factor : { 1.07, 6.98 * 1.15, 6.98 * 1.15 * 1.3, 1.0 })
        average.Average(BotLearnedDamage::FromHit(1000.0 * factor, factor, true), double(++hits));
    CHECK(average.Total == Approx(1000.0));
    CHECK(average.Scaled == Approx(1000.0));
    CHECK(average.At(5.0) == Approx(5000.0));
}

TEST_CASE("Which damage takes the keystone's factor", "[BotLearnedDamage]")
{
    CHECK(TakesDamageDone(DamageSource::SpellPoints, false, false));
    CHECK_FALSE(TakesDamageDone(DamageSource::SpellPoints, true, false));
    CHECK_FALSE(TakesDamageDone(DamageSource::SpellPoints, false, true));
    CHECK(TakesDamageDone(DamageSource::Weapon, false, false));
    CHECK(TakesDamageDone(DamageSource::Weapon, true, false));
    CHECK_FALSE(TakesDamageDone(DamageSource::Weapon, false, true));
    CHECK_FALSE(TakesDamageDone(DamageSource::Other, false, false));

    // a creature the affixes leave alone follows the level only
    CHECK(Factor(24, EnemyKind::Unaffected) == Approx(ChallengeModeRun::GetLevelMultiplier(24)));
}
