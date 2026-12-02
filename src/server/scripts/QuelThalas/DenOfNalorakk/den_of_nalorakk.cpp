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
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Log.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"

namespace DenOfNalorakkTraversalScripts
{
constexpr uint32 SPELL_LOOTABLE_OFFERING_VISUAL = 1279403; // [DNT] Lootable Offering Visual (template aura)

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

bool IsBarrelOfApplesGameObject(uint32 entry)
{
    return entry == GO_BARREL_OF_APPLES_1 || entry == GO_BARREL_OF_APPLES_2 || entry == GO_BARREL_OF_APPLES_3 || entry == GO_BARREL_OF_APPLES_4;
}

// 244941, 245750 Berry Bush; 245716 Barrel of Apples; 245638, 245698 Salmon Pool - the dream's offerings (spellclick).
// Each spawn counts once toward 'Offerings Acquired: x/6'. The berry bush calls down a Keen-Eyed Striker.
// A Barrel of Apples creature stands inside a Barrel of Apples gameobject, which is what the client interacts with
// (the creature is untargetable by the client): the gameobject's open (go_den_of_nalorakk_barrel_of_apples) gathers
// the creature's offering, so the offering is counted by the creature's spawn whichever of the two was used.
struct npc_den_of_nalorakk_offering : public ScriptedAI
{
    npc_den_of_nalorakk_offering(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} spellclicks {} {} (spawn {}), spellclick handled {}",
            clicker->GetName(), me->GetName(), me->GetEntry(), me->GetSpawnId(), spellClickHandled ? 1 : 0);
        if (Player* player = clicker->ToPlayer())
            Gather(player, nullptr);
    }

    void Gather(Player* player, GameObject* source)
    {
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} gathers {} {} (spawn {}) through {}", player->GetName(), me->GetName(),
            me->GetEntry(), me->GetSpawnId(), source ? Trinity::StringFormat("gameobject {} (spawn {})", source->GetEntry(), source->GetSpawnId()) : std::string("its spellclick"));

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_LOOTABLE_OFFERING_VISUAL);

        if (me->GetEntry() == NPC_BARREL_OF_APPLES && !source)
        {
            std::list<GameObject*> barrels;
            FindGameObjectOptions options;
            options.GameObjectType = GAMEOBJECT_TYPE_GOOBER;
            me->GetGameObjectListWithOptionsInGrid(barrels, 3.0f, options);
            for (GameObject* barrel : barrels)
                if (IsBarrelOfApplesGameObject(barrel->GetEntry()))
                    barrel->SetFlag(GO_FLAG_NOT_SELECTABLE);
        }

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

// 613253, 613254, 613256, 613262 - Barrel of Apples (goober, lock 4281). The client's right-click casts Gather Apples
// 1239300 on it (CMSG_CAST_SPELL, 3 s cast; its open-lock effect hits the gameobject): that gathers the Barrel of
// Apples creature 245716 standing in it.
struct go_den_of_nalorakk_barrel_of_apples : public GameObjectAI
{
    go_den_of_nalorakk_barrel_of_apples(GameObject* go) : GameObjectAI(go) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        Player* player = caster->ToPlayer();
        if (!player || me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return;

        Creature* offering = me->FindNearestCreature(NPC_BARREL_OF_APPLES, 3.0f);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} opens Barrel of Apples {} (spawn {}) with spell {}, offering creature {}",
            player->GetName(), me->GetEntry(), me->GetSpawnId(), spellInfo->Id, offering ? offering->GetSpawnId() : 0);

        me->SetFlag(GO_FLAG_NOT_SELECTABLE);
        if (offering && offering->IsAIEnabled())
            if (npc_den_of_nalorakk_offering* ai = dynamic_cast<npc_den_of_nalorakk_offering*>(offering->AI()))
                ai->Gather(player, me);
    }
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

// 245821 - Food Offering: the six urns before The Hoardmonger (a manual spawn group the instance spawns at Offerings Acquired
// 6/6). The urn waits with the Food Offering aura (the yellow look); the spellclick casts Placing Offering 1239490 (2 s) and
// the cast's completion (spell_den_of_nalorakk_placing_offering) fills it: the waiting look and the spellclick go, and the
// instance sends an Avatar of Starvation to eat from it.
struct npc_den_of_nalorakk_food_offering : public ScriptedAI
{
    npc_den_of_nalorakk_food_offering(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        // The cast's explicit unit target is dropped (its targets are destinations), so the urn remembers who clicked it:
        // the cast's end finds the urn through the caster (spell_den_of_nalorakk_placing_offering).
        _clickers.insert(clicker->GetGUID());
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} spellclicks urn {} (spawn {}), cast handled {}", clicker->GetName(),
            me->GetGUID().ToString(), me->GetSpawnId(), spellClickHandled ? 1 : 0);
    }

    bool HasClicker(ObjectGuid guid) const { return _clickers.contains(guid); }

    void Place(Player* player)
    {
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_FOOD_OFFERING_WAITING);
        _clickers.clear();
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} places an offering in urn {} (spawn {})", player->GetName(), me->GetGUID().ToString(), me->GetSpawnId());
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetGuidData(DATA_URN_PLACED, me->GetGUID());
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    GuidSet _clickers;
};

// 1239490 - Placing Offering: the cast ends on the urn the player clicked.
class spell_den_of_nalorakk_placing_offering : public SpellScript
{
    void HandleBeforeCast()
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} starts Placing Offering ({} ms)", GetCaster()->GetName(), GetSpell()->GetCastTime());
    }

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        // The nearest urn this player clicked.
        std::list<Creature*> urns;
        player->GetCreatureListWithEntryInGrid(urns, NPC_FOOD_OFFERING, 12.0f);
        urns.sort([player](Creature const* a, Creature const* b) { return player->GetExactDist(a) < player->GetExactDist(b); });
        for (Creature* urn : urns)
            if (urn->IsAIEnabled())
                if (npc_den_of_nalorakk_food_offering* ai = dynamic_cast<npc_den_of_nalorakk_food_offering*>(urn->AI()))
                    if (ai->HasClicker(player->GetGUID()) && urn->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                    {
                        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} finished Placing Offering on {}", player->GetName(), urn->GetGUID().ToString());
                        ai->Place(player);
                        return;
                    }

        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} finished Placing Offering with no clicked urn near", player->GetName());
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_den_of_nalorakk_placing_offering::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_den_of_nalorakk_placing_offering::HandleAfterCast);
    }
};

// 1246860 - Bestial Wrath: both dummy effects (the caster, then the Loyal Saberfang in 30 yd) apply Bestial Wrath 1246865
// with the Bonded Beasttamer as caster.
class spell_den_of_nalorakk_bestial_wrath : public SpellScript
{
    static constexpr uint32 SPELL_BESTIAL_WRATH_AURA = 1246865;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BESTIAL_WRATH_AURA });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        caster->CastSpell(target, SPELL_BESTIAL_WRATH_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Bestial Wrath hit entry {} {}, aura {} from {} present: {}", target->GetEntry(),
            target->GetGUID().ToString(), SPELL_BESTIAL_WRATH_AURA, caster->GetGUID().ToString(), target->HasAura(SPELL_BESTIAL_WRATH_AURA, caster->GetGUID()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_bestial_wrath::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_bestial_wrath::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 241805 - Avatar of Starvation: sent to a filled urn, it walks there, eats and vanishes with the urn.
struct npc_den_of_nalorakk_avatar_of_starvation : public ScriptedAI
{
    npc_den_of_nalorakk_avatar_of_starvation(Creature* creature) : ScriptedAI(creature) { }

    enum { POINT_URN = 1, EVENT_TIMEOUT = 1, EVENT_EAT_AGAIN, EVENT_FINISHED };

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        Creature* urn = ObjectAccessor::GetCreature(*me, guid);
        if (!urn)
            return;

        _urn = guid;
        Position dest = urn->GetNearPosition(1.8f, urn->GetAbsoluteAngle(me));
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(POINT_URN, dest);
        events.ScheduleEvent(EVENT_TIMEOUT, 20s);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) sent to urn {} ({:.1f} yd away)", me->GetGUID().ToString(), me->GetSpawnId(),
            guid.ToString(), me->GetExactDist2d(urn));
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_URN || _eating)
            return;

        StartEating();
    }

    void StartEating()
    {
        _eating = true;
        events.CancelEvent(EVENT_TIMEOUT);
        if (Creature* urn = ObjectAccessor::GetCreature(*me, _urn))
            me->SetFacingToObject(urn);
        me->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
        events.ScheduleEvent(EVENT_EAT_AGAIN, 1500ms);
        events.ScheduleEvent(EVENT_FINISHED, 3s);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) eats at urn {}", me->GetGUID().ToString(), me->GetSpawnId(), _urn.ToString());
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);
        switch (events.ExecuteEvent())
        {
            case EVENT_TIMEOUT:
                // The walk never arrived (no path): it eats where it stands.
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} did not reach urn {} in 20 s", me->GetGUID().ToString(), _urn.ToString());
                StartEating();
                break;
            case EVENT_EAT_AGAIN:
                me->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
                break;
            case EVENT_FINISHED:
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) ate and vanishes", me->GetGUID().ToString(), me->GetSpawnId());
                if (InstanceScript* instance = me->GetInstanceScript())
                    instance->SetGuidData(DATA_URN_EATEN, _urn);
                me->DespawnOrUnsummon(0ms, Seconds(7 * DAY));
                break;
            default:
                break;
        }
    }

private:
    EventMap events;
    ObjectGuid _urn;
    bool _eating = false;
};

void AddSC_den_of_nalorakk()
{
    RegisterSpellScript(spell_den_of_nalorakk_placing_offering);
    RegisterSpellScript(spell_den_of_nalorakk_bestial_wrath);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_food_offering);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_avatar_of_starvation);
    RegisterGameObjectAI(go_den_of_nalorakk_ethereal_pyre);
    RegisterGameObjectAI(go_den_of_nalorakk_barrel_of_apples);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_offering);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_loa_speaker_nanea);
}
