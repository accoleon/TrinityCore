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


#include "ScriptMgr.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"

// The world side of a Prey hunt: these scripts only hand the events of the Hunt Table, the hunt's objects and the
// hunter to PreyHuntMgr, which owns the rules.
namespace Scripts::QuelThalas::PreyHunt
{
// 245824 - Hunt Table
struct npc_prey_hunt_table : public ScriptedAI
{
    explicit npc_prey_hunt_table(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (sPreyHuntMgr->OpenHuntTable(player, me))
            _players.insert(player->GetGUID());
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_players.empty())
            return;

        if (_checkTimer > diff)
        {
            _checkTimer -= diff;
            return;
        }
        _checkTimer = 500;

        std::erase_if(_players, [this](ObjectGuid guid)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            return !player || !sPreyHuntMgr->UpdateHuntTable(player, me);
        });
    }

private:
    GuidUnorderedSet _players;
    uint32 _checkTimer = 500;
};

// 555631 - Remnant of Anguish
struct go_prey_remnant_of_anguish : public GameObjectAI
{
    explicit go_prey_remnant_of_anguish(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        sPreyHuntMgr->OnRemnantUsed(player, me);
        return true;
    }
};

// 1248063 - Astalor's Challenge
// 1270993 - Empower Anguish
// 1242005 - Attempting to Disarm Trap
// 1260432 - Riposte
class spell_prey_use_hunt_object : public SpellScript
{
    void HandleAfterHit()
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* object = GetHitCreature();
        if (player && object)
            sPreyHuntMgr->OnObjectUsed(player, object, GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_prey_use_hunt_object::HandleAfterHit);
    }
};

// 1306913 - Afflicted Soul
// 1306916 - Tormented Soul
class spell_prey_soul : public SpellScript
{
    SpellCastResult CheckHunt()
    {
        Player* player = GetCaster()->ToPlayer();
        return player && !sPreyHuntMgr->GetActiveTarget(player) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_prey_soul::CheckHunt);
    }
};

class player_prey_hunt : public PlayerScript
{
public:
    player_prey_hunt() : PlayerScript("player_prey_hunt") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override { sPreyHuntMgr->OnLogin(player); }
    void OnLogout(Player* player) override { sPreyHuntMgr->OnLogout(player); }
    void OnQuestStatusChange(Player* player, uint32 questId) override { sPreyHuntMgr->OnQuestStatusChange(player, questId); }
    void OnCreatureKill(Player* killer, Creature* killed) override { sPreyHuntMgr->OnCreatureKill(killer, killed); }
};

class world_prey_hunt : public WorldScript
{
public:
    world_prey_hunt() : WorldScript("world_prey_hunt") { }

    void OnStartup() override
    {
        sPreyHuntMgr->LoadFromDB();
        sPreyHuntMgr->UpdateOffers();
    }

    void OnUpdate(uint32 diff) override
    {
        if (_offerTimer > diff)
        {
            _offerTimer -= diff;
            return;
        }
        _offerTimer = MINUTE * IN_MILLISECONDS;
        sPreyHuntMgr->UpdateOffers();
    }

private:
    uint32 _offerTimer = MINUTE * IN_MILLISECONDS;
};
}

void AddSC_quel_thalas_prey_hunt()
{
    using namespace Scripts::QuelThalas::PreyHunt;

    RegisterCreatureAI(npc_prey_hunt_table);
    RegisterGameObjectAI(go_prey_remnant_of_anguish);
    RegisterSpellScript(spell_prey_use_hunt_object);
    RegisterSpellScript(spell_prey_soul);
    new player_prey_hunt();
    new world_prey_hunt();
}
