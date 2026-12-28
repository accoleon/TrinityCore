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

#include "Conversation.h"
#include "ConversationAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"

namespace Scripts::QuelThalas::Voidstorm
{

namespace Creatures
{
    static constexpr uint32 ListenToLothraxionKillCredit = 240880;  // of First, The Shells

    // Core Collapse
    static constexpr uint32 VoidAttacker                 = 8200092;
    static constexpr uint32 FirstArtificer               = 255954;
    static constexpr uint32 SecondArtificer              = 255963;
}

namespace Quests
{
    static constexpr uint32 CoreCollapse = 92662;
}

// 978343 - Conversation: Lothraxion and Decimus at the Ethereum Refinery overlook
class conversation_voidstorm_lothraxion_and_decimus : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnStart() override
    {
        LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

        _scheduler.Schedule(conversation->GetLastLineEndTime(privateOwnerLocale), [this](TaskContext const& /*task*/)
        {
            if (Player* listener = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
                listener->KilledMonsterCredit(Creatures::ListenToLothraxionKillCredit);
        });
    }

    void OnUpdate(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
};

// 253112 - Lysikas
// Runs the attack of Core Collapse for the player whose click on the Singularity Stabilization Tools summoned it: void
// attackers cross the bridge, two at once, and Stormarion Artificers join after 7 and after 14 of them. The attack stops
// while the player is dead, offline or away from the defenses (off the bridge included) and goes on with the player's return.
// It ends when the quest is no longer incomplete or the player has been away for five minutes; another click then starts it anew.
struct npc_voidstorm_core_collapse_lysikas : public ScriptedAI
{
    npc_voidstorm_core_collapse_lysikas(Creature* creature) : ScriptedAI(creature), _summons(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _playerGuid = summoner->GetGUID();
        me->SetPrivateObjectOwner(_playerGuid);

        std::list<Creature*> others;
        me->GetCreatureListWithEntryInGrid(others, me->GetEntry(), 50.0f);
        for (Creature const* other : others)
            if (other != me && other->GetPrivateObjectOwner() == _playerGuid)
            {
                me->DespawnOrUnsummon();
                return;
            }

        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToAll(true);
        _scheduler.Schedule(3s, [this](TaskContext& task)
        {
            Update();
            task.Repeat(2s);
        });
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        _summons.Despawn(summon);
        if (summon->GetEntry() == Creatures::VoidAttacker)
            ++_attackersKilled;
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    static constexpr float EventRange = 90.0f;
    static constexpr float MaxHeightDifference = 25.0f;     // the ground under the bridge is 55 yards below it
    static constexpr std::size_t MaxAttackers = 2;
    static constexpr uint32 MaxAwayUpdates = 150;           // five minutes

    void Update()
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _playerGuid);
        if (!player || !player->IsAlive() || !DefensesCenter.IsInDist2d(player, EventRange)
            || std::abs(player->GetPositionZ() - DefensesCenter.GetPositionZ()) > MaxHeightDifference
            || player->GetQuestStatus(Quests::CoreCollapse) != QUEST_STATUS_INCOMPLETE)
        {
            _summons.DespawnAll();
            if (++_awayUpdates > MaxAwayUpdates || (player && player->GetQuestStatus(Quests::CoreCollapse) != QUEST_STATUS_INCOMPLETE))
                me->DespawnOrUnsummon();
            return;
        }
        _awayUpdates = 0;

        if (_artificerWaves == 0 && _attackersKilled >= 7)
        {
            ++_artificerWaves;
            SummonAttackers(player, Creatures::FirstArtificer, 2);
        }
        else if (_artificerWaves == 1 && _attackersKilled >= 14)
        {
            ++_artificerWaves;
            SummonAttackers(player, Creatures::SecondArtificer, 3);
        }
        else if (_summons.size() < MaxAttackers)
            SummonAttackers(player, Creatures::VoidAttacker, 1);

        // One that lost its target comes back to the player.
        for (ObjectGuid const& guid : _summons)
            if (Creature* summon = ObjectAccessor::GetCreature(*me, guid))
                if (summon->IsAlive() && !summon->IsInCombat() && !summon->IsInEvadeMode())
                    summon->EngageWithTarget(player);
    }

    static constexpr Position DefensesCenter = { 1013.8f, 1585.5f, -232.0f };

    void SummonAttackers(Player* player, uint32 entry, uint32 count)
    {
        // On the bridge, 30 yards from the defenses: a fight there stays clear of its far end.
        static constexpr Position OnBridge = { 1003.0f, 1557.0f, -229.0f, 1.2f };
        for (uint32 i = 0; i < count; ++i)
        {
            Position pos = OnBridge;
            pos.m_positionX += frand(-3.0f, 3.0f);
            pos.m_positionY += frand(-3.0f, 3.0f);
            me->UpdateGroundPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
            if (Creature* attacker = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5s, 0, 0, _playerGuid))
                attacker->EngageWithTarget(player);
        }
    }

    ObjectGuid _playerGuid;
    SummonList _summons;
    TaskScheduler _scheduler;
    uint32 _attackersKilled = 0;
    uint32 _awayUpdates = 0;
    uint32 _artificerWaves = 0;
};

}

void AddSC_zone_voidstorm()
{
    using namespace Scripts::QuelThalas::Voidstorm;

    RegisterConversationAI(conversation_voidstorm_lothraxion_and_decimus);
    RegisterCreatureAI(npc_voidstorm_core_collapse_lysikas);
}
