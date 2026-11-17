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

#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

// Isle of Quel'Danas (map 2858) Midnight introduction, stage C: Luminous Wings (86806).
namespace Scripts::QuelThalas::QuelDanas
{
namespace Quests
{
    static constexpr uint32 DistressedCivilianCredit = 241823;
}

// 240226 - Empowered Dragonhawk: the player-controlled vehicle summoned by spell 1224705. It flies (Vehicle row 8918 has
// no gravity); the creature has to carry the fly movement flag for the controlling client to move it in the air.
struct npc_quel_danas_empowered_dragonhawk : public ScriptedAI
{
    npc_quel_danas_empowered_dragonhawk(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_FLIGHT, 2.5f);
        me->SetSpeedRate(MOVE_RUN, 2.5f);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 1227927 - Grappling Rope: the vehicle's Dummy spell on a Distressed civilian in range rescues it for the rider.
class spell_quel_danas_grappling_rope : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* civilian = GetHitCreature();
        Unit* caster = GetCaster();
        if (!civilian || !caster)
            return;

        Player* rider = caster->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!rider)
            return;

        rider->KilledMonsterCredit(Quests::DistressedCivilianCredit);
        rider->KilledMonsterCredit(civilian->GetEntry());
        civilian->DespawnOrUnsummon(1s, 60s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_quel_danas_grappling_rope::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_quel_danas_intro()
{
    using namespace Scripts::QuelThalas::QuelDanas;
    RegisterCreatureAI(npc_quel_danas_empowered_dragonhawk);
    RegisterSpellScript(spell_quel_danas_grappling_rope);
}
