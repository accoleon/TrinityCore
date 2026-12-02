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

#include "Containers.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "CreatureAIImpl.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

enum PreciousGemsData
{
    NPC_NATALIA_PEARCES_FREYWOLD            = 223637,
    NPC_NATALIA_PEARCES_INSIDE_BASALTEOUS   = 223924,

    CONVO_ACTOR_NATALIA_FREYWOLD            = 99047,
    CONVO_ACTOR_NATALIA_BASALTEOUS_CAVE     = 99215,

    PATH_NATALIA_CLONE_FREYWOLD             = 22363700,
    PATH_NATALIA_CLONE_BASALTEOUS_CAVE      = 22392400
};

// 25586 - Conversation
class conversation_natalia_pearces_accept_precious_gems : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    enum ConversationPreciousGemsIntro
    {
        EVENT_NATALIA_START_INTRO_PATH  = 1
    };

    void OnCreate(Unit* creator) override
    {
        Creature* nataliaObject = GetClosestCreatureWithOptions(creator, 10.0f, { .CreatureId = NPC_NATALIA_PEARCES_FREYWOLD, .IgnorePhases = true });
        if (!nataliaObject)
            return;

        TempSummon* nataliaClone = nataliaObject->SummonPersonalClone(nataliaObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        if (!nataliaClone)
            return;

        nataliaClone->RemoveNpcFlag(NPCFlags(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER));

        conversation->AddActor(CONVO_ACTOR_NATALIA_FREYWOLD, 0, nataliaClone->GetGUID());
        conversation->Start();
    }

    void OnStart() override
    {
        LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

        conversation->m_Events.AddEvent([conversation = conversation]()
        {
            Creature* nataliaClone = conversation->GetActorCreature(0);
            if (!nataliaClone)
                return;

            nataliaClone->GetMotionMaster()->MovePath(PATH_NATALIA_CLONE_FREYWOLD, false);
        }, conversation->GetLastLineEndTime(privateOwnerLocale));
    }
};

constexpr Position NataliaSpawnPos = { 568.539f, -1205.899f, 2.48101f, 1.82973f };

// 25590 - Conversation
class conversation_natalia_pearces_complete_precious_gems : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnCreate(Unit* creator) override
    {
        Creature* nataliaObject = GetClosestCreatureWithOptions(creator, 60.0f, { .CreatureId = NPC_NATALIA_PEARCES_INSIDE_BASALTEOUS, .IgnorePhases = true });
        if (!nataliaObject)
            return;

        TempSummon* nataliaClone = nataliaObject->SummonPersonalClone(NataliaSpawnPos, TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());
        if (!nataliaClone)
            return;

        nataliaClone->RemoveNpcFlag(NPCFlags(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER));
        nataliaClone->SetUninteractible(true);
        nataliaClone->GetMotionMaster()->MovePath(PATH_NATALIA_CLONE_BASALTEOUS_CAVE, false);

        conversation->AddActor(CONVO_ACTOR_NATALIA_BASALTEOUS_CAVE, 0, nataliaClone->GetGUID());
        conversation->Start();
    }
};

// The Isle of Dorn beach chain (Tranquil Strand) after the War Within intro skip, roadmap item 1302:
// 78531 "Urgent Recovery", 78532 "Erratic Artifacts", 78533 "Secure the Beach".
namespace IsleOfDornBeach
{
    namespace Quests
    {
        static constexpr uint32 UrgentRecovery      = 78531;
        static constexpr uint32 ErraticArtifacts    = 78532;
        static constexpr uint32 SecureTheBeach      = 78533;
    }

    namespace Credits
    {
        static constexpr uint32 CrashSurvivorAided  = 214512;   // 78531 StorageIndex 0, 7 of them
        static constexpr uint32 RelicDestroyed      = 214605;   // 78532 StorageIndex 0, 5 of them
        static constexpr uint32 FindMagni           = 216643;   // 78533 StorageIndex 0 "Regroup with Magni"
        static constexpr uint32 ZirixDamaged        = 219573;   // 78533 StorageIndex 1 "Hold off Queensguard Zirix"
        static constexpr uint32 ZirixSwarm          = 219575;   // 78533 StorageIndex 2 "Stand against Zirix's swarm"
        static constexpr uint32 ZirixAggro          = 222098;   // 78533 StorageIndex 3 (hidden)
        static constexpr uint32 PolymorphedVictim   = 212693;   // 78531 hidden survivor credit: Brann Bronzebeard, the sheep
    }

    /// The objective of \a questId crediting \a creditEntry is complete in \a player's log.
    static bool ObjectiveDone(Player* player, uint32 questId, uint32 creditEntry)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        uint16 const slot = player->FindQuestSlot(questId);
        if (!quest || slot >= MAX_QUEST_LOG_SIZE)
            return true;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == creditEntry)
                return player->IsQuestObjectiveComplete(slot, quest, objective);
        return true;
    }

    /// One crash survivor aided: its own hidden credit(s) of 78531 and one "Crash survivors aided" each. A survivor
    /// already aided by this player gives nothing.
    static bool AidSurvivor(Player* player, std::initializer_list<uint32> hiddenCredits, ObjectGuid source)
    {
        if (player->GetQuestStatus(Quests::UrgentRecovery) != QUEST_STATUS_INCOMPLETE)
            return false;
        bool aided = false;
        for (uint32 hidden : hiddenCredits)
        {
            if (ObjectiveDone(player, Quests::UrgentRecovery, hidden))
                continue;
            player->KilledMonsterCredit(hidden, source);
            player->KilledMonsterCredit(Credits::CrashSurvivorAided, source);
            aided = true;
        }
        return aided;
    }
}

// 414957 Hastily-Prepared Antidote, 414919 Tower Fragment, 415005 Dalaran Power Shard, 414927 Rittsyn's Soulstone,
// 414871 Sunreaver Satchel: each aids a crash survivor of 78531 (the Tower Fragment two: the guide counts 1 -> 3).
// The hidden credit is the one the object's own use-spell names (KILL_CREDIT, or its triggered spell's).
struct go_isle_of_dorn_crash_survivor_aid : public GameObjectAI
{
    go_isle_of_dorn_crash_survivor_aid(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace IsleOfDornBeach;
        switch (me->GetEntry())
        {
            case 414957: AidSurvivor(player, { 214470 }, me->GetGUID()); break;            // Hastily-Prepared Antidote: 429935 -> 429938, Marin Noggenfogger
            case 414919: AidSurvivor(player, { 211995, 212457 }, me->GetGUID()); break;    // Tower Fragment: 429905, Moira and Dagran Thaurissan
            case 415005: AidSurvivor(player, { 214472 }, me->GetGUID()); break;            // Dalaran Power Shard: 429955, Meryl Felstorm
            case 414927: AidSurvivor(player, { 213063 }, me->GetGUID()); break;            // Rittsyn's Soulstone: 429911, Ritssyn Flamescowl
            case 414871: AidSurvivor(player, { 211996 }, me->GetGUID()); break;            // Sunreaver Satchel: 429882 -> 429883, Aethas Sunreaver
            default: return false;
        }
        return true;
    }
};

// 214543 - Polymorphed Victim: the click breaks the polymorph (78531).
struct npc_isle_of_dorn_polymorphed_victim : public ScriptedAI
{
    npc_isle_of_dorn_polymorphed_victim(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        if (Player* player = clicker->ToPlayer())
            IsleOfDornBeach::AidSurvivor(player, { IsleOfDornBeach::Credits::PolymorphedVictim }, me->GetGUID());
    }
};

// 212795 - Damaged Arcane Relic: the click destroys it (78532); it comes back after its respawn time.
struct npc_isle_of_dorn_damaged_arcane_relic : public ScriptedAI
{
    npc_isle_of_dorn_damaged_arcane_relic(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        using namespace IsleOfDornBeach;
        Player* player = clicker->ToPlayer();
        if (!player || player->GetQuestStatus(Quests::ErraticArtifacts) != QUEST_STATUS_INCOMPLETE)
            return;
        player->KilledMonsterCredit(Credits::RelicDestroyed, me->GetGUID());
        me->DespawnOrUnsummon(0s, 30s);
    }
};

// 213624 - Magni Bronzebeard on the beach (spawn script): "Regroup with Magni" (78533) on arrival.
struct npc_magni_secure_the_beach : public ScriptedAI
{
    npc_magni_secure_the_beach(Creature* creature) : ScriptedAI(creature), _scanTimer(1000) { }

    void UpdateAI(uint32 diff) override
    {
        using namespace IsleOfDornBeach;
        if (_scanTimer > diff)
        {
            _scanTimer -= diff;
            return;
        }
        _scanTimer = 1000;

        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 15.0f);
        for (Player* player : players)
            if (player->IsAlive() && player->GetQuestStatus(Quests::SecureTheBeach) == QUEST_STATUS_INCOMPLETE
                && !ObjectiveDone(player, Quests::SecureTheBeach, Credits::FindMagni))
                player->KilledMonsterCredit(Credits::FindMagni, me->GetGUID());
    }

private:
    uint32 _scanTimer;
};

// 211858 - Queensguard Zirix: held off once brought under 60% health, or once fought for HoldOffTime (her health
// modifier 50 is the beach's whole defence's, Magni and the Earthen's, not one player's); her swarm then breaks and
// she withdraws. Every player who fought her with 78533 is credited (aggro, held off, the swarm).
struct npc_queensguard_zirix : public ScriptedAI
{
    npc_queensguard_zirix(Creature* creature) : ScriptedAI(creature), _heldOff(false) { }

    static constexpr Milliseconds HoldOffTime = 30s;

    void Reset() override
    {
        _heldOff = false;
        _foughtFor = 0ms;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _foughtFor = 0ms;
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_heldOff || !me->HealthBelowPctDamaged(60, damage))
            return;
        _heldOff = true;
        CreditFighters();
        me->DespawnOrUnsummon(2s, 30s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (!_heldOff)
            CreditFighters();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        _foughtFor += Milliseconds(diff);
        if (!_heldOff && _foughtFor >= HoldOffTime)
        {
            _heldOff = true;
            CreditFighters();
            me->CombatStop(true);
            me->DespawnOrUnsummon(2s, 30s);
            return;
        }
        DoMeleeAttackIfReady();
    }

private:
    void CreditFighters()
    {
        using namespace IsleOfDornBeach;
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 50.0f);
        for (Player* player : players)
        {
            if (player->GetQuestStatus(Quests::SecureTheBeach) != QUEST_STATUS_INCOMPLETE)
                continue;
            player->KilledMonsterCredit(Credits::ZirixAggro, me->GetGUID());
            player->KilledMonsterCredit(Credits::ZirixDamaged, me->GetGUID());
            player->KilledMonsterCredit(Credits::ZirixSwarm, me->GetGUID());
        }
    }

    bool _heldOff;
    Milliseconds _foughtFor = 0ms;
};

void AddSC_zone_isle_of_dorn()
{
    // Conversation
    RegisterConversationAI(conversation_natalia_pearces_accept_precious_gems);
    RegisterConversationAI(conversation_natalia_pearces_complete_precious_gems);

    // The beach chain after the War Within intro skip (roadmap item 1302)
    RegisterGameObjectAI(go_isle_of_dorn_crash_survivor_aid);
    RegisterCreatureAI(npc_isle_of_dorn_polymorphed_victim);
    RegisterCreatureAI(npc_isle_of_dorn_damaged_arcane_relic);
    RegisterCreatureAI(npc_magni_secure_the_beach);
    RegisterCreatureAI(npc_queensguard_zirix);
}
