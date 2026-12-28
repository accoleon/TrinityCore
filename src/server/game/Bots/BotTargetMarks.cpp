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

#include "BotTargetMarks.h"
#include "Player.h"
#include "SpellAuras.h"

uint32 BotTargetMarks::On(Player const* bot, Unit const* unit)
{
    uint32 marks = 0;
    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    for (Mark const& mark : MARKS)
        if (mark.Spec == spec)
            if (Aura const* const aura = unit->GetAura(mark.Aura, bot->GetGUID()); aura && (aura->IsPermanent() || aura->GetDuration() > LEFT_MS))
                marks += mark.Worth;
    return marks;
}
