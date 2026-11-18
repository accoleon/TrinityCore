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

#include "GameTime.h"
#include "GitRevision.h"
#include "BotQuestMgr.h"
#include "BotConsumables.h"
#include "BotEventLog.h"
#include "BotAI.h"
#include "BotFightMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerPackets.h"
#include "BotGearMgr.h"
#include "BotHazardMgr.h"
#include "BotGuideMgr.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRouter.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "BotVendorMgr.h"
#include "BotWalkValidator.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "ConditionMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "DynamicObject.h"
#include "GameObject.h"
#include "GameObjectPackets.h"
#include "Containers.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Log.h"
#include <chrono>
#include "Loot.h"
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "PetPackets.h"
#include "CharmInfo.h"
#include "MoveSplineInit.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Vehicle.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <sstream>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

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


namespace
{
    // How often the controller runs its logic. Player::Update() ticks much more
    // often; the search/DB work is throttled to this interval.
    constexpr uint32 ACTION_INTERVAL_MS = 250;

    /// Item 705: an arrival step - an `objective` row with no objective index on its `|q` and no creature,
    /// gameobject or item to act on - whose `|goto` names Zygor's `< N` (`arrive_radius`) is reached within N yd
    /// in 2D, the way Zygor measures it ("Launch Yourself Onto the Deck of the Forsaken Ship |goto ... < 30" lands
    /// the bot on the deck, 29 yd and a deck above the guide's point).
    /// Item 1059: and on the ground, on the point's floor (BotTravelMgr::OnTargetFloor: not in the air, within 3 yd of
    /// the resolved floor) - a bot flying over Mortwake's Tower's door was inside the 10 yd radius at z 44.5.
    bool WithinStepArriveRadius(Player const* bot, BotGuideStep const& step, float x, float y, float z)
    {
        return step.Action == BotGuideAction::Objective && step.ArriveRadius > 0.0f && !step.InstanceMap
            && step.ObjectiveIndex < 0 && !step.NpcId && !step.GameObjectId && !step.ItemId
            && bot->GetExactDist2d(x, y) <= step.ArriveRadius && BotTravelMgr::OnTargetFloor(bot, x, y, z);
    }



    /// Item 835: a Guide event of the bot's current attempt/trip with the guide step index (-1 = none).
    struct EvSpan
    {
        uint64 Attempt = 0;
        uint64 Trip = 0;
        int64 Step = -1;
    };
    template <class S>
    EvSpan SpanOf(S const& state)
    {
        return EvSpan{ state.EvAttemptId, state.Trip.EvTripId, state.Route ? int64(state.Step) : -1 };
    }
    template <class S>
    BotEvent GuideEv(char const* feature, char const* type, Player const* bot, S const& state)
    {
        BotEvent ev("Guide", feature, type);
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Int("step", state.Route ? int64(state.Step) : -1);
        return ev;
    }

    /// Item 835: a Guide.interact.<type> event: the thing interacted with, the quest it served and what came of it.
    template <class S>
    BotEvent InteractEv(char const* type, Player const* bot, S const& state, uint32 entry, ObjectGuid guid, uint32 questId, char const* result)
    {
        BotEvent ev = GuideEv("interact", type, bot, state);
        ev.UInt("entry", entry).Str("guid", guid.ToString()).UInt("quest", questId).Str("result", result);
        return ev;
    }

    /// The same for a helper that has no State in hand: the bot's open attempt and trip come from the manager.
    BotEvent GuideEvBot(char const* feature, char const* type, Player const* bot)
    {
        BotEvent ev("Guide", feature, type);
        uint64 attempt = 0, trip = 0;
        int64 step = -1;
        sBotQuestMgr->EventSpanOf(bot->GetGUID(), attempt, trip, step);
        ev.Bot(bot).Span(attempt, trip).Int("step", step);
        return ev;
    }
    BotEvent InteractEvBot(char const* type, Player const* bot, uint32 entry, ObjectGuid guid, uint32 questId, char const* result)
    {
        BotEvent ev = GuideEvBot("interact", type, bot);
        ev.UInt("entry", entry).Str("guid", guid.ToString()).UInt("quest", questId).Str("result", result);
        return ev;
    }

    /// The quest-level of a quest for this bot, for the quest.* payloads.
    int64 QuestLevelOf(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        return quest ? int64(bot->GetQuestLevel(quest)) : 0;
    }

    // Stop this close to an NPC before interacting. Must stay below
    // INTERACTION_DISTANCE (5.0) so the core accepts the interaction.
    constexpr float BOT_INTERACT_RANGE = 4.0f;

    // Stop this close to a kill target before it counts as "in melee range".
    constexpr float BOT_KILL_RANGE = 3.0f;

    // Beyond this the bot walks to its target with a point move instead of a
    // chase. ChaseMovementGenerator gives up silently when the spline for a long
    // path is rejected (MoveSplineInitArgs::Validate: _checkPathLengths() failed)
    // and then never retries, so a bot whose dropper is 150 yd away stands still
    // forever while its rotation fails every cast on an out-of-range target.
    // Point moves are what the guide steps use over hundreds of yards.
    constexpr float BOT_APPROACH_RANGE = 30.0f;

    // How often the approach to a distant objective creature may be re-issued
    // while the bot is not closing in. A rejected spline logs a movement warning
    // each time, so the retry is throttled instead of running every tick.
    constexpr uint32 BOT_APPROACH_RETRY_MS = 2000;

    // How close to the guide's own exploration point a bound area trigger has to
    // be before the bot walks to it and announces entering it, instead of
    // crediting the objective at that point. Quest 62's involvedrelation rows
    // point ~600 yd away at (x, 0, 0), under the world, and the bot that walked
    // there died in the mine; a trigger that really is at the guide's point is
    // worth the faithful path.
    constexpr float BOT_TRIGGER_AT_POINT_RANGE = 40.0f;

    // Stop this close before using a quest item on its objective target. The
    // quest item's effect is often a short-range spray/cone (Milly's Fire
    // Extinguisher triggers the 80208 "spray water" cone), so the bot has to
    // stand right next to the fire for it to hit. This is just outside the
    // Northshire fire's own 3 yd damage radius.
    constexpr float BOT_QUEST_ITEM_RANGE = 4.0f;

    // Search radius for a quest-item objective creature/gameobject. Larger than
    // the generic creature search so the bot can find (and walk to) every fire
    // in the Northshire Vineyards from the guide's single hint coordinate.
    constexpr float BOT_QUEST_ITEM_SEARCH_RANGE = 250.0f;

    // Stop this close to a gameobject before using / looting it. Below
    // INTERACTION_DISTANCE (5.0) and the chest/fishing-hole interaction
    // distances, so `GameObject::IsWithinDistInMap(player)` - the check behind
    // Player::GetGameObjectIfCanInteractWith - accepts the interaction.
    constexpr float BOT_GAMEOBJECT_RANGE = 4.0f;

    // Search radius for the gameobject a GAMEOBJECT objective names. Mirrors
    // BOT_CREATURE_SEARCH_RANGE: the guide's point does the travelling, the
    // search only matters once the bot is near it.
    constexpr float BOT_GAMEOBJECT_SEARCH_RANGE = 120.0f;

    // How long a `click` step waits after its lock key spell landed for the credit the
    // spell's effect delivers (a summoned NPC walking to its stalker, Gilneas' Knocking
    // 67869) before it clicks the next instance.
    constexpr uint32 BOT_CLICK_CREDIT_WAIT_MS = 12000;

    // The spell a gameobject's lock names as its key (LOCK_KEY_SPELL), the one a
    // client's click casts at the object (WorldSession::HandleCastSpellOpcode lets a
    // player cast it unlearned: Player.cpp's GetSpellForLock check). Use() alone skips
    // the lock and the spell, so a door that summons by its key spell does nothing.
    SpellInfo const* GetLockKeySpell(GameObject const* go)
    {
        if (!go)
            return nullptr;

        LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
        if (!lock)
            return nullptr;

        for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
            if (lock->Type[i] == LOCK_KEY_SPELL)
                return sSpellMgr->GetSpellInfo(lock->Index[i], go->GetMap()->GetDifficultyID());

        return nullptr;
    }

    // Re-trying an incomplete quest must not loop forever: after this many
    // rewinds the step is skipped (and the route can move on).
    constexpr uint32 MAX_QUEST_RETRIES = 30;

    /// How many rewinds a quest gets before the route gives up on it when its objective total has
    /// not moved at all. The ledger records the defect on the first watchdog, so three round trips
    /// are enough to tell "slow" from "impossible".
    constexpr uint32 REWINDS_BEFORE_GIVING_UP = 3;
    // Same idea for rewinding the finished route to unresolved quests.
    constexpr uint32 MAX_ROUTE_REWINDS = 8;
    /// Tries a COMPLETE turn-in gets before the cause is diagnosed, ledgered and the quest given up (item 480).
    constexpr uint32 MAX_TURNIN_TRIES = 3;

    // How many already-satisfied steps the cursor may seek past in one tick. A
    // route the bot has finished is skipped in a few ticks instead of a walk to
    // every step; the bound keeps one tick's work small.
    constexpr uint32 MAX_STEP_SKIP = 64;

    // How often the persisted route cursor (`character_bot_route`) may be
    // written. A restart therefore resumes at most this far behind the live
    // frontier, which costs at most a step or two of re-walking - and the
    // pre-filter (patch 0033) re-derives the frontier anyway. The bound exists
    // because the pre-filter can advance MAX_STEP_SKIP steps inside one tick.
    constexpr uint32 ROUTE_CURSOR_SAVE_MS = 2000;

    // How often a bot hands back the quest-log slots its current route can never use (roadmap item
    // 151). Even a whole fleet works out to a few hundred quest ids per minute, so the interval is
    // chosen to be invisible next to the action tick and still short enough that a slot freed here
    // is back before the next accept needs one.
    constexpr uint32 LOG_SWEEP_INTERVAL_MS = 10000;

    // Upper bound on Zygor `next` guide transitions, so a malformed chain
    // cannot loop forever.
    constexpr uint32 MAX_ROUTE_TRANSITIONS = 50;
    // Item 861: the step jumps one route entry may take (a label cycle in a guide must not spin the cursor).
    constexpr uint32 MAX_ROUTE_JUMPS = 64;

    // How often a hold that is still going is repeated in the log. A bot inside
    // an instance can hold for as long as the group is in there, so only the
    // hold's beginning (and its end) is an INFO line; this is the DEBUG reminder.
    constexpr uint32 INSTANCE_HOLD_LOG_INTERVAL_MS = 60000;

    // How far to look for a quest NPC / objective creature before walking to
    // the guide's fallback coordinate. A creature is only visible once its grid
    // is loaded, so this matters once the bot is walking toward the NPC; the
    // guide point does the travelling.
    constexpr float BOT_NPC_SEARCH_RANGE = 400.0f;
    constexpr float BOT_CREATURE_SEARCH_RANGE = 120.0f;

    // Consider a movement step complete this close to its destination.
    constexpr float BOT_ARRIVE_RANGE = 3.0f;

    // Is a guide step located on \a mapId one the bot is already on? A bot riding a
    // transport is also on the transport's own map, the map its passengers spawn on:
    // the Horde NPE ship's steps are located in that transport-local frame.
    bool OnStepMap(Player const* bot, uint32 mapId)
    {
        if (mapId == bot->GetMapId())
            return true;
        TransportBase const* const transport = bot->GetTransport();
        return transport && transport->GetMapIdForSpawning() >= 0 && mapId == uint32(transport->GetMapIdForSpawning());
    }

    // Item 484: a bound `talk` row talks again only once this long has passed without an objective
    // credit (the last talk's scene, escort or follow may still be delivering it).
    constexpr uint32 BOUND_TALK_CREDIT_QUIET_MS = 10000;
    // Item 484: a bound group whose every row found nothing to do holds at a row's point this long
    // before it tries its other rows again.
    constexpr uint32 BOUND_IDLE_RECHECK_MS = 5000;
    // Item 484: a quest item whose own effect credits the caster is cast again at most this often.
    constexpr uint32 ITEM_SELF_CREDIT_RETRY_MS = 10000;

    // Paid gossip interaction (CreditGossipObjective). The NPC is looked for
    // around the objective step's own guide point, which is what makes the match
    // specific: the guide's step is "talk to the homeless around this area", and a
    // priced gossip option anywhere else on the map (towns have a few: pet healers,
    // talent masters, the Darkmoon Faire) is not this quest's interaction.
    constexpr float BOT_PAID_GOSSIP_RANGE = 60.0f;

    // One paid attempt per this interval. The credit is a chance per attempt and
    // every attempt pays the option's own price, so the retry is throttled instead
    // of running on all four action ticks a second.
    constexpr uint32 BOT_PAID_GOSSIP_RETRY_MS = 1000;
    // A launch from a quest vehicle (Forsaken Catapult 36283's Launch 68659): the seat change, the eject at 1.5 s and the
    // jump at 2.5 s (spell_ioc_launch), then the flight - the bot holds that long before its next vehicle decision.
    constexpr uint32 BOT_VEHICLE_LAUNCH_HOLD_MS = 10000;
    // Item 904: a quest-vehicle spellclick is sent at most once per interval, and the step gives up after this many
    // clicks that left the bot unseated (Brann's Flying Machine 30134: 512 clicks in 128 s, never seated).
    constexpr uint32 BOT_RIDE_CLICK_INTERVAL_MS = 2000;
    constexpr uint32 BOT_RIDE_CLICK_MAX_UNSEATED = 5;

    // Give the step up after this many paid attempts that credited nothing: a
    // priced option that is not the quest's interaction at all (a false match)
    // must not spend the whole step budget in copper. A refused bribe is one
    // attempt in five, so twelve leaves four clues far inside the budget.
    constexpr uint32 BOT_PAID_GOSSIP_MAX_ATTEMPTS = 12;

    // Object-delivered credit (CreditGameObjectDeliveredObjective). A spawn-less
    // MONSTER objective whose credit a client gets by *clicking* an object (Zygor's
    // `click Kurzen Cage##4154`, quest 26736) is searched for around the objective
    // step's own guide point, exactly like the priced gossip NPC and for the same
    // reason: the guide's point is what makes the match specific - a scripted
    // gameobject elsewhere on the map is not this quest's interaction.
    constexpr float BOT_OBJECTIVE_OBJECT_RANGE = 60.0f;

    // How often a `goto` step asks the router whether it needs a trip: a plan is not
    // recomputed on every 250 ms retry of the step.
    constexpr uint32 TRAVEL_CHECK_INTERVAL_MS = 5000;
    constexpr uint32 TRANSPORT_TARGET_WAIT_MS = 60000;

    /// How often a route travel that cannot be made says why.
    constexpr uint32 TRAVEL_PLAN_LOG_INTERVAL_MS = 60000;

    /// How many trips to a cross-map guide may end without landing the bot before
    /// the guide is abandoned for one on the bot's own map. One retry covers the
    /// ordinary cases (a transport on its other map, a portal in a phase); more
    /// would just restart a trip that cannot be made.
    constexpr uint32 MAX_ROUTE_TRAVEL_ATTEMPTS = 2;

    /// Item 505 follow-up 2c: the per-STEP map gate. The map a step must be run on is its own map_id, and
    /// only a located step (compiled world coordinate) has one; a stand / unresolved / NULL step acts
    /// where the bot stands and never starts a trip. MAP_UNKNOWN = "no constraint".
    uint32 StepTargetMap(BotGuideRoute const* route, uint32 step)
    {
        if (!route || step >= route->Steps.size())
            return BotGuideRoute::MAP_UNKNOWN;
        BotGuideStep const& s = route->Steps[step];
        return (s.HasCoordinate() && s.HasMapId) ? s.MapId : BotGuideRoute::MAP_UNKNOWN;
    }

    // Per-step watchdog: abandon a step that has not advanced in this long.
    constexpr uint32 STEP_TIMEOUT_MS = 30000;
    constexpr uint32 KILL_STEP_TIMEOUT_MS = 240000;
    // A multi-target objective (e.g. extinguishing 8 vineyard fires) needs to
    // travel between its targets, so 30 s is far too short.
    constexpr uint32 OBJECTIVE_STEP_TIMEOUT_MS = 180000;
    // A turn-in normally requires walking back to the quest giver, which can be
    // much longer than 30 s on a starter route; give it room before deciding it
    // is stuck.
    constexpr uint32 TURNIN_STEP_TIMEOUT_MS = 180000;
    // But a turn-in whose objectives are still pending has nothing to do: rewind
    // to the objective step quickly instead of idling at the giver for the full
    // travel timeout.
    constexpr uint32 TURNIN_INCOMPLETE_RETRY_MS = 10000;

    // The *walk* half of a step whose action walks to a target and then interacts
    // with it (roadmap item 110, `Bot.Questing.TravelTimeout`). The step's own
    // budget above bounds the interaction; this bounds the walk, so a distant but
    // reachable target is not recorded as an uncreditable objective. A walker
    // covers ~7 yd/s, so 240 s is ~1 600 yd of *path* - the walk that made this
    // necessary was 1 200 yd with 119 yd left when the 180 s Click budget ran out
    // (quest 26736's Kurzen Cage), and the fleet's longest single-hop walks are
    // in the same league. A mounted bot covers more.
    constexpr uint32 TRAVEL_STEP_TIMEOUT_MS = 240000;

    // --- Death loop (roadmap item 90) -------------------------------------
    // `BotAI`'s corpse-recovery layer revives a dead or ghost bot at full health
    // after a few seconds, and `OnBotResurrected` hands the interrupted step a
    // fresh watchdog budget - so a step whose content kills the bot used to
    // refresh its own timeout on every death: die, revive at full health, walk
    // back, die again, forever, with no step advance and no ledger row (four
    // level-15-16 bots on Duskwood's step 186, live 2026-09-27). Deaths at one
    // step now count, exactly like the hazard-avoidance interruptions that skip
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

    // --- Target-level guard (roadmap item 101) ----------------------------
    // How many levels above the bot a step's *target creatures* may resolve to
    // and still be fought. The level compared is the one the core computes for
    // this bot (`Creature::GetLevelForTarget`: the target's content band, per the
    // bot's own Chromie Time flags, clamped into the bot's level), not the
    // unredirected band's max a spawn is created at - so a 10..30 zone's level-30
    // spawns resolve to a level-15 bot as level 15 and are *not* refused.
    // Three levels is the usual "still doable" gap: above it a solo target's
    // miss/crit/damage tables and its health/armour multipliers move against the
    // bot faster than its own gear closes the gap. Tunable at runtime
    // (`Bot.Questing.MaxTargetLevelDelta`); a negative value disables the guard
    // and leaves only the death counter (`step_kills_bot`).
    constexpr int32 MAX_TARGET_LEVEL_DELTA = 3;

    // --- Pack retreat (roadmap item 106) ----------------------------------
    // The live `step_kills_bot` rows are not a level gap - item 101 refuted that
    // with the core's own numbers: every live target resolves to the bot's own
    // level (`Kurzen Jungle Fighter`: `level 30 (for this bot 19)`, hp x0.488,
    // dmg x0.479) - they are a bot losing a fight at *correctly scaled* content.
    // The shape is a camp, not a mob: the target's neighbours join in (and the
    // assist/rotation only ever answer what is already hitting the bot), so the
    // bot trades blows with two or three scaled humanoids at once, or with one
    // elite, and dies. Self-defence cannot win that; breaking contact can.
    //
    // The retreat is the honest lever (a `creature_template_difficulty` change
    // would be a data lie for content that is fine for a human player at that
    // level): when the fight is going badly - item 810: its projection says the
    // bot dies before it kills, or it is below the health floor - the bot walks
    // out of it, holds until it is out of combat and recovered, and the step
    // re-approaches. `step_kills_bot` stays the last resort it was designed to be.
    //
    // A victim that is nearly dead is finished instead: retreating from a fight
    // the bot is winning wastes the kill (and the loot/credit) for nothing.
    constexpr float BOT_RETREAT_FLOOR_PCT = 20.0f;
    constexpr float BOT_RETREAT_FINISH_PCT = 25.0f;
    constexpr float BOT_RETREAT_DISTANCE = 40.0f;
    constexpr float BOT_RETREAT_RECOVER_PCT = 80.0f;
    constexpr uint32 BOT_RETREAT_MAX_MS = 20000;
    // How often the regroup walk is re-aimed while the bot is still being
    // chased: a blocked spline leaves the point generator installed but
    // motionless, so the destination is extended along the same direction and
    // re-issued, and the bot keeps opening the gap.
    constexpr uint32 BOT_RETREAT_REAIM_MS = 3000;
    // How often the hold is logged while the bot is out of the fight and
    // regenerating (the interesting wait, and the A/B's evidence).
    constexpr uint32 BOT_RETREAT_HOLD_LOG_MS = 2000;

    // --- A retreat that reaches a *safe* place (roadmap item 150) -----------
    // Item 106 measured that the retreat is the honest lever; item 150 measured
    // that the lever, as written, almost never works. Over one live window: 179
    // break-offs, 133 ends - and of those only **15 (11 %)** ended the way the
    // feature is meant to ("out of the fight and recovered"). 118 ended on the
    // 20 s budget, and of those 66 handed the step back below 40 % health and 76
    // with an attacker still on the bot - and the step action resumed there walks
    // it straight back into the fight it is losing. The deaths that follow are the
    // `step_kills_bot` rows.
    //
    // Two things are wrong with "walk 40 yd along the line away from the
    // attackers' centre":
    //
    // - The line is chosen *geometrically*, so it can run the bot into a
    //   creature that is not in the fight yet. Measured: quest 26743's
    //   `kill Bloodscalp Scavenger` step (Northern Stranglethorn, guide step
    //   136) - the escape line ran south into the river and a `River Crocolisk`
    //   (entry 1150, level 30) joined the two chasers already on the bot, and it
    //   landed the killing blow. Of that death's three attackers, two were
    //   creatures the step never targeted.
    // - A re-aim that follows a walk which did *not* move the bot re-issues
    //   (almost) the same destination, and `MoveTo`'s de-duplication then skips
    //   it: 4 consecutive live re-aims landed on the same blocked point
    //   (1436, -3074) while the bot was still in the fight.
    //
    // The fix is the item-107/126 pattern one layer down: score the candidate
    // escape points and take the one that does not *add* an attacker.
    /// How far around a candidate escape point a creature that is not already
    /// attacking the bot makes that point unsafe. 0 disables the preference
    /// (the straight-away line, exactly as before item 150).
    constexpr float BOT_RETREAT_SAFE_RADIUS = 30.0f;
    /// How far the bot must have moved since the previous re-aim for the escape
    /// line to count as walkable. Below it the line is blocked and the direction
    /// is re-chosen.
    constexpr float BOT_RETREAT_PROGRESS_YD = 2.0f;

    /// A step budget from the config, in seconds (patch 0019's tunables): a
    /// stuck-route tune-up must not need a rebuild (`.reload config`), and a
    /// non-positive value falls back to \a defaultSeconds.
    uint32 ConfigSecondsToMs(char const* option, uint32 defaultSeconds)
    {
        int32 const value = sConfigMgr->GetIntDefault(option, int32(defaultSeconds));
        return uint32(value > 0 ? value : 0) * 1000u;
    }

    /// A `creature` row's spawn point: what the engagement gate scores a candidate
    /// against (roadmap item 107, route 1).
    struct BotCreatureSpawnPoint
    {
        uint32 Map;
        float X;
        float Y;
        float Z;
        ObjectGuid::LowType SpawnId = 0;
    };

    /// The `creature` spawn table of \a entry, grouped by entry once from the
    /// ObjectMgr's in-memory spawn store (item 464: this used to be a synchronous
    /// `WorldDatabase.Query` per entry under a mutex). The whole index is built on
    /// the first call (function-static init, thread-safe) with each entry's spawns
    /// in spawn-id order, and is immutable afterwards, so a reader outside any lock
    /// holds a stable reference. `BotQuestMgr::FindCreatureSpawn` and the engagement
    /// gate share it.
    std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const& GetCreatureSpawnIndex()
    {
        static std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::vector<CreatureData const*> all;
            all.reserve(sObjectMgr->GetAllCreatureData().size());
            for (auto const& pair : sObjectMgr->GetAllCreatureData())
                all.push_back(&pair.second);
            std::sort(all.begin(), all.end(), [](CreatureData const* a, CreatureData const* b) { return a->spawnId < b->spawnId; });

            std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> built;
            for (CreatureData const* data : all)
                built[data->id].push_back({ data->mapId, data->spawnPoint.GetPositionX(),
                    data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ(), data->spawnId });

            BotEvent("Debug", "startup", "creature_spawn_index").By("framework").UInt("spawns", all.size()).UInt("entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    std::vector<BotCreatureSpawnPoint> const& GetCreatureSpawnPoints(uint32 entry)
    {
        static std::vector<BotCreatureSpawnPoint> const empty;
        auto const& index = GetCreatureSpawnIndex();
        auto itr = index.find(entry);
        return itr != index.end() ? itr->second : empty;
    }

    /// The maps \a entry's `gameobject` rows stand on, built once from the
    /// ObjectMgr's spawn store like the creature index above. A quest's starter
    /// boards are one entry per city, so this tells the accept step which of
    /// them belongs to the map the bot is on.
    bool HasGameObjectSpawnOnMap(uint32 entry, uint32 mapId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& pair : sObjectMgr->GetAllGameObjectData())
            {
                std::vector<uint32>& maps = built[pair.second.id];
                if (std::ranges::find(maps, pair.second.mapId) == maps.end())
                    maps.push_back(pair.second.mapId);
            }
            return built;
        }();

        auto itr = index.find(entry);
        return itr != index.end() && std::ranges::find(itr->second, mapId) != itr->second.end();
    }

    bool HasCreatureSpawnOnMap(uint32 entry, uint32 mapId)
    {
        return std::ranges::any_of(GetCreatureSpawnPoints(entry),
            [mapId](BotCreatureSpawnPoint const& point) { return point.Map == mapId; });
    }

    /// Of a quest's starter creature entries, the one the accept step uses: the
    /// nearest one found within BOT_NPC_SEARCH_RANGE, else the first with a spawn
    /// on the bot's map, else the first with a spawn anywhere, else the lowest.
    /// The lowest entry alone can be an unspawned one (quest 12973's 30107 Brann,
    /// while 30382 Brann stands at the guide point), and one entry per quest made
    /// the step search for a creature that does not exist. 0 when there is none.
    uint32 PickStarterCreature(Player* bot, std::vector<uint32> const& entries)
    {
        if (entries.empty())
            return 0;
        if (entries.size() == 1)
            return entries.front();

        Creature* nearest = nullptr;
        for (uint32 entry : entries)
            if (Creature* found = bot->FindNearestCreature(entry, BOT_NPC_SEARCH_RANGE))
                if (!nearest || bot->GetDistance(found) < bot->GetDistance(nearest))
                    nearest = found;
        if (nearest)
            return nearest->GetEntry();

        for (uint32 entry : entries)
            if (HasCreatureSpawnOnMap(entry, bot->GetMapId()))
                return entry;
        for (uint32 entry : entries)
            if (!GetCreatureSpawnPoints(entry).empty())
                return entry;
        return entries.front();
    }

    /// Roadmap item 150: how many living, attackable creatures stand within
    /// \a radius of (x, y) that are *not* already attacking the bot - i.e. how
    /// many the bot would *add* to its fight by running there. The measured case
    /// (a `River Crocolisk` on the escape line of the 26743 camp step) is why the
    /// retreat prefers a point that scores 0. A radius of 0 turns the measurement
    /// into 0, which leaves the old straight-away line.
    uint32 CountNewHostiles(Player* bot, float x, float y, float radius)
    {
        if (radius <= 0.0f)
            return 0;

        std::vector<ObjectGuid> engaged;
        for (Unit* attacker : bot->getAttackers())
            if (attacker)
                engaged.push_back(attacker->GetGUID());

        struct NewHostileCheck
        {
            Player* Bot;
            float X;
            float Y;
            float RadiusSq;
            std::vector<ObjectGuid> const* Engaged;

            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                if (!creature || !creature->IsAlive())
                    return false;

                // Already on the bot: it is part of the fight being left, not a
                // reason the escape point is worse.
                if (std::find(Engaged->begin(), Engaged->end(), creature->GetGUID()) != Engaged->end())
                    return false;

                float const dx = creature->GetPositionX() - X;
                float const dy = creature->GetPositionY() - Y;
                if (dx * dx + dy * dy > RadiusSq)
                    return false;

                if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
                    if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                        || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                        return false;

                return Bot->IsValidAttackTarget(creature);
            }
        } check{ bot, x, y, radius * radius, &engaged };

        std::vector<Unit*> units;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), units, check);
        Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius);

        return uint32(units.size());
    }

    /// Roadmap item 150: the point a break-off runs to. The ideal is still the
    /// line away from the attackers' centre, but it is only the *first candidate*:
    /// turns of +/-45/90/135 degrees are tried after it (never 180, which is back
    /// into the pack), and the first candidate with no creature that is not
    /// already on the bot within `Bot.Retreat.SafeRadius` wins. \a avoidIdeal drops
    /// the straight-away candidate, which is what a re-aim whose walk did not move
    /// the bot needs: the line it is on is blocked. Returns how many new hostiles
    /// the chosen point still has (0 when the preference is off).
    /// Item 922: whether (x, y, z) is in magma or slime, the liquids that deal environmental damage.
    bool IsHarmfulLiquidAt(Player* bot, float x, float y, float z)
    {
        LiquidData data;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &data,
            bot->GetCollisionHeight());
        return status != LIQUID_MAP_NO_WATER
            && data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime);
    }

    /// Item 719: the environmental damage the core deals a player standing at (x, y, z) - the mirror of
    /// Player::UpdateLiquidMirrorTimerFlagsOnPositionChange and the tick conditions of Player::UpdateMirrorTimers.
    /// Slime is not harm: the core's slime tick is commented out. Lava in a liquid whose LiquidType has a SpellID is
    /// not harm either (the core skips the tick and applies the spell instead), nor is anything to a player the core
    /// treats as immune (Player::IsImmuneToEnvironmentalDamage).
    enum class RestHarm : uint8 { None, Breath, Lava, Fatigue };

    char const* RestHarmName(RestHarm harm)
    {
        switch (harm)
        {
            case RestHarm::Breath:  return "breath";
            case RestHarm::Lava:    return "lava";
            case RestHarm::Fatigue: return "fatigue";
            default:                return "none";
        }
    }

    RestHarm RestSpotHarmAt(Player* bot, float x, float y, float z)
    {
        // Player::EnvironmentalDamage deals nothing to a player it cannot attack (dead, a GM, on a taxi flight).
        if (bot->IsImmuneToEnvironmentalDamage())
            return RestHarm::None;
        bool const breathes = bot->GetSession()->GetSecurity() < AccountTypes(sWorld->getIntConfig(CONFIG_DISABLE_BREATHING))
            && !bot->HasAuraType(SPELL_AURA_WATER_BREATHING);
        PositionFullTerrainStatus data;
        bot->GetMap()->GetFullTerrainStatusForPosition(bot->GetPhaseShift(), x, y, z, data, {}, bot->GetCollisionHeight());
        if (data.liquidStatus == LIQUID_MAP_NO_WATER || !data.liquidInfo)
            return breathes && bot->HasAuraType(SPELL_AURA_FORCE_BREATH_BAR) ? RestHarm::Breath : RestHarm::None;

        LiquidData const& liquid = *data.liquidInfo;
        if (liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma) && (data.liquidStatus & MAP_LIQUID_STATUS_IN_CONTACT))
        {
            LiquidTypeEntry const* type = sLiquidTypeStore.LookupEntry(liquid.entry);
            if (!type || !type->SpellID)
                return RestHarm::Lava;
        }
        if (breathes && ((liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::AllLiquids) && (data.liquidStatus & LIQUID_MAP_UNDER_WATER))
            || bot->HasAuraType(SPELL_AURA_FORCE_BREATH_BAR)))
            return RestHarm::Breath;
        if (liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::DarkWater) && !bot->IsInFlight() && !bot->GetTransport())
        {
            if (data.wmoLocation)
                if (WMOAreaTableEntry const* wmoEntry = DB2Manager::GetWMOAreaTable(data.wmoLocation->RootId, data.wmoLocation->NameSetId,
                        data.wmoLocation->GroupId, true))
                    if (wmoEntry->HasFlag(WMOAreaTableFlags::IgnoreFatigue))
                        return RestHarm::None;
            if (Vehicle const* vehicle = bot->GetVehicle())
                if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot))
                    if (seat->HasFlag(VehicleSeatFlagsC::NoFatigue))
                        return RestHarm::None;
            return RestHarm::Fatigue;
        }
        return RestHarm::None;
    }

    RestHarm RestSpotHarm(Player* bot)
    {
        return RestSpotHarmAt(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    }

    /// Item 719: the point a rest moves to off a harmful spot. Breath: the surface straight above when the line up
    /// is clear. Otherwise (and for lava and fatigue) a ring search nearest first out to 30 yd: a point with a floor
    /// on the bot's level, no harm there, and a complete PATHFIND_NORMAL walk to it. `Straight` is a swim straight
    /// up (no path).
    struct RestSafePoint
    {
        bool Found = false;
        bool Straight = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 Tried = 0, NoFloor = 0, Harmful = 0, NoWalk = 0;
    };

    RestSafePoint FindRestSafePoint(Player* bot, RestHarm harm)
    {
        RestSafePoint point;
        float const bx = bot->GetPositionX();
        float const by = bot->GetPositionY();
        float const bz = bot->GetPositionZ();
        if (harm == RestHarm::Breath)
        {
            LiquidData liquid;
            ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bx, by, bz, {}, &liquid,
                bot->GetCollisionHeight());
            if (status != LIQUID_MAP_NO_WATER && liquid.level > bz
                && bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), bx, by, bz + 0.5f, bx, by, liquid.level, LINEOFSIGHT_ALL_CHECKS,
                    VMAP::ModelIgnoreFlags::Nothing)
                && RestSpotHarmAt(bot, bx, by, liquid.level) == RestHarm::None)
            {
                point.Found = true;
                point.Straight = true;
                point.X = bx;
                point.Y = by;
                point.Z = liquid.level;
                return point;
            }
        }

        static constexpr float RADII[] = { 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, 30.0f };
        for (float r : RADII)
        {
            uint32 const bearings = r <= 10.0f ? 8 : 12;
            for (uint32 i = 0; i < bearings; ++i)
            {
                ++point.Tried;
                float const angle = bot->GetOrientation() + float(i) * 2.0f * float(M_PI) / float(bearings);
                float const cx = bx + std::cos(angle) * r;
                float const cy = by + std::sin(angle) * r;
                float const height = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, bz + 5.0f, true, 30.0f);
                if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - bz) > std::max(6.0f, r * 0.5f))
                {
                    ++point.NoFloor;
                    continue;
                }
                if (RestSpotHarmAt(bot, cx, cy, height) != RestHarm::None)
                {
                    ++point.Harmful;
                    continue;
                }
                PathGenerator path(bot);
                path.CalculatePath(cx, cy, height, false);
                Movement::PointsArray const& points = path.GetPath();
                float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
                if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > std::max(10.0f, r * 2.5f))
                {
                    ++point.NoWalk;
                    continue;
                }
                point.Found = true;
                point.X = cx;
                point.Y = cy;
                point.Z = height;
                return point;
            }
        }
        return point;
    }

    /// Item 928: the retreat line walked from the bot along (dirX, dirY) for \a distance with the walk validator
    /// following the ground (BotWalkValidator::Options::FollowGround). The end point is on the floor the bot walks:
    /// `UpdateAllowedPositionZ` at a point inside rock has no vmap floor and falls back to the ADT heightmap
    /// hundreds of yards under a cave. Reach is the distance walked before a wall, a ledge or a missing floor
    /// stops the line. A bot the validator does not judge (swimming, flying, a transport, a hover start) keeps
    /// the old point and the full reach.
    struct RetreatLine
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Reach = 0.0f;
        float OldZ = 0.0f;      // the UpdateAllowedPositionZ height at the line's end, for the diag
        uint64 Us = 0;
        bool Traced = false;
    };

    RetreatLine TraceRetreatLine(Player* bot, float dirX, float dirY, float distance)
    {
        RetreatLine line;
        line.X = bot->GetPositionX() + dirX * distance;
        line.Y = bot->GetPositionY() + dirY * distance;
        line.Z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(line.X, line.Y, line.Z);
        line.OldZ = line.Z;
        line.Reach = distance;
        if (!BotWalkValidator::AppliesTo(bot))
            return line;

        Movement::PointsArray path;
        path.push_back(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
        path.push_back(G3D::Vector3(line.X, line.Y, line.Z));
        BotWalkValidator::Options options;
        options.FollowGround = true;
        BotWalkValidator::Result const walk = BotWalkValidator::Validate(bot, path, options);
        line.Us = walk.Ns / 1000;
        if (!walk.Validated)
            return line;

        line.Traced = true;
        line.X = walk.EndX;
        line.Y = walk.EndY;
        line.Z = walk.EndZ;
        line.Reach = walk.WalkedYd;
        return line;
    }

    uint32 PickRetreatPoint(Player* bot, float idealDirX, float idealDirY, float distance, bool avoidIdeal,
        float& outX, float& outY, float& outZ, float& outDirX, float& outDirY)
    {
        float const safeRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Retreat.SafeRadius", BOT_RETREAT_SAFE_RADIUS));

        float const offsets[] = { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f };

        bool haveBest = false;
        bool bestOpen = false;
        bool bestHarmful = false;
        uint32 bestScore = 0;

        for (float const offset : offsets)
        {
            if (avoidIdeal && offset == 0.0f)
                continue;

            float const angle = offset * float(M_PI) / 180.0f;
            float const cosA = std::cos(angle);
            float const sinA = std::sin(angle);
            float const dirX = idealDirX * cosA - idealDirY * sinA;
            float const dirY = idealDirX * sinA + idealDirY * cosA;

            // Item 705: a line off a terrace's edge lands on the street below (the Gilneas cathedral square,
            // 12.6 yd under the z 29.2 stalker terrace); the bot drops there, re-approaches the step from under
            // the ledge and engages creatures it has no line of sight to and no chase path up to. Item 928: the
            // line is walked on the bot's own floor (TraceRetreatLine), so its end is a point the bot reaches,
            // never the heightmap under a cave. A line that stops at a wall or a ledge within half the distance
            // loses to one that opens the gap; the hostile count ranks the points within each group.
            RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
            float const x = line.X;
            float const y = line.Y;
            float const z = line.Z;
            bool const open = line.Reach >= distance * 0.5f;
            BotEvent("Combat", "retreat", "line").Bot(bot).Real("dir_x", dirX).Real("dir_y", dirY).Real("from_x", bot->GetPositionX())
                .Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ()).Real("old_z", line.OldZ).Bool("traced", line.Traced)
                .Real("z", z).Real("x", x).Real("y", y).Real("reach", line.Reach).UInt("us", line.Us).Emit();

            uint32 const score = CountNewHostiles(bot, x, y, safeRadius);

            // Item 922: a point in lava or slime loses to any point out of it.
            bool const harmful = IsHarmfulLiquidAt(bot, x, y, z);

            if (!haveBest || (bestHarmful && !harmful) || (harmful == bestHarmful
                && ((open && !bestOpen) || (open == bestOpen && score < bestScore))))
            {
                haveBest = true;
                bestHarmful = harmful;
                bestOpen = open;
                bestScore = score;
                outX = x;
                outY = y;
                outZ = z;
                outDirX = dirX;
                outDirY = dirY;
            }

            if (score == 0 && open && !harmful)
                break;              // nothing new on this line, opening the gap: it is the point
        }

        return bestScore;
    }

    /// The nearest live creature of \a entries within \a range (\a attackableOnly: one the bot
    /// may attack). Item 810: the target layer picks every fight; this is only what a step walks
    /// toward, or credits by interaction, when the layer has nothing to engage.
    Creature* FindNearestOfEntries(Player* bot, std::vector<uint32> const& entries, float range, bool attackableOnly)
    {
        Creature* best = nullptr;
        float bestDistance = 0.0f;
        for (uint32 entry : entries)
        {
            Creature* const creature = bot->FindNearestCreature(entry, range, true);
            if (!creature || (attackableOnly && !bot->IsValidAttackTarget(creature)))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best;
    }

    // --- Ground-effect avoidance (patch 0012) -----------------------------
    // The detector itself is shared with the in-instance combat layer since
    // roadmap item 139 and lives in `BotHazardMgr`; only the quest layer's
    // walking of the bot out of an effect is here.

    char const* ActionName(BotGuideAction action)
    {
        switch (action)
        {
            case BotGuideAction::Goto:      return "goto";
            case BotGuideAction::Accept:    return "accept";
            case BotGuideAction::TurnIn:    return "turnin";
            case BotGuideAction::Kill:      return "kill";
            case BotGuideAction::Mob:       return "mob";
            case BotGuideAction::Collect:   return "collect";
            case BotGuideAction::Complete:  return "complete";
            case BotGuideAction::Objective: return "objective";
            case BotGuideAction::Target:    return "target";
            case BotGuideAction::Talk:      return "talk";
            case BotGuideAction::Use:       return "use";
            case BotGuideAction::Home:      return "home";
            case BotGuideAction::Buy:       return "buy";
            case BotGuideAction::Click:     return "click";
            case BotGuideAction::Cast:      return "cast";
            case BotGuideAction::Zone:      return "zone";
            case BotGuideAction::Ding:      return "ding";
            default:                        return "other";
        }
    }

    /// The on-use spell of an item (the first ON_USE effect with a valid
    /// SpellInfo), or 0 when the item has none.
    uint32 GetItemOnUseSpell(Item* item)
    {
        if (!item)
            return 0;

        for (ItemEffectEntry const* effect : item->GetEffects())
        {
            if (effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE)
                continue;
            if (!sSpellMgr->GetSpellInfo(effect->SpellID, DIFFICULTY_NONE))
                continue;
            return uint32(effect->SpellID);
        }

        return 0;
    }

    /// The spell a quest item's on-use should actually put on the objective.
    /// Some items are self periodic-trigger wrappers: Milly's Fire Extinguisher
    /// casts 80199, a 1 s aura on the caster that triggers the 80208 "spray
    /// water" cone. The triggered spell is what hits the target and fires the
    /// SmartAI, so it is aimed at the objective directly. Items with a normal
    /// on-use spell return the on-use spell unchanged.
    uint32 GetQuestItemCastSpell(Item* item, uint32 onUseSpell)
    {
        if (!item || !onUseSpell)
            return onUseSpell;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return onUseSpell;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL
                && effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                continue;
            if (effect.TriggerSpell)
                return effect.TriggerSpell;
        }

        return onUseSpell;
    }

    /// Find a usable quest item in the bot's bags: a QUEST-class item with an
    /// on-use spell. Quest givers hand these out for interaction objectives
    /// (Milly's Fire Extinguisher, quest 26391). The compiled route's `use`
    /// steps name the item but do not carry its id, so the controller infers it
    /// from the inventory.
    /// The item to use on a quest objective. A guide `use` step names the item it
    /// wants (`use the Milly's Fire Extinguisher##58362`), so that entry wins; the
    /// inventory scan stays as the fallback for steps that carry no id.
    Item* FindUsableQuestItem(Player* bot, uint32 preferredItemId = 0)
    {
        if (!bot)
            return nullptr;

        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item)
                return ItemSearchCallbackResult::Continue;

            if (preferredItemId && item->GetEntry() != preferredItemId)
                return ItemSearchCallbackResult::Continue;

            ItemTemplate const* proto = item->GetTemplate();
            if (!proto || proto->GetClass() != ITEM_CLASS_QUEST)
                return ItemSearchCallbackResult::Continue;

            if (!GetItemOnUseSpell(item))
                return ItemSearchCallbackResult::Continue;

            found = item;
            return ItemSearchCallbackResult::Continue;
        });

        return found;
    }

    /// Item 1054: how many uses of a self-buff item may end without its aura before the row fails (or the keep-up
    /// stops trying on this row), and how long after a use the aura is waited for.
    constexpr uint32 SELF_BUFF_MAX_FAILS = 3;
    constexpr uint32 SELF_BUFF_CONFIRM_MS = 3 * IN_MILLISECONDS;

    /// Item 1054: the spell of a *self-buff use* row - a `use` row whose complete condition holds a non-negated
    /// `aura` leaf equal to its item's own on-use spell (ItemTemplate effects): the row is done on that aura, which
    /// the item puts on the bot itself. 0 for every other row (a targeted use: the item's spell differs from the
    /// buff the guide waits for, or the row has no aura condition).
    uint32 SelfBuffUseSpell(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Use || !step.ItemId || !step.HasComplete)
            return 0;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(step.ItemId);
        if (!proto)
            return 0;
        for (ItemEffectEntry const* effect : proto->Effects)
        {
            if (!effect || effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE || effect->SpellID <= 0)
                continue;
            for (BotGuideStepCondition const& c : step.Conditions)
                if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::Aura && !c.Negate
                    && c.HasArg1 && c.Arg1 == effect->SpellID && sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE))
                    return uint32(effect->SpellID);
        }
        return 0;
    }

    /// Item 1054: the bot's copy of a self-buff item whose on-use spell is \a spellId (any item class: a potion is
    /// not always ITEM_CLASS_QUEST), or nullptr.
    Item* FindSelfBuffItem(Player* bot, uint32 itemId, uint32 spellId)
    {
        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item || item->GetEntry() != itemId)
                return ItemSearchCallbackResult::Continue;
            for (ItemEffectEntry const* effect : item->GetEffects())
                if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && uint32(effect->SpellID) == spellId)
                {
                    found = item;
                    return ItemSearchCallbackResult::Stop;
                }
            return ItemSearchCallbackResult::Continue;
        });
        return found;
    }

    /// Item 1054: the item's use on the bot itself, as Player::CastItemUseSpell does it, with the core's answer
    /// (Spell::prepare runs CheckCast - location, cooldown, combat, mount - and returns its result).
    SpellCastResult CastSelfBuffItem(Player* bot, Item* item, SpellInfo const* spellInfo)
    {
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        SpellCastTargets targets;
        targets.SetUnitTarget(bot);
        return spell->prepare(targets);
    }

    /// Item 1021: an item's on-use spell cast on \a targets as Player::CastItemUseSpell does it, but with the core's
    /// SpellCastResult (CheckCast: spell focus, range, line of sight, mount ...). SPELL_FAILED_UNKNOWN when the item
    /// does not carry the spell as an on-use effect.
    SpellCastResult CastItemUseSpellResult(Player* bot, Item* item, uint32 spellId, SpellCastTargets const& targets)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
            return SPELL_FAILED_UNKNOWN;
        // The core's own validity test (Player::CastItemUseSpell): an on-use item effect on a non-legacy item,
        // else an enchantment's USE_SPELL.
        bool valid = false;
        if (!item->GetTemplate()->HasFlag(ITEM_FLAG_LEGACY))
            valid = std::ranges::any_of(item->GetEffects(), [spellId](ItemEffectEntry const* effect)
            {
                return effect->SpellID == int32(spellId) && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE;
            });
        if (!valid)
            for (uint8 slot = 0; slot < MAX_ENCHANTMENT_SLOT && !valid; ++slot)
                if (SpellItemEnchantmentEntry const* enchant = sSpellItemEnchantmentStore.LookupEntry(item->GetEnchantmentId(EnchantmentSlot(slot))))
                    for (uint8 e = 0; e < MAX_ITEM_ENCHANTMENT_EFFECTS; ++e)
                        if (enchant->Effect[e] == ITEM_ENCHANTMENT_TYPE_USE_SPELL && enchant->EffectArg[e] == spellId)
                            valid = true;
        if (!valid)
            return SPELL_FAILED_UNKNOWN;
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        return spell->prepare(targets);
    }

    /// Item 1021: true when the bot lacks a reagent item of the spell (Spell::CheckCast refuses
    /// SPELL_FAILED_REAGENTS), as 67402 consumes 7 x 48106. The use waits for the collect to deliver them.
    bool SpellReagentsMissing(Player* bot, Item* castItem, SpellInfo const* spellInfo)
    {
        for (uint32 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (spellInfo->Reagent[i] <= 0)
                continue;
            uint32 count = spellInfo->ReagentCount[i];
            // Spell::CheckCast: the cast item is used up by the cast and does not count as its own reagent.
            if (castItem && castItem->GetEntry() == uint32(spellInfo->Reagent[i]))
                for (ItemEffectEntry const* itemEffect : castItem->GetEffects())
                    if (itemEffect->Charges < 0 && abs(castItem->GetSpellCharges(itemEffect)) < 2)
                    {
                        ++count;
                        break;
                    }
            if (!bot->HasItemCount(uint32(spellInfo->Reagent[i]), count))
                return true;
        }
        return false;
    }

    /// Item 1021: a refusal that passes with the bot's next tick (position, motion, cooldown) and does not count
    /// toward the item-use bound; the others (spell focus missing, bad target, ...) repeat until the data changes.
    bool IsTransientItemUseResult(SpellCastResult result)
    {
        switch (result)
        {
            case SPELL_FAILED_LINE_OF_SIGHT:
            case SPELL_FAILED_OUT_OF_RANGE:
            case SPELL_FAILED_MOVING:
            case SPELL_FAILED_NOT_MOUNTED:
            case SPELL_FAILED_NOT_READY:
            case SPELL_FAILED_SPELL_IN_PROGRESS:
            case SPELL_FAILED_AFFECTING_COMBAT:
            case SPELL_FAILED_INTERRUPTED:
            case SPELL_FAILED_STUNNED:
            case SPELL_FAILED_NOT_STANDING:
                return true;
            default:
                return false;
        }
    }

    /// True when \a item is *this quest's* item. A bot carries quest items of several quests at
    /// once, and an unrelated one used on an objective does nothing while making the controller
    /// believe it is busy (all vanilla quest items look alike: ITEM_CLASS_QUEST with an on-use
    /// spell), so the item path must be able to tell them apart:
    ///  * the guide named it for the step (`use the Milly's Fire Extinguisher##58362`, patch 0040),
    ///  * the item *starts* this quest,
    ///  * its on-use spell credits or summons one of the quest's objectives - the exact shape of
    ///    "use the item on the objective" (the extinguisher's spray targets the fire trigger, whose
    ///    entry is the objective).
    bool IsQuestItemForQuest(Item* item, uint32 onUseSpell, Quest const* quest, uint32 guideItemId)
    {
        if (!item || !onUseSpell || !quest)
            return false;

        if (guideItemId && item->GetEntry() == guideItemId)
            return true;

        if (ItemTemplate const* proto = item->GetTemplate())
            if (proto->GetStartQuest() == quest->GetQuestId())
                return true;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A spell carries only the effect slots its data has (`SpellInfo::GetEffect` asserts
            // when indexed past them), so the list is walked, not MAX_SPELL_EFFECTS.
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                        if (uint32(effect.MiscValue) == uint32(objective.ObjectID))
                            return true;
                        break;
                    default:
                        break;
                }
            }
        }

        return false;
    }

    /// Item 484: the objectives (QuestObjective::ID) of \a quest that a quest item's spell credits
    /// through an effect of its own - KILL_CREDIT/KILL_CREDIT2/SUMMON/SUMMON_OBJECT_WILD/QUEST_COMPLETE
    /// whose MiscValue is the objective's ObjectID - over the on-use spell and the spell it actually
    /// casts (a periodic-trigger wrapper's triggered spell). \a selfCast: such an effect targets the
    /// caster (`TARGET_UNIT_CASTER`), so the spell is cast without a target. Empty when the credit is
    /// not a spell effect (the extinguisher's spray is credited by the fire trigger's SmartAI).
    void GetItemCreditedObjectives(uint32 onUseSpell, uint32 castSpell, Quest const* quest,
        std::vector<uint32>& objectiveIds, bool& selfCast)
    {
        objectiveIds.clear();
        selfCast = false;
        if (!quest)
            return;

        for (uint32 spellId : { onUseSpell, castSpell })
        {
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
            if (!spellInfo)
                continue;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                        break;
                    default:
                        continue;
                }
                for (QuestObjective const& objective : quest->GetObjectives())
                {
                    if (uint32(effect.MiscValue) != uint32(objective.ObjectID))
                        continue;
                    if (std::find(objectiveIds.begin(), objectiveIds.end(), objective.ID) == objectiveIds.end())
                        objectiveIds.push_back(objective.ID);
                    if (effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                        selfCast = true;
                }
            }
        }
    }

    /// True when \a entry is the target of an incomplete MONSTER objective of
    /// \a questId. Used to let the bot approach a fire it has to extinguish
    /// instead of fleeing it as a ground hazard.
    bool IsIncompleteQuestObjectiveCreature(Player* bot, uint32 questId, uint32 entry)
    {
        if (!bot || !questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (uint32(objective.ObjectID) != entry)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }

    /// Sum of all stored objective values for \a questId. Used only as a
    /// monotonic "is this objective still moving forward?" signal.
    int32 GetQuestObjectiveTotal(Player* bot, uint32 questId)
    {
        if (!bot || !questId)
            return 0;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return 0;

        int32 total = 0;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not trackable: its slot data is not stored
            // (`QuestObjective::IsStoringValue` is false) and reading it logs a core ERROR, so it
            // is skipped here - the core computes the bar from the objectives flagged
            // PART_OF_PROGRESS_BAR, which are counted themselves.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
                continue;

            total += bot->GetQuestObjectiveData(objective);
        }

        return total;
    }

    /// The progress a no-credit / unreachable detail names: "objective total N" for a quest with
    /// objectives; for one without any (its credit is its own completion event, e.g. a scene item's
    /// vehicle script ending in a QUEST_COMPLETE spell) a total is always 0 and says nothing, so the
    /// detail names that and the quest's status instead.
    std::string DescribeQuestProgress(Player* bot, uint32 questId)
    {
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || !quest->GetObjectives().empty())
            return "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId));

        char const* status = "none";
        switch (bot->GetQuestStatus(questId))
        {
            case QUEST_STATUS_INCOMPLETE: status = "incomplete"; break;
            case QUEST_STATUS_COMPLETE:   status = "complete"; break;
            case QUEST_STATUS_FAILED:     status = "failed"; break;
            case QUEST_STATUS_REWARDED:   status = "rewarded"; break;
            default: break;
        }
        return std::string("quest has no objectives (credit is its completion event), status ") + status;
    }

    // --- Step diagnostics (patch 0023) ------------------------------------
    // A step that cannot proceed is otherwise silent until the watchdog skips
    // it, which says nothing about *why*. Bot.Questing.Debug=1 makes the
    // controller explain itself; see DiagStep() for the throttling.

    /// Is \a entry one of the kill objectives of \a questId, regardless of how
    /// far the objective has progressed? Killing anything else earns no credit,
    /// which is otherwise invisible in the log.
    bool IsQuestObjectiveCreature(uint32 questId, uint32 entry)
    {
        if (!questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == entry)
                return true;
        }
        return false;
    }

    /// Where a step with a missing NPC would travel to. Used by the step
    /// diagnostics so "giver not in range" also says whether there is anything
    /// to walk to, and where.
    std::string DescribeTravelTarget(Player* bot, BotGuideStep const& step)
    {
        if (!step.HasCoordinate())
            return "the step has no coordinate, so there is nothing to walk to";

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return "the step's coordinate cannot be resolved";

        return "guide point (" + std::to_string(int32(x)) + ", " + std::to_string(int32(y))
            + ") is " + std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away";
    }


    /// Why WorldSession::HandleQuestgiverAcceptQuestOpcode rejected the accept.
    /// Mirrors the handler's early returns in the same order so the logged
    /// reason names the check that actually failed. \a giver is a creature, a
    /// gameobject or a carried item - the handler resolves all three - so the
    /// "does not start this quest" wording names the relation of the kind it is
    /// (an `Item` is an `Object` but not a `WorldObject`, hence the parameter).
    std::string ExplainAcceptFailure(Player* bot, Object* giver, Quest const* quest)
    {
        if (!giver)
            return "no quest giver object";
        if (!giver->hasQuest(quest->GetQuestId()))
        {
            switch (giver->GetTypeId())
            {
                case TYPEID_ITEM:
                    return "item does not start this quest (not ItemSparse.StartQuestID)";
                case TYPEID_GAMEOBJECT:
                    return "gameobject does not start this quest (no gameobject_queststarter row)";
                default:
                    return "giver does not start this quest (no creature_queststarter row)";
            }
        }
        if (!bot->CanInteractWithQuestGiver(giver))
            return "cannot interact with giver (distance, npc flag or state)";
        if (!bot->CanTakeQuest(quest, false))
            return "CanTakeQuest false (prerequisite, level or condition)";
        if (!bot->CanAddQuest(quest, false))
            return "CanAddQuest false (quest log full or missing item)";
        return "accept handler rejected";
    }

    /// The name of \a status, for the step diagnostics.
    char const* QuestStatusName(QuestStatus status)
    {
        switch (status)
        {
            case QUEST_STATUS_NONE:         return "none";
            case QUEST_STATUS_COMPLETE:     return "complete";
            case QUEST_STATUS_INCOMPLETE:   return "incomplete";
            case QUEST_STATUS_FAILED:       return "failed";
            case QUEST_STATUS_REWARDED:     return "rewarded";
            default:                        return "unknown";
        }
    }

    /// The members of exclusive group \a groupId with \a bot's state for each, as
    /// "26213 (none), 26214 (none)". `Player::SatisfyQuestDependentPreviousQuests`
    /// demands *every* member of a negative (each-from-all) group be rewarded, so
    /// naming them and their state is what makes such a refusal actionable.
    std::string DescribeExclusiveGroupMembers(Player* bot, int32 groupId)
    {
        std::string result;
        auto bounds = sObjectMgr->GetExclusiveQuestGroupBounds(groupId);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            uint32 const memberId = itr->second;
            if (!result.empty())
                result += ", ";
            result += std::to_string(memberId) + " ("
                + (bot->IsQuestRewarded(memberId) ? "rewarded" : QuestStatusName(bot->GetQuestStatus(memberId))) + ")";
        }

        return result.empty() ? std::string("no member") : result;
    }

    /// Why `Player::SatisfyQuestDependentPreviousQuests` refuses \a quest for
    /// \a bot: the dependent previous quests (the quests whose `NextQuestID` points
    /// at this one) with their state, plus the exclusive-group rule the core applies
    /// to them - any single member when the group is positive, *every* member when
    /// it is negative (the core's each-from-all branch). That negative branch is the
    /// gate quest 26215 was refused by: 26213 and 26214 both carry group -26213, so
    /// nothing short of every member rewarded opens it, which is why the detail has
    /// to name the group and not just say "a dependent quest".
    std::string DescribeDependentPreviousQuests(Player* bot, Quest const* quest)
    {
        std::string members;
        std::vector<int32> eachFromAllGroups;

        for (uint32 prevId : quest->DependentPreviousQuests)
        {
            if (!members.empty())
                members += ", ";
            members += std::to_string(prevId) + " ("
                + (bot->IsQuestRewarded(prevId) ? "rewarded" : QuestStatusName(bot->GetQuestStatus(prevId))) + ")";

            if (Quest const* prev = sObjectMgr->GetQuestTemplate(prevId))
            {
                int32 const group = prev->GetExclusiveGroup();
                if (group < 0
                    && std::find(eachFromAllGroups.begin(), eachFromAllGroups.end(), group) == eachFromAllGroups.end())
                    eachFromAllGroups.push_back(group);
            }
        }

        std::string result = "dependent previous quests " + members;

        if (eachFromAllGroups.empty())
            return result + ": the core wants at least one of them rewarded";

        for (int32 group : eachFromAllGroups)
            result += "; exclusive group " + std::to_string(group)
                + " is each-from-all, so the core demands every member rewarded: "
                + DescribeExclusiveGroupMembers(bot, group);

        return result;
    }

    /// Why `Player::SatisfyQuestDependentBreadcrumbQuests` refuses \a quest for
    /// \a bot: the breadcrumb quests towards it that are on its log (the core's
    /// intended path to the quest, so taking it directly is a correct skip).
    std::string DescribeDependentBreadcrumbQuests(Player* bot, Quest const* quest)
    {
        std::string result;
        for (uint32 breadcrumbId : quest->DependentBreadcrumbQuests)
        {
            QuestStatus const status = bot->GetQuestStatus(breadcrumbId);
            if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
                continue;

            if (!result.empty())
                result += ", ";
            result += std::to_string(breadcrumbId) + " (" + QuestStatusName(status) + ")";
        }

        return result.empty() ? std::string("no breadcrumb quest with a state the core refuses on") : result;
    }

    /// True when `prevId` is a prerequisite \a bot can never be offered at all: its own race/class
    /// mask excludes the bot. Such a prerequisite is unsatisfiable for this bot, so a quest behind it
    /// is another race's or class's variant of the flattened guide group - a correct skip, not a
    /// quest-data defect.
    bool PrerequisiteNeverOfferedToBot(Player* bot, uint32 prevId)
    {
        Quest const* prevQuest = sObjectMgr->GetQuestTemplate(prevId);
        if (!prevQuest)
            return false;

        if (uint32 const reqClass = prevQuest->GetAllowableClasses(); reqClass && !(reqClass & bot->GetClassMask()))
            return true;

        return !prevQuest->GetAllowableRaces().HasRace(bot->GetRace());
    }

    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered and that every
    /// unsatisfied link between them waits on, or 0. Walks the chain while each link is unsatisfied:
    /// a satisfied link ends it (0), so does a link the bot can be offered whose own chain is clear.
    /// Quest 27184 waits on 27183, which waits on the Horde-only 27182: for an Alliance bot 27184 is
    /// as much another side's variant as 27183 is.
    uint32 NeverOfferedPrevChainHead(Player* bot, Quest const* quest)
    {
        std::set<uint32> seen;
        for (Quest const* link = quest; link; )
        {
            int32 const prev = link->GetPrevQuestId();
            if (!prev)
                return 0;

            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (satisfied)
                return 0;
            if (PrerequisiteNeverOfferedToBot(bot, prevId))
                return prevId;
            if (!seen.insert(prevId).second)
                return 0;

            link = sObjectMgr->GetQuestTemplate(prevId);
        }

        return 0;
    }

    /// True when \a memberId, a quest of some dependent previous quest set, can never be offered to
    /// \a bot: its own race/class mask excludes the bot or its `PrevQuestID` chain reaches such a quest.
    bool DependentMemberNeverOffered(Player* bot, uint32 memberId)
    {
        if (PrerequisiteNeverOfferedToBot(bot, memberId))
            return true;

        Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
        return member && NeverOfferedPrevChainHead(bot, member) != 0;
    }

    /// The first member of \a quest's unsatisfied `DependentPreviousQuests` set (the quests whose
    /// `NextQuestID` is \a quest) when every member can never be offered to \a bot, or 0 (set
    /// satisfied, empty, or some member reachable). Such a quest is another race's or class's variant.
    uint32 DependentSetNeverOfferedHead(Player* bot, Quest const* quest)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
            if (!DependentMemberNeverOffered(bot, memberId))
                return 0;

        return quest->DependentPreviousQuests.front();
    }

    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered, or, when that
    /// walk finds none, the first member of its dependent previous quest set when every member is
    /// never offered (`DependentSetNeverOfferedHead`), or 0.
    uint32 NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest)
    {
        if (uint32 const head = NeverOfferedPrevChainHead(bot, quest))
            return head;

        return DependentSetNeverOfferedHead(bot, quest);
    }

    /// True when \a route has a step of \a questId at an index below \a beforeStep.
    bool RouteHasStepOf(BotGuideRoute const* route, uint32 questId, uint32 beforeStep)
    {
        if (!route)
            return false;

        uint32 const end = std::min<uint32>(beforeStep, uint32(route->Steps.size()));
        for (uint32 i = 0; i < end; ++i)
            if (route->Steps[i].QuestId == questId)
                return true;

        return false;
    }

    /// The member of \a quest's `DependentPreviousQuests` that blocks it for \a bot, or 0 when the set is
    /// satisfied or no member can ever be offered. The core wants one member rewarded and, for a member in
    /// a negative (each-from-all) exclusive group, every member of that group rewarded. Returns the first
    /// unrewarded member of an incomplete group (one on the log preferred); otherwise the best candidate
    /// the bot can be offered: COMPLETE, INCOMPLETE, a NONE one it can take now, then any other. With a
    /// \a route, a member that has a step of the route below \a beforeStep ranks above every member that
    /// has none: any one member opens the quest, and only a member with such a step is one the route can
    /// walk back to (`RewindToPrerequisite`) or walks the bot through (`OpeningPrerequisiteBlock`).
    uint32 GetBlockingDependentPrevious(Player* bot, Quest const* quest, BotGuideRoute const* route = nullptr,
        uint32 beforeStep = UINT32_MAX)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (!bot->IsQuestRewarded(memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member || member->GetExclusiveGroup() >= 0)
                continue;

            uint32 firstUnrewarded = 0;
            auto bounds = sObjectMgr->GetExclusiveQuestGroupBounds(member->GetExclusiveGroup());
            for (auto itr = bounds.first; itr != bounds.second; ++itr)
            {
                uint32 const other = itr->second;
                if (other == memberId || bot->IsQuestRewarded(other))
                    continue;
                if (bot->GetQuestStatus(other) != QUEST_STATUS_NONE)
                    return other;
                if (!firstUnrewarded)
                    firstUnrewarded = other;
            }
            if (firstUnrewarded)
                return firstUnrewarded;
        }

        uint32 best = 0;
        int rank = -1;
        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (DependentMemberNeverOffered(bot, memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member)
                continue;

            QuestStatus const status = bot->GetQuestStatus(memberId);
            int r = 0;
            if (status == QUEST_STATUS_COMPLETE)
                r = 3;
            else if (status == QUEST_STATUS_INCOMPLETE)
                r = 2;
            else if (status == QUEST_STATUS_NONE && bot->CanTakeQuest(member, false))
                r = 1;
            if (RouteHasStepOf(route, memberId, beforeStep))
                r += 4;
            if (r > rank)
            {
                rank = r;
                best = memberId;
            }
        }

        return best;
    }

    /// Which gates of `Player::CanTakeQuest(quest, false)` reject \a quest for
    /// \a bot, listed by name. The accept step has four exits that used to be
    /// silent; this is what makes the fourth one say *why* (level, race,
    /// prerequisite, condition, ...) instead of just skipping the quest.
    ///
    /// The gates a *data* fix can satisfy are listed by hand. The ones no fix can -
    /// an exclusive group, a dependent-quest chain, a timed quest, a
    /// day/week/month/seasonal cooldown - are asked of the core itself
    /// (`Player::SatisfyQuest*` are the very predicates `CanTakeQuest` calls, all of
    /// them side-effect free with `msg = false`), because a hand-written copy had
    /// drifted: quest 26215 recorded "no inspected gate failed (exclusive group,
    /// cooldown or dependent quest)" for a day while the real gate was its
    /// dependent previous quests' each-from-all exclusive group.
    ///
    /// \a noGateFailed is set when no gate a data fix could satisfy failed, i.e. the
    /// refusal is a correct skip (`TakeQuestFailure::Structural`) rather than a
    /// defect - which is what `ClassifyTakeQuestFailure` reads it as. Purely
    /// diagnostic.
    std::string DescribeTakeQuestGates(Player* bot, Quest const* quest, bool* noGateFailed = nullptr)
    {
        uint32 const questId = quest->GetQuestId();
        std::vector<std::string> failed;

        // How many of `failed` are the structural gates below. Every hand-written
        // gate above them is a quest-data defect, so "no *defect* gate failed" is
        // exactly "every failed gate is structural".
        uint32 structuralGates = 0;

        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, questId, bot))
            failed.emplace_back("disabled in the disables table");

        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_REWARDED)
            failed.emplace_back("already rewarded");
        else if (status != QUEST_STATUS_NONE)
            failed.emplace_back(std::string("already in the quest log (") + QuestStatusName(status) + ")");

        // A positive exclusive group is one-from-all: another member already on the
        // log or rewarded makes this one a correct skip. The negative form is not
        // what the core checks here either (it belongs to the dependent-quest gate
        // below).
        if (!bot->SatisfyQuestExclusiveGroup(quest, false))
        {
            failed.emplace_back("exclusive group " + std::to_string(quest->GetExclusiveGroup())
                + ": another member of it is already on the log or rewarded");
            ++structuralGates;
        }

        uint32 const reqClass = quest->GetAllowableClasses();
        if (reqClass && !(reqClass & bot->GetClassMask()))
            failed.emplace_back("class mask " + std::to_string(reqClass) + " excludes this class");

        if (!quest->GetAllowableRaces().HasRace(bot->GetRace()))
            failed.emplace_back("race mask does not allow race " + std::to_string(uint32(bot->GetRace())));

        int32 const minLevel = bot->GetQuestMinLevel(quest);
        if (bot->GetLevel() < minLevel)
            failed.emplace_back("level " + std::to_string(bot->GetLevel()) + " below min level "
                + std::to_string(minLevel));
        if (quest->GetMaxLevel() && bot->GetLevel() > quest->GetMaxLevel())
            failed.emplace_back("level " + std::to_string(bot->GetLevel()) + " above max level "
                + std::to_string(quest->GetMaxLevel()));

        if (uint32 const skill = quest->GetRequiredSkill();
            skill && bot->GetSkillValue(skill) < quest->GetRequiredSkillValue())
            failed.emplace_back("skill " + std::to_string(skill) + " below "
                + std::to_string(quest->GetRequiredSkillValue()));

        if (uint32 const faction = quest->GetRequiredMinRepFaction();
            faction && bot->GetReputationMgr().GetReputation(faction) < quest->GetRequiredMinRepValue())
            failed.emplace_back("reputation with faction " + std::to_string(faction) + " below min");

        if (uint32 const faction = quest->GetRequiredMaxRepFaction();
            faction && bot->GetReputationMgr().GetReputation(faction) >= quest->GetRequiredMaxRepValue())
            failed.emplace_back("reputation with faction " + std::to_string(faction) + " at or above max");

        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                failed.emplace_back("prerequisite quest " + std::to_string(prevId) + " not "
                    + (prev > 0 ? "rewarded" : "in progress") + " (it is "
                    + QuestStatusName(bot->GetQuestStatus(prevId)) + ")");
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                failed.emplace_back("breadcrumb target quest " + std::to_string(targetId) + " is not available");
        }

        // The quests that name this one as their `NextQuestID`. The core wants at
        // least one of them rewarded - and, for the ones in a *negative*
        // exclusive group, every member of that group (the each-from-all branch).
        if (!bot->SatisfyQuestDependentPreviousQuests(quest, false))
        {
            failed.emplace_back(DescribeDependentPreviousQuests(bot, quest));
            ++structuralGates;
        }

        // The breadcrumbs that lead here. A bot already on one of them reaches the
        // quest through that path, so taking it directly is a correct skip.
        if (!bot->SatisfyQuestDependentBreadcrumbQuests(quest, false))
        {
            failed.emplace_back("a breadcrumb quest towards this one is on the log ("
                + DescribeDependentBreadcrumbQuests(bot, quest) + ")");
            ++structuralGates;
        }

        if (!bot->SatisfyQuestTimed(quest, false))
        {
            failed.emplace_back("another timed quest is in progress (the core allows one timed quest at a time)");
            ++structuralGates;
        }

        if (!sConditionMgr->IsObjectMeetingNotGroupedConditions(CONDITION_SOURCE_TYPE_QUEST_AVAILABLE, questId, bot))
            failed.emplace_back("the quest's availability conditions are not met");

        // The reset cooldowns, asked of the core so the four `IsDaily`/`IsWeekly`/
        // `IsMonthly`/`IsSeasonal` flag combinations and their per-player lists are
        // the core's own answer rather than a copy of it.
        if (!bot->SatisfyQuestDay(quest, false))
        {
            failed.emplace_back("daily cooldown: the quest is in the bot's completed-daily list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestWeek(quest, false))
        {
            failed.emplace_back("weekly cooldown: the quest is in the bot's completed-weekly list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestMonth(quest, false))
        {
            failed.emplace_back("monthly cooldown: the quest is in the bot's completed-monthly list");
            ++structuralGates;
        }
        if (!bot->SatisfyQuestSeasonal(quest, false))
        {
            failed.emplace_back("seasonal cooldown: the quest is in the bot's completed-seasonal list for event "
                + std::to_string(uint32(quest->GetEventIdForQuest())));
            ++structuralGates;
        }

        if (quest->GetExpansion() > 0 && bot->GetSession()->GetExpansion() < uint8(quest->GetExpansion()))
            failed.emplace_back("needs expansion " + std::to_string(quest->GetExpansion()) + ", session has "
                + std::to_string(uint32(bot->GetSession()->GetExpansion())));

        // The flag is what tells a correct skip (an exclusive group, a dependent
        // quest, a cooldown) from a defect, so it is exactly "every failed gate is
        // one of the structural ones".
        if (noGateFailed)
            *noGateFailed = (failed.size() == structuralGates);

        if (failed.empty())
        {
            std::string result = bot->CanTakeQuest(quest, false)
                ? std::string("no gate failed but the quest cannot be taken")
                : std::string("no inspected gate failed but the core still refuses the quest");

            return result;
        }

        std::string result;
        for (std::string const& reason : failed)
        {
            if (!result.empty())
                result += "; ";
            result += reason;
        }

        return result;
    }

    // --- Quest-defect ledger (bot_problematic_quests, Bot.Questing.LogProblems) --
    // The `reason` of a bot_problematic_quests row: stable machine keys, one per
    // structural defect the controller can detect. Every *correct* skip - a
    // class/race variant of a flattened guide step group, content that is already
    // on the log or rewarded, a step that is merely travelling - is deliberately
    // absent: recording those would bury the real defects, and the table is meant
    // to stay a work list.
    /// Is \a npcEntry listed as a *starter* of \a questId (`creature_queststarter`)?
    ///
    /// The mirror of IsQuestEnderCreature on the accept side. The core hands a
    /// quest over at exactly these relations (`Creature::hasQuest`), so a candidate
    /// that has none for this quest can only be refused - which is what makes it
    /// worth checking before a candidate is preferred over the quest's real giver.
    /// ObjectMgr keeps only the entry -> quest direction for this table (the ender
    /// table has a reverse bounds accessor, the starter one does not), so the
    /// lookup walks the entry's own range. \a npcEntry 0 is never a starter.
    static bool IsQuestStarterCreature(uint32 questId, uint32 npcEntry)
    {
        if (!npcEntry)
            return false;

        QuestRelations* relations = sObjectMgr->GetCreatureQuestRelationMapHACK();
        if (!relations)
            return false;

        auto const range = relations->equal_range(npcEntry);
        for (auto itr = range.first; itr != range.second; ++itr)
            if (itr->second == questId)
                return true;

        return false;
    }

    /// Is \a npcEntry listed as an *ender* of \a questId (`creature_questender`)?
    ///
    /// The reward and the turn-in may only be driven at the quest's own source: the
    /// core's handler validates `hasInvolvedQuest` against exactly these loaded
    /// relations, so a source without one is refused no matter what, and a source
    /// that cannot succeed must not be picked. \a npcEntry 0 is never an ender.
    static bool IsQuestEnderCreature(uint32 questId, uint32 npcEntry)
    {
    if (!npcEntry)
        return false;

    for (auto const& entry : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        if (entry.second == npcEntry)
            return true;

    return false;
    }

    char const* const PROBLEM_QUEST_MISSING = "quest_missing";
    char const* const PROBLEM_NO_STARTER = "no_starter";
    char const* const PROBLEM_PREREQ_MISSING = "prereq_missing";
    char const* const PROBLEM_NOT_TAKEABLE = "not_takeable";
    char const* const PROBLEM_NO_ENDER = "no_ender";
    // A COMPLETE turn-in that failed MAX_TURNIN_TRIES times, by cause (checked in this order):
    char const* const PROBLEM_TURNIN_NOT_SPAWNED = "turnin_ender_not_spawned"; // no spawn of any ender entry
    char const* const PROBLEM_TURNIN_PHASE = "turnin_ender_phase";       // spawn near the bot, invisible to it (phasing)
    char const* const PROBLEM_TURNIN_DEAD = "turnin_ender_dead";         // ender found but dead
    char const* const PROBLEM_TURNIN_AWAY = "turnin_ender_away";         // alive, visible, out of interact range (patrol / wrong coords)
    char const* const PROBLEM_TURNIN_REJECTED = "turnin_rejected";       // present, alive, in range; the turn-in still failed

    /// Why a COMPLETE turn-in never succeeded (item 480). \a detail gets the ender entry, spawn and phases.
    char const* DiagnoseTurnInFailure(Player* bot, uint32 questId, std::string& detail)
    {
        std::vector<uint32> creatures, objects;
        for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
            creatures.push_back(e.second);
        for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
            objects.push_back(e.second);

        auto const list = [](std::vector<uint32> const& v) {
            std::string r;
            for (uint32 id : v) r += (r.empty() ? "" : ",") + std::to_string(id);
            return r.empty() ? std::string("none") : r;
        };
        detail = "creature enders " + list(creatures) + ", gameobject enders " + list(objects)
            + "; bot phases " + std::to_string(bot->GetPhaseShift().GetPhases().size()) + " map " + std::to_string(bot->GetMapId());

        // Spawn data: nearest spawn of any ender entry, on the bot's map or elsewhere.
        float nearest = -1.f;
        uint64 nearestSpawn = 0;
        uint32 nearestEntry = 0, nearestPhaseId = 0;
        uint32 spawns = 0;
        bool nearestIsGo = false;
        // Full spawn-store scans: acceptable, this runs once per quest at its give-up.
        auto const consider = [&](SpawnData const& d, bool isGo) {
            ++spawns;
            if (d.mapId != bot->GetMapId())
                return;
            float const dist = bot->GetExactDist(d.spawnPoint);
            if (nearest < 0.f || dist < nearest)
            {
                nearest = dist; nearestSpawn = d.spawnId; nearestEntry = d.id; nearestPhaseId = d.phaseId; nearestIsGo = isGo;
            }
        };
        for (auto const& [guid, d] : sObjectMgr->GetAllCreatureData())
            if (std::find(creatures.begin(), creatures.end(), d.id) != creatures.end())
                consider(d, false);
        for (auto const& [guid, d] : sObjectMgr->GetAllGameObjectData())
            if (std::find(objects.begin(), objects.end(), d.id) != objects.end())
                consider(d, true);

        if (!spawns)
            return PROBLEM_TURNIN_NOT_SPAWNED;

        detail += "; " + std::to_string(spawns) + " spawn(s)";
        if (nearest >= 0.f)
            detail += ", nearest entry " + std::to_string(nearestEntry) + " spawn " + std::to_string(nearestSpawn)
                + " " + std::to_string(uint32(nearest)) + " yd, spawn phaseId " + std::to_string(nearestPhaseId);

        for (uint32 entry : creatures)
        {
            // The live ender first, its corpse after: the `alive` argument matches one state only.
            Creature* c = bot->FindNearestCreature(entry, 150.f, true);
            if (!c)
                c = bot->FindNearestCreature(entry, 150.f, false);
            if (!c)
                continue;
            detail += "; found creature " + std::to_string(entry) + " " + c->GetGUID().ToString() + " at "
                + std::to_string(uint32(bot->GetExactDist(c))) + " yd";
            if (!c->IsAlive())
                return PROBLEM_TURNIN_DEAD;
            if (bot->GetExactDist(c) > 10.f)
                return PROBLEM_TURNIN_AWAY;
            return PROBLEM_TURNIN_REJECTED;
        }

        for (uint32 entry : objects)
        {
            GameObject* const go = bot->FindNearestGameObject(entry, 150.f);
            if (!go)
                continue;
            detail += "; found gameobject " + std::to_string(entry) + " " + go->GetGUID().ToString() + " at "
                + std::to_string(uint32(bot->GetExactDist(go))) + " yd";
            return bot->GetExactDist(go) > 10.f ? PROBLEM_TURNIN_AWAY : PROBLEM_TURNIN_REJECTED;
        }

        // A killed ender that has despawned has a pending respawn timer: dead, not phased out.
        if (nearest >= 0.f && nearest <= 150.f && nearestSpawn)
        {
            time_t const respawn = nearestIsGo ? bot->GetMap()->GetGORespawnTime(nearestSpawn)
                : bot->GetMap()->GetCreatureRespawnTime(nearestSpawn);
            if (respawn > GameTime::GetGameTime())
            {
                detail += "; nearest spawn respawns in " + std::to_string(int64(respawn - GameTime::GetGameTime())) + " s";
                return PROBLEM_TURNIN_DEAD;
            }
        }

        // Spawn data within reach but no creature in the bot's view: phased out.
        if (nearest >= 0.f && nearest <= 150.f)
            return PROBLEM_TURNIN_PHASE;

        detail += nearest < 0.f ? "; no spawn on the bot's map" : "; spawn farther than 150 yd";
        return PROBLEM_TURNIN_AWAY;
    }
    char const* const PROBLEM_NO_DROP_SOURCE = "no_drop_source";
    char const* const PROBLEM_OBJECTIVE_UNHANDLED = "objective_unhandled";
    char const* const PROBLEM_OBJECTIVE_NO_CREDIT = "objective_no_credit";
    char const* const PROBLEM_VEHICLE_NOT_SEATED = "vehicle_not_seated";   // item 904: ride spellclicks that never seat the bot
    /// A step's *target* could not be walked to within the travel budget
    /// (`Bot.Questing.TravelTimeout`, roadmap item 110). The step spent the
    /// travel clock of its own two budgets, so the interaction it never reached
    /// says nothing about whether the objective can be credited - which is why
    /// this is a key of its own rather than the `objective_no_credit` row a
    /// reachable-but-uncreditable objective earns. The `detail` names the target
    /// or the guide point it was walking to and the distance left.
    char const* const PROBLEM_OBJECTIVE_UNREACHABLE = "objective_unreachable";
    /// A step of this quest that the controller can never *act* on: an `objective`
    /// row with no coordinate, no NPC, no gameobject and no item, while the quest's
    /// remaining objective cannot be credited by anything in this world either (no
    /// spawn anywhere and no kill-credit mapping). The guide's own line for such a
    /// step is an interaction the compiled route does not carry - Zygor's
    /// `Begin the Mind Vision |invehicle` (quest 26773) is the shape: the marker is
    /// on a sibling line the compiler maps to a step of its own, so the step the bot
    /// lands on names the quest's objective and nothing it can do. The row says the
    /// step was never executable, which `objective_no_credit` (the objective's
    /// credit did not arrive) would misreport as an objective failure.
    char const* const PROBLEM_OBJECTIVE_STEP_UNACTIONABLE = "objective_step_unactionable";
    /// The core refused to hand a completed quest's reward over. The `detail` names
    /// the gate it stopped at (`DescribeRewardRejection`): the quest giver the core
    /// could not resolve or would not let the bot interact with, one that does not
    /// have the quest involved, the quest's own status, or `CanRewardQuest`. The
    /// handler's refusals are silent `return`s, so without this row a refused reward
    /// left no trace at all.
    char const* const PROBLEM_REWARD_REJECTED = "reward_rejected";
    char const* const PROBLEM_QUEST_DECLINED = "quest_declined";
    char const* const PROBLEM_QUEST_ITEM_MISSING = "quest_item_missing";
    /// A `cast` step whose spell cannot be cast or credited nothing: the `detail` is `CastStepSpell`'s
    /// reason (spell not known, no item-enchant ability for the main hand, the SpellCastResult, no credit).
    char const* const PROBLEM_CAST_STEP_FAILED = "cast_step_failed";
    /// Item 1021: a quest item used on its objective's target SELF_BUFF_MAX_FAILS times in a row with the core
    /// refusing the cast (the `detail` names the SpellCastResult, item and spell).
    char const* const PROBLEM_ITEM_USE_REFUSED = "item_use_refused";
    /// Item 1054: a self-buff `use` row (its complete condition is its item's own on-use aura) whose item was used
    /// SELF_BUFF_MAX_FAILS times without the aura, or whose step group has no point where the spell may be cast.
    char const* const PROBLEM_SELF_BUFF_FAILED = "self_buff_failed";
    char const* const PROBLEM_AREATRIGGER_STALE = "areatrigger_stale";
    // A kill / loot / talk target whose spawns are all in a non-default phase
    // (`creature.PhaseId`): the bot's phase-filtered searches cannot see it
    // unless the core puts the bot into that phase (a quest, spell_area,
    // phase_area or an aura) - so this key is recorded only while the bot holds
    // none of the spawns' phases. Bot code never adds a phase itself.
    char const* const PROBLEM_TARGET_PHASED = "target_phased";
    /// A hop the guide marks `|noway` (a flight, a portal or a boat covers it)
    /// for which the framework has no actionable mode: the work list for the
    /// travel modes still missing (portals, boats, scripted rides).
    char const* const PROBLEM_NO_TRAVEL_MODE = "no_travel_mode";
    /// A step whose content killed the bot DEATH_GIVEUP_COUNT times (roadmap item
    /// 90) with no objective progress in between: the corpse-recovery layer revives
    /// the bot at full health a few seconds later, so the step's objective never
    /// credits and the route never moves. The `detail` carries the death count. The
    /// row is the work list for steps a bot of its level cannot survive (the content
    /// above its band, an elite it cannot out-damage, a spawn point an AoE covers),
    /// which a level/gear or spawn-side fix can address; the bot itself moves on.
    char const* const PROBLEM_STEP_KILLS_BOT = "step_kills_bot";
    /// Item 813: a grab_and_go step the bot broke off `Bot.Target.Grab.MaxBreakOffs` times (an attacker
    /// above `Bot.Target.MaxLevelAbove`, or an elite other than the step's objective while solo, came at it before the grab). The `detail`
    /// carries the break-off count and the strongest attacker's level difference.
    char const* const PROBLEM_STEP_BREAK_OFFS = "step_break_offs";
    /// A step whose *target creatures* the core resolves to a level above the bot
    /// (roadmap item 101's step guard): the step is refused before the bot engages
    /// it, so the death counter never has to give it up. It is the per-step half
    /// of the route-content check (item 97), which can only see a *guide's* band -
    /// a guide whose head is at the bot's level can still end in content above it,
    /// because the guides are zone-wide (Duskwood's 10..30 band is one band for
    /// the whole zone, and a Chronie Time viewer's own record widens it further).
    /// The `detail` carries the bot level, the target level and the configured
    /// delta. Unlike `step_kills_bot` this is not "the bot died here": it is the
    /// guard firing, and a row for content the bot may well be able to do later.
    char const* const PROBLEM_STEP_TARGET_TOO_HIGH = "step_target_too_high";
    /// The accept step's giver was in range, the bot drove the core's own accept
    /// handler at it, and the core still refused - so the quest never entered the log
    /// even though there was nowhere left to walk. The handler's refusals are silent
    /// `return`s (`WorldSession::HandleQuestgiverAcceptQuestOpcode`), and the step
    /// used to spend its whole budget retrying them and then skip the quest with
    /// nothing written; the `detail` names the gate that refused it through
    /// `ExplainAcceptFailure`, exactly like `reward_rejected` does for a refused
    /// reward. A quest whose accept fails this way is invisible to the ledger
    /// otherwise - the defect class roadmap item 122's second finding is about.
    char const* const PROBLEM_ACCEPT_REFUSED = "accept_refused";
    /// The accept step spent its whole *travel* budget walking to its giver and never
    /// came into range of it, so the quest never entered the log (Twilight Highlands'
    /// 28597: the bot's route resumed at the step while the bot stood 7 680 yd away,
    /// and the giver's own spawn is the walk target). The `detail` names the giver,
    /// where it is, how far away it was and the phases its spawns live in. Distinct
    /// from `accept_refused`, which is the in-range refusal: this one never reached
    /// the handler at all.
    char const* const PROBLEM_ACCEPT_UNREACHED = "accept_unreached";
    /// The log is full and every quest on it is one this route still needs (roadmap item 125):
    /// the accept was refused by the handler's *last* gate - `Player::CanAddQuest` ->
    /// `SatisfyQuestLog` - after the giver was reached and `CanTakeQuest` passed, and the sweep
    /// that abandons what the route has given up on (`FreeQuestLogSlot`) found nothing it may
    /// drop. Distinct from `accept_refused` on purpose: this one is not a defect of the quest's
    /// data but the route wanting more quests than `MAX_QUEST_LOG_SIZE` (35) can hold, and the
    /// `detail` names both the occupancy and the rule the sweep applied before giving up. The
    /// step is skipped instead of standing at the giver for its whole interaction budget.
    char const* const PROBLEM_QUEST_LOG_FULL = "quest_log_full";

    /// Item 775: a level grind (a `ding` gate, or a step whose target is above the bot) - one
    /// row per grind, so how often bots have to grind is countable; and the grind that found
    /// no killable mob within `Bot.Questing.GrindRadius` or spent `Bot.Questing.GrindBudget`.
    char const* const PROBLEM_LEVEL_GRIND = "level_grind";
    char const* const PROBLEM_LEVEL_GRIND_FAILED = "level_grind_failed";
    /// Item 775: the stop reasons of plain step skips that had no ledger reason of their own.
    char const* const STOP_NO_HANDLER = "no_handler";
    char const* const STOP_GOTO_UNRESOLVED = "goto_unresolved";
    char const* const STOP_TALK_NO_NPC = "talk_no_npc";
    char const* const STOP_NO_COORDINATE = "no_coordinate";
    char const* const STOP_STEP_TIMEOUT = "step_timeout";
    char const* const STOP_TRAVEL_TIMEOUT = "travel_timeout";
    char const* const STOP_KILL_NO_TARGET = "kill_no_target";
    char const* const STOP_INTERACTION_NO_CREDIT = "interaction_no_credit";
    /// Item 799: a scripted event sent twice without its end signal (DoScriptedEvent).
    char const* const STOP_SCRIPTED_EVENT_TIMEOUT = "scripted_event_timeout";
    char const* const STOP_HOME_NO_INNKEEPER = "home_no_innkeeper";
    char const* const STOP_CLICK_NO_GAMEOBJECT = "click_no_gameobject";
    char const* const STOP_DING_NO_LEVEL = "ding_no_level";
    char const* const STOP_USE_NO_TARGET = "use_no_target";
    /// The grind's radius (yd) and budget (minutes) defaults - `Bot.Questing.GrindRadius` /
    /// `Bot.Questing.GrindBudget`.
    constexpr float GRIND_RADIUS_DEFAULT = 100.0f;
    constexpr uint32 GRIND_BUDGET_MIN_DEFAULT = 30;
    /// How long the grind may find no killable mob (all dead, respawning) before that is the
    /// `level_grind_failed` stop.
    constexpr uint32 GRIND_NO_MOB_GRACE_MS = 60 * IN_MILLISECONDS;

    /// Why `Player::CanTakeQuest(quest, false)` rejected \a quest for \a bot,
    /// reduced to what the ledger cares about. The compiler flattens the guide's
    /// conditionals, so one step group holds one `accept` per class/race variant:
    /// a variant this bot is not meant to take is a *correct* skip, while a
    /// missing prerequisite is the head of a chain that silently cascades into
    /// every step behind it (the defect that wedged the Goldshire chain).
    /// Mirrors the gates DescribeTakeQuestGates lists, in the same precedence - a
    /// variant skip wins, because it says nothing about the quest's data.
    ///
    /// An unsatisfied prerequisite chain that reaches a quest outside the bot's race or
    /// class (its mask excludes the bot, `NeverOfferedPrerequisiteHead`) is a variant
    /// skip; any other unsatisfied prerequisite is `Prerequisite`.
    enum class TakeQuestFailure
    {
        Variant,        // correct skip: not this bot's class, race or level band
        Prerequisite,   // a PrevQuestID / breadcrumb target / dependent previous quest (NextQuestID) the bot lacks
        Structural,     // correct skip: a failing positive exclusive group (whatever else fails), or every
                        // inspected gate passes and the core still refuses it (a cooldown)
        Other           // reputation, skill, condition, disables, ... - a defect
    };

    /// The quest \a quest is blocked on - its `PrevQuestID`, the breadcrumb target or a dependent
    /// previous quest (`NextQuestID`, `GetBlockingDependentPrevious`) that is not
    /// satisfied for \a bot - or 0 when none blocks it. Used both to classify an accept failure
    /// and to cascade a give-up to the successors of a quest this route abandoned. \a route and
    /// \a beforeStep pick among the dependent previous quests (`GetBlockingDependentPrevious`).
    uint32 GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route = nullptr,
        uint32 beforeStep = UINT32_MAX)
    {
        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);

            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                return prevId;
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                return targetId;
        }

        return GetBlockingDependentPrevious(bot, quest, route, beforeStep);
    }

    TakeQuestFailure ClassifyTakeQuestFailure(Player* bot, Quest const* quest)
    {
        uint32 const reqClass = quest->GetAllowableClasses();
        if (reqClass && !(reqClass & bot->GetClassMask()))
            return TakeQuestFailure::Variant;

        if (!quest->GetAllowableRaces().HasRace(bot->GetRace()))
            return TakeQuestFailure::Variant;

        if (bot->GetLevel() < bot->GetQuestMinLevel(quest))
            return TakeQuestFailure::Variant;
        if (quest->GetMaxLevel() && bot->GetLevel() > quest->GetMaxLevel())
            return TakeQuestFailure::Variant;

        // A positive exclusive group another member of which the bot holds or was rewarded is structural
        // whatever other gate also fails (item 895).
        if (!bot->SatisfyQuestExclusiveGroup(quest, false))
            return TakeQuestFailure::Structural;

        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                return NeverOfferedPrerequisiteHead(bot, quest) ? TakeQuestFailure::Variant
                                                                : TakeQuestFailure::Prerequisite;
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                return TakeQuestFailure::Prerequisite;
        }

        // A dependent previous quest (a quest whose NextQuestID is this one) the bot lacks: a prerequisite
        // the route can walk back to, or - when every member is one the bot can never be offered - another
        // race's or class's variant, as for a PrevQuestID chain.
        if (!bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return GetBlockingDependentPrevious(bot, quest) ? TakeQuestFailure::Prerequisite
                                                            : TakeQuestFailure::Variant;

        // Nothing this function inspects is failing, so the core's refusal - if there is one - is
        // structural (an exclusive group, a cooldown) and a bot is right to skip
        // the quest rather than to treat it as broken data.
        bool noGateFailed = false;
        DescribeTakeQuestGates(bot, quest, &noGateFailed);
        if (noGateFailed && !bot->CanTakeQuest(quest, false))
            return TakeQuestFailure::Structural;

        return TakeQuestFailure::Other;
    }

    /// True when \a questId is still on the log and has an incomplete objective a
    /// quest item could be used on (a MONSTER or GAMEOBJECT objective). Whether
    /// the bot actually carries such an item is a separate question - see
    /// BotQuestMgr::HasIncompleteQuestItemObjective.
    bool HasIncompleteInteractionObjective(Player* bot, uint32 questId)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }

    /// The incomplete objectives of \a questId whose *type* the controller cannot
    /// credit at all, as human-readable text. Empty when every remaining
    /// objective is of a type it does handle (MONSTER, ITEM, GAMEOBJECT, TALKTO,
    /// AREATRIGGER, ...), i.e. when a step that burned its budget did so for
    /// another reason.
    ///
    /// GAMEOBJECT and TALKTO left this list when they got their handlers
    /// (CreditGameObjectObjective / CreditTalkToObjective): a step that reaches
    /// the gameobject/NPC and credits the objective is no longer a defect, so
    /// what remains here is the objective types with *no* handler at all.
    std::string DescribeUnhandledObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return std::string();

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not a bot-side gap and not readable either (see
            // GetQuestObjectiveTotal): the core fills it from the PART_OF_PROGRESS_BAR objectives
            // and `CanCompleteQuest` is the derived answer, so it is reported - never credited.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                if (!bot->CanCompleteQuest(questId))
                {
                    if (!result.empty())
                        result += "; ";
                    result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                        + " is not full: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR";
                }
                continue;
            }

            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            // Neither type below is a bot-side gap, so the detail states what the
            // *core* is waiting for instead of claiming "no handler": both are
            // credited by the core itself from the data underneath them, and the
            // ledger's job is to name which of those did not complete.
            if (objective.Type == QUEST_OBJECTIVE_CRITERIA_TREE)
            {
                // The tree's criteria are evaluated by CriteriaHandler (the bot's
                // own kills/loot/talk/explore advance them) and
                // QuestObjectiveCriteriaMgr::CompletedObjective then calls
                // Player::KillCreditCriteriaTreeObjective. Which criterion of the
                // tree is missing is what to look up in the client data.
                if (!result.empty())
                    result += "; ";
                result += "CRITERIA_TREE objective " + std::to_string(objective.ID)
                    + " (criteria tree " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core credits it from the tree, so a criterion of that tree did not complete (no bot-side credit path, by design)";
                continue;
            }

            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                // The bar is the core's own aggregate over the objectives flagged
                // QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR
                // (Player::IsQuestObjectiveProgressBarComplete, consulted by both the
                // credit path and CanCompleteQuest).
                if (!result.empty())
                    result += "; ";
                result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                    + " (OBJECTID " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR, so one of those did not complete (no bot-side credit path, by design)";
            }
        }

        return result;
    }

    /// The `no_starter` detail: nothing at all starts this quest. A
    /// gameobject-only starter (a wanted poster, a corpse) is handled by DoAccept
    /// now (patch 0052); it only reaches the ledger when the core refuses the
    /// interaction, and then DescribeGameObjectQuestSource names the reason.
    std::string DescribeMissingStarter(uint32 questId)
    {
        return "quest " + std::to_string(questId)
            + ": no creature_queststarter row, no gameobject_queststarter row and no item whose"
              " StartQuestID is this quest";
    }

    /// The `no_ender` detail, as DescribeMissingStarter for the turn-in side.
    std::string DescribeMissingEnder(uint32 questId)
    {
        return "quest " + std::to_string(questId)
            + ": no creature_questender row and no gameobject_questender row";
    }

    /// The `no_starter` detail for a gameobject quest source the core refused to
    /// use. A player can only use a gameobject as a quest giver when it is a
    /// QUESTGIVER, or a GOOBER with no page and no gossip that has quest relations
    /// (`Player::CanInteractWithQuestGiver` -> `GameObject::IsQuestGiverObject`,
    /// `ObjectMgr::IsQuestGiverGameObject`), so a type outside that rule is the
    /// reason and belongs in the detail: such a row stays on the triage list,
    /// because the core's own interaction rule is what blocks it (a human hits
    /// the same wall).
    ///
    /// The reward path used to build its detail with this too, as a `no_ender` row -
    /// which was wrong by construction: reaching it means the gameobject *is* the
    /// ender (`gameobject_questender`) and the core refused the transfer, which is
    /// what `DescribeRewardRejection` names now.
    std::string DescribeGameObjectQuestSource(char const* table, uint32 entry)
    {
        uint32 type = 0;
        if (GameObjectTemplate const* goTemplate = sObjectMgr->GetGameObjectTemplate(entry))
            type = goTemplate->type;

        std::string detail = std::string("only a ") + table + " row (gameobject entry "
            + std::to_string(entry) + ", type " + std::to_string(type);
        if (!sObjectMgr->IsQuestGiverGameObject(sObjectMgr->GetGameObjectTemplate(entry)))
            detail += " - not QUESTGIVER nor a GOOBER without page or gossip, so the core refuses the interaction";
        return detail + ")";
    }

    /// The name of a quest source (a creature or a gameobject) for the diagnostics:
    /// `Object` is only the guid/type base and has no name of its own.
    std::string DescribeQuestSourceName(Object* source)
    {
        if (Creature* creature = source->ToCreature())
            return creature->GetName();
        if (GameObject* go = source->ToGameObject())
            return go->GetName();

        return std::string();
    }

    /// The observable state behind `Player::CanInteractWithQuestGiver` saying no
    /// for \a source. The gate is the core's own call; this only lists the
    /// conditions that call tests, in its order, so a ledger row can name *which*
    /// of them is not met (a creature that is dead or in combat, one whose faction
    /// the bot may not interact with, an out-of-range gameobject) instead of "the
    /// interaction was refused".
    std::string DescribeQuestGiverInteraction(Player* bot, Object* source)
    {
        std::string facts;

        if (Creature* creature = source->ToCreature())
            facts = std::to_string(uint32(bot->GetDistance(creature))) + " yd away, "
                + (creature->IsAlive() ? "alive" : "dead")
                + (creature->IsInCombat() ? ", in combat" : ", out of combat")
                + (creature->GetCharmerGUID().IsEmpty() ? "" : ", charmed")
                + ", npcflag " + std::to_string(uint32(creature->GetNpcFlags()))
                + ", reaction " + std::to_string(uint32(creature->GetReactionTo(bot)));
        else if (GameObject* go = source->ToGameObject())
        {
            float const adjusted = bot->GetDistance(go);
            float const exact = bot->GetExactDist(go);
            facts = std::to_string(uint32(adjusted)) + " yd away";
            if (exact - adjusted > 0.5f)
                facts += " (the controller's reach-adjusted number: the core measures positions, "
                    + std::to_string(uint32(exact)) + " yd)";
            facts += ", gameobject type " + std::to_string(uint32(go->GetGoType()));

            // Name *which* condition of Player::CanInteractWithQuestGiver refused
            // the interaction, in the core's own order. The distance alone is not
            // the answer and it is what hid this bucket: the controller reports a
            // *reach-adjusted* distance, while for a gameobject the core asks
            // whether the bot's position is inside the display box expanded by the
            // interaction distance (GameObject::IsAtInteractDistance) - and that
            // distance is the QUESTGIVER's 5.56 yd only until
            // GameObject::GetSpellForLock replaces it with the range of a spell
            // *this bot knows* whose OPEN_LOCK effect matches the gameobject's
            // lock. Live (quest 26753, roadmap item 111): the Lightforged Arch's
            // lock 43 matches a kneeling-open spell of the bot's, the bot stands
            // on the crypt roof 5 yd above the arch, and the controller's own
            // "3 yd" is inside a box the core no longer accepts.
            if (go->GetGOInfo()->IconName == "Point")
                facts += " (a Point-icon gameobject, which the core never lets a player interact with)";
            else if (!go->IsQuestGiverObject())
                facts += " (not QUESTGIVER nor a GOOBER without page or gossip, so the core never lets a player use it as a quest giver)";
            else if (!go->IsInMap(bot))
                facts += " (the gameobject is not on the bot's map)";
            else if (!bot->InSamePhase(go))
                facts += " (the gameobject is in another phase: the bot's phase set does not contain it)";
            else if (!go->IsAtInteractDistance(bot))
            {
                SpellInfo const* const lockSpell = go->GetSpellForLock(bot);
                facts += " (the bot is outside the core's interact volume for it: the display box plus ";
                if (lockSpell)
                    facts += std::to_string(lockSpell->GetMaxRange(lockSpell->IsPositive()))
                        + " yd, the range of spell " + std::to_string(lockSpell->Id)
                        + " which this bot knows and which matches the gameobject's lock - not the QUESTGIVER's "
                        + std::to_string(go->GetInteractionDistance()) + " yd";
                else
                    facts += std::to_string(go->GetInteractionDistance()) + " yd";
                facts += "; the bot is at z " + std::to_string(bot->GetPositionZ())
                    + ", the gameobject at z " + std::to_string(go->GetPositionZ()) + ")";
            }
        }
        else
            facts = "not a creature or a gameobject";

        if (!bot->IsInWorld())
            facts += ", the bot is not in the world";
        if (bot->IsInFlight())
            facts += ", the bot is on a flight";

        return facts;
    }

    /// The first reward item `Player::CanRewardQuest(quest, LootItemType::Item,
    /// rewardId, ...)` cannot hand over, with the core's own `CanStoreNewItem`
    /// verdict for it (`ItemId` 0 = no item the diagnostic can replay explains the
    /// refusal, i.e. the package branch the core only walks for a package item that
    /// matches the reward id).
    struct RewardStorageFailure
    {
        uint32 ItemId = 0;
        uint32 Count = 0;
        InventoryResult Result = EQUIP_ERR_OK;
    };

    /// Replays the storage half of the core's reward gate: the chosen choice item,
    /// then the quest's fixed reward items, exactly the list `CanRewardQuest` walks,
    /// so the item this names is one the core really tried.
    ///
    /// The core's gate answers with a bare bool, and the ledger used to turn that
    /// into "no room in the bags, or a unique-copy/currency limit" - which hid the
    /// two cases that are *not* about room: an item the item store does not have
    /// (no vendor sale frees a slot for it) and a unique copy the bot already
    /// carries. The loot path names its own refusal with the same words for the same
    /// reason (`BotLootMgr`: a stalled loot item read as "no room" when it was
    /// absent from the item store).
    RewardStorageFailure FindRewardStorageFailure(Player* bot, Quest const* quest, uint32 choiceItemId)
    {
        RewardStorageFailure failure;
        ItemPosCountVec dest;

        auto storeFailed = [&](uint32 itemId, uint32 count) -> bool
        {
            InventoryResult const result = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count);
            if (result == EQUIP_ERR_OK)
                return false;

            failure.ItemId = itemId;
            failure.Count = count;
            failure.Result = result;
            return true;
        };

        for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
            if (quest->RewardChoiceItemId[i] && quest->RewardChoiceItemType[i] == LootItemType::Item
                && quest->RewardChoiceItemId[i] == choiceItemId
                && storeFailed(quest->RewardChoiceItemId[i], quest->RewardChoiceItemCount[i]))
                return failure;

        // A package pick is not one of the quest's choice rows: the stack size is the package row's.
        if (choiceItemId && quest->GetQuestPackageID())
        {
            bool isChoiceRow = false;
            for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
                if (quest->RewardChoiceItemId[i] == choiceItemId)
                    isChoiceRow = true;

            if (!isChoiceRow)
                for (auto const* rows : { sDB2Manager.GetQuestPackageItems(quest->GetQuestPackageID()),
                        sDB2Manager.GetQuestPackageItemsFallback(quest->GetQuestPackageID()) })
                    if (rows)
                        for (QuestPackageItemEntry const* row : *rows)
                            if (uint32(row->ItemID) == choiceItemId
                                && storeFailed(choiceItemId, uint32(std::max<int32>(row->ItemQuantity, 1))))
                                return failure;
        }

        for (uint32 i = 0; i < quest->GetRewItemsCount(); ++i)
            if (quest->RewardItemId[i] && storeFailed(quest->RewardItemId[i], quest->RewardItemCount[i]))
                return failure;

        return failure;
    }

    /// The `detail` wording for a storage failure (`FindRewardStorageFailure`):
    /// the reason, the item it applies to, and the core's own result number.
    std::string DescribeRewardStorageFailure(RewardStorageFailure const& failure)
    {
        char const* reason = "the core refused to store it";
        switch (failure.Result)
        {
            case EQUIP_ERR_INV_FULL:          reason = "no free inventory slot"; break;
            case EQUIP_ERR_ITEM_NOT_FOUND:    reason = "the item is not in the item store"; break;
            case EQUIP_ERR_ITEM_MAX_COUNT:
            case EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED_IS:
                                              reason = "the bot already carries as many as it may"; break;
            default: break;
        }

        return std::string(reason) + " for reward item " + std::to_string(failure.ItemId)
            + " x" + std::to_string(failure.Count) + " (the core's CanStoreNewItem returned "
            + std::to_string(uint32(failure.Result)) + ")";
    }

    /// Which gate of `WorldSession::HandleQuestgiverChooseRewardOpcode` refused to
    /// reward \a questId from \a sourceGuid, by name.
    ///
    /// `SendQuestReward` can only observe "the quest is not rewarded", and the
    /// handler's refusals are mostly silent `return`s - the core logs nothing at
    /// all - so a refused reward used to leave no trace: quest 35 ("Further
    /// Concerns") sat COMPLETE and un-rewarded on five characters whose only
    /// diagnostic was a `CanRewardQuest=true` line. This walks the handler's gates
    /// in its order and calls the *same* predicates it calls
    /// (`Object::hasInvolvedQuest`, `Player::CanInteractWithQuestGiver`,
    /// `Player::CanSeeStartQuest`, `Player::CanRewardQuest`), all of them
    /// side-effect free with the handler's own `msg` flag left false, so the ledger
    /// row names the gate instead of repeating that the reward was refused.
    ///
    /// \a sentChoiceItemId is the reward choice `SendQuestReward` put in the packet
    /// (0 = none, which is also the packet's own default), so the handler's
    /// item-validity gate can be replayed without re-running the reward picker
    /// (which builds and scores items). That picker only ever returns an index whose
    /// id is one of the quest's ITEM choices, so the packet's LootItemType is always
    /// `Item` - the type the storage gate below is replayed with.
    std::string DescribeRewardRejection(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32 sentChoiceItemId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return "no quest_template row for quest " + std::to_string(questId);

        // 1. the handler validates the packet's reward choice before anything else
        if (sentChoiceItemId)
        {
            bool valid = false;
            for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
                if (quest->RewardChoiceItemId[i] == sentChoiceItemId)
                    valid = true;

            // a quest-package item the core would accept (the handler's second gate)
            if (!valid && quest->GetQuestPackageID())
            {
                auto const* items = sDB2Manager.GetQuestPackageItems(quest->GetQuestPackageID());
                if (items)
                    for (QuestPackageItemEntry const* qpi : *items)
                        if (uint32(qpi->ItemID) == sentChoiceItemId && bot->CanSelectQuestPackageItem(qpi))
                            valid = true;
                if (!valid)
                    if (auto const* fb = sDB2Manager.GetQuestPackageItemsFallback(quest->GetQuestPackageID()))
                        for (QuestPackageItemEntry const* qpi : *fb)
                            if (uint32(qpi->ItemID) == sentChoiceItemId)
                                valid = true;
            }

            if (!valid)
                return "the chosen reward " + std::to_string(sentChoiceItemId)
                    + " is not one of the quest's reward choices";
        }

        // 2. the quest giver: resolved by guid, involved in the quest, interactable.
        //    The core skips all of this for an auto-complete quest (`object =
        //    _player`), so this does too.
        if (!quest->HasFlag(QUEST_FLAGS_AUTO_COMPLETE))
        {
            Object* source = ObjectAccessor::GetObjectByTypeMask(*bot, sourceGuid, TYPEMASK_UNIT | TYPEMASK_GAMEOBJECT);
            if (!source)
                return "the reward source " + sourceGuid.ToString()
                    + " is not a creature or gameobject the bot can see any more";

            if (!source->hasInvolvedQuest(questId))
            {
                std::string detail = "the reward source '" + DescribeQuestSourceName(source) + "' ("
                    + sourceGuid.ToString() + ") does not have quest " + std::to_string(questId)
                    + " involved (no creature_questender / gameobject_questender row for it)";
                if (Creature* creature = source->ToCreature())
                    if (creature->hasQuest(questId))
                        detail += "; it is that quest's starter, so the controller picked the wrong source for the turn-in";
                return detail;
            }

            if (!bot->CanInteractWithQuestGiver(source))
                return "the core refuses the interaction with '" + DescribeQuestSourceName(source) + "' ("
                    + DescribeQuestGiverInteraction(bot, source) + ")";
        }

        // 3. the quest's own state, as the handler checks it before the reward
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (!bot->CanSeeStartQuest(quest) && status == QUEST_STATUS_NONE)
            return "the bot cannot see the start of the quest and the quest is not on its log";

        if (status != QUEST_STATUS_COMPLETE && !quest->IsTurnIn())
            return std::string("the quest is ") + QuestStatusName(status)
                + " on the bot's log (the core rewards only a completed quest, and this is not a turn-in quest)";

        // 4. `CanRewardQuest`, in the handler's two steps: may the quest be rewarded
        //    at all, and can the chosen reward be handed out (the second one names
        //    the reward item and the core's own storage result)
        if (!bot->CanRewardQuest(quest, false))
            return "CanRewardQuest=false (the core's own reward gate: the quest is not complete for it, a "
                "day/week/month/seasonal cooldown is active, a level/skill/reputation requirement is no longer "
                "met, or an objective item is no longer in the bags) [status " + std::to_string(uint32(bot->GetQuestStatus(quest->GetQuestId())))
                + ", day " + std::to_string(bot->SatisfyQuestDay(quest, false)) + ", week " + std::to_string(bot->SatisfyQuestWeek(quest, false))
                + ", month " + std::to_string(bot->SatisfyQuestMonth(quest, false)) + ", seasonal " + std::to_string(bot->SatisfyQuestSeasonal(quest, false))
                + ", level " + std::to_string(bot->SatisfyQuestLevel(quest, false)) + ", skill " + std::to_string(bot->SatisfyQuestSkill(quest, false))
                + ", rep " + std::to_string(bot->SatisfyQuestReputation(quest, false)) + ", rewarded " + std::to_string(bot->GetQuestRewardStatus(quest->GetQuestId())) + "]";

        if (!bot->CanRewardQuest(quest, LootItemType::Item, sentChoiceItemId, false))
        {
            RewardStorageFailure const failure = FindRewardStorageFailure(bot, quest, sentChoiceItemId);
            return "the reward cannot be handed out: " + (failure.ItemId
                ? DescribeRewardStorageFailure(failure)
                : std::string("the core's storage gate refused it and no reward item the diagnostic replays explains it"));
        }

        // Nothing in the handler's path refuses it and the quest is still not
        // rewarded: say exactly that instead of guessing a gate.
        return std::string("no gate this diagnostic knows refused it (status ") + QuestStatusName(status)
            + ", CanRewardQuest=true)";
    }

    /// Send `CMSG_QUEST_GIVER_CHOOSE_REWARD` for \a questId to \a sourceGuid - a
    /// creature or a gameobject, the core resolves either through
    /// TYPEMASK_UNIT | TYPEMASK_GAMEOBJECT. Without a client there is nobody to
    /// pick a reward, so `PickBestQuestReward` takes Zygor's choice for a human
    /// (an upgrade, else the choice that sells for the most money) and the reason
    /// is logged; a quest with no item choice sends an empty choice, which the
    /// handler accepts.
    ///
    /// Shared by DoTurnIn and UseGameObjectQuestSource so the reward rule has one
    /// implementation.
    ///
    /// \a sentChoiceItemId receives the reward choice the packet carried (0 = none),
    /// which is what `DescribeRewardRejection` needs to replay the handler's gates
    /// against the exact packet that was refused.
    /// `Guide.quest.reward_picked` is written once the core has rewarded the quest
    /// (before the equip pass, so the event order is pick, equip, the caller's
    /// `turned_in`); a call the core refuses writes none, so a refused turn-in that
    /// is retried every tick does not log a pick per tick.
    /// @return true when the core rewarded the quest.
    bool SendQuestReward(Player* bot, ObjectGuid sourceGuid, uint32 questId, uint32* sentChoiceItemId = nullptr, EvSpan span = EvSpan())
    {
        WorldPackets::Quest::QuestGiverChooseReward packet((WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)));
        packet.QuestGiverGUID = sourceGuid;
        packet.QuestID = int32(questId);

        uint32 choiceItemId = 0;
        BotRewardPick pick;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (quest)
        {
            // A socket-less bot never sees the reward list, so the gear advisor
            // picks Zygor's way: the biggest upgrade, else the choice that sells
            // for the most money (see `PickBestQuestReward`). The reason is logged
            // with the pick so a taken reward says *why* it was taken.
            pick = sBotGearMgr->PickBestQuestReward(bot, questId);
            if (pick.ItemId)
            {
                packet.Choice.LootItemType = pick.ItemType;
                packet.Choice.Item.ItemID = int32(pick.ItemId);
                choiceItemId = pick.ItemId;
            }
        }

        if (sentChoiceItemId)
            *sentChoiceItemId = choiceItemId;

        // Written only once the core has rewarded the quest, before the equip pass.
        auto const rewarded = [&]()
        {
            if (quest && pick.ItemId)
            {
                BotEvent ev("Guide", "quest", "reward_picked");
                ev.Bot(bot).Span(span.Attempt, span.Trip)
                    .Int("step", span.Step)
                    .UInt("quest", questId).UInt("item", pick.ItemId).Int("choice", pick.PackageId ? -1 : int64(pick.Index))
                    .UInt("of", quest->GetRewChoiceItemsCount()).UInt("package", pick.PackageId).Str("why", pick.Reason).Emit();
            }
            sBotGearMgr->TryEquipUpgrades(bot);
            return true;
        };

        bot->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_REWARDED)
        {
            // Only loot ticks ran the equip pass, so a reward upgrade sat in the bags until some later
            // drop (item 511 staging: Furybot kept the picked 55948 unequipped).
            return rewarded();
        }

        // A reward the core will not hand out because the bags are full is the
        // framework's to fix: a human vendors the junk and asks again. The loot path
        // already does that (`BotLootMgr::SellSurplus`, which never sells what the
        // gear advisor would wear or grow into, nor a quest/key item, heirloom or
        // bag) and `BotAI` sweeps with it periodically, but the reward path did not -
        // so a bot whose backpack filled up while questing left the quest COMPLETE
        // and every successor behind it blocked (live: quest 26356 "Captain Sanders'
        // Hidden Treasure" refused on the storage gate; reproduced in
        // `slice-precheck` with a full bag). Only *room* can be made this way: a
        // unique copy the bot already carries, or an item the item store does not
        // have, is not what a vendor sale frees - those stay in the ledger, named.
        if (quest && bot->CanRewardQuest(quest, false))
        {
            RewardStorageFailure const failure = FindRewardStorageFailure(bot, quest, choiceItemId);
            if (failure.ItemId && (failure.Result == EQUIP_ERR_INV_FULL
                || failure.Result == EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED_IS))
            {
                // The sale is the `Items.sell.sold` event (why=quest_reward).
                if (sBotLootMgr->SellSurplus(bot, "quest_reward"))
                    bot->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
            }
        }

        if (bot->GetQuestStatus(questId) != QUEST_STATUS_REWARDED)
            return false;

        return rewarded();
    }

    // ---- item 464: in-memory reverse indexes over the loaded loot stores ----------
    //
    // Every cache below used to run a synchronous `WorldDatabase.Query` per key, from
    // whichever map thread asked first, while holding the cache's mutex. The data is
    // already in memory (the LootStores, the ObjectMgr quest-item maps, the creature
    // templates), so each index is now built whole, once, on first use (a function-
    // static initialiser: thread-safe, and the build happens before any cache mutex is
    // taken) and answers every later key without touching the database.
    //
    // The in-memory rows are the rows the loaders accepted: `LootStoreItem::IsValid`
    // drops a row with MinCount 0, a nonexistent item/currency, a zero chance
    // outside a group, a chance under 0.0001, MaxCount < MinCount, or a reference
    // with zero chance. A row the SQL tables hold but the loader rejects therefore no
    // longer counts as a source - it could never have dropped anyway.

    struct BotLootSourceSet
    {
        std::vector<uint32> All;        ///< loot ids with a matching row
        std::vector<uint32> NoQuest;    ///< the same, rows with QuestRequired = 0 only
    };

    struct BotLootStoreIndex
    {
        std::unordered_map<uint32, BotLootSourceSet> Direct;   ///< item id -> loot ids holding an item row of it
        std::unordered_map<uint32, BotLootSourceSet> ViaRef;   ///< reference id -> loot ids holding a reference row to it
    };

    void SortUnique(std::vector<uint32>& v)
    {
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
    }

    BotLootStoreIndex BuildBotLootStoreIndex(LootStore const& store)
    {
        BotLootStoreIndex built;
        store.ForEachTemplate([&](uint32 lootId, LootTemplate const& tmpl)
        {
            tmpl.ForEachStoreItem([&](LootStoreItem const& row)
            {
                BotLootSourceSet* set = nullptr;
                if (row.type == LootStoreItem::Type::Item)
                    set = &built.Direct[row.itemid];
                else if (row.type == LootStoreItem::Type::Reference)
                    set = &built.ViaRef[row.itemid];
                else
                    return;
                set->All.push_back(lootId);
                if (!row.needs_quest)
                    set->NoQuest.push_back(lootId);
            });
        });
        for (auto* map : { &built.Direct, &built.ViaRef })
            for (auto& pair : *map)
            {
                SortUnique(pair.second.All);
                SortUnique(pair.second.NoQuest);
            }
        return built;
    }

    BotLootStoreIndex const& GetCreatureLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Creature);
            BotEvent("Debug", "startup", "creature_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    BotLootStoreIndex const& GetGameObjectLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Gameobject);
            BotEvent("Debug", "startup", "gameobject_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// `reference_loot_template`, indexed both ways a source lookup reads it.
    struct BotReferenceIndex
    {
        std::unordered_map<uint32, std::vector<uint32>> ItemToRefs;   ///< item id -> reference ids holding an item row of it
        std::unordered_map<uint32, std::vector<uint32>> RefToRefs;    ///< reference id R -> reference ids holding a reference row whose Item is R
    };

    BotReferenceIndex const& GetReferenceLootIndex()
    {
        static BotReferenceIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotReferenceIndex built;
            LootTemplates_Reference.ForEachTemplate([&](uint32 refId, LootTemplate const& tmpl)
            {
                tmpl.ForEachStoreItem([&](LootStoreItem const& row)
                {
                    if (row.type == LootStoreItem::Type::Item)
                        built.ItemToRefs[row.itemid].push_back(refId);
                    else if (row.type == LootStoreItem::Type::Reference)
                        built.RefToRefs[row.itemid].push_back(refId);
                });
            });
            for (auto* map : { &built.ItemToRefs, &built.RefToRefs })
                for (auto& pair : *map)
                    SortUnique(pair.second);
            BotEvent("Debug", "startup", "reference_loot_index").By("framework").UInt("items", built.ItemToRefs.size()).UInt("references", built.RefToRefs.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The loot ids of \a store that can hand out \a itemId: a direct item row, and a
    /// reference row to any reference that reaches the item. The core rolls a
    /// reference row by processing the referenced template, which can hold further
    /// reference rows (LootTemplate::Process), so the references holding the item are
    /// closed over their parent references: reference -> reference -> item is followed
    /// at any depth (a seen set guards a cycle). \a withoutQuest filters the store's
    /// own rows only.
    std::vector<uint32> ResolveBotLootIds(BotLootStoreIndex const& store, uint32 itemId, bool withoutQuest)
    {
        BotReferenceIndex const& refs = GetReferenceLootIndex();
        std::vector<uint32> out;

        auto addSet = [&](BotLootSourceSet const& set)
        {
            std::vector<uint32> const& ids = withoutQuest ? set.NoQuest : set.All;
            out.insert(out.end(), ids.begin(), ids.end());
        };

        if (auto itr = store.Direct.find(itemId); itr != store.Direct.end())
            addSet(itr->second);

        std::vector<uint32> work;
        std::unordered_set<uint32> seen;
        if (auto itr = refs.ItemToRefs.find(itemId); itr != refs.ItemToRefs.end())
            for (uint32 refId : itr->second)
                if (seen.insert(refId).second)
                    work.push_back(refId);
        while (!work.empty())
        {
            uint32 const refId = work.back();
            work.pop_back();
            if (auto itr = store.ViaRef.find(refId); itr != store.ViaRef.end())
                addSet(itr->second);
            if (auto itr = refs.RefToRefs.find(refId); itr != refs.RefToRefs.end())
                for (uint32 parent : itr->second)
                    if (seen.insert(parent).second)
                        work.push_back(parent);
        }

        SortUnique(out);
        return out;
    }

    /// True when a gameobject loot table yields \a itemId (an item row in
    /// `LootTemplates_Gameobject`). The counterpart of GetItemSourceGameObjects for
    /// the `no_drop_source` detail: a loot table no gameobject references (orphaned
    /// data) is a different defect from an item no loot table mentions at all.
    bool HasGameObjectLootSource(uint32 itemId)
    {
        return GetGameObjectLootIndex().Direct.contains(itemId);
    }

    /// True when `gameobject_questitem` lists \a itemId as a quest item a gameobject
    /// contains (the list the client shows as the gameobject's quest items). Used only
    /// by the `no_drop_source` detail: such a gameobject has no loot table to loot, so
    /// the item is not obtainable through the core's loot path at all.
    bool HasGameObjectQuestItem(uint32 itemId)
    {
        static std::unordered_set<uint32> const items = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_set<uint32> built;
            for (auto const& pair : *sObjectMgr->GetGameObjectQuestItemMap())
                built.insert(pair.second.begin(), pair.second.end());
            BotEvent("Debug", "startup", "gameobject_quest_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return items.contains(itemId);
    }

    /// The creatures the client itself lists \a itemId on (`creature_questitem`,
    /// imported from the client's `Creature.db2` `QuestItem` array), as
    /// "Name (entry)" joined for the diagnostics - the shape the item-objective
    /// hunt's *opposite* half needs. The reason key's biggest group is exactly
    /// this: the client's own list names a creature, the guide sends the bot to
    /// kill that creature, and only the `creature_loot_template` row is missing
    /// (the classic row shape for such a pair is `QuestRequired = 1`,
    /// `Chance = 100`). Empty for an item the client lists nowhere, which is the
    /// other two shapes. At most 5 carriers, lowest entry first; one creature
    /// carries the same item once per difficulty, hence the de-duplication.
    std::string GetCreatureQuestItemCarriers(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [key, items] : sObjectMgr->GetCreatureQuestItemMap())
                for (uint32 item : items)
                    built[item].push_back(key.first);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "creature_quest_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();

        std::string carriers;
        auto itr = index.find(itemId);
        if (itr == index.end())
            return carriers;

        uint32 shown = 0;
        for (uint32 entry : itr->second)
        {
            if (shown++ >= 5)
                break;
            CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(entry);
            std::string const name = tmpl ? tmpl->Name : std::string();
            if (!carriers.empty())
                carriers += ", ";
            carriers += name.empty() ? std::to_string(entry) : name + " (" + std::to_string(entry) + ")";
        }
        return carriers;
    }

    /// The `no_drop_source` detail: neither loot table the hunt resolves - the
    /// creature one and the gameobject one - can hand the item out. The cases
    /// worth telling apart are the data gaps, because they are different work
    /// items: an item the *client* lists on a creature (`creature_questitem`)
    /// whose loot row was never imported - the hunt's own half of the pair is
    /// fine, the row is what is missing; an item no list anywhere mentions
    /// (missing data); an item a gobject *lists* in `gameobject_questitem`
    /// without having a loot table of its own (the core has no path that hands
    /// those out - not even to a real client); and an item in
    /// `gameobject_loot_template` whose loot id no `gameobject_template` row
    /// references (the loot table is orphaned).
    std::string DescribeMissingDropSource(uint32 itemId)
    {
        if (HasGameObjectQuestItem(itemId))
            return "item " + std::to_string(itemId)
                + " is only listed in gameobject_questitem (its gameobject has no loot table the core can hand out)"
                " and no creature loots it";
        if (HasGameObjectLootSource(itemId))
            return "item " + std::to_string(itemId)
                + " is in gameobject_loot_template but no gameobject_template row references that loot id,"
                " and no creature loots it";
        if (std::string const carriers = GetCreatureQuestItemCarriers(itemId); !carriers.empty())
            return "item " + std::to_string(itemId)
                + " is listed in creature_questitem on " + carriers
                + " (the client's own quest-item list) but no creature_loot_template row drops it,"
                " and no gameobject loots it";
        return "item " + std::to_string(itemId)
            + " has no drop source in creature_loot_template or a gameobject loot table";
    }

    /// loot id -> the gameobject entries that carry it, built once from the
    /// loaded templates. Which columns hold a loot id is the core's business
    /// (`GameObjectTemplate::GetLootId`, plus a chest's personal and push loot),
    /// so this indexes the templates the way the loot loader and
    /// `GameObject::Use` read them instead of hard-coding column names in SQL.
    std::unordered_map<uint32, std::vector<uint32>> const& GetGameObjectLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> index;
        static bool built = false;
        // Item 73: the index and its `built` flag are one cache; the lock covers
        // both and is what publishes a fully built index to the other threads.
        static std::mutex indexMutex;

        std::lock_guard<std::mutex> lock(indexMutex);

        if (built)
            return index;
        built = true;

        auto addLootId = [](uint32 lootId, uint32 entry)
        {
            if (!lootId)
                return;
            std::vector<uint32>& entries = index[lootId];
            if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                entries.push_back(entry);
        };

        for (auto const& pair : sObjectMgr->GetGameObjectTemplates())
        {
            GameObjectTemplate const& goTemplate = pair.second;
            addLootId(goTemplate.GetLootId(), goTemplate.entry);
            if (goTemplate.type == GAMEOBJECT_TYPE_CHEST)
            {
                addLootId(goTemplate.chest.chestPersonalLoot, goTemplate.entry);
                addLootId(goTemplate.chest.chestPushLoot, goTemplate.entry);
            }
        }

        return index;
    }

    /// The gameobject entries whose loot can yield \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The item-objective hunt killed creatures only, so an item that comes out
    /// of a chest, a gathering node or a clickable quest object (item 10958 from
    /// Redridge's "Glinting Mud", item 13872 from Elwynn's "Bundle of Wood") was
    /// a dead end: `no_drop_source` rows in the triage ledger. The direction
    /// that has to come from SQL is item -> loot id (`gameobject_loot_template`,
    /// keyed like the creature one and followed through nested references in
    /// `reference_loot_template`); loot id -> gameobject comes from the loaded
    /// templates (GetGameObjectLootIdIndex).
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest the item starts (`QuestRequired = 0`). An accept step
    /// looking for the item that starts its quest is in exactly that position -
    /// and a `QuestRequired = 1` row is skipped for such a player
    /// (`LootItem::AllowedForPlayer` -> `Player::HasQuestForItem`) - so such a
    /// row is not a source there. Quest 26296's item 58117 has one loot row and
    /// it is that one (a chicken-and-egg starter).
    std::vector<uint32> const& GetItemSourceGameObjects(uint32 itemId, bool withoutQuest = false)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // Item 73: the lock is held through the fill, so no other thread can see
        // (or grow) this key's vector while it is being built.
        static std::mutex cacheMutex;

        // Item 464: the (once-built, in-memory) indexes are fetched before the cache
        // lock, so no thread ever waits on the cache mutex for an index build.
        BotLootStoreIndex const& lootStore = GetGameObjectLootIndex();
        GetReferenceLootIndex();
        GetGameObjectLootIdIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIndex = GetGameObjectLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
        {
            auto indexItr = lootIndex.find(lootId);
            if (indexItr == lootIndex.end())
                continue;      // a loot table no gameobject references (orphaned data)
            for (uint32 entry : indexItr->second)
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
        }

        return entries;
    }

    /// True when \a entry is one of the gameobjects that can yield \a itemId.
    /// Lets the hunt keep a gameobject it already picked without re-running the
    /// 250 yd search every action tick, as IsItemSourceCreature does for the
    /// creature path.
    bool IsItemSourceGameObject(uint32 itemId, uint32 entry, bool withoutQuest = false)
    {
        std::vector<uint32> const& entries = GetItemSourceGameObjects(itemId, withoutQuest);
        return std::find(entries.begin(), entries.end(), entry) != entries.end();
    }

    /// The nearest spawned, phase-compatible gameobject whose loot can yield
    /// \a itemId, skipping the ones this bot has already emptied. Used to hunt
    /// the drop source of an item objective when no creature drops it.
    ///
    /// The grid search (`WorldObject::FindNearestGameObject`) is the same one the
    /// creature hunt uses and already filters on phase, so a gameobject the bot
    /// cannot see is never picked (roadmap item 10).
    GameObject* FindItemSourceGameObject(Player* bot, uint32 itemId, float range, bool withoutQuest = false)
    {
        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;

        for (uint32 entry : GetItemSourceGameObjects(itemId, withoutQuest))
        {
            GameObject* go = bot->FindNearestGameObject(entry, range, true);
            if (!go || !go->InSamePhase(bot))
                continue;

            // A multi-item objective (8 bundles of wood) needs eight gameobjects:
            // the one just emptied must not be picked again, or the hunt would
            // stand at it until the step watchdog fired.
            if (Loot const* loot = go->GetLootForPlayer(bot))
                if (loot->isLooted())
                    continue;

            float const distance = bot->GetDistance(go);
            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }

        return nearest;
    }

    /// The first incomplete GAMEOBJECT objective of \a questId, as the gameobject
    /// entry it names (\a goEntry, from the objective's ObjectID). The controller
    /// credits the objective by reaching that gameobject, so the entry is all the
    /// caller needs; false when the quest has no such objective left.
    bool FindIncompleteGameObjectObjective(Player* bot, uint32 questId, uint32& goEntry)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            goEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }

    /// The first incomplete TALKTO objective of \a questId, as the creature entry
    /// the bot has to talk to (\a npcEntry, from the objective's ObjectID). Zygor
    /// guides walk to these NPCs on a `talk` step (`talk with Wrathion |q
    /// 66577/1`), which is where the credit belongs; false when the quest has no
    /// such objective left.
    bool FindIncompleteTalkToObjective(Player* bot, uint32 questId, uint32& npcEntry)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_TALKTO)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            npcEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }

    /// True when the world spawns \a entry anywhere (any map, any phase) - the
    /// test that separates a kill objective the bot can hunt from a credit
    /// placeholder. Resolved from `world.creature` and cached for the process
    /// lifetime, like the item drop sources (the spawn table does not change while
    /// the server runs).
    bool CreatureEntryIsSpawned(uint32 entry)
    {
        return GetCreatureSpawnIndex().contains(entry);
    }

    /// The incomplete MONSTER objectives of \a questId whose creature entry the
    /// world never spawns. The core credits such an objective by *entry*
    /// (`Player::KilledMonsterCredit` -> `UpdateQuestObjectiveProgress`), so
    /// nothing can be killed for it and the client's interaction is the only thing
    /// that delivers it. Quest 26209's four "Clue #N obtained" rows are the case in
    /// this data: they name the info creatures 42414-42417, none of which has a
    /// spawn in any table, and the homeless NPCs' priced gossip option credits them
    /// (local_sql_fixes/world/2026_09_26_02_world_quest_26209.sql).
    std::vector<uint32> GetSpawnlessMonsterObjectives(Player* bot, uint32 questId)
    {
        std::vector<uint32> entries;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return entries;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            uint32 const entry = uint32(objective.ObjectID);
            if (CreatureEntryIsSpawned(entry))
                continue;

            entries.push_back(entry);
        }

        return entries;
    }

    /// True when \a creature's gossip menu - the one this *bot* would be shown,
    /// conditions included - has an option that costs money. A priced option is the
    /// shape of a "pay for the interaction" objective; only 22 exist in this
    /// dataset's whole `gossip_menu_option`.
    bool CreatureHasPricedGossipOption(Player* bot, Creature* creature)
    {
        uint32 const menuId = bot->GetGossipMenuForSource(creature);
        if (!menuId)
            return false;

        for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
            if (item.BoxMoney > 0 && item.Conditions.Meets(bot, creature))
                return true;

        return false;
    }

    /// The nearest creature the bot can open a gossip window on that has a priced
    /// option - the NPC a paid objective belongs to. The priced option itself is
    /// re-read from the menu the bot is actually offered before it is selected, so
    /// this search only has to be close enough; nullptr when none stands within
    /// BOT_PAID_GOSSIP_RANGE.
    Creature* FindPaidGossipNpc(Player* bot)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithOptionsInGrid(creatures, BOT_PAID_GOSSIP_RANGE, FindCreatureOptions());

        Creature* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive() || !creature->IsGossip())
                continue;
            if (!CreatureHasPricedGossipOption(bot, creature))
                continue;

            float const distance = bot->GetDistance(creature);
            if (!nearest || distance < nearestDistance)
            {
                nearest = creature;
                nearestDistance = distance;
            }
        }

        return nearest;
    }

    /// True when \a go is a gameobject whose *use* runs server-side logic: a
    /// SmartGameObjectAI script or a C++ script (`gameobject_template.ScriptId`).
    /// A plain doodad standing at the same spot cannot be what credits a quest -
    /// and using one would only log "tries to use object of unknown type"
    /// (`GameObject::Use`).
    bool GameObjectIsScripted(GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info)
            return false;

        // A spellcaster object (type 22, the allied DK starter's Death Gate,
        // roadmap item 506) runs its logic through the spell it casts on use.
        if (info->type == GAMEOBJECT_TYPE_SPELLCASTER && info->spellCaster.spell)
            return true;

        return info->AIName == "SmartGameObjectAI" || info->ScriptId != 0;
    }

    /// True when \a go is a spellcaster portal whose teleport lands in a zone owned
    /// by the other faction (AreaTable FactionGroupMask of the destination zone).
    /// Item 613: the Non-Evoker Dracthyr starter stands "Portal to Stormwind"
    /// (462394) and "Portal to Orgrimmar" (467029) on one point, both crediting the
    /// same objective, so nearest-wins picked either; a player only clicks their own.
    bool IsOppositeFactionPortal(Player* bot, GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || info->type != GAMEOBJECT_TYPE_SPELLCASTER || !info->spellCaster.spell)
            return false;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info->spellCaster.spell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS) && !effect.IsEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN))
                continue;

            SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellInfo->Id, effect.EffectIndex);
            if (!dest)
                continue;

            uint32 const zoneId = sTerrainMgr.GetZoneId(PhasingHandler::GetEmptyPhaseShift(), dest->GetMapId(), *dest);
            AreaTableEntry const* zone = sAreaTableStore.LookupEntry(zoneId);
            if (!zone)
                continue;

            uint8 const ownMask = bot->GetTeam() == ALLIANCE ? AREATEAM_ALLY : AREATEAM_HORDE;
            if ((zone->FactionGroupMask & AREATEAM_ANY) && !(zone->FactionGroupMask & ownMask))
                return true;
        }

        return false;
    }

    /// Item 613: the scripted gameobject nearest the point \a x,\a y measured horizontally
    /// (any height within the grid search). A guide point carries no z, and on a stacked
    /// interior (the Non-Evoker Dracthyr War Creche, map 2785) the top-down height probe
    /// lands on the roof: the bot stood on (5811.8,-3032.6,425) over the portals at z 210.
    GameObject* FindObjectiveGameObject2d(Player* bot, float x, float y, float range)
    {
        constexpr float SEARCH_RANGE = 300.0f;
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, SEARCH_RANGE);
        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go) || IsOppositeFactionPortal(bot, go))
                continue;
            float const distance = go->GetExactDist2d(x, y);
            if (distance > range)
                continue;
            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }
        return nearest;
    }

    /// The scripted gameobject closest to the point \a x,\a y,\a z - the object an
    /// objective step's own guide point names, which a client's click would target.
    /// The range is measured from that point and not from the bot, so a bot still
    /// walking in cannot match a different object on the way; nullptr when none
    /// stands there.
    GameObject* FindObjectiveGameObject(Player* bot, float x, float y, float z, float range)
    {
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, range);

        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go))
                continue;

            float const distance = go->GetDistance(x, y, z);
            if (distance <= range && IsOppositeFactionPortal(bot, go))
                continue;
            if (distance > range)
                continue;

            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }

        return nearest;
    }

    /// Item 912: the spawned gameobject whose own use-spell credits one of \a entries (a KILL_CREDIT effect naming
    /// it): quest 67700's 'Take the portal or the ship' (194131) is effect 1 of spell 464137, which the Stormwind
    /// docks' 'Portal to the Dragon Isles' (466766, a type-22 spellcaster) casts on its user. Bounded twice: the
    /// object must stand within \a range (2d) of the step's guide point - the radius the point-gated search uses -
    /// and its spell must name the objective's credit entry, so neither a far object nor an unrelated scripted one
    /// next to the point matches. The grid search is the bot's own (BOT_GAMEOBJECT_SEARCH_RANGE): until the object
    /// is that close, the step's walk toward the point goes on. nullptr when none.
    GameObject* FindSpellCreditGameObject(Player* bot, std::vector<uint32> const& entries, float x, float y, float range)
    {
        if (entries.empty())
            return nullptr;

        auto credits = [&entries](GameObjectTemplate const* info) -> bool
        {
            uint32 spellId = 0;
            if (info->type == GAMEOBJECT_TYPE_SPELLCASTER)
                spellId = info->spellCaster.spell;
            else if (info->type == GAMEOBJECT_TYPE_GOOBER)
                spellId = info->goober.spell;
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
            if (!spellInfo)
                return false;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                    && std::find(entries.begin(), entries.end(), uint32(effect.MiscValue)) != entries.end())
                    return true;
            return false;
        };

        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, BOT_GAMEOBJECT_SEARCH_RANGE);
        GameObject* nearest = nullptr;
        for (GameObject* go : gameObjects)
        {
            GameObjectTemplate const* info = go->GetGOInfo();
            if (!info || !go->isSpawned() || !go->InSamePhase(bot) || go->GetExactDist2d(x, y) > range
                || IsOppositeFactionPortal(bot, go) || !credits(info))
                continue;
            if (!nearest || go->GetExactDist2d(x, y) < nearest->GetExactDist2d(x, y))
                nearest = go;
        }
        return nearest;
    }

    /// The text emote (`EmotesText` id) whose `SMART_EVENT_RECEIVE_EMOTE` row on
    /// \a creature's SmartAI ends in `SMART_ACTION_CALL_KILLEDMONSTER` for one of
    /// \a entries - directly, or through the event's `link` chain - or 0. This is
    /// how a spawn-less MONSTER objective that a player delivers with `/kneel`
    /// (quest 58877 "Death's Power Grows": kneel before The Lich King, credit
    /// 162798) is written in the data, and the only path a socket-less bot has
    /// to it: a bot sends no CMSG_SEND_TEXT_EMOTE on its own.
    uint32 FindEmoteCreditFor(Creature* creature, std::vector<uint32> const& entries)
    {
        if (!creature || creature->GetAIName() != "SmartAI")
            return 0;

        SmartAIEventList events = sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);
        auto credits = [&](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER
                && std::find(entries.begin(), entries.end(), holder.action.killedMonster.creature) != entries.end();
        };

        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_RECEIVE_EMOTE || !holder.event.emote.emote)
                continue;

            if (credits(holder))
                return holder.event.emote.emote;

            // Follow the link chain (bounded: a malformed loop must not hang the tick).
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto next = std::find_if(events.begin(), events.end(),
                    [link](SmartScriptHolder const& e) { return e.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return holder.event.emote.emote;
                link = next->link;
            }
        }

        return 0;
    }

    /// The gossip options \a creature's SmartAI acts on (SMART_EVENT_GOSSIP_SELECT,
    /// roadmap item 506): one (menu, option) pair per row, 0 meaning "any". A
    /// creature without such a row has no scripted gossip a bot could pick.
    std::vector<std::pair<uint32, uint32>> GetSmartGossipSelects(Creature* creature)
    {
        std::vector<std::pair<uint32, uint32>> selects;
        if (!creature || creature->GetAIName() != "SmartAI")
            return selects;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.event.type == SMART_EVENT_GOSSIP_SELECT)
                selects.emplace_back(holder.event.gossip.sender, holder.event.gossip.action);
        return selects;
    }

    /// Item 761: a gossip creature whose options a C++ script acts on (its AI's OnGossipSelect): no SmartAI row
    /// lists them, so only the guide's `|gossip <GossipOptionID>` names the option to pick.
    bool IsCppGossipCreature(Creature const* creature)
    {
        return creature && creature->IsGossip() && creature->GetScriptId() && creature->GetAIName() != "SmartAI";
    }

    /// Item 761: the option of the bot's open gossip menu whose GossipOptionID is the step's `|gossip N`
    /// (Zygor's `Select _"I'm ready."_ |gossip 122851`); nullptr when the step names none or the menu does not offer it.
    GossipMenuItem const* FindStepGossipOption(Player* bot, BotGuideStep const& step)
    {
        if (!bot || !step.GossipOptionId)
            return nullptr;
        return bot->PlayerTalkClass->GetGossipMenu().GetItem(step.GossipOptionId);
    }

    /// Item 761: where a teleport gameobject's spell (a goober's or a spellcaster's) puts the player who uses it: the
    /// spell_target_position of its teleport effect. False for any other object.
    bool TeleportObjectLanding(GameObject const* go, WorldLocation& landing, uint32& spellId)
    {
        GameObjectTemplate const* info = go ? go->GetGOInfo() : nullptr;
        if (!info)
            return false;
        spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
            : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0;
        SpellInfo const* spell = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spell)
            return false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS))
                if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(spellId, effect.EffectIndex))
                {
                    landing.WorldRelocate(*pos);
                    return true;
                }
        return false;
    }

    /// Item 761: after a gameobject's use opened its gossip (a goober's gossipID, or its script's menu), pick the
    /// option the step names by GossipOptionID through the handler a client's pick drives. False when the step
    /// names none or the open menu does not offer it (the use's own effect is then all the click does).
    bool SelectGameObjectGossipOption(Player* bot, GameObject* go, int32 gossipOptionId, uint32 questId)
    {
        if (!bot || !go || !gossipOptionId)
            return false;
        GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
        uint32 const menuId = menu.GetMenuId();
        GossipMenuItem const* item = menu.GetItem(gossipOptionId);
        if (!item)
        {
            // An empty menu: the use opened no gossip (an activated waygate teleports instead); nothing to say.
            if (!menu.Empty())
                InteractEvBot("gossip", bot, go->GetEntry(), go->GetGUID(), questId, "no_option").Int("option", gossipOptionId).Int("menu", menuId)
                    .UInt("options", menu.GetMenuItemCount()).Emit();
            return false;
        }
        std::string const text = item->OptionText;
        WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
        select.GossipUnit = go->GetGUID();
        select.GossipOptionID = gossipOptionId;
        select.GossipID = int32(menuId);
        bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        InteractEvBot("gossip", bot, go->GetEntry(), go->GetGUID(), questId, "picked").Int("option", gossipOptionId).Int("menu", menuId)
            .Str("option_text", text).Emit();
        return true;
    }

    /// The first ITEM objective of \a questId that the bot has not collected
    /// yet, as its item id. Item objectives are only credited by *having* the
    /// item, so an uncollected one means the bot still has to loot the drop.
    bool FindIncompleteItemObjective(Player* bot, uint32 questId, uint32& itemId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            itemId = objective.ObjectID;
            return true;
        }

        return false;
    }

    /// Item 706: true when \a step is a `collect` whose own item is not one of
    /// its quest's ITEM objectives - a source item the quest hands out through
    /// its `ItemDrop` list and the player turns into the objective item (a sword
    /// looted from a rack and channelled at a runeforge into the item the quest
    /// asks for). Holding such an item credits nothing, so the objective-driven
    /// hunt never looks for it: the step's own item is the one to loot.
    bool IsCollectSourceItemStep(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Collect || !step.QuestId || !step.ItemId)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId)
                return false;

        return true;
    }

    /// Item 1021: how many of a source item the step collects - Zygor's count on the row, 1 without one.
    uint32 SourceItemCollectCount(BotGuideStep const& step)
    {
        return std::max<uint32>(1, step.ItemCount);
    }

    /// The item a `collect`/hint step hunts: the step's own source item while the
    /// bot does not hold it (IsCollectSourceItemStep), else the first incomplete
    /// ITEM objective of the step's quest (FindIncompleteItemObjective).
    bool FindStepHuntItem(Player* bot, BotGuideStep const& step, uint32& itemId)
    {
        if (IsCollectSourceItemStep(step))
        {
            if (bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true))
                return false;
            itemId = step.ItemId;
            return true;
        }

        return FindIncompleteItemObjective(bot, step.QuestId, itemId);
    }

    /// creature loot id (`CreatureDifficulty::LootID`, what `Creature::GetLootId`
    /// reads) -> the creature entries that carry it on any difficulty, ascending.
    std::unordered_map<uint32, std::vector<uint32>> const& GetCreatureLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (auto const& diffPair : tmpl.difficultyStore)
                    built[diffPair.second.LootID].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "creature_loot_id_index").By("framework").UInt("loot_ids", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The creature entries whose loot can contain \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The compiled guide's `collect` steps carry no creature id (Zygor names
    /// the mob on a sibling `kill` step, and several guides omit even that), so
    /// an item objective has to find its own drop source. creature_loot_template
    /// is keyed by the *creature difficulty's* LootID rather than by the creature
    /// entry (see Creature::GetLootId), hence the join; reference rows are
    /// followed through nested references as the core rolls them.
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest \a itemId starts (`QuestRequired = 0`, see
    /// GetItemSourceGameObjects).
    std::vector<uint32> const& GetItemSourceCreatures(uint32 itemId, bool withoutQuest = false)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // Item 73: see GetItemSourceGameObjects.
        static std::mutex cacheMutex;

        // Item 464: see GetItemSourceGameObjects.
        BotLootStoreIndex const& lootStore = GetCreatureLootIndex();
        GetReferenceLootIndex();
        GetCreatureLootIdIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIdToEntries = GetCreatureLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
            if (auto itr2 = lootIdToEntries.find(lootId); itr2 != lootIdToEntries.end())
                entries.insert(entries.end(), itr2->second.begin(), itr2->second.end());
        SortUnique(entries);

        return entries;
    }

    /// "item 1357 'Captain Sanders' Treasure Map'" for the diagnostics. An item
    /// the server does not know cannot be a quest source in the first place, so
    /// the name is only the readable half.
    std::string DescribeItem(uint32 itemId)
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            return "item " + std::to_string(itemId) + " '" + proto->GetDefaultLocaleName() + "'";
        return "item " + std::to_string(itemId);
    }

    /// The `no_starter` detail for an item quest source the controller could not
    /// use. The three ways that happens are different work items, so the row says
    /// which one it is:
    ///  * the bot carries the item and the core still refused the accept - the
    ///    gate `ExplainAcceptFailure` names is the reason;
    ///  * every loot row for the item needs the quest (`QuestRequired = 1`), so
    ///    the item can never drop *before* the quest it starts is accepted -
    ///    quest 26296's item 58117 is exactly that (chicken and egg);
    ///  * neither loot table hands the item out at all.
    std::string DescribeItemQuestSource(Player* bot, Quest const* quest, uint32 itemId)
    {
        std::string const name = DescribeItem(itemId);

        if (Item* carried = bot->GetItemByEntry(itemId, ItemSearchLocation::Inventory))
            return name + " starts this quest and the bot carries it, but the core refused the accept ("
                + ExplainAcceptFailure(bot, carried, quest) + ")";

        if (!GetItemSourceCreatures(itemId).empty() || !GetItemSourceGameObjects(itemId).empty())
            return name + " is the only thing that starts this quest and the bot does not carry it: its loot"
                " can only be rolled for a player already on this quest (creature_loot_template /"
                " gameobject_loot_template QuestRequired = 1), so it can never drop before the quest is taken";

        return name + " is the only thing that starts this quest and the bot does not carry it: "
            + DescribeMissingDropSource(itemId);
    }

    /// Why a creature/gameobject entry is invisible to the bot although the world
    /// does spawn it: every one of its spawns is in a non-default phase (the
    /// `PhaseId` column). The target searches go through the grid searchers,
    /// which filter on phase, so such an entry can never be seen - the step
    /// walked to its hint coordinate and timed out with no explanation, which is
    /// what this turns into a ledger row (1 130 of the 6 583 guide-referenced
    /// creature entries have no default-phase spawn at all, e.g. Westfall's
    /// `Defias Pillager` spawns are phase 226; 27 of the 257 gameobject-objective
    /// entries are the same). \a table is one of the two literals below.
    ///
    /// The helpers below are the spawn/phase summary (cached for the process
    /// lifetime), the ledger wording, and the phase ids of the spawns - the ledger
    /// row is written only while the bot holds none of them (DescribePhasedAway).
    using PhasedSpawnInfo = BotWorldIndex::SpawnSummary;

    /// Item 887: the startup index (BotWorldIndex), no query; \a table is "creature" or "gameobject".
    PhasedSpawnInfo const& GetPhasedSpawnInfo(std::string const& table, uint32 entry)
    {
        return table == "gameobject" ? BotWorldIndex::GameObject(entry) : BotWorldIndex::Creature(entry);
    }

    /// Item 887: the dead row a step row is skipped for. Its own accepted `bot_guide_step_defect` row; or, for a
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

    /// The ledger wording for a target no grid search can reach: "" when the entry
    /// has at least one default-phase spawn (the search simply has not reached it
    /// yet) or no spawn at all (a different defect: no_starter / no_drop_source).
    std::string DescribePhasedSpawns(std::string const& table, uint32 entry)
    {
        if (!entry)
            return "";

        PhasedSpawnInfo const& info = GetPhasedSpawnInfo(table, entry);
        if (!info.Spawns || info.Unphased)
            return "";

        std::string phases;
        for (uint32 phase : info.Phases)
            phases += (phases.empty() ? "" : ", ") + std::to_string(phase);

        return "entry " + std::to_string(entry) + " only spawns in phase(s) " + phases
            + " (" + table + ".PhaseId); the bot is not phased there and cannot see it";
    }

    /// The phases of \a entry's spawns when *every* spawn is phased (the case
    /// DescribePhasedSpawns explains), empty when the entry is reachable in the
    /// default phase.
    std::vector<uint32> GetPhasedSpawnPhases(std::string const& table, uint32 entry)
    {
        if (!entry)
            return {};

        PhasedSpawnInfo const& info = GetPhasedSpawnInfo(table, entry);
        if (!info.Spawns || info.Unphased)
            return {};

        return info.Phases;
    }

    /// DescribePhasedSpawns, but "" while \a bot holds one of the spawns' phases: the core
    /// (quest, spell_area, phase_area, an aura) gives the phase, the bot never adds one, and
    /// a bot already in the phase that cannot find the target is out of range, not phased out.
    std::string DescribeHiddenByBotPhase(Player const* bot, uint32 entry);

    std::string DescribePhasedAway(Player const* bot, std::string const& table, uint32 entry)
    {
        std::vector<uint32> const phases = GetPhasedSpawnPhases(table, entry);
        if (phases.empty())
            return table == "creature" ? DescribeHiddenByBotPhase(bot, entry) : "";
        for (uint32 phaseId : phases)
            if (bot->GetPhaseShift().HasPhase(phaseId))
                return "";
        return DescribePhasedSpawns(table, entry);
    }

    /// The live creature of \a entry's nearest `creature` row on the bot's map within \a range yd (2D), whatever its
    /// phase - what a grid search (FindNearestCreature: the bot's phases, 3D range) would have to find - or nullptr.
    Creature const* FindSpawnedCreatureNear(Player const* bot, uint32 entry, float range, float& dist2d)
    {
        BotCreatureSpawnPoint const* nearest = nullptr;
        dist2d = range;
        for (BotCreatureSpawnPoint const& sp : GetCreatureSpawnPoints(entry))
            if (sp.Map == bot->GetMapId())
                if (float const d = bot->GetExactDist2d(sp.X, sp.Y); d <= dist2d)
                {
                    dist2d = d;
                    nearest = &sp;
                }
        if (!nearest || !bot->GetMap())
            return nullptr;
        auto const bounds = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(nearest->SpawnId);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
            if (itr->second->IsInWorld())
                return itr->second;
        return nullptr;
    }

    /// The other side of DescribePhasedAway: \a entry spawns in the default phase, but the bot holds a phase that
    /// hides it. The core gives that phase in the bot's current area (a `spell_area` phase aura until a quest is
    /// rewarded, a phase_area row) and the bot never drops one itself, so a giver standing next to the bot is
    /// invisible to every search and no walk reaches it: the step only spends its budget unless the ledger names
    /// it. Only a live creature in the bot's own area counts (phases are per area, so one farther away may be
    /// visible once the bot gets there); "" otherwise.
    std::string DescribeHiddenByBotPhase(Player const* bot, uint32 entry)
    {
        float dist2d = 0.0f;
        Creature const* creature = FindSpawnedCreatureNear(bot, entry, BOT_NPC_SEARCH_RANGE, dist2d);
        if (!creature || !creature->IsAlive() || creature->GetAreaId() != bot->GetAreaId() || bot->InSamePhase(creature))
            return "";

        // Name what gives the bot each phase the creature lacks: a phase aura and the spell_area row applying it here.
        std::string sources;
        for (PhaseShift::PhaseRef const& phase : bot->GetPhaseShift().GetPhases())
        {
            if (creature->GetPhaseShift().HasPhase(phase.Id))
                continue;
            std::string source;
            for (AuraEffect const* effect : bot->GetAuraEffectsByType(SPELL_AURA_PHASE))
            {
                if (uint32(effect->GetMiscValueB()) != phase.Id)
                    continue;
                source = "aura " + std::to_string(effect->GetId());
                auto const areas = sSpellMgr->GetSpellAreaMapBounds(effect->GetId());
                for (auto itr = areas.first; itr != areas.second; ++itr)
                    if ((itr->second.areaId == bot->GetAreaId() || itr->second.areaId == bot->GetZoneId())
                        && itr->second.questEnd && itr->second.IsFitToRequirements(bot, bot->GetZoneId(), bot->GetAreaId()))
                    {
                        source += Trinity::StringFormat(" (spell_area {}: kept until quest {} is rewarded; it is {})", itr->second.areaId,
                            itr->second.questEnd, uint32(bot->GetQuestStatus(itr->second.questEnd)));
                        break;
                    }
                break;
            }
            sources += (sources.empty() ? "" : ", ") + std::to_string(phase.Id) + " from "
                + (source.empty() ? std::string("the area (phase_area or another aura)") : source);
        }

        return Trinity::StringFormat("entry {} (spawn {:.0f} yd away, area {}) spawns in phase(s) [{}], but the bot holds phase(s) [{}]: {}; "
            "it cannot see the creature until the core drops that phase", entry, dist2d, creature->GetAreaId(),
            PhasingHandler::FormatPhases(creature->GetPhaseShift()), PhasingHandler::FormatPhases(bot->GetPhaseShift()), sources);
    }

    /// DescribePhasedAway for the creatures that can drop \a itemId.
    std::string DescribePhasedAwayItemSource(Player const* bot, uint32 itemId, bool withoutQuest = false)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId, withoutQuest))
            if (std::string const detail = DescribePhasedAway(bot, "creature", entry); !detail.empty())
                return detail;
        return "";
    }

    /// True when \a entry is one of the creatures that can drop \a itemId.
    /// Lets the hunt keep a dropper it already picked without re-running the
    /// 250 yd search every action tick (which would make every bot scan the
    /// grids around it four times a second).
    bool IsItemSourceCreature(uint32 itemId, uint32 entry, bool withoutQuest = false)
    {
        std::vector<uint32> const& entries = GetItemSourceCreatures(itemId, withoutQuest);
        return std::find(entries.begin(), entries.end(), entry) != entries.end();
    }

    /// KillCredit entry -> the creature template entries that name it in
    /// `KillCredit[0..MAX_KILL_CREDIT)`, ascending. Built once (item 509).
    std::unordered_map<uint32, std::vector<uint32>> const& GetKillCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (uint32 credit : tmpl.KillCredit)
                    if (credit)
                        built[credit].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "kill_credit_index").By("framework").UInt("credit_entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The creatures whose death credits \a creditEntry: the entry itself when the
    /// world spawns it, plus every template whose `KillCredit1` / `KillCredit2` names
    /// it, most-spawned first.
    ///
    /// A MONSTER objective's ObjectID is often a *credit* entry the world never spawns
    /// - "Skullsplitter Troll" (43024), "Splinter Fist Ogre Proxy Kill Credit" (43754),
    /// "Raven Hill Ghoul Kill Credit" (44032) - because the credit arrives with the
    /// death of the real creatures, which name it in `KillCredit1`
    /// (`Player::KilledMonster` credits every `KillCredit` of the corpse). A hunt for
    /// such an objective therefore has to be a hunt for those templates, and a step
    /// that names no creature of its own (Zygor's counted-kill form, "#16# Skullsplitter
    /// Trolls |q 26779/1") has no other way to find a target at all. Cached per credit
    /// entry; entries with no spawn at all are dropped, because they can never be found.
    std::vector<uint32> const& GetKillCreditCreatures(uint32 creditEntry)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        // Item 509: map threads call this; the index is built before the lock is taken.
        static std::mutex cacheMutex;

        auto const& index = GetKillCreditIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(creditEntry);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[creditEntry];
        if (!creditEntry)
            return entries;

        std::vector<uint32> candidates;
        if (GetPhasedSpawnInfo("creature", creditEntry).Spawns)
            candidates.push_back(creditEntry);

        auto const credited = index.find(creditEntry);
        if (credited != index.end())
            for (uint32 entry : credited->second)
                if (std::find(candidates.begin(), candidates.end(), entry) == candidates.end())
                    candidates.push_back(entry);

        for (uint32 entry : candidates)
            if (GetPhasedSpawnInfo("creature", entry).Spawns)
                entries.push_back(entry);

        std::stable_sort(entries.begin(), entries.end(), [](uint32 left, uint32 right)
        {
            return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
        });

        return entries;
    }

    /// The creature entries a step that names no creature of its own must hunt for
    /// \a questId: for every still-incomplete MONSTER objective, the creatures whose
    /// death credits it (GetKillCreditCreatures), most-spawned first so the walk
    /// target of a step whose guide point is vague is a real camp of them.
    std::vector<uint32> GetQuestKillTargets(Player* bot, uint32 questId)
    {
        std::vector<uint32> targets;
        if (!bot || !questId)
            return targets;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return targets;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (bot->GetQuestObjectiveData(questId, objective.ID) >= objective.Amount)
                continue;

            for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
                if (std::find(targets.begin(), targets.end(), entry) == targets.end())
                    targets.push_back(entry);
        }

        std::stable_sort(targets.begin(), targets.end(), [](uint32 left, uint32 right)
        {
            return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
        });
        return targets;
    }

    /// Does killing \a entry credit any of \a questId's kill objectives - directly, or
    /// through the `KillCredit1`/`KillCredit2` of its template? The direct comparison
    /// alone (`IsQuestObjectiveCreature`) calls every attack on a proxy-kill creature
    /// "not a kill objective of quest ...", which is the opposite of the truth.
    bool CreatureCreditsKillObjective(uint32 questId, uint32 entry)
    {
        if (!questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;

            std::vector<uint32> const& crediting = GetKillCreditCreatures(uint32(objective.ObjectID));
            if (std::find(crediting.begin(), crediting.end(), entry) != crediting.end())
                return true;
        }

        return false;
    }

    /// The area triggers the world database binds to \a questId (areatrigger_involvedrelation, through
    /// ObjectMgr's quest area trigger store; item 887's BotWorldIndex).
    ///
    /// An AREATRIGGER objective has no usable ObjectID (the client stores -1 and
    /// resolves the trigger from that table), and it is only credited when the
    /// *client* reports entering the trigger; see AnnounceQuestAreaTrigger.
    std::vector<uint32> const& GetQuestAreaTriggers(uint32 questId)
    {
        return BotWorldIndex::QuestAreaTriggers(questId);
    }

    /// True when \a questId is on the log, still incomplete, and is an exploration
    /// quest: one with an AREATRIGGER objective ("scout through the mine") or the
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` flag. Those are completed by walking
    /// the area, which a socket-less bot can never report.
    ///
    /// Deliberately not "has an uncredited objective": a bot whose objective was
    /// credited by an earlier run (or by a real client) but whose explored flag is
    /// unset still cannot complete the quest - `Player::CanCompleteQuest` refuses a
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` quest until `QuestStatusData::Explored`
    /// is true - and the credit path below is idempotent, so it is safe to run on
    /// every visit until the quest is done.
    /// Item 1008: \a questId is incomplete only for its completion event (QUEST_FLAGS_COMPLETION_EVENT or
    /// COMPLETION_AREA_TRIGGER, Player::CanCompleteQuest's `Explored`): every required objective is complete.
    bool AwaitsQuestCompletionEvent(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || !(quest->HasFlag(QUEST_FLAGS_COMPLETION_EVENT) || quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER)))
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & (QUEST_OBJECTIVE_FLAG_OPTIONAL | QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
                && !bot->IsQuestObjectiveComplete(slot, quest, objective))
                return false;
        return true;
    }

    bool NeedsExplorationCredit(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->FindQuestSlot(questId) >= MAX_QUEST_LOG_SIZE)
            return false;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER))
            return true;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_AREATRIGGER)
                return true;

        return false;
    }

    /// \a at as "id (map M, x, y, z, radius R)", for the step diagnostics.
    std::string DescribeAreaTrigger(AreaTriggerEntry const* at)
    {
        if (!at)
            return "missing from AreaTrigger.db2";

        return "id " + std::to_string(at->ID) + " (map " + std::to_string(uint32(at->ContinentID))
            + ", " + std::to_string(int32(at->Pos.X)) + ", " + std::to_string(int32(at->Pos.Y))
            + ", " + std::to_string(int32(at->Pos.Z)) + ", radius " + std::to_string(uint32(at->Radius))
            + ", shape " + std::to_string(int32(at->ShapeType)) + ")";
    }

    /// The quests whose *source item* (`quest_template.StartItem`) is \a itemId: the reverse
    /// of `Quest::GetSrcItemId()`. The item-use path needs it because a `use` step carries the
    /// item the guide names and not the quest ("use the Holy Censer##60225", patch 0040's
    /// `bot_guide_step.item_id`), and the quest that hands that item out at accept
    /// (`Player::GiveQuestSourceItem`, `quest_template_addon.ProvidedItemCount`) and takes it
    /// back at turn-in (`TakeQuestSourceItem`) is the item's own statement of which quest it
    /// belongs to. Cached for the lifetime of the process (item 73's guarded lookup-and-fill,
    /// like every cache in this file).
    std::vector<uint32> const& GetQuestsHandingOutItem(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        static std::mutex cacheMutex;

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(itemId);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& quests = cache[itemId];
        if (itemId)
            for (auto const& pair : sObjectMgr->GetQuestTemplates())
                if (pair.second->GetSrcItemId() == itemId)
                    quests.push_back(pair.first);

        // A stable order: several quests share one source item (58165 "Lashtail Hatchling"
        // is handed out by twelve), and the caller has to resolve the same step the same way
        // every time.
        std::sort(quests.begin(), quests.end());

        return quests;
    }

    /// The quest a `use` step acts on: the one that hands its item out, not the most recent
    /// accept.
    ///
    /// `DoUse` used to charge every `use` step to `state.CurrentQuest` ("the quest they belong
    /// to is the most recent accept"), but a Zygor guide interleaves quests. In Duskwood the
    /// route accepts 26720 "A Curse We Cannot Lift" at its own step, walks quest 26674's steps,
    /// and only twenty steps later uses quest 26777's Holy Censer - charging that step to 26720,
    /// whose incomplete objective (43860 "Lurking Worgen Kill Credit") is not what the censer is
    /// for. The misattribution does not fail loudly, because the item *is* the step's item for
    /// whatever quest is asked about (`IsQuestItemForQuest` accepts the guide's own item id):
    /// the path then looks for the wrong target and, when it finds none, reports the wrong
    /// quest. Quest 26720 held all 79 of 26777's `quest_item_missing` hits that way, and 26777
    /// (whose item the step actually names) held none.
    ///
    /// The caller's own answer is kept whenever it is consistent with the item (the item is
    /// handed out by `CurrentQuest` and that quest is still on the log), so a guide that
    /// accepts a quest and then uses its item keeps the old behaviour; otherwise the item's
    /// own quest wins - still on the log if possible, the lowest id when several quests share
    /// the item, and the item's quest even when it is not on the log, because a step whose
    /// item belongs to no quest the bot has must not use that item on `CurrentQuest`'s
    /// objective. The client's "this item starts the quest" link (`ItemTemplate::GetStartQuest()`)
    /// is a second, independent source of the same fact.
    uint32 ResolveUseStepQuest(Player* bot, uint32 currentQuest, uint32 itemId)
    {
        if (!bot || !itemId)
            return currentQuest;

        std::vector<uint32> quests = GetQuestsHandingOutItem(itemId);
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            if (uint32 const startQuest = proto->GetStartQuest())
                if (std::find(quests.begin(), quests.end(), startQuest) == quests.end())
                    quests.push_back(startQuest);

        if (quests.empty())
            return currentQuest;

        auto stillOnTheLog = [bot](uint32 questId)
        {
            return questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
        };
        auto handsOutTheItem = [&quests](uint32 questId)
        {
            return std::find(quests.begin(), quests.end(), questId) != quests.end();
        };

        // The caller's answer wins when this item really is that quest's: a guide that
        // interleaves quests still accepts a quest before using its own item (26720's ampule
        // step follows 26720's accept and 26720's objective), and an item shared by twelve
        // quests keeps the guide's own "most recent accept".
        if (stillOnTheLog(currentQuest) && handsOutTheItem(currentQuest))
            return currentQuest;

        for (uint32 questId : quests)
            if (stillOnTheLog(questId))
                return questId;

        // The item's own quest, on the log or not: the step has nothing to act on (the item
        // is not this quest's, or the quest is done) and using it on whatever `CurrentQuest`
        // happens to be would be using one quest's item on another's objective.
        return quests.front();
    }

    /// The `quest_item_missing` detail: what the *item* side is missing, or "" when the item is
    /// not what stopped the step (see `DoUse`, which then writes no row for this reason).
    ///
    /// The old detail ("no usable ITEM_CLASS_QUEST on-use item for the quest's incomplete
    /// monster/gameobject objective") was written for every failed `use` step, including the
    /// ones whose item sat in the bot's bags and whose *objective* was the dead end: quest
    /// 26674's Mistmantle Family Ring (59363) and 26720's Harris's Ampule (60206) were carried
    /// by every bot the ledger blames, while the objectives they have to be used on - 315 Stalvan
    /// Mistmantle and 43860 "Lurking Worgen Kill Credit" - have no spawn in the world at all.
    /// The text sent triage after a missing item that was not missing; the bucket is kept for the
    /// case it was written for, an item the bot does not have and cannot use.
    std::string DescribeQuestItemUseBlocker(Player* bot, uint32 questId, uint32 guideItemId)
    {
        if (!bot || !questId)
            return "";

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return "the quest template could not be loaded";

        if (guideItemId)
        {
            // The step named the item and the bot carries a usable one: whatever stopped
            // `TryUseQuestItemOnObjective`, it was not the item.
            if (FindUsableQuestItem(bot, guideItemId))
                return "";

            std::string detail = "the guide's item " + std::to_string(guideItemId)
                + " is not in the bot's bags for quest " + std::to_string(questId);
            if (quest->GetSrcItemId() == guideItemId)
                detail += " (the quest hands it out at accept - quest_template.StartItem,"
                    " quest_template_addon.ProvidedItemCount - and it has no loot or vendor source)";
            return detail;
        }

        return "no usable ITEM_CLASS_QUEST on-use item in the bot's bags for the quest's incomplete monster/gameobject objective";
    }

    /// The rule behind both the ledger detail and the quest-item path: an incomplete MONSTER
    /// objective whose creature entry has no spawn anywhere *and* which no `creature_template`
    /// names it in `KillCredit1`/`KillCredit2` (the rule the kill step's hunt applies,
    /// GetKillCreditCreatures). No kill, no loot and no grid search can move such an objective, so
    /// the only thing left is what the client's own interaction does with it - a scripted
    /// gameobject, a priced gossip option, or the quest's own item.
    /// Item 705: the creature entries a `smart_scripts` row credits by SMART_ACTION_CALL_KILLEDMONSTER (33) - the
    /// spellhit credit of a scripted quest (Bloodfang Stalker 35229 hit by Throw Torch 67063 credits 35582 for 14212).
    /// Item 948: each credited entry keeps the scripts that credit it (source_type, entryorguid).
    /// Read once from the world DB (the scripts do not change while the server runs).
    using SaiCreditSource = std::pair<int32, int32>;

    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<SaiCreditSource>> const credited = []
        {
            std::unordered_map<uint32, std::vector<SaiCreditSource>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncSaiKillCredit, [] {
                    return WorldDatabase.Query("SELECT action_param1, source_type, entryorguid FROM smart_scripts WHERE action_type = 33"); }))
                do
                {
                    Field* fields = result->Fetch();
                    SaiCreditSource const source(fields[1].GetInt32(), fields[2].GetInt32());
                    std::vector<SaiCreditSource>& sources = built[fields[0].GetUInt32()];
                    if (std::find(sources.begin(), sources.end(), source) == sources.end())
                        sources.push_back(source);
                } while (result->NextRow());
            return built;
        }();
        return credited;
    }

    bool SaiCreditsCreature(uint32 entry)
    {
        return GetSaiCreditIndex().contains(entry);
    }

    /// Item 948: credit entry -> the spells with a SPELL_EFFECT_KILL_CREDIT / SPELL_EFFECT_KILL_CREDIT2 effect whose
    /// MiscValue is that entry, ascending, one id per spell across difficulties. Built once from the spell store.
    std::unordered_map<uint32, std::vector<uint32>> const& GetSpellCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            BotPerf::Timed(BotPerf::Id::SyncSpellKillCredit, [&]
            {
                sSpellMgr->ForEachSpellInfo([&](SpellInfo const* spellInfo)
                {
                    // The list is walked, not MAX_SPELL_EFFECTS (`SpellInfo::GetEffect` asserts past the data).
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            built[uint32(effect.MiscValue)].push_back(spellInfo->Id);
                });
                return 0;
            });
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// Item 981: credit entry -> the (spellclick creature entry, click spell) pairs whose spell carries a
    /// SPELL_EFFECT_KILL_CREDIT / KILL_CREDIT2 effect naming that entry (Vision of Sailor's Memory 139645: its own
    /// click spell 274244 credits it). Such a creature is summoned by a script, so it has no spawn. Built once from
    /// the creature templates with UNIT_NPC_FLAG_SPELLCLICK and the npc_spellclick_spells rows.
    std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const& GetSpellClickCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> built;
            for (auto const& [entry, creatureTemplate] : sObjectMgr->GetCreatureTemplates())
            {
                if (!(creatureTemplate.npcflag & UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
                for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                {
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
                    if (!spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                        {
                            auto& list = built[uint32(effect.MiscValue)];
                            std::pair<uint32, uint32> const source(entry, info.spellId);
                            if (std::find(list.begin(), list.end(), source) == list.end())
                                list.push_back(source);
                        }
                }
            }
            return built;
        }();
        return index;
    }

    /// Item 948: "a, b, c, d, e +N more" - at most 5 of \a items.
    template <typename T, typename F>
    std::string JoinCapped(std::vector<T> const& items, F&& format)
    {
        std::string text;
        for (size_t i = 0; i < items.size() && i < 5; ++i)
            text += (i ? ", " : "") + format(items[i]);
        if (items.size() > 5)
            text += " +" + std::to_string(items.size() - 5) + " more";
        return text;
    }

    /// Item 948: every data source that credits \a entry - spawns, `KillCredit1`/`KillCredit2` of a template,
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

    bool MonsterObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            return false;
        // Item 705: an objective that already gained credit is deliverable by definition (14212 got 10-14 of 30
        // and was still called "nothing can credit it").
        int32 const data = bot->GetQuestObjectiveData(objective);
        if (data >= objective.Amount || data > 0)
            return false;

        uint32 const entry = uint32(objective.ObjectID);
        return !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty() && !SaiCreditsCreature(entry)
            && !GetSpellClickCreditIndex().contains(entry);    // item 981: a script-summoned creature the bot spell-clicks
    }

    /// Item 705: each open MONSTER objective that has credit, as "objective 267253 (creature 35582) 14/30", and the
    /// time since the last credit the progress watchdog saw for \a questId (\a lastCreditMs, 0 = none).
    std::string DescribeCreditProgress(Player* bot, uint32 questId, uint32 lastCreditMs)
    {
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest)
            return "";

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
                continue;
            int32 const data = bot->GetQuestObjectiveData(objective);
            if (data <= 0 || data >= objective.Amount)
                continue;
            if (!result.empty())
                result += "; ";
            result += "objective " + std::to_string(objective.ID) + " (creature " + std::to_string(objective.ObjectID) + ") "
                + std::to_string(data) + "/" + std::to_string(objective.Amount);
        }
        if (!result.empty() && lastCreditMs)
            result += ", last credit " + std::to_string(getMSTimeDiff(lastCreditMs, getMSTime()) / IN_MILLISECONDS) + " s ago";
        return result;
    }

    /// True when \a itemId's *creature* sources are all unspawned: the hunt's own resolution
    /// (GetItemSourceCreatures) finds them in `creature_loot_template`, but no grid search can
    /// ever see one, so the drop can only arrive from a creature something else summons - the
    /// shape of quest 26731, whose Heart of Naias (23681) is looted off Naias (17207) and no
    /// `creature` row exists for him: the Gift of Naias (23680, the quest's own provided item) is
    /// what summons him (`SPELL_EFFECT_SEND_EVENT` 30015 -> `event_scripts` 10554
    /// `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`). An empty source list is *not* a special case here -
    /// the caller tests "no source at all" itself, and a gameobject source is reachable on its own.
    bool ItemSourceCreaturesAreUnspawned(uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            if (CreatureEntryIsSpawned(entry))
                return false;

        return true;
    }

    /// The give-up detail for the objectives above. A give-up row is recorded per quest, and
    /// "objective total 0 at the give-up after 3 rewind(s)" does not say which objective or why.
    /// For 26674/26720/26777 the answer is the whole defect: their creatures are unspawned
    /// kill-credit placeholders (43860 "Lurking Worgen Kill Credit", 43930 "Forlorn Spirit Kill
    /// Credit") or a boss the world never places (315 Stalvan Mistmantle), so neither the bot nor
    /// a real player can credit them from this data. The controller does try the interaction such
    /// a quest's own step names before this detail is written - a priced gossip option, a scripted
    /// gameobject at the step's guide point and the quest's own item
    /// (`CreditGossipObjective`, `CreditGameObjectDeliveredObjective`, `TryUseQuestItemOnObjective`)
    /// - so a row that carries it means those credited nothing *and* no creature can be killed for
    /// the objective either.
    std::string DescribeUndeliverableObjective(uint32 objectiveId, uint32 entry)
    {
        std::string result = "objective " + std::to_string(objectiveId) + " (creature " + std::to_string(entry)
            + ") has no spawn anywhere, no creature_template names " + std::to_string(entry)
            + " in KillCredit1/KillCredit2 and no smart_scripts action 33 credits it";
        // Item 948: a spell kill-credit effect is the one source left that the objective's checks above do not search.
        auto const& spells = GetSpellCreditIndex();
        if (auto const itr = spells.find(entry); itr != spells.end())
            result += "; kill-credit effect of spell " + JoinCapped(itr->second, [](uint32 id) { return std::to_string(id); })
                + " names it";
        else
            result += "; no spell kill-credit effect names it either, so no credit source exists in the world data"
                " (a C++ creature script is not searched)";
        return result;
    }

    std::string DescribeUndeliverableObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!bot || !quest)
            return "";

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (!MonsterObjectiveIsUndeliverable(bot, objective))
                continue;

            if (!result.empty())
                result += "; ";
            result += DescribeUndeliverableObjective(objective.ID, uint32(objective.ObjectID));
        }

        return result;
    }
}

/// Item 948: for each open MONSTER objective of \a questId, the sources that credit it (DescribeCreditSources) or,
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

    std::vector<uint32> ParseIdList(std::string const& text)
    {
        std::vector<uint32> v;
        for (std::string_view tok : Trinity::Tokenize(text, ' ', false))
            if (Optional<uint32> id = Trinity::StringTo<uint32>(tok))
                v.push_back(*id);
        return v;
    }

    bool ParseFastForwardDest(std::string const& text, WorldLocation& out)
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
                e.Maps = ParseIdList(sConfigMgr->GetStringDefault(prefix + "Maps", ""));
                e.Quests = ParseIdList(sConfigMgr->GetStringDefault(prefix + "Quests", ""));
                e.WaitMs = uint32(std::max(0, sConfigMgr->GetIntDefault(prefix + "WaitSeconds", 0))) * IN_MILLISECONDS;
                if (e.Maps.empty() || e.Quests.empty())
                {
                    BotEvent("Debug", "startup", "start_fast_forward").By("framework").Str("problem", "no_maps_or_quests").Str("start", e.Name).Emit();
                    continue;
                }
                c.Starts.push_back(std::move(e));
            }
            c.HasDest[0] = ParseFastForwardDest(sConfigMgr->GetStringDefault("Bot.StartFastForward.Alliance", ""), c.Dest[0]);
            c.HasDest[1] = ParseFastForwardDest(sConfigMgr->GetStringDefault("Bot.StartFastForward.Horde", ""), c.Dest[1]);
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
    // Item 672: both halves - the in-memory cursor (BotMgr::_botRoutes) is what EnsureStarted ->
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
        // Item 631: a bot that has left the start map (this fast-forward's teleport, or one done before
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

    WorldLocation const& dest = ff.Dest[team];
    GuideEv("cursor", "fast_forward", bot, state).Str("kind", "map_not_questable").UInt("map", mapId).Str("start", start->Name).UInt("rewarded", rewarded).UInt("quests", uint32(start->Quests.size()))
        .UInt("skipped", skipped).UInt("level_before", uint32(levelBefore)).UInt("level", uint32(bot->GetLevel())).UInt("xp", bot->GetXP())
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
    state.StepAttempts = 0;   // item 775: a new route pass has no failed step
    state.FailStepIndex = UINT32_MAX;
    state.FastForwardWaitMs = 0;
    state.FastForwardLogged = false;

    bot->TeleportTo(dest);
    return true;
}

namespace
{
    /// Item 522: `Bot.StartParkExit.Maps` - start maps whose route ends parked (no successor, no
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
    // Item 828: how the next attempt of a bot opens when it is not a plain `fresh` one - set where the cause is known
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
    state.StepAttempts = 0;   // item 775: a new route pass has no failed step
    state.FailStepIndex = UINT32_MAX;
    state.RouteTransitions = 0;

    bot->TeleportTo(dest);
    return true;
}

void BotQuestMgr::EnsureStarted(Player* bot, State& state, uint32 now)
{
    if (state.Started)
        return;

    state.Started = true;
    RefreshStepBudget(state, now);

    // Resume the frontier the bot stopped at (patch 0034) when the persisted
    // cursor still applies; otherwise select the route it should be on and
    // let the pre-filter below seek past what it has already done.
    BotGuideRoute const* route = nullptr;
    uint32 step = 0;
    bool const resumed = ResumeRouteCursor(bot, route, step);

    // Item 485: guides finished in an earlier session are excluded from a fresh selection.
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

        // Item 790: death avoidance is this bot's own, from its route history - not
        // a guide-wide ledger of other bots' deaths.
        CharacterDatabasePreparedStatement* dstmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROUTE_HISTORY_DEATHS);
        dstmt->setUInt64(0, bot->GetGUID().GetCounter());
        if (PreparedQueryResult dres = CharacterDatabase.Query(dstmt))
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
        if (!route && !state.FinishedRoutes.empty())
            route = SelectRouteFor(bot, state, state.RefusedRoutes);   // everything fitting is finished: better a repeat than idling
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
    // Item 912: a resumed cursor keeps how its guide was entered; a selected route was not chained.
    state.RouteChained = false;
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()))
            state.RouteChained = cursor->GuideKey == route->Key && cursor->Chained;

    // Item 775: a resumed cursor carries the failed attempts of its step - 1 when the bot
    // relogged to retry it (`FailStep`), so the retry's own failure is the second and stops
    // the bot. It belongs to that (guide, step) only: a cursor resumed anywhere else starts
    // with none. 2 is a stop that was cleared (`.bots resume`, or the boot's other-build
    // delete): that bot starts the step over with a fresh budget *and* its relog retry.
    state.StepAttempts = 0;
    state.FailStepIndex = UINT32_MAX;
    if (resumed)
        if (BotRouteCursor const* cursor = sBotMgr->GetBotRouteCursor(bot->GetGUID()))
            if (cursor->GuideKey == route->Key && cursor->StepAttempts == 1 && cursor->FailStep != UINT32_MAX
                // Item 484: the failing step is an index into the route it was written against; with a
                // Zygor-step cursor it is carried only when it was the cursor's own step (then it is
                // that step's first row now), never as a stale index into a re-imported route.
                && (cursor->StepOrder == BOT_ROUTE_STEP_ORDER_NONE || cursor->FailStep == cursor->Step))
            {
                state.StepAttempts = cursor->StepAttempts;
                state.FailStepIndex = cursor->StepOrder == BOT_ROUTE_STEP_ORDER_NONE ? cursor->FailStep : step;
                // Item 823: a Zygor step of several rows resumes at its first row, but the row that failed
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
    // this bot cannot walk, which is exactly why the cursor was refused above
    // (roadmap item 250). Without this the old key survives until the bot advances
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
    if (uint32 const resumeMap = StepTargetMap(route, step); resumeMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, resumeMap))
    {
        // The router query runs only when the debug level is on, as the text line's arguments did.
        if (sLog->ShouldLog("bots", LOG_LEVEL_DEBUG))
            BotEvent("Travel", "plan", "step_off_map").Bot(bot).Str("guide", route->Key).UInt("step", step)
                .UInt("to_map", resumeMap).UInt("from_map", bot->GetMapId())
                .Bool("found", RouterReachesRouteMap(bot, route, step, resumeMap)).Emit();

        // Always active: `UpdateRouteTravel` starts the routed trip, or stops the bot
        // when the router finds none, instead of the steps running on the wrong map
        // (item 497).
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
        legs.Legs81 -= std::min(legs.Legs81, job.Base.Legs81);
        legs.Legs81Ground -= std::min(legs.Legs81Ground, job.Base.Legs81Ground);
        legs.Legs81Dry -= std::min(legs.Legs81Dry, job.Base.Legs81Dry);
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
        .UInt("legs", haveLegs ? legs.Legs : 0).UInt("legs_81", haveLegs ? legs.Legs81 : 0)
        .UInt("legs_81_ground", haveLegs ? legs.Legs81Ground : 0).UInt("legs_81_dry", haveLegs ? legs.Legs81Dry : 0)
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

// Item 668: any food aura (OBS_MOD_HEALTH) counts, whatever item, rule or table put it up - except
// Recuperate's heal, which food stacks with.
bool BotQuestMgr::IsEating(Player const* bot) const
{
    if (!bot)
        return false;
    uint32 const recuperate = BotConsumables::RecuperateHealSpell();
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_HEALTH))
        if (eff->GetId() != recuperate)
            return true;
    return false;
}

// Item 668: any mana drink aura (OBS_MOD_POWER, MiscValue POWER_MANA), including a combined food+drink item's.
bool BotQuestMgr::IsDrinking(Player const* bot) const
{
    if (!bot)
        return false;
    for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_POWER))
        if (eff->GetMiscValue() == POWER_MANA)
            return true;
    return false;
}

void BotQuestMgr::CheckRestEnd(Player* bot, State& state, uint32 now)
{
    // Item 471 run 5: how the last Recuperate (aura 1231418) ended, tracked every tick.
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
    // Item 669: a `rest ready` window closes the tick the bot is ready and has nothing left to sit out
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
    // Item 666: the mana of the window, which resource held it, and the consumables used inside it.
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
    state.RestMoveActive = false;   // item 719: a move to a safe point belongs to the window it served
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

// The guide side of the bot's routed trip (BotTravelHost): BotTravelMgr's executor reaches the mover, the step budget,
// the stop, the teleport-object exit, the teleport notice and the accounting spans of this bot's State through it.
struct BotQuestMgr::TravelHost final : BotTravelHost
{
    TravelHost(BotQuestMgr& mgr, Player* bot, State& state) : _mgr(mgr), _bot(bot), _state(state) { }

    BotMoveOutcome MoveTo(float x, float y, float z, float arrivalRange, bool allowFly, char const* caller,
        BotSteer::Issue* issue, BotArriveMetric metric) override
    {
        return _mgr.MoveToArriving(_bot, _state, x, y, z, arrivalRange, allowFly, caller, issue, metric);
    }
    void ForgetMoveTarget() override { _state.HasMoveTarget = false; }
    void ForgetApproach() override
    {
        _state.HasMoveTarget = false;
        _state.ApproachTarget.Clear();
        _state.ApproachDistance = 0.0f;
    }
    void RefreshStepBudget(uint32 now) override { _mgr.RefreshStepBudget(_state, now); }
    void HopFinished(uint32 now) override
    {
        _state.HasMoveTarget = false;
        _state.RouteTravelFailures = 0;
        _mgr.RefreshStepBudget(_state, now);
    }
    void TeleportedMidTrip() override
    {
        _state.HasMoveTarget = false;
        _state.RouteTravelActive = false;
        _state.TravelStartedStep = UINT32_MAX;
        _state.TravelCheckStep = UINT32_MAX;
    }
    void Stop(char const* reason, std::string const& detail) override { _mgr.StopForRoute(_bot, _state, reason, detail); }
    bool FindExitObject(WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) override
    {
        return _state.ExitObjectStep != _state.Step && _mgr.FindTeleportObjectExit(_bot, dest, exit, landing);
    }
    void TakeExitObject(GameObject const* exit) override
    {
        _state.HasMoveTarget = false;
        _state.ExitObjectStep = _state.Step;
        _state.ExitObject = exit->GetGUID();
        _state.ExitObjectUsedMs = 0;
        _state.ExitObjectChosenMs = getMSTime();
        _state.TravelStartedStep = UINT32_MAX;
    }
    bool CanIslandRecover() const override { return _state.IslandRecoverStep != _state.Step; }
    bool WalksOnly() const override
    {
        // MoveToArriving's rule: the step's |notravel or |walk keeps TryFlyTo out of its trip.
        BotGuideStep const* const current = _state.Route && _state.Step < _state.Route->Steps.size() ? &_state.Route->Steps[_state.Step] : nullptr;
        return current && (current->NoTravel || current->ForceWalk);
    }
    void TookIslandRecovery() override { _state.IslandRecoverStep = _state.Step; }
    bool TakeTeleport() override { return _mgr.TakeTeleport(_bot->GetGUID()); }
    void Diag(std::string const& reason) override { _mgr.DiagStep(_bot, _state, reason); }
    uint64 AttemptId() const override { return _state.EvAttemptId; }
    // The span's id is set (open) or cleared (close) before ActEdgeEnd: the segment it opens stamps the trip and hop ids.
    void OpenSpan(Span s, uint64& id, std::function<uint64(int64 at)> const& open) override
    {
        State::ActivitySnap& snap = SnapOf(s);
        int64 const at = ActEdgeBegin(_state);
        ActSnap(_state.Act, snap);
        id = open(at);
        snap.Open = id != 0;
        ActEdgeEnd(_state, at);
    }
    void CloseSpan(Span s, uint64& id, std::function<void(int64 at, BotSpanTotals const* totals)> const& close) override
    {
        State::ActivitySnap& snap = SnapOf(s);
        int64 const at = ActEdgeBegin(_state);
        BotSpanTotals const totals = ActTotals(_state.Act, snap);
        close(at, snap.Open ? &totals : nullptr);
        id = 0;
        snap.Open = false;
        ActEdgeEnd(_state, at);
    }

private:
    State::ActivitySnap& SnapOf(Span s) { return s == Span::Trip ? _state.Act.Trip : _state.Act.Hop; }

    BotQuestMgr& _mgr;
    Player* _bot;
    State& _state;
};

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
        // Item 751: a routed trip runs to its last hop (its `arrived` line) before the map counts as reached.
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

    state.CrossMapActive = true;
    if (bot->IsBeingTeleported())
        return CrossMapTravel::Travelling;

    // Item 751: the router plans and the bot runs the trip (`bot_stopped` 'route' when it finds none).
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

bool BotQuestMgr::IsCrossMapTravelling(Player* bot) const
{
    if (!bot)
        return false;
    State* const stp = FindState(bot->GetGUID());
    return stp && stp->CrossMapActive;
}

void BotQuestMgr::CancelCrossMapTravel(Player* bot)
{
    State* const stp = FindState(bot->GetGUID());
    if (!stp || !stp->CrossMapActive)
        return;
    if (stp->Trip.ForRoute)
        ClearTravelPlan(*stp);
    stp->CrossMapActive = false;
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
            holding->InstanceHoldMs = 0;
            holding->InstanceHoldLogMs = 0;
            GuideEv("step", "hold", bot, *holding).Str("kind", "back_on_world_map").UInt("map", bot->GetMapId())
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
    // Item 1069: and a route that walked into this instance itself leaves it the same way: an earlier row of the guide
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
            state.InstanceHoldMs = 0;
            state.InstanceHoldLogMs = 0;
            GuideEv("step", "hold", bot, state).Str("kind", "inside_own_instance").UInt("map", bot->GetMapId()).Str("guide", state.Route ? state.Route->Key : std::string()).UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0).Emit();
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

void BotQuestMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    // `acted` (counted below) is the calls that pass the ACTION_INTERVAL_MS throttle.
    BotPerf::Scope const perfScope(BotPerf::Id::QuestUpdateBot);

    if (!bot || !bot->IsInWorld())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Enabled", true))
        return;

    uint32 const now = getMSTime();
    State& state = StateFor(bot->GetGUID());
    // Item 961: the 14222 phase watch on map 654 - one line each time the bot's phase list, its Last Stand phase
    // aura 76642, its vehicle, its alive state or its 14221 reward changes, so an organic run shows where phase 179
    // comes and goes (vehicle exits, the 14221 turn-in, deaths and resurrects included).
    if (bot->GetMapId() == 654)
    {
        std::string phases = PhasingHandler::FormatPhases(bot->GetPhaseShift());
        bool const aura = bot->HasAura(76642);
        bool const rewarded = bot->GetQuestRewardStatus(14221);
        uint32 const flags = (aura ? 1u : 0u) | (bot->IsAlive() ? 2u : 0u) | (rewarded ? 4u : 0u);
        uint32 const vehicle = bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0u;
        if (phases != state.PhaseWatchPhases || flags != state.PhaseWatchFlags || vehicle != state.PhaseWatchVehicle)
        {
            BotGuideStep const* cur = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
            GuideEv("step", "watch", bot, state).Str("kind", "phase").Str("phases", phases).Bool("aura_76642", aura).Bool("alive", bot->IsAlive())
                .Int("vehicle", int64(vehicle)).Bool("q14221_rewarded", rewarded).Str("was_phases", state.PhaseWatchPhases)
                .Int("was_flags", state.PhaseWatchFlags == UINT32_MAX ? -1 : int32(state.PhaseWatchFlags)).Int("was_vehicle", int64(state.PhaseWatchVehicle))
                .UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
                .Real("z", bot->GetPositionZ()).UInt("zygor_step", cur ? cur->Order : 0u).UInt("quest", cur ? cur->QuestId : 0u).Emit();
            state.PhaseWatchPhases = std::move(phases);
            state.PhaseWatchFlags = flags;
            state.PhaseWatchVehicle = vehicle;
        }
    }
    // A teleport only concerns an open routed trip (BotTravelMgr::UpdateTrip reads it): off a trip it is dropped, so a teleport
    // before a trip opens never ends the next one.
    if (state.Trip.Mode != uint8(BotTravelMode::Routed))
        TakeTeleport(bot->GetGUID());
    // Item 942 gate: once a second for 45 s after a carried ride's set-down, the gates this update runs through.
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

    // Item 668: a GM-forced rest (`.bots rest`) holds the bot in place until its deadline; combat or
    // death drops it, and the window then goes stale and closes through CheckRestEnd above.
    if (state.ForcedRestUntilMs)
    {
        if (state.Halted || !bot->IsAlive() || bot->IsInCombat() || int32(state.ForcedRestUntilMs - now) <= 0)
            state.ForcedRestUntilMs = 0;
        else if (RestInPlace(bot, state, uint8(std::clamp(state.ForcedRestLine, 1.0f, 100.0f)), false))
            return;
        else
            state.ForcedRestUntilMs = 0;    // item 719: refused (a harmful spot, no safe point) - the bot carries on
    }

    // Item 775: a failed step queued this bot's logout (relog retry or stop) - nothing runs
    // until it lands. A stopped bot a GM logged in by hand stays online and idle, stop kept.
    if (state.Halted)
        return;
    if (IsStepStopped(bot->GetGUID()))
    {
        state.RestExit = "stopped";
        return;
    }

    // Item 751: a routed trip owns the step's clock (its own hold bounds a stuck hop): a fight, a meal or a vendor
    // visit on the way must not spend the step's 30 s interaction budget.
    if (state.Trip.Mode == uint8(BotTravelMode::Routed))
        RefreshStepBudget(state, now);

    if (!bot->IsAlive())
        return;

    // A movie the core started is playing on the client, which neither moves nor routes until it reports the movie
    // complete (BotMgr::CompleteBotMovie); the movie's own completion script may move the bot (38729's teleport).
    if (bot->GetMovie())
    {
        RefreshStepBudget(state, now);
        state.RestExit = "movie";
        return;
    }

    // Roadmap item 356: the party assist holds the route - no move, no skip, no cursor write.
    if (state.AssistHoldMs)
    {
        state.RestExit = "assist hold";
        return;
    }

    if (TryStartFastForward(bot, state, now))
        return;

    EnsureStarted(bot, state, now);

    if (state.Finished && TryStartParkExit(bot, state))
        return;

    if (state.Finished || !state.Route)
    {
        ForgetProgress(bot->GetGUID());     // item 487: a parked bot is not "stuck"
        return;
    }

    TrackProgress(bot, state, now);

    // Item 799: a held scripted event's end signal, before anything below can leave the step.
    NoteScriptedEventEnd(bot, state);

    // Item 485: the open route-history row (re-opened after a goal change / first tick).
    if (!state.Hist.Open)
        StampRouteEntry(bot, state);
    else
        TouchRouteHist(bot, state, now);

    if (state.LastRunMs && now - state.LastRunMs < ACTION_INTERVAL_MS)
        return;
    state.LastRunMs = now;
    BotPerf::CountActed(BotPerf::Id::QuestUpdateBot);
    ObserveQuestObjectives(bot, state);

    // Inside an instance that is not this guide's map the route is frozen (see
    // `HoldsRouteInInstance`): the steps' guide points are world coordinates
    // that cannot be reached from here, so executing them walks the bot into
    // the instance wall while the watchdogs give the quests up, skip their
    // successors and push the persisted cursor past steps that were never
    // executed. The same call logs the hold's beginning and end.
    if (HoldsRouteInInstance(bot))
    {
        // Deaths here are the instance's (a party bot pulled into a dungeon dies
        // to the dungeon's mobs), not this step's: the route is frozen and the
        // step below will be executed somewhere else, so its death count starts
        // clean when the hold ends.
        state.DeathCount = 0;
        return;
    }

    // Persist the cursor the previous ticks left behind (throttled; the guide
    // advances far faster than this on the pre-filter's bulk skips).
    MaybeSaveRouteCursor(bot, state, now);

    // The quest log holds what the *current* route can use (roadmap item 151). Its slots used to
    // be given back only by `FreeQuestLogSlot`, i.e. while an accept was already being refused and
    // one slot per accept - so the fleet sat at 34-35 of 35 with 499 of its 558 rows on quests no
    // step of the current guide names, the leftovers of every guide the bot had already left, for
    // up to 65 hours. Sweep them on the bot's own clock instead, so the log keeps the slots free
    // and an accept does not have to pay for its own.
    if (!state.LastLogSweepMs || now - state.LastLogSweepMs >= LOG_SWEEP_INTERVAL_MS)
    {
        state.LastLogSweepMs = now;
        SweepUnwantedLogQuests(bot, state);
    }

    // A route whose content is on another map: travel there first (a portal or a
    // boat) and only then execute its steps. The trip owns the bot until it lands,
    // so nothing below runs while it is active.
    // No step ever runs on a map other than the route's (item 497): a bot moved off
    // the route's map (a teleport, a death, a finished continent) takes the same
    // trip / abandon path a freshly selected off-map route does.
    // A step-point gameobject use whose spell teleported the bot off the route's
    // map (the allied DK Death Gate, item 506): the use is done once its credit
    // landed, so the step ends before the off-map check below can abandon it.
    if (state.GoUseBefore >= 0 && state.Route && state.Step < state.Route->Steps.size())
        if (uint32 const q = state.Route->Steps[state.Step].QuestId)
            if (bot->GetQuestStatus(q) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, q) > state.GoUseBefore)
            {
                InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, q, "credited").UInt("gameobject", state.GoUseEntry).Emit();
                Advance(bot, state);
            }

    // The same for an objective step whose credit came with a teleport off its map: the
    // Mechagon teleporter (area trigger 6, item 616) casts 312593 to Stormwind and credits
    // quest 58146 on entry. The step is done, so it must not send the bot back to map 2268.
    if (state.Route && state.Step < state.Route->Steps.size() && !bot->IsBeingTeleported())
    {
        BotGuideStep const& step = state.Route->Steps[state.Step];
        uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        if (step.QuestId && step.Action == BotGuideAction::Objective && stepMap != BotGuideRoute::MAP_UNKNOWN
            && !OnStepMap(bot, stepMap) && IsStepSatisfied(bot, step, step.QuestId))
        {
            state.EvDoneWhy = "left_map_with_it";
            Advance(bot, state);
        }
    }

    // Item 887: a step the offline compiler proved dead (`bot_guide_step_defect`: its quest, its starter or its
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

    // Item 861: the step's Zygor `|next` jumps, before any trip to the step's map: a jump that fires on entry
    // (the Chromie Time era dispatch) moves the cursor before the bot travels to a step it leaves at once.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
        ApplyStepJumps(bot, state);

    // A step on another map whose Zygor `|only if` excludes this bot (the other faction's capital leg after a
    // faction split) is skipped here, as the step itself would skip it, before it can start a trip to that map.
    if (!state.RouteTravelActive && !bot->IsBeingTeleported())
    {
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

    if (uint32 const stepMap = StepTargetMap(state.Route, state.Step);
        !state.RouteTravelActive && state.Route && stepMap != BotGuideRoute::MAP_UNKNOWN
        && !OnStepMap(bot, stepMap) && !bot->IsBeingTeleported())
    {
        state.RouteTravelActive = true;
        state.RouteTravelLogMs = 0;
    }

    // Item 810: a route-travel leg is travelling - the target layer answers what catches the bot.
    if (state.RouteTravelActive && RunTargetLayer(bot, state, nullptr))
    {
        state.RestExit = "target layer";
        return;
    }

    if (state.RouteTravelActive && UpdateRouteTravel(bot, state, now))
    {
        state.RestExit = "travel";
        return;
    }

    // Seek the cursor past the parts of the route this bot has already done. Every
    // restart re-selects the route from its first step, so without this the bot
    // walks hundreds of yards to each finished step - or to a quest it is not
    // even on - just to find out on arrival that there is nothing to do there.
    // Item 934: the credits the pet actions of a possessed unit earned, one line per objective (also the last one,
    // which completes the quest and lets the skip pass below move the cursor on).
    TrackPetActionCredits(bot, state);

    // Item 1054: a self-buff use's outcome (its aura on the bot, or not) before the skip pass reads the aura.
    NoteSelfBuffAura(bot, state);

    if (uint32 skipped = SkipSatisfiedSteps(bot, state, MAX_STEP_SKIP))
        BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key)
            .UInt("n", skipped).UInt("now_at", state.Step).UInt("steps", state.Route->Steps.size()).Emit();

    // Item 825: the step the bot works on now, written once each time it changes (advance, skip, rewind, stage, resume).
    if (state.Route && state.Step < state.Route->Steps.size() && (state.EvRoute != state.Route || state.EvStep != state.Step))
    {
        BotGuideStep const& cur = state.Route->Steps[state.Step];
        // Item 1063: a flight leg launched for the step the bot left is not flown on to a target the new step does not want
        // (TryFlyTo keeps a launched leg against every other target until it lands). It is kept when the new step's point
        // lies within STEP_LEG_KEEP_YD of the leg's target, or of the previous step's point (the same destination - a
        // routed trip's fly hop goes to a point on the way, 100-3000 yd short of the step's point); a step without a point
        // ends it. A direct leg's target lies within 13 yd of its step's point (the NPC's live position, a kill spawn;
        // 191 legs in the item 1059/1105 event logs), the next row of one step_order shares its point.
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
        // Item 1006: the island recovery is once per visit of a step; a step entered again (a rewind, a stage) has it again.
        state.IslandRecoverStep = UINT32_MAX;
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
        state.GotoFloorCache = State::GotoFloor{};   // item 1105: DoGoto's walk floor is the open step's
        // Item 961: the bot's phase list and 76642 at every Gilneas guide step open from step_order 35 on.
        if (bot->GetMapId() == 654 && cur.Order >= 35)
            ev.Str("phases", PhasingHandler::FormatPhases(bot->GetPhaseShift())).Bool("aura_76642", bot->HasAura(76642))
                .UInt("area", bot->GetAreaId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY());
        // Item 961: what a kill step can see the moment it opens - the bot's phase list and the alive objectives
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

    if (state.Step >= state.Route->Steps.size())
    {
        CloseAttemptEvent(state, "interrupted", "route_end");
        // The route ended but a quest it started may still be open (its
        // turn-in timed out earlier, or an objective was unsupported). Rewind
        // to the earliest unresolved quest instead of giving up on it.
        // Item 861: a step's `|next "<guide>"` jump moved the cursor here; the guide it names is the successor
        // (Zygor leaves the guide at once, so no rewind to the guide's other open quests).
        std::string const jumpGuide = std::move(state.JumpGuide);
        state.JumpGuide.clear();
        if (jumpGuide.empty() && RewindToUnfinishedQuest(bot, state))
            return;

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
                next = nullptr;   // item 614: the chain must not walk back into a guide travel refused

            // Cross-map: the chain may name a guide on another continent (Swamp of
            // Sorrows -> Winterspring, Blasted Lands -> Hellfire Peninsula). A
            // portal or a boat can carry the bot there, and then the guide is
            // playable - so that guide is what the chain means, and the trip is
            // part of the transition. Only when no mode crosses is `GetNextRoute`'s
            // on-map successor used, as before. Both judge the guide by its start
            // map (its first located step), so a guide that opens on the bot's map
            // is walked from there, not travelled to.
            if (BotGuideRoute const* offMap = jumpGuide.empty()
                    ? sBotGuideMgr->GetNextRouteRaw(state.Route->Key, sBotGuideMgr->FactionOf(bot))
                    : sBotGuideMgr->GetJumpRouteRaw(jumpGuide, sBotGuideMgr->FactionOf(bot)))
            {
                if (!refusedKey(offMap) && offMap->StartMapId != BotGuideRoute::MAP_UNKNOWN && offMap->StartMapId != bot->GetMapId()
                    && RouterReachesRouteMap(bot, offMap, 0, offMap->StartMapId)
                    && std::find(deadly.begin(), deadly.end(), offMap->Key) == deadly.end()
                    && !BotGuideMgr::OpeningPrerequisiteBlock(bot, *offMap)
                    && sBotGuideMgr->GuideValidOrLog(bot, offMap->Key)      // item 743
                    // Item 1045: a mostly-dead successor GetNextRoute replaced with a non-dead guide stays replaced.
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
                // Item 912: a guide entered through the chain or a step jump is the guide's own successor, even a
                // side guide (Chromie Time -> the Dragonflight intro): the cursor says so, and a relog keeps it.
                state.RouteChained = true;
                SaveRouteCursor(bot, state);
                GuideEv("selection", "selected", bot, state).Str("guide", nextKey).UInt("steps", nextSteps).Str("via", "next_guide")
                    .Bool("travelling", state.RouteTravelActive).UInt("next_map", nextMap)
                    .Str("jump", jumpGuide.empty() ? "" : (jumpGuide == nextKey ? "taken" : "not_taken")).Str("jump_guide", jumpGuide).Emit();
                return;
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
                return;
            }

            GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "parking").Str("why", "no_successor_none_fits")
                .UInt("level", bot->GetLevel()).Emit();
        }

        TouchRouteHist(bot, state, now);
        WriteRouteExit(bot->GetGUID(), state, "park", "");
        state.Finished = true;
        StopCombat(bot, state);
        GuideEv("cursor", "finished", bot, state).Str("guide", state.Route->Key).Str("result", "finished").Emit();
        return;
    }

    // No step runs on a map other than its own (item 497), whichever path moved
    // the cursor here - a travel reselect, the satisfied-step seek, the guide
    // chain. Its coordinates would be read on the bot's map (item 717: a map-0
    // point flown to on map 870, off the continent into fatigue); the trip to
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
        return;
    }

    BotGuideStep const& step = state.Route->Steps[state.Step];

    // Remember the quest the current step belongs to. `use` steps carry no
    // quest id, but they follow the `accept` of the quest they belong to, so
    // this lets DoUse resolve the objective to use the item on.
    if (step.QuestId)
        state.CurrentQuest = step.QuestId;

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
    // up on it" (roadmap item 90).
    bool const objectiveLeg = step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
        || step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Objective
        || step.Action == BotGuideAction::Complete || step.Action == BotGuideAction::Use
        || step.Action == BotGuideAction::Cast || step.Action == BotGuideAction::Click;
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
            // Item 484: a credit ends a bound row's wait/idle state (the next wait is a new one).
            state.BoundWaitStep = UINT32_MAX;
            state.BoundWrapGroup = UINT32_MAX;
            state.BoundIdleRows = 0;
            RefreshStepBudget(state, now);
            state.RetryCount = 0;
            state.HazardAvoidCount = 0;
            state.DeathCount = 0;
        }
        else
            state.ProgressData = progress;
    }

    // A step that keeps killing the bot cannot be executed by it: the corpse-recovery
    // layer revives the bot at full health a few seconds later, so without this the
    // deaths themselves keep the step's watchdog fed and the route never moves. The
    // way out is the watchdog's own - an objective quest step hands its quest to the
    // triage ledger and the route stops running that quest's steps; a step that only
    // carries the bot somewhere is skipped. The counter is cleared by objective
    // progress above and by Advance, so only deaths that bought no progress count.
    if (state.DeathCount >= DEATH_GIVEUP_COUNT)
    {
        // Item 775: an ordinary stop (relog retry, then `bot_stopped`), never a skip.
        uint32 const questId = ResolveStepQuest(state, step);
        std::string const detail = "died " + std::to_string(state.DeathCount) + " time(s) at this step ("
            + ActionName(step.Action) + "), no progress";

        if (objectiveLeg && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            RecordProblem(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
        FailStep(bot, state, questId, PROBLEM_STEP_KILLS_BOT, detail);
        return;
    }

    // Watchdog: a step that cannot be executed (unsupported objective, missing
    // NPC, client scene, ...) must not stall the whole route. This is checked
    // *before* hazard avoidance: resting the step budget on every hazard would
    // otherwise let a bot that re-enters an effect reset its own watchdog and
    // never advance (the Northshire Vineyards fire is exactly such a trap).
    //
    // The step's budget is its *interaction* one now (roadmap item 110):
    // `StepInteractionTimeout` is the same computation this used to do inline
    // (all of it tunable at runtime, `.reload config`, in seconds), read here and
    // by the phase hand-over's log. The walk to the step's target is charged to
    // the travel clock below instead.
    uint32 const travelTimeout = ConfigSecondsToMs("Bot.Questing.TravelTimeout", TRAVEL_STEP_TIMEOUT_MS / 1000);
    uint32 const timeout = StepInteractionTimeout(bot, step);

    // The interaction clock of the step's two budgets (see State::BudgetPhase):
    // the ticks the action did not ask to walk are what this bounds, so a distant
    // target no longer spends it walking (that is the travel clock's job, checked
    // at the end of the tick where the action's own answer is known).
    uint32 const interactCharged = state.ChargedMs(State::BudgetPhase::Interact, now);

    if (state.Phase == State::BudgetPhase::Interact && state.BudgetStartedMs && interactCharged > timeout)
    {
        AbandonSpentStep(bot, state, step, timeout, /*travel*/ false);
        return;
    }

    // A step that repeatedly drives the bot into a ground hazard is not going
    // to complete; skip it rather than oscillating forever.
    if (state.HazardAvoidCount >= 5)
    {
        GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order).Str("action", ActionName(step.Action))
            .Str("kind", "ground_hazard").Emit();
        Advance(bot, state);
        return;
    }

    // Ground hazards (standing fires, etc.) take precedence over the current
    // step, and over a cast in flight (roadmap item 468): a channelled quest item
    // or hearthstone (up to 10 s) must not keep the bot standing in the effect, so
    // AvoidHazards cancels the cast once it has a threat and an escape point. A
    // casting bot with no hazard falls through to the wait below.
    if (AvoidHazards(bot, state))
    {
        state.RestExit = "hazard";
        return;
    }

    // Item 934: a Zygor `|petaction N` step is played with the unit the bot possesses (the Eye of Acherus for 12641):
    // the body stays, the unit flies to the step's point and fires its pet-bar slot. Ahead of the cast gate below:
    // the possession is the body's channel (51852 stays CURRENT_CHANNELED_SPELL while the Eye is possessed), which
    // that gate would wait out forever.
    if (DrivePossessedUnit(bot, state, step))
        return;

    // Otherwise a cast or channel in flight must not be disturbed by this
    // controller: a spell with the Movement interrupt flag - the hearthstone the
    // travel executor starts (patch 0051), and the guide's quest-item use (patch
    // 0015) - is cancelled the moment the caster starts moving, so the walk below
    // has to wait the cast out (at most 10 s for the hearthstone).
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        // Item 471 run 5: the Recuperate cast itself is "casting" - it must keep the hold fresh,
        // or the gate (which this return precedes) goes stale 750 ms into the rest.
        // Item 666: a `rest mana` window compares mana (100 without a pool), any other health.
        float const restResource = state.RestLastMana
            ? (bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f) : bot->GetHealthPct();
        // Item 669: a `rest ready` window stays held while the bot is not ready, or still channels / sits
        // (the rotation's cancel_channel rule needs `resting` true to stand it up).
        bool const restHeld = state.RestReady
            ? (!sBotRotationMgr->IsReadyForCombat(bot) || RestAuraUp(bot))
            : restResource < state.RestLine;
        if (state.RestActive && state.Step == state.RestStep && !bot->IsInCombat() && restHeld)
        {
            state.RestHeldMs = now;
            return;
        }
        state.RestExit = "casting";
        return;
    }
    state.RestExit = "step action";

    // Item 1054: the aura an earlier self-buff use row of this quest put up is kept up on the quest's later rows
    // (a death, a relog or a rewind lands past the use row), before the row - or a walk, or a fight - acts.
    if (KeepSelfBuffUp(bot, state, step))
    {
        state.RestExit = "self-buff keep-up";
        return;
    }

    // A fight that is going badly is broken off here, before any step action can
    // re-engage it (roadmap item 106): the bot walks out of the pack it cannot
    // beat, and comes back once it is out of the fight and back on its feet. A
    // fire underfoot is the more immediate danger, so this runs after hazard
    // avoidance - and before every step action, which is what keeps the step
    // from walking the bot back into the mobs it is running from.
    sBotTargetMgr->Sample(bot, state.Layer);
    // Item 813: grab_and_go's leaving phase is its own walk away (and its own `fight_back`) - and a cursor that
    // just advanced off a grab_and_go step is the target layer's to decide this tick (it starts the leaving when
    // an attacker is on), not a retreat's.
    bool const grabAdvanced = state.Layer.Situation == BotSituation::GrabAndGo && !state.Layer.GrabHeld
        && TargetHintKey(state, &step) != state.Layer.SituationStep;
    if (!state.Layer.Leaving && !grabAdvanced && RetreatFromFight(bot, state))
        return;

    // Item 810: the target layer owns every fight - the attackers, the party's, whatever stands in
    // the way and the step's own objectives (the step names them to it). The step action runs only
    // on a tick it yields.
    if (RunTargetLayer(bot, state, &step))
        return;

    DiagEnterStep(bot, state, step);

    // Zygor's `|invehicle` (roadmap item 84): the guide expects a vehicle or a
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
        return;

    if (step.InVehicle)
    {
        // A quest vehicle the bot can board the way a player does - right-clicking a
        // creature whose npc_spellclick_spells row (and its conditions) accept this bot,
        // Crowley's Horse 44427 for 14212 - is ridden: the leg holds while the bot is
        // seated and casts the vehicle's own spells at the quest's targets. Only a leg
        // with no such vehicle (a client scene) is skipped.
        if (DriveVehicleLeg(bot, state, step))
            return;

        DiagStep(bot, state, "guide marks this leg `|invehicle`: a vehicle/scene the framework cannot drive, skipping");
        Advance(bot, state);
        return;
    }

    // Item 508: Zygor's `|only if` / `|future`, once per step entry. A false `only` expression skips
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
                DiagStep(bot, state, "cond only=false skip", failing);
                BotGuideCondMaybeLogCounters();
                // Item 484: a bound row that does not apply to this bot hands over to a row of its
                // group that does; only a group none of whose rows applies is left.
                if (step.Bound)
                {
                    uint32 const before = state.Step;
                    NextBoundRow(bot, state);
                    if (state.Step != before)
                        return;
                    uint32 first = 0, end = 0;
                    BoundGroupRange(state, state.Step, first, end);
                    while (state.Route && state.Step < end && state.Step < state.Route->Steps.size())
                        Advance(bot, state);
                    return;
                }
                Advance(bot, state);
                return;
            }
        }
        if (step.HasFuture && step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE && !bot->IsQuestRewarded(step.QuestId))
            DiagStep(bot, state, "cond future: quest not in log, acting anyway");
        BotGuideCondMaybeLogCounters();
    }

    // Start the routed trip to the step's travel target: the same place the
    // step-entry diagnostic above reports the guide point from. A cast in
    // progress (a hop's spell, a mount) must not be cancelled by the step's own
    // action (a walk, an attack) in the same tick.
    if (DriveTeleportObjectExit(bot, state))
        return;
    if (WalkInFirst(bot, state, step))
    {
        state.RestExit = "walk in";
        return;
    }
    StartStepTravel(bot, state, step);

    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return;

    // Item 571 P1: between guide steps (and right after a turn-in, whose next tick lands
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
        return;
    }

    // A routed trip owns the bot's movement: the step's own action would walk the
    // bot away from the hop it is heading to and, once a flight has started,
    // cannot be allowed to run at all. Checked after StartStepTravel above, which
    // is what arms the trip.
    // Item 1021: a `use` row whose creature is already in the item spell's reach ends the step's walk there and acts, as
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
    if (UpdateTravelPlan(bot, state))
        return;

    // Whatever landed the killing blow, its corpse is looted here: a `collect`
    // step kills the drop source of its item objective just like a `kill` step.
    LootKilledTarget(bot, state);

    // A quest this route already gave up on (see the timeout path above) is not entered again:
    // its steps are skipped as a unit, which is what keeps a data gap from costing the route.
    if (step.QuestId && state.GivenUpQuests.count(step.QuestId))
    {
        AdvancePastQuest(bot, state, step.QuestId);
        return;
    }

    // Item 484: a bound row is done by its step's complete condition (or a finished quest) and
    // by nothing else; the whole group is stepped past at once.
    if (step.Bound && IsBoundStepDone(bot, step))
    {
        AdvancePastBoundGroup(bot, state);
        return;
    }

    // A step whose *targets* the core resolves above this bot is refused here,
    // before the walk-in and the first attack (roadmap item 101): the death
    // counter below stays the last resort for everything that actually reaches
    // combat. Route-content selection (item 97) can only see a guide's band, and
    // the guides are zone-wide (one 10..30 band for all of Duskwood), so a
    // per-step answer is the only place the *fight* can be judged before it
    // happens.
    if (objectiveLeg && RefuseTargetAboveBot(bot, state, step))
        return;

    // The index the travel-clock check after the action belongs to: every cursor
    // move (`Advance`, a rewind, a guide transition) restarts the step's clocks,
    // so a step the action already moved past cannot be abandoned by the check.
    uint32 const stepIndex = state.Step;

    // The tick's action decides the step's phase (roadmap item 110): this call
    // says "the bot is in position, so the interaction clock runs", and the walk
    // each action issues through `WalkToTarget` moves the charge back to the
    // travel clock. Every action therefore either walked this tick (travel) or
    // did not (interaction) - no action has to remember to say which, and the
    // tick that finally reaches the target is an interaction tick, which is what
    // keeps the arrival from being skipped by the travel budget.
    BeginInteractPhase(state, now);

    // Item 484: while a bound row's handler runs, an `Advance` it asks for (a hint reached, a
    // target not found) stays inside the step's group - see Advance.
    state.BoundGuard = step.Bound;

    // Item 861: a step whose only completion is its entry jumps (`Choose an Expansion |complete false`) holds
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
        return;
    }

    // Item 799: a scripted-event step is started and held by its executor; the switch below is its act phase.
    if (step.HasScriptedEvent() && DoScriptedEvent(bot, state, step))
        return;

    // Item 916: a talk/target line naming several `##ids` acts on the nearest living one of them.
    BotGuideStep narrowedStep;
    BotGuideStep const* actStep = &step;
    if ((step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Target) && step.TargetIds.size() > 1)
    {
        Creature* nearest = nullptr;
        for (uint32 entry : step.TargetIds)
            if (Creature* c = bot->FindNearestCreature(entry, BOT_CREATURE_SEARCH_RANGE, true))
                if (!nearest || bot->GetDistance(c) < bot->GetDistance(nearest))
                    nearest = c;
        narrowedStep = step;
        narrowedStep.TargetIds.clear();
        if (nearest)
            narrowedStep.NpcId = nearest->GetEntry();
        actStep = &narrowedStep;
    }

    {
    BotGuideStep const& step = *actStep;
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
        // Zygor's gameobject click (`click Kurzen Cage##4154`, roadmap item 103):
        // a step of its own now that the compiler carries the object it names.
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
            if (step.NpcId)
            {
                state.LastInteractNpcId = step.NpcId;

                if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId))
                    break;      // walking to the NPC, or credited it

                if (CreditNpcGossipObjective(bot, state, step))
                    break;      // walking to the NPC, picking its scripted gossip, or credited it

                DiagStep(bot, state, "recorded interaction NPC " + std::to_string(step.NpcId)
                    + " for the next objective step");
            }
            else if (step.QuestId)
            {
                // A `talk` leg naming no NPC (Zygor `talk with Highlord Darion
                // Mograine |q 58902/1`, roadmap item 506): the interaction is the
                // scripted gossip option of the NPC standing at the step point, or
                // the quest's TALKTO objective.
                if (CreditGossipSelectObjective(bot, state, step))
                    break;
                if (CreditTalkToObjective(bot, state, step.QuestId))
                    break;
                // Item 775: an id-less talk line (item 780's `talk_unbound`) stops the bot.
                DiagStep(bot, state, "talk/target step without an npc id");
                FailStep(bot, state, step.QuestId, STOP_TALK_NO_NPC, "`" + step.NpcName
                    + "`: the step names no npc id and no gossip/TALKTO objective of the quest credited at its point");
                break;
            }
            else
            {
                DiagStep(bot, state, "talk/target step without an npc id");
                FailStep(bot, state, 0, STOP_TALK_NO_NPC, "`" + step.NpcName + "`: the step names no npc id and no quest");
                break;
            }
            Advance(bot, state);
            break;
        case BotGuideAction::Ding:                                 DoDing(bot, state, step); break;
        // Zygor's `|tip` text (item 777's compile carries it on leveling guides too): words for
        // the player, nothing to execute - the line is read, not skipped on a defect.
        case BotGuideAction::Tip:
            DiagStep(bot, state, "tip line (text for the player, nothing to execute)");
            Advance(bot, state);
            break;
        default:
            DiagStep(bot, state, std::string("no handler for step action ") + ActionName(step.Action));
            FailStep(bot, state, 0, STOP_NO_HANDLER, std::string("the controller has no handler for step action `")
                + ActionName(step.Action) + "`");
            break;
    }
    }
    state.BoundGuard = false;

    // The travel clock of the step's two budgets (roadmap item 110), checked
    // *after* the action: only the action knows whether the walk this tick asked
    // for is the one that arrived, and a bot that arrives on the tick its walk
    // runs out of budget must get its interaction rather than a skip. An action
    // that walked again while the travel budget was already spent is the step
    // whose target this bot cannot reach - a data/pathing defect the ledger
    // records (PROBLEM_OBJECTIVE_UNREACHABLE) instead of the walk being
    // mistaken for an uncreditable objective. `Advance` (which every action that
    // ends a step calls) zeroes both clocks, so a step that already moved on
    // cannot be abandoned here.
    // The arrival (roadmap item 110's own log line, Bot.Questing.Debug): the
    // action ran and did *not* ask to walk, so the approach just ended and the
    // step's interaction budget is what will be spent from here. A walking tick
    // ends with the phase on Travel instead, which just re-arms the line.
    if (state.Phase == State::BudgetPhase::Travel)
        state.TravelHandoverLogged = false;
    else
        LogTravelHandover(bot, state);

    uint32 const travelCharged = state.ChargedMs(State::BudgetPhase::Travel, getMSTime());

    if (state.Phase == State::BudgetPhase::Travel && state.BudgetStartedMs
        && state.Step == stepIndex && state.Route && state.Step < state.Route->Steps.size()
        && travelCharged > travelTimeout)
    {
        AbandonSpentStep(bot, state, state.Route->Steps[state.Step], travelTimeout, /*travel*/ true);
        return;
    }
}

BotQuestMgr::State* BotQuestMgr::FindState(ObjectGuid guid) const
{
    // Item 436: _states is a shared std::map reached from every map-update thread.
    // Nodes are stable, so the lock only has to cover the tree walk / insert / erase.
    std::lock_guard<std::mutex> lock(_statesMutex);
    auto& states = const_cast<std::map<ObjectGuid, State>&>(_states);
    auto itr = states.find(guid);
    return itr == states.end() ? nullptr : &itr->second;
}

BotQuestMgr::State& BotQuestMgr::StateFor(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_statesMutex);
    return _states[guid];
}

void BotQuestMgr::StopBot(ObjectGuid guid, char const* endedBy)
{
    std::lock_guard<std::mutex> lock(_statesMutex);
    if (_pendingGoalChange.erase(guid))
        --_pendingGoalChangeCount;
    auto itr = _states.find(guid);
    if (itr != _states.end())
    {
        // Item 829: the open segment ends as the logout / shutdown first; the spans close after it with no new segment.
        {
            State& st = itr->second;
            int64 const at = BotEventLog::NowMs();
            ActFlush(st.Act, at);
            ActSegEnd(st, at, endedBy);
            st.Act.Ending = true;
        }
        // Item 832: a retreat still open at logout closes with it.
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

// --- Item 829: per-update accounting ---------------------------------------------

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

// --- Item 775: a step the bot cannot complete stops it ------------------------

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
                CharacterDatabase.DirectExecute(Trinity::StringFormat(
                    "REPLACE INTO bot_stop_release (guid, guide_key, step, quest_id, reason, stop_build, release_build) "
                    "VALUES ({}, '{}', {}, {}, '{}', '{}', '{}')", guid, guideEsc, step, questId, reasonEsc, stopEsc, escaped).c_str());
            }
            ++stale;
            released.push_back(guid);
            BotEvent("Pool", "park", "released").By("framework").GuidCounter(guid).Str("reason", "build_changed")
                .Str("guide", guide).UInt("step", step).Str("stop_reason", reason)
                .Str("stop_build", stopBuild).Emit();
        } while (result->NextRow());
    }
    for (uint64 guid : released)
        CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "DELETE FROM bot_stopped WHERE guid = {} AND build <> '{}'", guid, escaped).c_str());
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
    CharacterDatabase.DirectExecute(Trinity::StringFormat(
        "DELETE FROM bot_stopped WHERE guid = {}", guid.GetCounter()).c_str());
    CharacterDatabase.DirectExecute(Trinity::StringFormat(
        "DELETE FROM bot_stop_release WHERE guid = {}", guid.GetCounter()).c_str());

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
        CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "REPLACE INTO bot_stopped (guid, kind, guide_key, step, quest_id, reason, detail, attempts, build, stopped_at) "
            "VALUES ({}, 'quest', '{}', {}, {}, '{}', '{}', {}, '{}', NOW())",
            bot->GetGUID().GetCounter(), g, stepIndex, questId, r, d, uint32(state.StepAttempts), b).c_str());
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
    float const radius = std::max(10.0f, sConfigMgr->GetFloatDefault("Bot.Questing.GrindRadius", GRIND_RADIUS_DEFAULT));
    uint32 const budgetMin = uint32(std::max(1, sConfigMgr->GetIntDefault("Bot.Questing.GrindBudget", int32(GRIND_BUDGET_MIN_DEFAULT))));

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

    // Item 810: the target layer fights the grind - its `grinding` situation ranks the grind
    // area's mobs, and it counts the kills - so this runs on a tick it had nothing to engage.
    if (bot->GetDistance2d(state.GrindX, state.GrindY) > radius)
    {
        DiagStep(bot, state, "walking back to the grind area", gate);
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
    DiagStep(bot, state, "grind: no killable mob in range yet", gate);
    return true;
}

void BotQuestMgr::DoDing(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.DingLevel)
    {
        DiagStep(bot, state, "ding step without a level");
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

namespace
{
// A pure turn-in quest: QUEST_TYPE_TURNIN, no objective that is required, and no gameobject starter
// nor a creature starter that is not also its ender. Only such a quest is handed in at its ender by
// an `accept` step; every other turn-in-typed quest accepts through the normal path. A starter that
// is its own ender (King Genn Greymane 36332, 14375) is the client's case too: the questgiver offers
// a turn-in-typed quest straight as its hand-in (WorldSession::HandleQuestgiverQueryQuestOpcode).
bool IsPureTurnInQuest(Quest const* quest)
{
    if (!quest || !quest->IsTurnIn())
        return false;
    if (sBotGuideMgr->GetQuestStarterGameObject(quest->GetQuestId()))
        return false;
    for (uint32 starter : sBotGuideMgr->GetQuestStarters(quest->GetQuestId()))
        if (!IsQuestEnderCreature(quest->GetQuestId(), starter))
            return false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
            return false;
    return true;
}
}

bool BotQuestMgr::IsStepSatisfied(Player* bot, BotGuideStep const& step, uint32 questId) const
{
    // Item 484: a bound row has one done rule, whatever its action.
    if (step.Bound)
        return IsBoundStepDone(bot, step);

    QuestStatus const status = bot->GetQuestStatus(questId);
    bool const rewarded = status == QUEST_STATUS_REWARDED || bot->IsQuestRewarded(questId);
    // Item 508: a `|future` step is performed before the quest is in the log, so NONE is not "done".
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
            // Item 861: one alternative of an `|or` accept group - any alternative held or done satisfies it.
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
        // Item 706: a `collect` of a source item (not an objective of its quest,
        // IsCollectSourceItemStep) is also done once the bot holds the item - the
        // quest only finishes after a later step turns it into the objective item.
        case BotGuideAction::Collect:
            return finished || (IsCollectSourceItemStep(step) && bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true));
        // An objective step whose `|complete` is a zone change made through a portal at its point is done
        // once the bot is in that zone, not when its quest is complete (FindStepZoneExitCaster).
        case BotGuideAction::Objective:
            return finished && !FindStepZoneExitCaster(bot, step);
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Complete:
        case BotGuideAction::Use:
        case BotGuideAction::Click:
        case BotGuideAction::Cast:
        case BotGuideAction::Buy:
            return finished;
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
    if (!state.Route)
        return 0;

    ScopedValue<char const*> const closeAs(state.EvAdvanceAs, "skipped");
    uint32 skipped = 0;
    uint32 lastQuest = state.CurrentQuest;

    while (skipped < maxSteps && state.Step < state.Route->Steps.size())
    {
        // Item 861: the step's jumps on every skip pass (a pending completion jump, then the entry jumps).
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
        bool const satisfied = questId && IsStepSatisfied(bot, step, questId);

        // Item 586: an unbound step's Zygor `|complete` is ORed with the action's done rule, on every pass
        // (also a step with no quest id). An unknown/unparsed row counts false. The per-kind counters are fed
        // only by the advancing evaluation, so a step that stays false does not grow them each tick. A bound
        // row keeps its item 484 rule (IsBoundStepDone).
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
            DiagStep(bot, state, "cond complete=true advance", satisfiedAlt);
            BotGuideCondMaybeLogCounters();
            Advance(bot, state);
            ++skipped;
            continue;
        }

        if (!satisfied)
            break;                              // the live frontier: stop here
        // Item 1059: a `|walk` row is walked through, not skipped, while a row after it still needs doing.
        if (step.ForceWalk && ForceWalkLeadsIn(bot, state, state.Step, questId))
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
    // Item 861: a completion jump the last Advance chose.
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
    // used to restart the step's budget on every death and the timeout that was
    // supposed to end the loop never fired (roadmap item 90). The first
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
        .Real("recover_pct", sConfigMgr->GetFloatDefault("Bot.Retreat.RecoverPct", BOT_RETREAT_RECOVER_PCT))
        .UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
    state.RetreatActive = false;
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
    // Item 487. Cheap throttle: the clocks are minutes long.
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
            if (PreparedQueryResult res = CharacterDatabase.Query(sel))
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

    uint32 const levelLimit = uint32(std::max<int32>(0, sConfigMgr->GetIntDefault("Bot.Problems.LevelStallMinutes", 60)));
    uint32 const stepLimit = uint32(std::max<int32>(0, sConfigMgr->GetIntDefault("Bot.Problems.StepDwellMinutes", 20)));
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
    levelLimitMin = uint32(std::max<int32>(0, sConfigMgr->GetIntDefault("Bot.Problems.LevelStallMinutes", 60)));
    stepLimitMin = uint32(std::max<int32>(0, sConfigMgr->GetIntDefault("Bot.Problems.StepDwellMinutes", 20)));
    std::vector<StuckInfo> out;
    uint32 const now = getMSTime();
    std::lock_guard<std::mutex> lock(_stuckMutex);
    for (auto const& [guid, entry] : _stuckSnap)
        if (now - entry.first < 60000)      // a bot that stopped ticking (offline / non-Questing / parked) drops out
            out.push_back(entry.second);
    return out;
}

void BotQuestMgr::SaveRouteCursor(Player* bot, State& state)
{
    if (!bot || !state.Route || state.Route->Key.empty())
        return;

    // The cursor carries the step's failed attempts with where it stands (item 775): the
    // relog retry's count must survive the relog it is.
    sBotMgr->SaveBotRoute(bot->GetGUID(), state.Route->Key, state.Step,
        state.StepAttempts, state.FailStepIndex, state.StepPlayedS, CursorStepOrder(*state.Route, state.Step),
        state.RouteChained);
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

    // Item 895: refuse a stage that leaves no quest step with work for the bot. A step whose `only`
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
    {
        uint32 const map = StepTargetMap(route, at);
        state.RouteTravelActive = map != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, map);
    }
    RefreshStepBudget(state, getMSTime());
    SaveRouteCursor(bot, state);
    FlushRouteCursor(bot);

    index = at;
    usedKey = route->Key;
    // Item 934: the stage a `.bots quest` edit right after it puts the cursor back on (RestageAfterQuestEdit).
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

    // A levelling bot is never *selected* onto a side guide (daily, blueprint, glyph,
    // tutorial): it would finish it and park. A cursor persisted on one - from
    // before the kind gate existed - is dropped and SelectRoute() picks a zone
    // guide. A max-level bot keeps it (item 486 owns the post-cap kinds). Item 912:
    // a side guide the bot entered through its previous guide's chain or a step jump
    // (Chromie Time step 3 -> 'Intro & The Waking Shores (Story Only)') is that
    // guide's successor and keeps its cursor.
    if (cursor->Chained)
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "chained_kept").Str("result", "kept").UInt("level", bot->GetLevel()).Emit();
    else if (bot->GetLevel() < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) && sBotGuideMgr->IsSideGuide(cursor->GuideKey))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "side_guide").UInt("level", bot->GetLevel()).Emit();
        return false;
    }

    route = stored;

    // Item 484: the persisted Zygor step's first row in the route as loaded now (a raw index only
    // for a cursor written before `step_order` existed).
    uint32 const cursorStep = CursorIndexIn(*stored, *cursor);

    // The stored key must be a route this bot can walk *at all*: the class the
    // guide belongs to and the level band it is for are the guide's own, and a
    // cursor written before the fit gate existed (or written while the bot was
    // inside a band it has since left) is not evidence that they match. Measured
    // live (item 248's session): a level-15 Warrior resuming `...\Warlock\Warlock
    // Intro & Artifacts` and a level-17 Mage resuming `...\Rogue Pickpocketing
    // Quest Line` walked them to their last step, doing nothing at every step the
    // guide's class cannot execute. Refusing the cursor here costs one selection;
    // keeping it costs the rest of the session (roadmap item 250).
    std::string why;
    if (!sBotGuideMgr->GuideFitsBot(cursor->GuideKey, bot->GetClass(), bot->GetLevel(), &why))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "not_a_route_for_bot").Str("detail", why).Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // Item 743: a persisted guide whose `condition_valid` the bot fails is dropped like one that does not fit it.
    if (!sBotGuideMgr->GuideValidOrLog(bot, cursor->GuideKey))
    {
        GuideEvBot("cursor", "dropped", bot).Str("guide", cursor->GuideKey).UInt("cursor_step", cursor->Step).Str("reason", "condition_valid_false").Emit();
        route = nullptr;      // the caller falls back to SelectRoute()
        return false;
    }

    // Item 1045: a stored guide whose quests are mostly dead is dropped only when a strict selection finds a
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

        BotGuideRoute const* onMap = sBotGuideMgr->SelectRoute(bot);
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
// Item 485: total XP across levels (levels below `level` fully earned plus the current bar).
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
    CharacterDatabase.Execute(stmt);

    // Item 790: the row just written joins this bot's death memory, so a route it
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
    std::lock_guard<std::mutex> lock(_statesMutex);
    if (_pendingGoalChange.insert(guid).second)
        ++_pendingGoalChangeCount;
}

void BotQuestMgr::ConsumeGoalChange(Player* bot)
{
    if (!bot || !_pendingGoalChangeCount.load())
        return;

    State* state = nullptr;
    {
        std::lock_guard<std::mutex> lock(_statesMutex);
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
    }
}

void BotQuestMgr::EnterRoute(Player* bot, State& state, BotGuideRoute const* route)
{
    state.Route = route;
    state.Step = 0;
    state.PendingJump = nullptr;     // item 861: jumps belong to the guide they were chosen in
    state.PendingJumpRoute = nullptr;
    state.JumpGuide.clear();
    state.JumpCount = 0;
    state.RouteChained = false;     // item 912: the route-end transition sets it after entering its successor
    state.StepAttempts = 0;   // item 775: a new route pass has no failed step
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
    state.BoundGuard = false;   // item 484: a given-up quest is left, bound rows included

    // A quest's guide steps are contiguous (accept -> objectives -> turn-in), so moving past its
    // last step skips the quest as a unit. Bounded like SkipSatisfiedSteps: a malformed route must
    // not spin here.
    for (uint32 moved = 0; moved < 64; ++moved)
    {
        if (!state.Route || state.Step >= state.Route->Steps.size())
            return;

        if (state.Route->Steps[state.Step].QuestId != questId)
            return;

        Advance(bot, state);
    }
}

void BotQuestMgr::Advance(Player* bot, State& state)
{
    // Item 484: a bound row's handler does not leave the step for any reason but the step's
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
    // Item 775: the failing step itself completed - its retry count is spent. Advancing any
    // other step (the objective steps a turn-in's rewind walks again) keeps it.
    if (state.Step == state.FailStepIndex)
    {
        state.FailStepIndex = UINT32_MAX;
        state.StepAttempts = 0;
    }
    ++state.Step;
    // Item 861: the cursor left the last row of its Zygor step - the step completed. Its first completion jump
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
        ClearHuntPoints(state);     // item 796: the rotation belongs to the bound group it left
    state.GrindStep = UINT32_MAX;   // a grind belongs to its gate step
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.GameObjectTarget.Clear();
    state.SourceCloseInStep = UINT32_MAX;
    state.SourceCloseInDistance = 0.0f;
    // A hunt's emptied spawns belong to the step that emptied them (item 117).
    state.HuntSpawnStep = UINT32_MAX;
    state.HuntSpawnItemId = 0;
    state.HuntEmptiedSpawns.clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.RetreatActive = false;    // a new step fights its own fight
    state.RetreatCount = 0;
    state.ObjectiveCreditStalled = false;
    state.PaidGossipAttempts = 0;
    state.LastPaidGossipMs = 0;
    state.StepGossipTotal = -1;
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
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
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
        CharacterDatabase.DirectExecute(Trinity::StringFormat(
            "UPDATE character_bot_route SET step_order = {} WHERE guid = {} AND step_order IS NULL", order, guid).c_str());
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
    state.ClickCastStep = UINT32_MAX;
    state.ClickUseWaitStep = UINT32_MAX;
    ClearTravelPlan(state);
    state.CursorDirty = true;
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

    // Item 796: the group's other hunt points before the respawn wait. A target of another row in reach is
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
            break;
        default:
            break;
    }

    if (walkToPoint)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            DiagStep(bot, state, "no living target for the bound row; walking to its point to wait for a respawn",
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
    if (sConfigMgr->GetIntDefault("Bot.Quest.HuntPoints", 1) == 0 || !state.Route)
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
                        add(point.X, point.Y, point.Z, point.HasZ, point.Spawns ? "spawns" : "zygor");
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
            // Item 928: the top-down ground is the hill above a cave. A floor probed from just above the bot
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
        DiagStep(bot, state, "bound group: walking to hunt point " + std::to_string(state.HuntCurrent + 1) + "/"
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
            DiagStep(bot, state, std::string("bound talk waits: ") + busy);
        }
        return;
    }
    state.BoundTalkWaitStep = UINT32_MAX;

    // A talk that credited nothing is not repeated at once; the quiet window lets it be tried again.
    if (state.ObjectiveCreditStalled && state.BoundTalkStallMs && getMSTimeDiff(state.BoundTalkStallMs, now) >= BOUND_TALK_CREDIT_QUIET_MS)
    {
        state.ObjectiveCreditStalled = false;
        state.BoundTalkStallMs = 0;
    }

    if (step.NpcId)
    {
        state.LastInteractNpcId = step.NpcId;

        // A TALKTO objective of the quest: the core's own talk credit.
        if (questId && CreditTalkToObjective(bot, state, questId))
            return;

        // A MONSTER objective whose creature *is* the talk line's NPC (a rescue/interaction NPC:
        // `clicknpc Injured Stormwind Infantry##50047 |q 28813/1`): the interaction credit the
        // objective step used to make after this leg (DoHint's retired LastInteractNpcId block).
        bool needsInteraction = false;
        if (Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == step.NpcId
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    needsInteraction = true;

        // The client's own interaction first: the NPC's spellclick or its scripted gossip option.
        if (needsInteraction && CreditNpcGossipObjective(bot, state, step, false))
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
    }
    else if (questId)
    {
        // A talk line naming no NPC (item 506): the scripted gossip option at the step point,
        // or the quest's TALKTO objective.
        if (CreditGossipSelectObjective(bot, state, step))
            return;
        if (CreditTalkToObjective(bot, state, questId))
            return;
    }

    if (state.ObjectiveCreditStalled && !state.BoundTalkStallMs)
        state.BoundTalkStallMs = now;   // the stalled talk's time, for the quiet-window retry above
    else if (!state.ObjectiveCreditStalled)
        state.BoundTalkStallMs = 0;

    // Nothing to talk to right now: the group's other rows, else hold at the point.
    HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
}

void BotQuestMgr::MoveTo(Player* bot, State& state, float x, float y, float z)
{
    MoveToArriving(bot, state, x, y, z, BOT_ARRIVE_RANGE);
}

bool BotQuestMgr::HoldForLanding(Player* bot, State& state)
{
    if (!BotTravelMgr::InAir(bot))
        return false;
    if (bot->IsFlying() && !bot->IsInFlight() && bot->movespline->Finalized())
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ() + 0.5f, true, 200.0f);
        if (ground > INVALID_HEIGHT)
        {
            // Landed: a flight that ended on the ground leaves MOVEMENTFLAG_FLYING set, and nothing else clears it.
            if (std::fabs(bot->GetPositionZ() - ground) <= 0.5f)
            {
                bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
                BotEvent("Travel", "executor", "landed_flag_cleared").Bot(bot).Real("x", bot->GetPositionX())
                    .Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("ground_z", ground).Emit();
                return false;
            }
            MoveToArriving(bot, state, bot->GetPositionX(), bot->GetPositionY(), ground, BOT_ARRIVE_RANGE, /*allowFly*/ false, "land");
        }
    }
    return true;
}

bool BotQuestMgr::WalkInFirst(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 WALK_IN_CHECK_MS = 1000;
    constexpr uint32 WALK_IN_ROWS = 8;          // the `|walk` row is this close before the step
    constexpr float WALK_IN_KEEP_YD = 40.0f;    // a bot that passed the row stays passed this close to it
    if (!state.Route || step.ForceWalk || !step.HasCoordinate() || step.InstanceMap || bot->GetVehicle() || bot->GetTransport()
        || !bot->IsAlive())
        return false;
    uint32 const now = getMSTime();
    if (state.WalkInRoute != state.Route || state.WalkInStep != state.Step)
    {
        state.WalkInRoute = state.Route;
        state.WalkInStep = state.Step;
        state.WalkInRow = -1;
        state.WalkInIndoor = false;
        state.WalkInActive = false;
        state.WalkInPassed = false;
        state.WalkInCheckMs = 0;
        for (uint32 i = state.Step; i-- > 0 && state.Step - i <= WALK_IN_ROWS;)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (!row.ForceWalk)
                continue;
            float x, y, z, fx, fy, fz;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                || !sBotGuideMgr->ResolveCoordinate(bot, row, fx, fy, fz))
                break;
            state.WalkInRow = int32(i);
            state.WalkInIndoor = BotSteer::IndoorColumn(bot->GetMap(), bot->GetPhaseShift(), x, y, z);
            state.WalkInX = fx;
            state.WalkInY = fy;
            state.WalkInZ = fz;
            state.WalkInRadius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
            break;
        }
    }
    if (state.WalkInRow < 0 || !state.WalkInIndoor)
        return false;

    bool const atRow = bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= state.WalkInRadius
        && BotTravelMgr::OnTargetFloor(bot, state.WalkInX, state.WalkInY, state.WalkInZ);
    if (atRow)
    {
        if (state.WalkInActive)
            GuideEv("step", "walk_in", bot, state).Str("phase", "passed").UInt("row", uint32(state.WalkInRow))
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        state.WalkInActive = false;
        state.WalkInPassed = true;
        return false;
    }
    if (!state.WalkInActive)
    {
        if (state.WalkInCheckMs && getMSTimeDiff(state.WalkInCheckMs, now) < WALK_IN_CHECK_MS)
            return false;
        state.WalkInCheckMs = now;
        if (state.WalkInPassed && bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= WALK_IN_KEEP_YD)
            return false;
        if (BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
            return false;
        state.WalkInActive = true;
        state.WalkInPassed = false;
        GuideEv("step", "walk_in", bot, state).Str("phase", "begin").UInt("row", uint32(state.WalkInRow))
            .Real("row_x", state.WalkInX).Real("row_y", state.WalkInY).Real("row_z", state.WalkInZ)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
    }
    MoveToArriving(bot, state, state.WalkInX, state.WalkInY, state.WalkInZ, state.WalkInRadius, /*allowFly*/ true, "walk_in", nullptr,
        BotArriveMetric::Horizontal);
    return true;
}

bool BotQuestMgr::ForceWalkLeadsIn(Player* bot, State const& state, uint32 index, uint32 lastQuest) const
{
    constexpr uint32 LEAD_ROWS = 8;
    // Item 1069: a chain of `|walk` rows is one way: a row leads in when the work after the whole chain needs doing,
    // not only when the work comes before the chain's next `|walk` row. The walk out of the Deadmines' mine (Westfall
    // orders 74-76, 18 rows, 26320's `|c` rows satisfied by the vision) was skipped to its last row once 79620 credited
    // the quest, and the trip from the portal cave to that row had no way up (island recovery by hearth).
    constexpr uint32 CHAIN_ROWS = 40;
    uint32 const size = uint32(state.Route->Steps.size());
    uint32 const limit = std::min<uint32>(index + 1 + CHAIN_ROWS, size);
    uint32 rowsAfterChain = 0;
    for (uint32 i = index + 1; i < limit; ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.ForceWalk)
        {
            rowsAfterChain = 0;         // the chain goes on
            continue;
        }
        if (++rowsAfterChain > LEAD_ROWS)
            break;
        uint32 const quest = row.QuestId ? row.QuestId : lastQuest;
        if (!quest || !IsStepSatisfied(bot, row, quest))
            return true;
    }
    return false;
}

BotMoveOutcome BotQuestMgr::MoveToArriving(Player* bot, State& state, float x, float y, float z, float arrivalRange, bool allowFly,
    char const* caller, BotSteer::Issue* issue, BotArriveMetric metric)
{
    // Horizontal is BotTravelMgr::HorizontalDistance, the measure the travel code tests its own radii with.
    float const distance = metric == BotArriveMetric::Horizontal
        ? BotTravelMgr::HorizontalDistance(bot, Position(x, y, z))
        : bot->GetDistance(x, y, z);
    // Item 958: a horizontal arrival also needs the bot on the target's floor (BotTravelMgr::OnTargetFloor).
    // Item 1059: either metric arrives on the ground only (OnTargetFloor answers false in the air).
    if (distance <= arrivalRange && (metric != BotArriveMetric::Horizontal || BotTravelMgr::OnTargetFloor(bot, x, y, z))
        && !BotTravelMgr::InAir(bot))
    {
        sBotTravelMgr->NoteArrival(bot);
        return BotMoveOutcome::Arrived;
    }

    // Item 472: a mounted bot with a flying capability takes the air leg - unless the step is
    // `|notravel` (item 798: a goal inside a cave floor is walked in from its mouth).
    // Item 1069: or `|walk` - the step's own trip is walked too ('Enter the building |walk': a flight to its doorway landed
    // on the roof above it). The walk-in-first leg to such a row runs under a later step and may still fly.
    BotGuideStep const* const current = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    bool const noTravel = current && (current->NoTravel || current->ForceWalk);
    if (allowFly && !noTravel && sBotTravelMgr->TryFlyTo(bot, x, y, z))
    {
        state.HasMoveTarget = true;
        state.MoveX = x;
        state.MoveY = y;
        state.MoveZ = z;
        return BotMoveOutcome::Flying;
    }

    state.HasMoveTarget = true;
    state.MoveX = x;
    state.MoveY = y;
    state.MoveZ = z;
    // Item 826: the walk steers within the visible horizon. An in-flight path to the same destination
    // is not reset every tick (BotSteer compares against this target); a horizon leg hands over to the
    // next one when it ends. Arrival stays the range check above.
    // Item 1051: the step's own walk (no trip) has the routed walk hop's progress watchdog, judged after the steer call as
    // the executor's is (the leg it issued, a nav link's or another away leg, is its input). A fire opens a routed trip
    // from here whose first walk hop is already expired, so the stall handling (island search, exit object, island
    // recovery, hop_failed) is the routed one.
    bool const questWalk = !state.Trip.Mode && caller && !strcmp(caller, "quest");
    BotSteer::Issue steer;
    bool const walking = BotSteer::MoveTo(bot, x, y, z, caller, issue ? issue : &steer);
    if (questWalk && WatchQuestWalk(bot, state, x, y, z, issue ? *issue : steer))
        return BotMoveOutcome::Holding;
    return walking ? BotMoveOutcome::Walking : BotMoveOutcome::Holding;
}

bool BotQuestMgr::WatchQuestWalk(Player* bot, State& state, float x, float y, float z, BotSteer::Issue const& steer)
{
    using namespace BotRoutedWalk;
    uint32 const now = getMSTime();
    uint32 const step = state.Step;
    // The routed walk hop's measures (BotTravelMgr::ReadWalkProgress): the 3D distance always, the navmesh path left off
    // the target's floor; `progress` is the one in use, `best` its best, `best_d3`/`best_path` both, `d2` the horizontal
    // distance kept for the readers of these rows.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, x, y, z, now, state.QuestWalkGauge);
    float const d2 = prog.M.D2;
    bool const held = bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING);
    auto emit = [&](char const* change, char const* why)
    {
        BotEvent ev("Travel", "quest_walk", "watchdog");
        ev.Bot(bot).Str("change", change).Str("caller", "quest").UInt("step", step).Real("d2", d2)
            .Real("best", BotTravelMgr::WalkBestInUse(state.QuestWalkGauge, prog))
            .UInt("best_age_ms", now - state.QuestWalkBestMs).Real("x", x).Real("y", y).Real("z", z)
            .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Real("path_left", prog.PathLeft).Str("measure", prog.Kind).Real("progress", prog.Value)
            .Real("best_d3", state.QuestWalkGauge.BestD3).Real("best_path", state.QuestWalkGauge.BestPath);
        if (*why)
            ev.Str("why", why);
        ev.Emit();
    };
    // A new step or another target is a new walk: a target moved more than a few yards, or to another floor
    // (BotTravelMgr::SameTarget).
    bool const fresh = state.QuestWalkStep != step || !state.QuestWalkBest
        || !BotTravelMgr::SameTarget(state.QuestWalkX, state.QuestWalkY, state.QuestWalkZ, x, y, z, 3.0f);
    uint32 const gap = state.QuestWalkTickMs ? now - state.QuestWalkTickMs : 0;
    bool const rebase = !fresh && !held && (state.QuestWalkHeld || gap > ROUTED_WALK_GAP_MS);
    if (rebase)
        emit("rebase", state.QuestWalkHeld ? "hold_ended" : "gap");
    state.QuestWalkTickMs = now;
    state.QuestWalkHeld = held;
    if (fresh)
    {
        state.QuestWalkStep = step;
        state.QuestWalkX = x;
        state.QuestWalkY = y;
        state.QuestWalkZ = z;
        state.QuestWalkAwayLeg = false;
        state.QuestWalkAwaySinceMs = 0;
        state.QuestWalkEvWatch = 0;
    }
    // The routed walk hop's away-leg rule (UpdateRoutedTrip, item 967): a leg that leads away from the target on purpose
    // (a nav link's mouth, the polygon-capped prefix of a way out that winds away) counts the bot moving as progress, and
    // an away leg issued or the first plain leg after one restarts the watchdog, for ROUTED_NAV_LINK_WINDOW_MS from the
    // walk's first away leg.
    bool awayRebase = false;
    if (steer.Issued && (steer.AwayLeg || state.QuestWalkAwayLeg))
    {
        if (!state.QuestWalkAwaySinceMs)
            state.QuestWalkAwaySinceMs = now;
        bool const inWindow = getMSTimeDiff(state.QuestWalkAwaySinceMs, now) <= ROUTED_NAV_LINK_WINDOW_MS;
        awayRebase = inWindow;
        state.QuestWalkAwayLeg = steer.AwayLeg && inWindow;
    }
    if (awayRebase)
        emit("rebase", !steer.AwayLeg ? "nav_link_done" : steer.NavLink ? "nav_link_leg" : "away_leg");
    float const moved = bot->GetExactDist(state.QuestWalkAnchorX, state.QuestWalkAnchorY, state.QuestWalkAnchorZ);
    // Each measure keeps its own best (BotTravelMgr::NoteWalkProgress): the bot stepping onto or off the target's floor
    // neither counts as progress nor resets one.
    bool const restart = fresh || held || rebase || awayRebase || (state.QuestWalkAwayLeg && moved > ROUTED_WALK_PROGRESS_YD);
    if (restart || (!state.QuestWalkAwayLeg && BotTravelMgr::NoteWalkProgress(state.QuestWalkGauge, prog)))
    {
        if (restart)
            BotTravelMgr::RestartWalkBest(state.QuestWalkGauge, prog);
        state.QuestWalkBest = state.QuestWalkGauge.BestD3;
        state.QuestWalkBestMs = now;
        state.QuestWalkAnchorX = bot->GetPositionX();
        state.QuestWalkAnchorY = bot->GetPositionY();
        state.QuestWalkAnchorZ = bot->GetPositionZ();
    }
    if (restart || now - state.QuestWalkBestMs <= ROUTED_WALK_STALL_MS)
    {
        // The watchdog's own state, written when it changes (the executor's rows): held by combat/a cast, progressing,
        // or 5 s without progress.
        uint8 const watch = held ? 2 : (now - state.QuestWalkBestMs > 5000 ? 3 : 1);
        if (watch != state.QuestWalkEvWatch)
        {
            static char const* const WATCH[] = { "", "progress", "held", "no_progress_5s" };
            emit(WATCH[watch], "");
            state.QuestWalkEvWatch = watch;
        }
        return false;
    }
    emit("fired", "");
    // The routed stall handling takes the bot from here: a trip from where it stands to the walk's target.
    BotGuideStep const* gstep = state.Route && step < state.Route->Steps.size() ? &state.Route->Steps[step] : nullptr;
    WorldLocation const dest(bot->GetMapId(), x, y, z);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    state.TravelStartedStep = step;
    state.QuestWalkBest = 0.0f;
    state.QuestWalkGauge = BotWalkGauge();
    state.QuestWalkAwayLeg = false;
    state.QuestWalkAwaySinceMs = 0;
    state.QuestWalkEvWatch = 0;
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartStallTrip(bot, state.Trip, host, dest, gstep ? gstep->LocUiMap : 0u, gstep ? gstep->TravelCfg : std::string(),
        gstep && gstep->NoTravel, r);
    return true;
}

bool BotQuestMgr::StepSplitsTravelBudget(BotGuideStep const& step) const
{
    switch (step.Action)
    {
        // The steps whose action walks to a target and then interacts with it: a
        // creature/gameobject objective, a Zygor `click` (roadmap item 103), a
        // quest item used on its objective, and the `talk`/`target` leg that
        // credits a TALKTO objective.
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete:
        case BotGuideAction::Click:
        case BotGuideAction::Use:
        case BotGuideAction::Cast:
        case BotGuideAction::Talk:
        case BotGuideAction::Target:
        case BotGuideAction::Home:
        case BotGuideAction::Buy:
            return true;
        // Collect keeps its existing single budget: drop-source hunts chase
        // moving creatures and may repeatedly retarget between spawns. A kill
        // step's initial trip to its spawn is travel; only the engagement uses
        // KillTimeout. An objective's item hunt likewise keeps its original
        // clock because a moving dropper is not a fixed travel destination.
        //   * `goto`: its walk *is* the step, so splitting it would mean a step
        //     with no interaction at all;
        //   * `accept`/`turnin`: their walk is already the travel budget (patch
        //     0024 - a distant giver), and the interaction itself is one packet.
        default:
            return false;
    }
}

uint32 BotQuestMgr::StepInteractionTimeout(Player* bot, BotGuideStep const& step) const
{
    uint32 const normal = StepActionTimeout(bot, step);
    // Item 484: a bound row waits for its target's respawn - at least 1.5x the respawn time.
    if (step.Bound && step.RespawnS)
        return std::max<uint32>(normal, step.RespawnS * 1500u);
    return normal;
}

uint32 BotQuestMgr::StepActionTimeout(Player* bot, BotGuideStep const& step) const
{
    if (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
        || step.Action == BotGuideAction::Collect)
        return ConfigSecondsToMs("Bot.Questing.KillTimeout", KILL_STEP_TIMEOUT_MS / 1000);

    // An accept is a "walk to an NPC" step exactly like a turn-in: the giver can
    // be hundreds of yards away (Bot.NPC search range + the guide point), which
    // the short StepTimeout cannot cover. Accepts used to be skipped mid-run, so
    // the quest was never taken and every later step of that quest was a no-op.
    if (step.Action == BotGuideAction::Accept)
        return ConfigSecondsToMs("Bot.Questing.TurnInTimeout", TURNIN_STEP_TIMEOUT_MS / 1000);

    if (step.Action == BotGuideAction::TurnIn)
    {
        // A turn-in whose objectives are still pending is retried almost
        // immediately; only a genuinely ready turn-in gets the long travel budget.
        bool const pending = step.QuestId && bot && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;
        return pending
            ? ConfigSecondsToMs("Bot.Questing.TurnInRetry", TURNIN_INCOMPLETE_RETRY_MS / 1000)
            : ConfigSecondsToMs("Bot.Questing.TurnInTimeout", TURNIN_STEP_TIMEOUT_MS / 1000);
    }

    // A multi-target objective (e.g. extinguishing 8 vineyard fires) and the
    // click/talk/use legs that reach one target: their budget is the
    // *interaction* one now - the walk between the targets is the travel clock's.
    if (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Complete
        || step.Action == BotGuideAction::Click)
        return ConfigSecondsToMs("Bot.Questing.ObjectiveTimeout", OBJECTIVE_STEP_TIMEOUT_MS / 1000);

    return ConfigSecondsToMs("Bot.Questing.StepTimeout", STEP_TIMEOUT_MS / 1000);
}

void BotQuestMgr::WalkToTarget(Player* bot, State& state, float x, float y, float z)
{
    // Already at the point (MoveToArriving's metric and radius): nothing to walk, so the
    // travel clock is not charged - a kill step with no target in reach would otherwise
    // re-walk the point it stands on every tick until the travel budget fails the step.
    // NoteArrival is what MoveToArriving does on arrival, so a flight landing is still recorded.
    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
    {
        sBotTravelMgr->NoteArrival(bot);
        return;
    }

    // Only a step that interacts with what it walks to has two budgets
    // (StepSplitsTravelBudget); every other walk keeps the single one it had.
    if (state.Route && state.Step < state.Route->Steps.size()
        && StepSplitsTravelBudget(state.Route->Steps[state.Step]))
        BeginTravelPhase(state, getMSTime());

    MoveTo(bot, state, x, y, z);
}

void BotQuestMgr::BeginTravelPhase(State& state, uint32 now)
{
    if (state.Phase == State::BudgetPhase::Travel)
        return;

    state.InteractChargedMs += state.PhaseElapsedMs(now);

    state.Phase = State::BudgetPhase::Travel;
    state.BudgetStartedMs = now;
    // A new approach: the next arrival is worth a line of its own.
    state.TravelHandoverLogged = false;
}

void BotQuestMgr::BeginInteractPhase(State& state, uint32 now)
{
    if (state.Phase == State::BudgetPhase::Interact)
        return;

    state.TravelChargedMs += state.PhaseElapsedMs(now);

    state.Phase = State::BudgetPhase::Interact;
    state.BudgetStartedMs = now;
}

void BotQuestMgr::LogTravelHandover(Player* bot, State& state) const
{
    // Called with the phase still on the interaction side *after* the tick's
    // action ran - the one place that knows the walk ended, because a walking
    // tick ends with the action having moved the phase back to Travel (so the
    // dispatch's own flip is per tick and says nothing about arrival).
    if (state.TravelHandoverLogged || !state.TravelChargedMs || !bot || !state.Route
        || state.Step >= state.Route->Steps.size())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Debug", false))
        return;

    BotGuideStep const& step = state.Route->Steps[state.Step];
    GuideEv("step", "travel_budget", bot, state).Str("kind", "arrived").Str("action", ActionName(step.Action)).UInt("quest", step.QuestId)
        .UInt("travel_charged_ms", state.TravelChargedMs).UInt("travel_timeout_ms", ConfigSecondsToMs("Bot.Questing.TravelTimeout", TRAVEL_STEP_TIMEOUT_MS / 1000))
        .UInt("interact_budget_ms", StepInteractionTimeout(bot, step)).UInt("interact_charged_ms", state.InteractChargedMs)
        .Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string()).Emit();
    state.TravelHandoverLogged = true;
}

void BotQuestMgr::RefreshStepBudget(State& state, uint32 now)
{
    state.Phase = State::BudgetPhase::Interact;
    state.BudgetStartedMs = now;
    state.TravelChargedMs = 0;
    state.InteractChargedMs = 0;
    state.TravelHandoverLogged = false;
}

void BotQuestMgr::AbandonSpentStep(Player* bot, State& state, BotGuideStep const& step, uint32 timeout, bool travel)
{
    // Item 775: a spent budget stops the bot - the relog retry first, then `bot_stopped` -
    // instead of moving past the step. The ledger row each branch writes stays the
    // aggregate; the stop names the same reason, with the detail of this bot's attempt.
    //
    // Say which of the two clocks expired first: the stop line names a reason key
    // (`objective_no_credit` / `objective_unreachable`), and the walk's line names the guide
    // point and the distance left, which is what tells "could not get there" from "got there
    // and nothing credited".
    if (travel)
        GuideEv("step", "travel_budget", bot, state).Str("kind", "spent").Str("action", ActionName(step.Action)).UInt("quest", step.QuestId)
            .UInt("budget_ms", timeout).Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string()).Emit();

    // A turn-in must not be dropped. If the objectives are still pending, rewind to the
    // objective step and retry; if they are done, keep walking to the giver (bounded).
    //
    // The travel clock never ends a turn-in: its walk *is* the TurnInTimeout budget
    // (patch 0024), so a spent travel clock on one of those steps falls through.
    if (!travel && step.Action == BotGuideAction::TurnIn && step.QuestId)
    {
        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_INCOMPLETE && RewindToQuestObjectives(bot, state, step.QuestId))
            return;
        if (state.Halted)
            return;     // the rewind's own give-up stopped the bot

        if (status == QUEST_STATUS_COMPLETE)
        {
            if (state.RetryQuestId != step.QuestId)
            {
                state.RetryQuestId = step.QuestId;
                state.RetryCount = 0;
            }

            if (state.RetryCount < MAX_TURNIN_TRIES)
            {
                ++state.RetryCount;
                RefreshStepBudget(state, getMSTime());
                GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "turn_in").UInt("quest", step.QuestId).UInt("attempt", state.RetryCount).Emit();
                return;
            }

            // Retries spent and the ender still never took the quest: find out why and ledger it.
            std::string detail;
            char const* const reason = DiagnoseTurnInFailure(bot, step.QuestId, detail);
            RecordProblem(bot, state, step.QuestId, reason, detail);
            FailStep(bot, state, step.QuestId, reason,
                "turn-in not accepted after " + std::to_string(MAX_TURNIN_TRIES) + " tries: " + detail);
            return;
        }
    }

    // An objective step that burned its whole budget *in place* without crediting its quest
    // (its objective type has no handler, or credit never arrived for one that does). Only
    // the interaction clock reaches this: a walk that never delivered the bot says nothing
    // about whether the objective can be credited.
    if (!travel && step.QuestId
        && (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Complete
            || step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Click
            || step.Bound)     // item 484: a bound row is its step's objective
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        char const* const recorded = RecordObjectiveDefect(bot, state, step.QuestId,
            " after " + std::to_string(timeout) + " ms");
        std::string const progress = DescribeCreditProgress(bot, step.QuestId,
            state.ProgressQuestId == step.QuestId ? state.LastObjectiveCreditMs : 0);
        FailStep(bot, state, step.QuestId, recorded ? recorded : PROBLEM_OBJECTIVE_NO_CREDIT,
            DescribeQuestProgress(bot, step.QuestId) + " after "
            + std::to_string(timeout) + " ms in place"
            + (progress.empty() ? std::string() : " (" + progress + ")")
            + (state.NoCoordinateStep == state.Step ? " (the step has no usable coordinate: it waited for the credit)" : ""));
        return;
    }

    // The walk's budget expired on a quest step: its target could not be reached in this
    // data/path - `objective_unreachable`, not `objective_no_credit`.
    if (travel && step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        std::string detail = DescribeQuestProgress(bot, step.QuestId)
            + " after " + std::to_string(timeout) + " ms of travel: the bot never came into range of what the step walks to";
        if (step.HasCoordinate())
            detail += "; " + DescribeTravelTarget(bot, step);

        RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNREACHABLE, detail);
        FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNREACHABLE, detail);
        return;
    }

    // The same walk budget expired on an *accept* step: the quest never entered the log
    // (roadmap item 122). The row names the giver the step walks to and how far it still was.
    if (travel && step.QuestId && step.Action == BotGuideAction::Accept
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE)
    {
        uint32 const giver = sBotGuideMgr->GetQuestStarter(step.QuestId);
        std::string detail = "the accept never happened after " + std::to_string(timeout)
            + " ms of travel: the quest never entered the log";
        if (giver)
        {
            CreatureTemplate const* const giverInfo = sObjectMgr->GetCreatureTemplate(giver);
            detail += "; giver " + std::to_string(giver) + " '"
                + ((giverInfo && !giverInfo->Name.empty()) ? giverInfo->Name : "?") + "'";
            float gx = 0.0f;
            float gy = 0.0f;
            float gz = 0.0f;
            if (FindCreatureSpawn(bot, giver, gx, gy, gz))
                detail += " has a spawn at (" + std::to_string(int32(gx)) + ", " + std::to_string(int32(gy))
                    + ") on map " + std::to_string(uint32(bot->GetMapId())) + ", "
                    + std::to_string(uint32(bot->GetDistance(gx, gy, gz))) + " yd from the bot"
                    + (GetPhasedSpawnInfo("creature", giver).Unphased ? "" : " (no spawn in the default phase)");
        }
        if (step.HasCoordinate())
            detail += "; " + DescribeTravelTarget(bot, step);

        RecordProblem(bot, state, step.QuestId, PROBLEM_ACCEPT_UNREACHED, detail);
        FailStep(bot, state, step.QuestId, PROBLEM_ACCEPT_UNREACHED, detail);
        return;
    }

    // Any other spent budget. The reason is the ledger key this step entry already recorded
    // (an `accept_refused` giver, a `no_ender` turn-in, ...), else the clock's own.
    char const* reason = travel ? STOP_TRAVEL_TIMEOUT : STOP_STEP_TIMEOUT;
    std::string recordedKey;
    if (state.ProblemStep == state.Step && !state.ProblemKeys.empty())
        recordedKey = *state.ProblemKeys.begin();
    if (!recordedKey.empty())
        reason = recordedKey.c_str();
    else if (state.NoCoordinateStep == state.Step)
        reason = STOP_NO_COORDINATE;

    std::string detail = std::string(travel ? "travel" : "interaction") + " budget of " + std::to_string(timeout)
        + " ms spent at step " + std::to_string(state.Step) + " (" + ActionName(step.Action) + ")";
    if (state.NoCoordinateStep == state.Step)
        detail += "; the step has no usable coordinate and its credit never came";
    if (!state.DiagReason.empty())
        detail += "; last: " + state.DiagReason;
    if (step.HasCoordinate())
        detail += "; " + DescribeTravelTarget(bot, step);
    FailStep(bot, state, 0, reason, detail);
}

void BotQuestMgr::MoveToResolved(Player* bot, State& state, BotGuideStep const& step, uint32 npcId)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        WalkToTarget(bot, state, x, y, z);
        return;
    }

    // No coordinate on this step at all. Zygor puts the coordinate on a sibling row
    // (the `talk`/`kill` leg of the same group), and the compiled route keeps that
    // shape: 1 455 of the imported `accept` steps and 1 449 `turnin` steps carry no
    // coordinate. The giver/ender the caller resolved is still an NPC with a spawn in
    // the world, so that spawn is the target the step means - walking to it is what
    // lets the quest be taken, or a COMPLETE quest be handed in. Skipping instead left
    // the quest NONE behind an `accept` (its successors are the ledger's
    // `prereq_missing` cascade) or COMPLETE forever in front of the next `accept`
    // (the same cascade one link later: quests 187/195/196 in Northern Stranglethorn).
    if (npcId && FindCreatureSpawn(bot, npcId, x, y, z))
    {
        // Deliberately silent: the caller already logged *why* this step is walking
        // ("giver ... not in range", "no creature ... within 120 yd") with a stable
        // reason, and DiagStep's throttle is keyed by (step, reason) - a second,
        // different reason on the same step would alternate with the caller's and
        // log both lines every tick the walk takes.
        WalkToTarget(bot, state, x, y, z);
        return;
    }

    // Nothing to walk to (item 775). Most such lines wait for a credit the world gives
    // where the bot already is (`Watch the dialogue |q 86850/2`, `Travel to Quel'Danas
    // |q 88719/2`): the step is satisfied - and the cursor seeks past it - once that credit
    // lands. Until then it waits within the step's interaction budget, then the relog
    // retry, then the stop. It is never advanced uncredited.
    state.NoCoordinateStep = state.Step;
    uint32 const questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
    if (questId && IsStepSatisfied(bot, step, questId))
    {
        DiagStep(bot, state, "no usable coordinate, but the step's credit landed; advancing");
        Advance(bot, state);
        return;
    }
    DiagStep(bot, state, "no usable coordinate to travel to; waiting for the step's credit");
}

bool BotQuestMgr::FindCreatureSpawn(Player* bot, uint32 entry, float& x, float& y, float& z)
{
    return FindCreatureSpawnNear(bot->GetMapId(), entry, bot->GetPositionX(), bot->GetPositionY(), x, y, z);
}

bool BotQuestMgr::FindCreatureSpawnNear(uint32 mapId, uint32 entry, float fromX, float fromY,
    float& x, float& y, float& z, State const* skipEmptied)
{
    bool found = false;
    float nearest = 0.0f;
    for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
    {
        if (spawn.Map != mapId)
            continue;

        // Roadmap item 117: a spawn this step's item hunt has already emptied is
        // not a destination any more - the hunt wants the entry's *next* spawn.
        if (skipEmptied && IsEmptiedHuntSpawn(*skipEmptied, spawn.X, spawn.Y, spawn.Z))
            continue;

        float const dx = spawn.X - fromX;
        float const dy = spawn.Y - fromY;
        float const distance = dx * dx + dy * dy;
        if (found && distance >= nearest)
            continue;

        // The spawn point's own Z is the spawn's: a creature can stand on a ledge the
        // guide point's terrain sample does not know about.
        x = spawn.X;
        y = spawn.Y;
        z = spawn.Z;
        nearest = distance;
        found = true;
    }

    return found;
}

bool BotQuestMgr::IsEmptiedHuntSpawn(State const& state, float x, float y, float z)
{
    // The points stored are the `creature` row's own coordinates, so the same
    // spawn always resolves to the same numbers; the tolerance is float slack
    // (and covers a corpse mapped back to its spawn from a few yards away).
    for (State::HuntSpawnPoint const& spawn : state.HuntEmptiedSpawns)
        if (std::fabs(spawn.X - x) < 1.0f && std::fabs(spawn.Y - y) < 1.0f && std::fabs(spawn.Z - z) < 2.0f)
            return true;

    return false;
}

void BotQuestMgr::RememberEmptiedHuntSpawnPoint(State& state, float x, float y, float z)
{
    if (IsEmptiedHuntSpawn(state, x, y, z))
        return;

    state.HuntEmptiedSpawns.push_back({ x, y, z });
}

void BotQuestMgr::RememberEmptiedHuntSpawn(Player* bot, State& state, uint32 entry, float x, float y, float z)
{
    // Map the corpse back to the spawn it came from: the hunt's next pass must
    // skip the *spawn*, wherever the creature happened to stand when it died.
    float spawnX = 0.0f;
    float spawnY = 0.0f;
    float spawnZ = 0.0f;
    if (FindCreatureSpawnNear(bot->GetMapId(), entry, x, y, spawnX, spawnY, spawnZ))
        RememberEmptiedHuntSpawnPoint(state, spawnX, spawnY, spawnZ);
    else
        RememberEmptiedHuntSpawnPoint(state, x, y, z);   // no spawn row (a summon): the spot itself
}

bool BotQuestMgr::FindGameObjectSpawn(Player* bot, uint32 entry, float& x, float& y, float& z)
{
    // The gameobject twin of FindCreatureSpawn, and for the same reason: a `click`
    // step may carry no coordinate of its own - the compiler copies the guide
    // block's point onto it, but a block whose lines have no `|goto` leaves none -
    // and the object's own spawn is the only destination left. The spawns come
    // from the startup index (BotWorldIndex, item 887).
    bool found = false;
    float nearest = 0.0f;
    for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(entry))
    {
        if (spawn.Map != bot->GetMapId())
            continue;

        float const dx = spawn.X - bot->GetPositionX();
        float const dy = spawn.Y - bot->GetPositionY();
        float const distance = dx * dx + dy * dy;
        if (found && distance >= nearest)
            continue;

        x = spawn.X;
        y = spawn.Y;
        z = spawn.Z;
        nearest = distance;
        found = true;
    }

    return found;
}

void BotQuestMgr::DiagEnterStep(Player* bot, State& state, BotGuideStep const& step)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Debug", false) || state.DiagEnteredStep == state.Step)
        return;
    state.DiagEnteredStep = state.Step;

    // The cursor itself: without this a step that neither fails nor times out
    // (a `talk`, a `goto` already reached, a silent skip) is invisible.
    GuideEv("step", "diag", bot, state).Str("kind", "cursor").UInt("steps", state.Route ? uint32(state.Route->Steps.size()) : 0)
        .Str("action", ActionName(step.Action)).UInt("quest", step.QuestId).UInt("npc", step.NpcId)
        .Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string("no_coordinate")).Emit();
}

void BotQuestMgr::DiagStep(Player* bot, State& state, std::string const& reason, std::string const& detail)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Questing.Debug", false))
        return;

    // The controller retries the current step every ACTION_INTERVAL_MS, so log
    // each distinct reason once per step. Only `reason` is the throttle key:
    // callers must keep it stable and put anything that changes while the step
    // retries (e.g. a shrinking travel distance) into `detail`.
    if (state.DiagStepIndex == state.Step && state.DiagReason == reason)
        return;
    state.DiagStepIndex = state.Step;
    state.DiagReason = reason;

    BotGuideStep const* step = (state.Route && state.Step < state.Route->Steps.size())
        ? &state.Route->Steps[state.Step] : nullptr;

    GuideEv("step", "diag", bot, state).Str("kind", "reason").Str("action", step ? ActionName(step->Action) : "?")
        .UInt("quest", step ? step->QuestId : 0).Str("reason", reason).Str("detail", detail).Emit();
}

bool BotQuestMgr::RecordProblem(Player* bot, State& state, uint32 questId, char const* reason,
    std::string const& detail)
{
    if (!bot || !reason || !*reason)
        return false;

    // The controller retries the current step every ACTION_INTERVAL_MS, so a
    // defect that is re-detected on every tick must count once per step entry,
    // not four times a second. Keyed by reason, because one step can hit several
    // distinct defects (an item objective with no drop source that then also
    // earns no credit within its budget).
    if (state.ProblemStep != state.Step)
    {
        state.ProblemStep = state.Step;
        state.ProblemKeys.clear();
    }

    uint8 const race = uint8(bot->GetRace());
    uint8 const botClass = uint8(bot->GetClass());

    if (!state.ProblemKeys.insert(reason).second)
        // Already handed to the ledger while the cursor has been on this step - and
        // which row that produced is the ledger's answer, not this call's, because
        // the send can have been refused (an auto-pushed quest, `Bot.Questing.
        // LogProblems = 0`). The give-up paths act on it.
        return sBotMgr->HasQuestProblem(questId, reason, race, botClass);

    bool firstSighting = false;
    bool const recorded = sBotMgr->RecordQuestProblem(questId, reason, detail, race, botClass,
        state.Route ? state.Route->Key : std::string(), state.Step, "quest", &firstSighting);
    GuideEv("quest", "problem", bot, state).UInt("quest", questId).Str("reason", reason).Str("problem_type", "quest")
        .Str("detail", detail).Bool("recorded", recorded).Bool("first_sighting", firstSighting).Emit();
    return recorded;
}

char const* BotQuestMgr::RecordObjectiveDefect(Player* bot, State& state, uint32 questId, std::string const& outcome)
{
    std::string const unhandled = DescribeUnhandledObjectives(bot, questId);
    if (!unhandled.empty())
        return RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled)
            ? PROBLEM_OBJECTIVE_UNHANDLED : nullptr;

    // "objective total 0 at the give-up after 3 rewind(s)" does not say which objective
    // or why the bot could not credit it. When the objective is one no client could
    // deliver (unspawned, nothing credits it - 26674's 315, 26720's 43860, 26777's
    // 43930), that *is* the defect, and the row has to carry it: it is the only row a
    // quest whose item-use step has no target ever produces.
    std::string detail = DescribeQuestProgress(bot, questId) + outcome;
    // Item 705: an objective that is gaining credit reports its progress, not a missing source.
    if (std::string const progress = DescribeCreditProgress(bot, questId,
            state.ProgressQuestId == questId ? state.LastObjectiveCreditMs : 0); !progress.empty())
        detail += "; credit arrives but too slowly: " + progress;
    if (std::string const credit = DescribeObjectiveCredit(bot, questId); !credit.empty())
        detail += "; " + credit;

    return RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_NO_CREDIT, detail)
        ? PROBLEM_OBJECTIVE_NO_CREDIT : nullptr;
}

void BotQuestMgr::DoGoto(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        DiagStep(bot, state, "goto coordinate could not be resolved");
        FailStep(bot, state, 0, STOP_GOTO_UNRESOLVED, "the goto step's coordinate could not be resolved on map "
            + std::to_string(bot->GetMapId()) + (step.GuideText.empty() ? std::string() : ": `" + step.GuideText + "`"));
        return;
    }

    // Item 1105: one arrival test, the mover's (BotTravelMgr::InReach: within BOT_ARRIVE_RANGE in 2D and on the floor, never
    // in the air), on the floor the walk reaches. Item 912: Zygor measures a goto on the client's map, in 2D; a point whose
    // resolved floor is not the one a player stands on there is reached on the floor a walk there ends on - the navmesh
    // floor at (x, y) nearest the resolved z (BotTravelMgr::WalkFloorZ). The Stormwind flight master's tower (the `fpath`
    // step after Dungar Longdrink 352) can resolve to the terrain at z 98.3 under the tower top at z 109.6, which carries no
    // navmesh polygon: the top is that floor. A cave under the point or a deck over it is a floor farther from the resolved
    // z than the point's own, so it never counts. The floor is read near the point only (it costs a few height probes).
    // It is read once per step and coordinate (State::GotoFloorCache), not every tick.
    constexpr float GOTO_FLOOR_READ_YD = 40.0f;
    float floorZ = z;
    State::GotoFloor& cache = state.GotoFloorCache;
    if (cache.Step != state.Step || cache.X != x || cache.Y != y || cache.Z != z)
        cache.Step = UINT32_MAX;
    if (cache.Step != UINT32_MAX)
        floorZ = cache.FloorZ;
    else if (bot->GetExactDist2d(x, y) <= GOTO_FLOOR_READ_YD)
    {
        floorZ = BotTravelMgr::WalkFloorZ(bot, x, y, z);
        cache = State::GotoFloor{ state.Step, x, y, z, floorZ };
    }
    if (BotTravelMgr::InReach(bot, x, y, floorZ, BOT_ARRIVE_RANGE))
    {
        DiagStep(bot, state, "arrived at the guide point");
        if (std::fabs(floorZ - z) > BotTravelMgr::FLOOR_YD)
            state.EvDoneWhy = "arrived_on_walk_floor";
        Advance(bot, state);
        return;
    }

    // The walk arrives by the same test (MoveToArriving's Horizontal metric), so no band is left where this step walks and
    // the mover holds.
    MoveToArriving(bot, state, x, y, floorZ, BOT_ARRIVE_RANGE, /*allowFly*/ true, "quest", nullptr, BotArriveMetric::Horizontal);
}

bool BotQuestMgr::ResolveTravelTarget(Player* bot, State& state, BotGuideStep const& step, float& x, float& y, float& z) const
{
    // A `|noway` hop: the arrival is the coordinate of the next step that has
    // one, not the hop's own guide point (which is the flight master or vehicle
    // it starts from). Bounded to a few steps so a guide full of travel notes
    // cannot walk the whole route looking for a coordinate.
    if (step.NoWalk && state.Route)
    {
        uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
        for (uint32 i = state.Step + 1; i < limit; ++i)
        {
            BotGuideStep const& next = state.Route->Steps[i];
            if (!next.HasCoordinate())
                continue;

            if (sBotGuideMgr->ResolveCoordinate(bot, next, x, y, z))
                return true;
            break;
        }
    }

    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;

    // Item 1049: a click step's trip goes to the object's own spawn when one stands at the guide point. The guide point's z
    // is a floor resolved there (the ground, or the floor near the bot's own height), which need not be the object's: the
    // Neferset Frond 206579 stands on a terrace at z 35.5 over a walled pocket at z 10.8 that the guide point resolves to
    // from the ground, and a trip (or a flight) to the pocket never reaches it. The nearest spawn of the step's entry
    // within CLICK_SPAWN_AT_POINT_YD (2D) of the point; none, or no gameobject on the step: the guide point as before.
    constexpr float CLICK_SPAWN_AT_POINT_YD = 10.0f;
    if (step.Action == BotGuideAction::Click && step.GameObjectId)
    {
        float bestD = CLICK_SPAWN_AT_POINT_YD;
        BotWorldIndex::SpawnPos const* best = nullptr;
        for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(step.GameObjectId))
        {
            if (spawn.Map != bot->GetMapId())
                continue;
            float const d = std::hypot(spawn.X - x, spawn.Y - y);
            if (d <= bestD)
            {
                bestD = d;
                best = &spawn;
            }
        }
        if (best)
        {
            x = best->X;
            y = best->Y;
            z = best->Z;
        }
    }
    return true;
}

void BotQuestMgr::CloseAttemptEvent(State& state, char const* endedBy, std::string_view reason)
{
    if (!state.EvAttemptId)
        return;
    int64 const at = ActEdgeBegin(state);
    BotSpanTotals const totals = ActTotals(state.Act, state.Act.Attempt);
    sBotEventLog->CloseAttempt(at, state.EvAttemptId, endedBy, reason, state.StepAttempts, state.Act.Attempt.Open ? &totals : nullptr);
    state.EvAttemptId = 0;
    state.Act.Attempt.Open = false;
    ActEdgeEnd(state, at);
}

void BotQuestMgr::CloseTripEvent(Player* bot, State& state, char const* outcome, std::string_view detail)
{
    TravelHost host(*this, bot, state);
    sBotTravelMgr->CloseTrip(bot, state.Trip, host, outcome, detail);
}

void BotQuestMgr::ClearTravelPlan(State& state)
{
    // Any trip still open ends here (a goal change, a halt, a step that moved on): the paths that know why close it first.
    TravelHost host(*this, nullptr, state);
    sBotTravelMgr->ClearTrip(state.Trip, host);
}

// The plan reached its end. A plan for the current step is what the step asked
// for, so the cursor moves on; a plan for the *route's* map ends a trip, not a
// step, so it just goes away - the route travel re-checks the bot's map on the
// next tick and takes over when it is there.
bool BotQuestMgr::FinishTravelPlan(Player* bot, State& state)
{
    bool const forRoute = state.Trip.ForRoute;
    ClearTravelPlan(state);
    state.HasMoveTarget = false;

    if (forRoute)
        return false;

    Advance(bot, state);
    return true;
}

bool BotQuestMgr::UpdateTravelPlan(Player* bot, State& state)
{
    TravelHost host(*this, bot, state);
    return sBotTravelMgr->UpdateTrip(bot, state.Trip, host);
}

// A route whose content is on another map: get the bot to that map before any of
// the route's steps run. The trip is a routed trip to the current step's world
// point, and the controller returns to this function every tick until the bot
// stands on the step's map.
bool BotQuestMgr::UpdateRouteTravel(Player* bot, State& state, uint32 now)
{
    // The trip's target is the CURRENT step's map and point (per-step gate), not the route's majority map.
    uint32 const tgtMap = StepTargetMap(state.Route, state.Step);
    if (!state.Route || tgtMap == BotGuideRoute::MAP_UNKNOWN || OnStepMap(bot, tgtMap))
    {
        state.RouteTravelActive = false;
        return false;
    }

    // Item 1069: a seated bot plans no trip (StartStepTravel's rule): 79620 credits 26320 over Ironclad Cove, three
    // seconds before the Vision of the Past sets its passenger down at the entrance, and the next row's cross-map trip
    // was planned from the cove, seated. The ride's end is where the trip starts.
    if (bot->GetVehicle())
    {
        RefreshStepBudget(state, now);
        return true;
    }

    // Give up on this guide and follow one on the bot's own map instead (the
    // pre-cross-map-travel rule): a bot must not walk after coordinates it can
    // never reach. `why` is what the ledger records, so the missing mode is
    // visible as work rather than as a silent stall.
    auto abandon = [&](std::string const& why)
    {
        if (!state.RouteTravelLogMs || now - state.RouteTravelLogMs > TRAVEL_PLAN_LOG_INTERVAL_MS)
        {
            state.RouteTravelLogMs = now;
            BotEvent("Travel", "plan", "no_travel_mode").Bot(bot).UInt("map", tgtMap)
                .Str("guide", state.Route->Key).Str("why", why).Emit();
            RecordProblem(bot, state, 0, PROBLEM_NO_TRAVEL_MODE, why);
        }

        state.RouteTravelActive = false;
        state.RouteTravelFailures = 0;
        state.TravelCheckStep = UINT32_MAX;

        // The refused guide is excluded for the session (item 503), and a
        // reselection that lands on the same key parks instead of looping.
        if (std::find(state.RefusedRoutes.begin(), state.RefusedRoutes.end(), state.Route->Key) == state.RefusedRoutes.end())
            state.RefusedRoutes.push_back(state.Route->Key);
        sBotGuideMgr->NoteTravelRefused(bot->GetGUID(), tgtMap);   // item 614: the whole map, not just this guide

        BotGuideRoute const* onMap = SelectRouteFor(bot, state, state.RefusedRoutes);
        if (onMap && onMap->Key == state.Route->Key)
            onMap = nullptr;
        if (onMap)
        {
            TouchRouteHist(bot, state, now);
            WriteRouteExit(bot->GetGUID(), state, "travel_reselect", onMap->Key);
            state.Route = onMap;
            state.Step = 0;
            state.StepAttempts = 0;   // item 775: a new route pass has no failed step
            state.FailStepIndex = UINT32_MAX;
            RefreshStepBudget(state, now);
            state.CurrentQuest = 0;
            state.CursorDirty = true;
            state.GivenUpQuests.clear();
            state.PrereqRewound.clear();

            // SelectRoute may hand back another OFF-map guide (item 717: Westfall
            // for a bot on Pandaria). Its step must not run here - the step's
            // travel would price map 0's point on map 870 and fly off the
            // continent into fatigue - so hold this tick: the off-map check in
            // UpdateBot starts the new route's own trip on the next one.
            uint32 const newMap = StepTargetMap(state.Route, state.Step);
            if (newMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, newMap))
                return true;
        }

        else
        {
            // Nothing on the bot's own map either: park rather than run the
            // off-map route's coordinates on this map (item 497).
            state.Finished = true;
            GuideEv("cursor", "finished", bot, state).Str("result", "parking").Str("why", "no_route_reachable").UInt("map", bot->GetMapId())
                .UInt("level", bot->GetLevel()).Emit();
            return true;
        }

        return false;
    };

    // A trip already under way owns the movement. A plan for the route's map ends
    // a *trip*, not a step (`CancelTravelPlan` does not advance the cursor), so
    // the arrival check below decides what happens once it is gone.
    if (state.Trip.Mode)
    {
        if (UpdateTravelPlan(bot, state))
            return true;

        // The plan is gone and the bot is not on the route's map: it landed
        // nowhere (a trip that could not be started, or one that was held too
        // long). One retry is reasonable - a pier whose transport is on its other
        // map, a portal in a phase - but a trip that cannot be made must not
        // restart forever.
        if (bot->GetMapId() != tgtMap && ++state.RouteTravelFailures >= MAX_ROUTE_TRAVEL_ATTEMPTS)
            return abandon("the trip to map " + std::to_string(tgtMap) + " failed "
                + std::to_string(state.RouteTravelFailures) + " time(s); no travel mode completes it");
    }

    if (bot->GetMapId() == tgtMap)
    {
        // The trip can still be in the air: a flight the plan started may have
        // more hops left on the map it just crossed onto (and a plan that was
        // dropped when its flight master fell off the bot's map leaves that
        // flight running). A flight generator owns the *active* movement slot, so
        // a step that starts issuing its own moves now would replace it and drop
        // the bot out of the sky - hold the route until it lands.
        if (!bot->m_taxi.empty() || bot->IsBeingTeleported())
        {
            RefreshStepBudget(state, now);
            return true;
        }

        state.RouteTravelActive = false;
        state.RouteTravelFailures = 0;
        RefreshStepBudget(state, now);
        state.TravelCheckStep = UINT32_MAX;      // check the route's first step from here
        BotEvent("Travel", "executor", "map_arrived").Bot(bot).Str("via", "guide").UInt("map", tgtMap)
            .Str("guide", state.Route->Key).Emit();
        return false;
    }

    // Item 751: the router plans the whole trip to the step's world point (`bot_stopped` 'route' when it finds none).
    BotGuideStep const& step = state.Route->Steps[state.Step];
    WorldLocation const dest(tgtMap, step.WorldX, step.WorldY, 0.0f);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    if (!r.Found || r.Hops.empty())
    {
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}) to map {} ({:.0f}, {:.0f}) for guide '{}' step {}: the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), tgtMap, step.WorldX, step.WorldY, state.Route->Key, state.Step));
        return true;
    }
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartTrip(bot, state.Trip, host, "cross", dest, step.LocUiMap, step.TravelCfg, step.NoTravel, r, /*forRoute*/ true);
    return true;
}

// --- Item 751: the routed trip -------------------------------------------------------
// BotRouter plans the whole trip and BotTravelMgr runs it hop by hop (StartTrip / UpdateTrip on State::Trip); the guide
// side it reaches is TravelHost below. A failed edge is banned (deterministic) or backed off (bot state) and the trip
// replans once from where the bot stands; a second failure or a replan that finds nothing stops the bot
// (`bot_stopped` 'route', StopForRoute).

namespace
{
    /// A plan of one walk hop shorter than this needs no trip: it is the step's own walk.
    constexpr float ROUTED_TRIP_MIN_YD = 30.0f;
}

void BotQuestMgr::CollectRouterParityTargets(std::vector<BotRouter::ParityTarget>& out) const
{
    std::lock_guard<std::mutex> lock(_statesMutex);
    for (auto const& [guid, state] : _states)
    {
        Player* bot = ObjectAccessor::FindPlayer(guid);
        if (!bot || !bot->IsInWorld())
            continue;
        BotRouter::ParityTarget t;
        t.Bot = bot;
        if (state.Trip.Mode == uint8(BotTravelMode::Routed))
        {
            t.Map = state.Trip.Dest.GetMapId(); t.X = state.Trip.Dest.GetPositionX(); t.Y = state.Trip.Dest.GetPositionY();
            t.Z = state.Trip.Dest.GetPositionZ(); t.UiMap = state.Trip.DestUiMap;
            t.TravelCfg = state.Trip.TravelCfg; t.HasTravelCfg = true; t.NoTravel = state.Trip.NoTravel;
            t.Source = "trip";
        }
        else if (state.Route && state.Step < state.Route->Steps.size()
            && StepTargetMap(state.Route, state.Step) != BotGuideRoute::MAP_UNKNOWN)
        {
            BotGuideStep const& step = state.Route->Steps[state.Step];
            t.Map = StepTargetMap(state.Route, state.Step); t.X = step.WorldX; t.Y = step.WorldY; t.Z = 0.0f; t.UiMap = step.LocUiMap;
            t.TravelCfg = step.TravelCfg; t.HasTravelCfg = true; t.NoTravel = step.NoTravel;
            t.Source = "step";
        }
        else
            continue;
        out.push_back(std::move(t));
    }
}

BotRouterResult BotQuestMgr::PlanRoute(Player* bot, State const& state, WorldLocation const& dest) const
{
    BotGuideStep const* gstep = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    return sBotRouter->Reach(bot, dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(),
        gstep ? gstep->LocUiMap : 0u, gstep ? &gstep->TravelCfg : nullptr, gstep && gstep->NoTravel);
}

bool BotQuestMgr::FindTeleportObjectExit(Player* bot, WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) const
{
    constexpr float EXIT_SEARCH_RANGE = 150.0f;     // an enclosed place's exit: the Vault of Memory's is 56 yd from its centre
    constexpr float EXIT_MIN_JUMP = 50.0f;          // a landing next to the bot is no way out
    constexpr float EXIT_MAX_JUMP = 1000.0f;        // a way out lands nearby (the vault's: 565 yd); a portal to another zone is no exit
    constexpr float EXIT_UNDER_TERRAIN = 10.0f;     // the bot stands this far under the map's terrain
    exit = nullptr;
    if (!bot)
        return false;
    // The enclosed place the travel data does not know lies under the map's terrain (the Vault of Memory's floor is
    // 475 yd under the Dornogal surface): a bot on the surface or in a city built on it (Valdrakken, Stormwind) takes
    // the router's own trip, never a teleporter that stands nearby.
    float const terrain = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY());
    if (terrain <= INVALID_HEIGHT || terrain < bot->GetPositionZ() + EXIT_UNDER_TERRAIN)
        return false;

    std::list<GameObject*> objects;
    bot->GetGameObjectListWithEntryInGrid(objects, 0, EXIT_SEARCH_RANGE);
    BotRouterConfig cfg;
    cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
    BotRouterPos const to{ dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), 0 };
    float nearest = 0.0f;
    for (GameObject* go : objects)
    {
        WorldLocation where;
        uint32 spellId = 0;
        // The grid search measures 2D: an object far above or below the bot (the vault's exit under a bot on the
        // Dornogal surface) is out of range here.
        if (!go->isSpawned() || !bot->InSamePhase(go) || bot->GetExactDist(go) > EXIT_SEARCH_RANGE
            || !TeleportObjectLanding(go, where, spellId))
            continue;
        // An enclosed place's way out lands on the same map, somewhere the bot cannot walk to from here.
        if (where.GetMapId() != bot->GetMapId() || bot->GetExactDist(where) < EXIT_MIN_JUMP || bot->GetExactDist(where) > EXIT_MAX_JUMP)
            continue;
        // ... and stands where the bot walks to: an object the navmesh does not reach from here is not this place's exit.
        {
            PathGenerator path(bot);
            path.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() != PATHFIND_NORMAL || pts.empty()
                || (pts.back() - G3D::Vector3(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ())).length() > INTERACTION_DISTANCE - 1.0f)
                continue;
        }
        {
            PathGenerator path(bot);
            path.CalculatePath(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() == PATHFIND_NORMAL && !pts.empty()
                && (pts.back() - G3D::Vector3(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ())).length() <= 3.0f)
                continue;
        }
        BotRouterPos const from{ where.GetMapId(), where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), 0 };
        if (!sBotRouter->Plan(bot, from, to, cfg).Found)
            continue;
        float const distance = bot->GetExactDist(go);
        if (!exit || distance < nearest)
        {
            exit = go;
            nearest = distance;
            landing = where;
        }
    }
    return exit != nullptr;
}

bool BotQuestMgr::DriveTeleportObjectExit(Player* bot, State& state)
{
    if (state.ExitObject.IsEmpty())
        return false;
    if (state.ExitObjectStep != state.Step)
    {
        state.ExitObject.Clear();
        return false;
    }

    constexpr float EXIT_MOVED_YD = 50.0f;
    constexpr uint32 EXIT_USE_WAIT_MS = 10 * IN_MILLISECONDS;
    constexpr uint32 EXIT_WALK_MAX_MS = 90 * IN_MILLISECONDS;   // the search admits an object within 150 yd by navmesh
    GameObject* go = ObjectAccessor::GetGameObject(*bot, state.ExitObject);
    if (state.ExitObjectUsedMs)
    {
        // The use's teleport moved the bot: the step's travel plans again from the landing.
        if (!go || bot->GetMapId() != go->GetMapId() || bot->GetExactDist(go) > EXIT_MOVED_YD)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "took").UInt("map", bot->GetMapId())
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("area", bot->GetAreaId()).Emit();
            state.ExitObject.Clear();
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.ExitObjectUsedMs, getMSTime()) < EXIT_USE_WAIT_MS)
            return true;
        BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_moved").Str("object", go->GetName()).UInt("entry", go->GetEntry()).Emit();
        state.ExitObject.Clear();
        state.TravelCheckStep = UINT32_MAX;
        return false;    // the next travel check stops the step with no_route (one exit per step)
    }

    if (!go || !go->isSpawned())
    {
        state.ExitObject.Clear();
        return false;
    }
    if (!go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        // The walk to the object is bounded: one that does not arrive gives the step back to its own travel.
        if (getMSTimeDiff(state.ExitObjectChosenMs, getMSTime()) > EXIT_WALK_MAX_MS)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_reached").Str("object", go->GetName())
                .UInt("entry", go->GetEntry()).UInt("after_s", EXIT_WALK_MAX_MS / IN_MILLISECONDS).Real("left_yd", bot->GetExactDist(go)).Emit();
            state.ExitObject.Clear();
            state.HasMoveTarget = false;
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInCombat())
        return true;

    state.ExitObjectUsedMs = getMSTime();
    BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "use").Str("object", go->GetName()).UInt("entry", go->GetEntry())
        .Real("x", go->GetPositionX()).Real("y", go->GetPositionY()).Real("z", go->GetPositionZ()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    return true;
}

bool BotQuestMgr::RouterReachesRouteMap(Player* bot, BotGuideRoute const* route, uint32 fromStep, uint32 map) const
{
    if (!bot || !route)
        return false;
    // The route's first located step on that map (UpdateRouteTravel's target), from the cursor on.
    for (uint32 i = fromStep; i < route->Steps.size(); ++i)
    {
        BotGuideStep const& s = route->Steps[i];
        if (s.HasCoordinate() && s.HasMapId && s.MapId == map)
            return sBotRouter->Reach(bot, map, s.WorldX, s.WorldY, 0.0f, s.LocUiMap, &s.TravelCfg, s.NoTravel).Found;
    }
    return false;
}

void BotQuestMgr::StopForRoute(Player* bot, State& state, char const* reason, std::string const& detail)
{
    if (!bot || state.Halted)
        return;

    ClearTravelPlan(state);
    CloseAttemptEvent(state, "route_stop", reason);
    StopCombat(bot, state);
    state.Halted = true;
    state.RouteTravelActive = false;
    state.GrindStep = UINT32_MAX;

    bool const onStep = state.Route && state.Step < state.Route->Steps.size();
    uint32 const stepIndex = onStep ? state.Step : 0;
    uint32 const questId = onStep ? state.Route->Steps[stepIndex].QuestId : 0;
    if (state.Route)
        SaveRouteCursor(bot, state);

    std::string g = state.Route ? state.Route->Key : std::string(), r = reason, d = detail, b = GitRevision::GetHash();
    CharacterDatabase.EscapeString(g);
    CharacterDatabase.EscapeString(r);
    CharacterDatabase.EscapeString(d);
    CharacterDatabase.EscapeString(b);
    CharacterDatabase.DirectExecute(Trinity::StringFormat(
        "REPLACE INTO bot_stopped (guid, kind, guide_key, step, quest_id, reason, detail, attempts, build, stopped_at) "
        "VALUES ({}, 'route', '{}', {}, {}, '{}', '{}', 1, '{}', NOW())",
        bot->GetGUID().GetCounter(), g, stepIndex, questId, r, d, b).c_str());
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        _stopped.insert(bot->GetGUID());
    }
    BotEvent("Pool", "park", "parked").Bot(bot).By("framework").Str("kind", "stop").Str("stop_kind", "route")
        .Str("guide", state.Route ? state.Route->Key : std::string()).UInt("step", stepIndex).Str("reason", reason)
        .Str("detail", detail).UInt("quest_id", questId).UInt("attempts", 1).Emit();
    BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route ? state.Route->Key : std::string())
        .UInt("step", stepIndex).UInt("quest_id", questId).Str("reason", reason).Str("detail", detail).Str("then", "stop").Emit();

    std::lock_guard<std::mutex> lock(_stopMutex);
    _pendingLogouts.emplace_back(bot->GetGUID(), "route_stopped");
}

namespace
{
    /// The step's target when it rides the bot's own transport, in search range and visible
    /// to the bot (nullptr when the bot is on no transport): a creature or gameobject of the
    /// step's entry, or for an accept / turnin step a starter / ender of its quest. The grid
    /// search covers a transport's static passengers (its spawned crew), which are not in
    /// Transport::GetPassengers().
    WorldObject const* StepTargetOnTransport(Player const* bot, BotGuideStep const& step)
    {
        TransportBase const* const transport = bot->GetTransport();
        if (!transport)
            return nullptr;

        bool const accept = step.QuestId && step.Action == BotGuideAction::Accept;
        bool const turnIn = step.QuestId && step.Action == BotGuideAction::TurnIn;

        if (step.NpcId || accept || turnIn)
        {
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
            for (Creature const* const c : creatures)
                if (c->GetTransport() == transport && bot->CanSeeOrDetect(c)
                    && (step.NpcId ? c->GetEntry() == step.NpcId : (accept ? c->hasQuest(step.QuestId) : c->hasInvolvedQuest(step.QuestId))))
                    return c;
        }
        if (step.GameObjectId || accept || turnIn)
        {
            std::list<GameObject*> objects;
            bot->GetGameObjectListWithEntryInGrid(objects, step.GameObjectId, BOT_NPC_SEARCH_RANGE);
            for (GameObject const* const go : objects)
                if (go->GetTransport() == transport && bot->CanSeeOrDetect(go)
                    && (step.GameObjectId ? go->GetEntry() == step.GameObjectId : (accept ? go->hasQuest(step.QuestId) : go->hasInvolvedQuest(step.QuestId))))
                    return go;
        }
        return nullptr;
    }
}

void BotQuestMgr::StartStepTravel(Player* bot, State& state, BotGuideStep const& step)
{
    if (!sBotTravelMgr->TravelEnabled())
        return;

    // Item 1069: a seated bot plans no trip - the vehicle carries it. The Incense Burner's vision (42693) flies the
    // passenger 440 yd from the use step's point; the step's travel check opened a walk to the point from the seat, its
    // watchdog judged the held walk stuck and the island recovery ported the bot to the graveyard, out of the vision.
    if (bot->GetVehicle())
        return;

    // A bot riding a transport plans no trip when the step's target rides the same
    // transport, whatever the step's coordinate says: the guide point is a copy of the
    // target elsewhere (the NPE ship's Jaina is located at her beach spawn) or a
    // transport-local point, neither reachable from the deck, while the step's own
    // action finds the passenger by entry in search range.
    if (WorldObject const* passenger = StepTargetOnTransport(bot, step))
    {
        DiagStep(bot, state, "target rides the bot's transport: no trip, the step's own action runs",
            Trinity::StringFormat("{} entry {}", passenger->GetName(), passenger->GetEntry()));
        return;
    }
    // The transport's crew (its static passengers) is spawned by the transport's own update
    // once the bot's grid is active, which can be after the bot's first step tick: a bot on a
    // transport waits up to TRANSPORT_TARGET_WAIT_MS for the target to show aboard before the
    // router is asked (a plan from a moving deck finds nothing).
    if (bot->GetTransport() && !state.Trip.Mode)
    {
        uint32 const nowMs = getMSTime();
        if (state.TransportWaitStep != state.Step)
        {
            state.TransportWaitStep = state.Step;
            state.TransportWaitMs = nowMs;
        }
        if (getMSTimeDiff(state.TransportWaitMs, nowMs) < TRANSPORT_TARGET_WAIT_MS)
        {
            std::list<Creature*> creatures;
            if (step.NpcId)
                bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
            DiagStep(bot, state, "on a transport, waiting for the step's target to show aboard",
                Trinity::StringFormat("entry {}: {} in range", step.NpcId, creatures.size()));
            return;
        }
    }

    // The controller retries the step every ACTION_INTERVAL_MS, so a step is
    // checked at most once per TRAVEL_CHECK_INTERVAL_MS: the check resolves the
    // step's coordinate and asks the router for a plan.
    uint32 const now = getMSTime();
    if (state.TravelCheckStep == state.Step && now - state.TravelCheckMs < TRAVEL_CHECK_INTERVAL_MS)
        return;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!ResolveTravelTarget(bot, state, step, x, y, z))
        return;                                             // no travel target

    state.TravelCheckStep = state.Step;
    state.TravelCheckMs = now;

    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
        return;                                             // already there: no travel
    if (WithinStepArriveRadius(bot, step, x, y, z))
        return;                                             // item 705: inside the guide's arrive radius

    // Item 751: the router owns every leg - one plan per step, started as a routed trip (an all-walk plan too).
    if (state.TravelStartedStep == state.Step || state.Trip.Mode)
        return;
    state.TravelStartedStep = state.Step;
    WorldLocation const dest(bot->GetMapId(), x, y, z);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    if (!r.Found || r.Hops.empty())
    {
        // Item 761: a point on this map the travel data has no node for (the Vault of Memory, UiMap 2367) that the
        // navmesh walks to from here: the step's own walk, no trip.
        if (dest.GetMapId() == bot->GetMapId())
        {
            PathGenerator path(bot);
            path.CalculatePath(x, y, z, false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() == PATHFIND_NORMAL && !pts.empty() && (pts.back() - G3D::Vector3(x, y, z)).length() <= 3.0f)
            {
                DiagStep(bot, state, "the router has no route to the step point and the navmesh walks it: the step's own walk",
                    Trinity::StringFormat("({:.0f}, {:.0f}, {:.0f})", x, y, z));
                return;
            }
        }
        // Item 761: no route out of an enclosed place the travel data does not cover (the Vault of Memory under
        // Dornogal): the teleport object a player takes out of it, once per step, when the router goes on from its landing.
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (state.ExitObjectStep != state.Step && FindTeleportObjectExit(bot, dest, exit, landing))
        {
            state.ExitObjectStep = state.Step;
            state.ExitObject = exit->GetGUID();
            state.ExitObjectUsedMs = 0;
            state.ExitObjectChosenMs = getMSTime();
            state.TravelStartedStep = UINT32_MAX;
            BotEvent("Travel", "plan", "exit_object").Bot(bot).Str("why", "no_route").UInt("from_map", bot->GetMapId())
                .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
                .Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("step", state.Step).Str("object", exit->GetName())
                .UInt("entry", exit->GetEntry()).Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY())
                .Real("object_z", exit->GetPositionZ()).UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            return;
        }
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}, {:.0f}) to ({:.0f}, {:.0f}, {:.0f}) for guide '{}' step {}: the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), x, y, z, state.Route ? state.Route->Key : std::string(), state.Step));
        return;
    }
    // One short walk hop is the step's own walk: no trip.
    if (r.Hops.size() == 1 && r.Hops[0].Kind == "walk" && bot->GetExactDist2d(x, y) < ROUTED_TRIP_MIN_YD)
        return;
    // Item 761: a trip that starts by walking or flying across this map from an enclosed place the travel data does not
    // know (the Vault of Memory under Dornogal reads as Isle of Dorn to the router, so it plans a straight leg through the
    // rock): the same-map teleport object a player takes out, when the navmesh cannot walk the bot to its landing.
    if (state.ExitObjectStep != state.Step && (r.Hops[0].Kind == "walk" || r.Hops[0].Kind == "fly"))
    {
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (FindTeleportObjectExit(bot, dest, exit, landing))
        {
            state.ExitObjectStep = state.Step;
            state.ExitObject = exit->GetGUID();
            state.ExitObjectUsedMs = 0;
            state.ExitObjectChosenMs = getMSTime();
            state.TravelStartedStep = UINT32_MAX;
            BotEvent("Travel", "plan", "exit_object").Bot(bot).Str("why", "cannot_walk_out").UInt("from_map", bot->GetMapId())
                .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
                .Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("step", state.Step).Str("object", exit->GetName())
                .UInt("entry", exit->GetEntry()).Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY())
                .Real("object_z", exit->GetPositionZ()).UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            return;
        }
    }
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartTrip(bot, state.Trip, host, "same", dest, step.LocUiMap, step.TravelCfg, step.NoTravel, r, /*forRoute*/ false);
}

std::set<uint32> BotQuestMgr::RemainingRouteQuestIds(State const& state) const
{
    std::set<uint32> remaining;

    if (state.Route)
        for (std::size_t i = state.Step; i < state.Route->Steps.size(); ++i)
            if (state.Route->Steps[i].QuestId)
                remaining.insert(state.Route->Steps[i].QuestId);

    return remaining;
}

uint32 BotQuestMgr::LogOccupancy(Player* bot) const
{
    uint32 used = 0;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (bot->GetQuestSlotQuestId(slot))
            ++used;

    return used;
}

std::set<uint32> BotQuestMgr::RouteQuestIds(State const& state) const
{
    std::set<uint32> named;

    if (state.Route)
        for (BotGuideStep const& step : state.Route->Steps)
            if (step.QuestId)
                named.insert(step.QuestId);

    return named;
}

std::string BotQuestMgr::AbandonRefusal(Player* bot, State& state, uint32 questId,
    std::set<uint32> const& remaining) const
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return "no quest_template row for it";

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
        return "it is not on the log";

    // ...unless this pass has already given up on the quest (roadmap item 151): the step walk
    // skips every step of a given-up quest as a unit (`AdvancePastQuest`) and
    // `RewindToQuestObjectives` refuses to walk back into it, so a step of it that is still ahead
    // of the cursor is one the route will never run. Holding its slot for the whole route is what
    // kept given-up quests on full logs - the sweep of `State::GivenUpQuests` could only ever free
    // the ones whose steps were already behind the cursor.
    if (remaining.count(questId) && !state.GivenUpQuests.count(questId))
        return "the route still runs one of its steps";

    // What the bot is working on right now: Zygor puts the quest id on the `collect` line, never on
    // the `kill`/`use` that feeds it, so the *resolved* quest of the current step is the one to
    // compare - the same resolution the step watchdog charges objective progress to. A quest the
    // route gave up on can still be the one a step is crediting (its give-up came from an earlier
    // step of the same quest), and abandoning it mid-credit would throw the work away.
    if (state.Route && state.Step < state.Route->Steps.size()
        && ResolveStepQuest(state, state.Route->Steps[state.Step]) == questId)
        return "the current step is working on it";

    if (state.ProgressQuestId == questId)
        return "its objectives are the ones this step has been crediting";

    // Never a quest a successor the route wants is judged by. The core reads its *log state*:
    // `SatisfyQuestPreviousQuest` (a negative PrevQuestID wants it INCOMPLETE), the
    // `DependentPreviousQuests` list, and the quest's own `NextQuestID` all decide whether that
    // successor can be taken at all - abandoning this one would change the answer.
    if (uint32 const next = quest->GetNextQuestId())
        if (remaining.count(next))
            return "quest " + std::to_string(next) + " (its successor) is still wanted";

    for (uint32 const successor : remaining)
    {
        if (successor == questId)
            continue;

        Quest const* const wanted = sObjectMgr->GetQuestTemplate(successor);
        if (!wanted)
            continue;

        if (uint32(std::abs(wanted->GetPrevQuestId())) == questId)
            return "quest " + std::to_string(successor) + " still needs it as its prerequisite";

        for (uint32 const prev : wanted->DependentPreviousQuests)
            if (prev == questId)
                return "quest " + std::to_string(successor) + " still lists it as a dependent previous quest";
    }

    // The core's own gate for a quest a client may not abandon once begun
    // (`QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN`, `HandleQuestLogRemoveQuest`): a bot must not drive
    // the handler past it, and the flag is only meaningful when an objective is already complete.
    if (quest->HasFlagEx(QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN))
    {
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot < MAX_QUEST_LOG_SIZE)
            for (QuestObjective const& objective : quest->GetObjectives())
                if (bot->IsQuestObjectiveComplete(slot, quest, objective))
                    return "an objective is complete and it may not be abandoned once begun";
    }

    return std::string();
}

void BotQuestMgr::ObserveQuestObjectives(Player* bot, State& state)
{
    if (!sBotEventLog->Enabled())
        return;

    // One compare per objective of each quest on the log; an event only where the count moved. A count first seen
    // is the baseline (a relog, a quest accepted before the log was on), not a change. Quest completion has the same
    // baseline: a quest already COMPLETE the first time it is seen on the log (at login, or accepted complete) writes
    // no objectives_done; only a quest seen not COMPLETE and later COMPLETE does. The only writer of objectives_done.
    std::set<uint32> live;
    std::set<uint32> liveQuests;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;
        // The objectives of a quest on the log are all met (the quest reads COMPLETE): announced once while it stays.
        liveQuests.insert(questId);
        bool const firstSight = !state.QuestSeen.count(questId);
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.StorageIndex < 0)
                continue;
            live.insert(objective.ID);
            int32 const now = bot->GetQuestObjectiveData(objective);
            auto [it, fresh] = state.ObjSeen.try_emplace(objective.ID, now);
            if (fresh || it->second == now)
                continue;
            GuideEv("quest", "objective", bot, state).UInt("quest", questId).UInt("objective", objective.ID)
                .Int("objective_type", int64(objective.Type)).Int("object", objective.ObjectID)
                .Int("from", it->second).Int("to", now).Int("required", objective.Amount).Emit();
            it->second = now;
        }
        // After this quest's objective rows, so the row that reaches `required` has the lower id. Complete at first
        // sight enters ObjDone silently (the baseline).
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && state.ObjDone.insert(questId).second && !firstSight)
            GuideEv("quest", "objectives_done", bot, state).UInt("quest", questId).Emit();
    }
    for (auto it = state.ObjSeen.begin(); it != state.ObjSeen.end();)
        it = live.count(it->first) ? std::next(it) : state.ObjSeen.erase(it);
    for (auto it = state.ObjDone.begin(); it != state.ObjDone.end();)
        it = liveQuests.count(*it) ? std::next(it) : state.ObjDone.erase(it);
    state.QuestSeen = std::move(liveQuests);
}

void BotQuestMgr::EventSpanOf(ObjectGuid guid, uint64& attempt, uint64& trip, int64& step) const
{
    if (State const* st = FindState(guid))
    {
        attempt = st->EvAttemptId;
        trip = st->Trip.EvTripId;
        step = st->Route ? int64(st->Step) : -1;
    }
}

BotEvent BotQuestMgr::GivenUpEv(Player* bot, uint32 questId, std::string const& reason, char const* then) const
{
    State const* st = FindState(bot->GetGUID());
    BotEvent ev("Guide", "quest", "given_up");
    ev.Bot(bot);
    if (st)
        ev.Span(st->EvAttemptId, st->Trip.EvTripId).Int("step", st->Route ? int64(st->Step) : -1);
    ev.UInt("quest", questId).Str("reason", reason).Str("then", then);
    return ev;
}

bool BotQuestMgr::AbandonLogQuest(Player* bot, uint32 questId, std::string const& why)
{
    uint16 const slot = bot->FindQuestSlot(questId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;

    // The core's own abandon path, driven with a synthetic packet exactly as `DoAccept` drives the
    // accept handler: the source item the bot cannot put down still refuses the abandon
    // (`TakeQuestSourceItem`), the timed-quest bookkeeping, the spawn-tracking update, the
    // quest-tracker row and the script hook all run, and nothing here re-implements them.
    WorldPackets::Quest::QuestLogRemoveQuest packet((WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)));
    packet.Entry = uint8(slot);
    bot->GetSession()->HandleQuestLogRemoveQuest(packet);

    if (bot->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE)
    {
        GivenUpEv(bot, questId, why, "abandon_refused").Emit();
        return false;
    }

    GivenUpEv(bot, questId, why, "abandoned").Emit();
    return true;
}

uint32 BotQuestMgr::AbandonGivenUpLogQuests(Player* bot, State& state, uint32 wantQuestId,
    std::set<uint32> const& remaining, bool logKeepers)
{
    uint32 dropped = 0;

    // What this route pass has already given up on. `State::GivenUpQuests` is what makes the
    // controller skip a quest's steps, and it is persisted with the cursor; the quest, however,
    // stays on the log and keeps its slot, so the give-up that saved one quest's budget ends up
    // costing every accept behind it. All of them are swept (not just enough for one slot): the
    // set is per route pass and grows as the route runs, so the rest would each cost the next
    // accept the same walk to a giver it cannot use.
    for (auto const& [questId, note] : state.GivenUpQuests)
    {
        std::string const refusal = AbandonRefusal(bot, state, questId, remaining);
        if (!refusal.empty())
        {
            // Only a quest that is actually on the log is worth a line: a give-up for a quest the
            // bot never accepted has no slot to free.
            if (logKeepers && bot->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE)
                GivenUpEv(bot, questId, refusal, "kept").UInt("for_quest", wantQuestId).Emit();
            continue;
        }

        std::string why = "the route gave up on it for this pass";
        if (note.Head && note.Head != questId)
            why += " (with quest " + std::to_string(note.Head) + ")";
        if (!note.Reason.empty())
            why += " [" + note.Reason + "]";

        if (AbandonLogQuest(bot, questId, why))
            ++dropped;
    }

    return dropped;
}

void BotQuestMgr::CollectUnwantedLogQuests(Player* bot, State& state, uint32 keepQuestId,
    std::set<uint32> const& remaining, std::set<uint32> const& routeQuestIds,
    std::vector<UnwantedLogQuest>& out) const
{
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || questId == keepQuestId || routeQuestIds.count(questId))
            continue;

        if (!AbandonRefusal(bot, state, questId, remaining).empty())
            continue;

        out.push_back(UnwantedLogQuest{ questId, GetQuestObjectiveTotal(bot, questId) });
    }

    // The rule, so that two bots with the same log always drop the same quest and two ledger rows
    // compare: the fewest credited objectives first (the least paid-for work is thrown away), then
    // the lowest quest id.
    std::sort(out.begin(), out.end(), [](UnwantedLogQuest const& left, UnwantedLogQuest const& right)
    {
        return left.Objectives != right.Objectives ? left.Objectives < right.Objectives
                                                   : left.QuestId < right.QuestId;
    });
}

uint32 BotQuestMgr::SweepUnwantedLogQuests(Player* bot, State& state)
{
    if (!state.Route)
        return 0;

    if (!sConfigMgr->GetBoolDefault("Bot.Questing.AbandonUnwantedQuests", true))
        return 0;

    // No occupancy test: a quest no step of the current route names is dead weight whether or not
    // the log happens to be full, and the accept-time sweep's own reasoning ("the set is per route
    // pass and grows as the route runs, so the rest would each cost the next accept the same walk
    // to a giver it cannot use") is about the *next* accept, not the current one. Gating on a full
    // log is what left the fleet's 499 dead rows sitting there for 65 hours - the only accept that
    // ever paid for them was the one already being refused.
    uint32 const slotsBefore = LogOccupancy(bot);
    std::set<uint32> const remaining = RemainingRouteQuestIds(state);
    std::set<uint32> const routeQuestIds = RouteQuestIds(state);

    // The accept-time sweep's two rules (`FreeQuestLogSlot`), applied to *every* candidate rather
    // than to the one slot an accept asked for. `keepQuestId` is 0 - no accept is in flight, so
    // nothing on the log has to be held back for one.
    uint32 dropped = AbandonGivenUpLogQuests(bot, state, 0, remaining, false);

    std::vector<UnwantedLogQuest> unwanted;
    CollectUnwantedLogQuests(bot, state, 0, remaining, routeQuestIds, unwanted);
    for (UnwantedLogQuest const& victim : unwanted)
        if (AbandonLogQuest(bot, victim.QuestId,
                "no step of the current route names it, so the slot is dead weight (the log held "
                + std::to_string(slotsBefore) + " of " + std::to_string(MAX_QUEST_LOG_SIZE)
                + " slots); swept on the bot's own clock ("
                + std::to_string(victim.Objectives) + " credited objective(s), "
                + std::to_string(unwanted.size()) + " such quests: Bot.Questing.AbandonUnwantedQuests)"))
            ++dropped;

    return dropped;
}

bool BotQuestMgr::FreeQuestLogSlot(Player* bot, State& state, uint32 wantQuestId)
{
    if (bot->SatisfyQuestLog(false))
        return true;

    bool const firstNote = state.LogSlotSweepStep != state.Step;
    state.LogSlotSweepStep = state.Step;

    uint32 const slotsBefore = LogOccupancy(bot);
    std::set<uint32> const remaining = RemainingRouteQuestIds(state);
    std::set<uint32> const routeQuestIds = RouteQuestIds(state);

    // 1. What this route pass has already given up on (`AbandonGivenUpLogQuests`): the controller
    //    skips their steps but never handed the log slot back, so every one of them that the guards
    //    allow is abandoned - the rest would each cost the next accept the same walk to a giver it
    //    cannot use.
    AbandonGivenUpLogQuests(bot, state, wantQuestId, remaining, firstNote);

    if (bot->SatisfyQuestLog(false))
    {
        GuideEv("quest", "given_up", bot, state).UInt("quest", wantQuestId).Str("reason", "slot_freed_for_this_quest")
            .Str("then", "abandoned").UInt("slots_used", LogOccupancy(bot)).UInt("slots", MAX_QUEST_LOG_SIZE).Emit();
        return true;
    }

    // 2. Still no free slot: the slots are held by quests this route still wants, or by quests it
    //    can no longer use at all - the live shape. A quest absent from *every* step of the guide
    //    has no accept to retry, no objective step for `RewindToQuestObjectives` (it walks back from
    //    a step of the quest) and nothing for `RewindToUnfinishedQuest` (it scans the whole step
    //    list at the route's end) to requeue: for this route pass it is dead weight, and it is what
    //    the policy below spends a slot on.
    bool abandonedForSlot = false;
    if (sConfigMgr->GetBoolDefault("Bot.Questing.AbandonUnwantedQuests", true))
    {
        std::vector<UnwantedLogQuest> unwanted;
        CollectUnwantedLogQuests(bot, state, wantQuestId, remaining, routeQuestIds, unwanted);

        if (!unwanted.empty())
        {
            uint32 const victim = unwanted.front().QuestId;
            int32 const victimObjectives = unwanted.front().Objectives;
            AbandonLogQuest(bot, victim, "the route has no step for it left and the log is full while accepting "
                + std::to_string(wantQuestId) + " ("
                + std::to_string(victimObjectives) + " credited objective(s), the fewest of "
                + std::to_string(unwanted.size()) + " such quests: Bot.Questing.AbandonUnwantedQuests)");

            if (bot->SatisfyQuestLog(false))
            {
                RecordProblem(bot, state, victim, PROBLEM_QUEST_LOG_FULL,
                    "dropped while accepting " + std::to_string(wantQuestId) + ": the quest log was full ("
                    + std::to_string(slotsBefore) + "/" + std::to_string(MAX_QUEST_LOG_SIZE)
                    + ") with quests this route still wants and quests it has no step for; the rule took the quest with the fewest credited objectives ("
                    + std::to_string(victimObjectives) + ") of " + std::to_string(unwanted.size())
                    + " unusable ones, lowest quest id on a tie (Bot.Questing.AbandonUnwantedQuests)");

                return true;
            }

            abandonedForSlot = true;
        }
    }

    // Legitimately full: the route wants more quests than the log holds, and every slot is one of
    // them (or the one the handler itself refused to give up). The ledger row is what makes that
    // durable - an INFO line is not (roadmap item 124) - and the caller skips the accept instead of
    // standing at the giver for its whole interaction budget (which is what the pre-item-125 code
    // did while the row named the wrong reason: `accept_refused` / `CanAddQuest false` reads as a
    // defect of the quest's data, and the quest's data is fine).
    if (firstNote)
        GuideEv("quest", "given_up", bot, state).UInt("quest", wantQuestId).Str("reason", "no_log_slot_to_free")
            .Str("then", abandonedForSlot ? "abandon_refused" : "kept").UInt("slots_used", slotsBefore).UInt("slots", MAX_QUEST_LOG_SIZE).Emit();

    RecordProblem(bot, state, wantQuestId, PROBLEM_QUEST_LOG_FULL,
        "the quest log holds all " + std::to_string(slotsBefore) + " of " + std::to_string(MAX_QUEST_LOG_SIZE)
        + " slots and none of them is the route's to drop: no quest of `State::GivenUpQuests` is on the log, "
        + "and every quest the route has no step for is held back by a guard (a wanted successor, an "
        + "objective being credited, `QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN`)"
        + (abandonedForSlot ? ", or the core's own abandon path refused the drop" : "")
        + "; the accept is skipped (Bot.Questing.AbandonUnwantedQuests)");

    return false;
}

void BotQuestMgr::DoAccept(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        DiagStep(bot, state, "accept step without a quest id");
        Advance(bot, state);
        return;
    }

    // A turn-in-type quest (`QUEST_TYPE_TURNIN`, `Quest::IsTurnIn`) is never accepted: it has no
    // starter, its ender lists it in the quest menu and the reward handler takes it at any status
    // (the core may also have put it in the log already). The guide's `accept` step hands it in at
    // its ender instead; a rewarded one falls through to the skip below.
    if (Quest const* turnInQuest = sObjectMgr->GetQuestTemplate(step.QuestId);
        IsPureTurnInQuest(turnInQuest) && bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_REWARDED)
    {
        DoTurnInTypeAccept(bot, state, step);
        return;
    }

    QuestStatus const currentStatus = bot->GetQuestStatus(step.QuestId);
    if (currentStatus != QUEST_STATUS_NONE)
    {
        // Conditional variant that is already on the log (or rewarded).
        DiagStep(bot, state, std::string("quest is already in the log, nothing to accept (")
            + QuestStatusName(currentStatus) + ")");
        Advance(bot, state);
        return;
    }

    // Item 861: one alternative of the step's `|or` accept group. Another alternative held or done satisfies
    // the step; an alternative nothing starts (no creature, gameobject or item starter - the server hands it,
    // like the Chromie Time intro quests) is not tried while another alternative of the group has a starter.
    if (!step.OrQuests.empty())
    {
        for (uint32 alt : step.OrQuests)
            if (bot->GetQuestStatus(alt) != QUEST_STATUS_NONE || bot->IsQuestRewarded(alt))
            {
                GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "or_alternative_held").UInt("alternative", alt).Emit();
                Advance(bot, state);
                return;
            }
        auto const hasStarter = [](uint32 q)
        {
            return !sBotGuideMgr->GetQuestStarters(q).empty() || !sBotGuideMgr->GetQuestStarterGameObjects(q).empty()
                || sBotGuideMgr->GetQuestStarterItem(q) != 0;
        };
        if (!hasStarter(step.QuestId))
            for (uint32 alt : step.OrQuests)
                if (hasStarter(alt))
                {
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "no_starter_alternative_has_one").UInt("alternative", alt).Emit();
                    Advance(bot, state);
                    return;
                }
    }

    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest)
    {
        DiagStep(bot, state,
            "no quest template loaded for this id (missing from quest_template or rejected at load)");
        RecordProblem(bot, state, step.QuestId, PROBLEM_QUEST_MISSING,
            "the guide names this quest but the server has no quest_template row for it");
        FailStep(bot, state, step.QuestId, PROBLEM_QUEST_MISSING,
            "the guide names this quest but the server has no quest_template row for it");
        return;
    }

    // The compiler flattens the guide's class/race conditionals: a step group
    // contains one accept per variant. Skip every variant this bot cannot take,
    // but say which gate rejected it: a skipped accept is otherwise invisible,
    // and the head of a prerequisite chain cascades into silent skips for every
    // quest behind it.
    if (!bot->CanTakeQuest(quest, false))
    {
        if (sConfigMgr->GetBoolDefault("Bot.Questing.Debug", false))
        {
            DiagStep(bot, state, "cannot take the quest: " + DescribeTakeQuestGates(bot, quest));

            // Run the core's own message path too: every failing check then logs
            // its precise reason (quest id, mask, level) to the `misc` logger,
            // which is what Logger.misc exposes when more detail is wanted. The
            // resulting packet is dropped, because a bot session has no client.
            bot->CanTakeQuest(quest, true);
        }

        // A class/race/level variant of the flattened guide group is a *correct*
        // skip and must not reach the ledger; anything else is a quest the
        // server cannot give this bot. The gate breakdown is the row's detail.
        switch (ClassifyTakeQuestFailure(bot, quest))
        {
            case TakeQuestFailure::Variant:
                if (uint32 const never = NeverOfferedPrerequisiteHead(bot, quest))
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "variant_prerequisite_outside_race_class")
                        .UInt("prereq", never).Emit();
                break;
            case TakeQuestFailure::Prerequisite:
            {
                uint32 const blocking = GetBlockingPrerequisite(bot, quest, state.Route, state.Step);

                // The other branch of a split the bot already took: this quest and a sibling lead to the same next
                // quest, each behind its own prerequisite, and the bot holds the sibling's (Fel Secrets' spec
                // choice: 39515 needs 39518 Vengeance, 39516 needs 39517 Havoc, both lead to 39663). The step is
                // not this bot's - a correct skip like a class variant, with no ledger row and no stop.
                if (uint32 const sibling = blocking ? FindTakenBranchSibling(bot, quest, blocking) : 0)
                {
                    GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "other_branch_taken").UInt("branch", sibling)
                        .UInt("prereq", blocking).Emit();
                    DiagStep(bot, state, "quest " + std::to_string(step.QuestId) + " not applicable: other branch "
                        + std::to_string(sibling) + " taken");
                    Advance(bot, state);
                    return;
                }

                // The prerequisite is one this route's *own* steps still owe: its turn-in sits
                // behind the cursor (the same step group holds both, and the controller reached
                // this accept after the turn-in's step was left behind - a give-up that moved past
                // it, a cursor resumed inside the group, a route re-derived from a later frontier),
                // or its own accept was run past earlier. Retrying the accept from here cannot
                // succeed, and advancing past it records a row that the next pass repeats while the
                // step behind the cursor never runs. Walk back and finish the prerequisite instead;
                // the successor's accept is retried when the cursor comes forward again.
                //
                // Deliberately before the ledger write: a refusal the controller can undo itself is
                // not a defect of the quest's data, and the row would bury the ones that are. The
                // rewound step logs the refusal's gate detail when it, too, is refused.
                if (blocking && RewindToPrerequisite(bot, state, blocking, step.QuestId))
                    return;

                // Item 775: the successor cascade is gone - a prerequisite the route cannot walk
                // back to stops the bot here, at the first quest it cannot take.
                // The one successor that is still a correct skip: its prerequisite was *declined*
                // (TakeQuestFailure::Structural - an exclusive group's other branch, a cooldown),
                // so it is declined with it, the same structural skip.
                if (blocking)
                    if (auto const itr = state.GivenUpQuests.find(blocking);
                        itr != state.GivenUpQuests.end() && itr->second.Reason == PROBLEM_QUEST_DECLINED)
                    {
                        GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "prerequisite_declined").UInt("prereq", blocking).Emit();
                        state.GivenUpQuests.emplace(step.QuestId, itr->second);
                        AdvancePastQuest(bot, state, step.QuestId, "given_up");
                        return;
                    }

                std::string const detail = DescribeTakeQuestGates(bot, quest) + DescribeGivenUpBlocker(state, blocking);
                RecordProblem(bot, state, step.QuestId, PROBLEM_PREREQ_MISSING, detail);
                FailStep(bot, state, step.QuestId, PROBLEM_PREREQ_MISSING,
                    (blocking ? "blocked by quest " + std::to_string(blocking) + ": " : std::string()) + detail);
                return;
            }
            case TakeQuestFailure::Structural:
                // Every named gate passes and the core still refuses: a mutually exclusive group
                // or a daily/weekly cooldown. Not a data defect and not something
                // a bot can influence, so the quest is skipped as a unit - it used to be retried
                // step by step (852 ledger hits in one session) and only ever advanced the cursor
                // one step at a time.
                RecordProblem(bot, state, step.QuestId, PROBLEM_QUEST_DECLINED,
                    DescribeTakeQuestGates(bot, quest));
                GuideEv("quest", "declined", bot, state).UInt("quest", step.QuestId).Str("reason", "gates").Str("detail", DescribeTakeQuestGates(bot, quest)).Emit();
                state.GivenUpQuests.emplace(step.QuestId,
                    State::GiveUpNote{ step.QuestId, PROBLEM_QUEST_DECLINED });
                AdvancePastQuest(bot, state, step.QuestId, "given_up");
                return;
            default:
                RecordProblem(bot, state, step.QuestId, PROBLEM_NOT_TAKEABLE,
                    DescribeTakeQuestGates(bot, quest));
                FailStep(bot, state, step.QuestId, PROBLEM_NOT_TAKEABLE, DescribeTakeQuestGates(bot, quest));
                return;
        }

        // TakeQuestFailure::Variant: a class/race/level variant of the flattened guide group -
        // a correct skip.
        Advance(bot, state);
        return;
    }

    // The quest is takeable, so the only thing left that can refuse it is the log itself:
    // `Player::CanAddQuest` -> `SatisfyQuestLog` is the handler's last gate, and a bot holding 35
    // quests drives the accept packet at a giver it *can* use and is refused every time - the live
    // `accept_refused` rows whose detail reads `CanAddQuest false` (roadmap item 125). The step
    // then stands at the giver for its whole interaction budget (`Bot.Questing.TurnInTimeout`) and
    // the route loses the quest. Hand the log's dead weight back first; if there is none, the log
    // is legitimately full and `FreeQuestLogSlot` has said so with the `quest_log_full` rule.
    if (!bot->SatisfyQuestLog(false) && !FreeQuestLogSlot(bot, state, step.QuestId))
    {
        // FreeQuestLogSlot has said why - in the log *and* in the ledger (`quest_log_full`).
        // Item 775: a full log stops the bot rather than skipping the accept.
        FailStep(bot, state, step.QuestId, PROBLEM_QUEST_LOG_FULL,
            "the quest log is full and none of its quests is the route's to drop");
        return;
    }

    // Three kinds of source can give a quest: a creature, a gameobject (a wanted
    // poster, a corpse, a bounty board) and an item (a treasure map - the core's
    // own `Item::hasQuest` is `GetTemplate()->GetStartQuest() == questId`). They
    // are tried in that order, each as the fallback of the one before it: the
    // guide's own npc id and the `creature_queststarter` relation first, then the
    // `gameobject_queststarter` one, then the item. 840 quests in this world DB
    // have no creature starter at all and 20 accept steps in the Eastern Kingdoms
    // guides have only an item - quest 26353 among them - and one quest no bot can
    // accept blocks everything behind it (the ledger's prereq_missing cascade:
    // quests 37 -> 45 -> 71 -> 59 in Elwynn).
    uint32 npcId = step.NpcId;
    if (!npcId)
        npcId = state.LastInteractNpcId;

    // Which creature the core will hand this quest over at is the
    // `creature_queststarter` relation and nothing else (`Creature::hasQuest`), so
    // a candidate without one *for this quest* can only ever be refused: the
    // guide's own `npc_id` is approximate, and `state.LastInteractNpcId` is
    // whatever the bot last spoke to, which need not belong to this accept at all.
    // Quest 26296's accept step has no `talk` leg of its own, so the last one was
    // Tina Skyden two steps back in Moonbrook while the relation names Captain
    // Alpert: the packet driven at Tina was refused, the step fell through to the
    // item source, and that item's only loot row needs the quest (chicken and egg)
    // - the ledger's `no_starter` row for 26296 (roadmap item 105). The turn-in
    // side has ordered the same three candidates this way since roadmap item 60
    // (`DoTurnIn`: the guide's npc counts only when it really is an ender, then the
    // DB's ender, then the last interaction).
    //
    // A quest can have several starter entries (one board per capital, a phased
    // copy of an NPC), and the lowest can be unspawned: the step uses the nearest
    // found, then one spawned on the bot's map (PickStarterCreature), and "no
    // creature starter" means none of the entries.
    uint32 const starterEntry = PickStarterCreature(bot, sBotGuideMgr->GetQuestStarters(step.QuestId));
    if (starterEntry && npcId && npcId != starterEntry
        && !IsQuestStarterCreature(step.QuestId, npcId))
        npcId = starterEntry;

    if (!npcId)
        npcId = starterEntry;

    std::vector<uint32> const& goEntries = sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId);
    uint32 const goEntry = goEntries.empty() ? 0 : goEntries.front();
    uint32 const itemEntry = sBotGuideMgr->GetQuestStarterItem(step.QuestId);

    // Any npc id is a *guess about this quest* when the quest has no
    // `creature_queststarter` relation at all: the guide's own `npc_id` is
    // approximate (the compiler leaves it empty on an item-sourced accept step and
    // puts the quest's title in `npc_name` - 26353's), and `state.LastInteractNpcId`
    // is simply the last `talk` leg. A quest with no creature relation cannot be
    // handed over by any creature (`Creature::hasQuest`), so when it has a
    // gameobject or item source the guess is dropped here and never walked to or
    // driven: the source the quest really has runs instead. Quest 45's accept row
    // has no npc, its only source is the gameobject 55 it stands on, and the last
    // `talk` leg is Marshal Patterson 345 yd back - found in search range, the
    // guess used to walk the bot back to him, where the accept can only be refused,
    // until the step's budget ran out. A guess with no other source keeps the old
    // behaviour (walk to where it is, then try it).
    bool const npcIsGuess = starterEntry == 0;
    if (npcIsGuess && npcId && (goEntry || itemEntry))
    {
        DiagStep(bot, state, "npc " + std::to_string(npcId) + " is a guess (no creature starts this quest); using its "
            + std::string(goEntry ? "gameobject" : "item") + " source");
        npcId = 0;
    }

    if (npcId)
    {
        Creature* npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            // A giver whose every spawn is in another phase is invisible to the search
            // until the core phases the bot (quest, spell_area, phase_area, aura); the
            // bot never adds a phase itself, so the ledger names it and the step walks on.
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            // The giver the relation names can itself be unspawned - a *credit*
            // placeholder. Quest 27693's `creature_queststarter` is 46339 "Warden's
            // Game Controller", which has no `creature` row anywhere (the objective
            // it credits has none either), while the quest's real and *spawned*
            // source is the Stone Slab the guide's accept step stands on
            // (`gameobject_queststarter` 206335 -> 27693). Walking to the
            // placeholder walks nowhere: the step re-resolved the same point every
            // tick and never tried the gameobject (reproduced in slice objcredit2 on
            // 2026-09-28: "giver 46339 not in range (guide point (-6964, -3445) is
            // 39 yd away)" for the whole budget). A giver with no spawn anywhere is
            // therefore treated like a guess when the quest has another source to
            // try; with none, it keeps the old walk-there behaviour.
            bool const giverHasNoSpawn = GetCreatureSpawnPoints(npcId).empty();

            if ((!npcIsGuess && !giverHasNoSpawn) || (!goEntry && !itemEntry))
            {
                DiagStep(bot, state, "giver " + std::to_string(npcId) + " not in range",
                    DescribeTravelTarget(bot, step));
                MoveToResolved(bot, state, step, npcId);
                return;
            }

            DiagStep(bot, state, "giver " + std::to_string(npcId) + " not in range and has no spawn"
                " anywhere for this quest; using its "
                + std::string(goEntry ? "gameobject" : "item") + " source instead");
        }
        else
        {
            if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
            {
                MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
                return;
            }

            // Drive the ordinary quest-giver handler with a synthetic packet (same
            // trick as the party-invite code) so every core check stays in play.
            WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
            packet.QuestGiverGUID = npc->GetGUID();
            packet.QuestID = int32(step.QuestId);
            bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

            if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
            {
                GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                    .Str("from", "npc").UInt("entry", npc->GetEntry()).Str("giver_guid", npc->GetGUID().ToString()).Emit();
                Advance(bot, state);
                return;
            }

            // The creature has no relation for this quest (the guide named an
            // approximate npc, or only a gameobject or an item gives it): try the next
            // source instead of giving up on the step.
            //
            // With no other source to try, the accept is over: the giver is in range
            // and the core's handler still refused, and it is the handler's `return`s
            // that are silent, so without this row the step only retried until its
            // budget expired and the quest was skipped with nothing written (the
            // `reward_rejected` shape on the turn-in side, roadmap item 122's
            // "silently failing accept"). The detail names the gate that refused it,
            // like `reward_rejected` does for a refused reward.
            if (!goEntry && !itemEntry)
            {
                std::string const refused = ExplainAcceptFailure(bot, npc, quest);
                DiagStep(bot, state, refused);
                RecordProblem(bot, state, step.QuestId, PROBLEM_ACCEPT_REFUSED,
                    refused + "; " + DescribeTravelTarget(bot, step));
                return;
            }

            DiagStep(bot, state, "creature cannot give this quest (" + ExplainAcceptFailure(bot, npc, quest)
                + "); using its " + std::string(goEntry ? "gameobject" : "item") + " source instead");
        }
    }

    if (goEntry)
    {
        uint32 usedEntry = goEntry;
        if (UseGameObjectQuestSource(bot, state, step, goEntries, false, &usedEntry))
            return;

        std::string const detail = DescribeGameObjectQuestSource("gameobject_queststarter", usedEntry);
        DiagStep(bot, state, "gameobject quest source refused: " + detail);

        // The gameobject *is* this quest's starter (its entry came from
        // `gameobject_queststarter`) and the core still refused the interaction:
        // that is the defect to record - unless the quest has an item source left
        // to try, which is the next branch.
        if (!itemEntry)
        {
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
                detail + "; " + DescribeTravelTarget(bot, step));
            FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "gameobject quest source refused: " + detail);
            return;
        }

        DiagStep(bot, state, "gameobject quest source refused; using its item source instead");
    }

    if (itemEntry)
    {
        if (!UseItemQuestSource(bot, state, step, itemEntry))
        {
            std::string const detail = DescribeItemQuestSource(bot, quest, itemEntry);
            DiagStep(bot, state, "item quest source unusable: " + detail);
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
                detail + "; " + DescribeTravelTarget(bot, step));
            FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "item quest source unusable: " + detail);
        }

        return;
    }

    DiagStep(bot, state, "no quest giver id (guide named none, world DB has no source of any kind)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_STARTER,
        DescribeMissingStarter(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_STARTER, "no quest giver id: " + DescribeMissingStarter(step.QuestId));
}

void BotQuestMgr::DoTurnInTypeAccept(Player* bot, State& state, BotGuideStep const& step)
{
    // Same ender order as DoTurnIn: the guide's npc when it really is an ender, the DB's ender,
    // then the last interaction (which must be an ender too), then the gameobject ender.
    uint32 npcId = 0;
    if (IsQuestEnderCreature(step.QuestId, step.NpcId))
        npcId = step.NpcId;
    if (!npcId)
        npcId = sBotGuideMgr->GetQuestEnder(step.QuestId);
    if (!npcId && IsQuestEnderCreature(step.QuestId, state.LastInteractNpcId))
        npcId = state.LastInteractNpcId;

    uint32 const goEntry = sBotGuideMgr->GetQuestEnderGameObject(step.QuestId);

    if (npcId)
    {
        Creature* npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            DiagStep(bot, state, "turn-in-type quest: ender " + std::to_string(npcId) + " not in range",
                DescribeTravelTarget(bot, step));
            MoveToResolved(bot, state, step, npcId);
            return;
        }

        if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
        {
            MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
            return;
        }

        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, npc->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "npc").UInt("entry", npc->GetEntry()).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return;
        }

        if (!goEntry)
        {
            std::string const rejected = DescribeRewardRejection(bot, npc->GetGUID(), step.QuestId, sentChoiceItemId);
            DiagStep(bot, state, "reward refused", rejected);
            RecordProblem(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED,
                rejected + "; " + DescribeTravelTarget(bot, step));
            return;
        }
    }

    if (goEntry)
    {
        if (!UseGameObjectQuestSource(bot, state, step, goEntry, true))
            FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "gameobject quest ender refused: "
                + DescribeGameObjectQuestSource("gameobject_questender", goEntry));
        return;
    }

    DiagStep(bot, state, "turn-in-type quest with no quest ender id (guide named none, world DB has no ender)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_ENDER,
        DescribeMissingEnder(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "no quest ender id: " + DescribeMissingEnder(step.QuestId));
}

void BotQuestMgr::DoTurnIn(Player* bot, State& state, BotGuideStep const& step)
{
    if (!step.QuestId)
    {
        DiagStep(bot, state, "turn-in step without a quest id");
        Advance(bot, state);
        return;
    }

    QuestStatus const status = bot->GetQuestStatus(step.QuestId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        DiagStep(bot, state, std::string("quest is not in the log, nothing to turn in (")
            + QuestStatusName(status) + ")");
        Advance(bot, state);
        return;
    }

    if (status == QUEST_STATUS_INCOMPLETE)
    {
        // Objectives still pending: either the preceding objective step is about
        // to finish them, or the step times out and is rewound.
        DiagStep(bot, state, "objectives still pending",
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, step.QuestId)));
        return;
    }

    // The quest-log "Complete Quest" button submits auto-complete quests with
    // the player as source. These quests have no creature_questender relation:
    // 26810-26813 are a chain of such buttons, and walking to the last NPC
    // spoken to cannot turn them in.
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        quest && quest->HasFlag(QUEST_FLAGS_AUTO_COMPLETE))
    {
        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, bot->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "self").UInt("entry", 0).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
        }
        else
        {
            std::string const rejected = DescribeRewardRejection(bot, bot->GetGUID(), step.QuestId, sentChoiceItemId);
            DiagStep(bot, state, "automatic reward refused", rejected);
            RecordProblem(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED, rejected);
        }
        return;
    }

    // The reward may only be handed to the quest's *own* ender: the core refuses a
    // source whose `creature_questender` relation is missing
    // (`HandleQuestgiverChooseRewardOpcode` -> `Object::hasInvolvedQuest`), so such
    // a source can never succeed. A *stale* `LastInteractNpcId` (whatever the bot
    // last spoke to) used to win over the quest's real ender, so the reward was
    // refused and the quest stayed COMPLETE - the ledger's `reward_rejected` rows
    // (quests 26780, 26728, 35; roadmap item 60). The guide's npc therefore counts
    // only when it really is an ender, the DB's ender comes next, and the last
    // interaction is the final fallback (it too must be an ender).
    uint32 npcId = 0;
    if (IsQuestEnderCreature(step.QuestId, step.NpcId))
        npcId = step.NpcId;
    if (!npcId)
        npcId = sBotGuideMgr->GetQuestEnder(step.QuestId);
    if (!npcId && IsQuestEnderCreature(step.QuestId, state.LastInteractNpcId))
        npcId = state.LastInteractNpcId;

    uint32 const goEntry = sBotGuideMgr->GetQuestEnderGameObject(step.QuestId);

    if (npcId)
    {
        Creature* npc = bot->FindNearestCreature(npcId, BOT_NPC_SEARCH_RANGE);
        if (!npc)
        {
            if (std::string const phased = DescribePhasedAway(bot, "creature", npcId); !phased.empty())
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

            DiagStep(bot, state, "ender " + std::to_string(npcId) + " not in range",
                DescribeTravelTarget(bot, step));
            MoveToResolved(bot, state, step, npcId);
            return;
        }

        if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
        {
            MoveTo(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
            return;
        }

        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, npc->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "npc").UInt("entry", npc->GetEntry()).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return;
        }

        // The core refused the transfer (or the creature has no relation for this
        // quest, which is the same refusal from a different gate): try the
        // gameobject ender before treating the step as stuck.
        if (!goEntry)
        {
            // Nothing else to try, and the core's `return` left no trace anywhere -
            // so the gate that refused it is the ledger's, or the quest sits
            // COMPLETE forever with only a diagnostic line to show for it (quest 35
            // "Further Concerns" on five characters).
            std::string const rejected = DescribeRewardRejection(bot, npc->GetGUID(), step.QuestId, sentChoiceItemId);
            DiagStep(bot, state, "reward refused", rejected);
            RecordProblem(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED,
                rejected + "; " + DescribeTravelTarget(bot, step));
            return;
        }
    }

    if (goEntry)
    {
        // UseGameObjectQuestSource records the `reward_rejected` row itself when the
        // core refuses the reward there (the gameobject *is* an ender, so a
        // `no_ender` row would be false). The step is kept on such a refusal: it
        // retries and then skips it through its own budget, and `Advance` here is
        // what used to leave the quest COMPLETE forever (roadmap item 111).
        if (!UseGameObjectQuestSource(bot, state, step, goEntry, true))
            FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "gameobject quest ender refused: "
                + DescribeGameObjectQuestSource("gameobject_questender", goEntry));

        return;
    }

    DiagStep(bot, state, "no quest ender id (guide named none, world DB has no ender)");
    RecordProblem(bot, state, step.QuestId, PROBLEM_NO_ENDER,
        DescribeMissingEnder(step.QuestId) + "; " + DescribeTravelTarget(bot, step));
    FailStep(bot, state, step.QuestId, PROBLEM_NO_ENDER, "no quest ender id: " + DescribeMissingEnder(step.QuestId));
}

bool BotQuestMgr::SimTurnIn(Player* bot, uint32 questId, std::string& outcome)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
    {
        outcome = "no quest " + std::to_string(questId);
        return false;
    }

    if (bot->GetQuestStatus(questId) == QUEST_STATUS_REWARDED)
    {
        outcome = "quest already rewarded";
        return false;
    }

    if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
    {
        if (!bot->CanAddQuest(quest, false))
        {
            outcome = "bot cannot take the quest (CanAddQuest refused)";
            return false;
        }
        bot->AddQuestAndCheckCompletion(quest, nullptr);
    }
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
        bot->CompleteQuest(questId);

    Creature* npc = nullptr;
    for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        if (Creature* c = bot->FindNearestCreature(e.second, 60.0f))
            if (!npc || bot->GetDistance(c) < bot->GetDistance(npc))
                npc = c;
    GameObject* go = nullptr;
    for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
        if (GameObject* g = bot->FindNearestGameObject(e.second, 60.0f))
            if (!go || bot->GetDistance(g) < bot->GetDistance(go))
                go = g;

    if (!npc && !go)
    {
        outcome = "no quest ender within 60 yd (bot at " + std::to_string(bot->GetPositionX()) + "," + std::to_string(bot->GetPositionY()) + " map " + std::to_string(bot->GetMapId()) + "); enders:";
        for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        {
            outcome += " creature " + std::to_string(e.second);
            if (Creature* far = bot->FindNearestCreature(e.second, 500.0f))
                outcome += " (nearest " + std::to_string(bot->GetDistance(far)) + " yd)";
        }
        for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
            outcome += " gameobject " + std::to_string(e.second);
        return false;
    }

    // Staging: a walking bot leaves the ender's 5 yd before this command arrives, so a ender within 60 yd
    // pulls the bot to it (plain Relocate, the core's interaction check reads the stored position).
    WorldObject* enderObj = npc ? static_cast<WorldObject*>(npc) : static_cast<WorldObject*>(go);
    if (bot->GetDistance(enderObj) > 4.0f)
    {
        Position const near = enderObj->GetNearPosition(2.0f, enderObj->GetAbsoluteAngle(bot));
        bot->Relocate(near.GetPositionX(), near.GetPositionY(), enderObj->GetPositionZ());
    }
    if (bot->IsInFlight())
    {
        // A bot parked mid-taxi (a teleport does not end the flight) cannot interact: land it (staging only).
        bot->FinishTaxiFlight();
    }
    ObjectGuid const source = npc ? npc->GetGUID() : go->GetGUID();
    uint32 sent = 0;
    if (SendQuestReward(bot, source, questId, &sent))
    {
        outcome = "rewarded (choice item " + std::to_string(sent) + ")";
        return true;
    }

    outcome = "reward refused: " + DescribeRewardRejection(bot, source, questId, sent);
    return false;
}

uint32 BotQuestMgr::ResolveStepQuest(State& state, BotGuideStep const& step) const
{
    if (step.QuestId)
        return step.QuestId;

    if (!state.Route)
        return state.CurrentQuest;

    // Zygor puts the quest id on the `collect`/`objective` line, not on the
    // `kill` that feeds it. Prefer a quest-bearing step in the same `Order`
    // group (forward first, then back) over the last objective seen, so a kill
    // is gated by its own quest (e.g. Blackrock Invasion, not the fire quest
    // that ran just before it).
    uint32 const forwardLimit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
    for (uint32 i = state.Step + 1; i < forwardLimit; ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    return state.CurrentQuest;
}

uint16 BotQuestMgr::GetStepTargetLevel(Player* bot, State& state, BotGuideStep const& step, uint32& entry) const
{
    entry = 0;

    std::vector<uint32> candidates;
    if (step.NpcId)
        candidates.push_back(step.NpcId);
    else
    {
        // A step that names no creature of its own (`collect` with only an item
        // id, Zygor's counted-kill form) hunts the quest's own kill objectives,
        // exactly as `DoKill` does - and, for an ITEM objective, its drop sources,
        // exactly as `DoCollect` does. Without the latter the candidate set was
        // *empty* for every item objective (a `collect` step carries no creature),
        // so the guard saw no target and the hunt walked the bot into a mob the
        // core resolves far above it: live, quest 26599's `collect Smotts' Chest`
        // engaged Gorlash (entry 1492) at "level 30 (for this bot 17), bot level
        // 17" and burned the whole 240 s budget into `objective_no_credit`.
        // A gameobject drop source is looted rather than fought, so it stays out.
        uint32 const questId = ResolveStepQuest(state, step);
        if (!questId)
            return 0;

        candidates = GetQuestKillTargets(bot, questId);

        uint32 dropItemId = 0;
        if (FindIncompleteItemObjective(bot, questId, dropItemId))
        {
            std::vector<uint32> sources = GetItemSourceCreatures(dropItemId);
            // Most-spawned first, like GetQuestKillTargets, so the bounded prefix below
            // keeps the dropper the hunt would actually pick.
            std::stable_sort(sources.begin(), sources.end(), [](uint32 left, uint32 right)
            {
                return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
            });

            for (uint32 source : sources)
                if (std::find(candidates.begin(), candidates.end(), source) == candidates.end())
                    candidates.push_back(source);
        }
    }

    // Item 519: a creature friendly to the bot is never fought - a "talk to" objective counts as a
    // monster objective (84424's Emberthal 229075, level 80), so it must not trip the level guard.
    if (FactionTemplateEntry const* botFaction = bot->GetFactionTemplateEntry())
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [botFaction](uint32 candidate)
        {
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(candidate);
            FactionTemplateEntry const* faction = info ? sFactionTemplateStore.LookupEntry(info->faction) : nullptr;
            return faction && botFaction->IsFriendlyTo(faction);
        }), candidates.end());

    if (candidates.empty())
        return 0;

    // The entries a hunt would consider are ordered most-spawned first; the guard
    // only needs the worst of them, and a bounded prefix keeps the search cheap
    // on the step's own action tick.
    constexpr std::size_t MAX_TARGET_ENTRIES = 8;
    if (candidates.size() > MAX_TARGET_ENTRIES)
        candidates.resize(MAX_TARGET_ENTRIES);

    uint16 worst = 0;
    for (uint32 candidate : candidates)
    {
        // A spawn the bot can see answers exactly what the core will use for it -
        // `GetLevelForTarget` is the number damage, aggro and XP read. With no
        // spawn in sight the same number is computed from the data.
        uint16 level = 0;
        if (Creature* spawn = bot->FindNearestCreature(candidate, BOT_CREATURE_SEARCH_RANGE, true))
        {
            // A MONSTER objective on a friendly NPC (58902's "Speak with Highlord
            // Darion Mograine", roadmap item 506) is credited by talking to it,
            // never by a fight, so its level cannot refuse the step.
            if (!bot->IsValidAttackTarget(spawn))
                continue;
            level = uint16(spawn->GetLevelForTarget(bot));
        }
        else
            level = sBotGuideMgr->ResolveTargetLevelFor(bot, candidate);

        if (level > worst)
        {
            worst = level;
            entry = candidate;
        }
    }

    return worst;
}

bool BotQuestMgr::RefuseTargetAboveBot(Player* bot, State& state, BotGuideStep const& step)
{
    // Tunable at runtime like every other step budget (`.reload config`); a
    // negative value turns the guard off, and the existing death counter
    // (`step_kills_bot`) stays the last resort exactly as it was.
    int32 const delta = sConfigMgr->GetIntDefault("Bot.Questing.MaxTargetLevelDelta", MAX_TARGET_LEVEL_DELTA);
    if (delta < 0)
        return false;

    uint32 entry = 0;
    uint16 const targetLevel = GetStepTargetLevel(bot, state, step, entry);
    if (!targetLevel)
        return false;       // no resolvable target: the step is executed as before

    uint16 const botLevel = bot->GetLevel();
    if (int32(targetLevel) <= int32(botLevel) + delta)
    {
        // Item 775: a grind this step ran got the bot there - close its ledger row, resume.
        Grind(bot, state, step, ResolveStepQuest(state, step), true,
            "target level " + std::to_string(targetLevel) + " within " + std::to_string(delta));
        return false;       // the core scales it to this bot: fight it as today
    }

    uint32 const questId = ResolveStepQuest(state, step);
    CreatureTemplate const* const targetInfo = entry ? sObjectMgr->GetCreatureTemplate(entry) : nullptr;
    std::string const targetName = (targetInfo && !targetInfo->Name.empty()) ? targetInfo->Name : "?";
    std::string const detail = "target '" + targetName
        + "' (entry " + std::to_string(entry) + ") is level " + std::to_string(targetLevel)
        + " for this bot at level " + std::to_string(botLevel)
        + " (Bot.Questing.MaxTargetLevelDelta = " + std::to_string(delta) + ")";

    // Item 775: grind band mobs near the step until the target is within the delta; the same
    // step then resumes. The ledger keeps the refusal's own row too.
    if (state.GrindStep != state.Step && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
        RecordProblem(bot, state, questId, PROBLEM_STEP_TARGET_TOO_HIGH, detail);
    Grind(bot, state, step, questId, false, "target level " + std::to_string(targetLevel) + " within "
        + std::to_string(delta) + " (" + detail + ")");
    return true;
}

void BotQuestMgr::LootKilledTarget(Player* bot, State& state)
{
    if (state.AttackTarget.IsEmpty())
        return;

    Creature* killed = ObjectAccessor::GetCreature(*bot, state.AttackTarget);
    if (killed && killed->IsAlive())
        return;

    // This is what completes item-collection objectives; the loot manager also
    // vendors junk when the bags are full (Bot.AutoSell.*).
    if (killed && sBotLootMgr->LootCreature(bot, killed))
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "creature")
            .UInt("entry", killed->GetEntry()).UInt("guid", killed->GetGUID().GetCounter()).Str("name", killed->GetName())
            .UInt("quest", 0).UInt("item", 0).Emit();

    // Roadmap item 117: a dropper this step's item hunt killed and looted came
    // from a spawn that is now empty - remember it, so the hunt's own spawn walk
    // (`DoHint`) advances to the entry's next spawn instead of walking the bot
    // back here and waiting out this one's respawn. A kill the *visibility search*
    // found (not the walk) is marked here; the walk marks its own destination once
    // the bot is standing on it with no dropper in sight. The step and the item
    // are the hunt's own (`HuntSpawn*`), so a `kill` step can never match them.
    if (killed)
        NoteLootedCorpse(bot, state, killed);

    state.AttackTarget.Clear();
}

void BotQuestMgr::NoteLootedCorpse(Player* bot, State& state, Creature* killed)
{
    if (killed && state.HuntSpawnItemId && state.HuntSpawnStep == state.Step
        && IsItemSourceCreature(state.HuntSpawnItemId, killed->GetEntry()))
        RememberEmptiedHuntSpawn(bot, state, killed->GetEntry(),
            killed->GetPositionX(), killed->GetPositionY(), killed->GetPositionZ());
}

bool BotQuestMgr::LootQuestGameObject(Player* bot, State& state, GameObject* go, uint32 questId, uint32 itemId)
{
    if (!bot || !go)
        return false;

    float const distance = bot->GetDistance(go);
    if (distance > BOT_GAMEOBJECT_RANGE)
    {
        DiagStep(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to loot item " + std::to_string(itemId)
            + " of quest " + std::to_string(questId), std::to_string(uint32(distance)) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // In range: click it. The loot manager drives the core's own path
    // (GameObject::Use -> the loot view -> StoreLootItem), so the item objective
    // is credited exactly as it would be for a client that opened the chest.
    if (sBotLootMgr->LootGameObject(bot, go))
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "gameobject")
            .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("name", go->GetName())
            .UInt("quest", questId).UInt("item", itemId).Emit();
        return true;
    }

    // Nothing lootable here: the gameobject was already emptied, has no loot for
    // this bot, or its loot table does not hand the item out. Drop it so the next
    // tick searches for another spawn, and let the caller carry on with the step
    // (the objective stays as it was).
    BotEvent("Items", "loot", "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("entry", go->GetEntry())
        .UInt("item", itemId).Emit();
    state.GameObjectTarget.Clear();
    return false;
}

bool BotQuestMgr::UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
    uint32 goEntry, bool turnIn)
{
    std::vector<uint32> const entries{ goEntry };
    return UseGameObjectQuestSource(bot, state, step, entries, turnIn, nullptr);
}

bool BotQuestMgr::UseGameObjectQuestSource(Player* bot, State& state, BotGuideStep const& step,
    std::vector<uint32> const& goEntries, bool turnIn, uint32* usedEntry)
{
    if (goEntries.empty())
        return false;

    auto const isSource = [&goEntries](uint32 entry) { return std::ranges::find(goEntries, entry) != goEntries.end(); };

    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && !isSource(go->GetEntry()))
            go = nullptr;
    }

    // Every entry of the source, nearest first: a quest posted on one board per
    // capital has one entry per board, and the lowest can be unspawned (quest
    // 28558's 206111 - its Trade District board is 206294).
    if (!go)
        for (uint32 entry : goEntries)
            if (GameObject* found = bot->FindNearestGameObject(entry, BOT_GAMEOBJECT_SEARCH_RANGE, true))
                if (!go || bot->GetDistance(found) < bot->GetDistance(go))
                    go = found;

    if (!go)
    {
        // The entry the step reports and phases toward: the first one spawned on
        // the bot's map, else the lowest.
        uint32 goEntry = goEntries.front();
        for (uint32 entry : goEntries)
            if (HasGameObjectSpawnOnMap(entry, bot->GetMapId()))
            {
                goEntry = entry;
                break;
            }
        if (usedEntry)
            *usedEntry = goEntry;

        // Every spawn of it is in a phase the bot does not hold: the ledger names it
        // (a phase the bot holds is not a defect), and the walk below closes the distance.
        if (std::string const phased = DescribePhasedAway(bot, "gameobject", goEntry); !phased.empty())
            RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phased);

        std::string entryList;
        for (uint32 entry : goEntries)
            entryList += (entryList.empty() ? "" : ", ") + std::to_string(entry);

        DiagStep(bot, state, "no gameobject " + std::to_string(goEntry) + " within "
            + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd to "
            + (turnIn ? "turn in" : "accept") + " quest " + std::to_string(step.QuestId)
            + " (gameobject quest source; entries " + entryList + "), walking to the guide point");
        MoveToResolved(bot, state, step);
        return true;
    }

    uint32 const goEntry = go->GetEntry();
    if (usedEntry)
        *usedEntry = goEntry;
    state.GameObjectTarget = go->GetGUID();

    if (bot->GetDistance(go) > BOT_GAMEOBJECT_RANGE)
    {
        DiagStep(bot, state, std::string("walking to gameobject '") + go->GetName() + "' (entry "
            + std::to_string(goEntry) + ") to " + (turnIn ? "turn in" : "accept") + " quest "
            + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The controller measures a distance; the core does not. For a creature both
    // rules are distance ones (`GetNPCIfCanInteractWith` ->
    // `IsWithinDistInMap(INTERACTION_DISTANCE)`), but for a gameobject the core
    // asks whether the bot's position is *inside* the display box expanded by the
    // interaction distance (`Player::CanInteractWithQuestGiver` ->
    // `GameObject::IsAtInteractDistance`) - and `GameObject::GetSpellForLock`
    // replaces that distance with the range of a spell *this bot* knows when the
    // gameobject's lock matches it. A bot that is in range by the rule above can
    // therefore still be outside the volume the core tests: the walk stops
    // BOT_ARRIVE_RANGE (3 yd) short of the gameobject by construction, which is
    // outside a shrunken box. Live (quest 26753, roadmap item 111): the
    // Lightforged Arch refused the turn-in at the controller's 3 yd, the step then
    // advanced past it, and the quest stayed COMPLETE with its successor recording
    // `prereq_missing` behind it. Ask the core, and keep closing in while there is
    // ground left to cover - the gameobject's own position is inside its box, and
    // only a map/phase/type mismatch is a refusal no walk can fix.
    if (!bot->CanInteractWithQuestGiver(go))
    {
        bool const walkable = go->IsQuestGiverObject()
            && go->IsInMap(bot) && bot->InSamePhase(go) && bot->IsInWorld() && !bot->IsInFlight();
        float const exact = bot->GetExactDist(go);

        // Close in once per step, and again only while the bot really got closer:
        // a volume the navmesh cannot deliver it into is then attempted (and named
        // in the ledger, or retried by the step's own budget) instead of being
        // walked at until the budget runs out.
        bool const progresses = state.SourceCloseInStep != state.Step
            || exact < state.SourceCloseInDistance - 0.1f;

        if (walkable && !go->IsAtInteractDistance(bot) && exact > CONTACT_DISTANCE && progresses)
        {
            state.SourceCloseInStep = state.Step;
            state.SourceCloseInDistance = exact;
            DiagStep(bot, state, "the core's interact volume refuses this gameobject from here, closing in",
                DescribeQuestGiverInteraction(bot, go));
            MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), CONTACT_DISTANCE);
            return true;
        }
    }

    // In range. A gameobject gives or ends a quest through a right-click, so run
    // the core's own Use first - what a client's click runs, what a scripted
    // goober expects, and what prepares the gossip menu that would list the quest
    // - and then drive the same handler a client's packet drives, with the
    // gameobject's guid (the core resolves it through TYPEMASK_GAMEOBJECT and
    // reads GameObject::hasQuest / hasInvolvedQuest, i.e. the
    // gameobject_quest{starter,ender} relations).
    go->Use(bot);
    BotReportGameObjectUse(bot, go);

    if (turnIn)
    {
        uint32 sentChoiceItemId = 0;
        if (SendQuestReward(bot, go->GetGUID(), step.QuestId, &sentChoiceItemId, SpanOf(state)))
        {
            GuideEv("quest", "turned_in", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("to", "gameobject").UInt("entry", goEntry).UInt("xp", bot->GetLastQuestXPGranted()).UInt("reward_item", sentChoiceItemId).Emit();
            state.CurrentQuest = 0;
            state.RetryQuestId = 0;
            state.RetryCount = 0;
            Advance(bot, state);
            return true;
        }

        // The gameobject *is* the quest's ender (its entry came from
        // `gameobject_questender`) and the core still refused the transfer: record
        // the gate it stopped at. A `no_ender` row here claimed the quest has no
        // ender at all, which this source disproves.
        //
        // The step is *kept*, not skipped: `Advance` here is what left quest 26753
        // COMPLETE forever behind a row nobody could triage (roadmap item 111).
        // The turn-in step's own retry budget does the rest - `AbandonSpentStep`
        // retries a COMPLETE turn-in `MAX_QUEST_RETRIES` times and then skips it -
        // which is exactly how the creature arm has always behaved (`DoTurnIn`
        // returns without advancing). A refusal the walk can close was already
        // retried from closer above, so by the time the row is written the bot has
        // been at the gameobject itself and the core still said no.
        std::string const rejected = DescribeRewardRejection(bot, go->GetGUID(), step.QuestId, sentChoiceItemId);
        DiagStep(bot, state, "reward refused", rejected);
        RecordProblem(bot, state, step.QuestId, PROBLEM_REWARD_REJECTED,
            rejected + "; " + DescribeTravelTarget(bot, step));
        return true;
    }

    WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
    packet.QuestGiverGUID = go->GetGUID();
    packet.QuestID = int32(step.QuestId);
    bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
            .Str("from", "gameobject").UInt("entry", goEntry).Str("giver_guid", go->GetGUID().ToString()).Emit();
        Advance(bot, state);
        return true;
    }

    return false;
}

bool BotQuestMgr::UseItemQuestSource(Player* bot, State& state, BotGuideStep const& step, uint32 itemId)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || !itemId)
        return false;

    // Bags first: an item that starts this quest is the source a client
    // right-clicks, and the accept handler resolves its guid through
    // TYPEMASK_ITEM -> `Player::GetItemByGuid` (`CanInteractWithQuestGiver` for
    // an item is only `IsAlive()`). A bot has no client, so the packet a client's
    // click sends is driven here, exactly as the creature and gameobject sources
    // do.
    if (Item* item = bot->GetItemByEntry(itemId, ItemSearchLocation::Inventory))
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet((WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)));
        packet.QuestGiverGUID = item->GetGUID();
        packet.QuestID = int32(step.QuestId);
        bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);

        if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
        {
            GuideEv("quest", "accepted", bot, state).UInt("quest", step.QuestId).Int("quest_level", QuestLevelOf(bot, step.QuestId))
                .Str("from", "item").UInt("entry", itemId).Str("giver_guid", item->GetGUID().ToString()).Emit();
            Advance(bot, state);
            return true;
        }

        return false;      // carried, but the core refused: the caller names the gate
    }

    // Not carried: the item is a hunt, not a defect - the same drop-source
    // machinery a `collect` step uses, restricted to the rows the core can roll
    // for a player who is *not* on the quest, which is exactly what an accept step
    // is (`LootItem::AllowedForPlayer`). A bot kills the dropper; the loot manager
    // picks the item up, and the next tick of this step finds it in the bags.
    std::vector<uint32> const& sources = GetItemSourceCreatures(itemId, /*withoutQuest*/ true);
    if (!sources.empty())
    {
        // Item 810: the droppers are the target layer's objectives; the step only walks.
        if (HandObjectivesToLayer(bot, state, sources, step.QuestId, itemId))
            return true;

        if (Creature* const source = FindNearestOfEntries(bot, sources, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ true))
        {
            ApproachUnfoughtObjective(bot, state, source);
            return true;
        }

        // Nothing to kill within the search radius: hunt from the guide's own
        // point, which is where the compiler says the source is (the `kill` and
        // `collect` legs of the same guide step carry that coordinate too).
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                DiagStep(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
                    + std::to_string(step.QuestId) + ", walking to the guide point", DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }

        // A dropper whose every spawn is in a phase the bot does not hold cannot be
        // seen by the search: the ledger names it.
        if (std::string const phasedDetail = DescribePhasedAwayItemSource(bot, itemId, /*withoutQuest*/ true); !phasedDetail.empty())
            RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);

        DiagStep(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
            + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
            + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
        return true;       // the hunt goes on from wherever the bot stands
    }

    // No creature drops it: a gameobject's loot table can hand it out (a chest a
    // client opens). `LootQuestGameObject` walks to it and empties it with the
    // loot manager, so the item lands in the bags and the next tick accepts.
    if (!GetItemSourceGameObjects(itemId, /*withoutQuest*/ true).empty())
    {
        GameObject* source = nullptr;
        if (!state.GameObjectTarget.IsEmpty())
        {
            source = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
            if (source && !IsItemSourceGameObject(itemId, source->GetEntry(), /*withoutQuest*/ true))
                source = nullptr;
            if (source)
                if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                    source = nullptr;      // already emptied it
        }

        if (!source)
            source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE, /*withoutQuest*/ true);

        if (source)
        {
            state.GameObjectTarget = source->GetGUID();
            if (LootQuestGameObject(bot, state, source, step.QuestId, itemId))
                return true;
            // The container yielded nothing: carry on with the target cleared, so
            // the next tick looks for another spawn of the entry.
        }

        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                DiagStep(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
                    + std::to_string(step.QuestId) + ", walking to the guide point", DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }

        for (uint32 entry : GetItemSourceGameObjects(itemId, /*withoutQuest*/ true))
            if (std::string const phasedDetail = DescribePhasedAway(bot, "gameobject", entry); !phasedDetail.empty())
            {
                RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);
                break;
            }

        DiagStep(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
            + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd to start quest "
            + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
        return true;
    }

    return false;          // an item source no loot table in this world can hand out
}

bool BotQuestMgr::CreditGameObjectObjective(Player* bot, State& state, uint32 questId, uint32 goEntryHint, int32 gossipOptionId)
{
    if (!bot || !questId)
        return false;

    // The object to use: the one a `click` step names (the guide's own choice), or
    // the incomplete GAMEOBJECT objective's own `ObjectID`. A hint whose quest has
    // no GAMEOBJECT objective left is not this path's business - its objective is
    // the spawn-less MONSTER kind the object's *use* delivers - so it returns before
    // using anything (`CreditGameObjectDeliveredObjective` takes it from there).
    uint32 goEntry = goEntryHint;
    uint32 objectiveEntry = 0;
    bool const hasObjective = FindIncompleteGameObjectObjective(bot, questId, objectiveEntry);
    if (!goEntry)
    {
        if (!hasObjective)
            return false;
        goEntry = objectiveEntry;
    }
    else if (!hasObjective)
        return false;

    // The core already refused to credit this objective for this step: repeating
    // the interaction would not change that (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && go->GetEntry() != goEntry)
            go = nullptr;
    }

    if (!go)
        go = bot->FindNearestGameObject(goEntry, BOT_GAMEOBJECT_SEARCH_RANGE, true);

    if (!go)
    {
        // Every spawn of the objective's gameobject is in a phase the bot does not
        // hold: the ledger names it. Nothing to walk to from here: the guide's own
        // point is where Zygor says the objective is, so the step's hint handling takes over.
        if (std::string const phased = DescribePhasedAway(bot, "gameobject", goEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        DiagStep(bot, state, "no gameobject " + std::to_string(goEntry) + " within "
            + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    state.GameObjectTarget = go->GetGUID();

    if (bot->GetDistance(go) > BOT_GAMEOBJECT_RANGE)
    {
        DiagStep(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(goEntry) + ") for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // In range. The faithful path first: a goober credits its own GAMEOBJECT
    // objective inside GameObject::Use (that is what a client's click triggers),
    // and a scripted gameobject gets to credit the objective itself. Only when
    // the objective is still pending afterwards is it credited directly, with the
    // same core helper - the precedent of the AREATRIGGER handler (patch 0031).
    // "Scripted" is `GameObjectIsScripted` (a `SmartGameObjectAI` *or* a
    // `ScriptId`), not `ScriptId` alone: a gameobject credited by a
    // `smart_scripts` row (the Kurzen Cage, roadmap item 99) has no ScriptId and
    // would otherwise be used without its script ever running.
    bool const faithful = GameObjectIsScripted(go)
        || go->GetGoType() == GAMEOBJECT_TYPE_GOOBER
        || go->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER;

    int32 const before = GetQuestObjectiveTotal(bot, questId);

    if (faithful)
    {
        InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "used").Str("kind", "gameobject").UInt("gameobject", goEntry)
            .Str("name", go->GetName()).Emit();
        go->Use(bot);
        BotReportGameObjectUse(bot, go);
        SelectGameObjectGossipOption(bot, go, gossipOptionId, questId);
    }

    // Re-read the progress: Use() may have credited the objective (the goober
    // path) or run a script that did.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        // The direct credit is scoped to the object that was clicked: a `click`
        // step whose quest has no incomplete GAMEOBJECT objective naming *this*
        // object has nothing here to credit directly, and the caller's own path
        // (`CreditGameObjectDeliveredObjective`, reached from DoClick) does it.
        bool const creditsThisEntry = !goEntryHint || objectiveEntry == goEntryHint;
        if (creditsThisEntry)
        {
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "credited").Str("kind", "gameobject_objective")
                .UInt("gameobject", goEntry).Bool("use_did_not_credit", faithful).Emit();
            bot->KillCreditGO(goEntry, go->GetGUID());
        }
        else
        {
            DiagStep(bot, state, "gameobject " + std::to_string(goEntry) + " is not the entry of quest "
                + std::to_string(questId) + "'s unfinished GAMEOBJECT objective (" + std::to_string(objectiveEntry)
                + "); nothing credited by this click");
            return false;
        }

        // Still nothing: the core refuses the credit (the objective is sequenced
        // behind an incomplete one, or not completable yet). The bot has done
        // everything this step can do, so stop re-using the gameobject every tick
        // and let the step finish - the turn-in of a quest still blocked by the
        // objective rewinds to it as usual.
        if (GetQuestObjectiveTotal(bot, questId) == before)
        {
            state.ObjectiveCreditStalled = true;
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "gave_up").Str("kind", "gameobject_objective")
                .Str("reason", "objective_not_credited").UInt("gameobject", goEntry).Emit();
            DiagStep(bot, state, "gameobject " + std::to_string(goEntry) + " credited nothing for quest "
                + std::to_string(questId) + " (objective sequenced or not completable)");
            return false;
        }
    }

    return true;
}

bool BotQuestMgr::CreditTalkToObjective(Player* bot, State& state, uint32 questId)
{
    if (!bot || !questId)
        return false;

    uint32 npcEntry = 0;
    if (!FindIncompleteTalkToObjective(bot, questId, npcEntry))
        return false;

    // Already tried and refused for this step (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Creature* npc = bot->FindNearestCreature(npcEntry, BOT_NPC_SEARCH_RANGE, true);
    if (!npc)
    {
        // A creature whose spawns are all in a phase the bot does not hold cannot be
        // reached by the search: the ledger names it.
        if (std::string const phased = DescribePhasedAway(bot, "creature", npcEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        // The guide's own point is where Zygor says to go for the objective, so
        // the step's hint handling (or the route's next step) takes over.
        DiagStep(bot, state, "no creature " + std::to_string(npcEntry) + " within "
            + std::to_string(uint32(BOT_NPC_SEARCH_RANGE)) + " yd to talk to for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npcEntry) + ") to talk for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(npc))) + " yd away");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    state.LastInteractNpcId = npcEntry;

    // The core's own credit call for a TALKTO objective, which is what a client's
    // interaction ends up doing (a quest script's TALK event calls exactly this).
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    bot->TalkedToCreature(npcEntry, npc->GetGUID());
    {
        int32 const after = GetQuestObjectiveTotal(bot, questId);
        InteractEv("talk", bot, state, npcEntry, npc->GetGUID(), questId, after == before ? "credits_nothing" : "credited")
            .Str("kind", "talked_to").Int("total_from", before).Int("total_to", after).Emit();
    }

    // The core credited nothing (the objective is sequenced behind an incomplete
    // one, or not completable yet): do not repeat the talk every tick.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        state.ObjectiveCreditStalled = true;
        GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", "talk_objective_credited_nothing")
            .Str("then", "kept").UInt("entry", npcEntry).Emit();
        DiagStep(bot, state, "talking to " + std::to_string(npcEntry) + " credited nothing for quest "
            + std::to_string(questId) + " (objective sequenced or not completable)");
        return false;
    }

    return true;
}

bool BotQuestMgr::CreditGossipObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || !step.HasCoordinate() || state.ObjectiveCreditStalled)
        return false;

    if (state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // Only for an objective the world cannot deliver by killing: a MONSTER row
    // whose creature entry has no spawn anywhere is a credit placeholder (see
    // GetSpawnlessMonsterObjectives).
    if (GetSpawnlessMonsterObjectives(bot, step.QuestId).empty())
        return false;

    // The paid interaction belongs to the step's own guide point, so wait for the
    // step's own walk to get there first: that is what keeps the search below from
    // matching a priced gossip option in some town on the other side of the map.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        return false;

    Creature* npc = FindPaidGossipNpc(bot);
    if (!npc)
    {
        DiagStep(bot, state, "no gossip NPC with a priced option within "
            + std::to_string(uint32(BOT_PAID_GOSSIP_RANGE)) + " yd of the objective point for quest "
            + std::to_string(step.QuestId));
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to '" + npc->GetName() + "' (entry "
            + std::to_string(npc->GetEntry()) + ") to pay for quest " + std::to_string(step.QuestId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    // One paid attempt per interval; a bribe that buys nothing is retried.
    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip window the way a client does (CMSG_TALK_TO_GOSSIP is this
    // client's gossip-open opcode - Opcodes.cpp:1113 - and the handler reads the
    // Legacy `NPC::Hello` form), and read the menu the bot was actually offered:
    // the option to select is the one that costs money.
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    GossipMenuItem const* paid = nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.BoxMoney > 0 && (!paid || item.BoxMoney < paid->BoxMoney))
            paid = &item;

    if (!paid)
    {
        state.ObjectiveCreditStalled = true;
        DiagStep(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no priced gossip option for quest " + std::to_string(step.QuestId));
        return false;
    }

    // Copy what the select needs: the handler may re-prepare (and so clear) the
    // menu, which would leave the pointer above dangling.
    int32 const optionId = paid->GossipOptionID;
    uint64 const cost = paid->BoxMoney;
    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();

    // The core refuses an unaffordable option itself (Player::OnGossipSelect ->
    // HasEnoughMoney), so do not walk the bot into that every tick: give the step
    // up instead.
    if (bot->GetMoney() < cost)
    {
        state.ObjectiveCreditStalled = true;
        DiagStep(bot, state, "cannot afford the " + std::to_string(cost) + " copper gossip option of '"
            + npc->GetName() + "' for quest " + std::to_string(step.QuestId));
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The faithful path: the same select a client sends, through the same handler,
    // so the NPC's own script credits whatever the data grants the option - and the
    // core takes the money itself (Player::OnGossipSelect).
    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        // Expected: the clue is a chance per attempt, so this is a bribe that
        // bought nothing (or the objective is sequenced) - the next attempt is due
        // after the retry interval, and the attempt budget is what ends the step.
        DiagStep(bot, state, "paid '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ", " + std::to_string(cost) + " copper) and quest " + std::to_string(step.QuestId)
            + " credited nothing (attempt " + std::to_string(state.PaidGossipAttempts) + "/"
            + std::to_string(BOT_PAID_GOSSIP_MAX_ATTEMPTS) + ")");
        return true;
    }

    InteractEv("use", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, "paid").Str("kind", "pay").Str("name", npc->GetName())
        .UInt("copper", cost).UInt("total_from", before).UInt("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Emit();
    return true;
}

bool BotQuestMgr::CreditGameObjectDeliveredObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled)
        return false;

    // Only for a MONSTER objective no creature can be killed for: the world spawns
    // none of the objective's entry, so the interaction is the only thing that can
    // deliver it (see GetSpawnlessMonsterObjectives). A spawned objective creature
    // is the kill path's business, not this one's.
    std::vector<uint32> const spawnless = GetSpawnlessMonsterObjectives(bot, step.QuestId);
    if (spawnless.empty())
        return false;

    GameObject* go = nullptr;
    bool spellCredit = false;      // item 912: the object's own spell names the objective's credit
    if (step.GameObjectId)
    {
        // A compiled `click` step names the object (roadmap item 103): no proximity
        // guess and no "must be scripted" filter - the object is the guide's own,
        // and the fallback below credits by *entry* when its use does nothing, which
        // is what a `SMART_ACTION_CALL_KILLEDMONSTER` row does for the 14 scripted
        // ones of the class. DoClick has already walked the bot to it, so all this
        // path needs is the instance it found.
        if (!state.GameObjectTarget.IsEmpty())
            go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (!go || go->GetEntry() != step.GameObjectId)
            return false;
    }
    else
    {
        // The object belongs to the step's own guide point - that is the whole match
        // (Zygor's `click Kurzen Cage` line carries the step's own coordinate) - so wait
        // for the step's own walk to get there first. That is what keeps the search
        // below from matching a scripted gameobject on the other side of the map.
        if (!step.HasCoordinate())
            return false;

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;

        // Item 912: an objective credited by a spawned object's own spell is that object's: the bot walks to and uses
        // it, not the guide's point (67700's point is the pier end over the water, 30 yd from the docks portal, and
        // the walk from there was refused), so the 3 yd point gate does not apply. The search only runs once the bot
        // is near enough for its grid search to reach an object within BOT_OBJECTIVE_OBJECT_RANGE of the point:
        // farther out none can match, and the grid scan is not paid on every tick of the walk.
        if (bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE + BOT_OBJECTIVE_OBJECT_RANGE)
            go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE);
        spellCredit = go != nullptr;
        if (!go && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            return false;

        if (!go)
            go = FindObjectiveGameObject(bot, x, y, z, BOT_OBJECTIVE_OBJECT_RANGE);
        if (!go)
        {
            DiagStep(bot, state, "no scripted gameobject within "
                + std::to_string(uint32(BOT_OBJECTIVE_OBJECT_RANGE)) + " yd of the objective point for quest "
                + std::to_string(step.QuestId) + " (its MONSTER objective has no spawn, so the interaction the guide"
                  " names is missing from this data)");
            return false;
        }
    }

    // In range by the core's own rule for a click: WorldSession::HandleGameObjectUseOpcode
    // only calls Use() when Player::GetGameObjectIfCanInteractWith accepted, which is
    // GameObject::IsWithinDistInMap - the object's display box expanded by its type's
    // interaction distance (5 yd for a door). The box, not a fixed radius from the object's
    // origin, is what lets a large object like the cage be used from the room its origin sits
    // inside; a fixed sphere had the bot oscillate 5-7 yd short of it and never click.
    if (!go->IsWithinDistInMap(bot))
    {
        DiagStep(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") for quest " + std::to_string(step.QuestId)
            + (spellCredit ? " (its spell credits the objective)" : ""),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // Item 912: the object's spell is still being cast, or its teleport is under way: the credit comes with it.
    if (spellCredit && (bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING)))
        return true;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The faithful path: the same `GameObject::Use` a client's click drives
    // (WorldSession::HandleGameObjectUseOpcode -> obj->Use(player)), so the object's
    // own script credits whatever the data grants it. For this shape that is a
    // SmartGameObjectAI's SMART_ACTION_CALL_KILLEDMONSTER, which credits by *entry*
    // and therefore needs no spawn.
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "used").Str("kind", "spawnless_monster")
        .UInt("gameobject", go->GetEntry()).Str("name", go->GetName()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    // Item 761: the use opened the object's gossip; the option the guide names is the interaction (Zygor's
    // `click Deactivated Waygate` + `Select _"<Gently tap the center of the waypoint.>"_ |gossip 122852`).
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, step.QuestId);

    // The use's own credit may land later than this tick: the object's spell, the scene it plays or a script's
    // delayed credit. A client's player waits for it; so does the step, once per step, before the by-entry
    // fallback below (DoClick holds while ClickCastStep is this step).
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && (step.GameObjectId || spellCredit) && state.ClickUseWaitStep != state.Step)
    {
        state.ClickUseWaitStep = state.Step;
        state.ClickCastStep = state.Step;
        state.ClickCastMs = getMSTime();
        state.ClickCastBefore = before;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "holding").Str("kind", "click_credit_wait")
            .UInt("gameobject", go->GetEntry()).UInt("wait_ms", BOT_CLICK_CREDIT_WAIT_MS).Emit();
        return true;
    }

    // Nothing moved: the object's data credits nothing for this quest (there is no
    // script, or a script that does not grant it). A `click` step's object is the one
    // the guide names, so the interaction itself is the credit: `Player::KilledMonsterCredit`
    // is the tail of `SMART_ACTION_CALL_KILLEDMONSTER` (item 99's rows end there) and
    // credits by *entry*, which is exactly what a spawn-less objective needs. The
    // object's own guid goes with it - it is the credited source, and an empty guid is
    // refused for a MONSTER objective of a `QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY` quest.
    // 523 of the class's 537 objects have no script at all, so this is the path that
    // delivers them.
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && step.GameObjectId)
    {
        for (uint32 const entry : GetSpawnlessMonsterObjectives(bot, step.QuestId))
        {
            InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
                .UInt("gameobject", go->GetEntry()).UInt("objective_entry", entry).Emit();
            bot->KilledMonsterCredit(entry, go->GetGUID());
        }
    }

    // Still nothing: the objective is sequenced behind an incomplete one, the script
    // grants it under a condition the bot does not meet, or the credit is refused.
    // Do not use the object every tick - the step finishes, and a turn-in still
    // blocked by the objective rewinds and gives up as usual.
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "gave_up").Str("kind", "gameobject_objective")
            .Str("reason", "objective_not_credited").UInt("gameobject", go->GetEntry()).Emit();
        DiagStep(bot, state, "gameobject " + std::to_string(go->GetEntry())
            + " credited nothing for quest " + std::to_string(step.QuestId)
            + " (its script does not grant the objective)");
        return false;
    }

    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
        .UInt("gameobject", go->GetEntry()).UInt("total_from", before).UInt("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Emit();
    return true;
}

bool BotQuestMgr::CreditGossipSelectObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || !step.HasCoordinate())
        return false;
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        DiagStep(bot, state, "scripted gossip for quest " + std::to_string(step.QuestId) + " given up ("
            + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        DiagStep(bot, state, "scripted gossip: the step point does not resolve on this map");
        return false;
    }

    // The NPC belongs to the step's point: get there first (the talk leg has no
    // walk of its own), then look around it.
    constexpr float GOSSIP_NPC_RANGE = 30.0f;
    constexpr float GOSSIP_POINT_RANGE = 10.0f;
    if ((!step.HasMapId || bot->GetMapId() == step.MapId) && bot->GetExactDist2d(x, y) > GOSSIP_POINT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    std::list<Creature*> creatures;
    bot->GetCreatureListWithOptionsInGrid(creatures, GOSSIP_NPC_RANGE, FindCreatureOptions());

    Creature* npc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || bot->IsValidAttackTarget(creature))
            continue;
        // Item 761: a C++-scripted gossip NPC has no SmartAI row; the step's `|gossip N` names its option.
        if (GetSmartGossipSelects(creature).empty() && !(step.GossipOptionId && IsCppGossipCreature(creature)))
            continue;
        // The step's text names the NPC (`with Highlord Darion Mograine`): prefer it.
        bool const named = !step.NpcName.empty() && step.NpcName.find(creature->GetName()) != std::string::npos;
        if (!npc || named)
            npc = creature;
        if (named)
            break;
    }

    if (!npc)
    {
        DiagStep(bot, state, "no friendly gossip NPC with a SmartAI gossip-select row within "
            + std::to_string(uint32(GOSSIP_NPC_RANGE)) + " yd for quest " + std::to_string(step.QuestId),
            std::to_string(creatures.size()) + " creature(s) looked at, bot at ("
            + std::to_string(int32(bot->GetPositionX())) + ", " + std::to_string(int32(bot->GetPositionY()))
            + "), point " + std::to_string(uint32(bot->GetExactDist2d(x, y))) + " yd, first '"
            + (creatures.empty() ? std::string("-") : creatures.front()->GetName()) + "'");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(step.QuestId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    // Open the gossip the way a client does, and pick the offered option the
    // NPC's SmartAI acts on (the conditions on the menu decide what is offered).
    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // Item 761: the option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    GossipMenuItem const* pick = FindStepGossipOption(bot, step);
    bool const byStepId = pick != nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }

    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        DiagStep(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest "
            + std::to_string(step.QuestId), "step gossip option " + std::to_string(step.GossipOptionId));
        return false;
    }

    int32 const optionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = optionId;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", optionId).Str("picked_by", byStepId ? "step_gossip_id" : "smart_ai")
        .Str("option_text", pickText).Int("total_from", before).Int("total_to", after).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    Advance(bot, state);
    return true;
}

bool BotQuestMgr::CreditStepQuestSmartGossip(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    if (!bot || !step.NpcId || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The cap counts picks that credited nothing: one spar per credit, six credits for six spars.
    if (int32 const total = GetQuestObjectiveTotal(bot, questId); state.StepGossipTotal >= 0 && total > state.StepGossipTotal)
    {
        state.PaidGossipAttempts = 0;
        state.StepGossipTotal = total;
    }
    if (state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
    {
        DiagStep(bot, state, "scripted gossip of npc " + std::to_string(step.NpcId) + " for quest " + std::to_string(questId)
            + " given up (" + std::to_string(state.PaidGossipAttempts) + " attempt(s))");
        return false;
    }

    // A SmartAI NPC's gossip-select rows name its option; a C++-scripted one (item 761) is picked by the step's
    // `|gossip N` (blank: the match below finds nothing and says so).
    CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(step.NpcId);
    if (!tmpl || (tmpl->AIName != "SmartAI" && !(step.GossipOptionId && tmpl->ScriptID)))
        return false;

    // The nearest idle one: alive, friendly, out of combat and not resetting (one that just sparred is evading home).
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* npc = nullptr;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->IsGossip() || creature->IsInCombat() || creature->IsInEvadeMode()
            || creature->HasUnitState(UNIT_STATE_EVADE) || creature->GetExactDist(creature->GetHomePosition()) > 2.0f
            || bot->IsValidAttackTarget(creature) || !bot->InSamePhase(creature)
            || (GetSmartGossipSelects(creature).empty() && !(step.GossipOptionId && IsCppGossipCreature(creature))))
            continue;
        if (!npc || bot->GetDistance(creature) < bot->GetDistance(npc))
            npc = creature;
    }
    if (!npc)
        return false;

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // Item 761: the option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    GossipMenuItem const* pick = FindStepGossipOption(bot, step);
    bool const byStepId = pick != nullptr;
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        state.ObjectiveCreditStalled = true;
        DiagStep(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId));
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    state.StepGossipTotal = before;
    int32 const pickedOptionId = pick->GossipOptionID;
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;
    std::string const text = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    state.LastInteractNpcId = npc->GetEntry();
    {
        int32 const afterBound = GetQuestObjectiveTotal(bot, questId);
        InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterBound != before ? "credited" : "credits_nothing")
            .Str("kind", "bound_step").UInt("menu", menuId).UInt("option", orderIndex).Int("gossip_option_id", pickedOptionId)
            .Str("picked_by", byStepId ? "step_gossip_id" : "smart_ai").Str("option_text", text)
            .Int("total_from", before).Int("total_to", afterBound).UInt("attempt", state.PaidGossipAttempts).UInt("attempts_max", BOT_PAID_GOSSIP_MAX_ATTEMPTS).Emit();
    }
    return true;    // what the option starts (a fight) credits later; the talk row repeats while the quest is incomplete
}

GameObject* BotQuestMgr::FindStepZoneExitCaster(Player* bot, BotGuideStep const& step) const
{
    if (!bot || !step.HasComplete || !step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId()))
        return nullptr;

    bool zoneComplete = false;
    for (BotGuideStepCondition const& c : step.Conditions)
        if (c.StepRole == BotGuideStepCondition::Role::Complete)
        {
            if (c.KindId != BotGuideCondKind::AreaZone)
                return nullptr;
            zoneComplete = true;
        }
    if (!zoneComplete || EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr))
        return nullptr;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return nullptr;

    constexpr float ZONE_EXIT_CASTER_RANGE = 15.0f;
    std::list<GameObject*> objects;
    bot->GetGameObjectListWithOptionsInGrid(objects, BOT_GAMEOBJECT_SEARCH_RANGE, FindGameObjectOptions());
    GameObject* best = nullptr;
    for (GameObject* go : objects)
    {
        if (go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || !go->isSpawned() || !bot->InSamePhase(go)
            || !go->GetGOInfo()->spellCaster.spell || go->GetExactDist2d(x, y) > ZONE_EXIT_CASTER_RANGE)
            continue;
        if (!best || go->GetExactDist2d(x, y) < best->GetExactDist2d(x, y))
            best = go;
    }
    return best;
}

bool BotQuestMgr::CreditSpellClickObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    uint16 const slot = bot->FindQuestSlot(step.QuestId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;

    // The open MONSTER objectives, the step's own (objective_index is 1-based in the guide) first.
    std::vector<QuestObjective const*> open;
    // The guide's index is the objective's position in GetObjectives() (loaded in Order), not its StorageIndex.
    QuestObjective const* stepObjective = step.ObjectiveIndex > 0 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size()
        ? &quest->GetObjectives()[step.ObjectiveIndex - 1] : nullptr;
    for (QuestObjective const& objective : quest->Objectives)
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && !bot->IsQuestObjectiveComplete(slot, quest, objective))
        {
            if (&objective == stepObjective)
                open.insert(open.begin(), &objective);
            else
                open.push_back(&objective);
        }
    if (open.empty())
        return false;

    // The creature the bot sees (CanSeeOrDetect drops another player's private summon: clicking it would despawn
    // that player's vision) with a spell click row that fits the bot and whose spell's kill-credit effect names one
    // of the open objectives' creatures (the rule MonsterObjectiveIsUndeliverable's GetSpellClickCreditIndex applies).
    // A click whose spell credits nothing (a quest vehicle's ride) is not this path's, even on the objective's entry.
    auto const& spellCredits = GetSpellCreditIndex();
    std::list<Creature*> nearby;
    bot->GetCreatureListWithOptionsInGrid(nearby, BOT_NPC_SEARCH_RANGE, FindCreatureOptions());
    Creature* best = nullptr;
    for (Creature* c : nearby)
    {
        if (!c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(c) || bot->IsValidAttackTarget(c))
            continue;
        bool credits = false;
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
        {
            if (credits || !info.IsFitToRequirements(bot, c)
                || !sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                continue;
            for (QuestObjective const* objective : open)
                if (auto const itr = spellCredits.find(uint32(objective->ObjectID)); itr != spellCredits.end()
                    && std::find(itr->second.begin(), itr->second.end(), info.spellId) != itr->second.end())
                    credits = true;
        }
        if (credits && (!best || bot->GetDistance(c) < bot->GetDistance(best)))
            best = c;
    }
    if (!best)
        return false;

    if (bot->GetDistance(best) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to spellclick '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
            + ") that credits quest " + std::to_string(step.QuestId));
        MoveToArriving(bot, state, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), 0.5f, /*allowFly*/ false);
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;
    if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
        return true;
    if (bot->isMoving())
        bot->StopMoving();

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    best->HandleSpellClick(bot);
    state.LastInteractNpcId = best->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, step.QuestId);
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), step.QuestId, after != before ? "credited" : "credits_nothing")
        .Str("kind", "spell_click").Int("total_from", before).Int("total_to", after).Emit();
    return true;    // the credit may land on a later tick; retried up to the attempt cap
}

bool BotQuestMgr::CreditNpcGossipObjective(Player* bot, State& state, BotGuideStep const& step, bool advance)
{
    if (!bot || !step.NpcId || state.ObjectiveCreditStalled || state.PaidGossipAttempts >= BOT_PAID_GOSSIP_MAX_ATTEMPTS)
        return false;

    // The quest the NPC's credit is for: an incomplete kill/talk objective naming the NPC.
    auto creditsNpc = [bot, &step](uint32 questId) -> bool
    {
        Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE)
            return false;
        for (QuestObjective const& objective : quest->Objectives)
        {
            if (bot->IsQuestObjectiveComplete(slot, quest, objective))
                continue;
            if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                && uint32(objective.ObjectID) == step.NpcId)
                return true;
            // A credit-only creature (no spawn anywhere: "Drowning Watchman Credit" 36450) is credited by the spellclick
            // creature the guide names (36440): the NPC's spell click is the interaction the objective counts.
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && GetCreatureSpawnPoints(uint32(objective.ObjectID)).empty()
                && sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).begin() != sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId).end())
                return true;
        }
        return false;
    };
    uint32 questId = creditsNpc(step.QuestId) ? step.QuestId : 0;
    for (uint16 slot = 0; !questId && slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (uint32 const logged = bot->GetQuestSlotQuestId(slot); logged && creditsNpc(logged))
            questId = logged;
    if (!questId)
    {
        DiagStep(bot, state, "spellclick credit: no incomplete objective of a logged quest credits NPC " + std::to_string(step.NpcId));
        return false;
    }

    // The click gave the bot a vehicle kit with a passenger it must deliver (the credit lands once the carrier is
    // out of the water): swim to the next dry anchor of the quest's route, then click the next one.
    if (Vehicle* kit = bot->GetVehicleKit(); kit && kit->IsVehicleInUse() && bot->IsInWater()
        && state.Route && state.Step + 1 < state.Route->Steps.size())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, state.Route->Steps[state.Step + 1], x, y, z))
        {
            DiagStep(bot, state, "carrying a passenger in the water: swimming to the next anchor");
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
    }
    else if (Vehicle* carrying = bot->GetVehicleKit(); carrying && carrying->IsVehicleInUse())
        return true;    // out of the water: hold until the passenger's credit lands

    Creature* npc = bot->FindNearestCreature(step.NpcId, BOT_NPC_SEARCH_RANGE, true);
    if (npc && !npc->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
    {
        // The nearest one is already carried (its spell-click flag is gone): take the nearest one still clickable.
        std::list<Creature*> all;
        bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
        Creature* clickable = nullptr;
        for (Creature* c : all)
            if (c->IsAlive() && c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && bot->InSamePhase(c)
                && (!clickable || bot->GetExactDist2d(c) < bot->GetExactDist2d(clickable)))
                clickable = c;
        if (clickable)
            npc = clickable;
    }
    if (!npc || bot->IsValidAttackTarget(npc))
    {
        DiagStep(bot, state, npc ? "spellclick credit: NPC is an attack target" : "spellclick credit: no live NPC in range");
        return false;
    }

    // The client's right-click on a spellclick NPC (CMSG_SPELL_CLICK -> Unit::HandleSpellClick).
    bool spellClick = false;
    if (npc->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(npc->GetEntry()))
            if (info.IsFitToRequirements(bot, npc)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(npc->GetEntry(), info.spellId, bot, npc))
                spellClick = true;

    // A gossip NPC scripted in C++ (its AI's OnGossipSelect) lists no SmartAI option to match: a client's player reads
    // the menu and picks an option, following its submenus.
    bool const scriptedGossip = !spellClick && npc->IsGossip() && GetSmartGossipSelects(npc).empty()
        && npc->GetScriptId() && npc->GetAIName() != "SmartAI";

    if (!spellClick && !scriptedGossip && (!npc->IsGossip() || GetSmartGossipSelects(npc).empty()))
    {
        DiagStep(bot, state, "spellclick credit: '" + npc->GetName() + "' offers no spell click or gossip to this bot (npcflags "
            + std::to_string(uint64(npc->GetNpcFlags())) + ")");
        return false;
    }

    // An NPC well below the bot (the drowning watchmen lie metres under the surface the bot stands or swims on): the
    // click has no height limit, so the bot only has to be above it.
    bool const npcSubmerged = spellClick && npc->GetPositionZ() < bot->GetPositionZ() - 2.0f;
    bool const overSubmerged = npcSubmerged && bot->GetPositionZ() > npc->GetPositionZ()
        && bot->GetExactDist2d(npc) <= BOT_INTERACT_RANGE;
    if (!overSubmerged && bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") to pick its scripted gossip for quest " + std::to_string(questId));
        float const z = npcSubmerged ? std::max(npc->GetPositionZ(), bot->GetPositionZ()) : npc->GetPositionZ();
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), z);
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastPaidGossipMs && now - state.LastPaidGossipMs < BOT_PAID_GOSSIP_RETRY_MS)
        return true;

    if (spellClick)
    {
        if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle())
            return true;

        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        // The click's cast (Unit::HandleSpellClick's seat -1 path) carries no trigger flags: a mounted bot is refused
        // SPELL_FAILED_NOT_MOUNTED, as on a quest-vehicle ride click.
        if (HoldForLanding(bot, state))
            return true;    // item 1059: no dismount in the air: wait for the landing
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        npc->HandleSpellClick(bot);
        state.LastInteractNpcId = npc->GetEntry();
        {
            int32 const afterClick = GetQuestObjectiveTotal(bot, questId);
            InteractEv("click", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterClick != before ? "credited" : "credits_nothing")
                .Str("kind", "spell_click").Int("total_from", before).Int("total_to", afterClick).Emit();
        }
        if (advance && GetQuestObjectiveTotal(bot, questId) != before)
            Advance(bot, state);
        return true;    // a credit the click's spell delivers lands on a later tick; retried up to the attempt cap
    }

    WorldPackets::NPC::Hello hello((WorldPacket(CMSG_TALK_TO_GOSSIP)));
    hello.Unit = npc->GetGUID();
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    if (scriptedGossip)
    {
        // Pick an option at random (a player's choice), follow the submenu it opens, never back to a menu already
        // shown, up to three menus deep; the script's OnGossipSelect runs on each pick as it does for a client.
        state.LastPaidGossipMs = now;
        ++state.PaidGossipAttempts;
        int32 const before = GetQuestObjectiveTotal(bot, questId);
        std::set<uint32> shown;
        for (uint32 depth = 0; depth < 3; ++depth)
        {
            uint32 const shownMenu = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
            GossipMenuItemContainer const& items = bot->PlayerTalkClass->GetGossipMenu().GetMenuItems();
            if (!shownMenu || items.empty() || !shown.insert(shownMenu).second)
                break;
            std::vector<GossipMenuItem const*> choices;
            for (GossipMenuItem const& item : items)
                if (!item.ActionMenuID || !shown.contains(item.ActionMenuID))
                    choices.push_back(&item);
            if (choices.empty())
                break;
            // Item 761: the option the guide names by GossipOptionID, else a player's random choice.
            GossipMenuItem const* choice = FindStepGossipOption(bot, step);
            if (!choice)
                choice = Trinity::Containers::SelectRandomContainerElement(choices);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, "picked")
                .Str("kind", "scripted_pick").UInt("menu", shownMenu).UInt("option", choice->OrderIndex).Str("option_text", choice->OptionText).Emit();
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = npc->GetGUID();
            select.GossipOptionID = choice->GossipOptionID;
            select.GossipID = int32(shownMenu);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            if (!bot->IsInWorld() || bot->PlayerTalkClass->GetGossipMenu().GetMenuId() == shownMenu)
                break;
        }
        state.LastInteractNpcId = npc->GetEntry();
        {
            int32 const afterScripted = GetQuestObjectiveTotal(bot, questId);
            InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, afterScripted != before ? "credited" : "credits_nothing")
                .Str("kind", "scripted").Int("total_from", before).Int("total_to", afterScripted).Emit();
        }
        return true;    // the script's credit may land later (an event, a scene); retried up to the attempt cap
    }

    uint32 const menuId = bot->PlayerTalkClass->GetGossipMenu().GetMenuId();
    std::vector<std::pair<uint32, uint32>> const selects = GetSmartGossipSelects(npc);
    // Item 761: the option the guide names by GossipOptionID first, then the one the NPC's SmartAI acts on.
    GossipMenuItem const* pick = FindStepGossipOption(bot, step);
    for (GossipMenuItem const& item : bot->PlayerTalkClass->GetGossipMenu().GetMenuItems())
    {
        if (pick)
            break;
        for (auto const& [sender, action] : selects)
            if ((!sender || sender == menuId) && (!action || action == item.OrderIndex))
                pick = &item;
    }
    if (!pick)
    {
        bot->PlayerTalkClass->SendCloseGossip();
        DiagStep(bot, state, "'" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry())
            + ") offers no scripted gossip option (menu " + std::to_string(menuId) + ") for quest " + std::to_string(questId),
            "step gossip option " + std::to_string(step.GossipOptionId));
        return false;
    }

    state.LastPaidGossipMs = now;
    ++state.PaidGossipAttempts;
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    uint32 const orderIndex = pick->OrderIndex;
    std::string const pickText = pick->OptionText;

    WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
    select.GossipUnit = npc->GetGUID();
    select.GossipOptionID = pick->GossipOptionID;
    select.GossipID = int32(menuId);
    bot->GetSession()->HandleGossipSelectOptionOpcode(select);

    state.LastInteractNpcId = npc->GetEntry();
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("gossip", bot, state, npc->GetEntry(), npc->GetGUID(), questId, after != before ? "credited" : "credits_nothing")
        .UInt("menu", menuId).UInt("option", orderIndex).Str("option_text", pickText).Int("total_from", before).Int("total_to", after).Emit();

    if (after == before)
        return true;    // retried after BOT_PAID_GOSSIP_RETRY_MS, up to the attempt cap

    if (advance)
        Advance(bot, state);
    return true;
}

namespace
{
    /// A static, scripted area trigger spawn within range of a point (item 616).
    struct ScriptedStaticAreaTriggerNearPoint
    {
        Position Point;
        float Range;
        bool operator()(AreaTrigger const* at) const
        {
            return at->IsStaticSpawn() && at->GetScriptId() && at->GetExactDist(Point) <= Range;
        }
    };
}

bool BotQuestMgr::EnterObjectiveAreaTrigger(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled || !step.HasCoordinate())
        return false;

    if (GetSpawnlessMonsterObjectives(bot, step.QuestId).empty())
        return false;

    // The step's own walk gets the bot to the point first (as for the object path),
    // so a trigger elsewhere on the map is never matched.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        return false;

    constexpr float TRIGGER_SEARCH_RANGE = 10.0f;
    constexpr float TRIGGER_ARRIVE_RANGE = 0.2f;

    std::vector<AreaTrigger*> triggers;
    ScriptedStaticAreaTriggerNearPoint check{ Position(x, y, z), TRIGGER_SEARCH_RANGE };
    Trinity::AreaTriggerListSearcher<ScriptedStaticAreaTriggerNearPoint> searcher(bot, triggers, check);
    Cell::VisitGridObjects(bot, searcher, TRIGGER_SEARCH_RANGE + BOT_ARRIVE_RANGE);

    AreaTrigger* target = nullptr;
    for (AreaTrigger* at : triggers)
        if (!target || at->GetExactDist(Position(x, y, z)) < target->GetExactDist(Position(x, y, z)))
            target = at;
    if (!target)
        return false;

    // Already inside: the script ran on entry (its credit is the objective this
    // step waits on), so there is nothing left for this path to do.
    if (target->GetInsideUnits().count(bot->GetGUID()))
        return false;

    BotMoveOutcome const outcome = MoveToArriving(bot, state, target->GetPositionX(), target->GetPositionY(),
        target->GetPositionZ(), TRIGGER_ARRIVE_RANGE, /*allowFly*/ false, "quest", nullptr, BotArriveMetric::Horizontal);
    if (outcome == BotMoveOutcome::Arrived)
    {
        // On the spot but not (yet) inside: the trigger's own update tick enters it.
        // Leave the step's diagnostics to say so when that never happens.
        return false;
    }

    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "area_trigger").Str("kind", "scripted_area_trigger")
        .Str("script", sObjectMgr->GetScriptName(target->GetScriptId())).Real("x", target->GetPositionX()).Real("y", target->GetPositionY())
        .Real("z", target->GetPositionZ()).Emit();
    return true;
}

bool BotQuestMgr::CreditEmoteDeliveredObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled || !step.HasCoordinate())
        return false;

    std::vector<uint32> const entries = GetSpawnlessMonsterObjectives(bot, step.QuestId);
    if (entries.empty())
        return false;

    // The step's own walk gets the bot to the point first (as for the object path).
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) || bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        return false;

    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, 0, BOT_OBJECTIVE_OBJECT_RANGE);

    Creature* target = nullptr;
    uint32 textEmote = 0;
    float nearestDistance = 0.0f;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->InSamePhase(bot))
            continue;
        uint32 const emote = FindEmoteCreditFor(creature, entries);
        if (!emote)
            continue;
        float const distance = creature->GetDistance(x, y, z);
        if (distance > BOT_OBJECTIVE_OBJECT_RANGE)
            continue;
        if (!target || distance < nearestDistance)
        {
            target = creature;
            textEmote = emote;
            nearestDistance = distance;
        }
    }

    if (!target)
    {
        DiagStep(bot, state, "no creature within " + std::to_string(uint32(BOT_OBJECTIVE_OBJECT_RANGE))
            + " yd of the objective point credits quest " + std::to_string(step.QuestId) + " on a text emote");
        return false;
    }

    if (!bot->IsWithinDistInMap(target, INTERACTION_DISTANCE))
    {
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // The client's own path: target the creature, send the text emote. The
    // handler plays the animation, broadcasts it, updates DoEmote criteria and
    // calls the creature's AI ReceiveEmote, which is where the SmartAI credits.
    bot->SetSelection(target->GetGUID());
    bot->SetFacingToObject(target);
    WorldPackets::Chat::CTextEmote packet{ WorldPacket(CMSG_SEND_TEXT_EMOTE) };
    packet.Target = target->GetGUID();
    packet.EmoteID = int32(textEmote);
    packet.SoundIndex = -1;
    bot->GetSession()->HandleTextEmoteOpcode(packet);

    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "gave_up").Str("kind", "text_emote")
            .Str("reason", "nothing_credited").Int("text_emote", textEmote).Emit();
        return false;
    }

    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), step.QuestId, "credited").Str("kind", "text_emote")
        .Int("text_emote", textEmote).Emit();
    return true;
}

bool BotQuestMgr::RestInPlace(Player* bot, State& state, uint8 restPct, bool mana, bool ready)
{
    // Item 810: a target block's `rest <pct>`. The framework has no healer behind a solo bot, so
    // out-of-combat regeneration (Recuperate, food - the rotation's recovery rules) is what restores
    // it: the bot stands where it is until the block stops asking, and the step's own watchdog
    // still bounds the wait. The bookkeeping is item 471's rest window.
    float const line = float(restPct);
    uint32 const now = getMSTime();

    // Item 719: where the core deals the bot environmental damage (drowning breath, lava, dark-water fatigue) the
    // rest is not held on the spot: the bot first moves to a safe point and holds there, or - with no safe point in
    // reach - the rest is refused and the caller carries on. Arrival is the core's own state (no harm here), never a
    // 2D range.
    RestHarm const harm = RestSpotHarm(bot);
    auto const refuse = [&](char const* harmName, char const* reason, RestSafePoint const* search)
    {
        BotEvent ev("Combat", "rest", "refused");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        ev.Str("harm", harmName).Str("reason", reason).UInt("rest_id", state.RestActive ? state.RestId : 0)
            .UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .UInt("tried", search ? search->Tried : 0).UInt("no_floor", search ? search->NoFloor : 0)
            .UInt("harmful", search ? search->Harmful : 0).UInt("no_walk", search ? search->NoWalk : 0)
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH)).Emit();
        state.RestRefuseMap = bot->GetMapId();
        state.RestRefuseX = bot->GetPositionX();
        state.RestRefuseY = bot->GetPositionY();
        state.RestRefuseUntilMs = (now + 30 * IN_MILLISECONDS) ? now + 30 * IN_MILLISECONDS : 1;
        state.RestRefuseHarm = harmName;
        if (state.RestMoveActive && bot->isMoving())
            bot->StopMoving();
        state.RestMoveActive = false;
    };
    auto const progressed = [&]()
    {
        float const dist = bot->GetExactDist(state.RestMoveX, state.RestMoveY, state.RestMoveZ);
        if (dist < state.RestMoveBestDist - 0.5f)
        {
            state.RestMoveBestDist = dist;
            state.RestMoveProgressMs = now;
        }
        return now - state.RestMoveProgressMs < 5 * IN_MILLISECONDS;
    };
    Optional<RestSafePoint> moveTo;     // a new move to issue once the window is open
    if (harm != RestHarm::None)
    {
        if (!state.RestMoveActive)
        {
            if (state.RestRefuseUntilMs && int32(state.RestRefuseUntilMs - now) > 0 && bot->GetMapId() == state.RestRefuseMap
                && bot->GetExactDist2d(state.RestRefuseX, state.RestRefuseY) < 10.0f)
                return false;
            RestSafePoint const point = FindRestSafePoint(bot, harm);
            if (!point.Found)
            {
                refuse(RestHarmName(harm), "no_point", &point);
                return false;
            }
            moveTo = point;
        }
        else if (!progressed())
        {
            refuse(state.RestMoveHarm, "no_progress", nullptr);
            return false;
        }
    }
    else if (state.RestMoveActive && !(bot->isMoving() && progressed()))
        state.RestMoveActive = false;   // on safe ground and the move to the point is over: the hold starts here

    if (!state.RestActive)
    {
        if (state.RestReleaseMs && now - state.RestReleaseMs < 3000 && state.RestReleaseStep == state.Step)
            ++state.RestSeg;
        else
        {
            ++state.RestCounter;
            state.RestId = state.RestCounter;
            state.RestSeg = 1;
            state.RecupEnd = nullptr;
        }
        state.RestActive = true;
        state.RestStartMs = now;
        state.RestStep = state.Step;
        state.RestStartPct = bot->GetHealthPct();
        state.RestRecuperate = false;
        // Item 666: the window's mana side and its consumables.
        state.RestStartMana = bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f;
        state.RestHeldHealth = false;
        state.RestHeldMana = false;
        state.RestUsedFood = false;
        state.RestUsedDrink = false;
        // Item 832: the window opens.
        bool const gm = state.ForcedRestUntilMs && int32(state.ForcedRestUntilMs - now) > 0;
        BotEvent ev("Combat", "rest", "start");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        if (gm)
            ev.By("gm");
        ev.UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).Int("step", state.Route ? int64(state.Step) : -1)
            .Real("hp", bot->GetHealthPct()).Real("mana", state.RestStartMana).Real("line_pct", line)
            .Str("opened_by", gm ? "gm" : ready ? "ready_gate" : mana ? "mana_line" : "health_line").Emit();
        state.RestOpenedBy = gm ? "gm" : ready ? "ready_gate" : mana ? "mana_line" : "health_line";
        // Item 719: the spot the window opens on, as the core sees it.
        LiquidData liquid;
        ZLiquidStatus const liquidStatus = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ(), {}, &liquid, bot->GetCollisionHeight());
        BotEvent("Combat", "rest", "spot").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("harm", RestHarmName(harm))
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("map", bot->GetMapId())
            .UInt("liquid_status", uint32(liquidStatus)).Real("liquid_level", liquidStatus != LIQUID_MAP_NO_WATER ? liquid.level : 0.0f)
            .UInt("liquid_entry", liquidStatus != LIQUID_MAP_NO_WATER ? liquid.entry : 0u)
            .UInt("liquid_flags", liquidStatus != LIQUID_MAP_NO_WATER ? uint32(liquid.type_flags.AsUnderlyingType()) : 0u)
            .Bool("in_water", bot->IsInWater()).Bool("under_water", bot->IsUnderWater())
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH))
            .Real("collision", bot->GetCollisionHeight()).Emit();
    }
    // Item 874: a victim the bot is not in combat with (a pull refused for line of sight, a target picked but never
    // hit) keeps the rotation's `in_combat` gate true, so every `not in_combat` recovery rung (food, drink,
    // Recuperate) stays false for the whole window. The rest drops it; a real fight ends the rest anyway.
    if (!bot->IsInCombat())
        if (Unit* const victim = bot->GetVictim())
        {
            std::string const victimName = victim->GetName();
            uint32 const victimEntry = victim->GetEntry();
            std::string const victimGuid = victim->GetGUID().ToString();
            float const victimDist = bot->GetDistance(victim);
            bot->AttackStop();
            BotEvent("Combat", "rest", "drops_victim").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("victim", victimName)
                .UInt("entry", victimEntry).Str("guid", victimGuid).Real("distance", victimDist)
                .UInt("rest_id", state.RestId).UInt("seg", state.RestSeg).Emit();
        }
    state.RestHeldMs = now;
    state.RestLine = line;
    state.RestLastMana = mana;
    state.RestReady = ready;
    // Item 669: a `rest ready` window is held by whichever resource is still short.
    if (ready)
    {
        if (bot->GetHealthPct() < 80.0f)
            state.RestHeldHealth = true;
        if (bot->GetMaxPower(POWER_MANA) > 0 && bot->GetPowerPct(POWER_MANA) < 95.0f)
            state.RestHeldMana = true;
    }
    else
        (mana ? state.RestHeldMana : state.RestHeldHealth) = true;
    if (bot->HasAura(1231418))
        state.RestRecuperate = true;
    state.RestExit = nullptr;

    if (moveTo)
    {
        float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
        float const distance = bot->GetExactDist(moveTo->X, moveTo->Y, moveTo->Z);
        bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
        bot->GetMotionMaster()->MovePoint(0, moveTo->X, moveTo->Y, moveTo->Z, !moveTo->Straight);
        BotSteer::Forget(bot->GetGUID());
        state.RestMoveActive = true;
        state.RestMoveHarm = RestHarmName(harm);
        state.RestMoveX = moveTo->X;
        state.RestMoveY = moveTo->Y;
        state.RestMoveZ = moveTo->Z;
        state.RestMoveBestDist = distance;
        state.RestMoveProgressMs = now;
        BotEvent ev("Combat", "rest", "moved");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId);
        ev.Str("harm", state.RestMoveHarm).UInt("rest_id", state.RestId).UInt("map", bot->GetMapId())
            .Real("from_x", fromX).Real("from_y", fromY).Real("from_z", fromZ)
            .Real("to_x", moveTo->X).Real("to_y", moveTo->Y).Real("to_z", moveTo->Z).Real("distance", distance)
            .Str("how", moveTo->Straight ? "surface" : "ring").UInt("tried", moveTo->Tried)
            .Bool("immune", bot->IsImmuneToEnvironmentalDamage()).Bool("breath_timer", bot->IsMirrorTimerActive(MIRROR_TIMER_BREATH)).Emit();
    }
    if (state.RestMoveActive)
    {
        state.HasMoveTarget = false;
        state.ApproachTarget.Clear();
        DiagStep(bot, state, "resting before the next fight",
            Trinity::StringFormat("moving off {} to ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd left", state.RestMoveHarm, state.RestMoveX,
                state.RestMoveY, state.RestMoveZ, bot->GetExactDist(state.RestMoveX, state.RestMoveY, state.RestMoveZ)));
        return true;
    }

    // Item 471 run 5: stand still; a walk would cancel the Recuperate aura.
    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    state.ApproachTarget.Clear();
    DiagStep(bot, state, "resting before the next fight",
        ready ? Trinity::StringFormat("health {:.1f}%, mana {:.1f}%, until ready_for_combat, out of combat", bot->GetHealthPct(),
                    bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f)
        : mana ? Trinity::StringFormat("mana {:.1f}% (line {:.0f}%), out of combat", bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f, line)
             : Trinity::StringFormat("health {:.1f}% (line {:.0f}%), out of combat", bot->GetHealthPct(), line));
    return true;
}

void BotQuestMgr::EngageObjectiveCreature(Player* bot, State& state, Creature* target, uint32 questId,
    uint32 itemId, bool isKillObjective)
{
    float const distance = bot->GetDistance(target);

    // Long approach: walk it as a point move, the way every guide step travels.
    // The chase generator is only reliable over a short distance. Roadmap item
    // 795: a ranged posture engages as soon as it is inside its stand-off (and
    // the mob is in sight), not at the melee walker's 30 yd.
    float const engageStandOff = BotAI::ResolveEngageStandOff(bot);
    float const approachRange = (engageStandOff > BOT_APPROACH_RANGE && bot->IsWithinLOSInMap(target))
        ? engageStandOff : BOT_APPROACH_RANGE;
    if (distance > approachRange)
    {
        uint32 const now = getMSTime();

        // A rejected spline (a path much longer than the straight line) installs
        // the point generator without starting it, and MoveTo's de-duplication
        // would then skip every retry: the bot stands still while its target
        // stays 150 yd away. Re-issue the move when the distance has not shrunk
        // since the previous attempt, throttled so a permanently unreachable
        // target cannot flood the movement log.
        if (state.ApproachTarget == target->GetGUID()
            && distance >= state.ApproachDistance - 1.0f
            && now - state.ApproachRetryMs >= BOT_APPROACH_RETRY_MS)
        {
            state.HasMoveTarget = false;
            state.ApproachRetryMs = now;
        }

        state.ApproachTarget = target->GetGUID();
        state.ApproachDistance = distance;

        DiagStep(bot, state, std::string("walking to '") + target->GetName() + "' (entry "
            + std::to_string(target->GetEntry()) + ")"
            + (isKillObjective ? std::string() : (" to loot item " + std::to_string(itemId)))
            + " before engaging", std::to_string(uint32(distance)) + " yd away");
        if (state.Route && state.Step < state.Route->Steps.size()
            && (state.Route->Steps[state.Step].Action == BotGuideAction::Kill
                || state.Route->Steps[state.Step].Action == BotGuideAction::Mob))
            BeginTravelPhase(state, now);
        state.RestExit = "approach";
        MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    state.ApproachTarget.Clear();

    if (bot->GetVictim() != target)
    {
        // `GetLevel()` is the spawn's own level (the shared health pool's), while
        // `GetLevelForTarget(bot)` is the level this bot's client is shown and the one the core
        // uses for the bot's combat, XP and aggro: with per-viewer content tuning the two differ,
        // and printing only the spawn level is what made item 45 look like a combat bug.
        uint32 const spawnLevel = uint32(target->GetLevel());
        uint32 const botLevelForTarget = uint32(target->GetLevelForTarget(bot));

        if (isKillObjective)
            BotEvent("Combat", "target", "attack").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("name", target->GetName())
                .UInt("entry", target->GetEntry()).Str("guid", target->GetGUID().ToString()).UInt("level", spawnLevel)
                .UInt("level_for_bot", botLevelForTarget).UInt("bot_level", uint32(bot->GetLevel())).Real("bot_hp", bot->GetHealthPct())
                .Bool("objective", true).Emit();
        else
            BotEvent("Combat", "target", "attack").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("name", target->GetName())
                .UInt("entry", target->GetEntry()).Str("guid", target->GetGUID().ToString()).UInt("level", spawnLevel)
                .UInt("level_for_bot", botLevelForTarget).UInt("bot_level", uint32(bot->GetLevel())).Real("bot_hp", bot->GetHealthPct())
                .Bool("objective", false).UInt("item", itemId).UInt("quest", questId).Emit();

        // A mounted player cannot start an attack at all: `Unit::Attack` returns
        // false while `IsMounted()` ("player cannot attack in mount state"), and
        // the travel layer keeps a questing bot mounted - the mount aura is even
        // persisted (`character_aura` -> spell 458), so a bot that logged out
        // mounted logs back in mounted. Without this, a mounted bot logged
        // `attacking '<mob>'` on every action tick, never grew a victim, never
        // entered combat and never landed a killing blow - live: `Everard` 2 196
        // attempts on one `Chasm Slime`, zero loot, `objective total 0`, rotation
        // `idle: out of combat`. The client dismounts when the player attacks, for
        // the same reason patch 0059 dismounts before a cast.
        // (`BotAI::EngageTarget` dismounts.) Roadmap item 795: a ranged posture
        // opens from its spells' range instead of walking into melee first.
        BotAI::EngageTarget(bot, target);
    }

    if (!isKillObjective)
    {
        // Item objectives are credited by looting the drop, so the useful
        // progress signal is the quest's objective total, not a kill count.
        DiagStep(bot, state, "hunting '" + target->GetName() + "' (entry " + std::to_string(target->GetEntry())
            + ") for item " + std::to_string(itemId) + " of quest " + std::to_string(questId),
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId)));
    }
    // Killing a creature that is not one of the quest's kill objectives earns no
    // credit; that used to be invisible in the log. A creature whose template names an
    // objective in `KillCredit1`/`KillCredit2` *does* credit it, so it is not reported.
    else if (questId && !IsQuestObjectiveCreature(questId, target->GetEntry())
        && !CreatureCreditsKillObjective(questId, target->GetEntry()))
        DiagStep(bot, state, "'" + target->GetName() + "' (entry " + std::to_string(target->GetEntry())
            + ") is not a kill objective of quest " + std::to_string(questId));

    // Log the quest's objective total whenever it changes, so it is obvious
    // whether the kills are actually crediting anything.
    else if (questId)
        DiagStep(bot, state, "objective progress " + std::to_string(GetQuestObjectiveTotal(bot, questId))
            + " for quest " + std::to_string(questId) + " (killing entry "
            + std::to_string(target->GetEntry()) + ")");

    // Auto-attack only swings inside a 120-degree frontal arc, and MoveChase
    // only turns the bot while it is moving, so keep facing the target.
    BotAI::FaceForAction(bot, target);

    // Roadmap item 795: a ranged posture's reach is its stand-off, not melee's.
    float const standOff = BotAI::ResolveEngageStandOff(bot);
    bool const chasing = bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    if (bot->GetDistance(target) > (standOff > 0.0f ? standOff : BOT_KILL_RANGE) && !chasing)
        BotAI::ChaseForEngage(bot, target, standOff);
    // The chase generator does test line of sight (`PositionOkay`), but only when
    // the target moves or while its own spline runs: a caster whose path ended in
    // range behind a wall of an idle mob stays parked there and never casts. A
    // fresh chase out of sight walks toward the mob until it is in sight (the
    // generator's own "too far/too close" branch with LOS in its arrival test).
    else if (standOff > 0.0f && chasing && !bot->HasUnitState(UNIT_STATE_CHASE_MOVE)
        && !bot->IsWithinLOSInMap(target))
        BotAI::ChaseForEngage(bot, target, standOff);
}

void BotQuestMgr::CollectStickyEntries(Player* bot, State const& state, BotGuideStep const& step, std::vector<uint32>& out) const
{
    // Zygor shows a `stickystart "L"` window's step beside every step it covers (Parser.lua:2077-2085,
    // ZygorGuidesViewer.lua:2554-2573): a player kills those quest mobs on the way to the current
    // objective instead of making a second trip. The kill rows of those steps whose objective is
    // still open are the kill list; item 810's target layer fights them as objectives within
    // `Bot.Questing.StickyKillRadius`.
    out.clear();
    if (step.StickyOrders.empty() || !state.Route)
        return;

    // The objective a sticky kill row serves is still open (Zygor's `|q q/n`, 1-based).
    auto const objectiveOpen = [bot](uint32 questId, int32 index)
    {
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;
        QuestObjective const* guideObjective = GetGuideQuestObjective(quest, index);
        if (!guideObjective)
            return true;
        QuestObjective const& objective = *guideObjective;
        // An objective with no storage slot (progress bar, reputation, ...) has no data to read
        // (the read logs a core ERROR and returns 0): ask the core whether it is complete instead.
        if (objective.StorageIndex < 0)
            return !bot->IsQuestObjectiveComplete(questId, objective.ID);
        return bot->GetQuestObjectiveData(objective) < objective.Amount;
    };

    for (BotGuideStep const& row : state.Route->Steps)
    {
        if (row.Action != BotGuideAction::Kill && row.Action != BotGuideAction::Mob)
            continue;
        if (std::find(step.StickyOrders.begin(), step.StickyOrders.end(), row.Order) == step.StickyOrders.end())
            continue;
        if (!objectiveOpen(row.QuestId, row.ObjectiveIndex))
            continue;
        std::vector<uint32> rowEntries = row.NpcEntries();
        if (rowEntries.empty())
            rowEntries = GetQuestKillTargets(bot, row.QuestId);
        for (uint32 entry : rowEntries)
            if (std::find(out.begin(), out.end(), entry) == out.end())
                out.push_back(entry);
    }
}

void BotQuestMgr::DoKill(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const questId = ResolveStepQuest(state, step);

    if (questId)
    {
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        {
            // Conditional variant that is not on this bot's quest log.
            DiagStep(bot, state, std::string("kill step's quest is not in the log (")
                + QuestStatusName(status) + ")");
            ForgetObjectiveRow(state);
            Advance(bot, state);
            return;
        }

        if (status == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            ForgetObjectiveRow(state);
            Advance(bot, state);
            return;
        }

        // The row's own objective (Zygor's 1-based `|q q/n`) is full while the quest's others are not: the row is done
        // (14382: "kill Captain Anson |q 14382/1" on one ship, then a second catapult to Captain Morris |q 14382/2 on the
        // other). Held, the bot waits at the dead creature's spawn for its respawn (7200 s) instead.
        if (step.QuestId == questId && step.ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
                if (QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                    if (objective->StorageIndex < 0 ? bot->IsQuestObjectiveComplete(questId, objective->ID)
                                                    : bot->GetQuestObjectiveData(*objective) >= objective->Amount)
                    {
                        StopCombat(bot, state);
                        DiagStep(bot, state, "objective " + std::to_string(step.ObjectiveIndex) + " of quest "
                            + std::to_string(questId) + " is full; the row is done");
                        ForgetObjectiveRow(state);
                        Advance(bot, state);
                        return;
                    }
    }

    // Zygor's *counted-kill* form names no creature at all ("#16# Skullsplitter Trolls
    // |q 26779/1", "#5# Shadowmaw Panthers |q 192/1"): the target then has to come
    // from the quest's own kill objective - which is frequently a credit entry the
    // world never spawns (43024, 43754, 44032) whose credit arrives with the death of
    // the creatures that name it (GetKillCreditCreatures). Without this the step was
    // a no-op - it logged "kill step without a creature id" and advanced where the bot
    // stood - so the quest could only ever stall until the route gave up on it (the
    // ledger's `objective_no_credit` rows for 26779, 26778, 25235, 192).
    // Item 916: a target line naming several `##ids` (`kill Unworthy Initiate##29565, Unworthy
    // Initiate##29567`) hunts every one of them, not only the first.
    std::vector<uint32> candidates = step.NpcEntries();
    if (candidates.empty() && questId)
        candidates = GetQuestKillTargets(bot, questId);

    // A quest completed by its own event (QUEST_FLAGS_COMPLETION_EVENT) whose accept
    // spell is still running on the bot: the spell is the event - "survive for 2 minutes"
    // (14154's 68218 triggers the QUEST_COMPLETE spell 66915 when its aura ticks) - so the
    // step holds where the guide stands it and lets the aura finish, fighting whatever
    // comes at it, instead of failing for want of a creature to kill.
    if (candidates.empty() && questId)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
        if (quest && quest->HasFlag(QUEST_FLAGS_COMPLETION_EVENT) && quest->GetSrcSpell()
            && bot->HasAura(quest->GetSrcSpell()))
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                WalkToTarget(bot, state, x, y, z);
                return;
            }
            DiagStep(bot, state, "waiting for quest " + std::to_string(questId)
                + "'s completion event (its accept spell " + std::to_string(quest->GetSrcSpell()) + " is running)");
            return;
        }
    }

    if (candidates.empty() && step.Bound && questId)
    {
        // A bound kill row whose credit no spawned creature's death gives (79202's 'Earthen in Combat', credited by a
        // sparring NPC at low health): its group's other rows start the fight (a gossip option), and the target layer
        // fights whatever then attacks the bot. The row holds instead of stopping the bot, as a row with no living
        // target does.
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        if (end - first > 1)
        {
            DiagStep(bot, state, "bound kill row: no spawned creature's death credits quest " + std::to_string(questId)
                + "; the group's other rows and the target layer act");
            HoldBoundRow(bot, state, step, questId, 0, /*walkToPoint*/ true);
            return;
        }
    }

    if (candidates.empty())
    {
        // No explicit creature id and nothing in the quest's objectives the world can
        // spawn: nothing to do, exactly as before.
        DiagStep(bot, state, questId
            ? ("kill step without a creature id (no spawned creature credits quest "
                + std::to_string(questId) + "'s remaining kill objective)")
            : "kill step without a creature id");
        FailStep(bot, state, questId, STOP_KILL_NO_TARGET, questId
            ? "no spawned creature credits quest " + std::to_string(questId) + "'s remaining kill objective"
            : std::string("the kill step names no creature and no quest"));
        return;
    }

    // Item 810: the target layer fights the step's objectives - it is told them here and engages
    // them on its own decision, after whatever is attacking the bot or standing in its way. What
    // is left to the step is what the layer cannot fight: an interaction-only objective, one that
    // is not the bot's to take yet, and the walk to where the objectives are.
    if (HandObjectivesToLayer(bot, state, candidates, questId, 0))
        return;

    // The nearest one the bot may fight is the one to walk to; only without one is a busy or
    // interaction-only objective the step's business.
    Creature* target = nullptr;
    {
        float best = 0.0f;
        for (uint32 entry : candidates)
        {
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, entry, BOT_CREATURE_SEARCH_RANGE);
            for (Creature* creature : creatures)
                if (BotTargetMgr::IsFightable(bot, creature, &state.LayerHints.EventActors) && (!target || bot->GetDistance(creature) < best))
                {
                    target = creature;
                    best = bot->GetDistance(creature);
                }
        }
    }
    if (!target)
        target = FindNearestOfEntries(bot, candidates, BOT_CREATURE_SEARCH_RANGE, /*attackableOnly*/ false);
    if (!target)
    {
        uint32 const walkEntry = candidates.front();

        // A row with no `|q` of its own naming a creature that is no objective of the quest (14382's "kill Forsaken
        // Machinist##36292" before "clicknpc Forsaken Catapult##36283" and the `|invehicle` goal) is the way into its
        // Zygor step's goal, not that goal: with none of them left in reach, the step's next row acts. Held, it is
        // "done" only once the quest is, which the later rows of its own step are what complete.
        if (!step.QuestId && questId && !IsQuestObjectiveCreature(questId, walkEntry) && state.Route
            && state.Step + 1 < state.Route->Steps.size() && state.Route->Steps[state.Step + 1].Order == step.Order)
        {
            DiagStep(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd, and it is no objective of quest "
                + std::to_string(questId) + "; the step's next row acts");
            Advance(bot, state);
            return;
        }

        // Item 484: a bound kill row with no living target lets its group's other rows act, and
        // logs its wait once; the search walk below (the guide point, then the nearest spawn of
        // the entry - where it respawns) is its hold.
        if (step.Bound && HoldBoundRow(bot, state, step, questId, walkEntry, /*walkToPoint*/ false))
            return;

        // Every spawn of the entry in a phase the bot does not hold: the ledger names
        // it (a phase the bot holds is not a defect); the walk below closes the distance.
        if (questId)
            if (std::string const phased = DescribePhasedAway(bot, "creature", walkEntry); !phased.empty())
                RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        // The guide's point is where Zygor says the camp is, and `MoveToResolved`
        // walks there - but the search above measures from the *bot*, so a bot that
        // already stands on the point (the walk is then a no-op it never leaves)
        // with the entry's spawns spread wider than BOT_CREATURE_SEARCH_RANGE can
        // never see them: quest 27795's "Stonard Ogre" spots - the client's own
        // `quest_poi_points` for the objective - sit 47..144 yd from the kill
        // coordinate, so four of the seven were reachable and the step burned its
        // whole watchdog on "no creature 46765 within 120 yd ...; walking to the
        // guide point" (reproduced in slice objcredit2, 2026-09-28) with the bot
        // standing still. From the point, the nearest spawn of the entry is the
        // destination the step means - the same one `MoveToResolved` resolves for a
        // step that carries no coordinate at all.
        if (step.HasCoordinate())
        {
            float guideX = 0.0f;
            float guideY = 0.0f;
            float guideZ = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, guideX, guideY, guideZ)
                && bot->GetDistance(guideX, guideY, guideZ) <= BOT_ARRIVE_RANGE)
            {
                float spawnX = 0.0f;
                float spawnY = 0.0f;
                float spawnZ = 0.0f;
                if (FindCreatureSpawn(bot, walkEntry, spawnX, spawnY, spawnZ))
                {
                    DiagStep(bot, state, "no creature " + std::to_string(walkEntry) + " within "
                        + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd of the guide point"
                        + (questId ? (" for quest " + std::to_string(questId)) : std::string())
                        + "; walking to the nearest spawn of " + std::to_string(walkEntry),
                        std::to_string(uint32(bot->GetDistance(spawnX, spawnY, spawnZ))) + " yd away");
                    WalkToTarget(bot, state, spawnX, spawnY, spawnZ);
                    return;
                }
            }
        }

        DiagStep(bot, state, "no creature " + std::to_string(walkEntry) + " within "
            + std::to_string(uint32(BOT_CREATURE_SEARCH_RANGE)) + " yd"
            + (questId ? (" for quest " + std::to_string(questId)) : std::string())
            + "; walking to the guide point");
        MoveToResolved(bot, state, step, walkEntry);
        return;
    }

    if (step.Bound)
    {
        state.BoundIdleRows = 0;
        state.BoundWaitStep = UINT32_MAX;
    }

    // Some Zygor `kill` targets are friendly, interaction-only creatures (an
    // objective on a rescue NPC). Credit those instead of attacking.
    if (!bot->IsValidAttackTarget(target))
    {
        // ...but only when the interaction can credit *something* (roadmap item
        // 117b). `Player::KilledMonsterCredit` credits the quest's MONSTER
        // objectives whose ObjectID is that entry, so for an NPC that is not an
        // objective - and, since a `kill` step also names a giver/ender in some
        // guides, not a starter or ender either - the branch below is a no-op.
        // Because it returned without advancing, the controller re-entered it on
        // every action tick for the step's whole budget: quest 26595's `kill
        // Ephram "Midriff" Moonfall` (entry 43377, world faction 80 / npcflag 1,
        // 1 837 ticks over the live boots; re-seeded on a slice stack, 159 ticks
        // in the first 40 s - the full ~4 Hz action tick) logged
        // "interacting with ... for quest 26595" every 250 ms with no `attacking`
        // line and never touched the quest's own objective. The core states the
        // same thing in the sibling case (item 113's "is not a kill objective of
        // quest ...") - so say it here, once, and move on. A genuine
        // interaction-only objective (the entry *is* one of the quest's MONSTER
        // objectives) keeps the credit branch below untouched.
        // Item 799: a scripted-event row's targets are a proxy for the credit (the Westfall Thugs 42387 credit
        // 42417): one still immune is waited for, never "credited" or reported as interaction_no_credit.
        if (step.HasScriptedEvent())
            return;
        if (questId && !IsQuestObjectiveCreature(questId, target->GetEntry())
            && !IsQuestStarterCreature(questId, target->GetEntry())
            && !IsQuestEnderCreature(questId, target->GetEntry()))
        {
            InteractEv("talk", bot, state, target->GetEntry(), target->GetGUID(), questId, "credits_nothing")
                .Str("kind", "not_an_objective").Str("action", ActionName(step.Action)).Emit();
            FailStep(bot, state, questId, STOP_INTERACTION_NO_CREDIT, "'" + target->GetName() + "' (entry "
                + std::to_string(target->GetEntry()) + ") is not an objective, starter or ender of quest "
                + std::to_string(questId));
            return;
        }

        // ...but a target the bot cannot even *see* is not one of those: an
        // undetectable spawn has to be approached, not credited. `KilledMonsterCredit`
        // on a creature the bot cannot see credits nothing, and this branch returns
        // without advancing the step, so the controller spun here for the step's whole
        // budget - 897 ticks on 'Haiden' and 1 521 on 'Jonah' (every 250 ms, 240 s,
        // roadmap item 113) on Elder Shadowmaw Panther (1713, stealth aura 22766)
        // for quest 26818 while the objective stayed at 0. Walking onto it makes it
        // detectable (stealth is only a range) and the next tick attacks it.
        if (!bot->CanSeeOrDetect(target))
        {
            MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return;
        }

        // The *resolved* entry, not `step.NpcId`: with a counted-kill step that is 0,
        // and `KilledMonsterCredit(0)` credits nothing.
        int32 const totalBefore = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
        bot->KilledMonsterCredit(target->GetEntry(), target->GetGUID());
        {
            int32 const totalAfter = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
            InteractEv("talk", bot, state, target->GetEntry(), target->GetGUID(), questId, totalAfter != totalBefore ? "credited" : "credits_nothing")
                .Str("kind", "interacting").Int("total_from", totalBefore).Int("total_to", totalAfter).Emit();
        }
        if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
        {
            StopCombat(bot, state);
            Advance(bot, state);
        }
        return;
    }

    ApproachUnfoughtObjective(bot, state, target);
}

bool BotQuestMgr::AnnounceQuestAreaTrigger(Player* bot, State& state, uint32 questId)
{
    for (uint32 triggerId : GetQuestAreaTriggers(questId))
    {
        AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(triggerId);
        if (!at || uint32(at->ContinentID) != bot->GetMapId())
            continue;

        if (bot->IsInAreaTrigger(at))
        {
            // Inside: the client stand-in (BotMgr::ReportAreaTriggers) reports the entry,
            // as a client does, and the handler credits the objective. The step waits.
            return true;
        }

        // Walk to a trigger only when it sits at the exploration point the guide
        // itself names. The bound rows cannot be trusted further than that: quest
        // 62's sit ~600 yd away at (x, 0, 0) under the world, and a bot that
        // walked to them died in the mine, 35 yd short.
        if (!state.Route || state.Step >= state.Route->Steps.size())
            continue;

        BotGuideStep const& step = state.Route->Steps[state.Step];
        if (!step.HasCoordinate())
            continue;

        float guideX = 0.0f;
        float guideY = 0.0f;
        float guideZ = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, guideX, guideY, guideZ))
            continue;

        // Compare in 2D: a tunnel trigger's Z sits well below the surface, which
        // is exactly the case that must not be walked to from the entrance.
        float const dx = at->Pos.X - guideX;
        float const dy = at->Pos.Y - guideY;
        if (std::sqrt(dx * dx + dy * dy) > BOT_TRIGGER_AT_POINT_RANGE)
            continue;

        WalkToTarget(bot, state, at->Pos.X, at->Pos.Y, at->Pos.Z);
        return true;
    }

    return false;
}

bool BotQuestMgr::HasIncompleteQuestItemObjective(Player* bot, uint32 questId, uint32 guideItemId) const
{
    // Both halves are needed: an item *of this quest* to use, and an objective to use it on. The
    // interaction-objective test also requires the quest to still be INCOMPLETE, so a FAILED quest
    // no longer keeps the step waiting for an item it can no longer use (TryUseQuestItemOnObjective
    // already refuses that state).
    if (!bot || !questId)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    if (!item || !IsQuestItemForQuest(item, GetItemOnUseSpell(item), quest, guideItemId))
        return false;

    // Item 1021: an item whose spell consumes reagents the bot does not hold yet is not waited for.
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(GetItemOnUseSpell(item), DIFFICULTY_NONE))
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;

    return HasIncompleteInteractionObjective(bot, questId);
}

bool BotQuestMgr::QuestHasActionableStep(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    // The quest's own steps are one contiguous block of the route (the compiled
    // order *is* the guide's), so an unbound interaction line the compiler could
    // not attribute to a quest (`|q` absent) sits inside it. Only a `click` with a
    // gameobject is allowed to count from that neighbourhood: it is the one
    // interaction a quest's own spawn-less objective is delivered by in this data
    // (quest 26736's Kurzen Cage, roadmap item 99/103), while the `talk` steps a
    // block carries between its accept and its turn-in are the ordinary
    // "talk to the giver" lines and credit nothing.
    size_t first = state.Route->Steps.size();
    size_t last = 0;
    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
    {
        if (state.Route->Steps[i].QuestId != questId)
            continue;

        first = std::min(first, i);
        last = std::max(last, i);
    }

    if (first > last)
        return false;

    for (size_t i = first; i <= last; ++i)
    {
        BotGuideStep const& step = state.Route->Steps[i];

        if (!step.QuestId && step.Action == BotGuideAction::Click && step.GameObjectId)
            return true;

        if (step.QuestId != questId)
            continue;

        switch (step.Action)
        {
            // These resolve their own target from the world (a dropper, a spawn
            // grid, a friendly NPC), so the step itself carries all it needs.
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Collect:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                return true;

            // A hint step is only executable when it names where to go or what to
            // interact with: DoHint's own order is NPC, quest item, walk, and with
            // none of the three it can do nothing but advance.
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
                if (step.HasCoordinate() || step.NpcId || step.GameObjectId || step.ItemId)
                    return true;
                break;

            default:
                break;
        }
    }

    return false;
}

bool BotQuestMgr::LaterStepDeliversQuest(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    for (size_t i = size_t(state.Step) + 1; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& later = state.Route->Steps[i];
        if (!later.QuestId && later.Action == BotGuideAction::Click && later.GameObjectId)
            return true;
        if (later.QuestId != questId)
            continue;
        // The quest's turn-in ends its block: nothing after it delivers this quest's event.
        return later.Action != BotGuideAction::TurnIn;
    }

    return false;
}

void BotQuestMgr::DoHint(Player* bot, State& state, BotGuideStep const& step)
{
    // A zone change through the spellcaster object at the step point (a portal): use it the way a client's click
    // does (GameObject::Use casts its spell on the user); the step ends when the zone condition holds.
    if (step.Action == BotGuideAction::Objective)
    {
        if (GameObject* caster = FindStepZoneExitCaster(bot, step))
        {
            if (step.QuestId)
                state.CurrentQuest = step.QuestId;
            if (bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (!caster->IsWithinDistInMap(bot))
            {
                DiagStep(bot, state, "walking to spellcaster '" + caster->GetName() + "' (entry "
                    + std::to_string(caster->GetEntry()) + ") for the step's zone change",
                    std::to_string(uint32(bot->GetDistance(caster))) + " yd away");
                WalkToTarget(bot, state, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
                return;
            }
            uint32 const now = getMSTime();
            if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < 5000)
                return;     // the last use's cast/teleport is still under way
            state.LastPaidGossipMs = now;
            if (bot->isMoving())
                bot->StopMoving();
            InteractEv("use", bot, state, caster->GetEntry(), caster->GetGUID(), step.QuestId, "used").Str("kind", "spellcaster")
                .UInt("spell", caster->GetGOInfo()->spellCaster.spell).Str("why", "zone_change").Emit();
            caster->Use(bot);
            BotReportGameObjectUse(bot, caster);
            return;
        }
    }

    if (step.QuestId)
    {
        state.CurrentQuest = step.QuestId;

        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED)
        {
            DiagStep(bot, state, std::string("objective step's quest is not active (")
                + QuestStatusName(status) + ")");
            Advance(bot, state);
            return;
        }
    }

    // Item 484: the interaction credit an objective step used to make for the preceding `talk`
    // leg (`state.LastInteractNpcId`) is the bound `talk` row's own now (DoBoundTalk): the
    // compiler binds that talk line to its step's `|q` objective and emits no objective row.

    // Interaction objectives are sometimes completed by using the quest item
    // the giver provided (Milly's Fire Extinguisher). Do it before walking to
    // the objective's hint coordinate: the coordinate may itself sit inside a
    // hazard the item is supposed to remove.
    if (step.QuestId && TryUseQuestItemOnObjective(bot, state, step.QuestId, step.ItemId))
        return;

    // A quest-item objective that is still incomplete must not be skipped just
    // because the bot happens to be standing on the hint coordinate. Walk to
    // the coordinate if needed, then keep trying (the watchdog / next item use
    // handles the rest). This is what lets an 8-fire objective finish in one
    // pass instead of one fire per turn-in retry.
    if (step.QuestId && HasIncompleteQuestItemObjective(bot, step.QuestId, step.ItemId))
    {
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                WalkToTarget(bot, state, x, y, z);
        }

        DiagStep(bot, state, "waiting to use the quest item on the remaining objective",
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, step.QuestId)));
        return;
    }

    // A quest whose ITEM objective has no drop source at all - neither a
    // creature nor a gameobject loots the item - can never be credited by
    // hunting. The hunt below resolves its prey from `creature_loot_template` /
    // `gameobject_loot_template`, so with both empty there is nothing for the
    // controller to walk *to*: falling through to the hint handling below walks
    // the step's coordinate for the whole travel budget (`Bot.Questing.TravelTimeout`,
    // 900 s) and is then recorded as `objective_unreachable` - a row that blames
    // the walk for a defect of the data. Record `no_drop_source` and give the
    // quest up for this route pass instead.
    //
    // The give-up is not permanent: `character_bot_route.giveups` restores it only
    // while this row is open (patch 0130), so fixing the data - or a mechanism the
    // runtime does not model (a reward handed out by another turn-in, a spell that
    // creates the item) - gets another attempt on the next route pass.
    if (step.QuestId)
    {
        uint32 itemId = 0;
        if (FindStepHuntItem(bot, step, itemId)
            && GetItemSourceCreatures(itemId).empty() && GetItemSourceGameObjects(itemId).empty())
        {
            std::string const detail = DescribeMissingDropSource(itemId);
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE, detail);
            FailStep(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE,
                "nothing in this world loots item " + std::to_string(itemId) + ": " + detail);
            return;
        }
    }

    // An item objective (e.g. 8x Large Candle for Kobold Candles) is only
    // credited by *looting* the drop, and the compiled `collect` step carries no
    // creature id: Zygor names the mob on a sibling `kill` step, and several
    // guides omit even that. Resolve the drop source from the world database and
    // hunt it exactly like a `kill` step. Item objectives with no known drop
    // source fall through to the hint-coordinate handling below.
    //
    // Item 706: a `collect` of a source item (one the quest hands out and the
    // player turns into the objective item, not an objective itself) hunts the
    // step's own item - the objective item has no loot source, and the gate
    // above would otherwise give the quest up at the step that loots its source.
    if (step.QuestId)
    {
        uint32 itemId = 0;
        if (FindStepHuntItem(bot, step, itemId))
        {
            // Roadmap item 117: the spawns the hunt below empties are remembered
            // for *this* step and *this* item. A different step - or a hunt that
            // moved on to the quest's other item objective once this one filled
            // up - starts a fresh list, so one item's spawns never stand in for
            // the other's.
            if (state.HuntSpawnStep != state.Step || state.HuntSpawnItemId != itemId)
            {
                state.HuntSpawnStep = state.Step;
                state.HuntSpawnItemId = itemId;
                state.HuntEmptiedSpawns.clear();
            }

            // Creatures first: a mob the guide names is the drop source of most
            // item objectives, and killing it is what a player would do.
            std::vector<uint32> const& sources = GetItemSourceCreatures(itemId);
            if (!sources.empty())
            {
                // Item 810: the droppers are the target layer's objectives (it engages them on
                // its decision, from wherever the bot stands); the step walks to them and hunts
                // their spawns.
                if (HandObjectivesToLayer(bot, state, sources, step.QuestId, itemId))
                    return;

                if (Creature* const source = FindNearestOfEntries(bot, sources, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ true))
                {
                    ApproachUnfoughtObjective(bot, state, source);
                    return;
                }

                // A dropper whose spawns are all in a phase the bot does not hold:
                // the ledger explains the stall.
                if (std::string const phasedDetail = DescribePhasedAwayItemSource(bot, itemId); !phasedDetail.empty())
                    RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);

                // A dropper the bot cannot *see* yet is still a dropper. The search
                // above is a visibility-filtered one (`IsValidAttackTarget` ->
                // `CanSeeOrDetect`), so a source whose creature is undetectable from
                // where the bot stands is invisible to it while the spawn list is
                // full: Stranglethorn's Elder Shadowmaw Panther (1713) carries the
                // stealth aura 22766 (`creature_template_addon.auras`), 15 of its 20
                // spawns stand within 250 yd of quest 26818's own guide point, and
                // the step still reported "no creature dropping item 58813 within
                // 250 yd" on every pass until its 240 s budget wrote
                // `objective_no_credit`. Walk to the nearest spawn of a source entry
                // - the same resolution a `kill` step's `MoveToResolved` uses - and
                // the creature is detectable there and the hunt engages it.
                //
                // Roadmap item 117: and *then the next one*. The resolution above is
                // the nearest spawn period, which right after a kill is the spawn the
                // bot is standing on - so the hunt walked the bot back onto it and
                // waited out its respawn (measured live on 1713: one kill per ~130 s
                // against `spawntimesecs` 120, three kills in five minutes) where the
                // entry's other spawns stood 30-60 yd away. The spawn the bot has
                // arrived at without a dropper appearing (its creature killed and
                // respawning, or never spawned) - and the spawn a dropper it looted
                // stood on (`LootKilledTarget`) - is remembered, and the walk moves to
                // the entry's next spawn. The walk destination itself is *not* marked:
                // it stays the nearest un-tried spawn until the bot gets there, which
                // is what keeps `MoveToArriving` from re-pathing every tick.
                bool advance = true;
                while (advance)
                {
                    advance = false;

                    for (uint32 entry : sources)
                    {
                        float spawnX = 0.0f;
                        float spawnY = 0.0f;
                        float spawnZ = 0.0f;
                        if (!FindCreatureSpawnNear(bot->GetMapId(), entry, bot->GetPositionX(), bot->GetPositionY(),
                                spawnX, spawnY, spawnZ, &state))
                            continue;

                        if (bot->GetDistance(spawnX, spawnY, spawnZ) > BOT_ARRIVE_RANGE)
                        {
                            DiagStep(bot, state, "no visible creature dropping item " + std::to_string(itemId)
                                + " within " + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE))
                                + " yd for quest " + std::to_string(step.QuestId)
                                + "; walking to the next spawn of a source entry, ("
                                + std::to_string(int32(spawnX)) + ", " + std::to_string(int32(spawnY))
                                + ") (an undetectable source is only visible inside its own range; "
                                + std::to_string(uint32(state.HuntEmptiedSpawns.size())) + " spawn(s) tried here)");
                            WalkToTarget(bot, state, spawnX, spawnY, spawnZ);
                            return;
                        }

                        // Standing on this spawn and still nothing visible: its
                        // creature is not here, so look at the entry's next one
                        // instead of waiting out this one's respawn.
                        RememberEmptiedHuntSpawnPoint(state, spawnX, spawnY, spawnZ);
                        advance = true;
                    }
                }

                // Every spawn of every source entry has been tried this step, or the
                // table has none: fall back to the guide's own point - where the guide
                // says the droppers are, and where their respawns wander into the
                // visibility search. Deliberately *after* the spawn walk (item 117):
                // insisting on the guide's point first is what fought the spawn
                // approach tick by tick - item 114's own note - and, when the point
                // itself is unreachable, it parked the bot in front of it while the
                // spawns the DB knows stood 30-60 yd away.
                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                DiagStep(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }

            // No creature drops it: the source is a gameobject (item 10958 from
            // Redridge's "Glinting Mud", item 13872 from Elwynn's "Bundle of
            // Wood", 5545 and 26508 in the ledger). Walk to a spawn and loot it
            // the way a client clicks a chest - `StoreLootItem` credits the ITEM
            // objective, so this is the same credit path as the creature hunt.
            if (!GetItemSourceGameObjects(itemId).empty())
            {
                GameObject* source = nullptr;
                if (!state.GameObjectTarget.IsEmpty())
                {
                    source = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
                    if (source && !IsItemSourceGameObject(itemId, source->GetEntry()))
                        source = nullptr;
                    if (source)
                        if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                            source = nullptr;   // already emptied it
                }

                if (!source)
                    source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE);

                if (source)
                {
                    state.GameObjectTarget = source->GetGUID();
                    if (LootQuestGameObject(bot, state, source, step.QuestId, itemId))
                        return;
                    // The gameobject yielded nothing: fall through with the target
                    // cleared, so the next tick finds another spawn of the entry.
                }

                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                // A container whose spawns are all in a phase the bot does not hold
                // cannot be reached by the search: the ledger says so.
                for (uint32 entry : GetItemSourceGameObjects(itemId))
                    if (std::string const phasedDetail = DescribePhasedAway(bot, "gameobject", entry); !phasedDetail.empty())
                    {
                        RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);
                        break;
                    }

                DiagStep(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }
        }
    }

    // A GAMEOBJECT objective ("use the detonator", "loot the mound") is credited
    // by reaching the gameobject it names: 3 078 guide steps / 816 quests were
    // "walk to the hint coordinate and time out" before this. Tried after the
    // quest-item path above, which is the content's own way of doing some of
    // these, and before the AREATRIGGER handling below.
    if (step.QuestId && CreditGameObjectObjective(bot, state, step.QuestId, 0, step.GossipOptionId))
        return;

    // A TALKTO objective ("speak with Wrathion") is credited by talking to the
    // creature it names. Guides walk to these NPCs on a `talk` step, so the step
    // dispatch below credits it too; an objective/complete step that carries the
    // quest credits it here.
    if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId))
        return;

    // Item 981: a creature a script summoned for the bot (no spawn row) whose spell click credits an open MONSTER
    // objective of the step's quest.
    if (CreditSpellClickObjective(bot, state, step))
        return;

    // A MONSTER objective the world never spawns is a *credit placeholder*: there
    // is no creature to hunt, and what credits it instead is an interaction at the
    // step's own point - quest 26209's four "Clue #N obtained" rows are credited by
    // the homeless NPCs the guide tells the player to click, one clue per 2-copper
    // gossip option.
    if (CreditGossipObjective(bot, state, step))
        return;

    // The same spawn-less MONSTER objective can be delivered by an *object*
    // instead: Zygor's step for quest 26736's three "Rescue ..." objectives is
    // `click Kurzen Cage`, and that line is dropped by the route compiler (no
    // gameobject-click verb), so the objective step survives with only its
    // coordinate - which is the cage's own spot. Using the scripted gameobject
    // standing there is what a client's click does.
    if (CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // ... or by a text emote at a creature: quest 58877's "Fealty sworn" is a
    // `/kneel` before The Lich King (the allied death knight starter, item 506).
    if (CreditEmoteDeliveredObjective(bot, state, step))
        return;

    // ... or by standing inside a scripted area trigger at the point: quest 58146's
    // "Teleport to Stormwind" is the Mechagon teleporter's OnUnitEnter (item 616).
    if (EnterObjectiveAreaTrigger(bot, state, step))
        return;

    // An AREATRIGGER objective ("explore the Fargodeep Mine") is credited only
    // when the *client* reports entering the trigger the quest is bound to
    // (CMSG_AREA_TRIGGER). A socket-less bot never sends that
    // packet, so the objective stayed at zero: the step advanced, and its turn-in
    // then looped between rewind and retry forever, wedging the whole Goldshire
    // chain behind it.
    //
    // The client stand-in (BotMgr::ReportAreaTriggers) sends that packet for every
    // trigger the bot walks into, whatever it is doing, so this step only gets the
    // bot there: into a bound trigger near the guide's point, else to the point
    // itself, and waits for the objective. Nothing here credits it.
    if (step.QuestId && NeedsExplorationCredit(bot, step.QuestId))
    {
        if (AnnounceQuestAreaTrigger(bot, state, step.QuestId))
            return;

        // Walk the guide's own point first: that is where Zygor says to go for
        // this objective, and unlike the bound triggers it is on the surface.
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                WalkToTarget(bot, state, x, y, z);
                return;
            }
        }

        std::string detail;
        for (uint32 triggerId : GetQuestAreaTriggers(step.QuestId))
            detail += (detail.empty() ? "" : "; ") + DescribeAreaTrigger(sAreaTriggerStore.LookupEntry(triggerId));
        if (!detail.empty())
        {
            // Bound rows exist, but the bot stands at the guide point and inside none of
            // them (none sits within reach of the point): a data defect. Nothing credits
            // the objective without the client packet, so it is reported, not credited.
            RecordProblem(bot, state, step.QuestId, PROBLEM_AREATRIGGER_STALE, detail);
            DiagStep(bot, state, "at the guide point, outside every bound trigger: the exploration is not credited", detail);
            return;
        }
    }

    if (step.HasCoordinate())
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool atPoint = false;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            DiagStep(bot, state, "objective coordinate could not be resolved");
        else if (WithinStepArriveRadius(bot, step, x, y, z))
        {
            atPoint = true;
            DiagStep(bot, state, "objective hint reached within the guide's arrive radius",
                Trinity::StringFormat("{:.1f} yd (2D) of {:.0f}", bot->GetExactDist2d(x, y), step.ArriveRadius));
        }
        else if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE || BotTravelMgr::InAir(bot))
        {
            WalkToTarget(bot, state, x, y, z);   // item 1059: the point is reached on the ground
            return;
        }
        else
        {
            atPoint = true;
            if (!step.QuestId || !AwaitsQuestCompletionEvent(bot, step.QuestId))
                DiagStep(bot, state, "objective hint reached, nothing left to credit");
        }

        // Item 1008: a quest completed by an event (QUEST_FLAGS_COMPLETION_EVENT / COMPLETION_AREA_TRIGGER) whose
        // objectives are all done - quest 26290 has none - is credited by what happens at the point: trigger 5994's
        // scene on Mortwake's Tower casts its credit spell some 55 s after the bot steps in. Advancing would put the
        // bot on the turn-in with the quest incomplete (objective_no_credit); it waits at the point instead, bounded
        // by the step's interaction budget (Bot.Questing.ObjectiveTimeout). DoHint's status check above advances it
        // once the quest is complete.
        // A later step of the same quest (12687's `use`, 13562's `click`, 27261's `kill`) delivers the event
        // instead: the step advances to it, as before.
        if (atPoint && step.QuestId && AwaitsQuestCompletionEvent(bot, step.QuestId)
            && !LaterStepDeliversQuest(state, step.QuestId))
        {
            DiagStep(bot, state, "at the point, waiting for the quest's completion event",
                "quest " + std::to_string(step.QuestId) + " incomplete, no objective left");
            return;
        }
    }
    else
    {
        DiagStep(bot, state, "objective step without a coordinate, no usable quest item and no matching NPC");

        // ... unless that is *all* this quest's route gives the controller. The
        // guide's own line for such a quest is an interaction the compiler did not
        // carry: Zygor's `Begin the Mind Vision |invehicle` (quest 26773) is the
        // shape - the `|invehicle` marker is on a sibling line the compiler maps to
        // an `objective` step of its own (with no `|q`), so the step the bot lands
        // on names the quest's objective and carries no coordinate, no NPC, no
        // gameobject and no item. Walking the route to its turn-in and rewinding
        // three times (three `Bot.Questing.TurnInTimeout` budgets, 9 minutes at the
        // default) cannot change that: the rewind target is this same no-op step.
        // Record *that* instead of an objective failure, and give the quest up now.
        if (step.QuestId && !QuestHasActionableStep(state, step.QuestId))
        {
            std::string const undeliverable = DescribeUndeliverableObjectives(bot, step.QuestId);
            if (!undeliverable.empty())
            {
                std::string const detail = "the step this quest's objective lands on is an objective with no"
                    " coordinate, no NPC, no gameobject and no item, so the controller never runs it (the"
                    " guide's own line for it is an interaction the compiled route does not carry - Zygor's"
                    " `|invehicle` vehicle/scene step is the shape); " + undeliverable;

                RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                return;
            }
        }
    }

    // The controller has nothing left to try at this step. If the quest still has
    // an incomplete objective whose *type* it cannot credit at all (a GAMEOBJECT
    // without a usable quest item, CRITERIA_TREE, PROGRESS_BAR), that is a
    // structural defect - and this is exactly where such a step used to vanish
    // silently, because the controller just advances. A quest whose remaining
    // objectives are of handleable types (MONSTER, ITEM, AREATRIGGER, ...) is not
    // recorded: "hint reached, nothing left to credit" is normal for those.
    if (step.QuestId)
    {
        std::string const unhandled = DescribeUnhandledObjectives(bot, step.QuestId);
        if (!unhandled.empty())
        {
            // Item 775: an objective no handler can credit is a defect - stop, not skip.
            RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            return;
        }
    }

    // The hint was reached and its quest's remaining objectives are of handled types: the
    // steps that credit them follow (a normal advance).
    Advance(bot, state);
}

void BotQuestMgr::DoHome(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool const havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);

    // A repeated `home <inn>`: already bound near this point.
    if (havePoint && bot->m_homebind.GetMapId() == bot->GetMapId() && bot->m_homebind.GetExactDist(x, y, z) <= 50.0f)
    {
        DiagStep(bot, state, "hearthstone already bound within 50 yd of the home step point");
        Advance(bot, state);
        return;
    }

    // The innkeeper is searched around the step point (walk there when it is not loaded).
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    constexpr float INN_RANGE = 30.0f;
    Creature* inn = nullptr;
    float best = 0.0f;
    auto consider = [&](Creature* c)
    {
        float const d = c->GetExactDist(px, py, pz);
        if (d <= INN_RANGE && (!inn || d < best))
        {
            inn = c;
            best = d;
        }
    };

    std::list<Creature*> nearby;
    if (step.NpcId)
    {
        FindCreatureOptions opts;
        opts.CreatureId = step.NpcId;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            consider(c);
    }
    if (!inn)
    {
        nearby.clear();
        FindCreatureOptions opts;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (c->HasNpcFlag(UNIT_NPC_FLAG_INNKEEPER))
                consider(c);
    }

    if (!inn)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            DiagStep(bot, state, "walking to the innkeeper point for a home step",
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }
        DiagStep(bot, state, "no innkeeper (entry " + std::to_string(step.NpcId) + " or any) within 30 yd of the home step point");
        FailStep(bot, state, 0, STOP_HOME_NO_INNKEEPER, "no innkeeper (entry " + std::to_string(step.NpcId)
            + " or any) within 30 yd of the home step point");
        return;
    }

    if (bot->GetDistance(inn) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to innkeeper '" + inn->GetName() + "' (entry "
            + std::to_string(inn->GetEntry()) + ") to bind", std::to_string(uint32(bot->GetDistance(inn))) + " yd away");
        WalkToTarget(bot, state, inn->GetPositionX(), inn->GetPositionY(), inn->GetPositionZ());
        return;
    }

    bot->GetSession()->SendBindPoint(inn);

    if (bot->m_homebind.GetMapId() == inn->GetMapId() && bot->m_homebind.GetExactDist(inn) <= 50.0f)
        GuideEv("interact", "use", bot, state).UInt("entry", inn->GetEntry()).Str("guid", inn->GetGUID().ToString()).UInt("quest", 0)
            .Str("result", "bound_hearthstone").Str("kind", "inn").UInt("home_map", bot->m_homebind.GetMapId())
            .Real("home_x", bot->m_homebind.GetPositionX()).Real("home_y", bot->m_homebind.GetPositionY())
            .Real("home_z", bot->m_homebind.GetPositionZ()).Emit();
    else
        DiagStep(bot, state, "bind at '" + inn->GetName() + "' did not move the homebind (instance map or refused)");
    Advance(bot, state);
}

void BotQuestMgr::DoBuy(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const itemId = step.ItemId;
    uint32 const vendorEntry = step.NpcId;
    uint32 const questId = step.QuestId;

    // One outcome: a structured event, then the route moves on (never FailStep).
    auto skip = [&](char const* reason)
    {
        BotEvent("Guide", "buy", reason).Bot(bot).UInt("item_id", itemId).UInt("vendor", vendorEntry)
            .UInt("quest_id", questId).UInt("count", 0).UInt("copper", 0).Emit();
        Advance(bot, state);
    };

    if (!vendorEntry || !itemId)
        return skip("no_vendor");

    // Want: the objective's amount (the row's 1-based ObjectiveIndex, as everywhere else) less what the bot holds.
    int64 required = 1;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId)
                required = objective.Amount;
        }
    int64 const want = required - int64(bot->GetItemCount(itemId));
    if (want <= 0)
    {
        DiagStep(bot, state, "buy step: the bot already holds the item");
        Advance(bot, state);
        return;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool const havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    constexpr float VENDOR_RANGE = 30.0f;
    Creature* vendor = nullptr;
    {
        std::list<Creature*> nearby;
        FindCreatureOptions opts;
        opts.CreatureId = vendorEntry;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (c->GetExactDist(px, py, pz) <= VENDOR_RANGE && (!vendor || c->GetExactDist(px, py, pz) < vendor->GetExactDist(px, py, pz)))
                vendor = c;
    }

    if (!vendor)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            DiagStep(bot, state, "walking to the vendor point for a buy step", std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }
        return skip("no_vendor");
    }

    if (bot->GetDistance(vendor) > BOT_INTERACT_RANGE)
    {
        DiagStep(bot, state, "walking to vendor '" + vendor->GetName() + "' (entry " + std::to_string(vendorEntry) + ") to buy",
            std::to_string(uint32(bot->GetDistance(vendor))) + " yd away");
        WalkToTarget(bot, state, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ());
        return;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    VendorItemData const* vItems = vendor->GetVendorItems();
    uint32 index = 0;
    VendorItem const* vItem = nullptr;
    if (vItems)
        for (uint32 i = 0; i < vItems->GetItemCount(); ++i)
            if (VendorItem const* candidate = vItems->GetItem(i); candidate && candidate->item == itemId && candidate->Type == ITEM_VENDOR_TYPE_ITEM)
            {
                vItem = candidate;
                index = i;
                break;
            }
    if (!proto || !vItem)
        return skip("not_sold");
    if (vItem->ExtendedCost)
        return skip("extended_cost");

    // The price TC charges (Player::BuyItemFromVendorSlot): base per item x count, reputation discount, aura modifier.
    uint32 const stack = std::max<uint32>(1, proto->GetBuyCount());
    auto priceOf = [&](uint32 count) -> uint64
    {
        uint64 basePrice = proto->GetBuyPrice();
        if (!basePrice)
            return 0;
        uint64 price = uint64(double(basePrice) / stack * count);
        price = uint64(floor(price * bot->GetReputationPriceDiscount(vendor)));
        price = std::max(uint64(1), price);
        if (float priceMod = bot->GetTotalAuraModifier(SPELL_AURA_MOD_VENDOR_ITEMS_PRICES))
            price -= CalculatePct(price, priceMod);
        return price;
    };
    uint32 const chunks = uint32((want + stack - 1) / stack);
    uint64 const need = priceOf(stack) * chunks;
    if (bot->GetMoney() < need)
        return skip("could_not_afford");

    uint64 const moneyBefore = bot->GetMoney();
    uint32 bought = 0;
    for (uint32 i = 0; i < chunks; ++i)
    {
        // The return value is "limited stock" (maxcount != 0), not success: the purchase is the item count that grew.
        uint32 const heldBefore = bot->GetItemCount(itemId);
        bot->BuyItemFromVendorSlot(vendor->GetGUID(), index, itemId, stack, NULL_BAG, NULL_SLOT);
        uint32 const heldAfter = bot->GetItemCount(itemId);
        if (heldAfter <= heldBefore)
            break;
        bought += heldAfter - heldBefore;
    }
    uint64 const spent = moneyBefore - bot->GetMoney();
    if (!bought)
        return skip("buy_refused");

    BotEvent("Guide", "buy", "bought").Bot(bot).UInt("item_id", itemId).UInt("vendor", vendorEntry)
        .UInt("quest_id", questId).UInt("count", bought).UInt("copper", spent).Emit();
    Advance(bot, state);
}

void BotQuestMgr::DoClick(Player* bot, State& state, BotGuideStep const& step)
{
    // A `click` step carries the gameobject Zygor's line clicks (`click Kurzen
    // Cage##4154` -> 204828, roadmap item 103). Without one - a hand-written row, or
    // a route compiled before the click was carried - the step keeps the meaning the
    // line had then: an objective step walking to its own point.
    if (!step.GameObjectId)
    {
        DoHint(bot, state, step);
        return;
    }

    // Item 916: a click line naming several `##ids` clicks the nearest spawned one of them.
    if (step.TargetIds.size() > 1)
    {
        GameObject* nearest = nullptr;
        for (uint32 entry : step.TargetIds)
            if (GameObject* go = bot->FindNearestGameObject(entry, BOT_GAMEOBJECT_SEARCH_RANGE, true))
                if (!nearest || bot->GetDistance(go) < bot->GetDistance(nearest))
                    nearest = go;
        BotGuideStep single = step;
        single.TargetIds.clear();
        if (nearest)
            single.GameObjectId = nearest->GetEntry();
        DoClick(bot, state, single);
        return;
    }

    // An entry the world does not have is neither walkable nor usable, so the step
    // is skipped *with a reason* rather than walked (or held) forever: this is what
    // the 333 stale ids of the guide's own `click` lines hit when the compiler could
    // not resolve them (a compile without the world DB), and what a row naming an
    // object this data never had hits.
    if (!sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
    {
        InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "no_such_gameobject").Emit();
        FailStep(bot, state, step.QuestId, STOP_CLICK_NO_GAMEOBJECT, "the gameobject the click names (entry "
            + std::to_string(step.GameObjectId) + ") has no gameobject_template");
        return;
    }

    // The guide names one entry for objects a player tells apart only by place: Mardum's three Legion Gateway
    // Activators are 241751 (Ashtongue), 241756 (Coilskar) and 241757 (Shivarra), and every click line names 241757.
    // A player clicks the object in front of them: when no object of the named entry is in reach but one of the
    // same name and type is, the step clicks that one.
    if (GameObjectTemplate const* named = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
        named && !bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true))
    {
        std::list<GameObject*> candidates;
        FindGameObjectOptions options;
        options.GameObjectType = GameobjectTypes(named->type);
        bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, options);
        GameObject* alias = nullptr;
        for (GameObject* candidate : candidates)
            if (candidate->GetEntry() != step.GameObjectId && candidate->GetGOInfo()->name == named->name
                && (!alias || bot->GetDistance(candidate) < bot->GetDistance(alias)))
                alias = candidate;
        if (alias)
        {
            if (state.GameObjectTarget != alias->GetGUID())
                InteractEv("click", bot, state, alias->GetEntry(), alias->GetGUID(), step.QuestId, "substituted_same_name")
                    .UInt("wanted_entry", step.GameObjectId).Emit();
            BotGuideStep aliased = step;
            aliased.GameObjectId = alias->GetEntry();
            DoClick(bot, state, aliased);
            return;
        }
    }

    if (step.QuestId)
        state.CurrentQuest = step.QuestId;

    // Where the object is: the step's own point first (the compiler copies it from
    // the guide block the click line belongs to), else the object's own spawn from
    // `world.gameobject`.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    if (!havePoint)
        havePoint = FindGameObjectSpawn(bot, step.GameObjectId, x, y, z);

    // A live instance of the named object, kept across ticks like every other
    // target. The search is the same one the objective paths use, so the object
    // cannot be missed just because the walk stopped a few yards short.
    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && go->GetEntry() != step.GameObjectId)
            go = nullptr;
    }

    // A click whose lock key spell is in flight, or whose effect's credit is still on
    // its way (the summoned citizen walking to its stalker): hold still - a walk would
    // interrupt the cast - and let the credit land before the next click.
    uint32 const nowMs = getMSTime();
    if (state.ClickCastStep == state.Step)
    {
        if (bot->IsNonMeleeSpellCast(false))
            return;

        if (getMSTimeDiff(state.ClickCastMs, nowMs) < BOT_CLICK_CREDIT_WAIT_MS
            && GetQuestObjectiveTotal(bot, step.QuestId) == state.ClickCastBefore)
            return;

        if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "lock_key_finished")
                .Int("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Emit();
            Advance(bot, state);
            return;
        }
    }

    if (!go)
        go = bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true);

    // An object opened by its lock key spell is clicked once per instance until it
    // resets (a Merchant Square Door stays open for its autoClose time): take the
    // nearest instance that is still closed, so a quest needing several clicks walks
    // from door to door instead of re-casting at an open one.
    if (go && go->GetGoState() != GO_STATE_READY && GetLockKeySpell(go))
    {
        std::list<GameObject*> instances;
        bot->GetGameObjectListWithEntryInGrid(instances, step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE);
        GameObject* ready = nullptr;
        for (GameObject* candidate : instances)
            if (candidate->isSpawned() && candidate->GetGoState() == GO_STATE_READY && bot->InSamePhase(candidate)
                && (!ready || bot->GetDistance(candidate) < bot->GetDistance(ready)))
                ready = candidate;
        if (ready)
            go = ready;
    }

    if (!go)
    {
        // Nothing of that entry is in the bot's grid yet. Walk to where the guide -
        // or the spawn table - says it is, and look again from there - once: a bot that
        // already stood there and found nothing keeps the hint fallback below (it walks
        // to a loot source of the objective's item, say), instead of being pulled back
        // to the empty point every other tick (Worgen Starter's Supply Crate 234563 for
        // quest 14094, whose real crates are 195306 spawns 20 yd off the point).
        if (havePoint && state.ClickAbsentStep != state.Step && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            DiagStep(bot, state, "walking to gameobject " + std::to_string(step.GameObjectId)
                + " for quest " + std::to_string(step.QuestId),
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }

        // The bot is where the object should be and it is not there: it is spawned
        // in another phase, is created dynamically by a script the world data does
        // not carry, or this map simply has none. Fall back to the step's own hint
        // handling - which is what the runtime did with this line before the click
        // was compiled - instead of holding the step on an object that is not here.
        // What the search could not see: an instance hidden by phase or not spawned, or none in the grid at all.
        std::string seen = "none in the grid even ignoring phases";
        FindGameObjectOptions anyPhase;
        anyPhase.GameObjectId = step.GameObjectId;
        anyPhase.IgnorePhases = true;
        if (GameObject const* hidden = bot->FindNearestGameObjectWithOptions(BOT_GAMEOBJECT_SEARCH_RANGE, anyPhase))
            seen = "an instance " + std::to_string(uint32(bot->GetDistance(hidden))) + " yd away, spawned "
                + (hidden->isSpawned() ? "yes" : "no") + ", in the bot's phase " + (bot->InSamePhase(hidden) ? "yes" : "no")
                + ", its phases [" + PhasingHandler::FormatPhases(hidden->GetPhaseShift()) + "], the bot's ["
                + PhasingHandler::FormatPhases(bot->GetPhaseShift()) + "]";
        DiagStep(bot, state, "no gameobject " + std::to_string(step.GameObjectId)
            + " within " + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd of the guide point for quest "
            + std::to_string(step.QuestId) + " (`click` step's object is not spawned here)", seen);
        state.ClickAbsentStep = state.Step;
        DoHint(bot, state, step);
        return;
    }

    // In range by the core's own rule for a click (the object's display box expanded
    // by its type's interaction distance), not a fixed radius from its origin.
    if (!go->IsWithinDistInMap(bot))
    {
        DiagStep(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to click for quest " + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return;
    }

    state.GameObjectTarget = go->GetGUID();

    // The two credit paths a spawn-less-objective step already takes, aimed at the
    // object the guide names: the quest's own GAMEOBJECT objective (the object's
    // `Use`, then `Player::KillCreditGO` - roadmap item 40's path), and then the
    // spawn-less MONSTER objective the object *delivers* (item 99's path, which needs
    // no script now that the entry is known).
    if (step.QuestId && CreditGameObjectObjective(bot, state, step.QuestId, step.GameObjectId, step.GossipOptionId))
        return;

    if (step.QuestId && CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // A locked object whose lock names a key spell: a client's click casts that spell at
    // the object (CMSG_CAST_SPELL; Spell::EffectOpenLock then calls GameObject::Use), and
    // the spell's own effects are what the quest credits - Knocking (67869) at a Merchant
    // Square Door summons a Frightened Citizen whose walk to the evacuation stalker
    // credits quest 14098. `Use` alone skips the spell. While the step's quest is
    // incomplete the step holds and clicks the next closed instance after each credit.
    if (SpellInfo const* keySpell = GetLockKeySpell(go))
    {
        bool const questOpen = step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;

        if (go->GetGoState() != GO_STATE_READY)
        {
            DiagStep(bot, state, "waiting for gameobject '" + go->GetName() + "' (entry "
                + std::to_string(go->GetEntry()) + ") to close before casting its lock key spell "
                + std::to_string(keySpell->Id));
            return;
        }

        // The key spell has a cast time and the core refuses it while moving
        // (SPELL_FAILED_MOVING): the walk that brought the bot into range stops first,
        // and the cast goes out on the next tick from a standstill, as a player's would.
        if (bot->isMoving())
        {
            bot->StopMoving();
            return;
        }

        int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
        SpellCastResult const result = bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs());
        if (result == SPELL_CAST_OK)
            BotReportGameObjectUse(bot, go);
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, result == SPELL_CAST_OK ? "cast_started" : "cast_refused")
            .Str("kind", "lock_key").UInt("spell", keySpell->Id).UInt("cast_result", uint32(result)).Int("total_from", before).Emit();
        if (result == SPELL_CAST_OK)
        {
            if (questOpen)
            {
                state.ClickCastStep = state.Step;
                state.ClickCastMs = nowMs;
                state.ClickCastBefore = before;
            }
            else
                Advance(bot, state);
            return;
        }
        // Refused: fall through to the plain use below, which advances the step.
    }

    // A chest whose loot holds the item of one of the step's quest's ITEM objectives
    // ("click Melithar's Stolen Bag" for quest 28715's five Stolen Bags 46700): a
    // client's click opens the loot window and takes the item, so the step loots it
    // through the same path as the item hunt (`LootQuestGameObject`: Use, the loot
    // view, StoreLootItem, release) instead of a bare `Use` that leaves the loot
    // unread. The step holds while the objective is short - each emptied spawn
    // despawns and the next tick takes the nearest one this bot has not emptied - and
    // advances once every such objective is full; a plain `Use` and `Advance` would
    // re-click the same spawn forever on a bound one-row group.
    if (step.QuestId && bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        uint32 lootItem = 0;
        bool sourced = false;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
            {
                if (objective.Type != QUEST_OBJECTIVE_ITEM || !IsItemSourceGameObject(uint32(objective.ObjectID), go->GetEntry()))
                    continue;
                sourced = true;
                if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                {
                    lootItem = uint32(objective.ObjectID);
                    break;
                }
            }

        if (sourced && !lootItem)
        {
            state.EvDoneWhy = "item_objectives_full";
            Advance(bot, state);
            return;
        }

        if (lootItem)
        {
            GameObject* source = go;
            if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                source = FindItemSourceGameObject(bot, lootItem, BOT_QUEST_ITEM_SEARCH_RANGE);   // emptied: the next spawn

            if (source)
            {
                state.GameObjectTarget = source->GetGUID();
                if (LootQuestGameObject(bot, state, source, step.QuestId, lootItem))
                {
                    // The loot that fills the quest closes the step it was taken for (as
                    // DoKill does for its last kill), rather than leaving it to be skipped
                    // as satisfied on the next tick.
                    if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE)
                    {
                        state.EvDoneWhy = "objectives_complete";
                        Advance(bot, state);
                    }
                    return;   // looted, or walking to it; the next tick re-reads the objective
                }
            }

            // No spawn in reach this bot has not emptied, or the chest yielded nothing:
            // hold the step (the target is cleared, so the next tick searches again) and
            // leave a credit that never comes to the quest's own give-up path.
            DiagStep(bot, state, "no lootable gameobject yielding item " + std::to_string(lootItem)
                + " of quest " + std::to_string(step.QuestId) + " for click step on entry "
                + std::to_string(step.GameObjectId));
            return;
        }
    }

    // Nothing credited. Either the step is a navigation click with no quest of its
    // own (Zygor uses the line for a mail box, a waygate, a soulwell), or the quest's
    // objectives are ones no path could move. Use the object - the step *is* the
    // click - and move on: a credit nothing can deliver is the quest's own give-up
    // path's business (`objective_no_credit`), and holding the step only delays it.
    InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, step.QuestId ? "used_no_credit" : "used").Str("kind", "plain_use").Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    Advance(bot, state);
}

namespace
{
    bool VehicleRunsOwnPath(Creature const* vehicle);

    /// Item 1069: \a vehicle is the one the step's scene item summoned for \a bot (the Incense Burner's 79586 summons
    /// Vision of the Past 42693 and seats its caster): its script runs the scene and sets the bot down. Neither driven
    /// nor left; the step's own action (UseSceneItem) holds the seat and its budget.
    bool IsSceneItemVehicle(Player const* bot, Unit const* vehicle, bool sceneUsedThisStep)
    {
        return sceneUsedThisStep && vehicle && vehicle->IsSummon() && vehicle->ToTempSummon()->GetSummonerGUID() == bot->GetGUID();
    }
}

bool BotQuestMgr::DriveControlledVehicle(Player* bot, State& state, BotGuideStep const& step)
{
    Unit* const vehicle = bot->GetVehicleBase();
    uint32 const rideQuest = step.QuestId ? step.QuestId : state.CurrentQuest;

    // Item 886: the weapon memory ends with the seat.
    if (!state.WeaponVehicle.IsEmpty() && (!vehicle || vehicle->GetGUID() != state.WeaponVehicle))
        state.WeaponVehicle.Clear();

    // Item 942: a carried ride has ended (the script set the bot down): one event with where it landed.
    if (!state.CarriedRideSeat.IsEmpty() && (!vehicle || vehicle->GetGUID() != state.CarriedRideSeat))
    {
        InteractEv("ride", bot, state, state.CarriedRideEntry, state.CarriedRideSeat, rideQuest, "set_down")
            .UInt("root_entry", state.CarriedRideRootEntry).Emit();
        state.CarriedRideSeat.Clear();
        state.CarriedRideEntry = 0;
        state.CarriedRideRootEntry = 0;
        BotSteer::Forget(bot->GetGUID());
        state.SetDownWatchUntilMs = getMSTime() + 45000;
        state.SetDownWatchLastMs = 0;
    }

    // Item 942: the bot sits in a vehicle that is itself a passenger (24438: seat 1 of the caravan 44928, which rides
    // in seat 2 of the Stagecoach Harness 43336). Such a vehicle cannot move on its own, whether or not the seat charms
    // it: the vehicle at the root of the chain carries the bot. The next step (talk to Liam at the road's end) opened
    // a 912 yd walk trip with a steer leg every tick for the whole ride. The bot holds, seated, until it is set down.
    if (Unit* const carrier = vehicle ? vehicle->GetVehicleBase() : nullptr)
    {
        Unit* root = carrier;
        while (root->GetVehicleBase())
            root = root->GetVehicleBase();
        {
            if (state.CarriedRideSeat != vehicle->GetGUID())
            {
                state.CarriedRideSeat = vehicle->GetGUID();
                state.CarriedRideEntry = vehicle->GetEntry();
                state.CarriedRideRootEntry = root->GetEntry();
                InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), rideQuest, "seated")
                    .UInt("root_entry", root->GetEntry()).Emit();
                // A trip the step opened before the bot was seated is not walked: the ride ends it, and the step plans
                // afresh from where the bot is set down.
                CloseTripEvent(bot, state, "carried", "seated in entry " + std::to_string(vehicle->GetEntry()));
                ClearTravelPlan(state);
                // The trip's last walk leg (issued the tick before the seat: 24438's router leg toward the manor gate)
                // stays in the active slot under the ride and resumes after the exit spline, re-pathing to that stale
                // point - and the steer, seeing a point move running to the same target, issues no new leg: the bot
                // ran ~250 yd back up the road for ~40 s. The ride ends the walk and its steering state.
                if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
                    bot->GetMotionMaster()->Remove(POINT_MOTION_TYPE, MOTION_SLOT_ACTIVE);
                BotSteer::Forget(bot->GetGUID());
            }
            DiagStep(bot, state, "carried by '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry()) + ") on '"
                + root->GetName() + "' (entry " + std::to_string(root->GetEntry()) + "); holding seated",
                "at (" + std::to_string(int32(root->GetPositionX())) + ", " + std::to_string(int32(root->GetPositionY())) + ")");
            if (!root->movespline->Finalized() || root->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
                RefreshStepBudget(state, getMSTime());
            return true;
        }
    }

    if (!vehicle || vehicle->GetCharmerGUID() != bot->GetGUID())
        return false;

    // Item 1069: the vehicle the step's scene item summoned for the bot (the Incense Burner's 79586 summons Vision of the
    // Past 42693 and seats its caster) runs the scene: it is neither driven to the step's point nor left. The step's own
    // action holds the seat (UseSceneItem refreshes the budget while the bot rides) until the scene sets the bot down.
    // Driven, the vision was carried back toward the entrance once its path ended and the use step's 30 s ran out seated.
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    // Item 804: a quest vehicle whose own spells serve the step's quest's open MONSTER objective
    // (the Overloaded Harvest Golem 42601's Reaping Blows at Energized Harvest Reapers 42342 for
    // 26257) is the step's weapon: drive it to the targets and cast, instead of riding it to the
    // step's point and leaving it - leaving despawns such a vehicle and the objective with it.
    // With no target in its area yet it is driven to the step's point and held there, seated.
    // Item 705: a vehicle whose own script runs a path (Crowley's Horse 35231: path 35231, eject at node 33) carries
    // the bot: no movement is issued to it and the bot does not leave it - the script's eject ends the ride. Its
    // spells are still the bot's part.
    if (Creature* const scripted = vehicle->ToCreature(); scripted && VehicleRunsOwnPath(scripted))
    {
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        // Item 946: asked with no quest too - the ride's attackers are its spells' targets whatever the step.
        VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, scripted, /*drive*/ false);
        if (engage != VehicleEngage::Cast)
            DiagStep(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                + ") on its own path; no target in its spell's range", "at (" + std::to_string(int32(vehicle->GetPositionX()))
                + ", " + std::to_string(int32(vehicle->GetPositionY())) + ")");
        // The ride is the step's progress while the vehicle moves (the next step - the turn-in at the path's end - timed
        // out on the horse and the relog took the bot off it at node 18); a vehicle that stands still lets the budget run.
        if (!vehicle->movespline->Finalized() || vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
            RefreshStepBudget(state, getMSTime());
        return true;
    }

    bool holdSeated = false;
    if (Creature* const quested = vehicle->ToCreature())
    {
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        VehicleEngage const engage = questId ? EngageFromQuestVehicle(bot, state, questId, quested, /*drive*/ true) : VehicleEngage::None;
        if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
            return true;
        holdSeated = engage == VehicleEngage::Waiting;
        // Item 886: a used weapon whose spells serve no open objective any more is left at once, not driven to the
        // step's point (the golem 42601 despawns on leaving its area and the turn-in step times out). An airborne one
        // (Wyrmrest Vanquisher 27996, Wintergarde Gryphon 27258) is still driven to the step's point and left there:
        // leaving it in the air drops the bot.
        if (engage == VehicleEngage::None && state.WeaponVehicle == vehicle->GetGUID() && !vehicle->IsFlying())
        {
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "spells_serve_no_open_objective").Emit();
            state.HasMoveTarget = false;
            state.WeaponVehicle.Clear();
            bot->ExitVehicle();
            return true;
        }
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        && vehicle->GetMapId() == bot->GetMapId() && vehicle->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 2.0f)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - x) > 1.0f || std::fabs(state.MoveY - y) > 1.0f
            || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = x;
            state.MoveY = y;
            state.MoveZ = z;
            vehicle->GetMotionMaster()->MovePoint(0, x, y, z, true);
            DiagStep(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry "
                + std::to_string(vehicle->GetEntry()) + ") to the step's point",
                std::to_string(uint32(vehicle->GetDistance(x, y, z))) + " yd away");
        }
        return true;
    }

    if (holdSeated)
    {
        DiagStep(bot, state, "holding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + "): its spells serve an open objective with no target in its area yet");
        return true;
    }

    InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left")
        .Str("why", step.HasCoordinate() ? "arrived_at_point" : "no_point_to_drive_to").Emit();
    state.HasMoveTarget = false;
    bot->ExitVehicle();
    return true;
}

bool BotQuestMgr::DriveVehicleLeg(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
    {
        if (Unit* const ride = bot->GetVehicleBase())
        {
            // Item 946: the quest is done but the ride is not: the vehicle's spells still answer what attacks it.
            if (Creature* const rideCreature = ride->ToCreature())
                if (CastVehicleSpellAtAttackers(bot, state, questId, rideCreature))
                {
                    RefreshStepBudget(state, getMSTime());
                    return true;
                }
            DiagStep(bot, state, "riding a quest vehicle whose quest " + std::to_string(questId) + " is done; waiting for the ride to end");
            if (!ride->movespline->Finalized() || ride->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
                RefreshStepBudget(state, getMSTime());
            return true;
        }
        return false;
    }

    // A launch in flight (a trajectory spell cast from the vehicle: the seat change, the eject, then the jump to the
    // aimed point a few seconds later): the bot neither re-boards the launcher nor stops the jump.
    if (state.VehicleLaunchMs && getMSTimeDiff(state.VehicleLaunchMs, getMSTime()) < BOT_VEHICLE_LAUNCH_HOLD_MS)
    {
        DiagStep(bot, state, "launched from a quest vehicle for quest " + std::to_string(questId) + "; holding for the landing");
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // Item 904: the unseated-click count is per step attempt; a seat resets it.
    if (state.RideClickRoute != state.Route || state.RideClickStep != state.Step || state.RideClickAttempt != state.EvAttemptId)
    {
        state.RideClickRoute = state.Route;
        state.RideClickStep = state.Step;
        state.RideClickAttempt = state.EvAttemptId;
        state.RideClickCount = 0;
        state.RideClickOutcome.clear();
    }

    Unit* const seatedOn = bot->GetVehicleBase();
    if (!seatedOn)
        state.RideSeatedVehicle.Clear();

    // Seated (or boarding): the ride is the vehicle's; its spells are the bot's part.
    if (seatedOn || bot->HasAuraType(SPELL_AURA_CONTROL_VEHICLE))
    {
        if (seatedOn && state.RideSeatedVehicle != seatedOn->GetGUID())
        {
            state.RideSeatedVehicle = seatedOn->GetGUID();
            InteractEv("ride", bot, state, seatedOn->GetEntry(), seatedOn->GetGUID(), questId, "seated").Int("seat", int32(bot->GetTransSeat()))
                .UInt("clicks", state.RideClickCount).Emit();
        }
        state.RideClickCount = 0;
        state.RideClickOutcome.clear();
        UseQuestVehicleSpell(bot, state, questId);
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // Not seated yet: the nearest creature the bot may spellclick, the last talked-to
    // NPC's entry first (the guide's `talk` line before an `|invehicle` leg names it).
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, 0, 30.0f);
    Creature* best = nullptr;
    uint32 bestSpell = 0;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(creature))
            continue;

        uint32 clickSpell = 0;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
            if (info.IsFitToRequirements(bot, creature)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
            {
                clickSpell = info.spellId;
                break;
            }
        if (!clickSpell)
            continue;

        bool const named = creature->GetEntry() == state.LastInteractNpcId;
        bool const bestNamed = best && best->GetEntry() == state.LastInteractNpcId;
        if (!best || (named && !bestNamed) || (named == bestNamed && bot->GetDistance(creature) < bot->GetDistance(best)))
        {
            best = creature;
            bestSpell = clickSpell;
        }
    }

    if (!best)
        return false;

    // The click casts its spell between the two (Unit::HandleSpellClick), so the spell's own range applies:
    // a self-range force-cast (Crowley's Horse 44427's 67766) lands only within the two combat reaches.
    bool inClickReach = best->IsWithinDistInMap(bot, INTERACTION_DISTANCE);
    if (SpellInfo const* clickInfo = sSpellMgr->GetSpellInfo(bestSpell, best->GetMap()->GetDifficultyID());
        clickInfo && clickInfo->GetMaxRange(true) < INTERACTION_DISTANCE)
        inClickReach = best->IsWithinCombatRange(bot, clickInfo->GetMaxRange(true));
    if (!inClickReach)
    {
        DiagStep(bot, state, "walking to spellclick quest vehicle '" + best->GetName() + "' (entry "
            + std::to_string(best->GetEntry()) + ") for quest " + std::to_string(questId),
            std::to_string(best->GetExactDist(bot)) + " yd (3D) away");
        // Item 705: the click's reach is tighter than MoveTo's 3 yd arrival (a self-range click spell lands within
        // the two combat reaches, measured in 3D): a bot parked 3.9 yd from Crowley's Horse 44427, 2 yd above it,
        // never clicked. Walk onto the vehicle's own spot.
        MoveToArriving(bot, state, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), 0.5f, /*allowFly*/ false);
        return true;
    }

    if (bot->isMoving())
        bot->StopMoving();

    // Item 904: one click per interval; the previous click's seat join runs on the bot's next update, so a seat that
    // comes is seen above before the next click. Each click that finds the bot still unseated counts; the fifth gives up.
    uint32 const now = getMSTime();
    if (state.RideClickMs && getMSTimeDiff(state.RideClickMs, now) < BOT_RIDE_CLICK_INTERVAL_MS)
    {
        DiagStep(bot, state, "waiting to re-click quest vehicle '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
            + ") for quest " + std::to_string(questId), state.RideClickOutcome);
        return true;
    }
    if (state.RideClickCount >= BOT_RIDE_CLICK_MAX_UNSEATED)
    {
        std::string const detail = "vehicle '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry()) + ") spell "
            + std::to_string(bestSpell) + ": " + std::to_string(state.RideClickCount) + " ride clicks left the bot unseated; last click "
            + state.RideClickOutcome;
        state.RideClickCount = 0;
        state.RideClickMs = 0;
        FailStep(bot, state, questId, PROBLEM_VEHICLE_NOT_SEATED, detail);
        return true;
    }

    // The client's right-click: CMSG_SPELL_CLICK -> Unit::HandleSpellClick.
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, "spell_click_ride").Str("kind", "ride").UInt("spell", bestSpell).Emit();
    // Unit::HandleSpellClick(Unit*)'s loop with its verdict kept (the void overload swallows it), as BotTravelMgr's
    // spellclick hop does: each fitting row's cast, then the creature AI's OnSpellClick.
    // The click's cast carries no trigger flags (Unit::HandleSpellClick's seat -1 path), so Spell::CheckCast refuses a
    // mounted player with SPELL_FAILED_NOT_MOUNTED: Brann's Flying Machine 30134's 56603 was refused on every click of
    // a bot that rode up to it. A player dismounts first.
    bool const wasMounted = bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED);
    if (wasMounted)
        BotTravelMgr::Dismount(bot);
    bool handled = false;
    uint32 const clickEntry = best->GetVehicleKit() ? best->GetVehicleKit()->GetCreatureEntry() : best->GetEntry();
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(clickEntry))
        if (info.IsFitToRequirements(bot, best) && sConditionMgr->IsObjectMeetingSpellClickConditions(clickEntry, info.spellId, bot, best))
            handled = best->HandleSpellClick(bot, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
    if (best->IsAIEnabled())
        best->AI()->OnSpellClick(bot, handled);
    state.RideClickMs = now;
    ++state.RideClickCount;

    // What the click left: the cast verdict, the control-vehicle aura the bot's cast put on the vehicle, the bot's own
    // vehicle and the vehicle's seats (who holds each), and the summoner of the clicked vehicle.
    std::string outcome = "cast " + std::string(handled ? "handled" : "refused") + (wasMounted ? " (bot dismounted first)" : "")
        + (bot->IsInCombat() ? " (bot in combat)" : "")
        + ", aura " + std::to_string(bestSpell) + (best->HasAura(bestSpell, bot->GetGUID()) ? " on vehicle" : " absent")
        + ", bot vehicle " + (bot->GetVehicleBase() ? std::to_string(bot->GetVehicleBase()->GetEntry()) : std::string("none"));
    if (Vehicle const* kit = best->GetVehicleKit())
    {
        outcome += ", seats";
        for (auto const& [seatIndex, seat] : kit->Seats)
        {
            Unit const* passenger = kit->GetPassenger(seatIndex);
            outcome += " " + std::to_string(int32(seatIndex)) + "=" + (passenger ? std::to_string(passenger->GetEntry())
                + (passenger->IsPlayer() ? std::string("(player ") + passenger->GetName() + ")" : std::string()) : std::string(seat.IsEmpty() ? "empty" : "held"));
        }
    }
    else
        outcome += ", no vehicle kit";
    if (TempSummon const* summon = best->ToTempSummon())
        outcome += ", summoner " + summon->GetSummonerGUID().ToString();
    state.RideClickOutcome = outcome;
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, "ride_click").Str("kind", "ride").UInt("click", state.RideClickCount)
        .UInt("spell", bestSpell).Str("outcome", outcome).Emit();
    return true;
}

namespace
{
    /// Item 934: the unit \a bot possesses (CHARM_TYPE_POSSESS: Unit::isPossessed, its charmer the bot); none while
    /// the bot is seated on a vehicle (that charm is DriveControlledVehicle's).
    Unit* GetPossessedUnit(Player* bot)
    {
        Unit* const charm = bot->GetCharmed();
        if (!charm || !charm->isPossessed() || charm->GetCharmerGUID() != bot->GetGUID() || bot->GetVehicleBase())
            return nullptr;
        return charm;
    }

    /// Item 934: the client's CMSG_PET_ACTION for \a pet (WorldSession::HandlePetAction, then HandlePetActionHelper:
    /// the ownership, alive, known-spell and CheckPetCast checks a player's click goes through).
    void SendPetAction(Player* bot, Unit* pet, uint32 packedAction, ObjectGuid target)
    {
        WorldPackets::Pet::PetAction packet((WorldPacket(CMSG_PET_ACTION)));
        packet.PetGUID = pet->GetGUID();
        packet.Action = packedAction;
        packet.TargetGUID = target;
        packet.ActionPosition = Position(pet->GetPositionX(), pet->GetPositionY(), pet->GetPositionZ());
        bot->GetSession()->HandlePetAction(packet);
    }

    /// Item 934: the height a possessed flyer keeps over its target ("stay floating high enough, the soldiers will
    /// not attack you"), well inside a 100 yd siphon.
    constexpr float BOT_POSSESS_HOVER = 30.0f;
    constexpr uint32 BOT_PET_ACTION_REFIRE_MS = 8000;      // Siphon of Acherus 51859: a 6 s aura, one tick at its end
    constexpr uint32 BOT_POSSESS_MAX_REGAINS = 4;
    constexpr uint32 BOT_POSSESS_SETTLE_MS = 3000;
    char const* const STOP_PET_ACTION_SLOT_EMPTY = "pet_action_slot_empty";
}

void BotQuestMgr::TrackPetActionCredits(Player* bot, State& state)
{
    if (!state.PetActionQuestId)
        return;

    uint32 const questId = state.PetActionQuestId;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    QuestStatus const status = bot->GetQuestStatus(questId);
    if (!quest || (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE))
    {
        state.PetActionQuestId = 0;
        state.PetActionObjectiveData.clear();
        return;
    }

    std::vector<QuestObjective> const& objectives = quest->GetObjectives();
    if (state.PetActionObjectiveData.size() != objectives.size())
        state.PetActionObjectiveData.resize(objectives.size(), 0);
    for (size_t i = 0; i < objectives.size(); ++i)
    {
        QuestObjective const& objective = objectives[i];
        if (objective.StorageIndex < 0)
            continue;
        int32 const data = bot->GetQuestObjectiveData(objective);
        if (data <= state.PetActionObjectiveData[i])
            continue;

        state.PetActionObjectiveData[i] = data;
        std::string name;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
            if (CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(uint32(objective.ObjectID)))
                name = tmpl->Name;
        Unit* const charm = GetPossessedUnit(bot);
        BotEvent("Guide", "pet_action", "credited").Bot(bot).UInt("quest_id", questId).UInt("objective", uint32(i + 1))
            .Int("object_id", objective.ObjectID).Int("count", data).UInt("spell", state.PetActionSpell)
            .Str("name", name).UInt("amount", objective.Amount).UInt("slot", state.PetActionSlot)
            .UInt("charm_entry", charm ? charm->GetEntry() : 0u).Bool("complete", status == QUEST_STATUS_COMPLETE).Emit();
    }
}

bool BotQuestMgr::DrivePossessedUnit(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route)
        return false;

    Unit* const charm = GetPossessedUnit(bot);
    uint32 const now = getMSTime();

    if (!step.PetAction)
    {
        // A possession the pet actions took for a quest that is done (or a step of another quest is up) is left the
        // way a player leaves it: the pet bar's dismiss command (COMMAND_ABANDON -> Player::StopCastingCharm).
        if (charm && state.PetActionQuestId && charm->GetGUID() == state.PossessedGuid
            && (bot->GetQuestStatus(state.PetActionQuestId) != QUEST_STATUS_INCOMPLETE
                || (step.QuestId && step.QuestId != state.PetActionQuestId)))
        {
            InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), state.PetActionQuestId, "dismissed")
                .Str("why", "no_pet_action_at_step")
                .Str("quest_status", bot->GetQuestStatus(state.PetActionQuestId) == QUEST_STATUS_INCOMPLETE ? "incomplete" : "done")
                .Str("step_action", ActionName(step.Action)).UInt("step_quest", step.QuestId).Emit();
            if (charm->isMoving())
                charm->StopMoving();
            SendPetAction(bot, charm, MAKE_UNIT_ACTION_BUTTON(COMMAND_ABANDON, ACT_COMMAND), ObjectGuid::Empty);
            state.PossessedGuid.Clear();
            state.PossessMoving = false;
            return true;
        }
        return false;
    }

    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
    {
        // A pet action with no open objective to serve (`Use the "Recall Eye of Acherus" ability |petaction 5` once
        // 12641's objectives are in): fired once while the unit is still possessed; the step's own rules do the rest.
        if (!charm || state.PetActionFiredStep == state.Step + 1)
            return false;
        CharmInfo* const info = charm->GetCharmInfo();
        UnitActionBarEntry const* const entry = (info && step.PetAction <= MAX_UNIT_ACTION_BAR_INDEX)
            ? info->GetActionBarEntry(uint8(step.PetAction - 1)) : nullptr;
        if (!entry || !entry->IsActionBarForSpell() || !entry->GetAction())
            return false;
        state.PetActionFiredStep = state.Step + 1;
        if (charm->isMoving())
            charm->StopMoving();
        InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "fired").Str("why", "no_open_objective")
            .UInt("slot", step.PetAction).UInt("spell", entry->GetAction()).Emit();
        SendPetAction(bot, charm, entry->packedData, ObjectGuid::Empty);
        RefreshStepBudget(state, now);
        return true;
    }

    // The row's own objective (Zygor's 1-based `|q` index): full means the bound/done rules advance the row.
    QuestObjective const* objective = nullptr;
    if (step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
    {
        objective = &quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
        if (objective->StorageIndex >= 0 && bot->GetQuestObjectiveData(*objective) >= objective->Amount)
            return false;
    }

    if (!charm)
    {
        // The possession ended before the quest did (the aura ran out, the unit was dismissed or died): the bot takes
        // it again through the quest's click step (GO 191609 for the Eye), the way a player re-clicks the mechanism.
        uint32 clickIndex = uint32(state.Route->Steps.size());
        for (uint32 i = state.Step; i > 0; --i)
        {
            BotGuideStep const& candidate = state.Route->Steps[i - 1];
            // Zygor's click line carries no `|q` of its own (`click Eye of Acherus Control Mechanism##191609`).
            if ((candidate.QuestId == questId || !candidate.QuestId) && candidate.Action == BotGuideAction::Click)
            {
                clickIndex = i - 1;
                break;
            }
            if (candidate.QuestId == questId && candidate.Action == BotGuideAction::Accept)
                break;
        }
        if (clickIndex == state.Route->Steps.size() || state.PossessRegainCount >= BOT_POSSESS_MAX_REGAINS)
        {
            DiagStep(bot, state, "step " + std::to_string(state.Step) + " fires pet-bar slot " + std::to_string(step.PetAction)
                + " of a possessed unit and the bot possesses none" + (clickIndex == state.Route->Steps.size()
                    ? std::string("; the quest has no click step before it") : std::string("; regains spent")));
            return false;
        }
        ++state.PossessRegainCount;
        BotGuideStep const& click = state.Route->Steps[clickIndex];
        InteractEv("pet_action", bot, state, 0, ObjectGuid::Empty, questId, "regaining").UInt("slot", step.PetAction)
            .UInt("click_step", clickIndex).UInt("gameobject", click.GameObjectId).UInt("attempt", state.PossessRegainCount).Emit();
        state.Step = clickIndex;
        state.EvWhy = "rewind";
        RefreshStepBudget(state, now);
        state.AttackTarget.Clear();
        state.HasMoveTarget = false;
        state.PossessedGuid.Clear();
        state.PossessMoving = false;
        ClearTravelPlan(state);
        state.CursorDirty = true;
        return true;
    }

    // The body stays where it is: its movement is the possessed unit's now.
    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;

    if (state.PossessedGuid != charm->GetGUID())
    {
        state.PossessedGuid = charm->GetGUID();
        state.PossessMoving = false;
        state.PossessControlled = false;
        state.PossessFreeMs = 0;
        state.PetActionFiredMs = 0;
        InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "possessed").UInt("slot", step.PetAction).Emit();
    }

    CharmInfo* const charmInfo = charm->GetCharmInfo();
    UnitActionBarEntry const* const slot = (charmInfo && step.PetAction <= MAX_UNIT_ACTION_BAR_INDEX)
        ? charmInfo->GetActionBarEntry(uint8(step.PetAction - 1)) : nullptr;
    SpellInfo const* const slotSpell = (slot && slot->IsActionBarForSpell() && slot->GetAction())
        ? sSpellMgr->GetSpellInfo(slot->GetAction(), charm->GetMap()->GetDifficultyID()) : nullptr;
    if (!slotSpell)
    {
        std::string const detail = "pet-bar slot " + std::to_string(step.PetAction) + " of possessed '" + charm->GetName()
            + "' (entry " + std::to_string(charm->GetEntry()) + ") holds no spell";
        RecordProblem(bot, state, questId, STOP_PET_ACTION_SLOT_EMPTY, detail);
        FailStep(bot, state, questId, STOP_PET_ACTION_SLOT_EMPTY, detail);
        return true;
    }

    if (state.PetActionQuestId != questId)
    {
        state.PetActionQuestId = questId;
        state.PetActionObjectiveData.assign(quest->GetObjectives().size(), 0);
        for (size_t i = 0; i < quest->GetObjectives().size(); ++i)
            if (quest->GetObjectives()[i].StorageIndex >= 0)
                state.PetActionObjectiveData[i] = bot->GetQuestObjectiveData(quest->GetObjectives()[i]);
    }
    state.PetActionSlot = step.PetAction;
    state.PetActionSpell = slotSpell->Id;

    // Not controllable yet: the unit's own script holds it (rooted, or flying its scripted path - the Eye roots 7 s,
    // flies to New Avalon, roots again and grants control 2.5 s after it arrives).
    if (state.PossessMoving && charm->movespline->Finalized())
        state.PossessMoving = false;
    bool const rooted = charm->HasUnitState(UNIT_STATE_ROOT) || charm->HasAuraType(SPELL_AURA_MOD_ROOT)
        || charm->HasAuraType(SPELL_AURA_MOD_ROOT_2);
    bool const scripted = !charm->movespline->Finalized() && !state.PossessMoving;
    if (rooted || scripted)
        state.PossessFreeMs = 0;
    else if (!state.PossessFreeMs)
        state.PossessFreeMs = now;
    // Free for BOT_POSSESS_SETTLE_MS before the first flight: the Eye is unrooted 1.2 s before its script launches the
    // scripted path, and a flight issued in that gap would be replaced by (or cut short) the script's own.
    bool const settling = !state.PossessMoving && state.PossessFreeMs && getMSTimeDiff(state.PossessFreeMs, now) < BOT_POSSESS_SETTLE_MS
        && !state.PossessControlled;
    if (rooted || scripted || settling)
    {
        if (!state.PossessWaitLogMs || getMSTimeDiff(state.PossessWaitLogMs, now) >= 5000)
        {
            state.PossessWaitLogMs = now;
            DiagStep(bot, state, "waiting for control of possessed '" + charm->GetName() + "' (entry "
                + std::to_string(charm->GetEntry()) + "): " + (rooted ? "rooted" : scripted ? "moving on its own path" : "settling"),
                "at (" + std::to_string(int32(charm->GetPositionX())) + ", " + std::to_string(int32(charm->GetPositionY()))
                + ", " + std::to_string(int32(charm->GetPositionZ())) + ")");
        }
        RefreshStepBudget(state, now);
        return true;
    }

    state.PossessControlled = true;

    // Where to fly: above the row's objective creature when the unit sees it, else above the step's point.
    Creature* target = nullptr;
    if (objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0)
        target = charm->FindNearestCreature(uint32(objective->ObjectID), 400.0f, true);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (target)
    {
        x = target->GetPositionX();
        y = target->GetPositionY();
        z = target->GetPositionZ();
    }
    else if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        x = charm->GetPositionX();
        y = charm->GetPositionY();
        z = charm->GetPositionZ() - BOT_POSSESS_HOVER;
    }
    float const hoverZ = std::max(z + BOT_POSSESS_HOVER, charm->GetMap()->GetHeight(charm->GetPhaseShift(), x, y, z + 50.0f, true, 200.0f) + BOT_POSSESS_HOVER);

    if (charm->GetExactDist2d(x, y) > 6.0f || std::fabs(charm->GetPositionZ() - hoverZ) > 10.0f)
    {
        if (!state.PossessMoving || std::fabs(state.PossessMoveX - x) > 2.0f || std::fabs(state.PossessMoveY - y) > 2.0f)
        {
            state.PossessMoving = true;
            state.PossessMoveX = x;
            state.PossessMoveY = y;
            state.PossessMoveZ = hoverZ;
            float const speed = std::max(charm->GetSpeed(MOVE_FLIGHT), charm->GetSpeed(MOVE_RUN));
            std::function<void(Movement::MoveSplineInit&)> initializer = [x, y, hoverZ, speed](Movement::MoveSplineInit& init)
            {
                init.MoveTo(x, y, hoverZ, false);
                init.SetFly();
                init.SetVelocity(speed);
            };
            charm->GetMotionMaster()->LaunchMoveSpline(std::move(initializer), 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
            InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "flying").UInt("objective", step.ObjectiveIndex)
                .Real("x", x).Real("y", y).Real("z", hoverZ).UInt("target_entry", target ? target->GetEntry() : 0u)
                .Real("yd", charm->GetExactDist(x, y, hoverZ)).Real("speed", speed).Emit();
        }
        RefreshStepBudget(state, now);
        return true;
    }

    // Fired from a standstill: a siphon started while the flight's last yards still run does not credit.
    if (!charm->movespline->Finalized())
        return true;
    if (state.PetActionFiredMs && getMSTimeDiff(state.PetActionFiredMs, now) < BOT_PET_ACTION_REFIRE_MS)
        return true;    // the last firing's effect is still running (Siphon of Acherus credits at its 6 s tick)

    state.PetActionFiredMs = now;
    ++state.PetActionFireCount;
    InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "fired").UInt("slot", step.PetAction)
        .UInt("spell", slotSpell->Id).Str("spell_name", slotSpell->SpellName->Str[LOCALE_enUS]).UInt("objective", step.ObjectiveIndex)
        .UInt("target_entry", target ? target->GetEntry() : 0u).Int("yd", target ? int32(charm->GetExactDist(target)) : -1)
        .UInt("firing", state.PetActionFireCount).Emit();
    SendPetAction(bot, charm, slot->packedData, ObjectGuid::Empty);
    return true;
}

bool BotQuestMgr::UseQuestVehicleSpell(Player* bot, State& state, uint32 questId)
{
    Unit* const vehicleBase = bot->GetVehicleBase();
    if (!vehicleBase)
    {
        // The ride aura is on but the seat is joined on the vehicle's next update
        // (Unit::_EnterVehicle's VehicleJoinEvent): hold instead of failing the step.
        if (bot->HasAuraType(SPELL_AURA_CONTROL_VEHICLE))
        {
            DiagStep(bot, state, "boarding a quest vehicle for quest " + std::to_string(questId));
            return true;
        }
        return false;
    }

    Creature* const vehicle = vehicleBase->ToCreature();
    if (!vehicle || !sObjectMgr->GetQuestTemplate(questId) || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // Item 1069: the scene item's own vehicle is held by UseSceneItem (this returned true every tick, so the hold that
    // refreshes the step's budget never ran and the 30 s use budget expired seated).
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    if (bot->isMoving())
        bot->StopMoving();

    // Item 804: a vehicle the bot controls is driven into its spell's range (Reaping Blows only lands
    // within melee reach); one a script drives keeps its own ride.
    // Item 705: a vehicle whose own script runs a path (Crowley's Horse 35231 for 14212) is never driven.
    bool const drive = vehicle->GetCharmerGUID() == bot->GetGUID() && !VehicleRunsOwnPath(vehicle);
    VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, vehicle, drive);
    if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
        return true;

    DiagStep(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
        + ") for quest " + std::to_string(questId) + ": no objective target in reach of its spells yet");
    return true;
}

namespace
{
    /// \a caster is in \a spellInfo's range of \a target: the melee reach for a melee-range spell
    /// (Spell::GetMinMaxRange), else the spell's max range less a margin; a spell that takes no unit
    /// target (a self buff) is "in range" of anything within \a selfReach.
    bool IsInSpellReach(Unit const* caster, Unit const* target, SpellInfo const* spellInfo, float selfReach)
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return caster->GetDistance(target) <= selfReach;
        if (spellInfo->RangeEntry && (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE))
            return caster->IsWithinMeleeRange(target);
        return caster->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, caster) - 1.5f);
    }

    /// Item 705: \a caster's \a spellInfo reaches \a target by the server's own measure (Spell::GetMinMaxRange +
    /// Spell::CheckRange, strict): the exact distance between the two against the spell's min/max range for that
    /// target plus both combat reaches, with no movement bonus or spell mod (a conservative pick) and a 0.5 yd margin.
    bool InServerSpellRange(Unit const* caster, Unit const* target, SpellInfo const* spellInfo)
    {
        if (!spellInfo->RangeEntry)
            return true;
        if (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE)
            return caster->IsWithinMeleeRange(target);

        // A spell aimed at a point (Throw Torch 67063: TARGET_UNIT_DEST_AREA_ENTRY, explicit mask DEST_LOCATION) is
        // cast at the target's position: Spell::InitExplicitTargets drops the unit, so the server measures the exact
        // distance to that point with no combat reach - a stalker at 42 yd by GetDistance is out of its 45 yd.
        bool const unitAimed = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
        SpellRange range = caster->GetSpellMinMaxRangeForTarget(unitAimed ? target : nullptr, spellInfo);
        if (spellInfo->RangeEntry->Flags & SPELL_RANGE_RANGED)
            range.Min += caster->GetMeleeRange(unitAimed ? target : caster);
        float const reach = unitAimed ? caster->GetCombatReach() + target->GetCombatReach() : 0.0f;
        if (range.Min > 0.0f && !(spellInfo->RangeEntry->Flags & SPELL_RANGE_RANGED))
            range.Min += reach;
        float const maxRange = std::max(0.0f, range.Max + reach - 1.0f);
        float const distSq = caster->GetExactDistSq(target);
        return distSq <= maxRange * maxRange && (range.Min <= 0.0f || distSq >= (range.Min + 0.5f) * (range.Min + 0.5f));
    }

    /// Item 705: \a vehicle's own script moves it - its waypoint path is running, or its SmartAI starts one
    /// (SMART_ACTION_WP_START in its creature script or in a timed actionlist the script calls). Crowley's Horse
    /// 35231 starts path 35231 5 s after the summon and ejects the rider at the end: the rider only casts.
    bool VehicleRunsOwnPath(Creature const* vehicle)
    {
        if (vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
            return true;
        if (vehicle->GetAIName() != "SmartAI")
            return false;

        static std::mutex cacheMutex;
        static std::unordered_map<uint32, bool> cache;
        uint32 const entry = vehicle->GetEntry();
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto itr = cache.find(entry); itr != cache.end())
            return itr->second;

        bool starts = false;
        for (SmartScriptHolder const& e : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (e.GetActionType() == SMART_ACTION_WP_START)
                starts = true;
            else if (e.GetActionType() == SMART_ACTION_CALL_TIMED_ACTIONLIST)
                for (SmartScriptHolder const& a : sSmartScriptMgr->GetScript(int32(e.action.timedActionList.id), SMART_SCRIPT_TYPE_TIMED_ACTIONLIST))
                    if (a.GetActionType() == SMART_ACTION_WP_START)
                        starts = true;
            if (starts)
                break;
        }
        cache.emplace(entry, starts);
        return starts;
    }

    /// How long a quest vehicle's spell skips a target it hit or the server refused as out of range.
    constexpr uint32 BOT_VEHICLE_TARGET_SKIP_MS = 30 * IN_MILLISECONDS;

    /// Item 946: how long an attacker of the ride is not aimed at again after a hit or a range refusal: Throw Torch's
    /// stalker despawns 3 s after its hit, so one still on the ride after this was missed.
    constexpr uint32 BOT_VEHICLE_ATTACKER_SKIP_MS = 4 * IN_MILLISECONDS;

    /// How far a bot throws itself with a vehicle's trajectory spell: the Two By Sea ships lie 115-140 yd off the catapults.
    constexpr float BOT_VEHICLE_LAUNCH_REACH = 200.0f;

    /// \a spellInfo has an effect aimed with a trajectory (TARGET_DEST_TRAJ): the client sends its pitch and speed.
    bool HasTrajDestEffect(SpellInfo const* spellInfo)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.TargetA.GetTarget() == TARGET_DEST_TRAJ || effect.TargetB.GetTarget() == TARGET_DEST_TRAJ)
                return true;
        return false;
    }

    /// The aim a player gives a trajectory spell cast from \a caster at \a target: the destination is the highest
    /// surface over the target within 30 yd (a ship's deck over a captain below it, else the target's own floor),
    /// reached by a 45-degree arc (the pitch and speed of a projectile that lands there under Movement::gravity).
    SpellCastTargets AimTrajectory(Unit* caster, Unit const* target)
    {
        Position dest = target->GetPosition();
        float const top = caster->GetMap()->GetHeight(caster->GetPhaseShift(), dest.GetPositionX(), dest.GetPositionY(),
            dest.GetPositionZ() + 30.0f, true, 35.0f);
        if (top > dest.GetPositionZ() && top > INVALID_HEIGHT)
            dest.m_positionZ = top;

        SpellCastTargets targets;
        targets.SetSrc(*caster);
        targets.SetDst(dest);
        float const pitch = float(M_PI) / 4.0f;
        float const d = caster->GetExactDist2d(dest);
        float const dz = dest.GetPositionZ() - caster->GetPositionZ();
        float const cosPitch = std::cos(pitch);
        float const denom = 2.0f * cosPitch * cosPitch * (d * std::tan(pitch) - dz);
        targets.SetPitch(pitch);
        targets.SetSpeed(denom > 0.0f ? std::sqrt(Movement::gravity * d * d / denom) : 0.0f);
        return targets;
    }
}

bool BotQuestMgr::CastVehicleSpellAtAttackers(Player* bot, State& state, uint32 questId, Creature* vehicle)
{
    if (!vehicle || vehicle->HasUnitState(UNIT_STATE_CASTING))
        return false;

    // Who is on the ride: the rider's attackers and the vehicle's own (a stalker that bites the horse).
    std::vector<Unit*> attackers;
    for (Unit* const attacker : bot->getAttackers())
        if (attacker && attacker->IsAlive() && attacker != vehicle && attacker->IsCreature())
            attackers.push_back(attacker);
    for (Unit* const attacker : vehicle->getAttackers())
        if (attacker && attacker->IsAlive() && attacker != bot && attacker->IsCreature()
            && std::find(attackers.begin(), attackers.end(), attacker) == attackers.end())
            attackers.push_back(attacker);
    if (attackers.empty())
        return false;

    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    uint32 const nowMs = getMSTime();
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
        // A launcher (TARGET_DEST_TRAJ) throws the rider itself; it is never a defence.
        if (!spellInfo || spellInfo->IsPositive() || HasTrajDestEffect(spellInfo))
            continue;

        // What the spell is for, as EngageFromQuestVehicle reads it: the creatures its implicit-target conditions let
        // it hit, and the quest's MONSTER objectives (open or not) with their kill-credit creatures.
        std::vector<uint32> entries;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.ImplicitTargetConditions)
                for (Condition const& condition : *effect.ImplicitTargetConditions)
                    if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition.NegativeCondition
                        && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2)
                        entries.push_back(condition.ConditionValue2);
        if (quest)
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0)
                {
                    entries.push_back(uint32(objective.ObjectID));
                    for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
                        entries.push_back(entry);
                }
        if (entries.empty())
            continue;

        bool const aimed = (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
        float const castReach = std::max(spellInfo->GetMaxRange(false), 50.0f);
        // An area spell (Throw Torch: TARGET_UNIT_DEST_AREA_ENTRY, 5 yd) hits every listed creature around its point: the
        // attacker whose area covers the most attackers is aimed at, the nearest of those first.
        float areaRadius = 0.0f;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                areaRadius = std::max(areaRadius, effect.CalcRadius(vehicle, SpellTargetIndex::TargetA).Max);
            if (effect.TargetB.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                areaRadius = std::max(areaRadius, effect.CalcRadius(vehicle, SpellTargetIndex::TargetB).Max);
        }
        auto covered = [&](Unit const* center)
        {
            uint32 n = 0;
            for (Unit const* other : attackers)
                if (std::find(entries.begin(), entries.end(), other->GetEntry()) != entries.end()
                    && (other == center || (areaRadius > 0.0f && center->GetExactDist(other) <= areaRadius)))
                    ++n;
            return n;
        };
        Unit* target = nullptr;
        uint32 targetCovers = 0;
        for (Unit* const attacker : attackers)
        {
            if (std::find(entries.begin(), entries.end(), attacker->GetEntry()) == entries.end())
                continue;
            // One the spell just hit is on its way out (Throw Torch's stalker despawns 3 s after the hit): not aimed at
            // again until that has had time to happen. The objective pass's 30 s skip does not hold an attacker back.
            if (auto skip = state.VehicleTargetSkip.find(attacker->GetGUID());
                skip != state.VehicleTargetSkip.end() && getMSTimeDiff(skip->second, nowMs) < BOT_VEHICLE_ATTACKER_SKIP_MS)
                continue;
            bool const inRange = aimed ? InServerSpellRange(vehicle, attacker, spellInfo)
                                       : IsInSpellReach(vehicle, attacker, spellInfo, castReach);
            if (!inRange)
                continue;
            uint32 const covers = covered(attacker);
            if (!target || covers > targetCovers
                || (covers == targetCovers && vehicle->GetExactDistSq(attacker) < vehicle->GetExactDistSq(target)))
            {
                target = attacker;
                targetCovers = covers;
            }
        }
        if (!target || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;

        SpellCastResult const result = vehicle->CastSpell(target, spellId, CastSpellExtraArgs());
        if (result == SPELL_FAILED_NOT_READY)
            continue;
        if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
            state.VehicleTargetSkip[target->GetGUID()] = nowMs;
        InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_attacker").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
            .Str("victim_is", target->GetVictim() == vehicle ? "vehicle" : target->GetVictim() == bot ? "rider" : "ride")
            .Real("exact_yd", vehicle->GetExactDist(target)).Int("area_covers", int64(targetCovers))
            .UInt("rider_attackers", uint32(bot->getAttackers().size())).UInt("vehicle_attackers", uint32(vehicle->getAttackers().size()))
            .Real("rider_hp_pct", bot->GetHealthPct())
            .Str("quest_status", !quest ? "no_quest" : bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE ? "open" : "done").Emit();
        if (result == SPELL_CAST_OK)
        {
            RefreshStepBudget(state, nowMs);
            state.WeaponVehicle = vehicle->GetGUID();
            return true;
        }
    }
    return false;
}

BotQuestMgr::VehicleEngage BotQuestMgr::EngageFromQuestVehicle(Player* bot, State& state, uint32 questId, Creature* vehicle, bool drive)
{
    for (auto itr = state.VehicleTargetSkip.begin(); itr != state.VehicleTargetSkip.end();)
        itr = getMSTimeDiff(itr->second, getMSTime()) >= BOT_VEHICLE_TARGET_SKIP_MS ? state.VehicleTargetSkip.erase(itr) : std::next(itr);

    // Item 946: the ride's own attackers first - each Throw Torch hit despawns its stalker 3 s later and credits it - and
    // after the objective is done too: the 14212 riders reached 30/30 and were then killed on the horse by the
    // stalkers that kept pace with it, with no torch thrown at them.
    if (vehicle && CastVehicleSpellAtAttackers(bot, state, questId, vehicle))
        return VehicleEngage::Cast;

    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!vehicle || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return VehicleEngage::None;

    Creature* driveTarget = nullptr;
    bool serves = false;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || bot->IsQuestObjectiveComplete(questId, objective.ID))
            continue;

        for (uint32 spellId : vehicle->m_spells)
        {
            SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
            if (!spellInfo)
                continue;

            // What the spell is for: the objective's own entry, the creatures whose death
            // credits it (KillCredit), and the creatures the spell's implicit-target
            // conditions let it hit (Throw Torch 67063 -> Bloodfang Stalker 35229, whose
            // spellhit credits "Bloodfang Stalker rounded up" 35582).
            std::vector<uint32> entries = { uint32(objective.ObjectID) };
            for (uint32 entry : GetKillCreditCreatures(uint32(objective.ObjectID)))
                entries.push_back(entry);
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                if (effect.ImplicitTargetConditions)
                    for (Condition const& condition : *effect.ImplicitTargetConditions)
                        if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition.NegativeCondition
                            && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2)
                            entries.push_back(condition.ConditionValue2);

            // A launcher (a TARGET_DEST_TRAJ spell: Forsaken Catapult 36283's Launch 68659) is not driven to its target:
            // it throws the rider at one in another area (a ship off the shore), within a throw's reach.
            bool const launch = HasTrajDestEffect(spellInfo);
            float const castReach = launch ? BOT_VEHICLE_LAUNCH_REACH : std::max(spellInfo->GetMaxRange(false), 50.0f);
            // A spell aimed at a unit is measured the server's way; a self spell (Reaping Blows) keeps its reach.
            bool const aimed = (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
            // Driving: the nearest target in the vehicle's area within the creature search range
            // (the vehicle's script may despawn it outside the area it was given in).
            float const searchReach = drive && !launch ? std::max(castReach, BOT_CREATURE_SEARCH_RANGE) : castReach;
            // Item 705: the nearest live target the server's own range check accepts from the vehicle (the caster),
            // never one it already hit (Throw Torch's stalker despawns 3 s later) or refused as out of range; the
            // nearest other one is where a driven vehicle goes. A scripted ride waits for its path to bring one in.
            uint32 const nowMs = getMSTime();
            Creature* target = nullptr;
            Creature* nearest = nullptr;
            for (uint32 entry : entries)
            {
                std::list<Creature*> found;
                vehicle->GetCreatureListWithEntryInGrid(found, entry, searchReach);
                for (Creature* candidate : found)
                {
                    // Never the vehicle itself: its own entry can be the quest's credit (42601 is
                    // both the Overloaded Harvest Golem the bot rides and objective 1's entry).
                    if (candidate == vehicle || !candidate->IsAlive() || (drive && !launch && candidate->GetAreaId() != vehicle->GetAreaId()))
                        continue;
                    if (auto skip = state.VehicleTargetSkip.find(candidate->GetGUID());
                        skip != state.VehicleTargetSkip.end() && getMSTimeDiff(skip->second, nowMs) < BOT_VEHICLE_TARGET_SKIP_MS)
                        continue;
                    bool const inRange = launch || !aimed ? IsInSpellReach(vehicle, candidate, spellInfo, castReach)
                                                              : InServerSpellRange(vehicle, candidate, spellInfo);
                    float const distSq = vehicle->GetExactDistSq(candidate);
                    if (inRange && (!target || distSq < vehicle->GetExactDistSq(target)))
                        target = candidate;
                    if (!nearest || distSq < vehicle->GetExactDistSq(nearest))
                        nearest = candidate;
                }
            }
            serves = true;
            if (!target)
            {
                if (nearest && (!driveTarget || vehicle->GetDistance(nearest) < vehicle->GetDistance(driveTarget)))
                    driveTarget = nearest;
                continue;
            }
            if (vehicle->GetSpellHistory()->HasCooldown(spellInfo) || vehicle->HasUnitState(UNIT_STATE_CASTING))
                continue;

            // A launch spell (Forsaken Catapult 36283's Launch 68659: TARGET_DEST_TRAJ) is aimed at a point with an arc,
            // as the client's aim gives it: the top surface above the objective (the deck over a captain below it).
            SpellCastResult const result = HasTrajDestEffect(spellInfo)
                ? vehicle->CastSpell(AimTrajectory(vehicle, target), spellId, CastSpellExtraArgs())
                : vehicle->CastSpell(target, spellId, CastSpellExtraArgs());
            if (result == SPELL_FAILED_NOT_READY)
                continue;
            // Hit or refused (out of range, out of sight), the target is not aimed at again for a while.
            if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
                state.VehicleTargetSkip[target->GetGUID()] = nowMs;
            InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
                .Str("kind", "vehicle_target").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
                .Real("yd", vehicle->GetDistance(target)).Real("exact_yd", vehicle->GetExactDist(target))
                .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Real("z", vehicle->GetPositionZ()).Emit();
            if (result == SPELL_CAST_OK)
            {
                if (launch)
                    state.VehicleLaunchMs = getMSTime();
                RefreshStepBudget(state, getMSTime());
                state.WeaponVehicle = vehicle->GetGUID();
                return VehicleEngage::Cast;
            }
        }
    }

    if (serves || driveTarget)
        state.WeaponVehicle = vehicle->GetGUID();
    if (!drive || !driveTarget)
        return drive && serves ? VehicleEngage::Waiting : VehicleEngage::None;

    // Steer the vehicle at the target, as a player drives it into the spell's reach; re-aimed when the
    // target moved or the last leg ended.
    if (!state.HasMoveTarget || std::fabs(state.MoveX - driveTarget->GetPositionX()) > 1.0f
        || std::fabs(state.MoveY - driveTarget->GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
    {
        state.HasMoveTarget = true;
        state.MoveX = driveTarget->GetPositionX();
        state.MoveY = driveTarget->GetPositionY();
        state.MoveZ = driveTarget->GetPositionZ();
        vehicle->GetMotionMaster()->MovePoint(0, state.MoveX, state.MoveY, state.MoveZ, true);
        DiagStep(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + ") into its spell's range of '" + driveTarget->GetName() + "' (entry " + std::to_string(driveTarget->GetEntry())
            + ") for quest " + std::to_string(questId),
            std::to_string(uint32(vehicle->GetDistance(driveTarget))) + " yd away");
    }
    return VehicleEngage::Driving;
}

void BotQuestMgr::DoUse(Player* bot, State& state, BotGuideStep const& step)
{
    // `use` steps name the item to use (`use the Milly's Fire Extinguisher##58362`, now
    // carried in `bot_guide_step.item_id`) and the quest is the one *that item* belongs
    // to, not the most recent accept - the compiler drops the quest from these steps and
    // a guide interleaves quests (see ResolveUseStepQuest). A `cast` step's id is a
    // spell, not an item, so it keeps the most recent accept; the item goes on the
    // incomplete objective's target either way.
    uint32 const guideItemId = step.Action == BotGuideAction::Use ? step.ItemId : 0;
    uint32 const questId = ResolveUseStepQuest(bot,
        step.QuestId ? step.QuestId : state.CurrentQuest, guideItemId);

    // Item 1054: a self-buff use (the row is done on its item's own aura) is the bot drinking the potion where its
    // spell may be cast; none of the targeted paths below applies to it.
    if (uint32 const selfBuffSpell = SelfBuffUseSpell(step))
        if (DoSelfBuffUse(bot, state, step, questId, selfBuffSpell))
            return;

    if (questId && UseQuestVehicleSpell(bot, state, questId))
        return;

    // A `cast` step carrying its spell casts it (a trade-skill opener: one of its recipes). A spell the
    // bot cannot cast for want of the ability (not known, no credit, no recipe) is skipped: the step
    // advances with a `cast` `skipped` event. A cast the core rejects (a SpellCastResult error) fails the
    // step with `cast_step_failed`. Neither falls through to the quest-item paths below, which have no
    // item to use for it and would misreport it as `quest_item_missing`.
    if (step.Action == BotGuideAction::Cast && step.SpellId)
    {
        std::string castFailure;
        bool castError = false;
        if (CastStepSpell(bot, state, step, questId, castFailure, castError))
            return;
        if (!castFailure.empty())
        {
            if (castError)
            {
                RecordProblem(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                FailStep(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                return;
            }
            DiagStep(bot, state, "cast step skipped: " + castFailure);
            InteractEv("cast", bot, state, step.SpellId, ObjectGuid::Empty, questId, "skipped")
                .UInt("spell", step.SpellId).Str("reason", castFailure).Emit();
            Advance(bot, state);
            return;
        }
    }

    // Item 804: the row names the creature the item works on (compiled from its spell's conditions).
    if (questId && guideItemId && step.NpcId && UseItemOnStepCreature(bot, state, step, questId, guideItemId))
        return;

    // A row compile left without a creature (its spell's conditions name several): the conditions
    // pick the nearest of them while a creature objective is open, before the objective-target and
    // self-cast paths below aim the item elsewhere.
    if (questId && guideItemId && !step.NpcId
        && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId, /*interactionObjective*/ true))
        return;

    if (questId && TryUseQuestItemOnObjective(bot, state, questId, guideItemId))
    {
        if (step.Bound)
        {
            // A target to use the item on: the row is acting, not waiting.
            state.BoundIdleRows = 0;
            state.BoundWaitStep = UINT32_MAX;
        }
        return;
    }

    if (questId && !guideItemId && UseStepPointGameObject(bot, state, step, questId))
        return;

    if (questId && guideItemId && !step.NpcId && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId))
        return;

    // Item 799: a row carrying a scripted event is the executor's (DoScriptedEvent); UseSceneItem stays for
    // the rows of an older import without the event columns.
    if (questId && guideItemId && !step.HasScriptedEvent() && UseSceneItem(bot, state, step, questId, guideItemId))
        return;

    // The step cannot be executed. Only the *item* being absent is this bucket's defect:
    // the guide named an item the bot does not have (or the quest has an item objective
    // and the bot carries no usable item for it). A `use` step whose item is in the bags
    // and whose objective's target is not in the world is a different defect, and this is
    // where that was misreported: quests 26674 and 26720 filled `quest_item_missing` (63
    // and 79 row hits) with "no usable ITEM_CLASS_QUEST on-use item ..." while the ring
    // and the ampule sat in their bags and the objective's creature (315 Stalvan
    // Mistmantle, 43860 "Lurking Worgen Kill Credit") has no spawn at all. Say what is
    // actually missing; leave the quest to the give-up path, whose `objective_no_credit`
    // row is the honest bucket for "the world cannot credit this objective" and now names
    // the objective (RecordObjectiveDefect).
    if (questId && HasIncompleteInteractionObjective(bot, questId))
    {
        // Item 775: the use cannot credit the quest's open objective - stop, not skip.
        std::string const blocker = DescribeQuestItemUseBlocker(bot, questId, guideItemId);
        if (!blocker.empty())
        {
            RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
            FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
        }
        else if (step.Bound)
        {
            // Item 484: a bound `use` row is its step's objective - with no living target it waits
            // at its point for a respawn (or lets its group's other rows act) instead of handing
            // the objective to a following step.
            uint32 entry = 0;
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_GAMEOBJECT)
                        && objective.ObjectID > 0 && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    {
                        entry = uint32(objective.ObjectID);
                        break;
                    }
            HoldBoundRow(bot, state, step, questId, entry, /*walkToPoint*/ true);
        }
        else
        {
            // A `use` line that its own step group follows with an objective step of the same
            // quest (`use the Milly's Fire Extinguisher##58362` + `|q 26391/1` at the vineyard)
            // is that step's hint: the objective step hunts the targets' spawns and has its own
            // budget and its own stop. Handing over is a normal advance, not a skip.
            if (state.Route)
                for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
                {
                    BotGuideStep const& next = state.Route->Steps[i];
                    if (next.Order != step.Order)
                        break;
                    if (next.QuestId == questId
                        && (next.Action == BotGuideAction::Objective || next.Action == BotGuideAction::Collect
                            || next.Action == BotGuideAction::Complete || next.Action == BotGuideAction::Kill))
                    {
                        DiagStep(bot, state, "no target for the quest item in range; the group's "
                            + std::string(ActionName(next.Action)) + " step " + std::to_string(i) + " of quest "
                            + std::to_string(questId) + " carries the objective");
                        Advance(bot, state);
                        return;
                    }
                }

            // Otherwise the target is judged where the step means it: a `use` line usually carries
            // no point of its own and inherits its group's, so a bot not there yet walks there first.
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
            {
                DiagStep(bot, state, "no target for the quest item in range; walking to the use step's point",
                    DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return;
            }

            std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
            std::string const detail = "no objective target for the carried quest item of quest "
                + std::to_string(questId) + " at the step's point" + (undeliverable.empty() ? std::string() : (": " + undeliverable));
            DiagStep(bot, state, detail);
            FailStep(bot, state, questId, STOP_USE_NO_TARGET, detail);
        }
        return;
    }
    else
        DiagStep(bot, state, questId ? "no usable quest item for this objective"
                                     : "use step without a quest to use the item on");

    Advance(bot, state);
}

Creature* BotQuestMgr::UseStepCreatureInReach(Player* bot, State const& state, BotGuideStep const& step) const
{
    if (step.Action != BotGuideAction::Use || !step.ItemId || !step.NpcId || SelfBuffUseSpell(step))
        return nullptr;
    // DoUse's quest and UseItemOnStepCreature's gates: the quest in progress, the row's own objective still open.
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, step.ItemId);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (objective.StorageIndex < 0 ? bot->IsQuestObjectiveComplete(questId, objective.ID)
                                           : bot->GetQuestObjectiveData(objective) >= objective.Amount)
                return nullptr;
        }
    Item* item = FindUsableQuestItem(bot, step.ItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return nullptr;
    // The nearest living one within the spell's reach is the one UseItemOnStepCreature picks (its nearest in search range).
    float const searchYd = std::max(BOT_QUEST_ITEM_RANGE, spellInfo->GetMaxRange(false, bot)) + 5.0f;
    Creature* target = FindNearestOfEntries(bot, { step.NpcId }, searchYd, /*attackableOnly*/ false);
    if (!target || !IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
        return nullptr;
    return target;
}

bool BotQuestMgr::UseItemOnStepCreature(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // The row's own objective (Zygor's 1-based `|q` index) already full: nothing to use the item for.
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (objective.StorageIndex < 0 ? bot->IsQuestObjectiveComplete(questId, objective.ID)
                                           : bot->GetQuestObjectiveData(objective) >= objective.Amount)
                return false;
        }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    Creature* target = FindNearestOfEntries(bot, { step.NpcId }, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ false);
    if (!target)
    {
        // None living in reach: walk to the row's point, then a bound row waits there for a respawn.
        // Never the self-cast the paths below fall back to - the row says what the item is for.
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            DiagStep(bot, state, "no creature " + std::to_string(step.NpcId) + " for item " + std::to_string(guideItemId)
                + " in reach; walking to the use step's point", DescribeTravelTarget(bot, step));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
        if (step.Bound)
            return HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
        return false;
    }

    // The spell is in flight on it (an aura the item's spell keeps on the creature).
    if (target->HasAura(spellId, bot->GetGUID()))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    if (!IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
    {
        DiagStep(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " on it",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    BotAI::FaceForAction(bot, target);
    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    SpellCastTargets targets;
    targets.SetUnitTarget(target);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item").UInt("item", guideItemId)
        .UInt("spell", spellId).UInt("cast_result", uint32(result)).Real("yd", bot->GetDistance(target)).Emit();
    NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
    if (state.ItemUseFails >= SELF_BUFF_MAX_FAILS)
        return true;        // item 1021: the step failed on the refusal bound
    RefreshStepBudget(state, now);
    if (step.Bound)
    {
        state.BoundIdleRows = 0;
        state.BoundWaitStep = UINT32_MAX;
    }
    return true;
}

bool BotQuestMgr::UseItemAtSpellTargetCreature(Player* bot, State& state, uint32 questId, uint32 guideItemId,
    bool interactionObjective)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // Item mode: only while an ITEM objective is open (the item is used to make that item).
    // Interaction mode (item 804): only while a MONSTER/TALKTO objective is open - the spell's
    // conditions then name the creature whose hit credits it.
    uint32 objectiveItemId = 0;
    if (!interactionObjective && !FindIncompleteItemObjective(bot, questId, objectiveItemId))
        return false;
    if (interactionObjective)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        bool open = false;
        if (quest)
            for (QuestObjective const& objective : quest->GetObjectives())
                if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                    && (objective.StorageIndex < 0 ? !bot->IsQuestObjectiveComplete(questId, objective.ID)
                                                   : bot->GetQuestObjectiveData(objective) < objective.Amount))
                    open = true;
        if (!open)
            return false;
    }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;
    if (SpellReagentsMissing(bot, item, spellInfo))
        return false;           // item 1021: the spell's reagents are still being collected

    // The creature entries the spell's own target selection accepts: an effect's `conditions`
    // (CONDITION_OBJECT_ENTRY_GUID on a unit) name where the item works (51769 Emblazon Runeblade ->
    // 28481 Runeforge; 79436 Wake Harvest Golem -> 42381), whatever the effect's target type.
    std::vector<uint32> entries;
    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (!effect.IsEffect() || !effect.ImplicitTargetConditions)
            continue;
        for (Condition const& condition : *effect.ImplicitTargetConditions)
            if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && condition.ConditionValue1 == TYPEID_UNIT
                && condition.ConditionValue2 && !condition.NegativeCondition
                && std::find(entries.begin(), entries.end(), condition.ConditionValue2) == entries.end())
                entries.push_back(condition.ConditionValue2);
    }
    // Item 893: no condition names a creature, but the spell summons the open objective's own creature
    // and that summon's SmartAI acts on creatures in range (57991 Westfall Stew -> 79450 summons 42617,
    // whose "just summoned" rows set data on the homeless within 8 yd; each one that eats credits 42617).
    // Those entries are where the item is used, inside that range, skipping one already wearing the
    // aura its own script puts on itself when it answers (79451 Full Belly).
    SummonReach reach;
    if (entries.empty() && interactionObjective)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            reach = GetSummonReach(bot, quest, spellInfo);
    if (entries.empty() && reach.Entries.empty())
        return false;

    Creature* target = reach.Entries.empty()
        ? FindNearestOfEntries(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ false)
        : FindNearestUnmarkedOfEntries(bot, reach.Entries, reach.Markers, BOT_QUEST_ITEM_SEARCH_RANGE);
    if (!target)
        return false;

    if (!reach.Entries.empty())
        return UseSummonItemNear(bot, state, questId, guideItemId, item, spellId, reach, target);

    // The spell is in flight: its cast, or the aura it put on the creature (the item is made when
    // the aura's periodic trigger fires).
    if (bot->HasUnitState(UNIT_STATE_CASTING) || target->HasAura(spellId, bot->GetGUID()))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    bool const explicitUnit = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
    bool const inReach = explicitUnit ? IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE)
        : bot->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    if (!inReach || !bot->IsWithinLOSInMap(target))
    {
        DiagStep(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " in its spell's range",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    SpellCastTargets targets;
    if (explicitUnit)
    {
        BotAI::FaceForAction(bot, target);
        targets.SetUnitTarget(target);
    }
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    if (interactionObjective)
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item").UInt("item", guideItemId)
            .UInt("spell", spellId).UInt("cast_result", uint32(result)).Str("why", "spell_conditions_name_creature").Emit();
    else
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item").UInt("item", guideItemId)
            .UInt("spell", spellId).UInt("cast_result", uint32(result)).Str("why", "spell_makes_objective_item").UInt("objective_item", objectiveItemId).Emit();
    uint32 const stepBefore = state.Step;
    NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
    if (state.Step == stepBefore && state.ItemUseFails < SELF_BUFF_MAX_FAILS)
        RefreshStepBudget(state, now);
    return true;
}

BotQuestMgr::SummonReach BotQuestMgr::GetSummonReach(Player* bot, Quest const* quest, SpellInfo const* spellInfo)
{
    SummonReach reach;
    if (!bot || !quest || !spellInfo)
        return reach;

    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.Effect != SPELL_EFFECT_SUMMON || effect.MiscValue <= 0)
            continue;
        uint32 const summoned = uint32(effect.MiscValue);
        // Only the open objective's own creature: the summon is the credit (one per creature it serves).
        bool objective = false;
        for (QuestObjective const& o : quest->GetObjectives())
            if (o.Type == QUEST_OBJECTIVE_MONSTER && uint32(o.ObjectID) == summoned
                && bot->GetQuestObjectiveData(o) < o.Amount)
                objective = true;
        if (!objective)
            continue;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(summoned), SMART_SCRIPT_TYPE_CREATURE))
        {
            uint32 entry = 0;
            uint32 range = 0;
            if (holder.GetTargetType() == SMART_TARGET_CREATURE_DISTANCE)
            {
                entry = holder.target.unitDistance.creature;
                range = holder.target.unitDistance.dist;
            }
            else if (holder.GetTargetType() == SMART_TARGET_CREATURE_RANGE)
            {
                entry = holder.target.unitRange.creature;
                range = holder.target.unitRange.maxDist;
            }
            if (!entry || entry == summoned || !range)
                continue;
            if (std::find(reach.Entries.begin(), reach.Entries.end(), entry) == reach.Entries.end())
                reach.Entries.push_back(entry);
            if (!reach.Range || float(range) < reach.Range)
                reach.Range = float(range);
        }
        if (reach.Entries.empty())
            continue;
        reach.Summoned = summoned;

        // What a served one wears: the spell its own data-set (or the row linked from it) casts on itself.
        for (uint32 entry : reach.Entries)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.GetActionType() == SMART_ACTION_CAST && holder.GetTargetType() == SMART_TARGET_SELF
                    && (holder.GetEventType() == SMART_EVENT_DATA_SET || holder.GetEventType() == SMART_EVENT_LINK)
                    && holder.action.cast.spell
                    && std::find(reach.Markers.begin(), reach.Markers.end(), holder.action.cast.spell) == reach.Markers.end())
                    reach.Markers.push_back(holder.action.cast.spell);
        break;
    }
    return reach;
}

Creature* BotQuestMgr::FindNearestUnmarkedOfEntries(Player* bot, std::vector<uint32> const& entries,
    std::vector<uint32> const& markers, float range)
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;
    for (uint32 entry : entries)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithEntryInGrid(creatures, entry, range);
        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive() || !creature->IsInWorld())
                continue;
            if (std::any_of(markers.begin(), markers.end(), [creature](uint32 spell) { return creature->HasAura(spell); }))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
    }
    return best;
}

bool BotQuestMgr::UseSummonItemNear(Player* bot, State& state, uint32 questId, uint32 guideItemId, Item* item,
    uint32 spellId, SummonReach const& reach, Creature* target)
{
    // The cast is in flight (79450 has a cast time): wait it out.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The summon lands in front of the caster, so stand well inside the script's range of the target.
    float const reachYd = std::max(2.0f, reach.Range * 0.5f);
    float const distance = bot->GetDistance(target);
    if (distance > reachYd || !bot->IsWithinLOSInMap(target))
    {
        DiagStep(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + ": its summon " + std::to_string(reach.Summoned)
            + " acts on it within " + std::to_string(uint32(reach.Range)) + " yd",
            std::to_string(uint32(distance)) + " yd away");
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    // In place next to the target: the item's own cooldown (57991: 6 s category cooldown) is a wait at
    // it, not a cast refused with SPELL_FAILED_NOT_READY every throttle window.
    if (bot->GetSpellHistory()->HasCooldown(spellId, item->GetEntry()))
    {
        if (bot->isMoving())
            bot->StopMoving();
        RefreshStepBudget(state, now);
        return true;
    }
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    BotAI::FaceForAction(bot, target);
    bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "summon_near")
        .UInt("item", guideItemId).UInt("spell", spellId).UInt("summon", reach.Summoned)
        .Real("distance", distance).Real("range", reach.Range).Emit();
    RefreshStepBudget(state, now);
    return true;
}

bool BotQuestMgr::UseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    // Only a quest the item cannot be aimed at: no objective at all (Quest::GetObjectives empty), so
    // its credit is an event (QUEST_FLAGS_COMPLETION_EVENT) the item's own spell sets going.
    if (!quest || !quest->GetObjectives().empty())
        return false;

    if (state.SceneStep != state.Step)
    {
        state.SceneStep = state.Step;
        state.SceneUseMs = 0;
        state.SceneUses = 0;
        state.SceneSeated = false;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
    }

    uint32 const now = getMSTime();
    if (state.SceneUseMs)
    {
        uint32 const holdMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Questing.SceneHoldSeconds", 120))) * IN_MILLISECONDS;
        uint32 const elapsed = getMSTimeDiff(state.SceneUseMs, now);
        // The scene is running while the bot rides its vehicle (42500 seats the bot; its
        // "passenger removed" event despawns the actors), else until the hold runs out. A cast still
        // in flight (the item's own cast time) is part of it.
        if (bot->GetVehicle() && !state.SceneSeated)
        {
            state.SceneSeated = true;
            InteractEv("use", bot, state, bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0, ObjectGuid::Empty, questId, "seated")
                .UInt("item", guideItemId).UInt("ms_after_use", elapsed).Emit();
        }
        if (bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING) || elapsed < holdMs)
        {
            if (bot->isMoving())
                bot->StopMoving();
            RefreshStepBudget(state, now);
            return true;
        }
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "scene_ended_no_credit")
            .UInt("item", guideItemId).UInt("seconds", elapsed / IN_MILLISECONDS).UInt("use_no", state.SceneUses).Emit();
        if (state.SceneUses >= 2)
            return false;                       // the give-up path below records it
        state.SceneUseMs = 0;                   // the scene may have been cut short: use it again
    }

    int32 const used = WalkAndUseSceneItem(bot, state, step, questId, guideItemId);
    if (used < 0)
        return false;
    if (used > 0)
    {
        state.SceneUseMs = now;
        ++state.SceneUses;
        RefreshStepBudget(state, now);
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "holding").UInt("item", guideItemId).UInt("use_no", state.SceneUses).Emit();
    }
    return true;
}

bool BotQuestMgr::DoSelfBuffUse(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo)
        return false;
    if (state.SelfBuffStep != state.Step || state.SelfBuffKey != state.EvStepOpenMs)
    {
        state.SelfBuffStep = state.Step;
        state.SelfBuffKey = state.EvStepOpenMs;
        state.SelfBuffFails = 0;
        state.SelfBuffCasts = 0;
        state.SelfBuffWalkPoint = -1;
    }

    // Done on the aura (the skip pass normally sees it first, through the row's complete condition).
    if (bot->HasAura(spellId))
    {
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "done").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).UInt("casts", state.SelfBuffCasts).UInt("area", bot->GetAreaId()).Emit();
        state.EvDoneWhy = "aura_up";
        Advance(bot, state);
        return true;
    }

    // A use in flight: NoteSelfBuffAura confirms it (or counts it failed) within its window.
    if (state.SelfBuffPendingKind || bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    if (state.SelfBuffFails >= SELF_BUFF_MAX_FAILS)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId) + ") used "
            + std::to_string(state.SelfBuffCasts) + " time(s), " + std::to_string(state.SelfBuffFails) + " without the aura (area "
            + std::to_string(bot->GetAreaId()) + ")";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "casts_failed").UInt("fails", state.SelfBuffFails).Emit();
        RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        return true;
    }

    Item* item = FindSelfBuffItem(bot, step.ItemId, spellId);
    if (!item)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
            + ") is not in the bags";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "no_item").Emit();
        RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        return true;
    }

    // Where the spell may be cast is the core's own rule (SpellInfo::CheckLocation: RequiredAreasID, flying-only,
    // instance kind). Off it, the bot walks to the first point of the row's step group - its own, then each later
    // located row of the same step_order - that lies inside; with none inside, to each of them in turn.
    SpellCastResult const where = spellInfo->CheckLocation(bot->GetMapId(), bot->GetZoneId(), bot->GetAreaId(), bot);
    if (where != SPELL_CAST_OK)
    {
        struct Candidate { uint32 Index; float X, Y, Z; uint32 Area; bool Inside; };
        std::vector<Candidate> points;
        for (uint32 i = state.Step; state.Route && i < state.Route->Steps.size(); ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (i != state.Step && row.Order != step.Order)
                break;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
                continue;
            uint32 const area = bot->GetMap()->GetAreaId(bot->GetPhaseShift(), x, y, z);
            uint32 const zone = bot->GetMap()->GetZoneId(bot->GetPhaseShift(), x, y, z);
            points.push_back({ i, x, y, z, area, spellInfo->CheckLocation(bot->GetMapId(), zone, area, bot) == SPELL_CAST_OK });
        }
        Candidate const* target = nullptr;
        // A point already reached that still fails the check (its probed height read another floor's area) is passed.
        for (Candidate const& c : points)
            if (c.Inside && bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f)
            {
                target = &c;
                break;
            }
        if (!target)
            for (Candidate const& c : points)
                if (bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f && int32(c.Index) >= state.SelfBuffWalkPoint)
                {
                    target = &c;
                    break;
                }
        if (!target)
        {
            std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
                + ") cannot be used here (cast result " + std::to_string(uint32(where)) + ", area " + std::to_string(bot->GetAreaId())
                + ") and no point of step group " + std::to_string(step.Order) + " lies where it can";
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).Str("reason", "no_point_in_area").UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId())
                .UInt("points", points.size()).Emit();
            RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            return true;
        }
        if (state.SelfBuffWalkPoint != int32(target->Index))
        {
            state.SelfBuffWalkPoint = int32(target->Index);
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "walking").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId()).UInt("point_step", target->Index)
                .UInt("point_area", target->Area).Bool("point_inside", target->Inside).Real("x", target->X).Real("y", target->Y)
                .Real("z", target->Z).Real("yards", bot->GetDistance(target->X, target->Y, target->Z)).Emit();
            DiagStep(bot, state, "self-buff item " + std::to_string(step.ItemId) + " cannot be used in area " + std::to_string(bot->GetAreaId())
                + " (cast result " + std::to_string(uint32(where)) + "): walking to step " + std::to_string(target->Index) + "'s point (area "
                + std::to_string(target->Area) + (target->Inside ? ", inside" : ", outside") + ")");
        }
        WalkToTarget(bot, state, target->X, target->Y, target->Z);
        return true;
    }

    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // The item's cooldown or the global cooldown is a wait, not a failed use.
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return true;

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    ++state.SelfBuffCasts;
    InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff").UInt("item", step.ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
        .UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
        .Real("z", bot->GetPositionZ()).UInt("use_no", state.SelfBuffCasts).Emit();
    if (result == SPELL_CAST_OK)
    {
        state.SelfBuffPendingKind = 1;
        state.SelfBuffPendingSpell = spellId;
        state.SelfBuffPendingItem = step.ItemId;
        state.SelfBuffPendingQuest = questId;
        state.SelfBuffPendingMs = getMSTime();
    }
    else
    {
        ++state.SelfBuffFails;
        DiagStep(bot, state, "self-buff item " + std::to_string(step.ItemId) + " use failed: cast result " + std::to_string(uint32(result)));
    }
    return true;
}

bool BotQuestMgr::KeepSelfBuffUp(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route)
        return false;
    if (state.KeepUpRoute != state.Route || state.KeepUpStep != state.Step || state.KeepUpOpenMs != state.EvStepOpenMs)
    {
        state.KeepUpRoute = state.Route;
        state.KeepUpStep = state.Step;
        state.KeepUpOpenMs = state.EvStepOpenMs;
        state.KeepUpQuest = 0;
        state.KeepUpItem = 0;
        state.KeepUpSpell = 0;
        state.KeepUpUseStep = 0;
        state.KeepUpFails = 0;
        state.KeepUpStopLogged = false;
        // The row's quest, and the nearest earlier self-buff use row of that quest (a self-buff row is its own
        // action's: DoSelfBuffUse).
        uint32 const quest = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
        if (quest && !SelfBuffUseSpell(step))
            for (uint32 i = std::min<uint32>(state.Step, uint32(state.Route->Steps.size())); i-- > 0;)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                if (row.QuestId != quest)
                    continue;
                if (uint32 const spell = SelfBuffUseSpell(row))
                {
                    state.KeepUpQuest = quest;
                    state.KeepUpItem = row.ItemId;
                    state.KeepUpSpell = spell;
                    state.KeepUpUseStep = i;
                    break;
                }
            }
    }
    if (!state.KeepUpSpell)
        return false;
    if (bot->GetQuestStatus(state.KeepUpQuest) != QUEST_STATUS_INCOMPLETE)
    {
        if (!state.KeepUpStopLogged)
        {
            state.KeepUpStopLogged = true;
            InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, "stopped").Str("kind", "self_buff_keepup")
                .UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("quest_status", uint32(bot->GetQuestStatus(state.KeepUpQuest)))
                .Emit();
        }
        return false;
    }
    if (bot->HasAura(state.KeepUpSpell) || state.SelfBuffPendingKind || state.KeepUpFails >= SELF_BUFF_MAX_FAILS
        || bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(state.KeepUpSpell, DIFFICULTY_NONE);
    Item* item = FindSelfBuffItem(bot, state.KeepUpItem, state.KeepUpSpell);
    if (!spellInfo || !item)
        return false;
    // Outside the spell's area (the walk back from the graveyard) the bot carries on; it is checked again each tick.
    if (spellInfo->CheckLocation(bot->GetMapId(), bot->GetZoneId(), bot->GetAreaId(), bot) != SPELL_CAST_OK)
        return false;
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return false;
    if (BotTravelMgr::InAir(bot))
        return false;   // item 1059: no dismount in the air; the travel lands it first
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff_keepup").UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("cast_result", uint32(result))
        .UInt("use_step", state.KeepUpUseStep).Str("action", ActionName(step.Action)).UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId())
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Bool("moving", bot->isMoving()).Emit();
    if (result != SPELL_CAST_OK)
    {
        ++state.KeepUpFails;
        return false;
    }
    state.SelfBuffPendingKind = 2;
    state.SelfBuffPendingSpell = state.KeepUpSpell;
    state.SelfBuffPendingItem = state.KeepUpItem;
    state.SelfBuffPendingQuest = state.KeepUpQuest;
    state.SelfBuffPendingMs = getMSTime();
    return true;
}

void BotQuestMgr::NoteSelfBuffAura(Player* bot, State& state)
{
    if (!state.SelfBuffPendingKind)
        return;
    char const* const kind = state.SelfBuffPendingKind == 2 ? "self_buff_keepup" : "self_buff";
    uint32 const waited = getMSTimeDiff(state.SelfBuffPendingMs, getMSTime());
    if (Aura const* aura = bot->GetAura(state.SelfBuffPendingSpell))
    {
        InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "aura_up").Str("kind", kind)
            .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
            .Int("aura_ms", aura->GetDuration()).UInt("area", bot->GetAreaId()).Emit();
        state.SelfBuffPendingKind = 0;
        return;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || waited < SELF_BUFF_CONFIRM_MS)
        return;
    InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "no_aura").Str("kind", kind)
        .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
        .UInt("area", bot->GetAreaId()).Emit();
    if (state.SelfBuffPendingKind == 2)
        ++state.KeepUpFails;
    else
        ++state.SelfBuffFails;
    state.SelfBuffPendingKind = 0;
}

namespace
{
    /// Item 794: how far around a scene step's point its item spell's spell-focus object is looked for.
    constexpr float SCENE_FOCUS_SEARCH_RANGE = 60.0f;

    /// The nearest spawned spell-focus gameobject of one focus type (GameObjectFocusCheck without its
    /// in-radius test: the bot is walking to it, not yet casting).
    class NearestSpellFocus
    {
    public:
        NearestSpellFocus(WorldObject const* bot, uint32 focusId, float range) : _bot(bot), _focusId(focusId), _range(range) { }

        bool operator()(GameObject* go)
        {
            if (go->GetGOInfo()->GetSpellFocusType() != _focusId || !go->isSpawned() || !_bot->IsWithinDist(go, _range))
                return false;
            _range = _bot->GetDistance(go);
            return true;
        }

    private:
        WorldObject const* _bot;
        uint32 _focusId;
        float _range;
    };
}

int32 BotQuestMgr::WalkAndUseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId)
        return -1;

    // The scene plays where the guide's point is (the back of Jangolode Mine): walk there first. The
    // point is resolved once, from where the walk starts: re-resolved from a bot already on the hill
    // above the cave it would be the hilltop (ResolveCoordinate probes from the bot's own height).
    if (state.SceneWalkStep != state.Step)
    {
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.SceneX, state.SceneY, state.SceneZ))
            return -1;
    }
    float x = state.SceneX, y = state.SceneY, z = state.SceneZ;

    // A scene spell that needs a spell focus (79262 Summon Lou's House: focus 1672, the Jangolode Mine
    // Spell Focus at the back of the cave) is cast at that object. The guide point's height is a probe
    // from wherever the walk started: from the hill above the cave it is the hillside (z 45.5 against the
    // focus' 38.1 and the bot's 51.5), which the bot never comes within BOT_ARRIVE_RANGE of. Near the
    // point, the focus object itself is the target, and the use is due once the core's own focus check
    // (radius and line of sight) would pass.
    GameObject* focus = nullptr;
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE); spellInfo && spellInfo->RequiresSpellFocus
        && bot->GetExactDist2d(x, y) <= SCENE_FOCUS_SEARCH_RANGE)
    {
        NearestSpellFocus check(bot, spellInfo->RequiresSpellFocus, SCENE_FOCUS_SEARCH_RANGE);
        Trinity::GameObjectLastSearcher<NearestSpellFocus> searcher(bot, focus, check);
        Cell::VisitGridObjects(bot, searcher, SCENE_FOCUS_SEARCH_RANGE);
    }
    if (focus)
    {
        x = focus->GetPositionX();
        y = focus->GetPositionY();
        z = focus->GetPositionZ();
        if (state.SceneFocusStep != state.Step)
        {
            state.SceneFocusStep = state.Step;
            InteractEv("use", bot, state, focus->GetEntry(), focus->GetGUID(), questId, "needs_focus").UInt("item", guideItemId)
                .UInt("gameobject", focus->GetEntry()).UInt("focus_type", focus->GetGOInfo()->GetSpellFocusType())
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(focus)).Emit();
        }
    }
    bool const arrived = focus
        ? (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE
            || (focus->IsWithinDist(bot, focus->GetGOInfo()->GetSpellFocusRadius() - BOT_ARRIVE_RANGE) && bot->IsWithinLOSInMap(focus)))
        : bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE;
    if (!arrived)
    {
        if (state.SceneWalkStep != state.Step)
        {
            state.SceneWalkStep = state.Step;
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "walking_to_scene").UInt("item", guideItemId)
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(x, y, z)).Emit();
        }
        WalkToTarget(bot, state, x, y, z);
        return 0;
    }

    if (HoldForLanding(bot, state))
        return 0;       // item 1059: no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (bot->isMoving())
        bot->StopMoving();
    SpellCastTargets targets;
    targets.SetUnitTarget(bot);
    bot->CastItemUseSpell(item, spellId, targets, ObjectGuid::Empty, {});
    InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").UInt("item", guideItemId).UInt("spell", spellId)
        .Real("yards", bot->GetDistance(x, y, z)).Emit();
    return 1;
}

namespace
{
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

    /// Item 799: how far around the bot the step's actors are looked for (the Westfall Thugs stand ~5 yd
    /// from the areatrigger's centre; a scene's actors are inside its phase around the point).
    constexpr float SCRIPTED_EVENT_ACTOR_RANGE = 40.0f;
    // Item 799: how often one step's event is started again after it ended without this bot's credit
    // (another player was its invoker); each start then has its own two sends.
    constexpr uint8 SCRIPTED_EVENT_MAX_REARMS = 3;
    /// The margin after a known hold before the hold is over without its signal: a fifth of the hold, at
    /// least 10 s (the server's event timers run on its own update, the bot's tick on another).
    /// Longest a bot waits inside a trigger for the script's reset (an actor alive again) before it gives up.
    constexpr uint32 SCRIPTED_EVENT_RESET_WAIT_MS = 120 * IN_MILLISECONDS;
    uint32 ScriptedEventMarginMs(uint32 holdMs) { return std::max<uint32>(10 * IN_MILLISECONDS, holdMs / 5); }
    /// Item 981: how long a bot standing at a spawned areatrigger's centre waits for its inside set to take it
    /// (the trigger's own update adds it) before the event is the step's own path's.
    constexpr uint32 SCRIPTED_EVENT_INSIDE_WAIT_MS = 10 * IN_MILLISECONDS;

    /// Item 981: an event started by a place (a client areatrigger or a spawned one): one entry runs it once, so a
    /// later step of the same quest naming the same trigger is the same event.
    bool IsLocationEventTrigger(BotGuideEventTrigger t)
    {
        return t == BotGuideEventTrigger::AreaTrigger || t == BotGuideEventTrigger::AtSpawn;
    }

    /// Item 981: remember that this bot held through (or got credit from) a location-triggered event.
    template <typename StateT>
    void NoteLocationEventDone(StateT& state, BotGuideStep const& step)
    {
        if (!IsLocationEventTrigger(step.EventTrigger))
            return;
        state.EventDoneQuest = step.QuestId;
        state.EventDoneTrigger = uint8(step.EventTrigger);
        state.EventDoneTriggerId = step.EventTriggerId;
    }

    /// Item 916: the creature entries a scripted event's kill row stands for - every id its target line names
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
    // Item 916: each kill row's every id and the creatures crediting its MONSTER objective.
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

    // Item 803: the event's talk phase. An areatrigger event's actors stand there immune whether or not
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
    // Item 803: the act phase of this step's event only - its actors are then fought even in another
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
    // Item 981: the row's own objective (Zygor's 1-based `|q q/n`): a quest whose other objectives are still open
    // (46727: 337817 credits at the end of the conversation while 337818 waits for the click) has this row's event over.
    if (step.ObjectiveIndex >= 1)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                return objective->StorageIndex < 0 ? bot->IsQuestObjectiveComplete(step.QuestId, objective->ID)
                                                   : bot->GetQuestObjectiveData(*objective) >= objective->Amount;
    return false;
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
        DiagStep(bot, state, "scripted event " + trigger + ": at the step point but outside the areatrigger; walking to its centre");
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
            DiagStep(bot, state, "scripted event " + trigger + ": at the areatrigger's centre for "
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
        state.EventSends = 0;
        state.EventRearms = 0;
        state.EventResetWaitMs = 0;
        state.EventSeated = false;
        state.EventWalkLogged = false;
        state.EventAtCentre = false;
        state.EventInsideWaitMs = 0;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
        // Item 981: the same place's event already ran for this quest (an earlier step held through it or got its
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
                // A scene item used mid-fight does not seat the bot (the slice's first staged 26228 use: no
                // vehicle, a whole hold lost before the retry): the fight comes first, the use after it.
                if (bot->IsInCombat())
                    return true;
                int32 const used =WalkAndUseSceneItem(bot, state, step, questId, step.EventTriggerId);
                if (used < 0)
                {
                    DiagStep(bot, state, "scripted event " + trigger + ": the item or the step point is missing");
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
                    DiagStep(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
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
                    return true;    // item 1059: no dismount in the air: wait for the landing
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
                    DiagStep(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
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
                    return true;    // item 1059: no dismount in the air: wait for the landing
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
                WorldObject* target = step.EventTrigger == BotGuideEventTrigger::Talk
                    ? static_cast<WorldObject*>(bot->FindNearestCreature(step.EventTriggerId, INTERACTION_DISTANCE))
                    : static_cast<WorldObject*>(bot->FindNearestGameObject(step.EventTriggerId, INTERACTION_DISTANCE));
                if (!target)
                    return false;
                state.EventPhase = 1;
                state.EventStartMs = now;
                ++state.EventSends;
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "started").UInt("quest", questId)
                    .Str("trigger", trigger).UInt("hold_ms", step.EventHoldMs).Str("hold_src", step.EventHoldSrc.empty() ? "none" : step.EventHoldSrc)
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

    uint32 const capMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Questing.SceneHoldSeconds", 120))) * IN_MILLISECONDS;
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

bool BotQuestMgr::UseStepPointGameObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    // A use already made: wait for the cast (and the teleport it may start) to
    // land the credit, then move on.
    if (state.GoUseBefore >= 0)
    {
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, questId) > state.GoUseBefore)
        {
            InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, questId, "credited").UInt("gameobject", state.GoUseEntry).Emit();
            Advance(bot, state);
            return true;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.GoUseMs, getMSTime()) < 10 * IN_MILLISECONDS)
            return true;
        DiagStep(bot, state, "gameobject " + std::to_string(state.GoUseEntry) + " credited nothing for quest "
            + std::to_string(questId));
        return false;
    }

    if (step.GameObjectId || !step.HasCoordinate() || state.ObjectiveCreditStalled || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    if (GetSpawnlessMonsterObjectives(bot, questId).empty())
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;

    constexpr float USE_OBJECT_RANGE = 15.0f;
    // Walk to the height of the object standing at the point, not to whatever floor the
    // top-down probe found there (item 613).
    if (GameObject* pointObject = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE))
        if (std::fabs(pointObject->GetPositionZ() - z) > 10.0f)
            z = pointObject->GetPositionZ();

    if (bot->GetExactDist2d(x, y) > USE_OBJECT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    GameObject* go = FindObjectiveGameObject(bot, x, y, bot->GetPositionZ(), USE_OBJECT_RANGE);
    if (!go)
        go = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE);
    if (!go)
    {
        DiagStep(bot, state, "no scripted gameobject within " + std::to_string(uint32(USE_OBJECT_RANGE))
            + " yd of the use point for quest " + std::to_string(questId));
        return false;
    }

    if (!go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        DiagStep(bot, state, "walking to gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry())
            + ") to use it for quest " + std::to_string(questId));
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    state.GoUseBefore = GetQuestObjectiveTotal(bot, questId);
    state.GoUseEntry = go->GetEntry();
    state.GoUseMs = getMSTime();
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), questId, "used").UInt("gameobject", go->GetEntry()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, questId);    // item 761
    return true;
}

/// Item 884: a `cast` step casts the spell it names. A spell that only opens a trade-skill window
/// (SPELL_EFFECT_TRADE_SKILL: Runeforging 53428) stands for using that window, which a bot has none of: it
/// casts one known ability of the same skill line instead - an item-enchant one (a rune) on the equipped
/// main-hand. A spell focus the cast needs (the Runeforge) is walked to first; with none, the step's point.
/// The step advances once the quest's objective total rises (or at once when no quest is open).
/// Returns true while the step is acting. False with \a failure set is a soft failure (spell not known, no
/// known item-enchant ability, no credit): the caller skips the step. \a castError is also set when
/// the core rejected the cast (a SpellCastResult error): the caller fails the step.
bool BotQuestMgr::CastStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string& failure, bool& castError)
{
    bool const questOpen = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    if (state.CastSpell)
    {
        bool const credited = !questOpen
            || (state.CastBefore >= 0 && GetQuestObjectiveTotal(bot, questId) > state.CastBefore);
        if (credited)
        {
            InteractEv("cast", bot, state, state.CastSpell, ObjectGuid::Empty, questId, "credited")
                .UInt("spell", state.CastSpell).Emit();
            state.CastBefore = -1;
            state.CastSpell = 0;
            Advance(bot, state);
            return true;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported()
            || getMSTimeDiff(state.CastMs, getMSTime()) < 10 * IN_MILLISECONDS)
            return true;
        failure = "spell " + std::to_string(state.CastSpell) + " credited nothing for quest "
            + std::to_string(questId);
        DiagStep(bot, state, failure);
        state.CastBefore = -1;
        state.CastSpell = 0;
        return false;
    }

    if (questId && !questOpen)
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    SpellInfo const* stepSpell = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
    if (!stepSpell || !bot->HasSpell(step.SpellId))
    {
        failure = "cast step spell " + std::to_string(step.SpellId) + " is not known";
        DiagStep(bot, state, failure);
        return false;
    }

    uint32 castId = step.SpellId;
    Item* targetItem = nullptr;
    if (stepSpell->HasEffect(SPELL_EFFECT_TRADE_SKILL))
    {
        castId = 0;
        Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        SkillLineAbilityMapBounds const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(step.SpellId);
        for (auto itr = bounds.first; itr != bounds.second && !castId && weapon; ++itr)
            if (std::vector<SkillLineAbilityEntry const*> const* abilities = sDB2Manager.GetSkillLineAbilitiesBySkill(itr->second->SkillLine))
                for (SkillLineAbilityEntry const* ability : *abilities)
                {
                    if (uint32(ability->Spell) == step.SpellId || !bot->HasSpell(ability->Spell))
                        continue;
                    SpellInfo const* recipe = sSpellMgr->GetSpellInfo(ability->Spell, DIFFICULTY_NONE);
                    if (!recipe || !recipe->HasEffect(SPELL_EFFECT_ENCHANT_ITEM))
                        continue;
                    castId = ability->Spell;
                    targetItem = weapon;
                    break;
                }
        if (!castId)
        {
            failure = "trade skill spell " + std::to_string(step.SpellId)
                + " has no known item-enchant ability for the equipped main-hand";
            DiagStep(bot, state, failure);
            return false;
        }
    }

    SpellInfo const* castInfo = sSpellMgr->GetSpellInfo(castId, DIFFICULTY_NONE);
    if (uint32 const focus = castInfo->RequiresSpellFocus)
    {
        // The nearest spawned focus of that type: walk into its radius.
        constexpr float FOCUS_SEARCH_RANGE = 60.0f;
        std::list<GameObject*> objects;
        bot->GetGameObjectListWithEntryInGrid(objects, 0, FOCUS_SEARCH_RANGE);
        GameObject* nearest = nullptr;
        for (GameObject* go : objects)
            if (go->isSpawned() && go->GetGOInfo()->GetSpellFocusType() == focus
                && (!nearest || bot->GetExactDist(go) < bot->GetExactDist(nearest)))
                nearest = go;
        if (nearest)
        {
            float const radius = std::max(1.0f, float(nearest->GetGOInfo()->GetSpellFocusRadius()) - 1.0f);
            if (!nearest->IsWithinDist(bot, radius))
            {
                WalkToTarget(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
                return true;
            }
        }
        else if (step.HasCoordinate())
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetExactDist2d(x, y) > 5.0f)
            {
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }
    }

    // The step opens on the travel's arrival, while the last leg's spline is still running: a cast now
    // fails SPELL_FAILED_MOVING. Stop, as a player stops before casting, and cast on the next tick.
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        DiagStep(bot, state, "cast step spell " + std::to_string(castId) + " (step spell "
            + std::to_string(step.SpellId) + ") waits for the bot to stop moving");
        return true;
    }

    // A bot arriving on its travel mount: the core refuses a mounted cast (SPELL_FAILED_NOT_MOUNTED) of a
    // spell without SPELL_ATTR0_ALLOW_WHILE_MOUNTED. Dismount, as the quest-item paths do, before casting.
    if (HoldForLanding(bot, state))
        return true;    // item 1059: no dismount in the air: wait for the landing
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !castInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);

    // The spell's own cooldown or the global cooldown (a bound row recasting right after its skip, a
    // rotation cast just before the step) is a wait, not a cast error: a cast now fails
    // SPELL_FAILED_NOT_READY. Cast once it is ready; the step's watchdog bounds a long cooldown.
    if (!bot->GetSpellHistory()->IsReady(castInfo) || bot->GetSpellHistory()->HasGlobalCooldown(castInfo))
        return true;

    int32 const before = questOpen ? int32(GetQuestObjectiveTotal(bot, questId)) : -1;
    SpellCastResult const result = targetItem
        ? bot->CastSpell(CastSpellTargetArg(targetItem), castId)
        : bot->CastSpell(bot, castId);
    if (result != SPELL_CAST_OK)
    {
        failure = "cast step spell " + std::to_string(castId) + " (step spell "
            + std::to_string(step.SpellId) + ") failed: " + std::to_string(uint32(result));
        castError = true;
        DiagStep(bot, state, failure);
        return false;
    }
    state.CastBefore = before;
    state.CastSpell = castId;
    state.CastMs = getMSTime();
    InteractEv("cast", bot, state, castId, ObjectGuid::Empty, questId, "cast")
        .UInt("spell", castId).UInt("step_spell", step.SpellId).Emit();
    return true;
}

/// Item 1021: count the core's refusals of a quest item used on its target; the step fails with
/// PROBLEM_ITEM_USE_REFUSED after SELF_BUFF_MAX_FAILS consecutive non-transient ones.
void BotQuestMgr::NoteItemUseResult(Player* bot, State& state, uint32 questId, uint32 itemId, uint32 spellId, uint32 targetEntry, SpellCastResult result)
{
    if (state.ItemUseStep != state.Step || state.ItemUseKey != state.EvStepOpenMs)
    {
        state.ItemUseStep = state.Step;
        state.ItemUseKey = state.EvStepOpenMs;
        state.ItemUseFails = 0;
    }
    if (result == SPELL_CAST_OK)
    {
        state.ItemUseFails = 0;
        return;
    }
    if (IsTransientItemUseResult(result) || ++state.ItemUseFails < SELF_BUFF_MAX_FAILS)
        return;
    std::string const detail = "item " + std::to_string(itemId) + " (spell " + std::to_string(spellId) + ") on " + std::to_string(targetEntry)
        + " refused by the core " + std::to_string(state.ItemUseFails) + " time(s) in a row: SpellCastResult " + std::to_string(uint32(result));
    RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    FailStep(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
}

bool BotQuestMgr::TryUseQuestItemOnObjective(Player* bot, State& state, uint32 questId, uint32 guideItemId)
{
    if (!bot || !questId)
        return false;

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE
        || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        return false;

    // While the item's cast/channel is in flight, wait it out instead of
    // starting another one (the extinguisher channels for 5 seconds).
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    // Throttle failed attempts so a bad cast (line of sight, cooldown, ...)
    // does not fire the item every action tick.
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && now - state.LastItemUseMs < 1500)
        return true;

    // The guide's item first; then any carried item that is *this quest's* (see
    // IsQuestItemForQuest). An unrelated quest item must not be used: it credits nothing and, by
    // reporting "busy", used to keep the step looping until its watchdog fired.
    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId || !IsQuestItemForQuest(item, spellId, quest, guideItemId))
        return false;
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;       // item 1021: the spell's reagents (7 x 48106) are still being collected

    // Item 484: the item is aimed only at an objective it serves. A spell that credits an objective
    // through its own effect serves that objective alone - and once it is full the item is not used
    // at all (191763's disguise, KILL_CREDIT 187351, was cast 180 times at Matriarch Avethyra, the
    // quest's *kill* objective). A guide item (`##id` on a bound row) serves the row's `|q` pairs.
    std::vector<uint32> served;
    bool selfCast = false;
    GetItemCreditedObjectives(spellId, GetQuestItemCastSpell(item, spellId), quest, served, selfCast);
    if (!served.empty())
    {
        QuestObjective const* open = nullptr;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (std::find(served.begin(), served.end(), objective.ID) != served.end()
                && (objective.StorageIndex < 0
                    ? !bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective.ID)
                    : bot->GetQuestObjectiveData(objective) < objective.Amount))
            {
                open = &objective;
                break;
            }
        if (!open)
            return false;       // what the item credits is full: nothing to use it for

        if (selfCast)
        {
            // The credit lands on the caster: no target to aim at. One cast per retry window - a
            // credit that did not land (sequenced behind another objective) is not spammed.
            if (state.ItemSelfCastMs && getMSTimeDiff(state.ItemSelfCastMs, now) < ITEM_SELF_CREDIT_RETRY_MS)
                return true;
            state.LastItemUseMs = now;
            state.ItemSelfCastMs = now;
            if (HoldForLanding(bot, state))
                return true;    // item 1059: no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).UInt("objective", open->ID).UInt("objective_entry", open->ObjectID).Emit();
            return true;
        }
    }
    else if (guideItemId && item->GetEntry() == guideItemId && state.Route && state.Step < state.Route->Steps.size()
        && state.Route->Steps[state.Step].Bound)
    {
        BotGuideStep const& row = state.Route->Steps[state.Step];
        auto const addPair = [&](uint32 pairQuest, int32 index)
        {
            auto const& objs = quest->GetObjectives();
            if (pairQuest == questId && index >= 1 && size_t(index) <= objs.size())
                served.push_back(objs[size_t(index - 1)].ID);     // Zygor's 1-based objective index
        };
        if (row.QuestId)
            addPair(row.QuestId, row.ObjectiveIndex);
        for (BotGuideStepCondition const& c : row.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::ObjectiveRemaining
                && c.HasArg1 && c.HasArg2)
                addPair(uint32(c.Arg1), c.Arg2);
    }

    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
            continue;
        if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
            continue;
        if (!served.empty() && std::find(served.begin(), served.end(), objective.ID) == served.end())
            continue;

        WorldObject* target = nullptr;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
            target = bot->FindNearestCreature(objective.ObjectID, BOT_QUEST_ITEM_SEARCH_RANGE, true);
        else
            target = bot->FindNearestGameObject(objective.ObjectID, BOT_QUEST_ITEM_SEARCH_RANGE);

        if (!target)
            continue;

        if (bot->GetDistance(target) > BOT_QUEST_ITEM_RANGE)
        {
            // The item's spell range (200 yd for the extinguisher) is longer
            // than the walk distance, but closing in keeps the bot in line of
            // sight and lets it reach targets outside the search radius.
            WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return true;
        }

        state.LastItemUseMs = now;

        // Stop inside the item's range instead of walking onto the target; the
        // extinguisher's channel must not keep dragging the bot into the fire.
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
        BotAI::FaceForAction(bot, target);

        // A mounted player cannot cast the item's on-use spell (mounted bots were
        // refused every quest item with SPELL_FAILED_NOT_MOUNTED), so step off the
        // mount first.
        if (HoldForLanding(bot, state))
            return true;    // item 1059: no dismount in the air: wait for the landing
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);

        uint32 const castSpell = GetQuestItemCastSpell(item, spellId);

        if (castSpell != spellId)
        {
            // Periodic-trigger wrapper: the triggered spell is the "point and
            // shoot" hit the objective's SmartAI reacts to, so cast it at the
            // target directly (the wrapper only ever targets the caster).
            SpellCastResult const result = bot->CastSpell(target, castSpell);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item_cast")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_spell", castSpell).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
        }
        else
        {
            SpellCastTargets targets;
            if (target->IsCreature())
                targets.SetUnitTarget(target->ToUnit());
            else if (target->IsGameObject())
                targets.SetGOTarget(target->ToGameObject());

            SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
            NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
        }
        return true;
    }

    // The guide's own `use` step, on the item the quest *hands out*, with nothing left to point
    // it at: the on-use spell is then the quest's own action and it acts on its caster. Quest
    // 26746 "A Nose for This Sort of Thing" hands the bot 58165 "Lashtail Raptor Egg Fragment" at
    // accept (quest_template.StartItem + quest_template_addon.ProvidedItemCount 1, so
    // Player::GiveQuestSourceItem puts it in the bags) and using it summons the Lashtail Hatchling
    // (spell 79648 -> creature 42736), whose dig is what creates the Tkashi Fetish (60291, spell
    // 82324) the quest's ITEM objective collects eight of. The loop above found no
    // monster/gameobject objective - the remaining objective is an ITEM one - so before this
    // branch the step never used the item and the objective stayed at 0 forever.
    //
    // The item is the world's deliverer in three shapes, and the gates below are the tests that
    // tell them apart from a quest the world *can* deliver (which must keep its existing path - the
    // `use` step would otherwise stay on this branch forever):
    //  * the objective item has no drop source at all (neither loot table names it). 26746's
    //    Tkashi Fetish is created by the summoned hatchling's own script, and quest 26730
    //    "You Can Take the Murloc Out of the Ocean..." - whose provided Telling-Sphere summons
    //    Emerine but whose 60274 Sea Salt is a real drop - keeps its existing path;
    //  * every creature its loot tables name has no spawn anywhere (ItemSourceCreaturesAreUnspawned):
    //    26731's Heart of Naias (23681) is the loot of Naias (17207), whom the *Gift of Naias*
    //    (23680, the quest's own provided item) summons through its on-use spell's
    //    `SPELL_EFFECT_SEND_EVENT` -> `event_scripts` 10554 `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`.
    //    Nothing else can place him, so the hunt loop above only ever walks to the guide point and
    //    times out (the `objective_no_credit` rows at 21 live hits);
    //  * an incomplete MONSTER objective no kill can deliver (MonsterObjectiveIsUndeliverable):
    //    26674's 315 Stalvan Mistmantle is credited by the Mistmantle Family Ring's own use
    //    (`event_scripts` 25759 `SCRIPT_COMMAND_KILL_CREDIT`), and the ring (59363) is the quest's
    //    provided item; the guide's `use the Mistmantle Family Ring##59363` step is the client's
    //    own instruction for it (25 live hits);
    // and the last one is the same as it was: the item belongs on an interaction target when
    // there is one, which the loop above already tried - *unless* that MONSTER objective cannot
    // be delivered at all (no spawn anywhere, nothing credits it), because then there is no
    // target left to point the item at and the client's own `use` is the summon or the credit.
    // The step stays on this path until the objective is credited, exactly like the extinguisher's
    // "one use per fire" path (`HasIncompleteQuestItemObjective`).
    if (guideItemId && item->GetEntry() == guideItemId && quest->GetSrcItemId() == item->GetEntry())
    {
        uint32 objectiveItemId = 0;

        // An ITEM objective the world cannot drop for this bot: the item is in no loot table at
        // all, or every creature that loots it has no spawn anywhere (a summoned/missing dropper).
        bool const unreachableItemObjective = FindIncompleteItemObjective(bot, questId, objectiveItemId)
            && GetItemSourceGameObjects(objectiveItemId).empty()
            && ItemSourceCreaturesAreUnspawned(objectiveItemId);

        // A MONSTER objective the world cannot deliver: the item's own use is the summon or the
        // credit the client's data spells for it (`event_scripts`: the ring, the Gift of Naias).
        std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
        bool const unreachableMonsterObjective = !undeliverable.empty();

        if (!unreachableMonsterObjective && HasIncompleteInteractionObjective(bot, questId))
            return false;   // the item belongs on that (reachable) target, which the loop above tried

        if (unreachableItemObjective || unreachableMonsterObjective)
        {
            // One use per step entry. The summon the spell starts needs a tick to appear and the
            // credit is the following kill/collect step's business (the guide pairs them: 26731's
            // `use` is followed by its `kill Naias`/`collect Heart of Naias`), so the step is done
            // once the item has been used - casting it every action tick would only pile up
            // summons (the Gift of Naias' event spawns Naias with a 50-minute despawn).
            if (state.ItemUseSelfStep == state.Step)
            {
                Advance(bot, state);
                return true;
            }

            state.LastItemUseMs = now;
            state.ItemUseSelfStep = state.Step;

            // A mounted player cannot cast the item's on-use spell (see the note on the target
            // path above), so step off the mount first.
            if (HoldForLanding(bot, state))
                return true;    // item 1059: no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);

            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).Str("why", unreachableMonsterObjective ? "monster_objective_not_in_world" : "objective_item_no_source")
                .Str("detail", unreachableMonsterObjective ? undeliverable : std::to_string(objectiveItemId)).Emit();
            return true;
        }
    }

    return false;
}

bool BotQuestMgr::RewindToPrerequisite(Player* bot, State& state, uint32 prereqQuestId, uint32 questId)
{
    if (!bot || !state.Route || !prereqQuestId)
        return false;

    // A prerequisite this route already gave up on is skipped as a unit by design, and one rewind
    // per prerequisite per route pass bounds the whole mechanism. Both refusals are logged: this
    // function returning false is what makes the caller write the successor's ledger row, so which
    // refusal fired is the difference between "the route deliberately abandoned the prerequisite"
    // and "the walk back had nowhere to go" (roadmap item 84).
    if (state.GivenUpQuests.count(prereqQuestId))
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "given_up_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("detail", DescribeGiveUpHead(state.GivenUpQuests.at(prereqQuestId))).Emit();
        return false;
    }

    if (!state.PrereqRewound.insert(prereqQuestId).second)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "already_rewound_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Emit();
        return false;
    }

    QuestStatus const status = bot->GetQuestStatus(prereqQuestId);

    // A rewarded or failed quest is not something the bot can still act on - and a rewarded one
    // would not have blocked the accept in the first place.
    if (status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "prereq_status_final").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    // The step of the prerequisite that can make progress: hand it in while it is COMPLETE, take
    // it while it is not on the log, and re-enter its objectives while they are unfinished. Scanned
    // backwards, so the last such step before the cursor wins (a variant `accept` of the same step
    // group is reached first, and skips itself for a class/race it is not for).
    uint32 target = UINT32_MAX;
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId != prereqQuestId)
            continue;

        bool usable = false;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                usable = status == QUEST_STATUS_COMPLETE;
                break;
            case BotGuideAction::Accept:
                usable = status == QUEST_STATUS_NONE;
                break;
            case BotGuideAction::Collect:
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                usable = status == QUEST_STATUS_INCOMPLETE;
                break;
            default:
                break;
        }

        if (usable)
        {
            target = i - 1;
            break;
        }
    }

    if (target == UINT32_MAX)
    {
        std::string const routeSteps = DescribeRouteStepsFor(state, prereqQuestId);

        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_step_can_make_progress").UInt("prereq", prereqQuestId).UInt("quest", questId)
            .Str("route_steps", routeSteps).Bool("has_route_step", !routeSteps.empty()).UInt("cursor", state.Step)
            .Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    state.Step = target;
    state.EvWhy = "rewind";
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;

    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "prereq_step_not_run").UInt("to_step", state.Step).Str("action", ActionName(state.Route->Steps[state.Step].Action))
        .UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
    return true;
}

std::string BotQuestMgr::DescribeGiveUpHead(State::GiveUpNote const& note)
{
    if (note.Reason.empty())
        return std::to_string(note.Head) + " (no ledger row)";

    return std::to_string(note.Head) + " (ledger row '" + note.Reason + "')";
}

std::string BotQuestMgr::DescribeGivenUpBlocker(State const& state, uint32 blocking)
{
    auto const itr = state.GivenUpQuests.find(blocking);
    if (!blocking || itr == state.GivenUpQuests.end())
        return "";

    // This refusal is not the item-83 defect the bare gate text reads like: the predecessor is
    // not merely behind the cursor, the route has already abandoned it for this pass (its own
    // step burned its budget with no credit and the ledger recorded why). Nothing can walk back
    // to satisfy it, so the row names the head of the skip and the head's own ledger row - which
    // is the row a human can act on - and says the successor is skipped with it.
    std::string detail = "; this route already gave up on " + DescribeGiveUpHead(itr->second) + " for this pass";
    if (itr->second.Head != blocking)
        detail += ", and " + std::to_string(blocking) + " was skipped with it";

    return detail + ", so no walk back can satisfy the prerequisite: the quest is skipped until a"
        " later pass can finish quest " + std::to_string(itr->second.Head);
}

std::string BotQuestMgr::DescribeRouteStepsFor(State const& state, uint32 questId)
{
    std::string result;
    if (!state.Route || !questId)
        return result;

    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
        if (state.Route->Steps[i].QuestId == questId)
            result += (result.empty() ? "" : ", ") + std::to_string(uint32(i)) + ":"
                + ActionName(state.Route->Steps[i].Action);

    return result;
}

bool BotQuestMgr::RewindToQuestObjectives(Player* bot, State& state, uint32 questId)
{
    if (!bot || !state.Route || !questId)
        return false;

    // Never rewind into a quest this route already gave up on: the rewind would walk the bot back
    // to the objective steps that cannot credit anything.
    if (state.GivenUpQuests.count(questId))
        return false;

    // A quest whose step already proved unactionable (`objective_step_unactionable`, recorded by
    // DoHint's "nothing left to try" exit) has nothing to rewind *to*: the only step the rewind
    // could land on is the same no-op, so the three rewinds below would spend three turn-in budgets
    // (`Bot.Questing.TurnInTimeout` each - nine minutes at the default) standing at the giver for
    // no change. Give the quest up on the first request instead, naming the row the step produced.
    // This path is defensive: DoHint already gives such a quest up at the step itself, so it is
    // reached only when the cursor resumes *on* the turn-in.
    if (sBotMgr->HasQuestProblem(questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            uint8(bot->GetRace()), uint8(bot->GetClass())))
    {
        FailStep(bot, state, questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            "turn-in of quest " + std::to_string(questId) + " with its objectives open; the ledger's "
            + PROBLEM_OBJECTIVE_STEP_UNACTIONABLE + " row says no step of it can be run, so no rewind can finish it");
        return true;
    }

    if (state.RetryQuestId != questId)
    {
        state.RetryQuestId = questId;
        state.RetryCount = 0;
        state.RetryObjectiveTotal = GetQuestObjectiveTotal(bot, questId);
    }

    // A quest whose objective total has not moved across REWINDS_BEFORE_GIVING_UP rewinds cannot be
    // credited by anything this data offers (a spawn-less objective, a missing drop source, a stale
    // trigger): stop walking back to the same steps - the route gives up on the quest and keeps
    // questing somewhere it can progress.
    //
    // This path is only ever reached from a *turn-in* step (the only caller of this function), so
    // the step watchdog - which covers objective/collect/complete steps - never ran for the quest:
    // the row has to be written here, or the line below would name one the ledger does not have.
    // It did exactly that for quest 26616 ("It's Never Over"): 19 give-ups, zero ledger rows, 19
    // characters holding it INCOMPLETE with `objective total 0`.
    if (state.RetryCount >= REWINDS_BEFORE_GIVING_UP
        && GetQuestObjectiveTotal(bot, questId) == state.RetryObjectiveTotal
        && !state.GivenUpQuests.count(questId))
    {
        char const* const recorded = RecordObjectiveDefect(bot, state, questId,
            " at the give-up after " + std::to_string(state.RetryCount) + " rewind(s)");

        // Item 775: stop at the turn-in (the relog retry first) instead of moving past the quest.
        FailStep(bot, state, questId, recorded ? recorded : PROBLEM_OBJECTIVE_NO_CREDIT,
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId)) + " unchanged after "
            + std::to_string(state.RetryCount) + " rewind(s) to its objective steps");
        return true;
    }

    if (state.RetryCount >= MAX_QUEST_RETRIES)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_rewind_left").UInt("quest", questId).UInt("retries", state.RetryCount).Emit();
        return false;
    }

    // The objective leg of the quest's last block before the turn-in. Item 484: a bound row (an
    // action line bound to its step's `|q`) carries the step's objective itself, so it is the
    // leg to rewind to - the first row of its group - over the block's completion-only line; a
    // bound `talk`/`target` row is such a leg too. (The block's quest-less `kill` the rewind
    // used to prefer is a bound row with the quest now.)
    uint32 rewindIndex = uint32(state.Route->Steps.size());
    uint32 objectiveOrder = uint32(state.Route->Steps.size());
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId == questId)
        {
            bool objectiveLeg = false;
            switch (candidate.Action)
            {
                case BotGuideAction::Objective:
                case BotGuideAction::Collect:
                case BotGuideAction::Complete:
                case BotGuideAction::Kill:
                case BotGuideAction::Mob:
                case BotGuideAction::Use:
                case BotGuideAction::Cast:
                case BotGuideAction::Click:
                    objectiveLeg = true;
                    break;
                case BotGuideAction::Talk:
                case BotGuideAction::Target:
                    objectiveLeg = candidate.Bound;
                    break;
                default:
                    break;
            }
            if (objectiveLeg)
            {
                if (rewindIndex == state.Route->Steps.size())
                {
                    rewindIndex = i - 1;
                    objectiveOrder = candidate.Order;
                }
                else if (candidate.Bound && candidate.Order == objectiveOrder)
                    rewindIndex = i - 1;
            }
        }
        if (rewindIndex != state.Route->Steps.size() && candidate.Order != objectiveOrder)
            break;
    }

    if (rewindIndex != state.Route->Steps.size() && state.Route->Steps[rewindIndex].Bound)
    {
        uint32 first = 0, end = 0;
        BoundGroupRange(state, rewindIndex, first, end);
        rewindIndex = first;
    }

    if (rewindIndex == state.Route->Steps.size())
        return false;

    state.Step = rewindIndex;
    state.EvWhy = "rewind";
    BotGuideStep const& candidate = state.Route->Steps[state.Step];
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
    ++state.RetryCount;

    GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "objectives").UInt("quest", questId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("attempt", state.RetryCount).Emit();
    return true;
}

bool BotQuestMgr::RewindToUnfinishedQuest(Player* bot, State& state)
{
    if (!bot || !state.Route)
        return false;

    if (state.RouteRewinds >= MAX_ROUTE_REWINDS)
        return false;

    for (uint32 i = 0; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (!candidate.QuestId)
            continue;

        if (state.GivenUpQuests.count(candidate.QuestId))
            continue;

        QuestStatus const status = bot->GetQuestStatus(candidate.QuestId);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            continue;

        bool const turnInReady = status == QUEST_STATUS_COMPLETE;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                if (!turnInReady)
                    continue;
                break;
            case BotGuideAction::Objective:
            case BotGuideAction::Collect:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                if (turnInReady)
                    continue;
                break;
            default:
                continue;
        }

        state.Step = i;
        state.EvWhy = "rewind";
        RefreshStepBudget(state, getMSTime());
        state.AttackTarget.Clear();
        state.HasMoveTarget = false;
        state.HazardAvoidCount = 0;
        state.DeathCount = 0;   // a new step starts with a clean death count
        state.RetreatActive = false;
        state.RetreatCount = 0;
        ClearTravelPlan(state);
        state.CursorDirty = true;
        state.Finished = false;
        ++state.RouteRewinds;

        GuideEv("cursor", "rewound", bot, state).Str("result", "requeued").Str("reason", "unfinished_quest").UInt("quest", candidate.QuestId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("rewind", state.RouteRewinds).Emit();
        return true;
    }

    return false;
}

void BotQuestMgr::StopCombat(Player* bot, State& state)
{
    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    state.AttackTarget.Clear();
}

bool BotQuestMgr::AvoidHazards(Player* bot, State& state)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true))
        return false;

    // The scan is the shared detector (roadmap item 139); what is quest-specific
    // is only what must *not* be fled: the mob we are already fighting, and a
    // fire that is the target of an incomplete objective - the bot's quest item
    // will extinguish it, so it must be approached, not avoided. The item is
    // computed once so the per-creature test is cheap.
    std::vector<BotHazard::Hazard> hazards = BotHazard::Collect(bot, BotHazard::SEARCH_RANGE);

    Item* const objectiveItem = FindUsableQuestItem(bot);
    hazards.erase(std::remove_if(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
    {
        // A front arc is a spell being cast, never a quest object.
        if (hazard.Frontal)
            return false;

        Creature* const creature = hazard.Source ? hazard.Source->ToCreature() : nullptr;
        if (!creature)
            return false;

        if (creature == bot->GetVictim())
            return true;

        return objectiveItem && IsIncompleteQuestObjectiveCreature(bot, state.CurrentQuest, creature->GetEntry());
    }), hazards.end());

    // Pick the hazard we are most deeply inside of (smallest distance - radius).
    float threatClearance = 0.0f;
    BotHazard::Hazard const* const threat = BotHazard::Worst(bot, hazards, BotHazard::MARGIN, threatClearance);

    if (!threat)
    {
        if (state.HazardAvoidActive)
        {
            state.HazardAvoidActive = false;
            state.HazardSource.Clear();
            BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "clear").Emit();
        }
        return false;
    }

    float safeX = 0.0f;
    float safeY = 0.0f;
    if (!BotHazard::GetEscapePoint(bot, *threat, BotHazard::MARGIN, BotHazard::BUFFER, safeX, safeY))
        return false;

    float const safeZ = bot->GetPositionZ();

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "cancel_cast")
            .UInt("spell", spell ? spell->GetSpellInfo()->Id : 0u).Str("source", BotHazard::GetSourceName(*threat)).Emit();
        bot->InterruptNonMeleeSpells(false);
    }

    if (!state.HazardAvoidActive)
    {
        state.HazardAvoidActive = true;
        state.HazardSource = threat->Source->GetGUID();
        ++state.HazardAvoidCount;
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "avoiding")
            .Str("source", BotHazard::GetSourceName(*threat)).Real("radius", threat->Radius).Emit();

        // Do not run into the effect while chasing: break off for now. The
        // next DoKill tick re-engages once we are clear.
        if (bot->GetVictim())
            bot->AttackStop();
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
    }

    // MoveTo() is a no-op while already pathing to the same spot.
    MoveTo(bot, state, safeX, safeY, safeZ);
    return true;
}

namespace
{
    /// The step actions that work an objective in the world (the same list the step's travel/interact
    /// budget split reads as an objective leg).
    bool IsObjectiveLegAction(BotGuideAction action)
    {
        return action == BotGuideAction::Kill || action == BotGuideAction::Mob
            || action == BotGuideAction::Collect || action == BotGuideAction::Objective
            || action == BotGuideAction::Complete || action == BotGuideAction::Use
            || action == BotGuideAction::Cast || action == BotGuideAction::Click;
    }

    // Item 812: a corpse lasts `Corpse.Decay.Normal` (300 s); the queue keeps one for 120 s.
    constexpr uint32 LOOT_QUEUE_MAX_MS = 120 * IN_MILLISECONDS;  // a corpse not reached by then is left
    constexpr float LOOT_QUEUE_RANGE = 60.0f;                    // ... and one farther than this
    constexpr float LOOT_REACH = 25.0f;                          // inside the loot manager's own 30 yd
    constexpr float LOOT_COVER = 28.0f;                          // where the bot stands covers a corpse
    constexpr uint32 LOOT_LEG_MAX_MS = 20 * IN_MILLISECONDS;     // a loot leg not done by then loots where it is
}

bool BotQuestMgr::IsGrabAndGoStep(State& state, BotGuideStep const& step)
{
    if (step.Action == BotGuideAction::Click && step.GameObjectId)
        return true;

    // "Needs one": the step's quest objective asks for an amount of 1 - by the guide's objective index,
    // else the objective its item or creature names.
    uint32 const questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return false;
    QuestObjective const* objective = step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        for (QuestObjective const& candidate : quest->GetObjectives())
            if ((step.ItemId && candidate.Type == QUEST_OBJECTIVE_ITEM && uint32(candidate.ObjectID) == step.ItemId)
                || (step.NpcId && candidate.Type == QUEST_OBJECTIVE_MONSTER && uint32(candidate.ObjectID) == step.NpcId))
            {
                objective = &candidate;
                break;
            }
    if (!objective || objective->Amount != 1)
        return false;

    switch (step.Action)
    {
        // A Collect needing one: a gameobject's loot, or a single drop from a creature.
        case BotGuideAction::Collect:
            return (step.ItemId && HasGameObjectLootSource(step.ItemId)) || objective->Type == QUEST_OBJECTIVE_ITEM;
        // A Use or Cast needing one, and any other objective (a kill) that needs one.
        default:
            return true;
    }
}

bool BotQuestMgr::TargetLayerOwns(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    return state && state->Layer.LastRunMs && getMSTimeDiff(state->Layer.LastRunMs, getMSTime()) < 1000;
}

std::string BotQuestMgr::DescribeTargetLayer(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
        return std::string();
    return sBotTargetMgr->Describe(bot, state->Layer, state->LayerHints)
        + Trinity::StringFormat("\nloot queue: {} corpse(s)", state->PendingLoot.size());
}

bool BotQuestMgr::ForceLeave(Player* bot, std::string& error)
{
    State* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
    {
        error = "the bot has no questing state";
        return false;
    }
    return sBotTargetMgr->ForceLeave(bot, state->Layer, state->LayerHints, error);
}

bool BotQuestMgr::GrindStillNeeded(Player* bot, State& state, BotGuideStep const& step) const
{
    if (step.Action == BotGuideAction::Ding)
        return step.DingLevel && bot->GetLevel() < step.DingLevel;

    int32 const delta = sConfigMgr->GetIntDefault("Bot.Questing.MaxTargetLevelDelta", MAX_TARGET_LEVEL_DELTA);
    if (delta < 0)
        return false;
    uint32 entry = 0;
    uint16 const targetLevel = GetStepTargetLevel(bot, state, step, entry);
    return targetLevel && int32(targetLevel) > int32(bot->GetLevel()) + delta;
}

uint32 BotQuestMgr::TargetHintKey(State& state, BotGuideStep const* step) const
{
    // A bound group's rows are worked as one (the cursor moves between them as each runs out of
    // targets), so they share one set of hints: keyed by the group's first row.
    if (!step)
        return UINT32_MAX;
    if (!step->Bound)
        return state.Step;
    uint32 first = 0;
    uint32 end = 0;
    BoundGroupRange(state, state.Step, first, end);
    return first;
}

void BotQuestMgr::BuildTargetHints(Player* bot, State& state, BotGuideStep const* step)
{
    BotTargetHints& hints = state.LayerHints;
    uint32 const cursor = TargetHintKey(state, step);
    if (hints.Step != cursor)
    {
        hints = BotTargetHints();
        hints.Step = cursor;
    }

    uint32 const now = getMSTime();
    hints.ObjectiveLeg = step && IsObjectiveLegAction(step->Action);
    hints.Order = step ? step->Order : 0;
    if (step && !hints.QuestId)
        hints.QuestId = ResolveStepQuest(state, *step);

    // Item 813: a step that takes one thing and leaves plays grab_and_go - a click on a gameobject, or an
    // objective that needs exactly one (a gameobject's loot, a single drop or kill, one use or cast).
    if (!hints.GrabChecked)
    {
        hints.GrabChecked = true;
        hints.GrabAndGo = step && hints.ObjectiveLeg && IsGrabAndGoStep(state, *step);
    }

    // A kill step's named creature is the layer's objective from the step's first tick, not only once `DoKill` runs:
    // the routed trip to the guide point owns every tick until it arrives (`UpdateTravelPlan` returns first), and a
    // layer without the objective fights only what catches it on the way. 14222 Last Stand: the guide point is in
    // the middle of the cathedral's Frenzied Stalker pack, 73 yd from Crowley; a mage whose step opened into that trip
    // walked into the pack and died to 2-4 stalkers, one whose layer had the objective killed them at range from
    // beside Crowley, among the Northgate Rebels. An open objective only: a full row is `DoKill`'s to advance.
    if (step && hints.Entries.empty() && !step->Bound && step->NpcId
        && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob))
    {
        uint32 const questId = ResolveStepQuest(state, *step);
        bool open = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
        if (open && step->QuestId == questId && step->ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
                if (QuestObjective const* objective = GetGuideQuestObjective(quest, step->ObjectiveIndex))
                    open = objective->StorageIndex < 0 ? !bot->IsQuestObjectiveComplete(questId, objective->ID)
                                                       : bot->GetQuestObjectiveData(*objective) < objective->Amount;
        if (open)
        {
            hints.Entries.push_back(step->NpcId);
            hints.QuestId = questId;
        }
    }

    // The hunt point: the guide's coordinate, else the nearest spawn of the step's first objective.
    if (step && hints.ObjectiveLeg)
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!hints.PointTried)
        {
            hints.PointTried = true;
            if (sBotGuideMgr->ResolveCoordinate(bot, *step, x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
        if (!hints.HasPoint && !hints.SpawnTried && !hints.Entries.empty())
        {
            hints.SpawnTried = true;
            if (FindCreatureSpawn(bot, hints.Entries.front(), x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
    }

    // The heading the approach corridor looks along: where the bot is walking, else the hunt point.
    hints.HasHeading = state.HasMoveTarget || hints.HasPoint;
    hints.HeadingX = state.HasMoveTarget ? state.MoveX : hints.X;
    hints.HeadingY = state.HasMoveTarget ? state.MoveY : hints.Y;

    // Sticky kills, refreshed on a timer (an objective that fills drops off the list) - but not
    // while a scripted event of this step holds the bot at its point (item 799).
    if (step && (!hints.StickyMs || getMSTimeDiff(hints.StickyMs, now) >= 2000))
    {
        hints.StickyMs = now;
        bool const eventHolding = step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1;
        if (eventHolding)
            hints.StickyEntries.clear();
        else
            CollectStickyEntries(bot, state, *step, hints.StickyEntries);
    }

    // What the step itself works on is never "in the way" (killing the creature a quest item is
    // used on loses the credit), and a bot an event holds at its point or an escort leads answers
    // its attackers only.
    hints.Protected.clear();
    if (step && step->NpcId && (step->Action == BotGuideAction::Use || step->Action == BotGuideAction::Cast
        || step->Action == BotGuideAction::Click || step->Action == BotGuideAction::Talk
        || step->Action == BotGuideAction::Target))
        hints.Protected.push_back(step->NpcId);
    hints.EventActors = ScriptedEventActorEntries(bot, state, step);
    hints.HoldPosition = (step && step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1)
        || bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;

    hints.Grinding = step && state.GrindStep == state.Step && GrindStillNeeded(bot, state, *step);
    if (hints.Grinding)
    {
        hints.GrindX = state.GrindX;
        hints.GrindY = state.GrindY;
        hints.GrindRadius = std::max(10.0f, sConfigMgr->GetFloatDefault("Bot.Questing.GrindRadius", GRIND_RADIUS_DEFAULT));
    }
}

void BotQuestMgr::ForgetObjectiveRow(State& state)
{
    BotTargetHints& hints = state.LayerHints;
    if (hints.RowEntries.erase(state.Step))
    {
        std::vector<uint32> wanted;
        for (auto const& [row, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
        hints.Entries = std::move(wanted);
    }
}

bool BotQuestMgr::HandObjectivesToLayer(Player* bot, State& state, std::vector<uint32> const& entries, uint32 questId, uint32 itemId)
{
    BotGuideStep const* const step = state.Route && state.Step < state.Route->Steps.size()
        ? &state.Route->Steps[state.Step] : nullptr;
    uint32 const key = TargetHintKey(state, step);

    BotTargetHints& hints = state.LayerHints;
    if (hints.Step != key)
    {
        hints = BotTargetHints();
        hints.Step = key;
    }

    // A bound group's entries are the union of its rows' own (a row that is done drops its share,
    // `ForgetObjectiveRow`); a plain step's are its own.
    std::vector<uint32> wanted = entries;
    if (step && step->Bound)
    {
        hints.RowEntries[state.Step] = entries;
        wanted.clear();
        for (auto const& [row, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
    }
    bool const fresh = hints.Entries != wanted;
    hints.Entries = std::move(wanted);
    hints.QuestId = questId;
    hints.ItemId = itemId;
    if (!fresh)
        return false;
    hints.SpawnTried = false;

    // The layer decided this tick without them: let it decide again with them.
    return RunTargetLayer(bot, state, step);
}

void BotQuestMgr::ApproachUnfoughtObjective(Player* bot, State& state, Creature* target)
{
    float const distance = bot->GetDistance(target);
    std::string const what = "'" + target->GetName() + "' (entry " + std::to_string(target->GetEntry()) + ")";
    if (distance > BOT_APPROACH_RANGE * 0.5f)
    {
        DiagStep(bot, state, "walking to objective " + what + " the target layer has not engaged ("
            + BotSituationName(state.Layer.Situation) + ")", std::to_string(uint32(distance)) + " yd away");
        MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    DiagStep(bot, state, "waiting beside objective " + what + ": it is not the bot's to fight yet (tapped, or in another fight)",
        std::to_string(uint32(distance)) + " yd away");
}

bool BotQuestMgr::ServeLootQueue(Player* bot, State& state)
{
    if (state.PendingLoot.empty() || bot->IsInCombat())
    {
        // A fight (or an empty queue) ends a loot leg; the next lull plans afresh.
        state.LootLegActive = false;
        return false;
    }

    uint32 const now = getMSTime();
    Creature* nearest = nullptr;
    float nearestDistance = 0.0f;
    std::vector<Creature*> corpses;
    for (auto itr = state.PendingLoot.begin(); itr != state.PendingLoot.end();)
    {
        Creature* const corpse = ObjectAccessor::GetCreature(*bot, itr->first);
        float const distance = corpse ? bot->GetDistance(corpse) : 0.0f;
        if (!corpse || corpse->IsAlive() || !bot->isAllowedToLoot(corpse)
            || getMSTimeDiff(itr->second, now) > LOOT_QUEUE_MAX_MS || distance > LOOT_QUEUE_RANGE)
        {
            itr = state.PendingLoot.erase(itr);
            continue;
        }
        corpses.push_back(corpse);
        if (!nearest || distance < nearestDistance)
        {
            nearest = corpse;
            nearestDistance = distance;
        }
        ++itr;
    }
    if (!nearest)
    {
        state.LootLegActive = false;
        return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.Loot.Area", true))
    {
        // One corpse per tick, nearest first, walking to each one out of reach.
        if (nearestDistance > LOOT_REACH)
        {
            DiagStep(bot, state, "walking to loot '" + nearest->GetName() + "' (entry " + std::to_string(nearest->GetEntry()) + ")",
                std::to_string(uint32(nearestDistance)) + " yd away");
            MoveTo(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
            return true;
        }

        // The same looting the step's own kill gets (`LootKilledTarget`): the item objective credit and
        // the emptied hunt spawn.
        ObjectGuid const saved = state.AttackTarget;
        state.AttackTarget = nearest->GetGUID();
        LootKilledTarget(bot, state);
        state.AttackTarget = saved == nearest->GetGUID() ? ObjectGuid::Empty : saved;
        state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
            [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == nearest->GetGUID(); }), state.PendingLoot.end());
        return true;
    }

    // Item 812: area loot. The leg under way: the yards it walked since the last tick.
    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    if (state.LootLegActive)
    {
        float const moved = std::sqrt((bx - state.LootLegLastX) * (bx - state.LootLegLastX)
            + (by - state.LootLegLastY) * (by - state.LootLegLastY));
        if (moved < 20.0f)
            state.LootLegYards += moved;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }

    // The stand spot: the candidate within LOOT_REACH of the most queued corpses, the nearest one
    // on a tie. Candidates are each corpse, the point short of each corpse by LOOT_REACH on the
    // line from the bot, and the midpoint of each pair.
    auto coverAt = [&](float x, float y, float z, float reach)
    {
        uint32 n = 0;
        for (Creature* corpse : corpses)
            if (corpse->GetExactDist(x, y, z) <= reach)
                ++n;
        return n;
    };
    struct Spot { float x, y, z; };
    std::vector<Spot> candidates;
    for (size_t i = 0; i < corpses.size(); ++i)
    {
        Creature* const a = corpses[i];
        candidates.push_back({ a->GetPositionX(), a->GetPositionY(), a->GetPositionZ() });
        float const d = bot->GetExactDist2d(a);
        if (d > LOOT_REACH)
        {
            float const f = (d - (LOOT_REACH - 2.0f)) / d;
            Spot spot{ bx + (a->GetPositionX() - bx) * f, by + (a->GetPositionY() - by) * f,
                bot->GetPositionZ() + (a->GetPositionZ() - bot->GetPositionZ()) * f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
        for (size_t j = i + 1; j < corpses.size(); ++j)
        {
            Creature* const b = corpses[j];
            Spot spot{ (a->GetPositionX() + b->GetPositionX()) / 2.0f, (a->GetPositionY() + b->GetPositionY()) / 2.0f,
                (a->GetPositionZ() + b->GetPositionZ()) / 2.0f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
    }
    Spot best{ bx, by, bot->GetPositionZ() };
    uint32 bestCount = 0;
    float bestDistance = 0.0f;
    for (Spot const& spot : candidates)
    {
        uint32 const n = coverAt(spot.x, spot.y, spot.z, LOOT_REACH);
        float const d = bot->GetExactDist(spot.x, spot.y, spot.z);
        if (n > bestCount || (n == bestCount && d < bestDistance))
        {
            best = spot;
            bestCount = n;
            bestDistance = d;
        }
    }

    // Where the bot stands already covers the chosen set (or the leg is spent): one pass, here.
    uint32 const legs = state.LootLegActive ? 1 : 0;
    bool const legSpent = state.LootLegActive && getMSTimeDiff(state.LootLegStartMs, now) > LOOT_LEG_MAX_MS;
    if (coverAt(bx, by, bot->GetPositionZ(), LOOT_COVER) >= bestCount || legSpent)
    {
        float const yards = state.LootLegActive ? state.LootLegYards : 0.0f;
        state.LootLegActive = false;
        if (bot->isMoving())
            bot->StopMoving();
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, legs, yards, "lull"))
        {
            // Nothing in reach could be opened from here: those corpses are dropped, never re-walked.
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(bx, by, bot->GetPositionZ()) <= LOOT_COVER || legSpent;
                }), state.PendingLoot.end());
        }
        return true;
    }

    // One leg to the stand spot.
    if (!state.LootLegActive)
    {
        state.LootLegActive = true;
        state.LootLegStartMs = now;
        state.LootLegYards = 0.0f;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }
    DiagStep(bot, state, "walking to a loot spot",
        Trinity::StringFormat("{} queued corpse(s) within {:.0f} yd of it, {:.0f} yd away", bestCount, LOOT_REACH, bestDistance));
    if (MoveToArriving(bot, state, best.x, best.y, best.z, 2.0f) == BotMoveOutcome::Arrived)
    {
        // Standing on the spot without covering the set (a height difference): loot what is in reach.
        float const yards = state.LootLegYards;
        state.LootLegActive = false;
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, 1, yards, "lull"))
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(best.x, best.y, best.z) <= LOOT_COVER;
                }), state.PendingLoot.end());
    }
    return true;
}

uint32 BotQuestMgr::RunLootPass(Player* bot, State& state, uint32 legs, float yards, char const* why)
{
    // Every queued corpse within the core's loot range, nearest first.
    std::vector<Creature*> inReach;
    for (auto const& [guid, diedMs] : state.PendingLoot)
        if (Creature* const corpse = ObjectAccessor::GetCreature(*bot, guid))
            if (!corpse->IsAlive() && bot->IsWithinDist(corpse, 30.0f))
                inReach.push_back(corpse);
    std::sort(inReach.begin(), inReach.end(),
        [&](Creature* a, Creature* b) { return bot->GetExactDistSq(a) < bot->GetExactDistSq(b); });

    std::vector<Creature*> opened;
    sBotLootMgr->LootCreatures(bot, inReach, opened);
    if (opened.empty())
        return 0;

    for (Creature* corpse : opened)
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "creature")
            .UInt("entry", corpse->GetEntry()).UInt("guid", corpse->GetGUID().GetCounter()).Str("name", corpse->GetName())
            .UInt("quest", 0).UInt("item", 0).Emit();
        NoteLootedCorpse(bot, state, corpse);
        if (state.AttackTarget == corpse->GetGUID())
            state.AttackTarget.Clear();
    }
    state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
        [&](std::pair<ObjectGuid, uint32> const& entry)
        {
            return std::any_of(opened.begin(), opened.end(), [&](Creature* corpse) { return corpse->GetGUID() == entry.first; });
        }), state.PendingLoot.end());

    BotEvent("Items", "loot", "pass").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .UInt("corpses", opened.size()).UInt("legs", legs).Real("yards", yards).Str("why", why).Emit();
    return uint32(opened.size());
}

bool BotQuestMgr::RunTargetLayer(Player* bot, State& state, BotGuideStep const* step)
{
    // Item 811: the yards a fighting stint walks (a vehicle or a flight path is not walking).
    sBotTargetMgr->Odometer(bot, state.Layer, !bot->GetVehicle() && !bot->IsInFlight() && !bot->IsFlying());

    // Riding a vehicle, on a flight path, airborne and unbothered, or mid-cast: nothing to decide.
    if (bot->GetVehicle() || bot->IsInFlight() || (bot->IsFlying() && bot->getAttackers().empty())
        || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    uint32 const now = getMSTime();
    BuildTargetHints(bot, state, step);

    // Item 813: Feign Death (the leaving kit's escape) holds the bot down (`UNIT_STATE_DIED`) until it is cancelled -
    // a player cancels it by moving. Once its threat drop has emptied the attacker list, the bot stands and walks on.
    if (bot->HasAuraType(SPELL_AURA_FEIGN_DEATH) && bot->getAttackers().empty())
    {
        bot->RemoveAurasByType(SPELL_AURA_FEIGN_DEATH);
        bot->SetStandState(UNIT_STAND_STATE_STAND);
        state.HasMoveTarget = false;
        BotEvent("Combat", "retreat", "feign_death_end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Emit();
    }

    // The creature the layer engaged has died: its corpse joins the loot queue, the kill is the
    // step's progress (the watchdog is refreshed), and a grind counts it.
    if (!state.Layer.Target.IsEmpty())
    {
        Creature* const previous = ObjectAccessor::GetCreature(*bot, state.Layer.Target);
        if (!previous || !previous->IsAlive())
        {
            if (previous)
            {
                sBotTargetMgr->NoteKill(state.Layer);
                if (std::none_of(state.PendingLoot.begin(), state.PendingLoot.end(),
                    [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == previous->GetGUID(); }))
                    state.PendingLoot.emplace_back(previous->GetGUID(), now);
                // Item 812: a corpse holding an item a quest still needs, in reach, is looted now
                // with no walking - in the same pass as every other queued corpse in reach.
                if (sConfigMgr->GetBoolDefault("Bot.Loot.Area", true) && bot->IsWithinDist(previous, LOOT_COVER)
                    && BotLootMgr::HoldsNeededQuestItem(bot, previous, state.LayerHints.ItemId))
                    RunLootPass(bot, state, 0, 0.0f, "quest_item");
                // An objective's death is the step's progress; clearing the way to it is not, so
                // trash that keeps respawning cannot hold the step's watchdog off forever.
                if (state.Layer.TargetIsObjective)
                    RefreshStepBudget(state, now);
                if (state.GrindStep == state.Step)
                {
                    ++state.GrindKills;
                    BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "kill")
                        .UInt("kills", state.GrindKills).Str("name", previous->GetName()).UInt("entry", previous->GetEntry())
                        .UInt("level", uint32(bot->GetLevel())).Emit();
                }
            }
            if (state.AttackTarget == state.Layer.Target)
                state.AttackTarget.Clear();
            state.Layer.Target.Clear();
        }
    }

    // Nothing on the bot: the corpses before the next pull.
    if (bot->getAttackers().empty() && ServeLootQueue(bot, state))
    {
        if (state.GrindStep == state.Step)
            state.GrindNoMobMs = 0;
        return true;
    }

    state.LayerHints.EvAttemptId = state.EvAttemptId;
    state.LayerHints.EvTripId = state.Trip.EvTripId;
    BotTargetDecision const decision = sBotTargetMgr->Decide(bot, state.Layer, state.LayerHints);

    // Item 813: the leaving phase replaces a retreat in flight (both walk away; only one may steer).
    if (state.Layer.Leaving && state.RetreatActive)
    {
        BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Str("ended_by", "leaving").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
            .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat()).Emit();
        state.RetreatActive = false;
    }

    // Item 813: the `Bot.Target.Grab.MaxBreakOffs`-th break-off on this grab_and_go step has ended: the step goes
    // down the step-failure path (a relog and one retry, then the stop).
    if (state.Layer.BreakOffsSpent)
    {
        state.Layer.BreakOffsSpent = false;
        if (step && state.Layer.BreakOffStep == state.LayerHints.Step)
        {
            uint32 const questId = ResolveStepQuest(state, *step);
            std::string const detail = Trinity::StringFormat("broke off {} time(s) at this grab_and_go step ({}): an attacker "
                "above Bot.Target.MaxLevelAbove or a non-objective elite while solo, max level diff {}",
                state.Layer.BreakOffs, ActionName(step->Action), state.Layer.LeaveMaxLevelDiff);
            state.Layer.BreakOffs = 0;
            state.Layer.BreakOffStep = UINT32_MAX;
            if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
                RecordProblem(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            FailStep(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            return true;
        }
    }

    // A grind's "no mob" clock runs only on ticks the layer had nothing to do (a rest or a loot walk
    // is not an empty grind area).
    if (decision.Verb != BotTargetDecision::Kind::Yield && state.GrindStep == state.Step)
        state.GrindNoMobMs = 0;
    switch (decision.Verb)
    {
        case BotTargetDecision::Kind::Engage:
        {
            state.AttackTarget = decision.Target->GetGUID();
            if (state.RestActive)
                state.RestExit = "engage";
            bool const item = decision.IsObjective && state.LayerHints.ItemId;
            EngageObjectiveCreature(bot, state, decision.Target, decision.IsObjective ? state.LayerHints.QuestId : 0,
                item ? state.LayerHints.ItemId : 0, !item);
            return true;
        }
        case BotTargetDecision::Kind::Rest:
            // Item 719: a refused rest (a harmful spot, no safe point) falls through as a Yield.
            if (RestInPlace(bot, state, decision.RestPct, decision.RestMana, decision.RestReady))
                return true;
            break;
        case BotTargetDecision::Kind::Hold:
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            return true;
        case BotTargetDecision::Kind::Yield:
            break;
    }

    // Yielded: a victim the layer no longer wants is let go - a pick it dropped, or an attacker a
    // travelling bot outruns instead of answering.
    if (bot->GetVictim())
        StopCombat(bot, state);

    // Item 813: a break-off walks away from what is on the bot (the step would walk it into the grab); a
    // leaving after the grab yields to the next step, which walks on.
    if (state.Layer.Leaving && state.Layer.LeaveReason == "break_off")
    {
        if (now >= state.Layer.LeaveMoveMs)
        {
            state.Layer.LeaveMoveMs = now + BOT_RETREAT_REAIM_MS;
            float centreX = 0.0f;
            float centreY = 0.0f;
            uint32 count = 0;
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive())
                {
                    centreX += attacker->GetPositionX();
                    centreY += attacker->GetPositionY();
                    ++count;
                }
            float dirX = count ? bot->GetPositionX() - centreX / float(count) : 0.0f;
            float dirY = count ? bot->GetPositionY() - centreY / float(count) : 0.0f;
            float const length = std::sqrt(dirX * dirX + dirY * dirY);
            if (length < 0.5f)
            {
                // On top of it: away from the grab point's step, else straight on.
                dirX = std::cos(bot->GetOrientation());
                dirY = std::sin(bot->GetOrientation());
            }
            else
            {
                dirX /= length;
                dirY /= length;
            }
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            float const distance = sConfigMgr->GetFloatDefault("Bot.Target.Leave.ClearYd", 40.0f) + 10.0f;
            PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY);
            state.HasMoveTarget = false;
            MoveTo(bot, state, x, y, z);
        }
        return true;
    }
    return false;
}

bool BotQuestMgr::RetreatFromFight(Player* bot, State& state)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Retreat.Enabled", true))
    {
        // A reload can turn the retreat off mid-flight; a stale one must not
        // keep the step frozen.
        state.RetreatActive = false;
        return false;
    }

    uint32 const now = getMSTime();

    // Item 946: a seated bot cannot walk away - the vehicle carries it (Crowley's Horse 35231 runs its own path for
    // 14212) - and a retreat returning true holds the step action that casts the vehicle's spells. No retreat starts
    // while seated, and one in flight ends the tick the bot is seated.
    if (bot->GetVehicle())
    {
        if (state.RetreatActive)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "seated").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
                .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat())
                .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Emit();
            state.RetreatActive = false;
            state.HasMoveTarget = false;
        }
        return false;
    }

    // What the decision is made on: the live enemies on the bot (the same list
    // the rotation defends itself from) and how hurt the bot is. The attacker
    // centre is the direction the regroup walks away from.
    uint32 attackers = 0;
    float attackerX = 0.0f;
    float attackerY = 0.0f;
    std::string attackersText;

    for (Unit* attacker : bot->getAttackers())
    {
        if (!attacker || !attacker->IsAlive())
            continue;

        ++attackers;
        attackerX += attacker->GetPositionX();
        attackerY += attacker->GetPositionY();

        // Enough of the pack to name in the log, not the whole camp.
        if (attackers <= 4)
            attackersText += Trinity::StringFormat("{}{} (entry {}, level {}, {:.0f}% hp)",
                attackersText.empty() ? "" : ", ", attacker->GetName(), attacker->GetEntry(),
                uint32(attacker->GetLevelForTarget(bot)), attacker->GetHealthPct());
    }

    float const healthPct = bot->GetHealthPct();
    char const* const action = (state.Route && state.Step < state.Route->Steps.size())
        ? ActionName(state.Route->Steps[state.Step].Action) : "?";

    // --- A retreat already in flight ---------------------------------------
    if (state.RetreatActive)
    {
        uint32 const maxMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.MaxMs", int32(BOT_RETREAT_MAX_MS))));
        float const recoverPct = sConfigMgr->GetFloatDefault("Bot.Retreat.RecoverPct", BOT_RETREAT_RECOVER_PCT);

        bool const clear = attackers == 0;
        bool const recovered = healthPct >= recoverPct;
        bool const expired = maxMs && now - state.RetreatStartMs >= maxMs;

        // Over when the bot is out of the fight *and* back on its feet: that is the
        // one exit the feature is for (measured: 15 of 179 live break-offs).
        if (clear && recovered)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "recovered").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            // Drop the enemy the bot was holding and the chase the step had
            // installed, so the step re-approaches from a clean slate. This is
            // the retreat's own decision to stop swinging, not a change to
            // self-defence: the rotation re-acquires the moment anything hits
            // the bot again.
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        // The budget's own purpose is the *route's*: a bot chased forever must not
        // stand in a corner (item 106). Item 810: when it is spent the step resumes and
        // the target layer fights whatever is still on the bot (attackers first); the
        // projection then decides afresh whether the fight is worth breaking off again.
        if (expired)
        {
            // Item 810: a bot the fight followed out is not turned round again at once - it fights
            // for `Bot.Retreat.CooldownMs` (the floor and the projection are held off meanwhile).
            if (attackers)
                state.RetreatQuietUntilMs = now + uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.CooldownMs", 10000)));
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "budget").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        if (attackers)
        {
            // Still being chased: keep opening the gap. The walk is re-aimed on
            // a timer because a blocked spline leaves the point generator
            // installed but motionless - the destination is recomputed from the
            // bot's *current* position along the same direction, so the retreat
            // is monotone and never turns back into the pack.
            if (now >= state.RetreatMoveMs)
            {
                state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;

                // A re-aim that follows a walk which did *not* move the bot is not a
                // running line, it is a blocked one - and `MoveTo`'s de-duplication
                // (same point within 0.5 yd -> no new spline) would then skip every
                // retry, leaving the bot standing in the fight. Measured live: 4
                // consecutive re-aims aimed at the same blocked point (1436, -3074).
                // The line is then re-chosen without the straight-away direction.
                // While the line *is* working it is kept as it was before item 150:
                // a direction that jitters every re-aim is not monotone, and the
                // scored pick is a creature-grid search per candidate.
                float const progressYd = sConfigMgr->GetFloatDefault("Bot.Retreat.ProgressYd", BOT_RETREAT_PROGRESS_YD);
                bool const moved = (state.RetreatLastX != 0.0f || state.RetreatLastY != 0.0f)
                    && bot->GetExactDist2d(state.RetreatLastX, state.RetreatLastY) >= progressYd;

                float const distance = sConfigMgr->GetFloatDefault("Bot.Retreat.Distance", BOT_RETREAT_DISTANCE);
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                float dirX = state.RetreatDirX;
                float dirY = state.RetreatDirY;
                uint32 newHostiles = 0;
                bool reachShort = false;

                if (moved)
                {
                    // Item 928: the line is walked on the bot's floor; one that stops short is re-picked.
                    RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
                    x = line.X;
                    y = line.Y;
                    z = line.Z;
                    reachShort = line.Reach < distance * 0.5f;
                }

                if (!moved || reachShort || IsHarmfulLiquidAt(bot, x, y, z)) // item 922: a working line that now ends in lava is re-picked
                {
                    newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ true, x, y, z, dirX, dirY);
                }

                // DIAG (item 150): the blocked line is the case worth a line of its
                // own - the working ones are cheap and repetitive, and the cycle's
                // own start line already names the chosen line and its score.
                if (!moved)
                    BotEvent("Combat", "retreat", "blocked").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                        .Real("at_x", bot->GetPositionX()).Real("at_y", bot->GetPositionY()).Real("at_z", bot->GetPositionZ())
                        .Real("hp", healthPct).UInt("attackers", attackers).Real("progress_yd", progressYd)
                        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("away_yd", bot->GetExactDist2d(x, y))
                        .UInt("new_hostiles", newHostiles).Real("in_s", float(now - state.RetreatStartMs) / 1000.0f).Emit();

                state.RetreatDirX = dirX;
                state.RetreatDirY = dirY;
                state.RetreatLastX = bot->GetPositionX();
                state.RetreatLastY = bot->GetPositionY();
                state.RetreatX = x;
                state.RetreatY = y;
                state.RetreatZ = z;

                // A blocked line must not be re-issued through the de-duplication.
                if (!moved)
                    state.HasMoveTarget = false;

                MoveTo(bot, state, x, y, z);
            }
        }
        else if (now >= state.RetreatLogMs)
        {
            // Out of the fight but not recovered: the regroup proper. Logged on
            // a timer because it is a wait, and the wait is the evidence.
            state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
            BotEvent("Combat", "retreat", "regroup").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                .Str("action", action).Real("hp", healthPct).Real("recover_pct", recoverPct).Emit();
        }

        // The step does not run while the bot is breaking off: that is what
        // stops `DoKill` from walking it straight back into the mobs.
        return true;
    }

    // --- Should a retreat start? -------------------------------------------
    // Something has to be hitting the bot: an attacker is the shape of "this step's fight is on".
    if (!attackers)
        return false;
    if (state.RetreatQuietUntilMs && int32(state.RetreatQuietUntilMs - now) > 0)
        return false;

    // Item 810: the fight's projection - time to die against time to kill, from the target
    // layer's samples - and a health floor whatever the numbers. How many attackers there are is
    // not itself a reason: a bot that kills them faster than they kill it stays.
    float timeToDie = 0.0f;
    float timeToKill = 0.0f;
    bool const losing = sBotTargetMgr->ProjectsLoss(bot, state.Layer, timeToDie, timeToKill);

    float const healthLine = sConfigMgr->GetFloatDefault("Bot.Retreat.FloorPct", BOT_RETREAT_FLOOR_PCT);
    bool const lowHealth = healthLine > 0.0f && healthPct <= healthLine;

    if (!losing && !lowHealth)
        return false;

    // The fight is nearly won: finish it. Retreating from a kill that is one
    // swing away throws away the loot and the credit for nothing - this is what
    // keeps a fight the bot *can* win fought to the end.
    if (Unit* const victim = bot->GetVictim())
    {
        float const finishPct = sConfigMgr->GetFloatDefault("Bot.Retreat.FinishPct", BOT_RETREAT_FINISH_PCT);
        if (victim->IsAlive() && finishPct > 0.0f && victim->GetHealthPct() <= finishPct)
            return false;
    }

    // The escape point (roadmap item 150): still the way the reference's flee
    // geometry does it - a point away from everything that is hitting the bot -
    // but *scored*, so the line that runs into a creature the fight has not
    // picked up yet is not taken. A bot standing on the centre has no direction
    // to run in, so it keeps facing forward instead.
    float const distance = sConfigMgr->GetFloatDefault("Bot.Retreat.Distance", BOT_RETREAT_DISTANCE);
    float dirX = bot->GetPositionX() - attackerX / float(attackers);
    float dirY = bot->GetPositionY() - attackerY / float(attackers);
    float const length = std::sqrt(dirX * dirX + dirY * dirY);

    if (length < 0.5f)
    {
        dirX = std::cos(bot->GetOrientation());
        dirY = std::sin(bot->GetOrientation());
    }
    else
    {
        dirX /= length;
        dirY /= length;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    uint32 const newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY);

    state.RetreatActive = true;
    sBotFightMgr->OnRetreat(bot); // item 512
    state.RetreatStartMs = now;
    // Item 855: the first walk is issued below; the first re-aim waits one interval. A re-aim on the
    // next tick measured the bot's progress over ~0.2 s and logged 'the line is blocked' for a line
    // that had not had time to move the bot 2 yd.
    state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;
    state.RetreatLogMs = 0;
    state.RetreatDirX = dirX;
    state.RetreatDirY = dirY;
    state.RetreatLastX = bot->GetPositionX();
    state.RetreatLastY = bot->GetPositionY();
    ++state.RetreatCount;

    state.RetreatX = x;
    state.RetreatY = y;
    state.RetreatZ = z;

    // The same `MOTION_SLOT_ACTIVE` point walk the follow and the assist use, so
    // the ownership of the movement generator stays in one place.
    MoveTo(bot, state, x, y, z);

    BotEvent("Combat", "retreat", "start").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
        .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).Bool("losing", losing).UInt("attackers", attackers)
        .Real("distance", distance).UInt("new_hostiles", newHostiles).UInt("retreat_no", state.RetreatCount)
        .Str("attackers_text", attackersText).Emit();

    return true;
}

namespace BotWorldIndex
{
    namespace
    {
        bool s_built = false;
        std::unordered_map<uint32, SpawnSummary> s_creatures;
        std::unordered_map<uint32, SpawnSummary> s_gameObjects;
        std::unordered_map<uint32, std::vector<SpawnPos>> s_gameObjectSpawns;
        std::unordered_map<uint32, std::vector<uint32>> s_questAreaTriggers;
        SpawnSummary const s_noSpawns;
        std::vector<SpawnPos> const s_noSpawnPos;
        std::vector<uint32> const s_noTriggers;

        template <typename Data>
        void Count(std::unordered_map<uint32, SpawnSummary>& index, Data const& data)
        {
            SpawnSummary& info = index[data.id];
            ++info.Spawns;
            if (!data.phaseId)
                ++info.Unphased;
            info.Phases.push_back(data.phaseId);
        }

        void SortPhases(std::unordered_map<uint32, SpawnSummary>& index)
        {
            for (auto& [entry, info] : index)
            {
                std::ranges::sort(info.Phases);
                info.Phases.erase(std::unique(info.Phases.begin(), info.Phases.end()), info.Phases.end());
            }
        }

        template <typename Map, typename Value>
        Value const& Find(Map const& index, uint32 key, Value const& none)
        {
            auto const itr = index.find(key);
            return itr == index.end() ? none : itr->second;
        }
    }

    void Build()
    {
        if (s_built)
            return;
        s_built = true;

        auto const start = std::chrono::steady_clock::now();
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            Count(s_creatures, data);
        for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
        {
            Count(s_gameObjects, data);
            s_gameObjectSpawns[data.id].push_back({ data.mapId, data.spawnPoint.GetPositionX(),
                data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
        }
        SortPhases(s_creatures);
        SortPhases(s_gameObjects);

        // ObjectMgr keeps trigger -> quests; the questing code asks quest -> triggers. The store also holds the
        // ObjectID of every AREATRIGGER objective, which is -1 (no trigger) on most of them: only a trigger the
        // AreaTrigger DB2 has is a place to walk to.
        for (auto const& [trigger, quests] : sObjectMgr->GetAllQuestAreaTriggers())
        {
            if (!sAreaTriggerStore.LookupEntry(trigger))
                continue;
            for (uint32 quest : quests)
                s_questAreaTriggers[quest].push_back(trigger);
        }
        for (auto& [quest, triggers] : s_questAreaTriggers)
            std::ranges::sort(triggers);

        TC_LOG_INFO("server.loading", "BotWorldIndex: {} creature entries, {} gameobject entries ({} gameobject spawns), "
            "{} quests with area triggers, built in {} ms", uint32(s_creatures.size()), uint32(s_gameObjects.size()),
            uint32(sObjectMgr->GetAllGameObjectData().size()), uint32(s_questAreaTriggers.size()),
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
    }

    SpawnSummary const& Creature(uint32 entry) { return Find(s_creatures, entry, s_noSpawns); }
    SpawnSummary const& GameObject(uint32 entry) { return Find(s_gameObjects, entry, s_noSpawns); }
    std::vector<SpawnPos> const& GameObjectSpawns(uint32 entry) { return Find(s_gameObjectSpawns, entry, s_noSpawnPos); }
    std::vector<uint32> const& QuestAreaTriggers(uint32 questId) { return Find(s_questAreaTriggers, questId, s_noTriggers); }
}
