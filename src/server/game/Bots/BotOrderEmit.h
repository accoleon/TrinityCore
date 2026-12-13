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

#ifndef TRINITYCORE_BOT_ORDER_EMIT_H
#define TRINITYCORE_BOT_ORDER_EMIT_H

#include "BotOrderBoard.h"

class Map;

namespace BotOrder
{
    /// One `Group.controller.order` row per state change the board recorded since the last call: the fields every kind
    /// has (`order_id`, `kind`, `bot`, `party`, `target_guid`, `target_entry`, `spell`, `spell_name`, `state`, `reason`,
    /// `attempt`, `replaces`) and the fields of the record's kind.
    void EmitChanges(Board& board, Map const* map);
}

#endif // TRINITYCORE_BOT_ORDER_EMIT_H
