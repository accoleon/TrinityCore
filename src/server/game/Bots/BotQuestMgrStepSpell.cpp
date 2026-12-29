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
// BotQuestMgr: a step's spell and object - casting, opening and fishing.

#include "BotQuestMgr.h"
#include "Loot.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotLootMgr.h"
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
#include "BotQuestMgrUseShared.h"

using namespace BotQuestDetail;

GameObject* BotQuestDetail::NearestSpellFocusObject(Player* bot, uint32 focus, float range)
{
    std::list<GameObject*> objects;
    bot->GetGameObjectListWithEntryInGrid(objects, 0, range);
    GameObject* nearest = nullptr;
    for (GameObject* go : objects)
        if (go->isSpawned() && go->GetGOInfo()->GetSpellFocusType() == focus
            && (!nearest || bot->GetExactDist(go) < bot->GetExactDist(nearest)))
            nearest = go;
    return nearest;
}

namespace
{
    /// A fishing cast: a spell that summons a fishing bobber (a FISHINGNODE gameobject), or an active ability of the
    /// Fishing skill line or one of its expansion child lines (the cast whose script picks the bobber spell).
    bool IsFishingCast(SpellInfo const* spell)
    {
        if (!spell || spell->IsPassive())
            return false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SUMMON_OBJECT_WILD))
                if (GameObjectTemplate const* go = sObjectMgr->GetGameObjectTemplate(uint32(effect.MiscValue)))
                    if (go->type == GAMEOBJECT_TYPE_FISHINGNODE)
                        return true;
        SkillLineAbilityMapBounds const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spell->Id);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            SkillLineEntry const* line = sSkillLineStore.LookupEntry(itr->second->SkillLine);
            if (line && (line->ID == SKILL_FISHING || line->ParentSkillLineID == SKILL_FISHING))
                return true;
        }
        return false;
    }

    /// The fishing cast's reach: the bobber lands 12-15 yd ahead within 17.5 degrees of the caster's facing
    /// (TARGET_DEST_CASTER_FISHING), on liquid at least 0.75 yd deep. Every sampled landing point of a bearing
    /// from (x, y, z) must pass the core's own test for the bearing to count.
    constexpr float FISH_MIN_RANGE = 12.0f;
    constexpr float FISH_MAX_RANGE = 15.0f;
    constexpr float FISH_SPREAD = float(M_PI) * 17.5f / 180.0f;

    bool FishableAt(Player* bot, float x, float y, float fromZ)
    {
        Map* map = bot->GetMap();
        float const ground = map->GetHeight(bot->GetPhaseShift(), x, y, fromZ + 2.0f, true, 60.0f);
        if (ground <= INVALID_HEIGHT)
            return false;
        LiquidData liquid;
        if (!map->GetLiquidStatus(bot->GetPhaseShift(), x, y, ground + 0.1f, {}, &liquid, bot->GetCollisionHeight()))
            return false;
        return liquid.level > ground + 0.75f && liquid.level <= fromZ + 2.0f;
    }

    bool FishableBearing(Player* bot, float x, float y, float z, float angle)
    {
        for (float const offset : { -FISH_SPREAD, 0.0f, FISH_SPREAD })
            for (float const distance : { FISH_MIN_RANGE, (FISH_MIN_RANGE + FISH_MAX_RANGE) / 2.0f, FISH_MAX_RANGE })
            {
                float const a = angle + offset;
                if (!FishableAt(bot, x + distance * std::cos(a), y + distance * std::sin(a), z))
                    return false;
            }
        return true;
    }

    /// A bearing from (x, y, z) whose whole landing fan is fishable water, the first of 36 tried from \a preferred.
    bool FindFishingBearing(Player* bot, float x, float y, float z, float preferred, float& angle)
    {
        constexpr uint32 BEARINGS = 36;
        for (uint32 i = 0; i < BEARINGS; ++i)
        {
            // preferred, then alternating either side of it
            float const step = float(2 * M_PI) / BEARINGS * float((i + 1) / 2) * (i % 2 ? 1.0f : -1.0f);
            float const a = Position::NormalizeOrientation(preferred + step);
            if (FishableBearing(bot, x, y, z, a))
            {
                angle = a;
                return true;
            }
        }
        return false;
    }

    /// The bot's own bobber near it, the one not already used.
    GameObject* FindOwnBobber(Player* bot, std::set<ObjectGuid> const& used)
    {
        std::list<GameObject*> objects;
        bot->GetGameObjectListWithEntryInGrid(objects, 0, FISH_MAX_RANGE + 10.0f);
        for (GameObject* go : objects)
            if (go->GetGoType() == GAMEOBJECT_TYPE_FISHINGNODE && go->GetOwnerGUID() == bot->GetGUID() && go->IsInWorld()
                && go->getLootState() != GO_JUST_DEACTIVATED && !used.contains(go->GetGUID()))
                return go;
        return nullptr;
    }
}

/// A `cast` step's fishing channel whose bobber has splashed: the bobber is used and the catch looted now
/// (FishStepSpell), while the channel still runs. True when it acted.
bool BotQuestMgr::UseSplashedBobber(Player* bot, State& state, BotGuideStep const& step)
{
    if (step.Action != BotGuideAction::Cast || !step.SpellId || !bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
        || state.FishKey != state.EvStepOpenMs)
        return false;
    SpellInfo const* fishing = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
    if (!fishing || !IsFishingCast(fishing))
        return false;
    GameObject* bobber = FindOwnBobber(bot, state.FishUsedBobbers);
    if (!bobber || bobber->getLootState() != GO_READY)
        return false;
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, 0);
    std::string failure;
    bool castError = false;
    return FishStepSpell(bot, state, step, questId, fishing, failure, castError);
}

/// A `cast` step whose spell is a fishing cast fishes until the step's objective is full, as a player does: stand
/// on dry ground with open water 12-15 yd ahead (searched around the step's point when the bot's own spot has
/// none), face it, cast, wait for the bobber's splash (its loot state turns GO_READY), use the bobber
/// (CMSG_GAME_OBJ_USE) and loot the catch, then cast again. Each cast holds the step's budget; FISH_MAX_DRY_CASTS
/// casts in a row with no rise of the objective fail the step.
bool BotQuestMgr::FishStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, SpellInfo const* fishingCast,
    std::string& failure, bool& castError)
{
    constexpr uint32 FISH_MAX_DRY_CASTS = 12;
    constexpr uint32 FISH_MAX_WALKS = 3;
    constexpr float FISH_SPOT_SEARCH_RADIUS = 40.0f;

    if (state.FishKey != state.EvStepOpenMs || !state.FishKey)
    {
        state.FishKey = state.EvStepOpenMs ? state.EvStepOpenMs : 1;
        state.FishSpotSet = false;
        state.FishCasts = 0;
        state.FishCastsSinceCredit = 0;
        state.FishCount = -1;
        state.FishWalks = 0;
        state.FishUsedBobbers.clear();
    }

    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    QuestObjective const* objective = quest && step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    bool const questOpen = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    int32 const count = objective ? bot->GetQuestObjectiveData(*objective) : (questOpen ? int32(GetQuestObjectiveTotal(bot, questId)) : 0);
    bool const full = !questOpen || (objective && count >= objective->Amount);
    if (state.FishCount < 0)
        state.FishCount = count;
    else if (count > state.FishCount)
    {
        state.FishCount = count;
        state.FishCastsSinceCredit = 0;
    }

    GameObject* bobber = FindOwnBobber(bot, state.FishUsedBobbers);
    if (full)
    {
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
        InteractEv("cast", bot, state, fishingCast->Id, ObjectGuid::Empty, questId, "credited")
            .UInt("spell", fishingCast->Id).UInt("casts", state.FishCasts).Int("count", count).Emit();
        Advance(bot, state);
        return true;
    }

    // The bobber splashed: the client's click on it, then the catch's loot.
    if (bobber && bobber->getLootState() == GO_READY)
    {
        state.FishUsedBobbers.insert(bobber->GetGUID());
        uint32 const wantedItem = objective && objective->Type == QUEST_OBJECTIVE_ITEM ? uint32(objective->ObjectID) : 0;
        int32 const itemsBefore = wantedItem ? bot->GetQuestObjectiveData(*objective) : 0;
        std::string why;
        bool const looted = sBotLootMgr->LootGameObject(bot, bobber, &why);
        if (looted)
            BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "fishing")
                .UInt("entry", bobber->GetEntry()).UInt("guid", bobber->GetGUID().GetCounter()).Str("name", bobber->GetName())
                .UInt("quest", questId)
                .UInt("item", wantedItem && bot->GetQuestObjectiveData(*objective) > itemsBefore ? wantedItem : 0)
                .Str("via", "loot_view").Emit();
        InteractEv("use", bot, state, bobber->GetEntry(), bobber->GetGUID(), questId, looted ? "looted" : "loot_failed")
            .UInt("gameobject", bobber->GetEntry()).Str("why", why).UInt("cast", state.FishCasts).Emit();
        BOT_QUEST_DIAG(bot, state, "used the fishing bobber: " + std::string(looted ? "looted" : "nothing looted") + (why.empty() ? "" : " (" + why + ")"));
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
        RefreshStepBudget(state, getMSTime());
        return true;
    }
    // A cast in flight: the channel holds the bobber until it splashes or the fish escapes.
    if (bobber || bot->HasUnitState(UNIT_STATE_CASTING) || bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        return true;

    if (state.FishCastsSinceCredit >= FISH_MAX_DRY_CASTS)
    {
        failure = "fishing: " + std::to_string(state.FishCastsSinceCredit) + " casts without a catch for objective "
            + std::to_string(objective ? objective->ID : 0) + " (" + std::to_string(count) + " so far)";
        BOT_QUEST_DIAG(bot, state, failure);
        castError = true;
        return false;
    }

    // The standing spot: the bot's own place when open water lies in reach of it, else the nearest dry point
    // around the step's point that has some.
    if (!state.FishSpotSet)
    {
        float angle = 0.0f;
        float px = bot->GetPositionX(), py = bot->GetPositionY(), pz = bot->GetPositionZ();
        if (step.HasCoordinate())
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            {
                px = x;
                py = y;
                pz = z;
            }
        }
        bool found = !bot->IsInWater() && FindFishingBearing(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            bot->GetAbsoluteAngle(px, py), angle);
        if (found)
        {
            state.FishX = bot->GetPositionX();
            state.FishY = bot->GetPositionY();
            state.FishZ = bot->GetPositionZ();
        }
        Map* map = bot->GetMap();
        for (float radius = 0.0f; !found && radius <= FISH_SPOT_SEARCH_RADIUS; radius += 4.0f)
        {
            uint32 const points = radius > 0.0f ? uint32(radius * 2.0f) : 1;
            float bestDist = std::numeric_limits<float>::max();
            for (uint32 i = 0; i < points; ++i)
            {
                float const a = float(2 * M_PI) * float(i) / float(points);
                float const cx = px + radius * std::cos(a);
                float const cy = py + radius * std::sin(a);
                float const cz = map->GetHeight(bot->GetPhaseShift(), cx, cy, pz + 5.0f, true, 30.0f);
                if (cz <= INVALID_HEIGHT || std::fabs(cz - pz) > 15.0f)
                    continue;
                LiquidData liquid;
                if (map->GetLiquidStatus(bot->GetPhaseShift(), cx, cy, cz + 0.1f, {}, &liquid, bot->GetCollisionHeight())
                    && liquid.level > cz + 0.5f)
                    continue;   // a standing spot is dry ground, not the water itself
                float candidate = 0.0f;
                if (!FindFishingBearing(bot, cx, cy, cz, std::atan2(cy - py, cx - px), candidate))
                    continue;
                float const dist = bot->GetExactDist2d(cx, cy);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    angle = candidate;
                    state.FishX = cx;
                    state.FishY = cy;
                    state.FishZ = cz;
                    found = true;
                }
            }
        }
        if (!found)
        {
            failure = "fishing: no dry spot within " + std::to_string(uint32(FISH_SPOT_SEARCH_RADIUS))
                + " yd of the step's point with open water 12-15 yd ahead";
            BOT_QUEST_DIAG(bot, state, failure);
            castError = true;
            return false;
        }
        state.FishAngle = angle;
        state.FishSpotSet = true;
        BOT_QUEST_DIAG(bot, state, Trinity::StringFormat("fishing spot ({:.1f}, {:.1f}, {:.1f}) facing {:.2f}",
            state.FishX, state.FishY, state.FishZ, state.FishAngle));
    }

    if (bot->GetExactDist2d(state.FishX, state.FishY) > 3.0f)
    {
        if (bot->isMoving() && !bot->movespline->Finalized())
            return true;
        if (state.FishWalks >= FISH_MAX_WALKS)
        {
            failure = Trinity::StringFormat("fishing: the bot did not reach its fishing spot ({:.1f}, {:.1f}, {:.1f}); {:.1f} yd away",
                state.FishX, state.FishY, state.FishZ, bot->GetExactDist2d(state.FishX, state.FishY));
            BOT_QUEST_DIAG(bot, state, failure);
            castError = true;
            return false;
        }
        ++state.FishWalks;
        BOT_QUEST_DIAG(bot, state, "walking to the fishing spot");
        WalkToTarget(bot, state, state.FishX, state.FishY, state.FishZ);
        return true;
    }
    state.FishWalks = 0;    // the walk budget is per trip to the spot
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        return true;
    }
    if (HoldForLanding(bot, state))
        return true;
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !fishingCast->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (!bot->GetSpellHistory()->IsReady(fishingCast) || bot->GetSpellHistory()->HasGlobalCooldown(fishingCast))
        return true;

    // Face the water, then cast: the core lands the bobber along the caster's facing.
    if (std::fabs(Position::NormalizeOrientation(bot->GetOrientation() - state.FishAngle)) > 0.05f)
    {
        bot->SetFacingTo(state.FishAngle, true);
        bot->SetOrientation(state.FishAngle);
        return true;
    }

    SpellCastResult const result = bot->CastSpell(bot, fishingCast->Id);
    ++state.FishCasts;
    ++state.FishCastsSinceCredit;
    state.CastMs = getMSTime();
    RefreshStepBudget(state, state.CastMs);
    InteractEv("cast", bot, state, fishingCast->Id, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "cast" : "cast_failed")
        .UInt("spell", fishingCast->Id).UInt("step_spell", step.SpellId).UInt("cast", state.FishCasts)
        .Int("cast_result", int32(result)).Int("count", count).Emit();
    if (result != SPELL_CAST_OK)
    {
        // The landing point missed the water (the fan's edge, a phase's liquid): look for the water again.
        state.FishSpotSet = false;
        BOT_QUEST_DIAG(bot, state, "fishing cast " + std::to_string(fishingCast->Id) + " failed: " + std::to_string(uint32(result)));
    }
    return true;
}

/// A `cast` step whose spell opens a lock on a gameobject opens the object at the step's point, as a player does:
/// walk to the point, pick the nearest usable object around it whose lock the bot opens with the same lock type
/// as the step's spell, walk into its interact range and cast that lock spell at it; then take the loot view it
/// opens. No point on the bot's map, no such object, a point or object the walks do not reach, and casts that are
/// refused or interrupted OPEN_MAX_TRIES times skip the step (false with \a failure set).
bool BotQuestMgr::OpenStepObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId, int32 lockType,
    std::string& failure)
{
    constexpr uint32 OPEN_MAX_WALKS = 3;
    constexpr uint32 OPEN_MAX_TRIES = 3;
    constexpr float OPEN_POINT_RANGE = 5.0f;
    constexpr float OPEN_HEIGHT_RANGE = 10.0f;
    constexpr float OPEN_WALK_RANGE = 4.0f;
    constexpr float OPEN_SEARCH_RANGE = 30.0f;

    auto const skip = [&](std::string reason)
    {
        failure = std::move(reason);
        BOT_QUEST_DIAG(bot, state, failure);
        return false;
    };

    // The cast sent: it has landed when the object answers with a loot view or a change of its state.
    if (state.OpenCastMs)
    {
        if (bot->IsNonMeleeSpellCast(false))
            return true;
        state.OpenCastMs = 0;
        GameObject* go = ObjectAccessor::GetGameObject(*bot, state.OpenObject);
        bool const view = go && bot->GetLootGUID() == go->GetGUID();
        bool const landed = !go || view || !go->isSpawned() || go->IsInvisibleDueToDespawn(bot)
            || uint32(go->getLootState()) != state.OpenLootState || uint32(go->GetGoState()) != state.OpenGoState
            || uint32(go->GetGoStateFor(bot->GetGUID())) != state.OpenViewerGoState;
        if (!landed)
        {
            InteractEv("cast", bot, state, go->GetEntry(), go->GetGUID(), questId, "cast_interrupted")
                .UInt("spell", step.SpellId).UInt("gameobject", go->GetEntry()).UInt("try", state.OpenTries)
                .Bool("in_combat", bot->IsInCombat()).Emit();
            return true;
        }

        uint32 const entry = state.OpenObject.GetEntry();
        std::string outcome = "used";
        if (view)
        {
            bool const took = sBotLootMgr->OpenGameObject(bot, go, outcome);
            BotEvent("Items", "loot", took ? "looted" : "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("from", "gameobject").UInt("entry", entry).UInt("guid", go->GetGUID().GetCounter())
                .Str("name", go->GetName()).UInt("quest", questId).Str("via", "lock_key").Str("outcome", outcome).Emit();
        }
        InteractEv("cast", bot, state, entry, state.OpenObject, questId, "opened")
            .UInt("spell", step.SpellId).UInt("gameobject", entry).Str("outcome", outcome).Emit();
        Advance(bot, state);
        return true;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId())
        || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return skip("open spell " + std::to_string(step.SpellId) + ": the step has no point on this map");

    auto const usable = [&](GameObject* go) -> SpellInfo const*
    {
        if (!go->isSpawned() || !go->InSamePhase(bot) || go->IsInvisibleDueToDespawn(bot)
            || !BotLootMgr::ChestOpenableBy(bot, go)
            || (go->GetGoType() == GAMEOBJECT_TYPE_GOOBER && go->HasConditionalInteraction() && !go->CanActivateForPlayer(bot)))
            return nullptr;
        SpellInfo const* lockSpell = go->GetSpellForLock(bot);
        if (!lockSpell || std::ranges::none_of(lockSpell->GetEffects(), [lockType](SpellEffectInfo const& effect)
            {
                return effect.Effect == SPELL_EFFECT_OPEN_LOCK && effect.MiscValue == lockType;
            }))
            return nullptr;
        return lockSpell;
    };

    GameObject* go = ObjectAccessor::GetGameObject(*bot, state.OpenObject);
    if (!go || !usable(go))
    {
        // Objects are picked from the step's point, so the bot stands there first.
        if (bot->GetExactDist2d(x, y) > OPEN_POINT_RANGE)
        {
            if (bot->isMoving() && !bot->movespline->Finalized())
                return true;
            if (state.OpenWalks >= OPEN_MAX_WALKS)
                return skip(Trinity::StringFormat("open spell {}: the bot did not reach the step's point; {:.1f} yd away",
                    step.SpellId, bot->GetExactDist2d(x, y)));
            ++state.OpenWalks;
            WalkToTarget(bot, state, x, y, z);
            return true;
        }

        std::list<GameObject*> objects;
        bot->GetGameObjectListWithEntryInGrid(objects, 0, OPEN_SEARCH_RANGE);
        go = nullptr;
        for (GameObject* candidate : objects)
            if (candidate->GetExactDist2d(x, y) <= OPEN_POINT_RANGE
                && std::fabs(candidate->GetPositionZ() - bot->GetPositionZ()) <= OPEN_HEIGHT_RANGE && usable(candidate)
                && (!go || candidate->GetExactDist2d(x, y) < go->GetExactDist2d(x, y)))
                go = candidate;
        if (!go)
            return skip("open spell " + std::to_string(step.SpellId) + ": no object to open at the step's point");
        state.OpenObject = go->GetGUID();
        state.OpenWalks = 0;
    }

    SpellInfo const* lockSpell = usable(go);
    if (!go->IsAtInteractDistance(bot) && bot->GetExactDist(go) > CONTACT_DISTANCE)
    {
        if (bot->isMoving() && !bot->movespline->Finalized())
            return true;
        if (state.OpenWalks < OPEN_MAX_WALKS)
        {
            ++state.OpenWalks;
            if (bot->GetDistance(go) > OPEN_WALK_RANGE)
                WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
            else
                MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), CONTACT_DISTANCE);
            return true;
        }
        // A display box the walks cannot deliver the bot into: the cast is tried from here, and its refusal skips.
    }

    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        return true;
    }
    if (HoldForLanding(bot, state))
        return true;
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !lockSpell->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (bot->HasUnitState(UNIT_STATE_CASTING) || !bot->GetSpellHistory()->IsReady(lockSpell)
        || bot->GetSpellHistory()->HasGlobalCooldown(lockSpell))
        return true;

    if (state.OpenTries >= OPEN_MAX_TRIES)
        return skip("open spell " + std::to_string(step.SpellId) + ": " + std::to_string(state.OpenTries)
            + " casts at gameobject " + std::to_string(go->GetEntry()) + " did not open it");
    ++state.OpenTries;
    state.OpenLootState = uint32(go->getLootState());
    state.OpenGoState = uint32(go->GetGoState());
    state.OpenViewerGoState = uint32(go->GetGoStateFor(bot->GetGUID()));
    SpellCastResult const result = bot->CastSpell(go, lockSpell->Id, CastSpellExtraArgs());
    InteractEv("cast", bot, state, go->GetEntry(), go->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "cast_refused")
        .UInt("spell", lockSpell->Id).UInt("step_spell", step.SpellId).UInt("gameobject", go->GetEntry())
        .Int("cast_result", int32(result)).UInt("try", state.OpenTries).Emit();
    if (result == SPELL_CAST_OK)
    {
        BotReportGameObjectUse(bot, go);
        state.OpenCastMs = getMSTime();
        RefreshStepBudget(state, state.OpenCastMs);
    }
    return true;
}

/// A `cast` step casts the spell it names. A spell that only opens a trade-skill window
/// (SPELL_EFFECT_TRADE_SKILL: Runeforging 53428) stands for using that window, which a bot has none of: it
/// casts one known ability of the same skill line instead - an item-enchant one (a rune) on the equipped
/// main-hand. A spell focus the cast needs (the Runeforge) is walked to first; with none, the step's point. A spell
/// that opens a lock on a gameobject opens the object at the step's point (OpenStepObject).
/// The step advances once the quest's objective total rises (or at once when no quest is open).
/// Returns true while the step is acting. False with \a failure set is a soft failure (spell not known, no
/// known item-enchant ability, no credit): the caller skips the step. \a castError is also set when
/// the core rejected the cast (a SpellCastResult error): the caller fails the step.
namespace
{
    /// Whether an OVERRIDE_SPELLS aura on \a bot (OverrideSpellData) puts \a spellId on its action bar.
    bool OverrideAuraGrants(Player const* bot, uint32 spellId)
    {
        return std::ranges::any_of(bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS), [spellId](AuraEffect const* aurEff)
        {
            OverrideSpellDataEntry const* const data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
            return data && std::ranges::find(data->Spells, int32(spellId)) != std::end(data->Spells);
        });
    }
}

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
        BOT_QUEST_DIAG(bot, state, failure);
        state.CastBefore = -1;
        state.CastSpell = 0;
        return false;
    }

    // A fishing cast runs its own loop, which waits out its channel and ends the step itself.
    if (SpellInfo const* fishing = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
        fishing && IsFishingCast(fishing) && bot->HasSpell(step.SpellId))
        return FishStepSpell(bot, state, step, questId, fishing, failure, castError);

    // An open-lock spell aimed at a gameobject is cast at the object, whatever the latest quest's state.
    if (SpellInfo const* opening = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
        opening && bot->HasSpell(step.SpellId))
        for (SpellEffectInfo const& effect : opening->GetEffects())
            if (effect.Effect == SPELL_EFFECT_OPEN_LOCK && effect.TargetA.GetTarget() == TARGET_GAMEOBJECT_TARGET)
                return OpenStepObject(bot, state, step, questId, effect.MiscValue, failure);

    if (questId && !questOpen)
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    SpellInfo const* stepSpell = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
    // The extra action button's spell (an OVERRIDE_SPELLS aura grants it) is aimed at the creatures whose hit credits the
    // quest for as long as one is in range; a spell that needs no aim is cast below.
    bool const buttonSpell = stepSpell && OverrideAuraGrants(bot, step.SpellId);
    if (buttonSpell)
    {
        if (questOpen && CastOverrideSpellAtQuestCreature(bot, state, sObjectMgr->GetQuestTemplate(questId)))
            return true;
        if (stepSpell->GetExplicitTargetMask() & (TARGET_FLAG_DEST_LOCATION | TARGET_FLAG_UNIT_MASK))
        {
            failure = "extra action button spell " + std::to_string(step.SpellId) + " has no creature to aim at";
            return false;
        }
    }
    if (!stepSpell || !bot->HasSpell(step.SpellId))
    {
        if (stepSpell && (ClickStepSpell(bot, state, step) || RewindToTrainerRow(bot, state, questId, step.SpellId)))
            return true;
        failure = "cast step spell " + std::to_string(step.SpellId) + " is not known";
        BOT_QUEST_DIAG(bot, state, failure);
        return false;
    }

    uint32 castId = step.SpellId;
    Item* targetItem = nullptr;
    if (stepSpell->HasEffect(SPELL_EFFECT_TRADE_SKILL))
    {
        if (sBotStageMgr->IsGearPinned(bot->GetGUID()))
        {
            failure = "trade skill spell " + std::to_string(step.SpellId) + " would replace the enchant of a staged weapon";
            BOT_QUEST_DIAG(bot, state, failure);
            return false;
        }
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
            BOT_QUEST_DIAG(bot, state, failure);
            return false;
        }
    }

    SpellInfo const* castInfo = sSpellMgr->GetSpellInfo(castId, DIFFICULTY_NONE);
    if (uint32 const focus = castInfo->RequiresSpellFocus)
    {
        // The nearest spawned focus of that type: walk into its radius.
        constexpr float FOCUS_SEARCH_RANGE = 60.0f;
        if (GameObject* const nearest = NearestSpellFocusObject(bot, focus, FOCUS_SEARCH_RANGE))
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
        BOT_QUEST_DIAG(bot, state, "cast step spell " + std::to_string(castId) + " (step spell "
            + std::to_string(step.SpellId) + ") waits for the bot to stop moving");
        return true;
    }

    // A bot arriving on its travel mount: the core refuses a mounted cast (SPELL_FAILED_NOT_MOUNTED) of a
    // spell without SPELL_ATTR0_ALLOW_WHILE_MOUNTED. Dismount, as the quest-item paths do, before casting.
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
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
        BOT_QUEST_DIAG(bot, state, failure);
        return false;
    }
    InteractEv("cast", bot, state, castId, ObjectGuid::Empty, questId, "cast")
        .UInt("spell", castId).UInt("step_spell", step.SpellId).Bool("button", buttonSpell).Emit();
    // A button that sends an event starts what the next rows play; the cast itself credits nothing.
    if (buttonSpell && stepSpell->HasEffect(SPELL_EFFECT_SEND_EVENT))
    {
        Advance(bot, state);
        return true;
    }
    state.CastBefore = before;
    state.CastSpell = castId;
    state.CastMs = getMSTime();
    return true;
}

namespace
{
    /// How far from a cast row's point the creature that gives its spell may stand.
    constexpr float CLICK_STEP_SEARCH_YD = 30.0f;
    /// A height difference no walk or jump covers: the object is only reached by being carried to it.
    constexpr float CARRIED_HEIGHT_YD = 30.0f;
    /// How often a collect row yields to the ride before it is left to the ordinary failure handling.
    constexpr uint32 CLICK_STEP_YIELDS = 3;
    /// The longest a world script's hold keeps the ordinary stages off the bot.
    constexpr uint32 HELD_ALOFT_MAX_MS = 3 * MINUTE * IN_MILLISECONDS;

    /// Spell -> the creatures whose spellclick casts it.
    std::vector<uint32> const& SpellClickCreaturesGiving(uint32 spellId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, creature] : sObjectMgr->GetCreatureTemplates())
                for (auto const& [npc, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                    built[info.spellId].push_back(npc);
            return built;
        }();
        static std::vector<uint32> const none;
        auto const itr = index.find(spellId);
        return itr != index.end() ? itr->second : none;
    }

    /// A script, not the bot's own flight, a seat or a spell's gravity effect (which ends with its aura), keeps the
    /// bot off the ground.
    bool HeldAloft(Player const* bot)
    {
        return bot->IsAlive() && bot->IsGravityDisabled() && !bot->CanFly() && !bot->HasAuraType(SPELL_AURA_FLY)
            && !bot->HasAuraType(SPELL_AURA_DISABLE_GRAVITY) && !bot->HasAuraType(SPELL_AURA_MOD_ROOT_DISABLE_GRAVITY)
            && !bot->HasAuraType(SPELL_AURA_MOD_STUN_DISABLE_GRAVITY) && !bot->IsMounted() && !bot->IsInFlight()
            && !bot->GetVehicle() && !bot->GetTransport();
    }
}

std::vector<uint32> BotQuestMgr::ClickCreaturesAtStep(Player* bot, BotGuideStep const& step, float& x, float& y, float& z)
{
    std::vector<uint32> atPoint;
    std::vector<uint32> const& givers = SpellClickCreaturesGiving(step.SpellId);
    if (givers.empty() || !step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return atPoint;
    for (uint32 entry : givers)
    {
        float spawnX = 0.0f, spawnY = 0.0f, spawnZ = 0.0f;
        if (FindCreatureSpawnNear(bot->GetMapId(), entry, x, y, spawnX, spawnY, spawnZ)
            && std::hypot(spawnX - x, spawnY - y) <= CLICK_STEP_SEARCH_YD)
            atPoint.push_back(entry);
    }
    return atPoint;
}

bool BotQuestMgr::ClickStepSpell(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    std::vector<uint32> const givers = ClickCreaturesAtStep(bot, step, x, y, z);
    if (givers.empty())
        return false;

    // The click has already landed: the row is done.
    if (bot->HasAura(step.SpellId))
    {
        Advance(bot, state);
        return true;
    }
    return SpellClickStepCreature(bot, state, step, givers, "cast_step_spell", /*walkToSpawn*/ true);
}

bool BotQuestMgr::YieldCollectToClick(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route || !step.QuestId || (step.Action != BotGuideAction::Collect && step.Action != BotGuideAction::Objective))
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    if (!quest || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    uint32 progress = 0;
    for (QuestObjective const& objective : quest->GetObjectives())
        progress += uint32(std::max(bot->GetQuestObjectiveData(objective), 0));
    if (state.ClickQuest != step.QuestId || state.ClickProgress != progress)
    {
        state.ClickQuest = step.QuestId;
        state.ClickProgress = progress;
        state.ClickYields = 0;
    }
    if (state.ClickYields >= CLICK_STEP_YIELDS)
        return false;

    // The click row just after this one, or just before it (the bot is back where the click is).
    for (int32 const offset : { 1, -1 })
    {
        int64 const index = int64(state.Step) + offset;
        if (index < 0 || index >= int64(state.Route->Steps.size()))
            continue;
        BotGuideStep const& click = state.Route->Steps[index];
        if (click.Action != BotGuideAction::Cast || !click.SpellId || bot->HasSpell(click.SpellId)
            || bot->HasAura(click.SpellId))
            continue;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (ClickCreaturesAtStep(bot, click, x, y, z).empty() || bot->GetExactDist2d(x, y) > CLICK_STEP_SEARCH_YD
            || std::fabs(bot->GetPositionZ() - z) > CARRIED_HEIGHT_YD / 2)
            continue;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM || bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            bool carried = false, reachable = false;
            for (uint32 source : GetItemSourceGameObjects(uint32(objective.ObjectID)))
                for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(source))
                    if (spawn.Map == bot->GetMapId() && std::hypot(spawn.X - x, spawn.Y - y) <= CLICK_STEP_SEARCH_YD)
                    {
                        bool const far = std::fabs(spawn.Z - z) > CARRIED_HEIGHT_YD;
                        carried = carried || far;
                        reachable = reachable || !far;
                    }
            if (!carried || reachable)
                continue;
            GuideEv("step", "skipped", bot, state).Str("guide", state.Route->Key).UInt("zygor_step", step.Order)
                .Str("action", ActionName(step.Action)).Str("kind", "yield_to_click").UInt("spell", click.SpellId).Emit();
            ++state.ClickYields;
            state.CurrentQuest = step.QuestId;
            if (offset > 0)
                Advance(bot, state);
            else
                state.Step = uint32(index);
            return true;
        }
    }
    return false;
}

bool BotQuestMgr::TickHeldAloft(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    BotGuideStep const& step = *tick.Step;
    if (!HeldAloft(bot))
    {
        state.HeldSinceMs = 0;
        state.HeldExpired = false;
        return YieldCollectToClick(bot, state, step);
    }

    if (!state.HeldSinceMs)
        state.HeldSinceMs = tick.Now ? tick.Now : 1;
    uint32 const heldMs = getMSTimeDiff(state.HeldSinceMs, tick.Now);
    if (heldMs >= HELD_ALOFT_MAX_MS)
    {
        if (!state.HeldExpired)
            InteractEv("held", bot, state, 0, ObjectGuid::Empty, state.CurrentQuest, "expired").UInt("ms", heldMs).Emit();
        state.HeldExpired = true;
        return false;
    }

    RefreshStepBudget(state, tick.Now);
    state.RestExit = "held aloft";
    // The click row that put the bot here is done.
    if (step.Action == BotGuideAction::Cast && step.SpellId && bot->HasAura(step.SpellId))
    {
        InteractEv("cast", bot, state, step.SpellId, ObjectGuid::Empty, state.CurrentQuest, "carried")
            .UInt("spell", step.SpellId).Emit();
        Advance(bot, state);
        return true;
    }
    if (!bot->movespline->Finalized())
        return true;

    if (Quest const* quest = step.QuestId ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
        quest && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM || bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            for (uint32 entry : GetItemSourceGameObjects(uint32(objective.ObjectID)))
                if (GameObject* go = bot->FindNearestGameObject(entry, BOT_INTERACT_RANGE);
                    go && go->isSpawned() && BotLootMgr::ChestOpenableBy(bot, go))
                {
                    LootQuestGameObject(bot, state, go, step.QuestId, uint32(objective.ObjectID));
                    return true;
                }
        }

    // What attacks the bot is fought from where it hangs.
    if (bot->IsInCombat())
        RunTargetLayer(bot, state, &step);
    return true;
}
