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
// BotQuestMgr: DoScriptedEvent - waiting for a scripted event, its actors, its progress and its end.

#include "BotQuestMgr.h"
#include "BotConfig.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotStageMgr.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include <map>
#include <mutex>
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Opcodes.h"
#include "PetPackets.h"
#include "CharmInfo.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "TemporarySummon.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <limits>
#include <mutex>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace
{
    /// A scripted event sent twice without its end signal (DoScriptedEvent).
    char const* const STOP_SCRIPTED_EVENT_TIMEOUT = "scripted_event_timeout";
    char const* EventTriggerName(BotGuideEventTrigger t)
    {
        switch (t)
        {
            case BotGuideEventTrigger::Use:         return "use";
            case BotGuideEventTrigger::AreaTrigger: return "areatrigger";
            case BotGuideEventTrigger::Talk:        return "talk";
            case BotGuideEventTrigger::Click:       return "click";
            case BotGuideEventTrigger::AtSpawn:     return "at_spawn";
            default:                                return "none";
        }
    }

    char const* EventEndName(BotGuideEventEnd e)
    {
        switch (e)
        {
            case BotGuideEventEnd::VehicleExit:       return "vehicle_exit";
            case BotGuideEventEnd::TargetsAttackable: return "targets_attackable";
            case BotGuideEventEnd::Credit:            return "credit";
            default:                                  return "none";
        }
    }

    /// How far around the bot the step's actors are looked for (the Westfall Thugs stand ~5 yd
    /// from the areatrigger's centre; a scene's actors are inside its phase around the point).
    constexpr float SCRIPTED_EVENT_ACTOR_RANGE = 40.0f;
    // How often one step's event is started again after it ended without this bot's credit
    // (another player was its invoker); each start then has its own two sends.
    constexpr uint8 SCRIPTED_EVENT_MAX_REARMS = 3;
    /// The margin after a known hold before the hold is over without its signal: a fifth of the hold, at
    /// least 10 s (the server's event timers run on its own update, the bot's tick on another).
    /// Longest a bot waits inside a trigger for the script's reset (an actor alive again) before it gives up.
    constexpr uint32 SCRIPTED_EVENT_RESET_WAIT_MS = 120 * IN_MILLISECONDS;
    uint32 ScriptedEventMarginMs(uint32 holdMs) { return std::max<uint32>(10 * IN_MILLISECONDS, holdMs / 5); }
    /// How long a bot standing at a spawned areatrigger's centre waits for its inside set to take it
    /// (the trigger's own update adds it) before the event is the step's own path's.
    constexpr uint32 SCRIPTED_EVENT_INSIDE_WAIT_MS = 10 * IN_MILLISECONDS;

    /// An event started by a place (a client areatrigger or a spawned one): one entry runs it once, so a
    /// later step of the same quest naming the same trigger is the same event.
    bool IsLocationEventTrigger(BotGuideEventTrigger t)
    {
        return t == BotGuideEventTrigger::AreaTrigger || t == BotGuideEventTrigger::AtSpawn;
    }

    /// Remember that this bot held through (or got credit from) a location-triggered event.
    template <typename StateT>
    void NoteLocationEventDone(StateT& state, BotGuideStep const& step)
    {
        if (!IsLocationEventTrigger(step.EventTrigger))
            return;
        state.EventDoneQuest = step.QuestId;
        state.EventDoneTrigger = uint8(step.EventTrigger);
        state.EventDoneTriggerId = step.EventTriggerId;
    }

    /// The creature entries a scripted event's kill row stands for - every id its target line names
    /// (BotGuideStep::NpcEntries) plus every creature whose entry or KillCredit1/2 is the row's MONSTER objective
    /// (GetKillCreditCreatures). A prison click starts the event on whichever prisoner the script binds (12848's
    /// prison 191577 holds 29567 while the Horde line names only 29565), and that prisoner credits the objective.
    void AddScriptedEventActorEntries(BotGuideStep const& row, std::vector<uint32>& out)
    {
        auto add = [&out](uint32 entry)
        {
            if (entry && std::find(out.begin(), out.end(), entry) == out.end())
                out.push_back(entry);
        };
        for (uint32 entry : row.NpcEntries())
            add(entry);
        if (!row.QuestId || row.ObjectiveIndex < 0)
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        if (!quest)
            return;
        QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex);
        if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0)
            return;
        for (uint32 entry : GetKillCreditCreatures(uint32(objective->ObjectID)))
            add(entry);
    }
}

void BotQuestMgr::ScriptedEventActors(Player* bot, State const& state, BotGuideStep const& step, bool& attackable, Player*& otherOwner, uint32* alive) const
{
    attackable = false;
    otherOwner = nullptr;
    if (alive)
        *alive = 0;
    // The step's kill targets: this row's, or its step's kill rows' (a talk row's npc is the speaker).
    // Each kill row's every id and the creatures crediting its MONSTER objective.
    std::vector<uint32> entries;
    if (state.Route)
        for (BotGuideStep const& row : state.Route->Steps)
            if (row.Order == step.Order && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
                AddScriptedEventActorEntries(row, entries);
    if (entries.empty() && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob))
        AddScriptedEventActorEntries(step, entries);
    std::list<Creature*> actors;
    for (uint32 entry : entries)
        bot->GetCreatureListWithEntryInGrid(actors, entry, SCRIPTED_EVENT_ACTOR_RANGE);
    uint32 living = 0;
    for (Creature* c : actors)
    {
        if (!c->IsAlive())
            continue;
        ++living;
        Unit* victim = c->GetVictim();
        if (victim == bot || (bot->IsValidAttackTarget(c) && !c->IsImmuneToPC()))
            attackable = true;
        if (victim && victim != bot && victim->GetTypeId() == TYPEID_PLAYER)
            otherOwner = victim->ToPlayer();
    }
    if (alive)
        *alive = living;

    // The event's talk phase. An areatrigger event's actors stand there immune whether or not
    // it runs (Westfall's trigger NPC summons its Thugs on spawn and on every reset, before any invoker), so
    // a living actor says nothing; another player with the quest incomplete standing inside the trigger
    // is the one the trigger fired for - the script takes the first player in and ignores the rest.
    if (!otherOwner && living && !attackable && step.EventTrigger == BotGuideEventTrigger::AreaTrigger)
        if (AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(step.EventTriggerId))
        {
            std::list<Player*> players;
            bot->GetPlayerListInGrid(players, SCRIPTED_EVENT_ACTOR_RANGE);
            for (Player* player : players)
                if (player != bot && player->IsAlive() && player->IsInAreaTrigger(at)
                    && player->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
                {
                    otherOwner = player;
                    break;
                }
        }
}

std::vector<uint32> BotQuestMgr::ScriptedEventActorEntries(Player* bot, State const& state, BotGuideStep const* step) const
{
    // The act phase of this step's event only - its actors are then fought even in another
    // player's fight (the script credits every tapper); every other creature keeps Fightable's rule.
    std::vector<uint32> entries;
    if (!bot || !step || !step->HasScriptedEvent() || state.EventStep != step->Order
        || state.EventQuest != step->QuestId || state.EventPhase != 2 || !state.Route)
        return entries;
    for (BotGuideStep const& row : state.Route->Steps)
        if (row.Order == step->Order && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
            AddScriptedEventActorEntries(row, entries);
    if (entries.empty() && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob))
        AddScriptedEventActorEntries(*step, entries);
    return entries;
}

void BotQuestMgr::NoteScriptedEventEnd(Player* bot, State& state)
{
    // Every tick, before the fight/retreat and the satisfied-step skip can take it: the hold's end
    // signal is observed when it happens, not only when the step's own action runs (DoScriptedEvent).
    if (state.EventPhase != 1 || !state.Route || state.Step >= state.Route->Steps.size())
        return;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    if (!step.HasScriptedEvent() || step.Order != state.EventStep || step.QuestId != state.EventQuest)
        return;

    if (bot->GetVehicle())
        state.EventSeated = true;
    char const* ended = nullptr;
    switch (step.EventEnd)
    {
        case BotGuideEventEnd::VehicleExit:
            if (state.EventSeated && !bot->GetVehicle())
                ended = "vehicle_exit";
            break;
        case BotGuideEventEnd::TargetsAttackable:
        {
            bool attackable = false;
            Player* other = nullptr;
            ScriptedEventActors(bot, state, step, attackable, other);
            if (attackable)
                ended = "targets_attackable";
            break;
        }
        default:
            break;
    }
    if (!ended && IsScriptedEventCredited(bot, step))
        ended = "credit";
    if (!ended && IsScriptedEventProgressed(bot, state, step))
        ended = "progress";
    if (!ended)
        return;
    GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "event_ended").Str("how", ended)
        .UInt("ms", getMSTimeDiff(state.EventStartMs, getMSTime())).Emit();
    NoteLocationEventDone(state, step);
    state.EventPhase = 2;
}

bool BotQuestMgr::IsScriptedEventCredited(Player* bot, BotGuideStep const& step) const
{
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return true;
    if (step.Bound && IsBoundStepDone(bot, step))
        return true;
    // The row's own objective (Zygor's 1-based `|q q/n`): a quest whose other objectives are still open
    // (46727: 337817 credits at the end of the conversation while 337818 waits for the click) has this row's event over.
    if (step.ObjectiveIndex >= 1)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                return IsGuideQuestObjectiveDone(bot, step.QuestId, *objective);
    return false;
}

int64 BotQuestMgr::ScriptedEventProgress(Player* bot, BotGuideStep const& step) const
{
    if (step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return -1;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        return -1;
    if (objective->StorageIndex < 0)
        return bot->IsQuestObjectiveComplete(step.QuestId, objective->ID) ? 1 : 0;
    return bot->GetQuestObjectiveData(*objective);
}

bool BotQuestMgr::IsScriptedEventProgressed(Player* bot, State const& state, BotGuideStep const& step) const
{
    if (state.EventProgressAtStart < 0)
        return false;
    return ScriptedEventProgress(bot, step) > state.EventProgressAtStart;
}

int32 BotQuestMgr::WalkIntoSpawnedAreaTrigger(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string const& trigger)
{
    // The spawn (`world.areatrigger`) says where and on which map; the AreaTrigger object exists only while its
    // grid is loaded, so a bot still far away walks to the spawn's place until the object is there.
    ObjectGuid::LowType const spawnId = step.EventTriggerId;
    AreaTriggerSpawn const* spawn = sAreaTriggerDataStore->GetAreaTriggerSpawn(spawnId);
    if (!spawn || spawn->mapId != bot->GetMapId())
        return -1;
    AreaTrigger* at = bot->GetMap()->GetAreaTriggerBySpawnId(spawnId);
    // Inside: the set the trigger's own update keeps (AreaTrigger::HandleUnitEnterExit), the one its script's
    // OnUnitEnter fired from.
    if (at && at->GetInsideUnits().count(bot->GetGUID()))
        return 1;

    float const cx = at ? at->GetPositionX() : spawn->spawnPoint.GetPositionX();
    float const cy = at ? at->GetPositionY() : spawn->spawnPoint.GetPositionY();
    float const cz = at ? at->GetPositionZ() : spawn->spawnPoint.GetPositionZ();

    // The step's point is resolved on the floor the guide means (the war room, z 147); it is the walk target while
    // it lies within the trigger's reach, else the trigger's centre. Resolved once per step.
    if (state.SceneWalkStep != state.Step)
    {
        state.SceneWalkStep = state.Step;
        state.EventAtCentre = false;
        state.EventInsideWaitMs = 0;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.SceneX, state.SceneY, state.SceneZ))
            state.EventAtCentre = true;
    }
    float const reach = at ? at->GetMaxSearchRadius() : SCRIPTED_EVENT_ACTOR_RANGE;
    if (!state.EventAtCentre && std::sqrt((state.SceneX - cx) * (state.SceneX - cx) + (state.SceneY - cy) * (state.SceneY - cy) + (state.SceneZ - cz) * (state.SceneZ - cz)) > reach)
        state.EventAtCentre = true;
    // At the step point and still outside: the centre instead.
    if (!state.EventAtCentre && at && bot->GetDistance(state.SceneX, state.SceneY, state.SceneZ) <= BOT_ARRIVE_RANGE)
    {
        state.EventAtCentre = true;
        BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": at the step point but outside the areatrigger; walking to its centre");
    }
    float const x = state.EventAtCentre ? cx : state.SceneX;
    float const y = state.EventAtCentre ? cy : state.SceneY;
    float const z = state.EventAtCentre ? cz : state.SceneZ;

    if (!state.EventWalkLogged)
    {
        state.EventWalkLogged = true;
        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "walking_to_scene").UInt("quest", questId)
            .Str("trigger", trigger).Real("yd", bot->GetDistance(x, y, z)).UInt("areatrigger", spawnId)
            .UInt("loaded", at ? 1 : 0).Real("x", x).Real("y", y).Real("z", z).Emit();
    }

    // At the centre and still outside (another phase, a condition the trigger checks): wait for the trigger's
    // update a little, then the step's own path runs.
    if (state.EventAtCentre && at && bot->GetDistance(cx, cy, cz) <= BOT_ARRIVE_RANGE)
    {
        uint32 const now = getMSTime();
        if (!state.EventInsideWaitMs)
            state.EventInsideWaitMs = now;
        else if (getMSTimeDiff(state.EventInsideWaitMs, now) >= SCRIPTED_EVENT_INSIDE_WAIT_MS)
        {
            BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": at the areatrigger's centre for "
                + std::to_string(SCRIPTED_EVENT_INSIDE_WAIT_MS) + " ms and not inside it (phase or condition)");
            return -2;
        }
        if (bot->isMoving())
            bot->StopMoving();
        return 0;
    }
    WalkToTarget(bot, state, x, y, z);
    return 0;
}

bool BotQuestMgr::DoScriptedEvent(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const questId = step.QuestId;
    if (!questId || !step.HasScriptedEvent())
        return false;

    // One event per guide step (its step_order), shared by the rows of a bound group: the talk row that starts
    // it and the kill row that acts on it are the same event.
    if (state.EventStep != step.Order || state.EventQuest != questId)
    {
        state.EventStep = step.Order;
        state.EventQuest = questId;
        state.EventPhase = 0;
        state.EventStartMs = 0;
        state.EventProgressAtStart = -1;
        state.EventSends = 0;
        state.EventRearms = 0;
        state.EventResetWaitMs = 0;
        state.EventSeated = false;
        state.EventWalkLogged = false;
        state.EventAtCentre = false;
        state.EventInsideWaitMs = 0;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
        // The same place's event already ran for this quest (an earlier step held through it or got its
        // credit; 46727's two objectives share at_spawn:55): no second hold - this step acts at once.
        if (IsLocationEventTrigger(step.EventTrigger) && state.EventDoneQuest == questId
            && state.EventDoneTrigger == uint8(step.EventTrigger) && state.EventDoneTriggerId == step.EventTriggerId)
        {
            state.EventPhase = 2;
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "already_ran").UInt("quest", questId)
                .Str("trigger", std::string(EventTriggerName(step.EventTrigger)) + ":" + std::to_string(step.EventTriggerId)).Emit();
        }
    }

    uint32 const now = getMSTime();
    // The step is credited (or the quest left the log): the event is over, whatever the phase.
    if (IsScriptedEventCredited(bot, step))
    {
        if (state.EventPhase == 1)
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "credited")
                .UInt("ms", getMSTimeDiff(state.EventStartMs, now)).Emit();
            NoteLocationEventDone(state, step);
            state.EventPhase = 2;
        }
        return false;
    }
    std::string const trigger = std::string(EventTriggerName(step.EventTrigger)) + ":" + std::to_string(step.EventTriggerId);

    if (state.EventPhase == 2)
    {
        // The act phase, also of an event another player invoked (joined in its talk phase or its fight):
        // the bot waits beside the actors while they are immune, then fights them even in the invoker's fight
        // (ScriptedEventActorEntries -> the target layer's EventActors), so it is on their tap lists. The
        // script credits its invoker and every player on those tap lists or in the invoker's group within
        // range (zone_westfall.cpp ThugCredit), so this covers only a bot that got no credit (e.g. one out
        // of range). Once its
        // actors are back and immune again (the script reset, so it takes a new invoker) and
        // this bot is still uncredited and out of the fight, the event is this bot's to start. While
        // they are dead the script has not reset yet (Westfall: 60 s after the 4th death) and a
        // trigger sent then is ignored - the step's own wait for a respawn runs instead.
        if (step.EventEnd == BotGuideEventEnd::TargetsAttackable && !bot->IsInCombat()
            && state.EventRearms < SCRIPTED_EVENT_MAX_REARMS)
        {
            bool attackable = false;
            Player* other = nullptr;
            uint32 alive = 0;
            ScriptedEventActors(bot, state, step, attackable, other, &alive);
            if (alive && !attackable && !other)
            {
                ++state.EventRearms;
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "rearm").UInt("quest", questId)
                    .Str("trigger", trigger).UInt("rearm", state.EventRearms).UInt("of", SCRIPTED_EVENT_MAX_REARMS).Emit();
                state.EventPhase = 0;
                state.EventSends = 0;
                state.EventResetWaitMs = 0;
                state.EventWalkLogged = false;
                return true;
            }
        }
        return false;                               // the step's own action runs (the act phase)
    }

    // The step's named actors near the bot: attackable by it, or fighting it / another player.
    auto actorState = [&](bool& attackable, Player*& otherOwner) { ScriptedEventActors(bot, state, step, attackable, otherOwner); };

    if (state.EventPhase == 0)
    {
        // Lock: the event already runs for someone else (its actors fight another player, or - still in its talk
        // phase - another uncredited player stands in its areatrigger): join and tag them instead of sending the
        // trigger again (a second invoker is ignored by the script anyway).
        if (step.EventEnd == BotGuideEventEnd::TargetsAttackable)
        {
            bool attackable = false;
            Player* other = nullptr;
            actorState(attackable, other);
            if (other || attackable)
            {
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "joining_fight").UInt("quest", questId)
                    .Str("trigger", trigger).Str("other", other ? other->GetName() : std::string()).Emit();
                state.EventPhase = 2;
                return false;
            }
        }

        bool started = false;
        switch (step.EventTrigger)
        {
            case BotGuideEventTrigger::Use:
            {
                // A scene item used mid-fight does not seat the bot (a 26228 use in combat: no vehicle, and the
                // hold is lost before the retry): the fight comes first, the use after it.
                if (bot->IsInCombat())
                    return true;
                int32 const used =WalkAndUseSceneItem(bot, state, step, questId, step.EventTriggerId);
                if (used < 0)
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": the item or the step point is missing");
                    state.EventPhase = 2;           // the step's own path reports what is missing
                    return false;
                }
                if (used == 0)
                    return true;
                started = true;
                break;
            }
            case BotGuideEventTrigger::AtSpawn:
            {
                int32 const inside = WalkIntoSpawnedAreaTrigger(bot, state, step, questId, trigger);
                if (inside == -1)
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
                    state.EventPhase = 2;
                    return false;
                }
                if (inside < 0)
                {
                    state.EventPhase = 2;           // the step's own path runs (WalkIntoSpawnedAreaTrigger said why)
                    return false;
                }
                if (inside == 0)
                    return true;
                if (HoldForLanding(bot, state))
                    return true;    // no dismount in the air: wait for the landing
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    BotTravelMgr::Dismount(bot);
                if (bot->isMoving())
                    bot->StopMoving();
                // Inside: the trigger's own update ran its script's OnUnitEnter on the entry; the event runs from there.
                started = true;
                break;
            }
            case BotGuideEventTrigger::AreaTrigger:
            {
                AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(step.EventTriggerId);
                if (!at || uint32(at->ContinentID) != bot->GetMapId())
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
                    state.EventPhase = 2;
                    return false;
                }
                if (!bot->IsInAreaTrigger(at))
                {
                    if (!state.EventWalkLogged)
                    {
                        state.EventWalkLogged = true;
                        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "walking_to_scene").UInt("quest", questId)
                            .Real("yd", bot->GetDistance(at->Pos.X, at->Pos.Y, at->Pos.Z)).UInt("areatrigger", step.EventTriggerId)
                            .Real("x", at->Pos.X).Real("y", at->Pos.Y).Real("z", at->Pos.Z).Emit();
                    }
                    WalkToTarget(bot, state, at->Pos.X, at->Pos.Y, at->Pos.Z);
                    return true;
                }
                if (HoldForLanding(bot, state))
                    return true;    // no dismount in the air: wait for the landing
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    BotTravelMgr::Dismount(bot);
                if (bot->isMoving())
                    bot->StopMoving();
                // Inside the trigger and none of the event's actors alive: another player's run of it is over and
                // the script has not reset yet (Westfall: 60 s after the 4th death, and until then it ignores a
                // new invoker). Stay inside and wait for them up to SCRIPTED_EVENT_RESET_WAIT_MS: the bot sends nothing,
                // the script's respawn starts the scene for a player already inside (actors the trigger itself
                // summons are never there before it).
                if (step.EventEnd == BotGuideEventEnd::TargetsAttackable && step.EventHoldMs)
                {
                    bool attackable = false;
                    Player* other = nullptr;
                    uint32 alive = 0;
                    ScriptedEventActors(bot, state, step, attackable, other, &alive);
                    uint32 const waitMs = SCRIPTED_EVENT_RESET_WAIT_MS;
                    if (!alive && (!state.EventResetWaitMs || getMSTimeDiff(state.EventResetWaitMs, now) < waitMs))
                    {
                        if (!state.EventResetWaitMs)
                        {
                            state.EventResetWaitMs = now;
                            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "holding").UInt("quest", questId)
                                .Str("trigger", trigger).Str("why", "no_actor_alive").UInt("wait_ms", waitMs).Emit();
                        }
                        RefreshStepBudget(state, now);
                        return true;
                    }
                }
                // Inside the trigger: the client stand-in (BotMgr::ReportAreaTriggers) sent the packet on entry,
                // as a client does; the event runs from there.
                started = true;
                break;
            }
            case BotGuideEventTrigger::Talk:
            case BotGuideEventTrigger::Click:
            {
                // The step's own talk / click path does the interaction: the hold starts once the bot is at the
                // target, and this tick still runs that path.
                // So that path has to be the one on the cursor. A start (a restart after a hold with no
                // end, a rearm) reached on another row of the bound group - the kill row the click's Advance moved
                // to - puts the cursor back on the group's talk / click row first; holding from the kill row
                // counted a send that never talked or clicked.
                BotGuideAction const sender = step.EventTrigger == BotGuideEventTrigger::Talk ? BotGuideAction::Talk : BotGuideAction::Click;
                if (step.Action != sender && step.Bound && state.Route)
                {
                    uint32 first = 0, end = 0;
                    BoundGroupRange(state, state.Step, first, end);
                    for (uint32 row = first; row < end; ++row)
                        if (state.Route->Steps[row].Action == sender && BoundRowApplies(bot, state.Route->Steps[row]))
                        {
                            uint32 const from = state.Step;
                            for (uint32 n = end - first; n && state.Step != row; --n)
                                NextBoundRow(bot, state);
                            if (state.Step == row)
                            {
                                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "to_sender").UInt("quest", questId)
                                    .Str("trigger", trigger).UInt("from_step", from).UInt("to_step", row).Emit();
                                return true;    // the next tick starts the event from the row that sends it
                            }
                            break;
                        }
                }
                // A click's trigger is the object the click row uses (DoClick's own pick: its entries or
                // same-named ones, a ready one before one an earlier click left used), not only the pinned entry.
                WorldObject* target = nullptr;
                if (step.EventTrigger == BotGuideEventTrigger::Talk)
                    target = bot->FindNearestCreature(step.EventTriggerId, INTERACTION_DISTANCE);
                else
                {
                    std::vector<uint32> entries = { step.EventTriggerId };
                    if (step.Action == BotGuideAction::Click)
                        for (uint32 entry : step.GameObjectEntries())
                            if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                                entries.push_back(entry);
                    // In the reach the click row acts from: the core's interaction box, and for a chest the
                    // loot path's own range (LootQuestGameObject walks closer first, which a hold would stop).
                    if (GameObject* go = PickClickObject(bot, entries); go && go->IsWithinDistInMap(bot)
                        && (go->GetGoType() != GAMEOBJECT_TYPE_CHEST || bot->GetDistance(go) <= BOT_INTERACT_RANGE))
                        target = go;
                }
                if (!target)
                    return false;
                state.EventPhase = 1;
                state.EventStartMs = now;
                state.EventProgressAtStart = ScriptedEventProgress(bot, step);
                ++state.EventSends;
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "started").UInt("quest", questId)
                    .Str("trigger", trigger).UInt("object", target->GetEntry()).UInt("object_guid", target->GetGUID().GetCounter())
                    .UInt("hold_ms", step.EventHoldMs).Str("hold_src", step.EventHoldSrc.empty() ? "none" : step.EventHoldSrc)
                    .Str("end", EventEndName(step.EventEnd)).Emit();
                return false;
            }
            default:
                return false;
        }

        if (started)
        {
            state.EventPhase = 1;
            state.EventStartMs = now;
            state.EventProgressAtStart = ScriptedEventProgress(bot, step);
            state.EventSeated = false;
            ++state.EventSends;
            RefreshStepBudget(state, now);
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "started").UInt("quest", questId)
                .Str("trigger", trigger).UInt("hold_ms", step.EventHoldMs).Str("hold_src", step.EventHoldSrc.empty() ? "none" : step.EventHoldSrc)
                .Str("end", EventEndName(step.EventEnd)).Emit();
        }
        return true;
    }

    // The hold: stay at the point, pull nothing, attack nothing the scene keeps immune.
    uint32 const elapsed = getMSTimeDiff(state.EventStartMs, now);
    if (bot->GetVehicle())
        state.EventSeated = true;

    char const* ended = nullptr;
    switch (step.EventEnd)
    {
        case BotGuideEventEnd::VehicleExit:
            if (state.EventSeated && !bot->GetVehicle())
                ended = "vehicle_exit";
            break;
        case BotGuideEventEnd::TargetsAttackable:
        {
            bool attackable = false;
            Player* other = nullptr;
            actorState(attackable, other);
            if (attackable)
                ended = "targets_attackable";
            break;
        }
        default:
            break;
    }
    if (!ended && IsScriptedEventProgressed(bot, state, step))
        ended = "progress";

    uint32 const capMs = uint32(std::max(0, sBotConfig->Questing.SceneHoldSeconds)) * IN_MILLISECONDS;
    uint32 const limitMs = step.EventHoldMs ? step.EventHoldMs + ScriptedEventMarginMs(step.EventHoldMs) : capMs;
    bool const busy = bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING);
    if (!ended && elapsed >= limitMs && !busy)
    {
        // A known hold with no signal of its own (`credit`) is simply over: act.
        if (step.EventEnd == BotGuideEventEnd::Credit && step.EventHoldMs)
            ended = "hold";
        else if (state.EventSends < 2)
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "restarted").UInt("quest", questId)
                .Str("trigger", trigger).Str("why", "no_end").Str("end", EventEndName(step.EventEnd)).UInt("ms", elapsed).Emit();
            state.EventPhase = 0;
            state.EventWalkLogged = false;
            return true;
        }
        else
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "gave_up").UInt("quest", questId)
                .Str("trigger", trigger).Str("why", "no_end").Str("end", EventEndName(step.EventEnd)).UInt("ms", elapsed)
                .UInt("triggers", state.EventSends).Emit();
            FailStep(bot, state, questId, STOP_SCRIPTED_EVENT_TIMEOUT, "scripted event " + trigger + " sent "
                + std::to_string(state.EventSends) + " times, no " + EventEndName(step.EventEnd) + " within "
                + std::to_string(limitMs) + " ms");
            return true;
        }
    }
    // Still seated past the hold: the scene owns the bot until the cap on top of the hold.
    if (!ended && busy && elapsed >= limitMs + capMs)
    {
        FailStep(bot, state, questId, STOP_SCRIPTED_EVENT_TIMEOUT, "scripted event " + trigger + " still running after "
            + std::to_string(elapsed) + " ms");
        return true;
    }

    if (ended)
    {
        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "event_ended").Str("how", ended).UInt("ms", elapsed).Emit();
        NoteLocationEventDone(state, step);
        state.EventPhase = 2;
        return false;                               // this tick already acts on the step
    }

    if (bot->isMoving() && !bot->GetVehicle())
        bot->StopMoving();
    if (Unit* victim = bot->GetVictim())
        if (!bot->IsValidAttackTarget(victim))
            bot->AttackStop();
    RefreshStepBudget(state, now);
    return true;
}
