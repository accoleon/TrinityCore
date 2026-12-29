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
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

#include <unordered_set>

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

// The Isle of Dorn beach chain (Tranquil Strand) after the War Within intro skip:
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

// Chapter 2 of the Isle of Dorn story, "Coreway and the Fourth Seat", the Isle of Dorn half: 78461 "The Fourth Seat"
// (Adelgonn), 78464 "Delve into the Earth", 78462 "Echoes of Compassion", 79701 "The Cavalry is Here" and 79721
// "Fire in the Hole". Every credit names its source guid (QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY).
namespace FourthSeat
{
    namespace Quests
    {
        static constexpr uint32 TheFourthSeat       = 78461;
        static constexpr uint32 DelveIntoTheEarth   = 78464;
        static constexpr uint32 EchoesOfCompassion  = 78462;
        static constexpr uint32 TheCavalryIsHere    = 79701;
        static constexpr uint32 FireInTheHole       = 79721;
    }

    namespace Credits
    {
        static constexpr uint32 AdelgonnFound       = 216099;   // 78461
        static constexpr uint32 JourneyToTheDelve   = 217482;   // 78464 "Journey to the Earthcrawl Mines delve"
        static constexpr uint32 BrannSpoken         = 217483;   // 78464
        static constexpr uint32 SuppliesOpened      = 220749;   // 78464 "Open the Explorers' League Supplies"
        static constexpr uint32 DelveObjectives     = 221896;   // 78464 "Earthcrawl Mines objectives completed"
        static constexpr uint32 BrannSpokenOutside  = 218644;   // 78464
        static constexpr uint32 CombatRoleTree      = 162562;   // 78464 criteria tree "Select a Combat Role for Brann"
        static constexpr uint32 DelveEnteredTree    = 156231;   // 78464 criteria tree "Earthcrawl Mines entered"
        static constexpr uint32 DelveTreasureTree   = 157281;   // 78464 criteria tree "Earthcrawl Mines treasure found"
        static constexpr uint32 InjuredEarthen      = 215763;   // 78462, 5
        static constexpr uint32 FindornPickedUp     = 215809;   // 78462
        static constexpr uint32 FindornInPool       = 217501;   // 78462
        static constexpr uint32 EbonaAssessed       = 217506;   // 78462
        static constexpr uint32 AlleriaChecked      = 216492;   // 79701
        static constexpr uint32 CinderbrewThrown    = 217788;   // 79721 "Cinderbrew thrown into burrow"
        static constexpr uint32 BurrowCollapsed     = 218005;   // 79721, 3
        static constexpr uint32 Burrow01            = 218279;   // 79721 hidden
        static constexpr uint32 Burrow02            = 218275;   // 79721 hidden
        static constexpr uint32 Burrow03            = 218276;   // 79721 hidden
    }

    namespace Options
    {
        static constexpr int32 AreYouAdelgonn       = 122307;
        static constexpr int32 SaveTheEarthen       = 120958;
        static constexpr int32 WhatWillYouDoNow     = 120969;
        static constexpr int32 ViewSupplies         = 122660;
        static constexpr int32 CarryFindorn         = 120682;
        static constexpr int32 HowIsEbona           = 120684;
    }

    static constexpr uint32 MenuSupplies = 91328;

    static bool IsOption(Player* player, uint32 gossipListId, int32 optionId)
    {
        GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        return item && item->GossipOptionID == optionId;
    }


    static bool InProgress(Player* player, uint32 questId)
    {
        return player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    }

    /// The MONSTER objective crediting \a creditEntry of \a questId is complete.
    static bool CreditDone(Player* player, uint32 questId, uint32 creditEntry)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        uint16 const slot = player->FindQuestSlot(questId);
        if (!quest || slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == creditEntry)
                return player->IsQuestObjectiveComplete(slot, quest, objective);
        return false;
    }

    /// Credits the CRITERIA_TREE objective of \a questId that names \a treeId.
    static void CreditCriteriaTree(Player* player, uint32 questId, uint32 treeId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_CRITERIA_TREE && uint32(objective.ObjectID) == treeId)
                player->KillCreditCriteriaTreeObjective(objective);
    }

    /// The living players within \a range of \a me with \a questId in progress.
    static std::list<Player*> PlayersOnQuest(Creature* me, float range, uint32 questId)
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        players.remove_if([questId](Player* player) { return !player->IsAlive() || !InProgress(player, questId); });
        return players;
    }
}

// 217879 - Adelgonn (Freywold Village): "Are you Adelgonn?" is "Find Adelgonn" (78461).
struct npc_adelgonn_find : public ScriptedAI
{
    npc_adelgonn_find(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace FourthSeat;
        if (!IsOption(player, gossipListId, Options::AreYouAdelgonn))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::TheFourthSeat))
            player->KilledMonsterCredit(Credits::AdelgonnFound, me->GetGUID());
        return true;
    }
};

// 215765, 223459 - Injured Earthen (78462): the click heals one, who gets up and leaves; another lies there after its respawn time.
struct npc_injured_earthen_echoes : public ScriptedAI
{
    npc_injured_earthen_echoes(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        using namespace FourthSeat;
        Player* player = clicker->ToPlayer();
        if (!player || !InProgress(player, Quests::EchoesOfCompassion))
            return;
        player->KilledMonsterCredit(Credits::InjuredEarthen, me->GetGUID());
        me->DespawnOrUnsummon(0s, 10s);
    }
};

// 216109 - Findorn: "<Carry Findorn to the pool.>" is "Pick up Findorn" (78462).
struct npc_findorn_pick_up : public ScriptedAI
{
    npc_findorn_pick_up(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace FourthSeat;
        if (!IsOption(player, gossipListId, Options::CarryFindorn))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::EchoesOfCompassion))
            player->KilledMonsterCredit(Credits::FindornPickedUp, me->GetGUID());
        return true;
    }
};

// 217502 - Findorn (in the pool): the click places him there (78462).
struct npc_findorn_in_the_pool : public ScriptedAI
{
    npc_findorn_in_the_pool(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        using namespace FourthSeat;
        Player* player = clicker->ToPlayer();
        if (player && InProgress(player, Quests::EchoesOfCompassion))
            player->KilledMonsterCredit(Credits::FindornInPool, me->GetGUID());
    }
};

// 216111 - Ebona: "How is Ebona doing?" is "Assess Ebona" (78462).
struct npc_ebona_assess : public ScriptedAI
{
    npc_ebona_assess(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace FourthSeat;
        if (!IsOption(player, gossipListId, Options::HowIsEbona))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::EchoesOfCompassion))
            player->KilledMonsterCredit(Credits::EbonaAssessed, me->GetGUID());
        return true;
    }
};

// 213030 - Brann Bronzebeard at the Earthcrawl Mines delve (78464): standing near him is "Journey to the
// Earthcrawl Mines delve"; his two gossip options are the two "Speak to Brann" objectives.
struct npc_brann_earthcrawl_mines : public ScriptedAI
{
    npc_brann_earthcrawl_mines(Creature* creature) : ScriptedAI(creature), _scanTimer(1000) { }

    void UpdateAI(uint32 diff) override
    {
        using namespace FourthSeat;
        if (_scanTimer > diff)
        {
            _scanTimer -= diff;
            return;
        }
        _scanTimer = 1000;
        for (Player* player : PlayersOnQuest(me, 30.0f, Quests::DelveIntoTheEarth))
            player->KilledMonsterCredit(Credits::JourneyToTheDelve, me->GetGUID());
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace FourthSeat;
        uint32 credit = 0;
        if (IsOption(player, gossipListId, Options::SaveTheEarthen))
            credit = Credits::BrannSpoken;
        else if (IsOption(player, gossipListId, Options::WhatWillYouDoNow))
            credit = Credits::BrannSpokenOutside;
        else
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::DelveIntoTheEarth))
            player->KilledMonsterCredit(credit, me->GetGUID());
        return true;
    }

private:
    uint32 _scanTimer;
};

// 99133301 - Explorer's League Supplies (78464): "<View Brann Bronzebeard's supplies.>" opens them (448250); the
// combat role Brann is given is a client dialog this server does not carry, so its criteria tree is credited with it.
struct go_explorers_league_supplies : public GameObjectAI
{
    go_explorers_league_supplies(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace FourthSeat;
        player->PrepareGossipMenu(me, MenuSupplies, true);
        player->SendPreparedGossip(me);
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace FourthSeat;
        if (menuId != MenuSupplies || !IsOption(player, gossipListId, Options::ViewSupplies))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::DelveIntoTheEarth))
        {
            player->KilledMonsterCredit(Credits::SuppliesOpened, me->GetGUID());
            CreditCriteriaTree(player, Quests::DelveIntoTheEarth, Credits::CombatRoleTree);
        }
        return true;
    }
};

// 218113 - Invisible Bunny (Burrow 01, DNT), the credit points of chapter 2 that a client resolves with its own
// action buttons and the Earthcrawl Mines scenario (map 2680), neither of which this server carries. A
// player standing within range of the point on its quest is credited, in the order the quest's objectives are
// sequenced; the spawn's StringId names the point.
//  - earthcrawl_entrance (Isle of Dorn 38.55,73.93): the stand-in for the missing Earthcrawl Mines delve (78464): once
//    the supplies are open, entering, completing the delve objectives and finding the treasure are credited.
//  - cinderbrew_burrow_1..4 (79721): the Bottle of Cinderbrew's throw into the tutorial burrow, then the three burrows
//    it collapses (each also credits its hidden Burrow 0N objective).
//  - alleria_check (79701): "Check up on Alleria Windrunner".
struct npc_chapter2_credit_point : public ScriptedAI
{
    npc_chapter2_credit_point(Creature* creature) : ScriptedAI(creature), _scanTimer(500) { }

    void UpdateAI(uint32 diff) override
    {
        if (_scanTimer > diff)
        {
            _scanTimer -= diff;
            return;
        }
        _scanTimer = 500;

        using namespace FourthSeat;
        if (me->HasStringId("earthcrawl_entrance"))
        {
            for (Player* player : PlayersNear(20.0f, Quests::DelveIntoTheEarth))
                if (CreditDone(player, Quests::DelveIntoTheEarth, Credits::SuppliesOpened))
                {
                    CreditCriteriaTree(player, Quests::DelveIntoTheEarth, Credits::DelveEnteredTree);
                    player->KilledMonsterCredit(Credits::DelveObjectives, me->GetGUID());
                    CreditCriteriaTree(player, Quests::DelveIntoTheEarth, Credits::DelveTreasureTree);
                }
        }
        else if (me->HasStringId("alleria_check"))
        {
            for (Player* player : PlayersNear(15.0f, Quests::TheCavalryIsHere))
                player->KilledMonsterCredit(Credits::AlleriaChecked, me->GetGUID());
        }
        else if (me->HasStringId("cinderbrew_burrow_1"))
        {
            for (Player* player : PlayersNear(8.0f, Quests::FireInTheHole))
                player->KilledMonsterCredit(Credits::CinderbrewThrown, me->GetGUID());
        }
        else if (me->HasStringId("cinderbrew_burrow_2") || me->HasStringId("cinderbrew_burrow_3") || me->HasStringId("cinderbrew_burrow_4"))
        {
            uint32 const hidden = me->HasStringId("cinderbrew_burrow_2") ? Credits::Burrow01
                : me->HasStringId("cinderbrew_burrow_3") ? Credits::Burrow02 : Credits::Burrow03;
            for (Player* player : PlayersNear(8.0f, Quests::FireInTheHole))
                if (CreditDone(player, Quests::FireInTheHole, Credits::CinderbrewThrown) && !CreditDone(player, Quests::FireInTheHole, hidden))
                {
                    player->KilledMonsterCredit(Credits::BurrowCollapsed, me->GetGUID());
                    player->KilledMonsterCredit(hidden, me->GetGUID());
                }
        }
    }

private:
    /// The players on \a questId within \a range (2D: the points stand on ground a cliff or a mine shaft separates in
    /// height from the walkable approach).
    std::list<Player*> PlayersNear(float range, uint32 questId)
    {
        std::list<Player*> players = FourthSeat::PlayersOnQuest(me, range + 40.0f, questId);
        players.remove_if([this, range](Player* player) { return player->GetExactDist2d(me) > range; });
        return players;
    }

    uint32 _scanTimer;
};

namespace LanternForging
{
    enum Data : uint32
    {
        QuestForgingOfMemories  = 79336,
        CreditStarted           = 208282,
        CreditForged            = 208283,
        NpcKorgran              = 216169,
        GameObjectOre           = 421719,
        GameObjectChargedCore   = 421720,
        SayAskOre               = 0,
        SayAskChargedCore       = 1
    };

    constexpr float SearchRange = 40.0f;
}

// Ore Barrel and Charged Core: the materials the player hands to Korgran. A handed material stays used for that player
// until the object's respawn time runs out (per-player goober state), which is the only record of it.
struct go_isle_of_dorn_forging_material : public GameObjectAI
{
    go_isle_of_dorn_forging_material(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace LanternForging;

        // Returning true ends the use before the object's per-player state is spent.
        if (player->GetQuestStatus(QuestForgingOfMemories) != QUEST_STATUS_INCOMPLETE
            || !FourthSeat::CreditDone(player, QuestForgingOfMemories, CreditStarted)
            || FourthSeat::CreditDone(player, QuestForgingOfMemories, CreditForged))
            return true;

        bool const isOre = me->GetEntry() == GameObjectOre;
        GameObject const* other = me->FindNearestGameObject(isOre ? GameObjectChargedCore : GameObjectOre, SearchRange);
        if (other && other->GetGoStateFor(player->GetGUID()) == GO_STATE_ACTIVE)
        {
            player->KilledMonsterCredit(CreditForged, me->GetGUID());
            return false;
        }

        if (me->GetGoStateFor(player->GetGUID()) == GO_STATE_ACTIVE)
            return true;

        if (Creature* korgran = me->FindNearestCreature(NpcKorgran, SearchRange))
            korgran->AI()->Talk(isOre ? SayAskChargedCore : SayAskOre, player);

        return false;
    }
};

namespace TheRookery
{
    static constexpr uint32 MapId = 2648;
    static constexpr Difficulty FollowerDifficulty = Difficulty(205);
}

// 222177 - Baelgrim, outside the Stormperch (80022 "Calling the Stormriders")
// The SmartAI gives the credits and the teleport; a player without a group enters the follower difficulty.
struct npc_baelgrim_calling_the_stormriders : public SmartAI
{
    npc_baelgrim_calling_the_stormriders(Creature* creature) : SmartAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        if (!player->GetGroup())
            player->SetDungeonDifficultyID(TheRookery::FollowerDifficulty);
        return SmartAI::OnGossipSelect(player, menuId, gossipListId);
    }
};

// The follower difficulty ends with the visit: no player selects it for another dungeon.
class player_the_rookery_follower_difficulty : public PlayerScript
{
public:
    player_the_rookery_follower_difficulty() : PlayerScript("player_the_rookery_follower_difficulty") { }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != TheRookery::MapId && player->GetDungeonDifficultyID() == TheRookery::FollowerDifficulty)
            player->SetDungeonDifficultyID(DIFFICULTY_NORMAL);
    }
};

void AddSC_zone_isle_of_dorn()
{
    // Conversation
    RegisterConversationAI(conversation_natalia_pearces_accept_precious_gems);
    RegisterConversationAI(conversation_natalia_pearces_complete_precious_gems);

    // The beach chain after the War Within intro skip
    RegisterGameObjectAI(go_isle_of_dorn_crash_survivor_aid);
    RegisterCreatureAI(npc_isle_of_dorn_polymorphed_victim);
    RegisterCreatureAI(npc_isle_of_dorn_damaged_arcane_relic);
    RegisterCreatureAI(npc_magni_secure_the_beach);
    RegisterCreatureAI(npc_queensguard_zirix);

    // Chapter 2 "Coreway and the Fourth Seat"
    RegisterCreatureAI(npc_adelgonn_find);
    RegisterCreatureAI(npc_injured_earthen_echoes);
    RegisterCreatureAI(npc_findorn_pick_up);
    RegisterCreatureAI(npc_findorn_in_the_pool);
    RegisterCreatureAI(npc_ebona_assess);
    RegisterCreatureAI(npc_brann_earthcrawl_mines);
    RegisterGameObjectAI(go_explorers_league_supplies);
    RegisterCreatureAI(npc_chapter2_credit_point);

    // The lantern forging
    RegisterGameObjectAI(go_isle_of_dorn_forging_material);

    // Calling the Stormriders
    RegisterCreatureAI(npc_baelgrim_calling_the_stormriders);
    new player_the_rookery_follower_difficulty();
}
