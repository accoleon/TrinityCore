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

// BotQuestMgr: quest vehicles, carried rides and possessed units - the controlled vehicle, the `|invehicle` leg,
// vehicle spells, pet actions of a possessed unit.

#include "BotQuestMgr.h"
#include "BotGuideMgr.h"
#include "Loot.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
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
#include "BotQuestMgrActionsShared.h"

using namespace BotQuestDetail;

namespace
{
    /// Whether \a vehicle cannot be moved by its rider (VEHICLE_FLAG_FIXED_POSITION: a cannon, a hovering platform
    /// its script moves): the bot issues it no movement while its spells serve an objective.
    bool IsFixedPositionVehicle(Unit const* vehicle)
    {
        Vehicle const* const kit = vehicle ? vehicle->GetVehicleKit() : nullptr;
        return kit && kit->GetVehicleInfo() && (kit->GetVehicleInfo()->Flags & VEHICLE_FLAG_FIXED_POSITION);
    }

    // A launch from a quest vehicle (Forsaken Catapult 36283's Launch 68659): the seat change, the eject at 1.5 s and the
    // jump at 2.5 s (spell_ioc_launch), then the flight - the bot holds that long before its next vehicle decision.
    constexpr uint32 BOT_VEHICLE_LAUNCH_HOLD_MS = 10000;

    // A quest-vehicle spellclick is sent at most once per interval, and the step gives up after this many
    // clicks that left the bot unseated (Brann's Flying Machine 30134: 512 clicks in 128 s, never seated).
    constexpr uint32 BOT_RIDE_CLICK_INTERVAL_MS = 2000;

    constexpr uint32 BOT_RIDE_CLICK_MAX_UNSEATED = 5;

    char const* const PROBLEM_VEHICLE_NOT_SEATED = "vehicle_not_seated";   // ride spellclicks that never seat the bot

    /// \a vehicle is the one the step's scene item summoned for \a bot (the Incense Burner's 79586 summons
    /// Vision of the Past 42693 and seats its caster): its script runs the scene and sets the bot down. Neither driven
    /// nor left; the step's own action (UseSceneItem) holds the seat and its budget.
    bool IsSceneItemVehicle(Player const* bot, Unit const* vehicle, bool sceneUsedThisStep)
    {
        return sceneUsedThisStep && vehicle && vehicle->IsSummon() && vehicle->ToTempSummon()->GetSummonerGUID() == bot->GetGUID();
    }

    /// The unit \a bot possesses (CHARM_TYPE_POSSESS: Unit::isPossessed, its charmer the bot); none while
    /// the bot is seated on a vehicle (that charm is DriveControlledVehicle's).
    Unit* GetPossessedUnit(Player* bot)
    {
        Unit* const charm = bot->GetCharmed();
        if (!charm || !charm->isPossessed() || charm->GetCharmerGUID() != bot->GetGUID() || bot->GetVehicleBase())
            return nullptr;
        return charm;
    }

    /// The client's CMSG_PET_ACTION for \a pet (WorldSession::HandlePetAction, then HandlePetActionHelper:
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

    /// The height a possessed flyer keeps over its target ("stay floating high enough, the soldiers will
    /// not attack you"), well inside a 100 yd siphon.
    constexpr float BOT_POSSESS_HOVER = 30.0f;

    constexpr uint32 BOT_PET_ACTION_REFIRE_MS = 8000;      // Siphon of Acherus 51859: a 6 s aura, one tick at its end

    constexpr uint32 BOT_POSSESS_MAX_REGAINS = 4;

    constexpr uint32 BOT_POSSESS_SETTLE_MS = 3000;

    char const* const STOP_PET_ACTION_SLOT_EMPTY = "pet_action_slot_empty";

    /// \a caster's \a spellInfo reaches \a target by the server's own measure (Spell::GetMinMaxRange +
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

    /// Every creature template whose KillCredit names \a creditEntry, spawned or not. A quest vehicle aims at the
    /// living creatures around it, so a credit creature that exists only as an event's summons (the Primalist army
    /// the Arcane Disc 193845 fires on) is a target too; GetKillCreditCreatures keeps only spawned templates, the
    /// ones a walk can be planned to.
    std::vector<uint32> const& KillCreditEntriesInWorld(uint32 creditEntry)
    {
        static std::vector<uint32> const none;
        auto const& index = GetKillCreditIndex();
        auto const itr = index.find(creditEntry);
        return itr != index.end() ? itr->second : none;
    }

    /// How long a quest vehicle's spell skips a target it hit or the server refused as out of range.
    constexpr uint32 BOT_VEHICLE_TARGET_SKIP_MS = 30 * IN_MILLISECONDS;

    /// How long an attacker of the ride is not aimed at again after a hit or a range refusal: Throw Torch's
    /// stalker despawns 3 s after its hit, so one still on the ride after this was missed.
    constexpr uint32 BOT_VEHICLE_ATTACKER_SKIP_MS = 4 * IN_MILLISECONDS;

    /// How far a bot throws itself with a vehicle's trajectory spell: the Two By Sea ships lie 115-140 yd off the catapults.
    constexpr float BOT_VEHICLE_LAUNCH_REACH = 200.0f;

    /// \a spellInfo throws the rider (Forsaken Catapult 36283's Launch 68659: a trajectory with neither damage nor a
    /// missile of its own), as opposed to a missile fired along a trajectory at the target (Burning Bark 382778:
    /// TRIGGER_MISSILE to the aimed point, plus a cone of damage).
    bool IsRiderLaunch(SpellInfo const* spellInfo)
    {
        if (!HasTrajDestEffect(spellInfo))
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE))
                return false;
        return true;
    }

    /// The area a vehicle spell hits around or in front of \a caster: the largest radius of an area or cone it selects
    /// from the caster, its own or that of the spell it triggers on the caster (Call of Life 383133: a periodic trigger
    /// of 383135, a 35 yd cone, every 250 ms), whether that is a cone (the caster must face the target), and whether a
    /// harmful spell hits that area (a self aura that only triggers it reads as a helpful spell).
    void SelfAreaOf(SpellInfo const* spellInfo, Unit const* caster, float& reach, bool& cone, bool& harmful, bool triggered = false)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE)
            {
                cone = true;
                harmful = harmful || !spellInfo->IsPositive();
                reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);
            }
            Targets const a = effect.TargetA.GetTarget();
            if (a == TARGET_DEST_CASTER || a == TARGET_SRC_CASTER || a == TARGET_UNIT_CASTER)
            {
                SpellTargetSelectionCategories const b = effect.TargetB.GetSelectionCategory();
                if (b == TARGET_SELECT_CATEGORY_AREA || b == TARGET_SELECT_CATEGORY_CONE)
                {
                    cone = cone || b == TARGET_SELECT_CATEGORY_CONE;
                    harmful = harmful || !spellInfo->IsPositive();
                    reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
                }
                else if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                    reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);

                if (!triggered && a == TARGET_UNIT_CASTER && effect.TriggerSpell
                    && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                    if (SpellInfo const* const next = sSpellMgr->GetSpellInfo(effect.TriggerSpell, caster->GetMap()->GetDifficultyID()))
                        SelfAreaOf(next, caster, reach, cone, harmful, true);
            }
        }
    }

    /// \a spellInfo wears its target down (damage, a damaging missile, or a harmful area it triggers): a target it hit stays
    /// its target until it dies. A spell whose hit is the credit (Throw Torch 67063) is not aimed at the same target again.
    bool WearsTargetDown(SpellInfo const* spellInfo, bool harmfulArea)
    {
        if (harmfulArea)
            return true;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE)
                || effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))
                return true;
        return false;
    }

    /// How far from its target a vehicle casts a spell that hits an area around or in front of it. A self aura that
    /// triggers a harmful cone (Call of Life 383133: 383135 every 250 ms for 3 s) is cast from half the cone's reach,
    /// where the target stays in it while both move: cast from the edge (34 yd of 35), it hit the Relentless Gust 194159
    /// and the Pupstingers 194142 almost never and held the whelp there.
    float SelfAreaCastReach(SpellInfo const* spellInfo, float selfReach, bool harmfulArea)
    {
        if (harmfulArea && spellInfo->IsPositive())
            return std::max(2.0f, selfReach / 2.0f);
        return std::max(2.0f, selfReach - 2.0f);
    }

    /// A cone spell hits what is in front of the vehicle: one that does not face \a target is turned to it first (the
    /// cast waits for the next tick). True when the vehicle was turned. A target almost straight above or below the
    /// vehicle has no stable bearing (the whelp flipped between north and south over a Weedling 1 yd off its axis and
    /// never cast): it is cast at as it is.
    bool TurnVehicleForCone(Unit* vehicle, Unit const* target, bool cone)
    {
        if (!cone || vehicle->HasInArc(float(M_PI) / 3.0f, target) || vehicle->GetExactDist2d(target) < 5.0f)
            return false;
        vehicle->StopMoving();
        vehicle->SetFacingToObject(target);
        return true;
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

    /// \a spellInfo is a self speed buff (Gallop 52268: aura 31 on the caster).
    bool IsSelfSpeedBuff(SpellInfo const* spellInfo)
    {
        if (!spellInfo->IsPositive())
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsAura() && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
                && (effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_ALWAYS
                    || effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_NOT_STACK))
                return true;
        return false;
    }

    /// A spell of a ride and who casts it: the vehicle its own, the rider those of an override bar the ride puts on it
    /// (the Assault Warframe 240124's Light Dart 1243733 and Purifying Blast 1247922).
    struct RideSpell
    {
        Unit* Caster;
        uint32 SpellId;
    };

    /// The spells \a bot can use from \a vehicle: the vehicle's, then the harmful aimed ones of the bot's own override
    /// bar, the longest cooldown first (the strongest shot is used whenever it is ready).
    std::vector<RideSpell> RideSpellsOf(Player* bot, Creature* vehicle)
    {
        std::vector<RideSpell> spells;
        for (uint32 spellId : vehicle->m_spells)
            if (spellId)
                spells.push_back({ vehicle, spellId });

        OverrideSpellDataEntry const* const bar = sOverrideSpellDataStore.LookupEntry(uint32(bot->GetOverrideSpellsId()));
        if (!bar)
            return spells;
        std::vector<SpellInfo const*> own;
        for (int32 spellId : bar->Spells)
        {
            SpellInfo const* const info = spellId ? sSpellMgr->GetSpellInfo(uint32(spellId), bot->GetMap()->GetDifficultyID()) : nullptr;
            // A missile sent to a point reads as helpful when its payload is a share of the target's health.
            if (info && (!info->IsPositive() || info->HasEffect(SPELL_EFFECT_TRIGGER_MISSILE))
                && (info->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)))
                own.push_back(info);
        }
        std::ranges::stable_sort(own, std::ranges::greater(), [](SpellInfo const* info) { return info->RecoveryTime; });
        for (SpellInfo const* info : own)
            spells.push_back({ bot, info->Id });
        return spells;
    }

    /// A vehicle row spell's cast is held for this long while the quest's credit comes (refreshing the budget).
    constexpr uint32 BOT_VEHICLE_ROW_HOLD_MS = 20000;

    constexpr uint32 BOT_VEHICLE_ROW_RECAST_MS = 5000;
}

namespace
{
    /// The height a flying \a vehicle goes to over (\a x, \a y): \a z, or over the water that covers it - its rider breathes.
    float AboveWaterFor(Unit const* vehicle, float x, float y, float z)
    {
        constexpr float OVER_WATER_YD = 10.0f;
        if (!vehicle->CanFly() && !vehicle->IsFlying())
            return z;
        float const water = vehicle->GetMap()->GetWaterLevel(vehicle->GetPhaseShift(), x, y);
        return water > INVALID_HEIGHT && z < water ? water + OVER_WATER_YD : z;
    }

    /// How high over the step's point a flying vehicle whose spells have no target yet waits for one.
    constexpr float BOT_RIDE_HOVER_YD = 40.0f;

    /// That height over (\a x, \a y): above the topmost surface, for a point whose floor \a z lies under a rampart or a roof.
    float HoverHeight(Unit const* vehicle, float x, float y, float z)
    {
        constexpr float ROOF_SEARCH_YD = 150.0f;
        return std::max(z, vehicle->GetMapHeight(x, y, z + ROOF_SEARCH_YD, true, ROOF_SEARCH_YD)) + BOT_RIDE_HOVER_YD;
    }
}

void BotQuestMgr::SteerVehicle(Player* bot, State& state, Unit* vehicle, float x, float y, float z)
{
    bool const sameEnd = state.HasMoveTarget && std::fabs(state.MoveX - x) <= 1.0f && std::fabs(state.MoveY - y) <= 1.0f
        && std::fabs(state.MoveZ - z) <= 1.0f;
    if (!sameEnd)
        state.RideFlightPath.clear();
    state.HasMoveTarget = true;
    state.MoveX = x;
    state.MoveY = y;
    state.MoveZ = z;

    // The next node of the line being flown, once the vehicle has come to the last one.
    if (!state.RideFlightPath.empty())
    {
        G3D::Vector3 const next = state.RideFlightPath.front();
        state.RideFlightPath.erase(state.RideFlightPath.begin());
        vehicle->GetMotionMaster()->MovePoint(0, next.x, next.y, next.z, false);
        return;
    }

    // A flying vehicle with something in its straight way goes over or around it, on the line a flying mount takes.
    if (vehicle->IsFlying() && !vehicle->IsWithinLOS(x, y, z + 2.0f))
    {
        G3D::Vector3 const from(vehicle->GetPositionX(), vehicle->GetPositionY(), vehicle->GetPositionZ());
        BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, x, y, z, false, &from);
        InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), state.CurrentQuest, plan.Ok ? "flight_line" : "no_flight_line")
            .Str("why", plan.Refusal).Str("shape", plan.Shape).UInt("nodes", uint32(plan.Path.size())).Real("x", x).Real("y", y).Real("z", z).Emit();
        if (plan.Ok && plan.Path.size() > 2)
        {
            state.RideFlightPath.assign(plan.Path.begin() + 2, plan.Path.end());
            vehicle->GetMotionMaster()->MovePoint(0, plan.Path[1].x, plan.Path[1].y, plan.Path[1].z, false);
            return;
        }
    }
    vehicle->GetMotionMaster()->MovePoint(0, x, y, z, true);
}

bool BotQuestMgr::DriveControlledVehicle(Player* bot, State& state, BotGuideStep const& step)
{
    Unit* const vehicle = bot->GetVehicleBase();
    uint32 const rideQuest = step.QuestId ? step.QuestId : state.CurrentQuest;

    // The weapon memory ends with the seat. A seat the bot did not leave itself is reported with what became of the
    // vehicle (killed, despawned, or still there).
    if (!state.WeaponVehicle.IsEmpty() && (!vehicle || vehicle->GetGUID() != state.WeaponVehicle))
    {
        if (!state.SelfLeftVehicle)
        {
            Creature const* const lost = ObjectAccessor::GetCreature(*bot, state.WeaponVehicle);
            InteractEv("ride", bot, state, lost ? lost->GetEntry() : 0, state.WeaponVehicle, rideQuest, "lost")
                .Bool("found", lost != nullptr).Bool("alive", lost && lost->IsAlive())
                .Real("hp_pct", lost ? lost->GetHealthPct() : 0.0f).UInt("vehicle_level", lost ? lost->GetLevel() : 0)
                .UInt("vehicle_max_hp", lost ? lost->GetMaxHealth() : 0).UInt("attackers", lost ? uint32(lost->getAttackers().size()) : 0)
                .Emit();
        }
        state.WeaponVehicle.Clear();
    }

    // A carried ride has ended (the script set the bot down): one event with where it landed.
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

    // The bot sits in a vehicle that is itself a passenger (24438: seat 1 of the caravan 44928, which rides
    // in seat 2 of the Stagecoach Harness 43336). Such a vehicle cannot move on its own, whether or not the seat charms
    // it: the vehicle at the root of the chain carries the bot. The next step (talk to Liam at the road's end) opened
    // a 912 yd walk trip with a steer leg every tick for the whole ride. The bot holds, seated, until it is set down.
    // A ride the bot's own spell summoned for it and that it does not steer (the Scourge Gryphon 28864 of the
    // Scarlet Cannon's escape 52588 flies its path to Death's Breach; the Mine Car 28817 follows its miner) carries the
    // bot the same way while it moves. The turn-in step after the escape steered the seated bot toward Valanar every few
    // seconds of the flight; the bot was set down 58 yd under the gryphon at the path's end.
    Unit* carrier = vehicle ? vehicle->GetVehicleBase() : nullptr;
    if (!carrier && vehicle && vehicle->GetCharmerGUID() != bot->GetGUID())
        if (TempSummon const* const summon = vehicle->ToTempSummon(); summon && summon->GetSummonerGUID() == bot->GetGUID()
            && (!vehicle->movespline->Finalized() || vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE
                || vehicle->IsFlying()))
            carrier = vehicle;
    if (carrier)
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
            ThrowFromCarriedRide(bot, state, rideQuest);
            BOT_QUEST_DIAG(bot, state, "carried by '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry()) + ") on '"
                + root->GetName() + "' (entry " + std::to_string(root->GetEntry()) + "); holding seated",
                "at (" + std::to_string(int32(root->GetPositionX())) + ", " + std::to_string(int32(root->GetPositionY())) + ")");
            if (!root->movespline->Finalized() || root->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
                RefreshStepBudget(state, getMSTime());
            return true;
        }
    }

    if (!vehicle || vehicle->GetCharmerGUID() != bot->GetGUID())
        return false;
    state.SelfLeftVehicle = false;
    if (state.RideBoardVehicle != vehicle->GetGUID())
    {
        state.RideBoardVehicle = vehicle->GetGUID();
        state.RideBoardPos = vehicle->GetPosition();
        state.RideFlightPath.clear();
    }

    // The vehicle the step's scene item summoned for the bot (the Incense Burner's 79586 summons Vision of the
    // Past 42693 and seats its caster) runs the scene: it is neither driven to the step's point nor left. The step's own
    // action holds the seat (UseSceneItem refreshes the budget while the bot rides) until the scene sets the bot down.
    // Driven, the vision was carried back toward the entrance once its path ended and the use step's 30 s ran out seated.
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    // A quest vehicle whose own spells serve the step's quest's open MONSTER objective
    // (the Overloaded Harvest Golem 42601's Reaping Blows at Energized Harvest Reapers 42342 for
    // 26257) is the step's weapon: drive it to the targets and cast, instead of riding it to the
    // step's point and leaving it - leaving despawns such a vehicle and the objective with it.
    // With no target in its area yet it is driven to the step's point and held there, seated.
    // A vehicle whose own script runs a path (Crowley's Horse 35231: path 35231, eject at node 33) carries
    // the bot: no movement is issued to it and the bot does not leave it - the script's eject ends the ride. Its
    // spells are still the bot's part.
    if (Creature* const scripted = vehicle->ToCreature(); scripted && VehicleRunsOwnPath(scripted))
    {
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        // Asked with no quest too - the ride's attackers are its spells' targets whatever the step.
        VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, scripted, /*drive*/ false);
        if (engage != VehicleEngage::Cast)
            BOT_QUEST_DIAG(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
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
        // The escape spell was cast from this seat: its summon boards the bot on the carrier within a moment
        // (52588 -> 52589 -> Scourge Gryphon 28864). Until then the bot holds; a bot still in the weapon after that is not
        // carried (the summon failed or seated nobody), and leaves the weapon plainly rather than staying in it.
        if (!state.EscapeCastVehicle.IsEmpty() && state.EscapeCastVehicle == vehicle->GetGUID())
        {
            constexpr uint32 BOT_ESCAPE_SEAT_MS = 6000;
            if (getMSTimeDiff(state.EscapeCastMs, getMSTime()) < BOT_ESCAPE_SEAT_MS)
            {
                BOT_QUEST_DIAG(bot, state, "cast the escape spell of '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + "); holding for its carrier");
                return true;
            }
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "escape_carried_nobody")
                .UInt("escape_ms", getMSTimeDiff(state.EscapeCastMs, getMSTime())).Emit();
            state.EscapeCastVehicle.Clear();
            state.EscapeCastMs = 0;
            state.HasMoveTarget = false;
            state.SelfLeftVehicle = true;
            bot->ExitVehicle();
            return true;
        }
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        VehicleEngage const engage = questId ? EngageFromQuestVehicle(bot, state, questId, quested, /*drive*/ true) : VehicleEngage::None;
        if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
            return true;
        holdSeated = engage == VehicleEngage::Waiting;
        if (engage == VehicleEngage::None && questId && DriveToBarPart(bot, state, questId, quested))
            return true;
        // A used weapon whose spells serve no open objective any more is left at once, not driven to the
        // step's point (the golem 42601 despawns on leaving its area and the turn-in step times out). An airborne one
        // (Wyrmrest Vanquisher 27996, Wintergarde Gryphon 27258) is still driven to the step's point and left there:
        // leaving it in the air drops the bot.
        // A ride summoned for the bot itself is its mount while the quest is open, also once its spells have no target
        // left: it is driven to the step's point below, not left.
        TempSummon const* const ownRide = quested->ToTempSummon();
        bool const ridesOn = ownRide && ownRide->GetSummonerGUID() == bot->GetGUID() && questId
            && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && step.HasCoordinate();
        if (engage == VehicleEngage::None && state.WeaponVehicle == vehicle->GetGUID() && !vehicle->IsFlying() && !ridesOn)
        {
            // A weapon with an escape of its own (Scarlet Cannon 28833's Skeletal Gryphon Escape 52588 hands the
            // rider to a Scourge Gryphon 28864 that flies it back to Death's Breach) is left by that spell, as a player
            // does. Left plainly, the bot stood on the Scarlet ship and walked back across the defended beach.
            if (CastVehicleEscapeSpell(bot, state, quested))
                return true;
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "spells_serve_no_open_objective").Emit();
            state.HasMoveTarget = false;
            state.WeaponVehicle.Clear();
            state.SelfLeftVehicle = true;
            bot->ExitVehicle();
            return true;
        }
        // A flying weapon the bot summoned (the Ruby Whelpling 186771 of Training Wings 70061) is flown back to where
        // the bot boarded it and left there, as the retail whelp sets its rider down on the training platform: driven to
        // the guide's next point, it carried the bot across the zone at 300 yd up.
        if (engage == VehicleEngage::None && state.WeaponVehicle == vehicle->GetGUID() && vehicle->IsFlying() && !ridesOn
            && state.RideBoardVehicle == vehicle->GetGUID())
            if (TempSummon const* const summon = quested->ToTempSummon(); summon && summon->GetSummonerGUID() == bot->GetGUID())
            {
                Position const& home = state.RideBoardPos;
                if (vehicle->GetExactDist(home) > 3.0f)
                {
                    if (!state.HasMoveTarget || std::fabs(state.MoveX - home.GetPositionX()) > 1.0f
                        || std::fabs(state.MoveY - home.GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
                    {
                        SteerVehicle(bot, state, vehicle, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ());
                        BOT_QUEST_DIAG(bot, state, "flying quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                            + ") back to where it was boarded", std::to_string(uint32(vehicle->GetExactDist(home))) + " yd away");
                    }
                    CastVehicleSpeedSpell(bot, state, quested, vehicle->GetExactDist(home));
                    RefreshStepBudget(state, getMSTime());
                    return true;
                }
                InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "returned_to_boarding_point")
                    .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Real("z", vehicle->GetPositionZ()).Emit();
                state.HasMoveTarget = false;
                state.WeaponVehicle.Clear();
                state.SelfLeftVehicle = true;
                bot->ExitVehicle();
                return true;
            }
    }

    // Boarded at the end of an approach lane: the ride leaves by that lane (BotTargetMgr::LeaveWaypoint) until the
    // vehicle is outside every threat's reach, then drives on to the step's point. Straight at the guide's next point, the
    // Havenshire horse rode through the paddock past Stable Master Kitrik 28683.
    if (!holdSeated)
        if (G3D::Vector3 leave; BotTargetMgr::LeaveWaypoint(bot, vehicle, state.Layer, leave))
        {
            if (!state.HasMoveTarget || std::fabs(state.MoveX - leave.x) > 1.0f || std::fabs(state.MoveY - leave.y) > 1.0f
                || vehicle->movespline->Finalized())
            {
                state.HasMoveTarget = true;
                state.MoveX = leave.x;
                state.MoveY = leave.y;
                state.MoveZ = leave.z;
                vehicle->GetMotionMaster()->MovePoint(0, leave.x, leave.y, leave.z, true);
                BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + ") out by the approach lane", std::to_string(uint32(vehicle->GetDistance(leave.x, leave.y, leave.z))) + " yd to its next point");
            }
            if (Creature* const driven = vehicle->ToCreature())
                CastVehicleSpeedSpell(bot, state, driven, vehicle->GetDistance(leave.x, leave.y, leave.z));
            RefreshStepBudget(state, getMSTime());
            return true;
        }

    // A `use` row with no item is the vehicle's own ability (Horseman's Call 52362 for 12687, whose quest has no
    // objective for EngageFromQuestVehicle to serve): cast where the spell may be cast, and never leave the vehicle for
    // it. Left at the row's point, the bot rewound to the leg, re-boarded and left again until the rewind cap.
    if (!holdSeated && step.Action == BotGuideAction::Use && !step.ItemId)
        if (Creature* const driven = vehicle->ToCreature(); driven && UseVehicleRowSpell(bot, state, step, driven))
            return true;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!(holdSeated && IsFixedPositionVehicle(vehicle)) && step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        && vehicle->GetMapId() == bot->GetMapId()
        && (z = AboveWaterFor(vehicle, x, y, z), z = holdSeated && vehicle->IsFlying() ? HoverHeight(vehicle, x, y, z) : z,
            vehicle->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 2.0f))
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - x) > 1.0f || std::fabs(state.MoveY - y) > 1.0f
            || vehicle->movespline->Finalized())
        {
            SteerVehicle(bot, state, vehicle, x, y, z);
            BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry "
                + std::to_string(vehicle->GetEntry()) + ") to the step's point",
                std::to_string(uint32(vehicle->GetDistance(x, y, z))) + " yd away");
        }
        // The vehicle's speed buff on the way; a moving ride is the step's progress.
        if (Creature* const driven = vehicle->ToCreature())
            CastVehicleSpeedSpell(bot, state, driven, vehicle->GetDistance(x, y, z));
        if (!vehicle->movespline->Finalized())
            RefreshStepBudget(state, getMSTime());
        return true;
    }

    if (holdSeated)
    {
        BOT_QUEST_DIAG(bot, state, "holding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + "): its spells serve an open objective with no target in its area yet");
        return true;
    }

    InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left")
        .Str("why", step.HasCoordinate() ? "arrived_at_point" : "no_point_to_drive_to").Emit();
    state.HasMoveTarget = false;
    state.SelfLeftVehicle = true;
    bot->ExitVehicle();
    return true;
}

bool BotQuestMgr::DriveToBarPart(Player* bot, State& state, uint32 questId, Creature* vehicle)
{
    constexpr float SEARCH_YD = 150.0f;
    TempSummon const* const ride = vehicle->ToTempSummon();
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!ride || ride->GetSummonerGUID() != bot->GetGUID() || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    Creature* target = nullptr;
    bool open = false;
    for (QuestObjective const& part : quest->GetObjectives())
    {
        uint32 const entry = uint32(part.ObjectID);
        if (!IsBarCreaturePart(part) || bot->GetQuestObjectiveData(part) >= part.Amount
            || !bot->IsQuestObjectiveCompletable(questId, part.ID) || ApproachCreditRange(entry, entry) <= 0.0f)
            continue;
        open = true;
        std::list<Creature*> found;
        vehicle->GetCreatureListWithEntryInGrid(found, entry, SEARCH_YD);
        for (Creature* candidate : found)
            if (candidate->IsAlive() && bot->CanSeeOrDetect(candidate)
                && (!target || vehicle->GetExactDistSq(candidate) < vehicle->GetExactDistSq(target)))
                target = candidate;
    }
    if (!open)
        return false;
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "seated on '" + vehicle->GetName() + "': every creature it fills the bar with is gone; waiting for a respawn");
        return true;
    }
    if (!state.HasMoveTarget || std::fabs(state.MoveX - target->GetPositionX()) > 1.0f
        || std::fabs(state.MoveY - target->GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
    {
        state.HasMoveTarget = true;
        state.MoveX = target->GetPositionX();
        state.MoveY = target->GetPositionY();
        state.MoveZ = target->GetPositionZ();
        vehicle->GetMotionMaster()->MovePoint(0, state.MoveX, state.MoveY, state.MoveZ, true);
        BOT_QUEST_DIAG(bot, state, "driving '" + vehicle->GetName() + "' over '" + target->GetName() + "' (entry "
            + std::to_string(target->GetEntry()) + ") for quest " + std::to_string(questId),
            std::to_string(uint32(vehicle->GetDistance(target))) + " yd away");
    }
    if (!vehicle->movespline->Finalized())
        RefreshStepBudget(state, getMSTime());
    return true;
}

bool BotQuestMgr::LeaveUncontrolledRide(Player* bot, State& state, uint32 questId)
{
    constexpr uint32 BOT_RIDE_NO_CONTROL_MS = 8000;
    Unit* const base = bot->GetVehicleBase();
    Creature* const vehicle = base ? base->ToCreature() : nullptr;
    if (!vehicle || vehicle->GetCharmerGUID() == bot->GetGUID() || vehicle->GetVehicleBase() || VehicleRunsOwnPath(vehicle)
        || !vehicle->movespline->Finalized() || !state.RideSeatedMs || state.RideSeatedVehicle != vehicle->GetGUID()
        || getMSTimeDiff(state.RideSeatedMs, getMSTime()) < BOT_RIDE_NO_CONTROL_MS)
        return false;
    VehicleSeatEntry const* const seat = bot->GetVehicle() ? bot->GetVehicle()->GetSeatForPassenger(bot) : nullptr;
    if (!seat || !seat->HasFlag(VEHICLE_SEAT_FLAG_CAN_CONTROL))
        return false;               // a passenger seat: someone else drives
    InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, "left").Str("why", "seat_gives_no_control")
        .Str("vehicle_charmer", vehicle->GetCharmerGUID().ToString()).UInt("seated_ms", getMSTimeDiff(state.RideSeatedMs, getMSTime())).Emit();
    state.RideSkip.insert(vehicle->GetGUID());
    state.RideSeatedVehicle.Clear();
    state.RideSeatedMs = 0;
    state.RidePick.Clear();
    state.HasMoveTarget = false;
    bot->ExitVehicle();
    return true;
}

bool BotQuestMgr::DriveVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 carrySpell)
{
    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
    {
        if (Unit* const ride = bot->GetVehicleBase())
        {
            // The quest is done but the ride is not: the vehicle's spells still answer what attacks it.
            if (Creature* const rideCreature = ride->ToCreature())
                if (CastVehicleSpellAtAttackers(bot, state, questId, rideCreature))
                {
                    RefreshStepBudget(state, getMSTime());
                    return true;
                }
            BOT_QUEST_DIAG(bot, state, "riding a quest vehicle whose quest " + std::to_string(questId) + " is done; waiting for the ride to end");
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
        BOT_QUEST_DIAG(bot, state, "launched from a quest vehicle for quest " + std::to_string(questId) + "; holding for the landing");
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The unseated-click count is per step attempt; a seat resets it.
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
            state.RideSeatedMs = getMSTime();
            InteractEv("ride", bot, state, seatedOn->GetEntry(), seatedOn->GetGUID(), questId, "seated").Int("seat", int32(bot->GetTransSeat()))
                .UInt("clicks", state.RideClickCount).Str("vehicle_charmer", seatedOn->GetCharmerGUID().ToString())
                .Bool("bot_controls", seatedOn->GetCharmerGUID() == bot->GetGUID()).Emit();
        }
        if (LeaveUncontrolledRide(bot, state, questId))
            return true;
        state.RideClickCount = 0;
        state.RideClickOutcome.clear();
        state.RidePick.Clear();
        state.SelfLeftVehicle = false;
        // Boarded for a `use` row's vehicle spell: the row itself is ridden (DriveControlledVehicle).
        if (carrySpell)
        {
            RefreshStepBudget(state, getMSTime());
            return true;
        }

        // A vehicle the seat lets the bot steer (its charmer is the bot: the Havenshire horses' 52263 for
        // 12680), that runs no path of its own (Crowley's Horse 35231 does), is not fixed in place (a cannon), not
        // carried by another vehicle and not a scene item's: the leg is done on the seat. The guide's following rows
        // are ridden in it - DriveControlledVehicle drives it to their points and casts its spells there. Held here,
        // the bot sat on the horse at the stable until Stable Master Kitrik 28683 came round and killed it.
        if (Creature* const ridden = seatedOn ? seatedOn->ToCreature() : nullptr;
            ridden && ridden->GetCharmerGUID() == bot->GetGUID() && !ridden->GetVehicleBase() && !VehicleRunsOwnPath(ridden)
            && !IsSceneItemVehicle(bot, ridden, state.SceneStep == state.Step && state.SceneUseMs)
            && !IsFixedPositionVehicle(ridden))
        {
            Creature const* nearestElite = nullptr;
            std::list<Creature*> around;
            ridden->GetCreatureListWithEntryInGrid(around, 0, 100.0f);
            for (Creature const* creature : around)
                if (creature->IsAlive() && creature->IsElite() && creature->IsHostileTo(bot) && !creature->IsVehicle()
                    && !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK)
                    && (!nearestElite || ridden->GetExactDist2d(creature) < ridden->GetExactDist2d(nearestElite)))
                    nearestElite = creature;
            InteractEv("ride", bot, state, ridden->GetEntry(), ridden->GetGUID(), questId, "leg_done")
                .Str("why", "seated_in_controlled_vehicle").Real("x", ridden->GetPositionX()).Real("y", ridden->GetPositionY())
                .UInt("elite_entry", nearestElite ? nearestElite->GetEntry() : 0)
                .Real("elite_yd", nearestElite ? ridden->GetExactDist2d(nearestElite) : -1.0f)
                .Bool("in_combat", bot->IsInCombat()).Emit();
            state.EvDoneWhy = "seated_in_controlled_vehicle";
            Advance(bot, state);
            return true;
        }

        UseQuestVehicleSpell(bot, state, questId);
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The hostile elites around the stable (Stable Master Kitrik 28683, whose Repo 52265 on aggro despawns the
    // horse and engages its rider) and where each can be by the time the bot is seated: its own position and, on a
    // patrol, its waypoint path's nodes it can walk to meanwhile. A vehicle is clear when neither it, nor the walk to it,
    // nor the ride from it toward the guide's next point comes within an elite's aggro range of any of those.
    struct EliteWatch
    {
        Creature const* Elite;
        float Aggro;
        float Speed;
        std::vector<Position> Reach;    // the elite's position, then its path nodes (all, filtered per pick by time)
    };
    std::vector<EliteWatch> elites;
    {
        std::list<Creature*> around;
        bot->GetCreatureListWithEntryInGrid(around, 0, BOT_CREATURE_SEARCH_RANGE + 60.0f);
        for (Creature const* creature : around)
        {
            // The vehicles themselves are what the bot boards, never a threat (an Acherus Deathcharger 28782 is elite).
            if (!creature->IsAlive() || !creature->IsElite() || !creature->IsHostileTo(bot) || creature->IsInEvadeMode()
                || creature->IsVehicle() || creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                continue;
            WaypointPath const* path = creature->GetWaypointPathId() ? sWaypointMgr->GetPath(creature->GetWaypointPathId()) : nullptr;
            // A patrol moves at its path's pace (Kitrik's path 10276400 is walked), anything else at its current gait.
            bool const walks = path ? path->MoveType == WaypointMoveType::Walk : creature->IsWalking();
            EliteWatch watch{ creature, creature->GetAttackDistance(bot), creature->GetSpeed(walks ? MOVE_WALK : MOVE_RUN), {} };
            watch.Reach.push_back(creature->GetPosition());
            if (path)
                for (WaypointNode const& node : path->Nodes)
                    watch.Reach.emplace_back(node.X, node.Y, node.Z);
            elites.push_back(std::move(watch));
        }
    }
    bool hasRideDest = false;
    float rideDestX = 0.0f, rideDestY = 0.0f, rideDestZ = 0.0f;
    if (state.Route)
        for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && i <= state.Step + 3 && !hasRideDest; ++i)
        {
            BotGuideStep const& next = state.Route->Steps[i];
            if (next.HasCoordinate() && next.HasMapId && next.MapId == bot->GetMapId()
                && sBotGuideMgr->ResolveCoordinate(bot, next, rideDestX, rideDestY, rideDestZ))
                hasRideDest = true;
        }
    auto segmentDist = [](float ax, float ay, float bx, float by, float px, float py)
    {
        float const dx = bx - ax, dy = by - ay;
        float const len2 = dx * dx + dy * dy;
        float t = len2 > 0.01f ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const qx = ax + t * dx - px, qy = ay + t * dy - py;
        return std::sqrt(qx * qx + qy * qy);
    };
    float const botSpeed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    // The yards a vehicle keeps beyond the elites' aggro ranges (a negative value: inside one).
    auto clearance = [&](Creature const* vehicle, EliteWatch const** worst)
    {
        float result = std::numeric_limits<float>::max();
        float const boardSecs = bot->GetExactDist2d(vehicle) / botSpeed + 2.0f;
        for (EliteWatch const& watch : elites)
        {
            Position const& now = watch.Reach.front();
            float const walkable = watch.Speed * boardSecs;
            for (size_t i = 0; i < watch.Reach.size(); ++i)
            {
                Position const& at = watch.Reach[i];
                // A path node counts once the elite can get there before the bot is seated.
                float slack = 0.0f;
                if (i == 0)
                    slack = walkable;
                else if (now.GetExactDist2d(at) > walkable)
                    continue;
                float d = vehicle->GetExactDist2d(at.GetPositionX(), at.GetPositionY());
                d = std::min(d, segmentDist(bot->GetPositionX(), bot->GetPositionY(), vehicle->GetPositionX(), vehicle->GetPositionY(),
                    at.GetPositionX(), at.GetPositionY()));
                if (hasRideDest)
                    d = std::min(d, segmentDist(vehicle->GetPositionX(), vehicle->GetPositionY(), rideDestX, rideDestY,
                        at.GetPositionX(), at.GetPositionY()));
                float const margin = d - watch.Aggro - slack;
                if (margin < result)
                {
                    result = margin;
                    if (worst)
                        *worst = &watch;
                }
            }
        }
        return result;
    };
    constexpr float BOT_VEHICLE_CLEAR_YD = 5.0f;

    // Not seated yet: a creature the bot may spellclick - one clear of the hostile elites first, then the last
    // talked-to NPC's entry (the guide's `talk` line before an `|invehicle` leg names it), then the nearest; with no
    // clear one, the one farthest from their reach.
    // Beside the vehicles in reach of the bot, those around the leg's point on its side toward the guide's next
    // point (the Havenshire stable's northeast fence, toward Death's Breach): a bot arriving from the west otherwise saw
    // only the horses on Kitrik's spawn and patrol nodes 1-2.
    float legX = 0.0f, legY = 0.0f, legZ = 0.0f;
    // Only once the bot is at the leg (within BOT_VEHICLE_PICK_RANGE of its point): from afar the bot walks the routed
    // way to the point first - a straight walk at a horse 120 yd off crossed Havenshire's mobs.
    bool const legResolved = !carrySpell && step.HasCoordinate() && step.HasMapId && step.MapId == bot->GetMapId()
        && sBotGuideMgr->ResolveCoordinate(bot, step, legX, legY, legZ);
    bool const hasLeg = legResolved && bot->GetExactDist2d(legX, legY) <= BOT_VEHICLE_PICK_RANGE;
    // A `use` row's vehicle spell names its vehicle; once phased (aura 52359 from Salanar's accept) the Acherus
    // Deathchargers 28782 stand within BOT_CREATURE_SEARCH_RANGE (ride bot_yd 9.3 and 39.4), so the normal range finds them.
    float const searchRange = carrySpell ? BOT_CREATURE_SEARCH_RANGE
        : hasLeg ? std::min(BOT_CREATURE_SEARCH_RANGE, bot->GetExactDist2d(legX, legY) + BOT_VEHICLE_PICK_RANGE * 1.5f) : BOT_VEHICLE_PICK_RANGE;
    auto inPickArea = [&](Creature const* creature)
    {
        if (carrySpell)
            return true;
        // Far from a leg whose point is known, nothing around the bot is the leg's ride: the bot walks the
        // routed way to the point and picks there. At Death's Breach, 270 yd from 12680's stable, the Scourge Gryphons
        // in reach were picked.
        if (legResolved && !hasLeg)
            return false;
        if (bot->GetExactDist2d(creature) <= BOT_VEHICLE_PICK_RANGE)
            return true;
        if (!hasLeg || creature->GetExactDist2d(legX, legY) > BOT_VEHICLE_PICK_RANGE * 1.5f)
            return false;
        if (!hasRideDest)
            return creature->GetExactDist2d(legX, legY) <= BOT_VEHICLE_PICK_RANGE;
        return (creature->GetPositionX() - legX) * (rideDestX - legX) + (creature->GetPositionY() - legY) * (rideDestY - legY) > 0.0f;
    };
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, 0, searchRange);
    Creature* best = nullptr;
    uint32 bestSpell = 0;
    float bestClear = 0.0f;
    bool bestBound = false, bestIsClear = false, bestKept = false, bestNamed = false;
    uint32 candidates = 0;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(creature) || !inPickArea(creature)
            || state.RideSkip.count(creature->GetGUID()))
            continue;
        if (carrySpell && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) == std::end(creature->m_spells))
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
        // A creature whose click seats no one is no ride for the leg.
        if (!SpellClickSeatsOnVehicle(creature, clickSpell))
            continue;

        ++candidates;
        float const clear = elites.empty() ? std::numeric_limits<float>::max() : clearance(creature, nullptr);
        bool const isClear = clear >= BOT_VEHICLE_CLEAR_YD;
        // A vehicle the bot's quest state alone lets it board (its spellclick carries conditions the bot
        // meets: the Acherus Deathcharger 28782's 52280 needs 12687 taken) or one carrying a spell a following row of
        // the quest names ranks first: the Havenshire horses stand clickable around the 12687 leg's point too.
        // Bound only by a condition that names the leg's quest: the Scourge Gryphon 29501's 54575 (class Death
        // Knight) and 29488's 54568 (12670 rewarded) were counted bound for 12680.
        bool bound = sConditionMgr->SpellClickEventConditionsNameQuest(creature->GetEntry(), clickSpell, questId);
        if (!bound && state.Route)
            for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 3 && !bound; ++i)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                if (row.SpellId && row.QuestId == questId
                    && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), row.SpellId) != std::end(creature->m_spells))
                    bound = true;
            }
        bool const kept = creature->GetGUID() == state.RidePick;
        bool const named = creature->GetEntry() == state.LastInteractNpcId;
        // A vehicle past the bot's own reach (around the leg point, toward the next row) is walked to only when it is
        // clear: the walk across the paddock to a horse that is no safer pulled Citizens of Havenshire onto the bot.
        if (!bound && !isClear && !carrySpell && bot->GetExactDist2d(creature) > BOT_VEHICLE_PICK_RANGE)
            continue;
        // The vehicle already walked to keeps the pick unless another is clearly better (a 10 yd margin while neither
        // is clear): a patrol's step otherwise flipped the pick between horses every tick.
        constexpr float BOT_VEHICLE_PICK_MARGIN_YD = 10.0f;
        bool better = !best;
        if (!better && bound != bestBound)
            better = bound;
        else if (!better && isClear != bestIsClear)
            better = isClear;
        else if (!better && isClear && kept != bestKept)
            better = kept;              // the vehicle already walked to stays the pick while it is clear
        else if (!better && !isClear)
            better = clear + (kept ? BOT_VEHICLE_PICK_MARGIN_YD : 0.0f) > bestClear + (bestKept ? BOT_VEHICLE_PICK_MARGIN_YD : 0.0f);
        else if (!better)
            better = (named && !bestNamed) || (named == bestNamed && bot->GetDistance(creature) < bot->GetDistance(best));
        if (better)
        {
            best = creature;
            bestSpell = clickSpell;
            bestClear = clear;
            bestBound = bound;
            bestIsClear = isClear;
            bestKept = kept;
            bestNamed = named;
        }
    }

    // The approach lane planner's vehicle for this leg (BotTargetMgr: the cheapest lane no elite's reach covers,
    // its pulls and its hold are the target layer's) replaces the leg's own pick and its wait for a clear vehicle.
    bool planned = false;
    if (!carrySpell)
        if (ObjectGuid const plannedGuid = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); !plannedGuid.IsEmpty())
            if (Creature* const vehicle = ObjectAccessor::GetCreature(*bot, plannedGuid); vehicle && vehicle->IsAlive()
                && vehicle->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && !state.RideSkip.count(plannedGuid))
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(vehicle->GetEntry()))
                    if (info.IsFitToRequirements(bot, vehicle)
                        && sConditionMgr->IsObjectMeetingSpellClickConditions(vehicle->GetEntry(), info.spellId, bot, vehicle))
                    {
                        planned = true;
                        best = vehicle;
                        bestSpell = info.spellId;
                        bestClear = elites.empty() ? std::numeric_limits<float>::max() : clearance(vehicle, nullptr);
                        bestIsClear = true;
                        bestBound = sConditionMgr->SpellClickEventConditionsNameQuest(vehicle->GetEntry(), info.spellId, questId);
                        break;
                    }

    // No vehicle of the leg's quest where the bot stands (none, or only one the quest does not bind): what the
    // quest gave the bot may be gone - a relog drops the Realm of Shadows phase 52693 Salanar's accept cast, and with it
    // every Acherus Deathcharger 28782, leaving only the Havenshire horses in sight. The quest's own gossip option, when
    // one is offered for its state, is how a player gets it back.
    // A walk to the quest's NPC already under way goes on although it takes the bot out of the leg's pick area (the
    // approach planner's pick of a Havenshire horse took over 30 s into the walk to Salanar).
    bool const questGossipWalking = state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step
        && state.QuestGossipAttempt == state.EvAttemptId && !state.QuestGossipDone && state.QuestGossipEntry;
    // A vehicle carrying the row's spell in sight (ridden or not) shows the bot still holds what the quest gave it.
    bool const carryVehicleSeen = carrySpell && std::any_of(creatures.begin(), creatures.end(), [&](Creature* creature)
        {
            return creature->IsAlive() && bot->CanSeeOrDetect(creature)
                && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) != std::end(creature->m_spells);
        });
    if ((questGossipWalking || ((!best || !bestBound) && !carryVehicleSeen && !(legResolved && !hasLeg))) && ReenterQuestGossip(bot, state, questId))
        return true;

    // A vehicle to board: the passenger kill this step handed to the target layer is over.
    if (best && !state.KillPassenger.IsEmpty())
    {
        state.KillPassenger.Clear();
        state.KillPassengerVehicle.Clear();
        state.LayerHints.Entries.clear();
        state.LayerHints.PointTried = false;
        state.LayerHints.HasPoint = false;
    }

    if (!best)
    {
        // A vehicle in reach that carries the row's spell but is ridden by a hostile passenger is no seat until
        // that passenger dies (the Acherus Deathcharger 28782's Dark Rider of Acherus 28768 accessory: its script clears the
        // vehicle's spellclick until it dies). The passenger is the step's kill target, handed to the target layer as a kill
        // step's objectives are; the nearest such vehicle clear of the elites' reach first.
        if (carrySpell)
        {
            Creature* riddenVehicle = nullptr;
            Creature* rider = nullptr;
            bool riderClear = false;
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !bot->CanSeeOrDetect(creature) || state.RideSkip.count(creature->GetGUID())
                    || std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) == std::end(creature->m_spells))
                    continue;
                Vehicle const* const kit = creature->GetVehicleKit();
                if (!kit)
                    continue;
                Creature* hostile = nullptr;
                for (auto const& [seatId, seat] : kit->Seats)
                    if (Creature* const passenger = seat.Passenger.Guid.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*creature, seat.Passenger.Guid))
                        if (BotTargetMgr::IsFightable(bot, passenger, &state.LayerHints.EventActors))
                        {
                            hostile = passenger;
                            break;
                        }
                if (!hostile)
                    continue;
                bool const isClear = elites.empty() || clearance(creature, nullptr) >= BOT_VEHICLE_CLEAR_YD;
                if (!rider || (isClear && !riderClear)
                    || (isClear == riderClear && bot->GetDistance(creature) < bot->GetDistance(riddenVehicle)))
                {
                    riddenVehicle = creature;
                    rider = hostile;
                    riderClear = isClear;
                }
            }
            if (rider)
            {
                if (state.KillPassenger != rider->GetGUID() || state.KillPassengerStep != state.Step || state.KillPassengerRoute != state.Route)
                {
                    state.KillPassenger = rider->GetGUID();
                    state.KillPassengerVehicle = riddenVehicle->GetGUID();
                    state.KillPassengerStep = state.Step;
                    state.KillPassengerRoute = state.Route;
                    state.RideSpawnDone = true;     // the walk to a spawn has brought the bot to its ride
                    InteractEv("ride", bot, state, riddenVehicle->GetEntry(), riddenVehicle->GetGUID(), questId, "kill_passenger")
                        .UInt("carry_spell", carrySpell).UInt("passenger_entry", rider->GetEntry()).Str("passenger_guid", rider->GetGUID().ToString())
                        .Real("bot_yd", bot->GetExactDist2d(riddenVehicle)).Bool("clear", riderClear).Real("search_yd", searchRange).Emit();
                }
                RefreshStepBudget(state, getMSTime());
                if (HandObjectivesToLayer(bot, state, { rider->GetEntry() }, questId, 0))
                    return true;
                ApproachUnfoughtObjective(bot, state, rider);
                return true;
            }
        }
        if (carrySpell && WalkToCarryVehicleSpawn(bot, state, questId, carrySpell, searchRange))
            return true;
        if (carrySpell && state.RideNoneStep != state.Step)
        {
            state.RideNoneStep = state.Step;
            uint32 flagged = 0, seen = 0, withSpell = 0, alive = 0, fits = 0;
            for (Creature* creature : creatures)
            {
                if (!creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
                ++flagged;
                if (creature->IsAlive()) ++alive;
                if (bot->CanSeeOrDetect(creature)) ++seen;
                if (std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) != std::end(creature->m_spells)) ++withSpell;
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
                    if (info.IsFitToRequirements(bot, creature) && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
                        ++fits;
            }
            InteractEv("ride", bot, state, 0, ObjectGuid::Empty, questId, "no_candidate").UInt("carry_spell", carrySpell)
                .UInt("listed", uint32(creatures.size())).UInt("flagged", flagged).UInt("alive", alive).UInt("seen", seen)
                .UInt("with_spell", withSpell).UInt("fits", fits).Real("search_yd", searchRange).Emit();
        }
        return false;
    }

    // No vehicle is clear of the elites: the bot waits where it stands, out of their reach, for up to
    // BOT_RIDE_WAIT_CLEAR_MS (a patrol moves on: Kitrik's loop takes about 100 s), then takes the least exposed one.
    constexpr uint32 BOT_RIDE_WAIT_CLEAR_MS = 30000;
    if (!bestIsClear && !elites.empty() && !carrySpell)
    {
        uint32 const nowWait = getMSTime();
        if (state.RideWaitStep != state.Step || state.RideWaitRoute != state.Route)
        {
            state.RideWaitStep = state.Step;
            state.RideWaitRoute = state.Route;
            state.RideWaitMs = nowWait;
            InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "waiting_for_clear")
                .Real("clearance_yd", bestClear).UInt("candidates", candidates).Real("bot_yd", bot->GetExactDist2d(best)).Emit();
        }
        if (getMSTimeDiff(state.RideWaitMs, nowWait) < BOT_RIDE_WAIT_CLEAR_MS && !bot->IsInCombat())
        {
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            RefreshStepBudget(state, nowWait);
            return true;
        }
    }

    // A trip the leg opened toward its point (the walk back from the graveyard) ends where a vehicle is in reach.
    if (state.Trip.Mode && !state.Trip.ForRoute)
    {
        CloseTripEvent(bot, state, "arrived", "spellclick vehicle " + std::to_string(best->GetEntry()) + " in reach");
        ClearTravelPlan(state);
    }
    if (state.RidePick != best->GetGUID())
    {
        state.RidePick = best->GetGUID();
        state.RidePickWalkBestYd = std::numeric_limits<float>::max();
        EliteWatch const* worst = nullptr;
        if (!elites.empty())
            clearance(best, &worst);
        InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "picked")
            .UInt("candidates", candidates).UInt("elites", uint32(elites.size()))
            .Real("clearance_yd", elites.empty() ? -1.0f : bestClear).Bool("clear", bestIsClear).Bool("quest_bound", bestBound)
            .Real("search_yd", searchRange).UInt("carry_spell", carrySpell).Bool("planner", planned)
            .UInt("elite_entry", worst ? worst->Elite->GetEntry() : 0)
            .Real("elite_yd", worst ? best->GetExactDist2d(worst->Elite) : -1.0f)
            .Real("bot_yd", bot->GetExactDist2d(best)).Real("x", best->GetPositionX()).Real("y", best->GetPositionY()).Emit();
    }

    // The click casts its spell between the two (Unit::HandleSpellClick), so the spell's own range applies:
    // a self-range force-cast (Crowley's Horse 44427's 67766) lands only within the two combat reaches.
    bool inClickReach = best->IsWithinDistInMap(bot, INTERACTION_DISTANCE);
    if (SpellInfo const* clickInfo = sSpellMgr->GetSpellInfo(bestSpell, best->GetMap()->GetDifficultyID());
        clickInfo && clickInfo->GetMaxRange(true) < INTERACTION_DISTANCE)
        inClickReach = best->IsWithinCombatRange(bot, clickInfo->GetMaxRange(true));
    if (!inClickReach)
    {
        BOT_QUEST_DIAG(bot, state, "walking to spellclick quest vehicle '" + best->GetName() + "' (entry "
            + std::to_string(best->GetEntry()) + ") for quest " + std::to_string(questId),
            std::to_string(best->GetExactDist(bot)) + " yd (3D) away");
        // The click's reach is tighter than MoveTo's 3 yd arrival (a self-range click spell lands within
        // the two combat reaches, measured in 3D): a bot parked 3.9 yd from Crowley's Horse 44427, 2 yd above it,
        // never clicked. Walk onto the vehicle's own spot.
        MoveToArriving(bot, state, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), 0.5f, /*allowFly*/ false);
        // A `use` row's vehicle picked far off (a freed Acherus Deathcharger 120 yd away, walking its own
        // path) is the row's action: the walk to it, while it closes the distance, is not charged as standing in place
        // (the row failed objective_no_credit 40 yd short of the horse).
        if (float const yd = bot->GetExactDist2d(best); carrySpell && yd < state.RidePickWalkBestYd - 1.0f)
        {
            state.RidePickWalkBestYd = yd;
            RefreshStepBudget(state, getMSTime());
        }
        return true;
    }

    if (bot->isMoving())
        bot->StopMoving();

    // The planner's vehicle is boarded only while no avoid creature's reach (with the hold margins, at its
    // current position) covers it: the lane's hold backs the bot off meanwhile (BotTargetMgr). Seated within Stable Master
    // Kitrik 28683's reach, the bot took his hits on the horse and died.
    if (planned && !state.Layer.LaneHoldSpent)
    {
        float line = -1.0f;
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        G3D::Vector3 const at(best->GetPositionX(), best->GetPositionY(), best->GetPositionZ());
        if (Creature* const avoid = BotTargetMgr::AvoidCovering(bot, from, at, &line))
        {
            if (state.Layer.LaneBoardWaitBy != avoid->GetGUID())
                InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "board_wait")
                    .UInt("avoid_entry", avoid->GetEntry()).Str("avoid_guid", avoid->GetGUID().ToString())
                    .Real("avoid_yd", best->GetExactDist2d(avoid)).Real("avoid_line_yd", line).Bool("in_combat", bot->IsInCombat()).Emit();
            state.Layer.LaneBoardWaitBy = avoid->GetGUID();
            BOT_QUEST_DIAG(bot, state, "waiting to board '" + best->GetName() + "': '" + avoid->GetName() + "' (entry "
                + std::to_string(avoid->GetEntry()) + ") covers it");
            RefreshStepBudget(state, getMSTime());
            return true;
        }
    }

    // One click per interval; the previous click's seat join runs on the bot's next update, so a seat that
    // comes is seen above before the next click. Each click that finds the bot still unseated counts; the fifth gives up.
    uint32 const now = getMSTime();
    Spell const* const boarding = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if ((state.RideClickMs && getMSTimeDiff(state.RideClickMs, now) < BOT_RIDE_CLICK_INTERVAL_MS)
        || (boarding && boarding->GetSpellInfo()->Id == bestSpell))
    {
        BOT_QUEST_DIAG(bot, state, "waiting to re-click quest vehicle '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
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
    // A handled click credits a talk-to objective naming the creature, as the core's loop does. Without it a sequenced
    // objective after that talk-to stays closed, and the ride's spells serve no open objective once seated.
    if (handled)
        bot->TalkedToCreature(best->GetEntry(), best->GetGUID());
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

bool BotQuestMgr::ReleasePossession(Player* bot, State& state, char const* why)
{
    Unit* const charm = GetPossessedUnit(bot);
    if (!charm)
        return false;
    InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), state.PetActionQuestId, "dismissed").Str("why", why).Emit();
    if (charm->isMoving())
        charm->StopMoving();
    SendPetAction(bot, charm, MAKE_UNIT_ACTION_BUTTON(COMMAND_ABANDON, ACT_COMMAND), ObjectGuid::Empty);
    state.PossessedGuid.Clear();
    state.PossessMoving = false;
    return true;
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

    // Seated on a vehicle, the pet bar is the vehicle's own spells (Deliver Stolen Horse 52264 is slot 1 of
    // the Havenshire horses for 12680's `|petaction 1` row): DriveControlledVehicle / UseQuestVehicleSpell cast them.
    if (bot->GetVehicle())
        return false;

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
            // The quest's `|invehicle` leg boarded the vehicle whose bar the slot is: the row's own action
            // (DoUse -> RewindToVehicleLeg) rides it again, not a possession click further back.
            if (candidate.QuestId == questId && candidate.InVehicle)
                return false;
        }
        if (clickIndex == state.Route->Steps.size() || state.PossessRegainCount >= BOT_POSSESS_MAX_REGAINS)
        {
            BOT_QUEST_DIAG(bot, state, "step " + std::to_string(state.Step) + " fires pet-bar slot " + std::to_string(step.PetAction)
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
            BOT_QUEST_DIAG(bot, state, "waiting for control of possessed '" + charm->GetName() + "' (entry "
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
            BOT_QUEST_DIAG(bot, state, "boarding a quest vehicle for quest " + std::to_string(questId));
            return true;
        }
        return false;
    }

    Creature* const vehicle = vehicleBase->ToCreature();
    if (!vehicle || !sObjectMgr->GetQuestTemplate(questId) || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The scene item's own vehicle is held by UseSceneItem (this returned true every tick, so the hold that
    // refreshes the step's budget never ran and the 30 s use budget expired seated).
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    if (bot->isMoving())
        bot->StopMoving();

    // A vehicle the bot controls is driven into its spell's range (Reaping Blows only lands
    // within melee reach); one a script drives keeps its own ride.
    // A vehicle whose own script runs a path (Crowley's Horse 35231 for 14212) is never driven.
    bool const drive = vehicle->GetCharmerGUID() == bot->GetGUID() && !VehicleRunsOwnPath(vehicle);
    VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, vehicle, drive);
    if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
        return true;

    BOT_QUEST_DIAG(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
        + ") for quest " + std::to_string(questId) + ": no objective target in reach of its spells yet");
    return true;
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
        if (!spellInfo)
            continue;
        float selfReach = 0.0f;
        bool cone = false;
        bool harmfulArea = false;
        SelfAreaOf(spellInfo, vehicle, selfReach, cone, harmfulArea);
        // A launcher (TARGET_DEST_TRAJ) throws the rider itself; it is never a defence.
        if ((spellInfo->IsPositive() && !harmfulArea) || IsRiderLaunch(spellInfo))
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
                    for (uint32 entry : KillCreditEntriesInWorld(uint32(objective.ObjectID)))
                        entries.push_back(entry);
                }
        if (entries.empty())
            continue;

        bool const traj = HasTrajDestEffect(spellInfo);
        bool const aimed = traj || (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
        float const castReach = !aimed && selfReach > 0.0f ? SelfAreaCastReach(spellInfo, selfReach, harmfulArea)
                                                           : std::max(spellInfo->GetMaxRange(false), 50.0f);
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
                                       : IsInSpellReach(vehicle, attacker, spellInfo, castReach)
                                         && (selfReach <= 0.0f || vehicle->IsWithinLOSInMap(attacker));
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
        if (TurnVehicleForCone(vehicle, target, cone))
            return true;

        SpellCastResult const result = traj ? vehicle->CastSpell(AimTrajectory(vehicle, target), spellId, CastSpellExtraArgs())
                                            : vehicle->CastSpell(target, spellId, CastSpellExtraArgs());
        if (result == SPELL_FAILED_NOT_READY)
            continue;
        if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
            state.VehicleTargetSkip[target->GetGUID()] = nowMs;
        InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_attacker").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
            .Str("victim_is", target->GetVictim() == vehicle ? "vehicle" : target->GetVictim() == bot ? "rider" : "ride")
            .Real("exact_yd", vehicle->GetExactDist(target)).Int("area_covers", int64(targetCovers))
            .UInt("target_hp", uint32(target->GetHealth())).UInt("target_max_hp", uint32(target->GetMaxHealth()))
            .UInt("target_level", target->GetLevel()).Bool("target_evading", target->IsCreature() && target->ToCreature()->IsInEvadeMode())
            .UInt("rider_attackers", uint32(bot->getAttackers().size())).UInt("vehicle_attackers", uint32(vehicle->getAttackers().size()))
            .Real("rider_hp_pct", bot->GetHealthPct())
            .Real("vehicle_hp_pct", vehicle->GetHealthPct()).UInt("vehicle_max_hp", vehicle->GetMaxHealth()).UInt("vehicle_level", vehicle->GetLevel())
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

bool BotQuestMgr::ThrowFromCarriedRide(Player* bot, State& state, uint32 questId)
{
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    // The creatures whose death an open objective still counts. A part of an open progress bar is flagged optional and
    // counts all the same.
    std::vector<uint32> entries;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
            || ((objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !(objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
            || bot->IsQuestObjectiveComplete(questId, objective.ID) || !bot->IsQuestObjectiveCompletable(questId, objective.ID))
            continue;
        entries.push_back(uint32(objective.ObjectID));
        std::vector<uint32> const& killers = KillCreditEntriesInWorld(uint32(objective.ObjectID));
        entries.insert(entries.end(), killers.begin(), killers.end());
    }
    if (entries.empty())
        return false;

    uint32 const nowMs = getMSTime();
    for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        if (!data)
            continue;
        for (uint32 spellId : data->Spells)
        {
            SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()) : nullptr;
            if (!spellInfo || spellInfo->IsPositive() || !(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_DEST_LOCATION)
                || !bot->GetSpellHistory()->IsReady(spellInfo))
                continue;

            float radius = 0.0f;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                radius = std::max(radius, effect.CalcRadius(bot, SpellTargetIndex::TargetA).Max);

            // The point that catches the most of them, the nearest of those first.
            std::vector<Creature*> targets;
            for (uint32 entry : entries)
            {
                std::list<Creature*> found;
                bot->GetCreatureListWithEntryInGrid(found, entry, spellInfo->GetMaxRange(false));
                for (Creature* candidate : found)
                {
                    auto const skip = state.VehicleTargetSkip.find(candidate->GetGUID());
                    if (candidate->IsAlive() && bot->IsValidAttackTarget(candidate, spellInfo) && InServerSpellRange(bot, candidate, spellInfo)
                        && bot->IsWithinLOSInMap(candidate)
                        && (skip == state.VehicleTargetSkip.end() || getMSTimeDiff(skip->second, nowMs) >= BOT_VEHICLE_ATTACKER_SKIP_MS))
                        targets.push_back(candidate);
                }
            }
            Creature* target = nullptr;
            std::ptrdiff_t covered = 0;
            for (Creature* candidate : targets)
            {
                std::ptrdiff_t const covers = std::ranges::count_if(targets, [&](Creature const* other)
                {
                    return candidate->GetExactDist(other) <= radius;
                });
                if (!target || covers > covered || (covers == covered && bot->GetExactDistSq(candidate) < bot->GetExactDistSq(target)))
                {
                    target = candidate;
                    covered = covers;
                }
            }
            if (!target)
                continue;

            SpellCastResult const result = bot->CastSpell(target->GetPosition(), spellId, CastSpellExtraArgs());
            state.VehicleTargetSkip[target->GetGUID()] = nowMs;
            InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
                .Str("kind", "carried_ride_throw").UInt("spell", spellId).UInt("cast_result", uint32(result))
                .Real("exact_yd", bot->GetExactDist(target)).Int("area_covers", int64(covered)).Emit();
            return result == SPELL_CAST_OK;
        }
    }
    return false;
}

BotQuestMgr::VehicleEngage BotQuestMgr::EngageFromQuestVehicle(Player* bot, State& state, uint32 questId, Creature* vehicle, bool drive)
{
    for (auto itr = state.VehicleTargetSkip.begin(); itr != state.VehicleTargetSkip.end();)
        itr = getMSTimeDiff(itr->second, getMSTime()) >= BOT_VEHICLE_TARGET_SKIP_MS ? state.VehicleTargetSkip.erase(itr) : std::next(itr);

    // A leap the vehicle's spell started (a jump to its target) runs to its landing: a drive order issued meanwhile
    // replaces the jump's spline and sets the vehicle down short of the target.
    if (vehicle && vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE)
    {
        RefreshStepBudget(state, getMSTime());
        return drive ? VehicleEngage::Driving : VehicleEngage::Cast;
    }

    // The ride's own attackers first - each Throw Torch hit despawns its stalker 3 s later and credits it - and
    // after the objective is done too: the 14212 riders reached 30/30 and were then killed on the horse by the
    // stalkers that kept pace with it, with no torch thrown at them.
    if (vehicle && CastVehicleSpellAtAttackers(bot, state, questId, vehicle))
        return VehicleEngage::Cast;

    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!vehicle || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return VehicleEngage::None;

    Creature* driveTarget = nullptr;
    bool serves = false;
    std::vector<RideSpell> const rideSpells = RideSpellsOf(bot, vehicle);
    bool const labelOpen = std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_KILL_WITH_LABEL && !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
            && !bot->IsQuestObjectiveComplete(questId, objective.ID) && bot->IsQuestObjectiveCompletable(questId, objective.ID);
    });
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        // An optional objective (Luminous Wings 86806's hidden per-civilian "Distressed rescued N", flags 28) never
        // holds the quest: the vehicle is not kept on it once the required ones are done.
        // An objective after an incomplete SEQUENCED one takes no credit yet (Training Wings 70061: the Pupstingers and
        // the Gust count only once the 12 Weedlings are done): its creatures are not the vehicle's targets.
        if (objective.Type != QUEST_OBJECTIVE_MONSTER)
            continue;
        // The hidden kill counter of an open label objective (As Her Voice Goes Silent 90832: 245236 counts the kills that
        // complete the ritual's label 5102) names the label's creatures. A repeated event kills them again with the counter full.
        bool const countsForLabel = labelOpen && (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN);
        // A part of an open progress bar is flagged optional too. Only the rider's own shots are aimed at its creatures here: a
        // vehicle that fills a bar with its nearness is driven over them (DriveToBarPart).
        bool const barPart = (objective.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) != 0;
        if (!countsForLabel && (((objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !barPart)
            || bot->IsQuestObjectiveComplete(questId, objective.ID) || !bot->IsQuestObjectiveCompletable(questId, objective.ID)))
            continue;

        for (auto const& [caster, spellId] : rideSpells)
        {
            bool const riderCasts = caster == bot;
            if (barPart && !riderCasts && (objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !countsForLabel)
                continue;
            SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID());
            if (!spellInfo)
                continue;

            // What the spell is for: the objective's own entry, the creatures whose death
            // credits it (KillCredit), and the creatures the spell's implicit-target
            // conditions let it hit (Throw Torch 67063 -> Bloodfang Stalker 35229, whose
            // spellhit credits "Bloodfang Stalker rounded up" 35582).
            std::vector<uint32> entries = { uint32(objective.ObjectID) };
            for (uint32 entry : KillCreditEntriesInWorld(uint32(objective.ObjectID)))
                entries.push_back(entry);
            // A target condition that the spell's target stand near a creature (Deliver Stolen Horse 52264:
            // CONDITION_NEAR_CREATURE Salanar the Horseman 28653 within 5 yd) names where the spell is cast: beside that
            // creature, wherever it is (Salanar patrols Death's Breach, outside the stable's area the horse is taken in).
            std::unordered_map<uint32, float> nearDist;
            // The entries the spell's own target conditions name: a harmful spell is aimed only at these or at a
            // creature it may attack (Spiraling Light 1224774 is not aimed at the Distressed civilians of 86806).
            std::vector<uint32> conditionEntries;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                if (effect.ImplicitTargetConditions)
                    for (Condition const& condition : *effect.ImplicitTargetConditions)
                    {
                        if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition.NegativeCondition
                            && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2)
                        {
                            entries.push_back(condition.ConditionValue2);
                            conditionEntries.push_back(condition.ConditionValue2);
                        }
                        else if (condition.ConditionType == CONDITION_NEAR_CREATURE && !condition.NegativeCondition
                            && condition.ConditionValue1 && condition.ConditionValue2 && !condition.ConditionValue3)
                        {
                            entries.push_back(condition.ConditionValue1);
                            nearDist[condition.ConditionValue1] = float(condition.ConditionValue2);
                        }
                    }

            // A helpful spell that is neither aimed nor named by target conditions acts on the vehicle itself (Speed of
            // Light 1227878 of the Empowered Dragonhawk 240226): it serves no creature objective, and a cast "at" one would
            // only hold that creature back from the spell that does (Grappling Rope 1227927).
            // A self aura that triggers a harmful area (Call of Life 383133) is aimed by facing the target from its reach.
            float selfReach = 0.0f;
            bool cone = false;
            bool harmfulArea = false;
            SelfAreaOf(spellInfo, vehicle, selfReach, cone, harmfulArea);
            bool const selfOnly = spellInfo->IsPositive() && !harmfulArea && conditionEntries.empty() && nearDist.empty()
                && !(spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION));
            if (selfOnly)
            {
                serves = true;      // still the quest's vehicle: held seated as before
                continue;
            }

            // A launcher (a TARGET_DEST_TRAJ spell: Forsaken Catapult 36283's Launch 68659) is not driven to its target:
            // it throws the rider at one in another area (a ship off the shore), within a throw's reach.
            bool const launch = IsRiderLaunch(spellInfo);
            bool const traj = HasTrajDestEffect(spellInfo);
            float castReach = launch ? BOT_VEHICLE_LAUNCH_REACH : std::max(spellInfo->GetMaxRange(false), 50.0f);
            // A spell aimed at a unit is measured the server's way; a self spell (Reaping Blows) keeps its reach.
            bool const aimed = traj || (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
            // A spell that is not aimed and hits an area around the vehicle (Grappling Rope 1227927: TARGET_DEST_CASTER
            // then TARGET_UNIT_DEST_AREA_ENTRY, 40 yd) reaches only that far, whatever its range: cast from farther, it hits nothing.
            if (!aimed && !launch && selfReach > 0.0f)
                castReach = std::min(castReach, SelfAreaCastReach(spellInfo, selfReach, harmfulArea));
            // Driving: the nearest target in the vehicle's area within the creature search range
            // (the vehicle's script may despawn it outside the area it was given in).
            float const searchReach = drive && !launch ? std::max(castReach, BOT_CREATURE_SEARCH_RANGE) : castReach;
            // The nearest live target the server's own range check accepts from the vehicle (the caster),
            // never one it already hit (Throw Torch's stalker despawns 3 s later) or refused as out of range; the
            // nearest other one is where a driven vehicle goes. A scripted ride waits for its path to bring one in.
            uint32 const nowMs = getMSTime();
            Creature* target = nullptr;
            Creature* nearest = nullptr;
            for (uint32 entry : entries)
            {
                auto const near = nearDist.find(entry);
                bool const nearTarget = near != nearDist.end();
                std::list<Creature*> found;
                vehicle->GetCreatureListWithEntryInGrid(found, entry, nearTarget ? std::max(searchReach, BOT_CREATURE_SEARCH_RANGE) : searchReach);
                for (Creature* candidate : found)
                {
                    // Never the vehicle itself: its own entry can be the quest's credit (42601 is
                    // both the Overloaded Harvest Golem the bot rides and objective 1's entry).
                    if (candidate == vehicle || !candidate->IsAlive()
                        || (drive && !launch && !nearTarget && !riderCasts && candidate->GetAreaId() != vehicle->GetAreaId()))
                        continue;
                    // A creature hidden from players (a summon whose turn has not come) or private to another player is no target.
                    if (!candidate->IsVisible() || !candidate->CheckPrivateObjectOwnerVisibility(bot))
                        continue;
                    if ((!spellInfo->IsPositive() || harmfulArea) && !nearTarget
                        && std::find(conditionEntries.begin(), conditionEntries.end(), candidate->GetEntry()) == conditionEntries.end()
                        && !caster->IsValidAttackTarget(candidate, spellInfo))
                        continue;
                    if (auto skip = state.VehicleTargetSkip.find(candidate->GetGUID());
                        skip != state.VehicleTargetSkip.end() && getMSTimeDiff(skip->second, nowMs) < BOT_VEHICLE_TARGET_SKIP_MS)
                        continue;
                    // A near-creature target is in reach once the vehicle stands well inside the condition's distance
                    // (WorldObject::IsWithinDist adds both combat reaches; the margin keeps a patrolling one in it).
                    // An area or cone hits only what the vehicle sees (Spell::CheckEffectTarget): one behind the wall
                    // of a ledge is driven to, not cast at from the edge of the reach (Call of Life 383133 at the
                    // Relentless Gust 194159 in its niche, 37 yd off, never hit it).
                    bool const inRange = nearTarget ? vehicle->GetExactDist(candidate) <= std::max(1.0f, near->second - 1.5f)
                        : launch || !aimed ? IsInSpellReach(vehicle, candidate, spellInfo, castReach)
                                             && (launch || selfReach <= 0.0f || vehicle->IsWithinLOSInMap(candidate))
                                           : InServerSpellRange(caster, candidate, spellInfo)
                                             && (!riderCasts || bot->IsWithinLOSInMap(candidate));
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
            // A flying vehicle that has a target in the rider's range stays where it is: flown on, it would come down among them.
            if (riderCasts && drive && vehicle->IsFlying() && !vehicle->movespline->Finalized())
            {
                vehicle->StopMoving();
                state.HasMoveTarget = false;
            }
            if (caster->GetSpellHistory()->HasCooldown(spellInfo) || caster->HasUnitState(UNIT_STATE_CASTING))
                continue;
            if (TurnVehicleForCone(vehicle, target, cone))
            {
                BOT_QUEST_DIAG(bot, state, "turning quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + ") to face '" + target->GetName() + "' for its cone spell " + std::to_string(spellId));
                RefreshStepBudget(state, getMSTime());
                return VehicleEngage::Driving;
            }

            // A trajectory spell (Forsaken Catapult 36283's Launch 68659, Burning Bark 382778: TARGET_DEST_TRAJ) is aimed at
            // a point with an arc, as the client's aim gives it: the top surface above the objective (the deck over a captain below it).
            uint64 const healthBefore = target->GetHealth();
            SpellCastResult const result = traj
                ? caster->CastSpell(AimTrajectory(caster, target), spellId, CastSpellExtraArgs())
                : caster->CastSpell(target, spellId, CastSpellExtraArgs());
            if (result == SPELL_FAILED_NOT_READY)
                continue;
            // Hit by a spell whose hit is the credit, or refused (out of range, out of sight), the target is not aimed at
            // again for a while. One a damage spell hit is aimed at again after the attackers' short skip: it takes
            // several hits (Relentless Gust 194159), and a cone that missed it from the edge of its reach lets the
            // vehicle turn to the other targets meanwhile. A spell whose script deals the damage shows it by the health lost.
            if (result == SPELL_CAST_OK && (WearsTargetDown(spellInfo, harmfulArea) || (target->IsAlive() && target->GetHealth() < healthBefore)))
                state.VehicleTargetSkip[target->GetGUID()] = nowMs - (BOT_VEHICLE_TARGET_SKIP_MS - BOT_VEHICLE_ATTACKER_SKIP_MS);
            else if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
                state.VehicleTargetSkip[target->GetGUID()] = nowMs;
            InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
                .Str("kind", riderCasts ? "ride_bar_target" : "vehicle_target").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
                .Real("yd", vehicle->GetDistance(target)).Real("exact_yd", vehicle->GetExactDist(target))
                .UInt("target_hp", uint32(target->GetHealth())).UInt("target_max_hp", uint32(target->GetMaxHealth()))
                .UInt("target_level", target->GetLevel()).Bool("target_evading", target->IsInEvadeMode())
                .Bool("target_engaged", target->IsEngaged()).Bool("target_cannot_reach", target->CanNotReachTarget())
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
    // A fixed vehicle holds where it is until a target is in its spells' reach.
    if (IsFixedPositionVehicle(vehicle))
        return VehicleEngage::Waiting;

    // Steer the vehicle at the target, as a player drives it into the spell's reach; re-aimed when the
    // target moved or the last leg ended.
    if (!state.HasMoveTarget || std::fabs(state.MoveX - driveTarget->GetPositionX()) > 1.0f
        || std::fabs(state.MoveY - driveTarget->GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
    {
        SteerVehicle(bot, state, vehicle, driveTarget->GetPositionX(), driveTarget->GetPositionY(), driveTarget->GetPositionZ());
        BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + ") into its spell's range of '" + driveTarget->GetName() + "' (entry " + std::to_string(driveTarget->GetEntry())
            + ") for quest " + std::to_string(questId),
            std::to_string(uint32(vehicle->GetDistance(driveTarget))) + " yd away");
    }
    // The vehicle's speed buff on a long drive; a moving drive is the step's progress.
    CastVehicleSpeedSpell(bot, state, vehicle, vehicle->GetDistance(driveTarget));
    if (!vehicle->movespline->Finalized())
        RefreshStepBudget(state, getMSTime());
    return VehicleEngage::Driving;
}

bool BotQuestMgr::UseVehicleRowSpell(Player* bot, State& state, BotGuideStep const& step, Creature* vehicle)
{
    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    if (!questId || !state.Route || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    auto onBar = [&](uint32 id) { return id && std::find(std::begin(vehicle->m_spells), std::end(vehicle->m_spells), id) != std::end(vehicle->m_spells); };

    uint32 spellId = 0;
    char const* source = "";
    if (step.SpellId)
    {
        if (!onBar(step.SpellId))
            return false;           // the row's spell is not this vehicle's
        spellId = step.SpellId;
        source = "row_spell";
    }
    else if (step.PetAction >= 1 && step.PetAction <= MAX_CREATURE_SPELLS && vehicle->m_spells[step.PetAction - 1])
    {
        spellId = vehicle->m_spells[step.PetAction - 1];
        source = "pet_action";
    }
    else
        for (uint32 id : vehicle->m_spells)
        {
            SpellInfo const* info = id ? sSpellMgr->GetSpellInfo(id, vehicle->GetMap()->GetDifficultyID()) : nullptr;
            if (!info || IsSelfSpeedBuff(info) || (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
                continue;
            spellId = id;
            source = "bar_first";
            break;
        }
    SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
    if (!spellInfo)
        return false;

    uint32 const now = getMSTime();
    std::vector<uint32> const areas = spellInfo->RequiredAreasID > 0 ? sDB2Manager.GetAreasForGroup(spellInfo->RequiredAreasID) : std::vector<uint32>();
    auto inRequired = [&](uint32 areaId)
    {
        if (areas.empty())
            return true;
        for (uint32 area : areas)
            if (DB2Manager::IsInArea(areaId, area))
                return true;
        return false;
    };

    // Where it is cast: here when the vehicle stands in the spell's required area; else the row's point, then the
    // following rows' points, the first that lies inside it (a spell with no area requirement is cast at the row's point).
    bool castHere = !areas.empty() && inRequired(vehicle->GetAreaId());
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
    uint32 targetArea = 0;
    bool haveTarget = false;
    if (!castHere)
        for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 4 && !haveTarget; ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId() || !sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
                continue;
            uint32 const area = vehicle->GetMap()->GetAreaId(vehicle->GetPhaseShift(), x, y, z);
            if (inRequired(area))
            {
                haveTarget = true;
                tx = x;
                ty = y;
                tz = z;
                targetArea = area;
            }
            if (areas.empty())
                break;              // no area: the row's own point only
        }
    if (!castHere && !haveTarget)
    {
        BOT_QUEST_DIAG(bot, state, "vehicle spell " + std::to_string(spellId) + " for the row needs area group " + std::to_string(spellInfo->RequiredAreasID)
            + " and no row point ahead lies in it");
        return false;
    }
    if (!castHere && vehicle->GetDistance(tx, ty, tz) <= BOT_ARRIVE_RANGE * 2.0f)
        castHere = true;
    if (!castHere)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - tx) > 1.0f || std::fabs(state.MoveY - ty) > 1.0f || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = tx;
            state.MoveY = ty;
            state.MoveZ = tz;
            vehicle->GetMotionMaster()->MovePoint(0, tx, ty, tz, true);
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, "driving")
                .Str("why", areas.empty() ? "row_point" : "spell_required_area").UInt("spell", spellId)
                .UInt("required_areas", spellInfo->RequiredAreasID).UInt("target_area", targetArea).UInt("vehicle_area", vehicle->GetAreaId())
                .Real("to_x", tx).Real("to_y", ty).Real("yd", vehicle->GetDistance(tx, ty, tz)).Emit();
        }
        CastVehicleSpeedSpell(bot, state, vehicle, vehicle->GetDistance(tx, ty, tz));
        if (!vehicle->movespline->Finalized())
            RefreshStepBudget(state, now);
        return true;
    }

    // The creature the spell summons (its own SPELL_EFFECT_SUMMON, or one of the spell it triggers or force-casts):
    // Horseman's Call 52362 force-casts Call Salanar 52363 on the rider, which summons Salanar the Horseman 28788 in
    // front of him; that Salanar credits 12687 for a vehicle charmed by the player within 5 yd of him. Once summoned
    // for this bot it is driven up to, as the player rides up to him.
    std::vector<uint32> summoned;
    auto addSummons = [&](SpellInfo const* info, auto const& self, uint32 depth) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_SUMMON && effect.MiscValue > 0)
                summoned.push_back(uint32(effect.MiscValue));
            else if (depth < 2 && effect.TriggerSpell && (effect.Effect == SPELL_EFFECT_FORCE_CAST || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL
                || effect.Effect == SPELL_EFFECT_FORCE_CAST_WITH_VALUE || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE))
                if (SpellInfo const* next = sSpellMgr->GetSpellInfo(effect.TriggerSpell, vehicle->GetMap()->GetDifficultyID()))
                    self(next, self, depth + 1);
        }
    };
    addSummons(spellInfo, addSummons, 0);
    Creature* summon = nullptr;
    for (uint32 entry : summoned)
    {
        std::list<Creature*> found;
        vehicle->GetCreatureListWithEntryInGrid(found, entry, 60.0f);
        for (Creature* candidate : found)
            if (candidate->IsAlive() && candidate->IsSummon()
                && (candidate->ToTempSummon()->GetSummonerGUID() == bot->GetGUID() || candidate->ToTempSummon()->GetSummonerGUID() == vehicle->GetGUID())
                && (!summon || vehicle->GetExactDist2d(candidate) < vehicle->GetExactDist2d(summon)))
                summon = candidate;
    }
    // Diagnostic: what the summon's own sight test reads of the vehicle once beside it (once per step).
    if (summon && vehicle->GetExactDist2d(summon) <= 6.0f && state.VehicleRowSummonDiagStep != state.Step)
    {
        state.VehicleRowSummonDiagStep = state.Step;
        Unit const* charmer = vehicle->GetCharmer();
        InteractEv("ride", bot, state, summon->GetEntry(), summon->GetGUID(), questId, "beside_summon")
            .Real("exact_yd", vehicle->GetExactDist(summon)).Real("dz", vehicle->GetPositionZ() - summon->GetPositionZ())
            .Bool("within_5", summon->IsWithinDistInMap(vehicle, 5.0f)).Bool("ai_enabled", summon->IsAIEnabled())
            .Bool("sees_vehicle", summon->CanSeeOrDetect(vehicle, { .DistanceCheck = true }))
            .Bool("same_phase", summon->InSamePhase(vehicle)).Bool("vehicle_is_vehicle", vehicle->IsVehicle())
            .Str("vehicle_charmer", charmer ? charmer->GetGUID().ToString() : std::string("none"))
            .Bool("summon_engaged", summon->IsEngaged()).Bool("sightless", summon->HasUnitState(UNIT_STATE_SIGHTLESS))
            .Bool("vehicle_needs_notify", vehicle->isNeedNotify(NOTIFY_VISIBILITY_CHANGED)).Emit();
    }
    if (summon && vehicle->GetExactDist2d(summon) > 2.5f)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - summon->GetPositionX()) > 1.0f || std::fabs(state.MoveY - summon->GetPositionY()) > 1.0f
            || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = summon->GetPositionX();
            state.MoveY = summon->GetPositionY();
            state.MoveZ = summon->GetPositionZ();
            vehicle->GetMotionMaster()->MovePoint(0, state.MoveX, state.MoveY, state.MoveZ, true);
            InteractEv("ride", bot, state, summon->GetEntry(), summon->GetGUID(), questId, "approach_summon")
                .UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).Real("yd", vehicle->GetExactDist2d(summon)).Emit();
        }
        RefreshStepBudget(state, now);
        return true;
    }

    // In place: stop, cast when the spell is ready, and hold seated while the quest's credit comes.
    if (state.HasMoveTarget && vehicle->isMoving())
        vehicle->StopMoving();
    state.HasMoveTarget = false;
    bool const castThisStep = state.VehicleRowCastStep == state.Step && state.VehicleRowCastMs;
    if (!vehicle->HasUnitState(UNIT_STATE_CASTING) && !vehicle->GetSpellHistory()->HasCooldown(spellInfo)
        && (!castThisStep || getMSTimeDiff(state.VehicleRowCastMs, now) >= BOT_VEHICLE_ROW_RECAST_MS))
    {
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("cast", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_row_spell").Str("source", source).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .UInt("area", vehicle->GetAreaId()).UInt("required_areas", spellInfo->RequiredAreasID)
            .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Emit();
        state.VehicleRowCastStep = state.Step;
        state.VehicleRowCastMs = now;
        if (result == SPELL_CAST_OK)
            state.VehicleRowCastOk = true;
        else if (!castThisStep)
            state.VehicleRowCastOk = false;
    }
    BOT_QUEST_DIAG(bot, state, "seated on '" + vehicle->GetName() + "' after its spell " + std::to_string(spellId) + "; holding for quest "
        + std::to_string(questId) + "'s credit");
    if (state.VehicleRowCastOk && state.VehicleRowCastStep == state.Step && getMSTimeDiff(state.VehicleRowCastMs, now) < BOT_VEHICLE_ROW_HOLD_MS)
        RefreshStepBudget(state, now);
    return true;
}

/// \a vehicle's own way out - a spell that force-casts on its rider a spell summoning another vehicle for it
/// (SummonProperties control 4: the rider boards the summon). Skeletal Gryphon Escape 52588 of the Scarlet Cannon 28833
/// force-casts 52589, which summons the Scourge Gryphon 28864 that flies its rider to Death's Breach. Cast once per seat.
bool BotQuestMgr::CastVehicleEscapeSpell(Player* bot, State& state, Creature* vehicle)
{
    if (!vehicle || state.EscapeCastVehicle == vehicle->GetGUID())
        return false;
    Difficulty const difficulty = vehicle->GetMap()->GetDifficultyID();
    auto summonsCarrier = [difficulty](uint32 triggered)
    {
        SpellInfo const* const info = triggered ? sSpellMgr->GetSpellInfo(triggered, difficulty) : nullptr;
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.Effect == SPELL_EFFECT_SUMMON)
            {
                // The summoner rides the summon when its properties name a seat or a ride spell (summon_properties_addon:
                // Spell::EffectSummonType casts the ride on the summon whatever the category); 52589's 161 is control 4.
                SummonPropertiesEffectValueType const valueType = sObjectMgr->GetSummonPropertiesEffectValueType(uint32(effect.MiscValueB));
                if (valueType == SummonPropertiesEffectValueType::SeatNumber || valueType == SummonPropertiesEffectValueType::RideSpell)
                    return true;
                if (SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB)))
                    if (properties->Control == SUMMON_CATEGORY_VEHICLE)
                        return true;
            }
        return false;
    };
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, difficulty) : nullptr;
        if (!spellInfo || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;
        bool escape = false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if ((effect.Effect == SPELL_EFFECT_FORCE_CAST || effect.Effect == SPELL_EFFECT_FORCE_CAST_2) && summonsCarrier(effect.TriggerSpell))
                escape = true;
        if (!escape)
            continue;
        if (vehicle->HasUnitState(UNIT_STATE_CASTING))
            return true;    // the weapon's last shot is still casting: the escape follows it on a later tick
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), state.CurrentQuest, result == SPELL_CAST_OK ? "escape" : "escape_refused")
            .UInt("spell", spellId).UInt("cast_result", uint32(result)).Emit();
        if (result != SPELL_CAST_OK)
            continue;
        state.EscapeCastVehicle = vehicle->GetGUID();
        state.EscapeCastMs = getMSTime();
        state.HasMoveTarget = false;
        state.WeaponVehicle.Clear();
        return true;
    }
    return false;
}

bool BotQuestMgr::CastVehicleSpeedSpell(Player* bot, State& state, Creature* vehicle, float remaining)
{
    constexpr float BOT_VEHICLE_SPEED_MIN_YD = 25.0f;
    if (!vehicle || remaining < BOT_VEHICLE_SPEED_MIN_YD || vehicle->HasUnitState(UNIT_STATE_CASTING))
        return false;
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
        if (!spellInfo || !spellInfo->IsPositive() || (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            continue;
        bool speed = false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsAura() && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
                && (effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_ALWAYS
                    || effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_NOT_STACK))
                speed = true;
        if (!speed || vehicle->HasAura(spellId) || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("cast", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), state.CurrentQuest, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_speed").UInt("spell", spellId).UInt("cast_result", uint32(result)).Real("remaining_yd", remaining).Emit();
        if (result == SPELL_CAST_OK)
            return true;
    }
    return false;
}

bool BotQuestMgr::RewindToVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    constexpr uint32 VEHICLE_LEG_ROWS = 6;          // the `|invehicle` leg is this close before the row
    constexpr uint32 MAX_VEHICLE_LEG_REWINDS = 5;
    if (!state.Route || step.ItemId || !questId || bot->GetVehicle() || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    uint32 leg = UINT32_MAX;
    for (uint32 i = state.Step; i > 0 && state.Step - i < VEHICLE_LEG_ROWS; --i)
    {
        BotGuideStep const& row = state.Route->Steps[i - 1];
        if (row.InVehicle && row.QuestId == questId)
        {
            leg = i - 1;
            break;
        }
    }
    if (leg == UINT32_MAX)
        return false;
    // Only a lost vehicle (a death, a despawn, an ejection) is ridden again: one the bot left itself was done with.
    if (state.SelfLeftVehicle)
        return false;
    if (state.VehicleLegRewindRoute != state.Route || state.VehicleLegRewindQuest != questId)
    {
        state.VehicleLegRewindRoute = state.Route;
        state.VehicleLegRewindQuest = questId;
        state.VehicleLegRewinds = 0;
    }
    if (state.VehicleLegRewinds >= MAX_VEHICLE_LEG_REWINDS)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "vehicle_leg_cap").UInt("to_step", leg)
            .UInt("quest", questId).UInt("rewinds", state.VehicleLegRewinds).Emit();
        return false;
    }
    ++state.VehicleLegRewinds;
    uint32 const from = state.Step;
    state.Step = leg;
    state.EvWhy = "rewind";
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    state.RidePick.Clear();
    ClearTravelPlan(state);
    state.CursorDirty = true;
    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "vehicle_leg").UInt("to_step", leg)
        .UInt("from_step", from).UInt("from_order", step.Order).UInt("quest", questId).UInt("rewinds", state.VehicleLegRewinds).Emit();
    return true;
}

bool BotQuestMgr::WalkToCarryVehicleSpawn(Player* bot, State& state, uint32 questId, uint32 carrySpell, float searchRange)
{
    if (state.RideSpawnRoute != state.Route || state.RideSpawnStep != state.Step || state.RideSpawnAttempt != state.EvAttemptId)
    {
        state.RideSpawnRoute = state.Route;
        state.RideSpawnStep = state.Step;
        state.RideSpawnAttempt = state.EvAttemptId;
        state.RideSpawnDone = false;
        state.RideSpawnEntry = 0;
    }
    if (state.RideSpawnDone)
        return false;

    uint32 const now = getMSTime();
    if (!state.RideSpawnEntry)
    {
        state.RideSpawnDone = true;
        // The spellclick creatures whose spells carry the row's spell.
        std::unordered_set<uint32> entries;
        for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
            if (std::find(std::begin(tmpl.spells), std::end(tmpl.spells), carrySpell) != std::end(tmpl.spells)
                && sObjectMgr->GetSpellClickInfoMapBounds(entry).begin() != sObjectMgr->GetSpellClickInfoMapBounds(entry).end())
                entries.insert(entry);
        if (entries.empty())
            return false;
        float bestDist = -1.0f;
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            if (!entries.count(data.id) || data.mapId != bot->GetMapId()
                || !PhasingHandler::InDbPhaseShift(bot, data.phaseUseFlags, data.phaseId, data.phaseGroup))
                continue;
            float const dist = bot->GetExactDist(data.spawnPoint);
            if (bestDist < 0.0f || dist < bestDist)
            {
                bestDist = dist;
                state.RideSpawnEntry = data.id;
                data.spawnPoint.GetPosition(state.RideSpawnX, state.RideSpawnY, state.RideSpawnZ);
            }
        }
        // None, or the nearest is in reach already (taken, dead or not clickable): nothing a walk changes.
        if (!state.RideSpawnEntry || bestDist <= searchRange * 0.5f)
            return false;
        state.RideSpawnDone = false;
        state.RideSpawnStartMs = now;
        InteractEv("ride", bot, state, state.RideSpawnEntry, ObjectGuid::Empty, questId, "walk_to_spawn").UInt("carry_spell", carrySpell)
            .Real("spawn_yd", bestDist).Real("search_yd", searchRange).Real("x", state.RideSpawnX).Real("y", state.RideSpawnY).Emit();
    }

    constexpr uint32 BOT_RIDE_SPAWN_WALK_MS = 180000;
    if (bot->GetExactDist2d(state.RideSpawnX, state.RideSpawnY) <= 10.0f || getMSTimeDiff(state.RideSpawnStartMs, now) > BOT_RIDE_SPAWN_WALK_MS)
    {
        state.RideSpawnDone = true;
        InteractEv("ride", bot, state, state.RideSpawnEntry, ObjectGuid::Empty, questId, "spawn_reached_none")
            .UInt("walk_ms", getMSTimeDiff(state.RideSpawnStartMs, now)).Real("spawn_yd", bot->GetExactDist2d(state.RideSpawnX, state.RideSpawnY)).Emit();
        return false;
    }
    WalkToTarget(bot, state, state.RideSpawnX, state.RideSpawnY, state.RideSpawnZ);
    RefreshStepBudget(state, now);
    return true;
}
