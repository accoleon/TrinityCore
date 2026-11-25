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

#ifndef DEF_DEN_OF_NALORAKK_H_
#define DEF_DEN_OF_NALORAKK_H_

#include "CreatureAIImpl.h"

#define DNScriptName "instance_den_of_nalorakk"
#define DataHeader "DenOfNalorakk"

uint32 const EncounterCount = 3;

enum DenOfNalorakkDataTypes
{
    // Encounters
    DATA_THE_HOARDMONGER     = 0,
    DATA_SENTINEL_OF_WINTER  = 1,
    DATA_NALORAKK            = 2
};

enum DenOfNalorakkCreatureIds
{
    // Bosses
    BOSS_THE_HOARDMONGER     = 241812,
    BOSS_SENTINEL_OF_WINTER  = 244100,
    BOSS_NALORAKK            = 246404
};

enum DenOfNalorakkGameObjectIds
{
    GO_VINE_DOOR             = 581781
};

template <class AI, class T>
inline AI* GetDenOfNalorakkAI(T* obj)
{
    return GetInstanceAI<AI>(obj, DNScriptName);
}

#define RegisterDenOfNalorakkCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetDenOfNalorakkAI)

#endif
