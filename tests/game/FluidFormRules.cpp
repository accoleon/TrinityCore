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

#include "FluidFormRules.h"
#include "SpellAuraDefines.h"

TEST_CASE("Fluid Form 449193 changes the form only for a spell the present one does not allow", "[Spells][FluidForm]")
{
    // SpellShapeshift.db2: Shred 5221 and Rake 1822 Cat Form, Mangle 33917 Bear Form, Skull Bash 106839 both.
    constexpr uint64 Shred = 1, Mangle = 16, SkullBash = 17;

    CHECK(FluidFormRules::AllowsForm(SkullBash, FORM_BEAR_FORM));
    CHECK(FluidFormRules::AllowsForm(SkullBash, FORM_CAT_FORM));
    CHECK_FALSE(FluidFormRules::AllowsForm(SkullBash, FORM_MOONKIN_FORM));
    CHECK_FALSE(FluidFormRules::AllowsForm(SkullBash, FORM_NONE));

    CHECK(FluidFormRules::AllowsForm(Shred, FORM_CAT_FORM));
    CHECK_FALSE(FluidFormRules::AllowsForm(Shred, FORM_BEAR_FORM));
    CHECK(FluidFormRules::AllowsForm(Mangle, FORM_BEAR_FORM));
    CHECK_FALSE(FluidFormRules::AllowsForm(Mangle, FORM_CAT_FORM));
}
