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
#include "Conversation.h"
#include "Creature.h"
#include "DB2Structure.h"
#include "Item.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"

namespace Scripts::EasternKingdoms::ScarletHallsAratorsJourney
{
    static constexpr uint32 MapScarletHalls = 2857;

    namespace Quests
    {
        static constexpr uint32 ScarletPower = 86842;
        static constexpr uint32 LightMiswielded = 86843;
        static constexpr uint32 LightRepurposed = 86844;
        static constexpr uint32 InfusionOfHope = 92136;
    }

    namespace Creatures
    {
        static constexpr uint32 AratorCompanion = 241390;
        static constexpr uint32 CreditEnterScarletHalls = 248044;
        static constexpr uint32 CreditAelyseDefeated = 246379;
        static constexpr uint32 AlonsusFaol = 237602;
        static constexpr uint32 CreditPortalCreated = 246427;
    }

    namespace Gossip
    {
        static constexpr uint32 FaolPortalMenu = 924286353;
    }

    namespace Items
    {
        static constexpr uint32 AelysesGleamingFalchion = 237761;
    }

    namespace Conversations
    {
        static constexpr uint32 AelyseEngaged = 982532;
        static constexpr uint32 AelyseYields = 982531;
    }

    // Where the portal inside the Monastery leads to, beside Arator
    static constexpr Position EntrancePosition = { 1067.8f, 509.6f, 2.95f, 5.0f };

    static bool IsQuestTaken(Player const* player, uint32 questId)
    {
        QuestStatus const status = player->GetQuestStatus(questId);
        return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
    }

    static bool HasCompanion(Player const* player)
    {
        return player->GetMapId() == MapScarletHalls
            && (IsQuestTaken(player, Quests::LightMiswielded) || IsQuestTaken(player, Quests::LightRepurposed)
                || IsQuestTaken(player, Quests::InfusionOfHope));
    }

    // The quests of the Scarlet Halls are still ahead of the player
    static bool PlaysScarletHalls(Player const* player)
    {
        if (IsQuestTaken(player, Quests::ScarletPower))
            return true;

        return player->GetQuestRewardStatus(Quests::ScarletPower) && !player->GetQuestRewardStatus(Quests::InfusionOfHope);
    }

    static void SummonCompanion(Player* player)
    {
        if (!HasCompanion(player) || !player->IsInWorld())
            return;

        if (player->FindNearestCreatureWithOptions(200.0f, { .CreatureId = Creatures::AratorCompanion, .PrivateObjectOwnerGuid = player->GetGUID() }))
            return;

        player->SummonCreature(Creatures::AratorCompanion, player->GetNearPosition(3.0f, float(M_PI / 2.0f)), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, player->GetGUID());
    }

// 614 - Portal to the Scarlet Halls inside the Scarlet Monastery
class at_scarlet_halls_entrance : public AreaTriggerScript
{
public:
    at_scarlet_halls_entrance() : AreaTriggerScript("at_scarlet_halls_entrance") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/) override
    {
        if (!player->IsAlive() || !PlaysScarletHalls(player))
            return false;

        // The areatrigger spawned at the portal may have moved the player already
        if (player->IsBeingTeleported())
            return true;

        if (IsQuestTaken(player, Quests::ScarletPower))
            player->KilledMonsterCredit(Creatures::CreditEnterScarletHalls);

        player->TeleportTo(MapScarletHalls, EntrancePosition.GetPositionX(), EntrancePosition.GetPositionY(), EntrancePosition.GetPositionZ(), EntrancePosition.GetOrientation());
        return true;
    }
};

// Arator accompanies the player through the Scarlet Halls while one of its quests is taken
class player_scarlet_halls_arator : public PlayerScript
{
public:
    player_scarlet_halls_arator() : PlayerScript("player_scarlet_halls_arator") { }

    void OnMapChanged(Player* player) override
    {
        SummonCompanion(player);
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if (questId == Quests::LightMiswielded || questId == Quests::LightRepurposed || questId == Quests::InfusionOfHope)
            SummonCompanion(player);
    }
};

// 241390 - Arator, the companion
struct npc_arator_scarlet_halls : public ScriptedAI
{
    npc_arator_scarlet_halls(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        me->SetFaction(player->GetFaction());
        me->SetReactState(REACT_PASSIVE);
        me->SetLevel(player->GetLevel());
        Follow(player);
    }

    // He never falls, so that no death of his ends a fight
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = 0;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        me->CombatStop(true);
        if (Player* player = GetPlayer())
            Follow(player);
    }

    void UpdateAI(uint32 diff) override
    {
        _checkTimer += Milliseconds(diff);
        if (_checkTimer >= 500ms)
        {
            _checkTimer = 0ms;

            Player* player = GetPlayer();
            if (!player || !HasCompanion(player))
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (me->GetDistance(player) > MaxDistance)
            {
                me->AttackStop();
                me->NearTeleportTo(player->GetNearPosition(3.0f, float(M_PI / 2.0f)));
                Follow(player);
                return;
            }

            Unit* target = player->IsInCombat() ? player->GetVictim() : nullptr;
            if (!target && player->IsInCombat() && !player->getAttackers().empty())
                target = *player->getAttackers().begin();

            if (target && me->IsValidAttackTarget(target))
            {
                if (me->GetVictim() != target)
                    AttackStart(target);
            }
            else if (me->GetVictim())
            {
                me->AttackStop();
                Follow(player);
            }
        }
    }

private:
    static constexpr float MaxDistance = 50.0f;

    Player* GetPlayer() const { return ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()); }

    void Follow(Player* player)
    {
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveFollow(player, 2.0f, float(M_PI / 2.0f));
    }

    Milliseconds _checkTimer = 0ms;
};

// 237602 - Alonsus Faol, who opens the portal to Silvermoon for the player that asks for it
struct npc_alonsus_faol_scarlet_halls : public ScriptedAI
{
    npc_alonsus_faol_scarlet_halls(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 /*gossipListId*/) override
    {
        if (menuId != Gossip::FaolPortalMenu)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::InfusionOfHope) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Creatures::AlonsusFaol);
        me->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_OMNI);

        // The portal stands for the player once its objective is credited
        _scheduler.Schedule(3s, [this, playerGuid = player->GetGUID()](TaskContext /*task*/)
        {
            me->SetEmoteState(EMOTE_ONESHOT_NONE);

            Player* target = ObjectAccessor::GetPlayer(*me, playerGuid);
            if (!target || target->GetQuestStatus(Quests::InfusionOfHope) != QUEST_STATUS_INCOMPLETE)
                return;

            target->KilledMonsterCredit(Creatures::CreditPortalCreated);
            target->UpdateVisibilityForPlayer();
        });
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 237803 - Champion Aelyse
struct npc_champion_aelyse : public ScriptedAI
{
    npc_champion_aelyse(Creature* creature) : ScriptedAI(creature) { }

    static constexpr uint32 SpellShieldBash = 1252610;
    static constexpr uint32 SpellAdrenalineRush = 1257090;

    void JustAppeared() override
    {
        _yielded = false;
        _players.clear();
        _scheduler.CancelAll();
        me->RestoreFaction();
        me->SetUninteractible(false);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void Reset() override
    {
        if (!_yielded)
            _scheduler.CancelAll();
    }

    void JustEngagedWith(Unit* who) override
    {
        if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            Conversation::CreateConversation(Conversations::AelyseEngaged, player, *player, player->GetGUID());

        _scheduler.Schedule(5s, [this](TaskContext task)
        {
            DoCastVictim(SpellShieldBash);
            task.Repeat(9s, 12s);
        }).Schedule(12s, [this](TaskContext task)
        {
            DoCastSelf(SpellAdrenalineRush);
            task.Repeat(30s);
        });
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_yielded)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        damage = me->GetHealth() - 1;
        _yielded = true;
        _scheduler.CancelAll();
        _scheduler.Schedule(0s, [this](TaskContext /*task*/) { Yield(); });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (!_yielded)
            UpdateVictim();
    }

private:
    void Yield()
    {
        for (ObjectGuid const& guid : me->GetTapList())
            _players.push_back(guid);

        me->InterruptNonMeleeSpells(false);
        me->RemoveAllAuras();
        me->SetReactState(REACT_PASSIVE);
        me->CombatStop(true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetUninteractible(true);
        me->GetMotionMaster()->Clear();
        me->SetStandState(UNIT_STAND_STATE_KNEEL);

        for (ObjectGuid const& guid : _players)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, guid);
            if (!player || !player->IsAtGroupRewardDistance(me))
                continue;

            Conversation::CreateConversation(Conversations::AelyseYields, player, *player, player->GetGUID());
        }

        // She hands the blade over when Arator has told her to; his words on the blade follow the completed objective
        _scheduler.Schedule(8s, [this](TaskContext /*task*/)
        {
            for (ObjectGuid const& guid : _players)
            {
                Player* player = ObjectAccessor::GetPlayer(*me, guid);
                if (!player)
                    continue;

                player->KilledMonsterCredit(Creatures::CreditAelyseDefeated);
                HandOverBlade(player);
            }
        }).Schedule(12s, [this](TaskContext /*task*/)
        {
            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->DespawnOrUnsummon(3s, 60s);
        });
    }

    static void HandOverBlade(Player* player)
    {
        if (player->GetQuestStatus(Quests::LightRepurposed) != QUEST_STATUS_INCOMPLETE || player->HasItemCount(Items::AelysesGleamingFalchion, 1, true))
            return;

        ItemPosCountVec dest;
        if (player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, Items::AelysesGleamingFalchion, 1) != EQUIP_ERR_OK)
            return;

        if (Item* item = player->StoreNewItem(dest, Items::AelysesGleamingFalchion, true))
            player->SendNewItem(item, 1, true, false);
    }

    TaskScheduler _scheduler;
    std::vector<ObjectGuid> _players;
    bool _yielded = false;
};
}

void AddSC_zone_scarlet_halls_arators_journey()
{
    using namespace Scripts::EasternKingdoms::ScarletHallsAratorsJourney;

    new at_scarlet_halls_entrance();
    new player_scarlet_halls_arator();
    RegisterCreatureAI(npc_arator_scarlet_halls);
    RegisterCreatureAI(npc_champion_aelyse);
    RegisterCreatureAI(npc_alonsus_faol_scarlet_halls);
}
