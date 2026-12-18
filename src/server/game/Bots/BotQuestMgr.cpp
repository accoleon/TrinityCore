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

// BotQuestMgr: lifecycle and state - UpdateBot, activity, stop/resume, step satisfaction, route cursor and history,
// SelectRouteFor, Advance, step jumps, bound rows, hunt points. The other parts: BotQuestMgrTravel.cpp,
// BotQuestMgrActions.cpp, BotQuestMgrUse.cpp; their shared helpers: BotQuestMgrInternal.h.

#include "GitRevision.h"
#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotAI.h"
#include "BotPoolMgr.h"
#include "BotConsumables.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRouter.h"
#include "BotVendorMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectPackets.h"
#include "Group.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "WorldPacket.h"
#include <algorithm>
#include <map>
#include <sstream>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;


// The client's report after it interacts with a gameobject: a right-click on a world gameobject sends
// CMSG_GAME_OBJ_REPORT_USE (after the CMSG_CAST_SPELL of the opening spell when the object has a lock),
// which runs `GameObjectAI::OnReportUse` and the UseGameobject criteria. The bot drives the same handler
// with a synthetic packet after each use it makes, so an object scripted on the report credits a bot as it
// credits a player.
void BotReportGameObjectUse(Player* bot, GameObject const* go)
{
    if (!bot || !go || !bot->GetSession() || !bot->IsInWorld())
        return;
    {
        BotEvent ev("Guide", "interact", "use");
        ev.Bot(bot);
        uint64 attempt = 0, trip = 0;
        int64 step = -1;
        sBotQuestMgr->EventSpanOf(bot->GetGUID(), attempt, trip, step);
        ev.Span(attempt, trip).Int("step", step).UInt("entry", go->GetEntry()).Str("guid", go->GetGUID().ToString())
            .UInt("gameobject", go->GetEntry()).UInt("quest", 0).Str("result", "report_use").Emit();
    }
    WorldPackets::GameObject::GameObjReportUse packet((WorldPacket(CMSG_GAME_OBJ_REPORT_USE)));
    packet.Guid = go->GetGUID();
    bot->GetSession()->HandleGameobjectReportUse(packet);
}


std::vector<uint32> ParseBotIdList(std::string const& text)
{
    std::vector<uint32> v;
    for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
        if (Optional<uint32> id = Trinity::StringTo<uint32>(tok))
            v.push_back(*id);
    return v;
}

bool ParseBotFastForwardDest(std::string const& text, WorldLocation& out)
{
    std::vector<float> v;
    for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
        if (Optional<float> f = Trinity::StringTo<float>(tok))
            v.push_back(*f);
    if (v.size() < 4)
        return false;
    out.WorldRelocate(uint32(v[0]), v[1], v[2], v[3], v.size() > 4 ? v[4] : 0.0f);
    return true;
}

namespace
{
    // The quest a row works on - its own, or (a quest-less `|walk` / click row) the nearest earlier row's.
    uint32 RowWorkQuest(BotGuideRoute const* route, uint32 step)
    {
        if (!route || route->Steps.empty())
            return 0;
        for (uint32 i = std::min<uint32>(step, uint32(route->Steps.size()) - 1) + 1, n = 0; i-- > 0 && n < 8; ++n)
            if (route->Steps[i].QuestId)
                return route->Steps[i].QuestId;
        return 0;
    }
}

namespace
{
    // How often the controller runs its logic. Player::Update() ticks much more
    // often; the search/DB work is throttled to this interval.
    constexpr uint32 ACTION_INTERVAL_MS = 250;
    // How near a `click` row's object the approach chose ends the row's walk to its guide point.
    constexpr float BOT_CLICK_PICK_TRIP_END_YD = 60.0f;

    // How many already-satisfied steps the cursor may seek past in one tick. A
    // route the bot has finished is skipped in a few ticks instead of a walk to
    // every step; the bound keeps one tick's work small. It covers a whole
    // skipped chapter (the War Within intro skip passes the Dalaran introduction's 83
    // rows): a seek that stops inside it executes a row on the chapter's map, whose trip
    // the router cannot plan, and the bot stops.
    constexpr uint32 MAX_STEP_SKIP = 256;

    // How often the persisted route cursor (`character_bot_route`) may be
    // written. A restart therefore resumes at most this far behind the live
    // frontier, which costs at most a step or two of re-walking - and the
    // pre-filter re-derives the frontier anyway. The bound exists
    // because the pre-filter can advance MAX_STEP_SKIP steps inside one tick.
    constexpr uint32 ROUTE_CURSOR_SAVE_MS = 2000;
    // How long a fresh login waits for the map's own exit teleport to start before the cursor is judged.
    constexpr uint32 CORE_EXIT_WAIT_MS = 5000;

    // How often a bot hands back the quest-log slots its current route can never use.
    // Even a whole fleet works out to a few hundred quest ids per minute, so the interval is
    // chosen to be invisible next to the action tick and still short enough that a slot freed here
    // is back before the next accept needs one.
    constexpr uint32 LOG_SWEEP_INTERVAL_MS = 10000;

    // Upper bound on Zygor `next` guide transitions, so a malformed chain
    // cannot loop forever.
    constexpr uint32 MAX_ROUTE_TRANSITIONS = 50;
    // The step jumps one route entry may take (a label cycle in a guide must not spin the cursor).
    constexpr uint32 MAX_ROUTE_JUMPS = 64;

    // How often a hold that is still going is repeated in the log. A bot inside
    // an instance can hold for as long as the group is in there, so only the
    // hold's beginning (and its end) is an INFO line; this is the DEBUG reminder.
    constexpr uint32 INSTANCE_HOLD_LOG_INTERVAL_MS = 60000;

    /// A `|notravel` row whose quest's nearest earlier row in the route is a ride - an `|invehicle` row, or a click
    /// on a creature with npc_spellclick_spells - while the bot sits in no vehicle: the ride's drop point, which a bot
    /// that did not take the ride has no reason to reach.
    bool IsUntakenRideDropRow(Player* bot, BotGuideRoute const* route, uint32 index, BotGuideStep const& step)
    {
        if (!step.NoTravel || !step.QuestId || bot->GetVehicle() || !route || index == 0 || index > route->Steps.size())
            return false;
        for (uint32 i = index; i > 0; --i)
        {
            BotGuideStep const& row = route->Steps[i - 1];
            if (row.QuestId != step.QuestId)
                continue;
            if (row.InVehicle)
                return true;
            if (row.Action == BotGuideAction::Click && row.NpcId)
            {
                auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(row.NpcId);
                return clicks.begin() != clicks.end();
            }
            return false;
        }
        return false;
    }

    /// An `|invehicle` leg whose point has a spellclick creature spawned within BOT_VEHICLE_PICK_RANGE of it
    /// (the world's creature spawns, read once per step row): the leg is a ride a bot walks to, not a client scene.
    bool VehicleLegPointHasSpellClickSpawn(Player* bot, BotGuideStep const& step)
    {
        if (!step.HasCoordinate() || !step.HasMapId)
            return false;
        static std::mutex cacheMutex;
        static std::unordered_map<uint32, bool> cache;
        {
            std::lock_guard<std::mutex> lock(cacheMutex);
            if (auto itr = cache.find(step.StepId); itr != cache.end())
                return itr->second;
        }
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;
        bool found = false;
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            if (data.mapId != step.MapId)
                continue;
            float const dx = data.spawnPoint.GetPositionX() - x;
            float const dy = data.spawnPoint.GetPositionY() - y;
            if (dx * dx + dy * dy > BOT_VEHICLE_PICK_RANGE * BOT_VEHICLE_PICK_RANGE)
                continue;
            auto const bounds = sObjectMgr->GetSpellClickInfoMapBounds(data.id);
            if (bounds.begin() != bounds.end())
            {
                found = true;
                break;
            }
        }
        std::lock_guard<std::mutex> lock(cacheMutex);
        cache.emplace(step.StepId, found);
        return found;
    }

    /// The completable arrival row a quest-less coordinate row walks to - a later row of the same guide step
    /// (`Walk onto the teleport pad |goto ... |n` before `Teleport Upstairs |goto ... < 10 |noway |c |q 12657`), else null.
    BotGuideStep const* ArrivalRowAfter(BotGuideRoute const& route, uint32 index)
    {
        if (index >= route.Steps.size() || route.Steps[index].QuestId || !IsCoordinateOnlyObjective(route.Steps[index]))
            return nullptr;
        for (uint32 i = index + 1; i < route.Steps.size() && route.Steps[i].Order == route.Steps[index].Order; ++i)
            if (IsCompletableArrivalRow(route.Steps[i]))
                return &route.Steps[i];
        return nullptr;
    }

    // A bound `talk` row talks again only once this long has passed without an objective
    // credit (the last talk's scene, escort or follow may still be delivering it).
    constexpr uint32 BOUND_TALK_CREDIT_QUIET_MS = 10000;
    // Uncredited interactions of one bound talk row before the step fails (about a minute of quiet windows).
    constexpr uint32 BOUND_TALK_MAX_UNCREDITED = 6;
    // A bound group whose every row found nothing to do holds at a row's point this long
    // before it tries its other rows again.
    constexpr uint32 BOUND_IDLE_RECHECK_MS = 5000;

    // --- Death loop -------------------------------------
    // `BotAI`'s corpse-recovery layer revives a dead or ghost bot at full health
    // after a few seconds, and `OnBotResurrected` hands the interrupted step a
    // fresh watchdog budget - so a step whose content kills the bot would
    // refresh its own timeout on every death: die, revive at full health, walk
    // back, die again, with no step advance and no ledger row. Deaths at one
    // step count, exactly like the hazard-avoidance interruptions that skip
    // a step.
    //
    // Three deaths, not one: a single death is *survivable* and must be resumed
    // normally (the bot comes back at full health, walks back and finishes the
    // step), and even two can be bad luck - a wandering patrol, a second spawn
    // joining the fight. A step that has killed the bot three times with *no
    // objective progress in between* is one this bot cannot execute, and
    // waiting for the step's own timeout instead costs the whole budget per
    // attempt on a fleet that could be questing somewhere it survives.
    constexpr uint32 DEATH_GIVEUP_COUNT = 3;
    /// How many resurrections may refresh the current step's watchdog budget.
    /// Past it the step's own timeout governs again, so the ordinary timeout
    /// give-up still ends a death loop whose count never crossed
    /// DEATH_GIVEUP_COUNT (progress clears the counter, so it also clears this
    /// budget).
    constexpr uint32 DEATH_WATCHDOG_REFRESH_MAX = 3;
    /// A step whose content killed the bot DEATH_GIVEUP_COUNT times
    /// with no objective progress in between: the corpse-recovery layer revives
    /// the bot at full health a few seconds later, so the step's objective never
    /// credits and the route never moves. The `detail` carries the death count. The
    /// row is the work list for steps a bot of its level cannot survive (the content
    /// above its band, an elite it cannot out-damage, a spawn point an AoE covers),
    /// which a level/gear or spawn-side fix can address; the bot itself moves on.
    char const* const PROBLEM_STEP_KILLS_BOT = "step_kills_bot";

    /// A death to one of the step's objective creatures while that creature still had this much of its health is a
    /// fight the bot lost by a wide margin: the creature resets on its evade and the revived bot is no stronger, so
    /// the same fight is lost again.
    constexpr float OUTMATCHED_TARGET_HP_PCT = 25.0f;
    /// How many such deaths, with no objective progress in between, end the step: the first can be a pull spoiled by
    /// adds, the second is the same fight lost again.
    constexpr uint32 OUTMATCHED_GIVEUP_COUNT = 2;
    /// The step's objective creature out-lasts the bot: OUTMATCHED_GIVEUP_COUNT deaths to it while it kept at least
    /// OUTMATCHED_TARGET_HP_PCT of its health. The `detail` names the creature, its health left and the death count.
    char const* const PROBLEM_OBJECTIVE_OUTMATCHED = "objective_outmatched";
    /// The give-up reason of a quest left because the solo bot broke off from its elites; the only reason
    /// `character_bot_route.giveups` carries (same text as the ledger row's `step_break_offs`).
    char const* const GIVEUP_OUTCLASSED = "step_break_offs";

    /// A level grind (a `ding` gate, or a step whose target is above the bot) - one
    /// row per grind, so how often bots have to grind is countable; and the grind that found
    /// no killable mob within `Bot.Questing.GrindRadius` or spent `Bot.Questing.GrindBudget`.
    char const* const PROBLEM_LEVEL_GRIND = "level_grind";
    char const* const PROBLEM_LEVEL_GRIND_FAILED = "level_grind_failed";
    /// The stop reasons of plain step skips that had no ledger reason of their own.
    char const* const STOP_NO_HANDLER = "no_handler";
    char const* const STOP_TALK_NO_NPC = "talk_no_npc";
    char const* const STOP_BOUND_TALK_CREDITS_NOTHING = "bound_talk_credits_nothing";
    char const* const STOP_DING_NO_LEVEL = "ding_no_level";
    /// How long the grind may find no killable mob (all dead, respawning) before that is the
    /// `level_grind_failed` stop.
    constexpr uint32 GRIND_NO_MOB_GRACE_MS = 60 * IN_MILLISECONDS;

    /// The step's `|gossip N` names a Chromie Time option of the creature's own menus (GossipOptionNpc::ChromieTimeNpc:
    /// the option opens the ChromieTime interaction a client answers with its timeline).
    bool IsChromieTimeGossipOption(uint32 npcEntry, int32 gossipOptionId, std::string_view gossipOptionText = {})
    {
        std::string const wanted = NormalizeGossipText(gossipOptionText);
        CreatureTemplate const* tmpl = (gossipOptionId || !wanted.empty()) ? sObjectMgr->GetCreatureTemplate(npcEntry) : nullptr;
        if (!tmpl)
            return false;
        for (uint32 menuId : tmpl->GossipMenuIds)
            for (auto const& [menu, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                if (item.OptionNpc == GossipOptionNpc::ChromieTimeNpc && ((gossipOptionId && item.GossipOptionID == gossipOptionId)
                    || (!wanted.empty() && StringEqualI(NormalizeGossipText(item.OptionText), wanted))))
                    return true;
        return false;
    }

    /// The dead row a step row is skipped for. Its own accepted `bot_guide_step_defect` row; or, for a
    /// `talk` row, a dead row of the same Zygor step (same Order) whose quest's givers include the row's npc: a
    /// `starter_unspawned` / `ender_unspawned` row means every one of those givers has no spawn and no runtime spawn
    /// path, so the talk to it is as dead as the accept / turn-in (Night Elf Starter 104 talks to Genn Greymane
    /// 48736, then accepts 26385 from him). \a viaGiver tells the two apart.
    BotGuideStepDefect const* DeadStepDefect(BotGuideRoute const& route, uint32 index, bool& viaGiver)
    {
        viaGiver = false;
        BotGuideStep const& step = route.Steps[index];
        if (step.Bound)
            return nullptr;
        if (std::vector<BotGuideStepDefect> const* own = sBotGuideMgr->GetStepDefects(step.StepId); own && !own->empty())
            return &own->front();
        if (step.Action != BotGuideAction::Talk || !step.NpcId)
            return nullptr;

        auto const givesTo = [&](BotGuideStepDefect const& defect)
        {
            if (defect.Kind == "starter_unspawned")
                return std::ranges::find(sBotGuideMgr->GetQuestStarters(defect.QuestId), step.NpcId)
                    != sBotGuideMgr->GetQuestStarters(defect.QuestId).end();
            if (defect.Kind == "ender_unspawned")
                for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(defect.QuestId))
                    if (entry == step.NpcId)
                        return true;
            return false;
        };
        for (uint32 i = 0; i < route.Steps.size(); ++i)
        {
            if (i == index || route.Steps[i].Order != step.Order)
                continue;
            if (std::vector<BotGuideStepDefect> const* other = sBotGuideMgr->GetStepDefects(route.Steps[i].StepId))
                for (BotGuideStepDefect const& defect : *other)
                    if (givesTo(defect))
                    {
                        viaGiver = true;
                        return &defect;
                    }
        }
        return nullptr;
    }

    /// Every data source that credits \a entry - spawns, `KillCredit1`/`KillCredit2` of a template,
    /// `smart_scripts` action 33 and a spell kill-credit effect - as one text, "" when none exists.
    std::string DescribeCreditSources(uint32 entry)
    {
        std::vector<std::string> parts;
        if (uint32 const spawns = GetPhasedSpawnInfo("creature", entry).Spawns)
            parts.push_back(std::to_string(spawns) + " spawn(s)");

        auto const& creditIndex = GetKillCreditIndex();
        if (auto const itr = creditIndex.find(entry); itr != creditIndex.end())
            parts.push_back("KillCredit1/KillCredit2 of creature " + JoinCapped(itr->second, [](uint32 e) { return std::to_string(e); }));

        auto const& saiIndex = GetSaiCreditIndex();
        if (auto const itr = saiIndex.find(entry); itr != saiIndex.end())
            parts.push_back("smart_scripts action 33 on " + JoinCapped(itr->second, [](SaiCreditSource const& source)
            {
                int32 const id = source.second;
                switch (source.first)
                {
                    case 0:
                        return id >= 0 ? "creature " + std::to_string(id) : "creature spawn guid " + std::to_string(-id);
                    case 1:
                        return "gameobject " + std::to_string(id);
                    case 9:
                        return "actionlist " + std::to_string(id);
                    default:
                        return "source_type " + std::to_string(source.first) + " entryorguid " + std::to_string(id);
                }
            }));

        auto const& clickIndex = GetSpellClickCreditIndex();
        if (auto const itr = clickIndex.find(entry); itr != clickIndex.end())
            parts.push_back(JoinCapped(itr->second, [](std::pair<uint32, uint32> const& source)
            {
                return "spellclick spell " + std::to_string(source.second) + " of creature " + std::to_string(source.first);
            }));

        auto const& spellIndex = GetSpellCreditIndex();
        if (auto const itr = spellIndex.find(entry); itr != spellIndex.end())
            parts.push_back("kill-credit effect of spell " + JoinCapped(itr->second, [](uint32 id) { return std::to_string(id); }));

        std::string text;
        for (std::string const& part : parts)
            text += (text.empty() ? "" : "; ") + part;
        return text;
    }
}

/// For each open MONSTER objective of \a questId, the sources that credit it (DescribeCreditSources) or,
/// when none can be delivered (MonsterObjectiveIsUndeliverable), the undeliverable text. Shared by the
/// `objective_no_credit` ledger detail and `.bots quest <bot> credit`.
std::string BotQuestMgr::DescribeObjectiveCredit(Player* bot, uint32 questId)
{
    Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return "";

    std::string result;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            continue;
        if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
            continue;

        if (!result.empty())
            result += "; ";
        uint32 const entry = uint32(objective.ObjectID);
        if (MonsterObjectiveIsUndeliverable(bot, objective))
        {
            result += DescribeUndeliverableObjective(objective.ID, entry);
        }
        else
        {
            std::string const sources = DescribeCreditSources(entry);
            result += "objective " + std::to_string(objective.ID) + " (creature " + std::to_string(entry) + ") credit sources: "
                + (sources.empty() ? "none found (the objective already has credit)" : sources);
        }
    }

    return result;
}

BotQuestMgr* BotQuestMgr::instance()
{
    static BotQuestMgr instance;
    return &instance;
}

namespace
{
    /// `Bot.StartFastForward.*` - start zones bots cannot quest (the Evoker Forbidden Reach, map
    /// 2570; the Demon Hunter Mardum 1481 and Vault of the Wardens 1468). Each named start
    /// (`Bot.StartFastForward.Starts`) lists its maps, the quests to reward in order and how long to
    /// wait for the zone intro's first quest; the per-team destination is shared. Read once at first use.
    struct StartFastForwardEntry
    {
        std::string Name;
        std::vector<uint32> Maps;
        std::vector<uint32> Quests;
        std::vector<uint32> Spells;   // `.Spells`: cast on the bot after the quest loop, before the teleport
        uint32 WaitMs = 0;
    };

    struct StartFastForwardConfig
    {
        std::vector<StartFastForwardEntry> Starts;
        bool HasDest[2] = { false, false };   // [0] Alliance, [1] Horde
        WorldLocation Dest[2];

        StartFastForwardEntry const* ForMap(uint32 mapId) const
        {
            for (StartFastForwardEntry const& e : Starts)
                if (std::find(e.Maps.begin(), e.Maps.end(), mapId) != e.Maps.end())
                    return &e;
            return nullptr;
        }
    };


    StartFastForwardConfig const& GetStartFastForwardConfig()
    {
        static StartFastForwardConfig const config = []
        {
            StartFastForwardConfig c;
            std::string const starts = sConfigMgr->GetStringDefault("Bot.StartFastForward.Starts", "");
            for (std::string_view tok : Trinity::Tokenize(starts, ' ', false))
            {
                StartFastForwardEntry e;
                e.Name = std::string(tok);
                std::string const prefix = "Bot.StartFastForward." + e.Name + ".";
                e.Maps = ParseBotIdList(sConfigMgr->GetStringDefault(prefix + "Maps", ""));
                e.Quests = ParseBotIdList(sConfigMgr->GetStringDefault(prefix + "Quests", ""));
                e.Spells = ParseBotIdList(sConfigMgr->GetStringDefault(prefix + "Spells", ""));
                e.WaitMs = uint32(std::max(0, sConfigMgr->GetIntDefault(prefix + "WaitSeconds", 0))) * IN_MILLISECONDS;
                if (e.Maps.empty() || e.Quests.empty())
                {
                    BotEvent("Debug", "startup", "start_fast_forward").By("framework").Str("problem", "no_maps_or_quests").Str("start", e.Name).Emit();
                    continue;
                }
                c.Starts.push_back(std::move(e));
            }
            c.HasDest[0] = ParseBotFastForwardDest(sConfigMgr->GetStringDefault("Bot.StartFastForward.Alliance", ""), c.Dest[0]);
            c.HasDest[1] = ParseBotFastForwardDest(sConfigMgr->GetStringDefault("Bot.StartFastForward.Horde", ""), c.Dest[1]);
            for (StartFastForwardEntry const& e : c.Starts)
            {
                std::string maps;
                for (uint32 m : e.Maps)
                    maps += (maps.empty() ? "" : " ") + std::to_string(m);
                BotEvent("Debug", "startup", "start_fast_forward").By("framework").Str("start", e.Name).Str("maps", maps).UInt("quests", e.Quests.size())
                    .UInt("intro_wait_s", e.WaitMs / IN_MILLISECONDS).Str("alliance_dest", c.HasDest[0] ? c.Dest[0].ToString() : "<none>")
                    .Str("horde_dest", c.HasDest[1] ? c.Dest[1].ToString() : "<none>").Emit();
            }
            return c;
        }();
        return config;
    }

    /// Why a listed quest is not one this bot can take, from the server's own checks (the other
    /// team's or class's quest, the other variant of an exclusive group already taken); null when it can.
    char const* FastForwardSkipReason(Player const* bot, Quest const* quest)
    {
        if (!bot->SatisfyQuestRace(quest, false))
            return "race (AllowableRaces)";
        if (!bot->SatisfyQuestClass(quest, false))
            return "class (AllowableClasses)";
        if (!bot->SatisfyQuestExclusiveGroup(quest, false))
            return "exclusive group (another quest of its ExclusiveGroup is taken or rewarded)";
        return nullptr;
    }
}

void BotQuestMgr::DropRouteCursor(ObjectGuid guid)
{
    // Both halves - the in-memory cursor (BotMgr::_botRoutes) is what EnsureStarted ->
    // ResumeRouteCursor reads after the teleport, so a DELETE alone leaves it to be resumed
    // (trap bot-route-cursor-cache). An empty key erases the in-memory cursor.
    sBotMgr->SaveBotRoute(guid, "", 0, 0, UINT32_MAX);
    CharacterDatabase.Execute(Trinity::StringFormat("DELETE FROM character_bot_route WHERE guid = {}", guid.GetCounter()).c_str());
}

bool BotQuestMgr::TryStartFastForward(Player* bot, State& state, uint32 now)
{
    StartFastForwardConfig const& ff = GetStartFastForwardConfig();
    StartFastForwardEntry const* start = ff.ForMap(bot->GetMapId());
    if (!start)
    {
        state.FastForwardWaitMs = 0;
        // A bot that has left the start map (this fast-forward's teleport, or one done before
        // the rebind existed) still has its homebind there; move it to the team destination.
        if (ff.ForMap(bot->m_homebind.GetMapId()) && bot->IsInWorld() && !bot->IsBeingTeleported())
        {
            uint32 const team = bot->GetTeamId() == TEAM_ALLIANCE ? 0 : 1;
            if (ff.HasDest[team])
            {
                WorldLocation const& dest = ff.Dest[team];
                uint32 const areaId = sTerrainMgr.GetAreaId(PhasingHandler::GetEmptyPhaseShift(), dest);
                GuideEv("cursor", "fast_forward", bot, state).Str("kind", "homebind_moved").UInt("from_map", bot->m_homebind.GetMapId()).Str("to", dest.ToString()).UInt("area", areaId).Emit();
                bot->SetHomebind(dest, areaId);
                bot->SendBindPointUpdate();
            }
        }
        return false;
    }

    if (bot->IsBeingTeleported() || !bot->IsInWorld())
        return true;

    uint32 const team = bot->GetTeamId() == TEAM_ALLIANCE ? 0 : 1;
    if (!ff.HasDest[team])
        return false;

    // Let the zone's own intro hand out the first quest (the Evoker clientless scene gate completes
    // the stasis scene, whose script pushes it); proceed anyway once the start's wait runs out. A
    // start with WaitSeconds = 0 has no intro quest and is fast-forwarded on its first tick.
    uint32 const firstQuest = start->Quests.front();
    if (!state.FastForwardWaitMs)
        state.FastForwardWaitMs = now ? now : 1;
    if (start->WaitMs && bot->GetQuestStatus(firstQuest) != QUEST_STATUS_NONE && !state.FastForwardLogged)
    {
        state.FastForwardLogged = true;
        GuideEv("cursor", "fast_forward", bot, state).Str("kind", "intro_quest_given").UInt("quest", firstQuest).UInt("ms", getMSTimeDiff(state.FastForwardWaitMs, now)).UInt("map", bot->GetMapId()).Emit();
    }
    if (start->WaitMs && bot->GetQuestStatus(firstQuest) == QUEST_STATUS_NONE && !bot->GetQuestRewardStatus(firstQuest)
        && getMSTimeDiff(state.FastForwardWaitMs, now) < start->WaitMs)
        return true;

    uint32 const mapId = bot->GetMapId();
    uint8 const levelBefore = bot->GetLevel();
    uint32 rewarded = 0;
    uint32 skipped = 0;
    for (uint32 questId : start->Quests)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->GetQuestRewardStatus(questId))
            continue;

        // A quest already on the log was taken by the bot; only an untaken one is checked.
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
        {
            if (char const* reason = FastForwardSkipReason(bot, quest))
            {
                ++skipped;
                GuideEv("cursor", "fast_forward", bot, state).Str("kind", "quest_skipped").UInt("quest", questId).Str("reason", reason).Emit();
                continue;
            }
            bot->AddQuest(quest, nullptr);
        }
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
            bot->CompleteQuest(questId);

        uint32 const choice = quest->RewardChoiceItemId[0];
        LootItemType const choiceType = choice ? quest->RewardChoiceItemType[0] : LootItemType::Item;
        if (bot->CanRewardQuest(quest, false) && (!choice || bot->CanRewardQuest(quest, choiceType, choice, false)))
        {
            bot->RewardQuest(quest, choiceType, choice, nullptr, false);
            ++rewarded;
        }
        else
            GuideEv("cursor", "fast_forward", bot, state).Str("kind", "cannot_reward").UInt("quest", questId).UInt("status", uint32(bot->GetQuestStatus(questId))).Emit();
    }

    // The start's Spells teach what the quests' own rewards do not (RewardQuest casts a quest's
    // display spell only when it has no reward spell: Evoker 64872 never teaches Fire Breath), e.g.
    // the Evoker 448896 that teaches Disintegrate, Deep Breath, Emerald Blossom, Fire Breath, Hover.
    std::string spellsCast;
    for (uint32 spellId : start->Spells)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
        {
            static std::unordered_set<uint32> s_loggedMissing;
            static std::mutex s_loggedMissingMutex;
            std::lock_guard<std::mutex> lock(s_loggedMissingMutex);
            if (s_loggedMissing.insert(spellId).second)
                GuideEv("cursor", "fast_forward", bot, state).Str("kind", "spell_missing").UInt("spell", spellId).Emit();
            continue;
        }
        bot->CastSpell(bot, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCastDifficulty(spellInfo->Difficulty));
        spellsCast += (spellsCast.empty() ? "" : " ") + std::to_string(spellId);
    }

    WorldLocation const& dest = ff.Dest[team];
    GuideEv("cursor", "fast_forward", bot, state).Str("kind", "map_not_questable").UInt("map", mapId).Str("start", start->Name).UInt("rewarded", rewarded).UInt("quests", uint32(start->Quests.size()))
        .UInt("skipped", skipped).Str("spells_cast", spellsCast).UInt("level_before", uint32(levelBefore)).UInt("level", uint32(bot->GetLevel())).UInt("xp", bot->GetXP())
        .Str("to", dest.ToString()).Emit();

    // The route chosen on the start map (an existing parked bot) is closed as finished, so the
    // selection after the teleport does not pick it again, and its cursor is dropped.
    if (state.Started && state.Route)
        WriteRouteExit(bot->GetGUID(), state, "reselect", "");
    DropRouteCursor(bot->GetGUID());
    state.Started = false;
    state.Finished = false;
    state.Route = nullptr;
    state.Step = 0;
    state.StepAttempts = 0;   // a new route pass has no failed step
    state.FailStepIndex = UINT32_MAX;
    state.FastForwardWaitMs = 0;
    state.FastForwardLogged = false;

    bot->TeleportTo(dest);
    return true;
}

namespace
{
    /// `Bot.StartParkExit.Maps` - start maps whose route ends parked (no successor, no
    /// other guide fits). Read once at first use.
    std::vector<uint32> const& GetStartParkExitMaps()
    {
        static std::vector<uint32> const maps = []
        {
            std::vector<uint32> v;
            std::string const text = sConfigMgr->GetStringDefault("Bot.StartParkExit.Maps", "");
            for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
                if (Optional<uint32> id = Trinity::StringTo<uint32>(tok))
                    v.push_back(*id);
            return v;
        }();
        return maps;
    }
}

namespace
{
    // How the next attempt of a bot opens when it is not a plain `fresh` one - set where the cause is known
    // (a login that resumed the cursor, `.bots resume`, `.bots guide stage`) and taken by the step.open that follows.
    std::mutex s_openHintMutex;
    std::unordered_map<uint64, char const*> s_openHint;
    std::unordered_set<uint64> s_seenThisBoot;

    void SetOpenHint(uint64 guid, char const* openedBy, bool overwrite)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        if (overwrite)
            s_openHint[guid] = openedBy;
        else
            s_openHint.emplace(guid, openedBy);
    }

    char const* TakeOpenHint(uint64 guid)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        auto const itr = s_openHint.find(guid);
        if (itr == s_openHint.end())
            return "fresh";
        char const* const v = itr->second;
        s_openHint.erase(itr);
        return v;
    }

    /// True the first time this process sees the bot log in (a resumed cursor is then a boot resume, else a relog).
    bool FirstSightThisBoot(uint64 guid)
    {
        std::lock_guard<std::mutex> lock(s_openHintMutex);
        return s_seenThisBoot.insert(guid).second;
    }

    template<class T>
    struct ScopedValue
    {
        T& Ref;
        T Old;
        ScopedValue(T& ref, T value) : Ref(ref), Old(ref) { Ref = value; }
        ~ScopedValue() { Ref = Old; }
    };
}

bool BotQuestMgr::TryStartParkExit(Player* bot, State& state)
{
    std::vector<uint32> const& maps = GetStartParkExitMaps();
    if (maps.empty() || std::find(maps.begin(), maps.end(), bot->GetMapId()) == maps.end())
        return false;

    if (bot->IsBeingTeleported() || !bot->IsInWorld())
        return true;

    StartFastForwardConfig const& ff = GetStartFastForwardConfig();
    uint32 const team = bot->GetTeamId() == TEAM_ALLIANCE ? 0 : 1;
    if (!ff.HasDest[team])
        return false;

    WorldLocation const& dest = ff.Dest[team];
    GuideEv("cursor", "fast_forward", bot, state).Str("kind", "start_park_exit").Str("route", state.Route ? state.Route->Key : std::string()).UInt("map", bot->GetMapId()).Str("to", dest.ToString()).Emit();

    DropRouteCursor(bot->GetGUID());
    state.Started = false;
    state.Finished = false;
    state.Route = nullptr;
    state.Step = 0;
    state.StepAttempts = 0;   // a new route pass has no failed step
    state.FailStepIndex = UINT32_MAX;
    state.RouteTransitions = 0;

    bot->TeleportTo(dest);
    return true;
}

void BotQuestMgr::EnsureStarted(Player* bot, State& state, uint32 now)
{
    if (state.Started)
        return;

    // A bot whose cursor step lies on another map it cannot route to may stand on a map the core leaves by its own
    // teleport (a scenario map's login exit); the cursor is judged once that teleport has started, or after the wait.
    if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()); cursor && !bot->IsBeingTeleported())
    {
        BotGuideRoute const* stored = sBotGuideMgr->GetRouteByKey(cursor->GuideKey, sBotGuideMgr->FactionOf(bot));
        uint32 const stepMap = stored ? StepTargetMap(stored, CursorIndexIn(*stored, *cursor)) : BotGuideRoute::MAP_UNKNOWN;
        if (stored && stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap) && stored->StartMapId != bot->GetMapId()
            && !sBotRouter->MapHasExit(bot->GetMapId(), bot))
        {
            if (!state.ExitWaitStartMs)
                state.ExitWaitStartMs = now ? now : 1;
            if (now - state.ExitWaitStartMs < CORE_EXIT_WAIT_MS)
                return;
        }
    }

    state.Started = true;
    RefreshStepBudget(state, now);

    // Resume the frontier the bot stopped at when the persisted
    // cursor still applies; otherwise select the route it should be on and
    // let the pre-filter below seek past what it has already done.
    BotGuideRoute const* route = nullptr;
    uint32 step = 0;
    bool const resumed = ResumeRouteCursor(bot, route, step);

    // Guides finished in an earlier session are excluded from a fresh selection.
    {
        CharacterDatabasePreparedStatement* hstmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROUTE_HISTORY_FINISHED);
        hstmt->setUInt64(0, bot->GetGUID().GetCounter());
        if (PreparedQueryResult hres = BotPerf::Timed(BotPerf::Id::SyncRouteHistory,
                [&] { return CharacterDatabase.Query(hstmt); }))
        {
            do
            {
                std::string key = (*hres)[0].GetString();
                if (std::find(state.FinishedRoutes.begin(), state.FinishedRoutes.end(), key) == state.FinishedRoutes.end())
                    state.FinishedRoutes.push_back(std::move(key));
            } while (hres->NextRow());
        }

        // Death avoidance is this bot's own, from its route history - not
        // a guide-wide ledger of other bots' deaths.
        CharacterDatabasePreparedStatement* dstmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROUTE_HISTORY_DEATHS);
        dstmt->setUInt64(0, bot->GetGUID().GetCounter());
        if (PreparedQueryResult dres = BotPerf::Timed(BotPerf::Id::SyncRouteDeaths, [&] { return CharacterDatabase.Query(dstmt); }))
        {
            do
            {
                Field* f = dres->Fetch();
                state.RouteDeaths.push_back({ f[0].GetString(), f[1].GetUInt8(), f[2].GetUInt32() });
            } while (dres->NextRow());
        }
        std::vector<std::string> const deadly = DeadlyRoutes(state, bot->GetLevel());
        auto list = [](std::vector<std::string> const& keys)
        {
            std::string o = "[";
            for (std::string const& k : keys)
                o += (o.size() > 1 ? "," : "") + BotEvent::Quote(k);
            return o + "]";
        };
        BotEvent("Guide", "selection", "history").Bot(bot)
            .Json("finished", list(state.FinishedRoutes))
            .Json("deadly", list(deadly)).UInt("deadly_deaths", DEATH_GIVEUP_COUNT)
            .Emit();
    }

    if (!route)
    {
        std::vector<std::string> excluded = state.FinishedRoutes;
        excluded.insert(excluded.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
        route = SelectRouteFor(bot, state, excluded);
        // Everything fitting is finished: better a repeat than idling - unless the selection handed a max-level
        // bot to raiding, which is its next activity.
        if (!route && !state.FinishedRoutes.empty() && sBotMgr->GetBotGoal(bot) != BotGoal::Raiding)
            route = SelectRouteFor(bot, state, state.RefusedRoutes);
    }

    if (!route && sBotMgr->GetBotGoal(bot) == BotGoal::Raiding)
    {
        state.Finished = true;
        GuideEv("selection", "none", bot, state).Str("reason", "goal_raiding").UInt("level", bot->GetLevel()).Emit();
        return;
    }

    if (!route)
    {
        state.Finished = true;
        GuideEv("selection", "none", bot, state).Str("reason", "no_guide_for_race_class").UInt("race", uint32(bot->GetRace())).UInt("class", uint32(bot->GetClass()))
            .UInt("level", bot->GetLevel()).Emit();
        return;
    }

    state.Route = route;
    state.Step = step;
    state.GivenUpQuests.clear();
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()); cursor && cursor->GuideKey == route->Key)
            RestoreGiveUps(state, cursor->GiveUps);
    // A resumed cursor keeps how its guide was entered; a selected route was not chained.
    state.RouteChained = false;
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()))
            state.RouteChained = cursor->GuideKey == route->Key && cursor->Chained;

    // A resumed cursor carries the failed attempts of its step - 1 when the bot
    // relogged to retry it (`FailStep`), so the retry's own failure is the second and stops
    // the bot. It belongs to that (guide, step) only: a cursor resumed anywhere else starts
    // with none. 2 is a stop that was cleared (`.bots resume`, or the boot's other-build
    // delete): that bot starts the step over with a fresh budget *and* its relog retry.
    state.StepAttempts = 0;
    state.FailStepIndex = UINT32_MAX;
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()))
            if (cursor->GuideKey == route->Key && cursor->StepAttempts == 1 && cursor->FailStep != UINT32_MAX
                // The failing step is an index into the route it was written against; with a
                // Zygor-step cursor it is carried only when it was the cursor's own step (then it is
                // that step's first row now), never as a stale index into a re-imported route.
                && (cursor->StepOrder == BOT_ROUTE_STEP_ORDER_NONE || cursor->FailStep == cursor->Step))
            {
                state.StepAttempts = cursor->StepAttempts;
                state.FailStepIndex = cursor->StepOrder == BOT_ROUTE_STEP_ORDER_NONE ? cursor->FailStep : step;
                // A Zygor step of several rows resumes at its first row, but the row that failed
                // can be a later one (the cursor skips to it); keep that row while it is still a row of the
                // same Zygor step in this route, or its second failure never matches and the bot relogs forever.
                if (cursor->StepOrder != BOT_ROUTE_STEP_ORDER_NONE && cursor->FailStep < route->Steps.size()
                    && step < route->Steps.size() && route->Steps[cursor->FailStep].Order == route->Steps[step].Order)
                    state.FailStepIndex = cursor->FailStep;
                BotEvent("Guide", "step", "retry").Bot(bot).Str("guide", route->Key)
                    .UInt("fail_step", state.FailStepIndex).UInt("resumed_at", step)
                    .UInt("cursor_fail_step", cursor->FailStep).UInt("framework_attempts", state.StepAttempts)
                    .Emit();
            }

    // A *selected* route replaces whatever the row still said - including a guide
    // this bot cannot walk, which is exactly why the cursor was refused above.
    // Without this the old key survives until the bot advances
    // a step, and a route that opens with a long trip holds that step for minutes:
    // the row is what the next login resumes, so it has to name the guide the bot
    // is actually on. `EnterRoute` persists the same way when the guide changes
    // mid-session, and the selection is deterministic, so this is only the write
    // the throttle would otherwise defer.
    if (!resumed)
        SaveRouteCursor(bot, state);

    // A resumed route on another continent: the trip comes first (the route
    // travel picks the mode, so the guide is executable when the bot lands).
    // This decision is taken even inside an instance - the hold returns before
    // the trip can start, so the flag is simply already set (and the mode is
    // there) when the bot comes back out and lands on another map.
    // A step whose `|only if` excludes this bot (the other faction's capital row) arms no trip: the
    // off-map `|only if` skip in UpdateBot passes it on the first tick, and it runs only while no trip is active.
    bool const onlyExcludes = step < route->Steps.size() && route->Steps[step].HasOnly
        && !EvaluateBotGuideRole(bot, route->Steps[step], BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr);
    // Nor does a resumed row the bot has already done (its quest rewarded: the intro skip's Dalaran rows on
    // map 2731, which the router cannot reach) - the satisfied-step seek passes it on the first tick.
    uint32 const workQuest = step < route->Steps.size() ? RowWorkQuest(route, step) : 0;
    bool const alreadyDone = workQuest && bot->IsQuestRewarded(workQuest);
    if (uint32 const resumeMap = StepTargetMap(route, step); resumeMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, resumeMap) && !onlyExcludes
        && !alreadyDone && !ArrivingOnMap(bot, resumeMap))
    {
        // The router query runs only when the debug level is on, as the text line's arguments did.
        if (sLog->ShouldLog("bots", LOG_LEVEL_DEBUG))
            BotEvent("Travel", "plan", "step_off_map").Bot(bot).Str("guide", route->Key).UInt("step", step)
                .UInt("to_map", resumeMap).UInt("from_map", bot->GetMapId())
                .Bool("found", RouterReachesRouteMap(bot, route, step, resumeMap)).Emit();

        // Always active: `UpdateRouteTravel` starts the routed trip, or stops the bot
        // when the router finds none, instead of the steps running on the wrong map
        //.
        state.RouteTravelActive = true;
        state.RouteTravelLogMs = 0;
    }

    {
        bool const firstSight = FirstSightThisBoot(bot->GetGUID().GetCounter());
        if (resumed)
            SetOpenHint(bot->GetGUID().GetCounter(), firstSight ? "boot_resume" : "relog_resume", false);
    }

    if (resumed)
    {
        BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID());
        BotGuideStep const* at = step < route->Steps.size() ? &route->Steps[step] : nullptr;
        BotEvent("Guide", "cursor", "resumed").Bot(bot).Str("guide", route->Key)
            .UInt("step", step).UInt("steps", route->Steps.size())
            .UInt("zygor_step", at ? at->Order : 0u).Str("action", at ? ActionName(at->Action) : "-")
            .UInt("quest_id", at ? at->QuestId : 0u).UInt("step_map", StepTargetMap(route, step))
            .Str("cursor", !cursor || cursor->StepOrder == BOT_ROUTE_STEP_ORDER_NONE ? "raw_index"
                : cursor->StepOrder == BOT_ROUTE_STEP_ORDER_END ? "route_end" : "step_order")
            .Emit();
    }
    else
        BotEvent("Guide", "selection", "selected").Bot(bot).Str("guide", route->Key)
            .UInt("steps", route->Steps.size()).Emit();
}

void BotQuestMgr::HoldRoute(Player* bot, uint32 now)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || (*stp).AssistHoldMs)
        return;

    State& state = (*stp);
    state.AssistHoldMs = now ? now : 1;
    GuideEv("step", "hold", bot, state).Str("kind", "assist_hold").Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0)
        .UInt("budget_clock_ms", state.PhaseElapsedMs(now)).UInt("travel_charged_ms", state.TravelChargedMs)
        .UInt("interact_charged_ms", state.InteractChargedMs).Emit();
}

void BotQuestMgr::ReleaseRoute(Player* bot, uint32 now)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || !(*stp).AssistHoldMs)
        return;

    State& state = (*stp);
    uint32 const held = now - state.AssistHoldMs;
    state.AssistHoldMs = 0;

    // Not charged: every wall-clock start the step's budgets and sub-plans measure from moves
    // forward by the held interval.
    if (state.BudgetStartedMs)
        state.BudgetStartedMs += held;
    if (state.Trip.StartedMs)
        state.Trip.StartedMs += held;
    if (state.RetreatStartMs)
        state.RetreatStartMs += held;

    // The walk the assist's chase replaced is re-issued by the step's own MoveTo on the next tick.
    state.LastRunMs = 0;

    GuideEv("step", "hold", bot, state).Str("kind", "release").Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).UInt("held_ms", held)
        .UInt("budget_clock_ms", state.PhaseElapsedMs(now)).UInt("travel_charged_ms", state.TravelChargedMs)
        .UInt("interact_charged_ms", state.InteractChargedMs).Emit();
}

bool BotQuestMgr::IsResting(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && stp->RestActive && getMSTime() - stp->RestHeldMs < 3 * ACTION_INTERVAL_MS;
}

bool BotQuestMgr::IsApproaching(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && BotTargetMgr::IsApproaching(stp->Layer);
}

bool BotQuestMgr::BlockedWalkFlight(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && (stp->Trip.FlyBlocked == 2 || stp->Trip.FlyBlocked == 3);
}

bool BotQuestMgr::IsLeaving(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && BotTargetMgr::IsLeaving(stp->Layer);
}

bool BotQuestMgr::IsReadyRestOpen(Player const* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && stp->RestActive && stp->RestReady && getMSTime() - stp->RestHeldMs < 3 * ACTION_INTERVAL_MS;
}

bool BotQuestMgr::RestAuraUp(Player const* bot) const
{
    if (!bot || !bot->IsAlive())
        return false;
    return bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) || bot->HasAura(BotConsumables::RecuperateHealSpell())
        || IsEating(bot) || IsDrinking(bot);
}

bool BotQuestMgr::StartMoveTo(Player* bot, float x, float y, float z, uint32 timeoutSec, std::string_view mode, std::string& error)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
    {
        error = "the bot is not online and alive";
        return false;
    }
    if (!mode.empty() && mode != "walk" && mode != "steer" && mode != "fly")
    {
        error = "mode must be walk, steer or fly";
        return false;
    }
    MoveToJob job;
    job.X = x;
    job.Y = y;
    job.Z = z;
    job.Walk = mode == "walk";
    job.Steer = mode == "steer";
    job.StartMs = getMSTime();
    // A new run plans from a fresh steer state. A state kept from an earlier run to the same target (its wider
    // search's way, WideActive) sends the leg down a plan made for where the bot stood then.
    BotSteer::Forget(bot->GetGUID());
    BotSteer::GetLegStats(bot->GetGUID(), job.Base);
    job.TimeoutMs = std::max<uint32>(timeoutSec, 1) * IN_MILLISECONDS;
    std::lock_guard<std::mutex> lock(_moveToMutex);
    // A run that replaces a running one (the control: `fly`, then `steer` while airborne) keeps the immunity it
    // saved, so the result restores the value from before the first run.
    auto itr = _moveTo.find(bot->GetGUID());
    if (itr != _moveTo.end())
    {
        job.ImmuneSet = itr->second.ImmuneSet;
        job.PrevImmune = itr->second.PrevImmune;
    }
    _moveTo[bot->GetGUID()] = job;
    return true;
}

bool BotQuestMgr::UpdateMoveTo(Player* bot)
{
    if (!bot || !bot->IsInWorld())
        return false;
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        if (_moveTo.empty() || !_moveTo.contains(bot->GetGUID()))
            return false;
    }
    // A fight is the bot's own AI's (it fights back and the mount waits); the run resumes when combat ends.
    if (bot->IsAlive() && bot->IsInCombat())
        return false;
    return RunMoveTo(bot, StateFor(bot->GetGUID()));
}

bool BotQuestMgr::RunMoveTo(Player* bot, State& state)
{
    MoveToJob job;
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        auto itr = _moveTo.find(bot->GetGUID());
        if (itr == _moveTo.end())
            return false;
        job = itr->second;
    }
    uint32 const now = getMSTime();
    auto store = [&]()
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        auto itr = _moveTo.find(bot->GetGUID());
        if (itr != _moveTo.end())
            itr->second = job;
    };

    // Staging: the run is not interrupted by mobs on the route (the combat yield in UpdateMoveTo never fires).
    if (!job.ImmuneSet)
    {
        job.ImmuneSet = true;
        job.PrevImmune = bot->IsImmuneToNPC();
        bot->SetImmuneToNPC(true);
        BotEvent("Travel", "moveto", "start").Bot(bot).Str("mode", job.Steer ? "steer" : job.Walk ? "walk" : "fly")
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("dst_x", job.X).Real("dst_y", job.Y).Real("dst_z", job.Z)
            .Real("dst_ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), job.X, job.Y, job.Z + 50.0f, true, 1000.0f))
            .Bool("prev_immune", job.PrevImmune).Bool("flying", bot->IsFlying()).Bool("in_water", bot->IsInWater()).Emit();
    }

    BotSteer::LegStats legs;
    bool const haveLegs = BotSteer::GetLegStats(bot->GetGUID(), legs);
    if (haveLegs)
    {
        legs.Legs -= std::min(legs.Legs, job.Base.Legs);
        job.LastLegs = legs.Legs;
        job.LastLegPathType = legs.LegPathType;
    }

    // The collision check, independent of the navmesh, about every 250 ms.
    if (int32(now - job.NextSampleMs) >= 0)
    {
        job.NextSampleMs = now + 250;
        Map* const map = bot->GetMap();
        float const cx = bot->GetPositionX(), cy = bot->GetPositionY(), cz = bot->GetPositionZ();
        ++job.Samples;
        float const ground = map->GetHeight(bot->GetPhaseShift(), cx, cy, cz + 50.0f, true, 100.0f);
        bool const inWater = bot->IsInWater();
        bool const swimming = bot->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
        if (ground > INVALID_HEIGHT && cz < ground - 1.0f && inWater)
        {
            // A bot in water is under the probe's first hit (the water surface's deck, a bridge over the lake) by
            // design: counted as `water`, no hit row.
            ++job.Water;
        }
        else if (ground > INVALID_HEIGHT && cz < ground - 1.0f)
        {
            // The probe from above also finds an overhang, a bridge or a ridge top over a bot that stands on a floor
            // of its own: the floor under the bot (probe from 2 yd above it) tells the two apart. A bot with a
            // floor within 1.5 yd of its z is under a ceiling (`overhang`, counted apart), one without is in the ground.
            float const floor = map->GetHeight(bot->GetPhaseShift(), cx, cy, cz + 2.0f, true, 100.0f);
            bool const onFloor = floor > INVALID_HEIGHT && std::fabs(floor - cz) <= 1.5f;
            if (onFloor)
                ++job.Overhang;
            else
            {
                ++job.BelowGround;
                if (job.LastLegPathType == 81)
                    ++job.BelowGround81;
            }
            BotEvent("Travel", "moveto", "hit").Bot(bot).Str("kind", onFloor ? "overhang" : "below_ground")
                .Real("x", cx).Real("y", cy).Real("z", cz).Real("ground_z", ground).Real("floor_z", floor > INVALID_HEIGHT ? floor : -1000.0f)
                .Real("prev_x", job.HasPrev ? job.PX : cx).Real("prev_y", job.HasPrev ? job.PY : cy).Real("prev_z", job.HasPrev ? job.PZ : cz)
                .UInt("leg", job.LastLegs).UInt("path_type", job.LastLegPathType)
                .Bool("flying", bot->IsFlying()).Bool("in_water", inWater).Bool("swimming", swimming).Emit();
        }
        if (job.HasPrev && (job.PX != cx || job.PY != cy || job.PZ != cz)
            && !map->isInLineOfSight(bot->GetPhaseShift(), job.PX, job.PY, job.PZ + 1.0f, cx, cy, cz + 1.0f,
                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            ++job.SolidHit;
            BotEvent("Travel", "moveto", "hit").Bot(bot).Str("kind", "solid_hit")
                .Real("x", cx).Real("y", cy).Real("z", cz).Real("ground_z", ground)
                .Real("prev_x", job.PX).Real("prev_y", job.PY).Real("prev_z", job.PZ)
                .UInt("leg", job.LastLegs).UInt("path_type", job.LastLegPathType)
                .Bool("flying", bot->IsFlying()).Bool("in_water", inWater).Bool("swimming", swimming).Emit();
        }
        job.HasPrev = true;
        job.PX = cx;
        job.PY = cy;
        job.PZ = cz;
    }

    char const* outcome = nullptr;
    if (!bot->IsAlive())
        outcome = "dead";
    else if (int32(now - job.StartMs) >= int32(job.TimeoutMs))
        outcome = "timeout";
    else if (job.BlockedTicks >= 20)
        outcome = "blocked";
    else
    {
        float const d2 = std::hypot(bot->GetPositionX() - job.X, bot->GetPositionY() - job.Y);
        if (job.Steer)
        {
            // The control: BotSteer::MoveTo directly, no mount and no TryFlyTo (the bot is already in the air).
            if (d2 <= 5.0f && BotTravelMgr::OnTargetFloor(bot, job.X, job.Y, job.Z))
                outcome = "arrived";
            else if (BotSteer::MoveTo(bot, job.X, job.Y, job.Z, "moveto"))
            {
                ++job.Walking;
                job.BlockedTicks = 0;
            }
            else
            {
                ++job.Holding;
                if (bot->movespline->Finalized())
                    ++job.BlockedTicks;
                else
                    job.BlockedTicks = 0;
            }
        }
        else
        {
        // The routed hop: mount first (TryStartMount), then MoveToArriving; walk = the branch with allowFly false.
        // The router's rule: one attempt per 10 s while unmounted and not casting. No move is issued while the
        // bot casts (the mount cast), so `legs` counts real legs, not re-issues the cast cancels.
        if (!bot->IsMounted() && !bot->HasUnitState(UNIT_STATE_CASTING) && (!job.Mounted || now - job.LastMountMs > 10000))
        {
            job.LastMountMs = now;
            std::string summary;
            bool const mounted = sBotTravelMgr->TryStartMount(bot, d2, summary);
            job.Mounted = true;
            BotEvent("Travel", "moveto", "mount").Bot(bot).Bool("mounted", mounted).Str("summary", summary).Emit();
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            ++job.CastTicks;
        else
        {
            bool const allowFly = !job.Walk && BotTravelMgr::CanFlyByTravel(bot);
            BotMoveOutcome const o = MoveToArriving(bot, state, job.X, job.Y, job.Z, 5.0f, allowFly, "moveto", nullptr,
                BotArriveMetric::Horizontal);
            switch (o)
            {
                case BotMoveOutcome::Arrived: outcome = "arrived"; break;
                case BotMoveOutcome::Flying: ++job.Flying; job.BlockedTicks = 0; break;
                case BotMoveOutcome::Walking: ++job.Walking; job.BlockedTicks = 0; break;
                case BotMoveOutcome::Holding:
                    ++job.Holding;
                    // Holding with the spline finished and nothing running is the blocked state.
                    if (bot->movespline->Finalized())
                        ++job.BlockedTicks;
                    else
                        job.BlockedTicks = 0;
                    break;
            }
        }
        }
    }

    if (!outcome)
    {
        store();
        return true;
    }

    if (job.ImmuneSet && !job.PrevImmune)
        bot->SetImmuneToNPC(false);
    BotEvent("Travel", "moveto", "result").Bot(bot).Str("outcome", outcome).Bool("walk", job.Walk).Bool("steer", job.Steer)
        .Real("dst_x", job.X).Real("dst_y", job.Y).Real("dst_z", job.Z)
        .Real("d2_left", std::hypot(bot->GetPositionX() - job.X, bot->GetPositionY() - job.Y))
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .UInt("legs", haveLegs ? legs.Legs : 0)
        .UInt("samples", job.Samples).UInt("below_ground", job.BelowGround).UInt("below_ground_81", job.BelowGround81)
        .UInt("water", job.Water).UInt("cast_ticks", job.CastTicks).UInt("overhang", job.Overhang).UInt("solid_hit", job.SolidHit)
        .UInt("fly_calls", job.Flying).UInt("walk_calls", job.Walking).UInt("hold_calls", job.Holding)
        .UInt("ms", now - job.StartMs).Bool("mounted", bot->IsMounted()).Bool("can_fly", bot->CanFly()).Bool("flying", bot->IsFlying()).Emit();
    std::lock_guard<std::mutex> lock(_moveToMutex);
    _moveTo.erase(bot->GetGUID());
    return true;
}

bool BotQuestMgr::ForceRest(Player* bot, uint32 seconds, std::string* refused)
{
    if (!bot || !bot->IsInWorld())
        return false;
    State& state = StateFor(bot->GetGUID());
    uint32 const now = getMSTime();
    state.ForcedRestLine = bot->GetHealthPct();
    state.ForcedRestUntilMs = now + std::max<uint32>(seconds, 1) * IN_MILLISECONDS;
    if (!state.ForcedRestUntilMs)
        state.ForcedRestUntilMs = 1;
    if (!RestInPlace(bot, state, uint8(std::clamp(state.ForcedRestLine, 1.0f, 100.0f)), false))
    {
        state.ForcedRestUntilMs = 0;
        if (refused)
            *refused = state.RestRefuseHarm;
        return false;
    }
    return true;
}

void BotQuestMgr::NoteConsumable(Player* bot, BotConsumables::Category category, uint32 /*spellId*/)
{
    State* const stp = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!stp)
        return;
    if (category == BotConsumables::Category::Food)
    {
        if (stp->RestActive)
            stp->RestUsedFood = true;
    }
    else if (category == BotConsumables::Category::Drink)
    {
        if (stp->RestActive)
            stp->RestUsedDrink = true;
    }
}

// A food / drink aura is one standing up ends (AuraInterruptFlags Standing); a regen aura that
// is not, such as Second Wind 202147 / 458245, is never a seat to stand up from.
bool BotQuestMgr::IsSitAura(AuraEffect const* eff)
{
    return eff && eff->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Standing);
}

// Any food aura (OBS_MOD_HEALTH) counts, whatever item, rule or table put it up - except
// Recuperate's heal, which food stacks with.
bool BotQuestMgr::IsEating(Player const* bot) const
{
    if (!bot)
        return false;
    uint32 const recuperate = BotConsumables::RecuperateHealSpell();
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_HEALTH))
        if (eff->GetId() != recuperate && IsSitAura(eff))
            return true;
    return false;
}

// Any mana drink aura (OBS_MOD_POWER, MiscValue POWER_MANA), including a combined food+drink item's.
bool BotQuestMgr::IsDrinking(Player const* bot) const
{
    if (!bot)
        return false;
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_POWER))
        if (eff->GetMiscValue() == POWER_MANA && IsSitAura(eff))
            return true;
    return false;
}

void BotQuestMgr::CheckRestEnd(Player* bot, State& state, uint32 now)
{
    // How the last Recuperate (aura 1231418) ended, tracked every tick.
    {
        bool const has = bot->IsAlive() && bot->HasAura(1231418);
        float const hp = bot->GetHealthPct();
        if (state.RecupSeen && !has)
        {
            state.RecupEnd = (bot->IsInCombat() || hp < state.RecupPrevHp - 0.01f) ? "hit"
                : (bot->GetExactDist2d(state.RecupPrevX, state.RecupPrevY) > 0.5f ? "moved" : "expired");
        }
        else if (has && !state.RecupSeen)
            state.RecupEnd = "up";
        state.RecupSeen = has;
        state.RecupPrevHp = hp;
        state.RecupPrevX = bot->GetPositionX();
        state.RecupPrevY = bot->GetPositionY();
    }
    if (!state.RestActive)
        return;
    if (bot->IsAlive() && bot->HasAura(1231418))
        state.RestRecuperate = true;
    bool const alive = bot->IsAlive();
    bool const stale = now - state.RestHeldMs >= 3 * ACTION_INTERVAL_MS;
    // A `rest ready` window closes the tick the bot is ready and has nothing left to sit out
    // (the channel / food / drink is gone - cancelled or ended), not three ticks later.
    bool const ready = alive && state.RestReady && !bot->IsInCombat() && sBotRotationMgr->IsReadyForCombat(bot);
    bool const readyNow = ready && !RestAuraUp(bot);
    if (alive && !stale && !readyNow && state.Step == state.RestStep)
        return;
    bool const combat = alive && bot->IsInCombat();
    char const* reason = !alive ? "died" : combat ? "combat"
        : state.Step != state.RestStep ? "step changed"
        : ready ? "ready"
        : state.RestReady ? "gate released"
        : (state.RestLastMana ? (bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f) : bot->GetHealthPct()) >= state.RestLine
            ? (state.RestLastMana ? "mana reached the line" : "health reached the line") : "gate released";
    bool const released = !strcmp(reason, "gate released");
    // `combat_by`: who opened the fight that ended the window (combat only).
    std::string opened = "-";
    if (combat)
    {
        if (bot->GetVictim())
            opened = "bot";
        else
        {
            opened = "unknown";
            for (Unit* attacker : bot->getAttackers())
                if (attacker)
                {
                    opened = Trinity::StringFormat("'{}' (entry {}, {} yd)", attacker->GetName(), attacker->GetEntry(), uint32(bot->GetDistance(attacker)));
                    break;
                }
        }
    }
    char const* auraEnd = (bot->IsAlive() && bot->HasAura(1231418)) ? "up" : state.RecupEnd ? state.RecupEnd : "none";
    // The mana of the window, which resource held it, and the consumables used inside it.
    bool const usedFood = state.RestUsedFood, usedDrink = state.RestUsedDrink;
    BotEvent("Combat", "rest", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).UInt("ms", now - state.RestStartMs)
        .Real("hp_from", state.RestStartPct).Real("hp_to", bot->GetHealthPct())
        .Real("mana_from", state.RestStartMana).Real("mana_to", bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f)
        .Real("line_pct", state.RestLine).Bool("recuperate", state.RestRecuperate)
        .Str("exit", released ? (state.RestExit ? state.RestExit : "-") : "-").Str("reason", reason).Str("aura_end", auraEnd)
        .Str("opened_by", state.RestOpenedBy).Str("combat_by", opened).Str("held_for", state.RestHeldHealth && state.RestHeldMana ? "both" : state.RestHeldMana ? "mana" : "health")
        .Bool("food", usedFood).Bool("drink", usedDrink).Emit();
    state.RestActive = false;
    state.RestMoveActive = false;   // a move to a safe point belongs to the window it served
    state.RestReleaseMs = released ? now : 0;
    state.RestReleaseStep = state.RestStep;
}

bool BotQuestMgr::IsRouteHeld(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && (*stp).AssistHoldMs;
}

bool BotQuestMgr::IsRetreating(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && (*stp).RetreatActive;
}

bool BotQuestMgr::HoldsRouteTarget(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return false;

    State const& state = (*stp);
    // A pack retreat is the route's own fight escape. The engage hold-off is only a walk to a
    // less crowded spawn (no target is held yet), so the assist may yield it.
    if (state.RetreatActive)
        return true;

    if (state.AttackTarget.IsEmpty())
        return false;

    Unit* const target = ObjectAccessor::GetUnit(*bot, state.AttackTarget);
    return target && target->IsAlive();
}

bool BotQuestMgr::RouteInTransit(Player* bot) const
{
    if (!bot)
        return false;
    if (bot->IsInFlight() || !bot->m_taxi.empty() || bot->GetTransport() || bot->IsBeingTeleported())
        return true;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return false;
    State const& state = (*stp);
    return state.Trip.Mode != 0 || state.RouteTravelActive;
}

BotQuestMgr::CrossMapTravel BotQuestMgr::TravelToMap(Player* bot, WorldLocation const& dest)
{
    State& state = StateFor(bot->GetGUID());

    if (bot->GetMapId() == dest.GetMapId())
    {
        if (!bot->m_taxi.empty() || bot->IsBeingTeleported())
            return CrossMapTravel::Travelling;
        // A routed trip runs to its last hop (its `arrived` line) before the map counts as reached.
        if (state.CrossMapActive && state.Trip.Mode == uint8(BotTravelMode::Routed) && UpdateTravelPlan(bot, state))
            return state.Halted ? CrossMapTravel::Failed : CrossMapTravel::Travelling;
        if (state.CrossMapActive)
        {
            if (state.Trip.Mode && state.Trip.ForRoute)
                ClearTravelPlan(state);
            state.CrossMapActive = false;
            BotEvent("Travel", "executor", "map_arrived").Bot(bot).Str("via", "cross_map").UInt("map", dest.GetMapId()).Emit();
        }
        return CrossMapTravel::Arrived;
    }

    // The step's way in is the guide's `|walk` chain before it (RewindToWalkInChain): walked from its first row.
    if (!state.Trip.Mode && state.Route && state.Step < state.Route->Steps.size()
        && RewindToWalkInChain(bot, state, state.Route->Steps[state.Step]))
    {
        state.CrossMapActive = false;
        return CrossMapTravel::Travelling;
    }

    state.CrossMapActive = true;
    if (bot->IsBeingTeleported())
        return CrossMapTravel::Travelling;

    // The router plans and the bot runs the trip (`bot_stopped` 'route' when it finds none).
    if (state.Trip.Mode)
    {
        if (UpdateTravelPlan(bot, state))
            return state.Halted ? CrossMapTravel::Failed : CrossMapTravel::Travelling;
        if (state.Halted)
        {
            state.CrossMapActive = false;
            return CrossMapTravel::Failed;
        }
    }
    BotRouterResult const r = sBotRouter->Reach(bot, dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    if (!r.Found || r.Hops.empty())
    {
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}) to map {} ({:.0f}, {:.0f}): the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY()));
        state.CrossMapActive = false;
        return CrossMapTravel::Failed;
    }
    {
        TravelHost host(*this, bot, state);
        sBotTravelMgr->StartTrip(bot, state.Trip, host, "map", dest, 0, std::string(), false, r, /*forRoute*/ true);
    }
    return CrossMapTravel::Travelling;
}

bool BotQuestMgr::HoldsRouteInInstance(Player* bot)
{
    if (!bot)
        return false;

    State* const stp = FindState(bot->GetGUID());
    State* const holding = (stp && (*stp).InstanceHoldMs) ? &(*stp) : nullptr;

    // A map that is not instanced at all - the open world, phased or not - is
    // never a hold; if one was running, the bot has left the instance and the
    // route picks up at the step the hold kept untouched.
    if (!bot->IsInWorld() || !bot->GetMap() || !bot->GetMap()->Instanceable())
    {
        if (holding && bot->IsInWorld())
        {
            uint32 const heldMs = getMSTime() - holding->InstanceHoldMs;
            holding->InstanceHoldMs = 0;
            holding->InstanceHoldLogMs = 0;
            ShiftStepClocks(*holding, heldMs);
            GuideEv("step", "hold", bot, *holding).Str("kind", "back_on_world_map").UInt("map", bot->GetMapId()).UInt("held_ms", heldMs)
                .Str("guide", holding->Route ? holding->Route->Key : std::string())
                .UInt("steps", holding->Route ? uint32(holding->Route->Steps.size()) : 0).Emit();
        }

        return false;
    }

    uint32 const now = getMSTime();
    State& state = StateFor(bot->GetGUID());
    EnsureStarted(bot, state, now);

    // A guide whose own map *is* this instance is this bot's content here (the
    // Demon Hunter starter runs in Vault of the Wardens, the follower guides in
    // Proving Grounds): only a route that belongs to another map is held.
    // And a route that walked into this instance itself leaves it the same way: an earlier row of the guide
    // targets this map (26320: 'Enter the Deadmines' and the Incense Burner's use on map 36), so its next row's trip
    // walks out through the instance's exit trigger. Held, the bot stood at the entrance until the stranded-bot sweep
    // sent it to its homebind.
    bool enteredOnRoute = false;
    if (state.Route)
    {
        constexpr uint32 ROUTE_ENTRY_LOOKBACK_ROWS = 40;
        uint32 const last = std::min<uint32>(state.Step, uint32(state.Route->Steps.size()));
        for (uint32 i = last; i-- > 0 && last - i <= ROUTE_ENTRY_LOOKBACK_ROWS && !enteredOnRoute;)
            enteredOnRoute = StepTargetMap(state.Route, i) == bot->GetMapId();
    }
    if (state.Route && (enteredOnRoute || state.Route->MapId == bot->GetMapId() || StepTargetMap(state.Route, state.Step) == bot->GetMapId()))
    {
        if (state.InstanceHoldMs)
        {
            uint32 const heldMs = now - state.InstanceHoldMs;
            state.InstanceHoldMs = 0;
            state.InstanceHoldLogMs = 0;
            ShiftStepClocks(state, heldMs);
            GuideEv("step", "hold", bot, state).Str("kind", "inside_own_instance").UInt("map", bot->GetMapId()).UInt("held_ms", heldMs).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
        }

        return false;
    }

    if (!state.InstanceHoldMs)
    {
        state.InstanceHoldMs = now ? now : 1;
        state.InstanceHoldLogMs = 0;

        // Freeze the movement the tick before the teleport left behind: the last
        // step's walk order was issued for the *world* map, and its spline
        // survives the teleport as a point generator the bot would keep walking.
        bot->StopMoving();
        bot->GetMotionMaster()->MoveIdle();
    }

    // The map's own instance flags decide; the finder's state is reported so that
    // an LFG teleport and an operator's `.bots teleport` are distinguishable in
    // the log - not so that it can hold a bot `LFGMgr` has no record of (a plain
    // teleport leaves the finder's state at 'none').
    uint8 const lfgState = uint8(sLFGMgr->GetState(bot->GetGUID()));

    if (!state.InstanceHoldLogMs)
    {
        state.InstanceHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "instance_hold").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }
    else if (now - state.InstanceHoldLogMs > INSTANCE_HOLD_LOG_INTERVAL_MS)
    {
        state.InstanceHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "instance_still_held").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }

    return true;
}

void BotQuestMgr::ShiftStepClocks(State& state, uint32 held)
{
    if (!held)
        return;

    auto const shift = [held](uint32& stamp)
    {
        if (stamp)
            stamp = (stamp + held) ? stamp + held : 1;
    };
    shift(state.BudgetStartedMs);
    shift(state.Trip.StartedMs);
    shift(state.RetreatStartMs);
    shift(state.LayerHoldMs);
    shift(state.LastObjectiveCreditMs);
    shift(state.BoundIdleSinceMs);
    shift(state.BoundTalkStallMs);
    shift(state.TalkUnusableSinceMs);
    shift(state.RewardRefusedFirstMs);
    shift(state.RewardRefusedLastMs);
    shift(state.NowayWaitMs);
    shift(state.EngageStallSinceMs);
    shift(state.GrindStartMs);
    shift(state.GrindNoMobMs);
    shift(state.EventInsideWaitMs);
    shift(state.EventResetWaitMs);
    shift(state.TransportWaitMs);
    shift(state.RideWaitMs);
    shift(state.QuestGossipStartMs);
    shift(state.LootLegStartMs);
    shift(state.ExitObjectChosenMs);
    shift(state.ItemUseApproachSinceMs);
    shift(state.QuestWalkAwaySinceMs);
}

void BotQuestMgr::ReleaseFinderHold(Player* bot, State& state, uint32 now, char const* why)
{
    if (!state.FinderHoldMs)
        return;

    uint32 const held = now - state.FinderHoldMs;
    state.FinderHoldMs = 0;
    state.FinderHoldLogMs = 0;
    ShiftStepClocks(state, held);
    state.LastRunMs = 0;
    GuideEv("step", "hold", bot, state).Str("kind", "finder_released").Str("why", why).UInt("map", bot->GetMapId()).UInt("held_ms", held)
        .Str("lfg_state", BotLfgMgr::LfgStateName(uint8(sLFGMgr->GetState(bot->GetGUID()))))
        .Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
}

bool BotQuestMgr::HoldsRouteForFinder(Player* bot, State& state, uint32 now)
{
    if (!sBotLfgMgr->IsFinderOwned(bot->GetGUID()))
    {
        ReleaseFinderHold(bot, state, now, "finder_released");
        return false;
    }

    uint8 const lfgState = uint8(sLFGMgr->GetState(bot->GetGUID()));
    if (!state.FinderHoldMs)
    {
        state.FinderHoldMs = now ? now : 1;
        state.FinderHoldLogMs = now;

        // The walk the last step issued would keep running while the finder holds the bot.
        bot->StopMoving();
        bot->GetMotionMaster()->MoveIdle();
        GuideEv("step", "hold", bot, state).Str("kind", "finder_hold").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
    }
    else if (now - state.FinderHoldLogMs > INSTANCE_HOLD_LOG_INTERVAL_MS)
    {
        state.FinderHoldLogMs = now;
        GuideEv("step", "hold", bot, state).Str("kind", "finder_still_held").UInt("map", bot->GetMapId())
            .Str("lfg_state", BotLfgMgr::LfgStateName(lfgState)).Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).UInt("held_ms", now - state.FinderHoldMs).Emit();
    }

    state.RestExit = "finder hold";
    return true;
}

void BotQuestMgr::UpdateBot(Player* bot, uint32 /*diff*/, uint32* nextActionMs)
{
    // `acted` (counted below) is the calls that pass the ACTION_INTERVAL_MS throttle.
    BotPerf::Scope const perfScope(BotPerf::Id::QuestUpdateBot);
    BotPerf::Scope perfHead(BotPerf::Id::QuestPreThrottle);

    if (!bot || !bot->IsInWorld())
        return;

    if (!sBotConfig->Questing.Enabled)
        return;

    uint32 const now = getMSTime();
    QuestTick tick{ bot, StateFor(bot->GetGUID()), now, nextActionMs };

    // The tick's stages, in order. A stage that returns true ends the tick. The timer is the BotPerf scope
    // the stage runs under besides QuestUpdateBot: QuestPreThrottle until the action throttle, QuestStepExec from
    // the step's entry diagnostic to the end (the step action adds its QuestAct* timer inside TickStepAction).
    struct TickStage
    {
        char const* Name;
        BotPerf::Id Timer;
        bool (BotQuestMgr::*Run)(QuestTick&);
    };
    static constexpr TickStage TICK_STAGES[] =
    {
        { "TeleportAndTrace", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTeleportAndTrace },
        { "ForcedRest", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickForcedRest },
        { "HaltedOrStopped", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickHaltedOrStopped },
        { "TripClockAndAlive", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTripClockAndAlive },
        { "MovieOrFlight", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickMovieOrFlight },
        { "AssistHold", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickAssistHold },
        { "PoolWaitHold", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickPoolWaitHold },
        { "StartOrPark", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickStartOrPark },
        { "TrackProgress", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickTrackProgress },
        { "Throttle", BotPerf::Id::QuestPreThrottle, &BotQuestMgr::TickThrottle },
        { "ObserveObjectives", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickObserveObjectives },
        { "InstanceHolds", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickInstanceHolds },
        { "RouteBand", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteBand },
        { "PassDoneRows", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickPassDoneRows },
        { "MechanicSkipReturn", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickMechanicSkipReturn },
        { "StepJumps", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickStepJumps },
        { "TransportTakeOff", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickTransportTakeOff },
        { "PassOffMapRows", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickPassOffMapRows },
        { "RouteTravel", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteTravel },
        { "SkipSatisfied", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickSkipSatisfied },
        { "OpenStep", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickOpenStep },
        { "RouteEnd", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickRouteEnd },
        { "BindStep", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickBindStep },
        { "ObjectiveWatch", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickObjectiveWatch },
        { "DeathGiveUps", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickDeathGiveUps },
        { "InteractWatchdog", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickInteractWatchdog },
        { "Hazards", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickHazards },
        { "ChannelHolds", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickChannelHolds },
        { "SelfBuffKeepUp", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickSelfBuffKeepUp },
        { "FightLayer", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickFightLayer },
        { "TaxiHold", BotPerf::Id::QuestUpdateBot, &BotQuestMgr::TickTaxiHold },
        { "EnterStep", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickEnterStep },
        { "VehicleLegs", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickVehicleLegs },
        { "StepConditions", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepConditions },
        { "InstanceContent", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickInstanceContent },
        { "StepTravel", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepTravel },
        { "StepGates", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepGates },
        { "InteractPhase", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickInteractPhase },
        { "NarrowTarget", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickNarrowTarget },
        { "StepAction", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickStepAction },
        { "TravelClock", BotPerf::Id::QuestStepExec, &BotQuestMgr::TickTravelClock },
    };

    std::optional<BotPerf::Scope> perfStep;
    for (TickStage const& stage : TICK_STAGES)
    {
        if (stage.Timer != BotPerf::Id::QuestPreThrottle)
            perfHead.Stop();
        if (stage.Timer == BotPerf::Id::QuestStepExec && !perfStep)
            perfStep.emplace(BotPerf::Id::QuestStepExec);
        if ((this->*stage.Run)(tick))
            return;
    }
}

// A step on another map whose Zygor `|only if` excludes this bot (the other faction's capital leg after a
// faction split) is skipped here, as the step itself would skip it, before it can start a trip to that map.
void BotQuestMgr::SkipOffMapOnlyFalse(Player* bot, State& state)
{
    if (state.RouteTravelActive || bot->IsBeingTeleported())
        return;
    for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size(); ++guard)
    {
        BotGuideStep const& step = state.Route->Steps[state.Step];
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        if (stepMap == BotGuideRoute::MAP_UNKNOWN || stepMap == bot->GetMapId() || !step.HasOnly
            || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr))
            break;
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "cond_only_false").UInt("step_map", stepMap).Emit();
        Advance(bot, state);
    }
}

// A teleport off a routed trip is dropped; the set-down gate trace; the rest window's end.
bool BotQuestMgr::TickTeleportAndTrace(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A teleport only concerns an open routed trip (BotTravelMgr::UpdateTrip reads it): off a trip it is dropped, so a teleport
    // before a trip opens never ends the next one.
    if (state.Trip.Mode != uint8(BotTravelMode::Routed))
        TakeTeleport(bot->GetGUID());
    // Gate trace: once a second for 45 s after a carried ride's set-down, the gates this update runs through.
    if (state.SetDownWatchUntilMs && int32(state.SetDownWatchUntilMs - now) > 0 && now - state.SetDownWatchLastMs >= 1000)
    {
        state.SetDownWatchLastMs = now;
        GuideEv("step", "watch", bot, state).Str("kind", "set_down").Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
            .Real("z", bot->GetPositionZ()).Bool("halted", state.Halted).Bool("stopped", IsStepStopped(bot->GetGUID()))
            .Bool("forced_rest", state.ForcedRestUntilMs != 0).Bool("alive", bot->IsAlive()).Bool("movie", bot->GetMovie() != 0)
            .Bool("assist_hold", state.AssistHoldMs != 0).Bool("finished", state.Finished).UInt("travel_plan", uint32(state.Trip.Mode))
            .Bool("hist_open", state.Hist.Open).UInt("since_last_run_ms", state.LastRunMs ? now - state.LastRunMs : 0u)
            .UInt("in_vehicle", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0u).Bool("carried_seat", !state.CarriedRideSeat.IsEmpty())
            .Bool("casting", bot->HasUnitState(UNIT_STATE_CASTING)).Bool("combat", bot->IsInCombat()).Bool("spline_final", bot->movespline->Finalized())
            .UInt("mm_type", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType())).Emit();
    }
    CheckRestEnd(bot, state, now);
    return false;
}

// A GM-forced rest holds the bot in place.
bool BotQuestMgr::TickForcedRest(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A GM-forced rest (`.bots rest`) holds the bot in place until its deadline; combat or
    // death drops it, and the window then goes stale and closes through CheckRestEnd above.
    if (state.ForcedRestUntilMs)
    {
        if (state.Halted || !bot->IsAlive() || bot->IsInCombat() || int32(state.ForcedRestUntilMs - now) <= 0)
            state.ForcedRestUntilMs = 0;
        else if (RestInPlace(bot, state, uint8(std::clamp(state.ForcedRestLine, 1.0f, 100.0f)), false))
            return true;
        else
            state.ForcedRestUntilMs = 0;    // refused (a harmful spot, no safe point) - the bot carries on
    }
    return false;
}

// A queued logout or a stopped step.
bool BotQuestMgr::TickHaltedOrStopped(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A failed step queued this bot's logout (relog retry or stop) - nothing runs
    // until it lands. A stopped bot a GM logged in by name (`.bots login`) keeps its session:
    // the drain skips its logout (Pool.hold.kept), so it stays online, halted and the stop kept.
    if (state.Halted)
        return true;
    if (IsStepStopped(bot->GetGUID()))
    {
        state.RestExit = "stopped";
        return true;
    }
    return false;
}

// A routed trip owns the step's clock; a dead bot ends the tick.
bool BotQuestMgr::TickTripClockAndAlive(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A routed trip owns the step's clock (its own hold bounds a stuck hop): a fight, a meal or a vendor
    // visit on the way must not spend the step's 30 s interaction budget.
    if (state.Trip.Mode == uint8(BotTravelMode::Routed))
        RefreshStepBudget(state, now);

    if (!bot->IsAlive())
        return true;
    return false;
}

// A movie or a spell-driven flight holds the route.
bool BotQuestMgr::TickMovieOrFlight(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A movie the core started is playing on the client, which neither moves nor routes until it reports the movie
    // complete (BotMgr::CompleteBotMovie); the movie's own completion script may move the bot (38729's teleport).
    if (bot->GetMovie())
    {
        RefreshStepBudget(state, now);
        state.RestExit = "movie";
        return true;
    }

    // A spell- or script-driven flight (a MoveJump from a spring or a jump-charge, a knockback's arc: an
    // EFFECT_MOTION_TYPE generator at MOTION_PRIORITY_HIGHEST) is a spline a client flies to its end without input.
    // A step that moves, mounts or stops the bot now ends the flight where it stands (StopMoving finalizes the
    // spline), so the route waits for the landing. A generator added this tick has not launched its spline yet
    // (its initialization runs at the next motion update), so the generator, not the spline, is the test.
    if (MovementGenerator const* const top = bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
        top && top->Priority == MOTION_PRIORITY_HIGHEST && top->GetMovementGeneratorType() == EFFECT_MOTION_TYPE
        && !top->HasFlag(MOVEMENTGENERATOR_FLAG_FINALIZED))
    {
        RefreshStepBudget(state, now);
        state.RestExit = "jumping";
        return true;
    }
    return false;
}

// The party assist holds the route.
bool BotQuestMgr::TickAssistHold(QuestTick& tick)
{
    State& state = tick.BotState;
    // the party assist holds the route - no move, no skip, no cursor write.
    if (state.AssistHoldMs)
    {
        state.RestExit = "assist hold";
        return true;
    }
    return false;
}

// A Dungeon Finder wait's fill holds the route.
bool BotQuestMgr::TickPoolWaitHold(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A pool bot a Dungeon Finder wait's fill holds keeps its route frozen - no step, no skip, no
    // cursor write - so a failing step cannot queue the logout that would lose the wait its seat.
    if (sBotPoolMgr->IsBotHeld(bot->GetGUID()))
    {
        if (!state.WaitHoldMs)
        {
            state.WaitHoldMs = now ? now : 1;
            bot->StopMoving();
            bot->GetMotionMaster()->MoveIdle();
            GuideEv("step", "hold", bot, state).Str("kind", "serving_wait").Str("guide", state.Route ? state.Route->Key : std::string()).Emit();
        }
        RefreshStepBudget(state, now);
        state.RestExit = "serving wait";
        return true;
    }
    if (state.WaitHoldMs)
    {
        uint32 const held = now - state.WaitHoldMs;
        state.WaitHoldMs = 0;
        GuideEv("step", "hold", bot, state).Str("kind", "wait_released").Str("guide", state.Route ? state.Route->Key : std::string())
            .UInt("held_ms", held).Emit();
    }
    return false;
}

// The fast-forward start, the route start, the park exit.
bool BotQuestMgr::TickStartOrPark(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    if (TryStartFastForward(bot, state, now))
        return true;

    EnsureStarted(bot, state, now);

    if (state.Finished && TryStartParkExit(bot, state))
        return true;

    if (state.Finished || !state.Route)
    {
        ForgetProgress(bot->GetGUID());     // a parked bot is not "stuck"
        return true;
    }
    return false;
}

// Progress tracking, a scripted event's end, the route-history row.
bool BotQuestMgr::TickTrackProgress(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    TrackProgress(bot, state, now);

    // A held scripted event's end signal, before anything below can leave the step.
    NoteScriptedEventEnd(bot, state);

    // The open route-history row (re-opened after a goal change / first tick).
    if (!state.Hist.Open)
        StampRouteEntry(bot, state);
    else
        TouchRouteHist(bot, state, now);
    return false;
}

// The action throttle.
bool BotQuestMgr::TickThrottle(QuestTick& tick)
{
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    uint32* const nextActionMs = tick.NextActionMs;
    if (state.LastRunMs && now - state.LastRunMs < ACTION_INTERVAL_MS)
    {
        if (nextActionMs)
            *nextActionMs = (state.LastRunMs + ACTION_INTERVAL_MS) | 1u;
        return true;
    }
    state.LastRunMs = now;
    if (nextActionMs)
        *nextActionMs = (now + ACTION_INTERVAL_MS) | 1u;
    return false;
}

// The quest objectives observed once per action tick.
bool BotQuestMgr::TickObserveObjectives(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotPerf::CountActed(BotPerf::Id::QuestUpdateBot);
    ObserveQuestObjectives(bot, state);
    return false;
}

// The instance hold and the finder hold freeze the route.
bool BotQuestMgr::TickInstanceHolds(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // Inside an instance that is not this guide's map the route is frozen (see
    // `HoldsRouteInInstance`): the steps' guide points are world coordinates
    // that cannot be reached from here, so executing them walks the bot into
    // the instance wall while the watchdogs give the quests up, skip their
    // successors and push the persisted cursor past steps that were never
    // executed. The same call logs the hold's beginning and end.
    if (HoldsRouteInInstance(bot))
    {
        // The finder hold ends where the instance hold takes over, so no span is shifted twice.
        ReleaseFinderHold(bot, state, now, "instance_hold");
        // Deaths here are the instance's (a party bot pulled into a dungeon dies
        // to the dungeon's mobs), not this step's: the route is frozen and the
        // step below will be executed somewhere else, so its death count starts
        // clean when the hold ends.
        state.DeathCount = 0;
        state.OutmatchedDeaths = 0;
        return true;
    }

    // The Dungeon Finder owns the bot on a map the instance hold does not cover (queued on the world map, a
    // proposal, a pending seat): the step waits, and its clocks do not run.
    if (HoldsRouteForFinder(bot, state, now))
    {
        state.DeathCount = 0;
        state.OutmatchedDeaths = 0;
        return true;
    }
    return false;
}

// A route left by level, the cursor save, the quest log sweep.
bool BotQuestMgr::TickRouteBand(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A level gained (or set) mid-session can leave the route's band: the bot moves to the next band's guide now,
    // not at its next login.
    if (LeaveRouteOutOfBand(bot, state, now))
        return true;

    // Persist the cursor the previous ticks left behind (throttled; the guide
    // advances far faster than this on the pre-filter's bulk skips).
    MaybeSaveRouteCursor(bot, state, now);

    // The quest log holds what the *current* route can use. Giving slots back only by `FreeQuestLogSlot`
    // (while an accept is already being refused, one slot per accept) would leave the log full of quests no
    // step of the current guide names, the leftovers of every guide the bot has left. Sweep them on the
    // bot's own clock instead, so the log keeps the slots free and an accept does not have to pay for its own.
    if (!state.LastLogSweepMs || now - state.LastLogSweepMs >= LOG_SWEEP_INTERVAL_MS)
    {
        state.LastLogSweepMs = now;
        SweepUnwantedLogQuests(bot, state);
    }
    return false;
}

// Rows a teleport credited and rows the compiler proved dead are passed.
bool BotQuestMgr::TickPassDoneRows(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A route whose content is on another map: travel there first (a portal or a
    // boat) and only then execute its steps. The trip owns the bot until it lands,
    // so nothing below runs while it is active.
    // No step ever runs on a map other than the route's: a bot moved off
    // the route's map (a teleport, a death, a finished continent) takes the same
    // trip / abandon path a freshly selected off-map route does.
    // A step-point gameobject use whose spell teleported the bot off the route's
    // map (the allied DK Death Gate): the use is done once its credit
    // landed, so the step ends before the off-map check below can abandon it.
    if (state.GoUseBefore >= 0 && state.Route && state.Step < state.Route->Steps.size())
        if (uint32 const q = state.Route->Steps[state.Step].QuestId)
            if (bot->GetQuestStatus(q) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, q) > state.GoUseBefore)
            {
                InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, q, "credited").UInt("gameobject", state.GoUseEntry).Emit();
                Advance(bot, state);
            }

    // The same for an objective step whose credit came with a teleport off its map: the
    // Mechagon teleporter (area trigger 6) casts 312593 to Stormwind and credits
    // quest 58146 on entry. The step is done, so it must not send the bot back to map 2268.
    // A run of such rows is passed in one tick: the trip to the next one's map must not be planned in between.
    for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported(); ++guard)
    {
        BotGuideStep const& step = state.Route->Steps[state.Step];
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        if (!(step.QuestId && step.Action == BotGuideAction::Objective && stepMap != BotGuideRoute::MAP_UNKNOWN
            && !OnStepMap(bot, stepMap) && IsStepSatisfied(bot, step, step.QuestId)))
            break;
        state.EvDoneWhy = "left_map_with_it";
        Advance(bot, state);
    }

    // A step the offline compiler proved dead (`bot_guide_step_defect`: its quest, its starter or its
    // ender cannot exist in this world data) is passed before any travel, search or interaction. No ledger row and
    // no FailStep: the defect is the data's, not this run's. A bound row stays with its group's own loop.
    if (!bot->IsBeingTeleported())
    {
        for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size(); ++guard)
        {
            BotGuideStep const& step = state.Route->Steps[state.Step];
            bool viaGiver = false;
            BotGuideStepDefect const* defect = DeadStepDefect(*state.Route, state.Step, viaGiver);
            if (!defect)
                break;
            BotEvent ev("Guide", "step", "skipped");
            ev.Bot(bot).Str("guide", state.Route->Key).UInt("step", state.Step).UInt("zygor_step", step.Order)
                .Str("action", ActionName(step.Action)).UInt("quest", viaGiver ? defect->QuestId : step.QuestId).Str("kind", defect->Kind)
                .Str("detail", defect->Detail).Bool("via_giver", viaGiver);
            if (viaGiver)
                ev.UInt("giver", step.NpcId);
            ev.Emit();
            Advance(bot, state);
        }
    }
    return false;
}

// The mechanic skip's carry back.
bool BotQuestMgr::TickMechanicSkipReturn(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A bot the mechanic skip set down at a quest's ender is carried back once the quest is turned in.
    if (!bot->IsBeingTeleported() && MechanicSkipReturn(bot, state))
        return true;
    return false;
}

// The step's `|next` jumps and the off-map `|only if` skip.
bool BotQuestMgr::TickStepJumps(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // The step's Zygor `|next` jumps, before any trip to the step's map: a jump that fires on entry
    // (the Chromie Time era dispatch) moves the cursor before the bot travels to a step it leaves at once.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        ApplyStepJumps(bot, state);

    SkipOffMapOnlyFalse(bot, state);
    return false;
}

// A take-off from a transport before off-map travel.
bool BotQuestMgr::TickTransportTakeOff(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // A bot aboard a transport the boarding driver owns whose step lies on another map takes off before the
    // route-map travel below plans from the moving deck (the same take-off the step driver runs, DriveTransportBoard's
    // pre-route call); a take-off spline in flight holds the tick until it ends.
    if (state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported() && (bot->GetTransport() || state.Board.LeftMs))
    {
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        bool const offMap = bot->GetTransport() && stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap);
        if ((offMap || state.Board.LeftMs) && DriveTransportBoard(bot, state, state.Route->Steps[state.Step], /*leaveOnly*/ true))
            return true;
    }
    return false;
}

// Off-map rows already rewarded or given up are passed; the route-map trip is armed.
bool BotQuestMgr::TickPassOffMapRows(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // An off-map row whose quest the bot has already been rewarded for (the intro skip's Dalaran rows on map
    // 2731) is passed by the satisfied-step seek before a trip to its map is armed: the router cannot reach that map, and
    // the seek below runs only after the trip's first leg has already stopped the bot.
    if (!state.RouteTravelActive && state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported())
        if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
            stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap) && RowWorkQuest(state.Route, state.Step)
            && bot->IsQuestRewarded(RowWorkQuest(state.Route, state.Step)))
            if (uint32 const skipped = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP))
            {
                BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
                    .UInt("n", skipped).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("before", "route_travel").Emit();
                SkipOffMapOnlyFalse(bot, state);
            }

    // A trip is never armed for a row the route will not work: a quest given up this pass, or a dungeon or raid
    // quest whose row lies in an instance the bot is not running.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        if (uint32 const passed = SkipInstanceContentRows(bot, state))
        {
            BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
                .UInt("n", passed).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("before", "route_travel_given_up").Emit();
            SkipOffMapOnlyFalse(bot, state);
        }

    if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        !state.RouteTravelActive && state.Route && stepMap != BotGuideRoute::MAP_UNKNOWN
        && !OnStepMap(bot, stepMap) && !bot->IsBeingTeleported())
    {
        state.RouteTravelActive = true;
        state.RouteTravelLogMs = 0;
    }
    return false;
}

// The route-map trip and its target layer.
bool BotQuestMgr::TickRouteTravel(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // A route-travel leg is travelling - the target layer answers what catches the bot.
    if (state.RouteTravelActive && RunTargetLayer(bot, state, nullptr))
    {
        state.RestExit = "target layer";
        return true;
    }

    if (state.RouteTravelActive && UpdateRouteTravel(bot, state, now))
    {
        state.RestExit = "travel";
        return true;
    }
    return false;
}

// Pet-action credits, the self-buff outcome, the satisfied-step seek.
bool BotQuestMgr::TickSkipSatisfied(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // Seek the cursor past the parts of the route this bot has already done. Every
    // restart re-selects the route from its first step, so without this the bot
    // walks hundreds of yards to each finished step - or to a quest it is not
    // even on - just to find out on arrival that there is nothing to do there.
    // The credits the pet actions of a possessed unit earned, one line per objective (also the last one,
    // which completes the quest and lets the skip pass below move the cursor on).
    TrackPetActionCredits(bot, state);

    // A self-buff use's outcome (its aura on the bot, or not) before the skip pass reads the aura.
    NoteSelfBuffAura(bot, state);

    if (uint32 skipped = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP))
    {
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
            .UInt("n", skipped).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Emit();
        // The seek can land on the other faction's off-map row (the Midnight intro's Orgrimmar
        // Liadrin talk after an Alliance bot's 88719 accept); the map check below would start the trip to it
        // before the step's own `|only if` is read, and the skip above is not run again while that trip is active.
        SkipOffMapOnlyFalse(bot, state);
        // The other faction's rows can end on a row this bot has already done (the Horde `accept 78713`
        // after the Alliance 81930 rows, for a bot on the Isle of Dorn): the seek runs again before the map check arms
        // a trip to it.
        for (uint32 round = 0; round < 8; ++round)
        {
            uint32 const more = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP);
            if (!more)
                break;
            BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
                .UInt("n", more).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Str("after", "only_false").Emit();
            SkipOffMapOnlyFalse(bot, state);
        }
    }
    return false;
}

// The step-open event once per step change.
bool BotQuestMgr::TickOpenStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    // The step the bot works on now, written once each time it changes (advance, skip, rewind, stage, resume).
    if (state.Route && state.Step < state.Route->Steps.size() && (state.EvRoute != state.Route || state.EvStep != state.Step))
    {
        BotGuideStep const& cur = state.Route->Steps[state.Step];
        // A flight leg launched for the step the bot left is not flown on to a target the new step does not want
        // (TryFlyTo keeps a launched leg against every other target until it lands). It is kept when the new step's point
        // lies within STEP_LEG_KEEP_YD of the leg's target, or of the previous step's point (the same destination - a
        // routed trip's fly hop goes to a point on the way, 100-3000 yd short of the step's point); a step without a point
        // ends it. A direct leg's target lies within 13 yd of its step's point (the NPC's live position, a kill spawn),
        // the next row of one step_order shares its point.
        {
            constexpr float STEP_LEG_KEEP_YD = 40.0f;
            float lx = 0.0f, ly = 0.0f;
            if (sBotTravelMgr->LaunchedFlightTarget(bot, lx, ly))
            {
                auto within = [&](BotGuideStep const& s, float x, float y)
                {
                    return s.HasWorldCoordinate && std::hypot(s.WorldX - x, s.WorldY - y) <= STEP_LEG_KEEP_YD;
                };
                BotGuideStep const* prev = state.EvRoute == state.Route && state.EvStep < state.Route->Steps.size()
                    ? &state.Route->Steps[state.EvStep] : nullptr;
                bool const keep = within(cur, lx, ly) || (prev && prev->HasWorldCoordinate && within(cur, prev->WorldX, prev->WorldY));
                if (!keep)
                    sBotTravelMgr->CancelFlightLeg(bot, state.EvWhy ? state.EvWhy : "step_change");
            }
        }
        // A step change no named close covered ends the previous attempt as interrupted.
        CloseAttemptEvent(state, "interrupted", state.EvWhy ? state.EvWhy : "superseded");
        state.EvWhy = nullptr;
        // The island recovery is once per visit of a step; a step entered again (a rewind, a stage) has it again.
        state.IslandRecoverStep = UINT32_MAX;
        state.KillSpawnWaitStep = UINT32_MAX;
        state.UnreachableSkipStep = UINT32_MAX;
        state.UnreachableSkipped.clear();
        state.ObjectiveReachCache.clear();
        state.ReboardStep = UINT32_MAX;
        state.ReboardClicks = 0;
        state.ReboardClickMs = 0;
        {
            int64 const at = ActEdgeBegin(state);
            ActSnap(state.Act, state.Act.Attempt);
            state.EvAttemptId = sBotEventLog->OpenAttempt(at, { bot->GetGUID().GetCounter(), state.Route->Key, state.Step, cur.Order,
                ActionName(cur.Action), cur.QuestId }, TakeOpenHint(bot->GetGUID().GetCounter()), cur.NpcId, cur.GameObjectId, cur.ItemId);
            state.Act.Attempt.Open = state.EvAttemptId != 0;
            ActEdgeEnd(state, at);
        }
        BotEvent ev("Guide", "step", "open");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route->Key).UInt("step", state.Step).UInt("zygor_step", cur.Order)
            .Str("action", ActionName(cur.Action)).UInt("quest_id", cur.QuestId).Int("objective", cur.ObjectiveIndex)
            .UInt("npc_id", cur.NpcId).Str("npc_name", cur.NpcName).UInt("gameobject_id", cur.GameObjectId).UInt("item_id", cur.ItemId)
            .Int("from_step", state.EvRoute == state.Route && state.EvStep != UINT32_MAX ? int64(state.EvStep) : -1);
        if (cur.HasMapId)
            ev.UInt("step_map", cur.MapId);
        if (cur.HasWorldCoordinate)
            ev.Real("step_x", cur.WorldX).Real("step_y", cur.WorldY);
        state.EvDoneWhy = nullptr;
        state.GotoFloorCache = State::GotoFloor{};   // DoGoto's walk floor is the open step's
        // What a kill step can see the moment it opens - the bot's phase list and the alive objectives
        // its own (phase-scoped) grid search finds within 45 yd - so a step that walks off to its guide point
        // tells "not in the bot's phases" (an empty or short list) from "none alive in reach" (count 0).
        if (cur.Action == BotGuideAction::Kill || cur.Action == BotGuideAction::Mob)
        {
            constexpr float KILL_OPEN_REACH = 45.0f;
            std::string alivePerEntry = "[";
            for (uint32 entry : cur.NpcEntries())
            {
                std::list<Creature*> near;
                bot->GetCreatureListWithEntryInGrid(near, entry, KILL_OPEN_REACH);
                uint32 alive = 0;
                for (Creature* creature : near)
                    if (creature->IsAlive())
                        ++alive;
                if (alivePerEntry.size() > 1)
                    alivePerEntry += ',';
                alivePerEntry += Trinity::StringFormat("{{\"entry\":{},\"alive\":{}}}", entry, alive);
            }
            alivePerEntry += ']';
            ev.Json("alive_within_reach", alivePerEntry).UInt("reach_yd", uint32(KILL_OPEN_REACH))
                .Str("phases", PhasingHandler::FormatPhases(bot->GetPhaseShift()));
        }
        ev.Emit();
        state.EvRoute = state.Route;
        state.EvStep = state.Step;
        state.EvStepOpenMs = now;
    }
    return false;
}

// The route's end: rewind, the next guide, reselect or park.
bool BotQuestMgr::TickRouteEnd(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    if (state.Step >= state.Route->Steps.size())
    {
        CloseAttemptEvent(state, "interrupted", "route_end");
        // The route ended but a quest it started may still be open (its
        // turn-in timed out earlier, or an objective was unsupported). Rewind
        // to the earliest unresolved quest instead of giving up on it.
        // A step's `|next "<guide>"` jump moved the cursor here; the guide it names is the successor
        // (Zygor leaves the guide at once, so no rewind to the guide's other open quests).
        std::string const jumpGuide = std::move(state.JumpGuide);
        state.JumpGuide.clear();
        if (jumpGuide.empty() && RewindToUnfinishedQuest(bot, state))
            return true;

        // The guide ran to its end. Follow Zygor's `next` chain to the next
        // guide instead of idling, then keep questing.
        if (state.RouteTransitions < MAX_ROUTE_TRANSITIONS)
        {
            std::vector<std::string> const deadly = DeadlyRoutes(state, bot->GetLevel());
            BotGuideRoute const* next = sBotGuideMgr->GetNextRoute(bot, state.Route->Key, &deadly,
                jumpGuide.empty() ? nullptr : &jumpGuide);
            auto const refusedKey = [&](BotGuideRoute const* r)
            {
                return r && std::find(state.RefusedRoutes.begin(), state.RefusedRoutes.end(), r->Key) != state.RefusedRoutes.end();
            };
            if (refusedKey(next))
                next = nullptr;   // the chain must not walk back into a guide travel refused

            // Cross-map: the chain may name a guide on another continent (Swamp of
            // Sorrows -> Winterspring, Blasted Lands -> Hellfire Peninsula). A
            // portal or a boat can carry the bot there, and then the guide is
            // playable - so that guide is what the chain means, and the trip is
            // part of the transition. Only when no mode crosses is `GetNextRoute`'s
            // on-map successor used, as before. Both judge the guide by its start
            // map (its first located step), so a guide that opens on the bot's map
            // is walked from there, not travelled to.
            // The Chromie Time choice GetNextRoute made comes before the chain's successor, wherever that starts; with
            // `Bot.ChromieTime.Expansion` off the chain's Chromie Time successor is not taken either.
            bool const chromieChoice = next && next->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY;
            if (BotGuideRoute const* offMap = chromieChoice ? nullptr : jumpGuide.empty()
                    ? sBotGuideMgr->GetNextRouteRaw(state.Route->Key, sBotGuideMgr->FactionOf(bot))
                    : sBotGuideMgr->GetJumpRouteRaw(jumpGuide, sBotGuideMgr->FactionOf(bot)))
            {
                if (!refusedKey(offMap) && !(offMap->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY && !sBotMgr->GetChromieTimePolicyExpansion())
                    && offMap->Source == sBotGuideMgr->BotGuideSource(bot)
                    && offMap->StartMapId != BotGuideRoute::MAP_UNKNOWN && offMap->StartMapId != bot->GetMapId()
                    && RouterReachesRouteMap(bot, offMap, 0, offMap->StartMapId)
                    && std::find(deadly.begin(), deadly.end(), offMap->Key) == deadly.end()
                    && !BotGuideMgr::OpeningPrerequisiteBlock(bot, *offMap)
                    && sBotGuideMgr->GuideValidOrLog(bot, offMap->Key)
                    // A mostly-dead successor GetNextRoute replaced with a non-dead guide stays replaced.
                    && !(sBotGuideMgr->IsGuideDead(offMap->Key) && next && !sBotGuideMgr->IsGuideDead(next->Key)))
                    next = offMap;
            }

            if (next)
            {
                ++state.RouteTransitions;
                std::string const nextKey = next->Key;
                uint32 const nextSteps = uint32(next->Steps.size());
                uint32 const nextMap = next->StartMapId;
                TouchRouteHist(bot, state, now);
                WriteRouteExit(bot->GetGUID(), state, "next_chain", nextKey);
                EnterRoute(bot, state, next);
                // A guide entered through the chain or a step jump is the guide's own successor, even a
                // side guide (Chromie Time -> the Dragonflight intro): the cursor says so, and a relog keeps it.
                state.RouteChained = true;
                SaveRouteCursor(bot, state);
                GuideEv("selection", "selected", bot, state).Str("guide", nextKey).UInt("steps", nextSteps).Str("via", "next_guide")
                    .Bool("travelling", state.RouteTravelActive).UInt("next_map", nextMap)
                    .Str("jump", jumpGuide.empty() ? "" : (jumpGuide == nextKey ? "taken" : "not_taken")).Str("jump_guide", jumpGuide).Emit();
                return true;
            }
        }

        // No successor: re-select a level-appropriate guide other than the ones
        // already finished, bounded by the same transition cap.
        if (state.RouteTransitions < MAX_ROUTE_TRANSITIONS)
        {
            if (std::find(state.FinishedRoutes.begin(), state.FinishedRoutes.end(), state.Route->Key) == state.FinishedRoutes.end())
                state.FinishedRoutes.push_back(state.Route->Key);

            std::vector<std::string> excludedNext = state.FinishedRoutes;
            excludedNext.insert(excludedNext.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
            if (BotGuideRoute const* replacement = SelectRouteFor(bot, state, excludedNext))
            {
                ++state.RouteTransitions;
                std::string const leftKey = state.Route->Key;
                std::string const newKey = replacement->Key;
                uint32 const newSteps = uint32(replacement->Steps.size());
                TouchRouteHist(bot, state, now);
                WriteRouteExit(bot->GetGUID(), state, "reselect", newKey);
                EnterRoute(bot, state, replacement);
                GuideEv("selection", "selected", bot, state).Str("guide", newKey).UInt("steps", newSteps).Str("via", "reselect_no_successor")
                    .Str("left", leftKey).Bool("travelling", state.RouteTravelActive).Emit();
                return true;
            }

            GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "parking").Str("why", "no_successor_none_fits")
                .UInt("level", bot->GetLevel()).Emit();
        }

        TouchRouteHist(bot, state, now);
        WriteRouteExit(bot->GetGUID(), state, "park", "");
        state.Finished = true;
        StopCombat(bot, state);
        GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "finished").Emit();
        return true;
    }
    return false;
}

// The step's own map; the tick's step is bound.
bool BotQuestMgr::TickBindStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // No step runs on a map other than its own, whichever path moved
    // the cursor here - a travel reselect, the satisfied-step seek, the guide
    // chain. Its coordinates would be read on the bot's map (a map-0
    // point flown to on map 870 lies off the continent, into fatigue); the trip to
    // the step's map starts on the next tick instead.
    if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap))
    {
        if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        {
            state.RouteTravelActive = true;
            state.RouteTravelLogMs = 0;
        }
        state.RestExit = "travel";
        return true;
    }

    tick.Step = &state.Route->Steps[state.Step];
    BotGuideStep const& step = *tick.Step;

    // Remember the quest the current step belongs to. `use` steps carry no
    // quest id, but they follow the `accept` of the quest they belong to, so
    // this lets DoUse resolve the objective to use the item on.
    if (step.QuestId)
        state.CurrentQuest = step.QuestId;
    return false;
}

// Objective progress refreshes the step's budgets.
bool BotQuestMgr::TickObjectiveWatch(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Objective progress watchdog: a multi-target step (e.g. eight vineyard
    // fires) may legitimately take longer than its budget but must not be
    // abandoned while it is still advancing. When the quest's stored objective
    // total grows, refresh the step budget and the quest retry budget.
    //
    // The watched quest is the one the step *works on*, not only the one it
    // literally carries: Zygor puts the quest id on the `collect`/`objective`
    // line, never on the `kill` or `use` that feeds it, and those credit
    // `ResolveStepQuest`'s quest. Without this a `kill` with no quest id of its
    // own refreshed nothing while it credited kills - which is also what the
    // death counter below reads as "this step is still advancing, do not give
    // up on it".
    tick.ObjectiveLeg = step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
        || step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Objective
        || step.Action == BotGuideAction::Complete || step.Action == BotGuideAction::Use
        || step.Action == BotGuideAction::Cast || step.Action == BotGuideAction::Click;
    bool const objectiveLeg = tick.ObjectiveLeg;
    uint32 const watchedQuest = step.QuestId ? step.QuestId
        : (objectiveLeg ? ResolveStepQuest(state, step) : 0);
    if (watchedQuest)
    {
        int32 const progress = GetQuestObjectiveTotal(bot, watchedQuest);
        if (state.ProgressQuestId != watchedQuest)
        {
            state.ProgressQuestId = watchedQuest;
            state.ProgressData = progress;
        }
        else if (progress > state.ProgressData)
        {
            state.ProgressData = progress;
            state.LastObjectiveCreditMs = now;
            // A credit ends a bound row's wait/idle state (the next wait is a new one).
            state.BoundWaitStep = UINT32_MAX;
            state.BoundWrapGroup = UINT32_MAX;
            state.BoundIdleRows = 0;
            RefreshStepBudget(state, now);
            state.RetryCount = 0;
            state.HazardAvoidCount = 0;
            state.DeathCount = 0;
            state.OutmatchedDeaths = 0;
        }
        else
            state.ProgressData = progress;
    }
    return false;
}

// An outmatched fight or repeated deaths give the step up.
bool BotQuestMgr::TickDeathGiveUps(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    bool const objectiveLeg = tick.ObjectiveLeg;
    // A step that keeps killing the bot cannot be executed by it: the corpse-recovery
    // layer revives the bot at full health a few seconds later, so without this the
    // deaths themselves keep the step's watchdog fed and the route never moves. The
    // way out is the watchdog's own - an objective quest step hands its quest to the
    // triage ledger and the route stops running that quest's steps; a step that only
    // carries the bot somewhere is skipped. The counter is cleared by objective
    // progress above and by Advance, so only deaths that bought no progress count.
    if (state.OutmatchedDeaths >= OUTMATCHED_GIVEUP_COUNT)
    {
        uint32 const questId = ResolveStepQuest(state, step);
        std::string const detail = Trinity::StringFormat("died {} time(s) to {} (entry {}), which kept {:.0f}% of its health; "
            "a solo fight against it is lost", state.OutmatchedDeaths, state.OutmatchedName, state.OutmatchedEntry,
            state.OutmatchedHpPct);
        if (objectiveLeg && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        {
            // A lost fight stays lost on a retry: the quest is left for this route pass and the
            // bot stops fighting its target.
            bool const recorded = RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_OUTMATCHED, detail);
            StopCombat(bot, state);
            GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_OBJECTIVE_OUTMATCHED)
                .Str("then", "skip_quest").Bool("recorded", recorded).Str("detail", detail).Emit();
            state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_OBJECTIVE_OUTMATCHED });
            LeaveGivenUpQuest(bot, state, questId);
            return true;
        }
        FailStep(bot, state, questId, PROBLEM_OBJECTIVE_OUTMATCHED, detail);
        return true;
    }

    if (state.DeathCount >= DEATH_GIVEUP_COUNT)
    {
        // An ordinary stop (relog retry, then `bot_stopped`), never a skip.
        uint32 const questId = ResolveStepQuest(state, step);
        std::string const detail = "died " + std::to_string(state.DeathCount) + " time(s) at this step ("
            + ActionName(step.Action) + "), no progress";

        if (objectiveLeg && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            RecordProblem(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
        FailStep(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
        return true;
    }
    return false;
}

// The interaction clock, the hazard count, an untaken ride's drop row.
bool BotQuestMgr::TickInteractWatchdog(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Watchdog: a step that cannot be executed (unsupported objective, missing
    // NPC, client scene, ...) must not stall the whole route. This is checked
    // *before* hazard avoidance: resting the step budget on every hazard would
    // otherwise let a bot that re-enters an effect reset its own watchdog and
    // never advance (the Northshire Vineyards fire is exactly such a trap).
    //
    // The step's budget is its *interaction* one:
    // `StepInteractionTimeout` (all of it tunable at runtime, `.reload config`, in seconds), read here and
    // by the phase hand-over's log. The walk to the step's target is charged to
    // the travel clock below instead.
    tick.TravelTimeout = ConfigSecondsToMs(sBotConfig->Questing.TravelTimeout);
    uint32 const timeout = StepInteractionTimeout(bot, step);

    // The interaction clock of the step's two budgets (see State::BudgetPhase):
    // the ticks the action did not ask to walk are what this bounds, so a distant
    // target no longer spends it walking (that is the travel clock's job, checked
    // at the end of the tick where the action's own answer is known).
    // Minus the target layer's open fight or rest (its time is the layer's, not the step's).
    uint32 const interactCharged = state.ChargedMs(State::BudgetPhase::Interact, now)
        - std::min(state.ChargedMs(State::BudgetPhase::Interact, now), state.OpenLayerHoldMs(now, LAYER_HOLD_UNCHARGED_MAX_MS));

    if (state.Phase == State::BudgetPhase::Interact && state.BudgetStartedMs && interactCharged > timeout)
    {
        AbandonSpentStep(bot, state, step, timeout, /*travel*/ false);
        return true;
    }

    // A step that repeatedly drives the bot into a ground hazard is not going
    // to complete; skip it rather than oscillating forever.
    if (state.HazardAvoidCount >= 5)
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "ground_hazard").Emit();
        Advance(bot, state);
        return true;
    }

    // A `|notravel` row whose quest's nearest earlier row is a ride (`|invehicle`, or a click on a spellclick
    // vehicle) is where that ride drops a player (`Fly with Wrathion |outvehicle |goto ... |notravel`). A bot that is
    // not seated did not take the ride: the row is satisfied and passed without travel, whatever the quest's status.
    if (IsUntakenRideDropRow(bot, state.Route, state.Step, step))
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "ride_drop_not_seated").UInt("quest", step.QuestId).Emit();
        BOT_QUEST_DIAG(bot, state, "`|notravel` row is the drop point of a ride the bot did not take; passing it without travel");
        state.EvDoneWhy = "ride_drop_not_seated";
        Advance(bot, state);
        return true;
    }
    return false;
}

// Ground hazard avoidance.
bool BotQuestMgr::TickHazards(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // Ground hazards (standing fires, etc.) take precedence over the current
    // step, and over a cast in flight: a channelled quest item
    // or hearthstone (up to 10 s) must not keep the bot standing in the effect, so
    // AvoidHazards cancels the cast once it has a threat and an escape point. A
    // casting bot with no hazard falls through to the wait below.
    if (AvoidHazards(bot, state))
    {
        state.RestExit = "hazard";
        return true;
    }
    return false;
}

// A possessed unit, a held pull, a bobber, a cast in flight, the vendor's summon.
bool BotQuestMgr::TickChannelHolds(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // A Zygor `|petaction N` step is played with the unit the bot possesses (the Eye of Acherus for 12641):
    // the body stays, the unit flies to the step's point and fires its pet-bar slot. Ahead of the cast gate below:
    // the possession is the body's channel (51852 stays CURRENT_CHANNELED_SPELL while the Eye is possessed), which
    // that gate would wait out forever.
    if (DrivePossessedUnit(bot, state, step))
        return true;

    // A `click` whose use spell holds the bot in a channel it pulls out of by walking away: ahead of the cast gate
    // below, which would wait the channel out.
    if (WalkOutOfHeldPull(bot, state, step))
        return true;

    // A fishing cast's bobber splashes while its channel runs: ahead of the cast gate below, which would wait the
    // channel out and let the fish escape.
    if (UseSplashedBobber(bot, state, step))
        return true;

    // Otherwise a cast or channel in flight must not be disturbed by this
    // controller: a spell with the Movement interrupt flag - the hearthstone the
    // travel executor starts, and the guide's quest-item use - is cancelled the moment the caster starts moving, so the walk below
    // has to wait the cast out (at most 10 s for the hearthstone).
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        // The Recuperate cast itself is "casting" - it must keep the hold fresh,
        // or the gate (which this return precedes) goes stale 750 ms into the rest.
        // A `rest mana` window compares mana (100 without a pool), any other health.
        float const restResource = state.RestLastMana
            ? (bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f) : bot->GetHealthPct();
        // A `rest ready` window stays held while the bot is not ready, or still channels / sits
        // (the rotation's cancel_channel rule needs `resting` true to stand it up).
        bool const restHeld = state.RestReady
            ? (!sBotRotationMgr->IsReadyForCombat(bot) || RestAuraUp(bot))
            : restResource < state.RestLine;
        if (state.RestActive && state.Step == state.RestStep && !bot->IsInCombat() && restHeld)
        {
            state.RestHeldMs = now;
            return true;
        }
        state.RestExit = "casting";
        return true;
    }
    // The critical vendor trip's yak summon owns the bot until its vendor is seated or the trip ends: the target
    // layer's approach lane and the step's travel and action, which dismount a walking bot, wait for it.
    if (sBotVendorMgr->IsSummoning(bot) && sBotVendorMgr->Update(bot))
    {
        RefreshStepBudget(state, now);
        state.RestExit = "vendor visit";
        return true;
    }
    return false;
}

// The step action's label and the self-buff keep-up.
bool BotQuestMgr::TickSelfBuffKeepUp(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    state.RestExit = "step action";

    // The aura an earlier self-buff use row of this quest put up is kept up on the quest's later rows
    // (a death, a relog or a rewind lands past the use row), before the row - or a walk, or a fight - acts.
    if (KeepSelfBuffUp(bot, state, step))
    {
        state.RestExit = "self-buff keep-up";
        return true;
    }
    return false;
}

// The retreat and the target layer.
bool BotQuestMgr::TickFightLayer(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // A fight that is going badly is broken off here, before any step action can
    // re-engage it: the bot walks out of the pack it cannot
    // beat, and comes back once it is out of the fight and back on its feet. A
    // fire underfoot is the more immediate danger, so this runs after hazard
    // avoidance - and before every step action, which is what keeps the step
    // from walking the bot back into the mobs it is running from.
    sBotTargetMgr->Sample(bot, state.Layer);
    // grab_and_go's leaving phase is its own walk away (and its own `fight_back`) - and a cursor that
    // just advanced off a grab_and_go step is the target layer's to decide this tick (it starts the leaving when
    // an attacker is on), not a retreat's.
    bool const grabAdvanced = state.Layer.Situation == BotSituation::GrabAndGo && !state.Layer.GrabHeld
        && TargetHintKey(state, &step) != state.Layer.SituationStep;
    // A bot caught short of its vehicle on the approach lane runs for the seat instead.
    if (!state.Layer.Leaving && !grabAdvanced && !state.Layer.LaneRunForVehicle && RetreatFromFight(bot, state))
        return true;

    // The target layer owns every fight - the attackers, the party's, whatever stands in
    // the way and the step's own objectives (the step names them to it). The step action runs only
    // on a tick it yields.
    // A fight or rest it holds the tick for is not charged to the step's interaction clock.
    // The loot a lock key cast opened is taken before the layer starts the next fight, as a client autoloots it.
    TakeClickCastLoot(bot, state, step);
    bool const layerHeld = RunTargetLayer(bot, state, &step);
    NoteLayerHold(bot, state, now, layerHeld && state.LayerFightOrRest);
    if (layerHeld)
        return true;
    return false;
}

// A taxi flight a talk row's spell click started.
bool BotQuestMgr::TickTaxiHold(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // The taxi flight a `talk` row's spell click started (RideTaxiClick) carries the bot: the row holds, plans
    // no trip and spends no step budget until it lands, as a player sits the flight out.
    if (bot->IsInFlight() && !state.Trip.Mode && state.TaxiClickRoute == state.Route && state.TaxiClickStep == state.Step)
    {
        if (!state.TaxiHoldLogged)
            GuideEv("step", "hold", bot, state).Str("kind", "taxi_flight").UInt("npc_id", step.NpcId)
                .UInt("taxi_path_dest", bot->m_taxi.GetTaxiDestination()).Emit();
        state.TaxiClickFlown = true;
        state.TaxiHoldLogged = true;
        RefreshStepBudget(state, now);
        state.RestExit = "taxi flight";
        return true;
    }
    return false;
}

// The step's entry diagnostic.
bool BotQuestMgr::TickEnterStep(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    DiagEnterStep(bot, state, step);
    return false;
}

// A controlled vehicle, a `use` row's vehicle, an `|invehicle` leg.
bool BotQuestMgr::TickVehicleLegs(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // Zygor's `|invehicle`: the guide expects a vehicle or a
    // client scene to carry the bot (`Begin the Mind Vision |invehicle`,
    // `Begin Flying to Suramar |invehicle`). The framework drives no vehicle and
    // runs no scene, so the leg is not walked - it is skipped. Walking a leg the
    // guide meant to be ridden is what spent a whole travel budget on a point the
    // bot never had to reach (the Cape vision chain's 1 868 yd walk is the worst
    // case). The step's own action cannot complete it either, so it is advanced
    // past like a satisfied one rather than entered.
    // A vehicle the bot controls (its seat charms it: Crowley's Horse 35231 for 14212) carries
    // the bot to every later step: the bot drives it to the step's point - a player steers it -
    // and leaves it there, as a player clicks "leave vehicle" on arrival.
    if (!step.InVehicle && DriveControlledVehicle(bot, state, step))
        return true;

    // A `use` row whose spell is a spellclick vehicle's own (Horseman's Call 52362 of the Acherus Deathcharger
    // 28782 - the Alliance copy of 12687 has no `|invehicle` row before it) boards that vehicle first, as a player does.
    if (!step.InVehicle && step.Action == BotGuideAction::Use && !step.ItemId && step.SpellId && !bot->GetVehicle()
        && DriveVehicleLeg(bot, state, step, step.SpellId))
        return true;
    if (!step.InVehicle && step.Action == BotGuideAction::Use && !step.ItemId && bot->GetVehicle()
        && LeaveUncontrolledRide(bot, state, step.QuestId ? step.QuestId : state.CurrentQuest))
        return true;

    if (step.InVehicle)
    {
        // A quest vehicle the bot can board the way a player does - right-clicking a
        // creature whose npc_spellclick_spells row (and its conditions) accept this bot,
        // Crowley's Horse 44427 for 14212 - is ridden: the leg holds while the bot is
        // seated and casts the vehicle's own spells at the quest's targets. Only a leg
        // with no such vehicle (a client scene) is skipped.
        if (DriveVehicleLeg(bot, state, step))
            return true;

        // A leg whose point has a spellclick vehicle spawned by it (the Havenshire horses 28605-28607 at
        // 12680's stable) is walked to when the bot is not there yet - a bot back from the graveyard found no horse in
        // reach and skipped the leg, then stopped on the next row with no vehicle. A leg with no such spawn (a client
        // scene) is still skipped, not walked.
        if (VehicleLegPointHasSpellClickSpawn(bot, step))
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            uint32 const legQuest = step.QuestId ? step.QuestId : state.CurrentQuest;
            if (legQuest && bot->GetQuestStatus(legQuest) == QUEST_STATUS_INCOMPLETE && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && bot->GetDistance(x, y, z) > BOT_VEHICLE_PICK_RANGE * 0.5f)
            {
                StartStepTravel(bot, state, step);
                if (UpdateTravelPlan(bot, state))
                    return true;
                BOT_QUEST_DIAG(bot, state, "walking to the `|invehicle` leg's point: its spellclick vehicles are spawned there",
                    std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
                MoveToArriving(bot, state, x, y, z, BOT_ARRIVE_RANGE, /*allowFly*/ false);
                return true;
            }
        }

        BOT_QUEST_DIAG(bot, state, "guide marks this leg `|invehicle`: a vehicle/scene the framework cannot drive, skipping");
        Advance(bot, state);
        return true;
    }
    return false;
}

// The step's `|only if` and `|future`.
bool BotQuestMgr::TickStepConditions(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // Zygor's `|only if` / `|future`, once per step entry. A false `only` expression skips
    // the step like the `|invehicle` leg above; an unknown atom counts as true (the step still runs).
    // `|future`: the step acts although its quest is not in the log (IsStepSatisfied reads HasFuture).
    if ((step.HasOnly || step.HasFuture) && (state.CondCheckedRoute != state.Route || state.CondCheckedStep != state.Step))
    {
        state.CondCheckedRoute = state.Route;
        state.CondCheckedStep = state.Step;
        if (step.HasOnly)
        {
            std::string failing;
            if (!EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, true, nullptr, &failing))
            {
                BOT_QUEST_DIAG(bot, state, "cond only=false skip", failing);
                BotGuideCondMaybeLogCounters();
                // A bound row that does not apply to this bot hands over to a row of its
                // group that does; only a group none of whose rows applies is left.
                if (step.Bound)
                {
                    uint32 const before = state.Step;
                    NextBoundRow(bot, state);
                    if (state.Step != before)
                        return true;
                    uint32 first = 0, end = 0;
                    BoundGroupRange(state, state.Step, first, end);
                    while (state.Route && state.Step < end && state.Step < state.Route->Steps.size())
                        Advance(bot, state);
                    return true;
                }
                Advance(bot, state);
                return true;
            }
        }
        if (step.HasFuture && step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE && !bot->IsQuestRewarded(step.QuestId))
            BOT_QUEST_DIAG(bot, state, "cond future: quest not in log, acting anyway");
        BotGuideCondMaybeLogCounters();
    }
    return false;
}

// A row of a quest given up as instance content.
bool BotQuestMgr::TickInstanceContent(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    // A row of a quest this pass gave up as instance content plans no trip to its point: its own rows are passed as
    // a unit, and a quest-less row of the same guide step (the `collect` line of a dungeon boss's `kill`, the `talk`
    // beside its turn-in) is that quest's work too and is passed with it.
    if (step.QuestId)
    {
        if (auto const itr = state.GivenUpQuests.find(step.QuestId);
            itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_INSTANCE_CONTENT)
        {
            AdvancePastQuest(bot, state, step.QuestId, "given_up");
            return true;
        }
        if (!state.GivenUpQuests.count(step.QuestId))
            if (uint32 const instanceMap = RowInstanceMap(bot, state.Route, state.Step))
            {
                GiveUpInstanceContent(bot, state, step.QuestId, instanceMap, "row_target");
                AdvancePastQuest(bot, state, step.QuestId, "given_up");
                return true;
            }
    }
    else if (IsInstanceContentSubRow(state))
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", PROBLEM_INSTANCE_CONTENT).Emit();
        ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "given_up");
        Advance(bot, state);
        return true;
    }
    return false;
}

// The step's travel: exits, boarding, walk-in, the trip, a vendor visit.
bool BotQuestMgr::TickStepTravel(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // Start the routed trip to the step's travel target: the same place the
    // step-entry diagnostic above reports the guide point from. A cast in
    // progress (a hop's spell, a mount) must not be cancelled by the step's own
    // action (a walk, an attack) in the same tick.
    if (DriveTeleportObjectExit(bot, state))
        return true;
    // A target aboard a transport is reached by flying onto it, and left by flying off.
    if (DriveTransportBoard(bot, state, step))
        return true;
    if (RewindToWalkInChain(bot, state, step))
        return true;
    if (WalkInFirst(bot, state, step))
    {
        state.RestExit = "walk in";
        return true;
    }
    // The disguise the step (or an earlier row of its quest) waits for is put on before the walk, where the extra
    // action button is given: the walk to the point crosses what the disguise hides the bot from.
    if (step.QuestId && CastOverrideSpellForAura(bot, state, step))
        return true;
    StartStepTravel(bot, state, step);

    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    // Between guide steps (and right after a turn-in, whose next tick lands
    // here) a friendly vendor near the route is visited when the bot has repair / sell work.
    // The visit is judged against where the bot is going: the routed hop's walk
    // destination (an edge hop's start), else the step's own point on this map.
    Position heading;
    bool haveHeading = false;
    if (state.Trip.Mode && state.Trip.HopIndex < state.Trip.Hops.size())
    {
        BotRouterHop const& h = state.Trip.Hops[state.Trip.HopIndex];
        BotRouterPos const& p = (h.Kind == "walk" || h.Kind == "fly") ? h.Dst : h.Src;
        if (p.Map == bot->GetMapId())
        {
            heading.Relocate(p.X, p.Y, p.Z);
            haveHeading = true;
        }
    }
    else if (step.HasCoordinate() && step.HasMapId && step.MapId == bot->GetMapId())
    {
        heading.Relocate(step.WorldX, step.WorldY, bot->GetPositionZ());
        haveHeading = true;
    }
    if (sBotVendorMgr->Update(bot, haveHeading ? &heading : nullptr))
    {
        // The vendor trip (walk, walk-out, hearthstone) owns the bot: it spends no step budget.
        RefreshStepBudget(state, now);
        state.RestExit = "vendor visit";
        return true;
    }

    // A routed trip owns the bot's movement: the step's own action would walk the
    // bot away from the hop it is heading to and, once a flight has started,
    // cannot be allowed to run at all. Checked after StartStepTravel above, which
    // is what arms the trip.
    // A `use` row whose creature is already in the item spell's reach ends the step's walk there and acts, as
    // a player uses the item once the target is in range. The row's point need not be standable: Cup of Elune Bunny
    // 35381's row resolves inside the font's model, 6 yd under the platform the bunny stands on, so the walk hop never
    // arrives (OnTargetFloor) and its watchdog failed the step 1 yd from the bunny.
    if (state.Trip.Mode && !state.Trip.ForRoute && !state.CrossMapActive && state.Trip.HopIndex < state.Trip.Hops.size()
        && state.Trip.Hops[state.Trip.HopIndex].Kind == "walk")
        if (Creature const* inReach = UseStepCreatureInReach(bot, state, step))
        {
            CloseTripEvent(bot, state, "arrived", Trinity::StringFormat("use target {} (entry {}) in the item spell's reach at {:.1f} yd",
                inReach->GetName(), inReach->GetEntry(), bot->GetDistance(inReach)));
            ClearTravelPlan(state);
            state.HasMoveTarget = false;
        }
    // A `click` row whose object the approach lane planner already chose ends the step's walk to the guide point: the
    // click walks to that object by the lane the target layer clears. A guide point between scattered objects is
    // otherwise walked back to after every fight, away from the object the click would use.
    if (step.Action == BotGuideAction::Click && state.Trip.Mode && !state.Trip.ForRoute && !state.CrossMapActive
        && state.Trip.HopIndex < state.Trip.Hops.size() && state.Trip.Hops[state.Trip.HopIndex].Kind == "walk")
        if (ObjectGuid const planned = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); planned.IsGameObject())
            if (GameObject const* pick = ObjectAccessor::GetGameObject(*bot, planned); pick && pick->isSpawned()
                && !pick->IsInvisibleDueToDespawn(bot) && bot->GetDistance(pick) <= BOT_CLICK_PICK_TRIP_END_YD)
            {
                CloseTripEvent(bot, state, "arrived", Trinity::StringFormat("click object {} (entry {}) chosen by the approach at {:.1f} yd",
                    pick->GetName(), pick->GetEntry(), bot->GetDistance(pick)));
                ClearTravelPlan(state);
                state.HasMoveTarget = false;
            }
    if (UpdateTravelPlan(bot, state))
        return true;
    return false;
}

// Loot, a given-up quest, a done bound group, a target above the bot.
bool BotQuestMgr::TickStepGates(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    bool const objectiveLeg = tick.ObjectiveLeg;
    // Whatever landed the killing blow, its corpse is looted here: a `collect`
    // step kills the drop source of its item objective just like a `kill` step.
    LootKilledTarget(bot, state);

    // A quest this route already gave up on (see the timeout path above) is not entered again:
    // its steps are skipped as a unit, which is what keeps a data gap from costing the route.
    if (step.QuestId && state.GivenUpQuests.count(step.QuestId))
    {
        AdvancePastQuest(bot, state, step.QuestId);
        return true;
    }

    // A bound row is done by its step's complete condition (or a finished quest) and
    // by nothing else; the whole group is stepped past at once.
    if (step.Bound && IsBoundStepDone(bot, step) && !IsBoardingVehicleLeg(bot, state, step))
    {
        AdvancePastBoundGroup(bot, state);
        return true;
    }

    // A step whose *targets* the core resolves above this bot is refused here,
    // before the walk-in and the first attack: the death
    // counter below stays the last resort for everything that actually reaches
    // combat. Route-content selection can only see a guide's band, and
    // the guides are zone-wide (one 10..30 band for all of Duskwood), so a
    // per-step answer is the only place the *fight* can be judged before it
    // happens.
    if (objectiveLeg && RefuseTargetAboveBot(bot, state, step))
        return true;
    return false;
}

// The interaction phase, the jump hold, the scripted event.
bool BotQuestMgr::TickInteractPhase(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    uint32 const now = tick.Now;
    BotGuideStep const& step = *tick.Step;
    // The index the travel-clock check after the action belongs to: every cursor
    // move (`Advance`, a rewind, a guide transition) restarts the step's clocks,
    // so a step the action already moved past cannot be abandoned by the check.
    tick.StepIndex = state.Step;

    // The tick's action decides the step's phase: this call
    // says "the bot is in position, so the interaction clock runs", and the walk
    // each action issues through `WalkToTarget` moves the charge back to the
    // travel clock. Every action therefore either walked this tick (travel) or
    // did not (interaction) - no action has to remember to say which, and the
    // tick that finally reaches the target is an interaction tick, which is what
    // keeps the arrival from being skipped by the travel budget.
    BeginInteractPhase(state, now);

    // While a bound row's handler runs, an `Advance` it asks for (a hint reached, a
    // target not found) stays inside the step's group - see Advance.
    state.BoundGuard = step.Bound;

    // A step whose only completion is its entry jumps (`Choose an Expansion |complete false`) holds
    // until one fires (ApplyStepJumps, each tick); the step's own watchdog still runs.
    if (IsJumpHeldStep(state))
    {
        state.BoundGuard = false;
        if (state.JumpHoldRoute != state.Route || state.JumpHoldOrder != step.Order)
        {
            state.JumpHoldRoute = state.Route;
            state.JumpHoldOrder = step.Order;
            GuideEv("step", "hold", bot, state).Str("kind", "jump_hold").Str("guide", state.Route->Key).UInt("zygor_step", step.Order)
                .Int("timeline", int32(bot->m_activePlayerData->UiChromieTimeExpansionID)).Emit();
        }
        state.RestExit = "jump hold";
        return true;
    }

    // A scripted-event step is started and held by its executor; the switch below is its act phase.
    if (step.HasScriptedEvent() && DoScriptedEvent(bot, state, step))
        return true;
    return false;
}

// A talk/target line naming several ids acts on the nearest.
bool BotQuestMgr::TickNarrowTarget(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    BotGuideStep const& step = *tick.Step;
    // A talk/target line naming several `##ids` acts on the nearest living one of them.
    tick.ActStep = &step;
    if ((step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Target) && step.TargetIds.size() > 1)
    {
        Creature* nearest = nullptr;
        for (Creature* c : NearestOfEachEntry(bot, step.TargetIds, BOT_CREATURE_SEARCH_RANGE, true))
            if (c)
                if (!nearest || bot->GetDistance(c) < bot->GetDistance(nearest))
                    nearest = c;
        BotGuideStep& narrowedStep = tick.NarrowedStep.emplace(step);
        narrowedStep.TargetIds.clear();
        if (nearest)
            narrowedStep.NpcId = nearest->GetEntry();
        tick.ActStep = &narrowedStep;
    }
    return false;
}

// The step's action, timed by its QuestAct timer.
bool BotQuestMgr::TickStepAction(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    {
    BotGuideStep const& step = *tick.ActStep;
    BotPerf::Id actTimer = BotPerf::Id::QuestActOther;
    switch (step.Action)
    {
        case BotGuideAction::Goto:     actTimer = BotPerf::Id::QuestActGoto; break;
        case BotGuideAction::Accept:   actTimer = BotPerf::Id::QuestActAccept; break;
        case BotGuideAction::TurnIn:   actTimer = BotPerf::Id::QuestActTurnIn; break;
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:      actTimer = BotPerf::Id::QuestActKill; break;
        case BotGuideAction::Collect:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete: actTimer = BotPerf::Id::QuestActHint; break;
        case BotGuideAction::Use:
        case BotGuideAction::Cast:     actTimer = BotPerf::Id::QuestActUse; break;
        case BotGuideAction::Click:    actTimer = BotPerf::Id::QuestActClick; break;
        default: break;
    }
    BotPerf::Scope const perfAct(actTimer);
    switch (step.Action)
    {
        case BotGuideAction::Goto:                                 DoGoto(bot, state, step); break;
        case BotGuideAction::Accept:                               DoAccept(bot, state, step); break;
        case BotGuideAction::TurnIn:                               DoTurnIn(bot, state, step); break;
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:                                  DoKill(bot, state, step); break;
        case BotGuideAction::Collect:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete:                             DoHint(bot, state, step); break;
        case BotGuideAction::Use:
        case BotGuideAction::Cast:                                 DoUse(bot, state, step); break;
        // Zygor's gameobject click (`click Kurzen Cage##4154`):
        // a step of its own, the compiler carries the object it names.
        case BotGuideAction::Click:                                DoClick(bot, state, step); break;
        case BotGuideAction::Home:                                 DoHome(bot, state, step); break;
        case BotGuideAction::Buy:                                  DoBuy(bot, state, step); break;
        case BotGuideAction::Target:
        case BotGuideAction::Talk:
            // The guide names a creature the world never spawns, and the thing a player interacts with there is a
            // gameobject of the same name (Mardum's "Jailer Cage": the guide's creature 103381, the world's goobers
            // 242987/242989/242990/244916): the player clicks the object, so the step is that object's click.
            if (step.NpcId && step.QuestId && !CreatureEntryIsSpawned(step.NpcId))
            {
                if (CreatureTemplate const* named = sObjectMgr->GetCreatureTemplate(step.NpcId))
                {
                    float px = 0.0f, py = 0.0f, pz = 0.0f;
                    if (!sBotGuideMgr->ResolveCoordinate(bot, step, px, py, pz))
                    {
                        px = bot->GetPositionX();
                        py = bot->GetPositionY();
                        pz = bot->GetPositionZ();
                    }
                    std::list<GameObject*> candidates;
                    bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, FindGameObjectOptions());
                    GameObject* alias = nullptr;
                    for (GameObject* candidate : candidates)
                        if (candidate->GetGOInfo()->name == named->Name && candidate->isSpawned() && bot->InSamePhase(candidate)
                            && (!alias || candidate->GetDistance(px, py, pz) < alias->GetDistance(px, py, pz)))
                            alias = candidate;
                    if (alias)
                    {
                        if (state.GameObjectTarget != alias->GetGUID())
                            InteractEv("click", bot, state, alias->GetEntry(), alias->GetGUID(), step.QuestId, "substituted_npc_without_spawn")
                                .UInt("npc_id", step.NpcId).Str("name", named->Name).Emit();
                        BotGuideStep aliased = step;
                        aliased.Action = BotGuideAction::Click;
                        aliased.GameObjectId = alias->GetEntry();
                        aliased.NpcId = 0;
                        aliased.Bound = false;
                        DoClick(bot, state, aliased);
                        break;
                    }
                }
            }

            if (step.Bound)
            {
                DoBoundTalk(bot, state, step);
                break;
            }
            // A `talk` leg carries no action of its own; it records the NPC the
            // following objective step has to interact with. A TALKTO objective
            // is credited here as well: the leg *is* the interaction the core
            // credits it on (`Player::TalkedToCreature`), and Zygor emits the talk
            // step for exactly that objective (`talk with Wrathion |q 66577/1`).
            // Chromie's "Select a timeline" (the Chromie Time guide's dispatch step): the bot picks its timeline there.
            if (step.NpcId && !step.QuestId && IsChromieTimeGossipOption(step.NpcId, step.GossipOptionId, step.GossipOptionText)
                && ChooseChromieTimeline(bot, state, step))
                break;      // walking to the NPC, retrying, or chose and advanced

            // A creature whose spell click sends a taxi (Scourge Gryphon 29501 up to Acherus) is clicked and
            // ridden; the row ends when the flight lands, so the arrival row after it is judged where the taxi set it down.
            if (step.NpcId && RideTaxiClick(bot, state, step))
                break;

            if (step.NpcId)
            {
                state.LastInteractNpcId = step.NpcId;

                if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId, step.NpcId))
                    break;      // walking to the NPC, or credited it

                if (CreditNpcGossipObjective(bot, state, step))
                    break;      // walking to the NPC, picking its scripted gossip, or credited it

                // The row's own `|gossip` option, picked when the NPC offers it to this bot.
                if (PickTalkStepGossipOption(bot, state, step))
                    break;      // walking to the NPC, selected the option (advanced), or waiting for its credit

                BOT_QUEST_DIAG(bot, state, "recorded interaction NPC " + std::to_string(step.NpcId)
                    + " for the next objective step");
            }
            else if (step.QuestId)
            {
                // A `talk` leg naming no NPC (Zygor `talk with Highlord Darion
                // Mograine |q 58902/1`): the interaction is the
                // scripted gossip option of the NPC standing at the step point, or
                // the quest's TALKTO objective.
                if (CreditGossipSelectObjective(bot, state, step))
                    break;
                if (CreditTalkToObjective(bot, state, step.QuestId))
                    break;
                // An id-less talk line (`talk_unbound`) stops the bot.
                BOT_QUEST_DIAG(bot, state, "talk/target step without an npc id");
                FailStep(bot, state, step.QuestId, STOP_TALK_NO_NPC, "`" + step.NpcName
                    + "`: the step names no npc id and no gossip/TALKTO objective of the quest credited at its point");
                break;
            }
            else
            {
                // A talk row with no npc id and no quest whose guide step also holds a turnin or accept row is the
                // greeting of that row's NPC: the sibling row does the interaction, so the talk row advances to it.
                bool greetsSibling = false;
                if (state.Route)
                    for (BotGuideStep const& row : state.Route->Steps)
                        if (&row != &step && row.Order == step.Order
                            && (row.Action == BotGuideAction::TurnIn || row.Action == BotGuideAction::Accept))
                        {
                            greetsSibling = true;
                            break;
                        }
                if (!greetsSibling)
                {
                    BOT_QUEST_DIAG(bot, state, "talk/target step without an npc id");
                    FailStep(bot, state, 0, STOP_TALK_NO_NPC, "`" + step.NpcName + "`: the step names no npc id and no quest");
                    break;
                }
                BOT_QUEST_DIAG(bot, state, "talk row without an npc id or quest greets the NPC of its step's turnin/accept row; that row acts",
                    "`" + step.NpcName + "`");
            }
            Advance(bot, state);
            break;
        case BotGuideAction::Ding:                                 DoDing(bot, state, step); break;
        // Zygor's `|tip` text (the compile carries it on leveling guides too): words for
        // the player, nothing to execute - the line is read, not skipped on a defect.
        case BotGuideAction::Tip:
            BOT_QUEST_DIAG(bot, state, "tip line (text for the player, nothing to execute)");
            Advance(bot, state);
            break;
        default:
            BOT_QUEST_DIAG(bot, state, std::string("no handler for step action ") + ActionName(step.Action));
            FailStep(bot, state, 0, STOP_NO_HANDLER, std::string("the controller has no handler for step action `")
                + ActionName(step.Action) + "`");
            break;
    }
    }
    state.BoundGuard = false;
    return false;
}

// The travel clock, checked after the action.
bool BotQuestMgr::TickTravelClock(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    // The travel clock of the step's two budgets, checked
    // *after* the action: only the action knows whether the walk this tick asked
    // for is the one that arrived, and a bot that arrives on the tick its walk
    // runs out of budget must get its interaction rather than a skip. An action
    // that walked again while the travel budget was already spent is the step
    // whose target this bot cannot reach - a data/pathing defect the ledger
    // records (PROBLEM_OBJECTIVE_UNREACHABLE) instead of the walk being
    // mistaken for an uncreditable objective. `Advance` (which every action that
    // ends a step calls) zeroes both clocks, so a step that already moved on
    // cannot be abandoned here.
    // The arrival (its own log line, Bot.Questing.Debug): the
    // action ran and did *not* ask to walk, so the approach just ended and the
    // step's interaction budget is what will be spent from here. A walking tick
    // ends with the phase on Travel instead, which just re-arms the line.
    if (state.Phase == State::BudgetPhase::Travel)
        state.TravelHandoverLogged = false;
    else
        LogTravelHandover(bot, state);

    uint32 const travelCharged = state.ChargedMs(State::BudgetPhase::Travel, getMSTime());

    if (state.Phase == State::BudgetPhase::Travel && state.BudgetStartedMs
        && state.Step == tick.StepIndex && state.Route && state.Step < state.Route->Steps.size()
        && travelCharged > tick.TravelTimeout)
    {
        AbandonSpentStep(bot, state, state.Route->Steps[state.Step], tick.TravelTimeout, /*travel*/ true);
        return true;
    }
    return false;
}


BotQuestMgr::State* BotQuestMgr::FindState(ObjectGuid guid) const
{
    // _states is a shared std::map reached from every map-update thread.
    // Nodes are stable, so the lock only has to cover the tree walk / insert / erase; a find is shared.
    std::shared_lock<std::shared_mutex> lock(_statesMutex);
    auto& states = const_cast<std::map<ObjectGuid, State>&>(_states);
    auto itr = states.find(guid);
    return itr == states.end() ? nullptr : &itr->second;
}

bool BotQuestMgr::GetRouteStep(ObjectGuid guid, std::string& key, uint32& stepOrder) const
{
    State const* const state = FindState(guid);
    if (!state || !state->Route || state->Step >= state->Route->Steps.size())
        return false;
    key = state->Route->Key;
    stepOrder = state->Route->Steps[state->Step].Order;
    return true;
}

BotQuestMgr::State& BotQuestMgr::StateFor(ObjectGuid guid)
{
    if (State* const state = FindState(guid))
        return *state;
    // Another thread may have inserted the guid since the shared find; operator[] returns that node.
    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    return _states[guid];
}

void BotQuestMgr::StopBot(ObjectGuid guid, char const* endedBy)
{
    // A `.bots moveto` run ends with the session, as its own result does: the immunity the run set goes
    // back while the player is still in the world (LogoutBot calls this before LogoutPlayer), and a relog does not
    // resume the stale run.
    {
        Optional<MoveToJob> job;
        {
            std::lock_guard<std::mutex> moveLock(_moveToMutex);
            if (auto itr = _moveTo.find(guid); itr != _moveTo.end())
            {
                job = itr->second;
                _moveTo.erase(itr);
            }
        }
        if (job)
        {
            Player* const bot = ObjectAccessor::FindConnectedPlayer(guid);
            bool const inWorld = bot && bot->IsInWorld();
            if (inWorld && job->ImmuneSet && !job->PrevImmune)
                bot->SetImmuneToNPC(false);
            BotEvent ev("Travel", "moveto", "result");
            if (inWorld)
                ev.Bot(bot);
            else
                ev.Guid(guid);
            ev.Str("outcome", endedBy).Bool("walk", job->Walk).Bool("steer", job->Steer)
                .Real("dst_x", job->X).Real("dst_y", job->Y).Real("dst_z", job->Z)
                .Bool("immune_restored", inWorld && job->ImmuneSet && !job->PrevImmune)
                .UInt("ms", getMSTime() - job->StartMs).Emit();
        }
    }
    {
        std::lock_guard<std::mutex> teleportLock(_teleportMutex);
        _teleported.erase(guid);
    }

    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    if (_pendingGoalChange.erase(guid))
        --_pendingGoalChangeCount;
    auto itr = _states.find(guid);
    if (itr != _states.end())
    {
        // The open segment ends as the logout / shutdown first; the spans close after it with no new segment.
        {
            State& st = itr->second;
            int64 const at = BotEventLog::NowMs();
            ActFlush(st.Act, at);
            ActSegEnd(st, at, endedBy);
            st.Act.Ending = true;
        }
        // A retreat still open at logout closes with it.
        if (itr->second.RetreatActive)
        {
            BotEvent("Combat", "retreat", "end").Guid(guid).Span(itr->second.EvAttemptId, itr->second.Trip.EvTripId)
                .Str("ended_by", "logout").UInt("ms", getMSTime() - itr->second.RetreatStartMs).Emit();
            itr->second.RetreatActive = false;
        }
        CloseTripEvent(nullptr, itr->second, "logout", "");
        CloseAttemptEvent(itr->second, "interrupted", "logout");
        WriteRouteExit(guid, itr->second, "logout", "");
    }
    _states.erase(guid);
    sBotGuideMgr->ClearRefusedMaps(guid);
    ForgetProgress(guid);
}

std::size_t BotQuestMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::size_t left = 0;
    {
        std::lock_guard<std::shared_mutex> lock(_statesMutex);
        left += _states.count(guid);
        left += _pendingGoalChange.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_moveToMutex);
        left += _moveTo.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_teleportMutex);
        left += _teleported.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_stuckMutex);
        left += _stuckSnap.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        kept = _stopped.count(guid);
    }
    return left;
}

// --- per-update accounting ---------------------------------------------

void BotQuestMgr::ActFlush(State::Activity& a, int64 now)
{
    // The interval since the last flush goes to the class of the last update, so every ms is counted once.
    if (a.LastMs)
        a.Ms[size_t(a.Cur)] += now - a.LastMs;
    a.LastMs = now;
}

void BotQuestMgr::ActSnap(State::Activity const& a, State::ActivitySnap& snap)
{
    snap.Open = true;
    snap.AtMs = a.LastMs;
    std::copy(std::begin(a.Ms), std::end(a.Ms), std::begin(snap.Ms));
    snap.OdometerYd = a.OdometerYd;
    snap.Repaths = a.Repaths;
    snap.MaxStepYd = 0.0;
}

BotSpanTotals BotQuestMgr::ActTotals(State::Activity const& a, State::ActivitySnap const& snap)
{
    BotSpanTotals t;
    for (size_t i = 0; i < BOT_ACTIVITY_CLASSES; ++i)
        t.Ms[i] = a.Ms[i] - snap.Ms[i];
    t.OdometerYd = a.OdometerYd - snap.OdometerYd;
    t.MaxStepYd = snap.MaxStepYd;
    t.Repaths = a.Repaths - snap.Repaths;
    return t;
}

int64 BotQuestMgr::ActEdgeBegin(State& state)
{
    int64 const now = BotEventLog::NowMs();
    ActFlush(state.Act, now);
    ActSegEnd(state, now, "span");
    return now;
}

void BotQuestMgr::ActEdgeEnd(State& state, int64 now)
{
    if (!state.Act.Ending && state.Act.Guid && sBotEventLog->Enabled())
        ActSegStart(state, now);
}

void BotQuestMgr::ActSegStart(State& state, int64 at)
{
    State::Activity& a = state.Act;
    ActSnap(a, a.Seg);
    a.Seg.AtMs = at;
    a.SegWritten = false;
    a.SegId = 0;
    BotEventLog::SegmentOpen& r = a.SegRow;
    r.Guid = a.Guid;
    r.AttemptId = state.EvAttemptId;
    r.TripId = state.Trip.EvTripId;
    r.HopId = state.Trip.EvHopId;
    r.OpenedMs = at;
    r.Goal = GetBotGoalName(BotGoal(a.Goal));
    r.Situation = BotSituationName(BotSituation(a.Situation));
    r.TargetGuid = a.Target.IsEmpty() ? 0 : a.Target.GetCounter();
    r.TargetEntry = a.Target.IsEmpty() ? 0 : a.Target.GetEntry();
    r.Activity = BotActivityClassName(a.Cur);
}

void BotQuestMgr::ActSegWrite(State& state)
{
    State::Activity& a = state.Act;
    if (a.Seg.Open && !a.SegWritten)
    {
        a.SegId = sBotEventLog->OpenSegment(a.SegRow);
        a.SegWritten = true;
    }
}

void BotQuestMgr::ActSegEnd(State& state, int64 at, char const* endedBy)
{
    State::Activity& a = state.Act;
    if (!a.Seg.Open)
        return;
    a.Seg.Open = false;
    if (!a.SegWritten && at == a.SegRow.OpenedMs)
        return;     // closed in the ms it opened: never written
    ActSegWrite(state);

    // Where the running point movement stands: its path result and the distance left along its spline.
    int32 pathResult = -1;
    double pathLeft = -1.0;
    if (a.PointActive)
    {
        pathResult = a.PathResult;
        if (Player* bot = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(a.Guid)))
        {
            Movement::MoveSpline const* spline = bot->movespline.get();
            if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || spline->Finalized())
                pathLeft = 0.0;
            else
            {
                // The rest of the current spline segment, then every segment after it.
                auto const& sp = spline->_Spline();
                int32 const last = sp.last();
                int32 const next = spline->_currentSplineIdx() + 1;
                pathLeft = 0.0;
                if (next <= last)
                {
                    G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
                    pathLeft = (sp.getPoint(next) - here).length();
                    for (int32 i = next; i < last; ++i)
                        pathLeft += (sp.getPoint(i + 1) - sp.getPoint(i)).length();
                }
            }
        }
    }
    sBotEventLog->CloseSegment(at, a.SegId, endedBy, ActTotals(a, a.Seg), pathResult, pathLeft);
}

void BotQuestMgr::UpdateActivity(Player* bot)
{
    if (!sBotEventLog->Enabled())
        return;

    State* sp = nullptr;
    char const* change = nullptr;
    int64 now = 0;
    BotActivityClass c = BotActivityClass::Unclassified;
    uint8 goal = 0, situation = 0;
    ObjectGuid target;
    double step = 0.0;
    bool sameMap = false, newMove = false;
    {
        BotPerf::Scope const perfScope(BotPerf::Id::BotActivity);
        BotGoal const g = sBotMgr->GetBotGoal(bot);
        sp = FindState(bot->GetGUID());
        if (!sp)
        {
            // A bot that is not questing has no controller state and no spans: nothing to account into.
            if (g != BotGoal::Questing)
                return;
            sp = &StateFor(bot->GetGUID());
        }
        State& state = *sp;
        State::Activity& a = state.Act;
        if (a.Ending)
            return;
        a.Guid = bot->GetGUID().GetCounter();
        now = BotEventLog::NowMs();

        // The move since the last update: 2D, same map only (a map change is a teleport: counted 0).
        float const x = bot->GetPositionX(), y = bot->GetPositionY();
        sameMap = a.HasPos && a.Map == bot->GetMapId();
        if (sameMap)
            step = std::hypot(double(x) - a.X, double(y) - a.Y);
        bool const moved = step > 0.01;

        // Re-path, the one definition: an update that finds a point movement running a spline id it has not seen
        // before (a new MovePoint, a leg handed over, or the point generator relaunching its path).
        bool const point = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
        if (point && !bot->movespline->Finalized() && bot->movespline->GetId() != a.SplineId)
        {
            a.SplineId = bot->movespline->GetId();
            newMove = true;
            G3D::Vector3 const& end = bot->movespline->FinalDestination();
            uint32 pathType = 0;
            a.PathResult = BotSteer::LegPathResult(bot->GetGUID(), end.x, end.y, pathType) ? int32(pathType) : -1;
        }

        // The classes, the first that matches wins.
        bool interaction = !bot->GetLootGUID().IsEmpty();
        if (!interaction)
        {
            ObjectGuid const src = bot->PlayerTalkClass->GetInteractionData().SourceGuid;
            if (!src.IsEmpty())
                if (WorldObject const* o = ObjectAccessor::GetWorldObject(*bot, src))
                    interaction = bot->IsWithinDist(o, 10.0f);
        }
        if (!bot->IsAlive() || bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
            c = BotActivityClass::Dead;
        else if (bot->IsInFlight() || bot->GetTransport() || bot->GetVehicle() || bot->IsBeingTeleported() || bot->IsFlying()
            || (a.HasPos && !sameMap))
            c = BotActivityClass::Transit;
        else if (bot->IsInCombat())
            c = BotActivityClass::Combat;
        else if (state.RetreatActive)
            c = BotActivityClass::Retreat;
        else if (state.RestActive)
            c = BotActivityClass::Rest;
        else if (bot->IsNonMeleeSpellCast(false) || interaction)
            c = BotActivityClass::Cast;
        else if (!a.HasPos)
            c = BotActivityClass::Unclassified;     // no movement reading yet (the first update)
        else if (point && moved)
            c = BotActivityClass::Walking;
        else if (moved)
            c = BotActivityClass::MovingOther;
        else
            c = BotActivityClass::Standing;

        goal = uint8(g);
        situation = uint8(state.Layer.Situation);
        target = state.Layer.Target;

        if (a.Seg.Open)
        {
            if (goal != a.Goal)
                change = "goal";
            else if (situation != a.Situation)
                change = "situation";
            else if (target != a.Target)
                change = "target";
            else if (c != a.Cur)
                change = "activity";
            else if (newMove)
                change = "move";
        }

        a.PointActive = point;
        a.HasPos = true;
        a.Map = bot->GetMapId();
        a.X = x;
        a.Y = y;
    }

    State& state = *sp;
    State::Activity& a = state.Act;
    // A segment that changes ends at the last flush and the next starts there: the interval since belongs to the
    // new one, whose class it is counted in.
    bool const first = !a.LastMs;
    if (change)
        ActSegEnd(state, a.LastMs, change);
    a.Goal = goal;
    a.Situation = situation;
    a.Target = target;
    a.Cur = c;
    if (first)
        a.LastMs = now;
    if (!a.Seg.Open)
        ActSegStart(state, a.LastMs);

    ActFlush(a, now);
    if (sameMap)
    {
        a.OdometerYd += step;
        for (State::ActivitySnap* snap : { &a.Attempt, &a.Trip, &a.Hop, &a.Seg })
            if (snap->Open && step > snap->MaxStepYd)
                snap->MaxStepYd = step;
    }
    if (newMove)
        ++a.Repaths;
    ActSegWrite(state);
}

// --- a step the bot cannot complete stops it ------------------------

void BotQuestMgr::LoadStoppedBots()
{
    std::string const build = GitRevision::GetHash();
    std::string escaped = build;
    CharacterDatabase.EscapeString(escaped);

    // Each row of another build is released here (one Pool.park.released per row, deleted by guid below),
    // except a step_kills_bot row whose guid was already released once at the same guide/step/quest
    // (`bot_stop_release`): that row is kept (Pool.park.kept), so the bot is not sent back to die there again.
    uint32 stale = 0;
    std::vector<uint64> released;
    if (QueryResult result = CharacterDatabase.Query(Trinity::StringFormat(
            "SELECT guid, guide_key, step, reason, build, quest_id FROM bot_stopped WHERE build <> '{}'", escaped).c_str()))
    {
        do
        {
            Field* f = result->Fetch();
            uint64 const guid = f[0].GetUInt64();
            std::string const guide = f[1].GetString();
            uint32 const step = f[2].GetUInt32();
            std::string const reason = f[3].GetString();
            std::string const stopBuild = f[4].GetString();
            uint32 const questId = f[5].GetUInt32();
            std::string guideEsc = guide;
            CharacterDatabase.EscapeString(guideEsc);
            if (reason == "step_kills_bot")
            {
                if (QueryResult rel = CharacterDatabase.Query(Trinity::StringFormat(
                        "SELECT release_build FROM bot_stop_release WHERE guid = {} AND guide_key = '{}' AND step = {} AND quest_id = {}",
                        guid, guideEsc, step, questId).c_str()))
                {
                    BotEvent("Pool", "park", "kept").By("framework").GuidCounter(guid).Str("reason", "step_kills_bot_repeat")
                        .Str("guide", guide).UInt("step", step).UInt("quest_id", questId).Str("stop_reason", reason)
                        .Str("stop_build", stopBuild).Str("release_build", (*rel)[0].GetString()).Emit();
                    continue;
                }
                std::string reasonEsc = reason, stopEsc = stopBuild;
                CharacterDatabase.EscapeString(reasonEsc);
                CharacterDatabase.EscapeString(stopEsc);
                BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
                    "REPLACE INTO bot_stop_release (guid, guide_key, step, quest_id, reason, stop_build, release_build) "
                    "VALUES ({}, '{}', {}, {}, '{}', '{}', '{}')", guid, guideEsc, step, questId, reasonEsc, stopEsc, escaped).c_str()); });
            }
            ++stale;
            released.push_back(guid);
            BotEvent("Pool", "park", "released").By("framework").GuidCounter(guid).Str("reason", "build_changed")
                .Str("guide", guide).UInt("step", step).Str("stop_reason", reason)
                .Str("stop_build", stopBuild).Emit();
        } while (result->NextRow());
    }
    for (uint64 guid : released)
        BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "DELETE FROM bot_stopped WHERE guid = {} AND build <> '{}'", guid, escaped).c_str()); });
    BotEvent("Debug", "startup", "stops_cleanup").By("framework").UInt("deleted", stale).Str("build", build).Emit();

    std::lock_guard<std::mutex> lock(_stopMutex);
    _stopped.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT guid, guide_key, step, reason FROM bot_stopped"))
    {
        do
        {
            Field* f = result->Fetch();
            _stopped.insert(ObjectGuid::Create<HighGuid::Player>(f[0].GetUInt64()));
            BotEvent("Debug", "startup", "stops_row").By("framework").GuidCounter(f[0].GetUInt64()).Str("guide", f[1].GetString())
                .UInt("step", f[2].GetUInt32()).Str("reason", f[3].GetString()).Emit();
        } while (result->NextRow());
    }
    BotEvent("Debug", "startup", "stops").By("framework").UInt("stopped", _stopped.size()).Emit();
}

bool BotQuestMgr::IsStepStopped(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_stopMutex);
    return _stopped.count(guid) != 0;
}

uint32 BotQuestMgr::ResumeStopped(ObjectGuid guid, char const* why)
{
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        if (!_stopped.erase(guid))
            return 0;
    }
    {
        BotEvent released("Pool", "park", "released");
        released.Guid(guid).By("gm").Str("reason", why);
        if (QueryResult row = CharacterDatabase.Query(Trinity::StringFormat(
                "SELECT guide_key, step, reason FROM bot_stopped WHERE guid = {}", guid.GetCounter()).c_str()))
            released.Str("guide", (*row)[0].GetString()).UInt("step", (*row)[1].GetUInt32()).Str("stop_reason", (*row)[2].GetString());
        released.Emit();
    }
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
        "DELETE FROM bot_stopped WHERE guid = {}", guid.GetCounter()).c_str()); });
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
        "DELETE FROM bot_stop_release WHERE guid = {}", guid.GetCounter()).c_str()); });

    SetOpenHint(guid.GetCounter(), "gm_resume", true);

    // A stopped bot a GM logged in by hand idles with no route state: drop whatever it has,
    // so the resumed route starts from the persisted cursor (the same step) with a fresh budget.
    if (State* state = FindState(guid))
        state->Halted = false;
    return 1;
}

uint32 BotQuestMgr::ResumeAllStopped(std::vector<ObjectGuid>* cleared, char const* why)
{
    std::vector<ObjectGuid> guids;
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        guids.assign(_stopped.begin(), _stopped.end());
    }
    uint32 count = 0;
    for (ObjectGuid const& guid : guids)
        if (ResumeStopped(guid, why))
        {
            ++count;
            if (cleared)
                cleared->push_back(guid);
        }
    return count;
}

void BotQuestMgr::NoteTeleport(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_teleportMutex);
    _teleported.insert(guid);
}

bool BotQuestMgr::TakeTeleport(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_teleportMutex);
    return _teleported.erase(guid) != 0;
}

std::vector<std::pair<ObjectGuid, char const*>> BotQuestMgr::TakePendingLogouts()
{
    std::lock_guard<std::mutex> lock(_stopMutex);
    std::vector<std::pair<ObjectGuid, char const*>> out;
    out.swap(_pendingLogouts);
    return out;
}

void BotQuestMgr::FailStep(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail)
{
    if (!bot || state.Halted || !state.Route || state.Step >= state.Route->Steps.size())
        return;

    std::string const guide = state.Route->Key;
    uint32 const stepIndex = state.Step;
    BotGuideStep const& step = state.Route->Steps[stepIndex];
    if (!questId)
        questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);

    StopCombat(bot, state);
    state.Halted = true;
    state.GrindStep = UINT32_MAX;

    if (state.FailStepIndex != stepIndex || state.StepAttempts < 1)
    {
        // Today's budget is spent once: relog (logout + the pool's login) and retry this very
        // step. The step and its count are persisted with the cursor (`fail_step`,
        // `step_attempts`), wherever the resumed cursor lands.
        state.FailStepIndex = stepIndex;
        state.StepAttempts = 1;
        SaveRouteCursor(bot, state);
        BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", guide).UInt("step", stepIndex)
            .UInt("zygor_step", step.Order).Str("action", ActionName(step.Action)).UInt("quest_id", questId)
            .Str("reason", reason).Str("detail", detail).UInt("framework_attempts", state.StepAttempts)
            .Str("then", "relog").Emit();
        CloseAttemptEvent(state, "failed", reason);
    }
    else
    {
        state.StepAttempts = 2;
        SaveRouteCursor(bot, state);

        std::string const build = GitRevision::GetHash();
        std::string g = guide, r = reason, d = detail, b = build;
        CharacterDatabase.EscapeString(g);
        CharacterDatabase.EscapeString(r);
        CharacterDatabase.EscapeString(d);
        CharacterDatabase.EscapeString(b);
        BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "REPLACE INTO bot_stopped (guid, kind, guide_key, step, quest_id, reason, detail, attempts, build, stopped_at) "
            "VALUES ({}, 'quest', '{}', {}, {}, '{}', '{}', {}, '{}', NOW())",
            bot->GetGUID().GetCounter(), g, stepIndex, questId, r, d, uint32(state.StepAttempts), b).c_str()); });
        {
            std::lock_guard<std::mutex> lock(_stopMutex);
            _stopped.insert(bot->GetGUID());
        }
        BotEvent("Pool", "park", "parked").Bot(bot).By("framework").Str("kind", "stop").Str("stop_kind", "quest")
            .Str("guide", guide).UInt("step", stepIndex).Str("reason", reason).Str("detail", detail)
            .UInt("quest_id", questId).UInt("attempts", state.StepAttempts).Emit();
        BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", guide).UInt("step", stepIndex)
            .UInt("zygor_step", step.Order).Str("action", ActionName(step.Action)).UInt("quest_id", questId)
            .Str("reason", reason).Str("detail", detail).UInt("framework_attempts", state.StepAttempts)
            .Str("then", "stop").Emit();
        CloseAttemptEvent(state, "failed", reason);
    }

    std::lock_guard<std::mutex> lock(_stopMutex);
    _pendingLogouts.emplace_back(bot->GetGUID(), state.StepAttempts >= 2 ? "step_stopped" : "step_relog");
}

bool BotQuestMgr::Grind(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool done,
    std::string const& gate)
{
    uint32 const now = getMSTime();
    float const radius = std::max(10.0f, sBotConfig->Questing.GrindRadius);
    uint32 const budgetMin = uint32(std::max(1, sBotConfig->Questing.GrindBudget));

    if (state.GrindStep != state.Step)
    {
        if (done)
            return false;   // nothing to grind, and no grind of this step to close

        state.GrindStep = state.Step;
        state.GrindStartMs = now;
        state.GrindStartLevel = uint8(bot->GetLevel());
        state.GrindKills = 0;
        state.GrindNoMobMs = 0;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.GrindX, state.GrindY, state.GrindZ))
        {
            state.GrindX = bot->GetPositionX();
            state.GrindY = bot->GetPositionY();
            state.GrindZ = bot->GetPositionZ();
        }
        BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "start")
            .UInt("step", state.Step).Str("action", ActionName(step.Action)).UInt("level", uint32(bot->GetLevel())).Str("gate", gate)
            .Real("radius", radius).Real("x", state.GrindX).Real("y", state.GrindY).UInt("budget_min", budgetMin).Emit();
    }

    float const minutes = float(now - state.GrindStartMs) / float(MINUTE * IN_MILLISECONDS);
    auto const describe = [&](char const* outcome)
    {
        return Trinity::StringFormat("level {} -> {}, {:.1f} min, {} kill(s), gate {}{}",
            uint32(state.GrindStartLevel), uint32(bot->GetLevel()), minutes, state.GrindKills, gate, outcome);
    };

    if (done)
    {
        std::string const detail = describe("");
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND, detail);
        BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "done")
            .UInt("step", state.Step).Str("action", ActionName(step.Action)).UInt("start_level", uint32(state.GrindStartLevel))
            .UInt("level", uint32(bot->GetLevel())).Real("minutes", minutes).UInt("kills", state.GrindKills).Str("gate", gate).Emit();
        state.GrindStep = UINT32_MAX;
        RefreshStepBudget(state, now);
        return false;
    }

    // The grind owns the step: its own budget bounds it, not the step's interaction clock.
    RefreshStepBudget(state, now);

    if (minutes >= float(budgetMin))
    {
        std::string const detail = describe(Trinity::StringFormat("; Bot.Questing.GrindBudget = {} min spent", budgetMin).c_str());
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        return true;
    }

    // The target layer fights the grind - its `grinding` situation ranks the grind
    // area's mobs, and it counts the kills - so this runs on a tick it had nothing to engage.
    if (bot->GetDistance2d(state.GrindX, state.GrindY) > radius)
    {
        BOT_QUEST_DIAG(bot, state, "walking back to the grind area", gate);
        WalkToTarget(bot, state, state.GrindX, state.GrindY, state.GrindZ);
        return true;
    }

    if (!state.GrindNoMobMs)
        state.GrindNoMobMs = now;
    if (now - state.GrindNoMobMs >= GRIND_NO_MOB_GRACE_MS)
    {
        std::string const detail = describe(Trinity::StringFormat(
            "; no killable mob (gives XP, level <= {}) within Bot.Questing.GrindRadius = {:.0f} yd for {} s",
            uint32(bot->GetLevel()), radius, GRIND_NO_MOB_GRACE_MS / IN_MILLISECONDS).c_str());
        RecordProblem(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_LEVEL_GRIND_FAILED, detail);
        return true;
    }
    BOT_QUEST_DIAG(bot, state, "grind: no killable mob in range yet", gate);
    return true;
}

void BotQuestMgr::DoDing(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.DingLevel)
    {
        BOT_QUEST_DIAG(bot, state, "ding step without a level");
        FailStep(bot, state, 0, STOP_DING_NO_LEVEL, "the compiled `ding` row carries no ding_level");
        return;
    }

    std::string const gate = "ding " + std::to_string(step.DingLevel);
    if (bot->GetLevel() >= step.DingLevel)
    {
        Grind(bot, state, step, 0, true, gate);     // closes this step's grind row, if it ground
        state.EvDoneWhy = "ding_gate_met";
        Advance(bot, state);
        return;
    }

    Grind(bot, state, step, 0, false, gate);
}

bool BotQuestMgr::IsStepSatisfied(Player* bot, BotGuideStep const& step, uint32 questId) const
{
    // A bound row has one done rule, whatever its action.
    if (step.Bound)
        return IsBoundStepDone(bot, step);

    QuestStatus const status = bot->GetQuestStatus(questId);
    bool const rewarded = status == QUEST_STATUS_REWARDED || bot->IsQuestRewarded(questId);
    // A `|future` step is performed before the quest is in the log, so NONE is not "done".
    bool const finished = rewarded || (status == QUEST_STATUS_NONE && !step.HasFuture) || status == QUEST_STATUS_COMPLETE;

    switch (step.Action)
    {
        // Travel and interaction legs do nothing for a quest that is done with.
        case BotGuideAction::Goto:
        case BotGuideAction::Talk:
        case BotGuideAction::Target:
        case BotGuideAction::Zone:
            return rewarded;
        // An `accept` is worth trying while the quest can still be taken; the
        // step itself decides that (class/race variants get rejected in one tick
        // without travelling anywhere) once it is on the log there is nothing
        // left to accept.
        case BotGuideAction::Accept:
        {
            // A turn-in-type quest is handed in by its accept step (DoTurnInTypeAccept), so it is
            // only done once rewarded, whatever the log holds.
            Quest const* acceptQuest = sObjectMgr->GetQuestTemplate(questId);
            if (IsPureTurnInQuest(acceptQuest))
                return rewarded;
            // One alternative of an `|or` accept group - any alternative held or done satisfies it.
            for (uint32 alt : step.OrQuests)
                if (bot->GetQuestStatus(alt) != QUEST_STATUS_NONE || bot->IsQuestRewarded(alt))
                    return true;
            return status != QUEST_STATUS_NONE;
        }
        // Nothing to turn in while the quest is not on the log (or already
        // rewarded); an INCOMPLETE quest is deliberately *not* satisfied, because
        // the turn-in is what rewinds to its unfinished objective.
        case BotGuideAction::TurnIn:
            return rewarded || status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED;
        // Objective legs - including `kill`, whose credit is only ever the
        // quest's own objective progress - are done when the quest is complete,
        // rewarded or not on the log at all. A `click` leg is the same: the object
        // is used for the step's quest, so a quest that is done with has nothing
        // left to click.
        // A `collect` of a source item (not an objective of its quest,
        // IsCollectSourceItemStep) is also done once the bot holds the item - the
        // quest only finishes after a later step turns it into the objective item.
        case BotGuideAction::Collect:
            return finished || StepOwnObjectiveFull(bot, step, questId) || (IsCollectSourceItemStep(step) && bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true));
        // An objective step whose `|complete` is a zone change made through a portal at its point is done
        // once the bot is in that zone, not when its quest is complete (FindStepZoneExitCaster).
        // A completable arrival row (IsCompletableArrivalRow) is done when its quest is turned in or by the
        // goto distance test - a quest complete in the log does not walk the bot there ("Teleport Upstairs |goto ...
        // < 10 |noway |c |q 12657" is complete the moment 12657 is accepted). An incomplete quest keeps the plain rule:
        // the step's own action waits at the point for its credit.
        case BotGuideAction::Objective:
            if (status == QUEST_STATUS_COMPLETE && !rewarded && IsCompletableArrivalRow(step))
                return AtArrivalRowPoint(bot, step) && !FindStepZoneExitCaster(bot, step);
            // The row's own objective (`|q Q/N`) full while the quest's others are open is the row done too:
            // an objective credited by a script before its row ("Complete the Earthcrawl Mines Objectives
            // |q 78464/6") must not send the bot to the row's map.
            return (finished || StepOwnObjectiveFull(bot, step, questId)) && !FindStepZoneExitCaster(bot, step);
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Complete:
        case BotGuideAction::Use:
        case BotGuideAction::Cast:
        case BotGuideAction::Buy:
            return finished;
        // A `click` row is done too once its own objective (`|q Q/N`) is full.
        case BotGuideAction::Click:
            return finished || StepOwnObjectiveFull(bot, step, questId);
        // A repeated `home <inn>`: the bind is already within 50 yd of the step point.
        case BotGuideAction::Home:
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            return sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && bot->m_homebind.GetMapId() == bot->GetMapId()
                && bot->m_homebind.GetExactDist(x, y, z) <= 50.0f;
        }
        default:
            return false;
    }
}

uint32 BotQuestMgr::SkipSatisfiedSteps(Player* bot, State& state, uint32 maxSteps)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestSkipSteps);
    if (!state.Route)
        return 0;

    ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "skipped");
    uint32 skipped = 0;
    uint32 lastQuest = state.CurrentQuest;

    while (skipped < maxSteps && state.Step < state.Route->Steps.size())
    {
        // The step's jumps on every skip pass (a pending completion jump, then the entry jumps).
        if (uint32 const jumped = ApplyStepJumps(bot, state))
        {
            skipped += jumped;
            continue;
        }
        if (IsJumpHeldStep(state))
            break;                              // the step completes only through its jumps

        BotGuideStep const& step = state.Route->Steps[state.Step];

        // The quest the step serves: its own, else one from the same guide step
        // group (Zygor puts the quest id on the `collect`/`turnin` line and not on
        // the `kill` that feeds it), else the last quest the guide mentioned. The
        // steps that carry no quest id at all - travel hints, `talk` legs - are
        // the expensive ones to walk to, so they follow that last quest.
        uint32 sideQuest = 0;
        if (!step.QuestId)
        {
            uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
            for (uint32 i = state.Step + 1; i < limit; ++i)
            {
                BotGuideStep const& candidate = state.Route->Steps[i];
                if (candidate.Order != step.Order)
                    break;
                if (candidate.QuestId)
                {
                    sideQuest = candidate.QuestId;
                    break;
                }
            }
        }

        // Nothing behind it either: the step opens the route (a `goto` or a `talk`
        // before the first accept), so use the first quest-bearing step ahead.
        if (!step.QuestId && !sideQuest && !lastQuest)
        {
            uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
            for (uint32 i = state.Step + 1; i < limit; ++i)
                if (state.Route->Steps[i].QuestId)
                {
                    sideQuest = state.Route->Steps[i].QuestId;
                    break;
                }
        }

        if (step.QuestId)
            lastQuest = step.QuestId;
        else if (sideQuest)
            lastQuest = sideQuest;

        uint32 const questId = step.QuestId ? step.QuestId : lastQuest;
        // A quest-less coordinate row before its step's completable arrival row is the walk that gets there
        // (the teleport pad): it is done when that arrival row is, not when the quest is complete in the log.
        BotGuideStep const* const arrival = ArrivalRowAfter(*state.Route, state.Step);
        bool const satisfied = arrival ? IsStepSatisfied(bot, *arrival, arrival->QuestId)
            : questId && IsStepSatisfied(bot, step, questId);

        // An unbound step's Zygor `|complete` is ORed with the action's done rule, on every pass
        // (also a step with no quest id). An unknown/unparsed row counts false. The per-kind counters are fed
        // only by the advancing evaluation, so a step that stays false does not grow them each tick. A bound
        // row keeps its own rule (IsBoundStepDone).
        if (!satisfied && !step.Bound && step.HasComplete
            && EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr))
        {
            std::string trace;
            EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, true, &trace, nullptr);
            // Keep only the alts whose rows are all true (the satisfied alt).
            std::map<std::string, std::pair<bool, std::string>> alts;
            std::istringstream in(trace);
            for (std::string line; std::getline(in, line);)
            {
                size_t const colon = line.find(':');
                if (colon == std::string::npos)
                    continue;
                auto& a = alts.try_emplace(line.substr(0, colon), true, std::string()).first->second;
                a.first = a.first && line.size() >= 7 && line.compare(line.size() - 7, 7, " = true") == 0;
                a.second += (a.second.empty() ? "" : ", ") + line.substr(colon + 2, line.size() - colon - 2 - (line.size() >= 7 ? 7 : 0));
            }
            std::string satisfiedAlt;
            for (auto const& [name, a] : alts)
                if (a.first)
                {
                    satisfiedAlt = "(" + name.substr(name.find_first_not_of(' ')) + ": " + a.second + ")";
                    break;
                }
            BOT_QUEST_DIAG(bot, state, "cond complete=true advance", satisfiedAlt);
            BotGuideCondMaybeLogCounters();
            Advance(bot, state);
            ++skipped;
            continue;
        }

        if (!satisfied)
            break;                              // the live frontier: stop here
        // An `|invehicle` leg whose ride click just credited its row (Empowered Dragonhawk 237221's click is the
        // "Mount" objective's kill credit) is held until the seat its click summoned joins (VehicleJoinEvent, next update):
        // DriveVehicleLeg then records the seat and hands the controlled vehicle to the following rows.
        if (IsBoardingVehicleLeg(bot, state, step))
            break;
        // A `|walk` row is walked through, not skipped, while a row after it still needs doing.
        // Except a walk out of a building for a bot already out of it (PassWalkOutRow).
        if (step.ForceWalk && ForceWalkLeadsIn(bot, state, state.Step, questId) && !PassWalkOutRow(bot, state, state.Step))
            break;

        if (step.QuestId)
            state.CurrentQuest = step.QuestId;

        if (step.Bound)
        {
            uint32 const before = state.Step;
            AdvancePastBoundGroup(bot, state);
            skipped += std::max<uint32>(1, state.Step - before);
            continue;
        }

        Advance(bot, state);
        ++skipped;
    }
    // A completion jump the last Advance chose.
    skipped += ApplyStepJumps(bot, state);

    return skipped;
}

void BotQuestMgr::OnBotResurrected(Player* bot)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return;

    State& state = (*stp);

    state.DeathMs = 0;
    // A step that keeps killing the bot must not refresh its own watchdog: the
    // corpse-recovery layer revives the bot a few seconds later, so the refresh
    // would restart the step's budget on every death and the timeout that is
    // supposed to end the loop would never fire. The first
    // DEATH_WATCHDOG_REFRESH_MAX resurrections still hand the interrupted step a
    // fresh budget - a single death must resume the step normally - and after
    // that the step's own timeout governs again, whatever
    // DEATH_GIVEUP_COUNT says. Objective progress clears the counter (see
    // `UpdateBot`), so a bot that is still crediting its objective keeps its
    // budget however many times it dies.
    ++state.DeathCount;
    ++state.Hist.Deaths;

    if (state.DeathCount <= DEATH_WATCHDOG_REFRESH_MAX)
        RefreshStepBudget(state, getMSTime());     // fresh watchdog budget

    state.HazardAvoidActive = false;
    state.HazardSource.Clear();
    state.HazardAvoidCount = 0;
    // A death ends any retreat: the bot comes back at full health somewhere
    // else, and the fight it was running from is not the fight it will resume.
    state.RetreatActive = false;
}

void BotQuestMgr::CloseRetreat(Player* bot, char const* endedBy)
{
    if (!bot)
        return;
    State* const stp = FindState(bot->GetGUID());
    if (!stp || !(*stp).RetreatActive)
        return;
    State& state = *stp;
    uint32 attackers = 0;
    for (Unit* const a : bot->getAttackers())
        if (a && a->IsAlive())
            ++attackers;
    BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .Str("ended_by", endedBy).UInt("ms", getMSTime() - state.RetreatStartMs).Real("hp", bot->IsAlive() ? bot->GetHealthPct() : 0.0f)
        .Real("recover_pct", sBotConfig->Retreat.RecoverPct)
        .UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
    state.RetreatActive = false;
}

void BotQuestMgr::NoteBotKilled(Player* bot, Unit* killer)
{
    if (!bot || !killer || killer == bot || !killer->IsAlive())
        return;
    Creature const* const creature = killer->ToCreature();
    if (!creature)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp || !stp->Route || stp->Step >= stp->Route->Steps.size())
        return;
    State& state = *stp;
    BotGuideStep const& step = state.Route->Steps[state.Step];

    // An objective creature of the step: one the target layer was handed, one the row names, or the creature an open
    // kill objective of the step's quest counts (itself or its kill credit).
    uint32 const entry = creature->GetEntry();
    bool objective = std::ranges::find(state.LayerHints.Entries, entry) != state.LayerHints.Entries.end();
    if (!objective)
    {
        std::vector<uint32> const named = step.NpcEntries();
        objective = std::ranges::find(named, entry) != named.end();
    }
    uint32 const questId = ResolveStepQuest(state, step);
    if (!objective && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId))
        {
            CreatureTemplate const* const cInfo = creature->GetCreatureTemplate();
            for (QuestObjective const& o : quest->GetObjectives())
            {
                if (o.Type != QUEST_OBJECTIVE_MONSTER || o.ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, questId, o))
                    continue;
                uint32 const credit = uint32(o.ObjectID);
                if (credit == entry || std::ranges::find(cInfo->KillCredit, credit) != std::end(cInfo->KillCredit))
                {
                    objective = true;
                    break;
                }
            }
        }
    if (!objective)
        return;

    float const hpPct = creature->GetHealthPct();
    if (hpPct < OUTMATCHED_TARGET_HP_PCT)
        return;

    ++state.OutmatchedDeaths;
    state.OutmatchedEntry = entry;
    state.OutmatchedName = creature->GetName();
    state.OutmatchedHpPct = hpPct;
}

BotQuestMgr::CombatContext BotQuestMgr::GetCombatContext(Player const* bot) const
{
    CombatContext c;
    if (!bot)
        return c;
    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return c;
    State const& state = *stp;
    c.Attempt = state.EvAttemptId;
    c.Trip = state.Trip.EvTripId;
    c.DeathsAtStep = state.DeathCount;
    c.Retreating = state.RetreatActive;
    if (state.Route)
    {
        c.Step = int64(state.Step);
        c.Guide = state.Route->Key;
        if (state.Step < state.Route->Steps.size())
            c.QuestId = state.Route->Steps[state.Step].QuestId;
    }
    return c;
}

std::string BotQuestMgr::GetFrontier(Player* bot) const
{
    if (!bot)
        return {};

    State* const stp = FindState(bot->GetGUID());
    if (!stp || !(*stp).Route)
        return {};

    BotGuideRoute const* route = (*stp).Route;

    // Only the last segment of the guide key is interesting in a one-line
    // listing ("Human Starter"), and the step shows how far into it the bot is.
    std::string name = route->Key;
    if (std::size_t const slash = name.rfind('\\'); slash != std::string::npos)
        name = name.substr(slash + 1);

    return Trinity::StringFormat("{}@{}/{}", name, (*stp).Step, uint32(route->Steps.size()));
}

void BotQuestMgr::ForgetProgress(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_stuckMutex);
    _stuckSnap.erase(guid);
}

void BotQuestMgr::TrackProgress(Player* bot, State& state, uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestTrackProgress);
    // Cheap throttle: the clocks are minutes long.
    if (state.NextTrackMs && int32(now - state.NextTrackMs) < 0)
        return;
    state.NextTrackMs = now + 5000;

    uint8 const level = uint8(bot->GetLevel());
    uint32 const played = bot->GetTotalPlayedTime();
    if (level >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
    {
        ForgetProgress(bot->GetGUID());
        return;
    }

    if (!state.ProgressSeeded || level != state.TrackLevel)
    {
        bool const seed = !state.ProgressSeeded;
        state.ProgressSeeded = true;
        state.TrackLevel = level;
        state.LevelWarned = false;
        state.LevelPlayedS = played;
        if (seed)
        {
            // A restart keeps the stored row; only a missing one is seeded with "now".
            CharacterDatabasePreparedStatement* sel = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_LEVEL_HISTORY);
            sel->setUInt64(0, bot->GetGUID().GetCounter());
            sel->setUInt8(1, level);
            if (PreparedQueryResult res = BotPerf::Timed(BotPerf::Id::SyncLevelHistory, [&] { return CharacterDatabase.Query(sel); }))
                state.LevelPlayedS = std::min(played, (*res)[0].GetUInt32());
        }
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(
            seed ? CHAR_INS_BOT_LEVEL_SEED : CHAR_REP_BOT_LEVEL_HISTORY);
        stmt->setUInt64(0, bot->GetGUID().GetCounter());
        stmt->setUInt8(1, level);
        stmt->setUInt32(2, played);
        stmt->setString(3, bot->GetName());
        CharacterDatabase.Execute(stmt);
    }

    std::string const& key = state.Route->Key;
    if (state.TrackKey != key || state.TrackStep != state.Step)
    {
        bool const first = state.TrackStep == UINT32_MAX;
        state.TrackKey = key;
        state.TrackStep = state.Step;
        state.StepWarned = false;
        state.StepPlayedS = played;
        if (first)
        {
            BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID());
            if (cursor && cursor->GuideKey == key && CursorIndexIn(*state.Route, *cursor) == state.Step
                && cursor->StepPlayedS && cursor->StepPlayedS <= played)
                state.StepPlayedS = cursor->StepPlayedS;
        }
        state.CursorDirty = true;
    }

    uint32 const levelLimit = uint32(std::max<int32>(0, sBotConfig->Problems.LevelStallMinutes));
    uint32 const stepLimit = uint32(std::max<int32>(0, sBotConfig->Problems.StepDwellMinutes));
    uint32 const levelMin = (played - std::min(played, state.LevelPlayedS)) / 60;
    uint32 const dwellMin = (played - std::min(played, state.StepPlayedS)) / 60;
    bool const levelStalled = levelLimit && levelMin > levelLimit;
    bool const stepStalled = stepLimit && dwellMin > stepLimit;

    if (levelStalled && !state.LevelWarned)
    {
        state.LevelWarned = true;
        GuideEv("step", "stuck", bot, state).Str("kind", "level").UInt("level", uint32(level)).UInt("level_min", levelMin).Str("guide", key)
            .UInt("dwell_min", dwellMin).Emit();
    }
    if (stepStalled && !state.StepWarned)
    {
        state.StepWarned = true;
        GuideEv("step", "stuck", bot, state).Str("kind", "step").Str("guide", key).UInt("dwell_min", dwellMin).UInt("level", uint32(level)).Emit();
    }

    StuckInfo info;
    info.Name = bot->GetName();
    info.Level = level;
    info.LevelMinutes = levelMin;
    info.DwellMinutes = dwellMin;
    info.GuideKey = key;
    info.Step = state.Step;
    info.LevelStalled = levelStalled;
    info.StepStalled = stepStalled;
    std::lock_guard<std::mutex> lock(_stuckMutex);
    _stuckSnap[bot->GetGUID()] = { now, std::move(info) };
}

std::vector<BotQuestMgr::StuckInfo> BotQuestMgr::GetStuckInfos(uint32& levelLimitMin, uint32& stepLimitMin) const
{
    levelLimitMin = uint32(std::max<int32>(0, sBotConfig->Problems.LevelStallMinutes));
    stepLimitMin = uint32(std::max<int32>(0, sBotConfig->Problems.StepDwellMinutes));
    std::vector<StuckInfo> out;
    uint32 const now = getMSTime();
    std::lock_guard<std::mutex> lock(_stuckMutex);
    for (auto const& [guid, entry] : _stuckSnap)
        if (now - entry.first < 60000)      // a bot that stopped ticking (offline / non-Questing / parked) drops out
            out.push_back(entry.second);
    return out;
}

std::string BotQuestMgr::PersistedGiveUps(State const& state)
{
    std::string out;
    for (auto const& [questId, note] : state.GivenUpQuests)
        if (note.Reason == GIVEUP_OUTCLASSED)
            out += Trinity::StringFormat("{}={}:{};", questId, note.Head, note.Reason);
    return out;
}

void BotQuestMgr::RestoreGiveUps(State& state, std::string const& stored)
{
    std::string_view rest(stored);
    while (!rest.empty())
    {
        size_t const end = rest.find(';');
        std::string_view const item = rest.substr(0, end);
        rest = end == std::string_view::npos ? std::string_view() : rest.substr(end + 1);
        size_t const eq = item.find('=');
        size_t const colon = item.find(':');
        if (eq == std::string_view::npos || colon == std::string_view::npos || colon < eq)
            continue;
        uint32 const questId = uint32(std::strtoul(std::string(item.substr(0, eq)).c_str(), nullptr, 10));
        uint32 const head = uint32(std::strtoul(std::string(item.substr(eq + 1, colon - eq - 1)).c_str(), nullptr, 10));
        std::string const reason(item.substr(colon + 1));
        if (questId && reason == GIVEUP_OUTCLASSED)
            state.GivenUpQuests.emplace(questId, State::GiveUpNote{ head, reason });
    }
}

void BotQuestMgr::SaveRouteCursor(Player* bot, State& state)
{
    if (!bot || !state.Route || state.Route->Key.empty())
        return;

    // The cursor carries the step's failed attempts with where it stands: the
    // relog retry's count must survive the relog it is.
    sBotMgr->SaveBotRoute(bot->GetGUID(), state.Route->Key, state.Step,
        state.StepAttempts, state.FailStepIndex, state.StepPlayedS, CursorStepOrder(*state.Route, state.Step),
        state.RouteChained, PersistedGiveUps(state));
    state.CursorDirty = false;
    state.LastCursorSaveMs = getMSTime();
}

void BotQuestMgr::MaybeSaveRouteCursor(Player* bot, State& state, uint32 now)
{
    if (!state.CursorDirty)
        return;

    if (state.LastCursorSaveMs && now - state.LastCursorSaveMs < ROUTE_CURSOR_SAVE_MS)
        return;

    SaveRouteCursor(bot, state);
}

void BotQuestMgr::FlushRouteCursor(Player* bot)
{
    if (!bot)
        return;

    State* const stp = FindState(bot->GetGUID());
    if (!stp)
        return;

    // Always write: the bot is about to stop ticking, so whatever it is doing
    // now (even a step the throttle has not seen move yet) is what a later login
    // should resume.
    SaveRouteCursor(bot, (*stp));
}

bool BotQuestMgr::StageAtStep(Player* bot, std::string const& key, uint32 stepOrder, std::string& error, uint32& index, std::string& usedKey,
    bool clearedStop, bool restage)
{
    State* const stp = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!stp)
    {
        error = "the bot has no questing state yet (it must be on goal questing and have ticked once)";
        return false;
    }
    State& state = *stp;
    std::string const want = !key.empty() ? key : (state.Route ? state.Route->Key : std::string());
    if (want.empty())
    {
        error = "the bot is on no route and no guide key was given";
        return false;
    }
    BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(want, BotGuideMgr::FactionOf(bot));
    if (!route || route->Steps.empty())
    {
        error = Trinity::StringFormat("no route '{}' for this bot's faction", want);
        return false;
    }
    BotRouteCursor cursor;
    cursor.GuideKey = route->Key;
    cursor.StepOrder = stepOrder;
    uint32 const at = CursorIndexIn(*route, cursor);
    if (at >= route->Steps.size() || route->Steps[at].Order != stepOrder)
    {
        error = Trinity::StringFormat("route '{}' has no step_order {}", route->Key, stepOrder);
        return false;
    }

    // Refuse a stage that leaves no quest step with work for the bot. A step whose `only`
    // condition excludes the bot is skipped at entry (cond only=false), so it is no work either.
    {
        bool anyWork = false;
        for (size_t i = at; i < route->Steps.size() && !anyWork; ++i)
        {
            BotGuideStep const& st = route->Steps[i];
            if (st.QuestId && BoundRowApplies(bot, st) && !IsStepSatisfied(bot, st, st.QuestId))
                anyWork = true;
        }
        if (!anyWork)
        {
            error = Trinity::StringFormat("every quest step from {} is done for this bot", stepOrder);
            return false;
        }
    }

    // The same reset a new route pass gets (EnterRoute, which also saves the cursor at index 0),
    // then the step itself and the per-step fields `Advance` resets.
    state.Started = true;
    state.Halted = false;
    EnterRoute(bot, state, route);
    state.Step = at;
    state.EvWhy = "stage";
    SetOpenHint(bot->GetGUID().GetCounter(), "gm_stage", true);
    state.GrindStep = UINT32_MAX;
    state.GameObjectTarget.Clear();
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    state.EventStep = UINT32_MAX;
    state.EventQuest = 0;
    state.EventPhase = 0;
    state.EventStartMs = 0;
    state.EventSends = 0;
    state.EventSeated = false;
    state.EventWalkLogged = false;
    state.EventDoneQuest = 0;
    state.EventDoneTrigger = 0;
    state.EventDoneTriggerId = 0;
    state.SceneStep = UINT32_MAX;
    state.SceneUses = 0;
    state.SceneUseMs = 0;
    state.SceneWalkStep = UINT32_MAX;
    state.SceneFocusStep = UINT32_MAX;
    state.SceneSeated = false;
    ResetStepInteraction(state);
    // The staged step plans its travel afresh, as an opened step does: a stage onto the step whose trip it
    // cleared (EnterRoute) left TravelStartedStep on it, and the step walked straight at its point with no trip.
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    {
        // As EnsureStarted, a staged row whose `|only if` excludes this bot (a Horde bot staged
        // on the guide's Alliance-only Stormwind row) arms no trip: UpdateBot's off-map `|only if` skip passes it, and
        // that skip does not run while a trip is active (the trip walked toward Stormwind until its hop watchdog fired).
        uint32 const map = StepTargetMap(route, at);
        bool const onlyExcludes = at < route->Steps.size() && route->Steps[at].HasOnly
            && !EvaluateBotGuideRole(bot, route->Steps[at], BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr);
        state.RouteTravelActive = map != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, map) && !onlyExcludes;
    }
    RefreshStepBudget(state, getMSTime());
    SaveRouteCursor(bot, state);
    FlushRouteCursor(bot);

    index = at;
    usedKey = route->Key;
    // The stage a `.bots quest` edit right after it puts the cursor back on (RestageAfterQuestEdit).
    state.StagedRouteKey = route->Key;
    state.StagedOrder = stepOrder;
    state.StagedMs = getMSTime();
    BotEvent("Guide", "cursor", "staged").Bot(bot).By("gm").Str("guide", route->Key).UInt("step", at).UInt("step_order", stepOrder)
        .Bool("cleared_stop", clearedStop).Bool("restage", restage).Emit();
    return true;
}

bool BotQuestMgr::RestageAfterQuestEdit(Player* bot, uint32 questId, std::string& note)
{
    State* const stp = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!stp || stp->StagedRouteKey.empty() || getMSTimeDiff(stp->StagedMs, getMSTime()) > BOT_RESTAGE_WINDOW_MS)
        return false;

    // The quest edit changed what the steps between the stage and now were judged on: a quest removed before its
    // `add` makes every one of its steps "done" for the skip pass, which can run between the two console lines and
    // carry the cursor past the staged step. The stage is applied again, after the edit.
    std::string const key = stp->StagedRouteKey;
    uint32 const order = stp->StagedOrder;
    uint32 const from = stp->Step;
    std::string error, usedKey;
    uint32 index = 0;
    if (!StageAtStep(bot, key, order, error, index, usedKey, false, true))
        return false;
    note = Trinity::StringFormat("cursor back at the staged step_order {} (index {}; it was at index {})", order, index, from);
    BotEvent("Guide", "quest", "edited").Bot(bot).UInt("quest", questId).UInt("window_s", BOT_RESTAGE_WINDOW_MS / 1000).Str("note", note)
        .UInt("step_order", order).UInt("index", index).UInt("from_index", from).Emit();
    return true;
}

bool BotQuestMgr::ResumeRouteCursor(Player* bot, BotGuideRoute const*& route, uint32& step)
{
    route = nullptr;
    step = 0;

    if (!bot)
        return false;

    BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID());
    if (!cursor)
        return false;

    // A cursor written under a different goal is meaningless: the goal change
    // reselected a route from scratch, so start the new one at its first step
    // (and let the pre-filter seek the real frontier).
    BotGoal const goal = sBotMgr->GetBotGoal(bot);
    if (cursor->Goal != goal)
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "goal_changed").Str("recorded_goal", GetBotGoalName(cursor->Goal)).Str("goal", GetBotGoalName(goal)).Emit();
        return false;
    }

    // The stored guide may not be imported (a re-imported guide set, a guide
    // that is not in bot_guide_map): never guess a different guide, just start
    // from the selection logic.
    BotGuideRoute const* stored = sBotGuideMgr->GetRouteByKey(cursor->GuideKey, sBotGuideMgr->FactionOf(bot));
    if (!stored)
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "not_loaded").Emit();
        return false;
    }

    // A levelling bot is never *selected* onto a side guide (daily, blueprint, glyph, tutorial, `(Story Only)`):
    // SelectRoute refuses the kind. A cursor on one is kept like any other: every way a bot now holds one - its
    // previous guide's chain or a step jump (Chromie Time step 3 -> 'Intro & The Waking Shores (Story Only)'),
    // `.bots guide stage` - is a guide it was put on, and a relog does not undo it.

    route = stored;

    // The persisted Zygor step's first row in the route as loaded now (a raw index only
    // for a cursor written before `step_order` existed).
    uint32 const cursorStep = CursorIndexIn(*stored, *cursor);

    // The stored key must be a route this bot can walk *at all*: the class the
    // guide belongs to and the level band it is for are the guide's own, and a
    // cursor written before the fit gate existed (or written while the bot was
    // inside a band it has since left) is not evidence that they match. A level-15 Warrior
    // resuming `...\Warlock\Warlock Intro & Artifacts` would walk it to its last step, doing nothing at every step the
    // guide's class cannot execute. Refusing the cursor here costs one selection;
    // keeping it costs the rest of the session.
    //
    // One refusal is kept. A bot that levelled past its guide's band maximum on a map it cannot leave (the
    // Death Knight starting zone, map 609, has no exit until the chain itself sends the bot out) has no other route
    // there: the selection that follows the drop picks a guide on another map (Chromie Time) and stops on no_route at
    // every login. Its class guide is the only way out, so the cursor stays when the class fits, the level is not
    // below the minimum and no loaded travel edge leaves the bot's map.
    std::string why;
    bool aboveBandOnly = false;
    uint16 bandMax = 0;
    bool const fits = sBotGuideMgr->GuideFitsBot(cursor->GuideKey, bot->GetClass(), bot->GetLevel(), &why, &aboveBandOnly, &bandMax);
    if (!fits && aboveBandOnly && !sBotRouter->MapHasExit(bot->GetMapId(), bot))
    {
        GuideEvBot("cursor", "kept_over_band", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step)
            .UInt("level", bot->GetLevel()).UInt("band_max", bandMax).UInt("map", bot->GetMapId()).Emit();
    }
    else if (!fits)
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "not_a_route_for_bot").Str("detail", why).Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // On a map no loaded travel edge leaves (the Death Knight starting zone, map 609), a cursor whose
    // current step lies on another map is a step the bot cannot reach: only the chain that starts on this map
    // sends it out. Such a cursor (Chromie Time step 2, on map 0, written for a level-11 Death Knight) is dropped,
    // and the selection that follows picks the guide on the bot's map. A guide that starts on the bot's map keeps
    // its cursor (its later steps on another map are reached by the chain itself), and a step with no located map
    // has no opinion.
    if (uint32 const cursorStepMap = StepTargetMap(stored, cursorStep);
        cursorStepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, cursorStepMap)
        && stored->StartMapId != bot->GetMapId() && !sBotRouter->MapHasExit(bot->GetMapId(), bot)
        && !ArrivingOnMap(bot, cursorStepMap))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "step_map_unreachable")
            .UInt("step_map", cursorStepMap).UInt("map", bot->GetMapId()).Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // A cursor whose step lies on the map a pending far teleport carries the bot to is kept: the bot is
    // already leaving the map it is on.
    if (uint32 const heldMap = StepTargetMap(stored, cursorStep);
        heldMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, heldMap) && ArrivingOnMap(bot, heldMap))
    {
        GuideEvBot("cursor", "kept", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "pending_teleport")
            .UInt("step_map", heldMap).UInt("map", bot->GetMapId()).Emit();
    }

    // A persisted guide whose `condition_valid` the bot fails is dropped like one that does not fit it.
    if (!sBotGuideMgr->GuideValidOrLog(bot, cursor->GuideKey))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "condition_valid_false").Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // A stored guide whose quests are mostly dead is dropped only when a strict selection finds a
    // non-dead guide other than it; with none left the cursor is kept.
    if (uint32 quests = 0, dead = 0; sBotGuideMgr->IsGuideDead(cursor->GuideKey, &quests, &dead))
    {
        BotGuideRoute const* alt = sBotGuideMgr->SelectRouteStrict(bot);
        if (alt && alt->Key != cursor->GuideKey)
        {
            GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "dead_share").UInt("dead_quests", dead).UInt("quests", quests).Str("alternative", alt->Key).Emit();
            route = nullptr;      // the caller falls back to SelectRoute()
            return false;
        }
        GuideEvBot("cursor", "kept", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "dead_share_no_alternative").Emit();
    }

    // The bot's *content* level - not Zygor's guide label - decides whether this
    // guide is still the one for it, because the label is wide and per guide
    // (`Stormsong Valley (10-70)` is content level 30..60) while the cursor is
    // per bot. A guide whose content has not opened for the bot, or whose *next*
    // steps are content above it, is left for later rather than walked into -
    // walking it means fighting content above the bot's level, which is how the
    // `step_kills_bot` rows start. A guide the bot is still *inside* (its level
    // is within the content's band) keeps its cursor: the content scales to the
    // bot, so there is nothing to fix and no churn to cause. A guide whose
    // content level could not be resolved has no opinion here and resumes
    // exactly as before.
    uint16 const level = bot->GetLevel();
    if (stored->ContentMinLevel && !stored->ContentFitsLevel(level))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "content_above_level").UInt("content_min", stored->ContentMinLevel).UInt("level", level).Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    if (stored->ContentMinLevel && !stored->NextStepsFitLevel(cursorStep, level))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "next_steps_above_level").UInt("content_min", stored->NextStepContentMinLevel(cursorStep)).UInt("level", level).Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // A stored guide from another continent: when a travel mode can cross to that
    // map, keep it - the controller travels there before running any of its steps.
    // Only when nothing can cross is the stored guide dropped for one on the bot's
    // own map (a bot resuming an unreachable guide would otherwise wander after
    // coordinates it can never reach: observed live, two bots with a Dragonflight
    // cursor walking around Tirisfal), and a bot on a map no guide covers keeps
    // the route it has.
    uint32 const storedStepMap = StepTargetMap(stored, cursorStep);
    if (storedStepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, storedStepMap))
    {
        if (RouterReachesRouteMap(bot, stored, cursorStep, storedStepMap))
        {
            // Keep the persisted frontier (the pre-filter re-derives it after the
            // trip); a step past the end of a re-imported guide restarts it.
            if (cursorStep > stored->Steps.size())
                GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "step_past_end").UInt("steps", uint32(stored->Steps.size())).Emit();
            else
                step = cursorStep;

            return true;
        }

        // A guide whose own map is the bot's map keeps its cursor even when this
        // row's target map is unreachable: the route gives that row up or skips it.
        BotGuideRoute const* onMap = stored->MapId != bot->GetMapId() ? sBotGuideMgr->SelectRoute(bot) : nullptr;
        if (onMap && onMap->MapId == bot->GetMapId() && onMap->Key != cursor->GuideKey)
        {
            GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "other_map").UInt("guide_map", stored->MapId).UInt("map", bot->GetMapId()).Emit();
            route = nullptr;      // the caller falls back to SelectRoute()
            return false;
        }
    }

    // `step == Steps.size()` is the legitimate "route finished" cursor: the
    // route-end handling (unfinished-quest rewind, Zygor `next` chaining) then
    // runs immediately instead of a full re-walk. Anything past that is stale
    // (an edited/re-imported guide), so fall back to the guide's first step and
    // let the pre-filter re-derive the frontier.
    if (cursorStep > stored->Steps.size())
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "step_past_end").UInt("steps", uint32(stored->Steps.size())).Emit();
        return true;
    }

    step = cursorStep;
    return true;
}

namespace
{
// Total XP across levels (levels below `level` fully earned plus the current bar).
uint64 BotTotalXp(uint32 level, uint32 xp)
{
    uint64 total = xp;
    for (uint32 l = 1; l < level; ++l)
        total += sObjectMgr->GetXPForLevel(l);
    return total;
}
}

void BotQuestMgr::StampRouteEntry(Player* bot, State& state)
{
    State::RouteHist& h = state.Hist;
    h = State::RouteHist();
    if (!bot || !state.Route)
        return;

    uint32 const now = getMSTime();
    h.Open = true;
    h.Name = bot->GetName();
    h.Race = uint8(bot->GetRace());
    h.Class = uint8(bot->GetClass());
    h.RouteKey = state.Route->Key;
    h.Source = state.Route->Source;
    h.MapId = state.Route->MapId == BotGuideRoute::MAP_UNKNOWN ? 0 : state.Route->MapId;
    h.TotalSteps = uint32(state.Route->Steps.size());
    h.EnteredUnix = time(nullptr);
    h.EnteredMs = now;
    h.LastTickMs = now;
    h.LevelEntry = h.LastLevel = uint8(bot->GetLevel());
    h.XpEntry = h.LastXp = BotTotalXp(bot->GetLevel(), bot->GetXP());
    h.RewardedEntry = h.LastRewarded = bot->GetRewardedQuestCount();
    h.TransitionsAtEntry = state.RouteTransitions;
}

void BotQuestMgr::TouchRouteHist(Player* bot, State& state, uint32 now)
{
    State::RouteHist& h = state.Hist;
    if (!bot || !h.Open)
        return;

    uint32 const delta = now - h.LastTickMs;
    if (state.RouteTravelActive)
        h.TravelMs += std::min<uint32>(delta, 5000);
    h.LastTickMs = now;
    h.LastLevel = uint8(bot->GetLevel());
    uint64 const totalXp = BotTotalXp(bot->GetLevel(), bot->GetXP());
    // XP earned while travelling to the guide is not the guide's: tally it apart.
    if (state.RouteTravelActive && totalXp > h.LastXp)
        h.TravelXp += totalXp - h.LastXp;
    h.LastXp = totalXp;
    h.LastRewarded = bot->GetRewardedQuestCount();
}

void BotQuestMgr::WriteRouteExit(ObjectGuid guid, State& state, char const* reason, std::string const& successorKey)
{
    State::RouteHist& h = state.Hist;
    if (!h.Open)
        return;
    h.Open = false;

    uint32 fatal = 0, other = 0;
    for (auto const& [questId, note] : state.GivenUpQuests)
    {
        if (note.Head != questId)
            continue;
        if (note.Reason == PROBLEM_STEP_KILLS_BOT)
            ++fatal;
        else
            ++other;
    }

    uint32 const wallMs = getMSTime() - h.EnteredMs;
    uint32 const activeMs = wallMs > h.TravelMs ? wallMs - h.TravelMs : 0;
    uint32 const executed = std::min<uint32>(h.Executed, h.TotalSteps);
    uint32 const reached = std::min<uint32>(state.Step, h.TotalSteps);
    uint32 const skipped = reached > executed ? reached - executed : 0;
    uint32 const completed = h.LastRewarded > h.RewardedEntry ? uint32(h.LastRewarded - h.RewardedEntry) : 0;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_BOT_ROUTE_HISTORY);
    uint8 i = 0;
    stmt->setUInt64(i++, guid.GetCounter());
    stmt->setString(i++, h.Name);
    stmt->setUInt8(i++, h.Race);
    stmt->setUInt8(i++, h.Class);
    stmt->setString(i++, h.RouteKey);
    stmt->setUInt32(i++, h.MapId);
    stmt->setInt64(i++, int64(h.EnteredUnix));
    stmt->setInt64(i++, int64(time(nullptr)));
    stmt->setUInt64(i++, activeMs);
    stmt->setUInt8(i++, h.LevelEntry);
    stmt->setUInt64(i++, h.XpEntry);
    stmt->setUInt8(i++, h.LastLevel);
    stmt->setUInt64(i++, h.LastXp);
    stmt->setUInt32(i++, h.TotalSteps);
    stmt->setUInt32(i++, executed);
    stmt->setUInt32(i++, skipped);
    stmt->setUInt32(i++, h.Accepted);
    stmt->setUInt32(i++, completed);
    stmt->setUInt32(i++, fatal);
    stmt->setUInt32(i++, other);
    stmt->setUInt32(i++, h.Deaths);
    stmt->setUInt64(i++, h.TravelMs);
    stmt->setUInt64(i++, h.TravelXp);
    stmt->setString(i++, std::string(reason));
    if (successorKey.empty())
        stmt->setNull(i++);
    else
        stmt->setString(i++, successorKey);
    stmt->setUInt32(i++, state.RouteTransitions);
    stmt->setString(i++, h.Source);
    CharacterDatabase.Execute(stmt);

    // The row just written joins this bot's death memory, so a route it
    // keeps dying in is avoided from this exit on, not only after the next login.
    if (h.Deaths && std::string_view(reason) != "goal_change")
    {
        auto const isDeadly = [&]
        {
            std::vector<std::string> const deadly = DeadlyRoutes(state, h.LastLevel);
            return std::find(deadly.begin(), deadly.end(), h.RouteKey) != deadly.end();
        };
        bool const wasDeadly = isDeadly();
        state.RouteDeaths.push_back({ h.RouteKey, h.LastLevel, h.Deaths });
        if (!wasDeadly && isDeadly())
            BotEvent("Guide", "selection", "history").Guid(guid).Span(state.EvAttemptId, state.Trip.EvTripId).Str("kind", "route_deadly").Str("guide", h.RouteKey).UInt("deaths", DEATH_GIVEUP_COUNT)
                .UInt("level", h.LastLevel).Emit();
    }
}

std::vector<std::string> BotQuestMgr::DeadlyRoutes(State const& state, uint16 level)
{
    std::map<std::string, uint32> sums;
    for (State::RouteDeathRow const& row : state.RouteDeaths)
        if (row.LevelExit >= level)
            sums[row.Key] += row.Deaths;

    std::vector<std::string> deadly;
    for (auto const& [key, deaths] : sums)
        if (deaths >= DEATH_GIVEUP_COUNT)
            deadly.push_back(key);
    return deadly;
}

BotGuideRoute const* BotQuestMgr::SelectRouteFor(Player* bot, State& state, std::vector<std::string> const& exclude)
{
    std::vector<std::string> const deadly = DeadlyRoutes(state, bot->GetLevel());
    if (deadly.empty())
        return exclude.empty() ? sBotGuideMgr->SelectRoute(bot) : sBotGuideMgr->SelectRoute(bot, &exclude);

    std::vector<std::string> withDeadly = exclude;
    withDeadly.insert(withDeadly.end(), deadly.begin(), deadly.end());
    if (BotGuideRoute const* route = sBotGuideMgr->SelectRoute(bot, &withDeadly))
        return route;

    // Nothing else fits: better a route this bot has died in than none at all.
    if (!state.DeadlyFallbackLogged)
    {
        state.DeadlyFallbackLogged = true;
        GuideEv("selection", "history", bot, state).Str("kind", "deadly_fallback").UInt("level", bot->GetLevel())
            .UInt("excluded", uint32(deadly.size())).Str("first", deadly.front()).Emit();
    }
    return exclude.empty() ? sBotGuideMgr->SelectRoute(bot) : sBotGuideMgr->SelectRoute(bot, &exclude);
}

uint32 BotQuestMgr::GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route, uint32 beforeStep)
{
    return ::GetBlockingPrerequisite(bot, quest, route, beforeStep);
}

uint32 BotQuestMgr::NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest)
{
    return ::NeverOfferedPrerequisiteHead(bot, quest);
}

void BotQuestMgr::OnGoalChange(ObjectGuid guid)
{
    // Command thread: only record the request. The bot's own tick (ConsumeGoalChange) closes the row.
    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    if (_pendingGoalChange.insert(guid).second)
        ++_pendingGoalChangeCount;
}

void BotQuestMgr::ConsumeGoalChange(Player* bot)
{
    if (!bot || !_pendingGoalChangeCount.load())
        return;

    State* state = nullptr;
    {
        std::lock_guard<std::shared_mutex> lock(_statesMutex);
        if (!_pendingGoalChange.erase(bot->GetGUID()))
            return;
        --_pendingGoalChangeCount;
        auto itr = _states.find(bot->GetGUID());
        if (itr != _states.end())
            state = &itr->second;
    }
    if (state)
    {
        TouchRouteHist(bot, *state, getMSTime());
        WriteRouteExit(bot->GetGUID(), *state, "goal_change", "");
        // A goal other than questing does not drive the possessed unit any more: the bot leaves it.
        ReleasePossession(bot, *state, "goal_change");
        if (state->Trip.EvTripOpen || state->Trip.Mode)
        {
            CloseTripEvent(bot, *state, "goal_change", "");
            ClearTravelPlan(*state);
            state->HasMoveTarget = false;
            // Only the trip's own point or spline move stops: a bot another owner moves (a fight chase, a follow) keeps it.
            BotAI const* ai = dynamic_cast<BotAI const*>(bot->GetAI());
            MovementGeneratorType const moving = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            if ((!ai || ai->MoveOwnerHeld() == MoveOwner::None) && !bot->IsInCombat()
                && (moving == POINT_MOTION_TYPE || moving == EFFECT_MOTION_TYPE))
            {
                bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
                bot->StopMoving();
            }
        }
    }
}

bool BotQuestMgr::LeaveRouteOutOfBand(Player* bot, State& state, uint32 now)
{
    uint8 const level = bot->GetLevel();
    if (!state.Route || state.BandCheckLevel == level)
        return false;
    // The route is not left in the middle of a fight; the check runs on the first tick out of combat.
    if (bot->IsInCombat())
        return false;
    // The first check of a session only records the level: the login resume (`ResumeRouteCursor`) or the selection
    // that put the bot on this route already matched it against the bot's level.
    uint8 const before = state.BandCheckLevel;
    state.BandCheckLevel = level;
    if (!before)
        return false;

    std::string const leftKey = state.Route->Key;
    std::string why;
    bool aboveBandOnly = false;
    uint16 bandMax = 0;
    if (sBotGuideMgr->GuideFitsBot(leftKey, bot->GetClass(), level, &why, &aboveBandOnly, &bandMax))
        return false;
    // A bot levelled past a maximum that is not an expansion boundary (a starter guide's `1-10`) finishes the guide it
    // is walking: its last steps are the breadcrumbs into the next zone. The login check still applies at the next
    // login. A bot on a map with no exit keeps its route as at login.
    bool const boundary = BotGuideMgr::IsExpansionBoundaryLevel(bandMax);
    bool const noExit = !sBotRouter->MapHasExit(bot->GetMapId(), bot);
    if (aboveBandOnly && (!boundary || noExit))
    {
        GuideEv("cursor", "kept_over_band", bot, state).Str("guide", leftKey).UInt("level", level).UInt("level_before", before)
            .UInt("band_max", bandMax).UInt("map", bot->GetMapId()).Str("via", "level_change")
            .Str("why", boundary ? "map_has_no_exit" : "band_max_not_expansion_boundary").Emit();
        return false;
    }

    GuideEv("cursor", "dropped", bot, state).Str("guide", leftKey).UInt("step", state.Step).Str("reason", "not_a_route_for_bot")
        .Str("detail", why).Str("via", "level_change").UInt("level", level).UInt("level_before", before).Emit();

    std::vector<std::string> excluded = state.FinishedRoutes;
    excluded.insert(excluded.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
    BotGuideRoute const* replacement = SelectRouteFor(bot, state, excluded);
    TouchRouteHist(bot, state, now);
    if (replacement)
    {
        ++state.RouteTransitions;
        std::string const newKey = replacement->Key;
        uint32 const newSteps = uint32(replacement->Steps.size());
        WriteRouteExit(bot->GetGUID(), state, "reselect", newKey);
        EnterRoute(bot, state, replacement);
        GuideEv("selection", "selected", bot, state).Str("guide", newKey).UInt("steps", newSteps).Str("via", "reselect_level_band")
            .Str("left", leftKey).UInt("level", level).Bool("travelling", state.RouteTravelActive).Emit();
        return true;
    }

    // Nothing fits (or the selection handed a max-level bot to raiding): the route ends here, as a finished one does.
    WriteRouteExit(bot->GetGUID(), state, "park", "");
    state.Finished = true;
    StopCombat(bot, state);
    GuideEv("cursor", "finished", bot, state).Str("guide", leftKey).Str("result", "parking").Str("why", "level_left_band_none_fits")
        .UInt("level", level).Emit();
    return true;
}

void BotQuestMgr::EnterRoute(Player* bot, State& state, BotGuideRoute const* route)
{
    state.Route = route;
    state.Step = 0;
    state.PendingJump = nullptr;     // jumps belong to the guide they were chosen in
    state.PendingJumpRoute = nullptr;
    state.JumpGuide.clear();
    state.JumpCount = 0;
    state.RouteChained = false;     // the route-end transition sets it after entering its successor
    state.StepAttempts = 0;   // a new route pass has no failed step
    state.FailStepIndex = UINT32_MAX;
    RefreshStepBudget(state, getMSTime());
    state.GivenUpQuests.clear();
    state.PrereqRewound.clear();
    ClearTravelPlan(state);
    {
        uint32 const firstMap = StepTargetMap(route, 0);
        state.RouteTravelActive = firstMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, firstMap);
    }
    state.RouteTravelLogMs = 0;
    state.Finished = false;
    state.CurrentQuest = 0;
    state.RetryQuestId = 0;
    state.RetryCount = 0;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;    // the fight belonged to the old guide
    state.RetreatCount = 0;
    state.ProgressQuestId = 0;
    state.ProgressData = -1;
    state.BoundGuard = false;
    state.BoundWaitStep = UINT32_MAX;
    state.BoundWrapGroup = UINT32_MAX;
    state.BoundIdleRows = 0;
    state.BoundTalkWaitStep = UINT32_MAX;
    ClearHuntPoints(state);
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    StopCombat(bot, state);

    // The stored guide key and step belong together: persist the new guide
    // immediately rather than letting the throttle pair a new key with an old step.
    SaveRouteCursor(bot, state);
    StampRouteEntry(bot, state);
}

uint32 BotQuestMgr::FindTakenBranchSibling(Player* bot, Quest const* quest, uint32 blocking) const
{
    uint32 const next = quest->GetNextQuestId();
    if (!next || bot->IsQuestRewarded(blocking) || bot->GetQuestStatus(blocking) != QUEST_STATUS_NONE)
        return 0;

    for (auto const& [id, sibling] : sObjectMgr->GetQuestTemplates())
    {
        if (id == quest->GetQuestId() || sibling->GetNextQuestId() != next)
            continue;
        int32 const prev = sibling->GetPrevQuestId();
        if (prev <= 0 || uint32(prev) == blocking)
            continue;
        // The sibling's own gate is one the bot passed (its prerequisite rewarded) or the bot holds the sibling.
        if (bot->IsQuestRewarded(uint32(prev)) || bot->GetQuestStatus(id) != QUEST_STATUS_NONE || bot->IsQuestRewarded(id))
            return id;
    }
    return 0;
}

void BotQuestMgr::AdvancePastQuest(Player* bot, State& state, uint32 questId, char const* endedBy)
{
    ScopedValue<char const*> const closeAs(state.EvAdvanceAs, endedBy);
    state.BoundGuard = false;   // a given-up quest is left, bound rows included

    // A quest's guide steps are contiguous (accept -> objectives -> turn-in), so moving past its
    // last step skips the quest as a unit. Bounded like SkipSatisfiedSteps: a malformed route must
    // not spin here.
    for (uint32 moved = 0; moved < 64; ++moved)
    {
        if (!state.Route || state.Step >= state.Route->Steps.size())
            return;

        if (!RowBelongsToQuest(state, state.Step, questId))
            return;

        Advance(bot, state);
    }
}

void BotQuestMgr::LeaveGivenUpQuest(Player* bot, State& state, uint32 questId)
{
    // A give-up never leaves the cursor on the row that gave up: a row the quest walk does not
    // pass (the quest was borrowed from outside the row's guide step) is stepped past on its own.
    uint32 const before = state.Step;
    AdvancePastQuest(bot, state, questId, "given_up");
    if (state.Step == before && state.Route && state.Step < state.Route->Steps.size())
    {
        ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "given_up");
        Advance(bot, state);
    }
}

bool BotQuestMgr::RowBelongsToQuest(State const& state, uint32 index, uint32 questId) const
{
    if (!state.Route || index >= state.Route->Steps.size() || !questId)
        return false;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    BotGuideStep const& row = steps[index];
    if (row.QuestId)
        return row.QuestId == questId;

    // A quest-less row is the work of the quest its guide step carries (the `goto` or `kill` line
    // beside the quest's `click`/`collect`), looked up the way ResolveStepQuest does: forward first,
    // then back, within the same Order group; a group without one falls to the row's done rule.
    for (uint32 i = index + 1; i < steps.size() && i < index + 8 && steps[i].Order == row.Order; ++i)
        if (steps[i].QuestId)
            return steps[i].QuestId == questId;
    for (uint32 i = index; i-- > 0 && steps[i].Order == row.Order;)
        if (steps[i].QuestId)
            return steps[i].QuestId == questId;
    for (BotGuideStepCondition const& cond : row.Conditions)
        if (cond.StepRole == BotGuideStepCondition::Role::Complete && !cond.Negate && cond.HasArg1 && cond.Arg1 > 0
            && (cond.KindId == BotGuideCondKind::QuestReady || cond.KindId == BotGuideCondKind::QuestCompleted
                || cond.KindId == BotGuideCondKind::ObjectiveRemaining)
            && uint32(cond.Arg1) == questId)
            return true;
    return false;
}

bool BotQuestMgr::InstanceOutOfReach(Player const* bot, uint32 mapId)
{
    MapEntry const* const entry = sMapStore.LookupEntry(mapId);
    if (!entry || !(entry->IsNonRaidDungeon() || entry->IsRaid()) || bot->GetMapId() == mapId)
        return false;

    Group const* const group = bot->GetGroup();
    if (!group)
        return true;
    if (group->isLFGGroup())
        return false;
    for (GroupReference const& ref : group->GetMembers())
        if (Player const* member = ref.GetSource(); member && member != bot && member->IsInWorld() && member->GetMapId() == mapId)
            return false;
    return true;
}

bool BotQuestMgr::IsGroupInstanceQuest(Quest const* quest)
{
    if (!quest)
        return false;
    switch (quest->GetQuestInfoID())
    {
        case 62:    // Raid
        case 81:    // Dungeon
        case 85:    // Heroic
        case 88:    // Raid (10)
        case 89:    // Raid (25)
        case 297:   // Important Quest (Raid)
            return true;
        default:
            return false;
    }
}

uint32 BotQuestMgr::QuestInstanceRowMap(Player const* bot, BotGuideRoute const* route, uint32 questId)
{
    if (!route || !questId || !IsGroupInstanceQuest(sObjectMgr->GetQuestTemplate(questId)))
        return 0;
    for (uint32 i = 0; i < route->Steps.size(); ++i)
        if (route->Steps[i].QuestId == questId)
            if (uint32 const instanceMap = RowInstanceMap(bot, route, i))
                return instanceMap;
    return 0;
}

void BotQuestMgr::GiveUpInstanceContent(Player* bot, State& state, uint32 questId, uint32 mapId, char const* at)
{
    MapEntry const* const entry = mapId != INSTANCE_MAP_UNSPAWNED ? sMapStore.LookupEntry(mapId) : nullptr;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    std::string detail;
    if (mapId == INSTANCE_MAP_UNSPAWNED)
    {
        std::string targets;
        if (state.Route && state.Step < state.Route->Steps.size())
            for (uint32 npc : state.Route->Steps[state.Step].NpcEntries())
                targets += (targets.empty() ? "" : ", ") + std::to_string(npc);
        detail = Trinity::StringFormat(
            "guide '{}' step {} ({}) works dungeon or raid quest {} '{}' (QuestInfo {}) whose target creature(s) [{}] have no spawn "
            "in the world data: its instance places them; the bot stands on map {}, is in no Dungeon Finder group",
            state.Route ? state.Route->Key : std::string(), state.Step, at, questId, quest ? quest->GetLogTitle() : std::string(),
            quest ? quest->GetQuestInfoID() : 0u, targets, bot->GetMapId());
        mapId = 0;
    }
    else
        detail = Trinity::StringFormat(
            "guide '{}' step {} ({}) works quest {} '{}' (QuestInfo {}) on map {} '{}', a {} the bot is not running: it stands on map {}, "
            "is in no Dungeon Finder group and no group member is inside",
            state.Route ? state.Route->Key : std::string(), state.Step, at, questId, quest ? quest->GetLogTitle() : std::string(),
            quest ? quest->GetQuestInfoID() : 0u, mapId, entry ? entry->MapName[DEFAULT_LOCALE] : "",
            entry && entry->IsRaid() ? "raid" : "dungeon", bot->GetMapId());
    bool const recorded = RecordProblem(bot, state, questId, PROBLEM_INSTANCE_CONTENT, detail);
    GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_INSTANCE_CONTENT)
        .Str("then", "skip_quest").Str("at", at).UInt("map", mapId).UInt("bot_map", bot->GetMapId())
        .Bool("recorded", recorded).Str("detail", detail).Emit();
    state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_INSTANCE_CONTENT });
}

bool BotQuestMgr::IsInstanceContentSubRow(State const& state) const
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return false;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[state.Step].Order;
    auto const givenUp = [&](BotGuideStep const& row)
    {
        if (!row.QuestId)
            return false;
        auto const itr = state.GivenUpQuests.find(row.QuestId);
        return itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_INSTANCE_CONTENT;
    };
    for (uint32 i = state.Step; i-- > 0 && steps[i].Order == order;)
        if (givenUp(steps[i]))
            return true;
    for (uint32 i = state.Step + 1; i < steps.size() && steps[i].Order == order; ++i)
        if (givenUp(steps[i]))
            return true;
    return false;
}

uint32 BotQuestMgr::RowTargetInstanceMap(Player const* bot, BotGuideStep const& step)
{
    std::vector<uint32> entries = step.NpcEntries();
    auto const addItemSources = [&entries](uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            entries.push_back(entry);
    };
    if (step.ItemId)
        addItemSources(step.ItemId);
    if (step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* objective = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
        {
            if (objective->Type == QUEST_OBJECTIVE_MONSTER)
                entries.push_back(uint32(objective->ObjectID));
            else if (objective->Type == QUEST_OBJECTIVE_ITEM)
                addItemSources(uint32(objective->ObjectID));
        }

    // A dungeon boss the world data spawns nowhere is placed by its instance: no target of the row standing on a
    // map the bot can reach counts as the instance's, as a target spawned only in such an instance does.
    if (entries.empty())
        return 0;
    uint32 instanceMap = 0;
    for (uint32 entry : entries)
        for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
        {
            if (!InstanceOutOfReach(bot, spawn.Map))
                return 0;
            if (!instanceMap)
                instanceMap = spawn.Map;
        }
    return instanceMap ? instanceMap : INSTANCE_MAP_UNSPAWNED;
}

uint32 BotQuestMgr::RowInstanceMap(Player const* bot, BotGuideRoute const* route, uint32 index)
{
    if (!route || index >= route->Steps.size())
        return 0;
    BotGuideStep const& step = route->Steps[index];
    uint32 const questId = step.QuestId;
    if (!questId || bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE || bot->IsQuestRewarded(questId)
        || !IsGroupInstanceQuest(sObjectMgr->GetQuestTemplate(questId)))
        return 0;
    uint32 const stepMap = StepTargetMap(route, index);
    if (stepMap != BotGuideRoute::MAP_UNKNOWN && InstanceOutOfReach(bot, stepMap))
        return stepMap;
    return RowTargetInstanceMap(bot, step);
}

uint32 BotQuestMgr::SkipInstanceContentRows(Player* bot, State& state)
{
    uint32 passed = 0;
    for (uint32 guard = 0; guard < 64 && state.Route && state.Step < state.Route->Steps.size(); ++guard)
    {
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        uint32 const questId = state.Route->Steps[state.Step].QuestId;
        if (!questId)
            break;
        bool const offMap = stepMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, stepMap);
        if (auto const itr = state.GivenUpQuests.find(questId); itr != state.GivenUpQuests.end())
        {
            // An on-map row of a quest given up for another reason keeps the step driver's own skip.
            if (!offMap && itr->second.Reason != PROBLEM_INSTANCE_CONTENT)
                break;
        }
        else
        {
            uint32 const instanceMap = RowInstanceMap(bot, state.Route, state.Step);
            if (!instanceMap)
                break;
            GiveUpInstanceContent(bot, state, questId, instanceMap, instanceMap == stepMap ? "route_travel" : "row_target");
        }
        uint32 const before = state.Step;
        AdvancePastQuest(bot, state, questId, "given_up");
        if (state.Step == before)
            break;
        ++passed;
    }
    return passed;
}

bool BotQuestMgr::IsBoardingVehicleLeg(Player* bot, State const& state, BotGuideStep const& step) const
{
    constexpr uint32 BOT_RIDE_SEAT_JOIN_MS = 3000;
    Unit const* const seat = bot->GetVehicleBase();
    return step.InVehicle && (!seat || state.RideSeatedVehicle != seat->GetGUID()) && state.RideClickMs && state.RideClickRoute == state.Route
        && state.Route && state.Step < state.Route->Steps.size() && &state.Route->Steps[state.Step] == &step
        && state.RideClickStep == state.Step && getMSTimeDiff(state.RideClickMs, getMSTime()) < BOT_RIDE_SEAT_JOIN_MS;
}

/// The per-step interaction state a step opens with: the stall and retry bookkeeping of the step the cursor left
/// (an object use or gossip that credited nothing) belongs to that step, whichever way the cursor moves.
void BotQuestMgr::ResetStepInteraction(State& state)
{
    state.ObjectiveCreditStalled = false;
    state.PaidGossipAttempts = 0;
    state.LastPaidGossipMs = 0;
    state.ObjectiveGossipTries = 0;
    state.ObjectiveGossipTotal = 0;
    state.StepGossipTotal = -1;
    state.StepGossipAnswerMs = 0;
    state.GossipSelectNpc.Clear();
    state.GoUseBefore = -1;
    state.GoUseEntry = 0;
    state.CastBefore = -1;
    state.CastSpell = 0;
    state.DiagStepIndex = UINT32_MAX;
    state.DiagReason.clear();
    state.DiagEnteredStep = UINT32_MAX;
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    state.ItemUseSelfStep = UINT32_MAX;
    state.ClickAbsentStep = UINT32_MAX;
    state.ClickLootStep = UINT32_MAX;
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
}

void BotQuestMgr::Advance(Player* bot, State& state)
{
    // A bound row's handler does not leave the step for any reason but the step's
    // completion: its "advance" is the group's loop (the next bound row, or the row again).
    if (state.BoundGuard && !state.Halted && state.Route && state.Step < state.Route->Steps.size()
        && state.Route->Steps[state.Step].Bound)
    {
        if (IsBoundStepDone(bot, state.Route->Steps[state.Step]))
            AdvancePastBoundGroup(bot, state);
        else
            NextBoundRow(bot, state);
        return;
    }

    if (state.Route && state.Step < state.Route->Steps.size())
    {
        BotGuideStep const& cur = state.Route->Steps[state.Step];
        if (cur.Action == BotGuideAction::Accept && cur.QuestId && bot && bot->GetQuestStatus(cur.QuestId) != QUEST_STATUS_NONE)
            ++state.Hist.Accepted;
        ++state.Hist.Executed;
    }
    if (state.Route && state.Step < state.Route->Steps.size() && state.EvRoute == state.Route && state.EvStep == state.Step)
    {
        BotEvent doneEv("Guide", "step", "done");
        doneEv.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route->Key).UInt("step", state.Step)
            .UInt("zygor_step", state.Route->Steps[state.Step].Order).UInt("ms", getMSTimeDiff(state.EvStepOpenMs, getMSTime()));
        if (state.EvDoneWhy)
            doneEv.Str("why", state.EvDoneWhy);
        doneEv.Emit();
        state.EvDoneWhy = nullptr;
        CloseAttemptEvent(state, state.EvAdvanceAs ? state.EvAdvanceAs : "done", "");   // before the retry count below is spent
    }
    // The failing step itself completed - its retry count is spent. Advancing any
    // other step (the objective steps a turn-in's rewind walks again) keeps it.
    if (state.Step == state.FailStepIndex)
    {
        state.FailStepIndex = UINT32_MAX;
        state.StepAttempts = 0;
    }
    ++state.Step;
    // The cursor left the last row of its Zygor step - the step completed. Its first completion jump
    // whose condition holds is taken at the next ApplyStepJumps (a caller's loop never sees the cursor jump).
    if (state.Route && !state.PendingJump && state.Step - 1 < state.Route->Steps.size())
    {
        uint32 const leftOrder = state.Route->Steps[state.Step - 1].Order;
        if (state.Step >= state.Route->Steps.size() || state.Route->Steps[state.Step].Order != leftOrder)
            if (std::vector<BotGuideStepJump> const* jumps = state.Route->JumpsAt(leftOrder))
                for (BotGuideStepJump const& jump : *jumps)
                    if (jump.OnComplete && EvaluateBotGuideJumpCondition(bot, jump.Cond))
                    {
                        state.PendingJump = &jump;
                        state.PendingJumpRoute = state.Route;
                        state.PendingJumpFrom = leftOrder;
                        break;
                    }
    }
    if (state.HuntGroup != UINT32_MAX && (state.Step < state.HuntGroup || state.Step >= state.HuntGroupEnd))
        ClearHuntPoints(state);     // the rotation belongs to the bound group it left
    state.GrindStep = UINT32_MAX;   // a grind belongs to its gate step
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    // A hunt's emptied spawns belong to the step that emptied them.
    state.HuntSpawnStep = UINT32_MAX;
    state.HuntSpawnItemId = 0;
    state.HuntEmptiedSpawns.clear();
    state.EmptiedChestStep = UINT32_MAX;
    state.EmptiedChests.clear();
    state.SkipReportedChests.clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;    // a new step fights its own fight
    state.RetreatCount = 0;
    ResetStepInteraction(state);
    // A plan belongs to the step that chose it: a flight to the *next* step's
    // coordinate must not be re-issued for the step after that.
    ClearTravelPlan(state);
    state.CursorDirty = true;      // persisted by MaybeSaveRouteCursor (throttled)

    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
}

uint32 BotQuestMgr::CursorIndexIn(BotGuideRoute const& route, BotRouteCursor const& cursor)
{
    if (cursor.StepOrder == BOT_ROUTE_STEP_ORDER_NONE)
        return cursor.Step;                             // written before `step_order`: the raw index
    if (cursor.StepOrder == BOT_ROUTE_STEP_ORDER_END)
        return uint32(route.Steps.size());
    // The route is ordered by (step_order, id), so a Zygor step is one contiguous run of rows: its
    // first row - or, for a step a recompile dropped, the first row of the step after it.
    auto const itr = std::lower_bound(route.Steps.begin(), route.Steps.end(), cursor.StepOrder,
        [](BotGuideStep const& s, uint32 order) { return s.Order < order; });
    return uint32(itr - route.Steps.begin());
}

uint32 BotQuestMgr::CursorStepOrder(BotGuideRoute const& route, uint32 index)
{
    return index < route.Steps.size() ? route.Steps[index].Order : BOT_ROUTE_STEP_ORDER_END;
}

void BotQuestMgr::ConvertRouteCursors()
{
    QueryResult result = CharacterDatabase.Query(
        "SELECT r.guid, r.guide_key, r.step, c.race, c.name FROM character_bot_route r "
        "JOIN characters c ON c.guid = r.guid WHERE r.step_order IS NULL AND r.guide_key <> ''");
    if (!result)
    {
        BotEvent("Debug", "startup", "route_cursors").By("framework").UInt("converted", 0).UInt("unknown_route", 0).UInt("past_end", 0).Emit();
        return;
    }

    uint32 converted = 0, unknownRoute = 0, pastEnd = 0;
    do
    {
        Field* f = result->Fetch();
        uint64 const guid = f[0].GetUInt64();
        std::string const key = f[1].GetString();
        uint32 const index = f[2].GetUInt32();
        uint8 const race = f[3].GetUInt8();
        std::string const name = f[4].GetString();

        // The runtime's own route for this character: BotGuideMgr::FactionOf is GetTeam(), and a
        // player's team is its race's (Player::TeamForRace).
        uint8 const faction = Player::TeamForRace(race) == ALLIANCE ? 1 : 2;
        BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(key, faction);
        if (!route)
        {
            ++unknownRoute;
            BotEvent("Debug", "startup", "route_cursors").By("framework").GuidCounter(guid).Str("problem", "guide_not_loaded").Str("name", name)
                .Str("guide", key).UInt("index", index).Emit();
            continue;
        }
        if (index > route->Steps.size())
        {
            ++pastEnd;
            BotEvent("Debug", "startup", "route_cursors").By("framework").GuidCounter(guid).Str("problem", "index_past_end").Str("name", name)
                .Str("guide", key).UInt("index", index).UInt("rows", route->Steps.size()).Emit();
            continue;
        }

        uint32 const order = CursorStepOrder(*route, index);
        BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "UPDATE character_bot_route SET step_order = {} WHERE guid = {} AND step_order IS NULL", order, guid).c_str()); });
        ++converted;
        if (index < route->Steps.size())
        {
            BotGuideStep const& at = route->Steps[index];
            BotEvent("Debug", "startup", "route_cursor").By("framework").GuidCounter(guid).Str("name", name).Str("guide", key).UInt("index", index)
                .UInt("zygor_step", order).Str("action", ActionName(at.Action)).UInt("quest", at.QuestId).UInt("row_id", at.StepId).Emit();
        }
        else
        {
            BotEvent("Debug", "startup", "route_cursor").By("framework").GuidCounter(guid).Str("name", name).Str("guide", key).UInt("index", index)
                .Str("to", "route_end").Emit();
        }
    } while (result->NextRow());

    BotEvent("Debug", "startup", "route_cursors").By("framework").UInt("converted", converted).UInt("unknown_route", unknownRoute).UInt("past_end", pastEnd).Emit();
}

uint32 BotQuestMgr::ApplyStepJumps(Player* bot, State& state)
{
    uint32 taken = 0;
    for (uint32 guard = 0; guard < 8 && state.Route; ++guard)
    {
        if (state.JumpCount >= MAX_ROUTE_JUMPS)
        {
            state.PendingJump = nullptr;
            state.PendingJumpRoute = nullptr;
            break;
        }

        // A completion jump Advance chose when the cursor left its step.
        if (BotGuideStepJump const* pending = state.PendingJump)
        {
            bool const sameRoute = state.PendingJumpRoute == state.Route;
            state.PendingJump = nullptr;
            state.PendingJumpRoute = nullptr;
            if (sameRoute)
            {
                TakeStepJump(bot, state, *pending, state.PendingJumpFrom, "step completed", "");
                ++taken;
                continue;
            }
        }

        if (state.Step >= state.Route->Steps.size())
            break;
        uint32 const order = state.Route->Steps[state.Step].Order;
        std::vector<BotGuideStepJump> const* jumps = state.Route->JumpsAt(order);
        if (!jumps)
            break;
        BotGuideStepJump const* fired = nullptr;
        std::string trace;
        for (BotGuideStepJump const& jump : *jumps)
        {
            if (jump.OnComplete || jump.Cond.empty() || (jump.HasTargetOrder && jump.TargetOrder == order))
                continue;
            if (EvaluateBotGuideJumpCondition(bot, jump.Cond, &trace))
            {
                fired = &jump;
                break;
            }
        }
        if (!fired)
            break;
        TakeStepJump(bot, state, *fired, order, "condition", trace);
        ++taken;
    }
    return taken;
}

void BotQuestMgr::TakeStepJump(Player* bot, State& state, BotGuideStepJump const& jump, uint32 fromOrder, char const* why,
    std::string const& detail)
{
    BotGuideRoute const* route = state.Route;
    uint32 const from = state.Step;
    uint32 const target = jump.HasTargetOrder ? route->IndexOfOrder(jump.TargetOrder) : uint32(route->Steps.size());
    ++state.JumpCount;
    BotEvent("Guide", "step", "jump").Bot(bot).Str("guide", route->Key).UInt("zygor_step", fromOrder).UInt("ord", jump.Ord)
        .Str("why", why).Str("label", jump.Label).UInt("from_step", from).UInt("to_step", target)
        .Str("target_guide", jump.TargetGuide).Str("detail", detail).Emit();

    state.EvWhy = "jump";
    state.JumpGuide = jump.HasTargetOrder ? std::string() : jump.TargetGuide;
    state.Step = target;
    state.BoundGuard = false;
    state.GrindStep = UINT32_MAX;
    ClearHuntPoints(state);
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    state.ObjectiveCreditStalled = false;
    state.GoUseBefore = -1;
    state.GoUseEntry = 0;
    state.CastBefore = -1;
    state.CastSpell = 0;
    state.DiagStepIndex = UINT32_MAX;
    state.DiagReason.clear();
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    ClearTravelPlan(state);
    state.CursorDirty = true;
}

bool BotQuestMgr::IsJumpHeldStep(State const& state) const
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    if (!step.HasComplete)
        return false;
    std::vector<BotGuideStepJump> const* jumps = state.Route->JumpsAt(step.Order);
    if (!jumps || std::none_of(jumps->begin(), jumps->end(), [](BotGuideStepJump const& j) { return !j.OnComplete; }))
        return false;
    for (BotGuideStepCondition const& cond : step.Conditions)
        if (cond.StepRole == BotGuideStepCondition::Role::Complete && cond.KindId != BotGuideCondKind::Never)
            return false;
    return true;
}

bool BotQuestMgr::IsBoundStepDone(Player* bot, BotGuideStep const& step) const
{
    // A `click` row on a chest that sources a short item objective of its quest is done by the chest's item, not
    // by the objective count a kill's credit of the same objective can reach first.
    if (step.Action == BotGuideAction::Click && step.GameObjectId && step.QuestId
        && ChestSourcesShortItemObjective(bot, step.QuestId, step.GameObjectId))
        return false;
    // A `click` row whose quest holds the full hidden item objective a later row of its step collects or uses is done.
    if (step.Action == BotGuideAction::Click && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && BotQuestDetail::StepLaterItemObjectiveFull(bot, step, step.QuestId))
        return true;
    // Every `|q` pair of the step is full, or its quest is not INCOMPLETE in this bot's log.
    return EvaluateBotGuideBoundDone(bot, step);
}

void BotQuestMgr::BoundGroupRange(State const& state, uint32 index, uint32& first, uint32& end) const
{
    first = index;
    end = index + 1;
    if (!state.Route || index >= state.Route->Steps.size() || !state.Route->Steps[index].Bound)
        return;

    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[index].Order;
    while (first > 0 && steps[first - 1].Bound && steps[first - 1].Order == order)
        --first;
    while (end < steps.size() && steps[end].Bound && steps[end].Order == order)
        ++end;
}

bool BotQuestMgr::BoundRowApplies(Player* bot, BotGuideStep const& step) const
{
    return !step.HasOnly
        || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr);
}

void BotQuestMgr::AdvancePastBoundGroup(Player* bot, State& state)
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    BotGuideStep const& step = state.Route->Steps[state.Step];
    // A Zygor line with both `|gossip` and `|q` compiles to a bound row and an unbound twin (same step, action, quest,
    // objective and npc) that picks the gossip; the gossip is the means to the credit, so the twin passes with the group.
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    while (end < rows.size() && !rows[end].Bound && rows[end].Order == step.Order && rows[end].Action == step.Action
        && rows[end].QuestId == step.QuestId && rows[end].ObjectiveIndex == step.ObjectiveIndex && rows[end].NpcId == step.NpcId)
        ++end;
    GuideEv("step", "bound", bot, state).Str("kind", "complete").Str("guide", state.Route->Key).UInt("quest", step.QuestId).Int("objective", step.ObjectiveIndex)
        .Str("action", ActionName(step.Action)).UInt("group_first", first).UInt("group_end", end - 1).Emit();

    state.BoundGuard = false;
    while (state.Route && state.Step < end && state.Step < state.Route->Steps.size())
        Advance(bot, state);

    state.BoundWaitStep = UINT32_MAX;
    state.BoundWrapGroup = UINT32_MAX;
    state.BoundIdleRows = 0;
    state.BoundIdleSinceMs = 0;
    state.BoundTalkWaitStep = UINT32_MAX;
    ClearHuntPoints(state);
}

void BotQuestMgr::NextBoundRow(Player* bot, State& state)
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    uint32 const size = end - first;
    uint32 const current = state.Step;

    // The next row of the group that applies to this bot, wrapping to the first.
    uint32 next = current;
    bool wrapped = false;
    for (uint32 n = 1; n < size; ++n)
    {
        uint32 const candidate = first + (current - first + n) % size;
        if (BoundRowApplies(bot, state.Route->Steps[candidate]))
        {
            next = candidate;
            wrapped = candidate <= current;
            break;
        }
    }

    if (next == current)
        return;     // a group of one (or of one applicable row) repeats its row

    if (wrapped && state.BoundWrapGroup != first)
    {
        BotGuideStep const& head = state.Route->Steps[next];
        GuideEv("step", "bound", bot, state).Str("kind", "loop").Str("guide", state.Route->Key).UInt("from_step", current).UInt("to_step", next)
            .Str("action", ActionName(head.Action)).UInt("quest", head.QuestId).Int("objective", head.ObjectiveIndex).Emit();
        state.BoundWrapGroup = first;
    }

    // The row's own action state starts over; the step's budget, death count and retry
    // bookkeeping belong to the whole group and are kept (Advance would reset them).
    state.Step = next;
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.HasMoveTarget = false;
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    state.ObjectiveCreditStalled = false;
    state.GoUseBefore = -1;
    state.GoUseEntry = 0;
    state.CastBefore = -1;
    state.CastSpell = 0;
    state.DiagStepIndex = UINT32_MAX;
    state.DiagReason.clear();
    state.DiagEnteredStep = UINT32_MAX;
    state.ItemUseSelfStep = UINT32_MAX;
    state.ClickAbsentStep = UINT32_MAX;
    state.ClickLootStep = UINT32_MAX;
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
    ClearTravelPlan(state);
    state.CursorDirty = true;
}

bool BotQuestMgr::HandOverToBoundTalkRow(Player* bot, State& state, uint32 entry)
{
    if (!entry || !state.Route || state.Step >= state.Route->Steps.size())
        return false;

    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const from = state.Step;
    uint32 talkRow = UINT32_MAX;
    for (uint32 i = first; i < end && talkRow == UINT32_MAX; ++i)
    {
        BotGuideStep const& row = steps[i];
        if (i == from || (row.Action != BotGuideAction::Talk && row.Action != BotGuideAction::Target) || !BoundRowApplies(bot, row))
            continue;
        std::vector<uint32> const entries = row.NpcEntries();
        if (std::ranges::find(entries, entry) != entries.end())
            talkRow = i;
    }
    if (talkRow == UINT32_MAX)
        return false;

    for (uint32 n = end - first; n > 0 && state.Step != talkRow; --n)
    {
        uint32 const before = state.Step;
        NextBoundRow(bot, state);
        if (state.Step == before)
            break;
    }
    if (state.Step != talkRow)
        return false;
    GuideEv("step", "bound", bot, state).Str("kind", "item_use_handover").Str("guide", state.Route->Key).UInt("from_step", from)
        .UInt("to_step", talkRow).UInt("entry", entry).UInt("quest", steps[talkRow].QuestId).Emit();
    return true;
}

uint32 BotQuestMgr::FindUnboundClickSourceRow(Player* bot, State const& state, BotGuideStep const& step, uint32 groupEnd) const
{
    if (!state.Route || !step.QuestId || step.Action == BotGuideAction::Click)
        return UINT32_MAX;
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = groupEnd; i < rows.size() && rows[i].Order == step.Order; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (!row.Bound && row.Action == BotGuideAction::Click && row.GameObjectId && row.QuestId == step.QuestId
            && row.ObjectiveIndex == step.ObjectiveIndex && BoundRowApplies(bot, row))
            return i;
    }
    return UINT32_MAX;
}

bool BotQuestMgr::HoldBoundRow(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 entry,
    bool walkToPoint)
{
    uint32 const now = getMSTime();
    uint32 first = 0, end = 0;
    BoundGroupRange(state, state.Step, first, end);
    uint32 const size = end - first;

    // The group's other rows act first; once every row found nothing, the cursor holds where it
    // is for BOUND_IDLE_RECHECK_MS before trying them again.
    if (size > 1)
    {
        if (state.BoundIdleRows + 1 < size)
        {
            ++state.BoundIdleRows;
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step != before)
                return true;
        }
        else if (state.BoundIdleRows + 1 == size)
        {
            ++state.BoundIdleRows;
            state.BoundIdleSinceMs = now;
        }
        else if (getMSTimeDiff(state.BoundIdleSinceMs, now) >= BOUND_IDLE_RECHECK_MS)
        {
            state.BoundIdleRows = 0;
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step != before)
                return true;
        }
    }

    // The group's other hunt points before the respawn wait. A target of another row in reach is
    // that row's to act on: the cursor moves to it instead of logging a wait for this row's entry.
    switch (RotateHuntPoints(bot, state, step, questId, entry, first, end))
    {
        case HuntRotation::Walking:
            return true;
        case HuntRotation::TargetInReach:
            if (size > 1)
            {
                uint32 const before = state.Step;
                NextBoundRow(bot, state);
                if (state.Step != before)
                    return true;
            }
            if (HoldByUnusableTalkTarget(bot, state, step, questId, walkToPoint))
                return true;
            break;
        default:
            break;
    }

    // With no hunt rotation (one point, or every point found empty) the row's own NPC in reach is held by the same way.
    if (HoldByUnusableTalkTarget(bot, state, step, questId, walkToPoint))
        return true;

    // A bound row with nothing to act on hands the cursor to an unbound click row of the same Zygor step that
    // carries its quest and objective: the clicked object is the source of the row's target (a summon or the
    // item the objective counts), and the unbound row stays until the objective is full.
    if (uint32 const sourceRow = FindUnboundClickSourceRow(bot, state, step, end); sourceRow != UINT32_MAX)
    {
        uint32 const from = state.Step;
        state.BoundGuard = false;
        for (uint32 n = sourceRow - from; n > 0 && state.Route && state.Step < sourceRow; --n)
            Advance(bot, state);
        state.BoundWaitStep = UINT32_MAX;
        state.BoundWrapGroup = UINT32_MAX;
        state.BoundIdleRows = 0;
        state.BoundIdleSinceMs = 0;
        ClearHuntPoints(state);
        if (state.Step == sourceRow)
        {
            BotGuideStep const& to = state.Route->Steps[sourceRow];
            GuideEv("step", "bound", bot, state).Str("kind", "click_source_handover").Str("guide", state.Route->Key)
                .UInt("from_step", from).UInt("to_step", sourceRow).UInt("quest", to.QuestId).Int("objective", to.ObjectiveIndex).Emit();
            return true;
        }
    }

    if (walkToPoint)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
            && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "no living target for the bound row; walking to its point to wait for a respawn",
                DescribeTravelTarget(bot, step));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
    }

    if (state.BoundWaitStep != state.Step)
    {
        state.BoundWaitStep = state.Step;
        GuideEv("step", "bound", bot, state).Str("kind", "wait_respawn").Str("action", ActionName(step.Action)).UInt("quest", questId)
            .UInt("entry", entry).UInt("respawn_s", step.RespawnS).UInt("budget_ms", StepInteractionTimeout(bot, step)).Emit();
    }
    return walkToPoint;
}

namespace
{
    std::string DescribeTalkRowRefusal(Player* bot, BotGuideStep const& step);
}

bool BotQuestMgr::HoldByUnusableTalkTarget(Player* bot, State& state, BotGuideStep const& step, uint32 questId, bool walkToPoint)
{
    // A talk row's own NPC in reach that the row could not talk to: the bot holds by it instead of walking off to the
    // row's point (out of the NPC's reach, which reopens the hunt and walks back here). The hold ends the step once the
    // step's interaction budget has passed on the wall clock since the NPC was first seen unusable, whatever fights or
    // other objectives' credits paused or refreshed the step's own clock meanwhile.
    if (!walkToPoint || step.Action != BotGuideAction::Talk || !step.NpcId)
        return false;
    Creature const* npc = bot->FindNearestCreature(step.NpcId, BOT_CREATURE_SEARCH_RANGE);
    if (!npc)
        return false;

    uint32 const now = getMSTime();
    uint32 const budget = StepInteractionTimeout(bot, step);
    std::string const why = std::string(!npc->IsGossip() ? "no_gossip_flag"
        : !bot->InSamePhase(npc) ? "other_phase"
        : (npc->IsInCombat() || npc->IsInEvadeMode()) ? "in_combat"
        : "no_option_credits_row");
    if (state.TalkUnusableStep != state.Step || state.TalkUnusableKey != state.EvStepOpenMs)
    {
        state.TalkUnusableStep = state.Step;
        state.TalkUnusableKey = state.EvStepOpenMs;
        state.TalkUnusableSinceMs = now;
    }
    if (state.BoundWaitStep != state.Step)
    {
        state.BoundWaitStep = state.Step;
        GuideEv("step", "bound", bot, state).Str("kind", "talk_target_unusable").UInt("quest", questId)
            .UInt("entry", npc->GetEntry()).UInt("spawn", uint32(npc->GetSpawnId())).Str("why", why)
            .Real("yd", bot->GetDistance(npc)).UInt("budget_ms", budget)
            .UInt("held_ms", getMSTimeDiff(state.TalkUnusableSinceMs, now)).Emit();
    }

    uint32 const heldMs = getMSTimeDiff(state.TalkUnusableSinceMs, now);
    if (heldMs >= budget)
    {
        std::string const detail = "talk row's NPC '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ", spawn " + std::to_string(uint32(npc->GetSpawnId())) + ") in reach for " + std::to_string(heldMs)
            + " ms but the row cannot talk to it (" + why + "); " + DescribeTalkRowRefusal(bot, step);
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", STOP_BOUND_TALK_CREDITS_NOTHING)
            .Str("then", "fail_step").UInt("entry", npc->GetEntry()).Str("why", why).UInt("held_ms", heldMs)
            .UInt("budget_ms", budget).Str("detail", detail).Emit();
        state.TalkUnusableStep = UINT32_MAX;
        FailStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING, detail);
        return true;
    }

    BOT_QUEST_DIAG(bot, state, "talk row's NPC '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
        + ") in reach but the row cannot talk to it (" + why + "); holding until " + std::to_string(budget)
        + " ms have passed since it was first seen");
    return true;
}

void BotQuestMgr::ClearHuntPoints(State& state)
{
    state.HuntRoute = nullptr;
    state.HuntGroup = UINT32_MAX;
    state.HuntGroupEnd = UINT32_MAX;
    state.HuntSpots.clear();
    state.HuntEmpty.clear();
    state.HuntCurrent = 0;
    state.HuntAllEmptyLogged = false;
}

BotQuestMgr::HuntRotation BotQuestMgr::RotateHuntPoints(Player* bot, State& state, BotGuideStep const& step, uint32 questId,
    uint32 entry, uint32 first, uint32 end)
{
    if (sBotConfig->Quest.HuntPoints == 0 || !state.Route)
        return HuntRotation::Off;

    constexpr float HUNT_POINT_MERGE_YD = 30.0f;    // the compiler's de-duplication distance
    constexpr float HUNT_POINT_ARRIVE_YD = 10.0f;   // at the point: its search is the bot's

    // The group's points, built once per group: each row's own guide point, then every row's hunt points,
    // on the bot's map, one per 30 yd.
    if (state.HuntRoute != state.Route || state.HuntGroup != first || state.HuntGroupEnd != end)
    {
        ClearHuntPoints(state);
        state.HuntRoute = state.Route;
        state.HuntGroup = first;
        state.HuntGroupEnd = end;
        uint32 const mapId = bot->GetMapId();
        auto add = [&](float x, float y, float z, bool hasZ, char const* source)
        {
            for (State::HuntSpot const& spot : state.HuntSpots)
                if (std::hypot(spot.X - x, spot.Y - y) <= HUNT_POINT_MERGE_YD)
                    return;
            State::HuntSpot spot;
            spot.X = x;
            spot.Y = y;
            spot.Z = z;
            spot.HasZ = hasZ;
            spot.Source = source;
            state.HuntSpots.push_back(spot);
        };
        for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
        {
            BotGuideStep const& rowStep = state.Route->Steps[row];
            if (rowStep.HasCoordinate() && (!rowStep.HasMapId || rowStep.MapId == mapId))
                add(rowStep.WorldX, rowStep.WorldY, 0.0f, false, "guide");
        }
        for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
            if (std::vector<BotGuideHuntPoint> const* points = sBotGuideMgr->GetHuntPoints(state.Route->Steps[row].StepId))
                for (BotGuideHuntPoint const& point : *points)
                    if (point.MapId == mapId)
                        add(point.X, point.Y, point.Z, point.HasZ, point.Spawns ? "spawns" : state.Route->Source.c_str());
        state.HuntEmpty.assign(state.HuntSpots.size(), false);

        // The hunt starts at the point nearest the bot (the row's own point when it stands there).
        float best = 0.0f;
        for (uint32 i = 0; i < state.HuntSpots.size(); ++i)
        {
            float const d = std::hypot(state.HuntSpots[i].X - bot->GetPositionX(), state.HuntSpots[i].Y - bot->GetPositionY());
            if (i == 0 || d < best)
            {
                best = d;
                state.HuntCurrent = i;
            }
        }
    }

    uint32 const count = uint32(state.HuntSpots.size());
    if (count <= 1)
        return HuntRotation::Off;   // one point: today's single-point hold

    // The group's targets: every row's entries the target layer was told, this row's own, each row's npc.
    std::vector<uint32> entries;
    auto addEntry = [&entries](uint32 e) { if (e && std::find(entries.begin(), entries.end(), e) == entries.end()) entries.push_back(e); };
    for (auto const& [row, rowEntries] : state.LayerHints.RowEntries)
        if (row >= first && row < end)
            for (uint32 e : rowEntries)
                addEntry(e);
    addEntry(entry);
    for (uint32 row = first; row < end && row < state.Route->Steps.size(); ++row)
        addEntry(state.Route->Steps[row].NpcId);
    if (entries.empty())
        return HuntRotation::Off;

    // A living target in reach: the rows act on it; every point may hold targets again.
    if (FindNearestOfEntries(bot, entries, BOT_CREATURE_SEARCH_RANGE, /*attackableOnly*/ false))
    {
        std::fill(state.HuntEmpty.begin(), state.HuntEmpty.end(), false);
        state.HuntAllEmptyLogged = false;
        return HuntRotation::TargetInReach;
    }

    if (state.HuntAllEmptyLogged)
        return HuntRotation::AllEmpty;   // every point was found empty: the respawn wait

    auto resolve = [bot](State::HuntSpot const& spot, float& x, float& y, float& z)
    {
        x = spot.X;
        y = spot.Y;
        z = spot.Z;
        if (!spot.HasZ)
        {
            float ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT);
            // The top-down ground is the hill above a cave. A floor probed from just above the bot
            // within 25 yd of it wins when the top-down ground is farther than that or invalid (the rule
            // BotGuideMgr::ResolveCoordinate applies to a guide step).
            float const nearGround = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 2.0f);
            if (std::isfinite(nearGround) && nearGround > -10000.0f && std::fabs(nearGround - bot->GetPositionZ()) <= 25.0f
                && (!std::isfinite(ground) || ground < -10000.0f || std::fabs(ground - bot->GetPositionZ()) > 25.0f))
                ground = nearGround;
            z = (std::isfinite(ground) && ground > -10000.0f) ? ground : bot->GetPositionZ();
        }
    };
    auto walk = [&](uint32 index)
    {
        float x, y, z;
        resolve(state.HuntSpots[index], x, y, z);
        BotTargetHints& hints = state.LayerHints;
        hints.HasPoint = true;
        hints.PointTried = true;
        hints.X = x;
        hints.Y = y;
        hints.Z = z;
        WalkToTarget(bot, state, x, y, z);
        return std::make_tuple(x, y, z);
    };

    // Not at the current point yet: walk on to it (its search is the bot's once there).
    State::HuntSpot const& current = state.HuntSpots[state.HuntCurrent];
    if (std::hypot(current.X - bot->GetPositionX(), current.Y - bot->GetPositionY()) > HUNT_POINT_ARRIVE_YD)
    {
        BOT_QUEST_DIAG(bot, state, "bound group: walking to hunt point " + std::to_string(state.HuntCurrent + 1) + "/"
            + std::to_string(count) + " (" + current.Source + ")");
        walk(state.HuntCurrent);
        return HuntRotation::Walking;
    }

    // At the current point with nothing living in reach: it is empty; the nearest unvisited point is next.
    state.HuntEmpty[state.HuntCurrent] = true;
    uint32 next = UINT32_MAX;
    float best = 0.0f;
    for (uint32 i = 0; i < count; ++i)
    {
        if (state.HuntEmpty[i])
            continue;
        float const d = std::hypot(state.HuntSpots[i].X - bot->GetPositionX(), state.HuntSpots[i].Y - bot->GetPositionY());
        if (next == UINT32_MAX || d < best)
        {
            next = i;
            best = d;
        }
    }

    if (next == UINT32_MAX)
    {
        state.HuntAllEmptyLogged = true;
        GuideEv("step", "bound", bot, state).Str("kind", "hunt_all_empty").UInt("quest", questId).UInt("points", count).Emit();
        return HuntRotation::AllEmpty;
    }

    state.HuntCurrent = next;
    auto const [x, y, z] = walk(next);
    GuideEv("step", "bound", bot, state).Str("kind", "hunt_point").UInt("quest", questId).UInt("point", next + 1).UInt("points", count)
        .Str("source", state.HuntSpots[next].Source).Real("x", x).Real("y", y).Real("z", z).Emit();
    (void)step;
    return HuntRotation::Walking;
}

namespace
{
    /// Why a bound talk row's interaction credits nothing: its own objective and, when the core refuses it as not
    /// completable, the open objectives it is sequenced behind.
    std::string DescribeTalkRowRefusal(Player* bot, BotGuideStep const& step)
    {
        Quest const* quest = step.QuestId ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
        QuestObjective const* own = quest && step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        std::string detail = "talk to " + std::to_string(step.NpcId) + " for quest " + std::to_string(step.QuestId)
            + " credited nothing";
        if (!own)
            return detail + " (the row names no objective of the quest)";
        detail += "; row objective " + std::to_string(own->ID) + " type " + std::to_string(own->Type) + " object "
            + std::to_string(own->ObjectID) + " ";
        // A PROGRESS_BAR objective has no slot data: the core's complete answer stands for its count.
        if (own->Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            detail += bot->IsQuestObjectiveComplete(step.QuestId, own->ID) ? "bar full" : "bar not full";
        else
            detail += std::to_string(bot->GetQuestObjectiveData(*own)) + "/" + std::to_string(own->Amount);
        if (bot->IsQuestObjectiveCompletable(step.QuestId, own->ID))
            return detail + ", completable but this interaction is not its credit";
        detail += ", not completable: open earlier objectives";
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (&objective == own)
                break;
            if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !bot->IsQuestObjectiveComplete(step.QuestId, objective.ID))
                detail += " " + std::to_string(objective.ID) + " (type " + std::to_string(objective.Type) + " object "
                    + std::to_string(objective.ObjectID) + ")";
        }
        return detail;
    }
}

void BotQuestMgr::DoBoundTalk(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const now = getMSTime();
    uint32 const questId = step.QuestId;

    // Rule: talk again only from an idle bot - the last talk may have started a vehicle ride, an
    // escort/follow, a scene or a fight that is still delivering the credit - and only when no
    // objective credit landed in the last BOUND_TALK_CREDIT_QUIET_MS.
    MovementGeneratorType const motion = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    char const* busy = nullptr;
    if (bot->GetVehicle())
        busy = "in a vehicle";
    else if (motion == FOLLOW_MOTION_TYPE || motion == WAYPOINT_MOTION_TYPE || motion == SPLINE_CHAIN_MOTION_TYPE
        || motion == EFFECT_MOTION_TYPE)
        busy = "following/escorted";
    else if (bot->GetSceneMgr().GetActiveSceneCount() > 0)
        busy = "in a scene";
    else if (bot->IsInCombat())
        busy = "in combat";
    else if (bot->HasUnitState(UNIT_STATE_CASTING))
        busy = "casting";
    else if (state.LastObjectiveCreditMs && getMSTimeDiff(state.LastObjectiveCreditMs, now) < BOUND_TALK_CREDIT_QUIET_MS)
        busy = "credited within the quiet window";

    if (busy)
    {
        if (state.BoundTalkWaitStep != state.Step)
        {
            state.BoundTalkWaitStep = state.Step;
            BOT_QUEST_DIAG(bot, state, std::string("bound talk waits: ") + busy);
        }
        return;
    }
    state.BoundTalkWaitStep = UINT32_MAX;

    // The row's own objective nothing in the world data credits (a client-side mechanic: a skill track window, a dragon
    // glyph, a trait learned in the client's UI) is credited at the row's point.
    // An objective the row's NPC spell click credits is left to that click until BOUND_TALK_MAX_UNCREDITED clicks in
    // a row credited nothing; then the skip takes it.
    bool clickCredits = false;
    if (step.NpcId && step.QuestId && step.ObjectiveIndex >= 1
        && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            clickCredits = own->Type == QUEST_OBJECTIVE_MONSTER && uint32(own->ObjectID) != step.NpcId
                && ((GetCreatureSpawnPoints(uint32(own->ObjectID)).empty() && SpellClickCanCreditEntry(step.NpcId, uint32(own->ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(own->ObjectID)));
    bool const clickTriesLeft = state.BoundTalkTryStep != state.Step || state.BoundTalkTries < BOUND_TALK_MAX_UNCREDITED;
    if ((!clickCredits || !clickTriesLeft) && MechanicSkipRowObjective(bot, state, step))
        return;

    // An interaction that leaves the quest's objective total unchanged is counted; past BOUND_TALK_MAX_UNCREDITED of
    // them in a row the step fails with the objective that refuses the credit, instead of talking every quiet window.
    auto const uncreditedTry = [&]() -> bool
    {
        int32 const total = GetQuestObjectiveTotal(bot, questId);
        if (state.BoundTalkTryStep != state.Step || total != state.BoundTalkTryTotal)
        {
            state.BoundTalkTryStep = state.Step;
            state.BoundTalkTryTotal = total;
            state.BoundTalkTries = 0;
        }
        if (++state.BoundTalkTries <= BOUND_TALK_MAX_UNCREDITED)
            return false;
        std::string const detail = DescribeTalkRowRefusal(bot, step);
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", STOP_BOUND_TALK_CREDITS_NOTHING)
            .Str("then", "fail_step").UInt("entry", step.NpcId).UInt("tries", state.BoundTalkTries - 1).Str("detail", detail).Emit();
        state.BoundTalkTryStep = UINT32_MAX;
        FailStep(bot, state, questId, STOP_BOUND_TALK_CREDITS_NOTHING, detail);
        return true;
    };

    // A talk that credited nothing is not repeated at once; the quiet window lets it be tried again.
    if (state.ObjectiveCreditStalled && state.BoundTalkStallMs && getMSTimeDiff(state.BoundTalkStallMs, now) >= BOUND_TALK_CREDIT_QUIET_MS)
    {
        if (uncreditedTry())
            return;
        state.ObjectiveCreditStalled = false;
        state.BoundTalkStallMs = 0;
    }

    if (step.NpcId)
    {
        state.LastInteractNpcId = step.NpcId;

        // A TALKTO objective of the quest: the core's own talk credit.
        if (questId && CreditTalkToObjective(bot, state, questId, step.NpcId))
            return;

        // The row's own objective counts a spell learned from the NPC's trainer option.
        if (CreditTrainerObjective(bot, state, step))
            return;

        // The NPC's SmartAI gossip hello credits the row's own MONSTER objective creature: the hello at the creature
        // that stands at the row's point (any creature whose hello gives that credit) runs its whole script.
        if (CreditGossipHelloProxyObjective(bot, state, step, uncreditedTry))
            return;

        // The row's own objective is an ITEM the talk line's NPC drops and the bot can attack it: the item comes from
        // its loot, so the row kills and loots it. The interaction credit below gives the kill credit only, never the
        // item.
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(questId); quest && step.ObjectiveIndex >= 1)
            if (QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0
                && bot->GetQuestObjectiveData(*own) < own->Amount)
            {
                std::vector<uint32> const& sources = GetItemSourceCreatures(uint32(own->ObjectID));
                if (std::find(sources.begin(), sources.end(), step.NpcId) != sources.end())
                {
                    Creature* const npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE);
                    if (!npc || bot->IsValidAttackTarget(npc))
                    {
                        DoKill(bot, state, step);
                        return;
                    }
                }
            }

        // A MONSTER objective whose creature *is* the talk line's NPC (a rescue/interaction NPC:
        // `clicknpc Injured Stormwind Infantry##50047 |q 28813/1`): the interaction credit
        // is made by this leg.
        // A MONSTER objective on a credit-only creature (no spawn anywhere: Light's Arsenal's "[DNT] Kill Credit" 240919)
        // is counted by the spellclick creature the line names (the weapon 240963): its spell click is the interaction,
        // the rule CreditNpcGossipObjective's creditsNpc applies. No direct kill credit for it: the NPC is not the
        // objective's creature.
        bool needsInteraction = false;
        bool creditOnlySpellClick = false;
        bool const npcHasSpellClick = sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin()
            != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end();
        if (Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                // A TALKTO objective on a spellclick NPC is credited by its click (Unit::HandleSpellClick).
                if (objective.Type == QUEST_OBJECTIVE_TALKTO && npcHasSpellClick && uint32(objective.ObjectID) == step.NpcId
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    creditOnlySpellClick = true;
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || bot->GetQuestObjectiveData(objective) >= objective.Amount)
                    continue;
                if (uint32(objective.ObjectID) == step.NpcId)
                    needsInteraction = true;
                else if (npcHasSpellClick && ((GetCreatureSpawnPoints(uint32(objective.ObjectID)).empty()
                        && SpellClickCanCreditEntry(step.NpcId, uint32(objective.ObjectID)))
                    || SpellClickCreditsEntry(step.NpcId, uint32(objective.ObjectID))))
                    creditOnlySpellClick = true;
            }

        // The client's own interaction first: the NPC's spellclick or its scripted gossip option.
        if ((needsInteraction || creditOnlySpellClick) && CreditNpcGossipObjective(bot, state, step, false))
            return;

        if (needsInteraction)
        {
            if (Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE))
            {
                state.BoundWaitStep = UINT32_MAX;
                if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
                {
                    WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
                    return;
                }
                if (uncreditedTry())
                    return;
                InteractEv("talk", bot, state, step.NpcId, npc->GetGUID(), questId, "interacted").Str("kind", "bound_step").Emit();
                bot->KilledMonsterCredit(step.NpcId, npc->GetGUID());
                // The quiet window starts here even if the credit lands a tick later.
                state.LastObjectiveCreditMs = now;
                return;
            }
        }

        // No objective names the NPC: its SmartAI gossip option starts what credits the quest (a spar).
        if (!needsInteraction && questId && CreditStepQuestSmartGossip(bot, state, step, questId))
            return;

        // The row's NPC offers no crediting option, but a same-name creature at the row's point does: that creature is
        // the one the row means.
        if (!needsInteraction && questId && CreditSameNameGossipSelectObjective(bot, state, step))
            return;
    }
    else if (questId)
    {
        // A talk line naming no NPC: the scripted gossip option at the step point,
        // or the quest's TALKTO objective.
        if (CreditGossipSelectObjective(bot, state, step))
            return;
        if (CreditTalkToObjective(bot, state, questId))
            return;

        // A talk line whose quest has an open kill objective with spawned credit creatures, and no talk or gossip
        // credit to take: attacking those creatures credits it, so the row hunts them.
        if (Quest const* const talkQuest = sObjectMgr->GetQuestTemplate(questId))
            for (QuestObjective const& objective : talkQuest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && bot->GetQuestObjectiveData(questId, objective.ID) < objective.Amount
                    && !GetKillCreditCreatures(uint32(objective.ObjectID)).empty())
                {
                    DoKill(bot, state, step);
                    return;
                }
    }

    if (state.ObjectiveCreditStalled && !state.BoundTalkStallMs)
        state.BoundTalkStallMs = now;   // the stalled talk's time, for the quiet-window retry above
    else if (!state.ObjectiveCreditStalled)
        state.BoundTalkStallMs = 0;

    // Nothing to talk to right now: the group's other rows, else hold at the point.
    HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
}
