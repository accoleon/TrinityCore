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

#ifndef TRINITYCORE_FLUID_FORM_RULES_H
#define TRINITYCORE_FLUID_FORM_RULES_H

#include "Define.h"

/// Fluid Form 449193 changes the druid's form for a spell only "if necessary".
namespace FluidFormRules
{
    /// Whether a spell with the shapeshift mask \a stances (SpellShapeshift.db2) is itself allowed in \a form (0: no form).
    constexpr bool AllowsForm(uint64 stances, uint32 form)
    {
        return form && (stances & (UI64LIT(1) << (form - 1))) != 0;
    }
}

#endif // TRINITYCORE_FLUID_FORM_RULES_H
