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

#include "CreatureMeleeRoll.h"
#include "KeystoneAffixScaling.h"

using Catch::Approx;
using namespace KeystoneAffixScaling;

TEST_CASE("Keystone affixes per kind of enemy", "[CreatureHitSizes]")
{
    SECTION("no affix")
    {
        for (EnemyKind kind : { EnemyKind::Boss, EnemyKind::BossMinion, EnemyKind::Other, EnemyKind::Unaffected })
        {
            CHECK(Get(kind, false, false).Health == 1.0);
            CHECK(Get(kind, false, false).Damage == 1.0);
        }
    }

    SECTION("Tyrannical alone")
    {
        CHECK(Get(EnemyKind::Boss, true, false).Health == 1.25);
        CHECK(Get(EnemyKind::Boss, true, false).Damage == 1.15);
        CHECK(Get(EnemyKind::BossMinion, true, false).Health == 1.0);
        CHECK(Get(EnemyKind::BossMinion, true, false).Damage == 1.15);
        CHECK(Get(EnemyKind::Other, true, false).Health == 1.0);
        CHECK(Get(EnemyKind::Other, true, false).Damage == 1.0);
        CHECK(Get(EnemyKind::Unaffected, true, false).Damage == 1.0);
    }

    SECTION("Fortified alone")
    {
        CHECK(Get(EnemyKind::Boss, false, true).Damage == 1.0);
        CHECK(Get(EnemyKind::BossMinion, false, true).Health == 1.0);
        CHECK(Get(EnemyKind::BossMinion, false, true).Damage == 1.0);
        CHECK(Get(EnemyKind::Other, false, true).Health == 1.20);
        CHECK(Get(EnemyKind::Other, false, true).Damage == 1.20);
        CHECK(Get(EnemyKind::Unaffected, false, true).Health == 1.0);
        CHECK(Get(EnemyKind::Unaffected, false, true).Damage == 1.0);
    }

    SECTION("both")
    {
        CHECK(Get(EnemyKind::Boss, true, true).Damage == 1.15);
        CHECK(Get(EnemyKind::BossMinion, true, true).Health == 1.0);
        CHECK(Get(EnemyKind::BossMinion, true, true).Damage == 1.15);
        CHECK(Get(EnemyKind::Other, true, true).Damage == 1.20);
        CHECK(Get(EnemyKind::Unaffected, true, true).Damage == 1.0);
    }
}

TEST_CASE("Creature swing roll", "[CreatureHitSizes]")
{
    auto [low, high] = CreatureMeleeRoll::GetWeaponDamage(1000.0f);

    // the average is that of a roll between 1.0 and 1.5 times the auto attack damage per second
    CHECK((low + high) / 2.0f == Approx(1250.0f));
    CHECK(low / 1250.0f == Approx(0.975f));
    CHECK(high / 1250.0f == Approx(1.025f));
}
