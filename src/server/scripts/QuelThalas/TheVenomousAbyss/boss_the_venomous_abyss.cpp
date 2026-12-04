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
#include "InstanceScript.h"
#include "Log.h"
#include "Loot.h"
#include "Map.h"
#include "Player.h"
#include "StringFormat.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "the_venomous_abyss.h"

// A melee-only boss of The Venomous Abyss. Every boss creature of the raid runs this AI; its encounter is the
// VenomousAbyssBosses row of its entry. An encounter with several creatures engages them together and is DONE when
// every one of them is dead.
struct boss_the_venomous_abyss : public BossAI
{
    boss_the_venomous_abyss(Creature* creature) : BossAI(creature, GetBossId(creature->GetEntry())) { }

    static uint32 GetBossId(uint32 entry)
    {
        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
            if (boss.Entry == entry)
                return boss.BossId;
        return DATA_NEKZALI;
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != GetBossId(me->GetEntry()) || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive() && !partner->IsInCombat())
                DoZoneInCombat(partner);
        }
    }

    // The corpse loot each player of the map holds for this creature (generated before JustDied runs).
    void LogCorpseLoot() const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player const* player = ref.GetSource();
            Loot const* loot = me->GetLootForPlayer(player);
            if (!loot || loot->items.empty())
                continue;

            std::string items;
            for (LootItem const& item : loot->items)
                items += Trinity::StringFormat("{} ", item.itemid);
            TC_LOG_INFO("scripts.venomous_abyss", "The Venomous Abyss: {} ({}) corpse loot for {}: {}", me->GetName(), me->GetEntry(), player->GetName(), items);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        LogCorpseLoot();
        events.Reset();
        summons.DespawnAll();
        scheduler.CancelAll();

        for (VenomousAbyssBoss const& boss : VenomousAbyssBosses)
        {
            if (boss.BossId != GetBossId(me->GetEntry()) || boss.Entry == me->GetEntry())
                continue;

            Creature* partner = instance->GetCreature(boss.Slot);
            if (partner && partner->IsAlive())
                return;
        }

        instance->SetBossState(GetBossId(me->GetEntry()), DONE);
    }
};

void AddSC_boss_the_venomous_abyss()
{
    RegisterTheVenomousAbyssCreatureAI(boss_the_venomous_abyss);
}
