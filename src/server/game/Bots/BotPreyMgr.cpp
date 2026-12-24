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

#include "BotPreyMgr.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotRouter.h"
#include "BotTravelMgr.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "PreyRewards.h"
#include "Random.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldQuestMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

using namespace Prey;

namespace
{
    constexpr uint32 NPC_HUNT_TABLE = 245824;
    constexpr uint32 NPC_COALESCED_ANGUISH = 257205;

    constexpr float TABLE_REACH_YD = 3.0f;              // a client closes the table map at once when opened from farther off
    constexpr float TABLE_KEEP_YD = 9.0f;               // bots make room for each other around it
    constexpr float CRYSTAL_KEEP_YD = 60.0f;            // farther than this, a routed way back
    constexpr float ZONE_ARRIVAL_YD = 25.0f;
    constexpr float CRYSTAL_ARRIVAL_YD = 8.0f;
    constexpr float HUNTING_GROUND_YD = 300.0f;         // the hunt is played this close around the crystal point
    constexpr float SPOT_MIN_YD = 40.0f;                // another hunting spot lies this far ...
    constexpr float SPOT_MAX_YD = 250.0f;               // ... to this far from the bot
    constexpr float SPOT_CRYSTAL_YD = 250.0f;           // and no farther than this from the crystal point
    constexpr float SPOT_ARRIVAL_YD = 10.0f;
    constexpr float SPOT_MIN_RADIUS_YD = 20.0f;         // enemies this close around a spot at the ground's edge are still fought
    constexpr float OBJECT_NEAR_YD = 60.0f;             // an object off the hunting ground is used from no farther
    constexpr float TRAP_STAND_YD = 3.0f;               // a trap springs within 1.5 yd
    constexpr uint32 STAND_SIDES = 8;                   // looked at around an object
    constexpr float STAND_MAX_STEP_YD = 2.0f;           // between the ground of the stand and the object
    constexpr float AT_FEET_YD = 1.5f;
    constexpr float TRAIL_ARRIVAL_YD = 1.5f;            // the trail is walked into: the prey appears within 4 yd
    constexpr float CLICK_REACH_YD = 4.0f;              // beside the creature's combat reach
    constexpr float FULL_HEALTH_PCT = 95.0f;
    constexpr float SANCTUM_RADIUS_YD = 45.0f;          // the Hunt Table's room; vendors and Astalor stand on its roof
    constexpr float SANCTUM_HEIGHT_YD = 8.0f;

    constexpr uint32 NO_OFFER_WAIT_MS = 5 * MINUTE * IN_MILLISECONDS;
    constexpr uint32 TRAVEL_RETRY_MS = 30 * IN_MILLISECONDS;
    constexpr uint32 REFUSED_QUEST_MS = HOUR * IN_MILLISECONDS;     // a dropped hunt is not taken again before this
    constexpr uint32 OBJECT_LIMIT_MS = 45 * IN_MILLISECONDS;
    constexpr uint32 OBJECT_USE_RETRY_MS = 4 * IN_MILLISECONDS;     // the longest use is a 2 s cast
    constexpr uint32 SPOT_IDLE_MS = 90 * IN_MILLISECONDS;           // no progress for this long: another spot
    constexpr uint32 SPOT_LOOK_MS = 2 * IN_MILLISECONDS;            // between two looks for enemies on the hunting ground
    constexpr uint32 SPOT_CANDIDATES = 10;                          // looked at in one update
    constexpr uint32 ROOM_SEARCHES = 12;                            // updates the search on arrival lasts at most
    constexpr uint32 ROOM_TRIES = 20;                               // of the server's placement test, one a second in a hunt
    constexpr uint32 ROOM_ENOUGH = 3;
    constexpr uint32 MAX_OBJECT_USES = 5;
    constexpr uint32 MAX_FIGHTS_LOST = 3;
    constexpr uint32 MAX_TRAVEL_FAILURES = 3;
    constexpr uint32 MAX_HUNT_TIMEOUTS = 3;
    constexpr uint32 PORTAL_WAIT_MS = 8 * IN_MILLISECONDS;          // it opens 3 s after the kill, for hunters who have one
    // what a viewer of a self-bot's client needs: the open portal, the room after the loading screen, then the time to read the rewards
    constexpr uint32 CLIENT_PORTAL_MS = 3 * IN_MILLISECONDS;
    constexpr uint32 CLIENT_ARRIVAL_MS = 3 * IN_MILLISECONDS;
    constexpr uint32 CLIENT_LOADING_MAX_MS = 20 * IN_MILLISECONDS;
    constexpr uint32 REWARD_WINDOW_MS = 7 * IN_MILLISECONDS;
    constexpr uint32 REWARD_TAKEN_MS = 17 * IN_MILLISECONDS;      // the client shows a Great Vault banner first and Prey Defeated until 15 s after the turn-in

    constexpr uint32 WORLD_QUEST_LOOK_MS = MINUTE * IN_MILLISECONDS;
    constexpr uint32 WORLD_QUEST_ENTER_MS = 30 * IN_MILLISECONDS;   // in or beside its area, the quest has started by then
    constexpr uint32 WORLD_QUEST_MIN_LIMIT_MS = 4 * MINUTE * IN_MILLISECONDS;
    constexpr float WORLD_QUEST_REACH_YD = 120.0f;      // the quest's creatures are looked for this far from the bot
    constexpr float WORLD_QUEST_OBJECT_YD = 40.0f;      // a hunt's object this near is used before the next creature
    constexpr float WORLD_QUEST_KILL_S = 7.0f;          // one of them, the way to it included
    constexpr float PACE_PROGRESS = 50.0f;              // a usual hunt fills half of its crystal ...
    constexpr float PACE_S = 100.0f;                    // ... in this time

    constexpr std::array<char const*, 9> OBJECT_NAMES =
    {
        "coalescing_anguish", "coalesced_anguish", "trap", "remnant", "ambusher", "ambush_trail", "wounded_prey", "crystal", "target"
    };

    char const* ObjectName(HuntObject const& object) { return OBJECT_NAMES[size_t(object.Type)]; }

    // Whether the server's placement test finds room for a trap around a place at least passes times
    bool HasRoom(Player const* bot, Position const& place, HuntTarget const& target, uint32 passes)
    {
        HuntValues const& values = sPreyHuntMgr->GetValues(target);
        for (uint32 i = 0; i < ROOM_TRIES && passes; ++i)
        {
            Position trap;
            if (PreyHuntMgr::TryPlace(bot, place, values, trap) == PlaceRefusal::None)
                --passes;
        }
        return !passes;
    }

    bool IsInHarmfulLiquid(Player* bot, Position const& place)
    {
        BotHazard::LiquidContact const contact = BotHazard::GetLiquidContact(bot, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ());
        return contact.Contact && contact.Harmful;
    }

    // Where a bot stands to click an object: beside a trap, at any other object's own place, and out of a liquid that hurts.
    // Beside it, the first side from the bot's own on, that the bot can walk to and sees the object from.
    Optional<Position> FindStand(Player* bot, HuntObject const& object, WorldObject const* source)
    {
        bool const dry = !IsInHarmfulLiquid(bot, object.Pos);
        if (dry && object.Type != ObjectType::Trap)
            return object.Pos;

        Map* map = bot->GetMap();
        for (uint32 i = 0; i < STAND_SIDES; ++i)
        {
            // 0, +1, -1, +2, -2 ... sides away from the bot's
            float const side = (i % 2 ? 1.0f : -1.0f) * float((i + 1) / 2);
            float const angle = object.Pos.GetAbsoluteAngle(bot) + side * 2.0f * float(M_PI) / STAND_SIDES;
            float const x = object.Pos.GetPositionX() + TRAP_STAND_YD * std::cos(angle);
            float const y = object.Pos.GetPositionY() + TRAP_STAND_YD * std::sin(angle);
            float const z = map->GetHeight(bot->GetPhaseShift(), x, y, object.Pos.GetPositionZ() + STAND_MAX_STEP_YD, true, 2.0f * STAND_MAX_STEP_YD);
            Position const stand(x, y, z);
            if (z <= INVALID_HEIGHT || IsInHarmfulLiquid(bot, stand) || !source->IsWithinLOS(x, y, z + bot->GetCollisionHeight() - source->GetCollisionHeight()))
                continue;
            PathGenerator path(bot);
            if (path.CalculatePath(x, y, z) && path.GetPathType() == PATHFIND_NORMAL)
                return stand;
        }
        return dry ? object.Pos : Optional<Position>();
    }

    bool Before(uint32 now, uint32 untilMs) { return untilMs && int32(untilMs - now) > 0; }

    // The Hunt Table's spawn. The spawn store does not change after the world is loaded.
    Optional<WorldLocation> HuntTableLocation()
    {
        static Optional<WorldLocation> const location = []() -> Optional<WorldLocation>
        {
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                if (data.id == NPC_HUNT_TABLE)
                    return WorldLocation(data.mapId, data.spawnPoint);
            return {};
        }();
        return location;
    }

    bool IsInSanctum(Player const* bot)
    {
        Optional<WorldLocation> const table = HuntTableLocation();
        return table && bot->IsInWorld() && !bot->IsBeingTeleported() && bot->GetMapId() == table->GetMapId()
            && bot->GetExactDist2d(*table) <= SANCTUM_RADIUS_YD && std::fabs(bot->GetPositionZ() - table->GetPositionZ()) <= SANCTUM_HEIGHT_YD;
    }

    // The crystal point's height comes from the client's map pin; the bot walks on the ground there.
    WorldLocation GroundOf(Player* bot, WorldLocation const& point)
    {
        WorldLocation ground = point;
        if (bot->GetMapId() == point.GetMapId())
            if (float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), point.GetPositionX(), point.GetPositionY(), point.GetPositionZ() + 5.0f, true, 30.0f); z > INVALID_HEIGHT)
                ground.m_positionZ = z;
        return ground;
    }

    HuntObject const* FindObject(std::vector<HuntObject> const& objects, ObjectType type)
    {
        auto itr = std::ranges::find(objects, type, &HuntObject::Type);
        return itr != objects.end() ? &*itr : nullptr;
    }

    // The kills a quest still needs: of its progress bar's creatures at their mean weight, or of its counted ones. 0 for a quest
    // that kills alone do not complete.
    float KillsLeft(Player const* bot, Quest const* quest)
    {
        bool const inLog = bot->FindQuestSlot(quest->GetQuestId()) < MAX_QUEST_LOG_SIZE;
        float barLeft = 100.0f, weights = 0.0f, countLeft = 0.0f;
        uint32 creatures = 0;
        bool hasBar = false, hasOther = false;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                hasBar = true;
                continue;
            }

            float const done = inLog && objective.StorageIndex >= 0 ? float(bot->GetQuestObjectiveData(objective)) : 0.0f;
            if (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR)
            {
                barLeft -= done * objective.ProgressBarWeight;
                if (objective.Type == QUEST_OBJECTIVE_MONSTER)
                {
                    weights += objective.ProgressBarWeight;
                    ++creatures;
                }
            }
            else if (objective.Type == QUEST_OBJECTIVE_MONSTER)
                countLeft += std::max(0.0f, float(objective.Amount) - done);
            else if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
                hasOther = true;
        }

        if (hasBar && weights > 0.0f)
            countLeft += std::max(0.0f, barLeft) / (weights / creatures);
        else if (hasBar)
            return 0.0f;
        return hasOther ? 0.0f : std::max(countLeft, 1.0f);
    }

    std::vector<uint32> OpenQuestCreatures(Player const* bot, uint32 questId)
    {
        std::vector<uint32> entries;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && !bot->IsQuestObjectiveComplete(questId, objective.ID))
                    entries.push_back(uint32(objective.ObjectID));
        return entries;
    }

    // An ambush's trail and its wounded prey expire
    bool IsUrgent(HuntObject const& object) { return object.Type == ObjectType::WoundedPrey || object.Type == ObjectType::AmbushTrail; }

    // A form that cannot use objects is left on the second try, as the client's cancelled cast makes a player do.
    void LeaveForm(Player* bot)
    {
        if (bot->GetClass() == CLASS_DRUID || bot->GetClass() == CLASS_SHAMAN)
            bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    }
}

BotPreyMgr::PhaseInfo const& BotPreyMgr::GetPhaseInfo(Phase phase)
{
    static constexpr std::array<PhaseInfo, size_t(Phase::Max)> Phases =
    { {
        { "none", 0 },
        { "to_table", 15 * MINUTE * IN_MILLISECONDS },
        { "table", 30 * IN_MILLISECONDS },
        { "no_offer", 0 },
        { "to_zone", 20 * MINUTE * IN_MILLISECONDS },
        { "hunting", 30 * MINUTE * IN_MILLISECONDS },
        { "to_crystal", 5 * MINUTE * IN_MILLISECONDS },
        { "rest", 2 * MINUTE * IN_MILLISECONDS },
        { "challenge", 45 * IN_MILLISECONDS },
        { "fight", 6 * MINUTE * IN_MILLISECONDS },
        { "to_portal", 2 * MINUTE * IN_MILLISECONDS },
        { "to_sanctum", 20 * MINUTE * IN_MILLISECONDS },
        { "turn_in", 30 * IN_MILLISECONDS }
    } };
    return Phases[size_t(phase)];
}

BotPreyMgr* BotPreyMgr::instance()
{
    static BotPreyMgr instance;
    return &instance;
}

void BotPreyMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_entriesMutex);
    _entries.erase(guid);
}

std::size_t BotPreyMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::lock_guard<std::mutex> lock(_entriesMutex);
    return _entries.count(guid);
}

void BotPreyMgr::NoteBotKilled(Player const* bot, Unit const* killer)
{
    if (!bot)
        return;

    std::lock_guard<std::mutex> lock(_entriesMutex);
    auto itr = _entries.find(bot->GetGUID());
    if (itr == _entries.end())
        return;

    itr->second.Deaths.push_back({ .KillerEntry = killer ? killer->GetEntry() : 0, .KillerName = killer ? killer->GetName() : std::string("environment") });
}

bool BotPreyMgr::UpdateBot(Player* bot, uint32* nextActionMs, uint32 wantedCredit)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return true;

    // The lock covers the map access only: the body casts, loots and walks. Only the bot's own map thread changes its State.
    ObjectGuid const guid = bot->GetGUID();
    Entry entry;
    {
        std::lock_guard<std::mutex> lock(_entriesMutex);
        Entry& stored = _entries[guid];
        entry.BotState = stored.BotState;
        entry.Deaths = std::move(stored.Deaths);
        stored.Deaths.clear();
    }

    entry.BotState.WantedCredit = wantedCredit;
    UpdateState(bot, entry.BotState, entry.Deaths, nextActionMs);
    bool const nothingToTake = wantedCredit && entry.BotState.Current == Phase::NoOffer;

    std::lock_guard<std::mutex> lock(_entriesMutex);
    if (auto itr = _entries.find(guid); itr != _entries.end())
        itr->second.BotState = std::move(entry.BotState);
    return !nothingToTake;
}

void BotPreyMgr::UpdateState(Player* bot, State& state, std::vector<Death> const& deaths, uint32* nextActionMs)
{
    uint32 const now = getMSTime() | 1;
    uint32 const elapsed = state.LastTickMs ? std::min<uint32>(now - state.LastTickMs, 2 * IN_MILLISECONDS) : 0;
    state.LastTickMs = now;

    Optional<HuntStatus> const status = sPreyHuntMgr->GetHuntStatus(bot);
    for (Death const& death : deaths)
    {
        ++state.HuntDeaths;
        BotEvent("Prey", "hunt", "death").Bot(bot).UInt("quest", state.HuntQuest).Str("phase", GetPhaseInfo(state.Current).Name)
            .Str("doing", state.Doing).UInt("killer_entry", death.KillerEntry).Str("killer", death.KillerName)
            .UInt("progress", status ? status->Progress : 0).UInt("deaths", state.HuntDeaths).Emit();
        // the portal waits for the bot's return to life, and so does the bot for the portal
        if (state.Current == Phase::ToPortal)
            state.PhaseStartMs = now;
    }

    SelectPhase(bot, state, status, elapsed, now);

    std::vector<HuntObject> const objects = sPreyHuntMgr->GetHuntObjects(bot);
    // Before the time limit and the bot's own layers: they hold the tick for as long as the fight lasts.
    if (status && status->Stage == Stage::Revealed)
        CheckCrystalPhase(bot, state, *status, FindObject(objects, ObjectType::Target) != nullptr, now);

    // The rest after the fight, which can take longer than the portal stands, comes later.
    if (UpdateReturn(bot, state, now))
        return;

    if (uint32 const limit = GetPhaseInfo(state.Current).LimitMs; limit && now - state.PhaseStartMs >= limit && !bot->IsInFlight())
    {
        HandleTimeout(bot, state, now);
        return;
    }

    if (status && state.WorldQuest && bot->IsAlive() && !bot->IsInCombat())
        UpdateWorldQuest(bot, state, now);

    BotQuestMgr::GoalWork work;
    work.Key = state.HuntKey;
    HuntObject const* object = nullptr;
    Creature const* questCreature = nullptr;
    if (status)
    {
        work.Entries = { NPC_COALESCED_ANGUISH, status->Target->AmbusherEntry, status->Target->TargetEntry };
        if (state.Current == Phase::Hunting)
        {
            object = SelectObject(bot, state, *status->Target, objects);
            questCreature = SelectWorldQuestCreature(bot, state, object);
            if (questCreature)
            {
                object = nullptr;
                std::vector<uint32> const creatures = OpenQuestCreatures(bot, state.WorldQuest);
                work.Entries.insert(work.Entries.end(), creatures.begin(), creatures.end());
                work.Hunt = questCreature->GetPosition();
            }
            else if (object && !ReturnsToWorldQuest(bot, state, *object))
                work.Point = object->Pos;
            else if (state.WorldQuest && state.Ground)
            {
                object = nullptr;
                work.Point = *state.Ground;
            }
            else
            {
                work.Grind = state.Spot;
                work.GrindRadius = std::max(SPOT_MIN_RADIUS_YD, HUNTING_GROUND_YD - state.Spot.GetExactDist2d(GroundPoint(state, *status->Target)));
            }
        }
        else if (state.Current == Phase::Rest || state.Current == Phase::Challenge || state.Current == Phase::Fight)
            work.Point = GroundOf(bot, status->Target->Crystal);
        // the target is gone and the fight lost when its hunter walks away
        work.StandsGround = state.Current == Phase::Fight;
    }

    // Fights, rests, loot, casts under way: the bot's own layers go first.
    if (sBotQuestMgr->UpdateGoalLayers(bot, work, nextActionMs))
        return;

    if (Before(now, state.WaitUntilMs))
        return;

    // SelectPhase leaves only the table's phases without a hunt
    if (!status)
    {
        if (state.Current == Phase::Table)
            DoTable(bot, state, now);
        else if (state.Current == Phase::NoOffer)
            Enter(bot, state, Phase::ToTable, "look_again", now);
        else
            DoToTable(bot, state, now);
        return;
    }

    switch (state.Current)
    {
        case Phase::ToZone:
            DoToZone(bot, state, *status, now);
            break;
        case Phase::Hunting:
            DoHunting(bot, state, *status, object, questCreature, elapsed, now);
            break;
        case Phase::ToCrystal:
        case Phase::Rest:
        case Phase::Challenge:
        case Phase::Fight:
            DoCrystal(bot, state, *status, objects, now);
            break;
        case Phase::ToSanctum:
            if (Optional<WorldLocation> const table = HuntTableLocation())
                Travel(bot, state, *table, TABLE_REACH_YD - 2.0f, now);
            else
                EnterTurnIn(bot, state, "no_table_spawn", now);
            break;
        default:
            break;
    }
}

// The hunt's own stage decides which phases can be: this keeps the bot's phase inside them, after a login, an accept, a
// reveal, a kill, and when the hunt ended outside this controller.
void BotPreyMgr::SelectPhase(Player* bot, State& state, Optional<HuntStatus> const& status, uint32 elapsed, uint32 now)
{
    if (!status)
    {
        if (state.HuntQuest)
            EndHunt(bot, state, "gone", now);
        if (state.Current != Phase::ToTable && state.Current != Phase::Table && state.Current != Phase::NoOffer)
            Enter(bot, state, Phase::ToTable, "no_hunt", now);
        return;
    }

    if (state.HuntQuest != status->Target->QuestId)
    {
        if (state.HuntQuest)
            EndHunt(bot, state, "replaced", now);
        StartHunt(bot, state, *status, now);
    }

    if (state.Current == Phase::Hunting && !state.WorldQuest)
    {
        state.PaceMs += elapsed;
        state.PaceProgress += status->Progress > state.Progress ? status->Progress - state.Progress : 0;
    }
    if (state.WorldQuest && status->Stage != Stage::Hunting)
        EndWorldQuest(bot, state, "hunt_full", now);

    if (status->Progress != state.Progress)
    {
        state.Progress = status->Progress;
        state.ProgressMs = now;
    }

    switch (status->Stage)
    {
        case Stage::Hunting:
            if (!state.WorldQuest && !Before(now, state.WorldQuestLookMs) && bot->IsAlive() && !bot->IsInCombat() && !BotTravelMgr::InAir(bot))
            {
                state.WorldQuestLookMs = (now + WORLD_QUEST_LOOK_MS) | 1;
                ChooseWorldQuest(bot, state, *status, now);
                if (state.WorldQuest && (state.Current == Phase::ToZone || state.Current == Phase::Hunting))
                    Enter(bot, state, Phase::ToZone, "world_quest", now);
            }

            if (state.Current != Phase::ToZone && state.Current != Phase::Hunting)
            {
                bool const atGround = sPreyHuntMgr->IsInHuntZone(bot) && !BotTravelMgr::InAir(bot) && !state.WorldQuest
                    && bot->GetExactDist2d(GroundPoint(state, *status->Target)) <= HUNTING_GROUND_YD;
                Enter(bot, state, atGround ? Phase::Hunting : Phase::ToZone, "stage_hunting", now);
            }
            else if (state.Current == Phase::Hunting && !bot->IsInCombat()
                && (!sPreyHuntMgr->IsInHuntZone(bot) || bot->GetExactDist2d(GroundPoint(state, *status->Target)) > HUNTING_GROUND_YD))
                Enter(bot, state, Phase::ToZone, "left_the_ground", now);
            break;
        case Stage::Revealed:
            if (state.Current != Phase::ToCrystal && state.Current != Phase::Rest && state.Current != Phase::Challenge && state.Current != Phase::Fight)
                Enter(bot, state, Phase::ToCrystal, "stage_revealed", now);
            break;
        case Stage::Slain:
            if (state.Current != Phase::ToPortal && state.Current != Phase::ToSanctum && state.Current != Phase::TurnIn)
            {
                state.SlainMs = now;
                state.UsedPortal = false;
                Enter(bot, state, Phase::ToPortal, "stage_slain", now);
            }
            break;
        default:
            break;
    }
}

void BotPreyMgr::Enter(Player* bot, State& state, Phase phase, char const* why, uint32 now)
{
    if (state.Current != Phase::None)
    {
        uint32 const ms = now - state.PhaseStartMs;
        if (state.HuntQuest)
            state.HuntPhaseMs[size_t(state.Current)] += ms;
        BotEvent("Prey", "phase", "end").Bot(bot).Str("phase", GetPhaseInfo(state.Current).Name).UInt("ms", ms)
            .Str("next", GetPhaseInfo(phase).Name).Str("why", why).UInt("quest", state.HuntQuest).UInt("hunt", state.HuntKey).Emit();
    }

    // the trip belongs to the phase that started it
    sBotQuestMgr->StopGoalTravel(bot, why);
    state.Current = phase;
    state.PhaseStartMs = now;
    state.WaitUntilMs = 0;
    state.Doing.clear();
    state.Object.Clear();
    state.ObjectStand.reset();
    if (phase == Phase::Hunting)
    {
        state.Spot = bot->GetPosition();
        state.HasSpot = true;
        state.SpotEnemy.Clear();
        state.SpotLookMs = 0;
        state.ProgressMs = now;
        state.RoomSearches = ROOM_SEARCHES;
        state.RoomSpot.reset();
    }
}

void BotPreyMgr::StartHunt(Player* bot, State& state, HuntStatus const& status, uint32 now)
{
    state.HuntQuest = status.Target->QuestId;
    ++state.HuntKey;
    state.HuntStartMs = now;
    // a hunt this controller did not take itself: a login in the middle of one, or a goal set later
    state.HuntResumed = state.Current != Phase::Table;
    state.HuntPhaseMs.fill(0);
    state.HuntDeaths = 0;
    state.HuntTimeouts = 0;
    state.FightsLost = 0;
    state.TravelFailures = 0;
    state.Progress = status.Progress;
    state.ProgressMs = now;
    state.SkippedObjects.clear();
    state.Ground.reset();
    state.WorldQuest = 0;
    state.WorldQuestsDone = 0;
    state.WorldQuestLookMs = 0;
    state.SkippedWorldQuests.clear();
    BotEvent("Prey", "hunt", "start").Bot(bot).UInt("quest", state.HuntQuest).UInt("hunt", state.HuntKey).Bool("resumed", state.HuntResumed)
        .UInt("zone", status.Target->Zone).UInt("stage", uint32(status.Stage)).UInt("progress", status.Progress).Emit();
}

void BotPreyMgr::EndHunt(Player* bot, State& state, char const* result, uint32 now)
{
    std::array<uint32, size_t(Phase::Max)> phaseMs = state.HuntPhaseMs;
    phaseMs[size_t(state.Current)] += now - state.PhaseStartMs;

    BotEvent ev("Prey", "hunt", "end");
    ev.Bot(bot).Str("result", result).UInt("quest", state.HuntQuest).UInt("hunt", state.HuntKey).Bool("resumed", state.HuntResumed)
        .UInt("ms", now - state.HuntStartMs).UInt("deaths", state.HuntDeaths).UInt("timeouts", state.HuntTimeouts)
        .UInt("fights_lost", state.FightsLost).UInt("progress", state.Progress).UInt("world_quests", state.WorldQuestsDone);
    for (Phase phase : { Phase::ToZone, Phase::Hunting, Phase::ToCrystal, Phase::Rest, Phase::Challenge, Phase::Fight, Phase::ToPortal, Phase::ToSanctum, Phase::TurnIn })
        ev.UInt(Trinity::StringFormat("{}_ms", GetPhaseInfo(phase).Name).c_str(), phaseMs[size_t(phase)]);
    ev.Emit();
    state.WorldQuest = 0;
    state.HuntQuest = 0;
}

void BotPreyMgr::DropHunt(Player* bot, State& state, char const* why, uint32 now)
{
    uint32 const questId = state.HuntQuest;
    state.RefusedUntilMs[questId] = now + REFUSED_QUEST_MS;
    BotEvent("Prey", "hunt", "dropped").Bot(bot).UInt("quest", questId).Str("why", why).Str("doing", state.Doing)
        .UInt("fights_lost", state.FightsLost).UInt("timeouts", state.HuntTimeouts).UInt("travel_failures", state.TravelFailures).Emit();
    if (!sBotQuestMgr->GoalDropQuest(bot, questId, why))
    {
        state.WaitUntilMs = now + MINUTE * IN_MILLISECONDS;
        state.PhaseStartMs = now;
        return;
    }
    EndHunt(bot, state, "dropped", now);
    Enter(bot, state, Phase::ToTable, why, now);
}

void BotPreyMgr::HandleTimeout(Player* bot, State& state, uint32 now)
{
    Phase const phase = state.Current;
    BotEvent("Prey", "phase", "timeout").Bot(bot).Str("phase", GetPhaseInfo(phase).Name).UInt("ms", now - state.PhaseStartMs)
        .Str("doing", state.Doing).UInt("quest", state.HuntQuest).UInt("progress", state.Progress).Bool("in_combat", bot->IsInCombat())
        .UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();

    switch (phase)
    {
        case Phase::ToTable:
        case Phase::Table:
            Enter(bot, state, Phase::NoOffer, "timeout", now);
            state.WaitUntilMs = now + TRAVEL_RETRY_MS;
            return;
        case Phase::Rest:
            // hurt or not, the crystal is used: a lost fight is counted
            Enter(bot, state, Phase::Challenge, "timeout", now);
            return;
        case Phase::Fight:
            if (++state.FightsLost >= MAX_FIGHTS_LOST)
            {
                DropHunt(bot, state, "fights_lost", now);
                return;
            }
            state.PhaseStartMs = now;
            return;
        case Phase::ToPortal:
            state.TravelFailures = 0;
            Enter(bot, state, Phase::ToSanctum, "timeout", now);
            return;
        case Phase::ToSanctum:
            // the reward is earned: the quest log takes the quest anywhere
            EnterTurnIn(bot, state, "timeout", now);
            return;
        default:
            break;
    }

    if (++state.HuntTimeouts >= MAX_HUNT_TIMEOUTS)
    {
        DropHunt(bot, state, "timeouts", now);
        return;
    }

    // the same phase again, planned afresh
    state.SkippedObjects.clear();
    Enter(bot, state, phase == Phase::Challenge ? Phase::ToCrystal : phase, "timeout", now);
}

bool BotPreyMgr::Travel(Player* bot, State& state, WorldLocation const& dest, float arrivalYd, uint32 now)
{
    std::string failure;
    switch (sBotQuestMgr->GoalTravel(bot, dest, arrivalYd, failure))
    {
        case BotQuestMgr::CrossMapTravel::Arrived:
            return true;
        case BotQuestMgr::CrossMapTravel::Travelling:
            state.Doing = Trinity::StringFormat("travelling, {:.0f} yd left", bot->GetMapId() == dest.GetMapId() ? bot->GetExactDist(dest) : -1.0f);
            return false;
        default:
            break;
    }

    ++state.TravelFailures;
    state.Doing = failure;
    BotEvent("Prey", "travel", "failed").Bot(bot).Str("phase", GetPhaseInfo(state.Current).Name).Str("why", failure)
        .UInt("failures", state.TravelFailures).UInt("retry_s", TRAVEL_RETRY_MS / IN_MILLISECONDS).Emit();
    if (state.Current == Phase::ToSanctum && state.TravelFailures >= MAX_TRAVEL_FAILURES)
        EnterTurnIn(bot, state, "travel_failed", now);
    else if (state.HuntQuest && state.TravelFailures >= MAX_TRAVEL_FAILURES)
        DropHunt(bot, state, "travel_failed", now);
    else
        state.WaitUntilMs = now + TRAVEL_RETRY_MS;
    return false;
}

void BotPreyMgr::DoToTable(Player* bot, State& state, uint32 now)
{
    Creature const* table = bot->FindNearestCreature(NPC_HUNT_TABLE, TABLE_REACH_YD);
    if (table && !BotTravelMgr::InAir(bot) && bot->IsWithinLOSInMap(table))
    {
        Enter(bot, state, Phase::Table, "arrived", now);
        return;
    }

    Optional<WorldLocation> const location = HuntTableLocation();
    if (!location)
    {
        BotEvent("Prey", "table", "no_spawn").Bot(bot).UInt("entry", NPC_HUNT_TABLE).Emit();
        Enter(bot, state, Phase::NoOffer, "no_table_spawn", now);
        state.WaitUntilMs = now + NO_OFFER_WAIT_MS;
        return;
    }
    Travel(bot, state, *location, TABLE_REACH_YD - 2.0f, now);
}

void BotPreyMgr::DoTable(Player* bot, State& state, uint32 now)
{
    Creature* table = bot->FindNearestCreature(NPC_HUNT_TABLE, TABLE_KEEP_YD);
    if (!table)
    {
        Enter(bot, state, Phase::ToTable, "no_table_near", now);
        return;
    }

    BotTravelMgr::Dismount(bot);
    bot->StopMoving();
    if (!sPreyHuntMgr->IsAtHuntTable(bot))
    {
        state.Doing = "opening the table";
        table->AI()->OnGossipHello(bot);
        // read before it is chosen from, and the quest rolls in on the next tick
        state.WaitUntilMs = now + 2 * IN_MILLISECONDS;
        return;
    }

    HuntTarget const* best = nullptr;
    double bestSeconds = std::numeric_limits<double>::max();
    std::string passed;
    for (HuntTarget const* offer : sPreyHuntMgr->GetOffers())
    {
        char const* why = nullptr;
        Quest const* quest = sObjectMgr->GetQuestTemplate(offer->QuestId);
        if (auto itr = state.RefusedUntilMs.find(offer->QuestId); itr != state.RefusedUntilMs.end() && Before(now, itr->second))
            why = "failed_before";
        else if (state.WantedCredit && !PreyHuntMgr::GivesKillCredit(*offer, state.WantedCredit))
            why = "not_wanted";
        else if (!quest || !bot->SatisfyQuestWeek(quest, false))
            why = "done_this_week";
        else if (!bot->CanTakeQuest(quest, false))
            why = "cannot_take";
        else if (!PreyHuntMgr::IsShownOnMap(bot, offer->QuestId))
            why = "not_on_map";
        else if (!sPreyRewardMgr->CanStartHunt(bot))
            why = "week_limit";
        else if (!sPreyHuntMgr->CanAcceptHunt(bot, offer->QuestId))
            why = "not_allowed";
        else
        {
            BotRouterResult const route = sBotQuestMgr->GoalRoute(bot, offer->Crystal);
            if (!route.Found)
                why = "no_route";
            // the lowest difficulty first, then the nearest
            else if (!best || std::pair(offer->Difficulty, double(route.TotalS)) < std::pair(best->Difficulty, bestSeconds))
            {
                best = offer;
                bestSeconds = route.TotalS;
            }
        }
        if (why)
            passed += Trinity::StringFormat("{}{}:{}", passed.empty() ? "" : ",", offer->QuestId, why);
    }

    if (!best)
    {
        BotEvent("Prey", "table", "no_offer").Bot(bot).Str("passed", passed).UInt("retry_s", NO_OFFER_WAIT_MS / IN_MILLISECONDS).Emit();
        Enter(bot, state, Phase::NoOffer, "no_offer", now);
        state.WaitUntilMs = now + NO_OFFER_WAIT_MS;
        return;
    }

    bool const accepted = sPreyHuntMgr->AcceptHunt(bot, best->QuestId);
    BotEvent("Prey", "table", accepted ? "accepted" : "refused").Bot(bot).UInt("quest", best->QuestId).UInt("zone", best->Zone)
        .Real("est_s", bestSeconds).Str("passed", passed).Emit();
    if (accepted)
        return;     // the next tick finds the hunt

    state.RefusedUntilMs[best->QuestId] = now + NO_OFFER_WAIT_MS;
    state.Doing = "the accept was refused";
    state.WaitUntilMs = now + 2 * IN_MILLISECONDS;
}

void BotPreyMgr::DoToZone(Player* bot, State& state, HuntStatus const& status, uint32 now)
{
    if (!Travel(bot, state, GroundOf(bot, GroundPoint(state, *status.Target)), ZONE_ARRIVAL_YD, now))
        return;

    BotTravelMgr::Dismount(bot);
    state.TravelFailures = 0;
    Enter(bot, state, Phase::Hunting, "arrived", now);
}

WorldLocation const& BotPreyMgr::GroundPoint(State const& state, HuntTarget const& target)
{
    return state.Ground ? *state.Ground : target.Crystal;
}

void BotPreyMgr::ChooseWorldQuest(Player* bot, State& state, HuntStatus const& status, uint32 now) const
{
    uint32 const left = status.MaxProgress - status.Progress;
    uint32 const gives = std::min(sPreyHuntMgr->GetValues(*status.Target).Progress[size_t(Activity::WorldQuest)], left);
    if (!gives || !status.Zone)
        return;

    // what the hunt's objects give the bot: its own hunts of this session, and a usual one
    float const pace = (PACE_PROGRESS + state.PaceProgress) / (PACE_S + state.PaceMs / float(IN_MILLISECONDS));
    float const savedS = gives / pace;
    float bestS = 0.0f;
    WorldQuestMgr::QuestArea const* best = nullptr;
    for (WorldQuestMgr::QuestArea const& area : sWorldQuestMgr->GetAreas())
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(area.QuestId);
        if (!quest || state.SkippedWorldQuests.contains(area.QuestId) || !PreyHuntMgr::IsInZone(*status.Zone, area.Center))
            continue;

        QuestStatus const questStatus = bot->GetQuestStatus(area.QuestId);
        bool const inLog = questStatus == QUEST_STATUS_INCOMPLETE || questStatus == QUEST_STATUS_COMPLETE;
        if (!inLog && (questStatus != QUEST_STATUS_NONE || !bot->CanTakeQuest(quest, false) || !bot->CanAddQuest(quest, false)))
            continue;

        float const kills = KillsLeft(bot, quest);
        BotRouterResult const toArea = sBotQuestMgr->GoalRoute(bot, area.Center);
        BotRouterResult const toCrystal = sBotQuestMgr->GoalRoute(bot, status.Target->Crystal);
        if (!kills || !toArea.Found || !toCrystal.Found)
            continue;

        float const questS = kills * WORLD_QUEST_KILL_S;
        float const detourS = std::max(0.0f, float(toArea.TotalS - toCrystal.TotalS) + BotQuestMgr::GoalDirectSeconds(bot, area.Center, status.Target->Crystal));
        float const costS = detourS + questS;       // the bot leaves the hunt's farther objects for the quest
        bool const worth = savedS > costS;
        BotEvent("Prey", "world_quest", "considered").Bot(bot).UInt("quest", area.QuestId).Bool("worth", worth)
            .UInt("gives", gives).Real("saved_s", savedS).Real("cost_s", costS).Real("detour_s", detourS).Real("quest_s", questS)
            .Real("pace_per_min", pace * 60.0f).UInt("progress", status.Progress).Emit();
        if (worth && savedS - costS > bestS)
        {
            best = &area;
            bestS = savedS - costS;
        }
    }

    if (!best)
        return;

    state.WorldQuest = best->QuestId;
    state.WorldQuestMs = now;
    state.WorldQuestStarted = false;
    state.WorldQuestAwayMs = 0;
    state.WorldQuestLimitMs = std::max(WORLD_QUEST_MIN_LIMIT_MS, uint32(3000.0f * WORLD_QUEST_KILL_S * KillsLeft(bot, sObjectMgr->GetQuestTemplate(best->QuestId))));
    state.WorldQuestProgress = status.Progress;
    state.Ground = best->Center;
}

void BotPreyMgr::UpdateWorldQuest(Player* bot, State& state, uint32 now)
{
    switch (bot->GetQuestStatus(state.WorldQuest))
    {
        case QUEST_STATUS_COMPLETE:
            if (Before(now, state.WaitUntilMs))
                return;
            if (!sBotQuestMgr->GoalTurnIn(bot, state.WorldQuest))
            {
                EndWorldQuest(bot, state, "reward_refused", now);
                return;
            }
            [[fallthrough]];
        case QUEST_STATUS_REWARDED:
            EndWorldQuest(bot, state, "done", now);
            return;
        case QUEST_STATUS_INCOMPLETE:
            state.WorldQuestAwayMs = 0;
            if (!state.WorldQuestStarted)
            {
                state.WorldQuestStarted = true;
                state.WorldQuestMs = now;
                state.WorldQuestProgress = state.Progress;
                BotEvent("Prey", "world_quest", "start").Bot(bot).UInt("quest", state.WorldQuest).UInt("hunt", state.HuntKey)
                    .UInt("progress", state.Progress).Emit();
            }
            if (state.Current == Phase::Hunting && now - state.WorldQuestMs >= state.WorldQuestLimitMs)
                EndWorldQuest(bot, state, "timeout", now);
            return;
        default:
            if (state.Current != Phase::Hunting)
                return;
            if (!state.WorldQuestAwayMs)
                state.WorldQuestAwayMs = now;
            else if (now - state.WorldQuestAwayMs >= WORLD_QUEST_ENTER_MS)
                EndWorldQuest(bot, state, "not_given", now);
            return;
    }
}

void BotPreyMgr::EndWorldQuest(Player* bot, State& state, char const* result, uint32 now)
{
    Optional<HuntStatus> const status = sPreyHuntMgr->GetHuntStatus(bot);
    BotEvent("Prey", "world_quest", "end").Bot(bot).Str("result", result).UInt("quest", state.WorldQuest).UInt("hunt", state.HuntKey)
        .Bool("started", state.WorldQuestStarted).UInt("ms", now - state.WorldQuestMs).UInt("progress_from", state.WorldQuestProgress)
        .UInt("progress", status ? status->Progress : state.Progress).Emit();
    if (std::string_view(result) == "done")
        ++state.WorldQuestsDone;
    state.SkippedWorldQuests.insert(state.WorldQuest);
    state.WorldQuest = 0;
    state.ProgressMs = now;
}

// Outside the area the quest is not in the log: the bot goes back for it before it uses another object.
bool BotPreyMgr::ReturnsToWorldQuest(Player const* bot, State const& state, HuntObject const& object)
{
    return state.WorldQuest && bot->GetQuestStatus(state.WorldQuest) == QUEST_STATUS_NONE && !IsUrgent(object);
}

Creature* BotPreyMgr::SelectWorldQuestCreature(Player* bot, State const& state, HuntObject const* object) const
{
    Quest const* quest = state.WorldQuest && bot->GetQuestStatus(state.WorldQuest) == QUEST_STATUS_INCOMPLETE ? sObjectMgr->GetQuestTemplate(state.WorldQuest) : nullptr;
    if (!quest)
        return nullptr;

    if (object && (IsUrgent(*object) || bot->GetExactDist(object->Pos) <= WORLD_QUEST_OBJECT_YD))
        return nullptr;

    Creature* nearest = nullptr;
    for (uint32 entry : OpenQuestCreatures(bot, state.WorldQuest))
        if (Creature* creature = bot->FindNearestCreature(entry, WORLD_QUEST_REACH_YD))
            if (!nearest || bot->GetExactDist(creature) < bot->GetExactDist(nearest))
                nearest = creature;
    return nearest;
}

// The object the bot goes to next: those that expire first, then the nearest. The one it is on its way to is kept. One that lies
// off the hunting ground is left alone unless the bot is near it.
HuntObject const* BotPreyMgr::SelectObject(Player* bot, State& state, HuntTarget const& target, std::vector<HuntObject> const& objects) const
{
    auto rank = [&](HuntObject const& object)
    {
        int32 const urgency = object.Type == ObjectType::WoundedPrey ? 0 : object.Type == ObjectType::AmbushTrail ? 1 : object.Guid == state.Object ? 2 : 3;
        return std::pair(urgency, bot->GetExactDist(object.Pos));
    };

    HuntObject const* best = nullptr;
    for (HuntObject const& object : objects)
    {
        // hostile ones are the target layer's
        if (object.Type == ObjectType::CoalescedAnguish || object.Type == ObjectType::Ambusher || object.Type == ObjectType::Target
            || state.SkippedObjects.contains(object.Guid))
            continue;
        if (GroundPoint(state, target).GetExactDist2d(object.Pos) > HUNTING_GROUND_YD && bot->GetExactDist2d(object.Pos) > OBJECT_NEAR_YD)
            continue;
        if (!best || rank(object) < rank(*best))
            best = &object;
    }

    if (best && best->Guid != state.Object)
    {
        state.Object = best->Guid;
        state.ObjectStand.reset();
        state.ObjectMs = 0;
        state.ObjectUses = 0;
        state.ObjectUseMs = 0;
    }
    return best;
}

bool BotPreyMgr::ReachAndUse(Player* bot, State& state, HuntObject const& object, uint32 now)
{
    if (object.Type == ObjectType::AmbushTrail)
    {
        state.Doing = "walking into the ambush trail";
        sBotQuestMgr->GoalWalk(bot, object.Pos, TRAIL_ARRIVAL_YD);
        return false;
    }

    Creature* creature = object.Type != ObjectType::Remnant ? ObjectAccessor::GetCreature(*bot, object.Guid) : nullptr;
    GameObject* go = object.Type == ObjectType::Remnant ? ObjectAccessor::GetGameObject(*bot, object.Guid) : nullptr;
    if (!creature && !go)
        return false;

    bool const inReach = go ? go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 0.5f)
        : creature->IsWithinDistInMap(bot, creature->GetCombatReach() + CLICK_REACH_YD);
    // An object at the bot's feet can lie just under the ground's surface, where the line of sight ends.
    bool const atFeet = bot->GetExactDist(object.Pos) <= AT_FEET_YD;
    if (!inReach || IsInHarmfulLiquid(bot, bot->GetPosition()) || (!atFeet && !bot->IsWithinLOSInMap(go ? static_cast<WorldObject*>(go) : creature)))
    {
        state.Doing = Trinity::StringFormat("walking to {}, {:.0f} yd left", ObjectName(object), bot->GetExactDist(object.Pos));
        if (!state.ObjectStand)
            state.ObjectStand = FindStand(bot, object, go ? static_cast<WorldObject*>(go) : creature);
        if (!state.ObjectStand)
            SkipObject(bot, state, object, "no_stand");
        else if (sBotQuestMgr->GoalWalk(bot, *state.ObjectStand, 0.5f))
        {
            // in the stand and still without a use: the object's own place is the last one to try
            if (IsInHarmfulLiquid(bot, object.Pos))
                SkipObject(bot, state, object, "in_liquid");
            else
                state.ObjectStand = object.Pos;
        }
        return false;
    }

    if (state.ObjectUseMs && now - state.ObjectUseMs < OBJECT_USE_RETRY_MS)
        return false;

    state.Doing = Trinity::StringFormat("using {}", ObjectName(object));
    state.ObjectUseMs = now;
    if (++state.ObjectUses > 1)
        LeaveForm(bot);
    BotTravelMgr::Dismount(bot);
    bot->SetStandState(UNIT_STAND_STATE_STAND);
    bot->StopMoving();
    bot->SetFacingToObject(go ? static_cast<WorldObject*>(go) : creature);
    BotEvent("Prey", "object", "use").Bot(bot).Str("object", ObjectName(object)).UInt("try", state.ObjectUses)
        .Real("dist_yd", bot->GetExactDist(object.Pos)).Bool("in_combat", bot->IsInCombat()).Emit();
    if (go)
        go->Use(bot);
    else
        creature->HandleSpellClick(bot);
    return true;
}

void BotPreyMgr::DoHunting(Player* bot, State& state, HuntStatus const& status, HuntObject const* object, Creature const* questCreature,
    uint32 elapsed, uint32 now)
{
    if (questCreature)
    {
        state.Doing = Trinity::StringFormat("walking to {} of world quest {}", questCreature->GetName(), state.WorldQuest);
        state.ProgressMs = now;
        sBotQuestMgr->GoalWalk(bot, questCreature->GetPosition(), CLICK_REACH_YD);
        return;
    }

    if (object)
    {
        state.ObjectMs += elapsed;
        if (state.ObjectMs >= OBJECT_LIMIT_MS || state.ObjectUses >= MAX_OBJECT_USES)
        {
            SkipObject(bot, state, *object, state.ObjectUses >= MAX_OBJECT_USES ? "uses" : "time");
            return;
        }
        // the next fights are looked for from here
        if (GroundPoint(state, *status.Target).GetExactDist2d(bot) <= HUNTING_GROUND_YD)
            state.Spot = bot->GetPosition();
        state.HasSpot = false;
        state.SpotEnemy.Clear();
        ReachAndUse(bot, state, *object, now);
        return;
    }

    // A crystal point in a narrow hollow has no room for traps: the hunt is played on the nearest ground that has.
    if (state.RoomSearches && !state.WorldQuest && !bot->IsInCombat())
    {
        if (state.RoomSearches == ROOM_SEARCHES && HasRoom(bot, bot->GetPosition(), *status.Target, 1))
            state.RoomSearches = 0;
        else if (PickSpot(bot, state, *status.Target))
        {
            state.RoomSearches = 0;
            state.RoomSpot = state.Spot;
            state.ProgressMs = now;
            BotEvent("Prey", "spot", "no_room").Bot(bot).Real("dist_yd", bot->GetExactDist(state.Spot)).Real("x", state.Spot.GetPositionX())
                .Real("y", state.Spot.GetPositionY()).Real("z", state.Spot.GetPositionZ()).Emit();
        }
        else if (!--state.RoomSearches)
            BotEvent("Prey", "spot", "none").Bot(bot).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
    }

    if (!state.WorldQuest && now - state.ProgressMs >= SPOT_IDLE_MS && PickSpot(bot, state, *status.Target))
    {
        BotEvent("Prey", "spot", "moved").Bot(bot).UInt("idle_ms", now - state.ProgressMs).UInt("progress", state.Progress)
            .Real("x", state.Spot.GetPositionX()).Real("y", state.Spot.GetPositionY()).Real("z", state.Spot.GetPositionZ()).Emit();
        state.ProgressMs = now;
    }

    // the centre of the area, where the quest starts and its creatures come back
    if (state.WorldQuest && state.Ground)
    {
        state.Doing = Trinity::StringFormat("at the area of world quest {}", state.WorldQuest);
        sBotQuestMgr->GoalWalk(bot, *state.Ground, SPOT_ARRIVAL_YD);
        return;
    }

    if (!bot->IsInCombat())
        PickEnemySpot(bot, state, *status.Target, now);
    state.Doing = state.SpotEnemy.IsEmpty() ? "waiting for an object or an enemy" : "walking to the nearest enemies";
    if (state.HasSpot && sBotQuestMgr->GoalWalk(bot, state.Spot, SPOT_ARRIVAL_YD))
        state.HasSpot = false;      // reached: the bot stays where its next fights lead it
}

// The target layer found no enemy around the spot: the spot moves to the nearest one on the hunting ground, and is kept until the
// bot is there or that enemy is gone. With no enemy left it moves back from the ground's edge.
void BotPreyMgr::PickEnemySpot(Player* bot, State& state, HuntTarget const& target, uint32 now) const
{
    if (!state.SpotEnemy.IsEmpty())
    {
        Creature const* enemy = ObjectAccessor::GetCreature(*bot, state.SpotEnemy);
        if (state.HasSpot && enemy && enemy->IsAlive())
            return;
        state.SpotEnemy.Clear();
        state.HasSpot = false;
    }

    if (state.HasSpot || Before(now, state.SpotLookMs))
        return;

    state.SpotLookMs = (now + SPOT_LOOK_MS) | 1;
    Creature const* enemy = sBotQuestMgr->GoalGrindEnemy(bot, GroundPoint(state, target), HUNTING_GROUND_YD);
    if (!enemy)
    {
        // Only traps are left to wait for, and they come around the bot: from the ground's edge it goes back to where all of them
        // lie on the ground.
        Position const home = state.RoomSpot ? *state.RoomSpot : GroundOf(bot, GroundPoint(state, target)).GetPosition();
        if (bot->GetExactDist2d(home) <= HUNTING_GROUND_YD - sPreyHuntMgr->GetValues(target).ObjectMaxDistance)
            return;
        state.Spot = home;
        state.HasSpot = true;
        BotEvent("Prey", "spot", "back").Bot(bot).Real("dist_yd", bot->GetExactDist(home)).Real("x", home.GetPositionX())
            .Real("y", home.GetPositionY()).Real("z", home.GetPositionZ()).Emit();
        return;
    }

    state.Spot = enemy->GetPosition();
    state.HasSpot = true;
    state.SpotEnemy = enemy->GetGUID();
    BotEvent("Prey", "spot", "enemies").Bot(bot).UInt("entry", enemy->GetEntry()).Str("name", enemy->GetName())
        .Real("dist_yd", bot->GetExactDist(enemy)).Real("ground_yd", GroundPoint(state, target).GetExactDist2d(enemy))
        .Real("x", state.Spot.GetPositionX()).Real("y", state.Spot.GetPositionY()).Real("z", state.Spot.GetPositionZ()).Emit();
}

void BotPreyMgr::SkipObject(Player* bot, State& state, HuntObject const& object, char const* why) const
{
    BotEvent("Prey", "object", "skipped").Bot(bot).Str("object", ObjectName(object)).Str("why", why).UInt("ms", state.ObjectMs)
        .UInt("uses", state.ObjectUses).Str("doing", state.Doing).Real("dist_yd", bot->GetExactDist(object.Pos))
        .Real("x", object.Pos.GetPositionX()).Real("y", object.Pos.GetPositionY()).Real("z", object.Pos.GetPositionZ()).Emit();
    state.SkippedObjects.insert(object.Guid);
    state.Object.Clear();
}

// Another spot on ground the bot can walk to with room for traps, still around the crystal point: the nearest of those looked at.
bool BotPreyMgr::PickSpot(Player* bot, State& state, HuntTarget const& target) const
{
    std::multimap<float, Position> candidates;
    for (uint32 i = 0; i < SPOT_CANDIDATES; ++i)
    {
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        float const distance = frand(SPOT_MIN_YD, SPOT_MAX_YD);
        float const x = bot->GetPositionX() + distance * std::cos(angle);
        float const y = bot->GetPositionY() + distance * std::sin(angle);
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 50.0f, true, 120.0f);
        if (z > INVALID_HEIGHT && GroundPoint(state, target).GetExactDist2d(x, y) <= SPOT_CRYSTAL_YD)
            candidates.emplace(distance, Position(x, y, z));
    }

    for (auto const& [distance, place] : candidates)
    {
        PathGenerator path(bot);
        if (!path.CalculatePath(place.GetPositionX(), place.GetPositionY(), place.GetPositionZ()) || path.GetPathType() != PATHFIND_NORMAL
            || path.GetPathLength() > 2.0f * SPOT_MAX_YD || !HasRoom(bot, place, target, ROOM_ENOUGH))
            continue;

        state.Spot = place;
        state.HasSpot = true;
        return true;
    }
    return false;
}

void BotPreyMgr::CheckCrystalPhase(Player* bot, State& state, HuntStatus const& status, bool targetUp, uint32 now)
{
    if (targetUp)
    {
        if (state.Current == Phase::Fight)
            return;
        BotEvent("Prey", "fight", "start").Bot(bot).UInt("quest", state.HuntQuest).UInt("entry", status.Target->TargetEntry)
            .UInt("fight", state.FightsLost + 1).Real("hp", bot->GetHealthPct()).Emit();
        Enter(bot, state, Phase::Fight, "target_up", now);
        return;
    }

    if ((state.Current == Phase::Rest || state.Current == Phase::Challenge) && !bot->IsInCombat()
        && (bot->GetMapId() != status.Target->Crystal.GetMapId() || bot->GetExactDist2d(status.Target->Crystal) > CRYSTAL_KEEP_YD))
        Enter(bot, state, Phase::ToCrystal, "left_the_crystal", now);
}

void BotPreyMgr::DoCrystal(Player* bot, State& state, HuntStatus const& status, std::vector<HuntObject> const& objects, uint32 now)
{
    HuntObject const* target = FindObject(objects, ObjectType::Target);
    HuntObject const* crystal = FindObject(objects, ObjectType::Crystal);
    switch (state.Current)
    {
        case Phase::Fight:
        {
            if (target)
            {
                // the layers fight it; they yield while it is out of their sight
                state.Doing = "walking to the target";
                sBotQuestMgr->GoalWalk(bot, target->Pos, 5.0f);
                return;
            }

            ++state.FightsLost;
            BotEvent("Prey", "fight", "lost").Bot(bot).UInt("quest", state.HuntQuest).UInt("lost", state.FightsLost)
                .UInt("ms", now - state.PhaseStartMs).UInt("deaths", state.HuntDeaths).Emit();
            if (state.FightsLost >= MAX_FIGHTS_LOST)
                DropHunt(bot, state, "fights_lost", now);
            else
                Enter(bot, state, Phase::ToCrystal, "fight_lost", now);
            return;
        }
        case Phase::ToCrystal:
            if (!Travel(bot, state, GroundOf(bot, status.Target->Crystal), CRYSTAL_ARRIVAL_YD, now))
                return;
            BotTravelMgr::Dismount(bot);
            state.TravelFailures = 0;
            Enter(bot, state, Phase::Rest, "arrived", now);
            return;
        case Phase::Rest:
            state.Doing = Trinity::StringFormat("resting, health {:.0f}%", bot->GetHealthPct());
            if (!sBotQuestMgr->GoalRest(bot, uint8(FULL_HEALTH_PCT)))
                Enter(bot, state, Phase::Challenge, "rested", now);
            return;
        case Phase::Challenge:
            if (!crystal)
            {
                state.Doing = "no crystal stands here";
                return;
            }
            if (state.Object != crystal->Guid)
            {
                state.Object = crystal->Guid;
                state.ObjectUses = 0;
                state.ObjectUseMs = 0;
            }
            // the target comes 3 s after the use
            if (state.ObjectUseMs && now - state.ObjectUseMs < 2 * OBJECT_USE_RETRY_MS)
                return;
            ReachAndUse(bot, state, *crystal, now);
            return;
        default:
            return;
    }
}

bool BotPreyMgr::UpdateReturn(Player* bot, State& state, uint32 now)
{
    if (state.Current != Phase::ToPortal && state.Current != Phase::ToSanctum && state.Current != Phase::TurnIn)
        return false;

    if (state.Current != Phase::TurnIn && IsInSanctum(bot))
    {
        BotEvent("Prey", "sanctum", "arrived").Bot(bot).UInt("quest", state.HuntQuest).Bool("portal", state.UsedPortal).UInt("since_kill_ms", now - state.SlainMs)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("o", bot->GetOrientation()).Emit();
        EnterTurnIn(bot, state, "arrived", now);
        if (sBotMgr->IsSelfBot(bot->GetGUID()))
            state.WaitUntilMs = now + CLIENT_ARRIVAL_MS;
    }

    if (!bot->IsAlive() || bot->IsInCombat() || bot->IsBeingTeleported())
        return false;

    if (state.Current == Phase::ToPortal)
        return DoToPortal(bot, state, now);
    return state.Current == Phase::TurnIn && DoTurnIn(bot, state, now);
}

bool BotPreyMgr::DoToPortal(Player* bot, State& state, uint32 now)
{
    GameObject* portal = sPreyHuntMgr->GetPortal(bot);
    if (!portal)
    {
        state.Doing = "waiting for the portal";
        if (now - state.PhaseStartMs < PORTAL_WAIT_MS)
            return false;       // the bot's own layers loot meanwhile
        BotEvent("Prey", "portal", "none").Bot(bot).UInt("quest", state.HuntQuest).Emit();
        state.TravelFailures = 0;
        Enter(bot, state, Phase::ToSanctum, "no_portal", now);
        return true;
    }

    if (state.Object != portal->GetGUID())
    {
        state.Object = portal->GetGUID();
        state.ObjectUses = 0;
        state.ObjectUseMs = 0;
        BotEvent("Prey", "portal", "seen").Bot(bot).UInt("quest", state.HuntQuest).UInt("since_kill_ms", now - state.SlainMs).Real("dist_yd", bot->GetExactDist(portal))
            .Real("x", portal->GetPositionX()).Real("y", portal->GetPositionY()).Real("z", portal->GetPositionZ()).Emit();
        if (sBotMgr->IsSelfBot(bot->GetGUID()))
            state.WaitUntilMs = now + CLIENT_PORTAL_MS;
    }

    if (state.ObjectUses >= MAX_OBJECT_USES)
    {
        state.TravelFailures = 0;
        Enter(bot, state, Phase::ToSanctum, "portal_does_nothing", now);
        return true;
    }

    // the click is a cast
    if (Before(now, state.WaitUntilMs) || bot->IsNonMeleeSpellCast(false) || (state.ObjectUseMs && now - state.ObjectUseMs < OBJECT_USE_RETRY_MS))
        return true;

    if (!bot->GetGameObjectIfCanInteractWith(portal->GetGUID()))
    {
        state.Doing = "walking to the portal";
        sBotQuestMgr->GoalWalk(bot, portal->GetPosition(), 1.0f);
        return true;
    }

    if (++state.ObjectUses > 1)
        LeaveForm(bot);
    state.ObjectUseMs = now;
    state.UsedPortal = true;
    BotTravelMgr::Dismount(bot);
    bot->SetStandState(UNIT_STAND_STATE_STAND);
    bot->StopMoving();
    bot->SetFacingToObject(portal);
    std::string outcome;
    sBotLootMgr->OpenGameObject(bot, portal, outcome);
    state.Doing = "using the portal: " + outcome;
    BotEvent("Prey", "portal", "click").Bot(bot).UInt("quest", state.HuntQuest).UInt("try", state.ObjectUses).UInt("since_kill_ms", now - state.SlainMs).Str("outcome", outcome).Emit();
    return true;
}

void BotPreyMgr::EnterTurnIn(Player* bot, State& state, char const* why, uint32 now)
{
    Enter(bot, state, Phase::TurnIn, why, now);
    state.RewardShown = false;
}

bool BotPreyMgr::DoTurnIn(Player* bot, State& state, uint32 now)
{
    bool const hasClient = sBotMgr->IsSelfBot(bot->GetGUID());
    if (Before(now, state.WaitUntilMs))
        return hasClient;       // nothing walks away from the open reward window

    if (hasClient && !state.RewardShown && bot->GetSession()->IsLoadingScreenShown() && now - state.PhaseStartMs < CLIENT_LOADING_MAX_MS)
    {
        state.WaitUntilMs = now + CLIENT_ARRIVAL_MS;
        return true;
    }

    state.Doing = "completing the quest";
    if (hasClient && !state.RewardShown && sPreyHuntMgr->OfferReward(bot))
    {
        state.RewardShown = true;
        state.WaitUntilMs = now + REWARD_WINDOW_MS;
        BotEvent("Prey", "reward", "shown").Bot(bot).UInt("quest", state.HuntQuest).UInt("since_kill_ms", now - state.SlainMs).Emit();
        return true;
    }

    if (!sPreyHuntMgr->CompleteHunt(bot))
    {
        state.WaitUntilMs = now + 5 * IN_MILLISECONDS;
        return false;
    }

    BotEvent("Prey", "reward", "taken").Bot(bot).UInt("quest", state.HuntQuest).UInt("since_kill_ms", now - state.SlainMs).Bool("sanctum", IsInSanctum(bot)).Emit();
    // the turn-in opened the prompt when the bot has a Nebulous Voidcore; a client's player answers it there
    if (!hasClient && sPreyRewardMgr->RollBonus(bot))
        BotEvent("Prey", "reward", "bonus_roll").Bot(bot).UInt("quest", state.HuntQuest).Emit();
    EndHunt(bot, state, "done", now);
    Enter(bot, state, Phase::ToTable, "turned_in", now);
    if (hasClient)
        state.WaitUntilMs = now + REWARD_TAKEN_MS;      // the table's map would cover the reward's lines
    return true;
}
