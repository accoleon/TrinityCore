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

#include "BotMgr.h"
#include "BotHazardMgr.h"
#include "BotSteer.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotGuideCondition.h"
#include "BotPerf.h"
#include "BotArchaeologyMgr.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotEncounterReport.h"
#include "BotOutputModel.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "BotFightMgr.h"
#include "BotDungeonMgr.h"
#include "BotInstanceController.h"
#include "BotEncounter.h"
#include "BotGearMgr.h"
#include "BotGuideMgr.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotTargetMgr.h"
#include "BotSpecMgr.h"
#include "BotStageMgr.h"
#include "BotTalentMgr.h"
#include "BotRouter.h"
#include "BotTravelMgr.h"
#include "BotVendorMgr.h"
#include "BotGroupStuckMgr.h"
#include "AccountMgr.h"
#include "AreaTriggerPackets.h"
#include "Bag.h"
#include "BattlenetAccountMgr.h"
#include "CharacterCache.h"
#include "CharacterPackets.h"
#include "ChatPackets.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "RBAC.h"
#include "FlightPathMovementGenerator.h"
#include "GossipDef.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Log.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "ScenePackets.h"
#include "Opcodes.h"
#include "PartyPackets.h"
#include "QuestPackets.h"
#include "Player.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Timer.h"
#include "SRP6.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <string_view>
#include <limits>
#include <chrono>
#include <mutex>

namespace
{
    /// `Bot.Quest.RewardedAtAttach` - quests every bot holds as rewarded from its login on (the retail
    /// account-wide unlocks a bot has no account history for: 79573, the War Within intro skip). A quest already
    /// rewarded or missing from quest_template is left alone; the reward is the core's own record
    /// (Player::SetRewardedQuest), saved with the character, with no XP, money or items.
    void RewardAttachQuests(Player* player)
    {
        std::string const setting = sConfigMgr->GetStringDefault("Bot.Quest.RewardedAtAttach", "79573");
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
}

namespace
{
    // The highest game account index on one Battle.net account (`account.battlenet_index` is a smallint unsigned).
    constexpr uint16 BOT_MAX_GAME_ACCOUNT_INDEX = 65535;

    // Game accounts are named "<bnetAccountId>#<index>" (see
    // Battlenet::AccountMgr::CreateBattlenetAccount / AccountMgr::CreateAccount).
    std::string MakeGameAccountName(uint32 bnetAccountId, uint16 index)
    {
        return std::to_string(bnetAccountId) + "#" + std::to_string(index);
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
    BotWorldIndex::Build();
    sBotGuideMgr->Load();

    // The event-summoned bosses a dungeon run's full clear excludes (`world.instance_event_summoned`, a fact about instance maps,
    // so it is loaded once here beside the routes rather than per run.
    sBotDungeonMgr->LoadEventSummoned();
    sBotDungeonMgr->LoadEntryQuests();

    // The authored traversal links a dungeon run's march may cross:
    // `characters.bot_nav_link`, `verified = 1` only, loaded here beside the
    // event-summoned bosses for the same reason - it is a fact about instance
    // maps, not about a run. `.bots navlinks reload` re-runs this at runtime.
    sBotDungeonMgr->LoadNavLinks();
    sBotDungeonMgr->LoadDungeonGates();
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
    // The (ScriptName, EventMap event id) -> spell table of the boss-script prediction.
    sBotHealPredict->LoadBossEvents();
    // The learned damage, healing and rite tables of the instance controller's projection (bot_dps_model and its kin).
    sBotOutputModel->Load();
    // The auras and casts that end in an area spell at a known centre (bot_hazard_spell_area).
    BotHazard::LoadSpellAreas();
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
    // The guide-step stops, before the pool's first reconcile reads them (a stopped
    // bot is not logged in). Rows another build wrote are deleted here.
    sBotQuestMgr->LoadStoppedBots();
    // Route cursors written as a raw index get their Zygor step from the routes loaded now.
    sBotQuestMgr->ConvertRouteCursors();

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
    sBotRouter->Load();

    // Resolve the Chromie Time policy (Bot.ChromieTime.Expansion): the timeline every bot
    // without one is put into, so it levels with the world scaled to it.
    ResolveChromieTimePolicy();

    // The stage-file runner's keys; its `Bot.Stage.File` starts on the first `Update`, once the world is up.
    sBotStageMgr->Load();

    if (!sConfigMgr->GetBoolDefault("Bot.Enabled", false))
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

    sBotPoolMgr->Update(diff);
    // The stage-file run's lines of this tick (`.bots stage`, `Bot.Stage.File`).
    sBotStageMgr->Update(diff);
    // The learned enemy spell damage's periodic write-back.
    sBotHealPredict->Update(diff);
    // The timeline fights that went quiet get their summary.
    if (sBotTimeline->IsEnabled())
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
            AcknowledgeTeleport(player, session);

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
        bool bagsDone;
        {
            std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
            bagsDone = _bagsEnsured.contains(entry.first);
        }
        if (player->IsInWorld() && !bagsDone)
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

        player->SetPlayerAI(new BotAI(player));
        BotEvent("Pool", "login", "attached").Bot(player).Emit();

        RewardAttachQuests(player);

        RemoveSkippedCreationStun(player);

        // A bot saved under the world (off the navmesh, no floor under it, the ground far above)
        // never gets a path; the login probe moves it out before its first walk.
        if (player->IsInWorld())
            BotSteer::CheckUnderworld(player, "login");
    }

    // The Dungeon Finder layer, on the world thread. It writes the core finder's state
    // and the bot managers' tables (login, pool holds, stuck records), none of which are safe
    // from a map worker, so it is driven from here and not from BotAI::UpdateAI. Collected
    // first: a sweep may log a bot in and so write _botSessions.
    {
        std::vector<Player*> lfgBots;
        lfgBots.reserve(_botSessions.size());
        for (auto const& entry : _botSessions)
            if (Player* player = entry.second->GetPlayer())
                if (player->IsInWorld())
                    lfgBots.push_back(player);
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

void BotMgr::AcknowledgeTeleport(Player* bot, WorldSession* session)
{
    if (bot->GetTeleportState() == TeleportState::WaitingForTeleportAck)
    {
        // Movement planned from the old position is stale once the ack lands the bot. Player::TeleportTo interrupts the
        // spline but only deactivates the top movement generator, which resumes after the teleport toward its old
        // point (a bot GM-ported off its walk heads back for it, through the air where the old path has no floor),
        // and the bot's own update runs between TeleportTo and this ack and can start a new walk from the old
        // position: the ack only relocates the bot, and that spline carries it back along the old path on the next
        // map update and undoes the teleport (the bot is back at its old spot seconds later). A client resets its movement on a teleport; the stand-in drops both before the ack, and
        // the bot's next update plans from the landing. A taxi flight keeps its path.
        MovementGeneratorType const motion = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        bool const liveSpline = bot->IsSplineEnabled();
        if (!bot->IsInFlight() && (liveSpline || motion != MAX_MOTION_TYPE))
        {
            G3D::Vector3 const fin = liveSpline ? bot->movespline->FinalDestination() : G3D::Vector3::zero();
            BotEvent("Travel", "teleport", "movement_dropped").Bot(bot).By("framework").UInt("motion", uint32(motion))
                .Bool("live_spline", liveSpline).Real("spline_x", fin.x).Real("spline_y", fin.y).Real("spline_z", fin.z)
                .Real("to_x", bot->GetTeleportDest().Location.GetPositionX()).Real("to_y", bot->GetTeleportDest().Location.GetPositionY())
                .Real("to_z", bot->GetTeleportDest().Location.GetPositionZ()).Emit();
            if (liveSpline)
            {
                bot->SetUnitMovementFlags(bot->GetUnitMovementFlags() & MOVEMENTFLAG_MASK_HAS_PLAYER_STATUS_OPCODE);
                bot->movespline->_Interrupt();
            }
            bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
            bot->ClearUnitState(UNIT_STATE_MOVING);
        }
        WorldPackets::Movement::MoveTeleportAck ack((WorldPacket(CMSG_MOVE_TELEPORT_ACK)));
        ack.MoverGUID = bot->GetGUID();
        session->HandleMoveTeleportAck(ack);
        sBotQuestMgr->NoteTeleport(bot->GetGUID());
        return;
    }

    // A *far* (cross-map) teleport goes through two more client responses a
    // socket-less session never sends - the suspend-token response and the world
    // port response - and nothing on the server completes it on its own: the
    // player has already been removed from the old map and would wait in
    // `WaitingForSuspendTokenResponse` forever (the only automatic completion is
    // `WorldSession::LogoutPlayer`). `WorldSession::HandleMoveWorldportAck` is the
    // public entry point the core declares for server-side callers and has no
    // state precondition, so a bot's transfer is finished with it directly. This
    // is what makes a cross-map flight, an instant-taxi hop or a `.bots teleport`
    // between continents land instead of stranding the bot between maps.
    TeleportState const state = bot->GetTeleportState();
    if (state == TeleportState::WaitingForSuspendTokenResponse || state == TeleportState::WaitingForWorldPortAck)
    {
        session->HandleMoveWorldportAck();
        sBotQuestMgr->NoteTeleport(bot->GetGUID());
    }
}

namespace
{
    constexpr uint32 AREA_TRIGGER_SCAN_MS = 250;
    constexpr uint32 AREA_TRIGGER_TELEPORT_LOOP_MS = 10 * IN_MILLISECONDS;
    // An unconfirmed teleport trigger's enter is re-sent this often while the bot stays inside, at most
    // AREA_TRIGGER_PORT_RETRIES times: the retries span the loop detector's 10 s window.
    constexpr uint32 AREA_TRIGGER_PORT_RETRY_MS = 2 * IN_MILLISECONDS;
    constexpr uint32 AREA_TRIGGER_PORT_RETRIES = 5;
}

void BotMgr::BuildAreaTriggerIndex()
{
    _areaTriggerIndex.clear();
    uint32 count = 0;
    for (AreaTriggerEntry const* at : sAreaTriggerStore)
    {
        IndexedAreaTrigger indexed;
        indexed.Entry = at;
        float reach = 0.0f;
        switch (at->GetShapeType())
        {
            case AreaTriggerShapeType::Sphere:
            case AreaTriggerShapeType::Cylinder:
                reach = at->Radius;
                break;
            case AreaTriggerShapeType::Box:
                reach = std::sqrt(at->BoxLength * at->BoxLength + at->BoxWidth * at->BoxWidth) / 2.0f;
                break;
            default:    // polygon (vertices in ObjectMgr) or unknown: no box, IsInAreaTrigger decides
                reach = -1.0f;
                break;
        }
        if (reach >= 0.0f)
        {
            reach += 1.0f;
            indexed.MinX = at->Pos.X - reach; indexed.MaxX = at->Pos.X + reach;
            indexed.MinY = at->Pos.Y - reach; indexed.MaxY = at->Pos.Y + reach;
        }
        else
        {
            indexed.MinX = indexed.MinY = -std::numeric_limits<float>::max();
            indexed.MaxX = indexed.MaxY = std::numeric_limits<float>::max();
        }
        _areaTriggerIndex[at->ContinentID].push_back(indexed);
        ++count;
    }
    TC_LOG_INFO("server.loading", ">> Bot area-trigger stand-in: indexed {} AreaTrigger.db2 entries on {} maps", count, _areaTriggerIndex.size());
}

void BotMgr::FindAreaTriggersAt(Player const* bot, uint32 mapId, float x, float y, float z, std::vector<AreaTriggerEntry const*>& out) const
{
    auto const itr = _areaTriggerIndex.find(mapId);
    if (itr == _areaTriggerIndex.end())
        return;
    Position const point(x, y, z);
    for (IndexedAreaTrigger const& indexed : itr->second)
    {
        if (x < indexed.MinX || x > indexed.MaxX || y < indexed.MinY || y > indexed.MaxY)
            continue;
        AreaTriggerEntry const* at = indexed.Entry;
        // Player::IsInAreaTrigger's tests, made for a unit at \a point instead of the player's own position.
        if (bot && (at->PhaseID || at->PhaseGroupID || at->PhaseUseFlags)
            && !PhasingHandler::InDbPhaseShift(bot, at->PhaseUseFlags, at->PhaseID, at->PhaseGroupID))
            continue;
        Position const atPos(at->Pos.X, at->Pos.Y, at->Pos.Z, at->BoxYaw);
        bool inside = false;
        switch (at->GetShapeType())
        {
            case AreaTriggerShapeType::Sphere:
                inside = point.IsInDist(&atPos, at->Radius);
                break;
            case AreaTriggerShapeType::Box:
                inside = point.IsWithinBox(atPos, at->BoxLength / 2.f, at->BoxWidth / 2.f, at->BoxHeight / 2.f);
                break;
            case AreaTriggerShapeType::Polygon:
            {
                AreaTriggerPolygon const* polygon = sObjectMgr->GetAreaTriggerPolygon(at->ID);
                inside = polygon && !(polygon->Height && z > at->Pos.Z + *polygon->Height) && point.IsInPolygon2D(atPos, polygon->Vertices);
                break;
            }
            case AreaTriggerShapeType::Cylinder:
                inside = point.IsWithinVerticalCylinder(atPos, at->Radius, at->BoxHeight);
                break;
            default:
                break;
        }
        if (inside)
            out.push_back(at);
    }
}

namespace
{
    /// A scene's Lua text: the SceneScript chain from \a sceneScriptId (NextSceneScriptID), each record's SceneScriptText.
    void AppendSceneScriptChain(int32 sceneScriptId, std::string& out)
    {
        for (uint32 guard = 0; sceneScriptId > 0 && guard < 64; ++guard)
        {
            if (SceneScriptTextEntry const* text = sSceneScriptTextStore.LookupEntry(uint32(sceneScriptId)))
                if (text->Script)
                {
                    out += text->Script;
                    out += '\n';
                }

            SceneScriptEntry const* script = sSceneScriptStore.LookupEntry(uint32(sceneScriptId));
            if (!script)
                break;
            sceneScriptId = int32(script->NextSceneScriptID);
        }
    }

    /// The Lua of a scene package: its members in OrderIndex order, a child package inlined where it is a member.
    void AppendScenePackage(std::unordered_map<uint32, std::vector<SceneScriptPackageMemberEntry const*>> const& members,
        uint32 packageId, std::string& out, uint32 depth)
    {
        if (depth > 4)
            return;
        auto itr = members.find(packageId);
        if (itr == members.end())
            return;
        for (SceneScriptPackageMemberEntry const* member : itr->second)
        {
            if (member->SceneScriptID > 0)
                AppendSceneScriptChain(member->SceneScriptID, out);
            if (member->ChildSceneScriptPackageID > 0 && uint32(member->ChildSceneScriptPackageID) != packageId)
                AppendScenePackage(members, uint32(member->ChildSceneScriptPackageID), out, depth + 1);
        }
    }

    /// Longest a bot holds a scene for its scripted waits before it sends the remaining events at once.
    constexpr uint32 SCENE_TRIGGER_MAX_DELAY_MS = 30 * IN_MILLISECONDS;

    /// `str` with every Lua line comment (`--` to the end of its line, the newline kept) removed. A `--` inside
    /// a string literal counts as a comment too, and a `--[[ ]]` block loses only its first line.
    std::string StripSceneLuaComments(std::string const& lua)
    {
        std::string out;
        out.reserve(lua.size());
        std::size_t pos = 0;
        while (pos < lua.size())
        {
            std::size_t const dash = lua.find("--", pos);
            if (dash == std::string::npos)
            {
                out.append(lua, pos, std::string::npos);
                break;
            }
            out.append(lua, pos, dash - pos);
            pos = lua.find('\n', dash + 2);
            if (pos == std::string::npos)
                break;
        }
        return out;
    }

    bool IsSceneLuaSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
    bool IsSceneLuaDigit(char c) { return c >= '0' && c <= '9'; }
    bool IsSceneLuaWordChar(char c) { return IsSceneLuaDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

    std::size_t SkipSceneLuaSpace(std::string_view text, std::size_t pos)
    {
        while (pos < text.size() && IsSceneLuaSpace(text[pos]))
            ++pos;
        return pos;
    }

    /// `<name>\s*\(\s*"<arg>"\s*\)` at \a pos: the end of the call, \a arg the text between the quotes (no quote
    /// inside; empty only when \a allowEmpty). 0 when the text at \a pos is not that call.
    std::size_t MatchSceneLuaStringCall(std::string_view text, std::size_t pos, std::string_view name, bool allowEmpty, std::string_view& arg)
    {
        if (text.substr(pos, name.size()) != name)
            return 0;
        pos = SkipSceneLuaSpace(text, pos + name.size());
        if (pos >= text.size() || text[pos] != '(')
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 1);
        if (pos >= text.size() || text[pos] != '"')
            return 0;
        std::size_t const close = text.find('"', pos + 1);
        if (close == std::string_view::npos || (!allowEmpty && close == pos + 1))
            return 0;
        arg = text.substr(pos + 1, close - pos - 1);
        pos = SkipSceneLuaSpace(text, close + 1);
        if (pos >= text.size() || text[pos] != ')')
            return 0;
        return pos + 1;
    }

    /// `Wait\s*\(\s*<number>\s*\)` at \a pos, the number `[0-9]*\.?[0-9]+`: the end of the call, \a number its text.
    /// 0 when the text at \a pos is not that call.
    std::size_t MatchSceneLuaWait(std::string_view text, std::size_t pos, std::string_view& number)
    {
        if (text.substr(pos, 4) != "Wait")
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 4);
        if (pos >= text.size() || text[pos] != '(')
            return 0;
        pos = SkipSceneLuaSpace(text, pos + 1);
        std::size_t const start = pos;
        while (pos < text.size() && IsSceneLuaDigit(text[pos]))
            ++pos;
        if (pos < text.size() && text[pos] == '.')
        {
            std::size_t const fraction = ++pos;
            while (pos < text.size() && IsSceneLuaDigit(text[pos]))
                ++pos;
            if (pos == fraction)
                return 0;
        }
        else if (pos == start)
            return 0;
        number = text.substr(start, pos - start);
        pos = SkipSceneLuaSpace(text, pos);
        if (pos >= text.size() || text[pos] != ')')
            return 0;
        return pos + 1;
    }

    /// The `TriggerServerEvent` calls of a scene package's Lua, in source order, each with the `Wait(<s>)` seconds
    /// before it (capped at \a maxDelayMs) and the last `WaitForTrigger("<x>")` since the previous event. Comments
    /// are stripped first. A `Wait` counts only after a character that is none of a word character, `:` or `.`
    /// (`self:Wait(timer)` and `foo.Wait(1)` are not scene time), or at the start of the text; that character
    /// belongs to the call, so a `Wait` straight after a matched call's `)` does not count. Calls do not overlap:
    /// the scan resumes after a matched call.
    std::vector<BotMgr::SceneTriggerEvent> ScanSceneLuaTriggers(std::string const& luaWithComments, uint32 maxDelayMs)
    {
        constexpr std::string_view waitName = "Wait";
        constexpr std::string_view triggerName = "TriggerServerEvent";
        std::string const stripped = StripSceneLuaComments(luaWithComments);
        std::string_view const text = stripped;
        std::vector<BotMgr::SceneTriggerEvent> list;
        float delaySeconds = 0.0f;
        std::string waitFor;
        std::size_t pos = 0;      // the end of the last matched call
        std::size_t nextWait = text.find(waitName);
        std::size_t nextTrigger = text.find(triggerName);
        while (nextWait != std::string_view::npos || nextTrigger != std::string_view::npos)
        {
            std::string_view arg;
            std::size_t end = 0;
            // A `Wait` call starts at the character before it; whichever call starts first is the one matched.
            std::size_t const waitStart = nextWait == std::string_view::npos ? nextWait : (nextWait ? nextWait - 1 : 0);
            if (waitStart != std::string_view::npos && (nextTrigger == std::string_view::npos || waitStart < nextTrigger))
            {
                std::size_t const at = nextWait;
                if (at == 0 || (at > pos && text[at - 1] != ':' && text[at - 1] != '.' && !IsSceneLuaWordChar(text[at - 1])))
                {
                    if ((end = MatchSceneLuaWait(text, at, arg)) != 0)
                        delaySeconds += std::stof(std::string(arg));
                }
                if (!end && (end = MatchSceneLuaStringCall(text, at, "WaitForTrigger", true, arg)) != 0)
                    waitFor = arg;
                if (!end)
                    nextWait = text.find(waitName, at + 1);
            }
            else
            {
                std::size_t const at = nextTrigger;
                if ((end = MatchSceneLuaStringCall(text, at, triggerName, false, arg)) != 0)
                {
                    BotMgr::SceneTriggerEvent& event = list.emplace_back();
                    event.Name = arg;
                    // capped in float: a delay beyond uint32's range has no integer value
                    float const delayMs = delaySeconds * 1000.0f;
                    event.DelayMs = delayMs >= float(maxDelayMs) ? maxDelayMs : delayMs > 0.0f ? uint32(delayMs) : 0;
                    event.WaitFor = waitFor;
                    waitFor.clear();
                }
                else
                    nextTrigger = text.find(triggerName, at + 1);
            }
            if (end)
            {
                pos = end;
                if (nextWait != std::string_view::npos && nextWait < pos)
                    nextWait = text.find(waitName, pos);
                if (nextTrigger != std::string_view::npos && nextTrigger < pos)
                    nextTrigger = text.find(triggerName, pos);
            }
        }
        return list;
    }
}

void BotMgr::BuildSceneTriggerIndex()
{
    uint32 const startMs = getMSTime();
    _sceneTriggerIndex.clear();

    std::unordered_map<uint32, std::vector<SceneScriptPackageMemberEntry const*>> members;
    for (SceneScriptPackageMemberEntry const* member : sSceneScriptPackageMemberStore)
        if (member->SceneScriptPackageID)
            members[member->SceneScriptPackageID].push_back(member);
    for (auto& [packageId, list] : members)
        std::stable_sort(list.begin(), list.end(), [](SceneScriptPackageMemberEntry const* a, SceneScriptPackageMemberEntry const* b)
        {
            return a->OrderIndex < b->OrderIndex;
        });

    uint32 events = 0;
    for (SceneScriptPackageEntry const* package : sSceneScriptPackageStore)
    {
        std::string lua;
        AppendScenePackage(members, package->ID, lua, 0);
        if (lua.find("TriggerServerEvent") == std::string::npos)
            continue;

        // Source order of the three calls that matter to the server: `Wait(<s>)` (time), `WaitForTrigger("<x>")`
        // (a block on a trigger) and `TriggerServerEvent("<NAME>")` (the CMSG_SCENE_TRIGGER_EVENT a client sends).
        std::vector<SceneTriggerEvent> list = ScanSceneLuaTriggers(lua, SCENE_TRIGGER_MAX_DELAY_MS);
        if (list.empty())
            continue;
        events += list.size();
        _sceneTriggerIndex.emplace(package->ID, std::move(list));
    }

    TC_LOG_INFO("server.loading", ">> Bot scene triggers: {} TriggerServerEvent calls in {} scene packages ({} package members) in {} ms",
        events, _sceneTriggerIndex.size(), sSceneScriptPackageMemberStore.GetNumRows(), GetMSTimeDiffToNow(startMs));
}

std::vector<BotMgr::SceneTriggerEvent> const* BotMgr::GetSceneTriggerEvents(uint32 sceneScriptPackageId) const
{
    auto itr = _sceneTriggerIndex.find(sceneScriptPackageId);
    return itr == _sceneTriggerIndex.end() ? nullptr : &itr->second;
}

bool BotMgr::PlayBotSceneTriggers(Player* bot, uint32 sceneInstanceId, SceneTemplate const* sceneTemplate, uint32 elapsedMs, uint32& nextEvent) const
{
    if (!bot || !sceneTemplate)
        return true;

    std::vector<SceneTriggerEvent> const* events = GetSceneTriggerEvents(sceneTemplate->ScenePackageId);
    if (!events)
        return true;

    while (nextEvent < events->size())
    {
        SceneTriggerEvent const& event = (*events)[nextEvent];
        if (elapsedMs < event.DelayMs)
            return false;

        ++nextEvent;
        BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "trigger").UInt("scene", sceneTemplate->SceneId).Str("trigger", event.Name)
            .UInt("package", sceneTemplate->ScenePackageId).UInt("instance", sceneInstanceId).UInt("ms", elapsedMs).Str("wait_for", event.WaitFor).Emit();

        WorldPackets::Scenes::SceneTriggerEvent packet((WorldPacket(CMSG_SCENE_TRIGGER_EVENT)));
        packet.SceneInstanceID = sceneInstanceId;
        packet.Event = event.Name;
        bot->GetSession()->HandleSceneTriggerEvent(packet);

        // A trigger can end the scene (or move the bot off the map): the rest is the scene's no longer.
        if (!bot->IsInWorld() || !bot->GetSceneMgr().HasScene(sceneInstanceId))
            return true;
    }
    return true;
}

void BotMgr::CompleteBotMovie(Player* bot, WorldSession* session)
{
    // Movie.db2 carries no length; a client plays the file and then reports. A fixed hold stands in for it.
    static constexpr uint32 BOT_MOVIE_HOLD_MS = 10000;

    ObjectGuid::LowType const key = bot->GetGUID().GetCounter();
    uint32 const movie = bot->GetMovie();
    uint32 const nowMs = getMSTime();
    {
        std::lock_guard<std::mutex> lock(_botMovieMutex);
        auto itr = _botMovieStart.find(key);
        if (!movie)
        {
            if (itr != _botMovieStart.end())
                _botMovieStart.erase(itr);
            return;
        }
        if (itr == _botMovieStart.end() || itr->second.first != movie)
        {
            _botMovieStart[key] = { movie, nowMs };
            BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "movie_started").UInt("movie", movie).Emit();
            return;
        }
        if (getMSTimeDiff(itr->second.second, nowMs) < BOT_MOVIE_HOLD_MS)
            return;
        _botMovieStart.erase(itr);
    }

    if (!bot->IsInWorld())
        return;

    BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "movie_complete").UInt("movie", movie).Emit();
    WorldPackets::Misc::CompleteMovie packet((WorldPacket(CMSG_COMPLETE_MOVIE)));
    session->HandleCompleteMovie(packet);
}

void BotMgr::AnswerPlayerChoice(Player* bot, WorldSession* session)
{
    if (!bot->IsInWorld())
        return;

    InteractionData& interaction = bot->PlayerTalkClass->GetInteractionData();
    if (interaction.Type != PlayerInteractionType::PlayerChoice)
        return;
    PlayerChoiceData* choice = interaction.GetPlayerChoice();
    if (!choice)
        return;

    uint32 const choiceId = choice->GetChoiceId();
    uint32 specId = 0;
    uint32 const responseId = sBotSpecMgr->ChooseSpecChoiceResponse(bot, choiceId, specId);
    if (!responseId)
        return;

    Optional<uint16> const identifier = choice->FindClientIdentifierById(responseId);
    if (!identifier)
    {
        BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "choice_not_offered").UInt("choice", choiceId)
            .UInt("response", responseId).UInt("spec", specId).Emit();
        interaction.Reset();
        return;
    }

    BotEvent("Guide", "interact", "scene").Bot(bot).Str("result", "choice_picked").UInt("choice", choiceId).UInt("response", responseId)
        .UInt("spec", specId).Str("spec_name", BotRotationMgr::GetSpecName(specId)).Emit();

    WorldPackets::Quest::ChoiceResponse packet((WorldPacket(CMSG_CHOICE_RESPONSE)));
    packet.ChoiceID = int32(choiceId);
    packet.ResponseIdentifier = *identifier;
    session->HandlePlayerChoiceResponse(packet);

    // The client closes the choice frame once it answered.
    if (bot->IsInWorld() && bot->PlayerTalkClass->GetInteractionData().Type == PlayerInteractionType::PlayerChoice)
        bot->PlayerTalkClass->GetInteractionData().Reset();
}

void BotMgr::ReportAreaTriggers(Player* bot, WorldSession* session)
{
    if (!bot->IsInWorld() || bot->IsInFlight() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    uint32 const now = getMSTime();
    AreaTriggerPresence& presence = _areaTriggerPresence[bot->GetGUID()];
    if (presence.MapId != bot->GetMapId())
    {
        // A new map: what the bot stood in on the old one is gone, and the first scan reports what it lands in.
        presence.MapId = bot->GetMapId();
        presence.Inside.clear();
        presence.NextScanMs = now;
    }
    if (int32(now - presence.NextScanMs) < 0)
        return;
    presence.NextScanMs = now + AREA_TRIGGER_SCAN_MS;

    BotPerf::Scope const perfScope(BotPerf::Id::AreaTriggerScan);

    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    std::vector<uint32> inside;
    auto scanMap = [&](uint32 mapId)
    {
        auto itr = _areaTriggerIndex.find(mapId);
        if (itr == _areaTriggerIndex.end())
            return;
        for (IndexedAreaTrigger const& indexed : itr->second)
        {
            if (x < indexed.MinX || x > indexed.MaxX || y < indexed.MinY || y > indexed.MaxY)
                continue;
            if (bot->IsInAreaTrigger(indexed.Entry))
                inside.push_back(indexed.Entry->ID);
        }
    };
    scanMap(bot->GetMapId());
    for (auto const& [visibleMapId, _] : bot->GetPhaseShift().GetVisibleMapIds())
        if (visibleMapId != bot->GetMapId())
            scanMap(visibleMapId);
    std::sort(inside.begin(), inside.end());
    inside.erase(std::unique(inside.begin(), inside.end()), inside.end());

    uint32 const mapId = bot->GetMapId();

    // The packet the client sends (CMSG_AREA_TRIGGER), through the core's own handler: it re-tests containment and
    // runs the quest credit, scripts, rested state and teleports as for a player. The framework's only sender.
    auto sendAreaTrigger = [&](uint32 id, bool enteredTrigger)
    {
        WorldPackets::AreaTrigger::AreaTrigger packet((WorldPacket(CMSG_AREA_TRIGGER)));
        packet.AreaTriggerID = int32(id);
        packet.Entered = enteredTrigger;
        session->HandleAreaTriggerOpcode(packet);
    };
    // The port a teleport trigger's enter started; the pending entry is confirmed by the bot being found outside it.
    auto notePort = [&](uint32 id)
    {
        if (bot->IsBeingTeleported() || bot->GetMapId() != mapId)
        {
            presence.LastTeleportTrigger = id;
            presence.LastTeleportMs = now;
        }
        presence.PortPendingTrigger = id;
        presence.PortRetryMs = now + AREA_TRIGGER_PORT_RETRY_MS;
    };

    // A teleport trigger's enter whose port did not happen: the handler refused it (a transfer abort, a condition), or
    // the bot was moved back into the trigger before a scan saw it outside. A client in that spot has sent its packet
    // and the server dropped it; the stand-in re-sends the enter while the bot stays inside, every
    // AREA_TRIGGER_PORT_RETRY_MS and at most AREA_TRIGGER_PORT_RETRIES times (a trigger that always refuses the bot
    // is not re-sent per scan). Leaving the trigger confirms the port and ends the retries.
    if (presence.PortPendingTrigger)
    {
        uint32 const pending = presence.PortPendingTrigger;
        bool const stillInside = std::binary_search(inside.begin(), inside.end(), pending)
            && std::binary_search(presence.Inside.begin(), presence.Inside.end(), pending);
        if (!stillInside)
        {
            presence.PortPendingTrigger = 0;
            presence.PortRetries = 0;
        }
        else if (int32(now - presence.PortRetryMs) >= 0)
        {
            if (presence.PortRetries >= AREA_TRIGGER_PORT_RETRIES)
            {
                BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "stays").UInt("trigger", pending).UInt("map", mapId)
                    .UInt("retries", presence.PortRetries).Emit();
                presence.PortPendingTrigger = 0;
                presence.PortRetries = 0;
            }
            else
            {
                ++presence.PortRetries;
                BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "resend").UInt("trigger", pending).UInt("map", mapId)
                    .UInt("retry", presence.PortRetries).UInt("retries_max", AREA_TRIGGER_PORT_RETRIES).Real("x", x).Real("y", y)
                    .Real("z", bot->GetPositionZ()).Emit();
                sendAreaTrigger(pending, true);
                notePort(pending);
                if (!bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting || bot->GetMapId() != mapId)
                    return;
            }
        }
    }

    if (inside == presence.Inside)
        return;

    std::vector<uint32> left;
    std::set_difference(presence.Inside.begin(), presence.Inside.end(), inside.begin(), inside.end(), std::back_inserter(left));
    std::vector<uint32> entered;
    std::set_difference(inside.begin(), inside.end(), presence.Inside.begin(), presence.Inside.end(), std::back_inserter(entered));
    presence.Inside = inside;

    for (uint32 id : left)
    {
        BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "leave").UInt("trigger", id).UInt("map", mapId).Emit();
        sendAreaTrigger(id, false);
    }

    for (auto itr = entered.begin(); itr != entered.end(); ++itr)
    {
        uint32 const id = *itr;
        // The handler may teleport the bot (areatrigger_teleport, a script): the rest of this scan's entries
        // belong to a position the bot no longer holds - they were never reported, so they leave the set and
        // the next scan after the transfer re-reads them.
        if (!bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting || bot->GetMapId() != mapId)
        {
            for (auto unsent = itr; unsent != entered.end(); ++unsent)
                presence.Inside.erase(std::remove(presence.Inside.begin(), presence.Inside.end(), *unsent), presence.Inside.end());
            break;
        }
        AreaTriggerTeleport const* const teleport = sObjectMgr->GetAreaTrigger(id);
        bool const teleportTrigger = teleport != nullptr;
        // A bot of a live dungeon run leaves the run only through the run's own
        // departure (`BotLfgMgr::QueueLeaveDungeonRun`); the instance's exit trigger would put it
        // on its LFG return point mid-run and split the party. The enter is not sent and the
        // trigger stays in `Inside`, so the refusal is said once per entry.
        if (teleportTrigger && teleport->Loc.GetMapId() != mapId && sBotDungeonMgr->HoldsRunOnMap(bot))
        {
            BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "refused_run").UInt("trigger", id).UInt("map", mapId)
                .UInt("to_map", teleport->Loc.GetMapId()).Real("to_x", teleport->Loc.GetPositionX()).Real("to_y", teleport->Loc.GetPositionY())
                .Real("to_z", teleport->Loc.GetPositionZ()).Real("x", x).Real("y", y).Real("z", bot->GetPositionZ()).Emit();
            continue;
        }
        BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "enter").UInt("trigger", id).UInt("map", mapId)
            .Bool("teleport_trigger", teleportTrigger).Emit();
        if (teleportTrigger && presence.LastTeleportTrigger == id && getMSTimeDiff(presence.LastTeleportMs, now) < AREA_TRIGGER_TELEPORT_LOOP_MS)
            BotEvent("Travel", "navlink", "areatrigger").Bot(bot).Str("what", "reenter").UInt("trigger", id).UInt("map", mapId).Emit();
        sendAreaTrigger(id, true);
        if (teleportTrigger)
        {
            presence.PortRetries = 0;
            notePort(id);
        }
    }
}

void BotMgr::AcceptResurrectRequest(Player* bot, WorldSession* session)
{
    // The stand-up of a request answered on an earlier tick: `ResurrectUsingRequestData`
    // starts the port (or the near teleport) first and revives when it completes, so
    // "the answer landed" is this transition - and it is the line that says *where*.
    if (bot->IsAlive())
    {
        // The stand-up is the `Combat.death.revived` row (how=resurrected_by_player, the position on the row); the
        // resurrecter is on the `Combat.death.resurrection_answer` row written at the answer.
        {
            std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
            _resurrectAnswered.erase(bot->GetGUID());
        }
        return;
    }

    // Nothing to answer: no request at all, or a guid left over from an answer
    // that never landed (the request went away - a decline, or the player died
    // again - and a stale entry must never mask a *new* request).
    if (!bot->IsResurrectRequested())
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _resurrectAnswered.erase(bot->GetGUID());
        return;
    }

    // An accepted request whose teleport is still waiting for its acknowledgement: `ResurrectUsingRequestData`
    // scheduled DELAYED_RESURRECT_PLAYER, which reads the request data when the teleport lands. A self-bot's
    // client acknowledges a few ticks later, so the request is still pending here; answering it again would
    // spend a second charge or, with the charge just spent, clear the data that delayed resurrection reads.
    if (bot->IsBeingTeleported())
        return;

    ObjectGuid const casterGuid = bot->GetResurrectRequestCasterGUID();
    if (casterGuid.IsEmpty())
        return;

    Player* const caster = ObjectAccessor::GetPlayer(*bot, casterGuid);
    std::string const casterName = caster ? caster->GetName() : casterGuid.ToString();

    // The game's own one-battle-res-per-encounter allowance is the encounter's
    // combat-resurrection charge, spent by the handler below while the encounter
    // is in progress. A request that charge cannot pay for is *declined* (the
    // state a client reaches when its request timer expires) rather than held:
    // the corpse rules must not wait behind a request that cannot be answered.
    //
    // Keep this test identical to the handler's own refusal
    // (`WorldSession::HandleResurrectResponse`: `IsEncounterInProgress() &&
    // !GetCombatResurrectionCharges()`) and do NOT narrow it - not to
    // `caster->IsInCombat()`, not to "the caster is in the encounter". The
    // handler bare-returns on that path *without* clearing the request, so a
    // request it refuses would sit pending for ever with nothing able to answer
    // it; the `ClearResurrectRequestData()` below is what closes that hole and
    // is therefore load-bearing, not defensive. And it now has a second
    // consequence: `BotAI::HandleCorpseRecovery` holds any corpse whose bot has
    // a pending request, so a request that can never be answered strands that
    // bot in the instance for good. Change either half only together.
    if (caster)
        if (InstanceScript* instance = caster->GetInstanceScript())
            if (instance->IsEncounterInProgress() && !instance->GetCombatResurrectionCharges())
            {
                BotEvent("Combat", "death", "resurrection_answer").Bot(bot).Str("what", "declined").Str("resurrecter", casterName)
                    .Str("resurrecter_guid", casterGuid.ToString()).Str("reason", "combat_resurrection_charge_spent").Emit();
                bot->ClearResurrectRequestData();
                sBotRotationMgr->NoteBattleResOutcome(casterGuid, bot, false);
                return;
            }

    // Whether this was a battle res is the *resurrecter's* state: a dead player
    // leaves combat on death, so the bot's own flag cannot tell the two apart.
    bool const battleRes = caster && caster->IsInCombat();
    BotEvent("Combat", "death", "resurrection_answer").Bot(bot).Str("what", "accepted").Str("resurrecter", casterName)
        .Str("resurrecter_guid", casterGuid.ToString()).Bool("battle_res", battleRes).Emit();
    if (battleRes)
        sBotRotationMgr->NoteBattleResOutcome(casterGuid, bot, true);

    // The core's own answer path, on the bot's own session: it re-checks the
    // guards (the player must be dead, the request must be by *this* resurrecter),
    // spends the encounter's charge, and ends in `Player::ResurrectUsingRequestData`.
    WorldPackets::Misc::ResurrectResponse response((WorldPacket(CMSG_RESURRECT_RESPONSE)));
    response.Resurrecter = casterGuid;
    response.Response = 0;                             // Accept = 0, Decline = 1, Timeout = 2
    session->HandleResurrectResponse(response);

    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _resurrectAnswered.insert(bot->GetGUID());
}

namespace
{
    /// How far above the floor under it a bot still counts as standing on it, in yards. A bot's
    /// position is where its own movement put it - the navmesh path it walks, whose polygons lie up
    /// to about a yard off the collision floor `GetMapHeight` reads (a bot standing on the Sentinel
    /// Hill tower reads 0.78 yd above it) - while `MotionMaster::MoveFall` already starts a fall at
    /// 0.1 yd. Within this height the fall is over; above it a client would still be falling.
    constexpr float BOT_LANDED_HEIGHT_YD = 2.0f;

    /// How far from a landing bot (above or below it) a navmesh polygon may lie and still be its floor.
    constexpr float BOT_NAV_LANDING_YD = 8.0f;

    /// The navmesh surface a landing bot stands on where the collision has no floor: a polygon within
    /// BOT_NAV_LANDING_YD of the bot that lies more than BOT_LANDED_HEIGHT_YD over the collision floor, with nothing
    /// solid between it and the bot. The mmaps generator lays such polygons on a liquid surface the server reads no
    /// liquid for (the venom pool of The Twin Fangs: polygons at z 467 over a collision floor at z 444.8, the creatures
    /// standing in it at z 464.6). A polygon above the bot counts only when `allowAbove` (a charge that ends inside the
    /// pool, under its surface). NaN when there is none.
    float NavLandingZ(Player* bot, float x, float y, float z, float collisionFloor, bool hasCollisionFloor, bool allowAbove)
    {
        Map* const map = bot->GetMap();
        BotSteer::PolyHit const hit = BotSteer::NearestPoly(BotSteer::NavQuery(map, bot->GetPhaseShift(), x, y), x, y, z, { 1.0f },
            BOT_NAV_LANDING_YD);
        if (!hit.Found || std::fabs(hit.Z - z) > BOT_NAV_LANDING_YD || (!allowAbove && hit.Z > z + 0.5f))
            return std::numeric_limits<float>::quiet_NaN();
        if (hasCollisionFloor && hit.Z <= collisionFloor + BOT_LANDED_HEIGHT_YD)
            return std::numeric_limits<float>::quiet_NaN();
        if (!map->isInLineOfSight(bot->GetPhaseShift(), x, y, z + 0.5f, x, y, hit.Z + 0.5f, LINEOFSIGHT_CHECK_VMAP,
                VMAP::ModelIgnoreFlags::Nothing))
            return std::numeric_limits<float>::quiet_NaN();
        return hit.Z;
    }
}

void BotMgr::LandFromFall(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // A finished fall spline keeps its Falling flag (`MoveSpline::_Finalize` sets Done only), and
    // `Unit::IsFalling` reads it: such a bot is still falling to the dungeon finder until this lands it.
    bool const finishedFall = bot->movespline->Finalized() && bot->movespline->isFalling();
    if (!finishedFall && !bot->HasUnitMovementFlag(MovementFlags(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR)))
        return;

    // A fall or a jump still under way lands by itself: its spline ends at the floor.
    bool const liveSpline = !bot->movespline->Finalized();
    if (bot->HasUnitState(UNIT_STATE_JUMPING) || (liveSpline && bot->movespline->isFalling())
        || bot->IsInFlight() || bot->GetVehicle())
        return;

    float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
    float floor = bot->GetMapHeight(x, y, z, true, MAX_FALL_DISTANCE);
    // A navmesh surface over the collision floor (NavLandingZ) ends the fall there.
    {
        float const nav = NavLandingZ(bot, x, y, z, floor, floor > INVALID_HEIGHT, false);
        if (std::isfinite(nav))
            floor = nav;
    }
    bool const hasFloor = floor > INVALID_HEIGHT;
    float const height = hasFloor ? z - (floor + bot->GetHoverOffset()) : 0.0f;
    uint32 const flags = uint32(bot->GetUnitMovementFlags());
    // A fall over water ends on its surface (the steer fall lands there, as a player floats): a bot on the surface
    // reads liquid status WATER_WALK, which IsInWater() does not count, and the floor under it is the bed.
    LiquidData liquid;
    bool const onSurface = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &liquid) != LIQUID_MAP_NO_WATER
        && (!hasFloor || liquid.level > floor) && z - liquid.level <= BOT_LANDED_HEIGHT_YD;

    // Where a client's fall would end: on the floor, in water, on the deck of the transport it rides.
    // With no floor under it at all there is nothing to fall to, and the flag is not left to refuse
    // the bot's every teleport.
    char const* landedOn = nullptr;
    if (bot->GetTransport())
        landedOn = "transport";
    else if (bot->IsInWater() || onSurface)
        landedOn = "water";
    else if (!hasFloor)
        landedOn = "no_floor";
    else if (height <= BOT_LANDED_HEIGHT_YD)
        landedOn = "floor";
    else if (liveSpline)
        return;                     // its own walk or flight leg, above the floor: wait for it to end
    else
    {
        // Hanging in the air with nothing moving it: fall to the floor as the client would.
        float const toZ = floor + bot->GetHoverOffset();
        bot->GetMotionMaster()->LaunchMoveSpline([x, y, toZ](Movement::MoveSplineInit& init)
        {
            init.MoveTo(x, y, toZ, false);
            init.SetFall();
        }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        bool const falling = !bot->movespline->Finalized() && bot->movespline->isFalling();
        BotEvent("Travel", "fall", "started").Bot(bot).By("framework").Real("z", z).Real("floor_z", floor)
            .Real("height", height).UInt("flags", flags).Bool("spline", falling).Emit();
        if (falling)
            return;
        landedOn = "no_fall_spline";    // the spline was refused: land where it stands rather than stay flagged
    }

    bot->SetFall(false);
    bot->SetFallInformation(0, z);
    bool const clearedSpline = bot->movespline->ClearFinishedFall();
    BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("on", landedOn).Real("z", z)
        .Real("floor_z", hasFloor ? floor : 0.0f).Real("height", height).UInt("flags", flags)
        .Str("spline", liveSpline ? "live" : (clearedSpline ? "finished_fall" : "none")).Emit();
}

void BotMgr::LandFromStoppedLeap(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    std::lock_guard<std::recursive_mutex> lock(_tablesMutex);
    auto it = _leapMarks.find(bot->GetGUID());

    if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING))
    {
        char const* cause = bot->HasUnitState(UNIT_STATE_JUMPING) ? "stopped_jump" : "stopped_charge";
        if (it == _leapMarks.end())
            _leapMarks[bot->GetGUID()] = { cause, false, 0, 0 };
        else if (!it->second.falling)
            it->second.cause = cause;
        return;
    }
    if (it == _leapMarks.end())
        return;

    if (!bot->movespline->Finalized())
        return;                         // the leap's own spline, or the fall launched below, is still moving it

    LeapMark& mark = it->second;
    if (bot->IsInFlight() || bot->GetVehicle() || bot->GetTransport() || bot->IsFlying())
    {
        _leapMarks.erase(it);
        return;
    }

    float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
    Map* map = bot->GetMap();
    float floor = map->GetHeight(bot->GetPhaseShift(), x, y, z + 2.0f, true, MAX_FALL_DISTANCE);
    bool const hasFloor = floor > INVALID_HEIGHT;
    LiquidData liquid;
    bool const wet = map->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &liquid) != LIQUID_MAP_NO_WATER;
    if (wet && (!hasFloor || liquid.level > floor))
        floor = liquid.level;
    // A navmesh surface over the collision floor (NavLandingZ) is the floor; a charge that ended under it (into the pool
    // after a creature standing in it) is lifted onto it.
    float const nav = wet ? std::numeric_limits<float>::quiet_NaN() : NavLandingZ(bot, x, y, z, floor, hasFloor, true);
    if (std::isfinite(nav))
        floor = nav;
    float const toZ = floor + bot->GetHoverOffset();
    float const height = (hasFloor || wet || std::isfinite(nav)) ? z - toZ : 0.0f;
    if (std::isfinite(nav) && height < -0.5f)
    {
        Movement::MoveSplineInit rise(bot);
        rise.MoveTo(x, y, toZ, false);
        bool const launched = rise.Launch() > 0;
        BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause).Str("on", launched ? "nav_surface_rise" : "nav_surface_refused")
            .Real("z", z).Real("floor_z", floor).Real("height", height).Emit();
        _leapMarks.erase(it);
        return;
    }

    if (!(hasFloor || wet) || height <= BOT_LANDED_HEIGHT_YD || bot->IsInWater())
    {
        if (mark.falling)
            BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause)
                .Real("z", z).Real("floor_z", floor).Real("height", height)
                .UInt("elapsed_ms", getMSTime() - mark.startMs).UInt("launches", mark.launches).Emit();
        _leapMarks.erase(it);
        return;
    }

    // Hanging in the air after the leap/charge was cut short: the same fall spline LandFromFall launches,
    // started directly: a generator added through LaunchMoveSpline initializes on the next MotionMaster
    // update, and a stunned or rooted unit's spline would not be there to read back. A root only strips
    // the moving flags in MoveSplineInit::Launch; the spline still runs.
    Movement::MoveSplineInit init(bot);
    init.MoveTo(x, y, toZ, false);
    init.SetFall();
    ++mark.launches;
    bool const launched = init.Launch() > 0 && !bot->movespline->Finalized() && bot->movespline->isFalling();
    if (!mark.falling)
    {
        mark.falling = true;
        mark.startMs = getMSTime();
        BotEvent("Travel", "fall", "started").Bot(bot).By("framework").Str("cause", mark.cause)
            .Real("z", z).Real("x", x).Real("y", y).Real("floor_z", floor).Real("height", height)
            .Bool("spline", launched).Bool("stunned", bot->HasUnitState(UNIT_STATE_STUNNED))
            .Bool("dead", !bot->IsAlive()).Emit();
    }
    if (!launched)
    {
        // Refused: land where it stands rather than hold the mark forever.
        BotEvent("Travel", "fall", "landed").Bot(bot).By("framework").Str("cause", mark.cause).Str("on", "no_fall_spline")
            .Real("z", z).Real("floor_z", floor).Real("height", height).Emit();
        _leapMarks.erase(it);
    }
}

void BotMgr::ContinueTaxiAtMapBoundary(Player* bot)
{
    // Nothing to continue unless the bot is in the world, mid-flight, and not
    // already being teleported (the boundary step of the *previous* tick starts a
    // far teleport, and firing again while that is pending would step the flight
    // on twice).
    if (!bot || !bot->IsInWorld() || !bot->IsInFlight()
        || bot->GetTeleportState() != TeleportState::NotTeleporting)
        return;

    // The flight's destination node; the core clears it as the flight lands.
    uint32 const taxiDest = bot->m_taxi.GetTaxiDestination();
    if (!taxiDest)
        return;

    // The boundary is reached when the leg's spline is over and the generator
    // still has nodes beyond this map's end. (A flight that stays on one map has
    // `GetPathAtMapEnd() == path.size()`, so this is a no-op for it.)
    if (!bot->movespline || !bot->movespline->Finalized())
        return;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != FLIGHT_MOTION_TYPE)
        return;

    FlightPathMovementGenerator* flight = dynamic_cast<FlightPathMovementGenerator*>(
        bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!flight)
        return;

    std::vector<TaxiPathNodeEntry const*> const& path = flight->GetPath();
    uint32 const mapEnd = flight->GetPathAtMapEnd();
    if (mapEnd >= path.size() || flight->GetCurrentNode() + 1 < mapEnd)
        return;                     // this map's leg still has nodes to fly

    // Exactly the decision `HandleMoveSplineDoneOpcode` makes before it teleports.
    TaxiNodesEntry const* dest = sTaxiNodesStore.LookupEntry(taxiDest);
    if (!dest)
        return;

    bool shouldTeleport = dest->ContinentID != bot->GetMapId();
    if (!shouldTeleport)
        shouldTeleport = (path[flight->GetCurrentNode()]->Flags & TAXI_PATH_NODE_FLAG_TELEPORT) != 0;
    if (!shouldTeleport)
        return;

    // And exactly what it does: read the boundary node, step over it and teleport
    // onto the next map. The far teleport this starts is completed by
    // AcknowledgeTeleport (the core leaves the player out of the world in
    // `WaitingForSuspendTokenResponse`), and the worldport handler re-initializes
    // the flight generator on the new map - its own "flight fast teleport case" -
    // so the flight carries on from the node after the boundary.
    flight->SetCurrentNodeAfterTeleport();
    TaxiPathNodeEntry const* node = path[flight->GetCurrentNode()];
    flight->SkipCurrentNode();

    // The hand-off over the map boundary (the spline-done a client would send).
    BotEvent("Travel", "flight", "leg").Bot(bot).Str("how", "taxi").Str("result", "continued")
        .UInt("to_map", dest->ContinentID).UInt("node", node->NodeIndex).UInt("path", node->PathID).Emit();
    bot->TeleportTo(dest->ContinentID, node->Loc.X, node->Loc.Y, node->Loc.Z, bot->GetOrientation());
}

void BotMgr::Shutdown()
{
    // Stop reconciling first: the logout loop below must not be undone by the
    // pool logging the bots back in during teardown.
    sBotPoolMgr->Shutdown();

    // An open boss encounter is written as 'interrupted' while its players are still in the map and the event log runs.
    BotEncounterReport::CloseAll();

    std::vector<ObjectGuid> guids;
    guids.reserve(_botSessions.size());
    for (auto const& entry : _botSessions)
        guids.push_back(entry.first);

    for (ObjectGuid const& guid : guids)
        LogoutBot(guid, "shutdown", "framework");

    // The learned enemy spell damage, written synchronously before the database closes.
    sBotHealPredict->FlushLearned(true);

    // After the logouts above, so their events are in the file.
    sBotEventLog->Stop();
}

uint32 BotMgr::EnsureBattlenetAccount(std::string const& email, std::string const& password, char const* by)
{
    uint32 bnetAccountId = Battlenet::AccountMgr::GetId(email);
    if (bnetAccountId)
        return bnetAccountId;

    std::string firstGameAccountName;
    AccountOpResult result = Battlenet::AccountMgr::CreateBattlenetAccount(email, password, true, &firstGameAccountName);
    if (result != AccountOpResult::AOR_OK)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "bnet_account").Str("email", email).UInt("result", uint32(result)).Emit();
        return 0;
    }

    bnetAccountId = Battlenet::AccountMgr::GetId(email);
    if (!bnetAccountId)
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "bnet_lookup").Str("email", email).Emit();
    else
        BotEvent("Pool", "roster", "account_created").By(by).Str("kind", "bnet").Str("email", email)
            .UInt("account", bnetAccountId).Str("first_game_account", firstGameAccountName).Emit();

    return bnetAccountId;
}

uint32 BotMgr::EnsureBotGameAccount(uint32 bnetAccountId, std::string const& email, std::string const& password,
    std::string const& botName, std::string& gameAccountName, char const* by)
{
    // 1) The character already exists: its game account is authoritative.
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(botName))
    {
        if (AccountMgr::GetName(entry->AccountId, gameAccountName))
            return entry->AccountId;
    }

    // 2) Reuse an empty game account of this Battle.net account (e.g. one left
    //    behind by an earlier failed character creation) so they do not pile up.
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_BNET_GAME_ACCOUNT_LIST_SMALL);
    stmt->setString(0, email);
    if (PreparedQueryResult result = LoginDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 accountId = fields[0].GetUInt32();
            // An account an asynchronous allocation holds is not free (`RequestBotAccount`).
            if (_reservedAccounts.contains(accountId))
                continue;
            if (AccountMgr::GetCharactersCount(accountId) == 0)
            {
                auto pendingIt = _pendingCreationAccounts.find(accountId);
                if (pendingIt != _pendingCreationAccounts.end())
                {
                    if (!pendingIt->second.Pending.expired() || _accountInFlight)
                        continue;
                    _pendingCreationAccounts.erase(pendingIt);
                }
                ObjectGuid holder;
                if (IsAccountInUse(accountId, ObjectGuid::Empty, holder))
                    continue;
                gameAccountName = fields[1].GetString();
                return accountId;
            }
        } while (result->NextRow());
    }

    // 3) Otherwise create a fresh game account for this bot.
    uint32 index = uint32(Battlenet::AccountMgr::GetMaxIndex(bnetAccountId)) + 1;
    // The index an asynchronous allocation is committing is taken, though the row is not readable yet.
    if (_allocatingIndex.first == bnetAccountId && index <= _allocatingIndex.second)
        index = _allocatingIndex.second + 1;
    if (index > BOT_MAX_GAME_ACCOUNT_INDEX)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "game_account").Str("name", botName)
            .Str("error", "the shared bot Battle.net account has no free game account index").Emit();
        gameAccountName.clear();
        return 0;
    }
    gameAccountName = MakeGameAccountName(bnetAccountId, uint16(index));
    std::string gameAccountPassword = password.substr(0, MAX_PASS_STR);
    AccountOpResult createResult = sAccountMgr->CreateAccount(gameAccountName, gameAccountPassword, email, bnetAccountId, index);
    if (createResult != AccountOpResult::AOR_OK)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "game_account").Str("name", botName)
            .Str("account_name", gameAccountName).UInt("result", uint32(createResult)).Emit();
        gameAccountName.clear();
        return 0;
    }

    uint32 const newAccountId = AccountMgr::GetId(gameAccountName);
    BotEvent("Pool", "roster", "account_created").By(by).Str("kind", "game").Str("name", botName)
        .UInt("account", newAccountId).UInt("bnet_account", bnetAccountId).Emit();
    return newAccountId;
}

std::string BotMgr::GenerateBotName(uint8 race, uint8 gender)
{
    if (gender >= GENDER_NONE)
        return {};

    // The client's "randomize" button picks from NameGen.db2; use the same data
    // so the generated names match what a human creating the character would
    // see. Retry because a single draw can be reserved or already taken.
    for (uint32 attempt = 0; attempt < 50; ++attempt)
    {
        std::string name(sDB2Manager.GetNameGenEntry(race, gender, NameType::Name));
        if (name.empty())
            continue;

        std::string normalized = name;
        if (!normalizePlayerName(normalized))
            continue;

        if (ObjectMgr::CheckPlayerName(normalized, sWorld->GetDefaultDbcLocale(), true) != CHAR_NAME_SUCCESS)
            continue;

        if (sCharacterCache->GetCharacterCacheByName(normalized))
            continue;

        return normalized;
    }

    return {};
}

BotCreationResult BotMgr::CreateBot(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
    std::string& error, char const* by)
{
    BotCreationResult result;

    std::string const email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
    std::string const password = sConfigMgr->GetStringDefault("Bot.Test.Password", "bot");

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = "Invalid character name.";
        return result;
    }

    uint32 bnetAccountId = EnsureBattlenetAccount(email, password, by);
    if (!bnetAccountId)
    {
        error = "Could not create or find the shared bot Battle.net account.";
        return result;
    }

    // Already created? Return the existing character and its account.
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName))
    {
        if (AccountMgr::GetName(entry->AccountId, result.GameAccountName))
        {
            result.Guid = entry->Guid;
            result.GameAccountId = entry->AccountId;
            result.BnetAccountId = Battlenet::AccountMgr::GetIdByGameAccount(entry->AccountId);
            sBotPoolMgr->RegisterBot(result.Guid, result.GameAccountId);
            return result;
        }
    }

    std::string gameAccountName;
    uint32 gameAccountId = EnsureBotGameAccount(bnetAccountId, email, password, normalizedName, gameAccountName, by);
    if (!gameAccountId)
    {
        error = "Could not allocate a game account for the bot.";
        return result;
    }

    ObjectGuid guid = EnsureCharacter(gameAccountId, bnetAccountId, email, normalizedName, race, charClass, gender, useNPE, by);
    if (guid.IsEmpty())
    {
        error = "Character creation failed (see the server log).";
        return result;
    }

    result.Guid = guid;
    result.GameAccountId = gameAccountId;
    result.BnetAccountId = bnetAccountId;
    result.GameAccountName = gameAccountName;
    result.Created = true;

    // Every bot the framework creates joins the persisted roster, so the pool
    // can find it again without re-deriving the bot set from its account.
    sBotPoolMgr->RegisterBot(result.Guid, result.GameAccountId);
    return result;
}

std::vector<BotInfo> BotMgr::GetBotInfos() const
{
    std::vector<BotInfo> infos;
    infos.reserve(_botSessions.size());

    for (auto const& entry : _botSessions)
    {
        WorldSession* session = entry.second;
        // A self-bot is a client's character: never a pool bot, a fill candidate or a roster entry.
        if (IsSelfBot(entry.first))
            continue;
        BotInfo info;
        info.Guid = entry.first;
        info.GameAccountId = session->GetAccountId();
        info.GameAccountName = session->GetAccountName();

        if (Player* player = session->GetPlayer())
        {
            info.Name = player->GetName();
            info.InWorld = true;
            info.Goal = GetBotGoal(player);
            info.RotationSpec = sBotRotationMgr->GetRotationSpec(player);
            info.Frontier = sBotQuestMgr->GetFrontier(player);
        }
        else if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(entry.first))
            info.Name = cached->Name;

        infos.push_back(info);
    }

    return infos;
}

/// The in-flight half of a character creation (see `BotMgr::BeginBotCreation`):
/// the queued player and its throwaway session, plus the two commits nobody has
/// waited on yet. Held by `BotCharacterCreation::Pending` - a `shared_ptr` because
/// the caller keeps the creation in its own container while the commits land.
struct BotPendingCharacter
{
    BotPendingCharacter(std::shared_ptr<Player> newChar, WorldSession* session, TransactionCallback characterCommit,
        TransactionCallback loginCommit, bool npe)
        : NewChar(std::move(newChar)), Session(session), CharacterCommit(std::move(characterCommit)),
          LoginCommit(std::move(loginCommit)), Npe(npe) { }

    std::shared_ptr<Player> NewChar;
    WorldSession* Session = nullptr;
    TransactionCallback CharacterCommit;
    TransactionCallback LoginCommit;
    /// The create mode of the queued row, for the log line `FinishCharacterCreation`
    /// writes.
    bool Npe = false;
};

ObjectGuid BotMgr::EnsureCharacter(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail,
    std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by)
{
    // The create path that waits, deliberately: this runs from `.bots create` and
    // from the pool's startup creation, where the login that follows immediately
    // must see the committed row - it waits on the same two futures the core's own
    // character-create handler relies on. A caller inside the world tick uses
    // `BeginBotCreation` and polls `CharacterCreationCommitted`.
    BotCharacterCreation creation;
    creation.GameAccountId = gameAccountId;
    creation.BnetAccountId = bnetAccountId;
    creation.Name = name;
    creation.By = by;
    BeginCharacterCreation(creation, gameAccountId, bnetAccountId, bnetEmail, name, race, charClass, gender, useNPE);

    if (!creation.Error.empty())
        return ObjectGuid::Empty;

    if (creation.Ready)
        return creation.Guid;

    if (creation.Pending)
    {
        creation.Pending->CharacterCommit.m_future.wait();
        creation.Pending->LoginCommit.m_future.wait();
    }

    FinishCharacterCreation(creation);
    return creation.Guid;
}

BotCharacterCreation BotMgr::BeginBotCreation(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by)
{
    BotCharacterCreation creation;
    creation.By = by;

    std::string const email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
    std::string const password = sConfigMgr->GetStringDefault("Bot.Test.Password", "bot");

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        creation.Error = "Invalid character name.";
        return creation;
    }

    creation.Name = normalizedName;

    creation.BnetAccountId = EnsureBattlenetAccount(email, password, by);
    if (!creation.BnetAccountId)
    {
        creation.Error = "Could not create or find the shared bot Battle.net account.";
        return creation;
    }

    creation.GameAccountId = EnsureBotGameAccount(creation.BnetAccountId, email, password, normalizedName, creation.GameAccountName, by);
    if (!creation.GameAccountId)
    {
        creation.Error = "Could not allocate a game account for the bot.";
        return creation;
    }

    BeginCharacterCreation(creation, creation.GameAccountId, creation.BnetAccountId, email, normalizedName,
        race, charClass, gender, useNPE);
    return creation;
}

std::shared_ptr<BotAccountTicket> BotMgr::RequestBotAccount(char const* by)
{
    std::shared_ptr<BotAccountTicket> ticket = std::make_shared<BotAccountTicket>();
    ticket->By = by;
    ticket->Email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
    _accountQueue.push_back(ticket);
    return ticket;
}

void BotMgr::ProcessBotAccounts()
{
    _accountQueries.ProcessReadyCallbacks();
    _accountCommits.ProcessReadyCallbacks();
    if (_accountInFlight || _accountQueue.empty())
        return;
    _accountInFlight = std::move(_accountQueue.front());
    _accountQueue.pop_front();
    AllocateBotAccount();
}

void BotMgr::FinishBotAccount(std::string error, uint32 gameAccountId, std::string const& gameAccountName)
{
    std::shared_ptr<BotAccountTicket> ticket = std::move(_accountInFlight);
    _allocatingIndex = { 0, 0 };
    if (!ticket)
        return;
    ticket->Error = std::move(error);
    if (ticket->Error.empty())
    {
        ticket->GameAccountId = gameAccountId;
        ticket->GameAccountName = gameAccountName;
        // Reserved before the ticket says done: no other creation path hands the account out from here.
        _reservedAccounts.insert(gameAccountId);
    }
    else
        BotEvent("Pool", "roster", "create_failed").By(ticket->By).Str("reason", "async_account").Str("error", ticket->Error).Emit();
    ticket->Done = true;
}

void BotMgr::AllocateBotAccount()
{
    std::string email = _accountInFlight->Email;
    std::string const password = sConfigMgr->GetStringDefault("Bot.Test.Password", "bot");
    Utf8ToUpperOnlyLatin(email);
    std::string escaped = email;
    LoginDatabase.EscapeString(escaped);

    // The shared Battle.net account with its game accounts (id, name, index).
    _accountQueries.AddCallback(LoginDatabase.AsyncQuery(Trinity::StringFormat(
        "SELECT b.id AS bnet_id, a.id AS account_id, a.username, a.battlenet_index FROM battlenet_accounts b LEFT JOIN account a ON a.battlenet_account = b.id WHERE b.email = '{}'",
        escaped).c_str()).WithCallback([this, email, password](QueryResult result)
    {
        if (!_accountInFlight)
            return;
        if (!result)
        {
            // The shared Battle.net account is made once per login database: that first creation stays the synchronous
            // `EnsureBattlenetAccount` (its SRP registration and id read); every later allocation finds it above.
            if (!EnsureBattlenetAccount(_accountInFlight->Email, password, _accountInFlight->By))
            {
                FinishBotAccount("Could not create or find the shared bot Battle.net account.");
                return;
            }
            AllocateBotAccount();
            return;
        }

        struct Candidate { uint32 Id; std::string Name; };
        uint32 bnetId = 0;
        uint16 maxIndex = 0;
        std::vector<Candidate> accounts;
        do
        {
            Field* fields = result->Fetch();
            bnetId = fields[0].GetUInt32();
            if (fields[1].IsNull())
                continue;
            accounts.push_back({ fields[1].GetUInt32(), fields[2].GetString() });
            maxIndex = std::max<uint16>(maxIndex, fields[3].GetUInt16());
        } while (result->NextRow());
        _accountInFlight->BnetAccountId = bnetId;

        auto create = [this, bnetId, maxIndex, email, password]()
        {
            // A new game account at the Battle.net account's next index, committed asynchronously, its id read back. The
            // index is held in `_allocatingIndex` until then, so `EnsureBotGameAccount` never takes it.
            if (maxIndex >= BOT_MAX_GAME_ACCOUNT_INDEX)
            {
                FinishBotAccount("the shared bot Battle.net account has no free game account index");
                return;
            }
            uint16 const index = maxIndex + 1;
            _allocatingIndex = { bnetId, index };
            std::string name = MakeGameAccountName(bnetId, index);
            std::string pass = password.substr(0, MAX_PASS_STR);
            Utf8ToUpperOnlyLatin(name);
            Utf8ToUpperOnlyLatin(pass);
            auto [salt, verifier] = Trinity::Crypto::SRP6::MakeRegistrationData<Trinity::Crypto::SRP::GruntSRP6>(name, pass);
            std::string escapedName = name, escapedEmail = email;
            LoginDatabase.EscapeString(escapedName);
            LoginDatabase.EscapeString(escapedEmail);
            LoginDatabaseTransaction trans = LoginDatabase.BeginTransaction();
            trans->Append(Trinity::StringFormat("INSERT INTO account (username, salt, verifier, reg_mail, email, joindate, battlenet_account, battlenet_index) "
                "VALUES ('{}', X'{}', X'{}', '{}', '{}', NOW(), {}, {})", escapedName, ByteArrayToHexStr(salt), ByteArrayToHexStr(verifier),
                escapedEmail, escapedEmail, bnetId, uint32(index)).c_str());
            trans->Append(LoginDatabase.GetPreparedStatement(LOGIN_INS_REALM_CHARACTERS_INIT));
            _accountCommits.AddCallback(LoginDatabase.AsyncCommitTransaction(trans)).AfterComplete([this, name, escapedName, bnetId](bool success)
            {
                if (!success)
                {
                    FinishBotAccount(Trinity::StringFormat("the game account '{}' could not be created", name));
                    return;
                }
                _accountQueries.AddCallback(LoginDatabase.AsyncQuery(Trinity::StringFormat("SELECT id FROM account WHERE username = '{}'", escapedName).c_str())
                    .WithCallback([this, name, bnetId](QueryResult idResult)
                {
                    if (!idResult)
                    {
                        FinishBotAccount(Trinity::StringFormat("the game account '{}' was committed but is not found", name));
                        return;
                    }
                    uint32 const id = (*idResult)[0].GetUInt32();
                    BotEvent("Pool", "roster", "account_created").By(_accountInFlight ? _accountInFlight->By : "framework").Str("kind", "game")
                        .Str("mode", "async").Str("name", name).UInt("account", id).UInt("bnet_account", bnetId).Emit();
                    FinishBotAccount({}, id, name);
                }));
            });
        };

        if (accounts.empty())
        {
            create();
            return;
        }

        // The game accounts that hold no character are reused, as `EnsureBotGameAccount` reuses them.
        std::string ids;
        for (Candidate const& candidate : accounts)
            ids += (ids.empty() ? "" : ",") + std::to_string(candidate.Id);
        uint64 const querySeq = ++_accountSeq;
        _accountQueries.AddCallback(CharacterDatabase.AsyncQuery(Trinity::StringFormat("SELECT DISTINCT account FROM characters WHERE account IN ({})", ids).c_str())
            .WithCallback([this, accounts, create, querySeq](QueryResult used)
        {
            if (!_accountInFlight)
                return;
            std::set<uint32> holding;
            if (used)
                do
                    holding.insert((*used)[0].GetUInt32());
                while (used->NextRow());
            for (Candidate const& candidate : accounts)
            {
                if (holding.contains(candidate.Id) || _reservedAccounts.contains(candidate.Id))
                    continue;
                if (auto pending = _pendingCreationAccounts.find(candidate.Id); pending != _pendingCreationAccounts.end())
                {
                    PendingAccount& entry = pending->second;
                    if (!entry.Pending.expired())
                        continue;
                    if (!entry.ReleasedSeq)
                        entry.ReleasedSeq = ++_accountSeq;
                    if (entry.ReleasedSeq >= querySeq)
                    {
                        BotEvent("Pool", "roster", "account_held").By(_accountInFlight->By).UInt("account", candidate.Id)
                            .Str("reason", "stale_snapshot").Emit();
                        continue;
                    }
                    _pendingCreationAccounts.erase(pending);
                }
                ObjectGuid holder;
                if (IsAccountInUse(candidate.Id, ObjectGuid::Empty, holder))
                    continue;
                FinishBotAccount({}, candidate.Id, candidate.Name);
                return;
            }
            create();
        }));
    }));
}

BotCharacterCreation BotMgr::BeginBotCreationOnAccount(BotAccountTicket const& ticket, std::string const& name, uint8 race, uint8 charClass,
    uint8 gender, bool useNPE)
{
    BotCharacterCreation creation;
    creation.By = ticket.By;
    creation.BnetAccountId = ticket.BnetAccountId;
    creation.GameAccountId = ticket.GameAccountId;
    creation.GameAccountName = ticket.GameAccountName;
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        ReleaseBotAccount(ticket);
        creation.Error = "Invalid character name.";
        return creation;
    }
    creation.Name = normalizedName;
    BeginCharacterCreation(creation, ticket.GameAccountId, ticket.BnetAccountId, ticket.Email, normalizedName, race, charClass, gender, useNPE,
        &ticket.GameAccountName);
    // From here the pending row holds the account (`_pendingCreationAccounts`), or the creation failed and it is free again.
    ReleaseBotAccount(ticket);
    return creation;
}

void BotMgr::ReleaseBotAccount(BotAccountTicket const& ticket)
{
    _reservedAccounts.erase(ticket.GameAccountId);
}

bool BotMgr::CharacterCreationCommitted(BotCharacterCreation const& creation)
{
    if (!creation.Pending)
        return true;        // nothing pending: it already existed, or it failed

    // `wait_for(0)` is the non-blocking form of the question: the commit is
    // completed by the database worker's own thread, so asking here never touches
    // the database again - it only reads a future that may already be set. This is
    // what lets the world tick hold a creation open over several ticks instead of
    // waiting on the round trip.
    return creation.Pending->CharacterCommit.m_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready
        && creation.Pending->LoginCommit.m_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

void BotMgr::FinishCharacterCreation(BotCharacterCreation& creation)
{
    if (creation.Ready || !creation.Pending || !CharacterCreationCommitted(creation))
        return;

    std::shared_ptr<BotPendingCharacter> pending = std::move(creation.Pending);

    // Both results are consumed here. The waited path had nothing to compare them
    // against; the polling path does, and a failed commit is exactly the case where
    // the caller's login would fail with no explanation otherwise.
    if (!pending->CharacterCommit.m_future.get())
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "character_commit").Str("name", creation.Name).Emit();
    if (!pending->LoginCommit.m_future.get())
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "login_commit").Str("name", creation.Name).Emit();

    creation.Guid = pending->NewChar->GetGUID();
    sCharacterCache->AddCharacterCacheEntry(creation.Guid, creation.GameAccountId, pending->NewChar->GetName(),
        pending->NewChar->GetNativeGender(), pending->NewChar->GetRace(), pending->NewChar->GetClass(),
        pending->NewChar->GetLevel(), false);
    creation.Ready = true;
    if (auto held = _pendingCreationAccounts.find(creation.GameAccountId); held != _pendingCreationAccounts.end())
        held->second.ReleasedSeq = ++_accountSeq;

    BotEvent("Pool", "roster", "character_created").Guid(creation.Guid).By(creation.By).Str("name", pending->NewChar->GetName())
        .UInt("race", pending->NewChar->GetRace()).UInt("class", pending->NewChar->GetClass())
        .UInt("account", creation.GameAccountId).Str("mode", pending->Npe ? "npe" : "normal").Emit();

    // The player and its throwaway session were only ever the vehicle for the row
    // (the bot's own session is created by `LoginBot`), so release them in the order
    // the single-call path did: the player first, then the session it points at.
    pending->NewChar.reset();
    delete pending->Session;
    pending->Session = nullptr;
}

void BotMgr::BeginCharacterCreation(BotCharacterCreation& creation, uint32 gameAccountId, uint32 bnetAccountId,
    std::string const& bnetEmail, std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
    std::string const* knownAccountName)
{
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(name))
    {
        if (entry->AccountId != gameAccountId)
        {
            BotEvent("Pool", "roster", "create_failed").Guid(entry->Guid).By(creation.By).Str("reason", "owned_by_other_account")
                .Str("name", name).UInt("account", entry->AccountId).UInt("wanted_account", gameAccountId).Emit();
            creation.Error = "a character of that name already exists on another account";
            return;
        }

        BotEvent("Pool", "roster", "character_exists").Guid(entry->Guid).By(creation.By).Str("name", name)
            .UInt("account", gameAccountId).Emit();
        creation.Guid = entry->Guid;
        creation.Ready = true;
        creation.Existing = true;
        return;
    }

    if (!sObjectMgr->GetPlayerInfo(race, charClass))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "no_create_info").Str("name", name)
            .UInt("race", race).UInt("class", charClass).Emit();
        creation.Error = Trinity::StringFormat("no player create info for race {} class {}", race, charClass);
        return;
    }

    // Reject names the client-facing create flow would reject (e.g. digits);
    // otherwise the character is created but LoadFromDB refuses it at login.
    if (ResponseCodes nameResult = ObjectMgr::CheckPlayerName(name, sWorld->GetDefaultDbcLocale(), true); nameResult != CHAR_NAME_SUCCESS)
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "invalid_name").Str("name", name)
            .UInt("race", race).UInt("class", charClass).UInt("result", uint32(nameResult)).Emit();
        creation.Error = "the character name is not a valid player name";
        return;
    }

    std::string gameAccountName = knownAccountName ? *knownAccountName : std::string();
    if (!knownAccountName && !AccountMgr::GetName(gameAccountId, gameAccountName))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "no_account_name").Str("name", name)
            .UInt("account", gameAccountId).Emit();
        creation.Error = "the game account has no name";
        return;
    }

    WorldSession* session = new WorldSession(gameAccountId, std::string(gameAccountName), bnetAccountId, std::string(bnetEmail),
        nullptr, SEC_PLAYER, uint8(sWorld->getIntConfig(CONFIG_EXPANSION)), time_t(0), "", Minutes(0),
        0, ClientBuild::VariantId{}, sWorld->GetDefaultDbcLocale(), 0, false);
    session->SetBotSession(true);

    WorldPackets::Character::CharacterCreateInfo createInfo;
    createInfo.Race = race;
    createInfo.Class = charClass;
    createInfo.Sex = gender;
    createInfo.Name = name;
    createInfo.UseNPE = useNPE;

    std::shared_ptr<Player> newChar(new Player(session), [](Player* ptr)
    {
        ptr->CleanupsBeforeDelete();
        delete ptr;
    });

    uint32 const t0 = getMSTime();
    newChar->GetMotionMaster()->Initialize();
    if (!newChar->Create(sObjectMgr->GetGenerator<HighGuid::Player>().Generate(), &createInfo))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "player_create").Str("name", name)
            .UInt("race", race).UInt("class", charClass).Emit();
        creation.Error = "Player::Create failed (see the server log)";
        delete session;
        return;
    }

    newChar->SetAtLoginFlag(AT_LOGIN_FIRST);

    // Award the bot's large bags before the save below,
    // so they are part of the character's first persisted inventory. This
    // is the one creation path both entry points share: `.bots create`
    // (cs_bots -> BotMgr::CreateBot) and the pool's auto-created bots
    // (BotPoolMgr::EnsureMinimumRoster -> CreateBot) both reach
    // EnsureCharacter, so neither needs its own copy of this.
    uint32 const t1 = getMSTime();
    EnsureBotBags(newChar.get());
    uint32 const t2 = getMSTime();

    // Queue the row and leave both commits pending. Commit and wait is what the
    // one-call path does (`EnsureCharacter`); a caller that must not block the world
    // tick keeps the futures here and polls them (see `CharacterCreationCommitted`).
    LoginDatabaseTransaction loginTransaction = LoginDatabase.BeginTransaction();
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    newChar->SaveToDB(loginTransaction, trans, true);
    if (uint32 const total = getMSTimeDiff(t0, getMSTime()); total >= 50)
        TC_LOG_INFO("bots", "Bot creation of '{}' took {} ms on the world thread: Player::Create {} ms, bags {} ms, SaveToDB {} ms", name, total,
            getMSTimeDiff(t0, t1), getMSTimeDiff(t1, t2), getMSTimeDiff(t2, getMSTime()));

    creation.Pending = std::make_shared<BotPendingCharacter>(std::move(newChar), session,
        CharacterDatabase.AsyncCommitTransaction(trans), LoginDatabase.AsyncCommitTransaction(loginTransaction), useNPE);
    _pendingCreationAccounts[gameAccountId] = PendingAccount{ creation.Pending, 0 };
}

uint32 BotMgr::EnsureBotBags(Player* bot)
{
    if (!bot)
        return 0;

    // Default: Sunfire Silk Backpack (240161), the largest general-purpose
    // (subclass CONTAINER) inventory bag this client ships - 38 slots, read from
    // ItemSparse.db2 (ContainerSlots) of the mounted client data (the next sizes
    // down are 36 and 34). It has no gate a bot could fail: RequiredLevel 0, AllowableClass
    // 0xFFFF (all), AllowableRace -1, no skill, no spell, no spec restriction,
    // and no flags. An operator can point the key at another container.
    uint32 const bagItemId = uint32(sConfigMgr->GetIntDefault("Bot.Bags.ItemId", 240161));
    uint8 const maxBags = uint8(std::clamp<int32>(sConfigMgr->GetIntDefault("Bot.Bags.Count", 0), 0,
        INVENTORY_SLOT_BAG_END - INVENTORY_SLOT_BAG_START));

    if (!maxBags)
        return 0;

    ItemTemplate const* bagTemplate = sObjectMgr->GetItemTemplate(bagItemId);
    if (!bagTemplate)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "not_an_item").UInt("item", bagItemId).Emit();
        return 0;
    }

    // The bag slots only take a real inventory bag; refuse anything else once,
    // loudly, instead of failing silently once per bot.
    if (bagTemplate->GetClass() != ITEM_CLASS_CONTAINER || bagTemplate->GetSubClass() != ITEM_SUBCLASS_CONTAINER)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "not_a_bag").UInt("item", bagItemId)
            .UInt("class", bagTemplate->GetClass()).UInt("subclass", bagTemplate->GetSubClass()).Emit();
        return 0;
    }

    uint8 const bagSize = uint8(bagTemplate->GetContainerSlots());
    if (!bagSize)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "no_slots").UInt("item", bagItemId).Emit();
        return 0;
    }

    uint32 const freeBefore = bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory);
    uint32 added = 0;

    // Fill an empty bag slot, or upgrade a *smaller, empty* bag there. An occupied
    // slot is never given a second bag, and a bag with contents is never moved -
    // the core refuses bag-in-bag and a move would lose the contents - which is
    // what makes the pass idempotent: a second run (a relog) finds the configured
    // bag in every slot it filled and adds nothing.
    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_START + maxBags; ++slot)
    {
        uint16 const slotPos = uint16((INVENTORY_SLOT_BAG_0 << 8) | slot);
        Item* current = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (current)
        {
            if (current->GetEntry() == bagItemId)
                continue;                                   // already the configured bag
            if (!current->IsBag() || !current->ToBag()->IsEmpty()
                || current->GetTemplate()->GetContainerSlots() >= bagSize)
                continue;                                   // keep it: not empty, or not smaller
        }

        if (!current)
        {
            // Empty slot: create the bag directly in it - the core's own "equip a
            // new item" path, which Player::Create also uses for the starting bag.
            // It needs no backpack room, so a bot with a full backpack still gets
            // its bags.
            uint16 dest = 0;
            if (bot->CanEquipNewItem(NULL_SLOT, dest, bagItemId, false) != EQUIP_ERR_OK || dest != slotPos)
                continue;                                   // this slot will not take it (or not this one)
            if (!bot->EquipNewItem(dest, bagItemId, ItemContext::NONE, true))
                continue;
            ++added;
            continue;
        }

        // Occupied by a smaller empty bag: create the new bag in the backpack, then
        // swap the two with the core's own item move (CMSG_SWAP_INV_ITEM's path).
        // The swap is what puts the displaced bag back into the backpack, so it is
        // kept, not destroyed; if the backpack cannot take it the swap fails and
        // the slot is left exactly as it was.
        ItemPosCountVec dest;
        if (bot->CanStoreItem(INVENTORY_SLOT_BAG_0, NULL_SLOT, dest, bagItemId, 1) != EQUIP_ERR_OK)
            continue;
        Item* bag = bot->StoreNewItem(dest, bagItemId, true);
        if (!bag)
            continue;

        bot->SwapItem(bag->GetPos(), slotPos);
        if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot) != bag)
        {
            // The swap was refused (e.g. the displaced bag could not be stored):
            // drop the bag we just created rather than leave it in the backpack.
            bot->DestroyItem(bag->GetBagSlot(), bag->GetSlot(), true);
            continue;
        }
        ++added;
    }

    if (added)
        BotEvent("Items", "bags", "given").Bot(bot).By("framework").UInt("item", bagItemId).UInt("n", added)
            .UInt("slots_each", bagSize).UInt("free_from", freeBefore)
            .UInt("free_to", bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory)).Emit();

    return added;
}

bool BotMgr::LoginBot(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, ObjectGuid guid,
    char const* reason, char const* by)
{
    if (guid.IsEmpty())
        return false;

    if (IsBotLoggedIn(guid))
    {
        BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "already_logged_in").UInt("account", gameAccountId).Emit();
        return true;
    }

    {
        ObjectGuid holder;
        if (IsAccountInUse(gameAccountId, guid, holder))
        {
            BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "account_in_use").UInt("account", gameAccountId)
                .Str("holder", holder.ToString()).Emit();
            return false;
        }
    }

    std::string gameAccountName;
    if (!AccountMgr::GetName(gameAccountId, gameAccountName))
    {
        BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "no_account_name").UInt("account", gameAccountId).Emit();
        return false;
    }

    // Restore (or initialize and persist) the bot's goal before it enters the
    // world, so its BotAI and `state goal` replies use the stored value.
    LoadBotGoal(guid);

    // Restore the guide frontier too, so a restart resumes at the step the bot
    // stopped at instead of re-walking its route from the start.
    LoadBotRoute(guid);

    // Restore its rotation override too.
    sBotRotationMgr->LoadBotRotation(guid);

    WorldSession* session = new WorldSession(gameAccountId, std::string(gameAccountName), bnetAccountId, std::string(bnetEmail),
        nullptr, SEC_PLAYER, uint8(sWorld->getIntConfig(CONFIG_EXPANSION)), time_t(0), "", Minutes(0),
        0, ClientBuild::VariantId{}, sWorld->GetDefaultDbcLocale(), 0, false);
    session->SetBotSession(true);

    _botSessions[guid] = session;

    // Registering the session with the world lets World::UpdateSessions() drive
    // its query callbacks (including the login holder below).
    sWorld->AddSession(session);
    session->HandleBotPlayerLogin(guid);

    sBotPoolMgr->MarkBotLogin(guid);

    BotEvent("Pool", "login", "requested").Guid(guid).By(by).Str("reason", reason).UInt("account", gameAccountId).Emit();
    return true;
}

namespace
{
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
    {
        std::lock_guard<std::mutex> lock(_selfBotMutex);
        _selfBots.erase(guid);
    }
}

bool BotMgr::IsSelfBot(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_selfBotMutex);
    return _selfBots.contains(guid);
}

bool BotMgr::IsSelfBotSession(WorldSession const* session) const
{
    if (!session || !session->IsBotSession())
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
    CharacterDatabase.Execute(stmt);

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
    CharacterDatabase.CommitTransaction(trans);

    // The character's named talent build choice (memory and bot_talent_override).
    sBotTalentMgr->SetOverride(guid, "");
    sBotPoolMgr->ForgetBot(guid);
    BotEvent("Pool", "roster", "deleted").Guid(guid).By("gm").Str("name", name).UInt("account", accountId).Emit();
}

namespace
{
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
}

void BotMgr::HandleBotGroupInvite(Player* invitedPlayer, Optional<uint8> partyIndex)
{
    if (!invitedPlayer)
        return;

    WorldSession* session = invitedPlayer->GetSession();
    if (!session || !session->IsBotSession())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.AcceptInvites", true))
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

    if (!sConfigMgr->GetBoolDefault("Bot.AcceptInvites", true))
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
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
        if (uint8 const raw = (*result)[0].GetUInt8(); raw <= uint8(BotGoal::Archaeology))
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

uint32 BotMgr::GetBotRotationSpec(Player* bot) const
{
    return sBotRotationMgr->GetRotationSpec(bot);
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

void BotMgr::LoadBotGoal(ObjectGuid guid)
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

    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        uint8 const raw = (*result)[0].GetUInt8();
        if (raw <= uint8(BotGoal::Archaeology))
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
    CharacterDatabase.Execute(stmt);
}

void BotMgr::LoadBotRoute(ObjectGuid guid)
{
    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        _botRoutes.erase(guid);
    }

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_ROUTE);
    stmt->setUInt64(0, guid.GetCounter());

    PreparedQueryResult result = CharacterDatabase.Query(stmt);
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
    cursor.Goal = rawGoal <= uint8(BotGoal::Archaeology) ? BotGoal(rawGoal) : BotGoal::None;
    cursor.StepAttempts = fields[3].GetUInt8();
    cursor.FailStep = fields[5].IsNull() ? UINT32_MAX : fields[5].GetUInt32();
    cursor.StepPlayedS = fields[4].GetUInt32();
    cursor.StepOrder = fields[6].IsNull() ? BOT_ROUTE_STEP_ORDER_NONE : fields[6].GetUInt32();
    cursor.Chained = fields[7].GetUInt8() != 0;
    cursor.GiveUps = fields[8].IsNull() ? std::string() : fields[8].GetString();
    cursor.Valid = true;
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _botRoutes[guid] = std::move(cursor);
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
    uint8 stepAttempts, uint32 failStep, uint32 stepPlayedS, uint32 stepOrder, bool chained, std::string const& giveUps)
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
    CharacterDatabase.Execute(stmt);
}

std::string BotMgr::MakeProblemKey(uint32 questId, std::string const& reason, uint8 race, uint8 botClass)
{
    // Same tuple as the table's primary key (quest_id, reason, race, class), so
    // the in-memory set and the ledger cannot disagree about "already seen".
    return std::to_string(questId) + ':' + reason + ':' + std::to_string(uint32(race)) + ':'
        + std::to_string(uint32(botClass));
}

void BotMgr::LoadBotProblems()
{
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _botProblems.clear();
    _closedProblems.clear();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEMS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            std::string const key = MakeProblemKey(fields[0].GetUInt32(), fields[1].GetString(),
                fields[2].GetUInt8(), fields[3].GetUInt8());

            // `fixed` travels with the known set: a row an update closed must not be
            // restored as an open defect (HasOpenQuestProblem), while it still counts
            // as "seen before" for the write path.
            if (fields[4].GetUInt8() != 0)
                _closedProblems.insert(key);

            _botProblems.insert(std::move(key));
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "problem_ledger").By("framework").UInt("known", _botProblems.size()).UInt("closed", _closedProblems.size()).Emit();
}

bool BotMgr::RecordQuestProblem(uint32 questId, std::string const& reason, std::string const& detail,
    uint8 race, uint8 botClass, std::string const& guideKey, uint32 stepIndex,
    std::string const& problemType, bool* firstSighting)
{
    if (firstSighting)
        *firstSighting = false;
    if (reason.empty())
        return false;

    // A quest the core pushes onto every character at login is not the guide's to
    // run: `ObjectMgr::LoadQuests` collects every `QUEST_FLAGS_EX_AUTO_PUSH` quest
    // into `_questTemplatesAutoPush` and `Player::PushQuests` adds - and the core
    // then completes - each of them, with no guide step and no ender involved.
    // Quest 55660 "Time Trials" is the case: it has no `creature_questender` and no
    // `gameobject_questender` in this world DB, so 31 characters hold it COMPLETE
    // forever. That is noise in the "a COMPLETE quest the bot never turned in"
    // triage, not a defect. The guard is a *quest* rule: it looks
    // the id up in `quest_template`, which another problem type's id space is not.
    if (problemType == "quest")
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            if (quest->IsAutoPush())
            {
                // The caller's Guide.quest.problem event says it (recorded = false).
                return false;
            }
        }
    }

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.LogProblems", true))
    {
        // Persistence off (a noisy investigation): the defect is still visible in
        // the event (recorded = false), only the ledger rows are suppressed - and nothing is remembered
        // as known, so HasQuestProblem stays an honest answer.
        return false;
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        bool const added = _botProblems.insert(MakeProblemKey(questId, reason, race, botClass)).second;
        if (firstSighting)
            *firstSighting = added;
    }

    // One statement for both cases: the insert creates the row (occurrences = 1),
    // a duplicate counts the known defect up and refreshes its context. The kind is
    // written on the insert only: a duplicate is the same defect, so its kind cannot
    // have changed.
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPS_BOT_PROBLEM);
    stmt->setUInt32(0, questId);
    stmt->setString(1, reason);
    stmt->setUInt8(2, race);
    stmt->setUInt8(3, botClass);
    stmt->setString(4, detail);
    stmt->setString(5, guideKey);
    stmt->setUInt32(6, stepIndex);
    stmt->setString(7, problemType);
    CharacterDatabase.Execute(stmt);

    return true;
}

bool BotMgr::HasQuestProblem(uint32 questId, std::string const& reason, uint8 race, uint8 botClass) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    return _botProblems.count(MakeProblemKey(questId, reason, race, botClass)) != 0;
}

bool BotMgr::HasOpenQuestProblem(uint32 questId, std::string const& reason, uint8 race, uint8 botClass) const
{
    std::string const key = MakeProblemKey(questId, reason, race, botClass);
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    return _botProblems.count(key) != 0 && _closedProblems.count(key) == 0;
}

std::vector<BotQuestProblem> BotMgr::GetQuestProblems(bool fixed, uint32 limit)
{
    std::vector<BotQuestProblem> problems;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_LIST);
    stmt->setBool(0, fixed);
    stmt->setUInt32(1, limit);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();

            BotQuestProblem problem;
            problem.QuestId     = fields[0].GetUInt32();
            problem.Reason      = fields[1].GetString();
            problem.Race        = fields[2].GetUInt8();
            problem.BotClass    = fields[3].GetUInt8();
            problem.Detail      = fields[4].GetString();
            problem.GuideKey    = fields[5].GetString();
            problem.StepIndex   = fields[6].GetUInt32();
            problem.Occurrences = fields[7].GetUInt32();
            problem.FirstSeen   = fields[8].GetString();
            problem.LastSeen    = fields[9].GetString();
            problem.Decision    = fields[10].GetString();
            problem.Proof       = fields[11].IsNull() ? std::string() : fields[11].GetString();
            problems.push_back(std::move(problem));
        } while (result->NextRow());
    }

    return problems;
}

bool BotMgr::MarkQuestProblemFixed(uint32 questId, std::string const& reason, std::string& error)
{
    CharacterDatabasePreparedStatement* exists = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_EXISTS);
    exists->setUInt32(0, questId);
    exists->setString(1, reason);
    if (!CharacterDatabase.Query(exists))
    {
        error = Trinity::StringFormat("No ledger row for quest {} / reason '{}'.", questId, reason);
        return false;
    }

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_PROBLEM_FIXED);
    update->setUInt32(0, questId);
    update->setString(1, reason);
    // Blocking execute: the caller (a command) reports the result, so the next
    // `GetQuestProblems` must see the new `fixed` value.
    CharacterDatabase.DirectExecute(update);

    // Drop every observed variant of the defect from the known set, so a
    // recurrence is reported as a first sighting again instead of being counted
    // up silently.
    std::string const prefix = Trinity::StringFormat("{}:{}:", questId, reason);
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    std::erase_if(_botProblems, [&prefix](std::string const& key) { return key.starts_with(prefix); });
    std::erase_if(_closedProblems, [&prefix](std::string const& key) { return key.starts_with(prefix); });

    BotEvent("Guide", "quest", "problem_marked").By("gm").UInt("quest", questId).Str("reason", reason).Str("status", "fixed").Emit();
    return true;
}

std::vector<std::string_view> const& BotMgr::GetProblemDecisions()
{
    // The ledger's triage vocabulary. `undecided` must stay first and keep its
    // spelling: it is the column default in 2026_09_25_03_characters.sql and the
    // added column (2026_09_26_03_characters_bot_problem_decision.sql), which
    // documents what each state means. `fixed` is deliberately not a decision -
    // it is the separate "a shipped fix removed this defect" flag.
    static std::vector<std::string_view> const decisions =
    {
        "undecided",       // not judged yet (the column default)
        "not_a_defect",    // the row records correct controller behaviour
        "bot_gap",         // our controller/core code is what blocks the quest
        "data_gap",        // the world database has no way to run it
        "route_artifact",  // the guide reaches ahead of the content's own order
        "needs_recheck",   // seen but not judged; re-verify before acting
        "wont_fix",        // understood, deliberately not fixed in this dataset
    };
    return decisions;
}

bool BotMgr::IsKnownProblemDecision(std::string_view decision)
{
    for (std::string_view known : GetProblemDecisions())
        if (StringEqualI(decision, known))
            return true;

    return false;
}

std::string BotMgr::GetProblemDecisionNames()
{
    std::string names;
    for (std::string_view known : GetProblemDecisions())
    {
        if (!names.empty())
            names += ", ";
        names += known;
    }

    return names;
}

bool BotMgr::SetQuestProblemDecision(uint32 questId, std::string const& reason,
    std::string_view decision, std::string& error)
{
    std::string canonical;
    for (std::string_view known : GetProblemDecisions())
    {
        if (StringEqualI(decision, known))
        {
            canonical = std::string(known);
            break;
        }
    }

    if (canonical.empty())
    {
        error = Trinity::StringFormat("Unknown decision '{}' for quest {} / reason '{}'. Known decisions: {}.",
            decision, questId, reason, GetProblemDecisionNames());
        return false;
    }

    CharacterDatabasePreparedStatement* exists = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_EXISTS);
    exists->setUInt32(0, questId);
    exists->setString(1, reason);
    if (!CharacterDatabase.Query(exists))
    {
        error = Trinity::StringFormat("No ledger row for quest {} / reason '{}'.", questId, reason);
        return false;
    }

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_PROBLEM_DECISION);
    update->setString(0, canonical);
    update->setUInt32(1, questId);
    update->setString(2, reason);
    // Blocking execute, like MarkQuestProblemFixed: the caller is a command that
    // reports the result, so the next read has to see the new value. `fixed` is
    // not touched, and neither is the in-memory known set: a decision changes what
    // an operator concluded, not whether the defect has been seen before.
    CharacterDatabase.DirectExecute(update);

    BotEvent("Guide", "quest", "problem_marked").By("gm").UInt("quest", questId).Str("reason", reason).Str("status", canonical).Emit();
    return true;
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

namespace
{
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
    CharacterDatabase.DirectExecute(stmt);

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
    std::string const setting = sConfigMgr->GetStringDefault("Bot.ChromieTime.Expansion", "df");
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
    CharacterDatabase.DirectExecute(stmt);
    sBotPoolMgr->SetRosterChromieTime(entry->Guid, uint32(expansionId));

    BotEvent("Guide", "selection", "chromie_time").Guid(entry->Guid).By("gm").Int("expansion", expansionId).Bool("offline", true).Emit();
    return true;
}

void BotMgr::SpawnTestBot()
{
    std::string const name = sConfigMgr->GetStringDefault("Bot.Test.CharacterName", "Botwarrior");
    uint8 const race = uint8(sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN));
    uint8 const charClass = uint8(sConfigMgr->GetIntDefault("Bot.Test.Class", CLASS_WARRIOR));
    uint8 const gender = uint8(sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE));
    bool const useNPE = sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false);

    std::string error;
    BotCreationResult result = CreateBot(name, race, charClass, gender, useNPE, error);
    if (!result.Ok())
    {
        BotEvent("Debug", "startup", "test_bot").By("framework").Str("problem", "create_failed").Str("name", name).Str("error", error).Emit();
        return;
    }

    std::string const email = sConfigMgr->GetStringDefault("Bot.Test.Email", "bot@bot");
    LoginBot(result.GameAccountId, result.BnetAccountId, email, result.Guid, "created", "gm");
}
