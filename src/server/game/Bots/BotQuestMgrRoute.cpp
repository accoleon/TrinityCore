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

// BotQuestMgr: the route and its cursor - start, park and fast-forward, the cursor save, resume and stage, the route
// history row, route selection and the guide chain, the level band, Zygor jumps.

#include "GitRevision.h"
#include "BotDb.h"
#include "BotQuestMgr.h"
#include "BotAI.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRouter.h"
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

namespace
{
    // How often the persisted route cursor (`character_bot_route`) may be
    // written. A restart therefore resumes at most this far behind the live
    // frontier, which costs at most a step or two of re-walking - and the
    // pre-filter re-derives the frontier anyway. The bound exists
    // because the pre-filter can advance MAX_STEP_SKIP steps inside one tick.
    constexpr uint32 ROUTE_CURSOR_SAVE_MS = 2000;

    // How long a fresh login waits for the map's own exit teleport to start before the cursor is judged.
    constexpr uint32 CORE_EXIT_WAIT_MS = 5000;
    // The done quests of a guide that make it one the bot has got into, and how many guides of its chain are looked at.
    constexpr uint32 CATCH_UP_MIN_QUESTS = 3;
    constexpr uint32 CATCH_UP_CHAIN_GUIDES = 8;

    // The step jumps one route entry may take (a label cycle in a guide must not spin the cursor).
    constexpr uint32 MAX_ROUTE_JUMPS = 64;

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

    /// Is \a start where the bot's own race and class begin and its homebind still is? A bot of another start, and one
    /// that has left, only travels or quests on these maps, as Harandar's.
    bool IsOwnStart(Player const* bot, StartFastForwardEntry const* start)
    {
        PlayerInfo const* const info = sObjectMgr->GetPlayerInfo(bot->GetRace(), bot->GetClass());
        auto const isStartMap = [start](uint32 mapId) { return std::ranges::find(start->Maps, mapId) != start->Maps.end(); };
        return info && isStartMap(info->createPosition.Loc.GetMapId()) && isStartMap(bot->m_homebind.GetMapId());
    }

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

// Total XP across levels (levels below `level` fully earned plus the current bar).
uint64 BotTotalXp(uint32 level, uint32 xp)
{
    uint64 total = xp;
    for (uint32 l = 1; l < level; ++l)
        total += sObjectMgr->GetXPForLevel(l);
    return total;
}
}

void BotQuestMgr::DropRouteCursor(ObjectGuid guid)
{
    // Both halves - the in-memory cursor (BotMgr::_botRoutes) is what EnsureStarted ->
    // ResumeRouteCursor reads after the teleport, so a DELETE alone leaves it to be resumed
    // (trap bot-route-cursor-cache). An empty key erases the in-memory cursor.
    sBotMgr->SaveBotRoute(guid, "", 0, 0, UINT32_MAX);
    BotDb::Execute(Trinity::StringFormat("DELETE FROM character_bot_route WHERE guid = {}", guid.GetCounter()).c_str());
}

bool BotQuestMgr::TryStartFastForward(Player* bot, State& state, uint32 now)
{
    StartFastForwardConfig const& ff = GetStartFastForwardConfig();
    StartFastForwardEntry const* start = ff.ForMap(bot->GetMapId());
    if (start && !IsOwnStart(bot, start))
        return false;
    if (!start)
    {
        state.FastForwardWaitMs = 0;
        // A bot that has left the start map (this fast-forward's teleport, or one done before
        // the rebind existed) still has its homebind there; move it to the team destination.
        StartFastForwardEntry const* const home = ff.ForMap(bot->m_homebind.GetMapId());
        if (home && IsOwnStart(bot, home) && bot->IsInWorld() && !bot->IsBeingTeleported())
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
    ClearTravelPlan(state);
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

    ClearTravelPlan(state);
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

/// The three reads of a bot's histories and what they returned so far.
struct BotQuestMgr::RouteHistoryRead
{
    std::vector<QueryCallback> Queries;
    std::vector<std::string> FinishedRoutes;
    std::vector<State::RouteDeathRow> RouteDeaths;
    std::map<uint8, uint32> LevelPlayedS;
};

bool BotQuestMgr::ReadRouteHistory(Player* bot, State& state, bool wait)
{
    if (!state.HistoryRead || wait)
    {
        state.HistoryRead = std::make_shared<RouteHistoryRead>();
        RouteHistoryRead* const read = state.HistoryRead.get();
        // Behind the bot's own queued history writes, so a relog reads the rows its logout wrote. A console command reads
        // at once instead: the world thread does not wait for the queue.
        auto const ask = [&](CharacterDatabaseStatements statement, std::function<void(PreparedQueryResult)> take)
        {
            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(statement);
            stmt->setUInt64(0, bot->GetGUID().GetCounter());
            if (wait)
                take(CharacterDatabase.Query(stmt));
            else
                read->Queries.push_back(BotDb::Query(stmt).WithPreparedCallback(std::move(take)));
        };
        ask(CHAR_SEL_BOT_ROUTE_HISTORY_FINISHED, [read](PreparedQueryResult result)
        {
            if (result)
                do
                    read->FinishedRoutes.push_back((*result)[0].GetString());
                while (result->NextRow());
        });
        // Death avoidance is this bot's own, from its route history - not
        // a guide-wide ledger of other bots' deaths.
        ask(CHAR_SEL_BOT_ROUTE_HISTORY_DEATHS, [read](PreparedQueryResult result)
        {
            if (result)
                do
                {
                    Field* f = result->Fetch();
                    read->RouteDeaths.push_back({ f[0].GetString(), f[1].GetUInt8(), f[2].GetUInt32() });
                } while (result->NextRow());
        });
        ask(CHAR_SEL_BOT_LEVEL_HISTORY, [read](PreparedQueryResult result)
        {
            if (result)
                do
                {
                    Field* f = result->Fetch();
                    read->LevelPlayedS[f[0].GetUInt8()] = f[1].GetUInt32();
                } while (result->NextRow());
        });
    }

    std::shared_ptr<RouteHistoryRead> const read = state.HistoryRead;
    std::erase_if(read->Queries, [](QueryCallback& query) { return query.InvokeIfReady(); });
    if (!read->Queries.empty())
        return false;

    for (std::string& key : read->FinishedRoutes)
        if (std::find(state.FinishedRoutes.begin(), state.FinishedRoutes.end(), key) == state.FinishedRoutes.end())
            state.FinishedRoutes.push_back(std::move(key));
    std::ranges::move(read->RouteDeaths, std::back_inserter(state.RouteDeaths));
    state.StoredLevelPlayedS = std::move(read->LevelPlayedS);
    state.HistoryRead.reset();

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

    // The route is chosen with the bot's history at hand.
    if (!ReadRouteHistory(bot, state, false))
        return;

    state.Started = true;
    RefreshStepBudget(state, now);

    // Resume the frontier the bot stopped at when the persisted
    // cursor still applies; otherwise select the route it should be on and
    // let the pre-filter below seek past what it has already done.
    BotGuideRoute const* route = nullptr;
    uint32 step = 0;
    bool const resumed = ResumeRouteCursor(bot, route, step);

    // The prey goal reaches this controller only for the quests that open its Hunt Table.
    if (!route && sBotMgr->GetBotGoal(bot) == BotGoal::Prey)
        route = PreyUnlockRoute(bot);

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

    if (!resumed)
        step = CatchUpRoute(bot, state, route);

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

    // The rewind budgets last until a stop is released (2). The relog retry and a released stop start at the leg the
    // failed step waits behind; FailStepIndex keeps naming the failed step, so its second failure is still told apart.
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()); cursor && cursor->GuideKey == route->Key)
        {
            if (cursor->StepAttempts < 2)
                RestoreRewinds(state, cursor->Rewinds);
            else
                state.CursorDirty = true;
            if (cursor->StepAttempts && step < route->Steps.size())
            {
                uint32 const failed = cursor->FailStep < route->Steps.size() && route->Steps[cursor->FailStep].Order == route->Steps[step].Order
                    ? cursor->FailStep : step;
                state.Step = failed;
                uint32 const quest = ResolveStepQuest(state, route->Steps[failed]);
                if (uint32 const leg = OpenLegBefore(bot, state, quest, failed); leg != UINT32_MAX && leg < step)
                    step = leg;
                state.Step = step;
            }
        }

    // The guide is read again once a server start, before any trip to the cursor's row is armed.
    bool const firstSight = FirstSightThisBoot(bot->GetGUID().GetCounter());
    if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()); cursor && cursor->GuideKey == route->Key)
        RestoreCatchUp(state, *route, cursor->CatchUp);
    if (resumed && firstSight)
        step = state.Step = CatchUpAtLogin(bot, state, step);
    else if (!resumed)
        state.CatchUpRoute = nullptr;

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

    if (resumed)
        SetOpenHint(bot->GetGUID().GetCounter(), firstSight ? "boot_resume" : "relog_resume", false);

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

void BotQuestMgr::SaveRouteCursor(Player* bot, State& state)
{
    if (!bot || !state.Route || state.Route->Key.empty())
        return;

    // The cursor carries the step's failed attempts with where it stands: the
    // relog retry's count must survive the relog it is.
    sBotMgr->SaveBotRoute(bot->GetGUID(), state.Route->Key, state.Step,
        state.StepAttempts, state.FailStepIndex, state.StepPlayedS, CursorStepOrder(*state.Route, state.Step),
        state.RouteChained, PersistedGiveUps(state), PersistedRewinds(bot, state), PersistedCatchUp(bot, state));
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
    if (!bot)
    {
        error = "no bot";
        return false;
    }
    State const* const known = FindState(bot->GetGUID());
    std::string const want = !key.empty() ? key : (known && known->Route ? known->Route->Key : std::string());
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

    // Refuse a stage that leaves neither a quest step nor an unmet `ding` gate with work for the bot. A step whose `only`
    // condition excludes the bot is skipped at entry (cond only=false), so it is no work either.
    {
        bool anyWork = false;
        for (size_t i = at; i < route->Steps.size() && !anyWork; ++i)
        {
            BotGuideStep const& st = route->Steps[i];
            if (((st.QuestId && !IsStepSatisfied(bot, st, st.QuestId))
                    || (st.Action == BotGuideAction::Ding && bot->GetLevel() < st.DingLevel))
                && BoundRowApplies(bot, st))
                anyWork = true;
        }
        if (!anyWork)
        {
            error = Trinity::StringFormat("every quest step from {} is done for this bot", stepOrder);
            return false;
        }
    }

    // The same reset a new route pass gets (EnterRoute, which also saves the cursor at index 0),
    // then the step itself and the per-step fields `Advance` resets. A bot staged before its first quest tick gets its
    // state here, with the route history `EnsureStarted` would have loaded.
    State& state = StateFor(bot->GetGUID());
    if (!state.Started)
        ReadRouteHistory(bot, state, true);
    state.Started = true;
    state.Halted = false;
    state.RewindBudgets.clear();
    EnterRoute(bot, state, route, /*catchUp*/ false);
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
    state.NoTravelLiftedRoute = nullptr;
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
    // Goal none selects nothing: a cursor written under it still names the guide the bot was on before.
    if (cursor->Goal != goal && !(cursor->Goal == BotGoal::None && (goal == BotGoal::Questing || goal == BotGoal::Leveling)))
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
    BotDb::Execute(stmt);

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

void BotQuestMgr::LeaveGuide(Player* bot, char const* why, std::string const& nextGuide)
{
    State* state = nullptr;
    {
        std::lock_guard<std::shared_mutex> lock(_statesMutex);
        auto itr = _states.find(bot->GetGUID());
        if (itr != _states.end())
            state = &itr->second;
    }
    if (!state || !state->Started || !state->Route)
        return;

    GuideEv("cursor", "guide_left", bot, *state).Str("guide", state->Route->Key).Str("why", why).UInt("step", state->Step)
        .UInt("level", bot->GetLevel()).Str("next_guide", nextGuide).Emit();
    ClearTravelPlan(*state);
    state->HasMoveTarget = false;
    state->Step = uint32(state->Route->Steps.size());
    state->JumpGuide = nextGuide;
    state->StepAttempts = 0;
    state->FailStepIndex = UINT32_MAX;
    state->CursorDirty = true;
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

bool BotQuestMgr::LeaveRouteForLevel(Player* bot, State& state, BotGuideStep const& step, std::string const& detail)
{
    BotGoal const goal = sBotMgr->GetBotGoal(bot);
    if (!state.Route || (goal != BotGoal::Questing && goal != BotGoal::Leveling) || state.RouteTransitions >= MAX_ROUTE_TRANSITIONS)
        return false;

    uint8 const level = bot->GetLevel();
    if (state.LevelGateLevel != level)
    {
        state.LevelGatedRoutes.clear();
        state.LevelGateLevel = level;
    }
    std::string const leftKey = state.Route->Key;
    if (std::find(state.LevelGatedRoutes.begin(), state.LevelGatedRoutes.end(), leftKey) == state.LevelGatedRoutes.end())
        state.LevelGatedRoutes.push_back(leftKey);

    std::vector<std::string> excluded = state.FinishedRoutes;
    excluded.insert(excluded.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
    excluded.insert(excluded.end(), state.LevelGatedRoutes.begin(), state.LevelGatedRoutes.end());
    BotGuideRoute const* replacement = SelectRouteFor(bot, state, excluded);
    if (!replacement || replacement->Key == leftKey)
        return false;

    ++state.RouteTransitions;
    std::string const newKey = replacement->Key;
    uint32 const newSteps = uint32(replacement->Steps.size());
    uint32 const gateLevel = step.DingLevel;
    TouchRouteHist(bot, state, getMSTime());
    WriteRouteExit(bot->GetGUID(), state, "level_gate", newKey);
    // No catch-up: it walks the guide chain, which can lead back to the guide being left.
    EnterRoute(bot, state, replacement, /*catchUp*/ false);
    state.GrindStep = UINT32_MAX;
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    GuideEv("selection", "selected", bot, state).Str("guide", newKey).UInt("steps", newSteps).Str("via", "level_gate")
        .Str("left", leftKey).UInt("level", level).UInt("gate_level", gateLevel).Str("detail", detail)
        .Bool("travelling", state.RouteTravelActive).Emit();
    return true;
}

bool BotQuestMgr::LeaveRouteForPrerequisite(Player* bot, State& state)
{
    BotGoal const goal = sBotMgr->GetBotGoal(bot);
    if (!state.Route || (goal != BotGoal::Questing && goal != BotGoal::Leveling) || state.RouteTransitions >= MAX_ROUTE_TRANSITIONS)
        return false;

    uint32 openingQuest = 0;
    uint32 const blocking = BotGuideMgr::OpeningPrerequisiteBlock(bot, *state.Route, &openingQuest);
    if (!blocking)
        return false;

    std::string const leftKey = state.Route->Key;
    std::vector<std::string> excluded = state.FinishedRoutes;
    excluded.insert(excluded.end(), state.RefusedRoutes.begin(), state.RefusedRoutes.end());
    excluded.push_back(leftKey);
    BotGuideRoute const* replacement = SelectRouteFor(bot, state, excluded);
    if (!replacement || replacement->Key == leftKey)
        return false;

    ++state.RouteTransitions;
    std::string const newKey = replacement->Key;
    uint32 const newSteps = uint32(replacement->Steps.size());
    TouchRouteHist(bot, state, getMSTime());
    WriteRouteExit(bot->GetGUID(), state, "opening_prereq", newKey);
    // No catch-up: it walks the guide chain, which can lead back to the guide being left.
    EnterRoute(bot, state, replacement, /*catchUp*/ false);
    state.GrindStep = UINT32_MAX;
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    GuideEv("selection", "selected", bot, state).Str("guide", newKey).UInt("steps", newSteps).Str("via", "opening_prereq")
        .Str("left", leftKey).UInt("quest", openingQuest).UInt("prereq", blocking).UInt("level", bot->GetLevel())
        .Bool("travelling", state.RouteTravelActive).Emit();
    return true;
}

bool BotQuestMgr::CatchUpRowApplies(Player* bot, BotGuideStep const& step)
{
    if (step.HasOnly && !EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr))
        return false;
    if (!step.QuestId)
        return true;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    return quest && bot->SatisfyQuestClass(quest, false) && bot->SatisfyQuestRace(quest, false);
}

uint32 BotQuestMgr::RouteFrontier(Player* bot, BotGuideRoute const& route, uint32& done, uint32& quests)
{
    done = quests = 0;
    uint32 frontier = 0, seen = 0, seenDone = 0;
    std::set<uint32> counted;
    for (uint32 i = 0; i < route.Steps.size(); ++i)
    {
        BotGuideStep const& step = route.Steps[i];
        if (step.Action != BotGuideAction::TurnIn || !step.QuestId || !CatchUpRowApplies(bot, step))
            continue;
        bool const rewarded = bot->IsQuestRewarded(step.QuestId);
        if (counted.insert(step.QuestId).second)
        {
            ++seen;
            seenDone += rewarded ? 1 : 0;
        }
        if (rewarded && seenDone >= CATCH_UP_MIN_QUESTS && seenDone * 2 >= seen)
        {
            frontier = i + 1;
            done = seenDone;
            quests = seen;
        }
    }
    return frontier;
}

uint32 BotQuestMgr::CatchUpRoute(Player* bot, State const& state, BotGuideRoute const*& route)
{
    BotGoal const goal = sBotMgr->GetBotGoal(bot);
    if (!route || route->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY || (goal != BotGoal::Questing && goal != BotGoal::Leveling))
        return 0;

    // The last guide of the chain the bot got into: the quests it left open in the guides before it are behind it.
    BotGuideRoute const* const from = route;
    uint32 done = 0, quests = 0;
    uint32 frontier = RouteFrontier(bot, *route, done, quests);
    std::vector<std::string> const deadly = DeadlyRoutes(state, bot->GetLevel());
    auto const listed = [](std::vector<std::string> const& keys, std::string const& key) { return std::ranges::find(keys, key) != keys.end(); };
    uint8 const faction = sBotGuideMgr->FactionOf(bot);
    std::set<std::string> visited{ route->Key };
    BotGuideRoute const* next = route;
    for (uint32 n = 0; n < CATCH_UP_CHAIN_GUIDES; ++n)
    {
        next = sBotGuideMgr->GetNextRouteRaw(next->Key, faction);
        if (!next || next->Source != from->Source || next->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY || !visited.insert(next->Key).second)
            break;
        if (listed(state.FinishedRoutes, next->Key) || listed(state.RefusedRoutes, next->Key) || listed(deadly, next->Key)
            || !sBotGuideMgr->GuideFitsBot(next->Key, bot->GetClass(), bot->GetLevel()))
            continue;
        uint32 nextDone = 0, nextQuests = 0;
        if (uint32 const reached = RouteFrontier(bot, *next, nextDone, nextQuests))
        {
            route = next;
            frontier = reached;
            done = nextDone;
            quests = nextQuests;
        }
    }
    if (!frontier)
        return 0;

    std::vector<BotGuideStep> const& steps = route->Steps;
    uint32 const size = uint32(steps.size());
    auto const open = [&](uint32 i)
    {
        return steps[i].QuestId && CatchUpRowApplies(bot, steps[i]) && !IsStepSatisfied(bot, steps[i], steps[i].QuestId);
    };
    auto const acceptRow = [&](uint32 questId)
    {
        for (uint32 i = 0; i < size; ++i)
            if (steps[i].QuestId == questId && steps[i].Action == BotGuideAction::Accept && open(i))
                return i;
        return size;
    };

    // The first row to do from there on. An accept the bot is refused goes back to the row that takes the quest it waits
    // for; with no such row the guide cannot give it and it is passed. A quest refused for the level alone is waited for.
    char const* why = "frontier";
    uint32 target = size;
    for (uint32 i = frontier; i < size && target == size; ++i)
    {
        if (!open(i))
            continue;
        target = i;
        std::set<uint32> asked;
        while (target < size && steps[target].Action == BotGuideAction::Accept)
        {
            Quest const* const quest = sObjectMgr->GetQuestTemplate(steps[target].QuestId);
            if (bot->CanTakeQuest(quest, false) || !bot->SatisfyQuestLevel(quest, false))
                break;
            uint32 const prereq = GetBlockingPrerequisite(bot, quest, route, target);
            target = prereq && asked.insert(prereq).second ? acceptRow(prereq) : size;
            why = "prerequisite";
        }
        if (target == size)
            why = "frontier";
    }

    // A quest still in the log is finished first.
    for (uint32 i = 0; i < std::min(frontier, target); ++i)
        if (steps[i].Action != BotGuideAction::Accept && bot->FindQuestSlot(steps[i].QuestId) < MAX_QUEST_LOG_SIZE && open(i))
        {
            target = i;
            why = "quest_in_log";
        }

    // The rows without a quest just before it are the way there: a bot on another map keeps them.
    if (target < size)
        if (uint32 const map = StepTargetMap(route, target); map != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, map))
            while (target > 0 && !steps[target - 1].QuestId && CatchUpRowApplies(bot, steps[target - 1]))
                --target;

    BotEvent("Guide", "cursor", "fast_forward").Bot(bot).Str("kind", "caught_up").Str("from", from->Key).Str("guide", route->Key)
        .UInt("frontier", frontier).UInt("step", target).UInt("zygor_step", target < size ? steps[target].Order : 0u).UInt("steps", size)
        .UInt("quest", target < size ? steps[target].QuestId : 0u).UInt("done", done).UInt("quests", quests).Str("why", why).Emit();
    return target;
}

void BotQuestMgr::EnterRoute(Player* bot, State& state, BotGuideRoute const* route, bool catchUp /*= true*/)
{
    EndCatchUp(bot, state);
    state.Step = catchUp ? CatchUpRoute(bot, state, route) : 0;
    state.Route = route;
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
        // A first step whose `|only if` excludes this bot arms no trip: SkipOffMapOnlyFalse passes it.
        uint32 const firstMap = StepTargetMap(route, state.Step);
        bool const onlyExcludes = state.Step < route->Steps.size() && route->Steps[state.Step].HasOnly
            && !EvaluateBotGuideRole(bot, route->Steps[state.Step], BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr);
        state.RouteTravelActive = firstMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, firstMap) && !onlyExcludes;
    }
    state.RouteTravelLogMs = 0;
    state.Finished = false;
    state.CurrentQuest = 0;
    state.RetryQuestId = 0;
    state.RetryCount = 0;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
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

void BotQuestMgr::LoadCursorRoutes()
{
    QueryResult result = CharacterDatabase.Query(
        "SELECT DISTINCT r.guide_key, c.race FROM character_bot_route r JOIN character_bot_roster b ON b.guid = r.guid AND b.enabled = 1 "
        "JOIN characters c ON c.guid = r.guid WHERE r.guide_key <> ''");
    if (!result)
        return;

    do
    {
        Field* f = result->Fetch();
        sBotGuideMgr->GetRouteByKey(f[0].GetString(), Player::TeamForRace(f[1].GetUInt8()) == ALLIANCE ? 1 : 2);
    } while (result->NextRow());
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
    state.EventRetreats = 0;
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
    return state.Route && JumpHeldRow(*state.Route, state.Step);
}

bool BotQuestMgr::JumpHeldRow(BotGuideRoute const& route, uint32 index)
{
    if (index >= route.Steps.size())
        return false;
    BotGuideStep const& step = route.Steps[index];
    if (!step.HasComplete)
        return false;
    std::vector<BotGuideStepJump> const* jumps = route.JumpsAt(step.Order);
    if (!jumps || std::none_of(jumps->begin(), jumps->end(), [](BotGuideStepJump const& j) { return !j.OnComplete; }))
        return false;
    for (BotGuideStepCondition const& cond : step.Conditions)
        if (cond.StepRole == BotGuideStepCondition::Role::Complete && cond.KindId != BotGuideCondKind::Never)
            return false;
    return true;
}
