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

#ifndef TRINITYCORE_BOT_GATE_PART_H
#define TRINITYCORE_BOT_GATE_PART_H

#include "Define.h"

/// The part of a gate's credit a phase counts.
namespace BotGateRules
{
    /// What a use does for its gate (`bot_dungeon_gate_stage`): it gathers one of what a world state counts, or spends one of
    /// them; `Any` has no row, and only the puller's spawn is used.
    enum class Part : uint8 { Any, Gathers, Spends };
}

#endif
