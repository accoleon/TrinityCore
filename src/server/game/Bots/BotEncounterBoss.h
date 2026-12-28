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

#ifndef TRINITYCORE_BOT_ENCOUNTER_BOSS_H
#define TRINITYCORE_BOT_ENCOUNTER_BOSS_H

class Creature;

namespace BotDungeonDetail
{
    /// \a creature is an encounter boss of its instance: its boss AI is mapped to a dungeon encounter, or it is the creature the
    /// instance script's object data holds for one of its boss ids (Shadowfang Keep's Baron Silverlaine 3887 has no script:
    /// `creatureData` maps it to BOSS_BARON_SILVERLAINE). The bots' one test of a dungeon boss: `Creature::IsDungeonBoss` reads
    /// a template flag nothing sets, and `Creature::isWorldBoss` is false for a dungeon's bosses.
    bool IsEncounterBoss(Creature const* creature);
    /// An instance script's object data changed (`InstanceScript::AddObject`).
    void NoteInstanceObjectsChanged();
}

#endif // TRINITYCORE_BOT_ENCOUNTER_BOSS_H
