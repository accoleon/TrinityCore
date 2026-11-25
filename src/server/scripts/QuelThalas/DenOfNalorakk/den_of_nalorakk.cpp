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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "InstanceScript.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"

namespace DenOfNalorakkTraversalScripts
{
constexpr uint32 SPELL_LOOTABLE_OFFERING_VISUAL = 1279403; // [DNT] Lootable Offering Visual (template aura)
constexpr uint32 FACTION_MONSTER = 16;

// The snow pyre and Nanea's spirit (spawn group on Sentinel of Winter DONE) stand at Zygor's exit link start
// (4583.8, -5181.0).
Position const SnowPyre = { 4583.8f, -5181.0f, 52.18f };
}

using namespace DenOfNalorakkTraversalScripts;

// 616377, 616428 - Ethereal Pyre (gossip 40087 / 40088 "<Meditate on the sound of the flames.>")
// The hub pyre sends the player into the dream; the snow pyre (summoned after the Sentinel of Winter) back to the hub.
// The wing pyre 613266 is not used again in the videos (the doc's section 3): its option does nothing.
struct go_den_of_nalorakk_ethereal_pyre : public GameObjectAI
{
    go_den_of_nalorakk_ethereal_pyre(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        CloseGossipMenuFor(player);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} selects option {} of menu {} at Ethereal Pyre {} (spawn {})",
            player->GetName(), gossipListId, menuId, me->GetEntry(), me->GetSpawnId());

        if (me->GetEntry() == GO_HUB_PYRE || me->GetEntry() == GO_SNOW_PYRE)
            DenOfNalorakkMeditate(player, me->GetEntry());
        return true;
    }
};

// 244941, 245750 Berry Bush; 245716 Barrel of Apples; 245638, 245698 Salmon Pool - the dream's offerings (spellclick).
// Each spawn counts once toward 'Offerings Acquired: x/6'. The berry bush calls down a Keen-Eyed Striker.
struct npc_den_of_nalorakk_offering : public ScriptedAI
{
    npc_den_of_nalorakk_offering(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        Player* player = clicker->ToPlayer();
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} gathers {} {} (spawn {}), spellclick handled {}",
            clicker->GetName(), me->GetName(), me->GetEntry(), me->GetSpawnId(), spellClickHandled ? 1 : 0);
        if (!player)
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_LOOTABLE_OFFERING_VISUAL);

        if (me->GetEntry() == NPC_BERRY_BUSH_A || me->GetEntry() == NPC_BERRY_BUSH_B)
        {
            me->TextEmote("An eagle descends down to nearby berries!", nullptr, true);
            Position pos = me->GetNearPosition(6.0f, float(M_PI) / 2.0f);
            pos.m_positionZ += 8.0f;
            if (Creature* eagle = me->SummonCreature(NPC_KEEN_EYED_STRIKER, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60s))
                eagle->AI()->AttackStart(player);
        }

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_OFFERING, uint32(me->GetSpawnId()));
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 244889 - Loa Speaker Nanea. In the dream she only speaks (the instance plays her lines); beside the snow pyre (her
// spirit, spawn group on Sentinel of Winter DONE) she calls the party back; in Nalorakk's arena she is the trial.
struct npc_den_of_nalorakk_loa_speaker_nanea : public ScriptedAI
{
    npc_den_of_nalorakk_loa_speaker_nanea(Creature* creature) : ScriptedAI(creature) { }

    bool IsArena() const { return me->GetPositionZ() < 0.0f; }

    void JustAppeared() override
    {
        if (me->GetExactDist2d(SnowPyre.GetPositionX(), SnowPyre.GetPositionY()) < 20.0f)
            StartDenOfNalorakkConversation(CONVERSATION_NANEA_SENTINEL, me, me->GetPosition(), { me });
    }

    void Reset() override
    {
        if (!IsArena())
            return;

        InstanceScript* instance = me->GetInstanceScript();
        bool fighting = instance && instance->GetData(DATA_NALORAKK_TRIAL) == TRIAL_NANEA_FIGHT;
        me->SetImmuneToPC(!fighting);
        if (fighting)
            me->SetFaction(FACTION_MONSTER);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_NANEA_START_TRIAL || !IsArena())
            return;

        me->SetFaction(FACTION_MONSTER);
        me->SetImmuneToPC(false);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Loa Speaker Nanea {} turns hostile (faction {}, immune to players {})",
            me->GetGUID().ToString(), me->GetFaction(), me->IsImmuneToPC() ? 1 : 0);
        if (Player* player = me->SelectNearestPlayer(60.0f))
            AttackStart(player);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

void AddSC_den_of_nalorakk()
{
    RegisterGameObjectAI(go_den_of_nalorakk_ethereal_pyre);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_offering);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_loa_speaker_nanea);
}
