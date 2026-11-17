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
namespace Spells
{
    static constexpr uint32 SummonSunwellDragonhawk = 1224696; // linked summon aura on the rider, summons the vehicle 240226
}

// 240226 - Empowered Dragonhawk: the player-controlled vehicle summoned by spell 1224705. It flies (Vehicle row 8831 has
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

    // The rider leaving the seat ends the ride: the linked summon aura goes (it would otherwise stay on the player and
    // make the next click on a dragonhawk a refresh that summons nothing) and the vehicle despawns.
    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            return;

        passenger->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
        me->DespawnOrUnsummon(100ms);
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// A character that logs in outside the vehicle does not keep a stale ride aura.
class player_quel_danas_dragonhawk_cleanup : public PlayerScript
{
public:
    player_quel_danas_dragonhawk_cleanup() : PlayerScript("player_quel_danas_dragonhawk_cleanup") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->GetVehicle())
            player->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
    }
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
    new player_quel_danas_dragonhawk_cleanup();
}
