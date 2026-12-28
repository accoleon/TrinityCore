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

#ifndef TRINITYCORE_BOT_END_CHEST_H
#define TRINITYCORE_BOT_END_CHEST_H

#include "Define.h"

class Group;
class Map;
class Player;

/// The chest at the end of a keystone run (`ChallengeModeRun::GetEndChest`): a bot with an item in it walks to it and takes
/// the item. The walk is bounded; what a bot has not taken by then, or has no room for, is mailed to it.
class TC_GAME_API BotEndChest
{
public:
    /// \a bot's tick. True while the walk to the chest owns its movement.
    static bool Execute(Player* bot, bool movementOverridden);
    /// Whether a member of \a group is still on its way to the chest: the party does not leave before.
    static bool PartyLoots(Group const* group, Map* map);
};

#endif // TRINITYCORE_BOT_END_CHEST_H
