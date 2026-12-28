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

#ifndef TRINITYCORE_BOT_AMBIENT_HEAL_H
#define TRINITYCORE_BOT_AMBIENT_HEAL_H

#include "Define.h"
#include "ObjectGuid.h"

class HealInfo;

/// The healing a player receives without a cast paid for it: totems, rains, procs and leech. The blow orders count
/// it to go on, so that a healer spends no cast on a loss it makes good.
namespace BotAmbientHeal
{
    /// Notes a direct heal that landed. One whose spell has a cost is a choice of its caster and is left out, a periodic tick is not passed here.
    void Note(HealInfo const& healInfo);
    /// What \a player received a second over the last seconds from the spells that kept landing on it, overhealing left out. A heal that came once or
    /// twice (a potion, a proc of a paid heal) is not taken to come again.
    float PerSec(ObjectGuid player);
}

#endif
