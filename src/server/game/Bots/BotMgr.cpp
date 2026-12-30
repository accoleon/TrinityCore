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

#include "BotCompletionOrders.h"
#include "BotDb.h"
#include "BotAI.h"
#include "BotArchaeologyMgr.h"
#include "BotBoonOrders.h"
#include "BotBurstOrders.h"
#include "BotCombatMetrics.h"
#include "BotEncounter.h"
#include "BotEncounterReport.h"
#include "BotGatherCapacity.h"
#include "BotGearMgr.h"
#include "BotGroupEvent.h"
#include "BotGroupStuckMgr.h"
#include "BotGuideCondition.h"
#include "BotGuideWalkOrders.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotMapTick.h"
#include "BotMgrInternal.h"
#include "BotInstanceLog.h"
#include "BotAfterTankOrders.h"
#include "BotDungeonMgr.h"
#include "BotGuideMgr.h"
#include "BotOutputModel.h"
#include "BotPaceOrders.h"
#include "BotPoolMgr.h"
#include "BotPrepOrders.h"
#include "BotPreyMgr.h"
#include "BotPullChainOrders.h"
#include "BotPullerOrders.h"
#include "BotQuestMgrInternal.h"
#include "BotRotationMgr.h"
#include "BotSpawnIndex.h"
#include "BotRoutePhase.h"
#include "BotSpecMgr.h"
#include "BotStageMgr.h"
#include "BotStrikeOrder.h"
#include "BotTalentMgr.h"
#include "BotTankTools.h"
#include "BotThreatPictures.h"
#include "BotNavLinks.h"
#include "BotInstanceController.h"
#include "BotVendorMgr.h"
#include "BotWakeGate.h"
#include "LFGMgr.h"
#include <future>

namespace
{
    /// The diffs of the world updates since the maps last ran, as `MapManager`'s own timer sums them.
    uint32 g_sinceMapsMs = 0;
    std::atomic<bool> g_settleAsked{ false };
}

bool BotMapTick::Begin(uint32 diff)
{
    g_sinceMapsMs += diff;
    return g_sinceMapsMs >= sWorld->getIntConfig(CONFIG_INTERVAL_MAPUPDATE);
}

void BotMapTick::Ran()
{
    g_sinceMapsMs = 0;
}

void BotMapTick::AskSettle()
{
    g_settleAsked.store(true, std::memory_order_release);
}

bool BotMapTick::TakeSettle()
{
    return g_settleAsked.exchange(false, std::memory_order_acq_rel);
}

namespace
{
    /// Whether `BotMgr::_selfBots` holds any: every bot session asks in every world update, and there is rarely one. Written under its lock.
    std::atomic<bool> g_anySelfBot{ false };

    /// `Bot.Quest.RewardedAtAttach` - quests every bot holds as rewarded from its login on (the retail
    /// account-wide unlocks a bot has no account history for: 79573, the War Within intro skip). A quest already
    /// rewarded or missing from quest_template is left alone; the reward is the core's own record
    /// (Player::SetRewardedQuest), saved with the character, with no XP, money or items.
    void RewardAttachQuests(Player* player)
    {
        std::string const setting = sBotConfig->Quest.RewardedAtAttach;
        for (std::string_view token : Trinity::Tokenize(setting, ',', false))
        {
            while (!token.empty() && std::isspace(static_cast<unsigned char>(token.front())))
                token.remove_prefix(1);
            while (!token.empty() && std::isspace(static_cast<unsigned char>(token.back())))
                token.remove_suffix(1);
            Optional<uint32> const questId = Trinity::StringTo<uint32>(token);
            if (!questId || !*questId)
                continue;
            if (!sObjectMgr->GetQuestTemplate(*questId))
            {
                BotEvent("Pool", "login", "attach_quest").Bot(player).UInt("quest", *questId).Str("result", "no_template").Emit();
                continue;
            }
            if (player->IsQuestRewarded(*questId))
                continue;
            player->SetRewardedQuest(*questId);
            BotEvent("Pool", "login", "attach_quest").Bot(player).UInt("quest", *questId).Str("result", "rewarded").Emit();
        }
    }

    // Trim leading/trailing whitespace and lower-case, so `state goal` is
    // recognised regardless of surrounding spaces or capitalisation.
    std::string TrimAndLower(std::string_view text)
    {
        std::string result(text);
        std::string::size_type begin = result.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos)
            return {};

        std::string::size_type end = result.find_last_not_of(" \t\r\n");
        result = result.substr(begin, end - begin + 1);
        strToLower(result);
        return result;
    }
    /// What a teardown entry's stop call gets from LogoutBot.
    struct BotTeardownContext
    {
        ObjectGuid Guid;
        Player* Bot = nullptr;   // the session's player, still in the world (LogoutPlayer runs after the list)
        bool Shutdown = false;   // the worldserver's own shutdown (`BotMgr::Shutdown`)
    };

    /// One manager's per-bot teardown: its stop call and its count (`CountBotState`: the teardown-tagged
    /// members still holding the guid; `kept` the kept-tagged ones).
    struct BotTeardownEntry
    {
        char const* Manager;
        void (*Stop)(BotTeardownContext const& ctx);
        std::size_t (*Count)(ObjectGuid guid, std::size_t& kept);
    };

    /// The one teardown list `BotMgr::LogoutBot` walks, in this order. Every guid-keyed member a
    /// header tags `// bot-state: teardown <Class>::<Function>` is erased by one of these stops (or a function
    /// one of them calls). Pool stays after Lfg: `BotLfgMgr::StopBot`'s spec restore has run, so
    /// the roster keeps the spec the character is saved with, not the finder's role spec.
    BotTeardownEntry const BOT_TEARDOWN[] =
    {
        { "BotMgr",
            [](BotTeardownContext const& ctx) { sBotMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotMgr->CountBotState(guid, kept); } },
        { "Quest",
            [](BotTeardownContext const& ctx) { sBotQuestMgr->StopBot(ctx.Guid, ctx.Shutdown ? "shutdown" : "logout"); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotQuestMgr->CountBotState(guid, kept); } },
        { "Guide",
            [](BotTeardownContext const& ctx) { sBotGuideMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotGuideMgr->CountBotState(guid, kept); } },
        { "Rotation",
            [](BotTeardownContext const& ctx) { sBotRotationMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotRotationMgr->CountBotState(guid, kept); } },
        { "Spec",
            [](BotTeardownContext const& ctx) { sBotSpecMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotSpecMgr->CountBotState(guid, kept); } },
        { "Talent",
            [](BotTeardownContext const& ctx) { sBotTalentMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotTalentMgr->CountBotState(guid, kept); } },
        { "Gear",
            [](BotTeardownContext const& ctx) { sBotGearMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotGearMgr->CountBotState(guid, kept); } },
        { "Loot",
            [](BotTeardownContext const& ctx) { BotLootMgr::StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return BotLootMgr::CountBotState(guid, kept); } },
        { "Travel",
            [](BotTeardownContext const& ctx) { sBotTravelMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotTravelMgr->CountBotState(guid, kept); } },
        { "Archaeology",
            [](BotTeardownContext const& ctx) { sBotArchaeologyMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotArchaeologyMgr->CountBotState(guid, kept); } },
        { "Prey",
            [](BotTeardownContext const& ctx) { sBotPreyMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotPreyMgr->CountBotState(guid, kept); } },
        { "Lfg",
            [](BotTeardownContext const& ctx) { sBotLfgMgr->StopBot(ctx.Guid, ctx.Shutdown); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotLfgMgr->CountBotState(guid, kept); } },
        { "Dungeon",
            [](BotTeardownContext const& ctx) { sBotDungeonMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotDungeonMgr->CountBotState(guid, kept); } },
        { "Vendor",
            [](BotTeardownContext const& ctx) { sBotVendorMgr->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotVendorMgr->CountBotState(guid, kept); } },
        { "CombatMetrics",
            [](BotTeardownContext const& ctx) { sBotCombatMetrics->StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotCombatMetrics->CountBotState(guid, kept); } },
        { "HealPredict",
            [](BotTeardownContext const& ctx) { sBotHealPredict->Forget(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return sBotHealPredict->CountBotState(guid, kept); } },
        { "Steer",
            [](BotTeardownContext const& ctx) { BotSteer::StopBot(ctx.Guid); },
            [](ObjectGuid guid, std::size_t& kept) { return BotSteer::CountBotState(guid, kept); } },
        { "Stage",
            [](BotTeardownContext const&) {},   // the camera entry is kept on purpose
            [](ObjectGuid guid, std::size_t& kept) { return sBotStageMgr->CountBotState(guid, kept); } },
        { "Pool",
            [](BotTeardownContext const& ctx)
            {
                sBotPoolMgr->MarkBotLogout(ctx.Guid, ctx.Bot ? uint32(ctx.Bot->GetPrimarySpecialization()) : 0,
                    ctx.Bot ? uint32(ctx.Bot->m_activePlayerData->UiChromieTimeExpansionID) : 0,
                    ctx.Bot ? ctx.Bot->GetAverageItemLevel() : 0.0f);
            },
            [](ObjectGuid guid, std::size_t& kept) { return sBotPoolMgr->CountBotState(guid, kept); } },
    };
    /// The `Group.invite.invite` row of a bot's answer to a group invite: `inviter` (the inviting group's
    /// leader, read before the answer), `result` (accepted / ignored), with the join key of the group the bot is in
    /// after it (an invite with no group yet forms one only when it is accepted, so the guid is read afterwards).
    /// Who the invite being answered came from: `.bots invite` sets it to "gm" around the core's invite handler.
    thread_local char const* inviteBy = "bot";

    void EmitInvite(Player* invited, ObjectGuid const& inviterGuid, char const* result)
    {
        Player const* inviter = inviterGuid.IsEmpty() ? nullptr : ObjectAccessor::FindConnectedPlayer(inviterGuid);
        Group const* group = invited->GetGroup();
        BotEvent ev("Group", "invite", "invite");
        ev.Bot(invited).By(inviteBy);
        GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(invited));
        ev.Str("inviter", inviter ? inviter->GetName() : std::string())
            .Str("inviter_guid", inviterGuid.IsEmpty() ? std::string() : inviterGuid.ToString()).Str("result", result).Emit();
    }
    // Names for the core's TransferAbortReason (Map.h), so a refused bot teleport says why.
    char const* TransferAbortReasonName(TransferAbortReason reason)
    {
        switch (reason)
        {
            case TRANSFER_ABORT_NONE: return "TRANSFER_ABORT_NONE";
            case TRANSFER_ABORT_ERROR: return "TRANSFER_ABORT_ERROR";
            case TRANSFER_ABORT_MAX_PLAYERS: return "TRANSFER_ABORT_MAX_PLAYERS";
            case TRANSFER_ABORT_NOT_FOUND: return "TRANSFER_ABORT_NOT_FOUND";
            case TRANSFER_ABORT_TOO_MANY_INSTANCES: return "TRANSFER_ABORT_TOO_MANY_INSTANCES";
            case TRANSFER_ABORT_LOGGING_OUT: return "TRANSFER_ABORT_LOGGING_OUT";
            case TRANSFER_ABORT_ZONE_IN_COMBAT: return "TRANSFER_ABORT_ZONE_IN_COMBAT";
            case TRANSFER_ABORT_INSUF_EXPAN_LVL: return "TRANSFER_ABORT_INSUF_EXPAN_LVL";
            case TRANSFER_ABORT_DIFFICULTY: return "TRANSFER_ABORT_DIFFICULTY";
            case TRANSFER_ABORT_UNIQUE_MESSAGE: return "TRANSFER_ABORT_UNIQUE_MESSAGE";
            case TRANSFER_ABORT_TOO_MANY_REALM_INSTANCES: return "TRANSFER_ABORT_TOO_MANY_REALM_INSTANCES";
            case TRANSFER_ABORT_NEED_GROUP: return "TRANSFER_ABORT_NEED_GROUP";
            case TRANSFER_ABORT_NEED_SERVER: return "TRANSFER_ABORT_NEED_SERVER";
            case TRANSFER_ABORT_TIMEOUT: return "TRANSFER_ABORT_TIMEOUT";
            case TRANSFER_ABORT_BUSY: return "TRANSFER_ABORT_BUSY";
            case TRANSFER_ABORT_REALM_ONLY: return "TRANSFER_ABORT_REALM_ONLY";
            case TRANSFER_ABORT_MAP_NOT_ALLOWED: return "TRANSFER_ABORT_MAP_NOT_ALLOWED";
            case TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE: return "TRANSFER_ABORT_LOCKED_TO_DIFFERENT_INSTANCE";
            case TRANSFER_ABORT_ALREADY_COMPLETED_ENCOUNTER: return "TRANSFER_ABORT_ALREADY_COMPLETED_ENCOUNTER";
            case TRANSFER_ABORT_DIFFICULTY_NOT_FOUND: return "TRANSFER_ABORT_DIFFICULTY_NOT_FOUND";
            case TRANSFER_ABORT_XREALM_ZONE_DOWN: return "TRANSFER_ABORT_XREALM_ZONE_DOWN";
            case TRANSFER_ABORT_SOLO_PLAYER_SWITCH_DIFFICULTY: return "TRANSFER_ABORT_SOLO_PLAYER_SWITCH_DIFFICULTY";
            case TRANSFER_ABORT_NOT_CROSS_FACTION_COMPATIBLE: return "TRANSFER_ABORT_NOT_CROSS_FACTION_COMPATIBLE";
        }
        return "TRANSFER_ABORT_UNKNOWN";
    }

    char const* TeleportStateName(TeleportState state)
    {
        switch (state)
        {
            case TeleportState::NotTeleporting: return "NotTeleporting";
            case TeleportState::Initiated: return "Initiated";
            case TeleportState::DelayedTeleport: return "DelayedTeleport";
            case TeleportState::WaitingForTeleportAck: return "WaitingForTeleportAck";
            case TeleportState::DelayedWorldPort: return "DelayedWorldPort";
            case TeleportState::WaitingForSuspendTokenResponse: return "WaitingForSuspendTokenResponse";
            case TeleportState::WaitingForWorldPortAck: return "WaitingForWorldPortAck";
        }
        return "Unknown";
    }

    // Which gate of Player::TeleportTo refused, in its order, as far as the core exposes it. A short
    // reason token for the event, and the text for the GM's error line. Map::PlayerCannotEnter is asked only for
    // another map: for the bot's own instance map InstanceMap::CannotEnter ABORTs ("already in map").
    void DescribeTeleportRefusal(Player* bot, uint32 mapId, std::string& reason, std::string& detail)
    {
        MapEntry const* entry = sMapStore.LookupEntry(mapId);
        if (!bot->GetSession()->HasPermission(rbac::RBAC_PERM_SKIP_CHECK_DISABLE_MAP) && DisableMgr::IsDisabledFor(DISABLE_TYPE_MAP, mapId, bot))
        {
            reason = "map_disabled";
            detail = "the map is disabled (disables table)";
            return;
        }
        if (bot->GetTeleportState() != TeleportState::NotTeleporting)
        {
            reason = "teleport_state";
            detail = Trinity::StringFormat("the bot is already teleporting (teleport state {})", TeleportStateName(bot->GetTeleportState()));
            return;
        }
        if (entry && !bot->InBattleground() && entry->IsBattlegroundOrArena())
        {
            reason = "battleground_map";
            detail = "the map is a battleground or arena and the bot has no battleground assigned";
            return;
        }
        if (entry && bot->GetSession()->GetExpansion() < entry->Expansion())
        {
            reason = "expansion";
            detail = Trinity::StringFormat("the session's expansion {} is below the map's {} (TRANSFER_ABORT_INSUF_EXPAN_LVL)",
                uint32(bot->GetSession()->GetExpansion()), uint32(entry->Expansion()));
            return;
        }
        if (mapId != bot->GetMapId())
        {
            TransferAbortParams const deny = Map::PlayerCannotEnter(mapId, bot);
            if (deny)
            {
                reason = TransferAbortReasonName(deny.Reason);
                detail = Trinity::StringFormat("{} ({}), arg {}, MapDifficultyXConditionId {}", TransferAbortReasonName(deny.Reason),
                    uint32(deny.Reason), uint32(deny.Arg), deny.MapDifficultyXConditionId);
                return;
            }
        }
        reason = "unknown";
        detail = Trinity::StringFormat("no gate the core exposes explains it (bot on map {}, in world {})", bot->GetMapId(), bot->IsInWorld());
    }
}


char const* GetBotGoalName(BotGoal goal)
{
    switch (goal)
    {
        case BotGoal::Leveling:   return "leveling";
        case BotGoal::Raiding:    return "raiding";
        case BotGoal::Dungeoning: return "dungeoning";
        case BotGoal::PvPing:     return "pvping";
        case BotGoal::Questing:   return "questing";
        case BotGoal::Archaeology: return "archaeology";
        case BotGoal::Prey:       return "prey";
        case BotGoal::None:
        default:                  return "none";
    }
}

Optional<BotGoal> ParseBotGoal(std::string_view text)
{
    std::string const goal = TrimAndLower(text);
    if (goal.empty())
        return {};
    if (goal == "none")
        return BotGoal::None;
    if (goal == "leveling" || goal == "level")
        return BotGoal::Leveling;
    if (goal == "raiding" || goal == "raid")
        return BotGoal::Raiding;
    if (goal == "dungeoning" || goal == "dungeon" || goal == "dungeons")
        return BotGoal::Dungeoning;
    if (goal == "pvping" || goal == "pvp")
        return BotGoal::PvPing;
    if (goal == "questing" || goal == "quest")
        return BotGoal::Questing;
    if (goal == "archaeology" || goal == "arch")
        return BotGoal::Archaeology;
    if (goal == "prey")
        return BotGoal::Prey;
    return {};
}

BotMgr* BotMgr::instance()
{
    static BotMgr instance;
    return &instance;
}

BotMgr::BotMgr() : _instanceRegistry(std::make_unique<BotInstanceRegistry>())
{
}

BotInstanceRegistry& BotMgr::GetInstanceRegistry()
{
    return *_instanceRegistry;
}

BotMgr::~BotMgr()
{
    // Sessions registered with the world are owned by World (~World deletes
    // everything left in m_sessions). Static destruction order guarantees
    // BotMgr is destroyed before World, so just drop the references here to
    // avoid a double free.
    _botSessions.clear();
}

void BotMgr::Initialize()
{
    // Every Bot.* option, before any manager reads one.
    BotConfig::Load();
    // The structured event log, before anything that emits events.
    sBotEventLog->Start();

    // Load the compiled guide routes regardless of Bot.Enabled: `.bots login`
    // can put a Questing bot in the world even when auto-spawn is off.
    // The one condition store (guide steps' only/complete + travel gates) first; read-only afterwards.
    LoadBotConditions();
    BuildAreaTriggerIndex();
    BuildSceneTriggerIndex();
    // Per-entry spawn/phase/area-trigger facts, read-only afterwards; before the guides, whose dead-step rows
    // are checked against the spawns the world loaded.
    BotDb::Start();
    BotWorldIndex::Build();
    BotSpawnIndex::Build();
    // The travel graph and the spawn, credit and spell indexes load beside the guides. Each writes only what is its own and reads
    // stores that are complete by now; the graph alone reads terrain, which the terrain manager and the vmaps load without a lock,
    // so it is done before anything else here may. A future's destructor waits for its thread, so an exception leaves none behind,
    // and get() throws a loader's own exception on this thread.
    std::future<void> router = std::async(std::launch::async, [] { sBotRouter->Load(); });
    uint32 const indexStart = getMSTime();
    std::vector<std::future<uint32>> indexes;
    for (void (*build)() : { &BotQuestDetail::BuildCreatureIndexes, &BotGuideMgr::BuildSpawnIndexes, &BotGuideWalkOrders::BuildMapSpawnIndex,
        &BotTankTools::BuildTauntNames, &BotThreatPictures::BuildDamageNames })
        indexes.push_back(std::async(std::launch::async, [build, indexStart]
        {
            build();
            return GetMSTimeDiffToNow(indexStart);
        }));
    sBotGuideMgr->Load();
    uint32 indexMs = 0;
    for (std::future<uint32>& index : indexes)
        indexMs = std::max(indexMs, index.get());
    TC_LOG_INFO("server.loading", ">> Bot spawn, credit and spell indexes built in {} ms", indexMs);
    router.get();

    // The event-summoned bosses a dungeon run's full clear excludes (`world.instance_event_summoned`, a fact about instance maps,
    // so it is loaded once here beside the routes rather than per run.
    BotCompletionOrders::LoadEventSummoned();
    BotPrepOrders::LoadEntryQuests();

    // The authored traversal links a dungeon run's march may cross:
    // `characters.bot_nav_link`, `verified = 1` only, loaded here beside the
    // event-summoned bosses for the same reason - it is a fact about instance
    // maps, not about a run. `.bots navlinks reload` re-runs this at runtime.
    BotNavLinks::Load();
    BotBoonOrders::LoadDungeonBoons();
    BotPullChainOrders::LoadPullChains();
    BotPullerOrders::LoadRoutes();
    BotPullerOrders::LoadCorridors();
    // The guides' kill-first trash (`bot_dungeon_kill_first`), planned by each instance controller's target lane.
    BotInstanceController::LoadKillFirst();
    BotInstanceController::LoadReflect();
    // The creatures of a pack the damage dealers stay on until they are dead (`bot_dungeon_focus`).
    BotInstanceController::LoadFocus();
    // The guides' carried-creature kill order (`bot_dungeon_carry_kill`), planned by the target lane in a carry boss's pull.
    BotInstanceController::LoadCarryKill();
    // The guides' keystone lust route pulls (`bot_dungeon_lust`), ordered by each instance controller's lust lane.
    BotInstanceController::LoadKeystoneLust();
    // The keystone routes' burst plans (`bot_dungeon_burst`), ordered by each instance controller's burst lane.
    BotBurstOrders::Load();
    // And their strike plans (`bot_dungeon_strike`), followed by its target lane.
    BotStrikeOrder::Load();
    // And their phases (`bot_dungeon_phase`), of which each instance controller holds the one its party is in.
    BotRoutePhase::Load();
    // The guides' named keystone routes (`bot_dungeon_route`), one of which a party follows by its tank's specialization.
    BotInstanceController::LoadNamedRoutes();
    // The encounter policies of the guides (`bot_encounter`); `.bots encounter reload` re-runs this at runtime.
    BotEncounter::LoadPolicies();

    // Load the compiled ability rotations (M4) for the same reason.
    sBotRotationMgr->Load();
    // The target blocks the strategies map each situation to.
    sBotTargetMgr->Load();
    sBotTalentMgr->Load();

    // Resolve the damage/threat metrics logger (Bot.Debug.CombatMetrics): the key is read here so a boot says whether
    // the run's own numbers will be in the log at all - and with it off nothing
    // this manager owns is ever written.
    sBotCombatMetrics->Load();
    // The per boss encounter performance report (Bot.EncounterReport.Enabled).
    BotEncounterReport::Load();
    // The healer's projected-health window (Bot.Heal.PredictMs).
    sBotHealPredict->Load();
    // The learned enemy spell damage the predicted-cast term reads.
    sBotHealPredict->LoadLearned();
    // The gather capacity lane's incoming damage per creature entry and key level.
    BotGatherCapacity::LoadIncoming();
    BotPaceOrders::Load();
    // The (ScriptName, EventMap event id) -> spell table of the boss-script prediction.
    sBotHealPredict->LoadBossEvents();
    // The learned damage, healing and rite tables of the instance controller's projection (bot_dps_model and its kin).
    sBotOutputModel->Load();
    // The auras and casts that end in an area spell at a known centre (bot_hazard_spell_area).
    BotHazard::LoadSpellAreas();
    BotWakeGate::LoadStrikeAreas();
    // The members' threat drops and push backs (bot_peel_spell).
    BotAfterTankOrders::LoadSpells();
    // The creatures kept away from and stood in the way of (bot_hazard_creature_reach / _charge).
    BotHazard::LoadCreatureRows();
    // The party enemy ability timeline keys.
    sBotTimeline->Load();
    sBotFightMgr->ReloadConfig();

    // Load the persisted bot roster and start the auto-login pool. The pool owns
    // the `Bot.AutoLogin.Min`/`Max` path (a pool of bots + relogin on
    // disconnect); with both at 0 it stays inactive and the single-bot
    // `Bot.Test.CharacterName` path below is used instead. The roster itself is
    // loaded either way, so `.bots list` can report it.
    // The name of this build, which the bots' route rows are read against.
    BotQuestMgr::LoadCatchUpBuild();
    // The guide-step stops, before the pool's first reconcile reads them (a stopped
    // bot is not logged in). Rows another build wrote are deleted here.
    sBotQuestMgr->LoadStoppedBots();
    // Route cursors written as a raw index get their Zygor step from the routes loaded now.
    sBotQuestMgr->ConvertRouteCursors();
    BotQuestMgr::LoadCursorRoutes();
    // The finder seats the last shutdown kept.
    sBotLfgMgr->LoadSavedSeats();

    sBotPoolMgr->Initialize();

    // Load the roster's specializations for the damage-spec policy: the diversity
    // counts come from the persisted roster, so this reads the same table the
    // pool just loaded. After it, a bot that never chose a specialization and is
    // still on the class's `Initial` placeholder gets a real damage one, chosen by
    // class diversity (see BotSpecMgr).
    sBotSpecMgr->Load();

    // Load the known quest defects of the triage ledger (bot_problematic_quests).
    // The writer needs the known set to tell a first sighting (which is logged at
    // error level and inserted) from a repeat (which only counts up), so it is
    // loaded regardless of Bot.Enabled, like the guide routes and rotations.
    LoadBotProblems();
    // Load the known rows of the group stuck ledger (bot_group_stuck). Like the quest ledger, the writer needs the known set to tell a
    // first sighting from a repeat, so it is loaded regardless of Bot.Enabled.
    sBotGroupStuckMgr->Load();
    sBotGearMgr->Load();
    sBotVendorMgr->Load();

    // Resolve the travel-estimate mode parameters (walk / mount / hearth). The
    // estimates are computed on demand from the core's own data, so this only
    // logs what the modes are priced from.
    sBotTravelMgr->Load();

    // Resolve the Chromie Time policy (Bot.ChromieTime.Expansion): the timeline every bot
    // without one is put into, so it levels with the world scaled to it.
    ResolveChromieTimePolicy();

    // The stage-file runner's keys; its `Bot.Stage.File` starts on the first `Update`, once the world is up.
    sBotStageMgr->Load();

    if (!sBotConfig->Enabled)
    {
        BotEvent("Debug", "startup", "framework").By("framework").Bool("enabled", false).Emit();
        return;
    }

    if (sBotPoolMgr->IsActive())
        return;

    BotEvent("Debug", "startup", "framework").By("framework").Bool("enabled", true).Bool("test_bot", true).Emit();
    SpawnTestBot();
}

void BotMgr::Update(uint32 diff)
{
    BotPerf::Scope const perfScope(BotPerf::Id::BotMgrUpdate);

    // The walks over all bots settle what a map update left (a landing, a request to answer) before the next one: they run in
    // the world updates whose maps run. A teleport is acknowledged in the update after it began, and a stage run's lines read
    // their bots in every update.
    bool const mapsRun = BotMapTick::Begin(diff);

    // The loaded logins enter first; the pool's reconcile gets what is left of the tick's login budget.
    _loginTickSpentUs = 0;
    _loginTickBudgetUs = std::max(LOGIN_TICK_BUDGET_MIN_US, uint32(std::min<uint64>(uint64(diff) * 1000 / LOGIN_TICK_BUDGET_DIFF_DIVISOR, 1000000)));
    DrainBotLogins();

    sBotPoolMgr->Update(diff);
    // The stage-file run's lines of this tick (`.bots stage`, `Bot.Stage.File`).
    sBotStageMgr->Update(diff);
    // The learned enemy spell damage's periodic write-back.
    sBotHealPredict->Update(diff);
    // The timeline fights that went quiet get their summary.
    if (mapsRun && sBotTimeline->IsEnabled())
        sBotTimeline->Sweep(GameTime::GetGameTimeMS());

    // The logouts the quest controller queued from a map thread (a failed step's
    // relog retry, or its stop). After the pool's reconcile on purpose, so a relog's login
    // is a later reconcile's, never one in the same tick as the logout.
    for (auto const& [guid, reason] : sBotQuestMgr->TakePendingLogouts())
        if (IsBotLoggedIn(guid))
        {
            // A bot a GM logged in by name stays online and halted where it stopped.
            if (IsGmLoginHeld(guid))
            {
                BotEvent("Pool", "hold", "kept").Guid(guid).By("bot").Str("reason", reason).Emit();
                continue;
            }
            // A staged bot stopped on a guide step stays online and halted where it stopped: the pool does not log a
            // stopped bot in again (`BotPoolMgr::Reconcile`), and the stage that owns it reads it online for its next
            // lines and its next run. A relog retry still logs it out, the pool logs it back in.
            if (sBotPoolMgr->IsBotStaged(guid) && sBotQuestMgr->IsStepStopped(guid))
            {
                BotEvent("Pool", "hold", "kept").Guid(guid).By("framework").Str("reason", reason).Str("why", "staged").Emit();
                continue;
            }
            // A pool bot a Dungeon Finder wait's fill holds keeps its session until the hold drops. The
            // logout is deferred, not dropped: the failed step left the route halted, and only the relog (or the
            // stop's own logout) moves it on.
            if (sBotPoolMgr->IsBotHeld(guid))
            {
                BotEvent("Pool", "hold", "kept").Guid(guid).By("framework").Str("reason", reason).Str("why", "serving_wait").Emit();
                _heldLogouts.emplace_back(guid, reason);
                continue;
            }
            LogoutBot(guid, reason, "bot");
        }

    // A deferred logout runs once the wait's hold on its bot is gone.
    std::erase_if(_heldLogouts, [this](std::pair<ObjectGuid, char const*> const& pending)
    {
        if (!IsBotLoggedIn(pending.first))
            return true;
        if (sBotPoolMgr->IsBotHeld(pending.first))
            return false;
        LogoutBot(pending.first, pending.second, "bot");
        return true;
    });

    // `.bots delete` of an online bot: erase it once World has dropped its session.
    if (!_pendingDeletes.empty())
    {
        uint32 const nowMs = getMSTime();
        std::erase_if(_pendingDeletes, [this, nowMs](PendingBotDelete const& pending)
        {
            if (nowMs < pending.NotBeforeMs || sWorld->FindSession(pending.AccountId))
                return false;
            EraseBot(pending.Guid, pending.AccountId, pending.Name);
            return true;
        });
    }

    // Re-read the Chromie Time policy (a `.reload config` may change the timeline or turn it
    // off) - the bots' own sweep below then follows it.
    uint32 const now = getMSTime();
    if (now >= _nextChromieTimePolicyMs)
    {
        _nextChromieTimePolicyMs = now + 30000;
        ResolveChromieTimePolicy();
    }

    // Attach the per-bot AI to every bot that has entered the world. The AI is
    // then ticked by the normal Player::Update() -> Unit::AIUpdateTick() path
    // (see BotAI), while the sessions themselves are driven by
    // World::UpdateSessions() because they are registered with the world.
    //
    // SetAI() asserts that no AI update is in progress, which cannot happen
    // here: World::Update() calls this before sMapMgr->Update().
    bool const settle = BotMapTick::TakeSettle() || mapsRun || sBotStageMgr->IsRunning();
    if (settle)
        SettleBotSessions();

    // The Dungeon Finder layer, on the world thread. It writes the core finder's state
    // and the bot managers' tables (login, pool holds, stuck records), none of which are safe
    // from a map worker, so it is driven from here and not from BotAI::UpdateAI. Collected
    // first: a sweep may log a bot in and so write _botSessions.
    // The passes over the bots watch their maps, groups and specializations; an open role check or proposal is answered in every update.
    {
        std::vector<Player*> lfgBots;
        if (settle || sLFGMgr->HasHandshakes())
        {
            lfgBots.reserve(_botSessions.size());
            for (auto const& entry : _botSessions)
                if (Player* player = entry.second->GetPlayer())
                    if (player->IsInWorld())
                        lfgBots.push_back(player);
        }
        sBotLfgMgr->WorldTick(lfgBots);
    }

    // the read-only group stuck watchdog's scan, throttled
    // internally and a no-op while Bot.Dungeon.GroupStuck.Enabled = 0. It observes
    // every grouped bot on a dungeon map and never changes one.
    sBotGroupStuckMgr->Update(getMSTime());

    // Window rollover / config refresh of the metrics facility (no-op while off).
    BotPerf::Update(GetBotCount());
    sBotFightMgr->MaybeReloadConfig();

    // `.bots view` observers follow their bot; after the teleport acknowledgements above, so a bot's
    // far teleport of this tick has put it on its new map already.
    if (!_views.empty() && now >= _nextViewUpdateMs)
    {
        _nextViewUpdateMs = now + 250;
        UpdateViews();
    }
}

void BotMgr::SettleBotSessions()
{
    BotPerf::Scope const perfSessions(BotPerf::Id::BotSessionsLoop);
    for (auto const& entry : _botSessions)
    {
        WorldSession* session = entry.second;
        Player* player = session->GetPlayer();
        if (!player)
            continue;

        // A self-bot has its client: it acknowledges its own teleports, reports its own area triggers,
        // ends its own movies and taxi legs, and its AI was attached by `EnableSelfBot`. The answers a
        // client gives through a dialog nobody clicks are still given for it.
        if (IsSelfBot(entry.first))
        {
            AcceptResurrectRequest(player, session);
            LandFromFall(player);
            LandFromStoppedLeap(player);
            AnswerPlayerChoice(player, session);
            continue;
        }

        // Finish a teleport a client would have acknowledged. Player::TeleportTo
        // only records a near destination and waits for the client's
        // CMSG_MOVE_TELEPORT_ACK, which is what actually moves the player; a
        // socket-less bot never sends one, so without this the bot stands at the
        // old spot and stays in WaitingForTeleportAck - a state that refuses
        // every *later* teleport (`GetTeleportState() != NotTeleporting`). Same
        // "the client never says X" defect class as the login visibility flag;
        // the fix is the same trick the quest-accept path uses,
        // driving the core's own handler with a synthetic packet. A *far*
        // teleport additionally takes the player out of the world, so the helper
        // is reached for that state too.
        if (player->IsInWorld() || player->GetTeleportState() != TeleportState::NotTeleporting)
            AcknowledgeTeleport(player, session, /*waitForGround*/ true);
        if (!player->IsInWorld() && player->IsBeingTeleportedFar())
            continue;                                       // on no map until the ground there is read

        // A resurrection request is the same "the client never says X" defect: the
        // core asks the *client* whether it accepts (`SendResurrectRequest` ->
        // `CMSG_RESURRECT_RESPONSE`), and a socket-less session never sends one, so
        // the bot would lie dead with the request pending forever (and the corpse
        // rules would hold its corpse behind it). The helper answers it on the
        // bot's own request data.
        AcceptResurrectRequest(player, session);

        // A fall is the same "the client never says X" defect: the core leaves a player's landing
        // to its client, and a bot's MOVEMENTFLAG_FALLING would outlive the fall.
        LandFromFall(player);
        LandFromStoppedLeap(player);

        // A taxi flight's *map change* is the same "the client never says X"
        // defect: the spline ends at the map boundary and only
        // `CMSG_MOVE_SPLINE_DONE` continues it, so a cross-map flight would stand
        // there forever. The helper does the handler's boundary work and starts the
        // far teleport, which the acknowledgement above then completes.
        ContinueTaxiAtMapBoundary(player);

        // The client's area-trigger check (CMSG_AREA_TRIGGER on entry and exit), every tick whatever the bot
        // is doing - a bot fighting inside an exploration trigger is credited as a player is.
        ReportAreaTriggers(player, session);

        // A PlayerChoice the core opened on the bot (a spell, a gossip) waits for the client's answer.
        AnswerPlayerChoice(player, session);

        // A movie the core started on the bot waits for the client's CMSG_COMPLETE_MOVIE.
        CompleteBotMovie(player, session);

        // Give the bot its inventory bags - at creation for a
        // new bot, and here for one created before the bags existed (a parked
        // bot's first login is where it gets them). The pass is idempotent, and a
        // bot that logs in dead or in combat cannot be given an item yet (the
        // core's own CanEquipItem refuses to move one for such a player, and
        // death is persisted across login), so it is retried each tick until the
        // bot is in a state that takes items rather than lost for the session.
        // This sits above the `GetAI()` guard below because the retry has to keep
        // running after the AI was attached.
        // The set is written on the world thread alone (here, in `StopBot` and in `EnableSelfBot`), so it is read without the lock.
        if (player->IsInWorld() && !_bagsEnsured.contains(entry.first))
        {
            EnsureBotBags(player);
            if (player->IsAlive() && !player->IsInCombat())
            {
                std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
                _bagsEnsured.insert(entry.first);
            }
        }

        if (player->GetAI())
            continue;

        BotPerf::Scope perfAttach(BotPerf::Id::BotAttach);
        auto const attachStart = std::chrono::steady_clock::now();
        player->SetPlayerAI(new BotAI(player));

        RewardAttachQuests(player);

        RemoveSkippedCreationStun(player);

        // A bot saved under the world (off the navmesh, no floor under it, the ground far above)
        // never gets a path; the login probe moves it out before its first walk.
        if (player->IsInWorld())
            BotSteer::CheckUnderworld(player, "login");
        perfAttach.Stop();
        BotEvent("Pool", "login", "attached").Bot(player).UInt("us", uint64(std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - attachStart).count())).Emit();
    }
}

void BotMgr::StartView(Player* observer, ObjectGuid botGuid)
{
    if (ObjectGuid const previous = GetViewedBot(observer->GetGUID()); !previous.IsEmpty() && previous != botGuid)
        StopView(observer);

    BotView& view = _views[observer->GetGUID()];
    view.Bot = botGuid;
    view.NextTeleportMs = 0;
    view.Attached = false;
    view.Waiting = false;
    UpdateViews();
}

bool BotMgr::StopView(Player* observer)
{
    auto itr = _views.find(observer->GetGUID());
    if (itr == _views.end())
        return false;

    ObjectGuid const botGuid = itr->second.Bot;
    _views.erase(itr);

    if (WorldObject* viewpoint = observer->GetViewpoint())
        if (viewpoint->GetGUID() == botGuid)
            observer->SetViewpoint(viewpoint, false);
    if (observer->IsInWorld())
        observer->UpdateVisibilityForPlayer();

    TC_LOG_INFO("bots", "Bot view: '{}' stopped viewing {}.", observer->GetName(), botGuid.ToString());
    return true;
}

ObjectGuid BotMgr::GetViewedBot(ObjectGuid observer) const
{
    auto itr = _views.find(observer);
    return itr != _views.end() ? itr->second.Bot : ObjectGuid::Empty;
}

void BotMgr::UpdateViews()
{
    uint32 const now = getMSTime();
    for (auto itr = _views.begin(); itr != _views.end();)
    {
        ObjectGuid const observerGuid = itr->first;
        BotView& view = itr->second;

        // An observer that logged out ends its view; one in a loading screen waits for it.
        Player* observer = ObjectAccessor::FindConnectedPlayer(observerGuid);
        if (!observer)
        {
            TC_LOG_INFO("bots", "Bot view: observer {} logged out; its view of {} ends.", observerGuid.ToString(), view.Bot.ToString());
            itr = _views.erase(itr);
            continue;
        }
        ++itr;

        if (!observer->IsInWorld() || observer->IsBeingTeleported())
            continue;

        Player* bot = ObjectAccessor::FindConnectedPlayer(view.Bot);
        if (!bot || !bot->IsInWorld() || bot->IsBeingTeleported())
        {
            // The bot's removal from its map already ended the viewpoint (Unit::RemoveFromWorld).
            if (view.Attached)
            {
                if (WorldObject* viewpoint = observer->GetViewpoint())
                    if (viewpoint->GetGUID() == view.Bot)
                        observer->SetViewpoint(viewpoint, false);
                view.Attached = false;
            }
            if (!view.Waiting)
            {
                view.Waiting = true;
                TC_LOG_INFO("bots", "Bot view: '{}' waits for {} ({}).", observer->GetName(), view.Bot.ToString(),
                    !bot ? "offline" : "between maps");
                BotEvent("Debug", "view", "wait").Guid(view.Bot).By("gm").Str("observer", observer->GetName())
                    .Str("why", !bot ? "offline" : "between_maps").Emit();
            }
            continue;
        }
        view.Waiting = false;

        if (observer->GetMap() != bot->GetMap())
        {
            if (WorldObject* viewpoint = observer->GetViewpoint())
                observer->SetViewpoint(viewpoint, false);
            view.Attached = false;

            if (now < view.NextTeleportMs)
                continue;
            view.NextTeleportMs = now + 5000;

            // `.appear`'s route into another party's instance: GM mode passes Map::PlayerCannotEnter and
            // InstanceMap::CannotEnter, and the instance id takes the observer into the bot's own copy.
            Map const* map = bot->GetMap();
            if (map->IsDungeon())
            {
                if (map->IsRaid())
                {
                    observer->SetRaidDifficultyID(bot->GetRaidDifficultyID());
                    observer->SetLegacyRaidDifficultyID(bot->GetLegacyRaidDifficultyID());
                }
                else
                    observer->SetDungeonDifficultyID(bot->GetDungeonDifficultyID());
            }
            if (observer->IsInFlight())
                observer->FinishTaxiFlight();

            float x, y, z;
            bot->GetClosePoint(x, y, z, observer->GetCombatReach(), 1.0f);
            bool const sent = observer->TeleportTo(bot->GetMapId(), x, y, z, observer->GetAbsoluteAngle(bot), TELE_TO_GM_MODE, bot->GetInstanceId());
            TC_LOG_INFO("bots", "Bot view: '{}' follows '{}' to map {} instance {} ({}).", observer->GetName(), bot->GetName(),
                bot->GetMapId(), bot->GetInstanceId(), sent ? "teleport sent" : "teleport refused, retry in 5 s");
            BotEvent("Debug", "view", "follow").Bot(bot).By("gm").Str("observer", observer->GetName())
                .UInt("from_map", observer->GetMapId()).UInt("instance", bot->GetInstanceId()).Bool("sent", sent).Emit();
            continue;
        }

        // The observer sees what its phase shift allows: give it the bot's.
        if (!observer->InSamePhase(bot))
        {
            PhasingHandler::InheritPhaseShift(observer, bot);
            PhasingHandler::SendToPlayer(observer);
        }

        WorldObject* viewpoint = observer->GetViewpoint();
        if (viewpoint == bot)
        {
            view.Attached = true;
            continue;
        }
        if (viewpoint)
            observer->SetViewpoint(viewpoint, false);
        observer->SetViewpoint(bot, true);
        observer->UpdateVisibilityForPlayer();
        view.Attached = observer->GetViewpoint() == bot;
        TC_LOG_INFO("bots", "Bot view: '{}' views '{}' on map {} instance {} ({}).", observer->GetName(), bot->GetName(),
            bot->GetMapId(), bot->GetInstanceId(), view.Attached ? "attached" : "refused");
        BotEvent("Debug", "view", "attach").Bot(bot).By("gm").Str("observer", observer->GetName()).Bool("attached", view.Attached).Emit();
    }
}

void BotMgr::Shutdown()
{
    // Stop reconciling first: the logout loop below must not be undone by the
    // pool logging the bots back in during teardown.
    sBotPoolMgr->Shutdown();

    // An open boss encounter is written as 'interrupted' while its players are still in the map and the event log runs.
    BotEncounterReport::CloseAll();
    BotInstanceLog::CloseAll();

    std::vector<ObjectGuid> guids;
    guids.reserve(_botSessions.size());
    for (auto const& entry : _botSessions)
        guids.push_back(entry.first);

    for (ObjectGuid const& guid : guids)
        LogoutBot(guid, "shutdown", "framework");

    // The learned enemy spell damage, then every statement still in the queue, before the database closes.
    sBotHealPredict->FlushLearned(true);
    BotDb::Stop();

    // After the logouts above, so their events are in the file.
    sBotEventLog->Stop();
}

void BotMgr::StopBot(ObjectGuid guid)
{
    _areaTriggerPresence.erase(guid);   // world thread only (Update and LogoutBot)
    {
        std::lock_guard<std::mutex> holdLock(_gmLoginHoldMutex);
        _gmLoginHold.erase(guid);
    }
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _botGoals.erase(guid);
        _botRoutes.erase(guid);
        // Forget the completed bag pass: the next login re-runs it (idempotently, so
        // nothing is duplicated), which is also how a bot logged in dead the first
        // time gets its bags on the login that finds it alive.
        _bagsEnsured.erase(guid);
        // A stopped leap's fall ends with the session: the next login starts unmarked.
        _leapMarks.erase(guid);
        // A resurrect answered and not yet landed ends with the session: the next login answers afresh.
        _resurrectAnswered.erase(guid);
    }
    {
        std::lock_guard<std::mutex> movieLock(_botMovieMutex);
        _botMovieStart.erase(guid.GetCounter());
    }
}

std::size_t BotMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = std::size_t(std::count_if(_heldLogouts.begin(), _heldLogouts.end(),
        [guid](std::pair<ObjectGuid, char const*> const& pending) { return pending.first == guid; }));
    std::size_t left = 0;
    left += _botSessions.count(guid);
    left += std::size_t(std::ranges::count_if(_queuedLogins, [guid](QueuedBotLogin const& login) { return login.Guid == guid; }));
    left += _loginReads.count(guid);
    {
        std::lock_guard<std::mutex> selfLock(_selfBotMutex);
        left += _selfBots.count(guid);
    }
    left += _areaTriggerPresence.count(guid);
    {
        std::lock_guard<std::mutex> holdLock(_gmLoginHoldMutex);
        left += _gmLoginHold.count(guid);
    }
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        left += _botGoals.count(guid);
        left += _botRoutes.count(guid);
        left += _bagsEnsured.count(guid);
        left += _leapMarks.count(guid);
        left += _resurrectAnswered.count(guid);
    }
    {
        std::lock_guard<std::mutex> movieLock(_botMovieMutex);
        left += _botMovieStart.count(guid.GetCounter());
    }
    return left;
}

void BotMgr::LogoutBot(ObjectGuid guid, char const* reason, char const* by, bool save /*= true*/)
{
    auto itr = _botSessions.find(guid);
    if (itr == _botSessions.end())
        return;

    // A self-bot's session belongs to its client: the framework hands the character back instead of
    // logging the client out.
    if (IsSelfBot(guid))
    {
        if (Player* player = itr->second->GetPlayer())
        {
            std::string error;
            DisableSelfBot(player, by, error);
        }
        return;
    }

    BotPerf::Scope const perfLogout(BotPerf::Id::BotLogout);
    auto const logoutStart = std::chrono::steady_clock::now();
    WorldSession* session = itr->second;
    {
        BotEvent ev("Pool", "logout", "logout");
        if (Player* player = session->GetPlayer())
            ev.Bot(player);
        else
            ev.Guid(guid);
        ev.By(by).Str("reason", reason).Emit();
    }
    _botSessions.erase(itr);

    // Persist the questing frontier before the cursor cache is dropped: the
    // throttled writes can lag the live cursor by a tick or two, and a logout
    // is the one moment the bot stops moving on its own.
    if (save)
        if (Player* player = session->GetPlayer())
            sBotQuestMgr->FlushRouteCursor(player);

    // Every manager's per-bot state goes through BOT_TEARDOWN, in order. Each entry is counted
    // before and after its stop: `left` is what a relog would find (0 when the teardown is complete), `kept`
    // the state the manager keeps across a logout on purpose.
    RunTeardown(guid, session->GetPlayer(), reason, true);

    if (session->GetPlayer())
        session->LogoutPlayer(save);

    // The session is owned by World (it is registered via World::AddSession),
    // so do not delete it here: deleting would leave a dangling pointer in
    // World::m_sessions. Instead mark it for removal; World::UpdateSessions()
    // erases and deletes it on its next pass.
    session->RequestBotLogout();

    uint32 const us = uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - logoutStart).count());
    _loginTickSpentUs += us;
    BotEvent("Pool", "logout", "done").Guid(guid).By(by).UInt("us", us).Emit();
}

void BotMgr::RunTeardown(ObjectGuid guid, Player* player, std::string_view reason, bool withPool)
{
    BotTeardownContext const ctx{ guid, player, reason == "shutdown" };
    for (BotTeardownEntry const& entry : BOT_TEARDOWN)
    {
        if (!withPool && std::string_view(entry.Manager) == "Pool")
            continue;
        std::size_t keptBefore = 0;
        std::size_t const before = entry.Count(guid, keptBefore);
        entry.Stop(ctx);
        std::size_t kept = 0;
        std::size_t const left = entry.Count(guid, kept);
        BotEvent("Pool", "teardown", entry.Manager).Guid(guid).UInt("before", before).UInt("left", left).UInt("kept", kept).Emit();
    }

    // The session and self-bot entries go last: the managers above read them while they stop the bot.
    _botSessions.erase(guid);
    std::erase_if(_queuedLogins, [guid](QueuedBotLogin const& login) { return login.Guid == guid; });
    _loginReads.erase(guid);
    {
        std::lock_guard<std::mutex> lock(_selfBotMutex);
        _selfBots.erase(guid);
        g_anySelfBot.store(!_selfBots.empty(), std::memory_order_release);
    }
}

bool BotMgr::IsSelfBot(ObjectGuid guid) const
{
    if (!g_anySelfBot.load(std::memory_order_acquire))
        return false;
    std::lock_guard<std::mutex> lock(_selfBotMutex);
    return _selfBots.contains(guid);
}

bool BotMgr::IsSelfBotSession(WorldSession const* session) const
{
    if (!session || !session->IsBotSession())
        return false;
    if (!g_anySelfBot.load(std::memory_order_acquire))
        return false;
    std::lock_guard<std::mutex> lock(_selfBotMutex);
    for (auto const& [guid, selfSession] : _selfBots)
        if (selfSession == session)
            return true;
    return false;
}

bool BotMgr::IsSocketlessBotSession(WorldSession const* session) const
{
    return session && session->IsBotSession() && !IsSelfBotSession(session);
}

bool BotMgr::EnableSelfBot(Player* player, std::string& error)
{
    WorldSession* const session = player ? player->GetSession() : nullptr;
    if (!session || !player->IsInWorld())
    {
        error = "The character is not in the world.";
        return false;
    }
    ObjectGuid const guid = player->GetGUID();
    if (IsSelfBot(guid))
    {
        error = Trinity::StringFormat("'{}' is already a self-bot.", player->GetName());
        return false;
    }
    if (session->IsBotSession() || _botSessions.contains(guid))
    {
        error = Trinity::StringFormat("'{}' is a framework bot, not a client's character.", player->GetName());
        return false;
    }
    if (player->GetAI() || player->IsCharmed() || player->GetCharmedGUID() != ObjectGuid::Empty
        || player->GetUnitBeingMoved() != player)
    {
        error = Trinity::StringFormat("'{}' is charmed or controls another unit.", player->GetName());
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(_selfBotMutex);
        _selfBots[guid] = session;
        g_anySelfBot.store(true, std::memory_order_release);
    }
    session->SetBotSession(true);
    _botSessions[guid] = session;
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        // The client's character keeps its bags and plays no goal of its own: outside an instance it waits
        // in the finder, inside one it is a party member of the run.
        _botGoals[guid] = BotGoal::None;
        _bagsEnsured.insert(guid);
    }
    sBotRotationMgr->LoadBotRotation(guid);

    // A character in GM mode begins no combat (`CombatManager::CanBeginCombat`): its taunts and hits land, no
    // creature fights it and the party's pull never opens. The bot AI plays it with GM mode off.
    bool const gmOff = player->IsGameMaster();
    if (gmOff)
    {
        player->SetGameMaster(false);
        player->UpdateTriggerVisibility();
        TC_LOG_INFO("bots", "Bot '{}' self_bot: GM mode turned off", player->GetName());
    }

    // The server owns the character's movement from here: the client stops sending its own and renders
    // the server's splines (`Player::SetClientControl` keeps it off while the self-bot lasts).
    player->StopMoving();
    player->SetClientControl(player, false);
    player->SetPlayerAI(new BotAI(player));

    BotEvent("Pool", "login", "attached").Bot(player).By("gm").Str("reason", "self_bot").Bool("gm_off", gmOff).Emit();
    TC_LOG_INFO("bots", "Bot '{}' self_bot on: the bot AI drives the client's character (spec {}, level {})",
        player->GetName(), uint32(player->GetPrimarySpecialization()), uint32(player->GetLevel()));
    return true;
}

bool BotMgr::DisableSelfBot(Player* player, char const* by, std::string& error)
{
    if (!player || !IsSelfBot(player->GetGUID()))
    {
        error = "The character is not a self-bot.";
        return false;
    }
    ObjectGuid const guid = player->GetGUID();
    WorldSession* const session = player->GetSession();

    player->AttackStop();
    player->GetMotionMaster()->Clear();
    player->GetMotionMaster()->MoveIdle();
    player->StopMoving();

    RunTeardown(guid, player, "self_bot_off", false);

    // The BotAI is the only AI a self-bot's player holds (`EnableSelfBot` refuses a charmed one).
    // `SetPlayerAI(nullptr)` makes the current AI empty, and the two pops then drop that empty entry
    // and the BotAI from the stack (`RefreshAI` is not reachable from here).
    if (dynamic_cast<BotAI*>(player->GetAI()))
    {
        player->SetPlayerAI(nullptr);
        player->PopAI();
        player->PopAI();
    }
    if (session)
        session->SetBotSession(false);
    if (player->IsInWorld())
        player->SetClientControl(player, true);

    BotEvent("Pool", "logout", "logout").Bot(player).By(by).Str("reason", "self_bot_off").Emit();
    TC_LOG_INFO("bots", "Bot '{}' self_bot off ({}): the client has its character back", player->GetName(), by);
    return true;
}

bool BotMgr::LoginBotByName(std::string const& name, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    if (GetBotSession(entry->Guid))
    {
        error = Trinity::StringFormat("Bot '{}' is already logged in.", entry->Name);
        return false;
    }

    uint32 const gameAccountId = entry->AccountId;
    uint32 const bnetAccountId = Battlenet::AccountMgr::GetIdByGameAccount(gameAccountId);
    if (!bnetAccountId)
    {
        error = Trinity::StringFormat("Character '{}' is not linked to a Battle.net account.", entry->Name);
        return false;
    }

    std::string bnetEmail;
    if (!Battlenet::AccountMgr::GetName(bnetAccountId, bnetEmail))
    {
        error = Trinity::StringFormat("Could not resolve the Battle.net email for character '{}'.", entry->Name);
        return false;
    }

    {
        ObjectGuid holder;
        if (IsAccountInUse(gameAccountId, entry->Guid, holder))
        {
            std::string holderName;
            if (!holder.IsEmpty() && sCharacterCache->GetCharacterNameByGuid(holder, holderName))
                error = Trinity::StringFormat("Character '{}' shares game account {} with '{}', which is online; log it out first.",
                    entry->Name, gameAccountId, holderName);
            else
                error = Trinity::StringFormat("Character '{}' shares game account {} with a session that is online; log it out first.",
                    entry->Name, gameAccountId);
            BotEvent("Pool", "login", "refused").Guid(entry->Guid).By("gm").Str("reason", "account_in_use").UInt("account", gameAccountId)
                .Str("holder", holder.ToString()).Emit();
            return false;
        }
    }

    // `.bots login` is how an operator adds a bot to the pool: the character
    // joins the persisted roster (enabled), which is also what makes the pool
    // bring it back after an unexpected session loss.
    sBotPoolMgr->SetBotEnabled(entry->Guid, gameAccountId, true, "gm", "gm_login");

    if (!LoginBot(gameAccountId, bnetAccountId, bnetEmail, entry->Guid, "gm_login", "gm"))
    {
        error = Trinity::StringFormat("Failed to log in bot '{}'. See the server log for details.", entry->Name);
        return false;
    }

    {
        std::lock_guard<std::mutex> holdLock(_gmLoginHoldMutex);
        _gmLoginHold.insert(entry->Guid);
    }
    return true;
}

bool BotMgr::IsGmLoginHeld(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> holdLock(_gmLoginHoldMutex);
    return _gmLoginHold.count(guid) != 0;
}

bool BotMgr::LogoutBotByName(std::string const& name, std::string& error, bool* wasOffline)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    if (!GetBotSession(entry->Guid))
    {
        // An offline bot is parked anyway, so a row a test left enabled is closed.
        if (!sBotPoolMgr->IsInRoster(entry->Guid))
        {
            error = Trinity::StringFormat("Bot '{}' is not currently logged in.", entry->Name);
            return false;
        }

        sBotPoolMgr->SetBotEnabled(entry->Guid, entry->AccountId, false, "gm", "gm_logout");
        if (wasOffline)
            *wasOffline = true;
        return true;
    }

    // An explicit logout parks the bot: the roster entry is disabled so the
    // auto-login pool does not log it straight back in.
    sBotPoolMgr->SetBotEnabled(entry->Guid, entry->AccountId, false, "gm", "gm_logout");

    LogoutBot(entry->Guid, "parked", "gm");
    return true;
}

bool BotMgr::DeleteBotByName(std::string const& name, bool& deferred, std::string& error)
{
    deferred = false;

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    // Only a roster bot: `.bots delete` must never erase a real player's character.
    if (!sBotPoolMgr->IsInRoster(entry->Guid))
    {
        error = Trinity::StringFormat("'{}' is not a bot (not on the bot roster); use .character erase for a player.", entry->Name);
        return false;
    }

    ObjectGuid const guid = entry->Guid;
    uint32 const accountId = entry->AccountId;
    std::string const charName = entry->Name;   // the cache entry dies with the character

    // Off the roster at once, in memory and in the DB, so neither the pool's reconcile nor its
    // periodic roster reload logs the bot back in before it is erased.
    sBotPoolMgr->ForgetBot(guid);
    // The roster row (and its gear_pinned) goes below; the in-memory pin goes with it.
    sBotStageMgr->SetGearPinned(guid, false);
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_BOT_ROSTER);
    stmt->setUInt64(0, guid.GetCounter());
    BotDb::Execute(stmt);

    if (WorldSession* session = GetBotSession(guid))
    {
        // An async character save queued at logout could land after the delete's own transaction
        // (the character DB runs several async workers) and leave orphan rows, so the bot leaves
        // without a save and the erase waits for its session to be gone.
        LogoutBot(guid, "deleted", "gm", false);
        _pendingDeletes.push_back({ guid, session->GetAccountId(), charName, getMSTime() + 2000 });
        deferred = true;
        return true;
    }

    EraseBot(guid, accountId, charName);
    return true;
}

void BotMgr::EraseBot(ObjectGuid guid, uint32 accountId, std::string const& name)
{
    Player::DeleteFromDB(guid, accountId, true, true);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    for (CharacterDatabaseStatements stmtId : { CHAR_DEL_BOT_ROSTER, CHAR_DEL_CHARACTER_BOT_GOAL, CHAR_DEL_CHARACTER_BOT_ROUTE,
        CHAR_DEL_CHARACTER_BOT_ROTATION, CHAR_DEL_BOT_STOPPED, CHAR_DEL_BOT_STOP_RELEASE, CHAR_DEL_BOT_LEVEL_HISTORY,
        CHAR_DEL_BOT_ROUTE_HISTORY, CHAR_DEL_BOT_FIGHT_EVENTS, CHAR_DEL_BOT_FIGHTS })
    {
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(stmtId);
        stmt->setUInt64(0, guid.GetCounter());
        trans->Append(stmt);
    }
    BotDb::Commit(trans);

    // The character's named talent build choice (memory and bot_talent_override).
    sBotTalentMgr->SetOverride(guid, "");
    sBotPoolMgr->ForgetBot(guid);
    BotEvent("Pool", "roster", "deleted").Guid(guid).By("gm").Str("name", name).UInt("account", accountId).Emit();
}

void BotMgr::HandleBotGroupInvite(Player* invitedPlayer, Optional<uint8> partyIndex)
{
    if (!invitedPlayer)
        return;

    WorldSession* session = invitedPlayer->GetSession();
    if (!session || !session->IsBotSession())
        return;

    if (!sBotConfig->AcceptInvites)
    {
        // Ignore the invite: drop it silently so it does not linger in the
        // group's invitee list (and so the inviter can re-invite later).
        EmitInvite(invitedPlayer, invitedPlayer->GetGroupInvite() ? invitedPlayer->GetGroupInvite()->GetLeaderGUID() : ObjectGuid::Empty,
            "ignored");
        invitedPlayer->UninviteFromGroup();
        return;
    }

    ObjectGuid const inviterGuid = invitedPlayer->GetGroupInvite() ? invitedPlayer->GetGroupInvite()->GetLeaderGUID() : ObjectGuid::Empty;

    WorldPackets::Party::PartyInviteResponse response((WorldPacket(CMSG_PARTY_INVITE_RESPONSE)));
    response.Accept = true;
    response.PartyIndex = partyIndex;
    session->HandlePartyInviteResponseOpcode(response);

    EmitInvite(invitedPlayer, inviterGuid, "accepted");
}

bool BotMgr::InviteBotToGroup(Player* inviter, std::string const& name, std::string& error)
{
    if (!inviter)
    {
        error = "This command must be used by a player in the world.";
        return false;
    }

    if (!sBotConfig->AcceptInvites)
    {
        error = "Bot invites are disabled (Bot.AcceptInvites = 0).";
        return false;
    }

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    Player* bot = ObjectAccessor::FindPlayerByName(normalizedName);
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession())
    {
        error = Trinity::StringFormat("Bot '{}' is not logged in.", normalizedName);
        return false;
    }

    if (bot == inviter)
    {
        error = "You cannot invite yourself.";
        return false;
    }

    if (Group* botGroup = bot->GetGroup())
    {
        if (botGroup == inviter->GetGroup())
            error = Trinity::StringFormat("Bot '{}' is already in your group.", bot->GetName());
        else
            error = Trinity::StringFormat("Bot '{}' is already in a group.", bot->GetName());
        return false;
    }

    // Run the normal invite path so all the usual checks (group leader,
    // group full, level requirement, ...) apply, then let HandleBotGroupInvite
    // accept on the bot's behalf.
    WorldPackets::Party::PartyInviteClient packet((WorldPacket(CMSG_PARTY_INVITE)));
    packet.Target.Name = bot->GetName();
    inviteBy = "gm";
    inviter->GetSession()->HandlePartyInviteOpcode(packet);
    inviteBy = "bot";

    if (bot->GetGroup() == inviter->GetGroup())
        return true;

    error = Trinity::StringFormat("Could not invite bot '{}' (party full, you are not the leader, or the invite was refused).", bot->GetName());
    return false;
}

/// Rigor Mortis (73523, Undead) and Stasis (365560, Dracthyr) are cast at first login and
/// removed by the starter intro (Agatha's quest 24959 accept; the Dracthyr login scene). A bot that will
/// not run that intro keeps the stun for ever: one above the level its race and class are created at (the
/// intro is the first action, before any XP), or one whose goal runs no guide route (only Questing does;
/// Leveling follows a player, the rest are instance/PvP/dig goals).
void BotMgr::RemoveSkippedCreationStun(Player* player)
{
    static constexpr uint32 CreationStuns[] = { 73523, 365560 };
    if (!player->IsInWorld())
        return;

    for (uint32 spellId : CreationStuns)
    {
        if (!player->HasAura(spellId))
            continue;

        uint8 const startLevel = player->GetStartLevel(player->GetRace(), player->GetClass(), {});
        char const* reason = nullptr;
        if (player->GetLevel() > startLevel)
            reason = "level";
        else if (GetBotGoal(player) != BotGoal::Questing)
            reason = "goal";
        if (!reason)
            continue;

        player->RemoveAurasDueToSpell(spellId);
        BotEvent("Pool", "login", "creation_stun_removed").Bot(player).Int("spell", spellId).Str("reason", reason).Emit();
    }
}

BotGoal BotMgr::GetBotGoal(Player* bot) const
{
    if (!bot || !bot->IsInWorld())
        return BotGoal::None;

    bool const atMaxLevel = bot->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);

    BotGoal goal;
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        auto itr = _botGoals.find(bot->GetGUID());
        if (itr != _botGoals.end())
            goal = itr->second;
        else
            goal = atMaxLevel ? BotGoal::None : BotGoal::Questing;
    }

    // A leveling goal only makes sense below max level; once the bot reaches
    // max level it is reported as having no goal until another one is selected.
    if (goal == BotGoal::Leveling && atMaxLevel)
        return BotGoal::None;

    return goal;
}

BotGoal BotMgr::GetStoredBotGoal(ObjectGuid guid)
{
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        if (auto itr = _botGoals.find(guid); itr != _botGoals.end())
            return itr->second;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_GOAL);
    stmt->setUInt64(0, guid.GetCounter());
    if (PreparedQueryResult result = BotPerf::Timed(BotPerf::Id::SyncBotLogin, [&] { return CharacterDatabase.Query(stmt); }))
        if (uint8 const raw = (*result)[0].GetUInt8(); raw <= uint8(MAX_BOT_GOAL))
            return BotGoal(raw);

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(guid);
    return entry && entry->Level < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) ? BotGoal::Questing : BotGoal::None;
}

bool BotMgr::SetBotGoalByName(std::string const& name, BotGoal goal, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    std::string fromGoal = "default";
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        if (auto prev = _botGoals.find(entry->Guid); prev != _botGoals.end())
            fromGoal = GetBotGoalName(prev->second);
        _botGoals[entry->Guid] = goal;
    }
    SaveBotGoal(entry->Guid, goal);
    if (goal != BotGoal::Questing)
        sBotQuestMgr->OnGoalChange(entry->Guid);

    BotEvent("Guide", "selection", "goal_set").Guid(entry->Guid).By("gm").Str("from", fromGoal).Str("to", GetBotGoalName(goal)).Emit();
    return true;
}

bool BotMgr::SetBotGoal(Player* bot, BotGoal goal, char const* by)
{
    if (!bot)
        return false;

    ObjectGuid const guid = bot->GetGUID();
    std::string fromGoal = "default";
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        if (auto prev = _botGoals.find(guid); prev != _botGoals.end())
        {
            if (prev->second == goal)
                return false;
            fromGoal = GetBotGoalName(prev->second);
        }
        _botGoals[guid] = goal;
    }
    SaveBotGoal(guid, goal);
    if (goal != BotGoal::Questing)
        sBotQuestMgr->OnGoalChange(guid);

    BotEvent("Guide", "selection", "goal_set").Bot(bot).By(by).Str("from", fromGoal).Str("to", GetBotGoalName(goal)).Emit();
    return true;
}

bool BotMgr::SetBotRotationByName(std::string const& name, uint32 specId, std::string& error)
{
    // Resolve the class so the spec can be validated against the bot's class.
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    if (specId)
    {
        ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
        if (!spec || spec->ClassID != entry->Class)
        {
            error = Trinity::StringFormat("Spec {} is not valid for '{}' (class {}).",
                specId, name, uint32(entry->Class));
            return false;
        }
    }

    return sBotRotationMgr->SetBotRotationByName(name, specId, error);
}

bool BotMgr::SetBotStrategyByName(std::string const& name, std::string const& strategy, std::string& error)
{
    return sBotRotationMgr->SetBotStrategyByName(name, strategy, error);
}

void BotMgr::LoadBotGoal(ObjectGuid guid, std::vector<QueryCallback>& reads)
{
    // A goal set in memory before the login (a stage file's `goal none` ahead of the first login) wins over the row,
    // which the asynchronous save may not have committed yet.
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        if (auto itr = _botGoals.find(guid); itr != _botGoals.end())
        {
            BotEvent("Guide", "selection", "goal_applied").Guid(guid).Str("result", "memory").Str("goal", GetBotGoalName(itr->second)).Emit();
            SaveBotGoal(guid, itr->second);
            return;
        }
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_GOAL);
    stmt->setUInt64(0, guid.GetCounter());
    reads.push_back(BotDb::Query(stmt)
        .WithPreparedCallback([this, guid](PreparedQueryResult result) { ApplyStoredGoal(guid, std::move(result)); }));
}

void BotMgr::ApplyStoredGoal(ObjectGuid guid, PreparedQueryResult result)
{
    // A goal set since the login was asked for is newer than the row.
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        if (_botGoals.contains(guid))
            return;
    }

    if (result)
    {
        uint8 const raw = (*result)[0].GetUInt8();
        if (raw <= uint8(MAX_BOT_GOAL))
        {
            std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
            _botGoals[guid] = BotGoal(raw);
            BotEvent("Guide", "selection", "goal_applied").Guid(guid).Str("result", "applied").Str("goal", GetBotGoalName(BotGoal(raw))).Emit();
            return;
        }

        BotEvent("Guide", "selection", "goal_applied").Guid(guid).Str("result", "invalid").Int("raw", int64(raw)).Emit();
    }

    // No persisted goal yet (e.g. a pre-existing bot character): derive the
    // default and store it, so `state goal` is consistent and the value
    // survives restarts.
    BotGoal goal = BotGoal::None;
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByGuid(guid))
    {
        // Below max level a bot that has never had a goal chosen for it quests -
        // a `Leveling` goal (follow the group leader) would leave every bot
        // the auto-login pool creates standing still, since it has no leader.
        if (entry->Level < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
            goal = BotGoal::Questing;
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _botGoals[guid] = goal;
    }
    SaveBotGoal(guid, goal);
}

void BotMgr::SaveBotGoal(ObjectGuid guid, BotGoal goal)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CHARACTER_BOT_GOAL);
    stmt->setUInt64(0, guid.GetCounter());
    stmt->setUInt8(1, uint8(goal));
    BotDb::Execute(stmt);
}

void BotMgr::LoadBotRoute(ObjectGuid guid, std::vector<QueryCallback>& reads)
{
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _botRoutes.erase(guid);
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_ROUTE);
    stmt->setUInt64(0, guid.GetCounter());

    reads.push_back(BotDb::Query(stmt)
        .WithPreparedCallback([this, guid](PreparedQueryResult result) { ApplyStoredRoute(guid, std::move(result)); }));
}

void BotMgr::ApplyStoredRoute(ObjectGuid guid, PreparedQueryResult result)
{
    if (!result)
        return;

    Field* fields = result->Fetch();
    std::string guideKey = fields[0].GetString();
    if (guideKey.empty())
        return;

    BotRouteCursor cursor;
    cursor.GuideKey = std::move(guideKey);
    cursor.Step = fields[1].GetUInt32();
    uint8 const rawGoal = fields[2].GetUInt8();
    cursor.Goal = rawGoal <= uint8(MAX_BOT_GOAL) ? BotGoal(rawGoal) : BotGoal::None;
    cursor.StepAttempts = fields[3].GetUInt8();
    cursor.FailStep = fields[5].IsNull() ? UINT32_MAX : fields[5].GetUInt32();
    cursor.StepPlayedS = fields[4].GetUInt32();
    cursor.StepOrder = fields[6].IsNull() ? BOT_ROUTE_STEP_ORDER_NONE : fields[6].GetUInt32();
    cursor.Chained = fields[7].GetUInt8() != 0;
    cursor.GiveUps = fields[8].IsNull() ? std::string() : fields[8].GetString();
    cursor.Rewinds = fields[9].IsNull() ? std::string() : fields[9].GetString();
    cursor.CatchUp = fields[10].IsNull() ? std::string() : fields[10].GetString();
    cursor.Valid = true;
    // A cursor saved since the login was asked for is newer than the row.
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _botRoutes.try_emplace(guid, std::move(cursor));
}

BotRouteCursor const* BotMgr::GetBotRouteCursor(ObjectGuid guid) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    auto itr = _botRoutes.find(guid);
    if (itr == _botRoutes.end() || !itr->second.Valid)
        return nullptr;

    return &itr->second;
}

void BotMgr::SaveBotRoute(ObjectGuid guid, std::string const& guideKey, uint32 step,
    uint8 stepAttempts, uint32 failStep, uint32 stepPlayedS, uint32 stepOrder, bool chained, std::string const& giveUps,
    std::string const& rewinds, std::string const& catchUp)
{
    // Record the goal the cursor was produced under, so a later goal change
    // (which reselects the route from scratch) invalidates it.
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    BotGoal goal = BotGoal::None;
    if (auto itr = _botGoals.find(guid); itr != _botGoals.end())
        goal = itr->second;

    BotRouteCursor& cursor = _botRoutes[guid];
    // An unknown dwell (0) keeps the stored one while the cursor has not moved.
    if (!stepPlayedS && cursor.GuideKey == guideKey && cursor.Step == step)
        stepPlayedS = cursor.StepPlayedS;
    cursor.StepPlayedS = stepPlayedS;
    cursor.GuideKey = guideKey;
    cursor.Step = step;
    cursor.StepOrder = stepOrder;
    cursor.Goal = goal;
    cursor.StepAttempts = stepAttempts;
    cursor.FailStep = failStep;
    cursor.Chained = chained;
    cursor.GiveUps = giveUps;
    cursor.Rewinds = rewinds;
    cursor.CatchUp = catchUp;
    cursor.Valid = !guideKey.empty();

    if (!cursor.Valid)
    {
        _botRoutes.erase(guid);
        return;
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CHARACTER_BOT_ROUTE);
    stmt->setUInt64(0, guid.GetCounter());
    stmt->setString(1, guideKey);
    stmt->setUInt32(2, step);
    stmt->setUInt8(3, uint8(goal));
    stmt->setUInt8(4, stepAttempts);
    stmt->setUInt32(5, stepPlayedS);
    if (failStep == UINT32_MAX)
        stmt->setNull(6);
    else
        stmt->setUInt32(6, failStep);
    if (stepOrder == BOT_ROUTE_STEP_ORDER_NONE)
        stmt->setNull(7);
    else
        stmt->setUInt32(7, stepOrder);
    stmt->setUInt8(8, chained ? 1 : 0);
    if (giveUps.empty())
        stmt->setNull(9);
    else
        stmt->setString(9, giveUps);
    if (rewinds.empty())
        stmt->setNull(10);
    else
        stmt->setString(10, rewinds);
    if (catchUp.empty())
        stmt->setNull(11);
    else
        stmt->setString(11, catchUp);
    BotDb::Execute(stmt);
}

void BotMgr::HandleGroupChat(Player* sender, Group* group, std::string const& msg)
{
    if (!sender || !group)
        return;

    // Bots only react to the exact `state goal` / `state rotation` commands.
    std::string const command = TrimAndLower(msg);
    bool const wantGoal = command == "state goal";
    bool const wantRotation = command == "state rotation";
    if (!wantGoal && !wantRotation)
        return;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* member = reference.GetSource();
        if (!member)
            continue;

        WorldSession* session = member->GetSession();
        if (!session || !session->IsBotSession() || !IsBotLoggedIn(member->GetGUID()))
            continue;

        std::string reply;
        if (wantGoal)
        {
            BotGoal const goal = GetBotGoal(member);
            reply = Trinity::StringFormat("My current goal is {}.", GetBotGoalName(goal));
            BotEvent("Debug", "test", "chat_state").Bot(member).Str("asked", "goal").Str("answer", GetBotGoalName(goal)).Emit();
        }
        else
        {
            std::string const rotation = sBotRotationMgr->GetRotationName(member);
            reply = Trinity::StringFormat("My current rotation is {}.", rotation);
            BotEvent("Debug", "test", "chat_state").Bot(member).Str("asked", "rotation").Str("answer", rotation).Emit();
        }

        // Speak in the same channel the command arrived on, as the bot.
        WorldPackets::Chat::Chat packet;
        packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, member, nullptr, reply);
        group->BroadcastPacket(packet.Write(), false);
    }
}

WorldSession* BotMgr::GetBotSession(ObjectGuid guid) const
{
    auto itr = _botSessions.find(guid);
    return itr != _botSessions.end() ? itr->second : nullptr;
}

bool BotMgr::IsBotLoggedIn(ObjectGuid guid) const
{
    auto itr = _botSessions.find(guid);
    return itr != _botSessions.end() && itr->second->GetPlayer() != nullptr;
}

bool BotMgr::IsAccountInUse(uint32 gameAccountId, ObjectGuid except, ObjectGuid& holder) const
{
    holder = ObjectGuid::Empty;

    // Covers a session still in World's add queue, not yet in World::m_sessions.
    for (auto const& [guid, session] : _botSessions)
    {
        if (guid != except && session->GetAccountId() == gameAccountId)
        {
            holder = guid;
            return true;
        }
    }

    WorldSession* other = sWorld->FindSession(gameAccountId);
    if (!other)
        return false;

    // A bot session already logged out through LogoutBot is safe for World::AddSession_ to delete.
    return !(other->IsBotSession() && other->IsBotLogoutRequested() && !other->PlayerLoading());
}

void BotMgr::ReleaseSessionForAccount(WorldSession* old, char const* by)
{
    if (!old || !old->IsBotSession() || old->IsBotLogoutRequested() || old->PlayerLoading())
        return;

    for (auto const& [guid, session] : _botSessions)
    {
        if (session == old)
        {
            LogoutBot(guid, "account_login", by);
            return;
        }
    }
}

bool BotMgr::GetBotLocation(std::string const& name, BotLocation& location, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    // An online bot answers from the world object: the character row only ever
    // shows the last save (90 s periodic, logout or `.saveall`), so reading it
    // would report where the bot *was*.
    if (WorldSession* session = GetBotSession(entry->Guid))
    {
        if (Player* bot = session->GetPlayer())
        {
            location.Online = true;
            location.MapId = bot->GetMapId();
            location.X = bot->GetPositionX();
            location.Y = bot->GetPositionY();
            location.Z = bot->GetPositionZ();
            location.Orientation = bot->GetOrientation();
            return true;
        }
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_POSITION);
    stmt->setUInt64(0, entry->Guid.GetCounter());
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
    {
        error = Trinity::StringFormat("Could not read the saved position of '{}'.", name);
        return false;
    }

    Field* fields = result->Fetch();
    location.MapId = fields[0].GetUInt32();
    location.X = fields[1].GetFloat();
    location.Y = fields[2].GetFloat();
    location.Z = fields[3].GetFloat();
    location.Orientation = fields[4].GetFloat();
    location.Online = false;
    return true;
}

bool BotMgr::TeleportBotTo(std::string const& name, uint32 mapId, float x, float y, float z, std::string& error, char const* source)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    if (!MapManager::IsValidMapCoord(mapId, x, y) || !sMapStore.LookupEntry(mapId))
    {
        error = Trinity::StringFormat("Invalid destination ({}, {}) on map {}.", x, y, mapId);
        return false;
    }

    if (WorldSession* session = GetBotSession(entry->Guid))
    {
        if (Player* bot = session->GetPlayer())
        {
            // A teleport may still be waiting for its (never-sent) client ack from
            // an earlier one in this same tick; finish it, or the core refuses
            // this one with "not teleporting".
            AcknowledgeTeleport(bot, session);

            // A GM placement ends a taxi flight first, as every core GM path does
            // (.tele, .go). Ending it may queue the flight's own landing teleport
            // to its destination node: acknowledge that one so the GM point wins.
            // A pending taxi path with no flight motion behind it is stale.
            bool flightEnded = false;
            if (bot->IsInFlight())
            {
                bot->FinishTaxiFlight();
                flightEnded = true;
                AcknowledgeTeleport(bot, session);
            }
            if (!bot->m_taxi.empty() || bot->HasUnitFlag(UNIT_FLAG_ON_TAXI))
            {
                bot->CleanupAfterTaxiFlight();
                bot->RemoveUnitFlag(UNIT_FLAG_REMOVE_CLIENT_CONTROL | UNIT_FLAG_ON_TAXI);
                flightEnded = true;
            }

            if (!bot->TeleportTo(mapId, x, y, z, bot->GetOrientation()))
            {
                std::string reason, detail;
                DescribeTeleportRefusal(bot, mapId, reason, detail);
                error = Trinity::StringFormat("The core refused to teleport '{}' to ({}, {}) on map {}: {}.",
                    entry->Name, x, y, mapId, detail);
                BotEvent("Travel", "teleport", "refused").Bot(bot).By("gm").Str("source", source).UInt("to_map", mapId)
                    .Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("from_map", bot->GetMapId())
                    .Str("reason", reason).Str("detail", detail).Emit();
                return false;
            }

            // A placed bot steers from a fresh state; a plan made where it stood before is not reused.
            BotSteer::Forget(bot->GetGUID());
            BotEvent("Travel", "teleport", "teleported").Bot(bot).By("gm").Str("source", source).UInt("to_map", mapId)
                .Real("to_x", x).Real("to_y", y).Real("to_z", z).Bool("offline", false).Bool("flight_ended", flightEnded).Emit();
            return true;
        }
    }

    // Parked: write the position its next login loads. This is what the manual
    // test dance (roster park, SQL UPDATE of characters, relog) did by hand.
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_CHARACTER_POSITION);
    stmt->setUInt32(0, mapId);
    stmt->setFloat(1, x);
    stmt->setFloat(2, y);
    stmt->setFloat(3, z);
    stmt->setUInt64(4, entry->Guid.GetCounter());
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(stmt); });

    BotEvent("Travel", "teleport", "teleported").Guid(entry->Guid).By("gm").Str("source", source).UInt("to_map", mapId)
        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Bool("offline", true).Bool("flight_ended", true).Emit();
    return true;
}

uint32 BotMgr::SaveBots(std::string const& name, std::string& error)
{
    if (name.empty())
    {
        uint32 saved = 0;
        for (auto const& pair : _botSessions)
            if (Player* bot = pair.second->GetPlayer())
            {
                bot->SaveToDB();
                ++saved;
            }

        return saved;
    }

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return 0;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return 0;
    }

    WorldSession* session = GetBotSession(entry->Guid);
    Player* bot = session ? session->GetPlayer() : nullptr;
    if (!bot)
    {
        error = Trinity::StringFormat("Bot '{}' is not online; its row is already the saved one.", entry->Name);
        return 0;
    }

    bot->SaveToDB();
    return 1;
}

void BotMgr::ResolveChromieTimePolicy()
{
    std::string const setting = sBotConfig->ChromieTime.Expansion;
    int32 resolved = 0;
    bool valid = true;

    if (setting == "0" || setting == "off" || setting == "none")
        resolved = 0;
    else if (Optional<uint32> timeline = Player::ResolveChromieTimeExpansion(setting))
        resolved = int32(*timeline);
    else
    {
        valid = false;
        resolved = 0;
    }

    if (valid && resolved == _chromieTimeExpansion && setting == _chromieTimeSetting)
        return;

    _chromieTimeExpansion = resolved;
    _chromieTimeSetting = setting;

    // The first resolution is the boot's; a later one is a config reload.
    static bool s_chromieResolved = false;
    BotEvent ev("Debug", "startup", "chromie_policy");
    ev.By("framework").Str("phase", s_chromieResolved ? "reload" : "startup").Str("setting", setting);
    s_chromieResolved = true;
    if (!valid)
        ev.Str("problem", "not_a_timeline");
    else if (resolved)
        ev.Int("timeline", resolved)
            .Str("era", Player::GetChromieTimeEraName(uint32(sUIChromieTimeExpansionInfoStore.AssertEntry(uint32(resolved))->ExpansionMask)))
            .UInt("min_level", uint32(Player::ChromieTimeMinLevel));
    else
        ev.Bool("disabled", true);
    ev.Emit();
}

void BotMgr::EnsureChromieTime(Player* bot)
{
    if (!_chromieTimeExpansion || !bot)
        return;

    // A bot that already carries a timeline keeps it: an explicit `.bots chromietime` (or a
    // restored row) is a decision, not a gap to fill.
    if (bot->m_activePlayerData->UiChromieTimeExpansionID != 0)
        return;

    // Below the entry level a bot is simply too young. The ceiling is the deactivation level
    // rather than the client-facing entry ceiling (Player::ChromieTimeMaxEntryLevel): a bot has
    // no UI to pick a timeline from, and the timeline is what scales the world to it, so a bot
    // that reaches 70..80 without one still gets it - GiveLevel clears the state at the
    // deactivation level either way.
    uint8 const level = bot->GetLevel();
    if (level < Player::ChromieTimeMinLevel || level >= Player::ChromieTimeDeactivationLevel)
        return;

    bot->SetChromieTime(_chromieTimeExpansion);

    BotEvent("Guide", "selection", "chromie").Bot(bot).Str("what", "entered").Int("expansion", int64(_chromieTimeExpansion))
        .Str("era", Player::GetChromieTimeEraName(uint32(sUIChromieTimeExpansionInfoStore.AssertEntry(uint32(_chromieTimeExpansion))->ExpansionMask)))
        .UInt("level", uint32(level)).Emit();
}

bool BotMgr::GetBotChromieTime(std::string const& name, int32& expansionId, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    // An online bot answers from the live update field (a parked bot can only be read
    // from its character row, and both are the same value).
    if (WorldSession* session = GetBotSession(entry->Guid))
    {
        if (Player* bot = session->GetPlayer())
        {
            expansionId = bot->m_activePlayerData->UiChromieTimeExpansionID;
            return true;
        }
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_CHROMIE_TIME);
    stmt->setUInt64(0, entry->Guid.GetCounter());
    PreparedQueryResult result = CharacterDatabase.Query(stmt);
    if (!result)
    {
        error = Trinity::StringFormat("Could not read the saved Chromie Time timeline of '{}'.", entry->Name);
        return false;
    }

    expansionId = int32((*result)[0].GetUInt16());
    return true;
}

bool BotMgr::SetBotChromieTime(std::string const& name, int32 expansionId, std::string& error)
{
    if (expansionId != 0 && !sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(expansionId)))
    {
        error = Trinity::StringFormat("{} is not a Chromie Time timeline of this client.", expansionId);
        return false;
    }

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    if (WorldSession* session = GetBotSession(entry->Guid))
    {
        if (Player* bot = session->GetPlayer())
        {
            bot->CastChromieTimeSpell(expansionId);
            bot->OfferChromieTimeIntroQuest(expansionId);
            BotEvent("Guide", "selection", "chromie_time").Bot(bot).By("gm").Int("expansion", expansionId).Bool("offline", false).Emit();
            return true;
        }
    }

    // Parked: write the value the next login restores.
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_CHARACTER_CHROMIE_TIME);
    stmt->setUInt16(0, uint16(expansionId));
    stmt->setUInt64(1, entry->Guid.GetCounter());
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(stmt); });
    sBotPoolMgr->SetRosterChromieTime(entry->Guid, uint32(expansionId));

    BotEvent("Guide", "selection", "chromie_time").Guid(entry->Guid).By("gm").Int("expansion", expansionId).Bool("offline", true).Emit();
    return true;
}

void BotMgr::SpawnTestBot()
{
    std::string const name = sBotConfig->Test.CharacterName;
    uint8 const race = uint8(sBotConfig->Test.Race);
    uint8 const charClass = uint8(sBotConfig->Test.Class);
    uint8 const gender = uint8(sBotConfig->Test.Gender);
    bool const useNPE = sBotConfig->Test.UseNPE;

    std::string error;
    BotCreationResult result = CreateBot(name, race, charClass, gender, useNPE, error);
    if (!result.Ok())
    {
        BotEvent("Debug", "startup", "test_bot").By("framework").Str("problem", "create_failed").Str("name", name).Str("error", error).Emit();
        return;
    }

    std::string const email = sBotConfig->Test.Email;
    LoginBot(result.GameAccountId, result.BnetAccountId, email, result.Guid, "created", "gm");
}
