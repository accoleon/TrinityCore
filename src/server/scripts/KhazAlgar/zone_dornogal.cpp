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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellDefines.h"
#include "TemporarySummon.h"

#include <unordered_set>

enum TheExpeditionAwaitsData
{
    NPC_CHIEF_OFFICER_HAMMERFLANGE  = 236055,
    NPC_GREASMONKEY_SURVEYOR        = 234986,
    NPC_ZEPPELIN_ENGINEER           = 234231
};

// 27051 - Conversation
class conversation_dawn_accept_the_expedition_awaits : public ConversationAI
{
public:
    using ConversationAI::ConversationAI;

    void OnCreate(Unit* creator) override
    {
        if (Creature* hammerflangeObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_CHIEF_OFFICER_HAMMERFLANGE, .IgnorePhases = true }))
            hammerflangeObject->SummonPersonalClone(hammerflangeObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        if (Creature* surveyorObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_GREASMONKEY_SURVEYOR, .IgnorePhases = true }))
            surveyorObject->SummonPersonalClone(surveyorObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        if (Creature* engineerObject = GetClosestCreatureWithOptions(creator, 15.0f, { .CreatureId = NPC_ZEPPELIN_ENGINEER, .IgnorePhases = true }))
            engineerObject->SummonPersonalClone(engineerObject->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN, 0s, 0, 0, creator->ToPlayer());

        conversation->Start();
    }
};

// The Vault of Memory sub-chain of the War Within campaign: 83271 "There's Always Another Secret" ->
// 83286 "What's Hidden Beneath Dornogal" -> 83315 "Preparing for the Unknown".
namespace VaultOfMemory
{
    namespace Quests
    {
        static constexpr uint32 AlwaysAnotherSecret        = 83271;
        static constexpr uint32 HiddenBeneathDornogal      = 83286;
    }

    namespace Credits
    {
        static constexpr uint32 WaygateActivated            = 226017;   // 83271 StorageIndex 0
        static constexpr uint32 TalkToDagran                = 226010;   // 83271 StorageIndex 1
        static constexpr uint32 WaygateUsed                 = 226020;   // 83271 StorageIndex 2
    }

    namespace Spells
    {
        static constexpr uint32 TeleportToTheArchives       = 454773;   // 252 TELEPORT_UNITS to spell_target_position
        static constexpr uint32 PuzzleSolvedCredit          = 455150;   // 90 KILL_CREDIT 226107
    }

    namespace Gossip
    {
        static constexpr uint32 MenuDagran                  = 90531;
        static constexpr int32 OptionImReady                = 122851;
        static constexpr uint32 MenuDeactivatedWaygate      = 90532;
        static constexpr int32 OptionTapTheWaygate          = 122852;
        static constexpr uint32 MenuCentralArchivesConsole  = 35273;    // gameobject_template 453747 Data19
        static constexpr int32 OptionRestartTheConsole      = 122926;
    }

    namespace Conversations
    {
        static constexpr uint32 BrintheValidatedDestination = 905312;   // ConversationLine 71102 / broadcast 266594
        static constexpr uint32 DagranItWorks               = 905313;   // ConversationLine 71108 / broadcast 266599
    }

    /// The offered option \a gossipListId of \a menuId is the one with GossipOptionID \a optionId.
    static bool IsSelectedOption(Player* player, uint32 menuId, uint32 gossipListId, uint32 expectedMenuId, int32 optionId)
    {
        if (menuId != expectedMenuId)
            return false;
        GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        return item && item->GossipOptionID == optionId;
    }

    /// The objective crediting \a creditEntry is done: true once the quest is rewarded (it has left the quest log and
    /// its slot), false while it is not in the log.
    static bool HasObjectiveCredit(Player* player, uint32 questId, uint32 creditEntry)
    {
        if (player->GetQuestRewardStatus(questId))
            return true;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        uint16 const slot = player->FindQuestSlot(questId);
        if (!quest || slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == creditEntry)
                return player->IsQuestObjectiveComplete(slot, quest, objective);
        return false;
    }
}

// 217859 - Dagran Thaurissan II (The Archive, Dornogal)
struct npc_dagran_thaurissan_ii_archive : public ScriptedAI
{
    npc_dagran_thaurissan_ii_archive(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuDagran, Gossip::OptionImReady))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Credits::TalkToDagran, me->GetGUID());
        // Speaker Brinthe answers from the Archive's console: "I have validated a destination for the teleporter..."
        Conversation::CreateConversation(Conversations::BrintheValidatedDestination, player, *player, player->GetGUID());
        return true;
    }
};

// 453194 - Deactivated Waygate (The Archive, Dornogal)
// The first use offers "<Gently tap the center of the waypoint.>", which activates the waygate (226017); once it is
// active, a use casts 454773 Teleport to the Archives (MA) on the player and counts as 226020 "Waygate used".
struct go_dornogal_deactivated_waygate : public GameObjectAI
{
    go_dornogal_deactivated_waygate(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace VaultOfMemory;
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) == QUEST_STATUS_NONE
            || !HasObjectiveCredit(player, Quests::AlwaysAnotherSecret, Credits::WaygateActivated))
        {
            player->PrepareGossipMenu(me, Gossip::MenuDeactivatedWaygate, true);
            player->SendPreparedGossip(me);
            return true;
        }

        if (player->CastSpell(player, Spells::TeleportToTheArchives, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID())) == SPELL_CAST_OK
            && player->GetQuestStatus(Quests::AlwaysAnotherSecret) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(Credits::WaygateUsed, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuDeactivatedWaygate, Gossip::OptionTapTheWaygate))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::AlwaysAnotherSecret) != QUEST_STATUS_INCOMPLETE)
            return true;

        player->KilledMonsterCredit(Credits::WaygateActivated, me->GetGUID());
        // Dagran: "It works! Oh, I hope it's more books or gems... Let's go!"
        Conversation::CreateConversation(Conversations::DagranItWorks, player, *player, player->GetGUID());
        return true;
    }
};

// 453747 - Central Archives Console (Vault of Memory)
// The orb puzzle is a client UI; the server side is the gossip option and the puzzle's credit spell.
struct go_central_archives_console : public GameObjectAI
{
    go_central_archives_console(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        using namespace VaultOfMemory;
        if (!IsSelectedOption(player, menuId, gossipListId, Gossip::MenuCentralArchivesConsole, Gossip::OptionRestartTheConsole))
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::HiddenBeneathDornogal) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, Spells::PuzzleSolvedCredit, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(me->GetGUID()));
        return true;
    }
};

// The War Within intro skip's arrival in Dornogal and the Isle of Dorn beach chain's Dornogal half:
// 83543 "Adventuring in Khaz Algar" (the Scouting Map), 78534 "To Dornogal", 78535 "They Come from Below",
// 78536 "Impossible Odds".
namespace DornogalArrival
{
    namespace Quests
    {
        static constexpr uint32 AdventuringInKhazAlgar  = 83543;
        static constexpr uint32 ToDornogal              = 78534;
        static constexpr uint32 TheyComeFromBelow       = 78535;
        static constexpr uint32 ImpossibleOdds          = 78536;
    }

    namespace Credits
    {
        static constexpr uint32 ZoneChosen              = 227038;   // 83543 StorageIndex 0 (the Scouting Map's own entry)
        static constexpr uint32 DornogalReached         = 222003;   // 78534 "Meet Baelgrim in Dornogal"
        static constexpr uint32 LokrenMounted           = 216616;   // 78535 StorageIndex 2
        static constexpr uint32 SmallNerubian           = 216603;   // 78535 progress bar, 25
        static constexpr uint32 LargeNerubian           = 216604;   // 78535 progress bar, 13
        static constexpr uint32 XSmallNerubian          = 218092;   // 78535 progress bar, 50
        static constexpr uint32 FlightActive            = 219729;   // 78535 hidden
        static constexpr uint32 RegroupWithBaelgrim     = 219753;   // 78535 StorageIndex 5
        static constexpr uint32 SceneStarted            = 216969;   // 78536 "Speak to Thrall"
        static constexpr uint32 SceneEnded              = 219844;   // 78536 hidden
    }

    static constexpr int32 OptionWhatIsThePlan          = 121391;
    static constexpr uint32 ZoneQuests[] = { 83548, 83550, 83551, 83552 };

    /// Where Lokren's flight over Dornogal sets its rider down: beside Baelgrim 217852 (Dornogal 36.20,64.23).
    static Position const LokrenLanding = { 2396.5f, -2295.5f, 163.0f, 0.3f };

    /// The players within \a range of \a me with \a questId in progress.
    static std::list<Player*> PlayersOnQuest(Creature* me, float range, uint32 questId)
    {
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, range);
        players.remove_if([questId](Player* player) { return player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE; });
        return players;
    }
}

// 227038 - Scouting Map (Dornogal, Foundation Hall): taking one of its four zone quests is the zone choice of 83543.
struct npc_dornogal_scouting_map : public ScriptedAI
{
    npc_dornogal_scouting_map(Creature* creature) : ScriptedAI(creature) { }

    void OnQuestAccept(Player* player, Quest const* quest) override
    {
        using namespace DornogalArrival;
        if (std::ranges::find(ZoneQuests, quest->GetQuestId()) != std::end(ZoneQuests)
            && player->GetQuestStatus(Quests::AdventuringInKhazAlgar) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(Credits::ZoneChosen, me->GetGUID());
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 216628 - Baelgrim on the Dornogal wall: "Meet Baelgrim in Dornogal" (78534) on arrival.
struct npc_baelgrim_dornogal_wall : public ScriptedAI
{
    npc_baelgrim_dornogal_wall(Creature* creature) : ScriptedAI(creature), _scanTimer(1000) { }

    void UpdateAI(uint32 diff) override
    {
        using namespace DornogalArrival;
        if (_scanTimer > diff)
        {
            _scanTimer -= diff;
            return;
        }
        _scanTimer = 1000;
        for (Player* player : PlayersOnQuest(me, 20.0f, Quests::ToDornogal))
            player->KilledMonsterCredit(Credits::DornogalReached, me->GetGUID());
    }

private:
    uint32 _scanTimer;
};

// 212696 - Lokren: the Stormrook carries its rider over Dornogal against the nerubian invaders (78535). The
// vehicle flight and its action bar have no data on this server: the click credits the mount, the flight and the
// progress bar's invaders, and the flight ends beside Baelgrim 217852, where "Regroup with Baelgrim" is credited.
struct npc_lokren_they_come_from_below : public ScriptedAI
{
    npc_lokren_they_come_from_below(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        using namespace DornogalArrival;
        Player* player = clicker->ToPlayer();
        if (!player || player->GetQuestStatus(Quests::TheyComeFromBelow) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(Credits::LokrenMounted, me->GetGUID());
        player->KilledMonsterCredit(Credits::FlightActive, me->GetGUID());
        for (uint32 i = 0; i < 25; ++i)
            player->KilledMonsterCredit(Credits::SmallNerubian);
        for (uint32 i = 0; i < 13; ++i)
            player->KilledMonsterCredit(Credits::LargeNerubian);
        for (uint32 i = 0; i < 50; ++i)
            player->KilledMonsterCredit(Credits::XSmallNerubian);
        player->NearTeleportTo(LokrenLanding);
    }
};

// 217852 - Baelgrim (Dornogal): "Regroup with Baelgrim" (78535) on arrival.
struct npc_baelgrim_dornogal_regroup : public ScriptedAI
{
    npc_baelgrim_dornogal_regroup(Creature* creature) : ScriptedAI(creature), _scanTimer(1000) { }

    void UpdateAI(uint32 diff) override
    {
        using namespace DornogalArrival;
        if (_scanTimer > diff)
        {
            _scanTimer -= diff;
            return;
        }
        _scanTimer = 1000;
        for (Player* player : PlayersOnQuest(me, 20.0f, Quests::TheyComeFromBelow))
            player->KilledMonsterCredit(Credits::RegroupWithBaelgrim, me->GetGUID());
    }

private:
    uint32 _scanTimer;
};

// 219757 - Thrall (Dornogal): "What is the plan?" is "Speak to Thrall" (78536).
struct npc_thrall_impossible_odds : public ScriptedAI
{
    npc_thrall_impossible_odds(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace DornogalArrival;
        GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        if (!item || item->GossipOptionID != OptionWhatIsThePlan)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestStatus(Quests::ImpossibleOdds) != QUEST_STATUS_INCOMPLETE)
            return true;
        player->KilledMonsterCredit(Credits::SceneStarted, me->GetGUID());
        player->KilledMonsterCredit(Credits::SceneEnded, me->GetGUID());
        return true;
    }
};

// Chapter 2 of the Isle of Dorn story, "Coreway and the Fourth Seat": 78460 "Hypocenter", 78468 "The Archive",
// 78457 "Stones of Dornogal", 78459 "State of the Union", 78461 "The Fourth Seat" (Dornogal half). The quests'
// MONSTER objectives are credit entries (Kill Credit [DNT]); every credit names its source guid because the
// quests carry QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY.
namespace CorewayStory
{
    namespace Quests
    {
        static constexpr uint32 Hypocenter          = 78460;
        static constexpr uint32 TheArchive          = 78468;
        static constexpr uint32 StonesOfDornogal    = 78457;
        static constexpr uint32 StateOfTheUnion     = 78459;
        static constexpr uint32 TheFourthSeat       = 78461;
    }

    namespace Credits
    {
        static constexpr uint32 EarthenRescued      = 214868;   // 78460 "Earthen rescued and hazards cleared", 8
        static constexpr uint32 GemDeposited        = 219880;   // 78468 "Memory gem deposited in Archival Repository"
        static constexpr uint32 CodexUsed           = 222335;   // 78468 "Prismatic Codex used to view memory gem"
        static constexpr uint32 PeacekeeperAsked    = 224005;   // 78457
        static constexpr uint32 BreemSpoken         = 215086;   // 78457
        static constexpr uint32 RoneshSpoken        = 215087;   // 78457
        static constexpr uint32 BrannSpoken         = 222017;   // 78457
        static constexpr uint32 MerrixSpoken        = 215088;   // 78459
        static constexpr uint32 TeleporterUsed      = 215090;   // 78461
        static constexpr uint32 RegroupWithBaelgrim = 216071;   // 78461 "Regroup with Baelgrim at the top of Foundation Hall"
    }

    namespace Options
    {
        static constexpr int32 ProfessionTrainer    = 122786;
        static constexpr int32 BreemSignet          = 120909;
        static constexpr int32 RoneshSignet         = 120913;
        static constexpr int32 BrannMadeIt          = 122129;
        static constexpr int32 CouncilOfDornogal    = 122305;
    }

    /// Foundation Hall's roof beside the Earthen Teleporter 441897 (Dornogal 40.68,28.37), where Baelgrim waits.
    static Position const FoundationHallRoof = { 2902.8f, -2387.6f, 493.4f, 3.1f };
    /// The floor of Foundation Hall beside the Earthen Teleporter 415760.
    static Position const FoundationHallFloor = { 2984.0f, -2388.7f, 266.3f, 3.1f };

    static bool IsOption(Player* player, uint32 gossipListId, int32 optionId)
    {
        GossipMenuItem const* item = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        return item && item->GossipOptionID == optionId;
    }


    /// The players that have already credited one object or creature: a shared spawn is clicked once per player.
    struct PlayersCredited
    {
        bool First(Player* player) { return _players.insert(player->GetGUID()).second; }

    private:
        std::unordered_set<ObjectGuid> _players;
    };

    static bool InProgress(Player* player, uint32 questId)
    {
        return player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    }
}

// 216985, 219992, 219993 - Coreway Workers (78460): the click frees the worker, once per player.
struct npc_coreway_worker_hypocenter : public ScriptedAI
{
    npc_coreway_worker_hypocenter(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool /*spellClickHandled*/) override
    {
        using namespace CorewayStory;
        Player* player = clicker->ToPlayer();
        if (!player || !InProgress(player, Quests::Hypocenter) || !_credited.First(player))
            return;
        player->KilledMonsterCredit(Credits::EarthenRescued, me->GetGUID());
    }

private:
    CorewayStory::PlayersCredited _credited;
};

// 415587, 421552, 421554 - Coreway Rubble (78460): clearing it is a credit of 214868, once per player.
struct go_coreway_rubble : public GameObjectAI
{
    go_coreway_rubble(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace CorewayStory;
        if (InProgress(player, Quests::Hypocenter) && _credited.First(player))
            player->KilledMonsterCredit(Credits::EarthenRescued, me->GetGUID());
        return true;
    }

private:
    CorewayStory::PlayersCredited _credited;
};

// 433084 - Dead Earthen (78460): a chest holding the Earthen Memory Gem; opening it frees the earthen under the rubble.
struct go_dead_earthen_memory_gem : public GameObjectAI
{
    go_dead_earthen_memory_gem(GameObject* go) : GameObjectAI(go) { }

    void OnLootStateChanged(uint32 state, Unit* unit) override
    {
        using namespace CorewayStory;
        Player* player = unit ? unit->ToPlayer() : nullptr;
        if (state == GO_ACTIVATED && player && InProgress(player, Quests::Hypocenter))
            player->KilledMonsterCredit(Credits::EarthenRescued, me->GetGUID());
    }
};

// 432948 - Archival Repository (78468): depositing the Memory Gem. The Prismatic Codex's view of the gem is an action
// button the client builds from data this server does not carry, so its credit comes with the deposit.
struct go_archival_repository_deposit : public GameObjectAI
{
    go_archival_repository_deposit(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace CorewayStory;
        if (InProgress(player, Quests::TheArchive))
        {
            player->KilledMonsterCredit(Credits::GemDeposited, me->GetGUID());
            player->KilledMonsterCredit(Credits::CodexUsed, me->GetGUID());
        }
        return true;
    }
};

// 219014 - Oathsworn Peacekeeper (the guide's `Profession Trainer` option 122786 of 78457).
struct npc_oathsworn_peacekeeper_profession_trainer : public ScriptedAI
{
    npc_oathsworn_peacekeeper_profession_trainer(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace CorewayStory;
        if (!IsOption(player, gossipListId, Options::ProfessionTrainer))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::StonesOfDornogal))
            player->KilledMonsterCredit(Credits::PeacekeeperAsked, me->GetGUID());
        return true;
    }
};

// 212369 Breem, 212370 Ronesh, 206017 Brann Bronzebeard (78457): the Councilward's Signet introductions and Brann's
// greeting.
struct npc_dornogal_signet_introduction : public ScriptedAI
{
    npc_dornogal_signet_introduction(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace CorewayStory;
        uint32 credit = 0;
        if (IsOption(player, gossipListId, Options::BreemSignet))
            credit = Credits::BreemSpoken;
        else if (IsOption(player, gossipListId, Options::RoneshSignet))
            credit = Credits::RoneshSpoken;
        else if (IsOption(player, gossipListId, Options::BrannMadeIt))
            credit = Credits::BrannSpoken;
        else
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::StonesOfDornogal))
            player->KilledMonsterCredit(credit, me->GetGUID());
        return true;
    }
};

// 223728 - Auditor Balwurz (78457): speaking to him is the TALKTO objective.
struct npc_auditor_balwurz_talk : public ScriptedAI
{
    npc_auditor_balwurz_talk(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipHello(Player* player) override
    {
        if (CorewayStory::InProgress(player, CorewayStory::Quests::StonesOfDornogal))
            player->TalkedToCreature(me->GetEntry(), me->GetGUID());
        return false;
    }
};

// 217861 - Merrix (Foundation Hall): "Tell me about the Council of Dornogal." is "Speak to Merrix" (78459).
struct npc_merrix_council_of_dornogal : public ScriptedAI
{
    npc_merrix_council_of_dornogal(Creature* creature) : ScriptedAI(creature) { }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        using namespace CorewayStory;
        if (!IsOption(player, gossipListId, Options::CouncilOfDornogal))
            return false;
        CloseGossipMenuFor(player);
        if (InProgress(player, Quests::StateOfTheUnion))
            player->KilledMonsterCredit(Credits::MerrixSpoken, me->GetGUID());
        return true;
    }
};

// 415760 - Earthen Teleporter (Foundation Hall floor): the ride up to the hall's roof. The ride is a client scene
// this server does not carry: the use credits the teleporter, sets the player down on the roof beside Baelgrim
// (Dornogal 40.68,28.37) and credits the regroup there.
struct go_earthen_teleporter_foundation_hall : public GameObjectAI
{
    go_earthen_teleporter_foundation_hall(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        using namespace CorewayStory;
        if (!InProgress(player, Quests::TheFourthSeat))
            return true;
        player->KilledMonsterCredit(Credits::TeleporterUsed, me->GetGUID());
        player->NearTeleportTo(FoundationHallRoof);
        player->KilledMonsterCredit(Credits::RegroupWithBaelgrim, me->GetGUID());
        return true;
    }
};

// 441897 - Earthen Teleporter (Foundation Hall roof): the ride back down to the hall's floor.
struct go_earthen_teleporter_foundation_roof : public GameObjectAI
{
    go_earthen_teleporter_foundation_roof(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        player->NearTeleportTo(CorewayStory::FoundationHallFloor);
        return true;
    }
};

void AddSC_zone_dornogal()
{
    // Conversation
    RegisterConversationAI(conversation_dawn_accept_the_expedition_awaits);

    // Vault of Memory
    RegisterCreatureAI(npc_dagran_thaurissan_ii_archive);
    RegisterGameObjectAI(go_dornogal_deactivated_waygate);
    RegisterGameObjectAI(go_central_archives_console);

    // The War Within intro skip's Dornogal arrival and the beach chain's Dornogal half
    RegisterCreatureAI(npc_dornogal_scouting_map);
    RegisterCreatureAI(npc_baelgrim_dornogal_wall);
    RegisterCreatureAI(npc_lokren_they_come_from_below);
    RegisterCreatureAI(npc_baelgrim_dornogal_regroup);
    RegisterCreatureAI(npc_thrall_impossible_odds);

    // Chapter 2 "Coreway and the Fourth Seat"
    RegisterCreatureAI(npc_coreway_worker_hypocenter);
    RegisterGameObjectAI(go_coreway_rubble);
    RegisterGameObjectAI(go_dead_earthen_memory_gem);
    RegisterGameObjectAI(go_archival_repository_deposit);
    RegisterCreatureAI(npc_oathsworn_peacekeeper_profession_trainer);
    RegisterCreatureAI(npc_dornogal_signet_introduction);
    RegisterCreatureAI(npc_auditor_balwurz_talk);
    RegisterCreatureAI(npc_merrix_council_of_dornogal);
    RegisterGameObjectAI(go_earthen_teleporter_foundation_hall);
    RegisterGameObjectAI(go_earthen_teleporter_foundation_roof);
}
