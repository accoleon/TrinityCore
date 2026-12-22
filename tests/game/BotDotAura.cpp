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
#include "BotDotAura.h"
#include <map>

namespace
{
    // Client data shapes (SpellEffect): Flame Shock 470411 is one TRIGGER_SPELL effect to 188389; Rake 1822 is
    // SCHOOL_DAMAGE, ENERGIZE, TRIGGER_SPELL 155722; Thrash 106830 is SCHOOL_DAMAGE and ENERGIZE, its bleed 405233
    // cast by spell_dru_thrash; Shadow Word: Pain 589 applies its own periodic aura; Mortal Strike 12294 none.
    std::map<uint32, BotDotAura::SpellShape> const Shapes =
    {
        { 470411, { true, false, { 188389 } } },
        { 188389, { true, true, {} } },
        { 1822,   { true, false, { 155722 } } },
        { 155722, { true, true, {} } },
        { 106830, { true, false, {} } },
        { 405233, { true, true, {} } },
        { 589,    { true, true, {} } },
        { 12294,  { true, false, {} } },
        { 900001, { true, false, { 900002 } } },   // a trigger chain of two
        { 900002, { true, false, { 900003, 900001 } } },
        { 900003, { true, true, {} } },
        { 900010, { true, false, { 900011 } } },   // a loop with no periodic aura
        { 900011, { true, false, { 900010 } } },
    };

    BotDotAura::SpellShape ShapeOf(uint32 id)
    {
        auto const it = Shapes.find(id);
        return it != Shapes.end() ? it->second : BotDotAura::SpellShape{};
    }
}

TEST_CASE("Dot aura: a cast that applies its own periodic aura answers itself", "[botdotaura]")
{
    REQUIRE(BotDotAura::Resolve(589, ShapeOf, 0) == 589);
    REQUIRE(BotDotAura::Resolve(188389, ShapeOf, 0) == 188389);
}

TEST_CASE("Dot aura: a trigger effect leads to the periodic aura", "[botdotaura]")
{
    REQUIRE(BotDotAura::Resolve(470411, ShapeOf, 0) == 188389);
    REQUIRE(BotDotAura::Resolve(1822, ShapeOf, 0) == 155722);
    REQUIRE(BotDotAura::Resolve(900001, ShapeOf, 0) == 900003);
}

TEST_CASE("Dot aura: a script-applied bleed comes from the learned record only", "[botdotaura]")
{
    REQUIRE(BotDotAura::Resolve(106830, ShapeOf, 0) == 0);
    REQUIRE(BotDotAura::Resolve(106830, ShapeOf, 405233) == 405233);
    // spell data wins over a learned record
    REQUIRE(BotDotAura::Resolve(1822, ShapeOf, 999) == 155722);
}

TEST_CASE("Dot aura: no periodic aura, unknown spells and trigger loops answer 0", "[botdotaura]")
{
    REQUIRE(BotDotAura::Resolve(12294, ShapeOf, 0) == 0);
    REQUIRE(BotDotAura::Resolve(123, ShapeOf, 0) == 0);
    REQUIRE(BotDotAura::Resolve(900010, ShapeOf, 0) == 0);
}
