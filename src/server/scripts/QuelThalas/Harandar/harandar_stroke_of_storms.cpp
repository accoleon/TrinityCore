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

#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include "Unit.h"

namespace Scripts::QuelThalas::Harandar::StrokeOfStorms
{
// 240641 - Your Body
// The Vision Walk spells leave it where the player's spirit goes; it is gone once the spirit is back. Neither the spell
// nor its summon properties end it.
struct npc_harandar_your_body : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void UpdateAI(uint32 diff) override
    {
        _untilCheck -= Milliseconds(diff);
        if (_untilCheck > 0s)
            return;
        _untilCheck = 1s;

        TempSummon const* summon = me->ToTempSummon();
        if (!summon)
            return;

        Unit const* owner = summon->GetSummonerUnit();
        if (!owner || !owner->HasAura(*me->m_unitData->CreatedBySpell))
            me->DespawnOrUnsummon();
    }

private:
    Milliseconds _untilCheck = 1s;
};
}

void AddSC_harandar_stroke_of_storms()
{
    using namespace Scripts::QuelThalas::Harandar::StrokeOfStorms;

    RegisterCreatureAI(npc_harandar_your_body);
}
