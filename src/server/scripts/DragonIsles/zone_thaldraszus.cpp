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

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"

// 383248, 386055 - [DNT] Summon Bronze Crystal Chunks
// The kill credit effect counts one; its base value is the temporal energy the chunk holds.
class spell_thaldraszus_temporal_crystal_chunk : public SpellScript
{
    void HandleCredit(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        for (int32 i = 1; i < GetEffectValue(); ++i)
            player->KilledMonsterCredit(GetEffectInfo().MiscValue);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_thaldraszus_temporal_crystal_chunk::HandleCredit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
    }
};

void AddSC_zone_thaldraszus()
{
    RegisterSpellScript(spell_thaldraszus_temporal_crystal_chunk);
}
