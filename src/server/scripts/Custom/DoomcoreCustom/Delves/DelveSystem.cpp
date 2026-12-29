/*
 * DoomCore Scripts - Delve System
 * Handles entry NPC (gossip-based tier selection), exit GO (CMSG_DELVE_TELEPORT_OUT),
 * and DelveData UpdateField management.
 *
 * The "Enter Delve" NPC (212407) uses a standard SMSG_GOSSIP_MESSAGE with 11
 * tier options.  The client renders the tier-selection UI when it receives a
 * gossip menu whose addon has a non-zero LfgDungeonsID.  After the menu is
 * shown the client also fires CMSG_REQUEST_PARTY_ELIGIBILITY_FOR_DELVE_TIERS
 * which the handler in DelveHandler.cpp answers.
 *
 * Routing: NPC entry 212407 is shared across all delves. Each spawn has a
 * different GossipMenuID set via gossip_menu_addon SQL. OnGossipHello reads
 * the creature's DB gossip menu ID and looks up the correct DelveInfo.
 */

#include "DelveData.h"
#include "DelvePackets.h"
#include "ScriptHelpers.h"
#include "ScriptMgr.h"
#include "Creature.h"
#include "DBCEnums.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "InstanceScenario.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScenarioMgr.h"
#include "SeasonCrests.h"
#include "WeeklyRewards.h"
#include "WorldSession.h"

void TransitionDelveToRewardScenario(InstanceMap* instanceMap, uint32 tierIndex)
{
    DelveInfo const* info = GetDelveInfoByMap(instanceMap->GetId());
    if (!info)
        return;

    TC_LOG_DEBUG("scripts.delve", "Delve map {} instance {}: transitioning to reward scenario {}", instanceMap->GetId(),
        instanceMap->GetInstanceId(), info->RewardScenarioId);

    if (InstanceScenario* rewardScenario = sScenarioMgr->CreateInstanceScenario(instanceMap, info->RewardScenarioId))
        instanceMap->SetInstanceScenario(rewardScenario);
    else
        TC_LOG_ERROR("scripts.delve", "Delve map {}: failed to create reward scenario {}", instanceMap->GetId(), info->RewardScenarioId);

    sWeeklyRewardMgr->OnDelveCompleted(instanceMap, tierIndex + 1);
    sSeasonCrestMgr->OnDelveCompleted(instanceMap, tierIndex + 1);
}

enum DelveSystemConsts
{
    SENDER_DELVE_TIER = 1,

    // Void Walk With Me (86636): the story visit of The Shadow Enclave
    QUEST_VOID_WALK_WITH_ME             = 86636,
    OBJECTIVE_SELECT_COMBAT_ROLE        = 472362,
    MENU_SHADOW_ENCLAVE_STORY           = 10212407,
    NPC_TEXT_SHADOW_ENCLAVE             = 10212407,
};

// The delve a fog wall NPC leads to. All spawns share one template and its gossip menu, so the delve whose overworld exit is
// nearest is taken first and the menu only for a spawn away from every exit.
static DelveInfo const* FindDelveInfoFor(Creature const* fogWall)
{
    if (DelveInfo const* info = GetDelveInfoByMap(fogWall->GetMapId()))
        return info;

    DelveInfo const* nearest = nullptr;
    float nearestYd = 200.0f;
    if (fogWall->GetMapId() == 0)
        for (DelveInfo const& info : DELVE_TABLE)
            if (float const yd = fogWall->GetExactDist2d(info.ExitX, info.ExitY); yd < nearestYd)
            {
                nearest = &info;
                nearestYd = yd;
            }
    return nearest ? nearest : GetDelveInfoByGossipMenu(fogWall->GetGossipMenuId());
}

class npc_enter_delve : public CreatureScript
{
public:
    npc_enter_delve() : CreatureScript("npc_enter_delve") { }

    struct npc_enter_delveAI : public ScriptedAI
    {
        npc_enter_delveAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            if (!player || !player->GetSession())
                return true;

            uint32 gossipMenuId = me->GetGossipMenuId();
            DelveInfo const* info = FindDelveInfoFor(me);
            if (!info)
            {
                TC_LOG_ERROR("scripts.delve",
                    "npc_enter_delve: No DelveInfo found for GossipMenuID {} / MapID {} on NPC {} (pos {:.1f} {:.1f})",
                    gossipMenuId, me->GetMapId(), me->GetEntry(), me->GetPositionX(), me->GetPositionY());
                return true;
            }

            TC_LOG_DEBUG("scripts.delve", "npc_enter_delve: OnGossipHello - Player {} clicked NPC {} (GossipMenuID {} ? Map {})",
                player->GetName(), me->GetEntry(), gossipMenuId, info->MapId);

            if (info->StoryQuestId)
                return ShowStoryMenu(player, info);

            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->GetGossipMenu().SetMenuId(info->GossipMenuId);

            for (uint32 i = 0; i < MAX_DELVE_TIERS; ++i)
            {
                int32 gossipOptionId = info->FirstTierGossipOptionId - static_cast<int32>(i);
                player->PlayerTalkClass->GetGossipMenu().AddMenuItem(
                    gossipOptionId,                 // gossipOptionId
                    i,                              // orderIndex
                    GossipOptionNpc::None,          // optionNpc
                    TIER_NAMES[i],                  // optionText
                    0,                              // language
                    GossipOptionFlags::None,        // flags
                    {},                             // gossipNpcOptionId
                    0,                              // actionMenuId
                    0,                              // actionPoiId
                    false,                          // boxCoded
                    0,                              // boxMoney
                    "",                             // boxText
                    TIER_SPELL_IDS[i],              // spellId
                    {},                             // overrideIconId
                    SENDER_DELVE_TIER,              // sender
                    i                               // action (tier index)
                );
            }

            // Collect gossip options data
            std::vector<ScriptHelpers::GossipOptionData> options;
            std::vector<std::vector<ScriptHelpers::TreasureItemData>> treasureItems;

            for (uint32 i = 0; i < MAX_DELVE_TIERS; ++i)
            {
                ScriptHelpers::GossipOptionData opt;
                opt.GossipOptionID = info->FirstTierGossipOptionId - static_cast<int32>(i);
                opt.OrderIndex = i;
                opt.Text = TIER_NAMES[i];
                opt.SpellID = TIER_SPELL_IDS[i];
                opt.Status = static_cast<uint8>(GossipOptionStatus::Available);
                options.push_back(opt);

                bool lowTier = (i < 3);
                auto const* previews = lowTier ? TREASURE_3_ITEMS : TREASURE_2_ITEMS;
                uint32 count = lowTier ? 3 : 2;
                
                std::vector<ScriptHelpers::TreasureItemData> items;
                for (uint32 t = 0; t < count; ++t)
                {
                    ScriptHelpers::TreasureItemData item;
                    item.ItemID = previews[t].ItemID;
                    item.Quantity = 1;
                    item.ItemContext = previews[t].ItemContext;
                    items.push_back(item);
                }
                treasureItems.push_back(items);
            }

            player->PlayerTalkClass->GetInteractionData().StartInteraction(
                me->GetGUID(), PlayerInteractionType::Gossip);

            ScriptHelpers::SendGossipMessage(player, me->GetGUID(), info->GossipMenuId, info->LfgDungeonsId, 
                                             info->BroadcastTextId, options, treasureItems);

            TC_LOG_DEBUG("scripts.delve",
                "npc_enter_delve: Gossip tier menu sent (GossipID {}, LfgDungeonsID {}, {} tiers)",
                info->GossipMenuId, info->LfgDungeonsId, MAX_DELVE_TIERS);

            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            if (!player)
                return true;

            CloseGossipMenuFor(player);

            if (gossipListId >= MAX_DELVE_TIERS)
                return true;

            DelveInfo const* const info = FindDelveInfoFor(me);
            if (!info)
            {
                TC_LOG_ERROR("scripts.delve", "npc_enter_delve::OnGossipSelect: No DelveInfo for NPC {} GossipMenuID {}",
                    me->GetEntry(), me->GetGossipMenuId());
                return true;
            }

            // The story visit is the lowest tier, for a player who has its quest.
            if (info->StoryQuestId && (gossipListId || !CanVisitStory(player, info)))
                return true;

            TC_LOG_DEBUG("scripts.delve",
                "npc_enter_delve: Player {} selected Tier {} - teleporting to Map {}",
                player->GetName(), gossipListId + 1, info->MapId);
            player->SendUpdateWorldState(WS_DELVE_TIER, gossipListId + 1);
            player->SendUpdateWorldState(WS_DELVE_IN_DELVE_FLAG, 2);
            player->SendUpdateWorldState(WS_DELVE_MAP_ID, info->MapId);
            player->SendUpdateWorldState(WS_DELVE_TIER_SPELL, TIER_SPELL_IDS[gossipListId]);
            if (info->UnknownWS26903)
                player->SendUpdateWorldState(WS_DELVE_UNKNOWN_26903, info->UnknownWS26903);
            GetPendingDelveEntries()[player->GetGUID()] = { info->MapId, gossipListId };
            player->TeleportTo(info->MapId,
                info->EntryX, info->EntryY, info->EntryZ, info->EntryO,
                TELE_TO_SEAMLESS);

            return true;
        }

    private:
        // The quest taken, or complete and not turned in: a player who left goes back in.
        static bool CanVisitStory(Player const* player, DelveInfo const* info)
        {
            QuestStatus const status = player->GetQuestStatus(info->StoryQuestId);
            return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
        }

        // A plain gossip option in place of the tier selection: the delve holds creatures for a solo visit only.
        bool ShowStoryMenu(Player* player, DelveInfo const* info)
        {
            InitGossipMenuFor(player, MENU_SHADOW_ENCLAVE_STORY);
            if (CanVisitStory(player, info))
                AddGossipItemFor(player, GossipOptionNpc::None, "Enter The Shadow Enclave.", SENDER_DELVE_TIER, 0);
            SendGossipMenuFor(player, NPC_TEXT_SHADOW_ENCLAVE, me);
            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_enter_delveAI(creature);
    }
};

struct go_leave_delve : public GameObjectAI
{
    go_leave_delve(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (!player)
            return true;
        DelveInfo const* info = GetDelveInfoByMap(player->GetMapId());

        TC_LOG_DEBUG("scripts.delve", "go_leave_delve: Player {} using Leave Delve portal (Map {})",
            player->GetName(), player->GetMapId());

        player->ClearDelveData();

        if (info)
        {
            // Reset entry WorldStates
            player->SendUpdateWorldState(WS_DELVE_TIER, 0);
            player->SendUpdateWorldState(WS_DELVE_IN_DELVE_FLAG, 0);
            player->SendUpdateWorldState(WS_DELVE_MAP_ID, 0);
            player->SendUpdateWorldState(WS_DELVE_TIER_SPELL, 0);
            player->SendUpdateWorldState(WS_DELVE_UNKNOWN_26903, 0);

            // Teleport to overworld entrance seamless = no loading screen :)
            player->TeleportTo(0, info->ExitX, info->ExitY, info->ExitZ, info->ExitO,
                TELE_TO_SEAMLESS);
        }
        else
        {
            // Fallback for unknown delve maps
            if (AreaTriggerTeleport const* at = sObjectMgr->GetGoBackTrigger(player->GetMapId()))
                player->TeleportTo(at->Loc);
            else
                player->TeleportTo(player->m_homebind);
        }

        return true;
    }
};

struct go_delve_campfire : public GameObjectAI
{
    go_delve_campfire(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipHello(Player* player) override
    {
        if (!player)
            return true;

        TC_LOG_DEBUG("scripts.delve", "go_delve_campfire: Player {} interacted with Delve Campfire",
            player->GetName());
        // Cast the campfire eating spell on the player
        me->CastSpell(player, 1272119);

        return true;
    }
};


// npc_valeera_companion - Delve Companion (NPC 248567)
// PlayerCompanionInfo ID 11, DelvesSeasonID 4
// TraitTreeID 1168, TraitSystemID 43, WidgetSetID 1733
// SubTrees: DPS 108, Heal 109, Tank 110
// Clicking her opens SMSG_SHOW_DELVES_COMPANION_CONFIGURATION_UI. The server keeps no trait config for her, so the role that
// Void Walk With Me asks for is chosen from her gossip menu: each option carries the spell of a role.
struct npc_valeera_companion : public ScriptedAI
{
    npc_valeera_companion(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    bool OnGossipHello(Player* player) override
    {
        if (!player || !player->GetSession())
            return true;

        // The quest's open role choice: the gossip menu of the world data.
        if (player->GetQuestStatus(QUEST_VOID_WALK_WITH_ME) == QUEST_STATUS_INCOMPLETE
            && !player->IsQuestObjectiveComplete(QUEST_VOID_WALK_WITH_ME, OBJECTIVE_SELECT_COMBAT_ROLE))
            return false;

        TC_LOG_DEBUG("scripts.delve", "npc_valeera_companion: Player {} opened companion config UI",
            player->GetName());

        // Send companion configuration UI packet
        ScriptHelpers::SendShowDelvesCompanionConfigurationUI(player, 257755); // From sniff - companion TraitConfig ID

        return true;
    }

    bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        GossipMenuItem const* const option = player->PlayerTalkClass->GetGossipMenu().GetItemByIndex(gossipListId);
        Optional<int32> const roleSpell = option ? option->SpellID : Optional<int32>();
        CloseGossipMenuFor(player);

        // The criteria tree of the quest objective counts the aura of the chosen role.
        if (roleSpell)
            player->UpdateCriteria(CriteriaType::GainAura, uint32(*roleSpell));
        return true;
    }
};

void AddSC_delve_system()
{
    new npc_enter_delve();
    RegisterGameObjectAI(go_leave_delve);
    RegisterGameObjectAI(go_delve_campfire);
    RegisterCreatureAI(npc_valeera_companion);
}
