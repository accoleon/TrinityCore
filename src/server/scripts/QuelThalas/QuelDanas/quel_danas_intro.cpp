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
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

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
    static constexpr uint32 SummonSunwellDragonhawkVehicle = 1224705; // summons 240226 and puts an aura-4 dummy on the caster
}

// 240226 - Empowered Dragonhawk: the player-controlled vehicle summoned by spell 1224705. It flies (Vehicle row 8831 has
// no gravity); the creature has to carry the fly movement flag for the controlling client to move it in the air.
//
// The ride ends when the rider leaves the seat, the vehicle dies or it despawns. Its summoner (the rider) then loses the
// linked summon aura 1224696 and the 1224705 dummy: a 1224696 left on the player makes the next Empowered Dragonhawk
// click a refresh, which never runs the real apply (AuraEffect::HandleLinkedSummon), so nothing is summoned or seated.
// The seat has VEHICLE_SEAT_FLAG_CAN_CONTROL, so the rider charms the vehicle. The default OnCharmed schedules an AI
// change and Unit::UpdateCharmAI makes PossessedAI the creature's AI for the whole ride, so Unit::Kill (JustDied),
// Vehicle::RemovePassenger (PassengerBoarded) and Unit::RemoveFromWorld (OnDespawn) never reached this script. Like
// VehicleAI, this AI keeps itself while charmed. The vehicle's death alone does not unseat the rider: Ride Vehicle 173426
// carries SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD, so Unit::RemoveAllAurasOnDeath keeps the control aura; removing 1224696 on
// JustDied unsummons the vehicle (AuraEffect::HandleLinkedSummon), whose removal unseats the rider.
struct npc_quel_danas_empowered_dragonhawk : public ScriptedAI
{
    npc_quel_danas_empowered_dragonhawk(Creature* creature) : ScriptedAI(creature), _rideEnded(false) { }

    void JustAppeared() override
    {
        _rideEnded = false;
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeedRate(MOVE_FLIGHT, 2.5f);
        me->SetSpeedRate(MOVE_RUN, 2.5f);
    }

    // keep this AI while the rider controls the vehicle (no PossessedAI): the ride-end hooks below must reach it
    void OnCharmed(bool /*isNew*/) override { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            return;

        EndRide("passenger left the seat", passenger);
    }

    void JustDied(Unit* /*killer*/) override
    {
        EndRide("died");
    }

    void OnDespawn() override
    {
        EndRide("despawn");
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    void EndRide(char const* reason, Unit* passenger = nullptr)
    {
        bool const first = !_rideEnded;
        _rideEnded = true;

        Unit* summoner = nullptr;
        if (TempSummon* summon = me->ToTempSummon())
            summoner = summon->GetSummonerUnit();

        TC_LOG_DEBUG("scripts.quel_danas", "Empowered Dragonhawk {}: ride end ({}), summoner {}, first {}, summoner has 1224696 {} / 1224705 {}",
            me->GetGUID().ToString(), reason, summoner ? summoner->GetGUID().ToString() : "none", first,
            summoner && summoner->HasAura(Spells::SummonSunwellDragonhawk), summoner && summoner->HasAura(Spells::SummonSunwellDragonhawkVehicle));

        // a second hook of the same ride (the despawn after the death, say) must not strip a ride started since
        if (!first)
            return;

        // From Unit::RemoveFromWorld (OnDespawn, or a passenger unseated by the vehicle's removal) the creature is still
        // in the grid: removing 1224696 there would make AuraEffect::HandleLinkedSummon unsummon it a second time, so
        // the units drop the auras on their own next update.
        bool const deferred = me->IsDuringRemoveFromWorld();
        for (Unit* rider : { summoner, passenger != summoner ? passenger : nullptr })
        {
            if (!rider)
                continue;

            if (deferred)
            {
                rider->m_Events.AddEventAtOffset([rider]()
                {
                    rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
                    rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawkVehicle);
                }, 0ms);
            }
            else
            {
                rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
                rider->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawkVehicle);
            }
        }

        if (me->IsInWorld() && !deferred)
            me->DespawnOrUnsummon(100ms);
    }

    bool _rideEnded;
};

// A character that logs in outside the vehicle does not keep a stale ride aura.
class player_quel_danas_dragonhawk_cleanup : public PlayerScript
{
public:
    player_quel_danas_dragonhawk_cleanup() : PlayerScript("player_quel_danas_dragonhawk_cleanup") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player->GetVehicle())
        {
            player->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawk);
            player->RemoveAurasDueToSpell(Spells::SummonSunwellDragonhawkVehicle);
        }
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
